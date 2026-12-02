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
