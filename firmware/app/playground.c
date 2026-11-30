/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M12: THEORY PLAYGROUND, three "nuggets" (60-90 s, interactive, no scores): BE THE BASS PLAYER, MAKE IT SAD, FILL THE GAP. Included by ui.c after
 * btview.c. The pure logic (hit window, goals, mood remap, stop-time rule) is playground.h, host-tested (tools/playground_test.c).
 *
 * The engine is BACKTRACK's (bt.on stays 1, the synth plays the keys on 4 voices, V_PLAY is the screen): BASS and SAD open a SONG LEARN song
 * (lib_open, open_play, the loop on the whole song), GAP opens backtrack 20 in SHUFFLE (bt_load). Only the screen (pg_frame), the controls
 * (pg_input, pg_key) and the clock (pg_tick: goals, key lights, the celebration) are the playground's. Each nugget: HOOK (the question, what you
 * do, the controls) -> DO (the goal) -> AHA (mascot, fireworks, a key-light sweep, one line, about 3 s) -> PLAY WITH IT. Two bars on every DO /
 * PLAY WITH IT screen: DO THIS (top) and the controls (bottom). SELECT restarts a nugget; HOME goes back (held 2 s: the mode screen).
 * SONG LEARN and BACKTRACK are untouched: the player's mood remap and gaps (player.c) are off outside this mode. */
#ifndef PG_FIREWORKS
#define PG_FIREWORKS 1                   /* the budget's drop order (plan M12): 1 the fireworks, 2 the key-light sweep, 3 the HOOK screens' second line */
#endif
#ifndef PG_SWEEP
#define PG_SWEEP 1
#endif
#ifndef PG_HOOK2
#define PG_HOOK2 1
#endif
#define PG_BASS_PRESET 17u               /* DRIVE BASS (the stock list's 18th) */
#define PG_EPIANO_PRESET 0u
#define PG_GUITAR_PRESET 1u              /* E-GUITAR */
#define PG_CELE_MS 3000u
#define PG_SWEEP_MS 1000u
#define PG_FACE_MS 300u
#define COL_DR RGB(236, 100, 64)
#define COL_CH RGB(70, 170, 240)
#define COL_ME RGB(110, 214, 120)
#define COL_BLUE RGB(90, 160, 255)
static const char *const PG_NAME[4] = {"BE THE BASS PLAYER", "MAKE IT SAD", "FILL THE GAP", "COMPING LAB"};
static const char *const PG_ASK[4] = {"What does the bass do?", "Can two notes make a song sad?", "How does the blues talk?", "What is comping?"};
static const char *const PG_WILL[4] = {"Play the lit key on beat 1.", "Switch a song between major and minor.", "Fill the silence with lit keys.",
                                       "Try styles, levels, hands."};
static const char *const PG_AHA[3][2] = {{"The bass is the floor", "the whole band stands on."}, {"Minor is just a few notes", "moved down one key."},
                                         {"That's call and response:", "the heart of the blues."}};
static const char *const PG_SAD_TITLE[3] = {"Happy Birthday to You", "When the Saints Go Marching In", "Oh! Susanna"};
static const char *const PG_SAD_NAME[3] = {"HAPPY BIRTHDAY", "SAINTS", "OH! SUSANNA"};
static uint32_t pg_rnd(uint32_t x)       /* a small hash: the fireworks' positions and colours */
{
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x ? x : 2463534242u;
}

__attribute__((noinline)) static uint32_t pg_find(const char *title)   /* the list index of the song named, or BT_NONE */
{
    uint32_t i, n = lib_count();
    for (i = 0; i < n; i++) {
        int err;
        const struct lib_item *it = lib_peek(i, &err);
        if (it && it->kind != SONG_KIND_BACKTRACK && same_text(it->title, title))
            return i;
    }
    return BT_NONE;
}

__attribute__((noinline)) static void pg_halt(void)
{
    player_play(0);
    player_gaps(0, 0);
    player_mood(0);
    player_quiet(0, 50);
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
}

__attribute__((noinline)) static void pg_to_list(void)
{
    pg_halt();
    lib_release();
    pg.cele_t = 0;
    ui.view = V_TLIST;
    ui.redraw = 1;
    pg.shown = 0;
}

__attribute__((noinline)) static void pg_stats(void)
{
    player_stats.pg_on = 1;
    player_stats.pg_nugget = ui.view == V_TLIST ? 3u : pg.nug;
    player_stats.pg_phase = pg.phase;
    player_stats.pg_goal = pg.nug == 0 ? pg.hits : pg.nug == 1 ? pg.mg.bars : pg.gg.filled;
    player_stats.pg_hits = pg.good;
    player_stats.pg_late = pg.late;
    player_stats.pg_cele = pg.cele_n;
    player_stats.pg_song = pg.song;
    player_stats.pg_mood = pg.snd;
    player_stats.pg_gaps = pg.gg.gaps;
    player_stats.pg_gap_now = pg.gg.in;
    player_stats.pg_lit = ui.lit_keys;
    player_stats.pg_mute = ui.muted;
    player_stats.pg_pad = pg.nug == 2u && ui.s ? ui.a_bar * ui.s->bar_ticks : 0u;
    player_stats.pg_flags = (uint32_t)pg.goal | (uint32_t)(pg.cele_t != 0) << 1;
    bt_stats();
}

