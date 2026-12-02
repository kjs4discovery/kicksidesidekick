/* SPDX-License-Identifier: GPL-3.0-or-later */
/* vsynth_test: SYNTH mode's sound (firmware/app/vsynth.c) on the laptop under ASan/UBSan (tools/vsynth_test.sh).
 * Every preset plays a chord (C E G B, 1.5 s held, then released until silent), then its arpeggio over it; prints per
 * preset the peak and RMS (24-bit), the voices at most; fails on silence, clipping, a voice that never ends, or an
 * arpeggio with no steps. Then (M6) the arp's rates and RANDOM, and (M7) each effect alone and all together: the sound
 * changes, the effect's work is skipped at 0, and it is silent after the release. Optional: WAV=dir writes the
 * presets' renders. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../firmware/app/vsynth.h"

#define N 256
static int32_t buf[2 * N];
static uint32_t fx_seen;                  /* the FXB_* bits seen during a run */
#define CAP 44032u
static int32_t cap[CAP], dry_cap[CAP];    /* a run's left channel (the effects: compared with the dry sound's) */
static uint32_t ncap;

static void run(double secs, double *rms_out, uint32_t *peak_out, FILE *wav)
{
    uint32_t blocks = (uint32_t)(secs * 44100 / N), b, i, peak = 0;
    double sum = 0;
    fx_seen = 0;
    ncap = 0;
    for (b = 0; b < blocks; b++) {
        vsynth_render(buf, N, 4096);
        fx_seen |= vsynth_stats()->fx;
        for (i = 0; i < 2 * N; i++) {
            uint32_t a = (uint32_t)(buf[i] < 0 ? -buf[i] : buf[i]);
            if (a > peak)
                peak = a;
            sum += (double)buf[i] * buf[i];
            if (!(i & 1u) && ncap < CAP)
                cap[ncap++] = buf[i];
            if (wav) {
                int16_t s = (int16_t)(buf[i] >> 8);
                fwrite(&s, 2, 1, wav);
            }
        }
    }
    *rms_out = sqrt(sum / (blocks * 2.0 * N));
    *peak_out = peak;
}

static const uint8_t CH[4] = {60, 64, 67, 71};
static void chord(int on)
{
    uint32_t k;
    for (k = 0; k < 4; k++)
        vsynth_key(CH[k], on);
}

static uint32_t fails;
static void check(int ok, const char *what)
{
    if (!ok) {
        fails++;
        printf("   ^ FAIL: %s\n", what);
    }
}

/* a stock preset by name (M10.1: the order changed; a test that means one sound names it) */
static const struct vs_preset *named(const char *name)
{
    uint32_t p;
    for (p = 0; p < vsynth_presets(); p++)
        if (!strncmp(vsynth_stock(p)->name, name, VS_NAME))
            return vsynth_stock(p);
    fprintf(stderr, "no preset %s\n", name);
    exit(2);
}

/* the effect test's dry sound: NEON PAD (M8: preset 4, D050; M7: 0; M10.1: by name) with every effect at 0 */
static void dry(void)
{
    static const uint8_t FX0[] = {VP_CHO_MIX, VP_TREM_DEPTH, VP_PHA_MIX, VP_CRUSH, VP_DLY_MIX, VP_FUZZ, VP_REV_MIX};
    uint32_t k;
    vsynth_load(named("NEON PAD"));
    vsynth_set(VP_ARP_ON, 0);
    for (k = 0; k < sizeof FX0; k++)
        vsynth_set(FX0[k], 0);
    vsynth_set(VP_ATK, 0);
    vsynth_set(VP_REL, 30);
}

/* one chord through the sound now: its rms while held (the 2nd second), its tail's end */
static void effect_run(const char *name, uint32_t bit, double dry_rms, double settle)
{
    double r, rt, diff;
    uint32_t pk, pk2, seen;
    chord(1);
    run(1.0, &r, &pk, 0);
    run(1.0, &r, &pk, 0);
    seen = fx_seen;
    {                                     /* how far from the dry sound: the difference's rms over the dry's */
        double dd = 0, d0 = 0;
        uint32_t i;
        for (i = 0; i < CAP; i++)
            dd += ((double)cap[i] - dry_cap[i]) * ((double)cap[i] - dry_cap[i]), d0 += (double)dry_cap[i] * dry_cap[i];
        diff = sqrt(dd / (d0 + 1));
    }
    chord(0);
    run(settle, &rt, &pk2, 0);
    run(0.5, &rt, &pk2, 0);
    printf("%-26s held rms %8.0f (dry %8.0f, difference %.2f of it) peak %8u  ran %02x  end peak %u\n", name, r,
           dry_rms, diff, pk, seen, pk2);
    check(bit == 0xFF ? (seen & 0x7Fu) == 0x7Fu : (seen >> bit & 1u) != 0, "the effect did not run");
    check(diff > 0.2, "the sound did not change");
    check(pk < 8388607, "clipped");
    check(pk2 <= 2000, "not silent after the release");
}

/* a preset's loudness: a chord (C E G B; with its arpeggio if it has one) for 2 s, the loudest 100 ms (rms, left) */
static double loudness(uint32_t p)
{
    double r, best = 0;
    uint32_t pk, k, w;
    vsynth_load(vsynth_stock(p));
    chord(1);
    for (k = 0; k < 20; k++) {
        run(0.1, &r, &pk, 0);
        for (w = 0, r = 0; w < ncap; w++)
            r += (double)cap[w] * cap[w];
        r = sqrt(r / (ncap ? ncap : 1));
        best = r > best ? r : best;
    }
    chord(0);
    vsynth_set(VP_ARP_ON, 0);
    run(9.0, &r, &pk, 0);
    return best;
}

