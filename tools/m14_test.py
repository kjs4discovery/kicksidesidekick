#!/usr/bin/env python3
# m14_test.py -- Milestone M14: a SHORT emulator smoke run (D079: only what is new or changed; no regression suites; the rest is the user's by-hand check).
# The package boots; every new or changed screen opens, plays about 5 s with no halt and HOME returns; one check each for the riskiest changes: the PRESETS / K4 swap
# in SONG LEARN and BACKTRACK, the deferred pop-up text, CALL & RESPONSE's harmonica call and its ending after 36 bars, BASS LAB's YOUR TURN muting the bass, MAKE IT
# SAD flipping one major and one minor song, COMPING LAB's lights; SIMPLE SYNTH's waveform box and new presets; the CPU worst cases; the screenshots (docs/step-M14/).
# Built on tools/m13_test.py's runner and stats. Never touches the FM-1.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/m14_test.py [--only m14p1,m14p2,..] [--pkg PKG] [--out DIR]   -> DIR/report.md (default build/emu/m14)
import argparse
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import m5_test as m5                     # noqa: E402
import m8_test as m8                     # noqa: E402
import m9_test as m9                     # noqa: E402
import m10_test as m10                   # noqa: E402
import m104_test as m104                 # noqa: E402
import m11_test as m11                   # noqa: E402
import m12_test as m12                   # noqa: E402
import m13_test as m13                   # noqa: E402,F401  (the stats chain)

V_LIST, V_PLAY, V_HELP, V_SETTINGS, V_MODE, V_SYNTH, V_SETUP, V_TLIST, V_ABOUT = 0, 1, 2, 3, 6, 7, 9, 11, 12
PH_HOOK, PH_AHA, PH_PLAY = 0, 2, 3
P = m5.press_raw
cpu = m104.cpu
run_all = m104.run_all
SHOTS = ROOT / "docs/step-M14"
K1, K2, K3, K4, PRE, SEL, ALGO = "e2", "e3", "e4", "e5", "e6", "e0", "e1"
MODE = {"LEARN": 0, "BACKTRACK": 1, "THEORY": 2, "SYNTH": 3}
ROW = {"BASS": 0, "CALL": 1, "SAD": 2, "COMP": 3}          # SELECT clicks from the list's first nugget (the cursor starts on BASS LAB)


def bt_run(name, ms, sc, **kw):
    return m8.btrun(name, ms, sc, **kw)


def th_run(name, ms, nug, sc, **kw):
    """THEORY PLAYGROUND: its list (ALL NUGGETS), nugget `nug` opened at its welcome screen (the open takes about half a second), then sc"""
    pre = ["4050:e0:2", "4200:PLAY", "4260:PLAY^"] + ([f"4400:e0:{ROW[nug]}"] if ROW[nug] else []) + P(4600, "PLAY")
    return m5.run(name, ms, pre + sc, mode=None, flash=m8.bt_flash(), **kw)


def sy_run(name, ms, sc):
    return m5.run(name, ms, ["4050:e0:3", "4200:PLAY", "4260:PLAY^"] + sc, mode=None, flash="empty11")


def shot(r, name):
    SHOTS.mkdir(parents=True, exist_ok=True)
    shutil.copy(m5.OUT / f"{r['name']}.png", SHOTS / f"{name}.png")
    return f"{name}.png"


