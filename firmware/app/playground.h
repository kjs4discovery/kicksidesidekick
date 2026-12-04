/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M12: THEORY PLAYGROUND's pure logic: the hit window, each nugget's goal counter, the mood remap and the stop-time rule. Plain C99, no
 * dependence on the platform: player.c (the remap and the gaps), playground.c (the goals) and tools/playground_test.c (host tests) include it. */
#pragma once
#include <stdint.h>

/* M16 Part 2.4: BASS LAB: the keys' octave o (-octmax..octmax) whose 27 keys (MIDI low + 12 o .. low + 26 + 12 o) hold the loop's bass notes lo..hi: the one
 * nearest `want` that holds them all; if none does, the one with the fewest semitones outside */
static inline int32_t pg_bass_fit(int32_t lo, int32_t hi, int32_t low, int32_t want, int32_t octmax)
{
    int32_t o, best = want, bs = 0x7FFFFFFF;
    for (o = -octmax; o <= octmax; o++) {
        int32_t b = low + 12 * o, under = b - lo, over = hi - (b + 26), d = o > want ? o - want : want - o;
        int32_t s = ((under > 0 ? under : 0) + (over > 0 ? over : 0)) * 64 + d;
        if (s < bs)
            bs = s, best = o;
    }
    return best;
}

/* M16 Part 5: THE CIRCLE OF FIFTHS. Position c (0..11) clockwise from C: C G D A E B F# Db Ab Eb Bb F; its tonic is pitch class 7 c, and a pitch class
 * p's position is 7 p. pg_fifth_key(c) the name (the minor: pg_fifth_minor(c)) */
static inline const char *pg_fifth_key(uint32_t c)
{
    static const char N[12][3] = {"C", "G", "D", "A", "E", "B", "F#", "Db", "Ab", "Eb", "Bb", "F"};
    return N[c % 12u];
}
static inline const char *pg_fifth_minor(uint32_t c)
{
    static const char N[12][3] = {"a", "e", "b", "f#", "c#", "g#", "eb", "bb", "f", "c", "g", "d"};
    return N[c % 12u];
}
#define PG_MAJOR_MASK 0xAB5u
static inline uint32_t pg_fifth_mask(uint32_t c)   /* the pitch classes of the major scale at position c */
{
    uint32_t t = c * 7u % 12u;
    return (PG_MAJOR_MASK << t | PG_MAJOR_MASK >> (12u - t)) & 0xFFFu;
}
/* degree d (0..6) of position c's major scale, spelled (its own letter, then # b ## bb) into o[4]; -> its pitch class */
static inline uint32_t pg_fifth_degree(uint32_t c, uint32_t d, char *o)
{
    static const uint8_t NAT[7] = {0, 2, 4, 5, 7, 9, 11};
    const char *k = pg_fifth_key(c);
    uint32_t tl = k[0] >= 'C' ? (uint32_t)(k[0] - 'C') : (uint32_t)(k[0] - 'A') + 5u, l = (tl + d) % 7u, pc = (c * 7u + NAT[d]) % 12u;
    int32_t acc = (int32_t)((pc + 18u - NAT[l]) % 12u) - 6;
    o[0] = "CDEFGAB"[l];
    o[1] = acc > 0 ? '#' : acc < 0 ? 'b' : 0;
    o[2] = acc > 1 ? '#' : acc < -1 ? 'b' : 0;
    o[3] = 0;
    return pc;
}
/* one notch from position c (dir +1 clockwise, -1 back): the one note that changes: was[4] in the old key's spelling, now[4] that note raised (clockwise: a
 * new sharp) or lowered (a new flat); -> the new note's pitch class */
static inline uint32_t pg_fifth_change(uint32_t c, int dir, char *was, char *now)
{
    uint32_t d, pc = 0, to = pg_fifth_mask((c + (dir > 0 ? 1u : 11u)) % 12u), n = 0;
    for (d = 0; d < 7u; d++) {
        pc = pg_fifth_degree(c, d, was);
        if (!(to >> pc & 1u))
            break;
    }
    while (was[n])
        now[n] = was[n], n++;
    if (n > 1u && was[n - 1u] == (dir > 0 ? 'b' : '#'))
        n--;
    else
        now[n++] = dir > 0 ? '#' : 'b';
    now[n] = 0;
    return (pc + (dir > 0 ? 1u : 11u)) % 12u;
}