/* a SONG LEARN song opened for nugget 0 / 1 (stopped; the keys' sound set) */
__attribute__((noinline)) static int pg_load_song(uint32_t n)
{
    const struct song *s;
    uint32_t i = pg_find(n == 0 ? "Four Chord Tune" : PG_SAD_TITLE[pg.song]);
    int r;
    if (i == BT_NONE) {
        vpop_keep("Song missing", n == 0 ? "Four Chord Tune" : PG_SAD_NAME[pg.song], "send the songs (the laptop)", 0);
        return 1;
    }
    lib_release();
    r = lib_open(i, &s);
    if (r) {
        app_say("SONG ERROR", song_error_name(r));
        return 1;
    }
    open_play(s);
    set_loop(LOOP_SONG);
    bt_sound(n == 0 ? PG_BASS_PRESET : PG_EPIANO_PRESET);
    ui.view = V_PLAY;
    if (n == 0) {
        ui.muted = pg_bass_mute(pg.hits);
        player_mute(ui.muted);
    }
    return 0;
}

/* nugget n opened at its HOOK, everything stopped */
__attribute__((noinline)) static void pg_open(uint32_t n)
{
    uint32_t k;
    pg_halt();
    pg.nug = (uint8_t)n;
    pg.phase = PH_HOOK;
    pg.hits = pg.good = pg.late = pg.goal = pg.mood = pg.snd = pg.spark_n = 0;
    pg.cele_t = 0;
    pg.mg.st = pg.mg.bars = 0;
    pg.gg.in = pg.gg.got = pg.gg.gaps = pg.gg.filled = 0;
    pg.last_bar = BT_NONE;
    pg.face_from = pg.face_to = 100;
    pg.shown = pg.h_do = pg.h_ctl = 0;
    bt.kit = 0;
    bt_kit_apply(1);
    if (n == 2u) {
        for (k = 0; k < bt.n; k++) {
            const struct lib_item *it = bt_item(k);
            if (it && it->number == 20u)
                break;
        }
        if (k == bt.n) {
            vpop_keep("Needs a backtrack", "No. 20", "send the backtracks (the laptop)", 0);
            pg_to_list();
            return;
        }
        bt.prog = k, bt.style = 4, bt.structure = BS_LOOP, bt.key = 0, bt.cplx = 2, bt.bpm = 92, bt.bpm_turned = 1;   /* 12-BAR BLUES, SHUFFLE, MEDIUM */
        bt_sound(PG_GUITAR_PRESET);
        if (bt_load(0)) {
            pg_to_list();
            return;
        }
        player_gaps(1, (int32_t)(ui.a_bar * ui.s->bar_ticks));
    } else if (n == 3u) {                /* M13: COMPING LAB (comping.c) */
        if (comp_open()) {
            pg_to_list();
            return;
        }
    } else if (pg_load_song(n)) {
        pg_to_list();
        return;
    }
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
    ui.view = V_PLAY;
    ui.redraw = 1;
}

__attribute__((noinline)) static void pg_enter(void)
{
    bt_enter();                          /* the synth (4 voices), the band; ui.view = V_SETUP */
    pg.on = 1;
    pg.sel = 0;
    pg.sv.prog = bt.prog, pg.sv.style = bt.style, pg.sv.structure = bt.structure, pg.sv.key = bt.key, pg.sv.cplx = bt.cplx;
    pg.sv.kit = bt.kit, pg.sv.bpm = bt.bpm, pg.sv.sound_ref = bt.sound_ref, pg.sv.bpm_turned = bt.bpm_turned;
    pg.song = 0;
    player_stats.mode = 4;
    ui.view = V_TLIST;
    ui.redraw = 1;
}

/* out of THEORY PLAYGROUND (mode_leave, before bt_leave): BACKTRACK's own choices as they were */
__attribute__((noinline)) static void pg_leave(void)
{
    pg_halt();
    pg.on = 0;
    bt.prog = pg.sv.prog, bt.style = pg.sv.style, bt.structure = pg.sv.structure, bt.key = pg.sv.key, bt.cplx = pg.sv.cplx;
    bt.kit = pg.sv.kit, bt.bpm = pg.sv.bpm, bt.sound_ref = pg.sv.sound_ref, bt.bpm_turned = pg.sv.bpm_turned;
    bt.w_prog = bt.prog, bt.w_style = bt.style, bt.w_structure = bt.structure, bt.w_cplx = bt.cplx, bt.w_key = bt.key;
}

