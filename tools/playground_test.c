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
    if (fails) {
        printf("playground_test: %d FAILED\n", fails);
        return 1;
    }
    printf("playground_test: window, BASS goal, mood remap (3 songs x 6 octaves x 12 pitch classes), SAD goal, stop-time rule, GAP goal, the circle of fifths' notes, the game's pick: ok\n");
    return 0;
}
