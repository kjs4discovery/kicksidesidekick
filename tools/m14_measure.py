#!/usr/bin/env python3
# m14_measure.py -- Milestone M14 Part 1: the CPU and bt_prepare numbers of one package (the baseline and every -Os / -Oz step).
# Worst cases: SYNTH (8 voices, every effect, LFO on BOTH, glide: m11p2's cpu_sc) and BACKTRACK on the ELECTRO kit (m10p6's cpu job),
# plus bt_prepare_ms from the second one. Never touches the FM-1.
# SPDX-License-Identifier: GPL-3.0-or-later
#   .venv/bin/python -I tools/m14_measure.py [--pkg PKG] [--out DIR]
import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import m5_test as m5                     # noqa: E402
import m104_test as m104                 # noqa: E402
import m13_test as m13                   # noqa: E402,F401  (patches the stats chain)
import m11_test as m11                   # noqa: E402
import m10_test as m10                   # noqa: E402
import m9_test as m9                     # noqa: E402

P = m5.press_raw


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pkg")
    ap.add_argument("--out", default=str(ROOT / "build/emu/m14measure"))
    a = ap.parse_args()
    m5.OUT = Path(a.out).resolve()
    if a.pkg:
        m5.PKG = Path(a.pkg).resolve()
    K1, K2, K3, K4 = "e2", "e3", "e4", "e5"
    chord8 = ["F3", "G3", "A3", "C4", "D4", "E4", "F4", "A4"]
    on = lambda t, ks: [f"{t}:{k}" for k in ks]            # noqa: E731
    off = lambda t, ks: [f"{t}:{k}^" for k in ks]          # noqa: E731
    fx = (P(4500, "FX") + [f"4600:{K2}:30", f"4610:{K4}:20"] + P(4700, "FX") + [f"4800:{K3}:30", f"4810:{K4}:20"] +
          P(4900, "FX") + [f"5000:{K3}:30", f"5010:{K4}:20"] + P(5100, "FX") + [f"5200:{K3}:30"] +
          P(5300, "LFO") + [f"5400:{K2}:30", f"5480:{K2}:30", f"5410:{K3}:4", f"5420:{K4}:20", f"5430:{K1}:40"])
    sc = fx + P(5600, "HOME") + on(6000, chord8) + off(9000, chord8) + on(9500, chord8) + off(12000, chord8)
    heavy = m10.m8.PRESETS.index("MIAMI PAD")
    m5.songs(); m5.prepare_flash(); m11.blank_flash()
    from concurrent.futures import ThreadPoolExecutor
    jobs = {"synth": lambda: m11.sy_run("m14m-synth", 13000, sc)}
    for sty in (0, 9):
        s2 = ["4300:e4:1"] + ([f"4350:e3:{sty}"] if sty else []) + ["4400:e1:2", "4450:e0:150"] + m10.seqs(2) + P(4700, "PLAY") + \
            [f"5300:e5:{heavy}", "17000:e3:1"] + [f"17600:{k}" for k in m9.KEYS4] + [f"24500:{k}^" for k in m9.KEYS4]
        jobs[f"electro{sty}"] = (lambda s2, sty: lambda: m10.btrun(f"m14m-electro{sty}", 25000, s2))(s2, sty)
    with ThreadPoolExecutor(3) as ex:
        futs = {k: ex.submit(f) for k, f in jobs.items()}
        R = {k: f.result() for k, f in futs.items()}
    for k, r in R.items():
        s = r["stats"]
        print(f"{k:10s} CPU {m104.cpu(r) * 100:5.1f} %  halt={r['halt']}  bt_prepare_ms={s.get('bt_prepare_ms')} bt_prepares={s.get('bt_prepares')}")


main()
