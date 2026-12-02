#!/usr/bin/env python3
# m17_test.py -- Milestone M17: a SHORT emulator smoke run (D079, amended: run ONCE on the final package; no regression suites).
# docs/plan-M17.md Part 5: a song send and a delete from every mode (MUST, Part 1); THE MAJOR/MINOR GAME (right, wrong with its screen and the replay,
# 5 right in a row, each level once); THE CIRCLE OF FIFTHS (each chapter); COMPING LAB's lights (BOTH full, struck / held, the re-press gap); SIMPLE SYNTH
# (DRUM STRIP OFF, SYNTHWAVE and the drums); Part 4b's splash shows (the SPARKLE's count and end); the CPU; screenshots of the new screens.
# The shows and sends need tools/patches/fm1-emu-usb-host-at.patch (tools/apply_patches.sh). Built on tools/m16_test.py's runner. Never touches the FM-1.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/m17_test.py [--only m17p1,..] [--pkg PKG] [--out DIR]   -> DIR/report.md (default build/emu/m17)
import argparse
import os
import re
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

V_PLAY, V_HELP, V_MODE, V_SYNTH, V_TLIST = 1, 2, 6, 7, 11
PH_HOOK, PH_AHA, PH_PLAY = 0, 2, 3
P = m5.press_raw
cpu, run_all, th_run, sy_run, key = m14.cpu, m14.run_all, m14.th_run, m14.sy_run, m16.key
rms, key_bit = m16.rms, m15.key_bit
K1, K2, K3, K4, PRE, SEL, ALGO = m14.K1, m14.K2, m14.K3, m14.K4, m14.PRE, m14.SEL, m14.ALGO
m14.ROW.update({"CIRCLE": 3, "GAME": 4, "COMP": 5})
SHOTS = ROOT / "docs/step-M17"
HOST_AT = 10000                          # the emulated laptop starts here (FM1_USB_HOST_AT)
T = 6400
EXTRA17 = ("rx_from", "press_gaps", "press_gap_last", "game_ex", "spark")
SHOWS = ("up then down", "down then up", "SPARKLE", "middle out and back", "ends in and out")

_prev = m5.stats                         # (m16's)


def stats17(ram):
    s = _prev(ram)
    if s is None or "bass_fit" not in s:
        return s
    i = ram.find(b"PLST")
    while i >= 0 and struct.unpack_from("<I", ram, i + 4)[0] not in (3, 4):
        i = ram.find(b"PLST", i + 1)
    at = i + m5.STATS.size + m5.STATS4.size + 128 + (18 + 14) * 4
    at += 4 * len(m12.m104.m10.M10_FIELDS) + sum(n for _, n in m12.m104.m10.M10_STRINGS) + 48 + 64 + 48 + 4 * len(m12.m104.M104_FIELDS)
    at += 4 * 9 + 4 * len(m12.PG_FIELDS) + sum(n for _, n in m12.PG_STRINGS) + 4 * len(m12.PG_PLAYER) + 4 * m12.NLOG + 4 * len(m15.EXTRA)
    at += 4 * len(m16.EXTRA16)
    if at + 4 * len(EXTRA17) <= len(ram):
        s.update(zip(EXTRA17, struct.unpack_from(f"<{len(EXTRA17)}I", ram, at)))
    return s


m5.stats = stats17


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
    return {"minor": v & 1, "level": v >> 1 & 7, "state": v >> 4 & 3, "right": v >> 16 & 255, "wrong": v >> 24, "id": w & 0xFFFF, "trick": w >> 8 & 7,
            "notes": w >> 16 & 255, "streak": w >> 24}


def keys_of(pcs):
    return sum(1 << k for k in range(27) if (53 + k) % 12 in pcs)