__attribute__((noinline)) static void pg_celebrate(uint32_t now)
{
    pg.phase = PH_AHA;
    pg.goal = 1;
    pg.cele_t = now | 1u;
    pg.rng = pg_rnd(now * 2654435761u + 77u);
    pg.cele_n++;
    ui.redraw = 1;
}

__attribute__((noinline)) static void pg_not_here(void)
{
    popup_open(B_FX);
    popup_msg = "NOT IN THIS NUGGET";
}

__attribute__((noinline)) static void pg_go(void)                  /* PLAY: the band starts (the count-in as set) */
{
    if (pg.phase == PH_HOOK)
        pg.phase = PH_DO;
    if (pg.nug == 0u) {
        ui.muted = pg_bass_mute(pg.hits);
        player_mute(ui.muted);
    }
    player_start(start_point(), player_count_in_of());
    ui.redraw = 1;
}

__attribute__((noinline)) static void pg_input(uint32_t down, uint32_t now)
{
    int32_t d[NE], any = 0, e;
    int st = player_state();
    if (pg.nug == 3u) {                  /* M13: COMPING LAB's own controls */
        comp_input(down, now);
        return;
    }
    for (e = 0; e < (int32_t)NE; e++)
        d[e] = plat_enc((uint32_t)e);
    if (pg.nug == 1u && d[EN_K1]) {            /* K1: the song (the same place, no count-in, if it was playing) */
        pg.song = (uint8_t)bt_wrap((int32_t)pg.song + d[EN_K1], 3);
        if (!pg_load_song(1)) {
            if (st == PL_PLAYING || st == PL_COUNT_IN)
                player_start(start_point(), 0);
            vpop_show("Song", PG_SAD_NAME[pg.song], "", 0);
        }
        pg.last_bar = BT_NONE;
        ui.redraw = 1;
        d[EN_K1] = 0;
    }
    if (pg.nug == 1u && d[EN_K2]) {            /* K2: MOOD, a two-way switch (right: MINOR, left: MAJOR); it changes at the next bar */
        pg.mood = (uint8_t)(d[EN_K2] > 0);
        player_mood(pg.mood);
        vpop_show("Mood", pg.mood ? "MINOR" : "MAJOR", "", 0);
        d[EN_K2] = 0;
    }
    for (e = 0; e < (int32_t)NE; e++)
        any |= d[e];
    if (any)
        pg_not_here();
    if (down >> B_SEL & 1u) {            /* SELECT: the nugget again, from its HOOK */
        pg_open(pg.nug);
        return;
    }
    if (down >> B_PLAY & 1u) {           /* start / stop */
        if (st == PL_STOPPED || st == PL_PAUSED)
            pg_go();
        else
            player_play(0);
        ui.redraw = 1;
    }
    if (down >> B_HOME & 1u) {           /* up a level: the list */
        pg_to_list();
        return;
    }
    pg_stats();
}

__attribute__((noinline)) static void pg_list_input(uint32_t down)
{
    int32_t d = plat_enc(EN_SELECT), e;
    for (e = 0; e < (int32_t)NE; e++)
        if (e != EN_SELECT)
            (void)plat_enc((uint32_t)e);
    if (d) {
        pg.sel = (uint8_t)clamp((int32_t)pg.sel + d, 0, 3);
        ui.redraw = 1;
    }
    if (down & (1u << B_PLAY | 1u << B_EDIT | 1u << B_SEL))
        pg_open(pg.sel);
    if (down >> B_HOME & 1u)             /* the list's HOME: the mode screen */
        mode_leave();
    bt_stats();
    pg_stats();
}

/* a key pressed (ui.c's key loop; the sound is already on): the goals */
__attribute__((noinline)) static void pg_key(uint32_t note)
{
    const struct song *s = ui.s;
    int st = player_state();
    if (pg.phase == PH_HOOK || st != PL_PLAYING || !s)
        return;
    if (pg.nug == 0u) {                  /* BASS: the chord's root within the window of the bar line */
        int32_t tk = player_tick(0), nb = pg_bar_near(tk > 0 ? tk : 0, s->bar_ticks);
        uint32_t root;
        if (nb >= (int32_t)s->end_tick)
            nb = (int32_t)s->start_tick;   /* (the loop's wrap: the next bar is the song's first) */
        root = song_cevt_root(s, song_chord_at(s, (uint32_t)nb));
        if (root != SONG_NO_CHORD && pg_bass_hit(tk, s->bar_ticks, s->ppq, player_tempo_of(), note, root)) {
            pg.good++;
            pg.hits++;
            ui.muted = pg_bass_mute(pg.hits);
            player_mute(ui.muted);
            if (pg.hits == 2u * PG_BASS_HITS)
                pg_celebrate(plat_ms());
        } else {
            pg.late++;
        }
    } else if (pg.nug == 2u) {           /* GAP: a note in a gap sparks; the first fills it */
        if (pg.gg.in) {
            uint32_t r = pg_rnd(plat_ms() + note);
            pg.spark_x[pg.spark_n & 7u] = (uint8_t)(10u + r % 86u);
            pg.spark_y[pg.spark_n & 7u] = (uint8_t)(28u + (r >> 8) % 36u);
            pg.spark_c[pg.spark_n & 7u] = (uint8_t)(0x448u >> (note % 12u) & 1u);
            pg.spark_t[pg.spark_n & 7u] = plat_ms();
            pg.spark_n++;
            pg.good++;
            if (pg_gg_press(&pg.gg) && pg.gg.filled >= PG_GAPS_GOAL && !pg.goal)
                pg_celebrate(plat_ms());
        } else {
            pg.late++;
        }
    }
}

