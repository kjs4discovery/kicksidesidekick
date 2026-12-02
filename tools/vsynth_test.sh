#!/bin/sh
# vsynth_test.sh: build tools/vsynth_test.c with firmware/app/vsynth.c (and the vendored Felucca-Engines) under ASan +
# UBSan (host gcc) and run it: every SYNTH preset held, released and arpeggiated. Laptop only.
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT="$ROOT/build/vsynth"
mkdir -p "$OUT"
rm -f "$OUT/golden.bad"
gcc -std=c99 -O1 -g -Wall -Wextra -Wno-unused-const-variable -Wno-unused-function -fsanitize=address,undefined \
    -fno-sanitize-recover=all -fno-omit-frame-pointer -I"$ROOT/firmware/vendor/felucca-engines/src" \
    -o "$OUT/vsynth_test" "$ROOT/tools/vsynth_test.c" "$ROOT/firmware/app/vsynth.c" -lm
"$OUT/vsynth_test"
# M11: every stock preset with CHORUS DEPTH < 90 renders bit for bit as M10.4's vsynth.c did (tools/vsynth_m104.hashes, made from
# f47d6a3 with tools/vsynth_golden.c); the presets from 90 on may differ (the chorus fix) and are listed
gcc -std=c99 -O1 -Wall -Wno-unused-function -I "$ROOT/firmware/app" -I "$ROOT/firmware/vendor/felucca-engines/src" \
    -o "$OUT/vsynth_golden" "$ROOT/tools/vsynth_golden.c" "$ROOT/firmware/app/vsynth.c" -lm
n=$(wc -l < "$ROOT/tools/vsynth_m104.hashes")
i=0
: > "$OUT/golden.now"
while [ "$i" -lt "$n" ]; do "$OUT/vsynth_golden" "$i" >> "$OUT/golden.now"; i=$((i + 1)); done
bad=0
paste -d'#' "$ROOT/tools/vsynth_m104.hashes" "$OUT/golden.now" | while IFS='#' read -r old new; do
    depth=$(echo "$old" | sed 's/^[^|]*|\([0-9]*\) .*/\1/')
    case "$new" in *" fuzz") echo "golden: ${old%%|*} has FUZZ: M16's new fuzz (FUZZ 0 is as before)"; continue;; esac
    if [ "$old" = "$new" ]; then :; elif [ "$depth" -ge 90 ]; then echo "golden: ${old%%|*} differs (chorus depth $depth: the fix, as intended)"; else echo "golden FAIL: $old -> $new"; echo x >> "$OUT/golden.bad"; fi
done
if [ -e "$OUT/golden.bad" ]; then rm "$OUT/golden.bad"; echo "golden: FAILURES"; exit 1; fi
echo "golden: every stock preset with chorus depth < 90 renders as M10.4's did ($n presets checked)"
# M11: a record saved by 0.11.0 read by 0.10.7's vsynth_record and the other way round (the rollback stays safe)
OLD="$OUT/old"
mkdir -p "$OLD"
git -C "$ROOT" show f47d6a3:firmware/app/vsynth.c > "$OLD/vsynth.c"
git -C "$ROOT" show f47d6a3:firmware/app/vsynth.h > "$OLD/vsynth.h"
gcc -std=c99 -O1 -w -I "$OLD" -I "$ROOT/firmware/vendor/felucca-engines/src" -o "$OUT/rec_old" "$ROOT/tools/vsynth_record_test.c" "$OLD/vsynth.c" -lm
gcc -std=c99 -O1 -w -I "$ROOT/firmware/app" -I "$ROOT/firmware/vendor/felucca-engines/src" -o "$OUT/rec_new" "$ROOT/tools/vsynth_record_test.c" "$ROOT/firmware/app/vsynth.c" -lm
"$OUT/rec_new" write "$OUT/rec_from_new.bin"
"$OUT/rec_old" write "$OUT/rec_from_old.bin"
"$OUT/rec_old" check "$OUT/rec_from_new.bin" new "0.10.7 (VP_N 37)"
"$OUT/rec_new" check "$OUT/rec_from_new.bin" new "0.11.0 (VP_N 41)"
"$OUT/rec_new" check "$OUT/rec_from_old.bin" old "0.11.0 (VP_N 41)"
"$OUT/rec_old" check "$OUT/rec_from_old.bin" old "0.10.7 (VP_N 37)"
