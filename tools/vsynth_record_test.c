/* SPDX-License-Identifier: GPL-3.0-or-later */
/* vsynth_record_test: a record saved by one firmware read by the other (M11: the record gained four values in its old pad bytes; the version stays 1).
 * Built twice by tools/vsynth_test.sh: with M10.4's vsynth.c (0.10.7: VP_N 37) and with this tree's (VP_N 41).
 *   write FILE   the stock E-PIANO as this build's record (the new values set when the build has them)
 *   check FILE   read it with vsynth_record: the first 37 values must equal E-PIANO's; where this build has the new values they must be
 *                the ones write set (11 22 1 33), or 0 for a record written by 0.10.7; an out-of-range LFO TARGET reads as its default */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "vsynth.h"

int main(int argc, char **argv)
{
    static uint8_t mem[VS_MEM_BYTES];
    struct vs_preset r, d;
    uint8_t raw[64];
    FILE *f;
    uint32_t p, k, bad = 0;
    if (argc < 3)
        return 2;
    vsynth_start(mem, sizeof mem);
    for (p = 0; p < vsynth_presets() && strncmp(vsynth_stock(p)->name, "E-PIANO", 7); p++)
        ;
    r = *vsynth_stock(p);
    if (!strcmp(argv[1], "write")) {
#ifdef VP_N_V1
        r.v[VP_LFO_RATE] = 11, r.v[VP_LFO_DEPTH] = 22, r.v[VP_LFO_DEST] = 1, r.v[VP_GLIDE] = 33;
#endif
        f = fopen(argv[2], "wb");
        fwrite(&r, 1, sizeof r, f);
        fclose(f);
        return 0;
    }
    f = fopen(argv[2], "rb");
    if (!f || fread(raw, 1, 64, f) != 64)
        return 2;
    fclose(f);
    if (vsynth_record(&d, raw, 64)) {
        printf("   record refused\n");
        return 1;
    }
    for (k = 0; k < 37; k++)
        if (d.v[k] != r.v[k])
            bad++;
    if (d.engine != r.engine || memcmp(d.name, r.name, VS_NAME))
        bad++;
#ifdef VP_N_V1
    {
        int from_new = argc > 3 && !strcmp(argv[3], "new");
        if (d.v[VP_LFO_RATE] != (from_new ? 11 : 0) || d.v[VP_LFO_DEPTH] != (from_new ? 22 : 0) || d.v[VP_LFO_DEST] != (from_new ? 1 : 0) ||
            d.v[VP_GLIDE] != (from_new ? 33 : 0))
            bad++;
        raw[2 + VS_NAME + VP_LFO_DEST] = 9;      /* out of range: the default (PITCH) */
        vsynth_record(&d, raw, 64);
        if (d.v[VP_LFO_DEST] != 0)
            bad++;
    }
#endif
    printf("   %s reads %s's record: %s\n", argc > 4 ? argv[4] : "?", argc > 3 ? argv[3] : "?", bad ? "FAIL" : "ok");
    return bad != 0;
}
