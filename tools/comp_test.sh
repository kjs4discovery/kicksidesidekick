#!/bin/sh
# comp_test.sh: COMPING LAB's tables and generator (M13) on the laptop: tools/comp_patterns.py's files are up to date, then tools/comp_test.c with
# firmware/app/gen.c and song.c under ASan + UBSan, on the four progressions (backtracks 1, 15, 20, 24) compiled the way `fm1song send` compiles them.
# Laptop only.
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT="$ROOT/build/comp"
PY="$ROOT/.venv/bin/python"
mkdir -p "$OUT"
"$PY" -I "$ROOT/tools/comp_patterns.py" --check
for b in "bt01-pop-1:bt01" "bt15-minor-pop:bt15" "bt20-12-bar-blues:bt20" "bt24-turnaround:bt24" "bt03-50s:bt03" "bt35-minor-2-5-1:bt35"; do
  "$ROOT/tools/fm1song.sh" compile "$ROOT/songs/backtracks/${b%%:*}" -o "$OUT/${b##*:}.fm1s" >/dev/null
done
gcc -std=gnu11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all -I"$ROOT/firmware/app" \
    -o "$OUT/comp_test" "$ROOT/tools/comp_test.c" "$ROOT/firmware/app/song.c"
"$OUT/comp_test" "$OUT"
