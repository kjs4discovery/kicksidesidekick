#!/usr/bin/env python3
# m16_test.py -- Milestone M16: a SHORT emulator smoke run (D079, amended: run ONCE on the final package; no regression suites).
# The package boots (the splash show picked, the random seeds of 5 boots); every changed screen opens and runs about 5 s with no halt; the checks of
# docs/plan-M16.md Part 8: THE CIRCLE OF FIFTHS (each move, one wait answered right and one wrong, ALGO's one-note flash, a whole round), THE MAJOR/MINOR
# GAME (right, wrong, each level), MAKE IT SAD's switch at once with no pop-up, COMPING LAB's split lights, BASS LAB OCTAVE BOUNCE in a key that did not
# fit before, SIMPLE SYNTH's split box with the drums, the fuzz on E-GUITAR / EDS / POTATO (against 0.15.0's package), the CPU; screenshots of the new screens.
# Built on tools/m15_test.py's runner and stats. Never touches the FM-1.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/m16_test.py [--only m16p1,..] [--pkg PKG] [--out DIR]   -> DIR/report.md (default build/emu/m16)
import argparse
import math
import os
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import m5_test as m5                     # noqa: E402
import m8_test as m8                     # noqa: E402
import m11_test as m11                   # noqa: E402
import m12_test as m12                   # noqa: E402
import m14_test as m14                   # noqa: E402
import m15_test as m15                   # noqa: E402

V_PLAY, V_HELP, V_MODE, V_SYNTH, V_TLIST = 1, 2, 6, 7, 11
PH_HOOK, PH_AHA, PH_PLAY = 0, 2, 3
P = m5.press_raw
cpu, run_all, th_run, sy_run, key_bit = m14.cpu, m14.run_all, m14.th_run, m14.sy_run, m15.key_bit
K1, K2, K3, K4, PRE, SEL, ALGO = m14.K1, m14.K2, m14.K3, m14.K4, m14.PRE, m14.SEL, m14.ALGO
m14.ROW.update({"CIRCLE": 3, "GAME": 4, "COMP": 5})          # M16's list: BASS, CALL, SAD, CIRCLE, GAME, COMP
SHOTS = ROOT / "docs/step-M16"
OLD_PKG = ROOT / "build/step-M15/fm1acc-0.15.0-m15.fwsc"
SPLASH = ("up then down", "down then up", "sparkle", "middle out and back", "ends in and out", "chase", "rain", "C chord climbing", "wave")
EXTRA16 = ("rnd_seed", "cf", "cf_note", "game", "viz", "cr_riffs", "key_bridges", "bass_fit")
T = 6400                                                     # PLAY on a nugget (after any knob at 5650: a knob's load takes a moment)

# --------------------------------------------------------------------------------------------- stats: M16's words after M15's
_prev = m5.stats


def stats16(ram):
    s = _prev(ram)
    if s is None or "nlog" not in s:
        return s
    i = ram.find(b"PLST")
    while i >= 0 and struct.unpack_from("<I", ram, i + 4)[0] not in (3, 4):
        i = ram.find(b"PLST", i + 1)
    base = i + m5.STATS.size + m5.STATS4.size + 128 + (18 + 14) * 4
    at = base + 4 * len(m12.m104.m10.M10_FIELDS) + sum(n for _, n in m12.m104.m10.M10_STRINGS) + 48 + 64 + 48 + 4 * len(m12.m104.M104_FIELDS)
    at += 4 * 9 + 4 * len(m12.PG_FIELDS) + sum(n for _, n in m12.PG_STRINGS) + 4 * len(m12.PG_PLAYER) + 4 * m12.NLOG + 4 * len(m15.EXTRA)
    if at + 4 * len(EXTRA16) <= len(ram):
        s.update(zip(EXTRA16, struct.unpack_from(f"<{len(EXTRA16)}I", ram, at)))
    return s


m5.stats = stats16


def shot(r, name):
    SHOTS.mkdir(parents=True, exist_ok=True)
    shutil.copy(m5.OUT / f"{r['name']}.png", SHOTS / f"{name}.png")
    return f"{name}.png"


def key(ms, n, dur=150):
    return [f"{ms}:{n}", f"{ms + dur}:{n}^"]


