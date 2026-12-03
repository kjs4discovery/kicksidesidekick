/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M18 Part 1: the built-in backtracks generated from their rows (btgen.h). A port of what tools/backtracks.py (the form, the
 * chord names) and the compiler (tools/fm1song: source.py's chart, chords.py's voicings, binformat.py's 2.2 writer) do for
 * `kind: backtrack`, and nothing else. The expected files are the compiled ones: fix this file, never them. */
#include "btgen.h"
#include "song.h"
#include "bt_gen.h"                      /* tools/bt_pack.py: BTG_ROWS, btg_tab */

#define BTG_BARS 72u                      /* (the longest form: 65 bars) */
#define BTG_CHORDS 24u

/* a numeral, one byte (bt_pack.py): bits 0-2 the degree 1..7, 3 minor (lower case), 4 flat, 5-7 the extension */
enum { BTG_X_NONE, BTG_X_MAJ7, BTG_X_7, BTG_X_7B5, BTG_X_6 };
#define BTG_N(deg, minor) ((deg) | (minor) << 3)
#define BTG_FLAT 16u

struct btg_row {
    const uint8_t *crc, *verse, *chorus;
    const char *name;
    uint32_t mode, nv, nc;               /* mode: 0 major, 1 minor, 2 blues, 3 minor blues */
};

static void btg_row(uint32_t k, struct btg_row *r)
{
    const uint8_t *p = btg_tab;
    for (;;) {
        r->crc = p;
        r->mode = p[4];
        r->nv = p[5] & 15u;
        r->nc = p[5] >> 4;
        r->name = (const char *)p + 6;
        for (p += 6; *p; p++)
            ;
        r->verse = p + 1;
        r->chorus = r->verse + r->nv;
        p = r->chorus + r->nc;
        if (!k--)
            return;
    }
}

static uint32_t btg_minor(uint32_t mode) { return mode & 1u; }

static char *btg_str(char *d, const char *s)
{
    while (*s)
        *d++ = *s++;
    *d = 0;
    return d;
}

uint32_t btg_crc(uint32_t k)
{
    struct btg_row r;
    btg_row(k < BTG_ROWS ? k : 0, &r);
    return (uint32_t)r.crc[0] | (uint32_t)r.crc[1] << 8 | (uint32_t)r.crc[2] << 16 | (uint32_t)r.crc[3] << 24;
}

/* "bt%02d-" and the name in lower case, every run of other characters one '-', none at the ends */
void btg_slug(uint32_t k, char slug[BTG_SLUG])
{
    struct btg_row r;
    uint32_t n = 5, gap = 0;
    const char *p;
    btg_row(k < BTG_ROWS ? k : 0, &r);
    slug[0] = 'b';
    slug[1] = 't';
    slug[2] = (char)('0' + (k + 1u) / 10u);
    slug[3] = (char)('0' + (k + 1u) % 10u);
    slug[4] = '-';
    for (p = r.name; *p && n < BTG_SLUG - 2u; p++) {
        char c = *p >= 'A' && *p <= 'Z' ? (char)(*p + 32) : *p;
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            if (gap && n > 5u)
                slug[n++] = '-';
            slug[n++] = c;
            gap = 0;
        } else
            gap = 1;
    }
    slug[n] = 0;
}

static const char BTG_ROMAN[] = "I\0\0\0II\0\0III\0IV\0\0V\0\0\0VI\0\0VII";   /* 4 bytes each */
static const char BTG_EXT[] = "\0\0\0\0\0maj7\0" "7\0\0\0\0" "7b5\0\0" "6\0\0\0";            /* 5 bytes each */

/* the numerals' line: the verse, " | " and the chorus if there is one, cut to whole words that fit (backtracks.py song_data) */
static void btg_numerals(const struct btg_row *r, char out[BTG_NUMERALS])
{
    char all[128], *d = all;
    uint32_t i, n;
    for (i = 0; i < r->nv + r->nc; i++) {
        uint32_t c = r->verse[i];        /* (the chorus follows the verse in the table) */
        const char *s = BTG_ROMAN + ((c & 7u) - 1u) * 4u;
        if (i == r->nv)
            d = btg_str(d, " | ");
        else if (i)
            *d++ = ' ';
        if (c & BTG_FLAT)
            *d++ = 'b';
        while (*s)
            *d++ = (char)(c & 8u ? *s++ + 32 : *s++);
        d = btg_str(d, BTG_EXT + (c >> 5) * 5u);
    }
    *d = 0;
    for (n = (uint32_t)(d - all); n >= BTG_NUMERALS;) {
        while (n && all[n - 1u] != ' ')
            n--;
        if (n)
            n--;
    }
    for (i = 0; i < n; i++)
        out[i] = all[i];
    out[n] = 0;
}

