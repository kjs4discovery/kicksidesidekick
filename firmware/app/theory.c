/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M11: THEORY mode, a sample: three lessons (lesson.c), "show first, then tell". Included by ui.c after btview.c.
 *
 * A thin lesson layer on BACKTRACK's engine (bt.c): a step sets BACKTRACK's progression, style, complexity, key, tempo, structure and kit
 * (bt.w_* and bt_live's seamless swaps at the phrase and bar boundaries); it does not change how BACKTRACK switches or plays. bt.on stays
 * 1 and the view is V_PLAY (so the lights, the count-in and the keys on the melody sound, E-PIANO on 4 voices, are BACKTRACK's); only the
 * screen (th_frame) and the controls (th_input) are THEORY's. The lesson list is V_TLIST.
 *
 * Controls on a step: SELECT the step (back / next), PLAY starts and stops (BACKTRACK's count-in), K1 progression, K2 style, K3
 * complexity, K4 key lights (OFF / SCALE / CHORD TONES), each only where the step enables it (else the "NOT IN THIS STEP" pop-up),
 * HOME up to the list (from the list: the mode screen; held 2 s from anywhere: the mode screen).
 *
 * The WAIT step: at the end of bar N of the loop the band stops (player_pause, 70 ms early: the main loop sees the position a frame
 * late), the keys of one pitch class light; the right key (any octave) starts the band again from the loop's first bar with NO count-in
 * (player_start(.., 0): input_play's pause rule, the count-in after a pause (D055), is not in the way); another key plays and does
 * nothing else; no key for TH_WAIT_MS: the band goes on anyway and the caption says "That was the home note: C". */
#include "lesson.h"

#define TH_PAUSE_LEAD_MS 70u             /* the stop is asked this far before the end of the bar */
#define TH_TIMEOUT_LINE_MS 6000u         /* the "home note" line stays this long, then the step's "after" line */
static const char *const TH_LIGHT_NAME[3] = {"OFF", "SCALE", "CHORD TONES"};

/* the list index (bt.list) of backtrack number n, or BT_NONE */
static uint32_t th_prog_index(uint32_t number)
{
    uint32_t k;
    for (k = 0; k < bt.n; k++) {
        const struct lib_item *it = bt_item(k);
        if (it && it->number == number)
            return k;
    }
    return BT_NONE;
}

static const struct th_step *th_step_now(void) { return &th_lesson(th.lesson)->step[th.step]; }

/* the step's choices asked of BACKTRACK: its engine swaps at the next boundary (or at once, stopped) */
static void th_apply(void)
{
    const struct th_step *S = th_step_now();
    uint32_t k = th_prog_index(S->progs[th.pi]);
    if (k != BT_NONE)
        bt.w_prog = k;
    bt.w_style = th.style;
    bt.w_cplx = th.cplx;
    bt.w_structure = BS_LOOP;
    bt.w_key = 0;
    bt.w_ms = plat_ms();
}

/* the band back from a WAIT stop: from the loop's first bar, no count-in */
static void th_resume(void)
{
    player_start(start_point(), 0);
    th.nocount++;
    ui.redraw = 1;
}

static void th_set_step(uint32_t n)
{
    const struct th_lesson *L = th_lesson(th.lesson);
    const struct th_step *S;
    if (th.phase == TP_WAIT)
        th_resume();                     /* (the step changed under a stopped band: it plays on) */
    th.step = (uint8_t)(n < L->nsteps ? n : L->nsteps - 1u);
    S = th_step_now();
    th.pi = 0;
    th.style = (uint8_t)L->style;
    th.cplx = 2;
    th.lights = S->lights == TL_DEFAULT ? L->lights : S->lights;
    th.phase = TP_PLAY;
    th_apply();
    ui.redraw = 1;
}

/* into THEORY (the mode screen): BACKTRACK's engine, the lesson list on top */
static void th_enter(void)
{
    bt_enter();                          /* the synth (4 voices), the band; ui.view = V_SETUP */
    th.on = 1;
    th.sel = 0;
    th.phase = TP_PLAY;
    th.sv.prog = bt.prog, th.sv.style = bt.style, th.sv.structure = bt.structure, th.sv.key = bt.key, th.sv.cplx = bt.cplx;
    th.sv.kit = bt.kit, th.sv.bpm = bt.bpm, th.sv.sound_ref = bt.sound_ref, th.sv.bpm_turned = bt.bpm_turned;
    player_stats.mode = 4;
    ui.view = V_TLIST;
    ui.redraw = 1;
}

/* out of THEORY (mode_leave, before bt_leave): BACKTRACK's own choices as they were */
static void th_leave(void)
{
    th.on = 0;
    th.phase = TP_PLAY;
    bt.prog = th.sv.prog, bt.style = th.sv.style, bt.structure = th.sv.structure, bt.key = th.sv.key, bt.cplx = th.sv.cplx;
    bt.kit = th.sv.kit, bt.bpm = th.sv.bpm, bt.sound_ref = th.sv.sound_ref, bt.bpm_turned = th.sv.bpm_turned;
    bt.w_prog = bt.prog, bt.w_style = bt.style, bt.w_structure = bt.structure, bt.w_cplx = bt.cplx, bt.w_key = bt.key;
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
}

/* a lesson opened: its first step, the band ready (stopped) */
static void th_open(uint32_t lesson)
{
    const struct th_lesson *L = th_lesson(lesson);
    uint32_t i, j;
    for (i = 0; i < L->nsteps; i++)      /* every progression it names must be on the unit */
        for (j = 0; j < th_nprogs(&L->step[i]); j++)
            if (th_prog_index(L->step[i].progs[j]) == BT_NONE) {
                char v[24] = "No. ";
                num_cat(v, L->step[i].progs[j]);
                vpop_keep("Lesson needs a backtrack", v, "send the backtracks (the laptop)", 0);
                return;
            }
    th.lesson = (uint8_t)lesson;
    th.step = 0;
    th.phase = TP_PLAY;
    th.style = (uint8_t)L->style;
    th.cplx = 2;
    th.pi = 0;
    bt.prog = th_prog_index(L->step[0].progs[0]);
    bt.style = L->style;
    bt.structure = BS_LOOP;
    bt.key = 0;
    bt.cplx = 2;
    bt.bpm = L->bpm;
    bt.bpm_turned = 1;                   /* (a style change keeps the lesson's tempo) */
    bt.kit = 0;                          /* STUDIO */
    bt_kit_apply(1);
    bt_sound(0);                         /* E-PIANO (the first stock preset), 4 voices */
    if (bt_load(0))
        return;
    th_set_step(0);
    th.lights = L->step[0].lights == TL_DEFAULT ? L->lights : L->step[0].lights;
    player_stats.th_stops = player_stats.th_resumes = player_stats.th_timeouts = player_stats.th_nocount = 0;
    th.stops = th.resumes = th.timeouts = th.nocount = 0;
    ui.view = V_PLAY;
    ui.redraw = 1;
}

/* a key pressed (ui.c's key loop): the WAIT step's right one brings the band back */
static void th_key(uint32_t note)
{
    const struct th_step *S;
    if (th.phase != TP_WAIT || ui.view != V_PLAY)
        return;
    S = th_step_now();
    if (note % 12u == S->wait_pc) {
        th_resume();
        th.phase = TP_DONE;
        th.resumes++;
    }
}

static void th_list_input(uint32_t down)
{
    int32_t d = plat_enc(EN_SELECT), e;
    for (e = 0; e < (int32_t)NE; e++)
        if (e != EN_SELECT)
            (void)plat_enc((uint32_t)e);
    if (d) {
        th.sel = (uint8_t)clamp((int32_t)th.sel + d, 0, (int32_t)TH_LESSONS - 1);
        ui.redraw = 1;
    }
    if (down & (1u << B_PLAY | 1u << B_EDIT))
        th_open(th.sel);
    if (down >> B_HOME & 1u)             /* the list's HOME: the mode screen */
        mode_leave();
    bt_stats();
    player_stats.th_on = 1;
    player_stats.th_lesson = th.sel;
    player_stats.th_step = 0;
}

/* the tests' view of the knobs (also while a pop-up freezes the screen: th_frame does not run then) */
static void th_stats(void)
{
    const struct lib_item *wi = bt_item(bt.w_prog);
    player_stats.th_on = 1;
    player_stats.th_lesson = th.lesson;
    player_stats.th_step = th.step;
    player_stats.th_phase = th.phase;
    player_stats.th_lights = th.lights;
    player_stats.th_knobs = th_step_now()->knobs;
    player_stats.th_stops = th.stops;
    player_stats.th_resumes = th.resumes;
    player_stats.th_timeouts = th.timeouts;
    player_stats.th_nocount = th.nocount;
    player_stats.th_prog = wi ? wi->number : 0;
    player_stats.th_style = bt.w_style;
    player_stats.th_cplx = bt.w_cplx;
}

static void th_not_here(void)
{
    popup_open(B_FX);
    popup_msg = "NOT IN THIS STEP";
}

static void th_input(uint32_t down, uint32_t now)
{
    const struct th_step *S = th_step_now();
    int32_t sel = plat_enc(EN_SELECT), d1 = plat_enc(EN_K1), d2 = plat_enc(EN_K2), d3 = plat_enc(EN_K3), d4 = plat_enc(EN_K4);
    int st = player_state();
    (void)now;
    (void)plat_enc(EN_PRESET), (void)plat_enc(EN_ALGO);   /* (the key and the structure are the lesson's) */
    if (sel) {                           /* a step back or on (the ends hold) */
        int32_t n = clamp((int32_t)th.step + sel, 0, (int32_t)th_lesson(th.lesson)->nsteps - 1);
        if (n != (int32_t)th.step) {
            th_set_step((uint32_t)n);
            S = th_step_now();
        }
    }
    if (d1) {
        uint32_t np = th_nprogs(S);
        if (!(S->knobs & TK_PROG) || np < 2u) {
            th_not_here();
        } else {
            th.pi = (uint8_t)bt_wrap((int32_t)th.pi + d1, (int32_t)np);
            th_apply();
            bt_vp(VK_PROG);
        }
    }
    if (d2) {
        if (!(S->knobs & TK_STYLE) || !S->styles) {
            th_not_here();
        } else {
            th.style = (uint8_t)th_next_style(S->styles, th.style, d2);
            th_apply();
            bt_vp(VK_STYLE);
        }
    }
    if (d3) {
        if (!(S->knobs & TK_CPLX)) {
            th_not_here();
        } else {
            th.cplx = (uint8_t)clamp((int32_t)th.cplx + d3, 1, 3);
            th_apply();
            bt_vp(VK_CPLX);
        }
    }
    if (d4) {
        if (!(S->knobs & TK_LIGHTS)) {
            th_not_here();
        } else {
            th.lights = (uint8_t)bt_wrap((int32_t)th.lights + d4, 3);
            vpop_show("Key Lights", TH_LIGHT_NAME[th.lights], "", 0);
            ui.redraw = 1;
        }
    }
    if (down >> B_PLAY & 1u) {           /* start (BACKTRACK's count-in) / stop */
        if (st == PL_STOPPED) {
            th.phase = TP_PLAY;
            player_start(start_point(), player_count_in_of());
        } else {
            player_play(0);
            th.phase = TP_PLAY;
        }
        ui.redraw = 1;
    }
    if (down >> B_HOME & 1u) {           /* up a level: the lesson list */
        player_play(0);
        lib_release();
        th.phase = TP_PLAY;
        ui.view = V_TLIST;
        ui.redraw = 1;
        return;
    }
    bt_live();                           /* the swaps BACKTRACK makes at its boundaries */
    bt_stats();
    th_stats();
}

/* ------------------------------------------------------------------ the screens --- */
static void draw_th_list(void)
{
    uint32_t i;
    cv_begin(240, 32, C_BLACK);
    cv_text(6, 4, &FONT_B, "THEORY", C_HI);
    cv_text(234 - text_w(&FONT_XS, "beta: three sample lessons"), 8, &FONT_XS, "beta: three sample lessons", C_DIM);
    cv_rect(0, 31, 240, 1, C_LINE);
    cv_blit(0, 0);
    for (i = 0; i < TH_LESSONS; i++) {
        const struct th_lesson *L = th_lesson(i);
        char t[16] = "";
        int sel = i == th.sel;
        num_cat(t, L->nsteps);
        text_cat(t, " steps");
        cv_begin(240, 40, C_BLACK);
        if (sel)
            cv_rect(2, 1, 236, 38, C_LINE);
        {
            char n[12] = "LESSON ";
            num_cat(n, i + 1u);
            cv_text(10, 3, &FONT_XS, n, sel ? C_HI : C_DIM);
        }
        cv_text(230 - text_w(&FONT_XS, t), 3, &FONT_XS, t, sel ? C_HI : C_DIM);
        text_in(0, 240, 18, text_w(&FONT_B, L->name) <= 224 ? &FONT_B : &FONT_XS, L->name, sel ? C_WHITE : C_GRAY);
        cv_blit(0, 38u + i * 42u);
    }
    cv_begin(240, 44, C_BLACK);
    text_in(0, 240, 2, &FONT_XS, "The band plays, one thing changes at a time,", C_GRAY);
    text_in(0, 240, 18, &FONT_XS, "a few words say what you hear.", C_GRAY);
    cv_blit(0, 166);
    draw_legend(Y_LEGEND, "SELECT lesson|PLAY open|GLO help|HOME modes");
}

/* the grid's box i: the Roman numeral (small) over the chord's name (big) */
static void th_cell_text(const struct song *s, uint32_t a, uint32_t i, char *num, char *sym)
{
    uint32_t k = song_chord_at(s, (a + i) * s->bar_ticks);
    const char *y = song_cevt_symbol(s, k);
    uint32_t j;
    for (j = 0; y[j] && j < 7u; j++)
        sym[j] = y[j];
    sym[j] = 0;
    th_numeral(num, sym, bt_tonic(), s->key_mode == 1u);
}

/* the screen's state in one number (a new one: drawn again) */
static uint32_t th_mix(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

/* the WAIT step, every frame (also while a pop-up freezes the screen): the band stops at the end of bar N of the loop, once it plays what the
 * step asks for; no key for TH_WAIT_MS: it goes on; the "home note" line gives way to the step's "after" line */
static void th_wait_tick(uint32_t now)
{
    const struct th_step *S = th_step_now();
    const struct song *s = ui.s;
    int st = player_state();
    uint32_t a = ui.a_bar;
    if (S->kind == TS_WAIT && th.phase == TP_PLAY && st == PL_PLAYING && !bt_pending() && !bt.sw_pending &&
        bt.prog == th_prog_index(S->progs[0]) && ui.loop == LOOP_BARS) {
        int32_t stop = (int32_t)((a + S->wait_bar) * s->bar_ticks), tk = player_tick(0),
                lead = (int32_t)(TH_PAUSE_LEAD_MS * s->ppq * player_tempo_of() / 60000u);
        if (tk >= stop - lead && tk < stop + (int32_t)s->ppq) {
            player_pause();
            th.phase = TP_WAIT;
            th.t_ms = now;
            th.stops++;
            ui.redraw = 1;
        }
    }
    if (th.phase == TP_WAIT && st != PL_PAUSED && st != PL_PLAYING)
        th.phase = TP_PLAY;              /* (stopped by something else) */
    if (th.phase == TP_WAIT && now - th.t_ms >= TH_WAIT_MS) {   /* nobody pressed it: on we go */
        th_resume();
        th.phase = TP_TIMEOUT;
        th.t_ms = now;
        th.timeouts++;
    }
    if (th.phase == TP_TIMEOUT && now - th.t_ms >= TH_TIMEOUT_LINE_MS)
        th.phase = TP_DONE, ui.redraw = 1;
}

static void th_frame(uint32_t now)
{
    const struct th_lesson *L = th_lesson(th.lesson);
    const struct th_step *S = &L->step[th.step];
    const struct song *s = ui.s;
    int st = player_state();
    uint32_t a = ui.a_bar, nb = ui.b_bar >= ui.a_bar ? ui.b_bar - ui.a_bar + 1u : 1u, rows, i, h = 2166136261u;
    int32_t tb = player_tick(PL_LEAD_BEAT_MS), cell = -1, count = 0;
    char caption[112], capbuf[3][40], grid[112] = "", home[40];
    uint32_t nl, knobs = S->knobs, nk = 0, k;
    const char *cap;
    uint16_t capcol = C_WHITE;
    if (nb > 12u)
        nb = 12u;
    rows = (nb + 3u) / 4u;
    st = player_state();
    if (tb >= 0 && st != PL_STOPPED && s->bar_ticks) {
        int32_t bar = tb / (int32_t)s->bar_ticks;
        if (bar >= (int32_t)a && bar < (int32_t)(a + nb))
            cell = bar - (int32_t)a;
        count = tb % (int32_t)s->bar_ticks / (int32_t)s->ppq + 1;
    }
    if (st == PL_COUNT_IN) {
        int32_t bt_ = (int32_t)s->bar_ticks, tc = player_tick(PL_LEAD_BEAT_MS);
        count = (tc % bt_ + bt_) % bt_ / (int32_t)s->ppq + 1;
        cell = -1;
    }
    /* the key lights: the WAIT step's one note; else the knob's choice (K4) */
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
    if (SV(S_LIGHTS) && st != PL_STOPPED) {
        if (th.phase == TP_WAIT) {
            ui.lit_keys = keys_of(1u << S->wait_pc);
        } else if (th.lights == TL_CHORD) {
            ui.lit_keys = keys_of(chord_pcs((int32_t)song_chord_at(s, (uint32_t)(player_tick(PL_LEAD_CHORD_MS) > 0 ? player_tick(PL_LEAD_CHORD_MS) : 0))));
        } else if (th.lights == TL_SCALE) {
            uint32_t sv = SV(S_SCALE), sc, blue;
            SV(S_SCALE) = SG_PENT;       /* the scale guide's PENTATONIC: the blues scale on a blues backtrack */
            sc = bt_scale_mask();
            SV(S_SCALE) = sv;
            blue = rot(0x448u, bt_tonic()) & sc;   /* b3, b5, b7 above the tonic */
            if (S->flags & TF_BLUE) {
                ui.lit_keys = keys_of(blue);
                ui.mid_keys = keys_of(sc & ~blue);
            } else {
                ui.lit_keys = keys_of(sc);
            }
        }
    }
    /* the caption */
    cap = S->caption;
    if (th.phase == TP_DONE && S->after)
        cap = S->after;
    if (th.phase == TP_TIMEOUT) {
        home[0] = 0;
        text_cat(home, "That was the home note: ");
        text_cat(home, th_pc_name(S->wait_pc));
        cap = home;
    }
    if (th.phase == TP_WAIT)
        capcol = C_AMB;
    else if (th.phase == TP_DONE || th.phase == TP_TIMEOUT)
        capcol = C_HI;
    nl = th_lines(cap, capbuf);
    caption[0] = 0;
    for (i = 0; i < nl; i++) {
        if (i)
            text_cat(caption, "/");
        text_cat(caption, capbuf[i]);
    }
    for (i = 0; i < nb; i++) {
        char nm[12], sy2[8];
        th_cell_text(s, a, i, nm, sy2);
        if (i)
            text_cat(grid, "|");
        text_cat(grid, nm);
        text_cat(grid, " ");
        text_cat(grid, sy2);
    }
    for (k = 0; k < 4u; k++)
        if (knobs >> k & 1u)
            nk++;
    th_stats();
    player_stats.th_cell = (uint32_t)cell;
    player_stats.th_cells = nb;
    vpop_text(player_stats.th_caption, caption, sizeof player_stats.th_caption);
    vpop_text(player_stats.th_grid, grid, sizeof player_stats.th_grid);
    h = th_mix(h, th.lesson * 16u + th.step);
    h = th_mix(h, (uint32_t)(cell + 2) * 8u + (uint32_t)st * 128u + th.phase * 1024u);
    h = th_mix(h, bt.w_prog * 64u + bt.w_style * 4099u + bt.w_cplx * 77u + th.lights * 911u + th.pi);
    h = th_mix(h, nb * 31u + bt.cur);
    h = th_mix(h, (uint32_t)count * 17u * (st == PL_COUNT_IN));
    for (i = 0; caption[i]; i++)
        h = th_mix(h, (uint8_t)caption[i]);
    if (!ui.redraw && h == th.shown)
        return;
    th.shown = h;
    /* the top line: the lesson and the step; the count-in */
    {
        char t[24] = "";
        const char *kind = S->kind == TS_WAIT ? "PLAY IT" : S->kind == TS_TRY ? "TRY IT" : "LISTEN";
        int32_t room;
        if (st == PL_COUNT_IN) {
            text_cat(t, "COUNT-IN ");
            num_cat(t, (uint32_t)count);
        } else {
            num_cat(t, (uint32_t)th.step + 1u);
            text_cat(t, "/");
            num_cat(t, L->nsteps);
            text_cat(t, "  ");
            text_cat(t, kind);
        }
        room = 234 - text_w(&FONT_XS, t) - 12;
        cv_begin(240, 24, C_BLACK);
        if (text_w(&FONT_B, L->name) <= room)
            cv_text(6, 3, &FONT_B, L->name, C_HI);
        else
            cv_text(6, 6, &FONT_XS, L->name, C_HI);
        cv_text(234 - text_w(&FONT_XS, t), 6, &FONT_XS, t, st == PL_COUNT_IN ? C_AMB : C_DIM);
        cv_rect(0, 23, 240, 1, C_LINE);
        cv_blit(0, 0);
    }
    /* the chord grid: a box a bar of the loop (4 a row), the Roman numeral over the chord, the bar playing boxed */
    {
        int32_t ch = rows == 1u ? 56 : rows == 2u ? 44 : 30, y0 = (96 - (int32_t)rows * ch) / 2;
        cv_begin(240, 96, C_BLACK);
        for (i = 0; i < nb; i++) {
            char nm[12], sy2[8];
            int32_t x = 12 + (int32_t)(i % 4u) * 54, y = y0 + (int32_t)(i / 4u) * ch;
            int on = (int32_t)i == cell;
            th_cell_text(s, a, i, nm, sy2);
            if (on) {
                cv_rect(x, y, 52, ch - 2, C_HI);
                cv_rect(x + 2, y + 2, 48, ch - 6, RGB(40, 34, 28));
            } else {
                cv_rect(x, y, 52, ch - 2, C_LINE);
                cv_rect(x + 1, y + 1, 50, ch - 4, C_BLACK);
            }
            if (ch >= 44) {
                text_in(x, 52, y + (ch - 40) / 2, &FONT_XS, nm, on ? C_WHITE : C_AMB);
                text_in(x, 52, y + (ch - 40) / 2 + 16, text_w(&FONT_B, sy2) <= 48 ? &FONT_B : &FONT_XS, sy2, on ? C_WHITE : C_GRAY);
            } else {
                cv_text(x + 3, y + 1, &FONT_XS, nm, on ? C_WHITE : C_AMB);
                cv_text(x + 3, y + 13, text_w(&FONT_B, sy2) <= 48 ? &FONT_B : &FONT_XS, sy2, on ? C_WHITE : C_GRAY);
            }
        }
        cv_blit(0, 26);
    }
    /* the knobs this step enables, each with its value's name */
    {
        static const char *const LAB[4] = {"K1 PROGRESSION", "K2 STYLE", "K3 COMPLEXITY", "K4 KEY LIGHTS"};
        static const char *const LABS[4] = {"K1 PROG", "K2 STYLE", "K3 LEVEL", "K4 LIGHTS"};
        int32_t w = nk ? 232 / (int32_t)nk : 232, x = 4;
        cv_begin(240, 30, C_BLACK);
        for (k = 0; k < 4u; k++) {
            char v[24] = "";
            const char *lab = nk > 2u ? LABS[k] : LAB[k];
            if (!(knobs >> k & 1u))
                continue;
            if (k == 0) {
                const struct lib_item *it = bt_item(bt.w_prog);
                text_cat(v, it ? it->title : "?");
            } else if (k == 1) {
                text_cat(v, BT_STYLE_NAME[bt.w_style]);
            } else if (k == 2) {
                text_cat(v, BT_CPLX_NAME[bt.w_cplx]);
            } else {
                text_cat(v, TH_LIGHT_NAME[th.lights]);
            }
            text_in(x, w, 0, text_w(&FONT_XS, lab) <= w - 2 ? &FONT_XS : &FONT_T, lab, C_GRAY);
            text_in(x, w, 13, text_w(&FONT_XS, v) <= w - 2 ? &FONT_XS : &FONT_T, v, C_WHITE);
            x += w;
        }
        if (!nk)
            text_in(0, 240, 8, &FONT_XS, S->kind == TS_WAIT ? "(no knobs here: listen, then play the lit key)" : "(no knobs in this step)", C_DIM);
        cv_blit(0, 124);
    }
    /* the caption: at most three lines */
    cv_begin(240, 58, C_BLACK);
    for (i = 0; i < nl; i++)
        text_in(0, 240, 2 + (int32_t)i * 18, text_w(&FONT_S, capbuf[i]) <= 228 ? &FONT_S : &FONT_XS, capbuf[i], capcol);
    cv_blit(0, 155);
    draw_legend(Y_LEGEND, st == PL_STOPPED ? "PLAY start|SELECT step|GLO help|HOME list" : "PLAY stop|SELECT step|GLO help|HOME list");
    lcd_done();
}
