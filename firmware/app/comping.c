/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M13: COMPING LAB; M14: and BASS LAB (the same engine), items of THEORY PLAYGROUND. Included by ui.c after playground.c. A try-it build (docs/plan-M13.md, plan-M14.md).
 *
 * BACKTRACK's engine again (bt_load / bt_live: the switches are seamless, at a bar line for the level and the key, at a phrase for the progression): the progression
 * is one of four backtracks' verse loops (1 POP, 15 MINOR, 24 JAZZ, 20 BLUES), the pattern is bt.style (a row of COMP_PATS, tools/comp_patterns.txt), the level is
 * bt.cplx. gen.c (song_comp_use) builds the harmony layer from the pattern's right-hand strings, the bass layer from the left-hand ones and the drums from
 * its groove.
 * COMPING LAB: the patterns COMP_PATS[0 .. COMP_NCOMP), the band plays them on GM Acoustic Grand (both hands), the drums on the GM kit, quieter; EDIT picks the hands,
 * K4 the key lights, SEQ the drums. BASS LAB: the patterns COMP_PATS[COMP_NCOMP ..): the bass line on GM Electric Bass in LISTEN (muted in YOUR TURN, K4), a quiet
 * chord comp on the piano and the groove's drums (SEQ), the keys one octave down; the lights always show the bass note due now (bright) and the next (dim).
 * Hands, drums and the turn are the mute mask, changed at the next bar. The screen draws the pattern's squares with a playhead. */
#define CL_NPROG 5u
static const uint8_t CL_NUM[CL_NPROG] = {1, 3, 15, 24, 20};       /* the backtracks' numbers (M15: 50S, I vi IV V, backtrack 3, is the second) */
static const char *const CL_PROG[CL_NPROG] = {"POP", "50S", "MINOR", "JAZZ", "BLUES"};
static const char *const CL_HANDS[3] = {"BOTH", "HARMONY", "BASS"};   /* M15: EDIT = PARTS (was HANDS: BOTH / RIGHT ONLY / LEFT ONLY): on a piano the right hand is the harmony, the left the bass */
static const char *const CL_LIGHTS[4] = {"BOTH", "HARMONY", "BASS", "OFF"};
#define CL_LEVEL BT_CPLX_NAME            /* (index 1..3: SIMPLE, MEDIUM, BUSY) */
#define CL_DRUMS_PCT 60u                 /* COMPING LAB's drums play at this % of their loudness (M13: 50) */
#define CL_SPLIT 12                      /* M16: LIGHTS BOTH: the first key of the harmony's zone */
#define CL_BASS_PCT 50u                  /* BASS LAB: the drums and the chord comp */
/* M18: BASS LAB's hit lights. HIT_OFFSET_MS: how long before the player's rendered position the music is heard (the audio buffer, about 9 ms) plus how long
 * a key press takes to be seen (the key scan and the main loop, a few ms). TUNE IT ON THE UNIT: if well-timed presses flash red when late, raise it; when
 * early, lower it */
#define HIT_OFFSET_MS 15u
#define HIT_FLASH_MS 150u
static struct {
    struct pg_hits s;
    int32_t last, lap;                   /* the player's tick last seen; the loop's laps since the start */
    uint32_t fl_ms;                      /* the flash: since (0: none), for how long, the step, green or red */
    uint8_t fl_len, fl_step, fl_green, on;
} ht;
static struct {
    uint8_t k, hands, drums, stage;      /* the progression (0..3), BOTH / RIGHT ONLY / LEFT ONLY, drums on, the DO THIS bar's stage */
    uint8_t hp, dp, turns, lights;       /* the hands and drums in the mute mask now (they follow at the next bar); the key lights (K4, COMPING LAB) */
    uint8_t bass, turn, tp, pad_;        /* BASS LAB: it is open; K4 asks YOUR TURN; YOUR TURN is in the mute mask now */
    uint16_t cp[CL_NPROG];               /* the four backtracks' list indices (0xFFFF: not in the store) */
    int8_t fit, pad2_[3];                /* M16: BASS LAB: the octave the fit chose (the user's OCT+- are on top of it) */
    uint32_t fit_sig;                    /* ... for which progression, pattern, level, key and bar */
    uint32_t bar, h_g, h_t, what_until;    /* the bar the mute mask was last set in; what is on the screen (hashes); the level's "what changed" line is shown until */
} cl;