void btg_meta(uint32_t k, struct lib_item *it, char numerals[BTG_NUMERALS])
{
    struct btg_row r;
    btg_row(k < BTG_ROWS ? k : 0, &r);
    btg_numerals(&r, numerals);
    it->title = r.name;
    it->key = btg_minor(r.mode) ? "Am" : "C";
    it->category = "Backtracks";
    it->bpm = 100u;
    it->beats_per_bar = 4u;
    it->numerals = numerals;
    it->kind = SONG_KIND_BACKTRACK;
    it->number = (uint8_t)(k + 1u);
    it->scale = r.mode >= 2u ? SONG_SCALE_BLUES : r.mode ? SONG_SCALE_MINOR : SONG_SCALE_MAJOR;
    it->key_mode = (uint8_t)btg_minor(r.mode);
}

/* ------------------------------------------------------------------------------------------------ the chords (chords.py) */
struct btg_chord {
    uint8_t id, root, mask_n;            /* id: root | minor << 4 | extension << 5 */
    uint16_t mask;                       /* the pitch classes */
};

static const uint16_t BTG_QUAL[2][5] = {  /* the intervals as a mask, [minor][extension] */
    {0x091, 0x891, 0x491, 0, 0},         /* "", maj7, 7 */
    {0x089, 0x889, 0x489, 0x449, 0x289}, /* m, mmaj7, m7, m7b5, m6 */
};

static const char BTG_NAMES[] = "C\0\0Db\0D\0\0Eb\0E\0\0F\0\0Gb\0G\0\0Ab\0A\0\0Bb\0B";   /* 3 bytes each */

static uint32_t btg_bits(uint32_t m)
{
    uint32_t n = 0;
    for (; m; m &= m - 1u)
        n++;
    return n;
}

/* the closed inversion on `low`: low and then the chord's other pitch classes upward -> its notes */
static uint32_t btg_closed(uint32_t mask, uint32_t low, uint8_t *v)
{
    uint32_t n = 0, i;
    for (i = 0; i < 12u; i++)
        if (mask >> ((low + i) % 12u) & 1u)
            v[n++] = (uint8_t)(low + i);
    return n;
}

static uint32_t btg_near(uint32_t x, const uint8_t *b, uint32_t n)
{
    uint32_t i, best = 999u;
    for (i = 0; i < n; i++) {
        uint32_t d = x > b[i] ? x - b[i] : b[i] - x;
        if (d < best)
            best = d;
    }
    return best;
}

/* level 1 (root position, root D3..C#4) into v1, level 2 (the inversion moving least from prev; with np = 0, the one centred
 * nearest level 1) into v2: 5 bytes each, 0-padded -> level 2's notes */
static uint32_t btg_voice(const struct btg_chord *c, const uint8_t *prev, uint32_t np, uint8_t *v1, uint8_t *v2)
{
    uint32_t base = 48u + c->root >= 50u ? 48u + c->root : 60u + c->root, i, n = 0, low, best = 0xFFFFFFFFu, bl = 0;
    int32_t s1 = 0;
    for (i = 0; i < 5u; i++)
        v1[i] = v2[i] = 0;
    for (i = 0; i < 12u; i++)
        if (c->mask >> ((c->root + i) % 12u) & 1u) {
            v1[n++] = (uint8_t)(base + i);
            s1 += (int32_t)(base + i);
        }
    for (low = 52u; low < 64u; low++) {
        uint8_t v[5];
        uint32_t cost = 0;
        if (!(c->mask >> (low % 12u) & 1u))
            continue;
        btg_closed(c->mask, low, v);
        if (!np) {
            int32_t s = -s1;
            for (i = 0; i < n; i++)
                s += v[i];
            cost = (uint32_t)(s < 0 ? -s : s);
        } else {
            for (i = 0; i < n; i++)
                cost += btg_near(v[i], prev, np);
            for (i = 0; i < np; i++)
                cost += btg_near(prev[i], v, n);
        }
        if (cost < best)
            best = cost, bl = low;
    }
    return btg_closed(c->mask, bl, v2);
}