# --------------------------------------------------------------------------------------------- Part 1: a send and a delete from every mode
def states():
    """name -> (script before the laptop comes, mode=, the view, player_stats.mode, the player playing, drums, arp)"""
    th = lambda nug, sc: (["4050:e0:2", "4200:PLAY", "4260:PLAY^"] + ([f"4400:e0:{m14.ROW[nug]}"] if m14.ROW[nug] else []) + P(4600, "PLAY") + sc, None)  # noqa: E731
    return {
        "mode-screen": (["5000:C4", "5600:C4^"], None, V_MODE, 0, 0, 0, 0),
        "song-learn": (m5.open_song(0) + P(7000, "PLAY"), "LEARN", V_PLAY, 1, 1, 0, 0),
        "backtrack": (m8.BT + P(5500, "PLAY"), None, V_PLAY, 3, 1, 0, 0),
        "synth": (["4050:e0:3", "4200:PLAY", "4260:PLAY^"] + P(5000, "PLAY") + P(5400, "ARP") + ["6000:C4", "6000:E4"], None, V_SYNTH, 2, 0, 1, 1),
        "bass-lab": (*th("BASS", P(5800, "PLAY") + P(T, "PLAY")), V_PLAY, 4, 1, 0, 0),
        "call": (*th("CALL", P(T, "PLAY")), V_PLAY, 4, 1, 0, 0),
        "sad": (*th("SAD", P(T, "PLAY")), V_PLAY, 4, 1, 0, 0),
        "comping": (*th("COMP", P(T, "PLAY")), V_PLAY, 4, 1, 0, 0),
        "circle": (*th("CIRCLE", P(T, "PLAY")), V_PLAY, 4, 0, 0, 0),       # (its own band: the player stays stopped)
        "game": (*th("GAME", P(T, "PLAY")), V_PLAY, 4, 0, 0, 0),
    }


def listed(out, slug):
    return bool(re.search(rf"^\s+{slug}\s+\d+ bytes.*\bok\b", out, re.M))