/* M16 Part 6: THE MAJOR/MINOR GAME: the next answer (0 major, 1 minor) from a random bit: never the same one 4 times in a row (hist: the last answers,
 * a bit each, the newest bit 0; n: how many) */
static inline uint32_t pg_game_pick(uint32_t r, uint32_t hist, uint32_t n)
{
    uint32_t a = r & 1u;
    if (n >= 3u && ((hist & 7u) == 0u || (hist & 7u) == 7u) && a == (hist & 1u))
        a ^= 1u;
    return a;
}

/* M18 Part 3: THE MAJOR/MINOR GAME's examples, eight levels: CHORDS (ROOT), CHORDS (INVERSIONS), BROKEN CHORDS, 7THS (ROOT), 7THS (INVERSIONS),
 * COLOR CHORDS, SCALES, EVERYTHING (each round one of the seven, in any register). type: the seventh (major: 0 maj7, 1 dominant 7) or the colour chord
 * (major: 6, add9, maj9; minor: m6, m(add9), m9) */
enum { GL_CHORDS, GL_INVERSIONS, GL_BROKEN, GL_SEVENTHS, GL_SEVENTHS_INV, GL_COLOUR, GL_SCALES, GL_EVERY, GL_N };
enum { GP_BLOCK, GP_UP, GP_DOWN, GP_21, GP_12, GP_ALBERTI };   /* how it is played */
#define PG_EX_NOTES 16u
struct pg_ex {
    uint8_t level, type, root, minor, inv, pat, n;   /* level: 0..6; root: the pitch class; inv: the inversion (0 root position); pat: GP_*; n notes */
    uint16_t join;                                    /* bit i: note i starts with note i - 1 */
    uint8_t note[PG_EX_NOTES];                        /* in the order played */
};
/* the notes of a level's chord above its root, ascending -> how many */
static inline uint32_t pg_chord_type(uint32_t level, uint32_t minor, uint32_t type, uint8_t *o)
{
    static const uint16_t T[11] = {0x0091, 0x0089,                   /* the triads (bit s: s semitones above the root) */
                                   0x0891, 0x0491, 0x0489,           /* maj7, 7, m7 */
                                   0x0291, 0x0289, 0x4091, 0x4089, 0x4891, 0x4489};   /* 6, m6, add9, m(add9), maj9, m9 */
    uint32_t m = T[level == GL_SEVENTHS || level == GL_SEVENTHS_INV ? (minor ? 4u : 2u + type) : level == GL_COLOUR ? 5u + 2u * type + minor : minor], n = 0;
    for (; m; m &= m - 1u)
        o[n++] = (uint8_t)__builtin_ctz(m);
    return n;
}
static inline void pg_sort(uint8_t *v, uint32_t n)
{
    uint32_t i, j;
    for (i = 1; i < n; i++)
        for (j = i; j && v[j - 1u] > v[j]; j--) {
            uint8_t t = v[j];
            v[j] = v[j - 1u], v[j - 1u] = t;
        }
}
/* the example x->{level (0..6), type, root, minor} built from the random word r (register, inversion, pattern); mix: EVERYTHING */
static inline void pg_ex_notes(struct pg_ex *x, uint32_t r, int mix)
{
    uint8_t iv[PG_EX_NOTES], out[PG_EX_NOTES];
    uint32_t n, i, lim, down = r >> 8 & 1u, lv = x->level;
    int32_t base = 55 + (int32_t)((x->root + 5u) % 12u);           /* the root in the middle register: G3..F#4 */
    if (mix)
        base += (int32_t)(r >> 12 & 3u) % 3 * 12 - 12;             /* ... an octave down, there, or up */
    x->inv = 0;
    x->pat = GP_BLOCK;
    x->join = 0xFFFEu;
    if (lv == GL_SCALES) {
        static const uint8_t S[2][8] = {{0, 2, 4, 5, 7, 9, 11, 12}, {0, 2, 3, 5, 7, 8, 10, 12}};
        for (n = 0; n < 8u; n++)
            out[n] = S[x->minor][n];
        for (i = 7; down && i; i--)                                /* (down: up and back down) */
            out[n++] = S[x->minor][i - 1u];
        x->pat = GP_UP;
        x->join = 0;
    } else {
        n = pg_chord_type(lv, x->minor, x->type, iv);
        for (lim = 0; lim < n && iv[lim] < 12u; lim++)             /* (the 9th is never the bass) */
            ;
        if (lv == GL_INVERSIONS || lv == GL_BROKEN || lv == GL_SEVENTHS_INV || lv == GL_COLOUR)
            x->inv = (uint8_t)((r >> 16) % lim);
        for (i = 0; i < x->inv; i++)
            iv[i] = (uint8_t)(iv[i] + 12u);
        pg_sort(iv, n);
        if (lv == GL_COLOUR) {                                     /* M17's wider voicing: spread over about two octaves, the bass kept */
            iv[1] = (uint8_t)(iv[1] + 12u);
            iv[n - 1u] = (uint8_t)(iv[n - 1u] + 12u);
            pg_sort(iv, n);
            base -= 7;
            base += (int32_t)((x->root + 120u - (uint32_t)base % 12u) % 12u);
            base -= 12 * (base > 55);
        }
        if (lv == GL_BROKEN || ((lv == GL_SEVENTHS_INV || lv == GL_COLOUR) && (r >> 10 & 1u))) {
            uint32_t k = (r >> 24) % 4u;
            x->pat = (uint8_t)(k == 0u ? (down ? GP_DOWN : GP_UP) : k == 1u ? GP_21 : k == 2u ? GP_12 : GP_ALBERTI);
        }
        for (i = 0; i < n; i++)
            out[i] = iv[x->pat == GP_DOWN ? n - 1u - i : i];
        if (x->pat == GP_UP || x->pat == GP_DOWN) {
            x->join = 0;
        } else if (x->pat == GP_21) {                              /* all but the top together, then the top */
            x->join = (uint16_t)((1u << (n - 1u)) - 2u);
        } else if (x->pat == GP_12) {                              /* the bottom, then the rest together */
            x->join = 0xFFFCu;
        } else if (x->pat == GP_ALBERTI) {                         /* low, top, middle, top (a note more in the chord: another middle and top) */
            uint32_t m = 0;
            for (i = 0; i + 1u < n; i++)
                out[m++] = iv[i], out[m++] = iv[n - 1u];
            n = m;
            x->join = 0;
        }
    }
    x->n = (uint8_t)n;
    x->join &= (uint16_t)((1u << n) - 1u);
    for (i = 0; i < n; i++)
        x->note[i] = (uint8_t)(base + out[i]);
}
/* a new example of `level` (0..7) with the answer `minor`: never the same root as `prev` (the id last returned; 0xFFFFFFFF: none), so never the same
 * example twice in a row -> its id (the root in its low 4 bits) */
