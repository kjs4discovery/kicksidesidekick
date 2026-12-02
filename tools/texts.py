#!/usr/bin/env python3
# texts.py -- M14 Part 1.3: tools/texts.txt (every long text of the firmware) -> firmware/app/texts_gen.h, byte-pair coded (M16; M14 used
# the built-in library's LZ77): the decoder is written into the header.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   texts.py OUT.h            write the header (run by fm1.toml's gen at every build)
#   texts.py --check          decode every text with the reference decoder and check that each fits its screen (exit 1 if not)
#
# Format of texts.txt: see its header. The header has: enum TX_<ID>, TX_N, the buffer size TX_BUF, TX_PAIR (the pair table), TX_PACK
# (the coded texts), TX_AT (each text's start, and the end), tx_unpack(id, out).
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

TX_DEPTH = 16            # a code expands through at most this many pairs (the decoder's stack)
SRC = ROOT / "tools/texts.txt"
MAX_RAW = 480            # the firmware's decode buffer is TX_BUF = 512 (with the NUL)
FONT_DIR = ROOT / "firmware/vendor/fm1-base/assets/fonts"
# the fonts the firmware draws these in (fm1.toml / fm1-base: font S = Medium 15 px, XS = SemiBold 12 px); the widths are the TTF's advance widths
FONTS = {"S": ("BarlowSemiCondensed-Medium.ttf", 15, 16), "XS": ("BarlowSemiCondensed-SemiBold.ttf", 12, 15)}
INFO_W, INFO_LINES = 222, {"S": 10, "XS": 13}
WELCOME_W, WELCOME_LINES = 226, 6

def parse(path=SRC):
    texts, cur = [], None
    for n, line in enumerate(Path(path).read_text().splitlines(), 1):
        if line.startswith("#"):
            continue
        m = re.match(r"@([A-Z0-9_]+)(?:\s+fit=(\w+))?\s*$", line)
        if m:
            cur = [m.group(1), m.group(2) or "info", []]
            texts.append(cur)
        elif cur is not None:
            cur[2].append(line.rstrip())
        elif line.strip():
            raise SystemExit(f"{path}:{n}: text before the first @ID")
    out = []
    for tid, fit, lines in texts:
        parts, par = [], []
        for ln in lines + [""]:
            if ln.strip():
                par.append(ln.strip())
            elif par:
                parts.append(" ".join(par))
                par = []
        t = "\n".join(parts).replace("|", "\n")
        if not t or not t.isascii() or len(t) > MAX_RAW:
            raise SystemExit(f"{path}: @{tid}: empty, not ASCII or over {MAX_RAW} characters")
        out.append((tid, fit, t))
    ids = [t[0] for t in out]
    if len(set(ids)) != len(ids):
        raise SystemExit(f"{path}: an ID is used twice")
    return out


def pack(texts):
    """byte-pair coding (M16): the texts are ASCII, so the codes 128..255 each stand for two codes (themselves letters or pairs).
    Greedy: the most frequent pair of all the texts gets the next code, until a code would not pay for its two table bytes.
    -> (the pair table, the coded texts)"""
    seqs = [list(t.encode()) for _, _, t in texts]
    pairs, depth = [], {}
    while len(pairs) < 128:
        count = {}
        for q in seqs:
            i = 0
            while i + 1 < len(q):
                k = (q[i], q[i + 1])
                if max(depth.get(k[0], 0), depth.get(k[1], 0)) < TX_DEPTH - 1:
                    count[k] = count.get(k, 0) + 1
                    if k[0] == k[1] and i + 2 < len(q) and q[i + 2] == k[0]:
                        i += 1                                    # (aaa: one pair)
                i += 1
        if not count:
            break
        k = max(sorted(count), key=lambda x: count[x])
        if count[k] < 4:
            break
        c = 128 + len(pairs)
        pairs.append(k)
        depth[c] = 1 + max(depth.get(k[0], 0), depth.get(k[1], 0))
        for n, q in enumerate(seqs):
            out, i = [], 0
            while i < len(q):
                if i + 1 < len(q) and (q[i], q[i + 1]) == k:
                    out.append(c)
                    i += 2
                else:
                    out.append(q[i])
                    i += 1
            seqs[n] = out
    return pairs, [bytes(q) for q in seqs]


def unpack(pairs, p):
    """the reference decoder"""
    out = bytearray()

    def one(c):
        if c < 128:
            out.append(c)
        else:
            one(pairs[c - 128][0])
            one(pairs[c - 128][1])
    for c in p:
        one(c)
    return bytes(out)


