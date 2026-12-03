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
    cf.playing = 1;
    cf.arrow = 0;
    cf.jump_ms = 0;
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
    cf.ch = cf.k = cf.land = cf.playing = cf.arrow = 0;
    cf.on[0] = cf.on[1] = cf.on[2] = cf.on[3] = cf.dr[0] = cf.dr[1] = cf.dr[2] = 0;
    cf.jump = 1;
    cf.drums = 1;
    cf.blink = 12;
    cf.turn_ms = cf.jump_ms = 0;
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

/* the chord of bar `bar` of the chapter's loop (cf.k): its degree; -> its root's pitch class, *third, *fifth; *key: the key it is of */
static uint32_t cf_bar_chord(uint32_t bar, uint32_t *third, uint32_t *fifth, uint32_t *key)
{
    static const uint8_t PR[3][4] = {{0, 3, 4, 0},       /* KEY CHANGES: I IV V I (i iv V i) */
                                     {0, 4, 5, 3},       /* RELATIVE MINOR: I V vi IV */
                                     {0, 5, 2, 6}};      /* ... and i VI III VII */
    uint32_t k = cf.k, d = bar % 7u;
    if (cf.ch == CH_CHANGES)
        d = PR[0][bar & 3u];
    else if (cf.ch == CH_RELATIVE)
        k = (cf.k & ~1u) | (bar >> 2 & 1u), d = PR[1u + (bar >> 2 & 1u)][bar & 3u];
    *key = k;
    return pg_cf_chord(k, d, cf.ch == CH_CHANGES, third, fifth);
}

/* the notes of bar `bar`'s chord, root position in the middle register */
static void cf_bar_notes(uint32_t bar, uint8_t *o)
{
    uint32_t third, fifth, key, r = 55u + (cf_bar_chord(bar, &third, &fifth, &key) + 5u) % 12u;
    o[0] = (uint8_t)r, o[1] = (uint8_t)(r + third), o[2] = (uint8_t)(r + fifth);
}

static uint32_t cf_scale_note(uint32_t i)   /* SHARPS & FLATS: the scale up, note i (0..7) */
{
    uint32_t third, fifth, r = pg_cf_chord(cf.k, i % 7u, 0, &third, &fifth), t = pg_cf_tonic(cf.k);
    return 55u + (t + 5u) % 12u + (r + 12u - t) % 12u + (i / 7u) * 12u;
}

static void cf_note_on(uint32_t i, uint32_t note, uint32_t vel)
{
    cf.on[i] = (uint8_t)note;
    synth_midi(0x90u | (i < 3u ? GM_CH : CF_BASS_CH), note, vel);
}

/* a new eighth: what starts and stops */
static void cf_step(uint32_t now)
{
    uint32_t s = (uint32_t)cf.step, i;
    uint8_t v[3];
    if (cf.ch == CH_CHANGES && s >= 32u) {   /* the 4 bars are over: the jump, and the progression again */
        cf.from = cf.k;
        cf.k = (uint8_t)pg_cf_land(cf.k, cf.jump, cf.land);
        cf.arrow = 1;
        cf.jump_ms = now | 1u;
        cf.t0 += 32u * cf.ms;
        s -= 32u;
    } else if (cf.ch == CH_RELATIVE && s >= 64u) {
        cf.t0 += 64u * cf.ms;
        s -= 64u;
    }
    cf.step = (int32_t)s;
    for (i = 0; i < 3u; i++)             /* the drums of the step before end */
        if (cf.dr[i])
            synth_midi(0x89u, i == 0u ? 36u : i == 1u ? 38u : 42u, 0), cf.dr[i] = 0;
    if ((cf.ch == CH_CHORDS && s >= 56u) || (cf.ch == CH_SHARPS && s >= 16u)) {   /* the 7 chords, the scale: once */
        circle_stop();
        return;
    }
    if (cf.ch == CH_SHARPS) {
        if (!(s & 1u)) {
            circle_hush();
            cf_note_on(0, cf_scale_note(s / 2u), 100u);
        }
    } else if (!(s & 7u)) {
        circle_hush();
        cf_bar_notes(s / 8u, v);
        for (i = 0; i < 3u; i++)
            cf_note_on(i, v[i], 84u);
    }
    if ((cf.ch == CH_CHANGES || cf.ch == CH_RELATIVE) && !(s & 3u)) {   /* the bass: the root on beats 1 and 3 */
        if (cf.on[3])
            synth_midi(0x80u | CF_BASS_CH, cf.on[3], 0);
        cf_bar_notes(s / 8u, v);
        cf_note_on(3, v[0] - 24u + ((v[0] - 24u) < 36u ? 12u : 0u), 96u);
    }
    if (cf.drums) {
        cf.dr[2] = 1;
        synth_midi(0x99u, 42u, s & 1u ? 44u : 64u);
        if (!(s & 3u)) {
            i = s >> 2 & 1u;             /* beats 1, 3 the kick; 2, 4 the snare */
            cf.dr[i] = 1;
            synth_midi(0x99u, i ? 38u : 36u, i ? 80u : 96u);
        }
    }
}