static inline uint32_t pg_ex_new(struct pg_ex *x, uint32_t level, uint32_t minor, uint32_t prev, uint32_t (*rnd)(void))
{
    uint32_t r, tries = 0;
    do {
        r = rnd();
        x->minor = (uint8_t)(minor & 1u);
        x->level = (uint8_t)(level >= GL_EVERY ? (r >> 4) % GL_EVERY : level);
        x->root = (uint8_t)((r >> 12) % 12u);
        x->type = (uint8_t)(x->level == GL_SEVENTHS || x->level == GL_SEVENTHS_INV ? (minor ? 0u : r >> 22 & 1u) : x->level == GL_COLOUR ? (r >> 22) % 3u : 0u);
        if (x->root == (prev & 15u) && ++tries > 8u)               /* (a source stuck on one value: the next key) */
            x->root = (uint8_t)((x->root + 1u) % 12u);
    } while (x->root == (prev & 15u));
    pg_ex_notes(x, rnd(), level >= GL_EVERY);
    return x->root | (uint32_t)x->minor << 4 | (uint32_t)x->type << 5 | (uint32_t)x->level << 8 | (uint32_t)x->inv << 11 | (uint32_t)x->pat << 13;
}
static inline const char *pg_root_name(uint32_t pc)
{
    static const char N[12][3] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return N[pc % 12u];
}
static inline char *pg_put(char *d, const char *s)
{
    while (*s)
        *d++ = *s++;
    *d = 0;
    return d;
}
/* what was played, named: name[24] "C major", "G7", "E minor add9", "F# minor scale"; how[28]: "" for block root position and for a scale, else
 * "1st inversion", "broken", "2nd inversion, broken" */
