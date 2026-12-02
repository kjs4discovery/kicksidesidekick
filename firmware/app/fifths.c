/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M16: two nuggets of THEORY PLAYGROUND's HARMONY group. Included by ui.c after comping.c (their state, cf, and CF_NAME are declared there).
 * THE CIRCLE OF FIFTHS (docs/plan-M16.md Part 5): the wheel; BACKTRACK's engine in the wheel's key (bt_load / bt_live, a key change at a bar line), style
 * POP, MEDIUM; four moves (K2). THE MAJOR/MINOR GAME (Part 6): an example, major or minor; the left half of the keys answers MAJOR, the right half MINOR. */
#define CF_BARS 6u                       /* RIDE IT HOME: backtrack 25's verse bars 3..8 (iii vi ii V I I) */
#define CF_KEYS_LEFT 12u                 /* the game: keys 0..11 (F3..E4) MAJOR, 12..26 MINOR */

static void pg_lights(uint32_t now);     /* (playground.c) */

static int cf_playing(void) { int st = player_state(); return st == PL_PLAYING || st == PL_COUNT_IN; }

static void cf_mutes(void)
{
    ui.muted = 8u | (cf.drums ? 0u : 1u);
    player_mute(ui.muted);
}

static void cf_loop6(void)               /* the loop: bars 3..8 of the verse */
{
    ui.a_bar = cf.va + 2u;
    ui.b_bar = ui.a_bar + CF_BARS - 1u;
    set_from_bar(ui.a_bar);
    set_loop(LOOP_BARS);
}

/* the move's backtrack in the wheel's key, stopped; 1: it cannot open */
static int cf_load(void)
{
    static const uint8_t LOOPS[3] = {7, 1, 23};
    uint32_t num = cf.move == 1u ? LOOPS[cf.loop] : cf.move == 2u ? 25u : 7u, k;
    player_halt_at(-1);
    player_play(0);
    cf.wait = 0;
    cf.armed = -1;
    for (k = 0; k < bt.n; k++) {
        const struct lib_item *it = bt_item(k);
        if (it && it->number == num)
            break;
    }
    if (k == bt.n) {
        vpop_keep("Needs backtracks", "", "send them (the laptop)", 0);
        return 1;
    }
    bt.prog = k, bt.style = 0, bt.structure = BS_LOOP, bt.cplx = 2, bt.bpm_turned = 1;
    bt.key = cf.c * 7u % 12u;
    bt_sound(cf.preset);
    if (bt_load(0))
        return 1;
    cf.va = (uint8_t)ui.a_bar;
    if (cf.move == 2u)
        cf_loop6();
    cf.shown = cf.from = cf.c;
    cf_mutes();
    return 0;
}

static int circle_open(void)
{
    cf.move = cf.loop = cf.hints = cf.lights = cf.c = cf.right = cf.wrong = 0;
    cf.jump = 1;
    cf.drums = 1;
    cf.preset = PG_EPIANO_PRESET;
    cf.flash_ms = 0;
    bt.bpm = 100;
    return cf_load();
}

static void cf_go(void)
{
    cf.wait = 0;
    cf.armed = -1;
    player_halt_at(-1);
    player_start(start_point(), player_count_in_of());
}

/* the chord on bar `bar`: its root as it sounds, and whether it is minor */
static uint32_t cf_chord(uint32_t bar, uint32_t *minor)
{
    uint32_t ev = song_bar_chord(ui.s, bar), r = song_cevt_root(ui.s, ev), m = song_cevt_mask(ui.s, ev);
    if (r == SONG_NO_CHORD)
        r = ui.s->key_root;
    *minor = (m >> ((r + 3u) % 12u) & 1u) && !(m >> ((r + 4u) % 12u) & 1u);
    return (r + (uint32_t)(ui.key + 12)) % 12u;
}

static void circle_key(uint32_t note)    /* RIDE IT HOME: the next chord's root, any octave */
{
    uint32_t pos;
    if (!cf.wait)
        return;
    if (note % 12u != cf.want) {
        cf.wrong++;
        return;
    }
    cf.right++;
    cf.wait = 0;
    player_start((int32_t)((uint32_t)(cf.armed + 1) * ui.s->bar_ticks), 0);   /* the band goes on from that bar, no count-in */
    pos = (uint32_t)(cf.armed + 1) - ui.a_bar;
    cf.armed = -1;
    if (pos == 4u)                       /* home */
        pg_celebrate(plat_ms());
}

