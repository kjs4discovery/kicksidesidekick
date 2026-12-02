/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M5 Part 3 (D030); M7 (D039): the mode screen and SYNTH mode's screens and controls. Included by ui.c (fm1-base's
 * unity build), after its drawing helpers and the NOT IMPLEMENTED pop-up. The sound is vsynth.c's, the drums synth.c's.
 *
 * The mode screen comes after the splash at every power-on: the mascot (the splash's logo), SONG LEARN, BACKTRACK and
 * SYNTH (M8, D050), the cursor on SONG LEARN; SELECT moves it, PLAY or EDIT chooses. HOME held 2 s from any screen, or Settings > Switch mode,
 * comes back here (the song stops, or the synth goes quiet and gives the song buffer back).
 *
 * SYNTH (M7, the map the user approved; docs/controls.md "M7"): the main screen shows the preset (big), the drum
 * pattern and the tempo. PRESET: the preset; SELECT: the tempo (60..200: the arp, the delay, the drums); K1..K4 on the
 * main screen: cutoff, resonance, reverb mix, delay mix (the bottom row shows the value while turned). EDIT: the next
 * edit page (after the last: the main screen); ALGO: the pages forward / back (from the main screen: the first / last);
 * K1..K4 on a page: its four settings; ENV / FX: the ENVELOPE / the first FX page (again: the main screen / the next
 * FX page); HOME (a tap): the main screen (on it: a hint).
 * SEQ: the drum pattern menu (SELECT, SEQ chooses, PLAY chooses and plays, HOME back); PLAY: the drums on / off;
 * ARP: the arpeggiator on / off; GLO: the controls, GLO again: SYNTH's settings (drum volume, drum kit); OCT- / OCT+:
 * the keys' octave. LFO, SCL, SAVE, REC: the NOT IMPLEMENTED pop-up (SAVE: M7.1).
 * Every screen is drawn from the parameter table (vsynth.h, vsynth_param): names, ranges and values. */
#include "vsynth.h"

enum { SY_MAIN, SY_PAGE, SY_MENU, SY_HELP, SY_SET, SY_SAVE };   /* (M10: SY_SAVE) */
/* M11: the order the EDIT / ALGO buttons step through the pages: LFO + GLIDE after ARP, MORPH last (the PG_* numbers stay) */
static const uint8_t PG_ORDER[VS_PAGES] = {PG_ENV, PG_FILTER, PG_SOUND_A, PG_SOUND_B, PG_ARP, PG_LFO, PG_FX1, PG_FX2, PG_FX3, PG_FX4,
                                           PG_MORPH};
static uint32_t pg_pos(uint32_t pg)
{
    uint32_t i;
    for (i = 0; i < VS_PAGES; i++)
        if (PG_ORDER[i] == pg)
            return i;
    return 0;
}
enum { M_LEARN, M_BACKTRACK, M_THEORY, M_SYNTH, MODES };   /* M8: the mode screen's choices, in order (M11: THEORY before SYNTH) */
/* M15: the visualizer box's views, SCL cycles them */
enum { VW_WAVE, VW_EQ, VW_VOICES, VW_XY, VW_SYNTHWAVE, VW_FIREWORKS, VW_OFF, VW_N };
#define QUICK_MS 1200u                   /* the bottom row shows a quick knob's value this long */
#define SY_SET_ROWS 4u                   /* SYNTH's settings: drum volume, drum kit, (M11) hold, (M17) drum strip */
static const uint8_t QUICK[4] = {VP_CUT, VP_RES, VP_REV_MIX, VP_DLY_MIX};
static const char *const KIT_NAME[KITS] = {"ACOUSTIC", "808", "CHIP"};

static struct {
    uint32_t mode_sel;                   /* the mode screen's cursor: M_LEARN, M_BACKTRACK, M_THEORY, M_SYNTH (M8: on SONG LEARN
                                          * whenever the screen opens) */
    uint32_t scr, back;                  /* SY_*; the screen the help / menu returns to */
    uint32_t page;                       /* SY_PAGE: PG_* */
    uint32_t preset, bpm;
    uint32_t menu_sel, set_row;
    uint32_t quick, quick_until;         /* the quick knob turned last (QUICK[]), shown until */
    int32_t acc[4];                      /* turns toward the next value of a short-range setting */
    uint8_t key_note[NKEYS];
    uint32_t shown;                      /* what the screen shows (a hash): redrawn when it changes */
    uint32_t drawn_scr;                  /* the screen last drawn (another one: cleared first) */
    uint32_t say_until;
    uint32_t sv_slot, sv_cursor, sv_confirm, sv_back;   /* M10: the SAVE screen: the slot, the name's cursor, the REPLACE question */
    char sv_name[VS_NAME + 1];
    /* M11 */
    uint8_t hold, scope, scope_only, vw;   /* HOLD; the visualizer box is on (SCL cycles its view vw, this session only: M15), only the box is drawn now */
    uint32_t vw_until;                   /* the view's name is shown until */
    uint32_t scope_ms;                   /* the box's last drawing */
    struct vs_preset mo_a;               /* MORPH: A, the sound as it was when the page was entered */
    uint32_t mo_b, mo_amt, mo_vary, mo_rng, mo_new;   /* B (a list index), AMOUNT, VARY, the PRNG, NEW's count */
} sy = {.bpm = 120};

static void synth_load(uint32_t i);
static void vz_reset(void);              /* M15: the visualizer box's state, fresh */
static uint32_t keys_of(uint32_t mask);   /* (btview.c, M8: the keys whose notes are in a pitch-class mask) */
static void bt_enter(void);              /* (bt.c, M8) */
static void bt_leave(void);
static void draw_legend(int32_t y, const char *t);   /* (ui.c, below) */

/* the synth settings, in the settings record (ui.c struct settings: synth[]) */
static uint32_t drum_vol_set(void) { return ui.set.synth[0] <= 10u ? ui.set.synth[0] : 7u; }
static uint32_t drum_kit_set(void) { return ui.set.synth[1] < KITS ? ui.set.synth[1] : KIT_ACOUSTIC; }
static int drum_strip_set(void) { return ui.set.synth[2] != 1u; }   /* M17: DRUM STRIP (0: ON, as every record before it holds; 1: OFF) */
static void drum_settings_apply(void)
{
    synth_drum_volume(drum_vol_set() * 127u / 10u);
    synth_drum_kit(drum_kit_set());
    player_stats.drum_kit = drum_kit_set();
}

/* ---------------------------------------------------------------- the mode screen --- */
static void draw_mode(void)
{
    /* M8 (D050): three choices under the mascot, a row each: SONG LEARN, BACKTRACK, SYNTH */
    static const char *const NAME[MODES] = {"SONG LEARN", "BACKTRACK", "THEORY PLAYGROUND", "SIMPLE SYNTH"};   /* (M14: SYNTH is SIMPLE SYNTH) */
    static const char *const SUB[MODES] = {"Play with a song", "jam over a band", "", "synth & drums"};
    char nug[16] = "";                   /* M14: THEORY PLAYGROUND's sub line counts its nuggets (pg_count), never a fixed number */
    uint32_t i;
    num_cat(nug, pg_count());
    text_cat(nug, " nuggets");
    lcd_fill(0, 0, 240, 240, LOGO_BG);
    cv_begin(240, 20, LOGO_BG);          /* M10.3: "KickSide - Your Musical SideKick" across the top, "Kick" bold in both words, the mascot under it */
    {
        static const char *const SEG[3] = {"Kick", "Side - Your Musical Side", "Kick"};
        const felucca_font_t *fb = &FONT_B, *fr = &FONT_S;   /* (FONT_S: Barlow Medium, the regular weight of FONT_B's Barlow Bold, same 15 px) */
        int32_t w = text_w(fb, SEG[0]) * 2 + text_w(fr, SEG[1]), x;
        if (w > 232) {                   /* the regular parts one font smaller; if it is still too wide, FONT_XS throughout (never cut) */
            fr = &FONT_XS;
            w = text_w(fb, SEG[0]) * 2 + text_w(fr, SEG[1]);
            if (w > 232) {
                fb = &FONT_XS;
                w = text_w(fb, SEG[0]) * 2 + text_w(fr, SEG[1]);
            }
        }
        x = (240 - w) / 2;
        cv_text(x, 2, fb, SEG[0], RGB(60, 50, 40));
        x += text_w(fb, SEG[0]);
        cv_text(x, fr == &FONT_XS ? 3 : 2, fr, SEG[1], RGB(60, 50, 40));
        x += text_w(fr, SEG[1]);
        cv_text(x, 2, fb, SEG[2], RGB(60, 50, 40));
    }
    cv_blit(0, 0);
    draw_logo_s(&ART_MASCOT, 20);
    cv_begin(60, 14, LOGO_BG);           /* M9: "modes:", in the subtitle colour (M11: beside the mascot: four choices need the rows under it) */
    cv_text(6, 0, &FONT_XS, "modes:", RGB(120, 108, 94));
    cv_blit(0, 142);
    for (i = 0; i < MODES; i++) {
        int sel = i == sy.mode_sel;
        cv_begin(232, 20, LOGO_BG);
        if (sel) {
            cv_rect(0, 0, 232, 20, C_HI);
            cv_rect(2, 2, 228, 16, RGB(40, 34, 28));
        }
        cv_text(10, 2, &FONT_B, NAME[i], sel ? C_WHITE : RGB(60, 50, 40));
        {
            const char *sb = i == M_THEORY ? nug : SUB[i];
            cv_text(222 - text_w(&FONT_XS, sb), 4, &FONT_XS, sb, sel ? C_HI : RGB(120, 108, 94));
        }
        cv_blit(4, 159u + i * 20u);
    }
}

/* M14 (the user's note): the keys play on the mode screen too: the stock preset PARKER on the synth (4 voices), started the first frame the screen
 * is up and stopped (the song buffer is the synth's memory) before any mode starts */
#define MODE_PRESET 3u                   /* PARKER: the stock list's 4th (E-PIANO, E-GUITAR, E-SITAR, PARKER) */
static void mode_keys(uint32_t keys)
{
    uint32_t k;
    if (!vsynth_active()) {
        vsynth_start(dec, sizeof dec);
        vsynth_voices(4);
        vsynth_load(pl_get(MODE_PRESET));
        vsynth_set(VP_ARP_ON, 0);
    }
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys ^ ui.keys) & bit) {
            if (keys & bit)
                ui.key_note[k] = (uint8_t)(KEY_LOW + (int32_t)k + 12 * ui.oct);
            ui.key_route[k] = 0;         /* (a key still down when a mode starts: its release goes to the GM keys: harmless) */
            vsynth_key(ui.key_note[k], (keys & bit) != 0);
        }
    }
}