static inline void pg_ex_name(const struct pg_ex *x, char *name, char *how)
{
    static const char *const MAJ[4] = {" major", " 6", " add9", " major 9"};
    static const char *const MIN[4] = {" minor", " minor 6", " minor add9", " minor 9"};
    static const char *const INV[3] = {"1st", "2nd", "3rd"};
    char *d = pg_put(name, pg_root_name(x->root));
    if (x->level == GL_SCALES)
        pg_put(d, x->minor ? " minor scale" : " major scale");
    else if (x->level == GL_SEVENTHS || x->level == GL_SEVENTHS_INV)
        pg_put(d, x->minor ? " minor 7" : x->type ? "7" : " major 7");
    else
        pg_put(d, (x->minor ? MIN : MAJ)[x->level == GL_COLOUR ? 1u + x->type : 0u]);
    how[0] = 0;
    if (x->level == GL_SCALES)
        return;
    d = how;
    if (x->inv)
        d = pg_put(pg_put(d, INV[(x->inv - 1u) % 3u]), " inversion");
    if (x->pat != GP_BLOCK)
        pg_put(d, x->inv ? ", broken" : "broken");
}

/* M17 Part 4: THE CIRCLE OF FIFTHS' 24 keys in wheel order: k = 2 * position + minor (C, Am, G, Em, D, Bm, ... F, Dm) */
#define PG_KEYS24 24u
static inline uint32_t pg_cf_tonic(uint32_t k) { return (k / 2u % 12u * 7u + (k & 1u) * 9u) % 12u; }
static inline void pg_cf_name(uint32_t k, char *o)   /* "C", "F#", "Am", "Ebm" (o[5]) */
{
    const char *n = k & 1u ? pg_fifth_minor(k / 2u) : pg_fifth_key(k / 2u);
    uint32_t i = 0;
    for (; n[i]; i++)
        o[i] = n[i];
    if (k & 1u) {
        o[0] = (char)(o[0] - 'a' + 'A');
        o[i++] = 'm';
    }
    o[i] = 0;
}
/* the key signature: its sharps (> 0) or flats (< 0) */
static inline int32_t pg_cf_sig(uint32_t k)
{
    uint32_t c = k / 2u % 12u;
    return c <= 6u ? (int32_t)c : (int32_t)c - 12;
}
static inline void pg_cf_acc(int32_t sig, uint32_t i, char *o)   /* the i-th sharp or flat of a signature, in order, into o[3] */
{
    o[0] = sig > 0 ? "FCGDAEB"[i % 7u] : "BEADGCF"[i % 7u];
    o[1] = sig > 0 ? '#' : 'b';
    o[2] = 0;
}
/* ALGO from key `from` to key `to`: the pitch class of the note that is new in the scale (the one that blinks), 12: the same notes */
static inline uint32_t pg_cf_blink(uint32_t from, uint32_t to)
{
    uint32_t come = pg_fifth_mask(to / 2u) & ~pg_fifth_mask(from / 2u), p;
    for (p = 0; p < 12u; p++)
        if (come >> p & 1u)
            return p;
    return 12u;
}
/* KEY CHANGES: where a jump of `jump` notches from key `k` lands (1.0.1: the jumps bounce between the rings). land (K3): 0 MAJOR, 1 RELATIVE, 2 PARALLEL.
 * From a major key at position p: the major key at p + jump; the minor key on the inner ring there; the minor key on that major's home note. From a minor
 * key: MAJOR and RELATIVE go back to the outer ring at its position + jump; PARALLEL to the major on its own home note (3 notches on), then jump */