static void circle_input(const int32_t *d, uint32_t down, uint32_t now)
{
    if (d[EN_ALGO]) {                    /* ALGO: the key, a notch a click (it changes at the next bar) */
        int32_t n = d[EN_ALGO];
        for (; n; n += n > 0 ? -1 : 1) {
            if (!cf.move)                /* ONE NOTE CHANGES: the note that did, for the banner and a flash */
                cf.newpc = (uint8_t)pg_fifth_change(cf.c, (int)n, cf.was, cf.now), cf.flash_ms = now | 1u;
            cf.c = (uint8_t)((cf.c + (n > 0 ? 1u : 11u)) % 12u);
        }
        bt.w_key = cf.c * 7u % 12u;
        bt.w_ms = now;
    }
    if (d[EN_K2]) {                      /* K2: the move (the band starts over in it) */
        int was = cf_playing() || cf.wait;
        cf.move = (uint8_t)clamp((int32_t)cf.move + d[EN_K2], 0, 3);
        cf.flash_ms = 0;
        if (!cf_load() && was)
            cf_go();
        vpop_show("Move", CF_NAME[cf.move], "", 0);
        ui.redraw = 1;
    }
    if (d[EN_K3]) {                      /* K3: the move's option */
        if (cf.move == 1u) {
            static const char *const L[3] = {"I-IV-V-I", "I-V-vi-IV", "ii-V-I"};
            int was = cf_playing();
            cf.loop = (uint8_t)clamp((int32_t)cf.loop + d[EN_K3], 0, 2);
            if (!cf_load() && was)
                cf_go();
            vpop_show("Loop", L[cf.loop], "", 0);
        } else if (cf.move == 2u) {
            cf.hints = d[EN_K3] > 0;
            vpop_show("Hints", cf.hints ? "ON" : "OFF", cf.hints ? "" : "after 4 seconds", 0);
        } else if (cf.move == 3u) {
            char v[4] = "";
            cf.jump = (uint8_t)clamp((int32_t)cf.jump + d[EN_K3], 1, 6);
            num_cat(v, cf.jump);
            vpop_show("Jump", v, "notches clockwise", 0);
        } else {
            popup_open(0x20u + EN_K3);
        }
        ui.redraw = 1;
    }
    if (d[EN_K4]) {
        static const char *const L[3] = {"SCALE", "CHORD", "OFF"};
        cf.lights = (uint8_t)bt_wrap((int32_t)cf.lights + d[EN_K4], 3);
        vpop_show("Key Lights", L[cf.lights], "", 0);
        ui.redraw = 1;
    }
    if (d[EN_K1])
        popup_open(0x20u + EN_K1);
    if (d[EN_PRESET]) {
        pg_sound(d[EN_PRESET]);
        cf.preset = (uint8_t)bt_snd();
    }
    if (d[EN_SELECT]) {
        bt.bpm = (uint32_t)clamp((int32_t)bt.bpm + d[EN_SELECT], 60, 160);
        player_tempo(bt.bpm);
        vsynth_tempo(bt.bpm);
        bt_vp(VK_TEMPO);
    }
    if (down >> B_SEQ & 1u) {
        cf.drums = !cf.drums;
        cf_mutes();
        vpop_show("Drums", cf.drums ? "ON" : "OFF", "", 0);
    }
    if (down >> B_PLAY & 1u) {
        if (pg.phase == PH_HOOK || !(cf_playing() || cf.wait)) {
            pg.phase = PH_PLAY;
            cf_go();
        } else {
            player_halt_at(-1);
            player_play(0);
            cf.wait = 0;
            cf.armed = -1;
        }
        ui.redraw = 1;
    }
}

