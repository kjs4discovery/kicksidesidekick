/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M16, reworked in M17: two nuggets of THEORY PLAYGROUND's HARMONY group. Included by ui.c after comping.c (their state, cf, and CF_NAME are declared there).
 * THE CIRCLE OF FIFTHS (docs/plan-M17.md Part 4): the wheel in four chapters (K1), its own little band on the GM synth (piano, bass, drums: the song player
 * stays stopped; the logic is playground.h's). THE MAJOR/MINOR GAME (M18 Part 3): an example, major or minor, in eight levels; OCT- answers MAJOR, OCT+
 * MINOR. */
#define GM_CH 12u                        /* both nuggets' piano: GM Acoustic Grand on a channel of its own */
#define CF_BASS_CH 11u
#define CF_BLINK_MS 150u                 /* SHARPS & FLATS: the new note: 3 times on and off, this long each */
enum { CH_CHORDS, CH_CHANGES, CH_RELATIVE, CH_SHARPS };

static void pg_lights(uint32_t now);     /* (playground.c) */

static void circle_hush(void)
{
    static const uint8_t DR[3] = {36, 38, 42};
    uint32_t i;
    for (i = 0; i < 4u; i++)
        if (cf.on[i])
            synth_midi(0x80u | (i < 3u ? GM_CH : CF_BASS_CH), cf.on[i], 0), cf.on[i] = 0;
    for (i = 0; i < 3u; i++)
        if (cf.dr[i])
            synth_midi(0x89u, DR[i], 0), cf.dr[i] = 0;
}

static void circle_stop(void)
{
    circle_hush();
    cf.playing = 0;
    cf.arrow = 0;
    ui.redraw = 1;
}

static void circle_start(uint32_t now)
{
    circle_hush();
    cf.led = cf.cols = 0;
    cf.playing = 1;
    cf.arrow = 0;
    cf.step = -1;
    cf.t0 = now;
    cf.ms = 30000u / bt.bpm;
    ui.redraw = 1;
}

/* both nuggets: the screen wants a song open; it is never played. 1: there is none */
static int cf_song(void)
{
    pg_sad_build();
    if (ui.nfl && !sad_load(0))
        return 0;
    vpop_keep("Needs songs", "", "", 0);   /* (not with the built-in songs) */
    return 1;
}

static int circle_open(void)
{
    if (cf_song())
        return 1;
    cf.ch = cf.k = cf.land = cf.playing = cf.arrow = cf.cols = 0;
    cf.on[0] = cf.on[1] = cf.on[2] = cf.on[3] = cf.dr[0] = cf.dr[1] = cf.dr[2] = 0;
    cf.jump = 1;
    cf.drums = 1;
    cf.blink = 12;
    cf.turn_ms = 0;
    bt.bpm = 100;
    cf.preset = PG_EPIANO_PRESET;
    bt_sound(cf.preset);
    synth_midi(0xC0u | GM_CH, 0, 0);
    synth_midi(0xB0u | GM_CH, 7u, 105u);
    synth_midi(0xC0u | CF_BASS_CH, 33u, 0);
    synth_midi(0xB0u | CF_BASS_CH, 7u, 100u);
    synth_midi(0xB9u, 7u, 70u);
    return 0;
}

/* CHORDS OF THE KEY and KEY CHANGES: a chord lasts 2 beats (4 eighths). CHORDS OF THE KEY: the key's seven, then home again. RELATIVE MINOR (1.0.1): a
 * beat a chord: every chord of the major key and home (eighths 0..15, chords 0..7), a silent bar, the relative minor's (24..39, chords 8..15) */
#define CF_REL_GAP 16u                   /* its silence: eighths 16..23 */
#define CF_REL_MINOR 24u
static const uint8_t CF_PR[4] = {0, 3, 4, 0};   /* KEY CHANGES: I IV V I (a minor key: i iv v i) */

static uint32_t cf_end(void)             /* the eighths of a run (KEY CHANGES: it jumps instead) */
{
    return cf.ch == CH_CHORDS ? 32u : cf.ch == CH_RELATIVE ? 40u : cf.ch == CH_SHARPS ? 9u : 0xFFFFu;
}
static uint32_t cf_len(void) { return cf.ch == CH_RELATIVE ? 2u : 4u; }   /* a chord's eighths */
static uint32_t cf_index(uint32_t s)     /* the chord at eighth s */
{
    return cf.ch != CH_RELATIVE ? s / 4u : s < CF_REL_MINOR ? s / 2u : 8u + (s - CF_REL_MINOR) / 2u;
}
static int cf_silent(uint32_t s) { return cf.ch == CH_RELATIVE && s >= CF_REL_GAP && s < CF_REL_MINOR; }

/* chord `i` of the chapter's run (cf.k): -> its root's pitch class, *third, *fifth; *deg: its degree */
static uint32_t cf_chord_at(uint32_t i, uint32_t *third, uint32_t *fifth, uint32_t *deg)
{
    if (cf.ch == CH_RELATIVE)
        return pg_cf_rel(cf.k, i, third, fifth, deg);
    *deg = cf.ch == CH_CHANGES ? CF_PR[i & 3u] : i % 7u;
    return pg_cf_chord(cf.k, *deg, third, fifth);
}

/* ... its notes: voice led from the chord sounding; a run's first chord (and the relative minor's, after the silence) in root position */
static void cf_notes(uint32_t i, uint8_t *o)
{
    uint32_t third, fifth, deg, r = cf_chord_at(i, &third, &fifth, &deg);
    if (cf.led && !(cf.ch == CH_RELATIVE && i == 8u))
        pg_voice_lead(cf.v, r, third, fifth, o);
    else
        pg_voice_root(r, third, fifth, o);
}

static uint32_t cf_scale_note(uint32_t i)   /* SHARPS & FLATS: the scale up, note i (0..7), in the octave the keys light */
{
    uint32_t third, fifth, r = pg_cf_chord(cf.k, i % 7u, &third, &fifth);
    return pg_cf_home(cf.k) + (r + 12u - pg_cf_tonic(cf.k)) % 12u + (i / 7u) * 12u;
}

static void cf_note_on(uint32_t i, uint32_t note, uint32_t vel)
{
    cf.on[i] = (uint8_t)note;
    synth_midi(0x90u | (i < 3u ? GM_CH : CF_BASS_CH), note, vel);
}

/* a new eighth: what starts and stops */
static void cf_step(void)
{
    uint32_t s = (uint32_t)cf.step, i;
    if (cf.ch == CH_CHANGES && s >= 16u) {   /* the 4 chords are over: the jump, and the progression again */
        cf.from = cf.k;
        cf.k = (uint8_t)pg_cf_land(cf.k, cf.jump, cf.land);
        cf.jj = cf.jump;
        cf.arrow = 1;
        cf.t0 += 16u * cf.ms;
        s -= 16u;
    }
    cf.step = (int32_t)s;
    for (i = 0; i < 3u; i++)             /* the drums of the step before end */
        if (cf.dr[i])
            synth_midi(0x89u, i == 0u ? 36u : i == 1u ? 38u : 42u, 0), cf.dr[i] = 0;
    if (s >= cf_end()) {                 /* once */
        circle_stop();
        return;
    }
    if (cf.ch == CH_RELATIVE) {
        cf.cols = s >= CF_REL_MINOR ? 2u : 1u;
        if (cf_silent(s)) {              /* a bar of silence: piano, bass and drums */
            circle_hush();
            return;
        }
    }
    if (cf.ch == CH_SHARPS) {
        if (s < 8u) {
            circle_hush();
            cf_note_on(0, cf_scale_note(s), 100u);
        }
    } else if (!(s & (cf_len() - 1u))) {
        uint32_t third, fifth, deg, r = cf_chord_at(cf_index(s), &third, &fifth, &deg);
        circle_hush();
        cf_notes(cf_index(s), cf.v);
        cf.led = 1;
        for (i = 0; i < 3u; i++)
            cf_note_on(i, cf.v[i], 84u);
        if (cf.ch != CH_CHORDS)          /* the bass: the root, each chord */
            cf_note_on(3, 36u + r, 96u);
    }
    if (cf.drums) {
        cf.dr[2] = 1;
        synth_midi(0x99u, 42u, s & 1u ? 44u : 64u);
        if (!(s & 3u)) {
            i = s >> 2 & 1u;             /* beats 1, 3: the kick, the snare in turn */
            cf.dr[i] = 1;
            synth_midi(0x99u, i ? 38u : 36u, i ? 80u : 96u);
        }
    }
}

/* ALGO (or K2 / K3 in SHARPS & FLATS) moved the key: the note that is new blinks, whatever plays starts over */
static void cf_turned(uint32_t now)
{
    cf.blink = (uint8_t)pg_cf_blink(cf.from, cf.k);
    cf.turn_ms = now | 1u;
    cf.arrow = cf.cols = 0;
    if (cf.ch == CH_SHARPS)
        circle_stop();
    else if (cf.playing)
        circle_start(now);
    ui.redraw = 1;
}

static void circle_input(const int32_t *d, uint32_t down, uint32_t now)
{
    uint32_t e, i;
    if (d[EN_ALGO]) {                    /* ALGO: the key, round the wheel (each major, then its relative minor); whatever plays starts over in it */
        int32_t n = d[EN_ALGO] % (int32_t)PG_KEYS24;
        cf.from = cf.k;
        cf.k = (uint8_t)(((int32_t)cf.k + n + (int32_t)PG_KEYS24) % (int32_t)PG_KEYS24);
        cf_turned(now);
    }
    if (cf.ch == CH_SHARPS && (d[EN_K2] || d[EN_K3])) {   /* M18: K2 round the major keys, K3 round the minor keys */
        cf.from = cf.k;
        cf.k = (uint8_t)(d[EN_K2] ? pg_cf_ring(cf.k, d[EN_K2], 0) : pg_cf_ring(cf.k, d[EN_K3], 1));
        cf_turned(now);
    }
    if (d[EN_K1]) {                      /* K1: the chapter */
        int was = cf.playing;
        circle_stop();
        i = cf.ch;
        cf.ch = (uint8_t)clamp((int32_t)cf.ch + d[EN_K1], 0, 3);
        if (cf.ch == CH_CHANGES && i != CH_CHANGES)
            cf.jump = 1, cf.land = 0;    /* M18: the chapter opens with K2 +1, K3 MAJOR */
        cf.turn_ms = cf.cols = 0;
        if (was)
            circle_start(now);
        cf.under = 1;
        vpop_show("Chapter", CF_NAME[cf.ch], "", 0);
    }
    if (d[EN_K2] && cf.ch == CH_CHANGES) {
        char v[8] = "";
        cf.jump = (int8_t)pg_cf_jump(cf.jump, d[EN_K2], cf.land);
        snum_cat(v, cf.jump);
        cf.under = 1;
        vpop_show("Jump", v, "notches", 0);
        ui.redraw = 1;
    }
    if (d[EN_K3] && cf.ch == CH_CHANGES) {
        static const char *const L[3] = {"MAJOR", "RELATIVE MINOR", "PARALLEL MINOR"};
        cf.land = (uint8_t)clamp((int32_t)cf.land + d[EN_K3], 0, 2);
        if (!cf.land && !cf.jump)
            cf.jump = 1;
        cf.under = 1;
        vpop_show("Land On", L[cf.land], "", 0);
        ui.redraw = 1;
    }
    for (e = 0; e < NE; e++)             /* the knobs with no job in this chapter */
        if (d[e] && (e == EN_K4 || (cf.ch != CH_CHANGES && cf.ch != CH_SHARPS && (e == EN_K2 || e == EN_K3))))
            popup_open(0x20u + e);
    if (d[EN_PRESET]) {
        pg_sound(d[EN_PRESET]);
        cf.preset = (uint8_t)bt_snd();
    }
    if (d[EN_SELECT]) {
        bt.bpm = (uint32_t)clamp((int32_t)bt.bpm + d[EN_SELECT], 60, 160);
        vsynth_tempo(bt.bpm);
        cf.ms = 30000u / bt.bpm;
        cf.t0 = now - (uint32_t)(cf.step < 0 ? 0 : cf.step) * cf.ms;
        bt_vp(VK_TEMPO);
        ui.redraw = 1;
    }
    if (down >> B_SEQ & 1u) {
        cf.drums = !cf.drums;
        vpop_show("Drums", cf.drums ? "ON" : "OFF", "", 0);
    }
    if (down >> B_PLAY & 1u) {
        if (!cf.playing) {
            circle_start(now);
        } else {
            circle_stop();
        }
    }
}

static void circle_tick(uint32_t now)
{
    uint32_t i, keys = 0, mid = 0;
    if (cf.playing) {
        int32_t s = (int32_t)((now - cf.t0) / cf.ms);
        if (s != cf.step) {
            cf.step = s;
            cf_step();
        }
    }
    if (cf.turn_ms && now - cf.turn_ms >= 6u * CF_BLINK_MS)
        cf.turn_ms = 0;
    if (pg.phase != PH_HOOK) {
        if (cf.ch == CH_SHARPS) {        /* M18: one octave of the scale, home to home; the new note blinks in it */
            mid = pg_cf_octave(cf.k);
            if (cf.on[0])
                keys = 1u << (cf.on[0] - PG_KEY_LO);
            if (cf.turn_ms && cf.blink < 12u) {
                uint32_t b = keys_of(1u << cf.blink) & mid;
                mid &= ~b;
                keys = (now - cf.turn_ms) / CF_BLINK_MS & 1u ? keys & ~b : keys | b;
            }
        } else if (cf.playing && cf.step >= 0) {   /* the chord's exact keys; a key the next chord strikes again goes dark just before */
            uint32_t s = (uint32_t)cf.step, len = cf_len();
            int last = cf.ch == CH_RELATIVE ? s == CF_REL_GAP - 1u || s == 39u : s == (cf.ch == CH_CHORDS ? 31u : 15u);   /* no chord follows */
            for (i = 0; i < 3u; i++)
                if (cf.on[i])
                    keys |= key_bit(cf.on[i]);
            if ((s & (len - 1u)) == len - 1u && !last && cf.t0 + (s + 1u) * cf.ms - now <= LG_GAP_MS) {
                uint8_t v[3];
                cf_notes(cf_index(s) + 1u, v);
                for (i = 0; i < 3u; i++)
                    keys &= ~key_bit(v[i]);
            }
        }
    }
    ui.lit_keys = keys;
    ui.mid_keys = mid & ~keys;
    ui.dim_keys = 0;
    if (pg.cele_t && now - pg.cele_t < PG_SWEEP_MS)
        pg_lights(now);
    player_stats.cf = cf.k | (uint32_t)cf.ch << 8 | (uint32_t)cf.playing << 12 | (uint32_t)cf.land << 16 | (uint32_t)(cf.jump + 8) << 20;
    player_stats.cf_note = cf.blink | (uint32_t)(cf.step + 1) << 8 | (uint32_t)cf.from << 16;
}

static const char *circle_do_text(void)
{
    if (cf.ch == CH_CHORDS)              /* (\1: pg_dobar's smaller font: the line is too wide for the big one) */
        return "\1PLAY: hear the key's chords\n\1ALGO: change key";
    if (cf.ch == CH_SHARPS)
        return "Use ALGO, K2 or K3\nto change key";
    if (cf.ch == CH_RELATIVE)
        return "\1PLAY: every chord of the key,\n\1then of its relative minor";
    return "K2: Change jump size\nK3: Change jump tonality";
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

static void cf_ring(int32_t r, uint16_t c)   /* an outline circle round the wheel's centre */
{
    int32_t x = r, y = 0, e = 1 - r;
    while (x >= y) {
        uint32_t o;
        for (o = 0; o < 8u; o++) {       /* the eight mirror points */
            int32_t a = o & 4u ? y : x, b = o & 4u ? x : y;
            cv_rect(120 + (o & 1u ? -a : a), 58 + (o & 2u ? -b : b), 1, 1, c);
        }
        y++;
        if (e < 0)
            e += 2 * y + 1;
        else
            x--, e += 2 * (y - x) + 1;
    }
}

static void cf_deg(int32_t x, int32_t y, uint16_t c)   /* the diminished chord's small ring (the font has no degree sign) */
{
    cv_rect(x + 1, y, 2, 1, c);
    cv_rect(x + 1, y + 3, 2, 1, c);
    cv_rect(x, y + 1, 1, 2, c);
    cv_rect(x + 3, y + 1, 1, 2, c);
}

/* RELATIVE MINOR: a key's chords in a margin (side 0: MAJOR, left; 1: MINOR, right): a line a chord, name and numeral, the sounding one on white */
static void cf_column(uint32_t side)
{
    uint32_t i;
    int32_t x = side ? 178 : 0;
    text_in(x, PG_CF_SIDE_W, 0, &FONT_T, side ? "MINOR" : "MAJOR", side ? COL_BLUE : C_HI);
    for (i = 0; i < 8u; i++) {
        uint32_t third, fifth, deg;
        int on = cf.playing && cf.step >= 0 && !cf_silent((uint32_t)cf.step) && cf_index((uint32_t)cf.step) == i + side * 8u;
        int32_t y = 13 + (int32_t)i * PG_CF_ROW;
        char n[8], num[4];
        pg_cf_rel(cf.k, i + side * 8u, &third, &fifth, &deg);
        pg_cf_chord_name((cf.k & ~1u) | side, deg, third, fifth, n);
        pg_cf_numeral(deg, third, num);
        if (on)
            cv_rect(x + 1, y, 60, PG_CF_ROW, C_WHITE);
        cv_text(x + PG_CF_NAME_X, y - 1, &FONT_XS, n, on ? C_BLACK : C_WHITE);
        cv_text(x + PG_CF_NUM_X, y - 1, &FONT_XS, num, on ? C_BLACK : C_GRAY);
        if (fifth == 6u)
            cf_deg(x + PG_CF_NUM_X + text_w(&FONT_XS, num) + 1, y + 1, on ? C_BLACK : C_GRAY);
    }
}

/* KEY CHANGES' margins: the jump and where it goes (left), what it feels like (right): the jump just made while playing, else the next one */
static void cf_sides(void)
{
    int made = cf.playing && cf.arrow;
    uint32_t from = made ? cf.from : cf.k, to = made ? cf.k : pg_cf_land(cf.k, cf.jump, cf.land), n, i, gap, h = 0;
    int32_t j = made ? cf.jj : cf.jump, y;
    char v[8] = "", t[16] = "", sh[12], b[5];
    const char *ln[8];
    snum_cat(v, j);
    pg_cf_name(from, b);
    text_cat(t, b);
    text_cat(t, " -> ");
    pg_cf_name(to, b);
    text_cat(t, b);
    text_in(0, PG_CF_SIDE_W, 16, &FONT_S, "JUMP", C_GRAY);
    text_in(0, PG_CF_SIDE_W, 38, &FONT_L, v, C_WHITE);
    text_in(0, PG_CF_SIDE_W, 78, &FONT_XS, t, C_HI);
    n = pg_cf_feel(from, to, j, sh, ln, &gap);
    for (i = 0; i < n; i++)
        h += 14u + (i && gap >> i & 1u ? 3u : 0u);
    for (i = 0, y = (117 - (int32_t)h) / 2; i < n; i++, y += 14) {
        if (i && gap >> i & 1u)
            y += 3;
        text_in(178, PG_CF_SIDE_W, y, &FONT_XS, ln[i], !i && j ? C_HI : C_WHITE);
    }
}

static void cf_bits(int32_t x, int32_t y, const uint8_t *rows, uint32_t n, uint32_t w, uint32_t tall, uint16_t c)   /* a small bitmap, each row `tall` px */
{
    uint32_t r, b;
    for (r = 0; r < n; r++)
        for (b = 0; b < w; b++)
            if (rows[r] >> (w - 1u - b) & 1u)
                cv_rect(x + (int32_t)b, y + (int32_t)(r * tall), 1, (int32_t)tall, c);
}

/* SHARPS & FLATS: the mini staff, x 178..239: five lines 8 px apart (E4 at y 78), a treble clef (8 x 44), the sharps or flats (5 x 10) 7 px apart */
static void cf_staff(int32_t sig)
{
    static const uint8_t CLEF[22] = {0x0C, 0x12, 0x12, 0x12, 0x14, 0x18, 0x30, 0x50, 0x90, 0x9C, 0xB2, 0x91, 0x91, 0x49, 0x2A, 0x1C, 0x08, 0x08, 0x08, 0x68,
                                     0x68, 0x30};
    static const uint8_t SHARP[10] = {0x0A, 0x0A, 0x0B, 0x1E, 0x0A, 0x0A, 0x0B, 0x1E, 0x0A, 0x0A};
    static const uint8_t FLAT[10] = {0x10, 0x10, 0x10, 0x16, 0x19, 0x11, 0x12, 0x14, 0x18, 0x00};
    uint32_t i, n = (uint32_t)(sig < 0 ? -sig : sig);
    for (i = 0; i < 5u; i++)
        cv_rect(178, 46 + (int32_t)i * 8, 62, 1, C_GRAY);
    cf_bits(179, 42, CLEF, 22, 8, 2, C_WHITE);
    for (i = 0; i < n; i++)
        cf_bits(190 + (int32_t)i * 7, 78 - 4 * (int32_t)pg_cf_staff(sig, i) - (sig > 0 ? 5 : 6), sig > 0 ? SHARP : FLAT, 10, 5, 1, C_HI);
}

static void cf_wheel(void)
{
    uint32_t i, k = cf.k, sec = cf.ch == CH_RELATIVE && cf.playing && cf.step >= (int32_t)CF_REL_MINOR, pat = 99u, pm = 0, deg = 0, dim = 0, third = 0, fifth = 0, root = 0;
    int32_t x, y;
    if (cf.ch == CH_RELATIVE)
        k = cf.playing ? (cf.k & ~1u) | sec : cf.k;
    if (cf.playing && cf.step >= 0 && cf.ch != CH_SHARPS &&
        !cf_silent((uint32_t)cf.step)) {     /* the chord sounding: its spot (a minor chord on the inner ring; a diminished one has none) */
        root = cf_chord_at(cf_index((uint32_t)cf.step), &third, &fifth, &deg);
        dim = fifth == 6u;
        pm = third == 3u;
        if (!dim)
            pat = (pm ? root + 3u : root) * 7u % 12u;
    }
    cv_begin(240, 117, C_BLACK);
    cf_ring(57, C_GRAY);
    cf_ring(39, C_GRAY);
    if (cf.ch == CH_RELATIVE) {          /* the link from the major key to its relative minor: one blue shape round both (the glow is drawn over it) */
        cf_at(k / 2u, 49, &x, &y);
        pg_disc(x, y, 13, COL_BLUE);
        cf_at(k / 2u, 29, &x, &y);
        pg_disc(x, y, 12, COL_BLUE);
    }
    for (i = 0; i < 12u; i++) {
        uint32_t d = (i + 12u - k / 2u) % 12u, near = d <= 1u || d == 11u, maj = !d && !(k & 1u), mnr = !d && (k & 1u);
        const felucca_font_t *f = !d ? &FONT_B : near ? &FONT_S : &FONT_XS;   /* (FONT_T has no lower case) */
        cf_at(i, 49, &x, &y);
        if (maj)
            pg_disc(x, y, 10, C_HI);
        if (pat == i && !pm)
            pg_disc(x, y, 10, C_WHITE);
        text_in(x - 12, 24, y - f->h / 2, f, pg_fifth_key(i), maj || (pat == i && !pm) ? C_BLACK : near ? C_WHITE : C_GRAY);
        cf_at(i, 29, &x, &y);
        f = &FONT_XS;
        if (mnr)
            pg_disc(x, y, 9, C_HI);
        if (pat == i && pm)
            pg_disc(x, y, 9, C_WHITE);
        text_in(x - 10, 20, y - f->h / 2, f, pg_fifth_minor(i), mnr || (pat == i && pm) ? C_BLACK : !d ? C_HI : near ? C_WHITE : C_DIM);
    }
    if (cf.ch == CH_CHANGES && cf.arrow)
        cf_ray(cf.from / 2u, cf.from & 1u ? 18 : 40, cf.k / 2u, cf.k & 1u ? 18 : 40, COL_BLUE);
    if (cf.ch == CH_CHORDS && cf.playing && cf.step >= 0) {   /* the numeral beside the wheel, level with its spot (a diminished chord: its root's outer spot) */
        char num[4];
        int32_t w;
        pg_cf_numeral(deg, third, num);
        w = text_w(&FONT_B, num) + (dim ? 6 : 0);
        cf_at(dim ? root * 7u % 12u : pat, !dim && pm ? 29 : 49, &x, &y);
        x = x >= 120 ? 204 : 36;
        y = y < 12 ? 12 : y > 104 ? 104 : y;
        cv_rect(x - 17, y - 10, 34, 20, C_WHITE);
        cv_text(x - w / 2, y - 8, &FONT_B, num, C_BLACK);
        if (dim)
            cf_deg(x - w / 2 + w - 4, y - 6, C_BLACK);
    }
    if (cf.ch == CH_CHANGES)
        cf_sides();
    if (cf.ch == CH_RELATIVE) {          /* the two keys' chords in the margins, the chord sounding lit */
        for (i = 0; i < cf.cols; i++)
            cf_column(i);
    }
    if (cf.ch == CH_SHARPS) {            /* the big count beside the wheel; M18: the key signature on a staff at the right */
        int32_t sig = pg_cf_sig(cf.k);
        char t[4] = "";
        num_cat(t, (uint32_t)(sig < 0 ? -sig : sig));
        text_in(0, 62, 30, &FONT_L, t, C_WHITE);
        text_in(0, 62, 62, &FONT_XS, sig > 0 ? (sig == 1 ? "SHARP" : "SHARPS") : sig < 0 ? (sig == -1 ? "FLAT" : "FLATS") : "NONE", C_HI);
        cf_staff(sig);
    }
    cv_blit(0, 71);
}

static void circle_frame(uint32_t now)
{
    const char *d = circle_do_text();
    uint32_t h = hash(d, 11u), sig = h ^ (cf.k | (uint32_t)cf.ch << 5 | (uint32_t)cf.playing << 7 | (uint32_t)(cf.turn_ms != 0u) << 8 | bt.bpm << 9 |
                                          (cf.playing && cf.step >= 0 ? cf_index((uint32_t)cf.step) + 1u : 0u) << 17 | (uint32_t)cf.cols << 28 | (uint32_t)cf.arrow << 30);
    char t[48] = "";
    (void)now;
    if (!ui.redraw && sig == cf.h) {
        lcd_done();
        return;
    }
    if (ui.redraw || h != pg.h_do)
        pg_dobar(d, C_HI, C_BLACK), pg.h_do = h;
    if (ui.redraw)
        pg_ctlbar();
    if (cf.ch == CH_SHARPS) {            /* the key's sharps or flats, in order */
        int32_t s = pg_cf_sig(cf.k), n = s < 0 ? -s : s, i;
        pg_cf_name(cf.k, t);
        text_cat(t, n ? s > 0 ? "  SHARPS:" : "  FLATS:" : "  no sharps or flats");
        for (i = 0; i < n; i++) {
            char a[3];
            pg_cf_acc(s, (uint32_t)i, a);
            text_cat(t, " ");
            text_cat(t, a);
        }
    } else {
        pg_cf_name(cf.k, t);
        text_cat(t, " | ");
        text_cat(t, CF_NAME[cf.ch]);
        text_cat(t, " | ");
        num_cat(t, bt.bpm);
    }
    cv_begin(240, 15, C_BLACK);
    text_in(0, 240, 0, &FONT_XS, t, C_HI);
    cv_blit(0, 56);
    cf_wheel();
    cf.h = sig;
    ui.redraw = 0;
    lcd_done();
}

/* ------------------------------------------------------------------ THE MAJOR/MINOR GAME --- */
enum { GS_ASK, GS_RIGHT, GS_WRONG };
#define GM_BLOCK_MS 2000u                /* a block chord */
#define GM_NOTE_MS 167u                  /* one note after another: 4 a beat at 90 BPM */
#define GM_LAST_MS 700u                  /* ... the last one */
#define GM_WRONG_MS 2000u                /* "Incorrect, please try again" */
static struct {
    uint8_t level, state, hist, n, right, wrong, streak, idx;   /* idx: the notes of the example started (n + 1: over) */
    uint16_t on, pad;                    /* the notes sounding (bits); idx: the next note to start */
    uint32_t t0, id;                     /* the example's start (WRONG: since); its id */
    struct pg_ex x;
} gm;
static const char *const GM_LEVEL[GL_N] = {"CHORDS (ROOT)", "CHORDS (INVERSIONS)", "BROKEN CHORDS", "7THS (ROOT)", "7THS (INVERSIONS)", "COLOR CHORDS", "SCALES",
                                           "EVERYTHING"};

static uint32_t gm_streak(void) { return gm.streak; }
static uint32_t gm_started(void) { return gm.n; }
static uint32_t gm_mix(void) { return gm.level == GL_EVERY; }
static void gm_name(char *name, char *how) { pg_ex_name(&gm.x, name, how); }
static uint32_t gm_root(void) { return gm.x.root; }
static uint32_t gm_waits(void) { return gm.n && gm.state == GS_ASK && !pg.cele_t; }   /* both octave buttons lit: an answer is awaited */

static void game_off(uint32_t bits)
{
    uint32_t i;
    for (i = 0; i < PG_EX_NOTES; i++)
        if (gm.on >> i & bits >> i & 1u)
            synth_midi(0x80u | GM_CH, gm.x.note[i], 0), gm.on &= (uint16_t)~(1u << i);
}

static void game_hush(void)               /* the examples' notes end (leaving either nugget too) */
{
    game_off(0xFFFFu);
    gm.idx = PG_EX_NOTES + 1u;
    circle_hush();
}

static void game_play(uint32_t now)      /* the example, from its start */
{
    game_hush();
    gm.t0 = now;
    gm.idx = 0;
}

static uint32_t game_rnd(void) { return rnd_next(); }

static void game_round(uint32_t now)     /* a new question */
{
    uint32_t minor = pg_game_pick(rnd_next(), gm.hist, gm.n);
    gm.hist = (uint8_t)(gm.hist << 1 | minor);
    gm.n += gm.n < 8u;
    gm.state = GS_ASK;
    game_hush();
    gm.id = pg_ex_new(&gm.x, gm.level, minor, gm.id, game_rnd);
    game_play(now);
    ui.redraw = 1;
}

static int game_open(void)
{
    if (cf_song())
        return 1;
    bt_sound(PG_EPIANO_PRESET);
    gm.level = gm.hist = gm.n = gm.right = gm.wrong = gm.streak = 0;
    gm.state = GS_ASK;
    gm.id = 0xFFFFFFFFu;
    gm.on = 0;
    synth_midi(0xC0u | GM_CH, 0, 0);
    synth_midi(0xB0u | GM_CH, 7u, 115u);
    return 0;
}

static void game_answer(uint32_t minor)   /* OCT- MAJOR (0), OCT+ MINOR (1) */
{
    uint32_t now = plat_ms();
    if (gm.state != GS_ASK || pg.cele_t || !gm.n)
        return;
    game_hush();
    if (minor == gm.x.minor) {
        gm.state = GS_RIGHT;
        gm.right++;
        gm.streak++;
        pg_celebrate(now);
    } else {
        gm.state = GS_WRONG;
        gm.wrong++;
        gm.streak = 0;
        gm.t0 = now;
    }
    ui.redraw = 1;
}

static void game_input(const int32_t *d, uint32_t down, uint32_t now)
{
    uint32_t e;
    if (pg.phase == PH_HOOK) {           /* PLAY on the welcome screen: the first round (game_tick) */
        if (down >> B_PLAY & 1u)
            pg.phase = PH_PLAY, ui.redraw = 1;
        return;
    }
    if (d[EN_K1]) {                      /* K1: the level; past the first or the last: nothing at all */
        uint32_t lv = (uint32_t)clamp((int32_t)gm.level + d[EN_K1], 0, GL_EVERY);
        if (lv != gm.level) {
            gm.level = (uint8_t)lv;
            gm.streak = 0;
            vpop_show("Level", GM_LEVEL[lv], "", 0);
            if (gm.n)                    /* 1.0.2: not started yet: the level only; PLAY starts */
                game_round(now);
            ui.redraw = 1;
        }
    }
    for (e = 0; e < NE; e++)
        if (e != EN_K1 && d[e])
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
    uint32_t el;
    ui.lit_keys = ui.mid_keys = ui.dim_keys = 0;
    if (pg.phase == PH_HOOK) {
        gm.n = 0;
        return;
    }
    if (gm.state == GS_RIGHT && !pg.cele_t)
        game_round(now);
    if (gm.state == GS_WRONG && now - gm.t0 >= GM_WRONG_MS) {
        gm.state = GS_ASK;               /* the same example again */
        game_play(now);
        ui.redraw = 1;
    }
    el = now - gm.t0;
    if (gm.n && gm.state == GS_ASK && gm.idx <= gm.x.n) {
        uint32_t starts = 0, i, due = el / GM_NOTE_MS + 1u;   /* the steps: a note, or notes together */
        for (i = 0; i < gm.x.n; i++)
            starts += !(gm.x.join >> i & 1u);
        due = due > starts ? starts : due;
        for (i = 0, starts = 0; i < gm.idx && i < gm.x.n; i++)
            starts += !(gm.x.join >> i & 1u);
        for (; gm.idx < gm.x.n && (starts < due || gm.x.join >> gm.idx & 1u); gm.idx++) {
            if (!(gm.x.join >> gm.idx & 1u))
                game_off(0xFFFFu), starts++;
            synth_midi(0x90u | GM_CH, gm.x.note[gm.idx], 96);
            gm.on |= (uint16_t)(1u << gm.idx);
        }
        if (el >= (gm.x.pat == GP_BLOCK ? GM_BLOCK_MS : (due - 1u) * GM_NOTE_MS + GM_LAST_MS) && gm.idx >= gm.x.n)
            game_hush();
    }
    if (pg.cele_t && now - pg.cele_t < PG_SWEEP_MS)
        pg_lights(now);
    player_stats.game = gm.x.minor | (uint32_t)gm.level << 1 | (uint32_t)gm.state << 4 | (uint32_t)gm.right << 16 | (uint32_t)gm.wrong << 24;
    player_stats.game_ex = gm.id | (uint32_t)gm.x.n << 16 | (uint32_t)gm.streak << 24;
}

static const char *game_do_text(void)
{
    return !gm.n ? "Press PLAY to start" : gm.state == GS_WRONG ? "Incorrect, please\ntry again" : "Major or minor?";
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
    uint32_t h = gm.state * 3u + gm.level * 17u + 1u + gm.id * 131u + (gm.n ? 0x1000000u : 0u);
    char t[32] = "LEVEL ", rt[12] = "Root: ";
    (void)now;
    if (!ui.redraw && h == pg.h_do) {
        lcd_done();
        return;
    }
    pg.h_do = h;
    ui.redraw = 0;
    if (gm.state == GS_WRONG) {          /* M17: a screen of its own */
        lcd_fill(0, 0, 240, 240, C_BLACK);
        cv_begin(240, 150, C_BLACK);
        game_face(120, -1, COL_BLUE);
        text_in(0, 240, 80, &FONT_L, "Incorrect,", C_WHITE);
        text_in(0, 240, 116, &FONT_M, "please try again", C_WHITE);
        cv_blit(0, 45);
        lcd_done();
        return;
    }
    pg_dobar(game_do_text(), C_HI, C_BLACK);
    pg_ctlbar();
    cv_begin(240, 132, C_BLACK);
    game_face(60, 1, C_HI);
    game_face(180, -1, COL_BLUE);
    cv_rect(119, 0, 2, 98, C_LINE);
    text_in(12, 104, 60, &FONT_M, "MAJOR", C_HI);
    text_in(124, 104, 60, &FONT_M, "MINOR", COL_BLUE);
    text_in(12, 104, 83, &FONT_XS, "OCT-", C_GRAY);
    text_in(124, 104, 83, &FONT_XS, "OCT+", C_GRAY);
    if (gm.n) {                          /* the note the chord or scale is built on: never major or minor */
        text_cat(rt, pg_root_name(gm.x.root));
        text_in(0, 240, 99, &FONT_B, rt, C_WHITE);
    }
    num_cat(t, gm.level + 1u);
    text_cat(t, "  ");
    text_cat(t, GM_LEVEL[gm.level]);
    text_in(0, 240, 117, &FONT_XS, t, C_GRAY);
    cv_blit(0, 56);
    lcd_done();
}
