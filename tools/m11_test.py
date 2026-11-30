#!/usr/bin/env python3
# m11_test.py -- Milestone M11: headless emulator tests (built on tools/m104_test.py's runner and stats; same structure). Short runs only:
# the mode screen (four items), SYNTH's new bells (LFO + GLIDE, MORPH, SCALE lock, HOLD, a saved sound), THEORY (the lessons, the WAIT
# step), the rollback (0.10.7 on the flash 0.11.0 left), and the screenshots. Never touches the FM-1.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/m11_test.py [--only m11p1,m11p2,..] [--pkg PKG] [--rollback PKG] [--out DIR]   -> DIR/report.md (default build/emu/m11)
import argparse
import shutil
import struct
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import m5_test as m5                     # noqa: E402
import m8_test as m8                     # noqa: E402
import m104_test as m104                 # noqa: E402

V_LIST, V_PLAY, V_HELP, V_SETTINGS, V_MODE, V_SYNTH, V_SETUP, V_TLIST = 0, 1, 2, 3, 6, 7, 9, 11
P = m5.press_raw
SHOTS = ROOT / "docs/step-M11"
ROLLBACK = ROOT / "build/step-M11/rollback/fm1acc-0.10.7-m104.fwsc"
TP_PLAY, TP_WAIT, TP_DONE, TP_TIMEOUT = 0, 1, 2, 3
SY = ["4050:e0:3", "4200:PLAY", "4260:PLAY^"]       # the mode screen: SELECT to SYNTH (the fourth), PLAY
TH = ["4050:e0:2", "4200:PLAY", "4260:PLAY^"]       # ... to THEORY (the third)
SAVED = {}                                          # m11p2's flash with U01 in it (for m11p4)

# --------------------------------------------------------------------------------------------- stats
# M11 appends 24 words and two texts after M10.4's five (player.h "M11")
M11_FIELDS = ("scl_kind scl_root hold mo_amt mo_vary mo_b mo_new lfo_depth glide th_on th_lesson th_step th_phase th_lights th_knobs th_stops "
              "th_resumes th_timeouts th_nocount th_cell th_cells th_prog th_style th_cplx").split()
M11_STRINGS = (("th_caption", 112), ("th_grid", 112))
_stats104 = m5.stats


def stats11(ram):
    s = _stats104(ram)
    if s is None:
        return s
    i = ram.find(b"PLST")
    while i >= 0 and struct.unpack_from("<I", ram, i + 4)[0] not in (3, 4):
        i = ram.find(b"PLST", i + 1)
    base = i + m5.STATS.size + m5.STATS4.size + 128 + (18 + 14) * 4
    at = base + 4 * len(m104.m10.M10_FIELDS) + sum(n for _, n in m104.m10.M10_STRINGS) + 48 + 64 + 48 + 4 * len(m104.M104_FIELDS)
    if at + 4 * len(M11_FIELDS) + 224 <= len(ram):
        s.update(zip(M11_FIELDS, struct.unpack_from(f"<{len(M11_FIELDS)}I", ram, at)))
        at += 4 * len(M11_FIELDS)
        for name, n in M11_STRINGS:
            s[name] = ram[at:at + n].split(b"\0")[0].decode("latin-1")
            at += n
    return s


m5.stats = stats11
cpu = m104.cpu
run_all = m104.run_all


def blank_flash():
    """a blank chip, the firmware's own defaults (a new FM-1: the built-in library only) -> its name in m5.FLASH"""
    d = m5.OUT / "flash"
    d.mkdir(parents=True, exist_ok=True)
    f = d / "empty11.bin"
    f.unlink(missing_ok=True)
    import os
    subprocess.run([str(m5.EMU), "--fwsc", str(m5.PKG), "--flash", str(f), "--bench", "1500"], env={**os.environ, "FM1_BENCH_NOKEYS": "1"},
                   capture_output=True, check=True)
    m5.FLASH["empty11"] = f
    return "empty11"


def sy_run(name, ms, sc, flash="empty11", pkg=None):
    return m5.run(name, ms, SY + sc, mode=None, flash=flash, pkg=pkg)


def th_run(name, ms, sc, lesson=0, step=0, flash="empty11"):
    """THEORY: the list, lesson `lesson` opened (stopped, step 1), then SELECT to step `step`, then sc"""
    pre = TH + ([f"4400:e0:{lesson}"] if lesson else []) + P(4600, "PLAY") + ([f"4900:e0:{step}"] if step else [])
    return m5.run(name, ms, pre + sc, mode=None, flash=flash)


def hold_home(ms):
    return [f"{ms}:HOME", f"{ms + 2300}:HOME^"]