/* ------------------------------------------------------------------ text --- */
/* `t` in one line if it fits w, else two, broken at the space nearest the middle; returns the lines */
__attribute__((noinline)) static uint32_t pg_split(const char *t, const felucca_font_t *f, int32_t w, char (*o)[48])
{
    uint32_t len = 0, mid, best = 0, k;
    o[0][0] = o[1][0] = 0;
    while (t[len])
        len++;
    mid = len / 2u;
    for (k = 1; k < len; k++)
        if (t[k] == ' ' && (!best || (k > mid ? k - mid : mid - k) < (best > mid ? best - mid : mid - best)))
            best = k;
    if (text_w(f, t) <= w || !best) {
        text_cat(o[0], t);
        return 1;
    }
    for (k = 0; k < best; k++)
        o[0][k] = t[k], o[0][k + 1u] = 0;
    text_cat(o[1], t + best + 1u);
    return 2;
}

/* the controls bar: two legend rows (draw_legend), what works in this nugget, now */
static const char *pg_ctl1(void)
{
    int stp = player_state() == PL_STOPPED || player_state() == PL_PAUSED;
    if (pg.nug == 3u)
        return "K1 prog|K2 style|K3 level|K4 hands|PLAY";
    if (pg.nug == 1u)
        return stp ? "K1 song|K2 major/minor|PLAY start" : "K1 song|K2 major/minor|PLAY stop";
    return stp ? "OCT-/OCT+ octave|PLAY start" : "OCT-/OCT+ octave|PLAY stop";
}
static const char *pg_ctl2(void)
{
    return pg.nug == 3u ? "SEL tempo|PRESETS key|SEQ drums|HOME" : "SELECT restart|GLO help|HOME back";
}

/* the DO THIS bar's text (plain words that change with the state); *flash: the text blinks */
static const char *pg_do_text(int *flash)
{
    int st = player_state();
    *flash = 0;
    if (st == PL_STOPPED || st == PL_PAUSED)
        return "Press PLAY to go on";
    if (pg.nug == 0u)
        return pg.hits < PG_BASS_HITS ? "Play the lit key on beat 1" : pg.hits < 2u * PG_BASS_HITS ? "Chords joined! Keep going" : "Melody joined! You're the bass";
    if (pg.nug == 1u) {
        if (pg.goal)
            return "K1: try another song";
        return pg.mg.st == MG_MAJOR ? "Turn K2 to MINOR and listen" : pg.mg.bars < PG_MOOD_BARS ? "Listen to MINOR..." : "Now back to MAJOR. Hear it?";
    }
    if (pg.goal)
        return "Keep answering the band";
    if (pg.gg.in) {
        *flash = 1;
        return "YOUR TURN: play lit keys!";
    }
    return "Listen...";
}

/* ---------------------------------------------------------------- drawing --- */
__attribute__((noinline)) static void pg_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t dy, dx;
    for (dy = -r; dy <= r; dy++) {
        for (dx = r; dx > 0 && dx * dx + dy * dy > r * r; dx--)
            ;
        cv_rect(cx - dx, cy + dy, 2 * dx + 1, 1, c);
    }
}

__attribute__((noinline)) static void pg_bubble(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t line, uint16_t fill)
{
    cv_rect(x + 2, y, w - 4, h, line);
    cv_rect(x, y + 2, w, h - 4, line);
    cv_rect(x + 1, y + 1, w - 2, h - 2, line);
    cv_rect(x + 4, y + 2, w - 8, h - 4, fill);
    cv_rect(x + 2, y + 4, w - 4, h - 8, fill);
    cv_rect(x + 3, y + 3, w - 6, h - 6, fill);
}

