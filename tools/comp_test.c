/* SPDX-License-Identifier: GPL-3.0-or-later */
/* comp_test: COMPING LAB's tables and generator (M13: firmware/app/comp_patterns.h by tools/comp_patterns.py, gen.c) on the laptop under ASan + UBSan
 * (tools/comp_test.sh).
 *
 *   comp_test DIR    DIR holds bt01.fm1s, bt15.fm1s, bt20.fm1s, bt24.fm1s, bt03.fm1s (the five progressions, compiled by fm1song).
 *   1. every table string: its length (4 x steps), its letters, the drum rows, the tempo range, the texts
 *   2. the bass letters S and 7 (and T) in all 12 keys for a major, a minor and a dominant 7th chord: the 6th, the flat 7th, the minor / major 3rd
 *   3. every pattern x level x progression built (song_comp_use, song_restyle, song_build): the note-ons of the harmony layer sit exactly on the
 *      right-hand marks (x o g), the bass layer's on the left-hand letters with the right pitch, the drums on the groove's with the right drum;
 *      no crash, no fill; the layer is silent where the pattern has no such line
 * gen.c is included whole to reach its statics; song.c is linked. */
#include <stdio.h>
#include "playground.h"
#include <stdlib.h>
#include <string.h>

#include "../firmware/app/gen.c"

static int failures, checks;
#define CHECK(c, ...)                                                                                                \
    do {                                                                                                             \
        checks++;                                                                                                    \
        if (!(c)) {                                                                                                  \
            if (failures++ < 40) {                                                                                   \
                printf("FAIL: " __VA_ARGS__);                                                                        \
                printf("\n");                                                                                        \
            }                                                                                                        \
        }                                                                                                            \
    } while (0)

static uint8_t *load(const char *path, uint32_t *n)
{
    FILE *f = fopen(path, "rb");
    uint8_t *b;
    long len;
    if (!f)
        return 0;
    fseek(f, 0, SEEK_END);
    len = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = malloc((size_t)len);
    if (fread(b, 1, (size_t)len, f) != (size_t)len)
        b = 0;
    fclose(f);
    *n = (uint32_t)len;
    return b;
}

static void tables(void)
{
    uint32_t i, k;
    for (i = 0; i < COMP_N; i++) {
        const struct comp_pat *c = &COMP_PATS[i];
        uint32_t len = c->steps * 4u;
        const char *p;
        CHECK(c->steps == 3 || c->steps == 4, "%s: steps %u", c->name, c->steps);
        CHECK(c->bpm >= 60 && c->bpm <= 160, "%s: bpm %u", c->name, c->bpm);
        CHECK(c->name[0] && c->about[0], "%s: texts", c->name);
        for (k = 0; k < 3u; k++) {
            uint32_t a, b;
            for (a = 0; a < 2u; a++) {
                const char *rh = comp_bar(c->rh[k], len, a), *lh = comp_bar(c->lh[k], len, a);
                CHECK(strlen(rh) == len, "%s L%u RH bar %u: %zu characters", c->name, k + 1u, a, strlen(rh));
                CHECK(strlen(lh) == len, "%s L%u LH bar %u: %zu characters", c->name, k + 1u, a, strlen(lh));
                for (b = 0; b < len; b++) {
                    CHECK(strchr("xog-.", rh[b]), "%s L%u RH %c", c->name, k + 1u, rh[b]);
                    CHECK(strchr("RTFOASrtfoas-.7PDpdVv", lh[b]), "%s L%u LH %c", c->name, k + 1u, lh[b]);
                }
            }
#if COMP_WHAT
            CHECK(c->what[k] && c->what[k][0], "%s L%u: what", c->name, k + 1u);
#endif
        }
        for (p = c->drums; p && *p; p += len + 2u) {
            uint32_t b;
            CHECK(strchr("KSRHY", *p) != 0, "%s: drum row %c", c->name, *p);
            CHECK(strlen(p + 1) == len, "%s: drum row %c has %zu steps", c->name, *p, strlen(p + 1));
            for (b = 0; b < len; b++)
                CHECK(strchr("xog.", p[1 + b]), "%s: drum %c", c->name, p[1 + b]);
        }
    }
}

/* S, 7, T over all 12 roots: major (0 4 7), minor (0 3 7), dominant 7th (0 4 7 10). M18: S is the major 6th and 7 the flat 7th on every chord (boogie follows
 * the chord's quality: boogie() below); T the chord's own 3rd */
