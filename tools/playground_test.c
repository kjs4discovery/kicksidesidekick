/* SPDX-License-Identifier: GPL-3.0-or-later */
/* playground_test.c: THEORY PLAYGROUND's pure logic (firmware/app/playground.h) on the laptop: the hit window, each nugget's goal counter, the
 * mood remap and the stop-time rule, driven with synthetic beat times and key events. tools/playground_test.sh builds it under ASan + UBSan. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../firmware/app/playground.h"

static int fails;
#define CHECK(c, ...)                                                                                                                              \
    do {                                                                                                                                           \
        if (!(c)) {                                                                                                                                \
            printf("FAIL line %d: ", __LINE__);                                                                                                    \
            printf(__VA_ARGS__);                                                                                                                   \
            printf("\n");                                                                                                                          \
            fails++;                                                                                                                               \
        }                                                                                                                                          \
    } while (0)

#define PPQ 480u
#define BPM 100u                          /* Four Chord Tune: 800 ticks a second, a bar of 4 beats = 1920 ticks = 2400 ms */
#define BAR (4u * PPQ)
#define MS(ms) ((int32_t)((ms) * (PPQ * BPM / 60u) / 1000))   /* ms -> ticks at BPM */

static void test_window(void)
{
    int32_t t;
    CHECK(pg_bar_off_ms(0, BAR, PPQ, BPM) == 0, "beat 1 itself is 0 ms");
    CHECK(pg_bar_off_ms(BAR, BAR, PPQ, BPM) == 0, "the next bar line too");
    CHECK(pg_bar_off_ms(BAR + 120, BAR, PPQ, BPM) == 150, "120 ticks late = 150 ms (%d)", pg_bar_off_ms(BAR + 120, BAR, PPQ, BPM));
    CHECK(pg_bar_off_ms(BAR - 120, BAR, PPQ, BPM) == -150, "120 ticks early = -150 ms");
    CHECK(pg_bar_off_ms(BAR - 1, BAR, PPQ, BPM) == -1, "one tick before the bar line is -1 ms");
    CHECK(pg_bar_near(BAR - 100, BAR) == (int32_t)BAR && pg_bar_near(BAR + 100, BAR) == (int32_t)BAR && pg_bar_near(BAR / 2 - 1, BAR) == 0,
          "the nearest bar line");
    /* the hit: root pc 7 (G), the key pressed any octave */
    CHECK(pg_bass_hit(BAR, BAR, PPQ, BPM, 55, 7), "G3 on beat 1");
    CHECK(pg_bass_hit(BAR, BAR, PPQ, BPM, 55 + 24, 7), "G5 on beat 1: any octave");
    CHECK(!pg_bass_hit(BAR, BAR, PPQ, BPM, 56, 7), "G#3 is not the root");
    CHECK(pg_bass_hit(BAR + MS(150), BAR, PPQ, BPM, 55, 7), "150 ms late is still inside");
    CHECK(pg_bass_hit(BAR - MS(150), BAR, PPQ, BPM, 55, 7), "150 ms early is inside");
    CHECK(!pg_bass_hit(BAR + MS(160), BAR, PPQ, BPM, 55, 7), "160 ms late is out");
    CHECK(!pg_bass_hit(BAR + MS(300), BAR, PPQ, BPM, 55, 7), "300 ms late is out");
    CHECK(!pg_bass_hit(BAR / 2, BAR, PPQ, BPM, 55, 7), "beat 3 is out");
    CHECK(!pg_bass_hit(-100, BAR, PPQ, BPM, 55, 7), "the count-in never counts");
    CHECK(pg_bass_hit(0, BAR, PPQ, BPM, 55, 7), "tick 0 is beat 1 of the first bar");
    /* the window is symmetric over a sweep of ticks around beat 1 at another tempo (92 BPM) */
    for (t = -400; t <= 400; t++) {
        int32_t off = pg_bar_off_ms(4 * (int32_t)BAR + t, BAR, PPQ, 92);
        int in = pg_bass_hit(4 * (int32_t)BAR + t, BAR, PPQ, 92, 0, 0);
        CHECK(in == (off >= -150 && off <= 150), "sweep t=%d off=%d in=%d", t, off, in);
    }
}

static void test_bass_goal(void)
{
    /* eight roots on beat 1 (G Em C D G Em C D), then misses: the layers join after 4 and 8 */
    static const uint32_t ROOT[8] = {7, 4, 0, 2, 7, 4, 0, 2};
    uint32_t hits = 0, bar;
    CHECK(pg_bass_mute(0) == 0x0E && pg_bass_mute(3) == 0x0E, "start: bass, harmony, melody muted (drums play): %#x", pg_bass_mute(0));
    for (bar = 0; bar < 8; bar++) {
        int32_t beat1 = (int32_t)(bar * BAR);
        CHECK(!pg_bass_hit(beat1 + MS(300), BAR, PPQ, BPM, 12u * 4u + ROOT[bar], ROOT[bar]), "bar %u: 300 ms late does not count", bar);
        CHECK(!pg_bass_hit(beat1, BAR, PPQ, BPM, 12u * 4u + ROOT[bar] + 1u, ROOT[bar]), "bar %u: the wrong note does not count", bar);
        if (pg_bass_hit(beat1 + MS(40), BAR, PPQ, BPM, 12u * 3u + ROOT[bar], ROOT[bar]))
            hits++;
        if (bar == 3)
            CHECK(hits == 4 && pg_bass_mute(hits) == 0x0A, "after 4 hits the chords join (mute %#x)", pg_bass_mute(hits));
        if (bar < 3)
            CHECK(pg_bass_mute(hits) == 0x0E, "bar %u: still drums only", bar);
    }
    CHECK(hits == 8 && pg_bass_mute(hits) == 0x02, "after 8 hits the melody joins; the bass stays muted (mute %#x)", pg_bass_mute(hits));
    CHECK(pg_bass_mute(100) == 0x02, "the bass layer is muted throughout");
}

