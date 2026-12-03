/* SPDX-License-Identifier: GPL-3.0-or-later */
/* btgen_test: the backtrack generator (M18: firmware/app/btgen.c, bt_gen.h by tools/bt_pack.py) on the laptop under ASan + UBSan
 * (tools/btgen_test.sh; tools/bt_pack.py runs it at every build).
 *
 *   btgen_test DIR     DIR holds N.fm1s, the compiled songs/backtracks/ folder of each row N
 *   every row: btg_make into a buffer of exactly the file's length gives that file byte for byte; btg_crc is its CRC-32;
 *   song_peek's fields equal btg_meta's, the slug btg_slug's; song_open succeeds and every level builds; a buffer one byte short: 0 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../firmware/app/btgen.h"
#include "../firmware/app/song.h"
#include "bt_gen.h"

static int failures;
#define CHECK(c, ...)                                                                                                \
    do {                                                                                                             \
        if (!(c)) {                                                                                                  \
            failures++;                                                                                              \
            printf("FAIL: " __VA_ARGS__);                                                                            \
            printf("\n");                                                                                            \
        }                                                                                                            \
    } while (0)

static uint8_t dec[SONG_BUILD_BYTES > SONG_DECODE_BYTES ? SONG_BUILD_BYTES : SONG_DECODE_BYTES] __attribute__((aligned(4)));

int main(int argc, char **argv)
{
    uint32_t k, same = 0;
    if (argc < 2)
        return 2;
    for (k = 0; k < BTG_ROWS; k++) {
        char path[512], numerals[BTG_NUMERALS], slug[BTG_SLUG];
        static uint8_t want[8192];
        uint8_t *got;
        uint32_t n, len, i, l;
        struct lib_item it;
        struct song s;
        FILE *f;
        snprintf(path, sizeof path, "%s/%u.fm1s", argv[1], k + 1u);
        if (!(f = fopen(path, "rb"))) {
            printf("FAIL: no %s\n", path);
            return 1;
        }
        n = (uint32_t)fread(want, 1, sizeof want, f);
        fclose(f);
        got = malloc(n);
        memset(got, 0xAA, n);
        len = btg_make(k, got, n);
        CHECK(len == n, "row %u: %u bytes, the compiled file has %u", k + 1u, len, n);
        if (len == n) {
            for (i = 0; i < n && got[i] == want[i]; i++)
                ;
            CHECK(i == n, "row %u: differs first at byte %u (%02x, compiled %02x)", k + 1u, i, got[i], want[i]);
            same += i == n;
            CHECK(btg_crc(k) == song_crc32(want, n, 0) && btg_crc(k) == song_crc32(got, n, 0), "row %u: the CRC-32", k + 1u);
            CHECK(btg_make(k, got, n - 1u) == 0, "row %u: made into a short buffer", k + 1u);
        }
        free(got);
        btg_meta(k, &it, numerals);
        btg_slug(k, slug);
        memset(&s, 0, sizeof s);
        CHECK(song_peek(&s, want, n) == SONG_OK, "row %u: peek", k + 1u);
        CHECK(!strcmp(s.title, it.title) && !strcmp(s.key, it.key) && !strcmp(s.category, it.category) &&
              !strcmp(s.numerals, it.numerals) && s.beats_per_bar == it.beats_per_bar && s.kind == it.kind &&
              s.bt_number == it.number && s.scale == it.scale && s.key_mode == it.key_mode,
              "row %u: the list's row differs from the file's (numerals '%s' / '%s')", k + 1u, it.numerals, s.numerals);
        CHECK(!memcmp(want + 140 + 4, slug, strlen(slug) + 1u), "row %u: slug %s", k + 1u, slug);
        CHECK(song_open(&s, want, n, dec, sizeof dec) == SONG_OK, "row %u: open", k + 1u);
        for (l = 0; l < SONG_LAYERS; l++)
            for (i = 1; i <= s.layer[l].variants; i++)
                CHECK(song_build(&s, l, i, dec, sizeof dec) == SONG_OK, "row %u: layer %u level %u", k + 1u, l, i);
    }
    CHECK(btg_make(BTG_ROWS, dec, sizeof dec) == 0, "a row past the end");
    printf("btgen_test: %u of %u rows byte-identical to the compiled files; %d failures\n", same, BTG_ROWS, failures);
    return failures ? 1 : 0;
}