static void letters(void)
{
    static const uint32_t MASK[3] = {0x091u, 0x089u, 0x491u};
    uint32_t rp, c, mode;
    for (c = 0; c < 3u; c++)
        for (rp = 0; rp < 12u; rp++) {
            uint32_t mask = (MASK[c] << rp | MASK[c] >> (12u - rp)) & 0xFFFu;
            uint32_t root = bass_root_pc(rp), fifth = root + 7u <= 40u ? root + 7u : root - 5u, third = third_above(root, rp, mask);
            uint32_t t = bass_pick('T', root, fifth, third, root, 36u, 0);
            CHECK(t % 12u == (rp + (c == 1u ? 3u : 4u)) % 12u, "chord %u root %u: the 3rd is %u (minor chord: the minor 3rd)", c, rp, t);
            for (mode = 0; mode < 2u; mode++) {
                uint32_t s6 = bass_pick('S', root, fifth, third, root, 36u, mode), s7 = bass_pick('7', root, fifth, third, root, 36u, mode);
                CHECK(bass_pick('s', root, fifth, third, root, 36u, mode) == s6, "chord %u root %u: lower case s", c, rp);
                CHECK(s6 - root == 9u && s7 - root == 10u, "root %u: the 6th is +%u, the 7th +%u", rp, s6 - root, s7 - root);
            }
        }
}

/* M14 (BASS LAB): P is the key's home note (C2 for a major file, A1 for a minor one) whatever the chord; D is a scale note (major, or natural minor) one or two semitones
 * from the next chord's root: below it if that root is above this chord's, else above it; checked for every pair of roots of both keys */
static void letters_pd(void)
{
    uint32_t minor, rp, np;
    for (minor = 0; minor < 2u; minor++) {
        uint32_t home = bass_root_pc(minor ? 9u : 0u), sc = minor ? 0x5ADu : 0xAB5u;
        for (rp = 0; rp < 12u; rp++)
            for (np = 0; np < 12u; np++) {
                uint32_t root = bass_root_pc(rp), nxt = bass_root_pc(np), fifth = root + 7u <= 40u ? root + 7u : root - 5u;
                uint32_t p = bass_pick('P', root, fifth, root + 4u, nxt, home, minor), pl = bass_pick('p', root, fifth, root + 4u, nxt, home, minor);
                uint32_t d = bass_pick('D', root, fifth, root + 4u, nxt, home, minor), dl = bass_pick('d', root, fifth, root + 4u, nxt, home, minor);
                int32_t gap = (int32_t)d - (int32_t)nxt, in_scale = (int)(sc >> ((d + 12u - home % 12u) % 12u) & 1u);
                CHECK(p == home && pl == home, "P is the home note %u (got %u) over root %u", home, p, rp);
                CHECK(d == dl, "lower case d is D");
                CHECK(gap != 0 && gap >= -2 && gap <= 2, "D %u is 1 or 2 semitones from the next root %u (%d)", d, nxt, gap);
                CHECK((nxt > root ? gap < 0 : gap > 0), "D approaches from %s (root %u next %u): gap %d", nxt > root ? "below" : "above", rp, np, gap);
                if (!in_scale) {                 /* (neither candidate is in the scale: the semitone) */
                    uint32_t k1 = nxt > root ? nxt - 1u : nxt + 1u, k2 = nxt > root ? nxt - 2u : nxt + 2u;
                    CHECK(!(sc >> ((k1 + 12u - home % 12u) % 12u) & 1u) && !(sc >> ((k2 + 12u - home % 12u) % 12u) & 1u) && d == k1,
                          "D %u is out of the scale although a candidate is in it (minor %u root %u next %u)", d, minor, rp, np);
                }
            }
    }
}

static uint8_t dec[131072];
static uint32_t nv;   /* V notes and S / 7 notes checked */
static uint32_t pitch_for(char ch, const struct song *s, uint32_t bar)
{
    uint32_t ev = song_bar_chord(s, bar), rp = song_cevt_root(s, ev), mask = song_cevt_mask(s, ev), root = bass_root_pc(rp);
    uint32_t fifth = root + 7u <= 40u ? root + 7u : root - 5u, nxt = bar + 1u < s->bar_count ? bass_root_pc(song_cevt_root(s, song_bar_chord(s, bar + 1u))) : root;
    return bass_pick(ch, root, fifth, third_above(root, rp, mask), nxt, bass_home(s), bass_mode(s));
}

static const char *const NUM[5] = {"bt01", "bt15", "bt20", "bt24", "bt03"};