static void test_mood(void)
{
    /* the keys of the three songs: G (7), F (5), D (2); the moved pitch classes, and nothing else */
    static const struct { uint32_t root; uint32_t from[2], to[2]; const char *name; } K[3] = {
        {7, {11, 4}, {10, 3}, "G (Happy Birthday): B->Bb, E->Eb"},
        {5, {9, 2}, {8, 1}, "F (Saints): A->Ab, D->Db"},
        {2, {6, 11}, {5, 10}, "D (Oh! Susanna): F#->F, B->Bb"}};
    uint32_t k, pc, oct;
    for (k = 0; k < 3; k++)
        for (oct = 2; oct <= 7; oct++)
            for (pc = 0; pc < 12; pc++) {
                uint32_t n = 12u * oct + pc, want = n;
                if (pc == K[k].from[0])
                    want = n - 1u;
                if (pc == K[k].from[1])
                    want = n - 1u;
                CHECK(pg_mood_note(n, K[k].root, 0) == n, "%s: MAJOR leaves note %u alone", K[k].name, n);
                CHECK(pg_mood_note(n, K[k].root, 1) == want, "%s: MINOR note %u -> %u (want %u)", K[k].name, n, pg_mood_note(n, K[k].root, 1), want);
                if (pc == K[k].from[0] || pc == K[k].from[1])
                    CHECK(pg_mood_note(n, K[k].root, 1) % 12u == (pc == K[k].from[0] ? K[k].to[0] : K[k].to[1]), "%s: pc %u lands on the lowered pc", K[k].name, pc);
            }
    /* the V chord stays major: in G the D chord (D F# A) has no 3rd or 6th of G, so it is unchanged; the I chord G B D -> G Bb D (Gm) */
    CHECK(pg_mood_note(62, 7, 1) == 62 && pg_mood_note(66, 7, 1) == 66 && pg_mood_note(69, 7, 1) == 69, "D F# A (V) unchanged in G");
    CHECK(pg_mood_note(67, 7, 1) == 67 && pg_mood_note(71, 7, 1) == 70 && pg_mood_note(74, 7, 1) == 74, "G B D -> G Bb D (a minor tonic)");
}

static void test_mood_raise(void)       /* M14: mood 2, a minor song in MAJOR: its b3, b6 and b7 (3, 8, 10 above the tonic) one semitone up, nothing else */
{
    uint32_t root, oct, pc;
    for (root = 0; root < 12; root++)
        for (oct = 2; oct <= 7; oct++)
            for (pc = 0; pc < 12; pc++) {
                uint32_t n = 12u * oct + pc, d = (pc + 12u - root) % 12u, want = (d == 3u || d == 8u || d == 10u) ? n + 1u : n;
                CHECK(pg_mood_note(n, root, 2) == want, "mood 2, root %u: note %u -> %u (want %u)", root, n, pg_mood_note(n, root, 2), want);
                CHECK(pg_mood_note(n, root, 0) == n, "mood 0 leaves note %u alone", n);
            }
    /* A minor (root 9): A C E (i) -> A C# E (A major); F (bVI) -> F#; G (bVII) -> G#; the 5th, the tonic and the 2nd, 4th stay */
    CHECK(pg_mood_note(60, 9, 2) == 61 && pg_mood_note(65, 9, 2) == 66 && pg_mood_note(67, 9, 2) == 68, "A minor: C F G -> C# F# G#");
    CHECK(pg_mood_note(69, 9, 2) == 69 && pg_mood_note(64, 9, 2) == 64 && pg_mood_note(71, 9, 2) == 71 && pg_mood_note(62, 9, 2) == 62, "A E B D stay");
}

static void test_mood_goal(void)
{
    struct pg_mg g = {0, 0};
    uint32_t i;
    /* MINOR, three bars, back to MAJOR: no goal (listened less than 4 bars); the state starts over */
    CHECK(!pg_mg_mood(&g, 1) && g.st == MG_MINOR, "MINOR sounds");
    for (i = 0; i < 3; i++)
        pg_mg_bar(&g, 1);
    CHECK(!pg_mg_mood(&g, 0) && g.st == MG_MAJOR, "back after 3 bars: no goal (bars %u)", g.bars);
    /* MINOR, four bars (a bar line while MAJOR sounds counts nothing), back: the goal, once */
    CHECK(!pg_mg_mood(&g, 1), "MINOR again");
    pg_mg_bar(&g, 0);                      /* (a stray bar line with MAJOR: not counted) */
    for (i = 0; i < 4; i++)
        pg_mg_bar(&g, 1);
    CHECK(g.bars == 4, "4 bars counted (%u)", g.bars);
    CHECK(pg_mg_mood(&g, 0) == 1 && g.st == MG_DONE, "back to MAJOR after 4 bars: the goal");
    CHECK(pg_mg_mood(&g, 1) == 0 && pg_mg_mood(&g, 0) == 0 && g.st == MG_DONE, "the goal fires once");
}

static void test_gaps(void)
{
    int32_t origin = 3 * (int32_t)BAR, t, gaps = 0, in_prev = 0;
    uint32_t bar;
    /* a 12-bar loop: the silent half-bars are in bars 2, 4, .. 12 (1-based), beats 3-4, and nowhere else */
    for (t = origin - 500; t < origin + 12 * (int32_t)BAR + 500; t += 10) {
        int in = pg_in_gap(t - origin, BAR);
        int32_t rel = t - origin;
        int want = rel >= 0 && rel < 12 * (int32_t)BAR && (rel / (int32_t)BAR) % 2 == 1 && rel % (int32_t)BAR >= (int32_t)BAR / 2;
        CHECK(in == want, "tick %d: in gap %d, want %d", t, in, want);
        if (in && !in_prev)
            gaps++;
        in_prev = in;
        if (rel >= 0 && rel / (int32_t)BAR >= 12)
            continue;
    }
    CHECK(gaps == 6 + 0 || gaps == 6, "six gaps in a 12-bar loop (%d)", gaps);
    for (bar = 0; bar < 12; bar++) {
        int32_t gs = pg_gap_start_in(origin, origin + (int32_t)(bar * BAR), origin + (int32_t)((bar + 1u) * BAR), BAR);
        CHECK((bar % 2 == 1) == (gs >= 0), "bar %u: a gap starts in it only if it is even-numbered (gs %d)", bar + 1u, gs);
        if (gs >= 0)
            CHECK(gs == origin + (int32_t)(bar * BAR + BAR / 2), "the gap starts on beat 3 (%d)", gs);
    }
    CHECK(pg_gap_start_in(origin, origin + (int32_t)BAR + 100, origin + (int32_t)BAR + 150, BAR) == -1, "a block that does not hold the start finds none");
    CHECK(pg_gap_start_in(origin, origin + (int32_t)(BAR + BAR / 2) - 5, origin + (int32_t)(BAR + BAR / 2) + 5, BAR) == origin + (int32_t)(BAR + BAR / 2),
          "a block across the start finds it");
}