static inline uint32_t pg_cf_land(uint32_t k, int32_t jump, uint32_t land)
{
    uint32_t c = (uint32_t)((int32_t)(k / 2u) + jump + 24) % 12u;
    if (k & 1u)
        return (c + (land == 2u ? 3u : 0u)) % 12u * 2u;
    return land == 2u ? (c + 9u) % 12u * 2u + 1u : c * 2u + (land == 1u);
}
/* the degree d (0..6) of key k as a triad (a minor key: the natural minor): its root's pitch class, *third 3 or 4, *fifth 6 or 7 semitones */
static inline uint32_t pg_cf_chord(uint32_t k, uint32_t d, uint32_t *third, uint32_t *fifth)
{
    static const uint8_t S[2][7] = {{0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 10}};
    const uint8_t *s = S[k & 1u];
    uint32_t r = s[d % 7u], t = (s[(d + 2u) % 7u] + 12u - r) % 12u, f = (s[(d + 4u) % 7u] + 12u - r) % 12u;
    *third = t;
    *fifth = f;
    return (pg_cf_tonic(k) + r) % 12u;
}

/* 1.0.2: the chord on degree d (0..6) of key k, spelled from that key (each degree its own letter: F# major's V is C#, its vii E#dim): "C", "F#m",
 * "Bdim" (o[8]). A minor key's degree d is its relative major's degree d + 5 (the same seven notes) */
static inline void pg_cf_chord_name(uint32_t k, uint32_t d, uint32_t third, uint32_t fifth, char *o)
{
    uint32_t i = 0;
    const char *s = third == 3u ? fifth == 6u ? "dim" : "m" : "";
    pg_fifth_degree(k / 2u, (d + (k & 1u ? 5u : 0u)) % 7u, o);
    while (o[i])
        i++;
    while (*s)
        o[i++] = *s++;
    o[i] = 0;
}
static inline void pg_cf_numeral(uint32_t d, uint32_t third, char *o)
{
    static const char R[7][4] = {"I", "II", "III", "IV", "V", "VI", "VII"};
    uint32_t i = 0;
    for (; R[d % 7u][i]; i++)
        o[i] = (char)(third == 3u ? R[d % 7u][i] | 32 : R[d % 7u][i]);
    o[i] = 0;
}
/* RELATIVE MINOR: chord i (0..15) of the run: 0..7 every chord of the major key of k's pair, 8..15 of its relative minor, each ending at home */
static inline uint32_t pg_cf_rel(uint32_t k, uint32_t i, uint32_t *third, uint32_t *fifth, uint32_t *deg)
{
    *deg = (i & 7u) % 7u;
    return pg_cf_chord((k & ~1u) | (i >> 3 & 1u), *deg, third, fifth);
}
#define PG_CF_ROW 13                     /* RELATIVE MINOR's columns: a row's height; where the name and the numeral start in the 62 px margin */
#define PG_CF_NAME_X 3
#define PG_CF_NUM_X 38
#define PG_CF_SIDE_W 62                  /* the wheel's margins */
/* KEY CHANGES' right margin: what the jump from key `from` to key `to` feels like, as lines that fit it (ln[8]; sh[12] holds the count's line); *gap: bit i:
 * line i starts a new group -> the lines. Line 0 is the distance's word when jump is not 0 */
static inline uint32_t pg_cf_feel(uint32_t from, uint32_t to, int32_t jump, char *sh, const char **ln, uint32_t *gap)
{
    static const char *const FAR[7] = {"", "Smooth", "Close", "A lift", "Bright", "Bold", "Far away"};
    uint32_t a = (uint32_t)(jump < 0 ? -jump : jump), m = pg_fifth_mask(from / 2u) & pg_fifth_mask(to / 2u), n = 0, c = 0;
    char *d = sh;
    const char *s = "Shares ";
    *gap = 0;
    if (a)
        ln[n++] = FAR[a % 7u];
    for (; m; m &= m - 1u)               /* the notes the two keys' scales share */
        c++;
    while (*s)
        *d++ = *s++;
    *d++ = (char)('0' + c);
    for (s = " of"; *s;)
        *d++ = *s++;
    *d = 0;
    *gap |= 1u << n;
    ln[n++] = sh;
    ln[n++] = "7 notes";
    if ((from ^ to) & 1u) {              /* the ring changes */
        *gap |= 1u << n;
        if (a) {
            ln[n++] = to & 1u ? "to the" : "back to";
            ln[n++] = to & 1u ? "minor" : "major";
        } else if (c == 7u) {            /* the relative */
            ln[n++] = "Same 7";
            ln[n++] = "notes, a";
            ln[n++] = "new home";
        } else {                         /* the parallel */
            ln[n++] = "Same home";
            ln[n++] = "note, 3";
            ln[n++] = to & 1u ? "notes lower" : "notes higher";
        }
    }
    if (a) {
        *gap |= 1u << n;
        ln[n++] = jump > 0 ? "+: brighter," : "-: softer,";
        ln[n++] = jump > 0 ? "more sharps" : "more flats";
    }
    return n;
}