def test_m17p1(rep):
    lines, st, check = m5.checker("M17 part 1: a song send and a delete from every mode (MUST)")
    saints = ROOT / "songs/saints"
    base = m5.FLASH[m8.bt_flash()]
    d = m5.run("m17p1-prepare", 60000, [], mode=None, flash="bt", host=f"{m5.SEND} delete --emu-pipe saints")
    m5.FLASH["nosaints"] = d["flash"]
    check("saints: deleted" in d["out"] and base, "the base flash without the song prepared")
    send = f"{m5.SEND} send --emu-pipe {saints} && {m5.SEND} list --emu-pipe; sleep 9"
    dele = f"{m5.SEND} delete --emu-pipe saints && {m5.SEND} list --emu-pipe; sleep 9"
    jobs = {}
    for name, (sc, mode, *_) in states().items():
        for kind, host, fl in (("send", send, "nosaints"), ("delete", dele, "bt")):
            jobs[f"{name}/{kind}"] = (lambda n, sc, mode, host, fl: lambda: m5.run(n, 400000, sc, mode=mode, flash=fl, host=host))(
                f"m17p1-{name}-{kind}", sc, mode, host, fl)
    extra = {
        "list": (states()["backtrack"][0], f"{m5.SEND} list --emu-pipe; sleep 3", "bt"),
        "fail": (states()["backtrack"][0], f"{m5.SEND} delete --emu-pipe no-such-song; sleep 9", "bt"),
        "result": (states()["sad"][0], f"{m5.SEND} delete --emu-pipe saints", "bt"),
    }
    for k, (sc, host, fl) in extra.items():
        jobs[k] = (lambda k, sc, host, fl: lambda: m5.run(f"m17p1-{k}", 400000, sc, mode=None, flash=fl, host=host))(k, sc, host, fl)
    os.environ["FM1_USB_HOST_AT"] = str(HOST_AT)
    try:
        R = run_all(jobs, 4)
    finally:
        del os.environ["FM1_USB_HOST_AT"]
    wdt = lambda r: re.search(r"(\d+) watchdog resets", r["out"])           # noqa: E731
    clean = lambda r: not r["halt"] and not (wdt(r) and int(wdt(r).group(1)))   # noqa: E731
    for name, (_, _, view, mode, playing, drums, arp) in states().items():
        for kind in ("send", "delete"):
            r = R[f"{name}/{kind}"]
            s, f = r["stats"], r["stats"]["rx_from"]
            was = (f & 255, f >> 8 & 255, f >> 16 & 1, f >> 18 & 1, f >> 19 & 1, f >> 20)
            there = listed(r["out"], "saints")
            done = there if kind == "send" else ("saints: deleted" in r["out"] and not there)
            n = re.search(r"(\d+) song\(s\)", r["out"])
            check(clean(r) and done and was == (view, mode, playing, drums, arp, 1) and s["ui_view"] == V_MODE and s["mode"] == 0,
                  f"{name}, {kind}: it interrupted view {was[0]} mode {was[1]} playing {was[2]} drums {was[3]} arp {was[4]}; the song is "
                  f"{'listed' if there else 'not listed'} ({n.group(1) if n else '?'} song(s)); then view {s['ui_view']} (the mode screen {V_MODE}), "
                  f"halt {r['halt']}, ended at {r['ms']} ms")
            if not (clean(r) and done):
                lines.append("```\n" + r["out"][-1500:] + "\n```")
    r = R["list"]
    check(clean(r) and r["stats"]["ui_view"] == V_PLAY and r["stats"]["rx_from"] == 0 and re.search(r"song\(s\)", r["out"]),
          f"LIST in BACKTRACK: answered, the screen unchanged (view {r['stats']['ui_view']}), nothing stopped")
    r = R["fail"]
    check(clean(r) and r["stats"]["ui_view"] == V_MODE and "NOT deleted" in r["out"], f"a command that fails (no such song): the mode screen too (view {r['stats']['ui_view']})")
    names = [shot(R["result"], "receive-result"), shot(R["mode-screen/send"], "after-transfer-mode-screen")]
    check(clean(R["result"]), "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- Part 3: THE MAJOR/MINOR GAME
def test_m17p3(rep):
    lines, st, check = m5.checker("M17 part 3: THE MAJOR/MINOR GAME")
    go = P(T, "PLAY")
    jobs = {"welcome": lambda: th_run("m17p3-welcome", 5800, "GAME", []), "info": lambda: th_run("m17p3-info", 9000, "GAME", go + P(8000, "GLO"))}
    for n in range(6):
        jobs[f"l{n + 1}"] = (lambda n: lambda: th_run(f"m17p3-l{n + 1}", 7700, "GAME", go + ([f"7000:{K3}:{n}"] if n else [])))(n)
    R = run_all(jobs, 4)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), "no halt")
    check(S["welcome"]["pg_phase"] == PH_HOOK and S["info"]["ui_view"] == V_HELP, "the welcome screen and the info window")
    for n in range(6):
        g = gm(S[f"l{n + 1}"])
        loud = rms(R[f"l{n + 1}"], 7050, 7600)
        check(g["level"] == n and (n == 5 or g["trick"] == n) and loud > 60,
              f"level {n + 1}: an example of trick {g['trick'] + 1}, {g['notes']} notes, {'minor' if g['minor'] else 'major'}, sounding (rms {loud:.0f})")
    first = gm(S["l1"])
    good, bad = ("C5", "F3") if first["minor"] else ("F3", "C5")
    more = run_all({
        "wrong": lambda: th_run("m17p3-wrong", 7900, "GAME", go + key(7200, bad)),
        "again": lambda: th_run("m17p3-again", 9900, "GAME", go + key(7200, bad)),
    }, 2)
    w, a = gm(more["wrong"]["stats"]), gm(more["again"]["stats"])
    check(w["wrong"] == 1 and w["state"] == 2 and more["wrong"]["stats"]["pg_cele"] == 0, f"a wrong answer: the Incorrect screen (state {w['state']}), no fireworks")
    check(a["state"] == 0 and a["id"] == first["id"] and rms(more["again"], 9350, 9850) > 60,
          f"2 s later the same example again (id {a['id']:#x} = {first['id']:#x}, rms {rms(more['again'], 9350, 9850):.0f})")
    # 5 right in a row: each round's answer is read from the run before it (the emulator repeats the draw)
    keys, at, ids, g = [], 7200, [first["id"]], first
    for i in range(5):
        keys += key(at, "C5" if g["minor"] else "F3")
        if i < 4:
            r = th_run(f"m17p3-row{i + 2}", at + 3700, "GAME", go + keys)
            g = gm(r["stats"])
            ids.append(g["id"])
            at += 3900
    five = th_run("m17p3-five", at + 900, "GAME", go + keys)
    f = gm(five["stats"])
    check(f["right"] == 5 and f["streak"] == 5 and f["wrong"] == 0 and five["stats"]["pg_phase"] == PH_AHA,
          f"5 right in a row: right {f['right']}, streak {f['streak']}, the celebration with the line (screenshot)")
    check(all(x != y for x, y in zip(ids, ids[1:])), "no example twice in a row: " + ", ".join(f"{x:#x}" for x in ids))
    names = [shot(R["welcome"], "game-welcome"), shot(R["l1"], "game-level1"), shot(R["l6"], "game-level6-mix"), shot(more["wrong"], "game-incorrect"), shot(five, "game-5-in-a-row")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- Part 4: THE CIRCLE OF FIFTHS
def test_m17p4(rep):
    lines, st, check = m5.checker("M17 part 4: THE CIRCLE OF FIFTHS, the four chapters")
    pl = P(6000, "PLAY")
    ch2 = [f"5600:{K1}:1", f"5700:{K2}:-4", f"5800:{K3}:2"]
    ch3 = [f"5600:{K1}:2"]
    ch4 = [f"5600:{K1}:3"]
    j = {
        "welcome": ([], 5800), "c1": (pl, 7000), "c1-last": (pl, 6000 + 6 * 2400 + 700), "c1-end": (pl, 24000),
        "c1-algo": (pl + [f"11000:{ALGO}:1"], 11450), "c1-dim": (pl, 6000 + 6 * 2400 + 400), "info": (pl + P(8000, "GLO"), 9000),
        "k4": (pl + [f"7000:{K4}:1"], 7400),
        "c2": (ch2 + P(6000, "PLAY"), 9000), "c2-jump": (ch2 + P(6000, "PLAY"), 16300),
        "c3": (ch3 + P(6000, "PLAY"), 12000), "c3-minor": (ch3 + P(6000, "PLAY"), 17000),
        "c4-turn": (ch4 + [f"6500:{ALGO}:2"], 6590), "c4-off": (ch4 + [f"6500:{ALGO}:2"], 6740), "c4": (ch4 + [f"6500:{ALGO}:2"], 7800),
        "c4-minor": (ch4 + [f"6500:{ALGO}:3"], 7800), "c4-play": (ch4 + [f"6500:{ALGO}:2"] + P(7800, "PLAY"), 9000),
        "c4-done": (ch4 + [f"6500:{ALGO}:2"] + P(7800, "PLAY"), 13500),
    }
    R = run_all({k: (lambda k, sc, ms: lambda: th_run(f"m17p4-{k}", ms, "CIRCLE", sc))(k, *v) for k, v in j.items()}, 5)
    S = {k: v["stats"] for k, v in R.items()}
    C = {k: cf(v) for k, v in S.items() if k != "welcome"}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} runs: no halt")
    check(S["welcome"]["pg_phase"] == PH_HOOK and S["info"]["ui_view"] == V_HELP, "the welcome screen and chapter 1's info window")
    check(C["c1"]["ch"] == 0 and C["c1"]["playing"] and S["c1"]["lit_keys"] == key_bit(60) | key_bit(64) | key_bit(67) and rms(R["c1"], 6100, 6900) > 60,
          f"chapter 1: the chord I lights its exact keys ({S['c1']['lit_keys']:#x}) and sounds (rms {rms(R['c1'], 6100, 6900):.0f})")
    check(C["c1-last"]["playing"] and C["c1-last"]["step"] // 8 == 6 and not C["c1-end"]["playing"] and rms(R["c1-end"], 23500, 24000) < rms(R["c1"], 6100, 6900) / 4,
          f"chapter 1: the 7th chord (bar {C['c1-last']['step'] // 8 + 1}), then it stops (playing {C['c1-end']['playing']})")
    check(C["c1-algo"]["k"] == 1 and C["c1-algo"]["playing"] and C["c1-algo"]["step"] <= 2, f"ALGO mid-play: A minor (key {C['c1-algo']['k']}), from the start (step {C['c1-algo']['step']})")
    check(S["k4"]["popups"] >= 1, "an unused knob (K4): the standard pop-up")
    c = C["c2"]
    check(c["ch"] == 1 and c["jump"] == -3 and c["land"] == 2 and c["k"] == 0 and c["playing"], f"chapter 2: jump {c['jump']}, land {c['land']} (parallel minor), playing in C")
    c = C["c2-jump"]
    check(c["k"] == 13 and c["from"] == 0 and "C -> Ebm" in S["c2-jump"]["pg_do"] and "parallel minor" in S["c2-jump"]["pg_do"],
          f"after 4 bars: -3 notches, parallel minor: key {c['k']} (Ebm), banner {S['c2-jump']['pg_do']!r}")
    a, b = C["c3"], C["c3-minor"]
    check(a["ch"] == 2 and a["step"] < 32 and 32 <= b["step"] < 64 and S["c3"]["lit_keys"] in (keys_of({0}), 0) and S["c3-minor"]["lit_keys"] in (keys_of({9}), 0)
          and S["c3"]["mid_keys"] & keys_of({4}), f"chapter 3: the major section (step {a['step']}, home C {S['c3']['lit_keys']:#x}), the minor (step {b['step']}, home A "
          f"{S['c3-minor']['lit_keys']:#x}), the shared notes at the middle level")
    on, off = S["c4-turn"]["lit_keys"] & keys_of({6}), S["c4-off"]["lit_keys"] & keys_of({6})
    check(C["c4"]["k"] == 2 and C["c4-turn"]["blink"] == 6 and on == keys_of({6}) and off == 0 and S["c4"]["mid_keys"] & keys_of({6}),
          f"chapter 4: ALGO to G: one sharp added, F# blinks ({on:#x} then {off:#x}), then stays in the scale")
    check(C["c4-minor"]["k"] == 3 and C["c4-minor"]["blink"] == 12, f"to E minor: no change (blink {C['c4-minor']['blink']})")
    check(C["c4-play"]["playing"] and S["c4-play"]["lit_keys"] and not C["c4-done"]["playing"], "chapter 4: PLAY plays the scale once")
    names = [shot(R[k], n) for k, n in (("welcome", "circle-welcome"), ("c1", "circle-ch1-chords"), ("c1-last", "circle-ch1-diminished"), ("c2", "circle-ch2"),
                                        ("c2-jump", "circle-ch2-jump"), ("c3-minor", "circle-ch3-minor"), ("c4", "circle-ch4-sharps"), ("c4-minor", "circle-ch4-minor"),
                                        ("info", "circle-info"))]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- Part 2: lights and small fixes