static void mode_keys_off(void)
{
    uint32_t t = plat_ms();
    if (!vsynth_active())
        return;
    vsynth_all_off();
    vsynth_stop();
    while (plat_ms() - t < 20u)
        ;
}

static void mode_choose(uint32_t m)
{
    uint32_t e;
    mode_keys_off();
    for (e = 0; e < NE; e++)             /* M10.2: the turns the mode screen did not use go before the mode starts (K3 changed SYNTH's reverb) */
        (void)plat_enc(e);
    ui.redraw = 1;
    if (m == M_LEARN) {                  /* SONG LEARN: the song list, as before */
        player_stats.mode = 1;
        ui.view = V_LIST;
        return;
    }
    if (m == M_BACKTRACK) {              /* M8: BACKTRACK (bt.c): its setup */
        bt_enter();
        return;
    }
    if (m == M_THEORY) {                 /* M12: THEORY PLAYGROUND (playground.c): its list, on BACKTRACK's engine */
        pg_enter();
        return;
    }
    player_stats.mode = 2;
    lib_release();                       /* (nothing open yet; the synth takes the song buffer) */
    vsynth_start(dec, sizeof dec);
    sy.hold = 0;                         /* M11: HOLD is off each time SYNTH is entered */
    sy.scope = sy.vw != VW_OFF;          /* M15: the visualizer box is on (by default), the view last chosen kept until power-off */
    vsynth_scope(sy.scope);
    vz_reset();
    sy.scr = SY_MAIN;
    sy.bpm = 120;
    vsynth_tempo(sy.bpm);
    synth_drum_tempo(sy.bpm);
    synth_drum_pattern(SYNTH_DRUM_DEFAULT);   /* (ROCK1 at every start, D041) */
    drum_settings_apply();
    synth_load(0);
    ui.view = V_SYNTH;
    sy.shown = 0xFFFFFFFFu;
}

/* back to the mode screen, from either mode */
static void mode_leave(void)
{
    vpop_close(0);                       /* M10: a value pop-up goes with the screen */
    if (bt.on) {                         /* M8: BACKTRACK: the song and the synth */
        if (pg.on)
            pg_leave();                  /* M12: THEORY PLAYGROUND: BACKTRACK's choices given back */
        bt_leave();
    } else if (vsynth_active()) {
        uint32_t t = plat_ms();
        synth_drums(0);
        vsynth_stop();                   /* (the song buffer is free again once a render running now has ended: a
                                          * block is 5.8 ms; a song opened next reads into it) */
        while (plat_ms() - t < 20u)
            ;
    } else {
        lm_off();                        /* M10.1: SONG LEARN's melody synth, if on (the song still plays: its layer is held) */
        lib_release();                   /* the song stops */
        keys_program(0);                 /* M10.3: the keys' default program again */
    }
    sy.mode_sel = M_LEARN;               /* (M8: the cursor on SONG LEARN, as at power-on) */
    sy.scope = sy.hold = 0;   /* M11, M14 (M15: sy.vw stays) */
    vsynth_scope(0);
    plat_lights_mid(0, 0);               /* (SCALE lock's key lights) */
    synth_panic();
    ui.loop_step = 0;
    player_stats.mode = 0;
    player_stats.mode_switches++;
    ui.view = V_MODE;
    ui.redraw = 1;
}

static void mode_input(uint32_t keys, uint32_t btn, uint32_t down)
{
    int32_t d = plat_enc(EN_SELECT);
    uint32_t e;
    (void)keys, (void)btn;
    for (e = 0; e < NE; e++)             /* M10.2: only SELECT is used here: the other encoders' turns are dropped each frame */
        if (e != EN_SELECT)
            (void)plat_enc(e);
    if (d) {                             /* (M8: three choices, a step a click) */
        sy.mode_sel = (uint32_t)clamp((int32_t)sy.mode_sel + d, 0, (int32_t)MODES - 1);
        ui.redraw = 1;
    }
    player_stats.mode_sel = sy.mode_sel;
    if (down & (1u << B_PLAY | 1u << B_EDIT))
        mode_choose(sy.mode_sel);
    plat_leds(1u << B_PLAY, 0);
}

/* -------------------------------------------------------------------- SYNTH mode --- */
static void synth_load(uint32_t i)
{
    uint32_t n = pl_count();             /* M10: the stock presets, then the saved ones (upreset.h) */
    sy.preset = i < n ? i : 0;
    vsynth_load(pl_get(sy.preset));   /* (its arpeggio on, when the preset has one) */
    player_stats.synth_preset = sy.preset;
}

static void synth_say(const char *a, const char *b)
{
    app_say(a, b);
    sy.say_until = plat_ms() + 1200u;
}

/* the buttons with a job on SYNTH's screen now (the rest open the pop-up) */
static uint32_t synth_jobs(void)
{
    uint32_t oct = 1u << B_OCTDN | 1u << B_OCTUP;
    switch (sy.scr) {
    case SY_MENU:                        /* SEQ / PLAY choose, HOME back; ARP and the octave as ever */
        return oct | 1u << B_SEQ | 1u << B_PLAY | 1u << B_HOME | 1u << B_ARP | 1u << B_FX | 1u << B_SEL | 1u << B_ENV;   /* (M15: FX, SCL, ENV: fill 1, fill 2, ending) */
    case SY_HELP:                        /* any button: back (GLO: the settings) */
        return ALL_BUTTONS;
    case SY_SET:                         /* PLAY / EDIT change, GLO / HOME back */
        return oct | 1u << B_PLAY | 1u << B_EDIT | 1u << B_GLO | 1u << B_HOME;
    case SY_SAVE:                        /* M10: SAVE saves (twice if the slot is taken), HOME goes back */
        return oct | 1u << B_SAVE | 1u << B_HOME;
    default:                             /* the main screen and the pages: all but REC (M10: SAVE has its job; M11: LFO and SCL have theirs) */
        return ALL_BUTTONS & ~(1u << B_REC);
    }
}

/* a turn of d on parameter p: 0..127 ranges 2 a click; short ones (up to 16 values) one a 2 clicks */
static void param_turn(uint32_t p, int32_t d, int32_t *acc)
{
    const struct vs_param *q = vsynth_param(p);
    if (q->hi - q->lo <= 15) {
        *acc += d;
        if (*acc < 2 && *acc > -2)
            return;
        d = *acc > 0 ? 1 : -1;
        *acc = 0;
    } else {
        d *= 2;
    }
    vsynth_set(p, vsynth_get(p) + d);
}

static void morph_enter(void);

static void synth_page(uint32_t scr, uint32_t page)
{
    if (scr == SY_PAGE && page == PG_MORPH && !(sy.scr == SY_PAGE && sy.page == PG_MORPH))
        morph_enter();                   /* M11: A = the sound as it is now */
    sy.scr = scr;
    sy.page = page;
    sy.acc[0] = sy.acc[1] = sy.acc[2] = sy.acc[3] = 0;
    sy.quick_until = 0;
}

/* ------------------------------------------------------------------ M11: MORPH --- */
/* A is the sound when the page was entered; B a preset of the same engine (ANALOG's and PHASE's parameters mean other things); AMOUNT
 * mixes them (vsynth_morph), VARY and NEW add a variation of the mix (vsynth_vary). The result is the RAM sound: nothing is written. */
static uint32_t mo_cands(void)
{
    uint32_t i, n = pl_count(), c = 0;
    for (i = 0; i < n; i++)
        if (pl_get(i)->engine == sy.mo_a.engine)
            c++;
    return c;
}

static uint32_t mo_list_index(uint32_t k)   /* the list index of the k-th preset with A's engine */
{
    uint32_t i, n = pl_count();
    for (i = 0; i < n; i++)
        if (pl_get(i)->engine == sy.mo_a.engine && k-- == 0)
            return i;
    return 0;
}

static void morph_apply(int vary)
{
    struct vs_preset r, b, t;
    if (!mo_cands())
        return;
    b = *pl_get(mo_list_index(sy.mo_b));
    vsynth_morph(&r, &sy.mo_a, &b, sy.mo_amt);
    if (vary) {
        t = r;
        vsynth_vary(&r, &t, sy.mo_vary, &sy.mo_rng);
    }
    vsynth_load(&r);
}

static void morph_enter(void)
{
    uint32_t k, nc;
    sy.mo_a = *vsynth_now();
    sy.mo_amt = 0;
    sy.mo_vary = 40;
    if (!sy.mo_rng)
        sy.mo_rng = 0x2F6E2B1u;          /* (the PRNG goes on from where it was: each NEW is another variation) */
    nc = mo_cands();
    sy.mo_b = 0;
    for (k = 0; k < nc; k++)             /* B: the first with A's engine that is not the preset being edited */
        if (mo_list_index(k) != sy.preset) {
            sy.mo_b = k;
            break;
        }
}

static void morph_turn(uint32_t k, int32_t d)
{
    uint32_t nc = mo_cands();
    if (k == 0 && nc) {                  /* B */
        sy.mo_b = (uint32_t)(((int32_t)sy.mo_b + d) % (int32_t)nc + (int32_t)nc) % nc;
        morph_apply(0);
    } else if (k == 1) {                 /* AMOUNT */
        sy.mo_amt = (uint32_t)clamp((int32_t)sy.mo_amt + 2 * d, 0, 127);
        morph_apply(0);
    } else if (k == 2) {                 /* VARY: how far a variation may go (heard with NEW) */
        sy.mo_vary = (uint32_t)clamp((int32_t)sy.mo_vary + 2 * d, 0, 127);
    } else if (k == 3 && nc) {           /* NEW: each detent a new variation of the current mix */
        sy.mo_new++;
        morph_apply(1);
    }
}

/* ------------------------------------------------------------------ M10 (D062): SAVE --- */
static const char SV_CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -";
#define SV_NCH (sizeof SV_CHARS - 1u)

static uint32_t sv_index(char c)
{
    uint32_t i;
    if (c >= 'a' && c <= 'z')
        c = (char)(c - 32);
    for (i = 0; i < SV_NCH; i++)
        if (SV_CHARS[i] == c)
            return i;
    return SV_NCH - 2u;                  /* (a character the editor has not: a space) */
}

static void save_open(void)
{
    const struct vs_preset *r = vsynth_now();
    int32_t cur = pl_slot(sy.preset);
    uint32_t k, first = UP_SLOTS;
    for (k = 0; k < VS_NAME; k++)        /* the current preset's name, to start with (padded with spaces) */
        sy.sv_name[k] = r->name[k] ? SV_CHARS[sv_index(r->name[k])] : ' ';
    sy.sv_name[VS_NAME] = 0;
    for (k = 0; k < UP_SLOTS && first == UP_SLOTS; k++)
        if (!upreset_used(k))
            first = k;
    sy.sv_slot = cur >= 0 ? (uint32_t)cur : first < UP_SLOTS ? first : 0;   /* a saved preset: its slot; else the first empty */
    sy.sv_cursor = 0;
    sy.sv_confirm = 0;
    sy.sv_back = sy.scr;
    sy.scr = SY_SAVE;
}

