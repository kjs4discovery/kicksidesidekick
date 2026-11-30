/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M13: COMPING LAB, the fourth item of THEORY PLAYGROUND. Included by ui.c after playground.c. A try-it build (docs/plan-M13.md).
 *
 * BACKTRACK's engine again (bt_load / bt_live: the switches are seamless, at a bar line for the level and the key, at a phrase for the progression and the
 * pattern): the progression is one of four backtracks' verse loops (1 POP, 15 MINOR, 24 JAZZ, 20 BLUES), the pattern is bt.style (a row of COMP_PATS,
 * tools/comp_patterns.txt), the level is bt.cplx. gen.c (song_comp_use) builds the harmony layer from the pattern's right-hand strings, the bass layer from
 * the left-hand ones and the drums from its groove; the player plays them on GM Acoustic Grand (both hands), the drums on the GM kit, quieter. Hands and
 * drums are the mute mask, changed at the next bar. The screen draws the pattern's squares with a playhead. */
#define CL_NPROG 4u
static const uint8_t CL_NUM[CL_NPROG] = {1, 15, 24, 20};          /* the backtracks' numbers */
static const char *const CL_PROG[CL_NPROG] = {"POP", "MINOR", "JAZZ", "BLUES"};
static const char *const CL_HANDS[3] = {"BOTH", "RIGHT ONLY", "LEFT ONLY"};
#define CL_LEVEL BT_CPLX_NAME            /* (index 1..3: SIMPLE, MEDIUM, BUSY) */
#define CL_QUIET_PCT 50u                 /* the drums play at this % of their loudness */
static struct {
    uint8_t k, hands, drums, stage;      /* the progression (0..3), BOTH / RIGHT ONLY / LEFT ONLY, drums on, the DO THIS bar's stage */
    uint8_t hp, dp, turns, pad_;         /* the hands and drums in the mute mask now (they follow at the next bar) */
    uint16_t cp[CL_NPROG];               /* the four backtracks' list indices (0xFFFF: not in the store) */
    uint32_t bar, h_g, h_t;    /* the bar the mute mask was last set in; what is on the screen (hashes) */
} cl;

/* ------------------------------------------------------------------------------ engine --- */
static void cl_mutes(void)
{
    cl.hp = cl.hands;
    cl.dp = cl.drums;
    ui.muted = 1u << 3 | (cl.hp == 1u ? 1u << 1 : cl.hp == 2u ? 1u << 2 : 0u) | (cl.dp ? 0u : 1u);
    player_mute(ui.muted);
}

static void cl_set_tempo(void)
{
    player_tempo(bt.bpm);
    vsynth_tempo(bt.bpm);
}

/* from pg_open (the kit's reset done): the first screen, stopped; 1: it cannot open */
static int comp_open(void)
{
    uint32_t i, k, n = 0;
    pg.phase = PH_PLAY;
    for (k = 0; k < CL_NPROG; k++) {
        cl.cp[k] = 0xFFFFu;
        for (i = 0; i < bt.n; i++) {
            const struct lib_item *it = bt_item(i);
            if (it && it->number == CL_NUM[k])
                cl.cp[k] = (uint16_t)i, n++;
        }
    }
    if (!n) {
        vpop_keep("Needs backtracks", "1 15 20 24", "", 0);
        return 1;
    }
    for (cl.k = 0; cl.cp[cl.k] == 0xFFFFu; cl.k++)
        ;
    cl.hands = cl.drums = cl.stage = cl.turns = 0;
    bt.prog = cl.cp[cl.k];
    bt.style = 1;                        /* POP EIGHTHS, MEDIUM, C, the pattern's tempo */
    bt.structure = BS_LOOP;
    bt.key = 0;
    bt.cplx = 2;
    bt.bpm_turned = 0;
    bt.bpm = COMP_PATS[bt.style].bpm;
    bt_sound(PG_EPIANO_PRESET);          /* (the keys' sound) */
    player_kit(0, 0, 0);                 /* both hands on GM Acoustic Grand, the drums on the GM kit */
    if (bt_load(0))
        return 1;
    cl_mutes();
    cl.bar = BT_NONE;
    return 0;
}

