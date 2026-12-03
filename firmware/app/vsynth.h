/* SPDX-License-Identifier: GPL-3.0-or-later */
/* SYNTH mode's sound (M5 Part 3, D030; M7 D039, D041, D042): a polyphonic synth on Felucca-Engines' ANALOG or PHASE
 * engine (MIT, firmware/vendor/felucca-engines), with our own voices, envelopes, effects, arpeggiator, presets and the
 * drum kits' synthesized voices (808: NOISE + our sine-sweep kick, CHIP: LOFI). The main loop sets (vsynth_*); the
 * audio interrupt renders (vsynth_render, from synth.c instead of EAS once vsynth_start ran). Learning mode and SYNTH
 * mode never run at once: the delay and reverb lines live in memory the caller gives (library.c's song buffer).
 *
 * M7: ONE parameter table (VS_PARAMS in vsynth.c: name, range, page, how it is shown) drives the edit pages
 * (synthui.c), the stock presets and the preset record; a preset's defaults are its record. The sound plays from a RAM
 * copy of the record (M7.1 saves from RAM only: the M5 lesson). */
#pragma once
#include <stdint.h>

#define VS_VOICES 8u                      /* the synth's voices */
#define VS_DRUM_VOICES 6u                 /* the drum kits' own (808, CHIP), never the synth's */
#define VS_REVERB_LEN 7040u               /* the reverb's lines (int16): 4 combs, 2 x 2 all-passes */
#define VS_MEM_BYTES (2u * 32768u * 2u + 2048u * 2u + VS_REVERB_LEN * 2u)   /* the delay's two lines, the chorus's,
                                                                           * the reverb's (int16) */
#define VS_MEM_BT (2u * 16384u * 2u + 2048u * 2u + VS_REVERB_LEN * 2u)   /* M8: BACKTRACK's: the delay's maximum
                                                                          * halved (0.37 s; a longer time halved) */
enum { VS_ANALOG, VS_PHASE, VS_ENGINES };   /* a preset's engine */

/* the parameters, in the record's order (vsynth.c VS_PARAMS has each one's name, range, page and display) */
enum {
    VP_ATK, VP_DEC, VP_SUS, VP_REL,                       /* ENVELOPE */
    VP_CUT, VP_RES, VP_FENV, VP_FTYPE,                    /* FILTER (PHASE: our filter after the engine) */
    VP_S0, VP_S1, VP_S2, VP_S3, VP_S4, VP_S5, VP_S6, VP_S7,   /* SOUND A, SOUND B: the engine's (vsynth_param) */
    VP_ARP_PAT, VP_ARP_RATE, VP_ARP_OCT, VP_ARP_GATE,     /* ARP */
    VP_CHO_DEPTH, VP_CHO_MIX, VP_TREM_RATE, VP_TREM_DEPTH,   /* FX 1 */
    VP_PHA_RATE, VP_PHA_DEPTH, VP_PHA_MIX, VP_CRUSH,      /* FX 2 */
    VP_DLY_TIME, VP_DLY_FB, VP_DLY_MIX, VP_FUZZ,          /* FX 3 */
    VP_REV_SIZE, VP_REV_DAMP, VP_REV_MIX, VP_LEVEL,       /* FX 4 */
    VP_ARP_ON,                                            /* no page: the ARP button */
    VP_LFO_RATE, VP_LFO_DEPTH, VP_LFO_DEST, VP_GLIDE,     /* M11: LFO + GLIDE (the record's old pad bytes: 0 = off / as before) */
    VP_N
};
#define VP_N_V1 37u                       /* M11: the values 0.10.7 knows (VP_ARP_ON is the last of them) */
/* M11: the pages. PG_LFO and PG_MORPH come after the old ones so their numbers stay; the order the buttons step through
 * them is synthui.c's (LFO after ARP, MORPH last). PG_MORPH has no parameters of its own. */
