/* SPDX-License-Identifier: GPL-3.0-or-later */
/* vsynth_golden: a hash of what every stock preset renders (a chord held, released, then its arpeggio), using only the API that
 * M10.4 and M11 share. tools/vsynth_m104.hashes holds the hashes of M10.4's vsynth.c (f47d6a3): M11 must give the same for every
 * preset with CHORUS DEPTH < 90 (the chorus fix changes the others, on purpose). Printed: index, name, chorus depth, hash. One preset
 * a run (argument: its index): the effects' filter states are statics that vsynth_start does not clear. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "vsynth.h"

static int32_t buf[512];
static uint8_t mem[VS_MEM_BYTES];
static uint32_t h = 2166136261u;
static void run(uint32_t blocks)
{
    uint32_t b, i;
    for (b = 0; b < blocks; b++) {
        vsynth_render(buf, 256, 4096);
        for (i = 0; i < 512; i++) {
            h ^= (uint32_t)buf[i];
            h *= 16777619u;
        }
    }
}

int main(int argc, char **argv)
{
    static const uint8_t CH[4] = {60, 64, 67, 71};
    uint32_t p, k;
    vsynth_start(mem, sizeof mem);
    vsynth_tempo(120);
    for (p = argc > 1 ? (uint32_t)atoi(argv[1]) : 0; p < vsynth_presets() && p < (argc > 1 ? (uint32_t)atoi(argv[1]) + 1u : 1000u); p++) {
        const struct vs_preset *pr = vsynth_stock(p);
        char name[VS_NAME + 1];
        memcpy(name, pr->name, VS_NAME);
        name[VS_NAME] = 0;
        vsynth_stop();
        vsynth_start(mem, sizeof mem);
        run(1);
        vsynth_load(pr);
        vsynth_set(VP_ARP_ON, 0);
        h = 2166136261u;
        for (k = 0; k < 4; k++)
            vsynth_key(CH[k], 1);
        run(172);                                  /* 1 s */
        for (k = 0; k < 4; k++)
            vsynth_key(CH[k], 0);
        run(172);
        vsynth_set(VP_ARP_ON, 1);
        for (k = 0; k < 4; k++)
            vsynth_key(CH[k], 1);
        run(172);
        for (k = 0; k < 4; k++)
            vsynth_key(CH[k], 0);
        vsynth_set(VP_ARP_ON, 0);
        run(86);
        printf("%u %s|%u %08x%s\n", p, name, pr->v[VP_CHO_DEPTH], h, pr->v[VP_FUZZ] ? " fuzz" : "");   /* (M16: the fuzz changed: those presets differ) */
    }
    return 0;
}