static void save_do(void)
{
    struct vs_preset p = *vsynth_now();  /* (the sound as it is now, with every edit: in RAM) */
    char t[24] = "";
    uint32_t k, n = VS_NAME;
    int e = -1;
    while (n && sy.sv_name[n - 1u] == ' ')
        n--;                             /* trailing spaces are not stored */
    for (k = 0; k < VS_NAME; k++)
        p.name[k] = k < n ? sy.sv_name[k] : 0;
    if (!n)
        for (k = 0; k < 6u; k++)
            p.name[k] = "PRESET"[k];
    p.version = VS_REC_VERSION;
    if (ui.flash_ok) {
        uint32_t t0 = plat_ms();
        synth_mute(1);                   /* a fade out (one block), the flash write, a fade in: no click */
        while (!synth_muted() && plat_ms() - t0 < 50u)
            ;
        e = upreset_save(sy.sv_slot, &p);
        synth_mute(0);
    }
    t[0] = 'U';
    t[1] = (char)('0' + (sy.sv_slot + 1u) / 10u);
    t[2] = (char)('0' + (sy.sv_slot + 1u) % 10u);
    if (e == 0) {
        char ti[24] = "SAVED ";
        text_cat(ti, t);
        player_stats.preset_saves++;
        synth_load(pl_index_of_slot(sy.sv_slot));   /* the sound goes on as the saved preset, now selected as U05 */
        sy.scr = sy.sv_back;
        sy.say_until = 0;
        vpop_keep(ti, vsynth_now()->name, "", 0);
    } else {
        sy.scr = sy.sv_back;
        vpop_keep("NOT SAVED", ui.flash_ok ? "the flash refused" : "no flash (RAM only)", "", 0);
    }
    sy.sv_confirm = 0;
}

/* the SAVE screen's input: SELECT the slot, K1 the name's cursor, K2 its character, SAVE saves (twice when the slot is taken),
 * HOME goes back with nothing written */
static void save_input(uint32_t down)
{
    int32_t d = plat_enc(EN_SELECT);
    if (d && !sy.sv_confirm)
        sy.sv_slot = (uint32_t)clamp((int32_t)sy.sv_slot + d, 0, (int32_t)UP_SLOTS - 1);
    d = plat_enc(EN_K1);
    if (d && !sy.sv_confirm)
        sy.sv_cursor = (uint32_t)clamp((int32_t)sy.sv_cursor + d, 0, (int32_t)VS_NAME - 1);
    d = plat_enc(EN_K2);
    if (d && !sy.sv_confirm) {
        int32_t i = (int32_t)sv_index(sy.sv_name[sy.sv_cursor]);
        i = ((i + d) % (int32_t)SV_NCH + (int32_t)SV_NCH) % (int32_t)SV_NCH;
        sy.sv_name[sy.sv_cursor] = SV_CHARS[i];
    }
    (void)plat_enc(EN_K3), (void)plat_enc(EN_K4), (void)plat_enc(EN_PRESET), (void)plat_enc(EN_ALGO);
    if (down & 1u << B_HOME) {           /* cancel: nothing written */
        sy.scr = sy.sv_back;
        sy.sv_confirm = 0;
        ui.redraw = 1;
    } else if (down & 1u << B_SAVE) {
        if (upreset_used(sy.sv_slot) && !sy.sv_confirm)
            sy.sv_confirm = 1;           /* "REPLACE U05 <name>?" */
        else
            save_do();
    }
}

static void synth_input(uint32_t keys, uint32_t btn, uint32_t down, uint32_t now)
{
    static const uint8_t KENC[4] = {EN_K1, EN_K2, EN_K3, EN_K4};
    uint32_t k, lit = 0;
    int32_t d;
    (void)btn;
    for (k = 0; k < NKEYS; k++) {        /* the keys play on every SYNTH screen (and with the pop-up open) */
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit)) {
            uint32_t raw = (uint32_t)clamp(KEY_LOW + (int32_t)k + 12 * ui.oct, 0, 127);
            sy.key_note[k] = (uint8_t)raw;
            vsynth_key(sy.key_note[k], 1);
            player_stats.key_note_last = sy.key_note[k];
        } else if (!(keys & bit) && (ui.keys & bit)) {
            vsynth_key(sy.key_note[k], 0);
        }
    }
    if (popup_input(down, ALL_BUTTONS & ~synth_jobs(), now))
        goto stats;
    if (down & (1u << B_OCTDN | 1u << B_OCTUP)) {
        char t[16] = "OCTAVE ";
        ui.oct = clamp(ui.oct + ((down >> B_OCTUP & 1u) ? 1 : 0) - ((down >> B_OCTDN & 1u) ? 1 : 0), -OCT_MAX, OCT_MAX);
        player_stats.keys_octave = ui.oct;
        snum_cat(t, ui.oct);
        synth_say("KEYS", ui.oct ? t : "OCTAVE 0");
    }
    if (down & 1u << B_ARP && sy.scr != SY_HELP && sy.scr != SY_SET) {   /* the arpeggiator on / off */
        static const uint8_t NEXT[3] = {2, 0, 1};   /* M15: OFF -> SYNC -> FREE -> OFF (1 is FREE, today's arp; 2 SYNC) */
        uint32_t a = NEXT[vsynth_get(VP_ARP_ON) % 3u];
        vsynth_set(VP_ARP_ON, (int32_t)a);
        synth_say(a == 2u ? "Arp: SYNC" : a == 1u ? "Arp: FREE" : "Arp: OFF", a == 2u ? "on the drums' grid" : a == 1u ? "free running" : "");
    }
    switch (sy.scr) {
    case SY_HELP:                        /* GLO: the settings; any other button (not the octave): back */
        if (down & 1u << B_GLO)
            sy.scr = SY_SET, sy.set_row = 0;
        else if (down & ~(1u << B_OCTDN | 1u << B_OCTUP))
            sy.scr = sy.back;
        goto stats;
    case SY_SET:                         /* SELECT the row; ALGO, PLAY or EDIT its value; GLO / HOME back (saved) */
        d = plat_enc(EN_SELECT);
        if (d)
            sy.set_row = (uint32_t)clamp((int32_t)sy.set_row + d, 0, (int32_t)SY_SET_ROWS - 1);
        d = plat_enc(EN_ALGO);
        if (down & (1u << B_PLAY | 1u << B_EDIT))
            d = 1;
        if (d && sy.set_row == 2u) {     /* M11: HOLD (this session only: not in the settings record) */
            sy.hold = !sy.hold;
            vsynth_hold(sy.hold);
        } else if (d) {
            if (sy.set_row == 3u)
                ui.set.synth[2] = (uint8_t)drum_strip_set();
            else if (sy.set_row == 0)
                ui.set.synth[0] = (uint8_t)clamp((int32_t)drum_vol_set() + d, 0, 10);
            else
                ui.set.synth[1] = (uint8_t)((drum_kit_set() + KITS + (d > 0 ? 1u : KITS - 1u)) % KITS);
            ui.set_dirty = 1;
            drum_settings_apply();
        }
        if (down & (1u << B_GLO | 1u << B_HOME)) {
            settings_save();
            sy.scr = sy.back;
        }
        goto stats;
    case SY_SAVE:                        /* M10: SAVE TO Unn */
        save_input(down);
        goto stats;
    case SY_MENU:                        /* the drum patterns: SELECT; SEQ chooses, PLAY chooses and plays; HOME back */
        d = plat_enc(EN_SELECT);
        if (d)
            sy.menu_sel = (uint32_t)clamp((int32_t)sy.menu_sel + d, 0, (int32_t)synth_patterns() - 1);
        if (down & (1u << B_FX | 1u << B_SEL | 1u << B_ENV)) {   /* M15: a fill (FX, SCL) or the ending (ENV), from the next bar line; the drums playing */
            uint32_t kind = down & 1u << B_FX ? 1u : down & 1u << B_SEL ? 2u : 3u;
            if (synth_drums_on()) {
                synth_drum_fill(kind);
                synth_say(kind == 3u ? "Ending at the next bar" : kind == 2u ? "Fill 2 at the next bar" : "Fill 1 at the next bar", "");
            } else {
                synth_say("Fills need drums", "press PLAY");
            }
            goto stats;
        }
        if (down & (1u << B_SEQ | 1u << B_PLAY)) {
            synth_drum_pattern(sy.menu_sel);
            if (down & 1u << B_PLAY)
                synth_drums(1);
            sy.scr = sy.back;
            synth_say(synth_drums_on() ? "DRUMS (NEXT BAR)" : "DRUMS (PLAY)", synth_pattern_name(sy.menu_sel));
        } else if (down & 1u << B_HOME) {
            sy.scr = sy.back;
        }
        goto stats;
    default:
        break;
    }
    /* the main screen and the edit pages */
    d = plat_enc(EN_PRESET);
    if (d) {
        int32_t n = (int32_t)pl_count();   /* (M10: the stock presets, then the saved ones) */
        char lab[24];
        synth_load((uint32_t)((((int32_t)sy.preset + d) % n + n) % n));
        pl_label(sy.preset, lab);
        if (sy.scr != SY_MAIN)           /* M15: no pop-up on the main screen (the preset's name is big there); every other page keeps it */
            vpop_show("Preset", lab, "", 0);   /* M10.1: the value pop-up */
    }
    d = plat_enc(EN_SELECT);
    if (d) {                             /* the tempo: 1 BPM a click, turned quickly 5 */
        int32_t step = (d > 1 || d < -1 || now - ui.tempo_ms < 90u) ? 5 : 1;
        ui.tempo_ms = now;
        sy.bpm = (uint32_t)clamp((int32_t)sy.bpm + step * d, 60, 200);
        vsynth_tempo(sy.bpm);
        synth_drum_tempo(sy.bpm);
        {
            char pv[16] = "";
            num_cat(pv, sy.bpm);
            text_cat(pv, " BPM");
            vpop_show("Tempo", pv, "", 0);   /* M10.1 */
        }
    }
    d = plat_enc(EN_ALGO);
    if (d) {                             /* the pages forward / back, through the main screen */
        int32_t p = sy.scr == SY_MAIN ? (d > 0 ? 0 : (int32_t)VS_PAGES - 1) : (int32_t)pg_pos(sy.page) + (d > 0 ? 1 : -1);
        if (p < 0 || p >= (int32_t)VS_PAGES)
            synth_page(SY_MAIN, 0);
        else
            synth_page(SY_PAGE, PG_ORDER[p]);   /* (M11: in PG_ORDER's order) */
    }
    if (down & 1u << B_EDIT)             /* the next page; after the last: the main screen */
        synth_page(sy.scr == SY_MAIN ? SY_PAGE : pg_pos(sy.page) + 1u < VS_PAGES ? SY_PAGE : SY_MAIN,
                   sy.scr == SY_MAIN ? PG_ORDER[0] : pg_pos(sy.page) + 1u < VS_PAGES ? PG_ORDER[pg_pos(sy.page) + 1u] : 0);
    if (down & 1u << B_ENV)              /* the ENVELOPE page; on it: the main screen */
        sy.scr == SY_PAGE && sy.page == PG_ENV ? synth_page(SY_MAIN, 0) : synth_page(SY_PAGE, PG_ENV);
    if (down & 1u << B_FX)               /* the first FX page; on an FX page: the next, after FX 4 the main screen */
        sy.scr == SY_PAGE && sy.page >= PG_FX1 && sy.page <= PG_FX4 ? (sy.page < PG_FX4 ? synth_page(SY_PAGE, sy.page + 1u)
                                                                                         : synth_page(SY_MAIN, 0))
                                                                    : synth_page(SY_PAGE, PG_FX1);
    if (down & 1u << B_LFO)              /* M11: the LFO + GLIDE page (from the main screen or any page); on it: the main screen */
        sy.scr == SY_PAGE && sy.page == PG_LFO ? synth_page(SY_MAIN, 0) : synth_page(SY_PAGE, PG_LFO);
    if (down & 1u << B_SEL) {            /* M15: SCL cycles the views: WAVEFORM, EQ, VOICES, STEREO XY, SYNTHWAVE, FIREWORKS, OFF (M16: RIPPLES gone); the name shows 1 s; the light is on while a view is */
        sy.vw = (uint8_t)((sy.vw + 1u) % VW_N);
        sy.scope = sy.vw != VW_OFF;
        vsynth_scope(sy.scope);
        sy.vw_until = now + 1000u;
        sy.scope_ms = 0;
        sy.shown = 0xFFFFFFFFu;
        ui.redraw = 1;
    }
    if (down & 1u << B_HOME) {           /* a tap: the main screen; from it the mode screen (held 2 s: the mode screen at once, ui.c) */
        if (sy.scr == SY_MAIN) {         /* M10.1: from the main screen a tap goes to the mode screen (released: a hold goes there too) */
            mode_leave();
            return;
        }
        synth_page(SY_MAIN, 0), sy.say_until = 0;
        if (sy.hold)
            vsynth_all_off();            /* M11: HOME lets a held chord go */
    }
    for (k = 0; k < 4u; k++) {           /* K1..K4: the main screen's quick four, or the page's */
        d = plat_enc(KENC[k]);
        if (!d)
            continue;
        if (sy.scr == SY_MAIN) {
            param_turn(QUICK[k], d, &sy.acc[k]);
            sy.quick = k;
            sy.quick_until = now + QUICK_MS;
            {                            /* M10.1: the value pop-up: the parameter's name and value (replaces the bottom row's) */
                char pv[16] = "";
                vsynth_value_text(pv, QUICK[k], vsynth_get(QUICK[k]));
                vpop_show(vsynth_param(QUICK[k])->name, pv, "", 0);
            }
        } else if (sy.page == PG_MORPH) {   /* M11 */
            morph_turn(k, d);
        } else {
            uint32_t p, i = 0;
            for (p = 0; p < VP_N; p++)
                if (vsynth_param(p)->page == sy.page && i++ == k)
                    break;
            if (p < VP_N)
                param_turn(p, d, &sy.acc[k]);
        }
    }
    if (down & 1u << B_SAVE)             /* M10: save this sound as a user preset */
        save_open();
    if (down & 1u << B_SEQ) {            /* the drum pattern menu */
        sy.back = sy.scr;
        sy.menu_sel = synth_drum_pattern_of();
        sy.scr = SY_MENU;
    }
    if (down & 1u << B_PLAY) {           /* the drums on / off */
        synth_drums(!synth_drums_on());
        synth_say("DRUMS", synth_drums_on() ? synth_pattern_name(synth_drum_pattern_of()) : "OFF");
    }
    if (down & 1u << B_GLO) {            /* the controls */
        sy.back = sy.scr;
        sy.scr = SY_HELP;
    }
