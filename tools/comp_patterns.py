#!/usr/bin/env python3
# comp_patterns.py -- M13: tools/comp_patterns.txt (COMPING LAB's comping patterns, edited by ear) -> BOTH
#   firmware/app/comp_patterns.h             the C table (gen.c builds the band's tier table from it; comping.c draws it)
#   tools/fm1song/comp_patterns_data.py      the same data for the laptop (the website later)
# so the FM-1 and the laptop cannot drift. A bad table is refused with its line number.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/comp_patterns.py            write both files
#   .venv/bin/python -I tools/comp_patterns.py --check    exit 1 if either file is not what the table makes
#
# The format is described at the top of tools/comp_patterns.txt (docs/plan-M13.md, Part 1).
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TABLE = ROOT / "tools/comp_patterns.txt"
OUT_C = ROOT / "firmware/app/comp_patterns.h"
OUT_PY = ROOT / "tools/fm1song/comp_patterns_data.py"

RH_CHARS = set("xog-.")
LH_CHARS = set("RTFOAS7PDrtfoasPpDd-.")      # R T F O A S 7 P D, lower case softer (there is no soft 7); P and D (M14, BASS LAB) see the table
DRUM_CHARS = set("xog.")
DRUM_ROWS = "KSRHY"                          # kick 36, snare 38, rim 37, closed hat 42, ride 51
MAX_PATTERNS = 24


class TableError(Exception):
    pass


def parse(text):
    """-> [{"name", "about", "steps", "swing", "bpm", "levels": {1..3: {"rh": [bar, ...], "lh": [bar, ...], "what"}},
    "drums": [(row, bar), ...]}]; a RH or LH with two bars keeps both"""
    pats, cur = [], None

    def bad(n, msg):
        raise TableError(f"{TABLE.name}:{n}: {msg}")

    def bars(n, body, chars, what):
        parts = [p.strip() for p in body.split(" | ")] if " | " in body else [body.strip()]
        if len(parts) > 2:
            bad(n, f"{what}: {len(parts)} bars: one, or two separated by ' | '")
        want = cur["steps"] * 4
        for p in parts:
            if len(p) != want:
                bad(n, f"{what}: a bar of {len(p)} characters, {want} wanted ({cur['name']}: 4 beats x {cur['steps']} steps)")
            for ch in p:
                if ch not in chars:
                    bad(n, f"{what}: unknown character {ch!r} in {p!r}")
        return parts

    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.rstrip()
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        m = re.fullmatch(r"PATTERN\s+(.+?)\s+steps\s+(\d+)(\s+swing)?\s+bpm\s+(\d+)(?:\s+bass\s+groove\s+(.+?))?", line)
        if m:
            if cur:
                _close(cur, bad)
            if int(m.group(2)) not in (3, 4):
                bad(n, f"steps {m.group(2)}: 3 or 4")
            if not 60 <= int(m.group(4)) <= 160:
                bad(n, f"bpm {m.group(4)}: 60..160 (SELECT's range)")
            if any(p["name"] == m.group(1) and bool(p["groove"]) == bool(m.group(5)) for p in pats):
                bad(n, f"pattern {m.group(1)!r} twice")
            if cur and cur.get("groove") and not m.group(5):
                bad(n, "a comping pattern after the bass patterns: the bass patterns (M14) come last")
            cur = dict(name=m.group(1), line=n, steps=int(m.group(2)), swing=bool(m.group(3)), bpm=int(m.group(4)), about=None,
                       levels={}, drums=[], groove=m.group(5))
            pats.append(cur)
            if len(pats) > MAX_PATTERNS:
                bad(n, f"more than {MAX_PATTERNS} patterns")
            continue
        if cur is None:
            bad(n, "a line before the first PATTERN")
        m = re.fullmatch(r"ABOUT\s+(.+)", line)
        if m:
            if cur["about"]:
                bad(n, "ABOUT twice")
            cur["about"] = m.group(1)
            continue
        m = re.fullmatch(r"LEVEL\s+(\d)\s+RH\s+(.+?)\s+LH\s+(.+?)\s+WHAT\s+(.+)", line)
        if m:
            k = int(m.group(1))
            if k != len(cur["levels"]) + 1 or not 1 <= k <= 3:
                bad(n, f"LEVEL {k}: the levels come in order 1..3")
            cur["levels"][k] = dict(rh=bars(n, m.group(2), RH_CHARS, "RH"), lh=bars(n, m.group(3), LH_CHARS, "LH"), what=m.group(4))
            continue
        m = re.fullmatch(r"DRUMS\s+(.+)", line)
        if m:
            if cur["drums"]:
                bad(n, "DRUMS twice")
            toks = m.group(1).split()
            if len(toks) % 2:
                bad(n, "DRUMS: pairs of a row letter and its steps")
            for row, pat in zip(toks[::2], toks[1::2]):
                if row not in DRUM_ROWS or len(row) != 1:
                    bad(n, f"drum row {row!r}: one of {' '.join(DRUM_ROWS)}")
                if any(r == row for r, _ in cur["drums"]):
                    bad(n, f"drum row {row} twice")
                if len(pat) != cur["steps"] * 4:
                    bad(n, f"drum row {row}: {len(pat)} characters, {cur['steps'] * 4} wanted")
                if set(pat) - DRUM_CHARS:
                    bad(n, f"drum row {row}: unknown character in {pat!r}")
                cur["drums"].append((row, pat))
            continue
        bad(n, f"cannot read {line!r}")
    if cur:
        _close(cur, bad)
    if not pats:
        raise TableError(f"{TABLE.name}: no patterns")
    for p in pats:                       # M14: a bass pattern (BASS LAB) borrows the drums of the comping pattern named: the same steps and swing
        if p["groove"]:
            g = next((q for q in pats if q["name"] == p["groove"] and not q["groove"]), None)
            if not g:
                bad(p["line"], f"{p['name']}: groove {p['groove']!r} is not a comping pattern")
            if p["drums"]:
                bad(p["line"], f"{p['name']}: a bass pattern has no DRUMS line of its own (it takes its groove's)")
            if (g["steps"], g["swing"]) != (p["steps"], p["swing"]):
                bad(p["line"], f"{p['name']}: its grid ({p['steps']} steps, swing {p['swing']}) is not {g['name']}'s")
            p["drums"] = g["drums"]
    return pats


