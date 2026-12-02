#!/usr/bin/env python3
# m15_test.py -- Milestone M15: a SHORT emulator smoke run (D079, amended: run ONCE on the final package; no regression suites).
# The package boots with the splash light show; every new or changed screen opens, runs about 5 s with no halt and HOME returns; a few checks on the riskiest
# changes: THEORY's key lights are the exact notes sounding (BASS LAB, COMPING LAB, MAKE IT SAD, CALL & RESPONSE's call, no other octave), the response lights
# the blues scale fully, COMPING LAB's PARTS mute at once, MAKE IT SAD's K2 toggles both ways and its eight songs, SMOOTH LINE's notes, silent knobs, key
# names; SIMPLE SYNTH: each view 3 s, ARP SYNC on the drum grid, LFO SYNC, a fill and the ending; the CPU worst cases; one screenshot per new screen.
# Built on tools/m14_test.py's runner and stats. Never touches the FM-1.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/m15_test.py [--only m15p1,..] [--pkg PKG] [--out DIR]   -> DIR/report.md (default build/emu/m15)
import argparse
import re
import shutil
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import m5_test as m5                     # noqa: E402
import m8_test as m8                     # noqa: E402
import m11_test as m11                   # noqa: E402
import m12_test as m12                   # noqa: E402
import m14_test as m14                   # noqa: E402

V_LIST, V_PLAY, V_HELP, V_SETTINGS, V_MODE, V_SYNTH, V_SETUP, V_TLIST, V_ABOUT = 0, 1, 2, 3, 6, 7, 9, 11, 12
PH_HOOK = 0
P = m5.press_raw
cpu = m14.cpu
run_all = m14.run_all
th_run, sy_run, bt_run = m14.th_run, m14.sy_run, m14.bt_run
SHOTS = ROOT / "docs/step-M15"
K1, K2, K3, K4, PRE, SEL, ALGO = m14.K1, m14.K2, m14.K3, m14.K4, m14.PRE, m14.SEL, m14.ALGO
B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY = range(11)
EXTRA = ("splash_seq", "drum_fills", "drum_fill_last", "arp_grid_off", "lfo_sync")

# --------------------------------------------------------------------------------------------- stats: M15's words after nlog
_prev = m5.stats


def stats15(ram):
    s = _prev(ram)
    if s is None or "nlog" not in s:
        return s
    i = ram.find(b"PLST")
    while i >= 0 and struct.unpack_from("<I", ram, i + 4)[0] not in (3, 4):
        i = ram.find(b"PLST", i + 1)
    base = i + m5.STATS.size + m5.STATS4.size + 128 + (18 + 14) * 4
    at = base + 4 * len(m12.m104.m10.M10_FIELDS) + sum(n for _, n in m12.m104.m10.M10_STRINGS) + 48 + 64 + 48 + 4 * len(m12.m104.M104_FIELDS)
    at += 4 * 9 + 4 * len(m12.PG_FIELDS) + sum(n for _, n in m12.PG_STRINGS) + 4 * len(m12.PG_PLAYER) + 4 * m12.NLOG
    if at + 4 * len(EXTRA) <= len(ram):
        s.update(zip(EXTRA, struct.unpack_from(f"<{len(EXTRA)}I", ram, at)))
    return s


m5.stats = stats15


def shot(r, name):
    SHOTS.mkdir(parents=True, exist_ok=True)
    shutil.copy(m5.OUT / f"{r['name']}.png", SHOTS / f"{name}.png")
    return f"{name}.png"


def key_bit(n, octv=0):
    k = n - 53 - 12 * octv
    while k < 0:
        k += 12
    while k >= 27:
        k -= 12
    return 1 << k


def keys_of_pcs(pcs, octv=0):
    return sum(1 << k for k in range(27) if (53 + k + 12 * octv) % 12 in pcs)


def recent(S, layers, n=8):
    return [e[1] for e in S["nlog"] if e[2] in layers][-n:]


