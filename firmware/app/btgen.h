/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M18: the built-in backtracks, made on the FM-1 instead of stored (docs/backtrack-generator.md). Each is one row of
 * tools/backtracks.tsv, packed by tools/bt_pack.py into bt_gen.h; btg_make writes exactly the bytes `fm1song` compiles from
 * songs/backtracks/<slug>/ (tools/btgen_test.sh compares all of them). Plain C99, no platform calls: it builds on the laptop too.
 * k: 0 .. BTG_ROWS - 1 (the row's number - 1). */
#pragma once
#include <stdint.h>
#include "builtin.h"

#define BTG_SLUG 24u              /* bytes of a slug with its NUL */
#define BTG_NUMERALS 40u          /* ... and of the numerals' line (the file's FORM field) */

uint32_t btg_make(uint32_t k, uint8_t *out, uint32_t room);   /* the compiled file in out -> its length, or 0 (no such row, no room) */
uint32_t btg_crc(uint32_t k);                                 /* the CRC-32 the store would record: the whole file's */
void btg_slug(uint32_t k, char slug[BTG_SLUG]);
void btg_meta(uint32_t k, struct lib_item *it, char numerals[BTG_NUMERALS]);   /* the list's row (numerals: it->numerals points there) */
