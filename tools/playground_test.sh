#!/bin/sh
# playground_test.sh: THEORY PLAYGROUND's pure logic (firmware/app/playground.h) on the laptop under ASan + UBSan. Laptop only.
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT="$ROOT/build/playground"
GEN="$ROOT/firmware/app/build/gen"   # (the firmware build's font tables: run firmware/build.sh first)
mkdir -p "$OUT"
gcc -std=c99 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -I"$GEN" -o "$OUT/playground_test" "$ROOT/tools/playground_test.c"
"$OUT/playground_test"