DECODER = r"""
/* text `id` decoded into out (TX_BUF bytes, NUL-terminated) -> its length; 0: no such text or damaged tables (out empty) */
static inline uint32_t tx_decode(const uint8_t *in, uint32_t inlen, uint8_t *out, uint32_t max)
{
    uint8_t st[TX_DEPTH + 1];
    uint32_t i, n = 0, sp;
    for (i = 0; i < inlen; i++) {
        st[0] = in[i];
        sp = 1;
        while (sp) {
            uint32_t c = st[--sp];
            if (c < 128u) {
                if (n >= max)
                    return 0;
                out[n++] = (uint8_t)c;
            } else {
                if (c - 128u >= TX_PAIRS || sp + 2u > TX_DEPTH + 1u)
                    return 0;
                st[sp++] = TX_PAIR[c - 128u][1];
                st[sp++] = TX_PAIR[c - 128u][0];
            }
        }
    }
    return n;
}
static inline uint32_t tx_unpack(uint32_t id, char *out)
{
    uint32_t n = id < TX_N ? tx_decode(TX_PACK + TX_AT[id], (uint32_t)(TX_AT[id + 1u] - TX_AT[id]), (uint8_t *)out, TX_BUF - 1u) : 0u;
    out[n] = 0;
    return n;
}
"""


def header(texts):
    pairs, packs = pack(texts)
    blob, at = bytearray(), [0]
    for p in packs:
        blob += p
        at.append(len(blob))
    o = ["/* generated by tools/texts.py, do not edit (from tools/texts.txt) */", "#pragma once", "#include <stdint.h>", "",
         "enum {"] + [f"    TX_{tid}," for tid, _, _ in texts] + ["    TX_N", "};", f"#define TX_BUF {MAX_RAW + 32}   /* the decode buffer */",
                                                                    f"#define TX_PAIRS {len(pairs)}u", f"#define TX_DEPTH {TX_DEPTH}u", ""]
    o.append("static const uint8_t TX_PAIR[TX_PAIRS][2] = {%s};" % ",".join("{%d,%d}" % k for k in pairs))
    o.append("static const uint8_t TX_PACK[%d] = {" % len(blob))
    for i in range(0, len(blob), 24):
        o.append("    " + ",".join(str(b) for b in blob[i:i + 24]) + ",")
    o.append("};")
    o.append("static const uint16_t TX_AT[TX_N + 1] = {%s};" % ",".join(map(str, at)))
    return "\n".join(o) + "\n" + DECODER, len(blob) + 2 * len(pairs) + 2 * len(at), sum(len(t) for _, _, t in texts)


def wrap(text, font, width):
    """greedy word wrap with the TTF's advance widths -> lines; a forced break (\\n) ends a line"""
    from PIL import ImageFont
    f = ImageFont.truetype(str(FONT_DIR / FONTS[font][0]), FONTS[font][1])
    lines = []
    for para in text.split("\n"):
        cur = ""
        for w in para.split(" "):
            t = (cur + " " + w).strip()
            if cur and f.getlength(t) > width:
                lines.append(cur)
                cur = w
            else:
                cur = t
        lines.append(cur)
    return lines


def check():
    texts = parse()
    bad = 0
    pairs, packs = pack(texts)
    for (tid, fit, t), p in zip(texts, packs):
        if unpack(pairs, p) != t.encode():
            print(f"{tid}: does not round-trip")
            bad += 1
        if fit == "table":
            n = len(t.split("\n"))
            ok, msg = all("=" in r for r in t.split("\n")), f"table {n} rows"
        elif fit == "welcome":
            n = len(wrap(t, "XS", WELCOME_W))
            ok = n <= WELCOME_LINES
            msg = f"welcome {n} lines (max {WELCOME_LINES})"
        else:
            n = len(wrap(t, "S", INFO_W))
            if n <= INFO_LINES["S"]:
                ok, msg = True, f"info {n} lines in the 15 px font"
            else:
                n = len(wrap(t, "XS", INFO_W))
                ok, msg = n <= INFO_LINES["XS"], f"info {n} lines in the 12 px font (max {INFO_LINES['XS']})"
        print(f"{'ok  ' if ok else 'FAIL'} {tid:10s} {len(t):4d} B -> {len(p):4d} B  {msg}")
        bad += not ok
    return bad


def dump():
    """index, raw length, CRC-32 per text (what tools/texts_test.c must print after decoding the header)"""
    import zlib
    for i, (_, _, t) in enumerate(parse()):
        print(i, len(t), zlib.crc32(t.encode()))


if __name__ == "__main__":
    if sys.argv[1:] == ["--dump"]:
        dump()
        sys.exit(0)
    if sys.argv[1:] == ["--check"]:
        sys.exit(1 if check() else 0)
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    h, packed, raw = header(parse())
    Path(sys.argv[1]).write_text(h)
    print(f"texts: {len(parse())} texts, {raw} B raw -> {packed} B packed (with the tables)")