static void test_gap_goal(void)
{
    struct pg_gg g = {0, 0, 0, 0};
    uint32_t gap, filled_events = 0;
    CHECK(pg_gg_press(&g) == 0 && g.filled == 0, "a press outside a gap fills nothing");
    for (gap = 0; gap < 6; gap++) {
        pg_gg_step(&g, 0);
        CHECK(pg_gg_press(&g) == 0, "gap %u: before it opens, nothing", gap);
        pg_gg_step(&g, 1);
        pg_gg_step(&g, 1);
        if (gap == 1)                      /* this gap stays empty */
            goto closed;
        filled_events += (uint32_t)pg_gg_press(&g);
        CHECK(pg_gg_press(&g) == 0, "gap %u: a second note in it adds nothing", gap);
    closed:
        pg_gg_step(&g, 0);
    }
    CHECK(g.gaps == 6, "six gaps went by (%u)", g.gaps);
    CHECK(g.filled == 5 && filled_events == 5, "five of the six were filled (%u): the empty one does not count", g.filled);
    CHECK(g.filled >= PG_GAPS_GOAL, "the goal of %u is reached", PG_GAPS_GOAL);
}

/* M16: THE CIRCLE OF FIFTHS: the one note that changes at each notch, all 12 keys, both ways; THE MAJOR/MINOR GAME's pick */
static void test_fifths(void)
{
    static const char *const UP[12] = {"F -> F#", "C -> C#", "G -> G#", "D -> D#", "A -> A#", "E -> E#", "B -> B#", "Gb -> G", "Db -> D", "Ab -> A", "Eb -> E", "Bb -> B"};
    static const char *const DOWN[12] = {"B -> Bb", "F# -> F", "C# -> C", "G# -> G", "D# -> D", "A# -> A", "E# -> E", "C -> Cb", "G -> Gb", "D -> Db", "A -> Ab", "E -> Eb"};
    uint32_t c, h = 0, n = 0, i, run = 1, worst = 1, last = 9;
    int dir;
    for (c = 0; c < 12u; c++)
        for (dir = -1; dir <= 1; dir += 2) {
            char was[4], now[4], t[16];
            uint32_t pc = pg_fifth_change(c, dir, was, now), a = pg_fifth_mask(c), b = pg_fifth_mask(c + (dir > 0 ? 1u : 11u)), gone = a & ~b, come = b & ~a;
            snprintf(t, sizeof t, "%s -> %s", was, now);
            CHECK(gone && !(gone & (gone - 1u)) && come == 1u << pc, "key %u dir %d: one note changes (%03x -> %03x)", c, dir, gone, come);
            CHECK(gone == 1u << ((pc + (dir > 0 ? 11u : 1u)) % 12u), "key %u dir %d: it moves a semitone %s", c, dir, dir > 0 ? "up" : "down");
            CHECK(!strcmp(t, dir > 0 ? UP[c] : DOWN[c]), "key %u dir %d: %s, wanted %s", c, dir, t, dir > 0 ? UP[c] : DOWN[c]);
            printf("  %-2s %s: %s\n", pg_fifth_key(c), dir > 0 ? "clockwise        " : "counter-clockwise", t);
        }
    for (i = 0; i < 100000u; i++) {
        uint32_t m = pg_game_pick((i * 2654435761u) >> 13, h, n);
        run = m == last ? run + 1u : 1u;
        worst = run > worst ? run : worst;
        last = m;
        h = h << 1 | m;
        n += n < 8u;
    }
    for (i = 0, h = 0, n = 0, run = 0; i < 20u; i++) {   /* a source stuck on one value */
        uint32_t m = pg_game_pick(1u, h, n);
        run = m ? run + 1u : 0u;
        CHECK(run <= 3u, "never the same answer 4 times in a row");
        h = h << 1 | m;
        n += n < 8u;
    }
    CHECK(worst == 3u, "the longest run of one answer is 3 (%u)", worst);
}

/* M17: THE MAJOR/MINOR GAME's examples: every chord type and scale in all 12 keys, every register and inversion; never the same example twice in a row */
static uint32_t t_rnd_s = 12345u;
static uint32_t t_rnd(void) { return t_rnd_s = t_rnd_s * 1664525u + 1013904223u, t_rnd_s ^ t_rnd_s >> 13; }
static uint32_t t_stuck(void) { return 0x00005550u; }