static void comp_input(uint32_t down, uint32_t now)
{
    int32_t d[NE], e, st = player_state();
    for (e = 0; e < (int32_t)NE; e++)
        d[e] = plat_enc((uint32_t)e);
    if (d[EN_K1]) {                      /* K1: the progression (the next one the store has) */
        uint32_t k = cl.k;
        do
            k = (k + (d[EN_K1] > 0 ? 1u : CL_NPROG - 1u)) % CL_NPROG;
        while (cl.cp[k] == 0xFFFFu);
        cl.k = (uint8_t)k;
        bt.w_prog = cl.cp[k];
        bt_vp(VK_PROG);
    }
    if (d[EN_K2]) {                      /* K2: the pattern; its tempo too, unless SELECT has been turned */
        bt.w_style = (uint32_t)bt_wrap((int32_t)bt.w_style + d[EN_K2], (int32_t)COMP_N);
        if (!bt.bpm_turned) {
            bt.bpm = COMP_PATS[bt.w_style].bpm;
            cl_set_tempo();
        }
        bt_vp(VK_STYLE);
    }
    if (d[EN_K3]) {                      /* K3: the level */
        bt.w_cplx = (uint32_t)clamp((int32_t)bt.w_cplx + d[EN_K3], 1, 3);
        bt_vp(VK_CPLX);
    }
    if (d[EN_K4]) {                      /* K4: the hands (at the next bar) */
        cl.hands = (uint8_t)bt_wrap((int32_t)cl.hands + d[EN_K4], 3);
        cl.stage = 2;
        vpop_show("Hands", CL_HANDS[cl.hands], "", 0);
    }
    if (d[EN_PRESET]) {                  /* PRESETS: the key */
        bt.w_key = (uint32_t)bt_wrap((int32_t)bt.w_key + d[EN_PRESET], 12);
        bt_vp(VK_KEY);
    }
    if (d[EN_SELECT]) {                  /* SELECT: the tempo */
        bt.bpm = (uint32_t)clamp((int32_t)bt.bpm + d[EN_SELECT], 60, 160);
        bt.bpm_turned = 1;
        cl_set_tempo();
        bt_vp(VK_TEMPO);
    }
    if (d[EN_K1] || d[EN_K2] || d[EN_K3] || d[EN_PRESET]) {
        bt.w_ms = now;                   /* (bt_live: the knobs still for BT_IDLE_MS: the next version is built) */
        cl.turns++;
        ui.sh_top_key = 0xFFFFFFFFu;
    }
    if (d[EN_ALGO])
        pg_not_here();
    if (cl.turns >= 4u && !cl.stage)
        cl.stage = 1;
    if (down >> B_SEQ & 1u) {            /* SEQ: the drums (at the next bar); ALBERTI has none */
        if (COMP_PATS[bt.w_style].drums)
            cl.drums = !cl.drums;
        vpop_show("Drums", !COMP_PATS[bt.w_style].drums ? "No drums for classical" : cl.drums ? "ON" : "OFF", "", 0);
    }
    if (down >> B_PLAY & 1u) {           /* start / stop */
        if (st == PL_STOPPED || st == PL_PAUSED)
            player_start(start_point(), player_count_in_of());
        else
            player_play(0);
        ui.redraw = 1;
    }
    if (down >> B_HOME & 1u)
        pg_to_list();
}

/* ----------------------------------------------------------------------------- the view --- */
/* where the music is: the bar of the loop, the step, the strings of this bar; the pattern and level playing (bt.style, bt.cplx) */
struct cl_view {
    const struct comp_pat *c;
    const char *rh, *lh;
    uint32_t bar, nbars, step, len, two;   /* the bar of the loop (0..), the loop's bars, the step (0xFF: none), steps a bar, a two-bar pattern */
};

__attribute__((noinline)) static void cl_look(struct cl_view *v, int playing)
{
    const struct song *s = ui.s;
    int32_t tk = player_tick(PL_LEAD_BEAT_MS);
    uint32_t lv = bt.cplx - 1u;
    v->c = &COMP_PATS[bt.style];
    v->len = v->c->steps * 4u;
    v->bar = 0;
    v->step = 0xFFu;
    const char *p = bt_item(bt.prog) ? bt_item(bt.prog)->numerals : "";
    for (v->nbars = 0; *p && *p != '|'; p++)   /* the chords of the verse (one a bar: the numerals before '|'; a loop of 8 bars of 4 chords shows the 4) */
        v->nbars += *p != ' ' && (!v->nbars || p[-1] == ' ');
    if (s && tk >= 0 && playing) {
        uint32_t b = (uint32_t)tk / s->bar_ticks;
        v->bar = b >= ui.a_bar ? (b - ui.a_bar) % v->nbars : 0u;
        v->step = (uint32_t)tk % s->bar_ticks * v->len / s->bar_ticks;
    }
    v->two = v->c->rh[lv][v->len + 1u] || v->c->lh[lv][v->len + 1u];
    v->rh = comp_bar(v->c->rh[lv], v->len, v->bar & 1u);
    v->lh = comp_bar(v->c->lh[lv], v->len, v->bar & 1u);
}