stats:
    {
        const struct vs_stats *s = vsynth_stats();
        player_stats.synth_notes = s->notes;
        player_stats.synth_voices_max = s->voices_max;
        player_stats.arp_steps = s->arp_steps;
        player_stats.arp_grid_off = s->arp_grid_off;
        player_stats.lfo_sync = s->lfo_sync;
        player_stats.synth_peak = s->peak;
        player_stats.shift = 0;
        player_stats.fx_reverb = (uint32_t)vsynth_get(VP_REV_MIX);
        player_stats.fx_crush = (uint32_t)vsynth_get(VP_CRUSH);
        player_stats.arp_pattern = vsynth_get(VP_ARP_ON) ? (uint32_t)vsynth_get(VP_ARP_PAT) + 1u : 0;   /* (M6's) */
        player_stats.arp_rate = (uint32_t)vsynth_get(VP_ARP_RATE);
        player_stats.jam = player_stats.drum_on = (uint32_t)synth_drums_on();
        player_stats.drum_pattern = synth_drum_pattern_of();
        player_stats.drum_hits = player_stats.jam_notes = synth_drum_hits();
        player_stats.drum_voices_max = s->drum_voices_max;
        player_stats.fx_active = s->fx;
        player_stats.synth_page = sy.scr == SY_PAGE ? sy.page + 1u : sy.scr == SY_MAIN ? 0 : 0xF0u + sy.scr;
        player_stats.synth_engine = vsynth_now()->engine;
        player_stats.synth_bpm = sy.bpm;
        player_stats.synth_level = (uint32_t)vsynth_get(VP_LEVEL);
        player_stats.preset_used = upreset_count();
        player_stats.preset_sel = sy.preset;
        player_stats.save_screen = sy.scr == SY_SAVE ? 1u + sy.sv_confirm : 0;
        player_stats.save_slot = sy.sv_slot;
        player_stats.scl_kind = sy.scope;      /* (M14: the waveform box is shown; the field was SCALE lock's) */
        player_stats.hold = sy.hold;
        player_stats.mo_amt = sy.mo_amt;
        player_stats.mo_vary = sy.mo_vary;
        player_stats.mo_b = sy.mo_b;
        player_stats.mo_new = sy.mo_new;
        player_stats.lfo_depth = (uint32_t)vsynth_get(VP_LFO_DEPTH);
        player_stats.glide = (uint32_t)vsynth_get(VP_GLIDE);
        {
            char lab[24];
            pl_label(sy.preset, lab);
            vpop_text(player_stats.preset_name, lab, sizeof player_stats.preset_name);
            vpop_text(player_stats.next_text, sy.scr == SY_SAVE ? sy.sv_name : "", sizeof player_stats.next_text);   /* (the name
                                          * being edited, for the tests) */
        }
    }
    if (vsynth_get(VP_ARP_ON))
        lit |= 1u << B_ARP;
    if (synth_drums_on())
        lit |= 1u << B_PLAY;
    if (vsynth_get(VP_LFO_DEPTH))        /* M11: the LFO button's light follows DEPTH */
        lit |= 1u << B_LFO;
    if (sy.scope)                        /* M14: the SCL light follows the waveform box */
        lit |= 1u << B_SEL;
    player_stats.lit_keys = 0;
    player_stats.mid_keys = 0;
    player_stats.btn_lit = lit;          /* (for the tests: the buttons' lights) */
    plat_lights(lit, keys, synth_jobs() & ~(1u << B_HOME | 1u << B_GLO), 0, 1);
    plat_lights_mid(0, 0);
}

static uint32_t synth_hash(uint32_t now)
{
    uint32_t h = sy.scr * 7919u + sy.page * 131u + sy.preset * 2654435761u, k;
    const struct vs_preset *r = vsynth_now();
    for (k = 0; k < VP_N; k++)
        h = h * 31u + r->v[k];
    h = h * 31u + sy.bpm * 1031u + (uint32_t)(ui.oct + 8) * 65537u + sy.menu_sel * 17u + sy.set_row * 3u;
    h = h * 31u + sy.scope * 5u + sy.vw * 23u + (now < sy.vw_until) * 29u + sy.hold * 3u + sy.mo_b * 11u + sy.mo_amt * 13u + sy.mo_vary * 17u + sy.mo_new * 19u;   /* M11 */
    h = h * 31u + (uint32_t)synth_drums_on() * 5u + synth_drum_pattern_of() * 257u + synth_drum_beat() * 11u;
    h = h * 31u + drum_vol_set() * 13u + drum_kit_set() * 101u + (uint32_t)drum_strip_set() * 8191u + (now < sy.quick_until ? sy.quick + 1u : 0) * 999u +
        (now < sy.quick_until && !SV(S_HINT) ? vsynth_get(QUICK[sy.quick]) * 77u : 0);   /* (M10.2: OFF: the value is in the bottom row) */
    if (sy.scr == SY_SAVE) {             /* M10 */
        h = h * 31u + sy.sv_slot * 7u + sy.sv_cursor * 13u + sy.sv_confirm * 17u;
        for (k = 0; k < VS_NAME; k++)
            h = h * 31u + (uint8_t)sy.sv_name[k];
    }
    h = h * 31u + (now / HINT_PAGE_MS & 1u) * 3u;   /* M10.1: the bottom row's page */
    if (sy.scr == SY_HELP)
        h += now / 500u;                 /* (the CPU line) */
    return h ^ (now < sy.say_until ? 0x5A5A5A5Au : 0);
}

static int synth_dirty(uint32_t now)
{
    uint32_t h = synth_hash(now);
    if (!ui.redraw && h == sy.shown) {
        if ((sy.scope || synth_drums_on()) && sy.scr == SY_MAIN && now - sy.scope_ms >= 66u && !vpop.open) {   /* M14: the waveform box: 15 frames a second, the rest of the screen as it is */
            sy.scope_only = 1;
            return 1;
        }
        return 0;
    }
    sy.shown = h;
    return 1;
}

/* the top line: the screen's title, the preset's number (or the page's) on the right */
static void synth_top(const char *title, const char *right)
{
    int32_t room = 234 - text_w(&FONT_XS, right) - 6 - 8;   /* M10.1: a title that does not fit beside the right text: the next smaller font */
    vpop_text(player_stats.title_now, title, sizeof player_stats.title_now);   /* M10.1: for the tests */
    cv_begin(240, 32, C_BLACK);
    if (text_w(&FONT_B, title) <= room)
        cv_text(6, 4, &FONT_B, title, C_HI);
    else if (text_w(&FONT_XS, title) <= room)
        cv_text(6, 8, &FONT_XS, title, C_HI);
    else
        cv_text(6, 9, &FONT_T, title, C_HI);
    cv_text(234 - text_w(&FONT_XS, right), 8, &FONT_XS, right, C_DIM);
    cv_rect(0, 31, 240, 1, C_LINE);
    cv_blit(0, 0);
}

