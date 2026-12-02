/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M16: firmware/app/rnd.h on the laptop: different inputs give different seeds and sequences; the splash's pick over many seeds covers all five (M17). */
#include <stdio.h>
#include "../firmware/app/rnd.h"

int main(void)
{
    static uint32_t first[4096];
    uint32_t i, j, same = 0, hist[5] = {0}, bad = 0;
    for (i = 0; i < 4096u; i++) {       /* seeds that differ in one small input (a pot reading) */
        rnd_s = 0x9E3779B9u;
        rnd_mix(i);
        first[i] = rnd_next();
        hist[rnd_below(5u)]++;
    }
    for (i = 0; i < 4096u; i++)
        for (j = i + 1u; j < 4096u; j++)
            same += first[i] == first[j];
    printf("4096 inputs: %u equal first values\nsplash pick:", same);
    for (i = 0; i < 5u; i++) {
        printf(" %u", hist[i]);
        bad += hist[i] < 600u || hist[i] > 1050u;
    }
    printf("\n");
    bad += same != 0;
    printf("rnd_test: %s\n", bad ? "FAILED" : "ok");
    return bad != 0;
}