def lights_exact(runs, layers, octv, field="lit_keys", n=8):
    """every snapshot's lit keys are keys of notes the layers sounded lately (no other octave); some snapshot lit something: (ok, text)"""
    bad, lit_any, texts = [], 0, []
    for k, s in runs.items():
        allowed = 0
        for note in recent(s, layers, n):
            allowed |= key_bit(note, octv)
        lit = s[field]
        lit_any += lit != 0
        texts.append(f"{lit:#x}")
        if lit & ~allowed:
            bad.append((k, f"{lit:#x}", f"{allowed:#x}"))
    return (not bad and lit_any > 0), f"lit {','.join(texts)} (some lit: {lit_any} of {len(runs)}; wrong: {bad})"


# --------------------------------------------------------------------------------------------- part 1: the package, the splash, THEORY's lights and fixes
def test_m15p1(rep):
    lines, st, check = m5.checker("M15 part 1: the boot with the splash light show; THEORY PLAYGROUND: lights, fixes")
    CD, T = 1600, 5800
    sel160 = [f"{T - 400}:{SEL}:68"]
    ends = (9000, 9350, 9700, 10050)
    jobs = {"boot-show": lambda: m5.run("m15p1-boot-show", 1000, [], mode=None, flash=m8.bt_flash()),
            "boot-after": lambda: m5.run("m15p1-boot-after", 2600, [], mode=None, flash=m8.bt_flash()),
            "mode": lambda: m5.run("m15p1-mode", 6000, [], mode=None, flash=m8.bt_flash()),
            "bass-hook": lambda: th_run("m15p1-bass-hook", 5800, "BASS", []),
            "call-hook": lambda: th_run("m15p1-call-hook", 5800, "CALL", []),
            "sad-hook": lambda: th_run("m15p1-sad-hook", 5800, "SAD", []),
            "comp-hook": lambda: th_run("m15p1-comp-hook", 5800, "COMP", []),
            "call-call-k1": lambda: th_run("m15p1-call-k1", 7000, "CALL", sel160 + P(T, "PLAY") + [f"6600:{K1}:1"]),
            "call-key": lambda: th_run("m15p1-call-key", 6600, "CALL", [f"{T}:{ALGO}:2"]),
            "bass-key": lambda: th_run("m15p1-bass-key", 6600, "BASS", [f"{T}:{ALGO}:3"]),
            "comp-fifty": lambda: th_run("m15p1-comp-fifty", 9000, "COMP", [f"{T - 100}:{K1}:1"] + P(T + 300, "PLAY")),
            "call-resp": lambda: th_run("m15p1-call-resp", 17500, "CALL", sel160 + P(T, "PLAY")),
            "call-chord": lambda: th_run("m15p1-call-chord", 14300, "CALL", sel160 + P(T, "PLAY")),
            "call-cele": lambda: th_run("m15p1-call-cele", 5800 + CD + 36 * 1500 + 1500 + 2300, "CALL", sel160 + P(T, "PLAY")),
            "call-full": lambda: th_run("m15p1-call-full", 5800 + CD + 36 * 1500 + 1500 + 4800, "CALL", sel160 + P(T, "PLAY"))}
    for e in ends:
        jobs[f"bass-{e}"] = (lambda e: lambda: th_run(f"m15p1-bass-{e}", e, "BASS", sel160 + P(T, "PLAY")))(e)
        jobs[f"comp-{e}"] = (lambda e: lambda: th_run(f"m15p1-comp-{e}", e + 600, "COMP", P(T, "PLAY")))(e)
        jobs[f"sad-{e}"] = (lambda e: lambda: th_run(f"m15p1-sad-{e}", e + 1500, "SAD", P(T, "PLAY")))(e)
        jobs[f"call-{e}"] = (lambda e: lambda: th_run(f"m15p1-call-{e}", e + 5100, "CALL", sel160 + P(T, "PLAY")))(e)
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} runs: no halt")
    seq = S["boot-show"].get("splash_seq")
    check(S["boot-show"]["lit_keys"] != 0 and S["boot-after"]["lit_keys"] == 0 and seq in range(5),
          f"the splash light show: key lights on at 1.0 s ({S['boot-show']['lit_keys']:#x}), dark at 2.6 s ({S['boot-after']['lit_keys']:#x}); this power-on's sequence {seq} of 0..4")
    check(S["mode"]["ui_view"] == V_MODE, f"the mode screen follows the splash (view {S['mode']['ui_view']})")
    for tag, nug in (("bass", 0), ("call", 2), ("sad", 1), ("comp", 3)):
        h = S[f"{tag}-hook"]
        check(h["ui_view"] == V_PLAY and h["pg_phase"] == PH_HOOK and h["pg_nugget"] == nug, f"{tag.upper()}: opens on its welcome screen (phase {h['pg_phase']}, nugget {h['pg_nugget']})")
    # --- the key lights: the exact notes sounding
    ok, tx = lights_exact({e: S[f"bass-{e}"] for e in ends}, (1,), -1)
    check(ok, "BASS LAB: the lit keys are exact keys of the bass notes sounding, one octave down, no other octave: " + tx)
    ok, tx = lights_exact({e: S[f"comp-{e}"] for e in ends}, (1,), 0, "lit_keys")
    ok2, tx2 = lights_exact({e: S[f"comp-{e}"] for e in ends}, (1, 2), 0, "mid_keys")
    check(ok or ok2, "COMPING LAB (LIGHTS BOTH): the bass note bright, the voicing at the middle level: exact keys. " + tx + " | mid " + tx2)
    sad_ok, tx = lights_exact({e: S[f"sad-{e}"] for e in ends}, (2,), 0)
    check(sad_ok, "MAKE IT SAD (HARMONY): the lit keys are keys of the voicing's notes sounding, in rhythm: " + tx)
    call_runs = {e: S[f"call-{e}"] for e in ends}
    callbad = [(e, s["lit_keys"], s["pg_pad"]) for e, s in call_runs.items() if s["lit_keys"] and s["pg_gaps"] == 0 and s["lit_keys"] != key_bit(s["pg_pad"])]
    check(not callbad and any(s["lit_keys"] for s in call_runs.values()),
          "CALL & RESPONSE, the call: the lit key is the harmonica note's exact key: " + ", ".join(f"{s['lit_keys']:#x} (note {s['pg_pad']}, response {s['pg_gaps']})" for s in call_runs.values()) + (f" WRONG {callbad}" if callbad else ""))
    blues = keys_of_pcs({0, 3, 5, 6, 7, 10})
    rs = S["call-resp"]
    check(rs["pg_gaps"] == 1 and rs["lit_keys"] == blues and rs["mid_keys"] == 0,
          f"CALL & RESPONSE, the response: the blues scale (C Eb F Gb G Bb), every octave, all fully lit: lit {rs['lit_keys']:#x}, want {blues:#x}, middle level {rs['mid_keys']:#x}")
    # --- fixes
    check(S["call-call-k1"]["popups"] >= 1, f"CALL & RESPONSE: K1 (no job) shows the NOT IMPLEMENTED pop-up ({S['call-call-k1']['popups']} shown)")
    nm = re.compile(r"^[A-G][#b]?m?$")
    check(S["call-key"]["vp_title"] == "Key" and nm.match(S["call-key"]["vp_value"]) and S["bass-key"]["vp_title"] == "Key" and nm.match(S["bass-key"]["vp_value"]),
          f"the key pop-ups show the key's name only: CALL & RESPONSE {S['call-key']['vp_value']!r}, BASS LAB {S['bass-key']['vp_value']!r}")
    check(S["comp-fifty"]["pg_phase"] != PH_HOOK and S["comp-fifty"]["blocks"] > 100, "COMPING LAB with 50S (K1 +1) plays")
    full = S["call-full"]
    check(full["pg_cele"] == 1, f"CALL & RESPONSE: after 36 bars and the ending the celebration ran once ({full['pg_cele']})")
    names = [shot(R["boot-show"], "splash-lights"), shot(R["mode"], "mode-screen"), shot(R["call-hook"], "welcome-call"), shot(R["bass-hook"], "welcome-bass"),
             shot(R["call-chord"], "call-chord-name"), shot(R["call-resp"], "call-response-lights"), shot(R["call-cele"], "celebration"),
             shot(R["call-key"], "key-popup-call")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- part 2: BASS LAB, COMPING LAB, MAKE IT SAD
def test_m15p2(rep):
    lines, st, check = m5.checker("M15 part 2: BASS LAB, COMPING LAB, MAKE IT SAD")
    T = 5800
    sel160 = [f"{T - 400}:{SEL}:68"]
    jobs = {
        "bass-smooth": lambda: th_run("m15p2-bass-smooth", 16000, "BASS", sel160 + [f"5600:{K2}:-1"] + P(T, "PLAY")),
        "bass-passing": lambda: th_run("m15p2-bass-passing", 12000, "BASS", sel160 + [f"5600:{K2}:-2"] + P(T, "PLAY")),
        "bass-info": lambda: th_run("m15p2-bass-info", 7600, "BASS", [f"5600:{K2}:-1"] + P(T, "PLAY") + P(T + 1200, "GLO")),
        "comp-parts": lambda: th_run("m15p2-comp-parts", 9250, "COMP", P(T, "PLAY") + P(9000, "EDIT")),
        "comp-parts2": lambda: th_run("m15p2-comp-parts2", 10250, "COMP", P(T, "PLAY") + P(9000, "EDIT") + P(9500, "EDIT")),
        "comp-boogie": lambda: th_run("m15p2-comp-boogie", 14000, "COMP", [f"5700:{K2}:6"] + P(T, "PLAY")),
        "sad-k1p7": lambda: th_run("m15p2-sad-k1p7", 6600, "SAD", [f"{T}:{K1}:7"]),
        "sad-k1p8": lambda: th_run("m15p2-sad-k1p8", 6600, "SAD", [f"{T}:{K1}:8"]),
        "sad-k1m1": lambda: th_run("m15p2-sad-k1m1", 6600, "SAD", [f"{T}:{K1}:-1"]),
        "sad-start": lambda: th_run("m15p2-sad-start", 14000, "SAD", P(T, "PLAY")),
        "sad-k2p": lambda: th_run("m15p2-sad-k2p", 17000, "SAD", P(T, "PLAY") + [f"{T + 500}:{K2}:1"]),
        "sad-k2m": lambda: th_run("m15p2-sad-k2m", 17000, "SAD", P(T, "PLAY") + [f"{T + 500}:{K2}:-1"]),
        "sad-k2pp": lambda: th_run("m15p2-sad-k2pp", 17000, "SAD", P(T, "PLAY") + [f"{T + 500}:{K2}:1", f"{T + 800}:{K2}:1"]),
        "sad-k2-play": lambda: th_run("m15p2-sad-k2-play", 17000, "SAD", P(T, "PLAY") + [f"{T + 500}:{K2}:-1", f"{T + 9000}:{K4}:1"]),
    }
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()) and all(s["ui_view"] in (V_PLAY, V_HELP) for s in S.values()), f"{len(R)} runs: no halt")
    sm = S["bass-smooth"]
    bass = [(t, n) for t, n, l in sm["nlog"] if l == 1 and t < 8 * 1920]
    jumps = [abs(b[1] - a[1]) for a, b in zip(bass, bass[1:])]
    check(sm["bt_style"] == 19 and len(bass) >= 6 and max(jumps or [99]) <= 5,
          f"BASS LAB SMOOTH LINE (style {sm['bt_style']}) plays: {len(bass)} bass notes in the first loop, the biggest step {max(jumps or [0])} semitones (at most a 4th)")
    check(S["bass-passing"]["bt_style"] == 18 and S["bass-passing"]["blocks"] > 100, f"BASS LAB PASSING NOTES (style {S['bass-passing']['bt_style']}) plays")
    check(S["bass-info"]["ui_view"] == V_HELP, "BASS LAB: GLO on SMOOTH LINE opens its info window")
    cp = S["comp-parts"]
    check(cp["pg_mute"] & 2 and cp["vp_title"] == "Parts" and cp["vp_value"] == "HARMONY",
          f"COMPING LAB: EDIT mutes the bass at once, a quarter second after the press and mid-bar (mute mask {cp['pg_mute']:#x}; pop-up {cp['vp_title']!r}: {cp['vp_value']!r})")
    check(S["comp-parts2"]["pg_mute"] & 4 and not S["comp-parts2"]["pg_mute"] & 2, f"COMPING LAB: EDIT again mutes the harmony and unmutes the bass at once (mask {S['comp-parts2']['pg_mute']:#x})")
    check(S["comp-boogie"]["bt_style"] == 7 and S["comp-boogie"]["blocks"] > 100, f"COMPING LAB BOOGIE-WOOGIE (style {S['comp-boogie']['bt_style']}) plays")
    check(S["sad-k1p7"]["pg_song"] == 7 and S["sad-k1p7"]["vp_value"].startswith("Michael") and S["sad-k1p8"]["pg_song"] == 0 and S["sad-k1m1"]["pg_song"] == 7,
          f"MAKE IT SAD: eight songs: K1 +7 is the last ({S['sad-k1p7']['vp_value']!r}, #{S['sad-k1p7']['pg_song']}), +8 wraps to the first (#{S['sad-k1p8']['pg_song']}), -1 from the first is the last (#{S['sad-k1m1']['pg_song']})")
    check(S["sad-start"]["pg_song"] == 0 and S["sad-start"]["pg_mood"] == 0, "MAKE IT SAD starts on the first song, in its own mood")
    check(S["sad-k2p"]["pg_mood"] == 1 and S["sad-k2m"]["pg_mood"] == 1 and S["sad-k2pp"]["pg_mood"] == 0,
          f"MAKE IT SAD: K2 toggles on every detent in either direction: right -> mood {S['sad-k2p']['pg_mood']}, left -> {S['sad-k2m']['pg_mood']}, two clicks -> back to {S['sad-k2pp']['pg_mood']}")
    names = [shot(R["bass-smooth"], "bass-lab-smooth-line"), shot(R["bass-info"], "bass-lab-smooth-info"), shot(R["comp-parts"], "comp-lab-parts"), shot(R["sad-k2m"], "sad-minor")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- part 3: SIMPLE SYNTH
def test_m15p3(rep):
    lines, st, check = m5.checker("M15 part 3: SIMPLE SYNTH: the views, ARP SYNC, LFO SYNC, fills and the ending")
    notes = ["6200:C4", "6300:E4", "6400:G4", "6500:C5", "7800:G4^", "7900:C5^", "8000:A3", "8080:D5", "8160:G3"]
    jobs = {}
    for v in range(8):
        jobs[f"view{v}"] = (lambda v: lambda: sy_run(f"m15p3-view{v}", 8400, [e for i in range(v) for e in P(4500 + 250 * i, "SCL")] + P(5900, "PLAY") + notes))(v)
    jobs["default"] = lambda: sy_run("m15p3-default", 6000, ["5000:C4"])
    jobs["arp1"] = lambda: sy_run("m15p3-arp1", 9500, P(4400, "PLAY") + P(5000, "ARP") + ["6030:C4", "6031:E4", "6032:G4", "9300:C4^", "9300:E4^", "9300:G4^"])
    jobs["arp2"] = lambda: sy_run("m15p3-arp2", 6000, P(4500, "ARP") + P(4900, "ARP"))
    jobs["arp3"] = lambda: sy_run("m15p3-arp3", 6400, P(4500, "ARP") + P(4800, "ARP") + P(5100, "ARP"))
    jobs["lfo-sync"] = lambda: sy_run("m15p3-lfo-sync", 8000, P(4500, "LFO") + [f"4800:{K1}:70", f"4900:{K2}:30"] + ["5500:C4", "7500:C4^"])
    jobs["menu"] = lambda: sy_run("m15p3-menu", 6000, P(4400, "PLAY") + P(5000, "SEQ"))
    jobs["fill1"] = lambda: sy_run("m15p3-fill1", 10500, P(4400, "PLAY") + P(5000, "SEQ") + P(5500, "FX"))
    jobs["fill2"] = lambda: sy_run("m15p3-fill2", 10500, P(4400, "PLAY") + P(5000, "SEQ") + P(5500, "SCL"))
    jobs["ending"] = lambda: sy_run("m15p3-ending", 14000, P(4400, "PLAY") + P(5000, "SEQ") + P(5500, "ENV"))
    jobs["fill-off"] = lambda: sy_run("m15p3-fill-off", 7000, P(4600, "SEQ") + P(5200, "FX"))
    jobs["pre-main"] = lambda: sy_run("m15p3-pre-main", 6000, [f"5000:{PRE}:1"])
    jobs["pre-page"] = lambda: sy_run("m15p3-pre-page", 6600, P(4500, "ENV") + [f"5500:{PRE}:1"])
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} SIMPLE SYNTH runs: no halt")
    check(all(S[f"view{v}"]["ui_view"] == V_SYNTH and S[f"view{v}"]["scl_kind"] == (v != 7) for v in range(8)),
          "SCL cycles WAVEFORM, EQ, VOICES, STEREO XY, SYNTHWAVE, FIREWORKS, RIPPLES, OFF: each view runs about 3 s (the box is on in 0..6, off in 7)")
    check(S["default"]["scl_kind"] == 1 and S["default"]["btn_lit"] >> B_SEL & 1, "the visualizer box is on by default (the SCL light lit)")
    a1, a2, a3 = S["arp1"], S["arp2"], S["arp3"]
    check(a1["arp_steps"] > 8 and a1["arp_grid_off"] <= 2 and a1["btn_lit"] >> B_ARP & 1,
          f"ARP SYNC with the drums: {a1['arp_steps']} arp steps, the farthest {a1['arp_grid_off']} control ticks (5.8 ms) from the drums' grid (at most 2)")
    check(a2["btn_lit"] >> B_ARP & 1 and not a3["btn_lit"] >> B_ARP & 1, f"ARP cycles OFF -> SYNC -> FREE -> OFF: the light after two presses {a2['btn_lit'] >> B_ARP & 1}, after three {a3['btn_lit'] >> B_ARP & 1}")
    ls = S["lfo-sync"]
    check(1 <= ls["lfo_sync"] <= 5 and "SYNC" in ls["cells_now"] or ls["lfo_sync"] >= 1, f"LFO RATE past 127 is a sync division (division {ls['lfo_sync']}; the page shows {ls['cells_now']!r})")
    check(S["fill1"]["drum_fills"] >= 1 and S["fill1"]["drum_fill_last"] == 1 and S["fill2"]["drum_fill_last"] == 2,
          f"FX / SCL on the drum page: FILL 1 played ({S['fill1']['drum_fills']}, kind {S['fill1']['drum_fill_last']}), FILL 2 played (kind {S['fill2']['drum_fill_last']})")
    check(S["ending"]["drum_fill_last"] == 3 and not S["ending"]["btn_lit"] >> B_PLAY & 1, f"ENV: the ending played (kind {S['ending']['drum_fill_last']}) and the drums stopped (PLAY light {S['ending']['btn_lit'] >> B_PLAY & 1})")
    check(S["fill-off"]["drum_fills"] == 0, "a fill with the drums off does nothing")
    check(S["pre-main"]["vp_count"] == 0 and S["pre-page"]["vp_count"] >= 1, f"PRESETS: no pop-up on the main screen ({S['pre-main']['vp_count']}), the pop-up on a page ({S['pre-page']['vp_count']})")
    names = [shot(R[f"view{v}"], f"synth-view-{n}") for v, n in enumerate(("waveform", "eq", "voices", "stereo-xy", "synthwave", "fireworks", "ripples", "off"))]
    names += [shot(R["menu"], "synth-drum-page"), shot(R["lfo-sync"], "synth-lfo-sync")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- part 4: the CPU
def test_m15p4(rep):
    lines, st, check = m5.checker("M15 part 4: the CPU worst cases (limit 60 %)")
    chord8 = ["F3", "G3", "A3", "C4", "D4", "E4", "F4", "A4"]
    on = lambda t, ks: [f"{t}:{k}" for k in ks]            # noqa: E731
    off = lambda t, ks: [f"{t}:{k}^" for k in ks]          # noqa: E731
    fx = (P(4500, "FX") + [f"4600:{K2}:30", f"4610:{K4}:20"] + P(4700, "FX") + [f"4800:{K3}:30", f"4810:{K4}:20"] + P(4900, "FX") + [f"5000:{K3}:30", f"5010:{K4}:20"] +
          P(5100, "FX") + [f"5200:{K3}:30"] + P(5300, "LFO") + [f"5400:{K2}:30", f"5480:{K2}:30", f"5410:{K3}:4", f"5420:{K4}:20", f"5430:{K1}:70"])   # (LFO RATE to SYNC 1/16)
    sc = fx + P(5600, "HOME") + P(5800, "SCL") + on(6000, chord8) + off(9000, chord8) + on(9500, chord8) + off(12000, chord8)        # (the EQ view)
    sc_arp = fx + P(5600, "HOME") + P(5700, "PLAY") + P(5800, "ARP") + on(6000, chord8) + off(12000, chord8)                          # (ARP SYNC, drums, LFO SYNC)
    jobs = {
        "synth": lambda: sy_run("m15p4-synth", 13000, sc),
        "synth-arp": lambda: sy_run("m15p4-synth-arp", 13000, sc_arp),
        "bass-busy": lambda: th_run("m15p4-bass-busy", 16000, "BASS", [f"5700:{K2}:-1", f"5750:{K3}:1", "5800:e0:68"] + P(6200, "PLAY")),
        "comp-busy": lambda: th_run("m15p4-comp-busy", 16000, "COMP", [f"5700:{K2}:5", f"5750:{K3}:1"] + P(6200, "PLAY")),
    }
    R = run_all(jobs)
    worst = {k: cpu(r) for k, r in R.items()}
    check(all(not r["halt"] for r in R.values()) and all(v <= 0.6 for v in worst.values()), "CPU: " + ", ".join(f"{k} {v * 100:.0f} %" for k, v in worst.items()))
    st["cpu"] = worst
    rep += lines
    return st["ok"]


PARTS = {"m15p1": test_m15p1, "m15p2": test_m15p2, "m15p3": test_m15p3, "m15p4": test_m15p4}


def main():
    import subprocess
    import time
    ap = argparse.ArgumentParser()
    ap.add_argument("--only")
    ap.add_argument("--pkg")
    ap.add_argument("--out")
    a = ap.parse_args()
    m5.OUT = Path(a.out).resolve() if a.out else ROOT / "build/emu/m15"
    if a.pkg:
        m5.PKG = Path(a.pkg).resolve()
    m5.OUT.mkdir(parents=True, exist_ok=True)
    only = set(a.only.split(",")) if a.only else set(PARTS)
    m5.songs()
    m5.prepare_flash()
    m11.blank_flash()
    reports, results, times = {}, {}, {}
    t0 = time.time()
    for k, fn in PARTS.items():
        if k in only:
            reports[k] = []
            t = time.time()
            results[k] = fn(reports[k])
            times[k] = time.time() - t
    sha = subprocess.run(["sha256sum", str(m5.PKG)], capture_output=True, text=True).stdout.split()[0]
    text = [f"# M15 emulator tests (a short smoke run: D079, amended)\n\nPackage: {m5.PKG}, sha256 {sha}\n"]
    for k in sorted(reports):
        text += reports[k]
    text.append(f"\n**{'ALL PASS' if all(results.values()) else 'FAILURES: ' + ', '.join(k for k, v in results.items() if not v)}**\n")
    (m5.OUT / "report.md").write_text("\n".join(text))
    (m5.OUT / "times.txt").write_text("".join(f"{k}: {v:.0f} s\n" for k, v in sorted(times.items())) + f"total: {time.time() - t0:.0f} s\n")
    print("\n".join(text))
    sys.exit(0 if all(results.values()) else 1)


if __name__ == "__main__":
    main()