static void circle_input(const int32_t *d, uint32_t down, uint32_t now)
{
    uint32_t e;
    if (d[EN_ALGO]) {                    /* ALGO: the key, round the wheel (each major, then its relative minor); whatever plays starts over in it */
        int32_t n = d[EN_ALGO];
        for (; n; n += n > 0 ? -1 : 1) {
            cf.from = cf.k;
            cf.k = (uint8_t)((cf.k + (n > 0 ? 1u : PG_KEYS24 - 1u)) % PG_KEYS24);
        }
        cf.blink = (uint8_t)pg_cf_blink(cf.from, cf.k);
        cf.turn_ms = now | 1u;
        cf.arrow = 0;
        if (cf.ch == CH_SHARPS)
            circle_stop();
        else if (cf.playing)
            circle_start(now);
        ui.redraw = 1;
    }
    if (d[EN_K1]) {                      /* K1: the chapter */
        int was = cf.playing;
        circle_stop();
        cf.ch = (uint8_t)clamp((int32_t)cf.ch + d[EN_K1], 0, 3);
        cf.turn_ms = 0;
        if (was)
            circle_start(now);
        vpop_show("Chapter", CF_NAME[cf.ch], "", 0);
    }
    if (d[EN_K2] && cf.ch == CH_CHANGES) {
        char v[8] = "";
        cf.jump = (int8_t)clamp((int32_t)cf.jump + d[EN_K2], -6, 6);
        snum_cat(v, cf.jump);
        vpop_show("Jump", v, "notches", 0);
        ui.redraw = 1;
    }
    if (d[EN_K3] && cf.ch == CH_CHANGES) {
        static const char *const L[3] = {"MAJOR", "RELATIVE MINOR", "PARALLEL MINOR"};
        cf.land = (uint8_t)clamp((int32_t)cf.land + d[EN_K3], 0, 2);
        vpop_show("Land On", L[cf.land], "", 0);
        ui.redraw = 1;
    }
    for (e = 0; e < NE; e++)             /* the knobs with no job in this chapter */
        if (d[e] && (e == EN_K4 || (cf.ch != CH_CHANGES && (e == EN_K2 || e == EN_K3))))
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
        if (pg.phase == PH_HOOK || !cf.playing) {
            pg.phase = PH_PLAY;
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
            cf_step(now);
        }
    }
    if (cf.turn_ms && now - cf.turn_ms >= 6u * CF_BLINK_MS)
        cf.turn_ms = 0;
    if (cf.jump_ms && now - cf.jump_ms >= 4000u)
        cf.jump_ms = 0;
    if (pg.phase != PH_HOOK) {
        if (cf.ch == CH_RELATIVE) {      /* the 7 notes both keys share, in every octave; the home note of the section brighter, flashing on its first beat */
            uint32_t sec = cf.playing && cf.step >= 32;
            keys = keys_of(1u << pg_cf_tonic(cf.playing ? (cf.k & ~1u) | sec : cf.k));
            mid = keys_of(pg_fifth_mask(cf.k / 2u)) & ~keys;
            if (cf.playing && cf.step >= 0 && ((uint32_t)cf.step & 31u) < 2u && (now - cf.t0) / CF_BLINK_MS & 1u)
                keys = 0;
        } else if (cf.ch == CH_SHARPS) {
            mid = keys_of(pg_fifth_mask(cf.k / 2u));
            if (cf.on[0])
                keys = key_bit(cf.on[0]);
            if (cf.turn_ms && cf.blink < 12u) {
                uint32_t b = keys_of(1u << cf.blink);
                mid &= ~b;
                keys = (now - cf.turn_ms) / CF_BLINK_MS & 1u ? keys & ~b : keys | b;
            }
        } else if (cf.playing && cf.step >= 0) {   /* the chord's exact keys; a key the next chord strikes again goes dark just before */
            for (i = 0; i < 3u; i++)
                if (cf.on[i])
                    keys |= key_bit(cf.on[i]);
            if ((((uint32_t)cf.step & 7u) == 7u) && cf.t0 + ((uint32_t)cf.step + 1u) * cf.ms - now <= LG_GAP_MS &&
                !(cf.ch == CH_CHORDS ? cf.step >= 55 : cf.step >= 31)) {
                uint8_t v[3];
                cf_bar_notes((uint32_t)cf.step / 8u + 1u, v);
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
    static char b[64];
    static const char *const FAR[7] = {"same key", "smooth", "close", "a lift", "bright", "bold", "far away"};
    uint32_t a = (uint32_t)(cf.jump < 0 ? -cf.jump : cf.jump);
    char n[5], m[5];
    if (cf.ch == CH_CHORDS)
        return "PLAY: hear 7 chords\nALGO: change key";
    if (cf.ch == CH_SHARPS)
        return "ALGO: turn the circle,\nwatch sharps and flats";
    b[0] = 0;
    if (cf.ch == CH_RELATIVE) {
        pg_cf_name(cf.k & ~1u, n);
        pg_cf_name(cf.k | 1u, m);
        text_cat(b, n);
        text_cat(b, " major and ");
        text_cat(b, m);
        text_cat(b, ": same\n7 notes, a different home");
        return b;
    }
    if (!cf.jump_ms)
        return "K2: jump size (- = back)\nK3: major or minor";
    pg_cf_name(cf.from, n);
    pg_cf_name(cf.k, m);
    text_cat(b, n);
    text_cat(b, " -> ");
    text_cat(b, m);
    text_cat(b, "\n");
    if (a) {
        num_cat(b, a);
        text_cat(b, a > 1u ? " notches, " : " notch, ");
    }
    text_cat(b, cf.land == 2u ? "parallel minor" : cf.land == 1u ? (a ? "to the minor" : "relative minor") : FAR[a]);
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

static void cf_wheel(void)
{
    uint32_t i, k = cf.k, sec = cf.ch == CH_RELATIVE && cf.playing && cf.step >= 32, pat = 99u, pm = 0, bar = 0, dim = 0, third = 0, fifth = 0, key = 0, root = 0;
    int32_t x, y;
    if (cf.ch == CH_RELATIVE)
        k = cf.playing ? (cf.k & ~1u) | sec : cf.k;
    if (cf.playing && cf.step >= 0 && cf.ch != CH_SHARPS) {   /* the chord sounding: its spot (a minor chord on the inner ring; a diminished one has none) */
        bar = (uint32_t)cf.step / 8u;
        root = cf_bar_chord(bar, &third, &fifth, &key);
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
    if (cf.ch == CH_CHORDS && cf.playing && cf.step >= 0) {   /* the numeral beside the spot; the diminished chord in a box of its own */
        char num[4];
        const char *r = "I\0\0\0II\0\0III\0IV\0\0V\0\0\0VI\0\0VII" + bar % 7u * 4u;
        for (i = 0; i < 4u; i++)         /* the numeral: small letters for a minor and a diminished chord */
            num[i] = (char)(r[i] && third == 3u ? r[i] | 32 : r[i]);
        if (dim) {
            char t[16] = "";
            uint32_t pc = root;
            text_cat(t, num);
            text_cat(t, "  ");
            text_cat(t, pg_fifth_key(pc * 7u % 12u));
            text_cat(t, " dim");
            cv_rect(160, 94, 80, 22, C_HI);
            cv_rect(161, 95, 78, 20, C_BLACK);
            text_in(160, 80, 97, &FONT_XS, t, C_WHITE);
        } else {
            cf_at(pat, pm ? 29 : 49, &x, &y);
            x = x >= 120 ? 204 : 36;     /* beside the wheel, level with its spot, a line to it */
            y = y < 12 ? 12 : y > 104 ? 104 : y;
            cv_rect(x - 17, y - 10, 34, 20, C_WHITE);
            text_in(x - 17, 34, y - 8, &FONT_B, num, C_BLACK);
        }
    }
    if (cf.ch == CH_SHARPS) {            /* the big count beside the wheel */
        int32_t sig = pg_cf_sig(cf.k);
        char t[4] = "";
        num_cat(t, (uint32_t)(sig < 0 ? -sig : sig));
        text_in(0, 62, 30, &FONT_L, t, C_WHITE);
        text_in(0, 62, 62, &FONT_XS, sig > 0 ? (sig == 1 ? "SHARP" : "SHARPS") : sig < 0 ? (sig == -1 ? "FLAT" : "FLATS") : "NONE", C_HI);
        if (cf.k & 1u) {
            char s[12] = "";
            text_cat(s, pg_fifth_key(cf.k / 2u));
            text_cat(s, " major");
            text_in(178, 62, 36, &FONT_XS, "same as", C_GRAY);
            text_in(178, 62, 52, &FONT_XS, s, C_WHITE);
        }
        if (cf.turn_ms && cf.blink == 12u) {
            text_in(0, 62, 84, &FONT_XS, "no change:", C_GRAY);
            text_in(0, 62, 98, &FONT_XS, "same notes", C_GRAY);
        }
    }
    cv_blit(0, 71);
}

static void circle_frame(uint32_t now)
{
    const char *d = circle_do_text();
    uint32_t h = hash(d, 11u), sig = h ^ (cf.k | (uint32_t)cf.ch << 5 | (uint32_t)cf.playing << 7 | (uint32_t)(cf.turn_ms != 0u) << 8 | bt.bpm << 9 |
                                          (uint32_t)(cf.playing ? cf.step / 8 + 1 : 0) << 17 | (uint32_t)cf.arrow << 30);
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
static uint32_t gm_mix(void) { return gm.level == GL_EVERY; }
static void gm_name(char *name, char *how) { pg_ex_name(&gm.x, name, how); }
static uint32_t gm_root(void) { return gm.x.root; }
static uint32_t gm_waits(void) { return gm.state == GS_ASK && !pg.cele_t; }   /* both octave buttons lit: an answer is awaited */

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
            game_round(now);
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
    if (!gm.n && !pg.cele_t)
        game_round(now);                 /* (PLAY on the welcome screen, or a knob: the first round) */
    if (gm.state == GS_RIGHT && !pg.cele_t)
        game_round(now);
    if (gm.state == GS_WRONG && now - gm.t0 >= GM_WRONG_MS) {
        gm.state = GS_ASK;               /* the same example again */
        game_play(now);
        ui.redraw = 1;
    }
    el = now - gm.t0;
    if (gm.state == GS_ASK && gm.idx <= gm.x.n) {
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
    uint32_t h = gm.state * 3u + gm.level * 17u + 1u + gm.id * 131u;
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