__attribute__((noinline)) static void pg_dobar(const char *t, uint16_t bg, uint16_t fg)
{
    char L[2][48];
    uint32_t n = pg_split(t, &FONT_M, 230, L), i;
    cv_begin(240, 56, bg);
    for (i = 0; i < n; i++)
        text_in(0, 240, (56 - (int32_t)n * 25) / 2 + (int32_t)i * 25, &FONT_M, L[i], fg);
    cv_blit(0, 0);
}

__attribute__((noinline)) static void pg_ctlbar(const char *t)
{
    draw_legend(188, t);
    draw_legend(Y_LEGEND, pg_ctl2());
}

__attribute__((noinline)) static void pg_hook(int help)
{
    char L[2][48];
    uint32_t n, i;
    cv_begin(240, 144, C_BLACK);
    text_in(0, 240, 4, &FONT_B, PG_NAME[pg.nug], C_HI);
    n = pg_split(PG_ASK[pg.nug], &FONT_M, 230, L);
    for (i = 0; i < n; i++)
        text_in(0, 240, 28 + (int32_t)i * 26, &FONT_M, L[i], C_WHITE);
    text_in(0, 240, 88, &FONT_XS, help ? "What you'll do (any button: back):" : "What you'll do:", C_GRAY);
    n = pg_split(PG_WILL[pg.nug], &FONT_S, 230, L);
    for (i = 0; i < n; i++)
        text_in(0, 240, 104 + (int32_t)i * 18, &FONT_S, L[i], C_AMB);
    cv_blit(0, 0);
    if (pg.nug == 3u) {                  /* (M13: the play screen's rows under it: the grid, the line) */
        cv_begin(240, 44, C_BLACK);
        cv_blit(0, 144);
    }
    draw_legend(pg.nug == 3u ? 188 : 158, pg_ctl1());       /* (the controls that work here: the button names amber) */
    draw_legend(pg.nug == 3u ? Y_LEGEND : 184, pg_ctl2());
    if (!help) {                         /* (GLO: this screen again, without the start line: the question, what to do, the controls) */
        cv_begin(240, 30, C_BLACK);
        text_in(0, 240, 2, &FONT_M, "PLAY to start", C_HI);
        cv_blit(0, 210);
    }
}

/* BASS: the band as a stack of blocks, DRUMS at the bottom; the circle is lit while a press on beat 1 counts */
__attribute__((noinline)) static void pg_vis_bass(void)
{
    static const char *const NM[3] = {"MELODY", "CHORDS", "DRUMS"};
    static const uint16_t COL[3] = {COL_ME, COL_CH, COL_DR};
    int32_t tk = player_tick(0);
    int on_win = 0, i, k;
    cv_begin(240, 132, C_BLACK);
    if (player_state() == PL_PLAYING && tk >= 0 && ui.s) {
        int32_t off = pg_bar_off_ms(tk, ui.s->bar_ticks, ui.s->ppq, player_tempo_of());
        on_win = off >= -PG_HIT_MS && off <= PG_HIT_MS;
    }
    for (i = 0; i < 3; i++) {
        int32_t y = 4 + i * 44, got = i == 0 ? (int32_t)pg.hits - 4 : i == 1 ? (int32_t)pg.hits : 4;
        int lit = i == 2 || (i == 1 ? pg.hits >= PG_BASS_HITS : pg.hits >= 2u * PG_BASS_HITS);
        if (lit) {
            cv_rect(76, y, 156, 38, COL[i]);
        } else {
            frame_rect(76, y, 156, 38, COL[i]);
            frame_rect(77, y + 1, 154, 36, C_LINE);
        }
        text_in(76, 84, y + 11, &FONT_B, NM[i], lit ? C_BLACK : C_GRAY);
        if (i < 2)
            for (k = 0; k < 4; k++) {
                int f = got > k;
                cv_rect(168 + k * 15, y + 11, 12, 16, lit ? C_BLACK : f ? COL[i] : C_LINE);
                if (!lit && !f)
                    cv_rect(169 + k * 15, y + 12, 10, 14, C_BLACK);
            }
    }
    pg_disc(36, 62, 26, on_win ? C_HI : C_LINE);
    pg_disc(36, 62, 22, on_win ? C_WHITE : C_BLACK);
    text_in(10, 52, 52, &FONT_M, "1", on_win ? C_BLACK : C_DIM);
    text_in(0, 72, 98, &FONT_XS, "beat 1", on_win ? C_HI : C_DIM);
    cv_blit(0, 56);
}

