/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M11: THEORY mode's lessons (a sample: three). A lesson is a list of steps; a step names the backtrack (its number in
 * tools/backtracks.tsv), which knobs the learner may turn, what the key lights show, and the captions. The table is const in the
 * firmware; its fields are plain numbers and strings so a lesson could later be a file in the song store (not built).
 * THEORY runs on BACKTRACK's engine (bt.c): it only sets BACKTRACK's progression, style, complexity, key, tempo, structure and
 * kit, and draws its own screen (theory.c, included by ui.c). Pure helpers here are host-tested (tools/lesson_test.c). */
#pragma once
#include <stdint.h>

enum { TS_LISTEN, TS_TRY, TS_WAIT };                 /* a step's kind */
enum { TK_PROG = 1, TK_STYLE = 2, TK_CPLX = 4, TK_LIGHTS = 8 };   /* the knobs a step enables: K1 .. K4 */
enum { TL_OFF, TL_SCALE, TL_CHORD, TL_DEFAULT = 0xFF };   /* K4: the key lights (a step's start; TL_DEFAULT: the lesson's) */
enum { TF_BLUE = 1 };                                /* SCALE lights: the blue notes (b3, b5, b7) brighter than the rest */
/* the styles, bt.c's BT_STYLE_NAME order (a K2 list is a bit mask of these) */
enum { TST_POP, TST_ROCK, TST_INDIE, TST_BALLAD, TST_SHUFFLE, TST_STRIDE, TST_WALTZ, TST_COUNTRY, TST_BOSSA, TST_FUNK, TST_REGGAE };
#define TSM(s) (1u << (s))

struct th_step {
    uint8_t kind;                                    /* TS_* */
    uint8_t progs[3];                                /* backtrack numbers, 0 ends: the first plays when the step opens; K1 steps through them */
    uint8_t knobs;                                   /* TK_* */
    uint8_t lights;                                  /* TL_* the step starts with */
    uint16_t styles;                                 /* K2: the styles it may take (bit mask); 0: the lesson's style only */
    uint8_t wait_bar, wait_pc, flags;                /* TS_WAIT: stop at the end of this bar of the loop (1 = the first), asking for this pitch class; TF_* */
    const char *caption;                             /* at most three lines, separated by " / " */
    const char *after;                               /* TS_WAIT: shown once the right key (or 8 s) has brought the band back */
};
struct th_lesson {
    const char *name;                                /* at most 20 characters */
    uint8_t bpm, style, lights, nsteps;              /* the tempo, the style (TST_*) and the lights the steps start with unless they say */
    const struct th_step *step;
};

#define TH_LESSONS 3u
#define TH_WAIT_MS 8000u                             /* no key for this long: the band goes on anyway */
const struct th_lesson *th_lesson(uint32_t i);       /* 0 .. TH_LESSONS - 1 */
uint32_t th_nprogs(const struct th_step *s);         /* the numbers in progs[] */
uint32_t th_next_style(uint32_t mask, uint32_t cur, int32_t dir);   /* the style `dir` (+1 / -1) steps from cur within mask (wraps) */
uint32_t th_lines(const char *text, char out[3][40]);   /* a caption split at " / ": the lines (<= 3, each cut at 39 chars) */
void th_numeral(char *d, const char *symbol, uint32_t tonic, uint32_t minor_key);   /* "G7" in C: "V7"; "Am" in C: "vi"; d >= 12 bytes */
const char *th_pc_name(uint32_t pc);                 /* "C", "C#", ... */