/* M16: BASS LAB's octave fit: every bass style x level x progression x key (-5..+6), with and without the small speaker's +1 octave: built with the key's
 * window (song_bass_window, as bt_prepare), transposed, every note of the whole backtrack lies on the 27 keys of the octave pg_bass_fit chooses */
static void fits(const char *dir)
{
    uint32_t f, p, lv, i, nfit = 0;
    int32_t span = 0, key, up;
    for (f = 0; f < 5u; f++) {
        char path[300];
        uint32_t n = 0;
        uint8_t *data;
        snprintf(path, sizeof path, "%s/%s.fm1s", dir, NUM[f]);
        data = load(path, &n);
        if (!data)
            continue;
        for (p = COMP_NCOMP; p < COMP_N; p++)
            for (lv = 1; lv <= 3u; lv++)
                for (key = -5; key <= 6; key++) {
                    struct song s;
                    int32_t lo = 127, hi = 0;
                    int r;
                    song_comp_use((int32_t)p);
                    song_bass_window(key);
                    r = song_open(&s, data, n, dec, sizeof dec);
                    if (r == SONG_OK)
                        r = song_restyle(&s, 4, 4);
                    if (r == SONG_OK)
                        r = song_build(&s, 1, lv, dec, s.layer[1].need * 8u);
                    CHECK(r == SONG_OK, "%s %s L%u key %d: build %d", NUM[f], COMP_PATS[p].name, lv, key, r);
                    if (r != SONG_OK)
                        continue;
                    for (i = 0; i < s.layer[1].var[0].count; i++) {
                        struct song_event e;
                        song_event_get(&s.layer[1].var[0], i, &e);
                        if (e.status == 0x90 && e.tick < (s.bar_count - 1u) * s.bar_ticks) {
                            lo = e.d1 < lo ? e.d1 : lo;
                            hi = e.d1 > hi ? e.d1 : hi;
                        }
                    }
                    span = hi - lo > span ? hi - lo : span;
                    for (up = 0; up <= 12; up += 12) {
                        int32_t o = pg_bass_fit(lo + key + up, hi + key + up, 53, -1, 3), base = 53 + 12 * o;
                        CHECK(lo + key + up >= base && hi + key + up <= base + 26, "%s %s L%u key %d +%d: bass %d..%d does not fit (octave %d)", NUM[f], COMP_PATS[p].name, lv, key, up, lo + key + up, hi + key + up, o);
                        nfit++;
                    }
                }
        free(data);
    }
    song_comp_use(-1);
    printf("BASS LAB octave fit: %u cases, widest bass line %d semitones\n", nfit, span);
}

/* M18: BOOGIE-WOOGIE (BASS LAB's and COMPING LAB's) on every progression, every level, all 12 keys: each bass note is one of the chord's own boogie notes:
 * major 1 3 5 6 b7, minor 1 b3 5 6 b7, diminished or half-diminished 1 b5. Level 3's last step in BASS LAB is its lead-in ('A'), the last bar the root */
