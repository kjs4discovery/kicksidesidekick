#!/bin/sh
# btgen_test.sh: M18: the built-in backtracks, generated (firmware/app/btgen.c) against the compiled songs/backtracks/ folders,
# all rows of tools/backtracks.tsv, byte for byte, under ASan + UBSan. Laptop only.
# SPDX-License-Identifier: GPL-3.0-or-later
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$ROOT/build/btgen"
rm -f "$ROOT/build/btgen/passed"
exec "$ROOT/.venv/bin/python" -I "$ROOT/tools/bt_pack.py" "$ROOT/build/btgen/table.h"