/* ------------------------------------------------------------------------------------------------ the form (backtracks.py) */
static const char BTG_SECT_NAMES[][9] = {"Intro", "Verse 1", "Chorus 1", "Verse 2", "Chorus 2", "Bridge", "Chorus 3",
                                        "Ending", "Round 1", "Round 2", "Round 3"};
static const uint8_t BTG_ROLE[] = {0, 1, 2, 1, 2, 3, 2, 4, 1, 2, 2};
/* a section: name | from << 4 | times << 6; from: 0 the verse's last 4 bars, 1 the verse, 2 the chorus, 3 the bridge, 4 the end */
#define BTG_S(name, from) (uint8_t)((name) | (from) << 4)
#define BTG_X2 128u
static const uint8_t BTG_SONG[8] = {BTG_S(0, 0), BTG_S(1, 1) | BTG_X2, BTG_S(2, 2) | BTG_X2, BTG_S(3, 1), BTG_S(4, 2), BTG_S(5, 3),
                                   BTG_S(6, 2), BTG_S(7, 4)};
static const uint8_t BTG_BLUES[5] = {BTG_S(0, 0), BTG_S(8, 1), BTG_S(9, 1), BTG_S(10, 1), BTG_S(7, 4)};
static const uint8_t BTG_BRIDGE[4][4] = {
    {BTG_N(4, 0), BTG_N(5, 0), BTG_N(6, 1), BTG_N(5, 0)},                                     /* major: IV V vi V */
    {BTG_N(6, 1), BTG_N(4, 0), BTG_N(5, 0), BTG_N(5, 0)},                                     /* ... the verse or chorus on IV: vi IV V V */
    {BTG_N(6, 0) | BTG_FLAT, BTG_N(7, 0) | BTG_FLAT, BTG_N(1, 1), BTG_N(5, 0)},                 /* minor: bVI bVII i V */
    {BTG_N(4, 1), BTG_N(5, 1), BTG_N(6, 0) | BTG_FLAT, BTG_N(5, 0)},                           /* ... starting on bVI: iv v bVI V */
};

/* ------------------------------------------------------------------------------------------------ the writer (binformat.py) */
static uint8_t *btg_u16(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    return p + 2;
}

static uint8_t *btg_u32(uint8_t *p, uint32_t v) { return btg_u16(btg_u16(p, v), v >> 16); }

static uint8_t *btg_text(uint8_t *p, const char *s, uint32_t size)    /* NUL-padded (p's bytes are zero already) */
{
    uint32_t i;
    for (i = 0; s[i]; i++)
        p[i] = (uint8_t)s[i];
    return p + size;
}

#define BTG_CHUNKS 9u

static uint8_t *btg_chunk(uint8_t *out, uint32_t i, const char *id, uint8_t *at, uint8_t *end)
{
    uint8_t *d = out + 32u + 12u * i;
    btg_text(d, id, 4);
    btg_u32(btg_u32(d + 4, (uint32_t)(at - out)), (uint32_t)(end - at));
    return out + (((uint32_t)(end - out) + 3u) & ~3u);
}

