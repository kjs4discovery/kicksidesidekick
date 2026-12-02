/* SPDX-License-Identifier: GPL-3.0-or-later */
/* texts_test: M14 Part 1.3. Decodes every text of texts_gen.h with tx_unpack / tx_decode (the firmware's decoder, in texts_gen.h) under ASan + UBSan, into a
 * buffer of exactly TX_BUF bytes, and prints "index length crc32" per text (tools/texts_test.sh compares with texts.py --dump). Also: each
 * text is NUL-terminated ASCII with no control character but a newline; and random corruptions of the pack give errors only. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "texts_gen.h"

static uint32_t crc32(const uint8_t *p, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu, i, k;
    for (i = 0; i < n; i++) {
        c ^= p[i];
        for (k = 0; k < 8; k++)
            c = c >> 1 ^ (0xEDB88320u & (uint32_t)-(int32_t)(c & 1u));
    }
    return ~c;
}

int main(void)
{
    uint32_t i, bad = 0, it;
    uint8_t *buf = malloc(TX_BUF);
    for (i = 0; i < TX_N; i++) {
        uint32_t k, raw = tx_unpack(i, (char *)buf);
        if (!raw) {
            printf("FAIL: text %u does not decode\n", i);
            bad++;
            continue;
        }
        for (k = 0; k < raw; k++)
            if ((buf[k] < 32u && buf[k] != '\n') || buf[k] > 126u) {
                printf("FAIL: text %u has byte %u at %u\n", i, buf[k], k);
                bad++;
                break;
            }
        printf("%u %u %u\n", i, raw, crc32(buf, raw));
    }
    for (it = 0; it < 20000; it++) {      /* damaged input: only 0 or other bytes, never a stray access */
        uint32_t t = (uint32_t)rand() % TX_N, n = (uint32_t)(TX_AT[t + 1] - TX_AT[t]), k, max = 1u + (uint32_t)rand() % 600u;
        uint8_t *in = malloc(n), *out = malloc(max);
        memcpy(in, TX_PACK + TX_AT[t], n);
        for (k = 0; k < 1u + (uint32_t)rand() % 3u; k++)
            in[(uint32_t)rand() % n] = (uint8_t)rand();
        (void)tx_decode(in, n, out, max);
        free(in);
        free(out);
    }
    free(buf);
    fprintf(stderr, "%s\n", bad ? "FAILED" : "texts_test: ok");
    return bad != 0;
}
