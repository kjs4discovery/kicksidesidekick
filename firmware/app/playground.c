/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M12 (M14: reworked): THEORY PLAYGROUND, "nuggets" (short, interactive, no scores): BASS LAB (comping.c's engine), MAKE IT SAD, CALL & RESPONSE, COMPING LAB
 * (comping.c). Included by ui.c after btview.c. The pure logic (the mood remap) is playground.h, host-tested (tools/playground_test.c).
 *
 * The engine is BACKTRACK's (bt.on stays 1, the synth plays the keys on 4 voices, V_PLAY is the screen): MAKE IT SAD opens a SONG LEARN song (lib_open, open_play,
 * the loop on the whole song), CALL & RESPONSE opens backtrack 20 in SHUFFLE (bt_load) and plays the whole 36 bars and its ending, BASS LAB and COMPING LAB are
 * backtracks played from comp_patterns.h. The list (groups like the song library's folders), the welcome screens, the info windows (GLO), the controls
 * and the celebration are this file's. One control map on every nugget: PRESETS the sound of the keys, ALGO the key, SELECT the tempo, PLAY start / stop,
 * GLO info, HOME back (held 2 s: the mode screen); K1-K4, SEQ and EDIT are the nugget's own (docs/controls.md). */
#define PG_CELE_MS 3000u
#define PG_BAR_H 53                      /* M16: the DO THIS bar (was 56) */
#define PG_SWEEP_MS 1000u
#define PG_N 6u                          /* the nuggets (M14: BASS LAB, MAKE IT SAD, CALL & RESPONSE, COMPING LAB; M16: THE CIRCLE OF FIFTHS, THE MAJOR/MINOR GAME) */
#define COL_BLUE RGB(90, 160, 255)
#define COL_CH RGB(70, 170, 240)          /* the left hand's / the band's blue (the grid, the bass line) */
#define PG_EPIANO_PRESET 0u
#define PG_CALL_PRESET 11u               /* M18: CALL & RESPONSE's own sound for the keys: SYNC SCREAM (its arpeggiator is off in the preset; M16: E-SITAR) */
#define PG_CALL_GAIN 282u                /* M18: ... 10 % louder against the band (256: as stored) */
#define PG_CHIME_CH 14u                  /* M18: the Good job chime's channel (celesta) */
#define PG_HARMONICA 22u                 /* GM Harmonica (0-based), CALL & RESPONSE's call */
#define PG_HARM_CH 13u                   /* its channel (the band's are the song's; the keys' is SYNTH_KEYS_CH) */
#define PG_ROWS 7u
#define PG_ROW_H 27
enum { NG_BASS, NG_SAD, NG_CALL, NG_COMP, NG_CIRCLE, NG_GAME };
static const char *const PG_NAME[PG_N] = {"BASS LAB", "MAKE IT SAD", "CALL & RESPONSE", "COMPING LAB", "CIRCLE OF FIFTHS",
                                       "MAJOR/MINOR GAME"};
static const char *const PG_ASK[PG_N] = {"Hear a bass line, then play it", "Switch a song major / minor", "A blues conversation with the band",
                                         "Same chords, different rhythms",
                                         "The 12 keys on one wheel", "Hear which is which"};
static const uint8_t PG_LIST[PG_N] = {NG_BASS, NG_CALL, NG_SAD, NG_CIRCLE, NG_GAME, NG_COMP};   /* the list's order */
static const uint8_t PG_GROUP[PG_N] = {1, 2, 1, 3, 2, 2};                           /* each nugget's group (1 PLAY ALONG, 2 HARMONY, 3 RHYTHM): new nuggets just name one */
static const char *const PG_GNAME[4] = {"ALL NUGGETS", "PLAY ALONG", "HARMONY", "RHYTHM"};
static const uint8_t PG_WID[PG_N] = {TX_W_BASS, TX_W_SAD, TX_W_CALL, TX_W_COMP, TX_W_FIFTH, TX_W_GAME};   /* the welcome texts */
static const uint8_t PG_BASSES[5] = {17, 25, 5, 30, 34};   /* BASS LAB's sounds: DRIVE BASS, OUTRUN BASS, EDS, WOBBLE BASS, PORTA BASS (stock list positions) */
static const char *const SAD_LIGHTS[4] = {"HARMONY", "MELODY", "BASS", "OFF"};

/* t (in tx_buf, edited in place: the breaks become NULs) broken into lines of at most w pixels in font f; a "\n" is a forced break -> the lines' starts */
static uint32_t tx_wrap(char *t, const felucca_font_t *f, int32_t w, const char **ln, uint32_t max)
{
    uint32_t n = 0;
    char *s = t;
    while (*s && n < max) {
        char *brk = 0, *p = s, c;
        for (;; p++) {
            int fit;
            c = *p;
            if (c != ' ' && c != '\n' && c)
                continue;
            *p = 0;
            fit = text_w(f, s) <= w;
            *p = c;
            if (!fit && brk) {
                p = brk;
                break;
            }
            brk = p;
            if (c != ' ')
                break;
        }
        ln[n++] = s;
        c = *p;
        *p = 0;
        s = c ? p + 1 : p;
    }
    return n;
}

/* the info window: a title, the text wrapped (the 15 px font, else the 12 px), "Press any key to close" */
__attribute__((noinline)) static void info_window(const char *title, uint32_t id)
{
    const char *ln[14];
    const felucca_font_t *f = &FONT_S;
    uint32_t n, i, band, pitch;
    n = tx_wrap((char *)tx_get(id), f, 222, ln, 14);
    if (n > 10u) {
        f = &FONT_XS;
        n = tx_wrap((char *)tx_get(id), f, 222, ln, 14);
    }
    pitch = f == &FONT_S ? 17u : 15u;
    for (band = 0; band < 2u; band++) {
        int32_t y0 = (int32_t)band * 120;
        cv_begin(240, 120, C_BLACK);
        cv_band(0, 120);
        if (!band) {
            text_in(0, 240, 3, &FONT_B, title, C_HI);
            cv_rect(0, 25, 240, 1, C_LINE);
        }
        for (i = 0; i < n; i++)
            cv_text(9, 33 + (int32_t)(i * pitch) - y0, f, ln[i], C_WHITE);
        if (band)
            text_in(0, 240, 216 - y0, &FONT_XS, "Press any key to close", C_DIM);
        cv_blit(0, (uint32_t)y0);
    }
}

static const char *const CP_NAME[10] = {"BALLAD", "POP EIGHTHS", "TRESILLO", "CHARLESTON", "BOSSA NOVA", "REGGAE SKANK", "FUNK STABS", "BOOGIE-WOOGIE", "STRIDE", "ALBERTI"};

/* the list's rows: 0xFE "What are theory nuggets?", 0x80 + g a group, else a nugget; -> the count */
static uint32_t pg_rows(uint8_t *r)
{
    uint32_t n = 0, i;
    r[n++] = 0xFEu;
    if (pg.folder < 0) {
        for (i = 0; i < 4u; i++)
            r[n++] = (uint8_t)(0x80u + i);
    } else {
        for (i = 0; i < PG_N; i++)
            if (!pg.folder || PG_GROUP[PG_LIST[i]] == (uint8_t)pg.folder)
                r[n++] = PG_LIST[i];
    }
    return n;
}

/* GLO: what the info window shows: in the list the row selected, in a nugget its own (BASS LAB and COMPING LAB: the style's) */
static void pg_info_draw(void)
{
    const char *title = "THEORY NUGGETS";
    uint32_t id = TX_NUGGETS, i;
    if (ui.back == V_TLIST) {
        uint8_t r[PG_ROWS];
        uint32_t n = pg_rows(r), k = pg.sel < n ? r[pg.sel] : 0xFEu;
        if (k < PG_N) {
            title = PG_NAME[k];
            id = PG_WID[k];
        }
    } else if (pg.nug == NG_BASS) {
        title = COMP_PATS[bt.w_style].name;
        id = TX_I_BS0 + bt.w_style - COMP_NCOMP;
    } else if (pg.nug == NG_SAD) {
        title = "MAKE IT SAD";
        id = TX_I_SAD;
    } else if (pg.nug == NG_CIRCLE) {
        title = CF_NAME[cf.ch];
        id = TX_I_F1 + cf.ch;
    } else if (pg.nug == NG_GAME) {
        title = "MAJOR / MINOR";
        id = TX_I_GAME;
    } else if (pg.nug == NG_CALL) {
        title = "CALL & RESPONSE";
        id = TX_I_CALL;
    } else {
        title = COMP_PATS[bt.w_style].name;
        for (i = 0; i < 10u; i++)
            if (same_text(CP_NAME[i], title))
                id = TX_I_CP0 + i;
    }
    info_window(title, id);
}

static uint32_t pg_rnd(uint32_t x)       /* a small hash: the fireworks' positions and colours */
{
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return x ? x : 2463534242u;
}
static uint32_t pg_count(void) { return PG_N; }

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
    player_mood(0);
    player_quiet(0, 50);
    game_hush();
    synth_midi(0xB0u | PG_HARM_CH, 123u, 0);   /* (the harmonica's notes end) */
    synth_midi(0xB0u | PG_CHIME_CH, 123u, 0);
    pg.ch_t = 0;
    pg.cr_note = 0;
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
}