/* SAD: a face (smile or frown), MAJOR / MINOR, the notes that moved */
__attribute__((noinline)) static void pg_vis_sad(uint32_t now)
{
    const uint32_t r = ui.s ? ui.s->key_root : 0u;
    int32_t dt = (int32_t)(now - pg.face_t), s = pg.face_from, x;
    uint16_t col = pg.snd ? COL_MINOR : C_HI;
    char t[40] = "";
    if (dt < (int32_t)PG_FACE_MS)
        s = pg.face_from + (pg.face_to - pg.face_from) * dt / (int32_t)PG_FACE_MS;
    else
        s = pg.face_to;
    cv_begin(240, 132, C_BLACK);
    pg_disc(62, 46, 42, col);
    pg_disc(47, 33, 6, C_BLACK);
    pg_disc(77, 33, 6, C_BLACK);
    for (x = -24; x <= 24; x += 2)
        cv_rect(61 + x, 60 + s * (576 - x * x) * 16 / 57600, 4, 4, C_BLACK);
    cv_rect(114, 8, 4, 36, pg.snd ? C_DIM : C_HI);
    cv_text(124, 6, &FONT_L, "MAJOR", pg.snd ? C_DIM : C_HI);
    cv_rect(114, 52, 4, 36, pg.snd ? COL_MINOR : C_DIM);
    cv_text(124, 50, &FONT_L, "MINOR", pg.snd ? COL_MINOR : C_DIM);
    text_cat(t, "3rd, 6th:  ");
    for (x = 0; x < 2; x++) {            /* the notes that moved, in this song's key: B to Bb, E to Eb */
        uint32_t m = r + (x ? 9u : 4u);
        text_cat(t, SHARP[m % 12u]);
        if (pg.snd) {
            text_cat(t, ">");
            text_cat(t, FLAT[(m + 11u) % 12u]);
        }
        text_cat(t, "   ");
    }
    text_in(0, 240, 96, &FONT_XS, t, C_WHITE);
    text_in(0, 240, 112, &FONT_XS, PG_SAD_NAME[pg.song], C_DIM);
    cv_blit(0, 56);
}

/* GAP: two speech bubbles; the band's pulses, yours opens in a gap and sparks with each note; 4 dots for the gaps filled */
__attribute__((noinline)) static void pg_vis_gap(uint32_t now)
{
    int32_t tk = player_tick(0), i;
    int playing = player_state() == PL_PLAYING && !pg.gg.in;
    cv_begin(240, 132, C_BLACK);
    pg_bubble(6, 2, 108, 68, playing ? C_HI : C_DIM, C_BLACK);
    cv_rect(22, 70, 14, 3, playing ? C_HI : C_DIM);
    cv_rect(22, 73, 8, 3, playing ? C_HI : C_DIM);
    text_in(6, 108, 8, &FONT_B, "BAND", playing ? C_HI : C_DIM);
    pg_disc(60, 44, playing && ui.s ? 8 + (int32_t)(ui.s->ppq - (uint32_t)(tk > 0 ? tk : 0) % ui.s->ppq) * 14 / (int32_t)ui.s->ppq : 6, playing ? C_HI : C_LINE);
    pg_bubble(126, 2, 108, 68, pg.gg.in ? C_HI : C_DIM, pg.gg.in ? RGB(40, 34, 28) : C_BLACK);
    cv_rect(208, 70, 14, 3, pg.gg.in ? C_HI : C_DIM);
    cv_rect(214, 73, 8, 3, pg.gg.in ? C_HI : C_DIM);
    text_in(126, 108, 8, &FONT_B, pg.gg.in ? "YOUR TURN" : "YOU", pg.gg.in ? C_WHITE : C_DIM);
    for (i = 0; i < 8; i++) {
        int32_t age = (int32_t)(now - pg.spark_t[i]), sz = 5 - age / 160, x = 126 + pg.spark_x[i], y = pg.spark_y[i];
        if (i >= (int32_t)pg.spark_n || age > 800 || sz < 1)
            continue;
        cv_rect(x - sz, y, 2 * sz + 1, 2, pg.spark_c[i] ? COL_BLUE : C_HI);
        cv_rect(x, y - sz, 2, 2 * sz + 1, pg.spark_c[i] ? COL_BLUE : C_HI);
    }
    for (i = 0; i < (int32_t)PG_GAPS_GOAL; i++) {
        pg_disc(75 + i * 30, 94, 9, i < (int32_t)pg.gg.filled ? C_HI : C_DIM);
        if (i >= (int32_t)pg.gg.filled)
            pg_disc(75 + i * 30, 94, 7, C_BLACK);
    }
    text_in(0, 240, 110, &FONT_XS, "gaps filled", C_DIM);
    cv_blit(0, 56);
}