static void boogie(const char *dir)
{
    uint32_t f, p, lv, i, nn = 0, nd = 0, npat = 0;
    int32_t key;
    for (f = 0; f < 6u; f++) {           /* (the five progressions, and backtrack 35, MINOR 2-5-1, for its half-diminished chord) */
        char path[300];
        uint32_t n = 0;
        uint8_t *data;
        snprintf(path, sizeof path, "%s/%s.fm1s", dir, f < 5u ? NUM[f] : "bt35");
        data = load(path, &n);
        CHECK(data != 0, "no %s", path);
        if (!data)
            continue;
        for (p = 0; p < COMP_N; p++) {
            if (strcmp(COMP_PATS[p].name, "BOOGIE-WOOGIE"))
                continue;
            npat++;
            for (lv = 1; lv <= 3u; lv++)
                for (key = -5; key <= 6; key++) {
                    struct song s;
                    int r;
                    song_comp_use((int32_t)p);
                    if (p >= COMP_NCOMP)
                        song_bass_window(key);
                    r = song_open(&s, data, n, dec, sizeof dec);
                    if (r == SONG_OK)
                        r = song_restyle(&s, 4, 4);
                    if (r == SONG_OK)
                        r = song_build(&s, 1, lv, dec, s.layer[1].need * 8u);
                    CHECK(r == SONG_OK, "%s boogie L%u key %d: build %d", path, lv, key, r);
                    if (r != SONG_OK)
                        continue;
                    for (i = 0; i < s.layer[1].var[0].count; i++) {
                        struct song_event e;
                        uint32_t bar, ev, rpc, mk, rel, allowed;
                        const char *lh;
                        song_event_get(&s.layer[1].var[0], i, &e);
                        bar = e.tick / s.bar_ticks;
                        if (e.status != 0x90 || bar + 1u >= s.bar_count)
                            continue;
                        ev = song_bar_chord(&s, bar), rpc = song_cevt_root(&s, ev), mk = song_cevt_mask(&s, ev);
                        rel = (e.d1 + 120u - rpc) % 12u;
                        if (!(mk >> ((rpc + 7u) % 12u) & 1u) && (mk >> ((rpc + 6u) % 12u) & 1u))
                            allowed = 1u << 0 | 1u << 6, nd++;
                        else
                            allowed = 1u << 0 | 1u << ((mk >> ((rpc + 3u) % 12u) & 1u) ? 3 : 4) | 1u << 7 | 1u << 9 | 1u << 10;
                        {
                            uint32_t len = COMP_PATS[p].steps * 4u, st = e.tick % s.bar_ticks / (480u / COMP_PATS[p].steps), sec = song_bar_section(&s, bar);
                            uint32_t el = lv + s.energy[sec];
                            el = el > 3u ? 3u : el;
                            lh = comp_bar(COMP_PATS[p].lh[el - 1u], len, (bar - song_section_first(&s, sec)) % 2u);
                            if ((lh[st] & ~0x20) == 'A')
                                continue;
                        }
                        CHECK(allowed >> rel & 1u, "%s boogie %s L%u key %d bar %u: +%u over the chord", path, p >= COMP_NCOMP ? "bass" : "comp", lv, key, bar, rel);
                        nn++;
                    }
                }
        }
        free(data);
    }
    song_comp_use(-1);
    CHECK(npat == 12u && nn > 1000u && nd > 0u, "boogie: %u patterns x progressions, %u notes, %u on diminished chords", npat, nn, nd);
    printf("boogie by chord quality: %u notes checked (%u over diminished chords)\n", nn, nd);
}