static void circle_tick(uint32_t now)
{
    int st = player_state();
    int32_t tk = player_tick(0);
    uint32_t bar, pos, landed;
    bt_live();                           /* the key switches, at a bar line */
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
    if (!ui.s)
        return;
    landed = bt.key * 7u % 12u;          /* (7 x 7 = 1 mod 12: a key's position) */
    if (landed != cf.shown)
        cf.from = cf.shown, cf.shown = (uint8_t)landed;
    bar = tk > 0 ? (uint32_t)tk / ui.s->bar_ticks : 0u;
    pos = bar >= ui.a_bar ? bar - ui.a_bar : 0u;
    if (cf.move == 2u) {                 /* RIDE IT HOME: stop before bars 4..7 of the progression and wait for the next root */
        if (ui.b_bar - ui.a_bar + 1u != CF_BARS)   /* (a key change set the verse's loop again) */
            cf.va = (uint8_t)ui.a_bar, cf_loop6();
        else if (st == PL_PLAYING && tk > 0 && pos < 4u && cf.armed != (int32_t)bar) {
            cf.armed = (int32_t)bar;
            player_halt_at((int32_t)((bar + 1u) * ui.s->bar_ticks));
        } else if (st == PL_PAUSED && !cf.wait && cf.armed >= 0 && tk >= (int32_t)((uint32_t)(cf.armed + 1) * ui.s->bar_ticks) - 1) {
            uint32_t m;
            cf.wait = 1;
            cf.wait_ms = now;
            cf.want = (uint8_t)cf_chord((uint32_t)cf.armed + 1u, &m);
            ui.redraw = 1;
        }
    }
    if (cf.move == 3u && st == PL_PLAYING && tk > 0 && pos % 4u == 3u && cf.armed != (int32_t)bar) {   /* NEAR AND FAR: every 4 bars, K3 notches on */
        cf.armed = (int32_t)bar;
        cf.c = (uint8_t)((cf.c + cf.jump) % 12u);
        bt.w_key = cf.c * 7u % 12u;
        bt.w_ms = now - 1000u;
    }
    if (cf.flash_ms && now - cf.flash_ms >= 4000u)
        cf.flash_ms = 0;
    if (pg.phase == PH_HOOK)
        return;
    if (cf.wait) {
        if (cf.hints || now - cf.wait_ms >= 4000u)
            ui.lit_keys = keys_of(1u << cf.want);
    } else if (st == PL_PLAYING) {
        ui.lit_keys = cf.lights == 0u ? keys_of(pg_fifth_mask(landed)) : cf.lights == 1u ? lit_in(L_HARM, tk, 0, (int32_t)NKEYS - 1, &pg.hold) : 0u;
    }
    if (cf.flash_ms && now - cf.flash_ms < 2000u) {   /* the note that changed flashes */
        uint32_t k = keys_of(1u << cf.newpc);
        ui.lit_keys = (now - cf.flash_ms) / 150u & 1u ? ui.lit_keys & ~k : ui.lit_keys | k;
    }
    if (pg.cele_t && now - pg.cele_t < PG_SWEEP_MS)
        pg_lights(now);                  /* (the celebration's sweep) */
    player_stats.cf = cf.c | (uint32_t)cf.move << 4 | (uint32_t)cf.wait << 8 | (uint32_t)cf.want << 9 | (uint32_t)cf.right << 16 | (uint32_t)cf.wrong << 24;
    player_stats.cf_note = cf.newpc;
}

static const char *circle_do_text(void)
{
    static char b[32];
    static const char *const FAR[6] = {"smooth", "close", "a lift", "bright", "bold", "far away"};
    if (cf.wait)
        return "Play the next chord's root";
    if (!cf_playing())
        return "Press PLAY to start";
    if (!cf.move) {
        if (!cf.flash_ms)
            return "Turn ALGO: one step round the wheel";
        b[0] = 0;
        text_cat(b, "One note changed:\n");
        text_cat(b, cf.was);
        text_cat(b, " -> ");
        text_cat(b, cf.now);
        return b;
    }
    if (cf.move == 1u)
        return "Your six chords sit side by side";
    if (cf.move == 2u)
        return "Hear where each chord leads";
    b[0] = 0;
    num_cat(b, cf.jump);
    text_cat(b, cf.jump > 1u ? " notches: " : " notch: ");
    text_cat(b, FAR[cf.jump - 1u]);
    return b;
}

/* the wheel: where position i sits at radius r from (120, 58) */
static void cf_at(uint32_t i, int32_t r, int32_t *x, int32_t *y)
{
    static const int8_t SN[12] = {0, 32, 55, 64, 55, 32, 0, -32, -55, -64, -55, -32};
    *x = 120 + SN[i % 12u] * r / 64;
    *y = 58 - SN[(i + 3u) % 12u] * r / 64;
}