/* M18 Part 4: the 27 keys, MIDI 53 (F3) .. 79 (G5) */
#define PG_KEY_LO 53u
#define PG_KEY_HI 79u
static inline void pg_voice_root(uint32_t pc, uint32_t third, uint32_t fifth, uint8_t *o)   /* root position, the root in G3..F#4 */
{
    uint32_t r = 55u + (pc + 5u) % 12u;
    o[0] = (uint8_t)r, o[1] = (uint8_t)(r + third), o[2] = (uint8_t)(r + fifth);
}
/* voice leading: the position (any inversion, any octave inside the keys) of the triad whose notes move least from prev (ascending): the smallest total
 * distance. o may be prev */
static inline void pg_voice_lead(const uint8_t *prev, uint32_t pc, uint32_t third, uint32_t fifth, uint8_t *o)
{
    uint32_t t[3], i, n0, best = 0xFFFFu;
    uint8_t b[3] = {0, 0, 0};
    t[0] = pc % 12u, t[1] = (pc + third) % 12u, t[2] = (pc + fifth) % 12u;
    for (i = 0; i < 3u; i++)
        for (n0 = PG_KEY_LO; n0 <= PG_KEY_HI; n0++) {
            uint32_t n1, n2, c = 0, j;
            uint8_t v[3];
            if (n0 % 12u != t[i])
                continue;
            n1 = n0 + (t[(i + 1u) % 3u] + 12u - t[i]) % 12u;
            n2 = n1 + (t[(i + 2u) % 3u] + 12u - t[(i + 1u) % 3u]) % 12u;
            if (n2 > PG_KEY_HI)
                continue;
            v[0] = (uint8_t)n0, v[1] = (uint8_t)n1, v[2] = (uint8_t)n2;
            for (j = 0; j < 3u; j++)
                c += v[j] > prev[j] ? (uint32_t)(v[j] - prev[j]) : (uint32_t)(prev[j] - v[j]);
            if (c < best)
                best = c, b[0] = v[0], b[1] = v[1], b[2] = v[2];
        }
    o[0] = b[0], o[1] = b[1], o[2] = b[2];
}
/* K2 turned by d from `jump` (-6..+6 notches): with land 0 (MAJOR) there is no 0 */
static inline int32_t pg_cf_jump(int32_t jump, int32_t d, uint32_t land)
{
    int32_t dir = d > 0 ? 1 : -1;
    for (; d; d -= dir) {
        int32_t n = jump + dir;
        if (!n && !land)
            n += dir;
        if (n < -6 || n > 6)
            break;
        jump = n;
    }
    return jump;
}
/* SHARPS & FLATS: K2 (minor 0) and K3 (minor 1): d notches round that ring from key k's position */
static inline uint32_t pg_cf_ring(uint32_t k, int32_t d, uint32_t minor)
{
    return (uint32_t)(((int32_t)(k / 2u % 12u) + d % 12 + 12) % 12) * 2u + minor;
}
/* the staff position of the i-th sharp (sig > 0) or flat of a signature: 0 the bottom line (E4), a step a line or a space */
static inline uint32_t pg_cf_staff(int32_t sig, uint32_t i)
{
    static const uint8_t P[2][7] = {{8, 5, 9, 6, 3, 7, 4},   /* F5 C5 G5 D5 A4 E5 B4 */
                                    {4, 7, 3, 6, 2, 5, 1}};  /* B4 E5 A4 D5 G4 C5 F4 */
    return P[sig < 0][i % 7u];
}
/* one octave of key k's scale on the keys, home note to home note, from the lowest home note: its MIDI note, and the 8 keys (bit k: key k) */
static inline uint32_t pg_cf_home(uint32_t k) { return PG_KEY_LO + (pg_cf_tonic(k) + 7u) % 12u; }
static inline uint32_t pg_cf_octave(uint32_t k)
{
    uint32_t h = pg_cf_home(k), m = pg_fifth_mask(k / 2u), i, o = 0;
    for (i = 0; i <= 12u; i++)
        if (m >> ((h + i) % 12u) & 1u)
            o |= 1u << (h + i - PG_KEY_LO);
    return o;
}