static void test_game(void)
{
    static const struct { uint32_t level, minor, type, mask; const char *name, *said; } T[] = {
        {GL_CHORDS, 0, 0, 0x091, "major", " major"}, {GL_CHORDS, 1, 0, 0x089, "minor", " minor"},
        {GL_INVERSIONS, 0, 0, 0x091, "major inv", " major"}, {GL_INVERSIONS, 1, 0, 0x089, "minor inv", " minor"},
        {GL_BROKEN, 0, 0, 0x091, "broken major", " major"}, {GL_BROKEN, 1, 0, 0x089, "broken minor", " minor"},
        {GL_SEVENTHS, 0, 0, 0x891, "maj7", " major 7"}, {GL_SEVENTHS, 0, 1, 0x491, "7", "7"}, {GL_SEVENTHS, 1, 0, 0x489, "m7", " minor 7"},
        {GL_SEVENTHS_INV, 0, 0, 0x891, "maj7 inv", " major 7"}, {GL_SEVENTHS_INV, 0, 1, 0x491, "7 inv", "7"}, {GL_SEVENTHS_INV, 1, 0, 0x489, "m7 inv", " minor 7"},
        {GL_COLOUR, 0, 0, 0x291, "6", " 6"}, {GL_COLOUR, 0, 1, 0x095, "add9", " add9"}, {GL_COLOUR, 0, 2, 0x895, "maj9", " major 9"},
        {GL_COLOUR, 1, 0, 0x289, "m6", " minor 6"}, {GL_COLOUR, 1, 1, 0x08D, "m(add9)", " minor add9"}, {GL_COLOUR, 1, 2, 0x48D, "m9", " minor 9"},
        {GL_SCALES, 0, 0, 0xAB5, "major scale", " major scale"}, {GL_SCALES, 1, 0, 0x5AD, "natural minor scale", " minor scale"}};
    uint32_t i, root, k, v, lowest = 127, highest = 0;
    for (i = 0; i < sizeof T / sizeof T[0]; i++) {
        uint32_t pats = 0, invs = 0;
        for (root = 0; root < 12u; root++)
            for (v = 0; v < 600u; v++) {
                struct pg_ex x = {0};
                uint32_t got = 0, lo = 127, hi = 0, starts = 0;
                char name[24], how[28], want[24];
                x.level = (uint8_t)T[i].level, x.minor = (uint8_t)T[i].minor, x.type = (uint8_t)T[i].type, x.root = (uint8_t)root;
                pg_ex_notes(&x, t_rnd(), v & 1u);
                CHECK(x.n >= 3u && x.n <= PG_EX_NOTES && !(x.join & 1u) && x.join < 1u << x.n, "%s: %u notes, join %x", T[i].name, x.n, x.join);
                for (k = 0; k < x.n; k++) {
                    got |= 1u << ((x.note[k] + 120u - root) % 12u);
                    lo = x.note[k] < lo ? x.note[k] : lo;
                    hi = x.note[k] > hi ? x.note[k] : hi;
                    starts += !(x.join >> k & 1u);
                }
                CHECK(got == T[i].mask, "%s in key %u: notes %03x, wanted %03x", T[i].name, root, got, T[i].mask);
                lowest = lo < lowest ? lo : lowest;
                highest = hi > highest ? hi : highest;
                pats |= 1u << x.pat;
                invs |= 1u << x.inv;
                pg_ex_name(&x, name, how);
                snprintf(want, sizeof want, "%s%s", pg_root_name(root), T[i].said);
                CHECK(!strcmp(name, want), "the name '%s', wanted '%s'", name, want);
                CHECK(!how[0] == (x.level == GL_SCALES || (!x.inv && x.pat == GP_BLOCK)) && strlen(how) < 28u, "%s: how '%s'", name, how);
                if (x.level != GL_SCALES) {   /* the lowest note is the chord tone the inversion says */
                    uint8_t iv[8];
                    pg_chord_type(x.level, x.minor, x.type, iv);
                    CHECK(lo % 12u == (root + iv[x.inv]) % 12u, "%s inversion %u: the bass is %u", name, x.inv, lo % 12u);
                }
                if (x.pat == GP_BLOCK)
                    CHECK(starts == 1u, "%s: block", name);
                else if (x.pat == GP_UP || x.pat == GP_DOWN) {
                    CHECK(starts == x.n, "%s: one at a time", name);
                    for (k = 1; x.level != GL_SCALES && k < x.n; k++)
                        CHECK(x.pat == GP_UP ? x.note[k] > x.note[k - 1u] : x.note[k] < x.note[k - 1u], "%s: arpeggio order", name);
                } else if (x.pat == GP_21)
                    CHECK(starts == 2u && !(x.join >> (x.n - 1u) & 1u) && x.note[x.n - 1u] == hi, "%s: 2 + 1", name);
                else if (x.pat == GP_12)
                    CHECK(starts == 2u && !(x.join >> 1 & 1u) && x.note[0] == lo, "%s: 1 + 2", name);
                else {
                    CHECK(starts == x.n && !(x.n & 1u) && x.note[0] == lo, "%s: Alberti", name);
                    for (k = 1; k < x.n; k += 2u)
                        CHECK(x.note[k] == hi && (k + 1u >= x.n || (x.note[k + 1u] > x.note[k - 1u] && x.note[k + 1u] < hi)), "%s: Alberti: low, top, middle, top", name);
                }
                if (!(v & 1u)) {              /* levels 1..7 */
                    if (x.level == GL_CHORDS)
                        CHECK(x.pat == GP_BLOCK && !x.inv && x.n == 3u && x.note[0] % 12u == root && x.note[0] >= 55 && x.note[0] <= 66, "level 1: block, root position, middle");
                    if (x.level == GL_INVERSIONS || x.level == GL_SEVENTHS)
                        CHECK(x.pat == GP_BLOCK, "levels 2 and 4: block");
                    if (x.level == GL_SEVENTHS)
                        CHECK(!x.inv, "level 4: root position");
                    if (x.level == GL_BROKEN)
                        CHECK(x.pat != GP_BLOCK, "level 3: broken");
                    if (x.level == GL_COLOUR)
                        CHECK(hi - lo >= 12u && hi - lo <= 29u, "colour: the wider voicing (%u, %s)", hi - lo, name);
                    if (x.level == GL_SCALES)
                        CHECK((x.n == 8u || x.n == 15u) && x.note[0] % 12u == root && hi - x.note[0] == 12u, "scale: one octave up (and back)");
                }
            }
        if (T[i].level == GL_INVERSIONS)
            CHECK(invs == 7u, "level 2: root, 1st, 2nd (%x)", invs);
        if (T[i].level == GL_BROKEN)
            CHECK(pats == (1u << GP_UP | 1u << GP_DOWN | 1u << GP_21 | 1u << GP_12 | 1u << GP_ALBERTI) && invs == 7u, "level 3: every pattern (%x)", pats);
        if (T[i].level == GL_SEVENTHS_INV || T[i].level == GL_COLOUR)
            CHECK(pats == 0x3Fu && invs >= 7u, "levels 5 and 6: block and every pattern (%x, %x)", pats, invs);
    }
    printf("  game examples: %u chord types and scales x 12 roots, notes %u..%u\n", i, lowest, highest);
    CHECK(lowest >= 31u && highest <= 97u, "inside M17's voice range 31..97 (%u..%u)", lowest, highest);
    for (v = 0; v < GL_N; v++) {
        uint32_t prev = 0xFFFFFFFFu, h = 0, n = 0, run = 0, last = 9, levels = 0;
        for (i = 0; i < 20000u; i++) {
            struct pg_ex x;
            uint32_t m = pg_game_pick(t_rnd(), h, n), id = pg_ex_new(&x, v, m, prev, t_rnd);
            CHECK((id & 15u) != (prev & 15u), "level %u: the same root twice in a row (%x)", v + 1u, id);
            CHECK(v == GL_EVERY || x.level == v, "level %u plays its own", v + 1u);
            levels |= 1u << x.level;
            run = m == last ? run + 1u : 1u;
            CHECK(run <= 3u, "the same answer at most 3 times");
            last = m, h = h << 1 | m, n += n < 8u, prev = id;
        }
        CHECK(v < GL_EVERY || levels == 127u, "EVERYTHING uses levels 1..7 (%x)", levels);
        for (i = 0, prev = 0xFFFFFFFFu; i < 50u; i++) {   /* a source stuck on one value */
            struct pg_ex x;
            uint32_t id = pg_ex_new(&x, v, 0, prev, t_stuck);
            CHECK((id & 15u) != (prev & 15u), "stuck source, level %u: no repeat", v + 1u);
            prev = id;
        }
    }
}

