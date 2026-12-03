#!/usr/bin/env python3
# m18_test.py -- Milestone M18: a SHORT emulator smoke run (D079, amended: run ONCE on the final package; no regression suites).
# docs/plan-M18.md Part 7: Part 1 (the built-in list as 0.17.0's, backtracks 1, 20 and 42 played, CALL & RESPONSE); Part 2 (no knob leaks, welcome screens,
# SYNTH's octave lights, the grid's count); the game; the circle; BASS LAB (stopped, the banner, the hit lights, a boogie bar); CALL & RESPONSE, MAKE IT SAD,
# the chime; the CPU; screenshots. Built on tools/m17_test.py's runner. Never touches the FM-1.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/m18_test.py [--only p1,..] [--pkg PKG] [--old PKG] [--out DIR]   -> DIR/report.md (default build/emu/m18)
import argparse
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
import m16_test as m16                   # noqa: E402
import m17_test as m17                   # noqa: E402

V_PLAY, V_HELP, V_MODE, V_SYNTH, V_TLIST, V_SETUP = 1, 2, 6, 7, 11, 9
PH_HOOK, PH_AHA, PH_PLAY = 0, 2, 3
B_ARP, B_OCTDN, B_OCTUP = 8, 12, 13
P = m5.press_raw
cpu, run_all, th_run, sy_run, key = m14.cpu, m14.run_all, m14.th_run, m14.sy_run, m16.key
rms = m16.rms
K1, K2, K3, K4, PRE, SEL, ALGO = m14.K1, m14.K2, m14.K3, m14.K4, m14.PRE, m14.SEL, m14.ALGO
m14.ROW.update({"CIRCLE": 3, "GAME": 4, "COMP": 5})
SHOTS = ROOT / "docs/step-M18"
OLD = ROOT / "build/step-M17/fm1acc-0.17.0.fwsc"
T = 6400
EXTRA18 = ("hit_green", "hit_red", "chimes", "hit_due", "hit_due_ms", "hit_seen_ms")

_prev = m5.stats                         # (m17's)


def stats18(ram):
    s = _prev(ram)
    if s is None or "spark" not in s:
        return s
    i = ram.find(b"PLST")
    while i >= 0 and struct.unpack_from("<I", ram, i + 4)[0] not in (3, 4):
        i = ram.find(b"PLST", i + 1)
    at = i + m5.STATS.size + m5.STATS4.size + 128 + (18 + 14) * 4
    at += 4 * len(m12.m104.m10.M10_FIELDS) + sum(n for _, n in m12.m104.m10.M10_STRINGS) + 48 + 64 + 48 + 4 * len(m12.m104.M104_FIELDS)
    at += 4 * 9 + 4 * len(m12.PG_FIELDS) + sum(n for _, n in m12.PG_STRINGS) + 4 * len(m12.PG_PLAYER) + 4 * m12.NLOG + 4 * len(m15.EXTRA)
    at += 4 * len(m16.EXTRA16) + 4 * len(m17.EXTRA17)
    if at + 4 * len(EXTRA18) <= len(ram):
        s.update(zip(EXTRA18, struct.unpack_from(f"<{len(EXTRA18)}I", ram, at)))
    return s


m5.stats = stats18


def shot(r, name):
    SHOTS.mkdir(parents=True, exist_ok=True)
    shutil.copy(m5.OUT / f"{r['name']}.png", SHOTS / f"{name}.png")
    return f"{name}.png"


def cf(s):
    v, w = s["cf"], s["cf_note"]
    return {"k": v & 255, "ch": v >> 8 & 15, "playing": v >> 12 & 1, "land": v >> 16 & 15, "jump": (v >> 20 & 15) - 8, "blink": w & 255,
            "step": (w >> 8 & 255) - 1, "from": w >> 16 & 255}