/* M18 Part 5: BASS LAB's hit lights (YOUR TURN): timing only. A press is on time within +-100 ms of a due bass note's attack, and never more than 45 % of
 * the way to the neighbouring due note, so two windows never meet. Ticks; -PG_NONE: no such note. a0: the last due note at or before the heard tick h, a1
 * the next (both counted on through the loop's laps, so each is one note) */
#define PG_NONE 0x7FFFFFFF
#define PG_WIN_MS 100u
struct pg_hits {
    int32_t hit, closed;                  /* the note a press has counted for; the last note whose window has closed (-PG_NONE: none) */
};
static inline int32_t pg_hit_win(int32_t a0, int32_t a1, int32_t w)
{
    int32_t cap = a0 == -PG_NONE || a1 == -PG_NONE ? w : (a1 - a0) * 45 / 100;
    return cap < w ? cap : w;
}
/* every frame, and before a press is judged -> the note missed (its window has closed with no press), or -PG_NONE */
static inline int32_t pg_hit_frame(struct pg_hits *s, int32_t h, int32_t a0, int32_t a1, int32_t w)
{
    int missed;
    if (a0 == -PG_NONE || a0 == s->closed || h <= a0 + pg_hit_win(a0, a1, w))
        return -PG_NONE;
    s->closed = a0;
    missed = s->hit != a0;
    if (!missed)
        s->hit = -PG_NONE;
    return missed ? a0 : -PG_NONE;
}
/* a press at heard tick h -> 1 on time (*at: the note: green), 0 a second press in a window that has counted (ignored), -1 outside every window (red) */
static inline int pg_hit_press(struct pg_hits *s, int32_t h, int32_t a0, int32_t a1, int32_t w, int32_t *at)
{
    int32_t win = pg_hit_win(a0, a1, w), n;
    if (a0 != -PG_NONE && a0 != s->closed && h - a0 <= win)
        n = a0;
    else if (a1 != -PG_NONE && a1 - h <= win)
        n = a1;
    else
        return -1;
    *at = n;
    if (s->hit == n)
        return 0;
    s->hit = n;
    return 1;
}

#define PG_HIT_MS 150                    /* BE THE BASS PLAYER: the root within this many ms of beat 1 counts */
#define PG_BASS_HITS 4u                  /* good hits to bring in the next layer (chords, then melody) */
#define PG_MOOD_BARS 4u                  /* MAKE IT SAD: bars to listen in MINOR before switching back */
#define PG_GAPS_GOAL 4u                  /* FILL THE GAP: gaps to fill */

/* the signed offset in ms of `tick` (>= 0) from the nearest bar line (negative: before it); bar_ticks <= 4000 keeps this in 32 bits */
static inline int32_t pg_bar_off_ms(int32_t tick, uint32_t bar_ticks, uint32_t ppq, uint32_t bpm)
{
    int32_t bt = (int32_t)bar_ticks, r = tick % bt;
    if (r > bt / 2)
        r -= bt;
    return r * 1000 / (int32_t)(ppq * bpm / 60u);   /* ticks per second = ppq * bpm / 60 */
}

/* the bar line nearest to `tick` (the bar a press near it is aimed at) */
static inline int32_t pg_bar_near(int32_t tick, uint32_t bar_ticks)
{
    return (tick + (int32_t)bar_ticks / 2) / (int32_t)bar_ticks * (int32_t)bar_ticks;
}