uint32_t btg_make(uint32_t k, uint8_t *out, uint32_t room)
{
    struct btg_row r;
    struct btg_chord ch[BTG_CHORDS];
    uint8_t bar_chord[BTG_BARS], bar_sect[BTG_BARS], first[8], count[8], vl[16], prev[5];
    const uint8_t *sect;
    const uint8_t *chorus, *bridge;
    uint32_t nsect, s, b, nbars = 0, nch = 0, nev = 0, np = 0, nv, nc, blues, tonic, i;
    uint8_t *p, *at;
    char slug[BTG_SLUG], numerals[BTG_NUMERALS];
    uint8_t end;
    if (k >= BTG_ROWS)
        return 0;
    btg_row(k, &r);
    blues = r.mode >= 2u;
    tonic = btg_minor(r.mode) ? 9u : 0u;
    sect = blues ? BTG_BLUES : BTG_SONG;
    nsect = blues ? sizeof BTG_BLUES : sizeof BTG_SONG;
    for (nv = r.nv; nv < 4u; nv *= 2u)   /* a progression shorter than 4 bars repeated to 4 first */
        ;
    chorus = r.nc ? r.chorus : r.verse;
    for (nc = r.nc ? r.nc : r.nv; nc < 4u; nc *= 2u)
        ;
    for (i = 0; i < nv; i++)
        vl[i] = r.verse[i % r.nv];
    bridge = BTG_BRIDGE[btg_minor(r.mode) ? 2u + (vl[0] == (BTG_N(6, 0) | BTG_FLAT))
                                         : (vl[0] == BTG_N(4, 0) || chorus[0] == BTG_N(4, 0))];
    end = btg_minor(r.mode) ? BTG_N(1, 1) : BTG_N(1, 0);
    for (s = 0; s < nsect; s++) {
        uint32_t from = sect[s] >> 4 & 7u, len = from == 0u || from == 3u ? 4u : from == 1u ? nv : from == 2u ? nc : 1u;
        uint32_t times = sect[s] & BTG_X2 ? 2u : 1u;
        first[s] = (uint8_t)nbars;
        count[s] = (uint8_t)(len * times);
        for (b = 0; b < len * times && nbars < BTG_BARS; b++, nbars++) {
            uint32_t j = b % len;
            uint32_t num = from == 0u ? vl[nv - 4u + j] : from == 1u ? vl[j] : from == 2u ? chorus[j % (r.nc ? r.nc : r.nv)]
                           : from == 3u ? bridge[j] : end;
            static const uint8_t DEG[7] = {0, 2, 4, 5, 7, 9, 11};
            uint32_t root = (tonic + DEG[(num & 7u) - 1u] + 12u - (num >> 4 & 1u)) % 12u, minor = num >> 3 & 1u, ext = num >> 5;
            uint32_t id = root | minor << 4 | ext << 5, c;
            for (c = 0; c < nch && ch[c].id != id; c++)
                ;
            if (c == nch) {
                uint32_t q = BTG_QUAL[minor][ext];
                if (nch >= BTG_CHORDS)
                    return 0;
                ch[c].id = (uint8_t)id;
                ch[c].root = (uint8_t)root;
                ch[c].mask = (uint16_t)((q << root | q >> (12u - root)) & 0xFFFu);
                ch[c].mask_n = (uint8_t)btg_bits(q);
                nch++;
            }
            bar_chord[nbars] = (uint8_t)c;
            bar_sect[nbars] = (uint8_t)s;
            nev += !nbars || bar_chord[nbars - 1u] != c;
        }
    }
    {   /* the file's size, from the counts: the room checked once, before a byte is written */
        uint32_t need = 32u + 12u * BTG_CHUNKS + 76u + (4u + 24u * nsect) + (4u + 12u * nch) + (4u + 16u * nev) + (4u + 4u * nbars) +
                        36u + 16u + 4u + ((48u + 2u * nsect + 3u) & ~3u);
        if (need > room)
            return 0;
        for (i = 0; i < need; i++)
            out[i] = 0;
    }
    p = out + 32u + 12u * BTG_CHUNKS;

    at = p;                                                   /* META */
    p[0] = (uint8_t)tonic;
    p[1] = (uint8_t)btg_minor(r.mode);
    btg_slug(k, slug);
    btg_text(p + 4, slug, 24);
    btg_text(p + 28, r.name, 32);
    btg_text(p + 60, btg_minor(r.mode) ? "Am" : "C", 16);
    p = btg_chunk(out, 0, "META", at, p + 76);

    at = p;                                                   /* SECT */
    p = btg_u32(p, nsect);
    for (s = 0; s < nsect; s++) {
        btg_u16(btg_u16(p, first[s]), count[s]);
        btg_text(p + 8, BTG_SECT_NAMES[sect[s] & 15u], 16);
        p += 24;
    }
    p = btg_chunk(out, 1, "SECT", at, p);

    at = p;                                                   /* CHRD */
    p = btg_u32(p, nch);
    for (i = 0; i < nch; i++) {
        uint32_t minor = ch[i].id >> 4 & 1u, ext = ch[i].id >> 5;
        char sym[12], *d = btg_str(sym, BTG_NAMES + ch[i].root * 3u);
        if (minor)
            d = btg_str(d, "m");
        btg_str(d, BTG_EXT + ext * 5u);
        btg_text(p, sym, 8);
        p[8] = ch[i].root;
        p[9] = 0xFF;
        btg_u16(p + 10, ch[i].mask);
        p += 12;
    }
    p = btg_chunk(out, 2, "CHRD", at, p);

    at = p;                                                   /* CEVT: a chord held over bars is one event */
    p = btg_u16(p, nev);
    *p++ = 2;
    *p++ = 5;
    for (b = 0; b < nbars; b++) {
        uint32_t c = bar_chord[b];
        if (b && bar_chord[b - 1u] == c)
            continue;
        p = btg_u32(p, b * 1920u);
        p[0] = (uint8_t)c;
        p[1] = 1;
        np = btg_voice(&ch[c], prev, np, p + 2, p + 7);
        for (i = 0; i < np; i++)
            prev[i] = p[7u + i];
        p += 12;
    }
    p = btg_chunk(out, 3, "CEVT", at, p);

    at = p;                                                   /* BARS */
    p = btg_u32(p, nbars);
    for (b = 0, i = 0; b < nbars; b++) {
        uint32_t chg = !b || bar_chord[b - 1u] != bar_chord[b];
        i += b && chg;
        p = btg_u16(p, i);
        *p++ = bar_sect[b];
        *p++ = (uint8_t)(chg | (first[bar_sect[b]] == b ? 2u : 0u));
    }
    p = btg_chunk(out, 4, "BARS", at, p);

    at = p;                                                   /* LAYR: drums, bass, harmony (4 tiers, generated), no melody */
    {
        static const uint8_t LAYR[36] = {4, 0, 0, 0, 9, 0xFF, 4, 100, 64, 0, 0, 0, 2, 33, 4, 100, 64, 0, 0, 0,
                                         1, 4, 4, 100, 64, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0, 0};
        for (i = 0; i < sizeof LAYR; i++)
            p[i] = LAYR[i];
    }
    p = btg_chunk(out, 5, "LAYR", at, p + 36);

    at = p;                                                   /* CATG */
    btg_text(p, "Backtracks", 16);
    p = btg_chunk(out, 6, "CATG", at, p + 16);

    at = p;                                                   /* STYL: pop, straight */
    p[0] = 4;
    p = btg_chunk(out, 7, "STYL", at, p + 4);

    at = p;                                                   /* FORM */
    p[0] = 1;
    p[1] = (uint8_t)(k + 1u);
    p[2] = (uint8_t)(blues ? SONG_SCALE_BLUES : r.mode ? SONG_SCALE_MINOR : SONG_SCALE_MAJOR);
    btg_u16(p + 4, nsect);
    btg_numerals(&r, numerals);
    btg_text(p + 8, numerals, BTG_NUMERALS);
    p += 48;
    for (s = 0; s < nsect; s++) {
        uint32_t name = sect[s] & 15u;
        *p++ = BTG_ROLE[name];
        *p++ = (uint8_t)(name == 2u || name == 4u || name == 6u || name == 9u || name == 10u);
    }
    p = btg_chunk(out, 8, "FORM", at, p);

    {   /* the header, and its CRC-32 (over the file with the field zero) */
        uint32_t len = (uint32_t)(p - out);
        uint8_t *h = out;
        btg_text(h, "FM1S", 4);
        h[4] = 2;
        h[5] = 2;
        btg_u16(h + 6, BTG_CHUNKS);
        btg_u32(h + 8, len);
        btg_u16(h + 16, 480);
        h[18] = 4;
        h[19] = 4;
        btg_u32(h + 20, 600000);
        btg_u32(h + 24, nbars * 1920u);
        btg_u16(h + 28, nbars);
        btg_u32(h + 12, song_crc32(out, len, 0));
        return len;
    }
}