static void cf_ray(uint32_t i, int32_t r, uint32_t j, int32_t s, uint16_t c)   /* dots from (position i, radius r) to (j, s), a head at the end */
{
    int32_t x0, y0, x1, y1, k;
    cf_at(i, r, &x0, &y0);
    cf_at(j, s, &x1, &y1);
    for (k = 0; k <= 24; k++)
        cv_rect(x0 + (x1 - x0) * k / 24, y0 + (y1 - y0) * k / 24, 2, 2, c);
    pg_disc(x1, y1, 3, c);
}

static void cf_wheel(void)
{
    uint32_t i, k = cf.shown, pminor = 0, proot = 0, pat = 99u;
    int32_t tk = player_tick(0), x, y;
    cv_begin(240, 117, C_BLACK);
    if (ui.s && (cf_playing() || cf.wait) && tk >= 0) {
        proot = cf_chord(cf.wait ? (uint32_t)cf.armed : (uint32_t)tk / ui.s->bar_ticks, &pminor);
        pat = (pminor ? proot + 3u : proot) * 7u % 12u;
    }
    for (i = 0; i < 12u; i++) {
        uint32_t d = (i + 12u - k) % 12u, near = d <= 1u || d == 11u;
        const felucca_font_t *f = !d ? &FONT_B : near ? &FONT_S : &FONT_XS;   /* (FONT_T has no lower case) */
        cf_at(i, 49, &x, &y);
        if (!d)
            pg_disc(x, y, 10, C_HI);
        else if (cf.move == 1u && near)
            pg_disc(x, y, 9, DARK_AMB);
        if (pat == i && !pminor)
            pg_disc(x, y, 10, C_WHITE);
        text_in(x - 12, 24, y - f->h / 2, f, pg_fifth_key(i), !d || (pat == i && !pminor) ? C_BLACK : near ? C_WHITE : C_GRAY);
        cf_at(i, 31, &x, &y);
        f = &FONT_XS;
        if (cf.move == 1u && near)
            pg_disc(x, y, 7, RGB(26, 56, 84));
        if (pat == i && pminor)
            pg_disc(x, y, 8, C_WHITE);
        text_in(x - 10, 20, y - f->h / 2, f, pg_fifth_minor(i), pat == i && pminor ? C_BLACK : !d ? C_HI : near ? C_WHITE : C_DIM);
    }
    if (cf.move == 3u && cf.from != cf.shown)
        cf_ray(cf.from, 36, cf.shown, 36, COL_BLUE);
    if (pat < 12u)                       /* the pointer: the chord playing */
        cf_ray(pat, 0, pat, pminor ? 16 : 18, C_WHITE);
    else
        pg_disc(120, 58, 3, C_LINE);
    cv_blit(0, 71);
}

static void circle_frame(uint32_t now)
{
    const char *d = circle_do_text();
    uint32_t h = hash(d, 11u), flash = cf.flash_ms && now - cf.flash_ms < 2000u ? 1u + ((now - cf.flash_ms) / 150u & 1u) : 0u;
    int32_t tk = player_tick(0);
    uint32_t sig = h ^ (cf.shown | (uint32_t)cf.move << 4 | (uint32_t)cf.loop << 6 | (uint32_t)cf.hints << 8 | (uint32_t)cf.jump << 9 | flash << 12 | bt.bpm << 14 |
                        (uint32_t)(tk > 0 && ui.s ? (uint32_t)tk / ui.s->bar_ticks + 1u : 0u) << 22 | (uint32_t)cf_playing() << 31);
    if (!ui.redraw && sig == cf.h) {
        lcd_done();
        return;
    }
    if (ui.redraw || h != pg.h_do)
        pg_dobar(d, C_HI, C_BLACK), pg.h_do = h;
    if (ui.redraw)
        pg_ctlbar();
    cv_begin(240, 15, C_BLACK);
    {
        char t[48] = "";
        if (flash) {                     /* the new key's scale, the changed note blinking */
            uint32_t i;
            for (i = 0; i < 7u; i++) {
                char n[4];
                uint32_t pc = pg_fifth_degree(cf.c, i, n);
                cv_text(36 + (int32_t)i * 26, 0, &FONT_B, n, pc != cf.newpc ? C_GRAY : flash == 1u ? C_WHITE : C_HI);
            }
        } else {
            text_cat(t, CF_NAME[cf.move]);
            text_cat(t, " | ");
            text_cat(t, pg_fifth_key(cf.shown));
            text_cat(t, " | ");
            num_cat(t, bt.bpm);
            text_cat(t, " BPM");
            if (cf.move == 2u)
                text_cat(t, cf.hints ? " | HINTS ON" : " | HINTS OFF");
            text_in(0, 240, 0, &FONT_XS, t, C_HI);
        }
    }
    cv_blit(0, 56);
    cf_wheel();
    cf.h = sig;
    ui.redraw = 0;
    lcd_done();
}

