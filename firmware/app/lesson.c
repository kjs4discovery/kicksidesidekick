/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M11: THEORY's lessons (lesson.h). The captions are the planning chat's (docs/plan-M11.md, Part 2); where a line is changed to fit
 * or to match what the band really plays, docs/decisions-M11.md says so. Lines are separated by " / ". */
#include "lesson.h"

#define STEP(kind, p0, p1, knobs, lights, styles, wbar, wpc, flags, cap, after) \
    {kind, {p0, p1, 0}, knobs, lights, styles, wbar, wpc, flags, cap, after}

/* Lesson 1: HOME AND AWAY (96 BPM, POP, chord tones lit). Prog 7 FOLK (C F C G), 30 PLAGAL (F Fm C C), 28 COUNTRY 8 (G G C C F C G G ..) */
static const struct th_step L1[5] = {
    STEP(TS_LISTEN, 7, 0, TK_CPLX, TL_DEFAULT, 0, 0, 0, 0,
         "Three chords: C, F and G. / C feels like home: / the music rests there.", 0),
    STEP(TS_LISTEN, 7, 0, TK_CPLX | TK_LIGHTS, TL_DEFAULT, 0, 0, 0, 0,
         "Watch the lit keys: / each chord lights / its own three notes.", 0),
    STEP(TS_WAIT, 7, 0, 0, TL_DEFAULT, 0, 4, 0, 0,
         "It stops on G and hangs. / Press the lit C / to bring it home.",
         "Home! G pulls to C: / the V chord wants / to go to I."),
    STEP(TS_LISTEN, 30, 0, TK_LIGHTS, TL_DEFAULT, 0, 0, 0, 0,
         "F to C goes home too: / the 'amen' ending. Pop / uses it as much as G-C.", 0),
    STEP(TS_TRY, 7, 28, TK_PROG | TK_STYLE | TK_LIGHTS, TL_DEFAULT, TSM(TST_POP) | TSM(TST_BALLAD) | TSM(TST_COUNTRY), 0, 0, 0,
         "K1: end on G or on C. / Which one sounds finished?", 0),
};

/* Lesson 2: SAME CHORDS, NEW HOME (100 BPM, POP, scale lit). Prog 1 POP 1 (C G Am F), 2 POP 2 (Am F C G), 15 MINOR POP (Am F C G, A minor) */
static const struct th_step L2[5] = {
    STEP(TS_LISTEN, 1, 0, 0, TL_DEFAULT, 0, 0, 0, 0,
         "C G Am F: the most used / pop progression. / It starts at home, on C.", 0),
    STEP(TS_LISTEN, 2, 0, TK_LIGHTS, TL_DEFAULT, 0, 0, 0, 0,
         "The same four chords, / starting on Am. / Does it sound sadder?", 0),
    STEP(TS_LISTEN, 15, 0, TK_LIGHTS, TL_DEFAULT, 0, 0, 0, 0,
         "Now home is A. / Look: the lit keys are / the same as for C!", 0),
    STEP(TS_WAIT, 15, 0, 0, TL_DEFAULT, 0, 4, 9, 0,
         "It stops on G. / Press the lit A: / home is A now.",
         "Same chords as POP 1, / but your ear now / hears A as home."),
    STEP(TS_TRY, 1, 15, TK_PROG | TK_STYLE | TK_LIGHTS, TL_DEFAULT, TSM(TST_POP) | TSM(TST_BALLAD) | TSM(TST_ROCK), 0, 0, 0,
         "Play the lit keys over / both. Same notes, / a different home.", 0),
};

