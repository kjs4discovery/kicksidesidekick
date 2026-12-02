#!/usr/bin/env python3
# jam_patterns.py -- M7 Part 4 (D041): SYNTH mode's drum patterns, from the readable grid docs/drum-patterns.txt, as
# firmware/app/jam_patterns.h (const tables for synth.c's sequencer). Laptop only.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/jam_patterns.py [docs/drum-patterns.txt] [firmware/app/jam_patterns.h]
#   .venv/bin/python -I tools/jam_patterns.py --md     the grids as Markdown (for docs/controls.md)
#
# A pattern: a name (up to 11 characters), beats a bar (2..7), steps a bar (12 or 16; at most 16), 1 or 2 bars; per
# step one u16: 8 instruments x 2 bits of velocity (bits 2i..2i+1: instrument i; 0 rest, 1 ghost, 2 normal,
# 3 accent). 4 + 12 + 2 x 16 x 2 = 80 bytes a pattern at most (a 1-bar pattern: 48).
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
INSTR = ["KICK", "SNARE", "CHH", "OHH", "CLAP", "TOMLO", "TOMHI", "RIM"]
VEL = {".": 0, "g": 1, "o": 2, "x": 3}
ROCK1 = "ROCK1"
FAMS = []


KINDS = ["FILL1", "FILL2", "END"]
FILLS = []                               # (M15) the fills parsed last: {"fam", "kind", "beats", "steps", "words"}; FAMS: family name -> its patterns


def parse(text):
    pats, cur = [], None
    FILLS.clear()
    fams = {}
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        where = f"line {n}"
        w = line.split()
        if w[0] == "family":             # family NAME PATTERN...
            if len(w) < 3 or w[1] in fams:
                raise SystemExit(f"{where}: family NAME PATTERN...")
            fams[w[1]] = w[2:]
            continue
        if w[0] == "fill":               # fill FAMILY KIND BEATS STEPS: one bar
            if len(w) != 5 or w[2] not in KINDS:
                raise SystemExit(f"{where}: fill FAMILY FILL1|FILL2|END BEATS STEPS")
            cur = {"fam": w[1], "kind": w[2], "name": f"{w[1]} {w[2]}", "beats": int(w[3]), "steps": int(w[4]), "rows": {}, "bars": None, "line": n, "fill": True}
            FILLS.append(cur)
            continue
        if w[0] == "pattern":
            if len(w) != 4:
                raise SystemExit(f"{where}: pattern NAME BEATS STEPS")
            name, beats, steps = w[1], int(w[2]), int(w[3])
            if not (1 <= len(name) <= 11 and name.isascii() and name == name.upper()):
                raise SystemExit(f"{where}: name {name!r}: 1..11 capitals")
            if not 2 <= beats <= 7 or steps not in (12, 16):
                raise SystemExit(f"{where}: {beats} beats, {steps} steps: 2..7 beats, 12 or 16 steps (a whole number a "
                                 f"beat)")
            if steps % beats:
                raise SystemExit(f"{where}: {steps} steps do not divide into {beats} beats")
            cur = {"name": name, "beats": beats, "steps": steps, "rows": {}, "bars": None, "line": n}
            pats.append(cur)
            continue
        if cur is None:
            raise SystemExit(f"{where}: a row before the first pattern")
        inst = w[0].upper()
        if inst not in INSTR:
            raise SystemExit(f"{where}: instrument {w[0]!r}: one of {' '.join(INSTR)}")
        if inst in cur["rows"]:
            raise SystemExit(f"{where}: {inst} twice in {cur['name']}")
        bars = "".join(w[1:]).split("|")
        if cur["bars"] is None:
            cur["bars"] = len(bars)
        if len(bars) != cur["bars"] or len(bars) not in (1, 2):
            raise SystemExit(f"{where}: {len(bars)} bars; every row of {cur['name']} has the same 1 or 2")
        cells = []
        for b in bars:
            if len(b) != cur["steps"]:
                raise SystemExit(f"{where}: a bar of {len(b)} steps, {cur['name']} has {cur['steps']}")
            for c in b:
                if c not in VEL:
                    raise SystemExit(f"{where}: {c!r}: x o g or .")
                cells.append(VEL[c])
        cur["rows"][inst] = cells
    names = [p["name"] for p in pats]
    if len(set(names)) != len(names):
        raise SystemExit("two patterns with one name")
    famof = {}
    for f, members in fams.items():
        for m in members:
            if m not in names or m in famof:
                raise SystemExit(f"family {f}: {m}: not a pattern, or in two families")
            famof[m] = f
    if sorted(famof) != sorted(names):
        raise SystemExit("every pattern needs a family: " + " ".join(sorted(set(names) - set(famof))))
    FAMS.clear()
    FAMS.extend(fams)
    for p in pats:
        p["fam"] = FAMS.index(famof[p["name"]])
    for f in FILLS:
        if f["fam"] not in fams or f["bars"] != 1:
            raise SystemExit(f"{f['name']}: unknown family or not one bar")
    for f in FILLS:
        n = f["steps"]
        f["words"] = [sum(f["rows"].get(inst, [0] * n)[k] << 2 * i for i, inst in enumerate(INSTR)) for k in range(n)]
    for f in FAMS:
        for k in KINDS:
            got = [x for x in FILLS if x["fam"] == f and x["kind"] == k]
            if len(got) != 1:
                raise SystemExit(f"family {f}: needs exactly one {k}")
            for m in fams[f]:
                if next(p for p in pats if p["name"] == m)["steps"] != got[0]["steps"]:
                    raise SystemExit(f"family {f}: {k} has {got[0]['steps']} steps, {m} has another number")
    for p in pats:
        if not p["rows"]:
            raise SystemExit(f"{p['name']}: no rows")
        n = p["bars"] * p["steps"]
        p["words"] = [sum(p["rows"].get(inst, [0] * n)[k] << 2 * i for i, inst in enumerate(INSTR)) for k in range(n)]
        if not any(p["words"]):
            raise SystemExit(f"{p['name']}: silent")
    if ROCK1 not in names:
        raise SystemExit("ROCK1 (the default) is missing")
    return pats