# --------------------------------------------------------------------------------------------- m11p1
def test_m11p1(rep):
    lines, st, check = m5.checker("M11 part 1: the mode screen: four items")
    R = run_all({
        "mode": lambda: m5.run("m11p1-mode", 4700, [], mode=None, flash="empty11"),
        "clamp": lambda: m5.run("m11p1-clamp", 4700, ["4100:e0:9"], mode=None, flash="empty11"),
        "learn": lambda: m5.run("m11p1-learn", 5000, P(4300, "PLAY"), mode=None, flash="empty11"),
        "bt": lambda: m5.run("m11p1-bt", 5000, ["4050:e0:1"] + P(4300, "PLAY"), mode=None, flash="empty11"),
        "theory": lambda: m5.run("m11p1-theory", 5000, ["4050:e0:2"] + P(4300, "PLAY"), mode=None, flash="empty11"),
        "synth": lambda: m5.run("m11p1-synth", 5000, ["4050:e0:3"] + P(4300, "PLAY"), mode=None, flash="empty11"),
        "learn-home": lambda: m5.run("m11p1-learn-home", 7000, P(4300, "PLAY") + P(5000, "HOME") + P(5600, "HOME"), mode=None, flash="empty11"),
        "bt-home": lambda: m5.run("m11p1-bt-home", 7000, ["4050:e0:1"] + P(4300, "PLAY") + P(5200, "HOME"), mode=None, flash="empty11"),
        "theory-home": lambda: m5.run("m11p1-theory-home", 7000, ["4050:e0:2"] + P(4300, "PLAY") + P(5200, "HOME"), mode=None, flash="empty11"),
        "synth-home": lambda: m5.run("m11p1-synth-home", 7000, ["4050:e0:3"] + P(4300, "PLAY") + P(5200, "HOME"), mode=None, flash="empty11"),
        "theory-hold": lambda: m5.run("m11p1-theory-hold", 8500, ["4050:e0:2"] + P(4300, "PLAY") + P(4900, "PLAY") + hold_home(5600), mode=None,
                                       flash="empty11"),
    })
    S = {k: r["stats"] for k, r in R.items()}
    check(S["mode"]["ui_view"] == V_MODE and S["mode"]["mode_sel"] == 0 and S["clamp"]["mode_sel"] == 3 and not any(r["halt"] for r in R.values()),
          f"the mode screen: the cursor starts on SONG LEARN ({S['mode']['mode_sel']}); SELECT turned 9 clicks stops on the fourth item ({S['clamp']['mode_sel']}) "
          f"(m11p1-mode.png)")
    check(S["learn"]["ui_view"] == V_LIST and S["learn"]["mode"] == 1 and S["bt"]["ui_view"] == V_SETUP and S["bt"]["mode"] == 3 and
          S["theory"]["ui_view"] == V_TLIST and S["theory"]["mode"] == 4 and S["theory"]["th_on"] == 1 and S["synth"]["ui_view"] == V_SYNTH and
          S["synth"]["mode"] == 2,
          f"each mode opens: SONG LEARN (view {S['learn']['ui_view']}), BACKTRACK ({S['bt']['ui_view']}), THEORY's list ({S['theory']['ui_view']}), "
          f"SYNTH ({S['synth']['ui_view']})")
    check(all(S[k]["ui_view"] == V_MODE and S[k]["mode"] == 0 for k in ("learn-home", "bt-home", "theory-home", "synth-home", "theory-hold")) and
          S["learn-home"]["mode_switches"] == 1 and S["theory-home"]["mode_switches"] == 1,
          "HOME returns to the mode screen: SONG LEARN (two taps: the folders, then the screen), BACKTRACK, THEORY's list, SYNTH (one tap each), and "
          f"held 2 s from a THEORY step (views {[S[k]['ui_view'] for k in ('learn-home', 'bt-home', 'theory-home', 'synth-home', 'theory-hold')]})")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m11p2
CHORD8 = ["C3", "E3", "G3", "C4", "E4", "G4", "B3", "D4"]      # eight keys (F3 .. G5 is the range)