/* a parameter in one of the four K1..K4 places (2 x 2): its name, its value, a bar */
static void synth_cell_txt(uint32_t k, const char *name, const char *t, int32_t w, int hi)   /* w: the bar's length 0..104 */
{
    const felucca_font_t *f = text_w(&FONT_B, t) <= 100 ? &FONT_B : &FONT_XS;   /* (M11: a long value one font smaller) */
    cv_begin(116, 64, C_BLACK);
    cv_rect(0, 0, 116, 64, hi ? C_LINE : C_BLACK);
    cv_text(6, 4, &FONT_XS, name, C_GRAY);
    cv_text(110 - text_w(f, t), f == &FONT_B ? 22 : 26, f, t, C_WHITE);
    cv_rect(6, 46, 104, 6, RGB(60, 60, 66));
    cv_rect(6, 46, w, 6, C_HI);
    cv_text(6, 22, &FONT_T, k == 0 ? "K1" : k == 1 ? "K2" : k == 2 ? "K3" : "K4", C_DIM);
    cv_blit(2u + (k & 1u) * 120u, 40u + (k >> 1) * 70u);
}

/* a parameter in one of the four K1..K4 places (2 x 2): its name, its value, a bar */
static void synth_cell(uint32_t k, uint32_t p, int hi)
{
    const struct vs_param *q = vsynth_param(p);
    char t[16] = "", name[16] = "";
    int32_t v = vsynth_get(p);
    text_cat(name, q->name);
    vsynth_value_text(t, p, v);
    synth_cell_txt(k, name, t, q->hi > q->lo ? 104 * (v - q->lo) / (q->hi - q->lo) : 0, hi);
}

/* the message line (an action's answer), or the drums: the pattern, its beats, on / off */
static void synth_drum_line(uint32_t now, int32_t y)
{
    char t[40] = "";
    cv_begin(240, 24, C_BLACK);
    if (now < sy.say_until) {
        text_cat(t, ui.msg[0]);
        text_cat(t, ": ");
        text_cat(t, ui.msg[1]);
        text_in(0, 240, 4, &FONT_XS, t, C_WHITE);
    } else {
        uint32_t b, nb = synth_pattern_beats(synth_drum_pattern_of()), beat = synth_drum_beat();
        text_cat(t, "DRUMS ");
        text_cat(t, synth_pattern_name(synth_drum_pattern_of()));
        cv_text(6, 4, &FONT_XS, t, synth_drums_on() ? C_AMB : C_GRAY);
        for (b = 0; b < nb && b < 7u; b++)
            cv_rect(150 + (int32_t)b * 12, 7, 9, 9, synth_drums_on() && b == beat ? (b ? C_HI : C_WHITE) : C_LINE);
    }
    cv_blit(0, (uint32_t)y);
}

/* ---------------------------------------------------------------- M15: the visualizer box --- */
/* SCL cycles the views (this session only: sy.vw lasts until power-off, a mode left and entered again keeps it). The box is 220 x 100 at y 84 (M14's was 220 x 34); it is on
 * by default. All of it is drawn from vsynth's ring (the output's left and right, 11 kHz, 384 samples left / the newest 192 right: M14's ring plus 384 B), its voices and its
 * note-on log; the audio interrupt only writes the ring. */
static const char *const VW_NAME[VW_N] = {"WAVEFORM", "EQ", "VOICES", "STEREO XY", "SYNTHWAVE", "FIREWORKS", "OFF"};
#define VZ_Y 84
#define VZ_H 100
static const uint16_t VZ_COL[6] = {RGB(255, 90, 90), RGB(255, 200, 60), RGB(110, 230, 120), RGB(90, 170, 255), RGB(220, 120, 255), RGB(255, 255, 255)};
static struct {
    uint8_t eq_h[10], eq_pk[10], vm[8];  /* EQ's bars and their peak caps; VOICES' meters (px, by voice) */
    uint8_t flash, lv, nfw;              /* SYNTHWAVE's horizon flash (frames), the output level (0..100), the next firework slot */
    struct { uint8_t x, y, age, col, sz; } fw[4];   /* FIREWORKS: up to 4 bursts (age 0..14, 0xFF: none) */
    uint32_t seen;                       /* the note-on log read so far */
    int32_t h;                           /* the view's height now (VZ_H; less above the drum strip) */
    /* SYNTHWAVE (M16) */
    uint8_t ln_pos[6], ln_pc[6];         /* a note's coloured grid line on its way down (pos 1..255, 0: none), its pitch class */
    uint8_t nln, rate, mh, star;         /* the next line; how fast you play (0..255, falls away); the mountains' height; the shooting star's frames left */
    uint8_t run_lo, run_last, run_n;     /* a run upwards: its first and last note, its length */
    uint32_t gph, ms, note_ms;           /* the grid's phase (1/256 beat), the last frame's time, the last note-on's */
    uint32_t played, car_at, car_t0, surf_t0, surf_last;   /* ms played; when the next car is due; the car's and the surfer's start (0: none); the last surf */
} vz;

static void vz_reset(void)
{
    uint8_t lg[8];
    uint32_t i;
    for (i = 0; i < 4u; i++)
        vz.fw[i].age = 0xFFu;
    for (i = 0; i < 10u; i++)
        vz.eq_h[i] = vz.eq_pk[i] = 0;
    for (i = 0; i < 8u; i++)
        vz.vm[i] = 0;
    for (i = 0; i < 6u; i++)
        vz.ln_pos[i] = 0;
    vz.seen = vsynth_note_log(lg);
    vz.flash = vz.lv = vz.rate = vz.mh = vz.star = vz.run_n = 0;
    vz.car_t0 = vz.surf_t0 = 0;
    vz.h = VZ_H;
}

static void vz_note_on(uint32_t note, uint32_t now)
{
    vz.flash = 3;
    vz.fw[vz.nfw & 3u].x = (uint8_t)(30u + rnd_below(180u));      /* M16: anywhere, clear of the edges */
    vz.fw[vz.nfw & 3u].y = (uint8_t)(18u + rnd_below(44u));
    vz.fw[vz.nfw & 3u].age = 0;
    vz.fw[vz.nfw & 3u].col = (uint8_t)(note % 12u / 2u);
    vz.fw[vz.nfw & 3u].sz = (uint8_t)(2u + vz.lv / 40u);
    vz.nfw++;
    vz.ln_pos[vz.nln % 6u] = 1;
    vz.ln_pc[vz.nln % 6u] = (uint8_t)(note % 12u);
    vz.nln++;
    vz.rate = (uint8_t)(vz.rate > 223u ? 255u : vz.rate + 32u);
    if (note > vz.run_last && now - vz.note_ms < 500u) {         /* a fast run upwards: an octave or more of it: a shooting star */
        if (++vz.run_n >= 3u && note - vz.run_lo >= 12u && !vz.star)
            vz.star = 14, vz.run_n = 0, vz.run_lo = (uint8_t)note;
    } else {
        vz.run_lo = (uint8_t)note;
        vz.run_n = 0;
    }
    vz.run_last = (uint8_t)note;
    vz.note_ms = now;
}

/* the views' state a frame: the level, the note-ons since the last frame, the animations' ages */
static void vz_step(uint32_t now)
{
    uint8_t lg[8];
    uint32_t n = vsynth_note_log(lg), i, m = 0, dt = now - vz.ms;
    dt = dt > 200u ? 66u : dt;
    vz.ms = now;
    for (i = 0; i < 64u; i++) {
        int32_t v = vsynth_scope_at(VS_SCOPE_N - 1u - i);
        m += (uint32_t)(v < 0 ? -v : v);
    }
    m = m / 64u * 100u / 5000u;
    vz.lv = (uint8_t)(m > 100u ? 100u : m);
    if (n - vz.seen > 8u)
        vz.seen = n - 8u;
    for (; vz.seen != n; vz.seen++)
        vz_note_on(lg[vz.seen & 7u], now);
    for (i = 0; i < 4u; i++)
        if (vz.fw[i].age != 0xFFu && ++vz.fw[i].age >= 14u)
            vz.fw[i].age = 0xFFu;
    if (vz.flash)
        vz.flash--;
    vz.rate = (uint8_t)(vz.rate - (vz.rate + 23u) / 24u);
    vz.gph += dt * sy.bpm * (64u + vz.rate) / (60000u * 64u / 256u);
    for (i = 0; i < 6u; i++)
        if (vz.ln_pos[i])
            vz.ln_pos[i] = (uint8_t)(vz.ln_pos[i] > 244u - vz.rate / 16u ? 0u : vz.ln_pos[i] + 10u + vz.rate / 16u);
    {                                    /* the mountains: as high as the chord held is big */
        uint32_t held = (uint32_t)__builtin_popcount(ui.keys), want = held < 2u ? 0u : held > 5u ? 32u : held * 7u - 3u;
        vz.mh = (uint8_t)(vz.mh < want ? vz.mh + 3u > want ? want : vz.mh + 3u : vz.mh > want + 2u ? vz.mh - 2u : want);
    }
    if (vz.star)
        vz.star--;
    /* the longer you play: a car after 2 minutes (and each 2 more), the palms after 5; now and then the mascot surfs by (at most once in 3 minutes) */
    if (now - vz.note_ms < 5000u) {
        vz.played += dt;
        if (!vz.car_at)
            vz.car_at = 120000u;
        if (vz.played >= vz.car_at)
            vz.car_at += 120000u, vz.car_t0 = now;
        if (!vz.surf_t0 && now - vz.surf_last >= 180000u && !rnd_below(600u))
            vz.surf_t0 = vz.surf_last = now;
    }
}

static void vr(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)   /* cv_rect in the view's coordinates (0..VZ_H), squeezed to its height now, inside the box */
{
    int32_t y0 = y * vz.h / VZ_H, y1 = (y + h) * vz.h / VZ_H;
    if (x < 11)
        w -= 11 - x, x = 11;
    if (x + w > 229)
        w = 229 - x;
    if (w > 0)
        cv_rect(x, y0, w, y1 > y0 ? y1 - y0 : 1, c);
}

/* one band of the box: rows y .. y + h of the 100, a view at a time (the canvas holds 144 rows: all in one) */
static void vz_wave(void)
{
    uint32_t i, start = 0, peak = 1, n = 200;
    int32_t prev;
    for (i = 1; i + n < VS_SCOPE_N; i++)                 /* the first rising zero crossing in the older half */
        if (vsynth_scope_at(i - 1u) < 0 && vsynth_scope_at(i) >= 0) {
            start = i;
            break;
        }
    for (i = 0; i < n; i++) {
        int32_t v = vsynth_scope_at(start + i);
        uint32_t a = (uint32_t)(v < 0 ? -v : v);
        peak = a > peak ? a : peak;
    }
    if (peak < 400u)                                      /* (silence: a flat line, not the noise floor scaled up) */
        peak = 400u;
    vr(11, 50, 218, 1, C_LINE);
    prev = 50;
    for (i = 0; i < n; i++) {
        int32_t y = 50 - (int32_t)vsynth_scope_at(start + i) * 44 / (int32_t)peak, x = 12 + (int32_t)i * 216 / (int32_t)n, y0 = prev < y ? prev : y, y1 = prev < y ? y : prev;
        vr(x, y0, 2, y1 - y0 + 1, C_HI);             /* (a vertical run joins the points) */
        prev = y;
    }
}