def header(pats):
    rows, idx = [], []                   # (M16 Part 1.3) every distinct instrument bar once (JAM_ROWS: 2 bits a step); a pattern lists
                                         # its instruments (a mask) and, per instrument, one row number a bar (JAM_IDX)

    def row(cells):
        w = sum(v << 2 * k for k, v in enumerate(cells))
        if w not in rows:
            rows.append(w)
        return rows.index(w)

    def entry(p, bars):
        mask, at, n = 0, len(idx), p["steps"]
        for i, inst in enumerate(INSTR):
            c = p["rows"].get(inst, [])
            if any(c):
                mask |= 1 << i
                idx.extend(row(c[b * n:(b + 1) * n]) for b in range(bars))
        return mask, at
    plist = []
    for p in pats:
        mask, at = entry(p, p["bars"])
        plist.append(f'    {{"{p["name"]}", {p["beats"]}, {p["steps"]}, {p["bars"]}, {p["fam"]}, 0x{mask:02x}, {at}}},')
    flist = []
    for fam in FAMS:
        e = [entry(next(x for x in FILLS if x["fam"] == fam and x["kind"] == k), 1) for k in KINDS]
        flist.append("    {" + ", ".join(f"{{0x{m:02x}, {a}}}" for m, a in e) + f"}},   /* {fam} */")
    if len(rows) > 255:
        raise SystemExit(f"{len(rows)} distinct instrument bars: the packed table holds 255")
    out = ["/* SPDX-License-Identifier: GPL-3.0-or-later */",
           "/* GENERATED by tools/jam_patterns.py from docs/drum-patterns.txt: do not edit. SYNTH mode's drum patterns",
           " * (M7 Part 4, D041), ours. A step is a u16: instrument i's velocity in bits 2i..2i+1 (0 rest, 1 ghost, 2 normal,",
           " * 3 accent); instruments KICK SNARE CHH OHH CLAP TOMLO TOMHI RIM. M16: packed: jam_word() rebuilds a step from the",
           " * pattern's instruments (mask) and their bars (JAM_IDX: a row number a bar; JAM_ROWS: 2 bits a step). */",
           "#pragma once", "#include <stdint.h>", "",
           "struct jam_pattern {",
           "    char name[12];",
           "    uint8_t beats, steps, bars, fam;     /* beats a bar, steps a bar (12 or 16), 1 or 2 bars, the style family (JAM_FILL's) */",
           "    uint8_t mask;                        /* the instruments it uses */",
           "    uint16_t at;                         /* their row numbers in JAM_IDX */",
           "};",
           "struct jam_fill {", "    uint8_t mask;", "    uint16_t at;", "};", "",
           f"#define JAM_PATTERNS {len(pats)}u",
           f"#define JAM_DEFAULT {[p['name'] for p in pats].index(ROCK1)}u   /* ROCK1 */",
           f"static const uint32_t JAM_ROWS[{len(rows)}] = {{" + ", ".join(f"{w}u" for w in rows) + "};",
           f"static const uint8_t JAM_IDX[{len(idx)}] = {{" + ", ".join(map(str, idx)) + "};",
           "static const struct jam_pattern JAM[JAM_PATTERNS] = {", *plist, "};", "",
           "/* M15: the fills, one bar each: JAM_FILL[family][FILL1, FILL2, END] (a family's patterns share their steps a bar) */",
           f"#define JAM_FAMILIES {len(FAMS)}u",
           "static const struct jam_fill JAM_FILL[JAM_FAMILIES][3] = {", *flist, "};", "",
           "/* step s (0..15) of bar `bar` of an entry of `bars` bars */",
           "static inline uint32_t jam_word(uint32_t mask, uint32_t at, uint32_t bars, uint32_t bar, uint32_t s)",
           "{",
           "    uint32_t i, w = 0;",
           "    for (i = 0; i < 8u; i++)",
           "        if (mask >> i & 1u) {",
           "            w |= (JAM_ROWS[JAM_IDX[at + bar]] >> 2u * s & 3u) << 2u * i;",
           "            at += bars;",
           "        }",
           "    return w;",
           "}", ""]
    return "\n".join(out)