def test_m11p2(rep):
    lines, st, check = m5.checker("M11 part 2: SYNTH: LFO + GLIDE, MORPH, SCALE lock, HOLD, a saved sound")
    K1, K2, K3, K4 = "e2", "e3", "e4", "e5"
    keys_on = lambda t, ks: [f"{t}:{k}" for k in ks]            # noqa: E731
    keys_off = lambda t, ks: [f"{t}:{k}^" for k in ks]          # noqa: E731
    chord8 = ["F3", "G3", "A3", "C4", "D4", "E4", "F4", "A4"]
    # the worst case for the CPU: 8 voices, every effect, the LFO on BOTH, glide: pages by ENV / EDIT / FX
    fx = (P(4500, "FX") + [f"4600:{K2}:30", f"4610:{K4}:20"] +                 # FX 1: chorus mix, tremolo depth
          P(4700, "FX") + [f"4800:{K3}:30", f"4810:{K4}:20"] +                 # FX 2: phaser mix, crush
          P(4900, "FX") + [f"5000:{K3}:30", f"5010:{K4}:20"] +                 # FX 3: delay mix, fuzz
          P(5100, "FX") + [f"5200:{K3}:30"] +                                  # FX 4: reverb mix
          P(5300, "LFO") + [f"5400:{K2}:30", f"5405:{K2}:30", f"5410:{K3}:4", f"5420:{K4}:20", f"5430:{K1}:40"])   # LFO + GLIDE: depth, BOTH, glide, rate
    cpu_sc = fx + P(5600, "HOME") + keys_on(6000, chord8) + keys_off(9000, chord8) + keys_on(9500, chord8) + keys_off(12000, chord8)
    cpu_arp = fx + P(5600, "ARP") + P(5700, "HOME") + keys_on(6000, chord8) + keys_off(11000, chord8)
    hold_off = [f"6000:C4", f"6000:E4", f"6000:G4", f"7000:C4^", f"7000:E4^", f"7000:G4^"]
    hold_on = P(4500, "GLO") + P(4700, "GLO") + ["4900:e0:2", "5000:e1:1"] + P(5200, "GLO") + hold_off
    morph = ["4500:e1:-1", f"4600:{K2}:30", f"4650:{K3}:20", f"4700:{K4}:3", f"4800:{K1}:1"]       # ALGO back from the main screen: MORPH
    save_sc = (["4500:e1:-1", f"4600:{K2}:30", f"4800:{K4}:1"] + P(5000, "LFO") + [f"5100:{K2}:40", f"5150:{K4}:15", f"5200:{K3}:1"] +
               P(5500, "SAVE") + P(6000, "SAVE"))
    R = run_all({
        "lfo-off": lambda: sy_run("m11p2-lfo-off", 5200, P(4500, "LFO") + P(4700, "LFO")),
        "lfo": lambda: sy_run("m11p2-lfo", 5800, P(4500, "LFO") + [f"4700:{K2}:30"]),
        "lfo-light0": lambda: sy_run("m11p2-lfo-light0", 5200, P(4500, "LFO")),
        "glide": lambda: sy_run("m11p2-glide", 9800, P(4500, "LFO") + [f"4700:{K4}:40"] + P(5000, "HOME") + ["6000:C4", "6600:C4^", "7200:C5", "9000:C5^"]),
        "scl1": lambda: sy_run("m11p2-scl1", 5400, P(4500, "SCL")),
        "scl-root": lambda: sy_run("m11p2-scl-root", 6200, P(4500, "SCL") + ["5000:D4", "5400:D4^"]),
        "scl-snap": lambda: sy_run("m11p2-scl-snap", 7400, P(4500, "SCL") + ["5000:D4", "5400:D4^"] + ["6800:D#4", "7000:D#4^"]),
        "morph": lambda: sy_run("m11p2-morph", 9000, morph + keys_on(6000, ["C4", "G4"]) + keys_off(8000, ["C4", "G4"])),
        "morph-a": lambda: sy_run("m11p2-morph-a", 9000, ["4500:e1:-1"] + keys_on(6000, ["C4", "G4"]) + keys_off(8000, ["C4", "G4"])),
        "hold": lambda: sy_run("m11p2-hold", 9500, hold_on),
        "nohold": lambda: sy_run("m11p2-nohold", 9500, hold_off),
        "cpu8": lambda: sy_run("m11p2-cpu8", 14000, cpu_sc),
        "cpu-arp": lambda: sy_run("m11p2-cpu-arp", 12500, cpu_arp),
        "save": lambda: sy_run("m11p2-save", 8200, save_sc),
    })
    S = {k: r["stats"] for k, r in R.items()}
    check(S["lfo-light0"]["th_on"] == 0 and S["lfo-off"]["synth_page"] == 0 and S["lfo"]["synth_page"] == 10 and
          S["lfo"]["title_now"].startswith("LFO + GLIDE - E-PIANO") and S["lfo-light0"]["synth_page"] == 10,
          f"the LFO button opens the page (page {S['lfo']['synth_page']} = LFO + GLIDE, title {S['lfo']['title_now']!r}); LFO again: the main screen "
          f"(page {S['lfo-off']['synth_page']}) (m11p2-lfo.png)")
    lit = lambda r: (r["stats"]["btn_lit"] >> 3) & 1          # noqa: E731   (the LFO button is bit 3 of the button lights)
    check(lit(R["lfo-light0"]) == 0 and lit(R["lfo"]) == 1 and S["lfo"]["lfo_depth"] == 60,
          f"the LFO light follows DEPTH: DEPTH 0: off ({lit(R['lfo-light0'])}); DEPTH {S['lfo']['lfo_depth']}: on ({lit(R['lfo'])})")
    check(S["glide"]["glide"] == 80 and S["glide"]["synth_notes"] == 2 and not R["glide"]["halt"],
          f"GLIDE {S['glide']['glide']} with two notes: 5 s with no halt, {S['glide']['synth_notes']} voices started")
    sc, sr, sn = S["scl1"], S["scl-root"], S["scl-snap"]
    check(sc["scl_kind"] == 1 and sc["vp_title"] == "Scale lock" and sc["vp_value"] == "C MAJOR" and sc["vp_sub"] == "(press a key to set the root)",
          f"SCL: the pop-up {sc['vp_title']!r} / {sc['vp_value']!r} / {sc['vp_sub']!r} (m11p2-scl.png)")
    check(sr["scl_root"] == 2 and sr["synth_notes"] == 0 and sr["vp_value"] == "D MAJOR" and sr["lit_keys"] != 0 and sr["mid_keys"] != 0 and
          sr["lit_keys"] & sr["mid_keys"] == 0 and (sr["btn_lit"] >> 1) & 1 == 1 and not R["scl-root"]["halt"],
          f"the next key (D4) sets the root ({sr['scl_root']}) and is not played ({sr['synth_notes']} voices), the pop-up now {sr['vp_value']!r}; the scale's "
          f"keys are lit (root {sr['lit_keys']:#x}, scale {sr['mid_keys']:#x}), the SCL light is on ({(sr['btn_lit'] >> 1) & 1})")
    check(sn["synth_notes"] == 1 and sn["key_note_last"] == 62 and sn["scl_kind"] == 1,
          f"in D MAJOR a D#4 (63) plays the note below it, D4 (62): last key note {sn['key_note_last']} ({sn['synth_notes']} voice started, the root press not played)")
    mo, ma = S["morph"], S["morph-a"]
    check(mo["synth_page"] == 11 and mo["mo_amt"] == 60 and mo["mo_vary"] == 80 and mo["mo_new"] >= 1 and mo["title_now"].startswith("MORPH - E-PIANO") and
          not R["morph"]["halt"] and not R["morph-a"]["halt"] and ma["mo_amt"] == 0,
          f"MORPH: the last page ({mo['synth_page']}), B {mo['mo_b']}, AMOUNT {mo['mo_amt']}, VARY {mo['mo_vary']}, NEW x{mo['mo_new']}; 5 s of keys, no halt "
          f"(m11p2-morph.png); entered and left alone, AMOUNT {ma['mo_amt']}")
    rms = lambda r, a, b: m5.rms(r["left"][int(a * m5.RATE):int(b * m5.RATE)])        # noqa: E731
    hr, nr = rms(R["hold"], 7.6, 8.8), rms(R["nohold"], 7.6, 8.8)
    check(S["hold"]["hold"] == 1 and hr > 5 * (nr + 1) and hr > 500 and not R["hold"]["halt"] and S["nohold"]["hold"] == 0,
          f"HOLD ON (the settings row): the chord released at 7 s still sounds at 8 s (rms {hr:.0f}); HOLD OFF: it has died away (rms {nr:.0f})")
    c8, ca = cpu(R["cpu8"]), cpu(R["cpu-arp"])
    check(S["cpu8"]["fx_active"] & 0x7F == 0x7F and S["cpu8"]["lfo_depth"] == 120 and S["cpu8"]["glide"] == 40 and S["cpu8"]["synth_voices_max"] >= 8 and
          not R["cpu8"]["halt"] and not R["cpu-arp"]["halt"] and max(c8, ca) <= 0.60,
          f"the worst case, 8 voices, every effect (fx {S['cpu8']['fx_active']:#x}), LFO {S['cpu8']['lfo_depth']} BOTH, GLIDE {S['cpu8']['glide']}: CPU {c8 * 100:.0f} % "
          f"(with the arp {ca * 100:.0f} %); the limit is 60 %; no halt")
    sv = R["save"]
    first = sv["stats"]
    check(first["preset_saves"] == 1 and first["preset_used"] == 1 and first["lfo_depth"] == 80 and first["glide"] == 30 and sv["ops"] == 10,
          f"a morphed sound with LFO {first['lfo_depth']} and GLIDE {first['glide']} saved to U01 ({first['preset_name']!r}, {sv['ops']} flash operations) (m11p2-save.png)")
    SAVED["flash"] = sv["flash"]
    re_ = sy_run("m11p2-restart", 5600, ["5000:e6:30"], flash=str(sv["flash"]))
    rs = re_["stats"]
    check(rs["preset_used"] == 1 and rs["preset_name"].startswith("U01") and rs["lfo_depth"] == first["lfo_depth"] and rs["glide"] == first["glide"] and
          not re_["halt"],
          f"after a restart of the emulator U01 loads with the same values: LFO DEPTH {rs['lfo_depth']}, GLIDE {rs['glide']} ({rs['preset_name']!r})")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m11p3