/* EQ: 10 log-spaced bands (100 Hz .. 4.8 kHz at the ring's 11 kHz) by Goertzel over the newest 256 samples (a triangle window), each bar falls 6 px a frame, its cap 1 */
static void vz_eq(void)
{
    static const float C[10] = {1.996753f, 1.992328f, 1.981880f, 1.957256f, 1.899454f, 1.765060f, 1.459675f, 0.803688f, -0.413902f, -1.837371f};
    uint32_t b, i;
    for (b = 0; b < 10u; b++) {
        float s1 = 0.0f, s2 = 0.0f, c = C[b], p, q;
        uint32_t ip, l, l2, h;
        for (i = 0; i < 256u; i++) {
            float w = (float)(i < 128u ? i : 255u - i) * (1.0f / 128.0f), s0 = (float)vsynth_scope_at(128u + i) * w + c * s1 - s2;
            s2 = s1;
            s1 = s0;
        }
        p = s1 * s1 + s2 * s2 - c * s1 * s2;
        q = p * (1.0f / 4096.0f);
        ip = q >= 4.0e9f ? 0xFFFFFFFFu : q > 1.0f ? (uint32_t)q : 0u;
        l = ip ? 31u - (uint32_t)__builtin_clz(ip) : 0u;
        l2 = l * 2u + (l ? (ip >> (l - 1u)) & 1u : 0u);   /* 2 log2: a step is 1.5 dB */
        h = l2 > 12u ? (l2 - 12u) * 8u / 3u : 0u;   /* (the synth's output is quiet: about 10 -> 3,000 in the ring) */
        h = h > 92u ? 92u : h;
        vz.eq_h[b] = (uint8_t)(h > vz.eq_h[b] ? h : vz.eq_h[b] > 6u ? vz.eq_h[b] - 6u : 0u);
        vz.eq_pk[b] = (uint8_t)(h >= vz.eq_pk[b] ? h : vz.eq_pk[b] ? vz.eq_pk[b] - 1u : 0u);
        vr(12 + (int32_t)b * 22, 96 - vz.eq_h[b], 18, vz.eq_h[b] + 1, vz.eq_h[b] > 60u ? C_AMB : C_HI);
        vr(12 + (int32_t)b * 22, 94 - vz.eq_pk[b], 18, 2, C_WHITE);
    }
}

/* VOICES (M16): 6 meters, left to right: the 6 voices started last that still sound, the oldest on the left (a voice's envelope level; its note's name under it) */
static void vz_voices(void)
{
    uint8_t order[8];
    uint32_t i, j, note, n = 0;
    int32_t base = vz.h - 14;
    for (i = 0; i < 8u; i++) {
        uint32_t e = vsynth_voice_info(i, &note) >> 7, h = 255u - (255u - e) * (255u - e) / 255u;   /* (a concave scale: quiet notes still show) */
        h = h * 78u / 255u;
        vz.vm[i] = (uint8_t)(h > vz.vm[i] ? h : vz.vm[i] > 5u ? vz.vm[i] - 5u : 0u);
        if (e) {                          /* (by age, the oldest first) */
            for (j = n++; j > 0 && vsynth_voice_age(order[j - 1u]) > vsynth_voice_age(i); j--)
                order[j] = order[j - 1u];
            order[j] = (uint8_t)i;
        }
    }
    for (i = 0; i < 6u; i++) {
        char t[8] = "";
        int32_t x = 20 + (int32_t)i * 35, mh;
        uint32_t k = n > 6u ? n - 6u + i : i;
        int on = k < n;
        mh = on ? (int32_t)vz.vm[order[k]] * (base - 6) / 80 : 0;
        cv_rect(x, 4, 26, base - 3, C_LINE);
        cv_rect(x + 1, 5, 24, base - 5, C_BLACK);
        if (on) {
            cv_rect(x + 1, base - 1 - mh, 24, mh + 1, mh * 80 > 60 * (base - 6) ? C_AMB : C_HI);
            vsynth_voice_info(order[k], &note);
            text_cat(t, SHARP[note % 12u]);
            num_cat(t, note / 12u - 1u);
        } else {
            text_cat(t, "--");
        }
        text_in(x - 3, 32, base + 1, &FONT_T, t, on ? C_WHITE : C_DIM);
    }
}

/* STEREO XY: right against left, the newest 192 pairs as dots (older dim): a diagonal line in mono, a cloud with the chorus or the phaser */
static void vz_xy(void)
{
    uint32_t i, peak = 400;
    for (i = 0; i < 192u; i++) {
        int32_t l = vsynth_scope_at(192u + i), r = vsynth_scope_r_at(192u + i);
        uint32_t a = (uint32_t)(l < 0 ? -l : l), b = (uint32_t)(r < 0 ? -r : r);
        peak = a > peak ? a : peak;
        peak = b > peak ? b : peak;
    }
    vr(120, 4, 1, 92, C_LINE);
    vr(14, 50, 212, 1, C_LINE);
    for (i = 0; i < 192u; i++) {
        int32_t l = vsynth_scope_at(192u + i), r = vsynth_scope_r_at(192u + i);
        vr(120 + l * 100 / (int32_t)peak, 50 - r * 44 / (int32_t)peak, 2, 2, i < 120u ? RGB(120, 84, 24) : C_HI);
    }
}

/* the surfing mascot (M16): the mode screen's mascot at a third of its size, in an oval of its own background (a sticker on a board) */
static void vz_mascot(int32_t ox, int32_t oy)
{
    const uint8_t *p = MASCOT_RLE, *end = MASCOT_RLE + sizeof MASCOT_RLE;
    uint32_t x = 0, y = 0;
    while (p < end) {
        uint32_t c = *p >> 4, n = (*p & 15u) + 1u;
        if ((*p & 15u) == 15u)
            n = 16u + p[1], p++;
        p++;
        for (; n && y < MASCOT_H; n--) {
            int32_t dx = (int32_t)x / 3 - MASCOT_W / 6, dy = (int32_t)y / 3 - MASCOT_H / 6;
            if (!(x % 3u) && !(y % 3u) && dx * dx * 529 + dy * dy * 400 < 400 * 529)
                vr(ox + (int32_t)x / 3, oy + (int32_t)y / 3, 1, 1, MASCOT_PAL[c]);
            if (++x >= MASCOT_W)
                x = 0, y++;
        }
    }
}

/* a line from (x0, y0) to (x1, y1), as dots */
static void vz_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y1 - y0 : y0 - y1, n = dx > dy ? dx : dy, i;
    for (i = 0; i <= n; i++)
        vr(x0 + (x1 - x0) * i / (n ? n : 1), y0 + (y1 - y0) * i / (n ? n : 1), 1, 1, c);
}

/* SYNTHWAVE: a striped sunset over a perspective grid scrolling toward you, one cell a beat; the sun swells with the output level, a note-on flashes the
 * horizon. M16: each note sends a line in its pitch class's colour down the grid; a chord raises mountains; fast playing speeds the grid and brings stars;
 * M17: the drums change nothing here; and some things for those who keep playing */