def gm(s):
    v, w = s["game"], s["game_ex"]
    i = w & 0xFFFF
    return {"minor": v & 1, "level": v >> 1 & 7, "state": v >> 4 & 3, "right": v >> 16 & 255, "wrong": v >> 24, "id": i, "root": i & 15, "of": i >> 8 & 7,
            "inv": i >> 11 & 3, "pat": i >> 13, "notes": w >> 16 & 255}


def lit(keys):
    return [53 + k for k in range(27) if keys >> k & 1]


def blank(name, ms, sc, pkg=None):
    """a run on a blank chip (an empty song store: the built-in library alone)"""
    return m5.run(name, ms, sc, mode=None, flash=None, pkg=pkg)


# --------------------------------------------------------------------------------------------- Part 1: the generated backtracks
def test_p1(rep):
    lines, st, check = m5.checker("Part 1: the built-in backtracks generated (against 0.17.0's stored ones)")
    jobs = {}
    for n in range(1, 43):
        sc = m8.BT + ([f"4700:{K1}:{n - 1}"] if n > 1 else [])
        jobs[f"new{n}"] = (lambda n, sc: lambda: blank(f"p1-new{n}", 5600, sc))(n, sc)
        jobs[f"old{n}"] = (lambda n, sc: lambda: blank(f"p1-old{n}", 5600, sc, pkg=OLD))(n, sc)
    learn = ["4050:PLAY", "4110:PLAY^"]
    jobs["songs-new"] = lambda: blank("p1-songs-new", 5600, learn)
    jobs["songs-old"] = lambda: blank("p1-songs-old", 5600, learn, pkg=OLD)
    for n in (1, 20, 42):
        sc = m8.BT + ([f"4700:{K1}:{n - 1}"] if n > 1 else []) + P(5400, "PLAY")
        jobs[f"play{n}"] = (lambda n, sc: lambda: blank(f"p1-play{n}", 11000, sc))(n, sc)
    R = run_all(jobs, 6)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} runs: no halt")
    s = S["new1"]
    check(s["builtins"] == 57 and s["bt_n"] == 42 and S["songs-new"]["list_n"] == S["songs-old"]["list_n"],
          f"a blank store: {s['builtins']} built-ins, {s['bt_n']} backtracks, {S['songs-new']['list_n']} songs")
    diff = [n for n in range(1, 43) if R[f"new{n}"]["lcd"].tobytes() != R[f"old{n}"]["lcd"].tobytes()]
    check(not diff, f"BACKTRACK's 42 setup screens, K1 through the list: identical to 0.17.0's (name, numerals, number, key): differing {diff}")
    check(R["songs-new"]["lcd"].tobytes() == R["songs-old"]["lcd"].tobytes(), "SONG LEARN's first screen: identical to 0.17.0's")
    for n in (1, 20, 42):
        r = R[f"play{n}"]
        check(r["stats"]["open_src"] == 2 and rms(r, 9000, 11000) > 100, f"backtrack {n}: a built-in (open_src {r['stats']['open_src']}), playing (rms {rms(r, 9000, 11000):.0f})")
    check(True, "screenshots: " + ", ".join([shot(R["new20"], "backtrack-20-setup"), shot(R["play42"], "backtrack-42-playing")]))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- Part 2: fixes everywhere