def test_m11p3(rep):
    lines, st, check = m5.checker("M11 part 3: THEORY: the lessons, the knobs, the WAIT step")
    PLAY0 = 5400                                    # PLAY (the count-in's bar, then the music)
    jobs = {}
    # the screens of a few steps (the grids, the lights): lesson 1 step 1, lesson 2 step 1 and 3, lesson 3 step 1, lesson 1 step 5; playing 6 s
    for lesson, step in ((0, 0), (1, 0), (2, 0), (1, 2), (0, 4)):
        sc = P(PLAY0, "PLAY")
        jobs[f"l{lesson}s{step}"] = (lambda lesson, step, sc: lambda: th_run(f"m11p3-l{lesson}s{step}", PLAY0 + 6000, sc, lesson, step))(lesson, step, sc)
    # a single run per lesson that steps through (the transitions in one run)
    for lesson in range(3):
        sc = P(PLAY0, "PLAY") + [f"{PLAY0 + 6000 * (i + 1)}:e0:1" for i in range(4)]
        jobs[f"walk{lesson}"] = (lambda lesson, sc: lambda: th_run(f"m11p3-walk{lesson}", PLAY0 + 6000 * 5 + 800, sc, lesson))(lesson, sc)
    # the knobs on lesson 1's last step (SELECT +4): K1 from {7, 28}, K2 from {POP, BALLAD, COUNTRY}, K3 and the pop-up where not enabled
    k = [f"6000:e2:1", f"6600:e2:1", f"7200:e3:1", f"7800:e3:1", f"8400:e3:1", f"9000:e3:1"]
    jobs["knobs-a"] = lambda: th_run("m11p3-knobs-a", 6200, [f"5000:e2:1"], 0, 4)
    jobs["knobs-b"] = lambda: th_run("m11p3-knobs-b", 6900, [f"5000:e2:1", f"5700:e2:1"], 0, 4)
    jobs["style1"] = lambda: th_run("m11p3-style1", 6000, [f"5000:e3:1"], 0, 4)
    jobs["style2"] = lambda: th_run("m11p3-style2", 6600, [f"5000:e3:1", f"5600:e3:1"], 0, 4)
    jobs["style3"] = lambda: th_run("m11p3-style3", 7200, [f"5000:e3:1", f"5600:e3:1", f"6200:e3:1"], 0, 4)
    jobs["style-b"] = lambda: th_run("m11p3-style-b", 6000, [f"5000:e3:-1"], 0, 4)
    jobs["notin"] = lambda: th_run("m11p3-notin", 5600, [f"5000:e2:1"], 0, 0)             # step 1 has K3 only: K1 -> "not in this step"
    jobs["k3"] = lambda: th_run("m11p3-k3", 5800, [f"5000:e4:1"], 0, 0)
    jobs["k4"] = lambda: th_run("m11p3-k4", 5800, [f"5000:e5:1"], 0, 1)
    # WAIT: lesson 1 step 3 (index 2), lesson 2 step 4 (index 3)
    jobs["w1-hang"] = lambda: th_run("m11p3-w1-hang", 21000, P(PLAY0, "PLAY"), 0, 2)
    jobs["w1-c"] = lambda: th_run("m11p3-w1-c", 25000, P(PLAY0, "PLAY") + ["20500:C4", "20800:C4^"], 0, 2)
    jobs["w1-oct"] = lambda: th_run("m11p3-w1-oct", 25000, P(PLAY0, "PLAY") + ["20500:C5", "20800:C5^"], 0, 2)
    jobs["w1-wrong"] = lambda: th_run("m11p3-w1-wrong", 25000, P(PLAY0, "PLAY") + ["20500:D4", "20800:D4^"], 0, 2)
    jobs["w1-none"] = lambda: th_run("m11p3-w1-none", 29000, P(PLAY0, "PLAY"), 0, 2)
    jobs["w2-hang"] = lambda: th_run("m11p3-w2-hang", 21000, P(PLAY0, "PLAY"), 1, 3)
    jobs["w2-a"] = lambda: th_run("m11p3-w2-a", 25000, P(PLAY0, "PLAY") + ["20500:A4", "20800:A4^"], 1, 3)
    jobs["w2-none"] = lambda: th_run("m11p3-w2-none", 29000, P(PLAY0, "PLAY"), 1, 3)
    jobs["cpu"] = lambda: th_run("m11p3-cpu", 17000, [f"5000:e3:1", f"5100:e4:2"] + P(5900, "PLAY") + ["9000:C4", "9000:E4", "9000:G4", "13000:C4^", "13000:E4^", "13000:G4^"], 2, 4)
    R = run_all(jobs, 3)
    S = {k_: r["stats"] for k_, r in R.items()}
    # lessons and steps
    bad = [(k_, v["th_lesson"], v["th_step"]) for k_, v in S.items() if k_.startswith("l") and k_[1].isdigit() and
           (v["th_on"] != 1 or v["th_lesson"] != int(k_[1]) or v["th_step"] != int(k_[3]) or R[k_]["halt"] or v["ui_view"] != V_PLAY)]
    check(not bad, f"each of the 15 steps opens on its own and plays 6 s with no halt (view {V_PLAY}, th_lesson / th_step as chosen) {bad or ''}")
    wk = [S[f"walk{i}"] for i in range(3)]
    check(all(w["th_step"] == 4 and w["th_on"] == 1 and not R[f"walk{i}"]["halt"] and w["ui_view"] == V_PLAY and w["starts"] >= 1 for i, w in enumerate(wk)),
          f"each lesson played through, 6 s a step by SELECT: the last step is shown ({[w['th_step'] for w in wk]}), no halt; progression now "
          f"{[w['th_prog'] for w in wk]}")
    check([S[f"l{i}s0"]["th_cells"] for i in range(3)] == [8, 8, 12] and S["l2s0"]["th_grid"].startswith("I C|I C|I C|I C|IV F|IV F|I C|I C|V G|IV F|I C|V G"),
          f"the chord grid: {S['l0s0']['th_cells']} boxes (lesson 1), {S['l1s0']['th_cells']} (lesson 2), {S['l2s0']['th_cells']} (lesson 3: 3 x 4): lesson 3's {S['l2s0']['th_grid']!r}")
    check(S["l0s0"]["th_grid"] == "I C|IV F|I C|V G|I C|IV F|I C|V G" and S["l1s0"]["th_grid"] == "I C|V G|vi Am|IV F|I C|V G|vi Am|IV F" and
          S["l1s2"]["th_grid"] == "i Am|bVI F|bIII C|bVII G|i Am|bVI F|bIII C|bVII G",
          f"the numerals follow the key: lesson 1 {S['l0s0']['th_grid']!r}; lesson 2 step 3 (A minor) {S['l1s2']['th_grid']!r}")
    kc = S["knobs-a"], S["knobs-b"]
    check(kc[0]["th_prog"] == 28 and kc[1]["th_prog"] == 7 and S["l0s4"]["th_prog"] == 7,
          f"K1 on the last step of lesson 1 chooses only from FOLK (7) and COUNTRY 8 (28): one click {kc[0]['th_prog']}, two {kc[1]['th_prog']}")
    st1, st2, st3, stb = S["style1"], S["style2"], S["style3"], S["style-b"]
    check((st1["th_style"], st2["th_style"], st3["th_style"], stb["th_style"]) == (3, 7, 0, 7),
          f"K2 steps through POP, BALLAD, COUNTRY only: +1 -> {st1['th_style']} (3 BALLAD), +2 -> {st2['th_style']} (7 COUNTRY), +3 -> {st3['th_style']} (0 POP), "
          f"-1 -> {stb['th_style']} (COUNTRY)")
    check(S["notin"]["popup_open"] == 1 and S["notin"]["th_prog"] == 7 and S["k3"]["th_cplx"] == 3 and S["k4"]["th_lights"] == 0 and
          S["notin"]["th_knobs"] == 4,
          f"a knob the step does not enable: K1 on step 1 (K3 only) opens the pop-up (open {S['notin']['popup_open']}) and changes nothing (prog {S['notin']['th_prog']}); "
          f"K3 where enabled: complexity {S['k3']['th_cplx']} (3 BUSY); K4 on step 2 (CHORD TONES, +1 wraps to OFF): {S['k4']['th_lights']} (m11p3-notin.png)")
    h1, c1, o1, w1, n1 = S["w1-hang"], S["w1-c"], S["w1-oct"], S["w1-wrong"], S["w1-none"]
    check(h1["th_stops"] == 1 and h1["th_phase"] == TP_WAIT and h1["pauses"] == 1 and h1["th_resumes"] == 0 and h1["mid_keys"] == 0 and h1["lit_keys"] != 0 and
          h1["th_caption"].startswith("It stops on G and hangs."),
          f"WAIT (lesson 1 step 3): the band stopped once ({h1['th_stops']}), waiting (phase {h1['th_phase']}, paused {h1['pauses']}), the keys of C lit ({h1['lit_keys']:#x}), "
          f"the caption {h1['th_caption']!r} (m11p3-w1-hang.png)")
    check(c1["th_resumes"] == 1 and c1["th_phase"] == TP_DONE and c1["th_nocount"] == 1 and c1["countins"] == 1 and c1["starts"] == 2 and
          c1["th_caption"].startswith("Home! G pulls to C") and not R["w1-c"]["halt"],
          f"the right key (C4) brings the band back from bar 1 with no count-in: resumes {c1['th_resumes']}, phase {c1['th_phase']}, resumes without a count-in "
          f"{c1['th_nocount']}, count-ins in all {c1['countins']} (the first start's), starts {c1['starts']}; caption {c1['th_caption']!r} (m11p3-w1-c.png)")
    check(o1["th_resumes"] == 1 and o1["th_phase"] == TP_DONE and o1["countins"] == 1,
          f"the same note an octave up (C5) works too (resumes {o1['th_resumes']})")
    check(w1["th_resumes"] == 0 and w1["th_phase"] == TP_WAIT and w1["pauses"] == 1 and w1["synth_notes"] == 1 and w1["countins"] == 1 and not R["w1-wrong"]["halt"],
          f"a wrong key (D4) plays ({w1['synth_notes']} voice) and does not resume (phase {w1['th_phase']}, resumes {w1['th_resumes']})")
    check(n1["th_timeouts"] == 1 and n1["th_phase"] == TP_TIMEOUT and n1["th_caption"] == "That was the home note: C" and n1["th_resumes"] == 0 and
          n1["th_nocount"] == 1 and n1["countins"] == 1,
          f"no key for 8 s: the band goes on anyway (timeouts {n1['th_timeouts']}, no count-in {n1['th_nocount']}), the caption {n1['th_caption']!r} (m11p3-w1-none.png)")
    h2, a2, n2 = S["w2-hang"], S["w2-a"], S["w2-none"]
    check(h2["th_stops"] == 1 and h2["th_phase"] == TP_WAIT and a2["th_resumes"] == 1 and a2["th_nocount"] == 1 and a2["th_caption"].startswith("Same chords as POP 1") and
          n2["th_caption"] == "That was the home note: A" and n2["th_timeouts"] == 1 and a2["countins"] == 1,
          f"lesson 2's WAIT asks for A: stopped {h2['th_stops']}, A4 resumes ({a2['th_resumes']}, caption {a2['th_caption']!r}); no key: {n2['th_caption']!r}")
    # the scale guide lights the same keys for prog 1 and 15 (lesson 2 steps 1 and 3 have SCALE lights): the mask of the notes shown
    s1, s3 = S["l1s0"], S["l1s2"]
    check(s1["lit_keys"] != 0 and s1["lit_keys"] == s3["lit_keys"], f"lesson 2: the scale's keys lit for POP 1 ({s1['lit_keys']:#x}) and for MINOR POP ({s3['lit_keys']:#x}) are the same")
    cp = S["cpu"]
    check(not R["cpu"]["halt"] and cpu(R["cpu"]) <= 0.60 and cp["th_style"] == 1 and cp["th_cplx"] == 3 and cp["bt_n"] == 42,
          f"THEORY's worst case (STUDIO, lesson 3 step 5, ROCK, BUSY, a chord on E-PIANO): CPU {cpu(R['cpu']) * 100:.0f} % (limit 60 %), no halt")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m11p4