enum { PG_ENV, PG_FILTER, PG_SOUND_A, PG_SOUND_B, PG_ARP, PG_FX1, PG_FX2, PG_FX3, PG_FX4, PG_LFO, PG_MORPH, VS_PAGES,
       PG_NONE = 0xFF };
enum { LFO_PITCH, LFO_FILTER, LFO_BOTH, LFO_DESTS };   /* VP_LFO_DEST */
enum { SHOW_NUM, SHOW_BIP, SHOW_NAMES, SHOW_PLUS1 };   /* 0..hi; v - 64; names[v]; v + 1 */
struct vs_param {
    const char *name;
    uint8_t page, lo, hi, show;
    const char *const *names;             /* SHOW_NAMES */
};
enum { ARP_UP, ARP_DOWN, ARP_UPDOWN, ARP_RANDOM, ARP_MODES };   /* VP_ARP_PAT */
enum { RATE_4, RATE_8, RATE_8T, RATE_16, RATES };               /* VP_ARP_RATE */
enum { FXB_FUZZ, FXB_CRUSH, FXB_TREM, FXB_PHASER, FXB_CHORUS, FXB_DELAY, FXB_REVERB };   /* vs_stats.fx: ran */

/* the preset record (RAM; stock presets are this record in a const table; M7.1 saves it) */
#define VS_REC_VERSION 1u
#define VS_REC_BYTES 64u
#define VS_NAME 12u
struct vs_preset {
    uint8_t version, engine;              /* VS_REC_VERSION; VS_ANALOG / VS_PHASE */
    char name[VS_NAME];                   /* NUL-padded, up to 12 characters */
    uint8_t v[VP_N];                      /* the parameters, VP_* order */
    uint8_t pad[VS_REC_BYTES - 2u - VS_NAME - VP_N];
};

struct vs_stats {
    uint32_t notes;                       /* voices started */
    uint32_t voices, voices_max;          /* sounding now, the most at once */
    uint32_t arp_steps;
    uint32_t arp_grid_off, lfo_sync;      /* M15: the farthest an ARP SYNC step fell from the drums' grid (control ticks); the LFO's sync division now (1..5, 0 none) */
    uint32_t peak;                        /* the loudest output sample's magnitude (24-bit) since start */
    uint32_t fx;                          /* FXB_* bits: the effects that ran in the last block */
    uint32_t drum_hits, drum_voices, drum_voices_max;   /* the synthesized kits' */
};

/* M11: SCALE lock (SYNTH's SCL button; BACKTRACK's scale guide uses the same masks). Pure functions. */
enum { VSC_MAJOR, VSC_MINOR, VSC_MIXO, VSC_PENT_MAJ, VSC_PENT_MIN, VSC_BLUES, VSC_N };
uint32_t vsynth_scale_mask(uint32_t kind, uint32_t tonic);   /* bit pc: the pitch classes of the scale on that tonic (0..11) */

/* M11: MORPH (pure, host-tested). dst = a at amount 0 (bit-identical), b at 127; numeric values interpolate, named / switch
 * values take b's from 64. A and B must have the same engine (else dst = a). VARY: each numeric value offset by up to
 * +-(vary / 127 x 25 %) of its range, from *rng; never LEVEL, FUZZ, CRUSH, the ARP, LFO and GLIDE values, the engine or the name;
 * no FX mix up by more than 16. */
void vsynth_morph(struct vs_preset *dst, const struct vs_preset *a, const struct vs_preset *b, uint32_t amount);
void vsynth_vary(struct vs_preset *dst, const struct vs_preset *base, uint32_t vary, uint32_t *rng);

/* the stock presets and the parameters */
uint32_t vsynth_presets(void);
const struct vs_preset *vsynth_stock(uint32_t i);
int vsynth_record(struct vs_preset *dst, const void *src, uint32_t n);   /* a record read back (M7.1): checked, an
                                                                           * older version's new parameters from the
                                                                           * defaults; 0 ok */