def test_p2(rep):
    lines, st, check = m5.checker("Part 2: knob turns, welcome screens, SYNTH's octave lights, the grid's count, mode texts")
    knobs = [f"5600:{K1}:5", f"5620:{K2}:5", f"5640:{K3}:20", f"5660:{K4}:20", f"5680:{PRE}:2"]
    settings = P(4800, "GLO") + P(5200, "GLO")
    out = P(6200, "GLO")
    R = run_all({
        "base": lambda: sy_run("p2-base", 7200, settings + out),
        "turned": lambda: sy_run("p2-turned", 7200, settings + knobs + out),
        "help": lambda: sy_run("p2-help", 7200, P(4800, "GLO") + knobs + P(6200, "SCL")),
        "set": lambda: sy_run("p2-set", 5900, settings + knobs),
        "octdn": lambda: sy_run("p2-octdn", 5600, P(4800, "OCTDN")),
        "octup": lambda: sy_run("p2-octup", 5600, P(4800, "OCTUP")),
        "mode": lambda: m5.run("p2-mode", 5000, [], mode=None, flash=m8.bt_flash()),
        "call-w": lambda: th_run("p2-call-w", 6600, "CALL", [f"5600:{K1}:3", f"5620:{K4}:3", f"5640:{ALGO}:2", "5700:C4", "5900:C4^"] + P(6000, "SEQ") + P(6100, "OCTUP")),
        "circle-w": lambda: th_run("p2-circle-w", 6600, "CIRCLE", [f"5600:{K1}:2", f"5620:{ALGO}:3"] + P(6000, "EDIT")),
        "bass-w": lambda: th_run("p2-bass-w", 6600, "BASS", P(5600, "EDIT") + [f"5700:{K2}:3"]),
        "bass": lambda: th_run("p2-bass", 10500, "BASS", P(5800, "PLAY") + P(T, "PLAY") + P(7000, "PLAY")),
        "comp": lambda: th_run("p2-comp", 10500, "COMP", P(T, "PLAY") + P(7000, "PLAY")),
    }, 5)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} runs: no halt")
    a, b = S["base"], S["turned"]
    check(a["fx_reverb"] == b["fx_reverb"] and a["synth_level"] == b["synth_level"] and a["preset_sel"] == b["preset_sel"] and b["popups"] == a["popups"] and b["ui_view"] == V_SYNTH,
          f"SYNTH settings with K1-K4 and PRESETS turned, then GLO: reverb {b['fx_reverb']} (untouched {a['fx_reverb']}), the same preset, no pop-up")
    check(S["help"]["fx_reverb"] == a["fx_reverb"] and S["help"]["preset_sel"] == a["preset_sel"], "SYNTH help with the knobs turned, then back: nothing changed")
    check(S["octdn"]["btn_lit"] >> B_OCTDN & 1 and not S["octdn"]["btn_lit"] >> B_OCTUP & 1 and S["octup"]["btn_lit"] >> B_OCTUP & 1 and not S["base"]["btn_lit"] >> B_OCTDN & 3,
          f"SYNTH's octave lights: OCT- {S['octdn']['btn_lit']:#x}, OCT+ {S['octup']['btn_lit']:#x}, none at octave 0 ({S['base']['btn_lit']:#x})")
    for k in ("call-w", "circle-w", "bass-w"):
        s = S[k]
        check(s["pg_phase"] == PH_HOOK and s["popups"] == 0 and s["keys_octave"] in (0, 0xFFFFFFFF, -1),
              f"{k[:-2]}'s welcome screen: knobs, keys and other buttons do nothing (phase {s['pg_phase']}, pop-ups {s['popups']})")
    names = [shot(R[k], n) for k, n in (("mode", "mode-screen"), ("set", "synth-settings"), ("bass", "bass-lab-listen"), ("comp", "comping-lab"), ("bass-w", "bass-welcome"))]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- Part 3: THE MAJOR/MINOR GAME and the chime