/* M17: THE CIRCLE OF FIFTHS: the 24 keys in wheel order, their sharps and flats, the note that blinks at every ALGO step, the jumps' targets */
/* M18: THE CIRCLE OF FIFTHS: voice leading, K2's skip, SHARPS & FLATS' rings, staff and octave */
static uint32_t move(const uint8_t *a, const uint8_t *b)
{
    uint32_t i, c = 0;
    for (i = 0; i < 3u; i++)
        c += a[i] > b[i] ? (uint32_t)(a[i] - b[i]) : (uint32_t)(b[i] - a[i]);
    return c;
}

static void test_circle18(void)
{
    static const uint8_t PR[4] = {0, 3, 4, 0};
    uint32_t k, i, mode, worst = 0;
    int32_t j, d;
    for (k = 0; k < PG_KEYS24; k++)
        for (mode = 0; mode < 2u; mode++) {   /* CHORDS OF THE KEY's seven; KEY CHANGES: runs of four with jumps */
            uint32_t key = k;
            uint8_t v[3], was[3] = {0, 0, 0}, root[3];
            for (i = 0; i < (mode ? 48u : 8u); i++) {
                uint32_t third, fifth, r, pcs, got, n;
                if (mode && i && !(i & 3u))
                    key = pg_cf_land(key, (int32_t)(i / 4u) % 6 + 1, i / 4u % 3u);
                r = pg_cf_chord(key, mode ? PR[i & 3u] : i % 7u, &third, &fifth);
                pg_voice_root(r, third, fifth, root);
                if (i)
                    pg_voice_lead(was, r, third, fifth, v);
                else
                    pg_voice_root(r, third, fifth, v);
                pcs = 1u << r | 1u << (r + third) % 12u | 1u << (r + fifth) % 12u;
                for (n = 0, got = 0; n < 3u; n++) {
                    got |= 1u << v[n] % 12u;
                    CHECK(v[n] >= PG_KEY_LO && v[n] <= PG_KEY_HI, "key %u chord %u: note %u off the keys", k, i, v[n]);
                }
                CHECK(got == pcs && v[0] < v[1] && v[1] < v[2] && v[2] - v[0] < 12, "key %u chord %u: not the triad in close position", k, i);
                if (i) {
                    CHECK(move(was, v) <= move(was, root), "key %u chord %u: a bigger move (%u) than root position's (%u)", k, i, move(was, v), move(was, root));
                    worst = move(was, v) > worst ? move(was, v) : worst;
                } else {
                    CHECK(v[0] % 12u == r && v[0] >= 55 && v[0] <= 66, "key %u: the first chord in root position, middle", k);
                }
                memcpy(was, v, 3);
            }
        }
    printf("  the circle's voice leading: the largest move %u semitones in all\n", worst);
    for (j = -6; j <= 6; j++)
        for (d = -14; d <= 14; d++) {
            int32_t maj = pg_cf_jump(j ? j : 1, d, 0), min = pg_cf_jump(j, d, 1), want = j + d;
            CHECK(maj && maj >= -6 && maj <= 6, "K2 with MAJOR: %d + %d -> %d", j, d, maj);
            CHECK(min == (want < -6 ? -6 : want > 6 ? 6 : want), "K2 with a minor landing: %d + %d -> %d", j, d, min);
        }
    CHECK(pg_cf_jump(1, -1, 0) == -1 && pg_cf_jump(-1, 1, 0) == 1 && pg_cf_jump(1, -1, 1) == 0 && pg_cf_jump(1, 2, 0) == 3, "K2 skips 0 with MAJOR only");
    CHECK(pg_cf_ring(1, 1, 0) == 2 && pg_cf_ring(0, 1, 1) == 3 && pg_cf_ring(0, -1, 0) == 22 && pg_cf_ring(22, 1, 0) == 0 && pg_cf_ring(3, 0, 1) == 3, "K2 / K3: Am +1 -> G, C +1 -> Em, wrapping");
    for (k = 0; k < PG_KEYS24; k++) {
        int32_t s = pg_cf_sig(k), n = s < 0 ? -s : s, a;
        uint32_t home = pg_cf_home(k), m = pg_cf_octave(k), cnt = 0, bit;
        for (a = 0; a < n; a++) {             /* each accidental on its own line or space: the letter and the octave */
            static const char *const SH[7] = {"F5", "C5", "G5", "D5", "A4", "E5", "B4"}, *const FL[7] = {"B4", "E5", "A4", "D5", "G4", "C5", "F4"};
            uint32_t pos = pg_cf_staff(s, (uint32_t)a);
            char got[3] = {"EFGABCD"[pos % 7u], (char)('4' + (pos + 2u) / 7u), 0}, acc[3];
            pg_cf_acc(s, (uint32_t)a, acc);
            CHECK(!strcmp(got, (s > 0 ? SH : FL)[a]) && got[0] == acc[0], "key %u accidental %d: on %s", k, a, got);
        }
        for (bit = 0; bit < 27u; bit++)
            cnt += m >> bit & 1u;
        CHECK(cnt == 8u && m < 1u << 27 && home >= PG_KEY_LO && home < PG_KEY_LO + 12u && home % 12u == pg_cf_tonic(k) && (m >> (home - PG_KEY_LO) & 1u) &&
              (m >> (home + 12u - PG_KEY_LO) & 1u) && !(m & ((1u << (home - PG_KEY_LO)) - 1u)) && !(m >> (home + 13u - PG_KEY_LO)),
              "key %u: one octave home to home at the lowest home note (%07x)", k, m);
        for (bit = 0; bit < 27u; bit++)
            if (m >> bit & 1u)
                CHECK(pg_fifth_mask(k / 2u) >> ((PG_KEY_LO + bit) % 12u) & 1u, "key %u: key %u is in the scale", k, bit);
    }
}