def cf(s):
    v = s["cf"]
    return {"c": v & 15, "move": v >> 4 & 15, "wait": v >> 8 & 1, "want": v >> 9 & 15, "right": v >> 16 & 255, "wrong": v >> 24}


def gm(s):
    v = s["game"]
    return {"minor": v & 1, "level": v >> 1 & 3, "state": v >> 3 & 3, "root": v >> 8 & 255, "right": v >> 16 & 255, "wrong": v >> 24}


def rms(r, t0, t1):
    n = len(r["left"]) / r["ms"]
    a = r["left"][int(t0 * n):int(t1 * n)]
    return math.sqrt(sum(x * x for x in a) / max(1, len(a)))


# --------------------------------------------------------------------------------------------- part 1: boot, THEORY's changes
def test_m16p1(rep):
    lines, st, check = m5.checker("M16 part 1: the boot; the changed THEORY and SONG LEARN screens")
    boot = lambda name, ms: m5.run(name, ms, [], mode=None, flash=m8.bt_flash())          # noqa: E731
    jobs = {"boot-show": lambda: boot("m16p1-boot-show", 1000), "boot-after": lambda: boot("m16p1-boot-after", 2600)}
    for i in range(5):
        jobs[f"seed{i}"] = (lambda i: lambda: boot(f"m16p1-seed{i}", 2600))(i)
    jobs.update({
        "list": lambda: m5.run("m16p1-list", 5600, ["4050:e0:2", "4200:PLAY", "4260:PLAY^"], mode=None, flash=m8.bt_flash()),
        "bass-w1": lambda: th_run("m16p1-bass-w1", 5800, "BASS", []),
        "bass-w2": lambda: th_run("m16p1-bass-w2", 7000, "BASS", P(5800, "PLAY")),
        "call-w": lambda: th_run("m16p1-call-w", 5800, "CALL", []),
        "comp-w": lambda: th_run("m16p1-comp-w", 5800, "COMP", []),
        "bass-listen": lambda: th_run("m16p1-bass-listen", 11000, "BASS", P(5800, "PLAY") + P(T, "PLAY")),
        "call-play": lambda: th_run("m16p1-call-play", 12000, "CALL", [f"5650:{SEL}:60"] + P(T, "PLAY")),
        "learn-pause": lambda: m5.run("m16p1-learn-pause", 10500, m5.open_song(0) + P(7000, "PLAY") + P(9500, "PLAY"), flash=m8.bt_flash()),
    })
    ends = (10000, 10350, 10700, 11050)
    for e in ends:
        # BASS LAB, OCTAVE BOUNCE, ALGO -2 (a key whose bounce did not fit the keys before M16)
        jobs[f"oct{e}"] = (lambda e: lambda: th_run(f"m16p1-oct{e}", e, "BASS", [f"5650:{K2}:3", f"5800:{ALGO}:-2"] + P(T + 600, "PLAY")))(e)
        jobs[f"comp{e}"] = (lambda e: lambda: th_run(f"m16p1-comp{e}", e, "COMP", P(T, "PLAY")))(e)
    for d, tm in (("before", 9990), ("after", 10200)):
        jobs[f"sad-{d}"] = (lambda tm, d: lambda: th_run(f"m16p1-sad-{d}", tm, "SAD", P(T, "PLAY") + [f"10000:{K2}:1"]))(tm, d)
    R = run_all(jobs, 5)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} runs: no halt")
    seq = S["boot-show"]["splash_seq"]
    check(S["boot-show"]["lit_keys"] != 0 and S["boot-after"]["lit_keys"] == 0 and seq in range(9),
          f"boot: the splash show on at 1.0 s, dark at 2.6 s; sequence picked {seq} ({SPLASH[seq % 9]})")
    seeds = [(S[f"seed{i}"]["rnd_seed"], S[f"seed{i}"]["splash_seq"]) for i in range(5)]
    check(True, "the first 5 seeds of 5 emulator boots (identical inputs): " + ", ".join(f"{a:#010x} (show {b})" for a, b in seeds) +
          (" - all the same: the emulator is deterministic (same RAM, timer and pot every boot)" if len(set(seeds)) == 1 else f" - {len(set(seeds))} different"))
    check(S["list"]["ui_view"] == V_TLIST, "THEORY PLAYGROUND's list (7 rows) opens")
    for k, nug in (("bass-w1", 0), ("bass-w2", 0), ("call-w", 2), ("comp-w", 3)):
        check(S[k]["pg_phase"] == PH_HOOK and S[k]["pg_nugget"] == nug, f"{k}: the welcome screen (phase {S[k]['pg_phase']})")
    check(S["bass-listen"]["pg_phase"] == PH_PLAY and S["bass-listen"]["blocks"] > 300, "BASS LAB: LISTEN runs 5 s after both welcome pages")
    cr = S["call-play"]["cr_riffs"]
    check(S["call-play"]["bt_sound"] == 2 and (cr & 255) != (cr >> 8 & 255) and (cr & 255) < 12 and (cr >> 8 & 255) < 12,
          f"CALL & RESPONSE: E-SITAR (stock {S['call-play']['bt_sound']}), chorus 1's riffs R{(cr & 255) + 1} and R{(cr >> 8 & 255) + 1}")
    lg = S["learn-pause"]["legend_now"]
    check("PLAY resume" in lg, f"SONG LEARN paused: the hint row says PLAY resume ({lg!r})")
    bad, texts, anylit = [], [], 0
    for e in ends:
        s = S[f"oct{e}"]
        o, lo, hi, out = (s["bass_fit"] & 255) - 8, s["bass_fit"] >> 8 & 255, s["bass_fit"] >> 16 & 255, s["bass_fit"] >> 24
        notes = [x[1] for x in s["nlog"] if x[2] == 1][-8:]
        onkeys = all(53 + 12 * o <= n <= 79 + 12 * o for n in notes)
        allowed = 0
        for n in notes:
            allowed |= key_bit(n, o)
        anylit += s["lit_keys"] != 0
        texts.append(f"{s['lit_keys']:#x} (octave {o}, loop {lo}..{hi}, outside {out})")
        if out or not onkeys or s["lit_keys"] & ~allowed:
            bad.append(e)
    check(not bad and anylit and S[f"oct{ends[0]}"]["bt_style"] == 13,
          f"BASS LAB OCTAVE BOUNCE, key -2 (style {S[f'oct{ends[0]}']['bt_style']}, key {S[f'oct{ends[0]}']['bt_key']}): every bass note on the 27 keys, the lit key its own, no fold: " + "; ".join(texts))
    low, up = 0xFFF, 0x7FFF000
    cs = [(S[f"comp{e}"]["lit_keys"], S[f"comp{e}"]["mid_keys"]) for e in ends]
    check(all(not (a & ~low) and not (b & ~up) for a, b in cs) and any(a for a, _ in cs) and any(b for _, b in cs),
          "COMPING LAB, LIGHTS BOTH: the bass on the lowest 12 keys, the harmony on the upper 15: " + ", ".join(f"{a:#x}/{b:#x}" for a, b in cs))
    a, b = S["sad-before"], S["sad-after"]
    check(a["pg_mood"] == 0 and b["pg_mood"] == 1 and b["vp_count"] == a["vp_count"] == 0,
          f"MAKE IT SAD: K2 mid-bar switches at once (mood {a['pg_mood']} -> {b['pg_mood']} 200 ms later), no pop-up ({b['vp_count']})")
    names = [shot(R["boot-show"], "splash"), shot(R["list"], "theory-list"), shot(R["bass-w1"], "bass-welcome-1"), shot(R["bass-w2"], "bass-welcome-2"),
             shot(R["call-w"], "call-welcome"), shot(R["comp-w"], "comp-welcome"), shot(R["bass-listen"], "bass-listen"), shot(R["call-play"], "call-play"),
             shot(R[f"comp{ends[-1]}"], "comp-split"), shot(R["sad-after"], "sad-minor"), shot(R[f"oct{ends[-1]}"], "bass-octave-bounce")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- part 2: the two new nuggets
def test_m16p2(rep):
    lines, st, check = m5.checker("M16 part 2: THE CIRCLE OF FIFTHS and THE MAJOR/MINOR GAME")
    go = P(T, "PLAY")
    ride = [f"5650:{K2}:2"] + go
    home = ride + key(11900, "A4") + key(14800, "D4") + key(17700, "G3") + key(20600, "C4")
    jobs = {
        "c-welcome": lambda: th_run("m16p2-c-welcome", 5800, "CIRCLE", []),
        "c-one": lambda: th_run("m16p2-c-one", 11700, "CIRCLE", [f"5500:{SEL}:60"] + P(5800, "PLAY") + [f"11000:{ALGO}:1"]),
        "c-chords": lambda: th_run("m16p2-c-chords", 12600, "CIRCLE", [f"5650:{K2}:1"] + go),
        "c-wait": lambda: th_run("m16p2-c-wait", 12100, "CIRCLE", ride),
        "c-right": lambda: th_run("m16p2-c-right", 12500, "CIRCLE", ride + key(11900, "A4")),
        "c-wrong": lambda: th_run("m16p2-c-wrong", 12500, "CIRCLE", ride + key(11900, "C4")),
        "c-home": lambda: th_run("m16p2-c-home", 21400, "CIRCLE", home),
        "c-far": lambda: th_run("m16p2-c-far", 20400, "CIRCLE", [f"5650:{K2}:3", f"5700:{K3}:2"] + go),
        "c-chordl": lambda: th_run("m16p2-c-chordl", 11000, "CIRCLE", [f"5650:{K4}:1"] + go),
        "c-info": lambda: th_run("m16p2-c-info", 9000, "CIRCLE", go + P(8000, "GLO")),
        "c-k1": lambda: th_run("m16p2-c-k1", 7400, "CIRCLE", go + [f"7000:{K1}:1"]),
        "g-welcome": lambda: th_run("m16p2-g-welcome", 5800, "GAME", []),
        "g-easy": lambda: th_run("m16p2-g-easy", 7200, "GAME", go),
        "g-medium": lambda: th_run("m16p2-g-medium", 11000, "GAME", go + [f"6700:{K3}:1"]),
        "g-hard": lambda: th_run("m16p2-g-hard", 12000, "GAME", go + [f"6700:{K3}:2"]),
        "g-info": lambda: th_run("m16p2-g-info", 9000, "GAME", go + P(8000, "GLO")),
        "g-k1": lambda: th_run("m16p2-g-k1", 7400, "GAME", go + [f"7000:{K1}:1"]),
    }
    R = run_all(jobs, 5)
    S = {k: v["stats"] for k, v in R.items()}
    # the game's answers: which side is right is read from the first run (the emulator repeats the draw)
    minor = gm(S["g-easy"])["minor"]
    good, badk = ("C5", "F3") if minor else ("F3", "C5")
    more = run_all({
        "g-right": lambda: th_run("m16p2-g-right", 7600, "GAME", go + key(7200, good)),
        "g-next": lambda: th_run("m16p2-g-next", 11200, "GAME", go + key(7200, good)),
        "g-wrong": lambda: th_run("m16p2-g-wrong", 7800, "GAME", go + key(7200, badk)),
        "g-again": lambda: th_run("m16p2-g-again", 9900, "GAME", go + key(7200, badk)),
    }, 4)
    R.update(more)
    S.update({k: v["stats"] for k, v in more.items()})
    check(all(not r["halt"] for r in R.values()), f"{len(R)} runs: no halt")
    check(S["c-welcome"]["pg_phase"] == PH_HOOK and S["c-welcome"]["pg_nugget"] == 4, "THE CIRCLE OF FIFTHS: its welcome screen")
    one = S["c-one"]
    check(cf(one)["c"] == 1 and one["cf_note"] == 6 and "F -> F#" in one["pg_do"],
          f"move 1: ALGO one notch: position {cf(one)['c']} (G), the new note pc {one['cf_note']} (F#), banner {one['pg_do']!r}")
    check(cf(S["c-chords"])["move"] == 1 and S["c-chords"]["blocks"] > 500 and S["c-chords"]["lit_keys"], "move 2: YOUR CHORDS plays, the scale lit")
    w, ri, wr, hm = cf(S["c-wait"]), cf(S["c-right"]), cf(S["c-wrong"]), cf(S["c-home"])
    check(w["move"] == 2 and w["wait"] == 1 and w["want"] == 9, f"move 3: the band stops before vi and waits for A (waiting {w['wait']}, wants pc {w['want']})")
    check(ri["right"] == 1 and ri["wait"] == 0 and S["c-right"]["blocks"] > S["c-wait"]["blocks"], f"move 3: A: right, the band goes on (right {ri['right']}, waiting {ri['wait']})")
    check(wr["wrong"] == 1 and wr["wait"] == 1 and wr["right"] == 0, f"move 3: C: wrong, still waiting (wrong {wr['wrong']}, waiting {wr['wait']})")
    check(hm["right"] == 4 and S["c-home"]["pg_phase"] == PH_AHA, f"move 3: A D G C: home ({hm['right']} right), the celebration (phase {S['c-home']['pg_phase']})")
    far = cf(S["c-far"])
    check(far["move"] == 3 and far["c"] == 3 and "3 notches" in S["c-far"]["pg_do"], f"move 4: 3 notches: after 4 bars position {far['c']} (A), banner {S['c-far']['pg_do']!r}")
    check(S["c-chordl"]["blocks"] > 300, f"K4 CHORD lights: {S['c-chordl']['lit_keys']:#x}")
    check(S["c-info"]["ui_view"] == V_HELP and S["g-info"]["ui_view"] == V_HELP, "GLO: the info windows of both nuggets")
    check(S["c-k1"]["popups"] >= 1 and S["g-k1"]["popups"] >= 1, "an unused knob (K1): the standard pop-up in both")
    check(S["g-welcome"]["pg_phase"] == PH_HOOK and S["g-welcome"]["pg_nugget"] == 5, "THE MAJOR/MINOR GAME: its welcome screen")
    e = S["g-easy"]
    check(gm(e)["level"] == 0 and e["mid_keys"] == 0x7FFFFFF and rms(R["g-easy"], 6600, 7200) > 100,
          f"EASY: a {'minor' if minor else 'major'} triad sounds (rms {rms(R['g-easy'], 6600, 7200):.0f}), both halves lit at the middle level")
    check(gm(S["g-medium"])["level"] == 1 and rms(R["g-medium"], 7000, 10500) > 100, f"MEDIUM: the progression sounds (rms {rms(R['g-medium'], 7000, 10500):.0f})")
    check(gm(S["g-hard"])["level"] == 2 and S["g-hard"]["blocks"] > 300, f"HARD: a song's first bars play ({'minor' if gm(S['g-hard'])['minor'] else 'major'}, mood {S['g-hard']['pg_mood']})")
    check(gm(S["g-right"])["right"] == 1 and S["g-right"]["pg_phase"] == PH_AHA, f"a right answer ({good}): fireworks and 'Good job!' (the screenshot)")
    check(gm(S["g-next"])["state"] == 0 and S["g-next"]["pg_phase"] == PH_PLAY, "about 3 s later: the next round")
    check(gm(S["g-wrong"])["wrong"] == 1 and "Incorrect" in S["g-wrong"]["pg_do"], f"a wrong answer ({badk}): {S['g-wrong']['pg_do']!r}")
    ag = gm(S["g-again"])
    check(ag["state"] == 0 and ag["minor"] == minor and ag["root"] == gm(e)["root"] and rms(R["g-again"], 9300, 9900) > 100,
          f"2 s later the same example replays (same key and mode, rms {rms(R['g-again'], 9300, 9900):.0f})")
    names = [shot(R[k], n) for k, n in (("c-welcome", "circle-welcome"), ("c-one", "circle-one-note"), ("c-chords", "circle-your-chords"), ("c-wait", "circle-ride-wait"),
                                        ("c-home", "circle-home"), ("c-far", "circle-near-and-far"), ("c-info", "circle-info"), ("g-welcome", "game-welcome"),
                                        ("g-easy", "game-easy"), ("g-right", "game-good-job"), ("g-wrong", "game-incorrect"), ("g-hard", "game-hard"))]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- part 3: SIMPLE SYNTH and the fuzz
def test_m16p3(rep):
    lines, st, check = m5.checker("M16 part 3: SIMPLE SYNTH: the views, the drum strip, the fuzz")
    notes = ["6200:C4", "6300:E4", "6400:G4", "6500:C5", "7800:G4^", "7900:C5^", "8000:A3", "8080:D5", "8160:G3"]
    scl = lambda v: [e for i in range(v) for e in P(4500 + 200 * i, "SCL")]            # noqa: E731
    NAMES = ("waveform", "eq", "voices", "stereo-xy", "synthwave", "fireworks", "off")
    jobs = {}
    for v in range(7):
        jobs[f"dr{v}"] = (lambda v: lambda: sy_run(f"m16p3-dr{v}", 9500, scl(v) + P(5900, "PLAY") + notes))(v)
    jobs["nodr"] = lambda: sy_run("m16p3-nodr", 9500, scl(4) + notes)
    jobs["cycle"] = lambda: sy_run("m16p3-cycle", 6600, scl(7))
    # the fuzz: E-GUITAR (preset 2, FUZZ as stored), EDS (6) and POTATO (5) with FUZZ turned to the top (FX page 3, K4); this package and 0.15.0's
    fuzz = {"E-GUITAR": (1, False), "EDS": (5, True), "POTATO": (4, True)}
    old_flash = m5.OUT / "flash" / "empty-old.bin"          # (0.15.0 needs a flash image of its own: the emulator boots the app a flash image holds)
    if OLD_PKG.exists():
        old_flash.unlink(missing_ok=True)
        subprocess.run([str(m5.EMU), "--fwsc", str(OLD_PKG), "--flash", str(old_flash), "--bench", "1500"], env={**os.environ, "FM1_BENCH_NOKEYS": "1"},
                       capture_output=True, check=True)
    for nm, (k, up) in fuzz.items():
        ev = [f"4500:{PRE}:{k}"] + ((P(4800, "FX") + P(5000, "FX") + P(5200, "FX") + [f"5400:{K4}:127"] + P(5600, "HOME")) if up else []) + key(7000, "A3", 1000)           # (the keys are F3..G5)
        jobs[f"fz-{nm}"] = (lambda ev, nm: lambda: sy_run(f"m16p3-fz-{nm}", 8400, ev))(ev, nm)
        if OLD_PKG.exists():
            jobs[f"fzold-{nm}"] = (lambda ev, nm: lambda: m5.run(f"m16p3-fzold-{nm}", 8400, ["4050:e0:3", "4200:PLAY", "4260:PLAY^"] + ev, mode=None,
                                                                     flash=old_flash, pkg=OLD_PKG))(ev, nm)
    R = run_all(jobs, 4)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} SIMPLE SYNTH runs: no halt")
    split = [(S[f"dr{v}"]["viz"] & 255, S[f"dr{v}"]["viz"] >> 8 & 255) for v in range(7)]
    check(all(h < 100 and mask for h, mask in split), "drums on: the box splits in every view and with the view OFF (view height, instruments): " + ", ".join(f"{h}/{m:#04x}" for h, m in split))
    check(S["nodr"]["viz"] & 255 == 100 and S["nodr"]["viz"] >> 8 & 255 == 0, f"drums off: the whole box is the view (height {S['nodr']['viz'] & 255})")
    check(S["cycle"]["scl_kind"] == 1 and S["cycle"]["viz"] & 255 == 100, "SCL seven times is back at the first view: RIPPLES is gone")
    for nm in fuzz:
        out = []
        for tag, k in (("0.16.0", f"fz-{nm}"), ("0.15.0", f"fzold-{nm}")):
            if k not in R:
                continue
            r = R[k]
            n = len(r["left"]) / r["ms"]
            a = int(7000 * n)
            while a < len(r["left"]) - 1 and abs(r["left"][a]) < 40:
                a += 1
            first = max(abs(x) for x in r["left"][a:a + int(5 * n) + 1])
            steady = max(abs(x) for x in r["left"][a + int(300 * n):a + int(900 * n)])
            out.append((tag, first, steady, rms(r, 7300, 7900)))
        txt = "; ".join(f"{t}: first 5 ms peak {f}, steady peak {s} ({f / max(1, s):.2f} x), rms {m:.0f}" for t, f, s, m in out)
        check(out[0][1] < 2.2 * out[0][2] and out[0][3] > 50, f"fuzz, {nm}: {txt}")
    names = [shot(R[f"dr{v}"], f"synth-split-{n}") for v, n in enumerate(NAMES)] + [shot(R["nodr"], "synth-synthwave")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- part 4: the CPU
def test_m16p4(rep):
    lines, st, check = m5.checker("M16 part 4: the CPU worst cases (limit 60 %)")
    chord8 = ["F3", "G3", "A3", "C4", "D4", "E4", "F4", "A4"]
    on = lambda t, ks: [f"{t}:{k}" for k in ks]            # noqa: E731
    off = lambda t, ks: [f"{t}:{k}^" for k in ks]          # noqa: E731
    fx = (P(4500, "FX") + [f"4600:{K2}:30", f"4610:{K4}:20"] + P(4700, "FX") + [f"4800:{K3}:30", f"4810:{K4}:20"] + P(4900, "FX") + [f"5000:{K3}:30", f"5010:{K4}:127"] +
          P(5100, "FX") + [f"5200:{K3}:30"] + P(5300, "LFO") + [f"5400:{K2}:30", f"5480:{K2}:30", f"5410:{K3}:4", f"5420:{K4}:20", f"5430:{K1}:70"])
    sw = fx + P(5600, "HOME") + [e for i in range(4) for e in P(5750 + 180 * i, "SCL")] + P(6550, "PLAY") + on(6800, chord8) + off(9500, chord8) + on(10000, chord8) + off(13000, chord8)
    jobs = {
        "synthwave+drums+8 voices+FX": lambda: sy_run("m16p4-synth", 14000, sw),
        "circle POP MEDIUM": lambda: th_run("m16p4-circle", 16000, "CIRCLE", P(T, "PLAY")),
    }
    R = run_all(jobs, 2)
    worst = {k: cpu(r) for k, r in R.items()}
    check(all(not r["halt"] for r in R.values()) and all(v <= 0.6 for v in worst.values()), "CPU: " + ", ".join(f"{k} {v * 100:.0f} %" for k, v in worst.items()))
    check(R["synthwave+drums+8 voices+FX"]["stats"]["viz"] & 255 < 100, "(the SIMPLE SYNTH run had the split box)")
    shot(R["synthwave+drums+8 voices+FX"], "synth-worst-case")
    rep += lines
    return st["ok"]


PARTS = {"m16p1": test_m16p1, "m16p2": test_m16p2, "m16p3": test_m16p3, "m16p4": test_m16p4}


def main():
    import time
    ap = argparse.ArgumentParser()
    ap.add_argument("--only")
    ap.add_argument("--pkg")
    ap.add_argument("--out")
    a = ap.parse_args()
    m5.OUT = Path(a.out).resolve() if a.out else ROOT / "build/emu/m16"
    if a.pkg:
        m5.PKG = Path(a.pkg).resolve()
    m5.OUT.mkdir(parents=True, exist_ok=True)
    only = set(a.only.split(",")) if a.only else set(PARTS)
    m5.songs()
    m5.prepare_flash()
    m11.blank_flash()
    m8.bt_flash()                        # (once, before the parallel runs)
    reports, results, times = {}, {}, {}
    t0 = time.time()
    for k, fn in PARTS.items():
        if k in only:
            reports[k] = []
            t = time.time()
            try:
                results[k] = fn(reports[k])
            except Exception:            # (a part that breaks is a failure in the report; the others still run)
                import traceback
                reports[k] += [f"\n## {k}\n", "- FAIL: the test itself broke:\n```\n" + traceback.format_exc() + "```"]
                results[k] = False
            times[k] = time.time() - t
    sha = subprocess.run(["sha256sum", str(m5.PKG)], capture_output=True, text=True).stdout.split()[0]
    text = [f"# M16 emulator tests (a short smoke run: D079, amended)\n\nPackage: {m5.PKG}, sha256 {sha}\n"]
    for k in sorted(reports):
        text += reports[k]
    text.append(f"\n**{'ALL PASS' if all(results.values()) else 'FAILURES: ' + ', '.join(k for k, v in results.items() if not v)}**\n")
    (m5.OUT / "report.md").write_text("\n".join(text))
    (m5.OUT / "times.txt").write_text("".join(f"{k}: {v:.0f} s\n" for k, v in sorted(times.items())) + f"total: {time.time() - t0:.0f} s\n")
    print("\n".join(text))
    sys.exit(0 if all(results.values()) else 1)


if __name__ == "__main__":
    main()