static int cmp_d(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return x < y ? -1 : x > y;
}

static uint8_t mem_main[VS_MEM_BYTES];
static double steal_ratio[5];

/* M14 (Part 3.1): the LFO on FILTER must be audible. Each stock preset holds C4 for 3 s with LFO TARGET FILTER, RATE 64, DEPTH 127, and again with DEPTH 0 (the same
 * note, the same envelope). Per 46 ms window the brightness is the sum of the second differences over the sum of the samples (about the sound's
 * high-frequency share: a filter sweep moves it a lot). The LFO's effect = the largest |ln(brightness with LFO / brightness without)| over the windows
 * (after the first 0.1 s) where both sounds are still above a floor: a sweep of about 4 octaves must change the brightness by at least LFO_MIN_RATIO on every
 * preset, whichever engine (a sound that CUT 20 itself changes by less than that, CHROME ARP, needs 0.6 of what the cutoff does). */
#define LFO_MIN_RATIO 1.6
#define LFO_WIN 64u                       /* windows of 2048 samples in 3 s */
static void lfo_windows(uint32_t p, int depth, int cut, double *br, double *en)
{
    const uint32_t win = 2048u / N, total = LFO_WIN * win;
    double d = 0, sa = 0;
    uint32_t b, i, n = 0, w = 0;
    int32_t prev = 0, prev2 = 0;
    vsynth_load(vsynth_stock(p));
    vsynth_render(buf, N, 4096);              /* (the loaded sound is taken at the next block: then the settings below stay) */
    vsynth_set(VP_ARP_ON, 0);
    if (cut >= 0)
        vsynth_set(VP_CUT, cut);
    vsynth_set(VP_LFO_DEST, LFO_FILTER);
    vsynth_set(VP_LFO_DEPTH, depth);
    vsynth_set(VP_LFO_RATE, 64);
    vsynth_set(VP_GLIDE, 0);
    vsynth_key(60, 1);
    for (b = 0; b < total; b++) {
        vsynth_render(buf, N, 4096);
        for (i = 0; i < 2 * N; i += 2) {
            double x = buf[i];
            d += fabs(x - 2.0 * prev + prev2);        /* (the second difference: it weighs the high harmonics, which a filter sweep moves) */
            sa += fabs(x);
            prev2 = prev;
            prev = buf[i];
        }
        if (++n == win) {
            br[w] = sa > 0 ? d / sa : 0;
            en[w++] = sa;
            d = sa = 0;
            n = 0;
        }
    }
    vsynth_key(60, 0);
    for (b = 0; b < 1800u; b++)
        vsynth_render(buf, N, 4096);        /* (the tail ends: 10 s) */
    vsynth_set(VP_LFO_DEPTH, 0);
}

static double lfo_ratio(const double *b1, const double *e1, const double *b2, const double *e2)   /* the largest change between two runs */
{
    double best = 1;
    uint32_t w;
    for (w = 2; w < LFO_WIN; w++)
        if (e1[w] > 2e6 && e2[w] > 2e6 && b1[w] > 0 && b2[w] > 0) {
            double r = b1[w] / b2[w], l = e1[w] / e2[w];   /* the brightness, and the loudness: a sweep can show as either */
            r = r < 1 ? 1 / r : r;
            l = l < 1 ? 1 / l : l;
            r = l > r ? l : r;
            best = r > best ? r : best;
        }
    return best;
}

/* the LFO's effect, and (*stat) what the cutoff alone does to this preset (CUT 20 against its own): a sound a filter hardly changes cannot show a sweep */
static double lfo_effect(uint32_t p, double *stat)
{
    static double bo[LFO_WIN], eo[LFO_WIN], bf[LFO_WIN], ef[LFO_WIN], bc[LFO_WIN], ec[LFO_WIN];
    lfo_windows(p, 127, -1, bo, eo);
    lfo_windows(p, 0, -1, bf, ef);
    lfo_windows(p, 0, 20, bc, ec);
    *stat = lfo_ratio(bc, ec, bf, ef);
    return lfo_ratio(bo, eo, bf, ef);
}

/* M16 Part 2.5: no pop (run last: it moves the noise's state) */
static void fuzz_pop(void)
{
    double r;
    uint32_t pk;
        {                                 /* M16 Part 2.5: no pop: at attack 0 a fuzzed note's first 5 ms peak is within 2 x its steady peak (M15: 11 .. 23 x) */
            static const char *const FZN[4] = {"NEON PAD", "E-GUITAR", "EDS", "POTATO"};
            uint32_t s, i, n, first;
            for (s = 0; s < 4u; s++) {
                double pk5 = 0, pks = 0;
                dry();
                vsynth_load(named(FZN[s]));
                vsynth_set(VP_ARP_ON, 0), vsynth_set(VP_ATK, 0), vsynth_set(VP_REV_MIX, 0), vsynth_set(VP_DLY_MIX, 0), vsynth_set(VP_CHO_MIX, 0);
                vsynth_set(VP_FUZZ, 127);
                run(0.6, &r, &pk, 0);
                vsynth_key(52, 1);
                run(1.0, &r, &pk, 0);
                for (first = 0; first < CAP && abs(cap[first]) < 256; first++)
                    ;
                for (i = first; i < first + 220u && i < CAP; i++)
                    pk5 = fabs((double)cap[i]) > pk5 ? fabs((double)cap[i]) : pk5;
                for (n = 13230; n < CAP; n++)
                    pks = fabs((double)cap[n]) > pks ? fabs((double)cap[n]) : pks;
                printf("fuzz 127 %-9s first 5 ms peak %8.0f, steady %8.0f: %.2f x\n", FZN[s], pk5, pks, pk5 / pks);
                check(pk5 < 2.0 * pks, "the fuzz's pop");
                vsynth_key(52, 0);
                run(3.0, &r, &pk, 0);
            }
        }
}