static const char *cl_do_text(void)
{
    static const char *const T[3] = {"Turn K2 for a new style, K3 for more notes", "Try K4: one hand at a time", "SEQ adds drums"};
    return player_state() == PL_STOPPED || player_state() == PL_PAUSED ? "Press PLAY to start" : T[cl.stage];
}

static void comp_tick(uint32_t now)
{
    int st = player_state();
    int32_t tk = player_tick(0);
    uint32_t bar = ui.s && tk >= 0 ? (uint32_t)tk / ui.s->bar_ticks : BT_NONE;
    struct cl_view v;
    bt_live();                           /* the progression, pattern, level and key switches */
    if (bar != cl.bar || st != PL_PLAYING) {
        cl.bar = bar;
        if (cl.hp != cl.hands || cl.dp != cl.drums)
            cl_mutes();                  /* hands and drums: at the next bar line */
    }
    cl_look(&v, st == PL_PLAYING);
    pg_stats();
    player_stats.pg_pad = v.step | (uint32_t)cl.drums << 8 | (uint32_t)cl.stage << 9 | (uint32_t)cl.hands << 12 | v.bar << 16;   /* (for the tests) */
    player_quiet(1u, CL_QUIET_PCT);
    (void)now;
}

/* ----------------------------------------------------------------------------- drawing --- */
static const char *const CL_DEG[7] = {"R", "3", "5", "8", "A", "6", "b7"};

/* one step's square at (x, y): lh the left hand (its notes labelled with their degree), ch the step's character, hot the playhead's, on the hand sounds */
__attribute__((noinline)) static void cl_square(int32_t x, int32_t y, int32_t w, int lh, char ch, int hot, int on)
{
    static const char DEGC[7] = {'R', 'T', 'F', 'O', 'A', 'S', '7'};
    const uint16_t c[3] = {lh ? COL_CH : C_HI, lh ? RGB(40, 112, 168) : DARK_AMB, lh ? RGB(26, 56, 84) : RGB(86, 52, 14)};   /* start, soft, held */
    uint32_t k;
    if (ch == '.') {
        frame_rect(x, y, w, 19, C_LINE);
        return;
    }
    if (ch == 'g') {
        cv_rect(x + w / 2 - 1, y + 9, 3, 3, on ? c[0] : C_DIM);
        return;
    }
    cv_rect(x, y, w, 19, !on ? C_LINE : ch == '-' ? c[2] : hot ? C_WHITE : ch == 'x' || (ch >= 'A' && ch <= 'Z') || ch == '7' ? c[0] : c[1]);
    if (lh && ch != '-' && on) {
        for (k = 0; k < 6u && DEGC[k] != (ch & ~0x20); k++)
            ;
        cv_text(x + (w - text_w(&FONT_T, CL_DEG[k])) / 2, y + 4, &FONT_T, CL_DEG[k], C_BLACK);
    }
}

/* the chord strip's four boxes: the bars of the loop's line of four (BLUES: the 12 bars in three lines), the one playing lit */
static void cl_strip(const struct cl_view *v, int playing)
{
    const struct song *s = ui.s;
    uint32_t i, line = v->bar / 4u;
    cv_begin(240, 30, C_BLACK);
    for (i = 0; i < 4u && s && line * 4u + i < v->nbars; i++) {
        int on = playing && line * 4u + i == v->bar, x = 24 + (int32_t)i * 54;
        cv_rect(x, 0, 52, 30, on ? C_HI : C_LINE);
        if (!on)
            cv_rect(x + 1, 1, 50, 28, C_BLACK);
        text_in(x, 52, 7, &FONT_B, chord_name(song_chord_at(s, (ui.a_bar + line * 4u + i) * s->bar_ticks)), on ? C_BLACK : C_WHITE);
    }
    cv_blit(0, 86);
}