static void built(const char *dir)
{
    static const char ROW[8] = {36, 38, 37, 42, 51};            /* K S R H Y */
    uint32_t f, p, lv, i, nsong = 0;
    for (f = 0; f < 5u; f++) {
        char path[300];
        uint32_t n = 0;
        uint8_t *data;
        snprintf(path, sizeof path, "%s/%s.fm1s", dir, NUM[f]);
        data = load(path, &n);
        if (!data) {
            printf("FAIL: cannot read %s\n", path);
            failures++;
            continue;
        }
        for (p = 0; p < COMP_N; p++)
            for (lv = 1; lv <= 3u; lv++) {
                struct song s;
                const struct comp_pat *c = &COMP_PATS[p];
                uint32_t len = c->steps * 4u, stk = 480u / c->steps, l, bar, st, k, off = 0;
                int r;
                song_comp_use((int32_t)p);
                r = song_open(&s, data, n, dec, sizeof dec);
                CHECK(r == SONG_OK, "%s: song_open %d", NUM[f], r);
                if (r != SONG_OK)
                    continue;
                r = song_restyle(&s, 4, 4);
                CHECK(r == SONG_OK, "%s %s: song_restyle %d", NUM[f], c->name, r);
                for (l = 0; l < 3u && r == SONG_OK; l++) {
                    if (!s.layer[l].variants)
                        continue;
                    r = song_build(&s, l, lv, dec + 65536u * 0 + off, s.layer[l].need * 8u > sizeof dec - 8192u ? 0 : s.layer[l].need * 8u);
                    off += s.layer[l].need * 8u;
                    CHECK(r == SONG_OK || off + 65536u > sizeof dec, "%s %s L%u layer %u: song_build %d", NUM[f], c->name, lv, l, r);
                }
                nsong++;
                if (r != SONG_OK)
                    continue;
                for (l = 0; l < 3u; l++) {
                    const struct song_stream *sv = &s.layer[l].var[0];
                    uint32_t ons = 0, lastp = 0, lastv = 0;
                    if (!s.layer[l].variants)
                        continue;
                    for (bar = 0; bar + 1u < s.bar_count; bar++) {
                        uint32_t sec = song_bar_section(&s, bar), alt = (bar - song_section_first(&s, sec)) % 2u, b0 = bar * s.bar_ticks;
                        uint32_t el = lv + s.energy[sec];   /* (a chorus plays a tier higher; tier 4 is level 3 again) */
                        const char *rh, *lh;
                        el = el > 3u ? 3u : el;
                        rh = comp_bar(c->rh[el - 1u], len, alt);
                        lh = comp_bar(c->lh[el - 1u], len, alt);
                        for (st = 0; st < len; st++) {
                            uint32_t t = b0 + st * stk, got = 0, want = 0, pit = 0, wantp[8] = {0}, nw = 0, ok = 1;
                            struct song_event e;
                            for (k = 0; k < sv->count; k++) {
                                song_event_get(sv, k, &e);
                                if (e.tick > t)
                                    break;
                                if (e.tick == t && e.status == 0x90) {
                                    got++;
                                    pit = e.d1;
                                    if (l == 1u && (lh[st] & ~0x20) == 'V') {   /* M15: SMOOTH LINE: a chord tone, within a 4th of the last V note (the first: the root) */
                                        uint32_t ev = song_bar_chord(&s, bar), rpc = song_cevt_root(&s, ev), root = bass_root_pc(rpc);
                                        uint32_t mk = song_cevt_mask(&s, ev), third = third_above(root, rpc, mk), fifth = root + 7u <= 40u ? root + 7u : root - 5u;
                                        if (pit % 12u != root % 12u && pit % 12u != third % 12u && pit % 12u != fifth % 12u)
                                            ok = 0;
                                        if (!lastv ? pit != root : (pit > lastp ? pit - lastp : lastp - pit) > 5u) {
                                            ok = 0;
                                            printf("  V %u after %u (root %u third %u fifth %u, first %u)\n", pit, lastp, root, third, fifth, !lastv);
                                        }
                                        nv++;
                                    } else if (l == 1u && pit != pitch_for(lh[st], &s, bar)) {
                                        ok = 0;
                                    }
                                    if (l == 0u) {
                                        const char *q;
                                        uint32_t rowi = 99;
                                        for (q = c->drums; q && *q; q += len + 2u)
                                            if (q[1 + st] != '.' && ROW[strchr("KSRHY", *q) - "KSRHY"] == (int)pit)
                                                rowi = 1;
                                        if (rowi == 99)
                                            ok = 0;
                                    }
                                }
                            }
                            if (got && l == 1u && (lh[st] & ~0x20) == 'V')
                                lastp = pit, lastv = 1;
                            (void)pit;
                            (void)wantp;
                            (void)nw;
                            if (l == 2u)
                                want = rh[st] == 'x' || rh[st] == 'o' || rh[st] == 'g';
                            else if (l == 1u)
                                want = lh[st] != '-' && lh[st] != '.';
                            else {
                                const char *q;
                                for (q = c->drums; q && *q; q += len + 2u)
                                    want += q[1 + st] != '.';
                            }
                            if (l == 0u)
                                CHECK(got == want, "%s %s L%u bar %u step %u drums: %u note-ons, %u wanted", NUM[f], c->name, lv, bar, st, got, want);
                            else
                                CHECK((got > 0) == (want > 0), "%s %s L%u layer %u bar %u step %u: %u note-ons, %u wanted", NUM[f], c->name, lv, l, bar, st, got, want);
                            CHECK(ok, "%s %s L%u layer %u bar %u step %u: wrong note", NUM[f], c->name, lv, l, bar, st);
                        }
                    }
                    for (i = 0; i < sv->count; i++) {
                        struct song_event e;
                        song_event_get(sv, i, &e);
                        if (e.status == 0x90 && e.tick < (s.bar_count - 1u) * s.bar_ticks)
                            ons++;
                        if (l == 0u && e.status == 0x90 && e.tick < (s.bar_count - 1u) * s.bar_ticks)   /* (the song's last bar: its own kick and crash) */
                            CHECK(e.d1 != 49 && e.d1 != 45 && e.d1 != 50, "%s %s: a crash or a tom (%u)", NUM[f], c->name, e.d1);
                    }
                    if (l == 0u && !c->drums)
                        CHECK(ons == 0u, "%s %s: %u drum notes without a groove", NUM[f], c->name, ons);
                }
            }
        free(data);
    }
    song_comp_use(-1);
    printf("%u builds checked; %u V notes (chord tone, a 4th at most from the last V) among them\n", nsong, nv);
}

int main(int argc, char **argv)
{
    tables();
    letters();
    letters_pd();
    if (argc > 1)
        boogie(argv[1]), built(argv[1]), fits(argv[1]);
    printf("comp_test: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