def test_m11p4(rep, rollback):
    lines, st, check = m5.checker("M11 part 4: the rollback: 0.10.7 on the flash 0.11.0 left")
    fl = SAVED.get("flash")
    if not fl:
        check(False, "m11p2 did not leave a flash (it ran first and saved U01)")
        rep += lines
        return False
    sy = m5.run("m11p4-synth", 8000, SY + ["4600:e6:30", "5400:C4", "5400:G4", "7000:C4^", "7000:G4^"], mode=None, flash=str(fl), pkg=rollback)
    bt = m5.run("m11p4-bt", 5600, ["4050:e0:1"] + P(4300, "PLAY") + ["4600:e5:30"], mode=None, flash=str(fl), pkg=rollback)
    ss = sy["stats"]
    snd = m5.rms(sy["left"][int(5.8 * m5.RATE):int(6.8 * m5.RATE)])
    check(not sy["halt"] and ss["ui_view"] == V_SYNTH and ss["preset_used"] == 1 and ss["preset_name"].startswith("U01") and ss["synth_notes"] == 2 and snd > 500,
          f"0.10.7 boots on that flash and enters SYNTH, the user preset U01 is in its list (preset_used {ss['preset_used']}), chosen ({ss['preset_name']!r}) and plays "
          f"(2 voices, rms {snd:.0f}); the LFO and glide values are ignored; no halt")
    check(not bt["halt"] and bt["stats"]["vp_value"].startswith("U01"),
          f"in 0.10.7's BACKTRACK K4 reaches U01 as well ({bt['stats']['vp_value']!r}); no halt")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m11p5