/* ------------------------------------------------------------------ THE MAJOR/MINOR GAME --- */
#define GM_CH 12u                        /* EASY and MEDIUM: GM Acoustic Grand on a channel of their own */
enum { GS_ASK, GS_RIGHT, GS_WRONG };
static struct {
    uint8_t level, minor, root, state, hist, n, song, right, wrong, on[3];
    int8_t chord;                        /* the example's chord sounding (-1: none yet; -2: over) */
    uint32_t t0;                         /* the example's start; WRONG: since */
} gm;

static void game_hush(void)
{
    uint32_t i;
    for (i = 0; i < 3u; i++)
        if (gm.on[i])
            synth_midi(0x80u | GM_CH, gm.on[i], 0), gm.on[i] = 0;
    gm.chord = -2;
}

static void game_play(uint32_t now)      /* the example, from its start */
{
    game_hush();
    player_play(0);
    player_halt_at(-1);
    gm.t0 = now;
    gm.chord = -1;
    if (gm.level == 2u) {                /* HARD: the song's first 4 bars */
        player_mood(pg.flip ? (pg.sad_minor ? 2 : 1) : 0);
        player_start(start_point(), 0);
        player_halt_at(start_point() + (int32_t)(4u * ui.s->bar_ticks));
        gm.chord = -2;
    }
}

static void game_round(uint32_t now)     /* a new question */
{
    gm.minor = (uint8_t)pg_game_pick(rnd_next(), gm.hist, gm.n);
    gm.hist = (uint8_t)(gm.hist << 1 | gm.minor);
    gm.n += gm.n < 8u;
    gm.root = (uint8_t)rnd_below(12u);
    gm.state = GS_ASK;
    if (gm.level == 2u) {                /* a song of MAKE IT SAD's, in its own mood or the other, as the answer asks */
        game_hush();
        player_play(0);
        gm.song = (uint8_t)rnd_below(ui.nfl);
        pg.flip = 0;
        if (sad_load(gm.song))
            return;
        pg.flip = (uint8_t)(gm.minor ^ pg.sad_minor);
    }
    game_play(now);
    ui.redraw = 1;
}

static int game_open(void)
{
    pg_sad_build();
    if (!ui.nfl) {
        vpop_keep("Needs songs", "", "send the songs (the laptop)", 0);
        return 1;
    }
    pg.sad_cplx = 1;
    pg.sad_lights = 3;
    bt_sound(PG_EPIANO_PRESET);
    if (sad_load(0))                     /* (the screen wants a song open; HARD loads its own) */
        return 1;
    gm.level = gm.hist = gm.n = gm.right = gm.wrong = 0;
    gm.state = GS_ASK;
    synth_midi(0xC0u | GM_CH, 0, 0);
    synth_midi(0xB0u | GM_CH, 7u, 115u);
    return 0;
}

static void game_key(uint32_t k)
{
    uint32_t now = plat_ms();
    if (gm.state != GS_ASK || pg.cele_t || !gm.n)
        return;
    game_hush();
    player_halt_at(-1);
    player_play(0);
    if ((k >= CF_KEYS_LEFT) == gm.minor) {
        gm.state = GS_RIGHT;
        gm.right++;
        pg_celebrate(now);
    } else {
        gm.state = GS_WRONG;
        gm.wrong++;
        gm.t0 = now;
    }
    ui.redraw = 1;
}

static void game_input(const int32_t *d, uint32_t down, uint32_t now)
{
    static const char *const LV[3] = {"EASY", "MEDIUM", "HARD"};
    uint32_t e;
    if (pg.phase == PH_HOOK) {           /* PLAY on the welcome screen: the first round (game_tick) */
        if (down >> B_PLAY & 1u)
            pg.phase = PH_PLAY, ui.redraw = 1;
        return;
    }
    if (d[EN_K3]) {
        gm.level = (uint8_t)clamp((int32_t)gm.level + d[EN_K3], 0, 2);
        vpop_show("Level", LV[gm.level], "", 0);
        game_round(now);
    }
    for (e = 0; e < NE; e++)
        if (e != EN_K3 && d[e])
            popup_open(0x20u + e);
    if (down >> B_PLAY & 1u) {           /* replay (the first time: the first round) */
        if (!gm.n)
            game_round(now);
        else if (gm.state == GS_ASK)
            game_play(now);
        ui.redraw = 1;
    }
}