/* ------------------------------------------------------------------------------ engine --- */
static void cl_apply(void)
{
    /* the melody always; COMPING LAB: RIGHT ONLY mutes the bass layer (bit 1), LEFT ONLY the harmony (bit 2); BASS LAB: YOUR TURN mutes the bass; drums unless on */
    ui.muted = 8u | (cl.bass ? (cl.tp ? 2u : 0u) : (cl.hp ? 1u << cl.hp : 0u)) | (uint32_t)!cl.dp;
    player_mute(ui.muted);
}

static void cl_mutes(void)               /* at the bar line: the parts, the drums and the turn as chosen */
{
    cl.hp = cl.hands;
    cl.dp = cl.drums;
    cl.tp = cl.turn;
    cl_apply();
}

/* M16 Part 2.4: BASS LAB: one octave for the user's keys and the lights together, so every note of the loop's bass line (this level) lies on the 27 keys.
 * Checked at each bar and when the progression, pattern, level or key playing changes; the user's OCT- / OCT+ stay on top of it */
static void cl_fit(uint32_t bar)
{
    uint32_t sig = (bt.prog | bt.style << 6 | bt.cplx << 12 | (uint32_t)bt.key << 16) ^ (bar + 1u) << 20, v, i, lo = 127u, hi = 0, out = 0, from, to;
    const struct song_stream *st;
    struct song_event e;
    int32_t o, up = ui.key + (SV(S_BASS_OCT) ? 12 : 0);
    if (!cl.bass || !ui.s || sig == cl.fit_sig)
        return;
    cl.fit_sig = sig;
    v = player_variant_of(L_BASS);
    if (!v || v > ui.s->layer[L_BASS].variants)
        return;
    st = &ui.s->layer[L_BASS].var[v - 1u];
    from = ui.a_bar * ui.s->bar_ticks;
    to = (ui.b_bar + 1u) * ui.s->bar_ticks;
    for (i = 0; i < st->count; i++) {
        uint32_t p;
        song_event_get(st, i, &e);
        if (e.status != 0x90u || e.tick < from || e.tick >= to)
            continue;
        p = (uint32_t)((int32_t)e.d1 + up);   /* (as the player will send it: not asked of it, it may not have taken this song yet) */
        lo = p < lo ? p : lo;
        hi = p > hi ? p : hi;
    }
    if (lo > hi)
        return;
    o = pg_bass_fit((int32_t)lo, (int32_t)hi, KEY_LOW, -1, OCT_MAX);
    for (i = 0; i < st->count; i++) {
        song_event_get(st, i, &e);
        if (e.status == 0x90u && e.tick >= from && e.tick < to) {
            int32_t k = (int32_t)e.d1 + up - KEY_LOW - 12 * o;
            out += k < 0 || k >= (int32_t)NKEYS;
        }
    }
    if (o != cl.fit) {
        ui.oct = clamp(ui.oct + o - cl.fit, -OCT_MAX, OCT_MAX);
        cl.fit = (int8_t)o;
        player_stats.keys_octave = ui.oct;
    }
    player_stats.bass_fit = (uint32_t)(o + 8) | lo << 8 | hi << 16 | (out > 255u ? 255u : out) << 24;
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
    cl.bass = pg.nug == NG_BASS;
    pg.phase = PH_HOOK;
    for (k = 0; k < CL_NPROG; k++) {
        cl.cp[k] = 0xFFFFu;
        for (i = 0; i < bt.n; i++) {
            const struct lib_item *it = bt_item(i);
            if (it && it->number == CL_NUM[k])
                cl.cp[k] = (uint16_t)i, n++;
        }
    }
    if (!n) {
        vpop_keep("Needs backtracks", "", "", 0);
        return 1;
    }
    for (cl.k = 0; cl.cp[cl.k] == 0xFFFFu; cl.k++)
        ;
    cl.hands = cl.stage = cl.turns = cl.lights = cl.turn = 0;
    cl.drums = 1;                        /* (M14: the drums are on at the start) */
    bt.prog = cl.cp[cl.k];
    bt.style = cl.bass ? COMP_NCOMP : 1;   /* BASS LAB: ROOTS; COMPING LAB: POP EIGHTHS; MEDIUM, C, the pattern's tempo */
    bt.structure = BS_LOOP;
    bt.key = 0;
    bt.cplx = 2;
    bt.bpm_turned = 0;
    bt.bpm = COMP_PATS[bt.style].bpm;
    player_kit(0, cl.bass ? 33u : 0u, 0);   /* the drums on the GM kit, the harmony on Acoustic Grand, the bass on Electric Bass (BASS LAB) or Acoustic Grand */
    if (cl.bass) {
        if (!pg.oct_set) {               /* the keys start one octave down (OCT- and OCT+ still work) */
            pg.oct0 = (int8_t)ui.oct;
            pg.oct_set = 1;
        }
        ui.oct = cl.fit = -1;
        cl.fit_sig = 0;
        player_stats.keys_octave = ui.oct;
        bt_sound(PG_BASSES[0]);
    } else {
        bt_sound(PG_EPIANO_PRESET);
    }
    if (bt_load(0))
        return 1;
    cl_mutes();
    cl.bar = BT_NONE;
    return 0;
}

