/* SPDX-License-Identifier: GPL-3.0-or-later */
/* lesson_test: THEORY's lesson table and its pure helpers (firmware/app/lesson.c) on the laptop under ASan / UBSan (tools/lesson_test.sh). */
#include <stdio.h>
#include <string.h>
#include "../firmware/app/lesson.h"

static int fails;
#define CHECK(what, cond) do { int ok_ = (cond); if (!ok_) { printf("FAIL: %s\n", what); fails++; } } while (0)

static void num(const char *sym, uint32_t tonic, const char *want)
{
    char d[16];
    th_numeral(d, sym, tonic, 0);
    if (strcmp(d, want)) {
        printf("FAIL: numeral of %s over tonic %u: %s (want %s)\n", sym, tonic, d, want);
        fails++;
    }
}

int main(void)
{
    uint32_t i, j, n_steps = 0, waits = 0;
    char l[3][40];
    num("C", 0, "I"); num("F", 0, "IV"); num("G", 0, "V"); num("G7", 0, "V7"); num("Am", 0, "vi"); num("Fm", 0, "iv");
    num("Bb", 0, "bVII"); num("Ab", 0, "bVI"); num("Gmaj7", 0, "Vmaj7"); num("Dm7", 0, "ii7"); num("Bm7b5", 0, "vii7b5");
    num("Am", 9, "i"); num("F", 9, "bVI"); num("C", 9, "bIII"); num("G", 9, "bVII"); num("Dm", 9, "iv"); num("E", 9, "V");
    num("N.C.", 0, "-"); num("C#", 0, "bII"); num("F#m", 0, "bv");
    CHECK("th_lines: three", th_lines("a / b / c", l) == 3 && !strcmp(l[0], "a") && !strcmp(l[1], "b") && !strcmp(l[2], "c"));
    CHECK("th_lines: one", th_lines("just one", l) == 1 && !strcmp(l[0], "just one"));
    CHECK("th_lines: four are cut at three", th_lines("a / b / c / d", l) == 3 && !strcmp(l[2], "c"));
    CHECK("th_lines: the slash inside a word stays", th_lines("G-C/F", l) == 1 && !strcmp(l[0], "G-C/F"));
    CHECK("th_lines: empty is one empty line", th_lines("", l) == 1 && !l[0][0]);
    CHECK("th_next_style: wraps within the mask", th_next_style(TSM(TST_POP) | TSM(TST_BALLAD) | TSM(TST_COUNTRY), TST_POP, 1) == TST_BALLAD &&
          th_next_style(TSM(TST_POP) | TSM(TST_BALLAD) | TSM(TST_COUNTRY), TST_COUNTRY, 1) == TST_POP &&
          th_next_style(TSM(TST_POP) | TSM(TST_BALLAD) | TSM(TST_COUNTRY), TST_POP, -1) == TST_COUNTRY &&
          th_next_style(TSM(TST_SHUFFLE) | TSM(TST_ROCK), TST_SHUFFLE, 1) == TST_ROCK && th_next_style(0, TST_ROCK, 1) == TST_ROCK);
    CHECK("three lessons", TH_LESSONS == 3);
    for (i = 0; i < TH_LESSONS; i++) {
        const struct th_lesson *L = th_lesson(i);
        CHECK("a lesson has 5 steps", L->nsteps == 5);
        CHECK("name fits the list", strlen(L->name) <= 21);
        for (j = 0; j < L->nsteps; j++) {
            const struct th_step *S = &L->step[j];
            uint32_t np = th_nprogs(S), k, nl;
            char t[3][40];
            n_steps++;
            CHECK("progression 1..42", S->progs[0] >= 1 && S->progs[0] <= 42 && (np < 2 || (S->progs[1] >= 1 && S->progs[1] <= 42)));
            CHECK("K1 steps name two progressions, others one", (S->knobs & TK_PROG) ? np >= 2 : np == 1);
            CHECK("K2 steps have styles, others not", (S->knobs & TK_STYLE) ? (S->styles & TSM(L->style)) != 0 : S->styles == 0);
            nl = th_lines(S->caption, t);
            CHECK("a caption is 1..3 lines", nl >= 1 && nl <= 3);
            for (k = 0; k < nl; k++)
                CHECK("a caption line is at most 36 characters", strlen(t[k]) <= 36);
            if (S->kind == TS_WAIT) {
                waits++;
                CHECK("WAIT: knobs none, a bar, a note, an after line", !S->knobs && S->wait_bar >= 1 && S->wait_pc < 12 && S->after);
                nl = th_lines(S->after, t);
                CHECK("the after line is 1..3 lines", nl >= 1 && nl <= 3);
            } else {
                CHECK("only WAIT has a bar, a note, an after line", !S->wait_bar && !S->after);
            }
            CHECK("the lights are OFF, SCALE, CHORD or the lesson's", S->lights <= TL_CHORD || S->lights == TL_DEFAULT);
        }
    }
    CHECK("lesson 1 and 2 each have one WAIT; lesson 3 none", waits == 2 && th_lesson(0)->step[2].kind == TS_WAIT && th_lesson(1)->step[3].kind == TS_WAIT);
    CHECK("the WAIT steps ask for C (lesson 1) and A (lesson 2) at the end of bar 4",
          th_lesson(0)->step[2].wait_pc == 0 && th_lesson(1)->step[3].wait_pc == 9 && th_lesson(0)->step[2].wait_bar == 4 && th_lesson(1)->step[3].wait_bar == 4);
    CHECK("tempos 96 100 92, styles POP POP SHUFFLE", th_lesson(0)->bpm == 96 && th_lesson(1)->bpm == 100 && th_lesson(2)->bpm == 92 &&
          th_lesson(0)->style == TST_POP && th_lesson(1)->style == TST_POP && th_lesson(2)->style == TST_SHUFFLE);
    CHECK("K1 lists: lesson 1 step 5 {7, 28}, lesson 2 step 5 {1, 15}, lesson 3 step 5 {20, 21}",
          th_lesson(0)->step[4].progs[0] == 7 && th_lesson(0)->step[4].progs[1] == 28 && th_lesson(1)->step[4].progs[1] == 15 &&
          th_lesson(2)->step[4].progs[1] == 21);
    printf("lesson_test: %u steps in %u lessons, %u WAIT steps: %s\n", n_steps, TH_LESSONS, waits, fails ? "FAILED" : "all ok");
    return fails != 0;
}
