#!/bin/sh
# texts_test.sh: M14 Part 1.3 on the laptop: tools/texts.py --check (every text round-trips and fits its screen's line budget), then
# tools/texts_test.c (the firmware's decoder, builtin.c, under ASan + UBSan) must decode every text of the generated header to exactly what
# texts.py --dump says (length and CRC-32). Laptop only.
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT="$ROOT/build/texts"
mkdir -p "$OUT"
PY="$ROOT/.venv/bin/python"
"$PY" -I "$ROOT/tools/texts.py" --check
"$PY" -I "$ROOT/tools/texts.py" "$OUT/texts_gen.h"
"$PY" -I "$ROOT/tools/texts.py" --dump > "$OUT/expected.txt"
cc -std=c99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -Wall -Wextra -I"$OUT" \
   -o "$OUT/texts_test" "$ROOT/tools/texts_test.c" "$ROOT/firmware/app/builtin.c"
"$OUT/texts_test" > "$OUT/got.txt"
cmp "$OUT/expected.txt" "$OUT/got.txt"
echo "texts_test: every text decodes to what texts.txt says"