def test_m11p5(rep):
    lines, st, check = m5.checker("M11 part 5: screenshots (docs/step-M11/)")
    PLAY0 = 5400
    jobs = {
        "mode": lambda: m5.run("m11p5-mode", 4700, [], mode=None, flash="empty11"),
        "lfo": lambda: sy_run("m11p5-lfo", 5400, P(4500, "LFO") + ["4700:e3:30", "4750:e4:1", "4800:e5:20"]),
        "morph": lambda: sy_run("m11p5-morph", 5600, ["4500:e1:-1", "4600:e3:30", "4650:e4:20", "4700:e5:3"]),
        "scale": lambda: sy_run("m11p5-scale", 5000, P(4500, "SCL")),
        "scale-lit": lambda: sy_run("m11p5-scale-lit", 5600, P(4500, "SCL") + ["4800:D4", "5000:D4^"]),
        "tlist": lambda: m5.run("m11p5-tlist", 4800, TH, mode=None, flash="empty11"),
        "l1": lambda: th_run("m11p5-l1", PLAY0 + 6000, P(PLAY0, "PLAY"), 0, 1),
        "l1w": lambda: th_run("m11p5-l1w", 21000, P(PLAY0, "PLAY"), 0, 2),
        "l2": lambda: th_run("m11p5-l2", PLAY0 + 6000, P(PLAY0, "PLAY"), 1, 2),
        "l3": lambda: th_run("m11p5-l3", PLAY0 + 7000, P(PLAY0, "PLAY"), 2, 2),
        "l3b": lambda: th_run("m11p5-l3b", PLAY0 + 7000, P(PLAY0, "PLAY"), 2, 4),
        "notin": lambda: th_run("m11p5-notin", 5600, [f"5000:e2:1"], 0, 0),
        "help-t": lambda: th_run("m11p5-help-t", 5800, P(5000, "GLO"), 0, 0),
        "help-s": lambda: sy_run("m11p5-help-s", 5200, P(4500, "GLO")),
        "hold": lambda: sy_run("m11p5-hold", 5800, P(4500, "GLO") + P(4700, "GLO") + ["4900:e0:2"]),
    }
    R = run_all(jobs, 3)
    SHOTS.mkdir(parents=True, exist_ok=True)
    names = {"mode": "mode-screen", "lfo": "synth-lfo-glide", "morph": "synth-morph", "scale": "synth-scale-lock", "scale-lit": "synth-scale-lit",
             "tlist": "theory-list", "l1": "theory-lesson1-step2", "l1w": "theory-lesson1-wait", "l2": "theory-lesson2-step3", "l3": "theory-lesson3-step3",
             "l3b": "theory-lesson3-step5", "notin": "theory-not-in-step", "help-t": "theory-help", "help-s": "synth-help", "hold": "synth-settings-hold"}
    for k, dst in names.items():
        f = m5.OUT / f"m11p5-{k}.png"
        if f.exists():
            shutil.copy(f, SHOTS / f"{dst}.png")

    def crashed(r):          # fm1-base's crash screen: a dark red page
        px = r["lcd"].convert("RGB").resize((240, 240)).getpixel((120, 200))
        return px[0] > 120 and px[1] < 40 and px[2] < 40
    check(not any(r["halt"] or crashed(r) for r in R.values()) and all(f"{dst}.png" in [p.name for p in SHOTS.iterdir()] for dst in names.values()),
          f"{len(names)} screenshots in docs/step-M11/ ({', '.join(names.values())}), no crash screen, no halt")
    rep += lines
    return st["ok"]