def markdown(pats):
    out = []
    for p in pats:
        out.append(f"**{p['name']}** ({p['beats']} beats, {p['steps']} steps a bar, {p['bars']} bar"
                   f"{'s' if p['bars'] > 1 else ''})\n\n```text")
        for inst in INSTR:
            if inst in p["rows"]:
                cells = "".join(".gox"[v] for v in p["rows"][inst])
                bars = [cells[k:k + p["steps"]] for k in range(0, len(cells), p["steps"])]
                out.append(f"{inst:<6}" + "|".join(bars))
        out.append("```\n")
    for f in FILLS:
        out.append(f"**{f['fam']} {f['kind']}** ({f['steps']} steps, one bar)\n\n```text")
        for inst in INSTR:
            if inst in f["rows"]:
                out.append(f"{inst:<6}" + "".join(".gox"[v] for v in f["rows"][inst]))
        out.append("```\n")
    return "\n".join(out)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    src = Path(args[0]) if args else ROOT / "docs/drum-patterns.txt"
    pats = parse(src.read_text())
    if "--md" in sys.argv:
        print(markdown(pats))
        return
    dst = Path(args[1]) if len(args) > 1 else ROOT / "firmware/app/jam_patterns.h"
    dst.write_text(header(pats))
    print(f"jam_patterns: {len(pats)} patterns -> {dst}")


if __name__ == "__main__":
    main()