def test_p3(rep):
    lines, st, check = m5.checker("Part 3: THE MAJOR/MINOR GAME; the Good job chime")
    go = P(T, "PLAY")
    jobs = {"welcome": lambda: th_run("p3-welcome", 5800, "GAME", []), "info": lambda: th_run("p3-info", 9000, "GAME", go + P(8000, "GLO"))}
    for n in range(8):
        jobs[f"l{n + 1}"] = (lambda n: lambda: th_run(f"p3-l{n + 1}", 7900, "GAME", go + ([f"7000:{K1}:{n}"] if n else [])))(n)
    jobs["past"] = lambda: th_run("p3-past", 8600, "GAME", go + [f"7000:{K1}:7", f"8000:{K1}:3"])
    R = run_all(jobs, 5)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), "no halt")
    check(S["welcome"]["pg_phase"] == PH_HOOK and S["info"]["ui_view"] == V_HELP, "the welcome screen and the info window")
    for n in range(8):
        g = gm(S[f"l{n + 1}"])
        loud = rms(R[f"l{n + 1}"], 7100, 7600)
        check(g["level"] == n and (n == 7 or g["of"] == n) and loud > 60,
              f"level {n + 1}: an example of level {g['of'] + 1}, {g['notes']} notes, root {g['root']}, {'minor' if g['minor'] else 'major'}, inv {g['inv']}, pattern {g['pat']} (rms {loud:.0f})")
    a, b = gm(S["l8"]), gm(S["past"])
    check(b["level"] == 7 and b["id"] == a["id"], f"K1 turned past the last level: no new round (id {a['id']:#x} = {b['id']:#x}), pop-ups {S['past']['popups']}")
    s = S["l1"]
    first = gm(s)
    good, bad = ("OCTUP", "OCTDN") if first["minor"] else ("OCTDN", "OCTUP")
    check(s["btn_lit"] >> B_OCTDN & 3 == 3 and s["lit_keys"] == 0 and s["mid_keys"] == 0 and s["keys_octave"] == 0, f"waiting: both OCT lit ({s['btn_lit']:#x}), the keys dark")
    M = run_all({
        "key": lambda: th_run("p3-key", 8000, "GAME", go + key(7200, "C4")),
        "right": lambda: th_run("p3-right", 8300, "GAME", go + P(7200, good)),
        "wrong": lambda: th_run("p3-wrong", 7900, "GAME", go + P(7200, bad)),
        "again": lambda: th_run("p3-again", 9900, "GAME", go + P(7200, bad)),
    }, 4)
    k, r, w, g = (M[x]["stats"] for x in ("key", "right", "wrong", "again"))
    check(gm(k)["state"] == 0 and gm(k)["right"] + gm(k)["wrong"] == 0, "a piano key: no answer")
    check(gm(r)["right"] == 1 and r["pg_phase"] == PH_AHA and r["chimes"] == 4 and r["keys_octave"] == 0 and not r["btn_lit"] >> B_OCTDN & 3,
          f"{good} (right): Good job, the chime's {r['chimes']} notes, both OCT dark, the keys' octave untouched")
    check(gm(w)["wrong"] == 1 and gm(w)["state"] == 2 and w["pg_cele"] == 0 and w["chimes"] == 0 and not w["btn_lit"] >> B_OCTDN & 3, f"{bad} (wrong): Incorrect, no chime, OCT dark")
    check(gm(g)["state"] == 0 and gm(g)["id"] == first["id"] and rms(M["again"], 9350, 9850) > 60, "2 s later the same example again")
    names = [shot(R[k], n) for k, n in (("welcome", "game-welcome"), ("l1", "game-level1"), ("l8", "game-level8"), ("info", "game-info"))]
    names += [shot(M["right"], "game-good-job"), shot(M["wrong"], "game-incorrect")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- Part 4: THE CIRCLE OF FIFTHS (100 BPM: an eighth 300 ms)
def test_p4(rep):
    lines, st, check = m5.checker("Part 4: THE CIRCLE OF FIFTHS")
    inside = P(5300, "PLAY") + P(5450, "PLAY")             # (past the welcome screen, stopped again: M18, knobs do nothing on it)
    pl = inside + P(6000, "PLAY")
    ch2 = inside + [f"5600:{K1}:1"]
    ch3 = inside + [f"5600:{K1}:2"]
    ch4 = inside + [f"5600:{K1}:3"]
    j = {
        "welcome": ([], 5200), "c1": (pl, 6600), "c1-ii": (pl, 6000 + 1200 + 500), "c1-last": (pl, 6000 + 6 * 1200 + 600), "c1-end": (pl, 16000),
        "c2": (ch2 + P(6000, "PLAY"), 7600), "c2-jump": (ch2 + P(6000, "PLAY"), 6000 + 4800 + 600),
        "c2-skip": (ch2 + [f"5800:{K2}:-1"], 6200), "c2-rel": (ch2 + [f"5800:{K3}:1", f"5900:{K2}:-1"], 6200), "c2-back": (ch2 + [f"5800:{K3}:1", f"5900:{K2}:-1", f"6000:{K3}:-1"], 6300),
        "c3": (ch3 + P(6000, "PLAY"), 7600), "c3-gap": (ch3 + P(6000, "PLAY"), 6000 + 20 * 300), "c3-minor": (ch3 + P(6000, "PLAY"), 6000 + 33 * 300),
        "c3-end": (ch3 + P(6000, "PLAY"), 6000 + 48 * 300),
        "c4-g": (ch4 + [f"5800:{K2}:1"], 7200), "c4-bm": (ch4 + [f"5800:{K2}:1", f"6200:{K3}:1"], 7400), "c4-f": (ch4 + [f"5800:{K2}:-1"], 7200),
        "c4-play": (ch4 + [f"5800:{K2}:1"] + P(7200, "PLAY"), 8600),
    }
    R = run_all({k: (lambda k, sc, ms: lambda: th_run(f"p4-{k}", ms, "CIRCLE", sc))(k, *v) for k, v in j.items()}, 5)
    S = {k: v["stats"] for k, v in R.items()}
    C = {k: cf(v) for k, v in S.items() if k != "welcome"}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} runs: no halt")
    one, two = lit(S["c1"]["lit_keys"]), lit(S["c1-ii"]["lit_keys"])
    check(one == [60, 64, 67] and C["c1-ii"]["step"] // 4 == 1 and two == [62, 65, 69], f"chapter 1: I {one}, 2 beats later ii {two} (voice led: root position here too)")
    check(C["c1-last"]["playing"] and C["c1-last"]["step"] // 4 == 6 and not C["c1-end"]["playing"], f"chapter 1: 7 chords of 2 beats, then it stops (chord {C['c1-last']['step'] // 4 + 1})")
    check(C["c2"]["jump"] == 1 and C["c2"]["land"] == 0 and C["c2-jump"]["k"] == 2 and C["c2-jump"]["from"] == 0, f"chapter 2: opens at +1 MAJOR; after 2 bars: G (key {C['c2-jump']['k']})")
    check(C["c2-skip"]["jump"] == -1, f"K2 -1 from +1 with MAJOR skips 0: {C['c2-skip']['jump']}")
    check(C["c2-rel"]["jump"] == 0 and C["c2-rel"]["land"] == 1 and C["c2-back"]["jump"] == 1, f"with RELATIVE MINOR 0 is allowed ({C['c2-rel']['jump']}); back to MAJOR: +1 ({C['c2-back']['jump']})")
    loud = {k: rms(R[k], R[k]["ms"] - 500, R[k]["ms"]) for k in ("c3", "c3-gap", "c3-minor", "c3-end")}
    check(C["c3"]["step"] < 16 and 16 <= C["c3-gap"]["step"] < 24 and 24 <= C["c3-minor"]["step"] < 40 and not C["c3-end"]["playing"] and loud["c3-gap"] < loud["c3"] / 3,
          f"chapter 3: major (eighth {C['c3']['step']}), a silent bar (eighth {C['c3-gap']['step']}, rms {loud['c3-gap']:.0f} against {loud['c3']:.0f}), minor ({C['c3-minor']['step']}), then stopped")
    oct_ = lambda k: lit(S[k]["lit_keys"] | S[k]["mid_keys"])   # noqa: E731
    check(C["c4-g"]["k"] == 2 and oct_("c4-g") == [55, 57, 59, 60, 62, 64, 66, 67], f"chapter 4: K2 +1: G, one octave of its scale {oct_('c4-g')}")
    check(C["c4-bm"]["k"] == 5 and oct_("c4-bm") == [59, 61, 62, 64, 66, 67, 69, 71], f"K3 +1 from G: B minor (key {C['c4-bm']['k']}) {oct_('c4-bm')}")
    check(C["c4-f"]["k"] == 22 and oct_("c4-f") == [53, 55, 57, 58, 60, 62, 64, 65], f"K2 -1: F (key {C['c4-f']['k']}) {oct_('c4-f')}")
    check(C["c4-play"]["playing"] and S["c4-play"]["lit_keys"], "chapter 4: PLAY plays the octave")
    names = [shot(R[k], n) for k, n in (("c1-ii", "circle-ch1"), ("c2", "circle-ch2"), ("c2-jump", "circle-ch2-jump"), ("c3-end", "circle-ch3-columns"),
                                        ("c4-g", "circle-ch4-sharp"), ("c4-f", "circle-ch4-flat"))]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- Part 5: BASS LAB (ROOTS, 72 BPM: roots on beats 1 and 3)
def test_p5(rep):
    lines, st, check = m5.checker("Part 5: BASS LAB: stopped, the banner, the hit lights, boogie")
    enter = P(5800, "PLAY") + P(T, "PLAY")
    yours = enter + [f"6900:{K4}:1"] + P(7300, "PLAY")
    R = run_all({
        "stopped": lambda: th_run("p5-stopped", 8000, "BASS", enter),
        "listen": lambda: th_run("p5-listen", 11500, "BASS", enter + P(7300, "PLAY")),
        "cal": lambda: th_run("p5-cal", 11600, "BASS", yours),
        "boogie": lambda: th_run("p5-boogie", 17000, "BASS", enter + [f"6700:{K2}:7"] + P(7300, "PLAY")),
    }, 4)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), "no halt")
    # (the labs do not write the pg_do stat: their banners are read in the screenshots bass-stopped / bass-listen-banner)
    check(S["stopped"]["pg_phase"] == PH_PLAY and rms(R["stopped"], 7000, 8000) < 30, f"PLAY from the welcome screen: the lab, stopped (rms {rms(R['stopped'], 7000, 8000):.0f})")
    check(rms(R["listen"], 10500, 11500) > 60, f"PLAY: the band (rms {rms(R['listen'], 10500, 11500):.0f})")
    c = S["cal"]
    t0, step = c["hit_due_ms"], 60000 * 2 / 72
    check(c["hit_due"] > 0 and 7300 < t0 < 11600, f"YOUR TURN: a due bass note heard at {t0} ms (tick {c['hit_due']})")
    while t0 - step > 10000:
        t0 -= step
    at = lambda i, off=0: int(round(t0 + i * step + off))     # noqa: E731
    end = lambda i, off: at(i, off) + 400                     # noqa: E731
    cases = {"on": [(1, 0)], "plus90": [(1, 90)], "minus90": [(1, -90)], "plus130": [(1, 130)], "minus130": [(1, -130)], "skip": [], "between": [(1, 0), (1, 800)]}
    H = run_all({n: (lambda n, ps: lambda: th_run(f"p5-{n}", at(1, 800) + 400, "BASS", yours + [e for i, o in ps for e in key(at(i, o), "C4", 80)]))(n, ps)
                 for n, ps in cases.items()}, 4)
    base = H["skip"]["stats"]                                  # (no press: every note before the end missed)
    G = {n: (H[n]["stats"]["hit_green"], H[n]["stats"]["hit_red"]) for n in cases}
    r0 = base["hit_red"]
    check(G["skip"][0] == 0 and r0 >= 1, f"no press: {r0} notes flash red, none green")
    for n in ("on", "plus90", "minus90"):
        check(G[n] == (1, r0 - 1), f"a press {n}: green; (green, red) = {G[n]}, without it {(0, r0)}")
    for n in ("plus130", "minus130"):
        check(G[n] == (0, r0 + 1), f"a press {n}: red, and the note still missed: {G[n]}")
    check(G["between"] == (1, r0), f"a press on the note and one between notes: {G['between']} (one more red than the on-time run)")
    lat = H["on"]["stats"]["hit_seen_ms"] - at(1)
    check(0 <= lat <= 40, f"the emulator's key delay (script time to judged): {lat} ms")
    flash = th_run("p5-flash", at(1, 40), "BASS", yours + key(at(1), "C4", 80))
    red = th_run("p5-flash-red", at(1, 440), "BASS", yours + key(at(1, 400), "C4", 80))
    nl = S["boogie"]
    bass = [(t, n) for t, n, layer in nl["nlog"] if layer == 1]
    bad, seen = [], 0
    for tick, note in bass:
        bar = tick // 1920
        if bar < 4:
            continue
        root, third = ((0, 4), (7, 4), (9, 3), (5, 4))[(bar - 4) % 4]
        seen += 1
        if (note - root) % 12 not in (0, third, 7, 9, 10):
            bad.append((bar, note))
    check(seen >= 8 and not bad, f"BOOGIE-WOOGIE over POP: {seen} bass notes, each 1 3 5 6 b7 of its chord (b3 over Am); wrong: {bad[:6]}")
    names = [shot(R["stopped"], "bass-stopped"), shot(R["listen"], "bass-listen-banner"), shot(flash, "bass-hit-green"), shot(red, "bass-hit-red"), shot(R["boogie"], "bass-boogie")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- Part 6: CALL & RESPONSE, MAKE IT SAD; the CPU
def test_p6(rep):
    lines, st, check = m5.checker("Part 6: CALL & RESPONSE, MAKE IT SAD; the CPU (limit 60 %)")
    chord8 = ["F3", "G3", "A3", "C4", "D4", "E4", "F4", "A4"]
    on = lambda t, ks: [f"{t}:{k}" for k in ks]            # noqa: E731
    off = lambda t, ks: [f"{t}:{k}^" for k in ks]          # noqa: E731
    fx = (P(4500, "FX") + [f"4600:{K2}:30", f"4610:{K4}:20"] + P(4700, "FX") + [f"4800:{K3}:30", f"4810:{K4}:20"] + P(4900, "FX") + [f"5000:{K3}:30", f"5010:{K4}:127"] +
          P(5100, "FX") + [f"5200:{K3}:30"] + P(5300, "LFO") + [f"5400:{K2}:30", f"5480:{K2}:30", f"5410:{K3}:4", f"5420:{K4}:20", f"5430:{K1}:70"])
    sw = fx + P(5600, "HOME") + [e for i in range(4) for e in P(5750 + 180 * i, "SCL")] + P(6550, "PLAY") + on(6800, chord8) + off(9500, chord8) + on(10000, chord8) + off(13000, chord8)
    R = run_all({
        "call-welcome": lambda: th_run("p6-call-welcome", 5800, "CALL", []),
        "call": lambda: th_run("p6-call", 14000, "CALL", P(T, "PLAY") + ["11000:C4", "11000:E4", "12500:C4^", "12500:E4^"]),
        "sad": lambda: th_run("p6-sad", 9000, "SAD", P(T, "PLAY")),
        "sad-end": lambda: th_run("p6-sad-end", 90000, "SAD", P(T, "PLAY")),
        "sad-k2": lambda: th_run("p6-sad-k2", 91000, "SAD", P(T, "PLAY") + [f"90000:{K2}:1"]),
        "synth": lambda: sy_run("p6-synth", 14000, sw),
        "circle": lambda: th_run("p6-circle", 16000, "CIRCLE", P(5300, "PLAY") + P(5450, "PLAY") + [f"5600:{K1}:1"] + P(6000, "PLAY")),
        "bass-turn": lambda: th_run("p6-bass", 16000, "BASS", P(5800, "PLAY") + P(T, "PLAY") + [f"6700:{K3}:1", f"6900:{K4}:1"] + P(7300, "PLAY") + on(12000, ["C4"])),
    }, 4)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), "no halt")
    c = S["call"]
    check(c["synth_preset"] == 11, f"CALL & RESPONSE: the keys' sound is preset {c['synth_preset'] + 1} (SYNC SCREAM: 12)")
    check(c["arp_pattern"] == 0 and c["open_src"] in (1, 2) and rms(R["call"], 11000, 12500) > 100, f"... no arpeggio; backtrack 20 playing (source {c['open_src']}: this flash holds the store's copy)")
    b = blank("p6-call-blank", 13000, ["4050:e0:2", "4200:PLAY", "4260:PLAY^", "4400:e0:1"] + P(4600, "PLAY") + P(T, "PLAY"))
    check(b["stats"]["open_src"] == 2 and b["stats"]["synth_preset"] == 11 and rms(b, 10000, 13000) > 100, f"CALL & RESPONSE on a blank chip: the generated backtrack 20 (source {b['stats']['open_src']}), playing")
    s, e = S["sad"], S["sad-end"]
    check("Press PLAY to hear it again" in e["pg_do"] and rms(R["sad-end"], 89000, 90000) < 30 and rms(R["sad"], 8000, 9000) > 60,
          f"MAKE IT SAD plays once: at 90 s stopped, {e['pg_do']!r}")
    check("Press PLAY to hear it again" in S["sad-k2"]["pg_do"], "K2 while stopped: stays stopped")
    worst = {k: cpu(R[k]) for k in ("synth", "circle", "bass-turn", "call")}
    check(all(v <= 0.6 for v in worst.values()), "CPU: " + ", ".join(f"{k} {v * 100:.0f} %" for k, v in worst.items()))
    names = [shot(R[k], n) for k, n in (("call-welcome", "call-welcome"), ("call", "call-response"), ("sad", "sad"), ("sad-end", "sad-end"), ("sad-k2", "sad-stopped-minor"))]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


