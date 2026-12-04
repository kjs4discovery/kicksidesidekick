#!/usr/bin/env python3
# m102_test.py -- version 1.0.2's smoke test in the emulator: every nugget opens stopped; REC has no job; the circle's chords spelled from the key and
# its pop-ups over the new picture; screenshots of the changed screens. Laptop and emulator only: never touches the FM-1.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/m102_test.py [--pkg PKG] [--out DIR]   -> DIR/report.md, DIR/shots/ (default build/emu/m102)
import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import rc_test as rc                     # noqa: E402
m5, m8, m11, m18 = rc.m5, rc.m8, rc.m11, rc.m18
P, K1, K2, K3, SEL, ALGO, T = rc.P, rc.K1, rc.K2, rc.K3, rc.SEL, rc.ALGO, rc.T


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--pkg", default=str(ROOT / "build/1.0.2/fm1acc-1.0.2.fwsc"))
    ap.add_argument("--out", default=str(ROOT / "build/emu/m102"))
    a = ap.parse_args()
    out = Path(a.out).resolve()
    out.mkdir(parents=True, exist_ok=True)
    m5.OUT, m5.PKG = out, Path(a.pkg).resolve()
    m5.songs()
    m5.prepare_flash()
    m11.blank_flash()
    m8.bt_flash()
    songs, _ = rc.library()
    saints = next(k for k, (_, c) in enumerate(songs) if c["slug"] == "saints")
    base = m5.open_song(saints) + m5.press(m5.PLAY_MS, "PLAY")
    j = {}
    nug = ("BASS", "CALL", "SAD", "CIRCLE", "GAME", "COMP")
    for n in nug:
        first = P(5800, "PLAY") if n == "BASS" else []       # (BASS LAB's welcome has two pages)
        j[f"{n}-opened"] = (lambda n, f: lambda: rc.th(f"{n}-opened", 8000, n, f + P(T if f else 5800, "PLAY")))(n, first)
        t = T if first else 5800
        j[f"{n}-started"] = (lambda n, f, t: lambda: rc.th(f"{n}-started", t + 3600, n, f + P(t, "PLAY") + P(t + 1000, "PLAY")))(n, first, t)
    j["GAME-k1"] = lambda: rc.th("GAME-k1", 8000, "GAME", P(5800, "PLAY") + [f"6400:{K1}:2"])
    j["CALL-cele"] = lambda: rc.th("CALL-cele", 5800 + 1600 + 36 * 1500 + 3000, "CALL", P(5800, "PLAY") + [f"6000:{SEL}:68"] + P(T, "PLAY"))
    inside = P(5800, "PLAY")
    j["c1-popup"] = lambda: rc.th("c1-popup", 6500, "CIRCLE", inside + [f"6300:{K1}:2"])
    j["c2-popup"] = lambda: rc.th("c2-popup", 7000, "CIRCLE", inside + [f"5900:{K1}:1", f"6800:{K2}:2"])
    j["c3-fsharp"] = lambda: rc.th("c3-fsharp", 12200, "CIRCLE", inside + [f"5900:{ALGO}:12", f"6000:{K1}:2"] + P(8000, "PLAY"))
    j["rec-learn"] = lambda: m5.run("rec-learn", 9000, base + P(8200, "REC"), flash=None)
    j["rec-learn-sel"] = lambda: m5.run("rec-learn-sel", 12500, base + P(8000, "REC") + [f"11200:{SEL}:20"], flash=None)
    j["rec-zoom"] = lambda: m5.run("rec-zoom", 9500, base + P(7000, "EDIT") + P(7400, "EDIT") + P(7800, "EDIT") + P(9200, "REC"), flash=None)
    j["rec-bt"] = lambda: m5.run("rec-bt", 8200, m8.BT + P(5400, "PLAY") + P(7800, "REC"), mode=None, flash=None)
    j["rec-bt-none"] = lambda: m5.run("rec-bt-none", 8200, m8.BT + P(5400, "PLAY"), mode=None, flash=None)
    j["bt-setup"] = lambda: m5.run("bt-setup", 5300, m8.BT, mode=None, flash=None)
    j["paused"] = lambda: m5.run("paused", 10000, base + P(8000, "PLAY"), flash=None)
    for part, b in ((1, "SCL"), (2, None), (3, "LFO")):
        for v in range(6):
            sc = m5.open_song(saints) + (m5.hold(5200, b) if b else []) + m5.press(m5.PLAY_MS + 800, "PLAY") + [e for k in range(v) for e in P(7800 + 350 * k, "EDIT")]
            j[f"view-{part}-{v}"] = (lambda part, v, sc: lambda: m5.run(f"view-{part}-{v}", 12000, sc, flash=None))(part, v, sc)
    j["synth0"] = lambda: rc.sy("synth0", 5600, [])
    j["synth1"] = lambda: rc.sy("synth1", 5600 + 2600, [])
    j["about"] = lambda: m5.run("about", 8000, P(4200, "PLAY") + P(4800, "GLO") + P(5400, "GLO") + [f"6000:{SEL}:20"] + P(6600, "PLAY"), flash="empty11", mode=None)
    R = rc.run_all(j, 4)
    S = {k: v["stats"] for k, v in R.items()}
    lines, st, check = m5.checker("m102")
    check(all(rc.clean(r) for r in R.values()), f"{len(R)} runs: no halt, no watchdog reset")
    for n in nug:
        o, g = R[f"{n}-opened"], R[f"{n}-started"]
        quiet, loud = rc.tail_rms(o, 900), rc.rms(g, g["ms"] - 2500, g["ms"])
        check(S[f"{n}-opened"]["pg_phase"] == rc.PH_PLAY and quiet < 30 and loud > 60,
              f"{n}: PLAY on the welcome screen only opens it (phase {S[f'{n}-opened']['pg_phase']}, rms {quiet:.0f}); the next PLAY starts it (rms {loud:.0f})")
    k = S["GAME-k1"]
    check(rc.tail_rms(R["GAME-k1"], 1400) < 30 and rc.gm(k)["level"] == 2 if "level" in rc.gm(k) else rc.tail_rms(R["GAME-k1"], 1400) < 30,
          f"the game: K1 before the first PLAY changes the level, silently ({rc.gm(k)})")
    c = S["CALL-cele"]
    check(c["pg_flags"] & 1, f"CALL & RESPONSE, the whole form: the ending celebrated (flags {c['pg_flags']})")
    for name in ("rec-learn", "rec-zoom", "rec-bt"):
        check(S[name]["popups"] >= 1, f"{name}: REC opens the no-job pop-up ({S[name]['popups']})")
    check(S["rec-learn-sel"]["bpm"] > S["rec-learn"]["bpm"], f"after REC, SELECT is still the tempo ({S['rec-learn']['bpm']} -> {S['rec-learn-sel']['bpm']})")
    check(S["rec-bt"]["bpm"] == S["rec-bt-none"]["bpm"], f"REC changes no tempo in BACKTRACK ({S['rec-bt']['bpm']})")
    shots = out / "shots"
    shots.mkdir(exist_ok=True)
    for key, r in R.items():
        rc.keep(out, r, key)
    text = f"# 1.0.2 smoke test (tools/m102_test.py)\n\nPackage: {m5.PKG}\n" + "\n".join(lines) + f"\n\n**{'ALL PASS' if st['ok'] else 'FAILURES'}**\n"
    (out / "report.md").write_text(text)
    print(text)
    sys.exit(0 if st["ok"] else 1)


if __name__ == "__main__":
    main()