def _close(p, bad):
    if not p["about"]:
        bad(p["line"], f"{p['name']}: ABOUT is missing")
    for k in (1, 2, 3):
        if k not in p["levels"]:
            bad(p["line"], f"{p['name']}: LEVEL {k} is missing")


# ------------------------------------------------------------------------------------------------ the outputs
HEAD = "generated by tools/comp_patterns.py, do not edit"


def cq(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def two(bars):
    """a RH / LH string: bar 1, a NUL, bar 2 (a one-bar string ends in two NULs: the second bar is empty = the first again)"""
    return cq(bars[0] + "\0" + (bars[1] if len(bars) > 1 else "")).replace("\0", "\\000")


def c_text(pats):
    out = ["/* SPDX-License-Identifier: GPL-3.0-or-later */", f"/* {HEAD} (from tools/comp_patterns.txt) */", "#pragma once", "#include <stdint.h>", "",
           "/* COMPING LAB's patterns (M13): per pattern three levels of right hand (RH) and left hand (LH) steps, one drum groove, the texts. A RH / LH",
           " * string holds bar 1, a NUL, then bar 2 (a one-bar string: the NUL and an empty second bar: use comp_bar). drums: per row a letter, its steps",
           " * and a NUL; an empty row ends them (0: none). See tools/comp_patterns.txt for the characters. */",
           "#ifndef COMP_WHAT",
           "#define COMP_WHAT 0                      /* the per-level \"what changed\" lines in the firmware: 0 = dropped (the budget's first drop, plan M13; M13-04) */",
           "#endif",
           f"#define COMP_N {len(pats)}u                      /* every pattern: the comping ones (COMP_NCOMP), then BASS LAB's (M14) */",
           f"#define COMP_NCOMP {sum(1 for p in pats if not p['groove'])}u",
           "struct comp_pat {",
           "    const char *name, *about;",
           "    const char *rh[3], *lh[3];",
           "#if COMP_WHAT",
           "    const char *what[3];",
           "#endif",
           "    const char *drums;",
           "    uint8_t steps, swing, bpm;          /* a beat's steps (4 sixteenths, 3 triplet eighths), swung feel, the default tempo */",
           "};",
           "extern const struct comp_pat COMP_PATS[COMP_N];",
           "static inline const char *comp_bar(const char *s, uint32_t len, uint32_t alt)   /* bar `alt` (0, 1) of an RH / LH string of `len` steps a bar */",
           "{",
           "    return alt && s[len + 1u] ? s + len + 1u : s;",
           "}",
           "#ifdef COMP_DEFINE",
           "const struct comp_pat COMP_PATS[COMP_N] = {"]
    for p in pats:
        drums = "".join(row + pat + "\\000" for row, pat in p["drums"])
        out.append(f"    {{ {cq(p['name'])}, {cq(p['about'])},")
        out.append("      {" + ", ".join(two(p['levels'][k]['rh']) for k in (1, 2, 3)) + "},")
        out.append("      {" + ", ".join(two(p['levels'][k]['lh']) for k in (1, 2, 3)) + "},")
        out.append("#if COMP_WHAT")
        out.append("      {" + ", ".join(cq(p['levels'][k]['what']) for k in (1, 2, 3)) + "},")
        out.append("#endif")
        out.append(f"      {('\"' + drums + '\"') if drums else '0'}, {p['steps']}, {int(p['swing'])}, {p['bpm']} }},")
    out.append("};")
    out.append("#endif")
    return "\n".join(out) + "\n"


def py_text(pats):
    out = ["# SPDX-License-Identifier: GPL-3.0-or-later", f"# {HEAD} (from tools/comp_patterns.txt)",
           "# COMPING LAB's comping patterns (M13): per pattern the steps a beat, swing, the default tempo, the ABOUT line, per level 1..3 the",
           "# right-hand and left-hand bars (a list: one bar, or two) and the WHAT line, and the drum rows [(row, steps)]. Same data as firmware/app/comp_patterns.h.",
           "PATTERNS = ["]
    for p in pats:
        out.append(f"    {{'name': {p['name']!r}, 'steps': {p['steps']}, 'swing': {p['swing']}, 'bpm': {p['bpm']}, 'about': {p['about']!r}, 'groove': {p['groove']!r},")
        out.append("     'levels': {")
        for k in (1, 2, 3):
            lv = p["levels"][k]
            out.append(f"         {k}: {{'rh': {lv['rh']!r}, 'lh': {lv['lh']!r}, 'what': {lv['what']!r}}},")
        out.append("     },")
        out.append(f"     'drums': {p['drums']!r}}},")
    out.append("]")
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true", help="exit 1 if the generated files are not up to date")
    a = ap.parse_args()
    try:
        pats = parse(TABLE.read_text())
    except TableError as e:
        sys.exit(f"comp_patterns: {e}")
    want = {OUT_C: c_text(pats), OUT_PY: py_text(pats)}
    if a.check:
        stale = [str(p.relative_to(ROOT)) for p, t in want.items() if not p.exists() or p.read_text() != t]
        if stale:
            sys.exit(f"comp_patterns: not up to date: {', '.join(stale)} (run tools/comp_patterns.py)")
        print("comp_patterns: up to date")
        return
    for p, t in want.items():
        p.write_text(t)
        print(f"wrote {p.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