static void vz_synthwave(uint32_t now)
{
    static const uint16_t WHEEL[12] = {RGB(255, 60, 60), RGB(255, 130, 40), RGB(255, 200, 40), RGB(220, 240, 50), RGB(130, 235, 60), RGB(50, 230, 130),
                                       RGB(50, 225, 220), RGB(50, 170, 255), RGB(90, 110, 255), RGB(160, 90, 255), RGB(230, 80, 235), RGB(255, 70, 150)};
    static const uint8_t PEAK[4][3] = {{40, 34, 100}, {74, 26, 60}, {172, 38, 84}, {206, 28, 64}};   /* x, half width, height (%) */
    const int32_t hy = 56;
    int32_t r = 30 + (int32_t)vz.lv / 6, k, i, ph = (int32_t)(vz.gph & 255u), x;
    vr(11, 1, 218, 98, RGB(10, 4, 28));
    for (i = 0; i < vz.rate / 16; i++) {                 /* the stars */
        uint32_t h = rnd_hash((uint32_t)i + 77u);
        if ((now / 130u + (uint32_t)i * 3u) % 7u)
            vr(14 + (int32_t)(h % 212u), 4 + (int32_t)((h >> 12) % 34u), 1 + (int32_t)(h >> 24 & 1u), 1, RGB(235, 235, 255));
    }
    if (vz.star)                                         /* the shooting star */
        for (k = 0; k < 14; k++)
            vr(40 + (14 - vz.star) * 11 - k * 3, 4 + (14 - vz.star) * 2 - k / 2, 3, 1, k < 4 ? C_WHITE : RGB(110, 110, 170));
    for (k = 1; vz.lv > 12 && k <= r + 6; k++) {         /* the glow */
        int32_t R = r + 6, hw = 0;
        while (hw < R && hw * hw + k * k < R * R)
            hw++;
        vr(120 - hw, hy - k, 2 * hw, 1, RGB(48, 8, 52));
    }
    for (k = 1; k <= r; k++) {                           /* the sun: rows up from the horizon, the lower ones striped */
        int32_t hw = 0;
        while (hw < r && hw * hw + k * k < r * r)
            hw++;
        if (k < r * 6 / 10 && k % 6 < 1 + k / 10)
            continue;
        vr(120 - hw, hy - k, 2 * hw, 1, RGB(255, (uint8_t)(60 + 140 * k / r), (uint8_t)(160 - 120 * k / r)));
    }
    for (x = 12; vz.mh && x < 228; x += 2) {             /* the mountains */
        int32_t top = 0;
        for (i = 0; i < 4; i++) {
            int32_t d = x > PEAK[i][0] ? x - PEAK[i][0] : PEAK[i][0] - x, t = d < PEAK[i][1] ? (PEAK[i][1] - d) * PEAK[i][2] / PEAK[i][1] : 0;
            top = t > top ? t : top;
        }
        top = top * vz.mh / 100;
        if (top) {
            vr(x, hy - top, 2, top, RGB(34, 10, 62));
            vr(x, hy - top, 2, 1, RGB(120, 90, 220));
        }
    }
    vr(11, hy, 218, 43, C_BLACK);
    for (i = 0; i < 6; i++) {                            /* the cross lines, nearer ones further apart */
        int32_t t = (i * 256 + ph) / 6, y = hy + 2 + 40 * t * t / 65536;
        vr(11, y, 218, 1, RGB(150, 30, 170));
    }
    for (i = -4; i <= 4; i++)                            /* the lines to the vanishing point */
        for (k = hy + 1; k < 98; k += 2)
            vr(120 + i * (k - hy) * 28 / 42, k, 1, 2, RGB(110, 24, 140));
    for (i = 0; i < 6; i++)                              /* the notes' lines */
        if (vz.ln_pos[i])
            vr(11, hy + 2 + 40 * vz.ln_pos[i] * vz.ln_pos[i] / 65536, 218, vz.ln_pos[i] > 150u ? 2 : 1, WHEEL[vz.ln_pc[i]]);
    if (vz.played >= 300000u)                            /* palms roll past both sides of the road */
        for (i = 0; i < 3; i++) {
            int32_t t = (int32_t)((now / 12u + (uint32_t)i * 85u) & 255u), y = hy + 2 + 40 * t * t / 65536, s = 4 + t / 9, side;
            for (side = -1; side <= 1; side += 2) {
                int32_t px = 120 + side * (30 + t * t / 800), ty = y - s;
                vz_line(px, y, px + side * s / 6, ty, RGB(20, 180, 150));
                for (k = -1; k <= 1; k += 2) {
                    vz_line(px + side * s / 6, ty, px + k * s / 2, ty + s / 5, RGB(30, 220, 170));
                    vz_line(px + side * s / 6, ty, px + k * s / 3, ty - s / 5, RGB(30, 220, 170));
                }
            }
        }
    if (vz.car_t0) {                                     /* a wireframe sports car of our own drives away up the grid */
        int32_t t = (int32_t)(now - vz.car_t0) / 20;
        if (t >= 220) {
            vz.car_t0 = 0;
        } else {
            int32_t s = 240 - t, w = 6 + s / 10, y = hy + 6 + 36 * s * s / 57600, cx = 120 + (s / 12) * ((t / 40) & 1 ? 1 : -1) / 2;
            const uint16_t c = RGB(80, 255, 240);
            vz_line(cx - w, y, cx + w, y, c);
            vz_line(cx - w, y, cx - w * 3 / 4, y - w / 3, c);
            vz_line(cx + w, y, cx + w * 3 / 4, y - w / 3, c);
            vz_line(cx - w * 3 / 4, y - w / 3, cx + w * 3 / 4, y - w / 3, c);
            vz_line(cx - w / 2, y - w / 3, cx - w / 3, y - w * 3 / 5, c);
            vz_line(cx + w / 2, y - w / 3, cx + w / 3, y - w * 3 / 5, c);
            vz_line(cx - w / 3, y - w * 3 / 5, cx + w / 3, y - w * 3 / 5, c);
            vr(cx - w * 3 / 4, y - w / 5, w / 3 + 1, 2, RGB(255, 60, 90));
            vr(cx + w * 5 / 12, y - w / 5, w / 3 + 1, 2, RGB(255, 60, 90));
        }
    }
    if (vz.surf_t0) {                                    /* the mascot surfs across the grid */
        int32_t t = (int32_t)(now - vz.surf_t0), mx = -34 + t / 18, y = 50 + ((t / 220) & 1);
        if (mx > 228) {
            vz.surf_t0 = 0;
        } else {
            vz_mascot(mx, y);
            vr(mx - 2, y + 44, 44, 3, RGB(255, 200, 60));
        }
    }
    vr(11, hy, 218, vz.flash ? 2 : 1, vz.flash ? C_WHITE : RGB(255, 80, 200));
}

/* FIREWORKS: a note-on launches a burst: its height and colour from the pitch, its size from the level (M12's pixel particles, up to 4 bursts) */
static void vz_fireworks(void)
{
    static const int8_t D[12][2] = {{64, 0}, {55, 32}, {32, 55}, {0, 64}, {-32, 55}, {-55, 32}, {-64, 0}, {-55, -32}, {-32, -55}, {0, -64}, {32, -55}, {55, -32}};
    uint32_t b, i;
    for (b = 0; b < 4u; b++) {
        int32_t a = vz.fw[b].age, rad = a * 3, sz = (int32_t)vz.fw[b].sz - (a > 10 ? 2 : a > 7 ? 1 : 0);
        if (vz.fw[b].age == 0xFFu)
            continue;
        sz = sz < 1 ? 1 : sz;
        for (i = 0; i < 12u; i++) {
            int32_t x = (int32_t)vz.fw[b].x + D[i][0] * rad / 64, y = (int32_t)vz.fw[b].y + D[i][1] * rad / 64 + a * a / 8;
            if (x > 11 && x < 227 && y > 1 && y < 98)
                vr(x, y, sz, sz, VZ_COL[vz.fw[b].col % 6u]);
        }
    }
}

/* M16: the drum strip under the view while the drums play: a lane for each instrument the pattern uses, its hits in the bar playing, the step lit as it plays */
static void vz_strip(int32_t y0, const uint16_t *words, uint32_t mask, uint32_t steps, uint32_t at)
{
    uint32_t i, s, lane = 0;
    int32_t pitch = 208 / (int32_t)steps, x0 = 16;
    cv_rect(11, y0, 218, 1, C_LINE);
    cv_rect(x0 + (int32_t)at * pitch, y0 + 1, pitch - 1, VZ_H - 2 - y0, RGB(48, 44, 40));
    for (i = 0; i < 8u; i++) {
        int32_t y = y0 + 3 + (int32_t)lane * 6;
        if (!(mask >> i & 1u))
            continue;
        for (s = 0; s < steps; s++) {
            uint32_t v = words[s] >> 2u * i & 3u;
            if (v)
                cv_rect(x0 + (int32_t)s * pitch + 1, y, pitch - 3, 4, s == at ? C_WHITE : v > 1u ? VZ_COL[i % 5u] : C_DIM);
            else
                cv_rect(x0 + (int32_t)s * pitch + pitch / 2 - 1, y + 2, 1, 1, C_LINE);
        }
        lane++;
    }
}

/* the box: the view chosen (SCL), at 15 frames a second; the rest of the screen stays as it is. M16: with the drums on the box splits: the view above,
 * shorter, the drum strip below (the view OFF: the strip alone) */
static void draw_viz_box(uint32_t now)
{
    uint16_t words[16];
    uint32_t steps = 16, at = 0, mask = 0;
    int drums = synth_drums_on() && drum_strip_set();   /* (M17: the strip OFF: the whole box stays the view's) */
    vz.h = VZ_H;
    cv_begin(240, VZ_H, C_BLACK);
    if (drums) {
        mask = synth_drum_strip(words, &steps, &at);
        vz.h = VZ_H - 4 - 6 * __builtin_popcount(mask);
    }
    if (sy.scope || drums) {
        cv_rect(10, 0, 220, VZ_H, C_LINE);
        cv_rect(11, 1, 218, VZ_H - 2, C_BLACK);
    }
    if (sy.scope) {
        vz_step(now);
        switch (sy.vw) {
        case VW_EQ: vz_eq(); break;
        case VW_VOICES: vz_voices(); break;
        case VW_XY: vz_xy(); break;
        case VW_SYNTHWAVE: vz_synthwave(now); break;
        case VW_FIREWORKS: vz_fireworks(); break;
        default: vz_wave(); break;
        }
    }
    if (drums)
        vz_strip(vz.h, words, mask, steps, at);
    player_stats.viz = (uint32_t)vz.h | mask << 8 | at << 16 | (uint32_t)vz.mh << 24;
    if (now < sy.vw_until)                               /* the view's name, one second */
        cv_text(16, 3, &FONT_XS, VW_NAME[sy.vw], C_WHITE);
    cv_blit(0, VZ_Y);
}

static void draw_synth_main(uint32_t now)
{
    const struct vs_preset *r = vsynth_now();
    char t[40] = "", name[VS_NAME + 1];
    uint32_t k;
    for (k = 0; k < VS_NAME; k++)
        name[k] = r->name[k];
    name[VS_NAME] = 0;
    if (pl_slot(sy.preset) >= 0) {       /* M10: a saved preset: "U05" */
        char lab[24];
        pl_label(sy.preset, lab);
        lab[3] = 0;
        text_cat(t, lab);
    } else {
        num_cat(t, sy.preset + 1u);
        text_cat(t, " / ");
        num_cat(t, vsynth_presets());
    }
    text_cat(t, "  ");
    text_cat(t, vsynth_engine_name(r->engine));
    synth_top("SIMPLE SYNTH", t);
    cv_begin(240, 50, C_BLACK);          /* the preset, big (M15: higher up: the visualizer box is taller) */
    text_in(0, 240, 0, &FONT_L, name, C_WHITE);
    t[0] = 0;
    num_cat(t, sy.bpm);
    text_cat(t, " BPM");
    if (vsynth_get(VP_ARP_ON)) {
        text_cat(t, "   ARP ");
        text_cat(t, vsynth_param(VP_ARP_RATE)->names[vsynth_get(VP_ARP_RATE)]);
    }
    if (ui.oct) {
        text_cat(t, "   OCT ");
        snum_cat(t, ui.oct);
    }
    text_in(0, 240, 35, &FONT_XS, t, C_GRAY);
    if (sy.hold)                         /* M11: HOLD, when on */
        cv_text(6, 35, &FONT_XS, "HOLD", C_AMB);
    cv_blit(0, 34);
    draw_viz_box(now);                   /* M15: the visualizer box (SCL), else the band is cleared */
    synth_drum_line(now, 188);
    if (!SV(S_HINT) && now < sy.quick_until) {   /* M10.2: Pop-ups OFF: the turned value in the bottom row again (as before M10.1) */
        char v[16] = "";
        t[0] = 0;
        text_cat(t, vsynth_param(QUICK[sy.quick])->name);
        vsynth_value_text(v, QUICK[sy.quick], vsynth_get(QUICK[sy.quick]));
        text_cat(t, " ");
        text_cat(t, v);
        draw_legend(Y_LEGEND, t);
    } else {
        draw_legend(Y_LEGEND, (now / HINT_PAGE_MS) & 1u ? "PRESET sound|SELECT tempo|EDIT pages" :
                              "K1-K4 quick|PLAY drums|SEQ pattern|GLO help");   /* (M11: the pages' row below names MORPH) */
    }
}