const struct vs_param *vsynth_param(uint32_t p);   /* VP_S0..S7: the engine's names and ranges */
const char *vsynth_page_name(uint32_t pg);
const char *vsynth_engine_name(uint32_t e);
void vsynth_value_text(char *d, uint32_t p, int32_t v);   /* v as the page shows it (d: >= 12 bytes) */

/* main loop */
void vsynth_start(void *mem, uint32_t bytes);   /* bytes >= VS_MEM_BYTES, 4-aligned; from then on synth.c renders this
                                                 * (M8: VS_MEM_BT..: the delay's maximum halved); 8 voices */
void vsynth_voices(uint32_t n);           /* M8: the voices the keys may take, 1..VS_VOICES (BACKTRACK: 4) */
int vsynth_active(void);
void vsynth_stop(void);                   /* EAS renders again; the memory is free once a render running now ends */
void vsynth_load(const struct vs_preset *p);   /* the sound now: a copy into RAM */
const struct vs_preset *vsynth_now(void); /* the RAM copy (what plays) */
int32_t vsynth_get(uint32_t p);
void vsynth_hold(int on);                 /* M11: HOLD (latch): released keys keep sounding; the next key after all are up starts a new
                                           * chord; off: everything released. Session only (not in the record) */
void vsynth_set(uint32_t p, int32_t v);   /* clamped to its range */
void vsynth_tempo(uint32_t bpm);          /* 60..200: the arp, the delay and the drums */
void vsynth_key(uint32_t note, int on);   /* a key: played, or given to the arpeggiator */
void vsynth_all_off(void);
#define VS_SCOPE_N 384u
void vsynth_grid(uint32_t ev, uint32_t c);   /* M15 (synth.c, the audio interrupt): the drums' clock: 0 stopped, 1 started, 2 a bar line at control tick c of this block */
void vsynth_scope(int on);                /* M14: record the output for the waveform box (SYNTH's SCL) */
uint32_t vsynth_voice_age(uint32_t i);   /* M16: the order the voices started in (VOICES) */
int16_t vsynth_scope_r_at(uint32_t k);    /* M15: the right channel, for k = VS_SCOPE_N / 2 .. VS_SCOPE_N - 1 (the newest half) */
uint32_t vsynth_note_log(uint8_t *out8);  /* M15: notes started so far; out8[8]: the last 8 (the newest at index (count - 1) % 8) */
uint32_t vsynth_voice_info(uint32_t i, uint32_t *note);   /* M15: voice i's note and envelope level (0..32767; 0: silent) */
int16_t vsynth_scope_at(uint32_t k);      /* the last VS_SCOPE_N samples (11 kHz, 15 bits): k = 0 the oldest .. VS_SCOPE_N - 1 the newest */
void vsynth_gain(uint32_t q8);            /* M10.1: an overall gain on the output, 256 = 1 (to 288) (SONG LEARN's QUIET melody on this synth); any context */
const struct vs_stats *vsynth_stats(void);

/* the drums' synthesized kits (synth.c's sequencer calls these in the audio interrupt, before vsynth_render) */
enum { KIT_ACOUSTIC, KIT_808, KIT_CHIP, KITS };
enum { DR_KICK, DR_SNARE, DR_CHH, DR_OHH, DR_CLAP, DR_TOMLO, DR_TOMHI, DR_RIM, DR_N };
void vsynth_drum(uint32_t ctl, uint32_t kit, uint32_t inst, uint32_t vel, uint32_t vol);   /* a hit at control tick
                                                                           * ctl (0..7) of the next block; vel 1..3;
                                                                           * vol 0..127 */
void vsynth_drums_off(void);              /* (any context) */

void vsynth_render(int32_t *lr, uint32_t n, uint32_t master_q12);   /* audio interrupt: n stereo frames, 24-bit */