__attribute__((noinline)) static void pg_oct_back(void)   /* BASS LAB moved the keys' octave down: back */
{
    if (pg.oct_set) {
        ui.oct = pg.oct0;
        player_stats.keys_octave = ui.oct;
        pg.oct_set = 0;
    }
}

__attribute__((noinline)) static void pg_to_list(void)
{
    pg_halt();
    pg_oct_back();
    lib_release();
    pg.cele_t = 0;
    ui.view = V_TLIST;
    ui.redraw = 1;
    pg.shown = 0;
}

__attribute__((noinline)) static void pg_stats(void)
{
    player_stats.pg_on = 1;
    player_stats.pg_nugget = ui.view == V_TLIST ? PG_N : pg.nug;
    player_stats.pg_phase = pg.phase;
    player_stats.pg_goal = pg.nug == NG_CALL ? pg.last_bar : pg.flip;
    player_stats.pg_cele = pg.cele_n;
    player_stats.pg_song = pg.sad_k;
    player_stats.pg_mood = pg.snd;
    player_stats.pg_gaps = pg.resp;
    player_stats.pg_gap_now = pg.cr_over;
    player_stats.pg_lit = ui.lit_keys;
    player_stats.pg_mute = ui.muted;
    player_stats.pg_flags = (uint32_t)pg.goal | (uint32_t)(pg.cele_t != 0) << 1;
    bt_stats();
}

/* ----------------------------------------------------------------------- MAKE IT SAD --- */
#define SAD_LEVEL_H(c) ((c) == 0u ? 1u : (c) == 1u ? 3u : 5u)   /* K3 (SIMPLE / MEDIUM / BUSY): the band's levels together (SONG LEARN's: H1 B1 D1, H3 B2 D2, H5 B4 D3) */
#define SAD_LEVEL_B(c) ((c) == 0u ? 1u : (c) == 1u ? 2u : 4u)
#define SAD_LEVEL_D(c) ((c) == 0u ? 1u : (c) == 1u ? 2u : 3u)

/* M15 (D082): the eight songs, in this order (by title: the library's slugs happy-birthday, saints, auld-lang-syne, clementine, oh-susanna, scarborough-fair, amazing-grace, michael-row);
 * one the unit does not have is skipped -> ui.fl[0 .. ui.nfl) (the list's own order is rebuilt when SONG LEARN opens). The first is the default */
static const char *const SAD_SONGS[8] = {"Happy Birthday to You", "When the Saints Go Marching In", "Auld Lang Syne", "Oh My Darling, Clementine", "Oh! Susanna",
                                         "Scarborough Fair", "Amazing Grace", "Michael, Row the Boat Ashore"};
__attribute__((noinline)) static void pg_sad_build(void)
{
    uint32_t i, k = 0;
    ui.folder = 0;
    for (i = 0; i < 8u; i++) {
        uint32_t f = pg_find(SAD_SONGS[i]);
        if (f != BT_NONE)
            ui.fl[k++] = (uint16_t)f;
    }
    ui.nfl = k;
    ui.fl_seen = 0;                      /* (never equal to lib_changes + 1: SONG LEARN builds its list again) */
}

__attribute__((noinline)) static void sad_levels(void)
{
    uint32_t l, v;
    for (l = 0; l < 3u; l++) {           /* drums, bass, harmony */
        v = l == 0u ? SAD_LEVEL_D(pg.sad_cplx) : l == 1u ? SAD_LEVEL_B(pg.sad_cplx) : SAD_LEVEL_H(pg.sad_cplx);
        if (ui.s->layer[l].variants && v > ui.s->layer[l].variants)
            v = ui.s->layer[l].variants;
        if (ui.s->layer[l].variants && v != player_variant_of(l))
            lib_level(l, v);
    }
}

/* the song at position k of the order, opened (stopped); 1: it could not */
__attribute__((noinline)) static int sad_load(uint32_t k)
{
    const struct song *s;
    uint32_t i, ok = 0, n;
    int r;
    lib_release();
    r = lib_open(ui.fl[k], &s);
    if (r) {
        app_say("SONG ERROR", song_error_name(r));
        return 1;
    }
    open_play(s);
    set_loop(LOOP_OFF);                  /* M18: the song plays once and stops at its end; PLAY: from the top */
    pg.sad_minor = (uint8_t)((0x66u >> (s->key_mode % 7u)) & 1u);   /* minor, dorian, phrygian, locrian: minor-like */
    for (i = 0, n = 0; i < s->ncevt; i++) {   /* the chords that leave the key (their root is not one of its seven notes) */
        uint32_t r0 = song_cevt_root(s, i);
        if (r0 == SONG_NO_CHORD)
            continue;
        n++;
        ok += (uint32_t)(((pg.sad_minor ? 0x5ADu : 0xAB5u) >> ((r0 + 12u - s->key_root % 12u) % 12u)) & 1u);
    }
    pg.sad_far = (uint8_t)((n - ok) * 4u > n);   /* more than a quarter of them: "This song changes key" */
    ui.key = 0;
    player_transpose(0);
    sad_levels();
    ui.view = V_PLAY;
    player_mood(pg.flip ? (pg.sad_minor ? 2 : 1) : 0);
    return 0;
}