/* M18: BASS LAB's hit lights, at 100 BPM (ticks: 800 a second at 480 a beat): quarter notes, and sixteenths where the window shrinks */
#define TMS(ms) ((int32_t)(ms) * 8 / 10)
static void take(const int32_t *notes, uint32_t nn, const int32_t *press, uint32_t np, uint32_t *green, uint32_t *red, uint32_t *ignored)
{
    struct pg_hits s = {-PG_NONE, -PG_NONE};
    int32_t ms;
    uint32_t p = 0, i;
    *green = *red = *ignored = 0;
    for (ms = 0; ms < 8000; ms++) {
        int32_t h = TMS(ms), a0 = -PG_NONE, a1 = -PG_NONE, at;
        for (i = 0; i < nn; i++) {
            if (TMS(notes[i]) <= h)
                a0 = TMS(notes[i]);
            else if (a1 == -PG_NONE)
                a1 = TMS(notes[i]);
        }
        *red += pg_hit_frame(&s, h, a0, a1, TMS(100)) != -PG_NONE;
        while (p < np && press[p] == ms) {
            int r = pg_hit_press(&s, h, a0, a1, TMS(100), &at);
            *green += r > 0, *red += r < 0, *ignored += !r;
            p++;
        }
    }
}

static void test_hits(void)
{
    static const int32_t Q[6] = {1000, 1600, 2200, 2800, 3400, 4000}, E[4] = {1000, 1150, 1300, 1450};
    int32_t pr[8];
    uint32_t g, r, ig, k;
    static const int32_t OFF[3] = {0, 90, -90};
    for (k = 0; k < 3u; k++) {
        uint32_t i;
        for (i = 0; i < 6u; i++)
            pr[i] = Q[i] + OFF[k];
        take(Q, 6, pr, 6, &g, &r, &ig);
        CHECK(g == 6u && !r && !ig, "%+d ms: %u green %u red", OFF[k], g, r);
    }
    for (k = 0; k < 2u; k++) {
        int32_t off = k ? -130 : 130;
        pr[0] = 1600 + off;
        take(Q + 1, 1, pr, 1, &g, &r, &ig);
        CHECK(!g && r == 2u, "%+d ms: red for the press, red for the note: %u green %u red", off, g, r);
    }
    pr[0] = 1000, pr[1] = 2200;                     /* a skipped note */
    take(Q, 3, pr, 2, &g, &r, &ig);
    CHECK(g == 2u && r == 1u, "a skipped note: %u green %u red", g, r);
    pr[0] = 1000, pr[1] = 1300, pr[2] = 1600;        /* a press between notes */
    take(Q, 2, pr, 3, &g, &r, &ig);
    CHECK(g == 2u && r == 1u, "a press between: %u green %u red", g, r);
    pr[0] = 980, pr[1] = 1040, pr[2] = 1600;         /* a second press in the window: ignored */
    take(Q, 2, pr, 3, &g, &r, &ig);
    CHECK(g == 2u && !r && ig == 1u, "a double press: %u green %u red %u ignored", g, r, ig);
    CHECK(pg_hit_win(0, TMS(150), TMS(100)) == TMS(150) * 45 / 100, "the window is 45 %% of a short gap");
    pr[0] = 1000 + 60, pr[1] = 1150 - 60, pr[2] = 1300, pr[3] = 1450 + 60;   /* sixteenths: 67 ms each side */
    take(E, 4, pr, 4, &g, &r, &ig);
    CHECK(g == 4u && !r, "sixteenths at +-60 ms: %u green %u red", g, r);
    pr[0] = 1075;
    take(E, 2, pr, 1, &g, &r, &ig);
    CHECK(!g && r == 3u, "between two sixteenths: %u green %u red", g, r);
    for (g = 100; g < 2000u; g++)
        CHECK(2 * pg_hit_win(0, (int32_t)g, TMS(100)) < (int32_t)g, "two windows never meet (%u)", g);
}