static void game_tick(uint32_t now)
{
    static const uint8_t PROG[4] = {0, 5, 7, 0};
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
    if (pg.phase == PH_HOOK) {
        gm.n = 0;
        return;
    }
    if (!gm.n && !pg.cele_t)
        game_round(now);                 /* (PLAY on the welcome screen, or a knob: the first round) */
    if (gm.state == GS_RIGHT && !pg.cele_t)
        game_round(now);
    if (gm.state == GS_WRONG && now - gm.t0 >= 2000u) {
        gm.state = GS_ASK;
        game_play(now);
        ui.redraw = 1;
    }
    if (gm.state == GS_ASK && gm.chord != -2) {   /* EASY: one triad 2 s; MEDIUM: I IV V I or i iv V i, a second each (V stays major) */
        uint32_t dur = gm.level ? 1000u : 2000u, i = (now - gm.t0) / dur, cnt = gm.level ? 4u : 1u;
        if (i >= cnt) {
            game_hush();
        } else if ((int32_t)i != gm.chord) {
            uint32_t root = 55u + (gm.root + 5u) % 12u + PROG[gm.level ? i : 0u], third = gm.minor && (!gm.level || PROG[i] != 7u) ? 3u : 4u, k;
            game_hush();
            gm.chord = (int8_t)i;
            gm.on[0] = (uint8_t)root, gm.on[1] = (uint8_t)(root + third), gm.on[2] = (uint8_t)(root + 7u);
            for (k = 0; k < 3u; k++)
                synth_midi(0x90u | GM_CH, gm.on[k], 96);
        }
    }
    ui.mid_keys = (1u << NKEYS) - 1u;    /* both halves are answers */
    if (pg.cele_t && now - pg.cele_t < PG_SWEEP_MS)
        pg_lights(now);
    player_stats.game = gm.minor | (uint32_t)gm.level << 1 | (uint32_t)gm.state << 3 | (uint32_t)gm.root << 8 | (uint32_t)gm.right << 16 | (uint32_t)gm.wrong << 24;
}

static const char *game_do_text(void)
{
    return gm.state == GS_WRONG ? "Incorrect, please\ntry again" : "Major or minor?";
}

static void game_face(int32_t cx, int32_t s, uint16_t col)   /* s: 1 a smile, -1 a frown */
{
    int32_t x;
    pg_disc(cx, 30, 28, col);
    pg_disc(cx - 10, 21, 4, C_BLACK);
    pg_disc(cx + 10, 21, 4, C_BLACK);
    for (x = -14; x <= 14; x += 2)
        cv_rect(cx - 1 + x, s > 0 ? 47 - x * x / 24 : 40 + x * x / 24, 3, 3, C_BLACK);
}

static void game_frame(uint32_t now)
{
    static const char *const LV[3] = {"LEVEL EASY", "LEVEL MEDIUM", "LEVEL HARD"};
    uint32_t h = gm.state * 3u + gm.level * 17u + 1u;
    int32_t i;
    (void)now;
    if (!ui.redraw && h == pg.h_do) {
        lcd_done();
        return;
    }
    pg_dobar(game_do_text(), C_HI, C_BLACK);
    pg_ctlbar();
    cv_begin(240, 132, C_BLACK);
    game_face(60, 1, C_HI);
    game_face(180, -1, COL_BLUE);
    cv_rect(119, 0, 2, 106, C_LINE);
    for (i = 0; i < 8; i++) {            /* the arrows, outward */
        cv_rect(4 + i, 83 - i, 1, 2 * i + 1, C_HI);
        cv_rect(235 - i, 83 - i, 1, 2 * i + 1, COL_BLUE);
    }
    text_in(12, 104, 72, &FONT_M, "MAJOR", C_HI);
    text_in(124, 104, 72, &FONT_M, "MINOR", COL_BLUE);
    text_in(0, 240, 113, &FONT_XS, LV[gm.level], C_GRAY);
    cv_blit(0, 56);
    pg.h_do = h;
    ui.redraw = 0;
    lcd_done();
}