/* one band of the celebration: fireworks (bursts of pixel particles from a small PRNG), the aha lines */
__attribute__((noinline)) static void pg_cele_draw(uint32_t now)
{
    static const int8_t D[12][2] = {{64, 0}, {55, 32}, {32, 55}, {0, 64}, {-32, 55}, {-55, 32}, {-64, 0}, {-55, -32}, {-32, -55}, {0, -64}, {32, -55}, {55, -32}};
    static const uint16_t COLS[6] = {RGB(255, 90, 90), RGB(255, 200, 60), RGB(110, 230, 120), RGB(90, 170, 255), RGB(220, 120, 255), RGB(255, 255, 255)};
    int32_t age = (int32_t)(now - pg.cele_t), band, k, i;
    for (band = 0; band < 5; band++) {
        cv_begin(240, 48, C_BLACK);
#if PG_FIREWORKS
        for (k = 0; k < 4; k++) {
            int32_t a = age - k * 350, bx, by, sz;
            uint32_t h = pg_rnd(pg.rng + (uint32_t)k * 40503u);
            if (a < 0 || a > 1100)
                continue;
            bx = (h & 1u ? 24 : 176) + (int32_t)((h >> 1) % 40u);   /* (beside the mascot) */
            by = 40 + (int32_t)((h >> 9) % 150u);
            sz = a < 500 ? 4 : a < 800 ? 3 : 2;
            for (i = 0; i < 12; i++) {
                int32_t x = bx + D[i][0] * a / 1000, y = by + D[i][1] * a / 1000 + a * a / 30000 - band * 48;
                if (y >= -3 && y < 48)
                    cv_rect(x, y, sz, sz, COLS[(h >> 17) % 6u]);
            }
        }
#endif
        if (band == 3) {
            text_in(0, 240, 6, &FONT_B, PG_AHA[pg.nug][0], C_WHITE);
            text_in(0, 240, 26, &FONT_B, PG_AHA[pg.nug][1], C_WHITE);
        }
        cv_blit(0, (uint32_t)band * 48u);
    }
    draw_logo_s(&ART_MASCOT, 6);
}

/* ---------------------------------------------------------------- the clock --- */
__attribute__((noinline)) static void pg_lights(uint32_t now)
{
    const struct song *s = ui.s;
    int st = player_state();
    uint32_t sc, blue, root, i;
    int32_t tk = player_tick(PL_LEAD_CHORD_MS);
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
#if PG_SWEEP
    if (pg.cele_t && now - pg.cele_t < PG_SWEEP_MS) {   /* the key-light sweep: left to right and back, about a second */
        uint32_t t = now - pg.cele_t, p = t < PG_SWEEP_MS / 2u ? t * 26u / (PG_SWEEP_MS / 2u) : (PG_SWEEP_MS - t) * 26u / (PG_SWEEP_MS / 2u);
        ui.lit_keys = 7u << (p > 0u ? p - 1u : 0u) & ((1u << NKEYS) - 1u);
        return;
    }
#endif
    if (!s || pg.phase == PH_HOOK || st == PL_STOPPED)
        return;
    if (pg.nug == 0u) {
        uint32_t k = song_chord_at(s, (uint32_t)(tk > 0 ? tk : 0));
        root = song_cevt_root(s, k);
        if (root != SONG_NO_CHORD)
            ui.lit_keys = keys_of(1u << root);
        if (tk > 0 && (uint32_t)tk % s->bar_ticks >= s->bar_ticks - s->ppq) {
            root = song_cevt_root(s, song_chord_at(s, (uint32_t)tk + s->ppq));
            if (root != SONG_NO_CHORD)
                ui.dim_keys = keys_of(1u << root);
        }
    } else if (pg.nug == 1u) {           /* the notes that move: the 3rd and 6th, or their lowered versions */
        root = s->key_root;
        ui.lit_keys = keys_of(pg.snd ? 1u << ((root + 3u) % 12u) | 1u << ((root + 8u) % 12u) : 1u << ((root + 4u) % 12u) | 1u << ((root + 9u) % 12u));
    } else {                             /* the C blues scale: bright (the blue notes brighter) in a gap, dim outside; a flash the beat before */
        int32_t rel = player_tick(0) - (int32_t)(ui.a_bar * s->bar_ticks);
        sc = vsynth_scale_mask(VSC_BLUES, 0u);
        blue = sc & 0x448u;
        i = (uint32_t)(rel > 0 ? rel : 0) % s->bar_ticks;
        if (pg.gg.in) {
            ui.lit_keys = keys_of(blue);
            ui.mid_keys = keys_of(sc & ~blue);
        } else if (rel >= 0 && (uint32_t)rel / s->bar_ticks % 2u == 1u && i >= s->bar_ticks / 4u && i < s->bar_ticks / 2u) {
            ui.lit_keys = keys_of(sc);
        } else {
            ui.dim_keys = keys_of(sc);
        }
    }
}