PARTS = {"m11p1": test_m11p1, "m11p2": test_m11p2, "m11p3": test_m11p3, "m11p5": test_m11p5}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only")
    ap.add_argument("--pkg")
    ap.add_argument("--rollback")
    ap.add_argument("--out")
    ap.add_argument("--jobs", type=int, default=2)
    a = ap.parse_args()
    m5.OUT = Path(a.out).resolve() if a.out else ROOT / "build/emu/m11"
    if a.pkg:
        m5.PKG = Path(a.pkg).resolve()
    rollback = Path(a.rollback).resolve() if a.rollback else ROLLBACK
    m5.OUT.mkdir(parents=True, exist_ok=True)
    only = set(a.only.split(",")) if a.only else {"m11p1", "m11p2", "m11p3", "m11p4", "m11p5"}
    blank_flash()
    reports, results, times = {}, {}, {}
    from concurrent.futures import ThreadPoolExecutor
    t0 = time.time()

    def timed(k, fn, *args):
        t = time.time()
        r = fn(*args)
        times[k] = time.time() - t
        return r
    with ThreadPoolExecutor(a.jobs) as pool:
        futs = {}
        for k, fn in PARTS.items():
            if k in only:
                reports[k] = []
                futs[k] = pool.submit(timed, k, fn, reports[k])
        for k, f in futs.items():
            results[k] = f.result()
    if "m11p4" in only:                       # after m11p2: it needs the flash U01 was saved to
        if "m11p2" not in only:
            SAVED["flash"] = None
        reports["m11p4"] = []
        results["m11p4"] = timed("m11p4", test_m11p4, reports["m11p4"], rollback)
    sha = subprocess.run(["sha256sum", str(m5.PKG)], capture_output=True, text=True).stdout.split()[0]
    text = [f"# M11 emulator tests\n\nPackage: {m5.PKG}, sha256 {sha}\n"]
    for k in sorted(reports):
        text += reports[k]
    text.append(f"\n**{'ALL PASS' if all(results.values()) else 'FAILURES: ' + ', '.join(k for k, v in results.items() if not v)}**\n")
    (m5.OUT / "report.md").write_text("\n".join(text))
    (m5.OUT / "times.txt").write_text("".join(f"{k}: {v:.0f} s\n" for k, v in sorted(times.items())) + f"total: {time.time() - t0:.0f} s\n")
    print("\n".join(text))
    sys.exit(0 if all(results.values()) else 1)


if __name__ == "__main__":
    main()