PARTS = {"p1": test_p1, "p2": test_p2, "p3": test_p3, "p4": test_p4, "p5": test_p5, "p6": test_p6}


def main():
    import time
    global OLD
    ap = argparse.ArgumentParser()
    ap.add_argument("--only")
    ap.add_argument("--pkg")
    ap.add_argument("--old")
    ap.add_argument("--out")
    a = ap.parse_args()
    m5.OUT = Path(a.out).resolve() if a.out else ROOT / "build/emu/m18"
    if a.pkg:
        m5.PKG = Path(a.pkg).resolve()
    if a.old:
        OLD = Path(a.old).resolve()
    m5.OUT.mkdir(parents=True, exist_ok=True)
    only = set(a.only.split(",")) if a.only else set(PARTS)
    os.environ.pop("FM1_USB_HOST_AT", None)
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
            except (Exception, SystemExit):   # (a part that breaks is a failure in the report; the others still run)
                import traceback
                reports[k] += [f"\n## {k}\n", "- FAIL: the test itself broke:\n```\n" + traceback.format_exc()[-3000:] + "```"]
                results[k] = False
            times[k] = time.time() - t
    sha = subprocess.run(["sha256sum", str(m5.PKG)], capture_output=True, text=True).stdout.split()[0]
    text = [f"# M18 emulator tests (a short smoke run: D079, amended)\n\nPackage: {m5.PKG}, sha256 {sha}\n"]
    for k in sorted(reports):
        text += reports[k]
    text.append(f"\n**{'ALL PASS' if all(results.values()) else 'FAILURES: ' + ', '.join(k for k, v in results.items() if not v)}**\n")
    (m5.OUT / "report.md").write_text("\n".join(text))
    (m5.OUT / "times.txt").write_text("".join(f"{k}: {v:.0f} s\n" for k, v in sorted(times.items())) + f"total: {time.time() - t0:.0f} s\n")
    print("\n".join(text))
    sys.exit(0 if all(results.values()) else 1)


if __name__ == "__main__":
    main()