/* every frame in a nugget (a pop-up or not): the celebration's time, the goals that follow the band, the lights */
__attribute__((noinline)) static void pg_tick(uint32_t now)
{
    const struct song *s = ui.s;
    int st = player_state();
    int32_t tk = player_tick(0);
    if (pg.nug == 3u) {                  /* M13: COMPING LAB (comping.c) */
        comp_tick(now);
        return;
    }
    if (pg.cele_t && now - pg.cele_t >= PG_CELE_MS) {
        pg.cele_t = 0;
        pg.phase = PH_PLAY;
        ui.redraw = 1;
        pg.shown = 0;
    }
    if (s && pg.phase != PH_HOOK && st == PL_PLAYING && tk >= 0 && s->bar_ticks) {
        uint32_t bar = (uint32_t)tk / s->bar_ticks;
        if (pg.nug == 1u && bar != pg.last_bar) {
            pg.last_bar = bar;
            pg_mg_bar(&pg.mg, pg.snd);
        }
        if (pg.nug == 2u)
            pg_gg_step(&pg.gg, pg_in_gap(tk - (int32_t)(ui.a_bar * s->bar_ticks), s->bar_ticks));
    } else if (pg.nug == 2u && st != PL_PLAYING) {
        pg.gg.in = 0;
    }
    if (pg.nug == 1u && (uint32_t)player_mood_now() != pg.snd) {   /* the mood the band plays in changed (at the bar line) */
        pg.snd = (uint8_t)player_mood_now();
        pg.face_to = (int8_t)(pg.snd ? -100 : 100);
        pg.face_from = (int8_t)-pg.face_to;
        pg.face_t = now;
        if (pg_mg_mood(&pg.mg, pg.snd) && !pg.goal)
            pg_celebrate(now);
    }
    pg_lights(now);
    {
        int fl;
        const char *d = pg_do_text(&fl);
        vpop_text(player_stats.pg_do, d, sizeof player_stats.pg_do);
        char c[112] = "";
        text_cat(c, pg_ctl1());
        text_cat(c, "|");
        text_cat(c, pg_ctl2());
        vpop_text(player_stats.pg_ctl, c, sizeof player_stats.pg_ctl);
    }
    pg_stats();
}

__attribute__((noinline)) static void pg_frame(uint32_t now)
{
    uint32_t h, ph;
    const char *d, *c;
    int fl, st = player_state();
    if (pg.nug == 3u) {                  /* M13: COMPING LAB (comping.c) */
        comp_frame(now);
        return;
    }
    if (pg.cele_t) {                     /* the celebration covers the screen (about 3 s) */
        if (ui.redraw || now - pg.draw_ms >= 60u) {
            pg_cele_draw(now);
            pg.draw_ms = now;
            ui.redraw = 0;
        }
        return;
    }
    if (pg.phase == PH_HOOK) {
        if (ui.redraw || pg.shown != 0xA000u + pg.nug) {
            pg_hook(0);
            pg.shown = 0xA000u + pg.nug;
        }
        ui.redraw = 0;
        return;
    }
    d = pg_do_text(&fl);
    c = pg_ctl1();
    ph = fl ? (now / 250u) & 1u : 0u;
    h = (uint32_t)(uintptr_t)d + ph;     /* (the texts are constants: the pointer says which) */
    if (ui.redraw || h != pg.h_do) {
        pg_dobar(d, ph ? C_WHITE : C_HI, C_BLACK);
        pg.h_do = h;
    }
    h = (uint32_t)(uintptr_t)c;
    if (ui.redraw || h != pg.h_ctl) {
        pg_ctlbar(c);
        pg.h_ctl = h;
    }
    if (ui.redraw || st != PL_STOPPED || pg.draw_st != st) {   /* the picture: 15 frames a second while the band plays, else when it changes */
        if (ui.redraw || now - pg.draw_ms >= 66u || pg.draw_st != st) {
            if (pg.nug == 0u)
                pg_vis_bass();
            else if (pg.nug == 1u)
                pg_vis_sad(now);
            else
                pg_vis_gap(now);
            pg.draw_ms = now;
            pg.draw_st = (uint8_t)st;
        }
    }
    ui.redraw = 0;
    lcd_done();
}

/* GLO: the nugget's HOOK screen again, with a tip in place of "PLAY to start" */
__attribute__((noinline)) static void pg_help(void)
{
    pg_hook(1);
}

__attribute__((noinline)) static void draw_pg_list(void)
{
    uint32_t i;
    cv_begin(240, 144, C_BLACK);         /* (M13: four rows of 29: the canvas holds 144 rows) */
    cv_text(6, 1, &FONT_B, "THEORY PLAYGROUND", C_HI);
    cv_rect(0, 25, 240, 1, C_LINE);
    for (i = 0; i < 4u; i++) {
        int sel = i == pg.sel;
        int32_t y = 27 + (int32_t)i * 29;
        if (sel)
            cv_rect(2, y, 236, 29, C_LINE);
        cv_text(10, y, &FONT_B, PG_NAME[i], sel ? C_WHITE : C_GRAY);
        cv_text(10, y + 14, &FONT_XS, PG_ASK[i], sel ? C_HI : C_DIM);
    }
    cv_blit(0, 0);
    draw_legend(Y_LEGEND, "SELECT choose|PLAY open|GLO help|HOME modes");
}