/* Lesson 3: THE 12-BAR BLUES (92 BPM, SHUFFLE). Prog 20 12-BAR BLUES (C C C C F F C C G F C G: triads in the file), 21 12-BAR QUICK, 22 MINOR BLUES */
static const struct th_step L3[5] = {
    STEP(TS_LISTEN, 20, 0, 0, TL_OFF, 0, 0, 0, 0,
         "12 bars, 3 chords: / C, F and G. / Watch the box move.", 0),
    STEP(TS_LISTEN, 20, 0, TK_CPLX, TL_OFF, 0, 0, 0, 0,
         "K3: bass and chords get busier; / BUSY adds ghost snares. / The chord names stay the same.", 0),
    STEP(TS_TRY, 20, 0, TK_LIGHTS, TL_SCALE, 0, 0, 0, TF_BLUE,
         "Lit keys: the blues scale; the / brightest are the blue notes: / Eb Gb Bb. None sound wrong.", 0),
    STEP(TS_TRY, 20, 0, TK_LIGHTS, TL_CHORD, 0, 0, 0, 0,
         "Now only this chord's / notes light. Land on one / as the chord changes.", 0),
    STEP(TS_TRY, 20, 21, TK_PROG | TK_STYLE | TK_CPLX | TK_LIGHTS, TL_SCALE, TSM(TST_SHUFFLE) | TSM(TST_ROCK), 0, 0, 0,
         "K1: other blues forms. / K2: swing or straight. / Keep playing the lit keys.", 0),
};

static const struct th_lesson LESSONS[TH_LESSONS] = {
    {"HOME AND AWAY", 96, TST_POP, TL_CHORD, 5, L1},
    {"SAME CHORDS, NEW HOME", 100, TST_POP, TL_SCALE, 5, L2},
    {"THE 12-BAR BLUES", 92, TST_SHUFFLE, TL_SCALE, 5, L3},
};

const struct th_lesson *th_lesson(uint32_t i) { return &LESSONS[i < TH_LESSONS ? i : 0]; }

uint32_t th_nprogs(const struct th_step *s) { return s->progs[1] ? (s->progs[2] ? 3u : 2u) : 1u; }

uint32_t th_next_style(uint32_t mask, uint32_t cur, int32_t dir)
{
    uint32_t i, s = cur;
    if (!(mask & 0x7FFu))
        return cur;
    for (i = 0; i < 11u; i++) {
        s = dir > 0 ? (s + 1u) % 11u : (s + 10u) % 11u;
        if (mask >> s & 1u)
            return s;
    }
    return cur;
}

uint32_t th_lines(const char *text, char out[3][40])
{
    uint32_t n = 0, k = 0;
    const char *p = text;
    out[0][0] = 0;
    while (*p && n < 3u) {
        if (p[0] == ' ' && p[1] == '/' && p[2] == ' ') {
            out[n][k] = 0;
            n++;
            k = 0;
            p += 3;
            if (n < 3u)
                out[n][0] = 0;
            continue;
        }
        if (k < 39u)
            out[n][k++] = *p;
        p++;
    }
    if (n < 3u && (k || n == 0)) {
        out[n][k] = 0;
        n++;
    }
    return n;
}

const char *th_pc_name(uint32_t pc)
{
    static const char *const N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    return N[pc % 12u];
}

void th_numeral(char *d, const char *symbol, uint32_t tonic, uint32_t minor_key)
{
    static const char *const DEG[12] = {"I", "bII", "II", "bIII", "III", "IV", "bV", "V", "bVI", "VI", "bVII", "VII"};
    static const uint8_t ROOT[7] = {9, 11, 0, 2, 4, 5, 7};   /* A B C D E F G */
    const char *p = symbol, *g;
    uint32_t root, deg, k = 0, minor = 0;
    (void)minor_key;
    d[0] = 0;
    if (*p < 'A' || *p > 'G') {                      /* N.C. and the like */
        d[0] = '-';
        d[1] = 0;
        return;
    }
    root = ROOT[*p++ - 'A'];
    if (*p == '#')
        root++, p++;
    else if (*p == 'b')
        root += 11u, p++;
    root %= 12u;
    deg = (root + 12u - tonic % 12u) % 12u;
    minor = p[0] == 'm' && !(p[1] == 'a' && p[2] == 'j');
    if (minor)
        p++;
    for (g = DEG[deg]; *g && k < 6u; g++, k++)
        d[k] = minor && (*g == 'I' || *g == 'V') ? (char)(*g + 32) : *g;   /* (the roman letters in lower case for a minor chord) */
    while (*p && *p != '/' && k < 11u)
        d[k++] = *p++;                               /* (7, maj7, 7b5, ...) */
    d[k] = 0;
}
