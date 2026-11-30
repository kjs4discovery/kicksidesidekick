#!/bin/sh
# lesson_test.sh: THEORY's lessons (firmware/app/lesson.c) on the laptop under ASan + UBSan, then a check of the lessons' chord claims against
# the backtrack files (songs/backtracks/*/song.yaml). Laptop only.
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT="$ROOT/build/lesson"
mkdir -p "$OUT"
gcc -std=c99 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -o "$OUT/lesson_test" \
    "$ROOT/tools/lesson_test.c" "$ROOT/firmware/app/lesson.c"
"$OUT/lesson_test"
# the chords each lesson's captions name are the ones the file's loop (its first verse) really plays
"${PYTHON:-$ROOT/.venv/bin/python}" -I - "$ROOT" <<'PY'
import re, sys, pathlib
root = pathlib.Path(sys.argv[1])
def verse_chords(number):
    d = next((root / "songs/backtracks").glob(f"bt{number:02d}-*"))
    y = (d / "song.yaml").read_text()
    sec = re.search(r"- section: [^\n]*\n  bars: [^\n]*\n  chart: (\w+)\n  role: verse", y)
    chart = re.search(rf"^  {sec.group(1)}: '([^']*)'", y, re.M).group(1)
    return [c.strip() for c in chart.strip("|").split("|")]
want = {  # prog: (the loop's chords in order, as the captions say them)
    7: ["C", "F", "C", "G", "C", "F", "C", "G"],
    30: ["F", "Fm", "C", "C", "F", "Fm", "C", "C"],
    1: ["C", "G", "Am", "F", "C", "G", "Am", "F"],
    2: ["Am", "F", "C", "G", "Am", "F", "C", "G"],
    15: ["Am", "F", "C", "G", "Am", "F", "C", "G"],
    20: ["C", "C", "C", "C", "F", "F", "C", "C", "G", "F", "C", "G"],
}
bad = 0
for n, w in want.items():
    got = verse_chords(n)
    if got != w:
        print(f"FAIL: backtrack {n}: the loop plays {got}, the lessons assume {w}")
        bad += 1
# the WAIT steps stop at the end of bar 4: G in both (lesson 1 prog 7, lesson 2 prog 15)
assert verse_chords(7)[3] == "G" and verse_chords(15)[3] == "G"
print(f"lesson chords: {len(want)} backtracks' loops match what the captions say; bar 4 is G in progs 7 and 15; prog 20 plays triads (C, F, G)", "FAILED" if bad else "ok")
sys.exit(1 if bad else 0)
PY