static void test_circle24(void)
{
    static const char *const ORDER = "C Am G Em D Bm A F#m E C#m B G#m F# Ebm Db Bbm Ab Fm Eb Cm Bb Gm F Dm ";
    static const char *const SIG[12] = {"", "F#", "F# C#", "F# C# G#", "F# C# G# D#", "F# C# G# D# A#", "F# C# G# D# A# E#", "Bb Eb Ab Db Gb", "Bb Eb Ab Db", "Bb Eb Ab", "Bb Eb", "Bb"};
    static const uint8_t CW[12] = {6, 1, 8, 3, 10, 5, 0, 7, 2, 9, 4, 11};   /* position c -> c + 1: the pitch class that is new */
    char all[128] = "", n[5], t[64];
    uint32_t k, i;
    for (k = 0; k < PG_KEYS24; k++) {
        int32_t s = pg_cf_sig(k), m = s < 0 ? -s : s;
        uint32_t mask = 0;
        pg_cf_name(k, n);
        strcat(all, n), strcat(all, " ");
        t[0] = 0;
        for (i = 0; i < (uint32_t)m; i++) {
            char a[3];
            pg_cf_acc(s, i, a);
            if (i)
                strcat(t, " ");
            strcat(t, a);
        }
        CHECK(!strcmp(t, SIG[k / 2u]), "%s: '%s', wanted '%s'", n, t, SIG[k / 2u]);
        for (i = 0; i < 7u; i++) {        /* the signature's notes are in the key's scale */
            uint32_t third, fifth;
            mask |= 1u << pg_cf_chord(k, i, &third, &fifth);
        }
        CHECK(mask == pg_fifth_mask(k / 2u), "%s: its seven chords are its scale", n);
        CHECK(pg_cf_tonic(k) == (k & 1u ? (pg_cf_tonic(k - 1u) + 9u) % 12u : k / 2u * 7u % 12u), "%s: the tonic", n);
        printf("  %-3s %s %d: %s\n", n, s < 0 ? "flats " : "sharps", m, t);
    }
    CHECK(!strcmp(all, ORDER), "the order: %s", all);
    for (k = 0; k < PG_KEYS24; k++) {
        uint32_t up = (k + 1u) % PG_KEYS24, dn = (k + PG_KEYS24 - 1u) % PG_KEYS24;
        uint32_t want_up = k & 1u ? CW[k / 2u] : 12u, want_dn = k & 1u ? 12u : 12u;
        if (!(k & 1u)) {                  /* back from a major key to the minor before it: one notch counter-clockwise: the raised note is lowered again */
            uint32_t c = k / 2u, p;
            for (p = 0; p < 12u; p++)
                if ((pg_fifth_mask((c + 11u) % 12u) & ~pg_fifth_mask(c)) >> p & 1u)
                    want_dn = p;
        }
        CHECK(pg_cf_blink(k, up) == want_up, "ALGO up from %u: blinks %u, wanted %u", k, pg_cf_blink(k, up), want_up);
        CHECK(pg_cf_blink(k, dn) == want_dn, "ALGO down from %u: blinks %u, wanted %u", k, pg_cf_blink(k, dn), want_dn);
    }
    CHECK(pg_cf_blink(1, 2) == 6u && pg_cf_blink(0, 23) == 10u, "Am -> G: F#; C -> Dm: Bb");
    {
        static const struct { uint32_t k; int32_t j; uint32_t land; const char *to; } L[] = {
            {0, 1, 0, "G"}, {0, -1, 0, "F"}, {0, 6, 0, "F#"}, {0, -6, 0, "F#"}, {0, 0, 1, "Am"}, {0, 0, 2, "Cm"}, {0, -3, 2, "Ebm"}, {0, -3, 0, "Eb"},
            {0, 2, 1, "Bm"}, {1, 0, 1, "C"}, {1, 0, 2, "A"}, {22, 1, 0, "C"}, {4, 0, 2, "Dm"}};
        for (i = 0; i < sizeof L / sizeof L[0]; i++) {
            uint32_t to = pg_cf_land(L[i].k, L[i].j, L[i].land);
            pg_cf_name(to, n);
            CHECK(!strcmp(n, L[i].to), "land %u %d %u: %s, wanted %s", L[i].k, L[i].j, L[i].land, n, L[i].to);
        }
        for (k = 0; k < PG_KEYS24; k++) {
            int32_t j;
            for (j = -6; j <= 6; j++) {
                uint32_t maj = pg_cf_land(k, j, 0), rel = pg_cf_land(k, j, 1), par = pg_cf_land(k, j, 2), at = (uint32_t)((int32_t)(k / 2u) + j + 12) % 12u;
                if (!(k & 1u))
                    CHECK(maj == at * 2u && rel == at * 2u + 1u && (par & 1u) && pg_cf_tonic(par) == pg_cf_tonic(maj), "the targets from major %u by %d", k, j);
                else                      /* from a minor key: back to major */
                    CHECK(maj == at * 2u && rel == maj && !(par & 1u) && par == (at + 3u) % 12u * 2u && pg_cf_tonic(k) == pg_cf_tonic(pg_cf_land(k, 0, 2)),
                          "the targets from minor %u by %d", k, j);
            }
        }
    }
}

/* 1.0.1: THE CIRCLE OF FIFTHS: the jumps bounce between the rings (the plan's examples); KEY CHANGES' chords stay a notch from the key; RELATIVE MINOR's
 * sixteen chords; and everything drawn in the wheel's margins and banner fits (the firmware's own font widths) */