static void cl_grid(const struct cl_view *v)
{
    static const char BEAT[8] = {'1', 'e', '&', 'a', '1', '.', 'a', 0};   /* "1 e & a" (16 steps) or "1 . a" (12) */
    uint32_t i, tri = v->c->steps == 3u, hp = cl.hp;
    int32_t pitch = tri ? 16 : 12, sw = pitch - 2;
    char t[4] = "";
    cv_begin(240, 55, C_BLACK);
    for (i = 0; i < v->len; i++) {
        int32_t x = 26 + (int32_t)i * pitch;
        t[0] = BEAT[tri * 4u + i % v->c->steps];
        cv_text(x + (sw - text_w(&FONT_T, t)) / 2, 0, &FONT_T, t, i % v->c->steps ? C_DIM : C_WHITE);
        cl_square(x, 13, sw, 0, v->rh[i], i == v->step, hp != 2u);
        cl_square(x, 33, sw, 1, v->lh[i], i == v->step, hp != 1u);
    }
    cv_text(2, 16, &FONT_XS, "RH", hp == 2u ? C_DIM : C_HI);
    cv_text(2, 36, &FONT_XS, "LH", hp == 1u ? C_DIM : COL_CH);
    if (v->step < v->len)                /* the playhead: the column outlined */
        frame_rect(25 + (int32_t)v->step * pitch, 12, sw + 2, 41, C_WHITE);
    if (v->two) {                        /* a two-bar pattern: the bar playing */
        t[0] = (char)('1' + (v->bar & 1u));
        cv_text(222, 16, &FONT_T, "BAR", C_GRAY);
        cv_text(222, 28, &FONT_T, t, C_WHITE);
        cv_text(228, 28, &FONT_T, "/2", C_GRAY);
    }
    cv_blit(0, 117);
}

static void cl_settings(const struct cl_view *v)
{
    char t[40] = "";
    cv_begin(240, 30, C_BLACK);
    text_cat(t, CL_PROG[cl.k]);
    text_cat(t, " | ");
    bt_key_name(t, bt_item(bt.prog), bt.key, 0);
    text_cat(t, " | ");
    num_cat(t, bt.bpm);
    text_cat(t, " BPM | DRUMS ");
    text_cat(t, cl.dp ? "ON" : "OFF");
    cv_text(6, 0, &FONT_XS, t, C_WHITE);
    t[0] = 0;
    text_cat(t, v->c->name);
    text_cat(t, " | ");
    text_cat(t, CL_LEVEL[bt.cplx]);
    text_cat(t, " | ");
    text_cat(t, CL_HANDS[cl.hp]);
    cv_text(6, 15, &FONT_XS, t, C_HI);
    cv_blit(0, 56);
}

__attribute__((noinline)) static void comp_frame(uint32_t now)
{
    struct cl_view v;
    char b[40];
    const char *d = cl_do_text(), *a;
    int playing = player_state() == PL_PLAYING;
    uint32_t h;
    cl_look(&v, playing);
    bt_next_text(b, 236);
    a = b[0] ? b : v.c->about;           /* (what waits, else the pattern's ABOUT) */
    h = (bt.prog | bt.style << 6 | bt.cplx << 10 | bt.key << 12 | bt.bpm << 16 | (uint32_t)cl.hp << 24 | (uint32_t)cl.dp << 26 | (uint32_t)cl.k << 27 |
         (uint32_t)playing << 29) ^ (v.bar + 1u) * 0x9E3779B1u ^ (v.step + 1u) * 0x85EBCA6Bu ^ (uint32_t)b[0];
    if (ui.redraw || (uint32_t)(uintptr_t)d != cl.h_t) {
        pg_dobar(d, C_HI, C_BLACK);
        cl.h_t = (uint32_t)(uintptr_t)d;
    }
    if (ui.redraw)
        pg_ctlbar(pg_ctl1());
    if (ui.redraw || h != cl.h_g) {      /* (the settings, the strip, the grid and the line under it: when the step, the bar or a setting changes) */
        cl_settings(&v);
        cl_strip(&v, playing);
        cl_grid(&v);
        cv_begin(240, 16, C_BLACK);
        text_in(0, 240, 0, text_w(&FONT_XS, a) <= 236 ? &FONT_XS : &FONT_T, a, C_GRAY);
        cv_blit(0, 172);
        cl.h_g = h;
    }
    ui.redraw = 0;
    lcd_done();
    (void)now;
}