static void comp_input(uint32_t down, uint32_t now)
{
    int32_t d[NE], e, st = player_state();
    uint32_t lo = cl.bass ? COMP_NCOMP : 0u, cnt = cl.bass ? COMP_N - COMP_NCOMP : COMP_NCOMP;
    for (e = 0; e < (int32_t)NE; e++)
        d[e] = plat_enc((uint32_t)e);
    if (d[EN_K1]) {                      /* K1: the progression (the next one the store has) */
        uint32_t k = cl.k;
        int32_t n = d[EN_K1];
        for (; n; n += n > 0 ? -1 : 1)
            do
                k = (k + (n > 0 ? 1u : CL_NPROG - 1u)) % CL_NPROG;
            while (cl.cp[k] == 0xFFFFu);
        cl.k = (uint8_t)k;
        bt.w_prog = cl.cp[k];
        bt_vp(VK_PROG);
    }
    if (d[EN_K2]) {                      /* K2: the pattern; its tempo too, unless SELECT has been turned */
        bt.w_style = lo + (uint32_t)bt_wrap((int32_t)(bt.w_style - lo) + d[EN_K2], (int32_t)cnt);
        if (!bt.bpm_turned) {
            bt.bpm = COMP_PATS[bt.w_style].bpm;
            cl_set_tempo();
        }
        bt_vp(VK_STYLE);
    }
    if (d[EN_K3]) {                      /* K3: the level (M14: the line under the grid says what it changed, for 4 s) */
        bt.w_cplx = (uint32_t)clamp((int32_t)bt.w_cplx + d[EN_K3], 1, 3);
        bt_vp(VK_CPLX);
        cl.what_until = now + 4000u;
    }
    if (d[EN_K4]) {
        if (cl.bass) {                   /* BASS LAB: LISTEN (left) or YOUR TURN (right), at the next bar */
            cl.turn = (uint8_t)(d[EN_K4] > 0);
            cl.stage = 1;
            vpop_show("Bass Lab", cl.turn ? "YOUR TURN" : "LISTEN", st == PL_PLAYING ? "will start at the next bar" : "", 0);
        } else {                         /* COMPING LAB: the key lights */
            cl.lights = (uint8_t)bt_wrap((int32_t)cl.lights + d[EN_K4], 4);
            vpop_show("Key Lights", CL_LIGHTS[cl.lights], cl.lights ? "" : "bass low, harmony high", 0);
        }
    }
    if (d[EN_PRESET])                    /* PRESETS: the sound of the keys (BASS LAB: its basses) */
        pg_sound(d[EN_PRESET]);
    if (d[EN_ALGO]) {                    /* ALGO: the key */
        bt.w_key = (uint32_t)bt_wrap((int32_t)bt.w_key + d[EN_ALGO], 12);
        bt_vp(VK_KEY);
    }
    if (d[EN_SELECT]) {                  /* SELECT: the tempo */
        bt.bpm = (uint32_t)clamp((int32_t)bt.bpm + d[EN_SELECT], 60, 160);
        bt.bpm_turned = 1;
        cl_set_tempo();
        bt_vp(VK_TEMPO);
    }
    if (d[EN_K1] || d[EN_K2] || d[EN_K3] || d[EN_ALGO]) {
        bt.w_ms = now;                   /* (bt_live: the knobs still for BT_IDLE_MS: the next version is built) */
        if (++cl.turns >= 4u && !cl.stage)
            cl.stage = 1;
        ui.sh_top_key = 0xFFFFFFFFu;
    }
    if (down >> B_SEQ & 1u) {            /* SEQ: the drums, at once (M15); ALBERTI has none */
        if (COMP_PATS[bt.w_style].drums)
            cl.drums = !cl.drums;
        cl.dp = cl.drums;
        cl_apply();
        vpop_show("Drums", !COMP_PATS[bt.w_style].drums ? "No drums for classical" : cl.drums ? "ON" : "OFF", "", 0);
    }
    if ((down >> B_EDIT & 1u) && !cl.bass) {   /* EDIT: the parts, at once (M15: a part muted or unmuted does not wait for the bar) */
        cl.hands = (uint8_t)bt_wrap((int32_t)cl.hands + 1, 3);
        cl.hp = cl.hands;
        cl_apply();
        cl.stage = 2;
        vpop_show("Parts", CL_HANDS[cl.hands], "", 0);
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

/* ------------------------------------------------------------------------------ the hit lights --- */
static void cl_flash(int32_t tick, int green, uint32_t now)
{
    const struct comp_pat *c = &COMP_PATS[bt.style];
    uint32_t len = c->steps * 4u, ms = 60000u / (bt.bpm * c->steps);
    ht.fl_step = (uint8_t)((uint32_t)(tick > 0 ? tick : 0) % ui.s->bar_ticks * len / ui.s->bar_ticks);
    ht.fl_green = (uint8_t)green;
    ht.fl_len = (uint8_t)(ms < HIT_FLASH_MS ? ms : HIT_FLASH_MS);
    ht.fl_ms = now | 1u;
    if (green)
        player_stats.hit_green++;
    else
        player_stats.hit_red++;
}

/* the judge, every frame (press 0) and on a key (press 1): against the tick heard now */
static void cl_judge(int press)
{
    int st = player_state();
    uint32_t now = plat_ms(), lf = 0, lt = 0, at = 0;
    uint8_t v[SONG_VOICING_NOTES];
    int32_t t, h, w, a0 = -PG_NONE, a1 = -PG_NONE, len = 0, base = 0, miss, n = 0, from, q;
    int looping, r;
    if (!cl.bass || !cl.tp || !ui.s || (st != PL_PLAYING && st != PL_COUNT_IN)) {
        ht.on = 0;
        return;
    }
    t = player_tick(0);
    looping = player_loop_of(&lf, &lt) && lt > lf;
    if (looping)
        len = (int32_t)(lt - lf);
    if (!ht.on)
        ht.lap = 0;
    else if (looping && t < ht.last - len / 2)
        ht.lap++;
    ht.last = t;
    h = t + ht.lap * len - ms_ticks(HIT_OFFSET_MS);
    if (looping && h >= (int32_t)lf)
        base = (h - (int32_t)lf) / len * len;     /* the lap heard */
    if (h - base >= 0 && attack_notes(L_BASS, h - base, 0, v, SONG_VOICING_NOTES, &at) && (!looping || !base || at >= lf))
        a0 = (int32_t)at + base;
    else if (looping && base && attack_notes(L_BASS, (int32_t)lt - 1, 0, v, SONG_VOICING_NOTES, &at))
        a0 = (int32_t)at + base - len;
    from = player_play_from();           /* (nothing before the music's start is owed: the count-in) */
    if (a0 < from)
        a0 = -PG_NONE;
    q = !base && h < from - 1 ? from - 1 : h - base;
    if (attack_notes(L_BASS, q < 0 ? 0 : q, 1, v, SONG_VOICING_NOTES, &at) && (!looping || at < lt))
        a1 = (int32_t)at + base;
    else if (looping && attack_notes(L_BASS, (int32_t)lf - 1, 1, v, SONG_VOICING_NOTES, &at))
        a1 = (int32_t)at + base + len;
    w = ms_ticks(PG_WIN_MS);
    if (!ht.on) {                        /* YOUR TURN begins: nothing before it is owed */
        ht.on = 1;
        ht.s.hit = -PG_NONE;
        ht.s.closed = a0;
    }
    miss = pg_hit_frame(&ht.s, h, a0, a1, w);
    if (miss != -PG_NONE)
        cl_flash(miss, 0, now);
    if (a0 != -PG_NONE && (uint32_t)a0 != player_stats.hit_due) {   /* (for the tests: the due note, and when it was heard) */
        player_stats.hit_due = (uint32_t)a0;
        player_stats.hit_due_ms = now - (uint32_t)((h - a0) * 60000 / (int32_t)(ui.s->ppq * player_tempo_of()));
    }
    if (!press)
        return;
    player_stats.hit_seen_ms = now;
    r = pg_hit_press(&ht.s, h, a0, a1, w, &n);
    if (r > 0)
        cl_flash(n, 1, now);
    else if (r < 0 && st == PL_PLAYING)  /* outside every window: the box under the playhead */
        cl_flash(player_tick(PL_LEAD_BEAT_MS), 0, now);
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
    v->nbars = ui.b_bar - ui.a_bar + 1u;   /* the loop's bars (the verse: 8 for the 4-chord progressions, which the strip shows twice, 12 for BLUES) */
    if (s && tk >= 0 && playing) {
        uint32_t b = (uint32_t)tk / s->bar_ticks;
        v->bar = b >= ui.a_bar ? (b - ui.a_bar) % v->nbars : 0u;
        v->step = (uint32_t)tk % s->bar_ticks * v->len / s->bar_ticks;
    }
    v->two = v->c->rh[lv][v->len + 1u];
    v->rh = comp_bar(v->c->rh[lv], v->len, v->bar & 1u);
    v->lh = comp_bar(v->c->lh[lv], v->len, v->bar & 1u);
}

/* BASS LAB's DO THIS text (two lines in LISTEN) and COMPING LAB's */
static const char *cl_do_text(void)
{
    static const char *const T[3] = {"Turn K2 for a new style, K3 for more notes", "Try EDIT: one part at a time", "SEQ adds drums"};
    static char b[64];
    if (player_state() == PL_STOPPED || player_state() == PL_PAUSED)
        return "Press PLAY to start";
    if (!cl.bass)
        return T[cl.stage > 2u || (cl.stage == 2u && cl.drums) ? 0 : cl.stage];   /* (M16: "SEQ adds drums" only while they are off) */
    if (cl.tp)
        return "Play the lit keys";
    b[0] = 0;
    text_cat(b, COMP_PATS[bt.w_style].about);
    text_cat(b, "\n\1Turn K4 to try it yourself!");   /* (\1: pg_dobar draws that line smaller) */
    return b;
}

/* the key lights (M17): of the notes of each part's pattern (lit_press): full when struck and while held, half between a struck note and the next, dark just
 * before a key is struck again. LIGHTS BOTH: both parts the same way, in their halves of the keyboard. A part muted with EDIT is never lit (BASS LAB's YOUR
 * TURN: the note due). The next bass note shows dim in its last beat */
__attribute__((noinline)) static void cl_lights(void)
{
    int32_t tk = player_tick(0), step, top;
    uint32_t mode = cl.bass ? 2u : cl.lights, b = 0, h = 0, bh = 0, hh = 0, bg = 0, hg = 0;   /* 0 BOTH 1 HARMONY 2 BASS 3 OFF */
    int split = mode == 0u;              /* M16: BOTH is a split keyboard, as a pianist's hands: the bass on the lowest 12 keys (F3..E4), the harmony on the upper 15 (F4..G5) */
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
    if (!ui.s || tk < 0 || player_state() != PL_PLAYING || pg.phase == PH_HOOK || mode == 3u)
        return;
    step = (int32_t)(ui.s->ppq / COMP_PATS[bt.style].steps);
    top = split ? CL_SPLIT - 1 : (int32_t)NKEYS - 1;
    if (mode != 1u && (cl.bass || !(ui.muted >> L_BASS & 1u))) {
        b = lit_press(L_BASS, tk, 0, top, step * 3 / 2, step, &bh, &bg);
        ui.dim_keys = next_key(L_BASS, tk, 0, top) & ~(b | bh | bg);
    }
    if (mode < 2u && !(ui.muted >> L_HARM & 1u))
        h = lit_press(L_HARM, tk, split ? CL_SPLIT : 0, (int32_t)NKEYS - 1, step * 3 / 2, step, &hh, &hg);
    ui.lit_keys = b | h;
    ui.mid_keys = (bh | hh) & ~ui.lit_keys;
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
        if (cl.hp != cl.hands || cl.dp != cl.drums || cl.tp != cl.turn)
            cl_mutes();                  /* hands, drums and the turn: at the next bar line */
    }
    cl_fit(st == PL_PLAYING ? bar : BT_NONE);
    cl_judge(0);
    if (ht.fl_ms && now - ht.fl_ms >= ht.fl_len)
        ht.fl_ms = 0;
    cl_look(&v, st == PL_PLAYING);
    cl_lights();
    pg_stats();
    player_stats.pg_pad = v.step | (uint32_t)cl.drums << 8 | (uint32_t)cl.stage << 9 | (uint32_t)cl.hands << 12 | v.bar << 16 | (uint32_t)cl.tp << 28 | (uint32_t)cl.lights << 29;   /* (for the tests) */
    if (cl.bass)
        player_quiet(1u << 0 | 1u << 2, CL_BASS_PCT);
    else
        player_quiet(1u, CL_DRUMS_PCT);
}

/* ----------------------------------------------------------------------------- drawing --- */

/* one step's square at (x, y) h high: lh the left hand (its notes labelled with their degree), ch the step's character, hot the playhead's, on the hand sounds */
__attribute__((noinline)) static void cl_square(int32_t x, int32_t y, int32_t w, int32_t h, int lh, char ch, int hot, int on)
{
    static const char DEGC[9] = {'R', 'T', 'F', 'O', 'A', 'S', 'P', 'D', 'V'};   /* (M15: V, SMOOTH LINE's nearest chord note, is labelled N) */
    static const char *const CL_DEG[10] = {"R", "3", "5", "8", "A", "6", "P", "D", "N", "b7"};
    const uint16_t c[3] = {lh ? COL_CH : C_HI, lh ? RGB(40, 112, 168) : DARK_AMB, lh ? RGB(26, 56, 84) : RGB(86, 52, 14)};   /* start, soft, held */
    uint32_t k;
    if (ch == '.') {
        frame_rect(x, y, w, h, C_LINE);
        return;
    }
    if (ch == 'g') {
        cv_rect(x + w / 2 - 1, y + h / 2 - 1, 3, 3, on ? c[0] : C_DIM);
        return;
    }
    cv_rect(x, y, w, h, !on ? C_LINE : ch == '-' ? c[2] : hot ? C_WHITE : ch == 'x' || (ch >= 'A' && ch <= 'Z') || ch == '7' ? c[0] : c[1]);
    if (lh && ch != '-' && on && !(cl.bass && (ch & ~0x20) == 'R')) {   /* (M16: BASS LAB: the root unlabelled: the user's "stray R" beside BASS) */
        for (k = 0; k < 9u && DEGC[k] != (ch & ~0x20); k++)
            ;
        cv_text(x + (w - text_w(&FONT_T, CL_DEG[k])) / 2, y + (h - 12) / 2, &FONT_T, CL_DEG[k], C_BLACK);
    }
}

/* the chord strip's four boxes: the bars of the loop's line of four (BLUES: the 12 bars in three lines), the one playing lit */
static void cl_strip(const struct cl_view *v, int playing)
{
    const struct song *s = ui.s;
    const struct lib_item *it = bt_item(bt.prog);
    uint32_t i, line = v->bar / 4u;
    cv_begin(240, 30, C_BLACK);
    for (i = 0; i < 4u && s && line * 4u + i < v->nbars; i++) {
        int on = playing && line * 4u + i == v->bar, x = 24 + (int32_t)i * 54;
        char num[8] = "";
        const char *p = it ? it->numerals : "";
        uint32_t want = line * 4u + i, at = 0;
        cv_rect(x, 0, 52, 30, on ? C_HI : C_LINE);
        if (!on)
            cv_rect(x + 1, 1, 50, 28, C_BLACK);
        text_in(x, 52, 1, &FONT_B, chord_name(song_chord_at(s, (ui.a_bar + want) * s->bar_ticks)), on ? C_BLACK : C_WHITE);
        while (*p && *p != '|' && at < want) {   /* (M14: the Roman numeral of the chord, one a bar: the verse's numerals, the line's bar) */
            if (*p == ' ' && p[1] != ' ' && p[1] != '|')
                at++;
            p++;
        }
        while (*p == ' ')
            p++;
        for (at = 0; *p && *p != ' ' && *p != '|' && at < 7u; p++)
            num[at++] = *p;
        num[at] = 0;
        text_in(x, 52, 17, &FONT_T, num, on ? C_BLACK : C_GRAY);
    }
    if (v->nbars > 4u) {                 /* (M14: the 12-bar BLUES: which line of 3) */
        char t[8] = "";
        num_cat(t, line + 1u);
        text_cat(t, "/");
        num_cat(t, (v->nbars + 3u) / 4u);
        cv_text(2, 9, &FONT_T, t, C_GRAY);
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
        t[0] = i % v->c->steps ? BEAT[tri * 4u + i % v->c->steps] : (char)('1' + i / v->c->steps % 4u);   /* M18: the beat counted, 1..4 in each bar */
        cv_text(x + (sw - text_w(&FONT_T, t)) / 2, 0, &FONT_T, t, i % v->c->steps ? C_DIM : C_WHITE);
        if (cl.bass) {                   /* BASS LAB: one row, the bass line, bigger */
            cl_square(x, 13, sw, 38, 1, v->lh[i], i == v->step, !cl.tp);
        } else {
            cl_square(x, 13, sw, 19, 0, v->rh[i], i == v->step, hp != 2u);
            cl_square(x, 33, sw, 19, 1, v->lh[i], i == v->step, hp != 1u);
        }
    }
    if (!cl.bass) {
        cv_text(2, 16, &FONT_XS, "RH", hp == 2u ? C_DIM : C_HI);
        cv_text(2, 36, &FONT_XS, "LH", hp == 1u ? C_DIM : COL_CH);
    } else {
        cv_text(1, 28, &FONT_T, "BASS", cl.tp ? C_DIM : COL_CH);
    }
    if (v->step < v->len)                /* the playhead: the column outlined */
        frame_rect(25 + (int32_t)v->step * pitch, 12, sw + 2, cl.bass ? 40 : 41, C_WHITE);
    if (cl.bass && ht.fl_ms && ht.fl_step < v->len)   /* M18: the hit light: the box green or red, over the playhead */
        cv_rect(25 + (int32_t)ht.fl_step * pitch, 12, sw + 2, 40, ht.fl_green ? RGB(40, 235, 70) : RGB(255, 40, 40));
    if (v->two) {                        /* a two-bar pattern: the bar playing */
        t[0] = (char)('1' + (v->bar & 1u));
        t[1] = '/';
        t[2] = '2';
        cv_text(222, 16, &FONT_T, "BAR", C_GRAY);
        cv_text(222, 28, &FONT_T, t, C_WHITE);
    }
    cv_blit(0, 117);
}

static void cl_settings(const struct cl_view *v)
{
    char t[48] = "";
    cv_begin(240, 30, C_BLACK);
    text_cat(t, CL_PROG[cl.k]);
    text_cat(t, " | ");
    bt_key_name(t, bt_item(bt.prog), bt.key, 0);
    text_cat(t, " | ");
    num_cat(t, bt.bpm);
    text_cat(t, " BPM | DRUMS ");
    text_cat(t, cl.dp ? "ON" : "OFF");
    if (cl.bass) {
        char s[24] = "";
        pl_label(bt_snd(), s);
        text_cat(t, " | ");
        text_cat(t, s);
    }
    cv_text(6, 0, &FONT_XS, t, C_WHITE);
    t[0] = 0;
    text_cat(t, v->c->name);
    text_cat(t, " | ");
    text_cat(t, CL_LEVEL[bt.cplx]);
    text_cat(t, " | ");
    if (cl.bass) {
        text_cat(t, cl.tp ? "YOUR TURN" : "LISTEN");
    } else {
        text_cat(t, CL_HANDS[cl.hp]);
        text_cat(t, " | LIGHTS ");
        text_cat(t, CL_LIGHTS[cl.lights]);
    }
    cv_text(6, 15, &FONT_XS, t, C_HI);
    cv_blit(0, 56);
}

__attribute__((noinline)) static void comp_frame(uint32_t now)
{
    struct cl_view v;
    char b[40];
    const char *d = cl_do_text(), *a;
    int playing = player_state() == PL_PLAYING;
    uint32_t h, hd = hash(d, 7u);
    cl_look(&v, playing);
    bt_next_text(b, 236);
    a = b[0] ? b : now < cl.what_until ? v.c->what[bt.w_cplx - 1u] : cl.bass ? "" : v.c->about;   /* (what waits, else the level's what changed, else the pattern's ABOUT) */
    h = (bt.prog | bt.style << 6 | bt.cplx << 10 | bt.key << 12 | bt.bpm << 16 | (uint32_t)cl.hp << 24 | (uint32_t)cl.dp << 26 | (uint32_t)cl.k << 27 |
         (uint32_t)playing << 29 | (uint32_t)cl.tp << 30 | (uint32_t)cl.lights << 31) ^ (v.bar + 1u) * 0x9E3779B1u ^ (v.step + 1u) * 0x85EBCA6Bu ^ (uint32_t)b[0] ^ (uint32_t)bt.sound << 20 ^ (now < cl.what_until ? 0x77u : 0u) ^ (ht.fl_ms ? (ht.fl_ms ^ (uint32_t)ht.fl_step << 24) | 1u : 0u) * 0xC2B2AE35u;
    if (ui.redraw || hd != cl.h_t) {
        pg_dobar(d, C_HI, C_BLACK);
        cl.h_t = hd;
    }
    if (ui.redraw)
        pg_ctlbar();
    if (ui.redraw || h != cl.h_g) {      /* (the settings, the strip, the grid and the line under it: when the step, the bar or a setting changes) */
        cl_settings(&v);
        cl_strip(&v, playing);
        cl_grid(&v);
        cv_begin(240, 16, C_BLACK);
        text_in(0, 240, 0, text_w(&FONT_S, a) <= 236 ? &FONT_S : text_w(&FONT_XS, a) <= 236 ? &FONT_XS : &FONT_T, a, C_GRAY);   /* (M14: what waits, one size bigger) */
        cv_blit(0, 172);
        cl.h_g = h;
    }
    ui.redraw = 0;
    lcd_done();
    (void)now;
}