typedef struct {
    uint8_t h, pad, first, last;
    const uint8_t *adv, *bw;
    const uint16_t *off;
    const uint8_t *data;
} felucca_font_t;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#pragma GCC diagnostic ignored "-Wunused-variable"
#include "felucca_font.h"
#pragma GCC diagnostic pop
static int32_t fw(const felucca_font_t *f, const char *s)
{
    int32_t w = 0;
    for (; *s; s++)
        w += (uint8_t)*s >= f->first && (uint8_t)*s <= f->last ? f->adv[(uint8_t)*s - f->first] : 0;
    return w;
}
static void chain(uint32_t k, int32_t jump, uint32_t land, const char *want)
{
    char all[64] = "", n[5];
    uint32_t i, steps = 1;
    const char *p;
    for (p = want; *p; p++)
        steps += *p == ' ';
    for (i = 0; i < steps; i++) {
        pg_cf_name(k, n);
        if (i)
            strcat(all, " ");
        strcat(all, n);
        k = pg_cf_land(k, jump, land);
    }
    CHECK(!strcmp(all, want), "jump %d land %u: %s, wanted %s", jump, land, all, want);
}
static void test_circle101(void)
{
    static const uint8_t PR[4] = {0, 3, 4, 0};
    uint32_t k, i, third, fifth, deg;
    int32_t j, widest = 0, tallest = 0;
    chain(0, 0, 1, "C Am C Am");
    chain(0, 0, 2, "C Cm C");
    chain(0, 1, 1, "C Em D F#m");        /* (the plan's example reads "... D Bm": its own rule gives F#m; decisions-1.0.1 R-02) */
    chain(0, 1, 2, "C Gm D Am");
    chain(0, -2, 0, "C Bb Ab");
    chain(1, 0, 1, "Am C Am");           /* from a minor key chosen with ALGO */
    chain(1, 0, 2, "Am A Am");
    chain(1, 1, 1, "Am G Bm");
    chain(1, 1, 2, "Am E Bm");
    chain(1, 2, 0, "Am D E");
    for (k = 0; k < PG_KEYS24; k++)
        for (i = 0; i < 4u; i++) {       /* KEY CHANGES: no chord more than a notch from the key's position */
            uint32_t r = pg_cf_chord(k, PR[i], &third, &fifth), pos = (third == 3u ? r + 3u : r) * 7u % 12u, d = (pos + 12u - k / 2u) % 12u;
            CHECK(fifth == 7u && (d <= 1u || d == 11u), "KEY CHANGES key %u chord %u: %u notches away", k, i, d);
            CHECK(!(k & 1u) || third == 3u, "a minor key's i iv v: minor chords (natural v)");
        }
    for (k = 0; k < PG_KEYS24; k += 2u) {
        char got[96] = "", n[8], num[4];
        for (i = 0; i < 16u; i++) {
            uint32_t r = pg_cf_rel(k, i, &third, &fifth, &deg);
            pg_cf_chord_name(k | i >> 3, deg, third, fifth, n);
            if (k == 12u && i == 4u)
                CHECK(!strcmp(n, "C#"), "1.0.2: F# major's V is spelled from the key: %s", n);
            if (k == 12u && i == 6u)
                CHECK(!strcmp(n, "E#dim"), "1.0.2: F# major's vii: %s", n);
            pg_cf_numeral(deg, third, num);
            strcat(got, num), strcat(got, fifth == 6u ? "o " : " ");
            CHECK(PG_CF_NAME_X + fw(&FONT_XS, n) < PG_CF_NUM_X && PG_CF_NUM_X + fw(&FONT_XS, num) + (fifth == 6u ? 5 : 0) <= PG_CF_SIDE_W - 1,
                  "key %u row %u (%s %s) does not fit the margin", k, i, n, num);
            if (i == 7u || i == 15u)
                CHECK(r == pg_cf_tonic(k + (i > 7u)), "key %u: each side ends at home", k);
        }
        CHECK(!strcmp(got, "I ii iii IV V vi viio I i iio III iv v VI VII i "), "key %u: RELATIVE MINOR's chords: %s", k, got);
    }
    CHECK(13 + 8 * PG_CF_ROW <= 117, "the columns fit 117 px");
    for (k = 0; k < PG_KEYS24; k++)
        for (j = -6; j <= 6; j++) {
            uint32_t land;
            for (land = 0; land < 3u; land++) {
                uint32_t to, n, gap;
                char sh[12], t[16], a[5], b[5], v[16];
                const char *ln[8];
                int32_t h = 0;
                if (!j && !land)
                    continue;            /* K2 skips 0 with MAJOR */
                to = pg_cf_land(k, j, land);
                n = pg_cf_feel(k, to, j, sh, ln, &gap);
                CHECK(n >= 2u && n <= 8u, "feel %u %d %u: %u lines", k, j, land, n);
                for (i = 0; i < n; i++) {
                    int32_t w = fw(&FONT_XS, ln[i]);
                    widest = w > widest ? w : widest;
                    CHECK(w <= PG_CF_SIDE_W, "feel %u %d %u: \"%s\" is %d px", k, j, land, ln[i], (int)w);
                    h += 14 + (i && (gap >> i & 1u) ? 3 : 0);
                }
                tallest = h > tallest ? h : tallest;
                CHECK(h <= 117, "feel %u %d %u: %d px high", k, j, land, (int)h);
                pg_cf_name(k, a), pg_cf_name(to, b);
                snprintf(t, sizeof t, "%s -> %s", a, b);
                snprintf(v, sizeof v, "%+d", (int)j);
                CHECK(fw(&FONT_XS, t) <= PG_CF_SIDE_W && fw(&FONT_L, v) <= PG_CF_SIDE_W && fw(&FONT_S, "JUMP") <= PG_CF_SIDE_W, "left panel %s %s", t, v);
            }
        }
    {                                     /* the shared notes: computed from the two scales */
        char sh[12];
        const char *ln[8];
        uint32_t gap, n = pg_cf_feel(0, 2, 1, sh, ln, &gap);
        CHECK(n == 5u && !strcmp(ln[0], "Smooth") && !strcmp(ln[1], "Shares 6 of") && !strcmp(ln[3], "+: brighter,"), "C -> G: %s %s", ln[0], ln[1]);
        n = pg_cf_feel(0, pg_cf_land(0, 0, 2), 0, sh, ln, &gap);
        CHECK(n == 5u && !strcmp(ln[0], "Shares 4 of") && !strcmp(ln[2], "Same home"), "C -> Cm: %s %s", ln[0], ln[2]);
        n = pg_cf_feel(0, 1, 0, sh, ln, &gap);
        CHECK(n == 5u && !strcmp(ln[0], "Shares 7 of") && !strcmp(ln[4], "new home"), "C -> Am: %s", ln[0]);
    }
    {
        static const char *const B[8] = {"PLAY: hear the key's chords", "ALGO: change key", "PLAY: every chord of the key,", "then of its relative minor"};
        for (i = 0; i < 4u; i++)
            CHECK(fw(&FONT_S, B[i]) <= 236, "the banner \"%s\": %d px", B[i], (int)fw(&FONT_S, B[i]));
        CHECK(fw(&FONT_M, "K3: Change jump tonality") <= 240 && fw(&FONT_M, "K2: Change jump size") <= 240, "KEY CHANGES' banner");
    }
    printf("  1.0.1: the circle's margins: widest line %d px, tallest feel panel %d px\n", (int)widest, (int)tallest);
}

int main(void)
{
    test_window();
    test_bass_goal();
    test_mood();
    test_mood_raise();
    test_mood_goal();
    test_gaps();
    test_gap_goal();
    test_fifths();
    test_game();
    test_circle24();
    test_circle18();
    test_circle101();
    test_hits();
    if (fails) {
        printf("playground_test: %d FAILED\n", fails);
        return 1;
    }
    printf("playground_test: window, BASS goal, mood remap (3 songs x 6 octaves x 12 pitch classes), SAD goal, stop-time rule, GAP goal, the circle of fifths' notes, the game's pick and examples, the circle's 24 keys: ok\n");
    return 0;
}