def test_m17p2(rep):
    lines, st, check = m5.checker("M17 part 2: COMPING LAB's lights; BASS LAB, MAKE IT SAD; SIMPLE SYNTH")
    ends = [9000 + 47 * i for i in range(10)]
    BAL_LATE = 2000                      # (BALLAD at 72 BPM: its count-in bar ends later)
    jobs = {}
    for e in ends:
        jobs[f"pop{e}"] = (lambda e: lambda: th_run(f"m17p2-pop{e}", e, "COMP", P(T, "PLAY")))(e)
        jobs[f"bal{e}"] = (lambda e: lambda: th_run(f"m17p2-bal{e}", e + BAL_LATE, "COMP", [f"5650:{K2}:-1"] + P(T, "PLAY")))(e)
    jobs["bass"] = lambda: th_run("m17p2-bass", 14000, "BASS", P(5800, "PLAY") + P(T, "PLAY"))
    jobs["sad"] = lambda: th_run("m17p2-sad", 14000, "SAD", P(T, "PLAY"))
    settings = P(4600, "GLO") + P(4800, "GLO")
    scl4 = [e for i in range(4) for e in P(6000 + 200 * i, "SCL")]
    for nm, off in (("on", False), ("off", True)):
        sc = settings + (["5000:e0:3", f"5200:{ALGO}:1"] if off else ["5000:e0:3"]) + P(5600, "GLO")
        jobs[f"set-{nm}"] = (lambda sc, nm: lambda: sy_run(f"m17p2-set-{nm}", 5500, sc[:-2]))(sc, nm)
        jobs[f"sw-{nm}"] = (lambda sc, nm: lambda: sy_run(f"m17p2-sw-{nm}", 9500, sc + scl4 + P(7000, "PLAY")))(sc, nm)
    R = run_all(jobs, 5)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} runs: no halt")
    low, up = 0xFFF, 0x7FFF000
    pop = [(S[f"pop{e}"]["lit_keys"], S[f"pop{e}"]["mid_keys"]) for e in ends]
    bal = [(S[f"bal{e}"]["lit_keys"], S[f"bal{e}"]["mid_keys"]) for e in ends]
    check(any(a & up for a, _ in pop) and any(b & up for _, b in pop) and any(a & low for a, _ in pop),
          "LIGHTS BOTH, POP EIGHTHS: the harmony full at some moments, half at others (lit/half): " + ", ".join(f"{a:#x}/{b:#x}" for a, b in pop))
    check(all(not (b & up) for _, b in bal) and any(a & up for a, _ in bal),
          "BALLAD (held chords): the harmony full bright, never half: " + ", ".join(f"{a:#x}/{b:#x}" for a, b in bal))
    check(all(not (a & b) for a, b in pop + bal), "no key both full and half")
    for k in (f"pop{ends[-1]}", "bass", "sad"):
        s = S[k]
        g, span = s["press_gap_last"] & 0xFFFF, s["press_gap_last"] >> 16
        bpm_ticks = 80 * 480 * 220 // 60000            # (the most 80 ms can be, at any tempo here up to 220 BPM)
        check(s["press_gaps"] > 0 and (k == "sad" or (0 < g <= bpm_ticks and g <= span // 2 + 1)),
              f"{k.rstrip('0123456789')}: the re-press gap seen in {s['press_gaps']} frames; the last: {g} ticks before the attack, the attacks {span} ticks apart")
    on, off = S["sw-on"]["viz"], S["sw-off"]["viz"]
    check(on & 255 < 100 and on >> 8 & 255, f"SIMPLE SYNTH, DRUM STRIP ON (the default), drums playing: the box split (view {on & 255} px)")
    check(off & 255 == 100 and not off >> 8 & 255 and S["sw-off"]["drum_on"] == 1, f"DRUM STRIP OFF, drums playing: the whole box is the view ({off & 255} px)")
    img = R["sw-off"]["lcd"]
    flash = sum(1 for y in range(140, 182) for x in range(12, 228) if (lambda p: p[0] > 230 and 90 < p[1] < 150 and p[2] > 230)(img.getpixel((x * img.width // 240, y * img.height // 240))))
    check(flash == 0, f"SYNTHWAVE with the drums: no kick flash on the grid ({flash} flash pixels)")
    names = [shot(R["set-off"], "synth-settings-drum-strip"), shot(R["sw-off"], "synthwave-strip-off"), shot(R["sw-on"], "synthwave-strip-on"),
             shot(R[f"pop{ends[-1]}"], "comping-both"), shot(R["bass"], "bass-lab")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- Part 4b: the splash's five shows
def test_m17p5(rep):
    lines, st, check = m5.checker("M17 part 4b: the splash light shows (the MASTER pot feeds the seed: it picks the show here)")
    flash = m8.bt_flash()
    found = {}
    for lo in range(0, 1024, 192):
        R = run_all({str(v): (lambda v: lambda: m5.run(f"m17p5-pot{v}", 2700, [f"1:pot:{v}"], mode=None, flash=flash))(v) for v in range(lo + 7, lo + 192, 16)}, 6)
        for v, r in R.items():
            found.setdefault(r["stats"]["splash_seq"], (int(v), r))
        if len(found) == 5:
            break
    check(sorted(found) == [0, 1, 2, 3, 4], "all five shows picked: " + ", ".join(f"{SHOWS[k]} (pot {found[k][0]})" for k in sorted(found) if k < 5))
    for k in sorted(found):
        v, r = found[k]
        check(not r["halt"] and r["stats"]["lit_keys"] == 0 and r["stats"]["mid_keys"] == 0 and r["stats"]["dim_keys"] == 0, f"{SHOWS[k % 5]}: dark at 2.7 s, no halt")
    if 2 in found:
        v, r = found[2]
        most = r["stats"]["spark"] & 255
        mid = m5.run("m17p5-sparkle-mid", 1800, [f"1:pot:{v}"], mode=None, flash=flash)
        s = mid["stats"]
        n = sum(bin(s[x]).count("1") for x in ("lit_keys", "mid_keys", "dim_keys"))
        check(12 <= most <= 14 and not r["stats"]["spark"] >> 8, f"SPARKLE: the most keys lit at once {most} (12-14), none at the end; at 1.8 s: {n} lit "
              f"({bin(s['lit_keys']).count('1')} bright, {bin(s['mid_keys']).count('1')} middle, {bin(s['dim_keys']).count('1')} dim)")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- the CPU
def test_m17p6(rep):
    lines, st, check = m5.checker("M17: the CPU worst cases (limit 60 %)")
    chord8 = ["F3", "G3", "A3", "C4", "D4", "E4", "F4", "A4"]
    on = lambda t, ks: [f"{t}:{k}" for k in ks]            # noqa: E731
    off = lambda t, ks: [f"{t}:{k}^" for k in ks]          # noqa: E731
    fx = (P(4500, "FX") + [f"4600:{K2}:30", f"4610:{K4}:20"] + P(4700, "FX") + [f"4800:{K3}:30", f"4810:{K4}:20"] + P(4900, "FX") + [f"5000:{K3}:30", f"5010:{K4}:127"] +
          P(5100, "FX") + [f"5200:{K3}:30"] + P(5300, "LFO") + [f"5400:{K2}:30", f"5480:{K2}:30", f"5410:{K3}:4", f"5420:{K4}:20", f"5430:{K1}:70"])
    sw = fx + P(5600, "HOME") + [e for i in range(4) for e in P(5750 + 180 * i, "SCL")] + P(6550, "PLAY") + on(6800, chord8) + off(9500, chord8) + on(10000, chord8) + off(13000, chord8)
    R = run_all({
        "synthwave+drums+8 voices+FX": lambda: sy_run("m17p6-synth", 14000, sw),
        "circle, key changes": lambda: th_run("m17p6-circle", 16000, "CIRCLE", [f"5600:{K1}:1"] + P(6000, "PLAY")),
        "comping BUSY": lambda: th_run("m17p6-comp", 16000, "COMP", [f"5650:{K3}:1"] + P(T, "PLAY")),
    }, 3)
    worst = {k: cpu(r) for k, r in R.items()}
    check(all(not r["halt"] for r in R.values()) and all(v <= 0.6 for v in worst.values()), "CPU: " + ", ".join(f"{k} {v * 100:.0f} %" for k, v in worst.items()))
    rep += lines
    return st["ok"]


PARTS = {"m17p1": test_m17p1, "m17p2": test_m17p2, "m17p3": test_m17p3, "m17p4": test_m17p4, "m17p5": test_m17p5, "m17p6": test_m17p6}


def main():
    import time
    ap = argparse.ArgumentParser()
    ap.add_argument("--only")
    ap.add_argument("--pkg")
    ap.add_argument("--out")
    a = ap.parse_args()
    m5.OUT = Path(a.out).resolve() if a.out else ROOT / "build/emu/m17"
    if a.pkg:
        m5.PKG = Path(a.pkg).resolve()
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
    text = [f"# M17 emulator tests (a short smoke run: D079, amended)\n\nPackage: {m5.PKG}, sha256 {sha}\n"]
    for k in sorted(reports):
        text += reports[k]
    text.append(f"\n**{'ALL PASS' if all(results.values()) else 'FAILURES: ' + ', '.join(k for k, v in results.items() if not v)}**\n")
    (m5.OUT / "report.md").write_text("\n".join(text))
    (m5.OUT / "times.txt").write_text("".join(f"{k}: {v:.0f} s\n" for k, v in sorted(times.items())) + f"total: {time.time() - t0:.0f} s\n")
    print("\n".join(text))
    sys.exit(0 if all(results.values()) else 1)


if __name__ == "__main__":
    main()