static void draw_synth_page(uint32_t now)
{
    char t[16] = "";
    uint32_t p, k = 0;
    num_cat(t, pg_pos(sy.page) + 1u);    /* (M11: the position in the EDIT / ALGO order) */
    text_cat(t, "/");
    num_cat(t, VS_PAGES);
    {                                    /* M10.1: the title names the preset being edited: "FX 2 - POTATO", "ENVELOPE - U05 ZUNJET" */
        char ti[48] = "", lab[24];
        text_cat(ti, vsynth_page_name(sy.page));
        text_cat(ti, " - ");
        pl_label(sy.preset, lab);
        text_cat(ti, lab);
        synth_top(ti, t);
    }
    if (sy.page == PG_MORPH) {           /* M11: B, AMOUNT, VARY, NEW */
        char b[24] = "NONE", amt[8] = "", vr[8] = "", nw[12] = "", cells[48] = "";
        uint32_t nc = mo_cands();
        if (nc)
            pl_label(mo_list_index(sy.mo_b), b);
        num_cat(amt, sy.mo_amt);
        num_cat(vr, sy.mo_vary);
        text_cat(nw, "#");
        num_cat(nw, sy.mo_new);
        synth_cell_txt(0, "B PRESET", b, 0, 0);
        synth_cell_txt(1, "AMOUNT A>B", amt, (int32_t)(104u * sy.mo_amt / 127u), 0);
        synth_cell_txt(2, "VARY", vr, (int32_t)(104u * sy.mo_vary / 127u), 0);
        synth_cell_txt(3, "NEW (turn)", nw, 0, 0);
        text_cat(cells, b);
        text_cat(cells, " ");
        text_cat(cells, amt);
        text_cat(cells, " ");
        text_cat(cells, vr);
        vpop_text(player_stats.cells_now, cells, sizeof player_stats.cells_now);
        if (!nc) {                       /* (the K1 cell's place is above; this line is the reason) */
            cv_begin(240, 24, C_BLACK);
            text_in(0, 240, 4, &FONT_XS, "NO PRESET WITH THE SAME ENGINE", C_AMB);
            cv_blit(0, 160);
        }
    } else {
        char cells[48] = "", v[16];
        for (p = 0; p < VP_N && k < 4u; p++)
            if (vsynth_param(p)->page == sy.page) {
                synth_cell(k++, p, 0);
                v[0] = 0;
                vsynth_value_text(v, p, vsynth_get(p));
                if (cells[0])
                    text_cat(cells, " ");
                text_cat(cells, v);
            }
        vpop_text(player_stats.cells_now, cells, sizeof player_stats.cells_now);   /* (for the tests) */
    }
    synth_drum_line(now, 184);
    draw_legend(Y_LEGEND, sy.page == PG_MORPH ? "MORPH K1 B|K2 mix|K3 vary|K4 new" : "K1-K4 set|EDIT next|ALGO pages|HOME main");
}

static void draw_synth_menu(void)
{
    uint32_t i, n = synth_patterns(), top = sy.menu_sel >= 7u ? sy.menu_sel - 6u : 0;
    synth_top("DRUM PATTERN", synth_drums_on() ? "playing: next bar" : "PLAY: choose, play");
    for (i = top; i < n && i < top + 7u; i++) {
        int sel = i == sy.menu_sel, cur = i == synth_drum_pattern_of();
        char t[24] = "";
        num_cat(t, synth_pattern_beats(i));
        text_cat(t, " beats");
        cv_begin(240, SET_ROW_H, C_BLACK);
        if (sel)
            cv_rect(2, 1, 236, SET_ROW_H - 2, C_LINE);
        cv_text(10, 3, &FONT_XS, synth_pattern_name(i), sel ? C_WHITE : cur ? C_AMB : C_GRAY);
        cv_text(230 - text_w(&FONT_XS, t), 3, &FONT_XS, t, cur ? C_AMB : C_DIM);
        cv_blit(0, 34 + (i - top) * SET_ROW_H);
    }
    draw_legend(188, "FX fill 1|SCL fill 2|ENV ending");   /* M15: while the drums play */
    draw_legend(Y_LEGEND, "SEQ choose|PLAY play|HOME back");
}

static void draw_synth_help(void)
{
    const char *rows[18][2];             /* M16: 7 rows on the left, 11 on the right (tools/texts.txt) */
    const char *(*L)[2] = rows, *(*R)[2] = rows + 7;
    uint32_t r, band;
    char t[32] = "CPU ";
    tx_table(TX_H_SYNTH, rows, 18u);
    synth_top("SYNTH CONTROLS", "any button: back");
    for (band = 0; band < 2u; band++) {  /* two bands of 90 rows (the canvas holds 144) */
        int32_t y0 = (int32_t)band * 90;
        cv_begin(240, 90, C_BLACK);
        cv_band(0, 90);
        for (r = 0; r < 7u; r++) {
            cv_text(6, 2 + (int32_t)r * 25 - y0, &FONT_XS, L[r][0], C_GRAY);
            cv_text(6, 14 + (int32_t)r * 25 - y0, &FONT_T, L[r][1], C_HI);
        }
        for (r = 0; r < 11u; r++) {
            cv_text(108, 2 + (int32_t)r * 16 - y0, &FONT_XS, R[r][0], C_GRAY);
            cv_text(160, 2 + (int32_t)r * 16 - y0, &FONT_XS, R[r][1], C_HI);
        }
        cv_blit(0, 34u + (uint32_t)y0);
    }
    cv_begin(240, 24, C_BLACK);
    num_cat(t, plat_cpu_pct());
    text_cat(t, "%");
    cv_text(6, 4, &FONT_XS, t, C_DIM);
    cv_blit(0, 214);
}

static void draw_synth_set(void)
{
    uint32_t i;
    char v[8] = "";
    synth_top("SYNTH SETTINGS", ui.flash_ok ? "saved when you leave" : "RAM ONLY");
    num_cat(v, drum_vol_set());
    for (i = 0; i < SY_SET_ROWS; i++) {
        int sel = i == sy.set_row;
        const char *val = i == 3u ? (drum_strip_set() ? "ON" : "OFF") : i == 2u ? (sy.hold ? "ON" : "OFF") : i ? KIT_NAME[drum_kit_set()] : v;
        cv_begin(240, SET_ROW_H, C_BLACK);
        if (sel)
            cv_rect(2, 1, 236, SET_ROW_H - 2, C_LINE);
        cv_text(10, (SET_ROW_H - 16) / 2, &FONT_B, i == 3u ? "Drum strip" : i == 2u ? "Hold" : i ? "Drum kit" : "Drum volume", sel ? C_WHITE : C_GRAY);
        cv_text(230 - text_w(&FONT_B, val), (SET_ROW_H - 16) / 2, &FONT_B, val, sel ? C_HI : C_AMB);
        cv_blit(0, 32 + i * SET_ROW_H);
    }
    draw_legend(Y_LEGEND, sy.set_row == 2u ? "HOLD: keys stay on|ALGO change|GLO back" : "SELECT row|ALGO change|GLO back");
}

/* the SAVE screen (M10): five slots around the chosen one, the name with its cursor, or the REPLACE question */
static void draw_synth_save(void)
{
    uint32_t i, top = sy.sv_slot >= 2u ? sy.sv_slot - 2u : 0;
    char t[16] = "SAVE TO U", nm[VS_NAME + 1];
    if (top > UP_SLOTS - 5u)
        top = UP_SLOTS - 5u;
    t[9] = (char)('0' + (sy.sv_slot + 1u) / 10u);
    t[10] = (char)('0' + (sy.sv_slot + 1u) % 10u);
    t[11] = 0;
    synth_top(t, sy.sv_confirm ? "SAVE = yes   HOME = no" : "SELECT: slot");
    for (i = 0; i < 5u; i++) {
        uint32_t s = top + i;
        char u[8] = "U", name[VS_NAME + 1];
        int sel = s == sy.sv_slot;
        u[1] = (char)('0' + (s + 1u) / 10u);
        u[2] = (char)('0' + (s + 1u) % 10u);
        u[3] = 0;
        upreset_name(s, name);
        cv_begin(240, 20, C_BLACK);
        if (sel)
            cv_rect(2, 1, 236, 18, C_LINE);
        cv_text(10, 2, &FONT_XS, u, sel ? C_HI : C_GRAY);
        cv_text(48, 2, &FONT_XS, name[0] ? name : "EMPTY", name[0] ? (sel ? C_WHITE : C_GRAY) : C_DIM);
        cv_blit(0, 34u + i * 20u);
    }
    cv_begin(240, 76, C_BLACK);
    if (sy.sv_confirm) {                 /* the slot holds a preset: replace it? */
        char q[40] = "REPLACE U", name[VS_NAME + 1];
        q[9] = (char)('0' + (sy.sv_slot + 1u) / 10u);
        q[10] = (char)('0' + (sy.sv_slot + 1u) % 10u);
        q[11] = 0;
        upreset_name(sy.sv_slot, name);
        text_cat(q, " ");
        text_cat(q, name);
        text_cat(q, "?");
        text_in(0, 240, 8, &FONT_B, q, C_WHITE);
        text_in(0, 240, 40, &FONT_XS, "SAVE = yes    HOME = no", C_AMB);
    } else {
        uint32_t k;
        int32_t x = 14, cx = 14, cw = 10;
        for (k = 0; k < VS_NAME; k++)
            nm[k] = sy.sv_name[k];
        nm[VS_NAME] = 0;
        cv_text(10, 2, &FONT_XS, "NAME", C_GRAY);
        for (k = 0; k < VS_NAME; k++) {  /* a character at a time: the cursor under one */
            char c[2] = {nm[k], 0};
            int32_t w = text_w(&FONT_M, c[0] == ' ' ? "-" : c);
            if (k == sy.sv_cursor)
                cx = x, cw = w;
            cv_text(x, 20, &FONT_M, c[0] == ' ' ? " " : c, C_WHITE);
            x += w + 2;
        }
        cv_rect(cx, 48, cw, 3, C_HI);
    }
    cv_blit(0, 138);
    draw_legend(Y_LEGEND, sy.sv_confirm ? "SAVE yes|HOME no" : "K1 cursor|K2 letter|SAVE save|HOME back");
}

static void draw_synth(void)
{
    uint32_t now = plat_ms();
    if (sy.scope_only && !ui.redraw && sy.scr == SY_MAIN && sy.drawn_scr == sy.scr * 16u + sy.page) {   /* M14: just the waveform box */
        sy.scope_only = 0;
        sy.scope_ms = now;
        draw_viz_box(now);
        return;
    }
    sy.scope_only = 0;
    sy.scope_ms = now;
    if (ui.redraw || sy.drawn_scr != sy.scr * 16u + sy.page) {
        lcd_fill(0, 0, 240, 240, C_BLACK);
        sy.drawn_scr = sy.scr * 16u + sy.page;
    }
    switch (sy.scr) {
    case SY_PAGE:
        draw_synth_page(now);
        break;
    case SY_MENU:
        draw_synth_menu();
        break;
    case SY_HELP:
        draw_synth_help();
        break;
    case SY_SET:
        draw_synth_set();
        break;
    case SY_SAVE:
        draw_synth_save();
        break;
    default:
        draw_synth_main(now);
        break;
    }
}