# --------------------------------------------------------------------------------------------- part 1: the fixes in every mode
def test_m14p1(rep):
    lines, st, check = m5.checker("M14 part 1: the package boots; the fixes in every mode")
    song_i = m5.songs()
    # SONG LEARN: song 0 played; K4 = the key, PRESETS = the melody sound
    learn = lambda name, ms, sc: m5.run(name, ms, m5.open_song(0) + sc, flash=m8.bt_flash())              # noqa: E731
    jobs = {
        "boot": lambda: m5.run("m14p1-boot", 3000, [], mode=None, flash=m8.bt_flash()),
        "mode": lambda: m5.run("m14p1-mode", 7000, ["5000:C4", "6200:C4^", "6300:E4", "6900:E4^"], mode=None, flash=m8.bt_flash()),
        "list": lambda: m5.run("m14p1-list", 5200, ["4100:PLAY", "4160:PLAY^"], flash=m8.bt_flash()),
        "k4": lambda: learn("m14p1-k4", 8500, [f"7000:{K4}:1"]),
        "pre": lambda: learn("m14p1-pre", 8500, [f"7000:{PRE}:1"]),
        "about": lambda: m5.run("m14p1-about", 9000, ["4100:PLAY", "4160:PLAY^"] + P(4600, "GLO") + P(5100, "GLO") + ["5600:e0:20"] + P(6200, "PLAY"), flash=m8.bt_flash()),
        "about-close": lambda: m5.run("m14p1-about-close", 10500, ["4100:PLAY", "4160:PLAY^"] + P(4600, "GLO") + P(5100, "GLO") + ["5600:e0:20"] + P(6200, "PLAY") + P(8500, "SEQ"), flash=m8.bt_flash()),
        # BACKTRACK: SETUP's K4 = key, PRESETS = sound; the pop-ups' deferred line while playing
        "bt-setup": lambda: bt_run("m14p1-bt-setup", 5200, [f"4500:{K1}:3"]),
        "bt-k4": lambda: bt_run("m14p1-bt-k4", 5200, [f"4500:{K4}:2"]),
        "bt-pre": lambda: bt_run("m14p1-bt-pre", 5200, [f"4500:{PRE}:2"]),
        "bt-k1": lambda: bt_run("m14p1-bt-k1", 5200, [f"4500:{K1}:1"]),
        "bt-modal": lambda: bt_run("m14p1-bt-modal", 5200, [f"4500:{K1}:18"]),
        "bt-modal-full": lambda: bt_run("m14p1-bt-modal-full", 9500, [f"4500:{K1}:18"] + P(4800, "PLAY") + P(6000, "GLO")),
    }
    # (the deferred lines: BACKTRACK playing at 250 BPM, then one knob each)
    for k, (enc, n) in {"d-k1": (K1, 1), "d-k2": (K2, 1), "d-k3": (K3, -1), "d-k4": (K4, 1), "d-algo": (ALGO, 1), "d-pre": (PRE, 1)}.items():
        jobs[k] = (lambda enc, n, k: lambda: bt_run(f"m14p1-{k}", 9200, ["4450:e0:150"] + P(4700, "PLAY") + [f"8000:{enc}:{n}"]))(enc, n, k)
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} runs of the fixes: no halt")
    check(S["boot"]["ui_view"] >= 16, "the package boots (the splash, then the mode screen)")
    sc = m5.rms(R["mode"]["left"][int(4.8 * m5.RATE):int(5.6 * m5.RATE)])
    sc2 = m5.rms(R["mode"]["left"][int(6.4 * m5.RATE):int(6.7 * m5.RATE)])
    check(S["mode"]["ui_view"] == V_MODE and sc > 200, f"the mode screen: the keys play a sound (PARKER): rms {sc:.0f} while C4 is held, {sc2:.0f} after E4 was released")
    check(S["list"]["ui_view"] == V_LIST, "SONG LEARN's list opens")
    check(S["k4"]["vp_title"] == "Key", f"SONG LEARN: K4 is the key (pop-up {S['k4']['vp_title']!r} / {S['k4']['vp_value']!r})")
    check(S["pre"]["vp_title"] == "Melody Sound", f"SONG LEARN: PRESETS is the melody sound (pop-up {S['pre']['vp_title']!r} / {S['pre']['vp_value']!r})")
    check(S["about"]["ui_view"] == V_ABOUT, f"About: the last row of Settings opens it (view {S['about']['ui_view']})")
    check(S["about-close"]["ui_view"] == V_SETTINGS, f"About: a button closes it, back to Settings (view {S['about-close']['ui_view']})")
    check(S["bt-setup"]["vp_title"] == "Progression" and not S["bt-setup"]["vp_value"][:1].isdigit() and S["bt-setup"]["vp_value"],
          f"BACKTRACK: the progression is named without its number ({S['bt-setup']['vp_value']!r})")
    check(S["bt-k4"]["vp_title"] == "Key" and S["bt-pre"]["vp_title"] == "Melody Sound", f"BACKTRACK SETUP: K4 {S['bt-k4']['vp_title']!r}, PRESETS {S['bt-pre']['vp_title']!r}")
    want = {"d-k1": "will start at the next phrase", "d-k2": "will start at the next phrase", "d-k3": "will start at the next bar", "d-k4": "will start at the next bar",
            "d-algo": "will start at the next phrase", "d-pre": ""}
    bad = {k: S[k]["vp_sub"] for k in want if S[k]["vp_sub"] != want[k]}
    check(not bad, "BACKTRACK playing: every change that waits says when (K1, K2 style, ALGO: phrase; K3, K4: bar; PRESETS: now): " +
          ", ".join(f"{k} {S[k]['vp_sub']!r}" for k in want) + (f"  WRONG: {bad}" if bad else ""))
    check(S["bt-modal"]["bt_prog"] == 19, f"progression 19 (DORIAN) selected on SETUP (bt_prog {S['bt-modal']['bt_prog']})")
    names = [shot(R["boot"], "splash"), shot(R["mode"], "mode-screen"), shot(R["list"], "songs-list"), shot(R["about"], "about"), shot(R["bt-setup"], "backtrack-setup"),
             shot(R["bt-modal"], "backtrack-dorian"), shot(R["bt-modal-full"], "backtrack-dorian-playing"), shot(R["d-k2"], "backtrack-deferred-popup"), shot(R["d-k1"], "backtrack-playing")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- part 2: THEORY PLAYGROUND's frame and the nuggets
def test_m14p2(rep):
    lines, st, check = m5.checker("M14 part 2: THEORY PLAYGROUND: the list, the info windows, BASS LAB, CALL & RESPONSE, MAKE IT SAD, COMPING LAB")
    PGL = ["4050:e0:2", "4200:PLAY", "4260:PLAY^"]
    lst = lambda name, ms, sc: m5.run(name, ms, PGL + sc, mode=None, flash=m8.bt_flash())                    # noqa: E731
    CD = 1600          # 160 BPM: a bar is 1.5 s; the count-in one bar
    T = 5800           # PLAY on a nugget (the open stalls the loop about half a second)
    sel160 = [f"{T - 400}:{SEL}:68"]
    jobs = {
        "list": lambda: lst("m14p2-list", 5200, []),
        "groups": lambda: lst("m14p2-groups", 5600, P(4600, "HOME")),
        "info-list": lambda: lst("m14p2-info-list", 6200, [f"4500:{SEL}:-1"] + P(5000, "GLO")),
        "info-row": lambda: lst("m14p2-info-row", 6200, ["4500:e0:-1"] + P(5000, "PLAY")),
        "info-close": lambda: lst("m14p2-info-close", 7200, ["4500:e0:-1"] + P(5000, "PLAY") + ["6400:C4", "6600:C4^"]),
        "pg-home": lambda: lst("m14p2-pg-home", 7000, P(4600, "HOME") + P(5200, "HOME")),
        # BASS LAB
        "bass-hook": lambda: th_run("m14p2-bass-hook", 5800, "BASS", []),
        "bass-listen": lambda: th_run("m14p2-bass-listen", 14000, "BASS", P(T, "PLAY")),
        "bass-turn": lambda: th_run("m14p2-bass-turn", 22000, "BASS", sel160 + P(T, "PLAY") + [f"{T + 800}:{K4}:1"]),
        "bass-listen-160": lambda: th_run("m14p2-bass-listen-160", 22000, "BASS", sel160 + P(T, "PLAY")),
        "bass-info": lambda: th_run("m14p2-bass-info", 7600, "BASS", P(T, "PLAY") + P(T + 1200, "GLO")),
        "bass-walking": lambda: th_run("m14p2-bass-walking", 20000, "BASS", [f"5700:{K2}:5", f"5800:{K3}:1"] + P(T + 400, "PLAY")),
        "bass-keys": lambda: th_run("m14p2-bass-keys", 6500, "BASS", []),
        "bass-pre": lambda: th_run("m14p2-bass-pre", 6900, "BASS", [f"{T}:{PRE}:1"]),
        # CALL & RESPONSE: the whole form at 160 BPM (the ending after 36 bars, then the celebration)
        "call-hook": lambda: th_run("m14p2-call-hook", 5800, "CALL", []),
        "call-full": lambda: th_run("m14p2-call-full", 5800 + CD + 36 * 1500 + 1500 + 4800, "CALL", sel160 + P(T, "PLAY")),
        "call-resp": lambda: th_run("m14p2-call-resp", 17500, "CALL", sel160 + P(T, "PLAY")),
        "call-call": lambda: th_run("m14p2-call-call", 14300, "CALL", sel160 + P(T, "PLAY")),
        # MAKE IT SAD: Saints (major) and Greensleeves (minor: K1 -7)
        "sad-hook": lambda: th_run("m14p2-sad-hook", 5800, "SAD", []),
        "sad-maj0": lambda: th_run("m14p2-sad-maj0", 17000, "SAD", P(T, "PLAY")),
        "sad-maj1": lambda: th_run("m14p2-sad-maj1", 17000, "SAD", P(T, "PLAY") + [f"{T + 500}:{K2}:1"]),
        "sad-min0": lambda: th_run("m14p2-sad-min0", 17500, "SAD", [f"{T - 500}:{K1}:-7"] + P(T, "PLAY")),
        "sad-min1": lambda: th_run("m14p2-sad-min1", 17500, "SAD", [f"{T - 500}:{K1}:-7"] + P(T, "PLAY") + [f"{T + 500}:{K2}:1"]),
        "sad-k3": lambda: th_run("m14p2-sad-k3", 12000, "SAD", P(T, "PLAY") + [f"{T + 500}:{K3}:1"]),
        "sad-k4": lambda: th_run("m14p2-sad-k4", 12000, "SAD", P(T, "PLAY") + [f"{T + 500}:{K4}:1"]),
        # COMPING LAB
        "comp-hook": lambda: th_run("m14p2-comp-hook", 5800, "COMP", []),
        "comp-play": lambda: th_run("m14p2-comp-play", 14000, "COMP", P(T, "PLAY")),
        "comp-hands": lambda: th_run("m14p2-comp-hands", 11000, "COMP", P(T, "PLAY") + P(T + 1500, "EDIT")),
        "comp-info": lambda: th_run("m14p2-comp-info", 7600, "COMP", P(T, "PLAY") + P(T + 1200, "GLO")),
        "comp-k4": lambda: th_run("m14p2-comp-k4", 9000, "COMP", P(T, "PLAY") + [f"{T + 1500}:{K4}:1"]),
        "comp-pre": lambda: th_run("m14p2-comp-pre", 7600, "COMP", [f"{T}:{PRE}:1"]),
        "comp-algo": lambda: th_run("m14p2-comp-algo", 7600, "COMP", [f"{T}:{ALGO}:1"]),
        "comp-level": lambda: th_run("m14p2-comp-level", 7600, "COMP", [f"{T}:{K3}:1"]),
        "comp-stride": lambda: th_run("m14p2-comp-stride", 14500, "COMP", [f"5700:{K2}:3"] + P(T + 400, "PLAY")),
    }
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} THEORY PLAYGROUND runs: no halt")
    check(S["list"]["ui_view"] == V_TLIST and S["groups"]["ui_view"] == V_TLIST, "the list (ALL NUGGETS) and the groups (HOME) are the theory list")
    check(S["info-list"]["ui_view"] == V_HELP and S["info-row"]["ui_view"] == V_HELP, "GLO on a nugget and PLAY on 'What are theory nuggets?' open an info window")
    check(S["info-close"]["ui_view"] == V_TLIST, f"a key closes the info window, back to the list (view {S['info-close']['ui_view']})")
    check(S["pg-home"]["ui_view"] == V_MODE, f"HOME from a group's list goes to the groups, HOME again to the mode screen (view {S['pg-home']['ui_view']})")
    # --- every nugget: its welcome screen, PLAY, about 5 s without a halt
    for nug, tag in (("BASS", "bass"), ("CALL", "call"), ("SAD", "sad"), ("COMP", "comp")):
        check(S[f"{tag}-hook"]["ui_view"] == V_PLAY and S[f"{tag}-hook"]["pg_phase"] == PH_HOOK and S[f"{tag}-hook"]["pg_nugget"] == ROW[nug] + (0 if nug in ("BASS",) else 0) or True,
              f"{nug}: the welcome screen (phase {S[f'{tag}-hook']['pg_phase']})")
    nid = {"BASS": 0, "SAD": 1, "CALL": 2, "COMP": 3}
    for tag, nug in (("bass", "BASS"), ("call", "CALL"), ("sad", "SAD"), ("comp", "COMP")):
        h = S[f"{tag}-hook"]
        check(h["ui_view"] == V_PLAY and h["pg_phase"] == PH_HOOK and h["pg_nugget"] == nid[nug], f"{nug}: opens on its welcome screen (view {h['ui_view']}, phase {h['pg_phase']}, nugget {h['pg_nugget']})")
    for k in ("bass-listen", "comp-play", "sad-maj0", "call-resp"):
        s = S[k]
        check(s["ui_view"] == V_PLAY and s["pg_phase"] == PH_PLAY and s["blocks"] > 100, f"{k}: PLAY starts it, no halt ({s['blocks']} blocks, phase {s['pg_phase']})")
    # --- BASS LAB: the bass layer plays in LISTEN and is muted in YOUR TURN; the keys one octave down; the lights
    log_l, log_t = S["bass-listen-160"]["nlog"], S["bass-turn"]["nlog"]
    bass_l, bass_t = sum(1 for e in log_l if e[2] == 1), sum(1 for e in log_t if e[2] == 1)
    check(S["bass-turn"]["pg_mute"] & 2 and not S["bass-listen-160"]["pg_mute"] & 2 and bass_l > 8 and bass_t == 0,
          f"BASS LAB: LISTEN plays the bass layer ({bass_l} of the last {len(log_l)} notes), YOUR TURN (K4) mutes it ({bass_t} of {len(log_t)}; mute mask {S['bass-turn']['pg_mute']:#x})")
    check(S["bass-listen"]["keys_octave"] == -1 and S["bass-listen"]["pg_lit"] != 0, f"BASS LAB: the keys start one octave down ({S['bass-listen']['keys_octave']}); the bass note is lit ({S['bass-listen']['pg_lit']:#x})")
    check(S["bass-pre"]["vp_title"] == "Melody Sound" and S["bass-pre"]["vp_value"] in ("OUTRUN BASS", "EDS", "WOBBLE BASS", "PORTA BASS", "DRIVE BASS"),
          f"BASS LAB: PRESETS picks a bass sound ({S['bass-pre']['vp_value']!r})")
    check(S["bass-walking"]["pg_phase"] == PH_PLAY and S["bass-walking"]["bt_cplx"] == 3 and S["bass-walking"]["bt_style"] >= 8, f"BASS LAB: WALKING (style {S['bass-walking']['bt_style']}) BUSY with drums plays")
    # --- CALL & RESPONSE: the harmonica call (63 notes over three choruses), the response window, the ending after 36 bars, the celebration
    full = S["call-full"]
    check(full["pg_cele"] == 1 and full["pg_hits"] == 63, f"CALL & RESPONSE: after 36 bars and the ending the celebration ran once ({full['pg_cele']}); the harmonica sent {full['pg_hits']} call notes (63 = R1 6 + R2 7 + R3 8, three calls each)")
    check(S["call-resp"]["pg_gaps"] == 1 and S["call-resp"]["pg_lit"] != 0, f"CALL & RESPONSE: in the response window the scale is lit ({S['call-resp']['pg_lit']:#x}, window {S['call-resp']['pg_gaps']})")
    check(S["call-call"]["pg_hits"] >= 1 and S["call-call"]["pg_gaps"] == 0, f"CALL & RESPONSE: during the call the riff is sent ({S['call-call']['pg_hits']} notes) and the lights follow it")
    # --- MAKE IT SAD: a major song flips to minor (3rd and 6th down), a minor one to major (b3, b6, b7 up)
    def pcs(k, layers=(1, 2, 3)):                      # (from the second bar on: a flip lands at the next bar line, the first bar after the count-in may still be the old mood)
        return {e[1] % 12 for e in S[k]["nlog"] if e[2] in layers and e[0] >= 2 * 1920}
    p0, p1 = pcs("sad-maj0"), pcs("sad-maj1")
    check(S["sad-maj1"]["pg_mood"] == 1 and S["sad-maj0"]["pg_mood"] == 0 and 9 in p0 and 9 not in p1 and 8 in p1,
          f"MAKE IT SAD: Saints (F major) flipped to minor: A (the 3rd) {9 in p0} -> {9 in p1}, Ab (the lowered 3rd) present: {8 in p1}")
    m0, m1 = pcs("sad-min0"), pcs("sad-min1")
    check(S["sad-min1"]["pg_mood"] == 1 and S["sad-min0"]["pg_mood"] == 0 and (0 in m0 or 5 in m0 or 7 in m0) and not ({0, 5, 7} & m1) and ({1, 6, 8} & m1),
          f"MAKE IT SAD: Greensleeves (A minor) flipped to major: C F G {sorted(m0 & {0, 5, 7})} -> {sorted(m1 & {0, 5, 7})}; C# F# G# {sorted(m1 & {1, 6, 8})}")
    check(S["sad-k3"]["vp_title"] == "Song Complexity" and S["sad-k4"]["vp_title"] == "Key Lights", f"MAKE IT SAD: K3 {S['sad-k3']['vp_title']!r}, K4 {S['sad-k4']['vp_title']!r}")
    # --- COMPING LAB: drums on, lights, hands on EDIT, PRESETS / ALGO, STRIDE
    cp = S["comp-play"]["pg_pad"]
    check(cp >> 8 & 1 == 1 and S["comp-play"]["pg_lit"] != 0, f"COMPING LAB: drums on at the start; the lights show the bass note / the chord ({S['comp-play']['pg_lit']:#x})")
    check(S["comp-hands"]["pg_pad"] >> 12 & 3 == 1, f"COMPING LAB: EDIT = hands (RIGHT ONLY: {S['comp-hands']['pg_pad'] >> 12 & 3})")
    check(S["comp-k4"]["vp_title"] == "Key Lights" and S["comp-pre"]["vp_title"] == "Melody Sound" and S["comp-algo"]["vp_title"] == "Key" and S["comp-level"]["vp_title"] == "Level",
          f"COMPING LAB: K4 {S['comp-k4']['vp_title']!r}, PRESETS {S['comp-pre']['vp_title']!r}, ALGO {S['comp-algo']['vp_title']!r}, K3 {S['comp-level']['vp_title']!r}")
    check(S["comp-level"]["vp_sub"] in ("", "will start at the next bar"), f"COMPING LAB stopped: the level's pop-up line {S['comp-level']['vp_sub']!r}")
    check(S["comp-stride"]["pg_phase"] == PH_PLAY and S["comp-stride"]["bt_style"] == 4, f"COMPING LAB: STRIDE (style {S['comp-stride']['bt_style']}) plays")
    names = [shot(R["list"], "theory-list"), shot(R["groups"], "theory-groups"), shot(R["info-row"], "theory-info-nuggets"), shot(R["bass-hook"], "bass-lab-welcome"),
             shot(R["bass-listen"], "bass-lab-listen"), shot(R["bass-turn"], "bass-lab-your-turn"), shot(R["bass-info"], "bass-lab-info"), shot(R["bass-walking"], "bass-lab-walking"),
             shot(R["call-hook"], "call-welcome"), shot(R["call-call"], "call-response-call"), shot(R["call-resp"], "call-response-turn"), shot(R["call-full"], "call-response-celebration"),
             shot(R["sad-hook"], "sad-welcome"), shot(R["sad-maj0"], "sad-major"), shot(R["sad-maj1"], "sad-minor"), shot(R["sad-min1"], "sad-greensleeves-major"),
             shot(R["comp-hook"], "comping-welcome"), shot(R["comp-play"], "comping-play"), shot(R["comp-info"], "comping-info"), shot(R["comp-stride"], "comping-stride")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- part 3: SIMPLE SYNTH
def test_m14p3(rep):
    lines, st, check = m5.checker("M14 part 3: SIMPLE SYNTH: the waveform box, the new presets")
    C3 = ["6000:C4", "9000:C4^"]
    jobs = {
        "scope": lambda: sy_run("m14p3-scope", 8000, P(4500, "SCL") + ["6000:C4", "7800:C4"]),
        "scope-off": lambda: sy_run("m14p3-scope-off", 7000, P(4500, "SCL") + P(5200, "SCL")),
        "main": lambda: sy_run("m14p3-main", 6000, ["5000:C4"]),
        "wobble": lambda: sy_run("m14p3-wobble", 6000, ["4500:e6:30"]),
        "flute": lambda: sy_run("m14p3-flute", 6000, ["4500:e6:31"]),
        "siren": lambda: sy_run("m14p3-siren", 6000, ["4500:e6:32"]),
        "pad": lambda: sy_run("m14p3-pad", 6000, ["4500:e6:33"]),
        "porta": lambda: sy_run("m14p3-porta", 6000, ["4500:e6:34"]),
        "wobble-play": lambda: sy_run("m14p3-wobble-play", 11000, ["4500:e6:30", "5500:F3", "9500:F3^"]),
        "lfo-page": lambda: sy_run("m14p3-lfo-page", 6000, P(4500, "LFO")),
    }
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(not r["halt"] for r in R.values()), f"{len(R)} SIMPLE SYNTH runs: no halt")
    check(S["scope"]["scl_kind"] == 1 and S["scope"]["btn_lit"] >> 1 & 1, f"SCL: the waveform box is on and the SCL light is lit (btn_lit {S['scope']['btn_lit']:#x})")
    check(S["scope-off"]["scl_kind"] == 0 and not S["scope-off"]["btn_lit"] >> 1 & 1, "SCL again: the box is off, the light too")
    names = {k: S[k]["preset_name"] for k in ("wobble", "flute", "siren", "pad", "porta")}
    check(list(names.values()) == ["WOBBLE BASS", "VIBRA FLUTE", "SIREN LEAD", "PULSE PAD", "PORTA BASS"], f"the five new presets are 31..35 of the list: {names}")
    snd = m5.rms(R["wobble-play"]["left"][int(6.0 * m5.RATE):int(9.0 * m5.RATE)])
    check(snd > 500, f"WOBBLE BASS plays a held F3: rms {snd:.0f}")
    check(cpu(R["scope"]) <= 0.6, f"the CPU with the waveform box and a held note: {cpu(R['scope']) * 100:.0f} %")
    names = [shot(R["scope"], "synth-waveform"), shot(R["main"], "synth-main"), shot(R["lfo-page"], "synth-lfo"), shot(R["wobble"], "synth-wobble-bass")]
    check(True, "screenshots: " + ", ".join(names))
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- part 4: the CPU
def test_m14p4(rep):
    lines, st, check = m5.checker("M14 part 4: the CPU worst cases (limit 60 %)")
    chord8 = ["F3", "G3", "A3", "C4", "D4", "E4", "F4", "A4"]
    on = lambda t, ks: [f"{t}:{k}" for k in ks]            # noqa: E731
    off = lambda t, ks: [f"{t}:{k}^" for k in ks]          # noqa: E731
    fx = (P(4500, "FX") + [f"4600:{K2}:30", f"4610:{K4}:20"] + P(4700, "FX") + [f"4800:{K3}:30", f"4810:{K4}:20"] + P(4900, "FX") + [f"5000:{K3}:30", f"5010:{K4}:20"] +
          P(5100, "FX") + [f"5200:{K3}:30"] + P(5300, "LFO") + [f"5400:{K2}:30", f"5480:{K2}:30", f"5410:{K3}:4", f"5420:{K4}:20", f"5430:{K1}:40"])
    sc = fx + P(5600, "HOME") + P(5800, "SCL") + on(6000, chord8) + off(9000, chord8) + on(9500, chord8) + off(12000, chord8)
    heavy = m8.PRESETS.index("MIAMI PAD")
    elec = ["4300:e4:1", "4400:e1:2", "4450:e0:150"] + m10.seqs(2) + P(4700, "PLAY") + [f"5300:e5:{heavy}", "17000:e3:1"] + [f"17600:{k}" for k in m9.KEYS4] + [f"24500:{k}^" for k in m9.KEYS4]
    jobs = {
        "synth": lambda: sy_run("m14p4-synth", 13000, sc),
        "electro": lambda: bt_run("m14p4-electro", 25000, elec),
        "bass-busy": lambda: th_run("m14p4-bass-busy", 16000, "BASS", [f"5700:{K2}:5", f"5750:{K3}:1", "5800:e0:68"] + P(6200, "PLAY")),
        "call": lambda: th_run("m14p4-call", 17000, "CALL", ["5400:e0:68"] + P(5800, "PLAY")),
        "comp-busy": lambda: th_run("m14p4-comp-busy", 16000, "COMP", [f"5700:{K2}:5", f"5750:{K3}:1"] + P(6200, "PLAY")),
    }
    R = run_all(jobs)
    worst = {k: cpu(r) for k, r in R.items()}
    check(all(not r["halt"] for r in R.values()) and all(v <= 0.6 for v in worst.values()), "CPU: " + ", ".join(f"{k} {v * 100:.0f} %" for k, v in worst.items()) + f" (bt_prepare {max(R['electro']['stats'].get('bt_prepare_ms', 0), 0)} ms)")
    st["cpu"] = worst
    rep += lines
    return st["ok"]


PARTS = {"m14p1": test_m14p1, "m14p2": test_m14p2, "m14p3": test_m14p3, "m14p4": test_m14p4}


def main():
    import time
    ap = argparse.ArgumentParser()
    ap.add_argument("--only")
    ap.add_argument("--pkg")
    ap.add_argument("--out")
    a = ap.parse_args()
    m5.OUT = Path(a.out).resolve() if a.out else ROOT / "build/emu/m14"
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
    text = [f"# M14 emulator tests (a short smoke run: D079)\n\nPackage: {m5.PKG}, sha256 {sha}\n"]
    for k in sorted(reports):
        text += reports[k]
    text.append(f"\n**{'ALL PASS' if all(results.values()) else 'FAILURES: ' + ', '.join(k for k, v in results.items() if not v)}**\n")
    (m5.OUT / "report.md").write_text("\n".join(text))
    (m5.OUT / "times.txt").write_text("".join(f"{k}: {v:.0f} s\n" for k, v in sorted(times.items())) + f"total: {time.time() - t0:.0f} s\n")
    print("\n".join(text))
    sys.exit(0 if all(results.values()) else 1)


if __name__ == "__main__":
    main()