int main(void)
{
    uint8_t *mem = mem_main;
    uint32_t p;
    const char *dir = getenv("WAV");
    vsynth_start(mem, sizeof mem_main);
    vsynth_tempo(120);
    {                                     /* M7: the presets' loudness (LEVELS=1: and each one's LEVEL to match) */
        static double ld[64], sorted[64];
        uint32_t n = vsynth_presets();
        double med;
        for (p = 0; p < n; p++)
            ld[p] = sorted[p] = loudness(p);
        qsort(sorted, n, sizeof sorted[0], cmp_d);
        med = sorted[n / 2];
        for (p = 0; p < n; p++) {
            char name[VS_NAME + 1];
            uint32_t lv = vsynth_stock(p)->v[VP_LEVEL];
            memcpy(name, vsynth_stock(p)->name, VS_NAME);
            name[VS_NAME] = 0;
            if (getenv("LEVELS"))
                printf("level %2u %-12s loudest 100 ms %8.0f (median %8.0f) LEVEL %3u -> %3.0f\n", p, name, ld[p], med,
                       lv, lv + 12.0 * log2(med / ld[p]));
            check(ld[p] < med * 1.41 && ld[p] > med / 1.41, "a preset's level is more than 3 dB from the median");
        }
        printf("presets' loudness: %.0f .. %.0f, median %.0f (within 3 dB of it: %s)\n", sorted[0], sorted[n - 1], med,
               sorted[0] > med / 1.41 && sorted[n - 1] < med * 1.41 ? "yes" : "NO");
    }
    for (p = 0; p < vsynth_presets(); p++) {
        double r1, r2, r3, r4;
        uint32_t k1, k2, k3, k4, steps0, vmax;
        FILE *wav = 0;
        const struct vs_preset *pr = vsynth_stock(p);
        char name[VS_NAME + 1];
        memcpy(name, pr->name, VS_NAME);
        name[VS_NAME] = 0;
        if (dir) {
            char f[256];
            snprintf(f, sizeof f, "%s/%02u.raw", dir, p);
            wav = fopen(f, "wb");
        }
        vsynth_load(pr);
        vsynth_set(VP_ARP_ON, 0);
        chord(1);
        run(1.5, &r1, &k1, wav);
        chord(0);
        run(7.0, &r2, &k2, wav);                       /* released: the tail, then silence */
        run(0.5, &r3, &k3, wav);
        vmax = vsynth_stats()->voices;
        steps0 = vsynth_stats()->arp_steps;
        vsynth_set(VP_ARP_ON, 1);
        vsynth_set(VP_ARP_PAT, (int32_t)(p % 4u));
        vsynth_tempo(100 + p * 3);
        chord(1);
        run(2.0, &r4, &k4, wav);
        chord(0);
        vsynth_set(VP_ARP_ON, 0);
        vsynth_tempo(120);
        run(9.5, &r3, &k3, wav);
        run(0.5, &r3, &k3, wav);                       /* the last half second: silent */
        printf("%2u %-12s %-6s held rms %8.0f peak %8u  tail-end voices %u  arp steps %u rms %8.0f  end peak %u\n",
               p, name, vsynth_engine_name(pr->engine), r1, k1, vmax, vsynth_stats()->arp_steps - steps0, r4, k3);
        check(r1 >= 20000 || (p == 8 && r1 >= 3000), "too quiet");     /* (RISER: a 6 s attack) */
        check(k1 < 8388607, "clipped");
        check(!vmax, "a voice never ended");
        check(vsynth_stats()->arp_steps - steps0 >= 4 && r4 >= 1000, "the arpeggio");
        check(k3 <= 2000, "not silent at the end");
        if (wav)
            fclose(wav);
    }
    {                                     /* the arp's rates (1/8 triplets keep time), RANDOM, OCTAVES */
        static const uint32_t RATE_STEPS[RATES] = {8, 16, 24, 32};   /* in 4 s at 120 BPM */
        double r;
        uint32_t pk, st0, rt, n;
        vsynth_load(named("CHIP BLIP"));    /* CHIP BLIP: short (M8: 13th; M10.1: by name) */
        for (rt = 0; rt < RATES; rt++) {
            vsynth_key(60, 1);
            vsynth_key(64, 1);
            vsynth_set(VP_ARP_ON, 1);
            vsynth_set(VP_ARP_PAT, ARP_UP);
            vsynth_set(VP_ARP_RATE, (int32_t)rt);
            st0 = vsynth_stats()->arp_steps;
            run(4.0, &r, &pk, 0);
            n = vsynth_stats()->arp_steps - st0;
            printf("arp rate %u at 120 BPM: %u steps in 4 s (want %u)\n", rt, n, RATE_STEPS[rt]);
            check(n + 1u >= RATE_STEPS[rt] && n <= RATE_STEPS[rt] + 1u, "arp rate");
            vsynth_set(VP_ARP_ON, 0);
            vsynth_key(60, 0);
            vsynth_key(64, 0);
            run(1.0, &r, &pk, 0);
        }
        for (rt = 0; rt < 5; rt++)
            vsynth_key(60 + 2 * rt, 1);
        vsynth_set(VP_ARP_ON, 1);
        vsynth_set(VP_ARP_PAT, ARP_RANDOM);
        vsynth_set(VP_ARP_RATE, RATE_16);
        vsynth_set(VP_ARP_OCT, 2);
        st0 = vsynth_stats()->arp_steps;
        run(4.0, &r, &pk, 0);
        n = vsynth_stats()->arp_steps - st0;
        printf("arp RANDOM over 5 keys x 3 octaves: %u steps in 4 s\n", n);
        check(n >= 30, "RANDOM");
        vsynth_set(VP_ARP_ON, 0);
        vsynth_set(VP_ARP_OCT, 0);
        for (rt = 0; rt < 5; rt++)
            vsynth_key(60 + 2 * rt, 0);
        run(8.0, &r, &pk, 0);
    }
    {                                     /* M7: the effects, each alone, then all together */
        double rd, r;
        uint32_t pk;
        dry();
        run(0.5, &r, &pk, 0);             /* (the lines found silent: skipped from then on) */
        chord(1);
        run(1.0, &r, &pk, 0);
        run(1.0, &rd, &pk, 0);
        memcpy(dry_cap, cap, sizeof cap);
        check((fx_seen & 0x7Fu) == 0, "an effect at 0 ran (dry)");
        printf("%-26s held rms %8.0f  ran %02x (none: every effect at 0 skipped)\n", "dry", rd, fx_seen);
        chord(0);
        run(3.0, &r, &pk, 0);
        dry(), vsynth_set(VP_FUZZ, 127), effect_run("fuzz 127", FXB_FUZZ, rd, 3.0);
        dry(), vsynth_set(VP_FUZZ, 30), effect_run("fuzz 30", FXB_FUZZ, rd, 3.0);
        dry(), vsynth_set(VP_CRUSH, 127), effect_run("crush 127", FXB_CRUSH, rd, 3.0);
        dry(), vsynth_set(VP_TREM_DEPTH, 127), vsynth_set(VP_TREM_RATE, 90), effect_run("tremolo 127", FXB_TREM, rd, 3.0);
        dry(), vsynth_set(VP_PHA_MIX, 127), vsynth_set(VP_PHA_DEPTH, 127), vsynth_set(VP_PHA_RATE, 60),
            effect_run("phaser 127", FXB_PHASER, rd, 3.0);
        dry(), vsynth_set(VP_CHO_MIX, 127), vsynth_set(VP_CHO_DEPTH, 127), effect_run("chorus 127", FXB_CHORUS, rd, 3.0);
        dry(), vsynth_set(VP_DLY_MIX, 127), effect_run("delay 127 (feedback 64)", FXB_DELAY, rd, 8.0);
        dry(), vsynth_set(VP_DLY_MIX, 127), vsynth_set(VP_DLY_FB, 127), vsynth_set(VP_DLY_TIME, 0),
            effect_run("delay 127, feedback 127", FXB_DELAY, rd, 30.0);
        dry(), vsynth_set(VP_REV_MIX, 127), vsynth_set(VP_REV_SIZE, 127), effect_run("reverb 127 (size 127)", FXB_REVERB,
                                                                                     rd, 14.0);
        dry();
        vsynth_set(VP_FUZZ, 127), vsynth_set(VP_CRUSH, 127), vsynth_set(VP_TREM_DEPTH, 127);
        vsynth_set(VP_PHA_MIX, 127), vsynth_set(VP_PHA_DEPTH, 127), vsynth_set(VP_CHO_MIX, 127);
        vsynth_set(VP_DLY_MIX, 127), vsynth_set(VP_REV_MIX, 127);
        effect_run("all at 127", 0xFF, rd, 14.0);
        {                                 /* and nothing runs once silent with every mix back at 0 */
            double rr;
            dry();
            run(0.5, &rr, &pk, 0);
            run(1.0, &rr, &pk, 0);
            printf("after: every effect at 0 again (0.5 s on): ran %02x\n", fx_seen);
            check((fx_seen & 0x7Fu) == 0, "an effect at 0 still ran");
        }
    }
    {                                     /* M7: the drum kits' voices: every sound of 808 and CHIP, alone, then all */
        static const char *const IN[DR_N] = {"kick", "snare", "closed hat", "open hat", "clap", "tom low", "tom high",
                                             "rim"};
        uint32_t kit, i, pk, pk2;
        double r, rt;
        vsynth_load(vsynth_stock(0));
        for (kit = KIT_808; kit < KITS; kit++)
            for (i = 0; i < DR_N + 1u; i++) {
                uint32_t k;
                for (k = 0; k < DR_N; k++)
                    if (k == i || i == DR_N)
                        vsynth_drum(k % 8u, kit, k, 3, 127);
                run(0.3, &r, &pk, 0);
                run(2.0, &rt, &pk2, 0);
                run(0.5, &rt, &pk2, 0);               /* (2.3 .. 2.8 s after the hit: silent) */
                printf("drum %-4s %-10s rms %8.0f peak %8u  voices %u  then peak %u\n", kit == KIT_808 ? "808" : "CHIP",
                       i == DR_N ? "all eight" : IN[i], r, pk, vsynth_stats()->drum_voices_max, pk2);
                check(r > 20000 && pk < 8388607, "a drum sound");
                check(pk2 <= 2000 && vsynth_stats()->drum_voices == 0, "a drum sound that does not end");
            }
        check(vsynth_stats()->drum_voices_max <= VS_DRUM_VOICES, "more drum voices than its own");
    }
    /* ----------------------------------------------------------------------------------------- M11 */
    {                                     /* the new values of every stock preset are 0 (no stock sound changes in M11) */
        uint32_t k;
        for (p = 0; p < 30u; p++)      /* (M14: the five sounds after the first 30 have LFO / GLIDE values) */
            for (k = VP_N_V1; k < VP_N; k++)
                check(vsynth_stock(p)->v[k] == 0, "a stock preset has a new LFO / GLIDE value");
        printf("M11: each of the first 30 stock presets has LFO RATE / DEPTH / TARGET and GLIDE at 0\n");
    }
    {                                     /* the scales (BACKTRACK's scale guide uses vsynth_scale_mask; M14: SCALE lock and vsynth_snap are gone) */
        uint32_t bad = 0;
        check(vsynth_scale_mask(VSC_MAJOR, 0) == 0xAB5u && vsynth_scale_mask(VSC_MINOR, 9) == vsynth_scale_mask(VSC_MAJOR, 0),
              "A MINOR has the notes of C MAJOR");
        check(vsynth_scale_mask(VSC_PENT_MIN, 9) == vsynth_scale_mask(VSC_PENT_MAJ, 0), "A MIN PENTA has the notes of C MAJ PENTA");
        {                                 /* M15: CALL & RESPONSE's response lights the blues scale of the key ALGO chose (1 b3 4 b5 5 b7), all 12 keys, ALGO's transposition -5..+6 */
            int32_t key;
            for (key = -5; key <= 6; key++) {
                uint32_t t = (uint32_t)(key + 12) % 12u, want = 0, k;
                static const uint8_t IV[6] = {0, 3, 5, 6, 7, 10};
                for (k = 0; k < 6u; k++)
                    want |= 1u << ((t + IV[k]) % 12u);
                if (vsynth_scale_mask(VSC_BLUES, t) != want)
                    bad++;
            }
            check(vsynth_scale_mask(VSC_BLUES, 0) == (1u << 0 | 1u << 3 | 1u << 5 | 1u << 6 | 1u << 7 | 1u << 10), "the blues scale in C is C Eb F Gb G Bb");
            check(vsynth_scale_mask(VSC_BLUES, 7) == (1u << 7 | 1u << 10 | 1u << 0 | 1u << 1 | 1u << 2 | 1u << 5), "the blues scale in G is G Bb C Db D F");
            printf("M15: the blues scale mask of all 12 keys is 1 b3 4 b5 5 b7 (nothing was off: what the user found confusing was the two light levels)\n");
        }
        check(!bad, "a scale mask is wrong");
        printf("M11 scales: A MINOR = C MAJOR, A MIN PENTA = C MAJ PENTA (the scale guide's masks)\n");
    }
    {                                     /* MORPH: AMOUNT 0 is A bit for bit, 127 is B's values; another engine: A */
        uint32_t i, j, k, bad0 = 0, bad1 = 0, badn = 0, pairs = 0;
        struct vs_preset m;
        for (i = 0; i < vsynth_presets(); i++)
            for (j = 0; j < vsynth_presets(); j++) {
                const struct vs_preset *a = vsynth_stock(i), *b = vsynth_stock(j);
                if (a->engine != b->engine) {
                    vsynth_morph(&m, a, b, 127);
                    if (memcmp(&m, a, sizeof m))
                        badn++;
                    continue;
                }
                pairs++;
                vsynth_morph(&m, a, b, 0);
                if (memcmp(&m, a, sizeof m))
                    bad0++;
                vsynth_morph(&m, a, b, 127);
                for (k = 0; k < VP_N; k++)
                    if (m.v[k] != b->v[k])
                        bad1++;
                if (memcmp(m.name, a->name, VS_NAME) || m.engine != a->engine)
                    bad1++;
            }
        check(!bad0 && !bad1 && !badn, "MORPH ends");
        printf("M11 MORPH: %u same-engine pairs: AMOUNT 0 == A bit for bit (%u wrong), 127 == B's values (%u wrong); another engine: A (%u wrong)\n",
               pairs, bad0, bad1, badn);
    }
    {                                     /* VARY's rules */
        uint32_t i, k, v, rng = 12345u, bad = 0, nv = 0, moved = 0;
        for (i = 0; i < vsynth_presets(); i++) {
            const struct vs_preset *a = vsynth_stock(i);
            vsynth_load(a);                /* (vsynth_param: the engine's names and ranges) */
            for (v = 0; v < 50; v++) {
                struct vs_preset m;
                vsynth_vary(&m, a, 127, &rng);
                nv++;
                if (m.engine != a->engine || memcmp(m.name, a->name, VS_NAME) || m.v[VP_LEVEL] != a->v[VP_LEVEL] ||
                    m.v[VP_FUZZ] != a->v[VP_FUZZ] || m.v[VP_CRUSH] != a->v[VP_CRUSH] || m.version != a->version)
                    bad++;
                for (k = 0; k < VP_N; k++) {
                    const struct vs_param *q = vsynth_param(k);
                    if (m.v[k] < q->lo || m.v[k] > q->hi)
                        bad++;
                    if ((k == VP_CHO_MIX || k == VP_PHA_MIX || k == VP_DLY_MIX || k == VP_REV_MIX) && m.v[k] > a->v[k] + 16)
                        bad++;
                    if ((q->show == SHOW_NAMES || (k >= VP_ARP_PAT && k <= VP_ARP_GATE) || k >= VP_ARP_ON) && m.v[k] != a->v[k])
                        bad++;
                    if (m.v[k] != a->v[k])
                        moved++;
                }
                vsynth_vary(&m, a, 0, &rng);   /* VARY 0: no change */
                if (memcmp(&m, a, sizeof m))
                    bad++;
            }
        }
        check(!bad && moved > nv * 5u, "VARY broke a rule (or moved nothing)");
        printf("M11 VARY: %u variations at VARY 127: LEVEL, FUZZ, CRUSH, engine, name, named / ARP / LFO / GLIDE values kept, all in range, FX mixes +16 at most: %u wrong; %u values moved\n",
               nv, bad, moved);
    }
    {                                     /* VARY's loudness: 50 variations of every stock preset: the peak <= the loudest stock preset's + 1 dB */
        static uint8_t vmem[VS_MEM_BYTES];
        uint32_t i, v, worst = 0, loud = 0, rng = 777u, wi = 0;
        struct vs_preset wm;
        double r;
        for (v = 0; v < 2u; v++)           /* pass 0: the stock presets; pass 1: their variations */
            for (i = 0; i < vsynth_presets(); i++) {
                uint32_t k;
                for (k = 0; k < (v ? 50u : 1u); k++) {
                    struct vs_preset m = *vsynth_stock(i);
                    uint32_t pk;
                    if (v)
                        vsynth_vary(&m, vsynth_stock(i), 127, &rng);
                    m.v[VP_ARP_ON] = 0;
                    vsynth_stop();
                    vsynth_start(vmem, sizeof vmem);   /* (the effects' lines clear) */
                    vsynth_load(vsynth_stock(m.engine == VS_ANALOG ? 0 : 7));   /* (another engine for a block: the voices are killed) */
                    run(0.01, &r, &pk, 0);
                    vsynth_load(&m);
                    chord(1);
                    run(1.2, &r, &pk, 0);
                    chord(0);
                    if (!v)
                        loud = pk > loud ? pk : loud;
                    else {
                        if (pk > worst) {
                            worst = pk;
                            wi = i;
                            wm = m;
                        }
                    }
                }
            }
        printf("M11 VARY loudness: the loudest stock preset's peak %u, the loudest of %u variations %u (%+.2f dB)\n", loud,
               vsynth_presets() * 50u, worst, 20.0 * log10((double)worst / loud));
        if ((double)worst > loud * 1.122) {   /* (what the loudest variation changed) */
            uint32_t k;
            printf("   the loudest: a variation of %.12s:", vsynth_stock(wi)->name);
            for (k = 0; k < VP_N; k++)
                if (wm.v[k] != vsynth_stock(wi)->v[k])
                    printf(" [%u] %u->%u", k, vsynth_stock(wi)->v[k], wm.v[k]);
            printf("\n");
        }
        check((double)worst <= loud * 1.122, "a variation is more than 1 dB louder than the loudest stock preset");
        vsynth_stop();
        vsynth_start(mem_main, sizeof mem_main);
        vsynth_tempo(120);
    }
    {                                     /* LFO, GLIDE: the pitch and the cutoff measured; the steal click */
        static uint8_t xmem[VS_MEM_BYTES];
        struct vs_preset t;
        uint32_t k;
        double r, fmin = 1e9, fmax = 0, f;
        uint32_t pk;
        vsynth_stop();
        vsynth_start(xmem, sizeof xmem);
        run(0.01, &r, &pk, 0);            /* (a block: the stop's all-off is seen before any key) */
        /* a sine on ANALOG, the filter open, every effect off: the frequency from zero crossings (interpolated) in 40 ms windows */
        t = *named("E-GUITAR");
        t.v[VP_S0] = 3;                   /* SIN */
        t.v[VP_S1] = 0, t.v[VP_S2] = 0, t.v[VP_S3] = 0, t.v[VP_S4] = 0, t.v[VP_CUT] = 127, t.v[VP_RES] = 0, t.v[VP_FENV] = 64;
        t.v[VP_ATK] = 0, t.v[VP_SUS] = 127, t.v[VP_ARP_ON] = 0, t.v[VP_REL] = 20, t.v[VP_S6] = 0, t.v[VP_S7] = 0;
        for (k = VP_CHO_DEPTH; k <= VP_FUZZ; k++)
            if (k == VP_CHO_MIX || k == VP_TREM_DEPTH || k == VP_PHA_MIX || k == VP_CRUSH || k == VP_DLY_MIX || k == VP_FUZZ)
                t.v[k] = 0;
        t.v[VP_REV_MIX] = 0;
        t.v[VP_LFO_RATE] = 64, t.v[VP_LFO_DEPTH] = 127, t.v[VP_LFO_DEST] = LFO_PITCH;
        vsynth_load(&t);
        vsynth_key(81, 1);                /* A5, 880 Hz */
        run(0.3, &r, &pk, 0);
        {
            uint32_t w;
            for (w = 0; w < 40u; w++) {   /* 40 windows of 40 ms: 1.6 s (the LFO at 2.6 Hz: four periods) */
                uint32_t i, nc = 0;
                double tf = 0, tl = 0;
                run(0.04, &r, &pk, 0);
                for (i = 1; i < ncap; i++)
                    if (cap[i - 1] < 0 && cap[i] >= 0) {
                        double x = i - 1 + (double)(-cap[i - 1]) / (cap[i] - cap[i - 1]);
                        if (!nc)
                            tf = x;
                        tl = x, nc++;
                    }
                if (nc >= 5) {
                    f = (nc - 1) * 44100.0 / (tl - tf);
                    fmin = f < fmin ? f : fmin;
                    fmax = f > fmax ? f : fmax;
                }
            }
        }
        printf("M11 LFO PITCH depth 127: 880 Hz sine swings %.1f .. %.1f Hz (%.2f semitones each way; want about 1)\n", fmin, fmax,
               12.0 * log2(fmax / fmin) / 2.0);
        check(12.0 * log2(fmax / fmin) / 2.0 > 0.85 && 12.0 * log2(fmax / fmin) / 2.0 < 1.15, "LFO PITCH at depth 127 is not about +-1 semitone");
        vsynth_key(81, 0);
        run(0.5, &r, &pk, 0);
        {                                 /* depth 0: the pitch holds (no LFO), and the sound is the 0.10.7 sound */
            double a, b;
            t.v[VP_LFO_DEPTH] = 0;
            vsynth_load(&t);
            vsynth_key(81, 1);
            run(0.3, &r, &pk, 0);
            fmin = 1e9, fmax = 0;
            for (k = 0; k < 20u; k++) {
                uint32_t i, nc = 0;
                double tf = 0, tl = 0;
                run(0.04, &r, &pk, 0);
                for (i = 1; i < ncap; i++)
                    if (cap[i - 1] < 0 && cap[i] >= 0) {
                        double x = i - 1 + (double)(-cap[i - 1]) / (cap[i] - cap[i - 1]);
                        if (!nc)
                            tf = x;
                        tl = x, nc++;
                    }
                f = (nc - 1) * 44100.0 / (tl - tf);
                fmin = f < fmin ? f : fmin;
                fmax = f > fmax ? f : fmax;
            }
            a = fmin, b = fmax;
            printf("M11 LFO depth 0: %.1f .. %.1f Hz (steady)\n", a, b);
            check(b / a < 1.01, "LFO depth 0 moved the pitch");
            vsynth_key(81, 0);
            run(0.5, &r, &pk, 0);
        }
        {                                 /* FILTER: the cutoff moves (a saw through a low cutoff: the level swings), PITCH-only does not */
            double lo = 1e18, hi = 0, lo0 = 1e18, hi0 = 0;
            uint32_t pass;
            for (pass = 0; pass < 2u; pass++) {
                t.v[VP_S0] = 0;           /* SAW */
                t.v[VP_CUT] = 52, t.v[VP_RES] = 30;
                t.v[VP_LFO_DEPTH] = pass ? 0 : 127, t.v[VP_LFO_DEST] = LFO_FILTER, t.v[VP_LFO_RATE] = 64;
                vsynth_load(&t);
                vsynth_key(45, 1);
                run(0.3, &r, &pk, 0);
                for (k = 0; k < 40u; k++) {
                    uint32_t i;
                    double sum = 0;
                    run(0.04, &r, &pk, 0);
                    for (i = 0; i < ncap; i++)
                        sum += (double)cap[i] * cap[i];
                    sum = sqrt(sum / ncap);
                    if (pass)
                        lo0 = sum < lo0 ? sum : lo0, hi0 = sum > hi0 ? sum : hi0;
                    else
                        lo = sum < lo ? sum : lo, hi = sum > hi ? sum : hi;
                }
                vsynth_key(45, 0);
                run(0.5, &r, &pk, 0);
            }
            printf("M11 LFO FILTER depth 127: a saw's level swings %.0f .. %.0f (x%.2f); depth 0: x%.3f\n", lo, hi, hi / lo, hi0 / lo0);
            check(hi / lo > 1.5 && hi0 / lo0 < 1.1, "LFO FILTER does not move the cutoff");
        }
        {                                 /* GLIDE: the new note's pitch slides from the last note, reaching it within the time */
            uint32_t g;
            for (g = 0; g < 3u; g++) {
                static const uint32_t GL[3] = {40, 64, 100};   /* ~99, 254, 620 ms */
                double ms = GL[g] * GL[g] * 1000.0 / 16129.0, f0 = 0, fe = 0, fh = 0;
                uint32_t i, nc;
                double tf, tl;
                t.v[VP_S0] = 3, t.v[VP_CUT] = 127, t.v[VP_RES] = 0, t.v[VP_LFO_DEPTH] = 0, t.v[VP_GLIDE] = (uint8_t)GL[g];
                vsynth_load(&t);
                vsynth_key(60, 1);        /* C4, then C5 an octave up */
                run(0.3, &r, &pk, 0);
                vsynth_key(60, 0);
                run(0.4, &r, &pk, 0);
                vsynth_key(72, 1);
                run(0.012, &r, &pk, 0);   /* the first 12 ms: still near C4 */
                nc = 0, tf = tl = 0;
                for (i = 1; i < ncap; i++)
                    if (cap[i - 1] < 0 && cap[i] >= 0) {
                        double x = i - 1 + (double)(-cap[i - 1]) / (cap[i] - cap[i - 1]);
                        if (!nc)
                            tf = x;
                        tl = x, nc++;
                    }
                f0 = nc > 1 ? (nc - 1) * 44100.0 / (tl - tf) : 0;
                run(ms / 1000.0 / 2.0 - 0.012, &r, &pk, 0);
                run(0.03, &r, &pk, 0);     /* about half way */
                nc = 0, tf = tl = 0;
                for (i = 1; i < ncap; i++)
                    if (cap[i - 1] < 0 && cap[i] >= 0) {
                        double x = i - 1 + (double)(-cap[i - 1]) / (cap[i] - cap[i - 1]);
                        if (!nc)
                            tf = x;
                        tl = x, nc++;
                    }
                fh = nc > 1 ? (nc - 1) * 44100.0 / (tl - tf) : 0;
                run(ms / 1000.0 / 2.0 + 0.1, &r, &pk, 0);   /* past the time */
                run(0.04, &r, &pk, 0);
                nc = 0, tf = tl = 0;
                for (i = 1; i < ncap; i++)
                    if (cap[i - 1] < 0 && cap[i] >= 0) {
                        double x = i - 1 + (double)(-cap[i - 1]) / (cap[i] - cap[i - 1]);
                        if (!nc)
                            tf = x;
                        tl = x, nc++;
                    }
                fe = nc > 1 ? (nc - 1) * 44100.0 / (tl - tf) : 0;
                printf("M11 GLIDE %3u (%.0f ms): C4 -> C5: %.1f Hz at 12 ms, %.1f Hz half way, %.1f Hz after the time (C5 523.3)\n", GL[g], ms,
                       f0, fh, fe);
                check(f0 > 255 && f0 < 340 && fh > 330 && fh < 500 && fe > 520 && fe < 527, "GLIDE");
                vsynth_key(72, 0);
                run(0.5, &r, &pk, 0);
            }
            t.v[VP_GLIDE] = 0;
        }
        {                                 /* the voice-steal click: the largest sample-to-sample jump in 20 ms after a steal, vs a normal note-on */
            static const char *const PADS[5] = {"NEON PAD", "DUSK STRINGS", "E-PIANO", "SAW STRINGS", "STAB 84"};
            uint32_t pd;
            for (pd = 0; pd < 5u; pd++) {
                double jump[2];
                uint32_t mode;
                for (mode = 0; mode < 2u; mode++) {   /* 0: a normal note-on (7 voices held, the 8th is free); 1: a steal (8 held, a 9th) */
                    uint32_t i, j, n_held = mode ? 8u : 7u;
                    int32_t last = 0, mx = 0;
                    vsynth_stop();
                    vsynth_start(xmem, sizeof xmem);
                    run(0.01, &r, &pk, 0);
                    t = *named(PADS[pd]);
                    t.v[VP_ARP_ON] = 0;
                    vsynth_load(&t);
                    for (i = 0; i < n_held; i++)
                        vsynth_key(48 + 4 * i, 1);
                    run(3.0, &r, &pk, 0);
                    vsynth_key(48 + 4 * n_held, 1);
                    run(0.05, &r, &pk, 0);
                    for (j = 0; j < (uint32_t)(0.02 * 44100); j++) {   /* (the first 20 ms after the note-on) */
                        int32_t d;
                        if (j == 0)
                            last = cap[0];
                        d = cap[j] - last;
                        d = d < 0 ? -d : d;
                        mx = d > mx ? d : mx;
                        last = cap[j];
                    }
                    jump[mode] = mx;
                }
                printf("M11 steal click, %-12s: largest sample-to-sample jump in 20 ms: normal note-on %.0f, steal %.0f (x%.2f)\n", PADS[pd],
                       jump[0], jump[1], jump[1] / (jump[0] + 1));
                steal_ratio[pd] = jump[1] / (jump[0] + 1);
                check(steal_ratio[pd] <= 2.0, "a voice steal clicks more than twice a normal note-on");
            }
        }
        vsynth_stop();
        vsynth_start(mem_main, sizeof mem_main);
        vsynth_tempo(120);
    }
    {                                     /* M14: the LFO on FILTER, every preset */
        double worst = 1e9;
        uint32_t n = vsynth_presets();
        printf("LFO TARGET FILTER, DEPTH 127, RATE 64: the largest change of the brightness it makes on a held C4 (x ratio, brightness or loudness), per preset\n");
        for (p = 0; p < n; p++) {
            double st, r = lfo_effect(p, &st), need = LFO_MIN_RATIO < st * 0.6 ? LFO_MIN_RATIO : st * 0.6;
            char name[VS_NAME + 1];
            memcpy(name, vsynth_stock(p)->name, VS_NAME);
            name[VS_NAME] = 0;
            printf("  lfo %2u %-12s %-6s x%6.2f   (the cutoff alone, CUT 20: x%6.2f)\n", p, name, vsynth_engine_name(vsynth_stock(p)->engine), r, st);
            worst = r < worst ? r : worst;
            check(r >= need, "the LFO on FILTER at DEPTH 127 is not clearly audible (change < LFO_MIN_RATIO, or 0.6 of what the cutoff alone does)");
        }
        printf("LFO on FILTER: the smallest effect over %u presets x%.2f (need x%.2f)\n", n, worst, LFO_MIN_RATIO);
    }
    fuzz_pop();
    printf("voices at most %u, notes %u: %s\n", vsynth_stats()->voices_max, vsynth_stats()->notes,
           fails ? "FAILURES" : "ALL PASS");
    return fails != 0;
}