/* BASS: a press counts when it is the chord's root (any octave) within PG_HIT_MS of beat 1; tick < 0: the count-in, never */
static inline int pg_bass_hit(int32_t tick, uint32_t bar_ticks, uint32_t ppq, uint32_t bpm, uint32_t note, uint32_t root_pc)
{
    int32_t off;
    if (tick < 0)
        return 0;
    off = pg_bar_off_ms(tick, bar_ticks, ppq, bpm);
    return off >= -PG_HIT_MS && off <= PG_HIT_MS && note % 12u == root_pc;
}

/* BASS: the layers muted (bit l, song.h order: 0 drums, 1 bass, 2 harmony, 3 melody) after `hits` good hits: you are the bass; the chords join after
 * 4, the melody after 8 */
static inline uint32_t pg_bass_mute(uint32_t hits)
{
    return 1u << 1 | (hits < PG_BASS_HITS ? 1u << 2 : 0u) | (hits < 2u * PG_BASS_HITS ? 1u << 3 : 0u);
}

/* SAD: the note as sent in the other mood (M14: the song's mode flipped): mood 1, a major song in MINOR: the key's 3rd and 6th (4 and 9 semitones above the
 * root) one semitone lower; mood 2, a minor song in MAJOR: its b3, b6 and b7 (3, 8 and 10) one semitone higher; 0: as written */
static inline uint32_t pg_mood_note(uint32_t n, uint32_t key_root, uint32_t mood)
{
    uint32_t d = (n + 12u - key_root % 12u) % 12u;
    if (mood == 1u && (d == 4u || d == 9u))
        return n - 1u;
    if (mood == 2u && (d == 3u || d == 8u || d == 10u))
        return n + 1u;
    return n;
}

/* SAD: the goal: MINOR, at least PG_MOOD_BARS bars of it, back to MAJOR */
enum { MG_MAJOR, MG_MINOR, MG_DONE };
struct pg_mg {
    uint8_t st, bars;
};
static inline void pg_mg_bar(struct pg_mg *g, int minor_sounding)   /* a bar line passed */
{
    if (g->st == MG_MINOR && minor_sounding && g->bars < 255u)
        g->bars++;
}
static inline int pg_mg_mood(struct pg_mg *g, int minor_sounding)   /* the sounding mood changed: 1 when the goal is reached now */
{
    if (g->st == MG_DONE)
        return 0;
    if (minor_sounding) {
        g->st = MG_MINOR;
        g->bars = 0;
        return 0;
    }
    if (g->st == MG_MINOR && g->bars >= PG_MOOD_BARS) {
        g->st = MG_DONE;
        return 1;
    }
    g->st = MG_MAJOR;
    return 0;
}

/* GAP: stop-time: in every even bar (2, 4, .. of the loop, counted from `origin`) the band is silent on the bar's second half */
static inline int pg_in_gap(int32_t rel, uint32_t bar_ticks)
{
    if (rel < 0)
        return 0;
    return ((uint32_t)rel / bar_ticks & 1u) && (uint32_t)rel % bar_ticks >= bar_ticks / 2u;
}

/* the first gap start in [from, to) (ticks, absolute), or -1 */
static inline int32_t pg_gap_start_in(int32_t origin, int32_t from, int32_t to, uint32_t bar_ticks)
{
    int32_t rel = from - origin, b = rel > 0 ? rel / (int32_t)bar_ticks : 0, i;
    for (i = b; i <= b + 1; i++)
        if (i & 1) {
            int32_t gs = origin + i * (int32_t)bar_ticks + (int32_t)bar_ticks / 2;
            if (gs >= from && gs < to)
                return gs;
        }
    return -1;
}

/* GAP: the goal: a gap with one or more notes in it is filled */
struct pg_gg {
    uint8_t in, got, gaps, filled;
};
static inline void pg_gg_step(struct pg_gg *g, int in_gap)   /* every frame: a gap begins (the count and the flag start over) */
{
    if (in_gap && !g->in) {
        g->gaps++;
        g->got = 0;
    }
    g->in = (uint8_t)(in_gap != 0);
}
static inline int pg_gg_press(struct pg_gg *g)               /* a key pressed: 1 when it is the first in this gap */
{
    if (!g->in || g->got)
        return 0;
    g->got = 1;
    g->filled++;
    return 1;
}