/* nugget n opened at its welcome screen, everything stopped */
__attribute__((noinline)) static void pg_open(uint32_t n)
{
    uint32_t k;
    pg_halt();
    pg_oct_back();
    pg.nug = (uint8_t)n;
    pg.phase = PH_HOOK;
    pg.goal = pg.flip = pg.snd = pg.cr_over = pg.resp = pg.spark_n = 0;
    pg.cr_used = 0;
    pg.cr_round = 0xFF;
    pg.hpage = 0;
    pg.cele_t = 0;
    pg.last_bar = BT_NONE;
    pg.shown = pg.h_do = pg.h_ctl = 0;
    bt.kit = 0;
    bt_kit_apply(1);
    ui.key = 0;
    if (n == NG_CALL) {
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
        bt.prog = k, bt.style = 4, bt.structure = BS_FULL, bt.key = 0, bt.cplx = 2, bt.bpm = 92, bt.bpm_turned = 1;   /* 12-BAR BLUES, SHUFFLE, MEDIUM, the whole form */
        bt_sound(PG_CALL_PRESET);
        if (bt_load(0)) {
            pg_to_list();
            return;
        }
        vsynth_gain(PG_CALL_GAIN);       /* (pg_halt's player_quiet gives it back) */
        set_from_bar(song_section_first(ui.s, 1u));   /* Round 1: the 4-bar intro is skipped */
        synth_midi(0xC0u | PG_HARM_CH, PG_HARMONICA, 0);
        synth_midi(0xB0u | PG_HARM_CH, 7u, 100u);
        synth_midi(0xB0u | PG_HARM_CH, 91u, 30u);
    } else if (n == NG_SAD) {
        pg_sad_build();
        if (!ui.nfl) {
            vpop_keep("Needs songs", "", "send the songs (the laptop)", 0);
            pg_to_list();
            return;
        }
        pg.sad_k = 0;                    /* the first song */
        pg.sad_cplx = 1;
        pg.sad_lights = 0;
        bt_sound(PG_EPIANO_PRESET);
        if (sad_load(pg.sad_k)) {
            pg_to_list();
            return;
        }
    } else if (n == NG_CIRCLE ? circle_open() : n == NG_GAME ? game_open() : 0) {   /* (fifths.c) */
        pg_to_list();
        return;
    } else if ((n == NG_BASS || n == NG_COMP) && comp_open()) {   /* BASS LAB, COMPING LAB (comping.c) */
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
    pg.folder = 0;                       /* ALL NUGGETS, open; HOME goes up to the groups */
    pg.sel = 1;
    pg.oct_set = 0;
    pg.sv.prog = bt.prog, pg.sv.style = bt.style, pg.sv.structure = bt.structure, pg.sv.key = bt.key, pg.sv.cplx = bt.cplx;
    pg.sv.kit = bt.kit, pg.sv.bpm = bt.bpm, pg.sv.sound_ref = bt.sound_ref, pg.sv.bpm_turned = bt.bpm_turned;
    pg.sad_k = 0;
    player_stats.mode = 4;
    ui.view = V_TLIST;
    ui.redraw = 1;
}

/* out of THEORY PLAYGROUND (mode_leave, before bt_leave): BACKTRACK's own choices as they were */
__attribute__((noinline)) static void pg_leave(void)
{
    pg_halt();
    pg_oct_back();
    pg.on = 0;
    ui.fl_seen = 0;                      /* (MAKE IT SAD reordered the song list: SONG LEARN builds it again) */
    ui.folder = 0;
    bt.prog = pg.sv.prog, bt.style = pg.sv.style, bt.structure = pg.sv.structure, bt.key = pg.sv.key, bt.cplx = pg.sv.cplx;
    bt.kit = pg.sv.kit, bt.bpm = pg.sv.bpm, bt.sound_ref = pg.sv.sound_ref, bt.bpm_turned = pg.sv.bpm_turned;
    bt.w_prog = bt.prog, bt.w_style = bt.style, bt.w_structure = bt.structure, bt.w_cplx = bt.cplx, bt.w_key = bt.key;
}

/* M18: the Good job chime: a celesta (GM program 9) runs up the major chord 1-3-5-8 of the home note, an octave above middle C, 70 ms apart, the top ringing
 * 300 ms; a fifth or so quieter than the band; sent to the synth as it goes (the music has stopped by now) */
static void pg_chime_tick(uint32_t now)
{
    static const uint8_t UP[4] = {0, 4, 7, 12};
    uint32_t el = now - pg.ch_t;
    if (!pg.ch_t)
        return;
    for (; pg.ch_n < 4u && el >= 70u * pg.ch_n + 1u; pg.ch_n++) {
        synth_midi(0x90u | PG_CHIME_CH, 72u + pg.ch_root + UP[pg.ch_n], 80u);
        player_stats.chimes++;
    }
    if (el >= 3u * 70u + 300u) {
        synth_midi(0xB0u | PG_CHIME_CH, 123u, 0);
        pg.ch_t = 0;
    }
}

static void pg_chime(uint32_t root, uint32_t now)
{
    synth_midi(0xC0u | PG_CHIME_CH, 8u, 0);
    synth_midi(0xB0u | PG_CHIME_CH, 7u, 80u);
    pg.ch_root = (uint8_t)(root % 12u);
    pg.ch_n = 0;
    pg.ch_t = (now - 1u) | 1u;
}

__attribute__((noinline)) static void pg_celebrate(uint32_t now)
{
    pg_chime(pg.nug == NG_GAME ? gm_root() : ui.s ? ui.s->key_root + (uint32_t)(ui.key + 12) : 0u, now);
    pg.phase = PH_AHA;
    pg.goal = 1;
    pg.cele_t = now | 1u;
    pg.rng = rnd_next();
    pg.cele_n++;
    ui.redraw = 1;
}

/* the keys' sound (PRESETS) on every nugget: the next preset of the list (BASS LAB: of its five basses) */
__attribute__((noinline)) static void pg_sound(int32_t d)
{
    if (pg.nug == NG_BASS) {
        uint32_t k = 0, i;
        for (i = 0; i < 5u; i++)
            if (PG_BASSES[i] == bt.sound)
                k = i;
        bt_sound(PG_BASSES[(uint32_t)bt_wrap((int32_t)k + d, 5)]);
    } else {
        bt_sound((uint32_t)bt_wrap((int32_t)bt_snd() + d, (int32_t)pl_count()));
    }
    bt_vp(VK_SOUND);
}

/* ALGO on a nugget that is not the comping engine: the key, a semitone a click, the nearest way (-5..+6) */
__attribute__((noinline)) static void pg_key_turn(int32_t d)
{
    ui.key = ((ui.key + d) % 12 + 12 + 5) % 12 - 5;
    player_transpose(ui.key);
    vpop_show("Key", spell(ui.s->key), "", 0);   /* M15: the key's name only (never "-1" / "+2") */
    ui.redraw = 1;
}

__attribute__((noinline)) static void pg_tempo_turn(int32_t d)   /* SELECT: the tempo (nuggets not on the comping engine) */
{
    char v[16] = "";
    player_tempo((uint32_t)clamp((int32_t)player_tempo_of() + d, (int32_t)PL_BPM_MIN, (int32_t)PL_BPM_MAX));
    vsynth_tempo(player_tempo_of() < 60u ? 60u : player_tempo_of() > 200u ? 200u : player_tempo_of());
    num_cat(v, player_tempo_of());
    text_cat(v, " BPM");
    vpop_show("Tempo", v, "", 0);
}

__attribute__((noinline)) static void sad_input(int32_t *d)
{
    int st = player_state();
    if (d[EN_K1] && ui.nfl) {            /* K1: the song (the same place, no count-in, if it was playing) */
        char v[40] = "";
        int err;
        pg.sad_k = (uint16_t)bt_wrap((int32_t)pg.sad_k + d[EN_K1], (int32_t)ui.nfl);
        pg.flip = pg.snd = 0;
        if (!sad_load(pg.sad_k)) {
            const struct lib_item *it = lib_peek(ui.fl[pg.sad_k], &err);
            text_cat(v, it ? it->title : "?");
            if (st == PL_PLAYING || st == PL_COUNT_IN)
                player_start(start_point(), 0);
            vpop_show("Song", v, "", 0);
        }
        pg.last_bar = BT_NONE;
        ui.redraw = 1;
    }
    if (d[EN_K2]) {                      /* K2: a continuous knob: every detent, either way, toggles MAJOR <-> MINOR (M15), at once (M16: no pop-up, the screen says it) */
        pg.flip ^= (uint8_t)((d[EN_K2] < 0 ? -d[EN_K2] : d[EN_K2]) & 1);
        player_mood(pg.flip ? (pg.sad_minor ? 2 : 1) : 0);
        ui.redraw = 1;
    }
    if (d[EN_K3]) {                      /* K3: SIMPLE / MEDIUM / BUSY, harmony, bass and drums together */
        pg.sad_cplx = (uint8_t)clamp((int32_t)pg.sad_cplx + d[EN_K3], 0, 2);
        sad_levels();
        vpop_show("Song Complexity", BT_CPLX_NAME[pg.sad_cplx + 1u], "", 0);
    }
    if (d[EN_K4]) {                      /* K4: the key lights */
        pg.sad_lights = (uint8_t)bt_wrap((int32_t)pg.sad_lights + d[EN_K4], 4);
        vpop_show("Key Lights", SAD_LIGHTS[pg.sad_lights], "", 0);
    }
    if (d[EN_PRESET])
        pg_sound(d[EN_PRESET]);
    if (d[EN_ALGO])
        pg_key_turn(d[EN_ALGO]);
    if (d[EN_SELECT])
        pg_tempo_turn(d[EN_SELECT]);
}

/* SAD's key lights (K4): the exact keys of the chosen layer's notes, in the mood and key sounding, in its rhythm (M17: lit_press, struck and held; a "step"
 * is a sixteenth, held anything over a third of a beat) */
__attribute__((noinline)) static void sad_lights_set(void)
{
    uint32_t gap;
    if (pg.sad_lights != 3u && ui.s)
        ui.lit_keys = lit_press(pg.sad_lights == 0u ? L_HARM : pg.sad_lights == 1u ? L_MELODY : L_BASS, player_tick(0), 0, (int32_t)NKEYS - 1,
                                (int32_t)ui.s->ppq / 3, (int32_t)ui.s->ppq / 4, &ui.mid_keys, &gap);
}

/* ------------------------------------------------------------------ CALL & RESPONSE --- */
/* the call riffs (semitones above the key's home note at a step of the 12-step swung bar; "bar 1 | bar 2"). A note lasts until the next begins; the last is
 * held to the end of bar 2. R1-R4 are M14's, R5-R12 M16's (original, from the blues scale with an occasional major 3rd or 6th). Each chorus draws A and B
 * at random (rnd.h): its calls 1 and 2 play A, call 3 plays B (the blues' AAB). Per note: step (0..23 over the two bars), semitones; RF_END ends a riff
 *   R1  0:12 3:10 5:7 6:5 9:3 | 0:0 -                  R2  0:0 3:3 5:5 6:6 9:7 | 0:10 3:7 -
 *   R3  0:3 2:4 3:7 6:12 9:10 | 0:7 3:5 5:3 6:0 -      R4  0:7 3:7 6:10 9:7 | 0:5 2:3 3:0 -
 *   R5  0:7 2:10 3:12 6:10 9:7 | 0:5 3:3 6:0 -         R6  0:0 2:0 3:3 6:0 9:3 11:5 | 0:6 2:5 3:3 6:0 -
 *   R7  3:12 5:12 6:10 9:12 | 0:10 3:7 6:5 9:7 -       R8  0:-2 3:0 6:3 9:5 | 0:7 6:0 -
 *   R9  0:3 1:4 3:7 5:9 6:10 | 0:9 2:7 3:4 6:0 -       R10 0:12 3:12 5:10 6:12 9:15 | 0:12 3:10 6:7 -
 *   R11 0:5 3:6 6:7 9:10 | 0:12 6:7 -                  R12 0:7 3:5 5:3 6:0 9:3 | 0:0 -   */
#define N_(s, v) s, (int8_t)(v)
#define RF_END -128, 0
static const int8_t RIFF[] = {
    N_(0, 12), N_(3, 10), N_(5, 7), N_(6, 5), N_(9, 3), N_(12, 0), RF_END,
    N_(0, 0), N_(3, 3), N_(5, 5), N_(6, 6), N_(9, 7), N_(12, 10), N_(15, 7), RF_END,
    N_(0, 3), N_(2, 4), N_(3, 7), N_(6, 12), N_(9, 10), N_(12, 7), N_(15, 5), N_(17, 3), N_(18, 0), RF_END,
    N_(0, 7), N_(3, 7), N_(6, 10), N_(9, 7), N_(12, 5), N_(14, 3), N_(15, 0), RF_END,
    N_(0, 7), N_(2, 10), N_(3, 12), N_(6, 10), N_(9, 7), N_(12, 5), N_(15, 3), N_(18, 0), RF_END,
    N_(0, 0), N_(2, 0), N_(3, 3), N_(6, 0), N_(9, 3), N_(11, 5), N_(12, 6), N_(14, 5), N_(15, 3), N_(18, 0), RF_END,
    N_(3, 12), N_(5, 12), N_(6, 10), N_(9, 12), N_(12, 10), N_(15, 7), N_(18, 5), N_(21, 7), RF_END,
    N_(0, -2), N_(3, 0), N_(6, 3), N_(9, 5), N_(12, 7), N_(18, 0), RF_END,
    N_(0, 3), N_(1, 4), N_(3, 7), N_(5, 9), N_(6, 10), N_(12, 9), N_(14, 7), N_(15, 4), N_(18, 0), RF_END,
    N_(0, 12), N_(3, 12), N_(5, 10), N_(6, 12), N_(9, 15), N_(12, 12), N_(15, 10), N_(18, 7), RF_END,
    N_(0, 5), N_(3, 6), N_(6, 7), N_(9, 10), N_(12, 12), N_(18, 7), RF_END,
    N_(0, 7), N_(3, 5), N_(5, 3), N_(6, 0), N_(9, 3), N_(12, 0), RF_END,
};
#undef N_
#define N_RIFFS 12u

static const int8_t *riff_at(uint32_t r)
{
    const int8_t *p = RIFF;
    for (; r; p += 2)
        if (*p == -128)
            r--;
    return p;
}

/* a chorus's A and B: two different riffs, not yet used in this run while there are such */
static void cr_draw(uint32_t round)
{
    uint32_t k, r;
    for (k = 0; k < 2u; k++) {
        if (__builtin_popcount(pg.cr_used) >= (int)N_RIFFS)
            pg.cr_used = k ? (uint16_t)(1u << pg.cr_a) : 0u;
        do
            r = rnd_below(N_RIFFS);
        while (pg.cr_used >> r & 1u);
        pg.cr_used |= (uint16_t)(1u << r);
        if (k)
            pg.cr_b = (uint8_t)r;
        else
            pg.cr_a = (uint8_t)r;
    }
    pg.cr_round = (uint8_t)round;
    player_stats.cr_riffs = pg.cr_a | (uint32_t)pg.cr_b << 8 | (uint32_t)round << 16 | (uint32_t)pg.cr_used << 20;
}

#define CR_ROUNDS 3u
#define CR_FIRST_BAR 4u                  /* the file's bar where Round 1 starts (after the intro) */
#define CR_LAST_BAR (CR_FIRST_BAR + 12u * CR_ROUNDS)   /* the ending's bar */

__attribute__((noinline)) static void cr_note_off(void)
{
    if (pg.cr_note)
        synth_midi(0x80u | PG_HARM_CH, (uint8_t)(pg.cr_note & 0x7Fu), 0);
    pg.cr_note = 0;
}

/* every frame: where in the form the band is, the call's notes sent on time, the response window, the ending */
__attribute__((noinline)) static void cr_tick(void)
{
    const struct song *s = ui.s;
    int st = player_state();
    int32_t tk = player_tick(0);
    uint32_t bt_ = s ? s->bar_ticks : 1920u, bar, j, line_pos, round;
    if (!s || st != PL_PLAYING || tk < 0) {
        cr_note_off();
        pg.resp = 0;
        if (pg.cr_over && st == PL_STOPPED && !pg.cele_t) {   /* the ending has played: the celebration */
            pg.cr_over = 0;
            pg_celebrate(plat_ms());
        }
        pg.cr_idx = 0;
        pg.last_bar = BT_NONE;
        return;
    }
    bar = (uint32_t)tk / bt_;
    if (bar >= CR_LAST_BAR) {            /* the ending: the band plays it alone */
        cr_note_off();
        pg.resp = 0;
        pg.cr_over = 1;
        return;
    }
    if (bar < CR_FIRST_BAR) {            /* (the intro: only if the song was started from the top) */
        pg.resp = 0;
        return;
    }
    j = bar - CR_FIRST_BAR;
    round = j / 12u;
    line_pos = j % 4u;
    if (bar != pg.last_bar) {
        pg.last_bar = bar;
        if (line_pos == 0u)
            pg.cr_idx = 0;               /* a new call begins */
        if (line_pos == 2u)
            cr_note_off();               /* ... and the response: the harmonica rests */
    }
    pg.resp = (uint8_t)(line_pos >= 2u);
    if (round != pg.cr_round && round < CR_ROUNDS)
        cr_draw(round);
    if (!pg.resp) {                      /* the call: the riff's notes, sent when their step comes (10 ticks ahead) */
        const int8_t *rf = riff_at(line_pos == 0u || line_pos == 1u ? (j % 12u < 8u ? pg.cr_a : pg.cr_b) : pg.cr_a);
        uint32_t t0 = (bar - line_pos) * bt_, step_t = bt_ / 12u;
        while (rf[2u * pg.cr_idx] != -128 && (int32_t)(t0 + (uint32_t)rf[2u * pg.cr_idx] * step_t) <= tk + 10) {
            uint32_t note = (uint32_t)(60 + rf[2u * pg.cr_idx + 1u] + (ui.key + 12) % 12);
            cr_note_off();
            pg.cr_note = note | 0x100u;
            synth_midi(0x90u | PG_HARM_CH, (uint8_t)note, 104);
            player_stats.pg_hits++;          /* (for the tests: the call's notes sent, and the last one) */
            player_stats.pg_pad = note;
            pg.cr_idx++;
        }
        pg.cr_dark = 0;                  /* M17: the same note comes again: its light goes dark just before */
        if (pg.cr_note && pg.cr_idx && rf[2u * pg.cr_idx] != -128 && rf[2u * pg.cr_idx + 1u] == rf[2u * pg.cr_idx - 1u]) {
            pg.cr_dark = (uint8_t)press_gap(tk, (int32_t)(t0 + (uint32_t)rf[2u * pg.cr_idx - 2u] * step_t), (int32_t)(t0 + (uint32_t)rf[2u * pg.cr_idx] * step_t));
            player_stats.press_gaps += pg.cr_dark;
        }
    }
}

/* ------------------------------------------------------------------------ input --- */
__attribute__((noinline)) static void pg_go(void)                  /* PLAY: the band starts (the count-in as set) */
{
    if (pg.phase == PH_HOOK)
        pg.phase = PH_PLAY;
    if (pg.nug == NG_CALL) {
        pg.goal = 0;
        pg.cr_over = 0;
        pg.cr_idx = 0;
        if (player_state() == PL_STOPPED) {   /* a new run: a new draw */
            pg.cr_used = 0;
            pg.cr_round = 0xFF;
        }
    }
    player_start(start_point(), player_count_in_of());
    ui.redraw = 1;
}

__attribute__((noinline)) static void pg_input(uint32_t down, uint32_t now)
{
    int32_t d[NE], e;
    int st = player_state();
    if (pg.phase == PH_HOOK) {           /* M18: a welcome screen: PLAY goes on (BASS LAB's first: to its second), HOME leaves; ui.c keeps the rest out */
        if (down >> B_HOME & 1u) {
            pg_to_list();
        } else if (down >> B_PLAY & 1u) {
            if (pg.nug == NG_BASS && !pg.hpage) {
                pg.hpage = 1;
                pg.shown = 0;
            } else if (pg.nug == NG_BASS || pg.nug == NG_COMP) {
                pg.phase = PH_PLAY;      /* the lab, stopped: choose first, then PLAY */
            } else if (pg.nug == NG_CIRCLE) {
                pg.phase = PH_PLAY;      /* 1.0.1: the chapter, stopped: the next PLAY starts it */
            } else if (pg.nug == NG_GAME) {
                for (e = 0; e < (int32_t)NE; e++)
                    d[e] = 0;
                game_input(d, down, now);
            } else {
                pg_go();
            }
            ui.redraw = 1;
        }
        pg_stats();
        return;
    }
    if (pg.nug == NG_COMP || pg.nug == NG_BASS) {   /* BASS LAB, COMPING LAB (comping.c) */
        comp_input(down, now);
        return;
    }
    for (e = 0; e < (int32_t)NE; e++)
        d[e] = ui_enc((uint32_t)e);
    if (pg.nug == NG_CIRCLE || pg.nug == NG_GAME) {   /* (fifths.c) */
        pg.nug == NG_CIRCLE ? circle_input(d, down, now) : game_input(d, down, now);
        if (down >> B_HOME & 1u) {
            pg_to_list();
            return;
        }
        pg_stats();
        return;
    }
    if (pg.nug == NG_SAD) {
        sad_input(d);
    } else {                             /* CALL & RESPONSE: PRESETS, ALGO, SELECT; K1-K4 have no job (M15: the NOT IMPLEMENTED pop-up) */
        if (d[EN_K1] || d[EN_K2] || d[EN_K3] || d[EN_K4])
            popup_open(0x20u + EN_K1);
        if (d[EN_PRESET])
            pg_sound(d[EN_PRESET]);
        if (d[EN_ALGO])
            pg_key_turn(d[EN_ALGO]);
        if (d[EN_SELECT])
            pg_tempo_turn(d[EN_SELECT]);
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

__attribute__((noinline)) static void pg_open_row(void)
{
    uint8_t r[PG_ROWS];
    uint32_t n = pg_rows(r), k = pg.sel < n ? r[pg.sel] : 0xFEu;
    if (k == 0xFEu) {                    /* "What are theory nuggets?": its info window */
        ui.back = V_TLIST;
        ui.view = V_HELP;
        ui.redraw = 1;
    } else if (k >= 0x80u) {             /* a group */
        pg.folder = (int8_t)(k - 0x80u);
        pg.sel = 1;
        ui.redraw = 1;
    } else {
        pg_open(k);
    }
}

__attribute__((noinline)) static void pg_list_input(uint32_t down)
{
    int32_t d = ui_enc(EN_SELECT), e;
    uint8_t r[PG_ROWS];
    uint32_t n = pg_rows(r);
    for (e = 0; e < (int32_t)NE; e++)
        if (e != EN_SELECT && ui_enc((uint32_t)e))
            popup_open(0x20u + (uint32_t)e);   /* M15: a knob with no job on the list: the NOT IMPLEMENTED pop-up */
    if (d) {
        pg.sel = (uint8_t)clamp((int32_t)pg.sel + d, 0, (int32_t)n - 1);
        ui.redraw = 1;
    }
    if (down & (1u << B_PLAY | 1u << B_EDIT | 1u << B_SEL))
        pg_open_row();
    if (down >> B_HOME & 1u) {           /* up: from a group to the groups (the cursor on it), from the groups to the mode screen */
        if (pg.folder >= 0) {
            pg.sel = (uint8_t)(1 + pg.folder);
            pg.folder = -1;
            ui.redraw = 1;
        } else {
            mode_leave();
        }
    }
    bt_stats();
    pg_stats();
}

/* a key pressed (ui.c's key loop; the sound is already on): CALL & RESPONSE's response sparks */
__attribute__((noinline)) static void pg_key(uint32_t note)
{
    if (pg.nug == NG_BASS && pg.phase != PH_HOOK)
        cl_judge(1);
    if (pg.nug == NG_CALL && pg.phase != PH_HOOK && player_state() == PL_PLAYING && pg.resp) {
        uint32_t r = rnd_next();
        pg.spark_x[pg.spark_n & 7u] = (uint8_t)(10u + r % 86u);
        pg.spark_y[pg.spark_n & 7u] = (uint8_t)(28u + (r >> 8) % 36u);
        pg.spark_c[pg.spark_n & 7u] = (uint8_t)(0x448u >> (note % 12u) & 1u);
        pg.spark_t[pg.spark_n & 7u] = plat_ms();
        pg.spark_n++;
    }
}

/* ------------------------------------------------------------------ text --- */
/* `t` in one line if it fits w, else two, broken at a "\n" or at the space nearest the middle; returns the lines */
__attribute__((noinline)) static uint32_t pg_split(const char *t, const felucca_font_t *f, int32_t w, char (*o)[48])
{
    uint32_t len = 0, mid, best = 0, k, nl = 0;
    o[0][0] = o[1][0] = 0;
    while (t[len])
        len++;
    mid = len / 2u;
    for (k = 1; k < len; k++) {
        if (t[k] == '\n' && !nl) {
            best = k;
            nl = 1;
        } else if (!nl && t[k] == ' ' && (!best || (k > mid ? k - mid : mid - k) < (best > mid ? best - mid : mid - best))) {
            best = k;
        }
    }
    if (!nl && (text_w(f, t) <= w || !best)) {
        text_cat(o[0], t);
        return 1;
    }
    for (k = 0; k < best; k++)
        o[0][k] = t[k], o[0][k + 1u] = 0;
    text_cat(o[1], t + best + 1u);
    return 2;
}

/* the controls bar: two legend rows (draw_legend): the controls of this nugget */
static const char *pg_ctl1(void)
{
    static const char *const T[PG_N] = {"K1 prog|K2 style|K3 level|K4 turn", "K1 song|K2 major/minor|K3 level|K4 lights",
                                        "PRESETS sound|ALGO key|SELECT tempo", "K1 prog|K2 style|K3 level|K4 lights|SEQ drums", "K1 chapter|ALGO key|PLAY",
                                        "K1 level|PLAY replay"};
    if (pg.nug == NG_CIRCLE && cf.ch == 1u)
        return "K1 chapter|K2 jump|K3 land|ALGO key";
    return T[pg.nug];
}
static const char *pg_ctl2(void)
{
    static const char *const T[PG_N] = {"PRESETS sound|ALGO key|SEL tempo|SEQ drums", "PRESETS sound|ALGO key|SEL tempo|GLO info",
                                        "PLAY start|GLO info|HOME back", "PRESETS sound|ALGO key|SEL tempo|EDIT parts", "PRESETS sound|SEL tempo|SEQ drums|GLO info",
                                        "GLO info|HOME back"};
    return T[pg.nug];
}

/* the DO THIS bar's text (plain words that change with the state) */
static const char *pg_do_text(void)
{
    int st = player_state();
    if (pg.nug == NG_CIRCLE)
        return circle_do_text();
    if (pg.nug == NG_GAME)
        return game_do_text();
    if (pg.nug == NG_SAD) {
        if (st == PL_STOPPED)
            return "Press PLAY to hear it again";
        if (st == PL_PAUSED)
            return "Press PLAY to continue";
        return pg.flip ? "Turn K2 again: hear the original" : "Turn K2: hear the other mood";
    }
    if (pg.goal && st == PL_STOPPED)
        return "PLAY again, or HOME";
    if (st == PL_STOPPED || st == PL_PAUSED)
        return "Press PLAY to continue";
    if (pg.cr_over)
        return "The band plays the ending";
    if (pg.resp)
        return "YOUR TURN: answer with the lit keys";
    {
        int32_t tk = player_tick(0);
        uint32_t bt_ = ui.s ? ui.s->bar_ticks : 1920u, bar = tk > 0 ? (uint32_t)tk / bt_ : 0u;
        if (bar >= CR_FIRST_BAR && (bar - CR_FIRST_BAR) % 4u == 1u && (uint32_t)tk % bt_ >= bt_ * 3u / 4u)
            return "Get ready...";
    }
    return "LISTEN to the call";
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
    cv_begin(240, PG_BAR_H, bg);
    for (i = 0; i < n; i++) {
        int small = L[i][0] == '\1';     /* M18: a line marked so: a smaller font */
        text_in(0, 240, (PG_BAR_H - (int32_t)n * 25) / 2 + (int32_t)i * 25 + small * 4, small ? &FONT_S : &FONT_M, L[i] + small, fg);
    }
    cv_blit(0, 0);
    lcd_fill(0, PG_BAR_H, 240, 56 - PG_BAR_H, C_BLACK);   /* (M16: the 3 px gained separate the bar from what is under it) */
}

__attribute__((noinline)) static void pg_ctlbar(void)
{
    draw_legend(188, pg_ctl1());
    draw_legend(Y_LEGEND, pg_ctl2());
}

/* the welcome screen: the title, the text in the biggest font that fits (M15), the controls that work, "Press PLAY to continue" */
__attribute__((noinline)) static void pg_hook(void)
{
    static const felucca_font_t *const F[4] = {&FONT_L, &FONT_M, &FONT_S, &FONT_XS};
    const char *ln[10];
    const felucca_font_t *f = &FONT_XS;
    uint32_t n = 0, i, k, id = PG_WID[pg.nug] + (pg.nug == NG_BASS && pg.hpage);   /* (M16: BASS LAB's has two pages: W_BASS, W_BASS2) */
    cv_begin(240, 144, C_BLACK);
    text_in(0, 240, 4, &FONT_B, PG_NAME[pg.nug], C_HI);
    for (k = 0; k < 4u; k++) {           /* the first font whose wrapped text fits the 114 px under the title (the last: whatever it takes) */
        f = F[k];
        n = tx_wrap((char *)tx_get(id), f, 226, ln, 10);
        if (k == 3u || n * (uint32_t)(f->h + 2) <= 114u)
            break;
    }
    for (i = 0; i < n; i++)
        text_in(0, 240, 28 + (int32_t)(i * (uint32_t)(f->h + 2)), f, ln[i], C_WHITE);
    cv_blit(0, 0);
    draw_legend(158, pg_ctl1());
    draw_legend(184, pg_ctl2());
    cv_begin(240, 30, C_BLACK);
    text_in(0, 240, 2, &FONT_M, "Press PLAY to continue", C_HI);
    cv_blit(0, 210);
}

/* SAD: a face (smile or frown), MAJOR / MINOR, the notes that moved */
__attribute__((noinline)) static void pg_vis_sad(void)
{
    const uint32_t r = ui.s ? (ui.s->key_root + (uint32_t)(ui.key + 12)) % 12u : 0u;
    int minor = pg.snd != pg.sad_minor, s = minor ? -100 : 100, x;
    uint16_t col = minor ? COL_MINOR : C_HI;
    char t[48] = "";
    cv_begin(240, 132, C_BLACK);
    pg_disc(46, 40, 36, col);
    pg_disc(34, 29, 5, C_BLACK);
    pg_disc(58, 29, 5, C_BLACK);
    for (x = -20; x <= 20; x += 2)
        cv_rect(45 + x, 52 + s * (400 - x * x) * 14 / 40000, 4, 4, C_BLACK);
    cv_rect(100, 4, 4, 30, minor ? C_DIM : C_HI);
    cv_text(110, 2, &FONT_L, "MAJOR", minor ? C_DIM : C_HI);
    cv_rect(100, 42, 4, 30, minor ? COL_MINOR : C_DIM);
    cv_text(110, 40, &FONT_L, "MINOR", minor ? COL_MINOR : C_DIM);
    if (pg.snd) {                        /* the notes that moved, in this song's key */
        uint32_t k;
        text_cat(t, pg.sad_minor ? "b3 b6 b7:" : "3rd, 6th:");
        for (k = 0; k < (pg.sad_minor ? 3u : 2u); k++) {
            uint32_t m = r + (pg.sad_minor ? (k == 0 ? 3u : k == 1 ? 8u : 10u) : (k ? 9u : 4u));
            text_cat(t, " ");
            text_cat(t, pg.sad_minor ? FLAT[m % 12u] : SHARP[m % 12u]);
            text_cat(t, ">");
            text_cat(t, pg.sad_minor ? SHARP[(m + 1u) % 12u] : FLAT[(m + 11u) % 12u]);
        }
    }
    text_in(0, 240, 78, &FONT_XS, t, C_WHITE);
    text_in(0, 240, 90, text_w(&FONT_S, ui.s->title) <= 230 ? &FONT_S : &FONT_XS, ui.s->title, C_GRAY);
    cv_rect(40, 107, 160, 1, C_LINE);    /* M18: under the title: two labelled values */
    {
        const char *v = BT_CPLX_NAME[pg.sad_cplx + 1u], *w = SAD_LIGHTS[pg.sad_lights];
        int32_t a = text_w(&FONT_XS, "LEVEL "), b = text_w(&FONT_XS, "LIGHTS "), gap = 22;
        int32_t at = (240 - (a + text_w(&FONT_XS, v) + gap + b + text_w(&FONT_XS, w))) / 2;
        cv_text(at, 108, &FONT_XS, "LEVEL", C_GRAY);
        cv_text(at += a, 108, &FONT_XS, v, C_WHITE);
        cv_text(at += text_w(&FONT_XS, v) + gap, 108, &FONT_XS, "LIGHTS", C_GRAY);
        cv_text(at + b, 108, &FONT_XS, w, C_WHITE);
    }
    if (pg.sad_far)
        text_in(0, 240, 121, &FONT_T, "This song changes key: only its first key flips.", C_DIM);
    cv_blit(0, 56);
}

/* CALL & RESPONSE: two speech bubbles (BAND, YOU); a note of yours sparks; CHORUS n/3 */
__attribute__((noinline)) static void pg_vis_call(uint32_t now)
{
    int32_t tk = player_tick(0), i;
    int playing = player_state() == PL_PLAYING && !pg.resp && !pg.cr_over;
    char t[16] = "CHORUS ";
    uint32_t round = pg.last_bar != BT_NONE && pg.last_bar >= CR_FIRST_BAR ? (pg.last_bar - CR_FIRST_BAR) / 12u : 0u;
    cv_begin(240, 132, C_BLACK);
    pg_bubble(6, 2, 108, 68, playing ? C_HI : C_DIM, C_BLACK);
    cv_rect(22, 70, 14, 3, playing ? C_HI : C_DIM);
    cv_rect(22, 73, 8, 3, playing ? C_HI : C_DIM);
    text_in(6, 108, 8, &FONT_B, "BAND", playing ? C_HI : C_DIM);
    pg_disc(60, 44, playing && ui.s ? 8 + (int32_t)(ui.s->ppq - (uint32_t)(tk > 0 ? tk : 0) % ui.s->ppq) * 14 / (int32_t)ui.s->ppq : 6, playing ? C_HI : C_LINE);
    pg_bubble(126, 2, 108, 68, pg.resp ? C_HI : C_DIM, pg.resp ? RGB(40, 34, 28) : C_BLACK);
    cv_rect(208, 70, 14, 3, pg.resp ? C_HI : C_DIM);
    cv_rect(214, 73, 8, 3, pg.resp ? C_HI : C_DIM);
    text_in(126, 108, 8, &FONT_B, pg.resp ? "YOUR TURN" : "YOU", pg.resp ? C_WHITE : C_DIM);
    for (i = 0; i < 8; i++) {
        int32_t age = (int32_t)(now - pg.spark_t[i]), sz = 5 - age / 160, x = 126 + pg.spark_x[i], y = pg.spark_y[i];
        if (i >= (int32_t)pg.spark_n || age > 800 || sz < 1)
            continue;
        cv_rect(x - sz, y, 2 * sz + 1, 2, pg.spark_c[i] ? COL_BLUE : C_HI);
        cv_rect(x, y - sz, 2, 2 * sz + 1, pg.spark_c[i] ? COL_BLUE : C_HI);
    }
    num_cat(t, (round < 3u ? round : 2u) + 1u);
    text_cat(t, "/3");
    text_in(0, 240, 96, &FONT_S, t, C_WHITE);
    if (ui.s && tk >= 0 && player_state() == PL_PLAYING)   /* M15: the chord playing (as the file spells it), left of CHORUS n/3, from each bar */
        cv_text(8, 92, &FONT_B, chord_name(song_chord_at(ui.s, (uint32_t)tk)), C_HI);
    cv_blit(0, 56);
}

/* the celebration: fireworks (bursts of pixel particles from a small PRNG, growing and then shrinking: nothing flashes), "Great job!" (M15: no mascot) */
__attribute__((noinline)) static void pg_cele_draw(uint32_t now)
{
    static const int8_t D[12][2] = {{64, 0}, {55, 32}, {32, 55}, {0, 64}, {-32, 55}, {-55, 32}, {-64, 0}, {-55, -32}, {-32, -55}, {0, -64}, {32, -55}, {55, -32}};
    static const uint16_t COLS[6] = {RGB(255, 90, 90), RGB(255, 200, 60), RGB(110, 230, 120), RGB(90, 170, 255), RGB(220, 120, 255), RGB(255, 255, 255)};
    int32_t age = (int32_t)(now - pg.cele_t), band, k, i;
    for (band = 0; band < 5; band++) {
        cv_begin(240, 48, C_BLACK);
        for (k = 0; k < 4; k++) {
            int32_t a = age - k * 350, bx, by, sz;
            uint32_t h = pg_rnd(pg.rng + (uint32_t)k * 40503u);
            if (a < 0 || a > 1100)
                continue;
            bx = 20 + (int32_t)((h >> 1) % 200u);
            by = 40 + (int32_t)((h >> 9) % 150u);
            sz = a < 500 ? 4 : a < 800 ? 3 : 2;
            for (i = 0; i < 12; i++) {
                int32_t x = bx + D[i][0] * a / 1000, y = by + D[i][1] * a / 1000 + a * a / 30000 - band * 48;
                if (y >= -3 && y < 48)
                    cv_rect(x, y, sz, sz, COLS[(h >> 17) % 6u]);
            }
        }
        if (band == 2)
            text_in(0, 240, 12, &FONT_L, pg.nug == NG_GAME ? "Good job!" : "Great job!", C_WHITE);
        if (band == 3 && pg.nug == NG_GAME) {   /* M18: what was played, and how when that is not plain */
            char name[24], how[28];
            gm_name(name, how);
            text_in(0, 240, 0, &FONT_M, name, C_WHITE);
            text_in(0, 240, 27, &FONT_S, how, C_GRAY);
        }
        if (band == 4 && pg.nug == NG_GAME && gm_streak() && !(gm_streak() % 5u))   /* M17: 5 in a row */
            text_in(0, 240, 4, &FONT_XS, gm_mix() ? "5 in a row! You've got it." : "5 in a row! Try a harder level (K1)", C_HI);
        cv_blit(0, (uint32_t)band * 48u);
    }
}

/* ---------------------------------------------------------------- the clock --- */
/* CALL & RESPONSE's response: the blues scale of the key ALGO chose (1 b3 4 b5 5 b7: in C, C Eb F Gb G Bb), as pitch classes */
static uint32_t blues_mask(void) { return vsynth_scale_mask(VSC_BLUES, (uint32_t)(ui.key + 12) % 12u); }

__attribute__((noinline)) static void pg_lights(uint32_t now)
{
    const struct song *s = ui.s;
    int st = player_state();
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
    if (pg.cele_t && now - pg.cele_t < PG_SWEEP_MS) {   /* the key-light sweep: left to right and back, about a second */
        uint32_t t = now - pg.cele_t, p = t < PG_SWEEP_MS / 2u ? t * 26u / (PG_SWEEP_MS / 2u) : (PG_SWEEP_MS - t) * 26u / (PG_SWEEP_MS / 2u);
        ui.lit_keys = 7u << (p > 0u ? p - 1u : 0u) & ((1u << NKEYS) - 1u);
        return;
    }
    if (!s || pg.phase == PH_HOOK || st == PL_STOPPED || st == PL_PAUSED)
        return;
    if (pg.nug == NG_CALL) {
        if (pg.resp) {                   /* the response: the blues scale, the blue notes (b3, b5, b7) brighter */
            ui.lit_keys = keys_of(blues_mask());   /* (M15: every allowed key fully lit, in every octave) */
        } else if (pg.cr_note && !pg.cr_dark) {   /* the call: the exact key of the harmonica's note that sounds now */
            ui.lit_keys = key_bit(pg.cr_note & 0x7Fu);
        }
    } else if (pg.nug == NG_SAD) {
        sad_lights_set();
    }
}

/* every frame in a nugget (a pop-up or not): the celebration's time, CALL & RESPONSE's form, the lights */
__attribute__((noinline)) static void pg_tick(uint32_t now)
{
    if (pg.nug == NG_COMP || pg.nug == NG_BASS) {   /* BASS LAB, COMPING LAB (comping.c) */
        comp_tick(now);
        return;
    }
    pg_chime_tick(now);
    if (pg.cele_t && now - pg.cele_t >= PG_CELE_MS) {
        pg.cele_t = 0;
        pg.phase = PH_PLAY;
        ui.redraw = 1;
        pg.shown = 0;
    }
    if (pg.nug == NG_CALL)
        cr_tick();
    if (pg.nug == NG_CIRCLE)
        circle_tick(now);
    if (pg.nug == NG_GAME)
        game_tick(now);
    if (pg.nug == NG_SAD) {
        uint32_t m = player_state() == PL_STOPPED ? pg.flip : (uint32_t)player_mood_now() != 0u;   /* (M18: stopped, K2 shows at once) */
        if (m != pg.snd) {               /* the mood the band plays in changed (at the bar line) */
            pg.snd = (uint8_t)m;
            ui.redraw = 1;
        }
    }
    if (pg.nug != NG_GAME && pg.nug != NG_CIRCLE)
        pg_lights(now);
    {
        char c[112] = "";
        vpop_text(player_stats.pg_do, pg_do_text(), sizeof player_stats.pg_do);
        text_cat(c, pg_ctl1());
        text_cat(c, "|");
        text_cat(c, pg_ctl2());
        vpop_text(player_stats.pg_ctl, c, sizeof player_stats.pg_ctl);
    }
    pg_stats();
}

__attribute__((noinline)) static void pg_frame(uint32_t now)
{
    uint32_t h;
    const char *d;
    int st = player_state();
    if (pg.cele_t) {                     /* the celebration covers the screen (about 3 s) */
        if (ui.redraw || now - pg.draw_ms >= 60u) {
            pg_cele_draw(now);
            pg.draw_ms = now;
            ui.redraw = 0;
        }
        return;
    }
    if (pg.phase == PH_HOOK) {           /* the welcome screen */
        if (ui.redraw || pg.shown != 0xA000u + pg.nug) {
            pg_hook();
            pg.shown = 0xA000u + pg.nug;
        }
        ui.redraw = 0;
        return;
    }
    if (pg.nug == NG_COMP || pg.nug == NG_BASS) {   /* BASS LAB, COMPING LAB (comping.c) */
        comp_frame(now);
        return;
    }
    if (pg.nug == NG_CIRCLE || pg.nug == NG_GAME) {   /* (fifths.c) */
        pg.nug == NG_CIRCLE ? circle_frame(now) : game_frame(now);
        return;
    }
    d = pg_do_text();
    h = (uint32_t)(uintptr_t)d;          /* (the texts are constants: the pointer says which) */
    if (ui.redraw || h != pg.h_do) {
        pg_dobar(d, C_HI, C_BLACK);
        pg.h_do = h;
    }
    if (ui.redraw) {
        pg_ctlbar();
        pg.h_ctl = 1;
    }
    if (ui.redraw || st != PL_STOPPED || pg.draw_st != st) {   /* the picture: 15 frames a second while the band plays, else when it changes */
        if (ui.redraw || now - pg.draw_ms >= 66u || pg.draw_st != st) {
            if (pg.nug == NG_SAD)
                pg_vis_sad();
            else
                pg_vis_call(now);
            pg.draw_ms = now;
            pg.draw_st = (uint8_t)st;
        }
    }
    ui.redraw = 0;
    lcd_done();
}

/* the list: row 0 "What are theory nuggets?", then the groups (or the nuggets of the group open) */
__attribute__((noinline)) static void draw_pg_list(void)
{
    uint8_t r[PG_ROWS];
    uint32_t n = pg_rows(r), i, j;
    const char *gn = pg.folder < 0 ? "GROUPS" : PG_GNAME[pg.folder];
    cv_begin(240, 26, C_BLACK);
    cv_text(6, 1, &FONT_B, "THEORY PLAYGROUND", C_HI);
    cv_text(234 - text_w(&FONT_XS, gn), 6, &FONT_XS, gn, C_DIM);
    cv_rect(0, 25, 240, 1, C_LINE);
    cv_blit(0, 0);
    for (i = 0; i < PG_ROWS; i++) {
        int sel = i == pg.sel;
        cv_begin(240, PG_ROW_H, C_BLACK);
        if (i < n) {
            if (sel)
                cv_rect(2, 0, 236, PG_ROW_H, C_LINE);
            if (r[i] == 0xFEu) {
                cv_text(10, 4, &FONT_B, "What are theory nuggets?", sel ? C_WHITE : C_GRAY);
            } else if (r[i] >= 0x80u) {
                char c[24] = "";
                uint32_t g = r[i] - 0x80u, cnt = 0;
                cv_text(10, 0, &FONT_B, PG_GNAME[g], sel ? C_WHITE : C_GRAY);
                for (j = 0; j < PG_N; j++)
                    cnt += !g || PG_GROUP[j] == g;
                num_cat(c, cnt);
                text_cat(c, cnt == 1u ? " nugget" : " nuggets");
                cv_text(10, 13, &FONT_XS, c, sel ? C_HI : C_DIM);
            } else {
                cv_text(10, 0, &FONT_B, PG_NAME[r[i]], sel ? C_WHITE : C_GRAY);
                cv_text(10, 13, &FONT_XS, PG_ASK[r[i]], sel ? C_HI : C_DIM);
            }
        }
        cv_blit(0, 26u + i * PG_ROW_H);
    }
    draw_legend(Y_LEGEND, "SELECT choose|PLAY open|GLO info|HOME back");
}
