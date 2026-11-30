#!/usr/bin/env python3
# m13_test.py -- Milestone M13: headless emulator tests of COMPING LAB only (D079: no regression suites). Built on tools/m12_test.py's runner and stats.
# The list and the item open, HOME returns, the three nuggets still open (one smoke check each); every pattern x level plays over each progression with no halt
# and audible; the squares the screen draws match the pattern, the notes sent match the pattern; the hands; SEQ; PRESETS and SELECT; a change lands at its bar or
# phrase; the CPU; the screenshots. Never touches the FM-1.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/m13_test.py [--only m13p1,m13p2,..] [--pkg PKG] [--out DIR]   -> DIR/report.md (default build/emu/m13)
import argparse
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import m5_test as m5                     # noqa: E402
import m104_test as m104                 # noqa: E402
import m11_test as m11                   # noqa: E402
import m12_test as m12                   # noqa: E402
from fm1song.comp_patterns_data import PATTERNS   # noqa: E402

V_PLAY, V_HELP, V_MODE, V_TLIST = 1, 2, 6, 11
PH_HOOK, PH_DO, PH_PLAY = 0, 1, 3
P = m5.press_raw
cpu = m104.cpu
run_all = m104.run_all
SHOTS = ROOT / "docs/step-M13"
K1, K2, K3, K4, PRE, SEL = "e2", "e3", "e4", "e5", "e6", "e0"
NPAT = len(PATTERNS)                                 # 8: ALBERTI and STRIDE were dropped for the app-space budget (decisions-M13 M13-05)
PNAME = {p["name"]: i for i, p in enumerate(PATTERNS)}
PROGS = ("POP", "MINOR", "JAZZ", "BLUES")
PROG_NUM = (1, 15, 24, 20)
BAR_TICKS = 1920                                     # 4/4 at 480 ticks a quarter


def comp_run(name, ms, sc, **kw):
    """COMPING LAB: the list, the fourth item opened (stopped, POP, POP EIGHTHS, MEDIUM, both hands, drums off), then sc"""
    return m12.pg_run(name, ms, sc, 3, **kw)


def bar_ms(bpm):
    return 240000 / bpm


def lit_cells(img, pat, level, bar=0):
    """the squares the screen shows lit (not black at their centre), RH and LH, for the pattern and level, as strings of 0/1 per step; img: the LCD"""
    p = PATTERNS[pat]
    rh = p["levels"][level]["rh"]
    s = img.width / 240
    len_ = p["steps"] * 4
    pitch, sw = (16, 14) if p["steps"] == 3 else (12, 10)
    out = []
    for y in (117 + 13 + 9, 117 + 33 + 3):             # RH: the centre (a ghost is a dot there); LH: just inside the square's corner (its degree is drawn at the centre)
        row = ""
        for i in range(len_):
            dx = sw / 2 if y < 150 else 3
            r, g, b = img.getpixel((int((26 + i * pitch + dx) * s), int(y * s)))[:3]
            row += "1" if r + g + b > 120 else "0"
        out.append(row)
    return out


def expect_cells(pat, level, bar=0):
    p = PATTERNS[pat]["levels"][level]
    rh = p["rh"][bar % len(p["rh"])]
    lh = p["lh"][bar % len(p["lh"])]
    return "".join("0" if c == "." else "1" for c in rh), "".join("0" if c == "." else "1" for c in lh)


def steps_of(log, layer, bar, per_bar):
    """the steps (0..per_bar) with a note-on of `layer` in bar `bar` of the note log [(tick, note, layer)]"""
    return {(t % BAR_TICKS) // (BAR_TICKS // per_bar) for t, n, l in log if l == layer and t // BAR_TICKS == bar and (t % BAR_TICKS) % (BAR_TICKS // per_bar) == 0}


def marks(s, chars):
    return {i for i, c in enumerate(s) if c in chars}


# --------------------------------------------------------------------------------------------- m13p1
def test_m13p1(rep):
    lines, st, check = m5.checker("M13 part 1: COMPING LAB opens from THEORY PLAYGROUND's list, HOME returns, the three nuggets still open")
    jobs = {
        "list": lambda: m5.run("m13p1-list", 5200, m12.PG + ["4400:e0:3"], mode=None, flash="empty11"),
        "clamp": lambda: m5.run("m13p1-clamp", 5200, m12.PG + ["4400:e0:9"], mode=None, flash="empty11"),
        "open": lambda: comp_run("m13p1-open", 6800, []),
        "play": lambda: comp_run("m13p1-play", 12500, P(6300, "PLAY")),
        "home": lambda: comp_run("m13p1-home", 8500, P(6300, "PLAY") + P(7600, "HOME")),
        "hold": lambda: comp_run("m13p1-hold", 11000, P(6300, "PLAY") + m12.hold_home(7000)),
        "help": lambda: comp_run("m13p1-help", 7600, P(6400, "GLO")),
    }
    for k in range(3):
        jobs[f"n{k}"] = (lambda k: lambda: m12.pg_run(f"m13p1-n{k}", m12.T + 3500, P(m12.T, "PLAY"), k))(k)
    R = run_all(jobs)
    S = {k: r["stats"] for k, r in R.items()}
    check(S["list"]["ui_view"] == V_TLIST and S["list"]["pg_on"] == 1 and S["list"]["pg_nugget"] == 3 and not R["list"]["halt"],
          f"THEORY PLAYGROUND's list (view {S['list']['ui_view']}) (m13p1-list.png: four items, COMPING LAB the fourth)")
    o = S["open"]
    check(o["ui_view"] == V_PLAY and o["pg_nugget"] == 3 and o["pg_phase"] == PH_PLAY and o["bt_prog"] == 1 and o["bt_style"] == PNAME["POP EIGHTHS"] and
          o["bt_cplx"] == 2 and o["bt_bpm"] == PATTERNS[PNAME["POP EIGHTHS"]]["bpm"] and o["pg_mute"] == 0x09 and o["starts"] == 0 and not R["open"]["halt"],
          f"the fourth item opens COMPING LAB, stopped: progression {o['bt_prog']} (POP), pattern {o['bt_style']} (POP EIGHTHS), level {o['bt_cplx']} (MEDIUM), "
          f"{o['bt_bpm']} BPM, muted {o['pg_mute']:#x} (melody and drums), 0 starts (m13p1-open.png)")
    check(S["clamp"]["ui_view"] == V_TLIST and S["clamp"]["pg_nugget"] == 3, "SELECT turned 9 clicks stops at the fourth item")
    p = S["play"]
    check(p["starts"] == 1 and p["notes_on"][1] > 0 and p["notes_on"][2] > 0 and p["notes_on"][0] == 0 and p["notes_on"][3] == 0 and not R["play"]["halt"],
          f"PLAY starts it ({p['starts']} start): bass layer (left hand) {p['notes_on'][1]} note-ons, harmony layer (right hand) {p['notes_on'][2]}, drums {p['notes_on'][0]}, "
          f"melody {p['notes_on'][3]}: drums off and the melody silent by default, both hands play")
    h, d, hp = S["home"], S["hold"], S["help"]
    check(h["ui_view"] == V_TLIST and h["voices_after_stop"] in (0, 0xFFFFFFFF) and d["ui_view"] == V_MODE and hp["ui_view"] == V_HELP,
          f"HOME: the list (view {h['ui_view']}), the band stopped (voices {h['voices_after_stop']}); HOME held 2 s: the mode screen (view {d['ui_view']}); "
          f"GLO: the help (view {hp['ui_view']}) (m13p1-help.png)")
    for k in range(3):
        n = S[f"n{k}"]
        check(n["ui_view"] == V_PLAY and n["pg_nugget"] == k and n["starts"] == 1 and n["pg_phase"] == PH_DO and not R[f"n{k}"]["halt"],
              f"nugget {k + 1} still opens and starts (phase {n['pg_phase']}, {n['starts']} start)")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m13p2
SLOT = 11000


def sweep(name, prog):
    """over progression `prog`: every pattern x level, 4 s of music each: the knobs turned while it is stopped (the band loads at once), PLAY, 4 s, PLAY"""
    sc = [f"4900:{K1}:{prog}", f"5100:{K2}:-1", f"5200:{K3}:-2"]
    plan = []
    for s in range(NPAT * 3):
        pat, lv = divmod(s, 3)
        t = 6500 + s * SLOT
        if lv == 0 and s:
            sc += [f"{t}:{K2}:1", f"{t + 100}:{K3}:-2"]
        elif lv:
            sc += [f"{t}:{K3}:1"]
        bpm = PATTERNS[pat]["bpm"]
        go = t + 900
        start = go + bar_ms(bpm)                              # the count-in is one bar
        sc += P(go, "PLAY") + P(int(start + 4300), "PLAY")
        plan.append((pat, lv, int(start + 700), int(start + 3700)))
    return m12.pg_run(name, 6500 + NPAT * 3 * SLOT, sc, 3), plan


def test_m13p2(rep):
    lines, st, check = m5.checker("M13 part 2: every pattern x level plays 4 s over each progression: no halt, audible")
    R, plans = {}, {}
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(2) as ex:
        futs = {p: ex.submit(sweep, f"m13p2-{PROGS[p].lower()}", p) for p in range(4)}
        for p, f in futs.items():
            R[p], plans[p] = f.result()
    for p in range(4):
        r, plan = R[p], plans[p]
        s = r["stats"]
        quiet = []
        for pat, lv, a, b in plan:
            lvl = m5.rms(r["left"][int(a / 1000 * m5.RATE):int(b / 1000 * m5.RATE)])
            if lvl < 100:
                quiet.append((PATTERNS[pat]["name"], lv + 1, round(lvl)))
        check(not r["halt"] and s["starts"] == NPAT * 3 and s["bt_prog"] == PROG_NUM[p] and not quiet and s["voices_after_stop"] in (0, 0xFFFFFFFF),
              f"{PROGS[p]} (backtrack {s['bt_prog']}): {NPAT} patterns x 3 levels = {s['starts']} starts of 4 s, no halt ({r['halt']}), every one audible"
              f"{'' if not quiet else ' EXCEPT ' + str(quiet)}; the left hand {s['notes_on'][1]} note-ons, the right hand {s['notes_on'][2]}")
        check(cpu(r) <= 0.60, f"  CPU over {PROGS[p]}: {cpu(r) * 100:.0f} % (limit 60 %)")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m13p3
def test_m13p3(rep):
    lines, st, check = m5.checker("M13 part 3: the squares drawn and the notes sent match the pattern")
    cases = [("POP EIGHTHS", 3), ("CHARLESTON", 3), ("BOSSA NOVA", 3), ("FUNK STABS", 3), ("BOOGIE-WOOGIE", 2), ("BALLAD", 1)]
    jobs = {}
    for name, lv in cases:
        pat = PNAME[name]
        sc = [f"4900:{K2}:{pat - 1}", f"5000:{K3}:{lv - 2}"]
        jobs[f"{name}-still"] = (lambda n, sc: lambda: m12.pg_run(f"m13p3-{n.lower().replace(' ', '-')}-still", 6600, sc, 3))(name, sc)
        go = 6400
        jobs[f"{name}-play"] = (lambda n, sc, pat: lambda: m12.pg_run(f"m13p3-{n.lower().replace(' ', '-')}-play", int(go + bar_ms(PATTERNS[pat]["bpm"]) + 9000),
                                                                      sc + P(go, "PLAY"), 3))(name, sc, pat)
    R = run_all(jobs)
    for name, lv in cases:
        pat = PNAME[name]
        spec = PATTERNS[pat]
        L = lv
        want = expect_cells(pat, L)
        got = lit_cells(R[f"{name}-still"]["lcd"], pat, L)
        rh_ok, lh_ok = got[0] == want[0], got[1] == want[1]
        check(rh_ok and lh_ok, f"{name} level {L}, stopped: the squares lit on the screen = the pattern's (RH {got[0]} / want {want[0]}; LH {got[1]} / want {want[1]}) "
                               f"(m13p3-{name.lower().replace(' ', '-')}-still.png)")
        log = R[f"{name}-play"]["stats"]["nlog"]
        per_bar = spec["steps"] * 4
        bars = sorted({t // BAR_TICKS for t, n, l in log})
        mid = [b for b in bars[1:-1]]
        ok_bars = []
        for b in mid:
            alts = [0, 1] if len(spec["levels"][L]["rh"]) > 1 or len(spec["levels"][L]["lh"]) > 1 else [0]
            for alt in alts:
                rh = spec["levels"][L]["rh"][alt % len(spec["levels"][L]["rh"])]
                lh = spec["levels"][L]["lh"][alt % len(spec["levels"][L]["lh"])]
                if steps_of(log, 2, b, per_bar) == marks(rh, "xog") and steps_of(log, 1, b, per_bar) == marks(lh, "RTFOASrtfoas7"):
                    ok_bars.append((b, alt))
                    break
        two = len(spec["levels"][L]["rh"]) > 1 or len(spec["levels"][L]["lh"]) > 1
        alt_ok = not two or all(ok_bars[i][1] != ok_bars[i + 1][1] for i in range(len(ok_bars) - 1))
        check(len(mid) >= 1 and len(ok_bars) == len(mid) and alt_ok,
              f"{name} level {L}, playing: in {len(mid)} whole bars of the note log the steps with a right-hand note-on and a left-hand note-on are exactly the pattern's "
              f"({len(ok_bars)} match{', the two bars alternating' if two else ''}; swing {spec['swing']}: triplet steps)")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m13p4
def test_m13p4(rep):
    lines, st, check = m5.checker("M13 part 4: hands, drums, key, tempo")
    go = 6400
    play = P(go, "PLAY")
    end = go + 2400 + 7000
    jobs = {
        "both": lambda: comp_run("m13p4-both", end, play),
        "right": lambda: comp_run("m13p4-right", end, [f"5000:{K4}:1"] + play),
        "left": lambda: comp_run("m13p4-left", end, [f"5000:{K4}:2"] + play),
        "right-still": lambda: comp_run("m13p4-right-still", 6600, [f"5000:{K4}:1"]),
        "left-still": lambda: comp_run("m13p4-left-still", 6600, [f"5000:{K4}:-1"]),
        "drums": lambda: comp_run("m13p4-drums", end, P(5000, "SEQ") + play),
        "drums-off": lambda: comp_run("m13p4-drums-off", end, P(5000, "SEQ") + P(5400, "SEQ") + play),
        "key": lambda: comp_run("m13p4-key", end, [f"5000:{PRE}:3"] + play),
        "tempo": lambda: comp_run("m13p4-tempo", 7200, [f"5000:{SEL}:10"]),
        "tempo-k2": lambda: comp_run("m13p4-tempo-k2", 7200, [f"5000:{K2}:1"]),
        "tempo-turned": lambda: comp_run("m13p4-tempo-turned", 7200, [f"5000:{SEL}:-4", f"5300:{K2}:1"]),
        "limits": lambda: comp_run("m13p4-limits", 7200, [f"5000:{SEL}:-80", f"5300:{K3}:9"]),
        "limits-hi": lambda: comp_run("m13p4-limits-hi", 7200, [f"5000:{SEL}:90"]),
    }
    R = run_all(jobs)
    S = {k: r["stats"] for k, r in R.items()}
    b, r, l = S["both"], S["right"], S["left"]
    check(b["notes_on"][1] > 0 and b["notes_on"][2] > 0 and r["notes_on"][1] == 0 and r["notes_on"][2] > 0 and r["notes_skipped"][1] > 0,
          f"K4 RIGHT ONLY: no bass-layer note is sent (left hand {r['notes_on'][1]} sent, {r['notes_skipped'][1]} held back), the right hand plays ({r['notes_on'][2]}); BOTH: "
          f"{b['notes_on'][1]} / {b['notes_on'][2]}")
    check(l["notes_on"][2] == 0 and l["notes_on"][1] > 0 and l["notes_skipped"][2] > 0 and l["pg_mute"] == 0x0D and r["pg_mute"] == 0x0B,
          f"K4 LEFT ONLY: no harmony-layer note is sent (right hand {l['notes_on'][2]} sent, {l['notes_skipped'][2]} held back), the left hand plays ({l['notes_on'][1]}); "
          f"mute masks {l['pg_mute']:#x} / {r['pg_mute']:#x}")
    rs, ls = lit_cells(R["right-still"]["lcd"], PNAME["POP EIGHTHS"], 1), lit_cells(R["left-still"]["lcd"], PNAME["POP EIGHTHS"], 1)
    px = lambda img, x, y: img.getpixel((int(x * img.width / 240), int(y * img.height / 240)))[:3]   # noqa: E731
    lh_r, rh_l = px(R["right-still"]["lcd"], 26 + 3, 117 + 33 + 3), px(R["left-still"]["lcd"], 26 + 5, 117 + 13 + 9)
    both_lh, both_rh = px(R["tempo"]["lcd"], 26 + 3, 117 + 33 + 3), px(R["tempo"]["lcd"], 26 + 5, 117 + 13 + 9)
    check(lh_r != both_lh and rh_l != both_rh and max(lh_r) < 120 and max(rh_l) < 120,
          f"the silent hand's squares go dim: RIGHT ONLY: the left hand's first square {lh_r} (both hands: {both_lh}); LEFT ONLY: the right hand's {rh_l} (both: {both_rh}) "
          f"(m13p4-right-still.png)")
    d, o = S["drums"], S["drums-off"]
    check(d["notes_on"][0] > 10 and o["notes_on"][0] == 0 and d["pg_pad"] >> 8 & 1 == 1 and o["pg_pad"] >> 8 & 1 == 0 and d["notes_guided"] > 0 and not R["drums"]["halt"],
          f"SEQ turns the drums on ({d['notes_on'][0]} drum note-ons, quiet: {d['notes_guided']} sent at the QUIET percentage); SEQ twice: off ({o['notes_on'][0]})")
    k = S["key"]
    check(k["bt_key"] == 3 and k["transpose"] == 3, f"PRESETS +3: the key {k['bt_key']} (transposed {k['transpose']} semitones)")
    t, t2, tt, lim, hi = S["tempo"], S["tempo-k2"], S["tempo-turned"], S["limits"], S["limits-hi"]
    p1, p2 = PATTERNS[PNAME["POP EIGHTHS"]]["bpm"], PATTERNS[PNAME["TRESILLO"]]["bpm"]
    check(t["bt_bpm"] == p1 + 10 and t2["bt_bpm"] == p2 and tt["bt_bpm"] == p1 - 4 and lim["bt_bpm"] == 60 and hi["bt_bpm"] == 160 and lim["bt_cplx"] == 3,
          f"SELECT +10: {t['bt_bpm']} BPM; K2 changes the tempo to the pattern's ({t2['bt_bpm']}) unless SELECT has been turned ({tt['bt_bpm']}); the range stops at "
          f"{lim['bt_bpm']} and {hi['bt_bpm']}; K3 stops at {lim['bt_cplx']}")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m13p5
def test_m13p5(rep):
    lines, st, check = m5.checker("M13 part 5: a change lands at its bar or phrase; the DO THIS bar; the CPU")
    go = 6400
    cd = bar_ms(PATTERNS[PNAME["POP EIGHTHS"]]["bpm"])
    t0 = int(go + cd)                                    # the music starts
    play = P(go, "PLAY")
    knob = int(t0 + 4000)                                # well inside the 2nd or 3rd bar
    jobs = {
        "lvl-pend": lambda: comp_run("m13p5-lvl-pend", knob + 120, play + [f"{knob}:{K3}:1"]),
        "lvl-done": lambda: comp_run("m13p5-lvl-done", knob + 4500, play + [f"{knob}:{K3}:1"]),
        "pat-pend": lambda: comp_run("m13p5-pat-pend", knob + 120, play + [f"{knob}:{K2}:1"]),
        "pat-done": lambda: comp_run("m13p5-pat-done", knob + 16000, play + [f"{knob}:{K2}:1"]),
        "prog-done": lambda: comp_run("m13p5-prog-done", knob + 16000, play + [f"{knob}:{K1}:1"]),
        "key-done": lambda: comp_run("m13p5-key-done", knob + 4500, play + [f"{knob}:{PRE}:2"]),
        "hands-pend": lambda: comp_run("m13p5-hands-pend", knob + 100, play + [f"{knob}:{K4}:1"]),
        "hands-done": lambda: comp_run("m13p5-hands-done", knob + 3200, play + [f"{knob}:{K4}:1"]),
        "do0": lambda: comp_run("m13p5-do0", t0 + 1500, play),
        "do1": lambda: comp_run("m13p5-do1", t0 + 7000, play + [f"{t0 + 800}:{K2}:1", f"{t0 + 1400}:{K2}:1", f"{t0 + 2000}:{K3}:1", f"{t0 + 2600}:{K3}:-1"]),
        "do2": lambda: comp_run("m13p5-do2", t0 + 3000, play + [f"{t0 + 1000}:{K4}:1"]),
        "do-stop": lambda: comp_run("m13p5-do-stop", t0 + 3000, play + P(t0 + 1000, "PLAY")),
        "idle": lambda: comp_run("m13p5-idle", 6600, []),
    }
    for name in ("FUNK STABS", "BOOGIE-WOOGIE", "BOSSA NOVA"):
        pat = PNAME[name]
        jobs[f"cpu-{name}"] = (lambda pat, name: lambda: comp_run(f"m13p5-cpu-{name.lower().replace(' ', '-')}", 6400 + 3000 + 9000,
                                                                 [f"4900:{K2}:{pat - 1}", f"5000:{K3}:1"] + P(5100, "SEQ") + P(6300, "PLAY")))(pat, name)
    R = run_all(jobs)
    S = {k: r["stats"] for k, r in R.items()}
    a, b = S["lvl-pend"], S["lvl-done"]
    check(a["bt_cplx"] == 2 and a["bt_want"] & 8 and "NEXT" in a["next_text"] and b["bt_cplx"] == 3 and b["swaps"] >= 1 and b["swap_at"] % BAR_TICKS == 0,
          f"K3 +1 while it plays: it waits ({a['next_text']!r}, level still {a['bt_cplx']}), then lands on a bar line (swap at tick {b['swap_at']}, level {b['bt_cplx']}); "
          f"the pop-up reads {a['vp_title']!r} / {a['vp_value']!r}")
    c, d = S["pat-pend"], S["pat-done"]
    check(c["bt_style"] == PNAME["POP EIGHTHS"] and c["bt_want"] & 2 and "NEXT" in c["next_text"] and d["bt_style"] == PNAME["POP EIGHTHS"] + 1 and d["swaps"] >= 1 and
          d["swap_at"] % BAR_TICKS == 0 and d["swap_at"] <= (4 + 3) * BAR_TICKS,   # (the verse loop starts at bar 4)
          f"K2 +1: the pattern waits ({c['next_text']!r}, pattern still {c['bt_style']}), then lands on a bar line within three bars (swap at tick {d['swap_at']} = bar "
          f"{d['swap_at'] // BAR_TICKS}, pattern {d['bt_style']}); only the progression waits for a phrase (decisions M13-06)")
    e = S["prog-done"]
    check(e["bt_prog"] == 15 and e["swaps"] >= 1 and e["swap_at"] % (4 * BAR_TICKS) == 0 and e["bt_style"] == PNAME["POP EIGHTHS"],
          f"K1 +1: MINOR (backtrack {e['bt_prog']}) at a phrase boundary (swap at tick {e['swap_at']})")
    k = S["key-done"]
    check(k["bt_key"] == 2 and k["swaps"] >= 1 and k["swap_at"] % BAR_TICKS == 0 and k["transpose"] == 2, f"PRESETS +2: the key {k['bt_key']} at a bar line (swap at tick {k['swap_at']})")
    hp, hd = S["hands-pend"], S["hands-done"]
    check(hp["pg_mute"] == 0x09 and hd["pg_mute"] == 0x0B and hd["pg_pad"] >> 12 & 3 == 1,
          f"K4 +1 while it plays: the mute mask follows at the next bar line ({hp['pg_mute']:#x} 100 ms after, {hd['pg_mute']:#x} within a bar)")
    d0, d1, d2, ds = S["do0"], S["do1"], S["do2"], S["do-stop"]
    check(d0["pg_pad"] >> 9 & 7 == 0 and d1["pg_pad"] >> 9 & 7 == 1 and d2["pg_pad"] >> 9 & 7 == 2,
          f"the DO THIS bar's stages: at the start 0, after four turns of K2 / K3 {d1['pg_pad'] >> 9 & 7} (Try K4), after a K4 turn {d2['pg_pad'] >> 9 & 7} (SEQ adds drums) "
          f"(m13p5-do0.png, m13p5-do1.png, m13p5-do2.png, m13p5-do-stop.png: 'Press PLAY to start')")
    worst = 0
    for name in ("FUNK STABS", "BOOGIE-WOOGIE", "BOSSA NOVA"):
        r = R[f"cpu-{name}"]
        c_ = cpu(r)
        worst = max(worst, c_)
        check(not r["halt"] and r["stats"]["notes_on"][0] > 10 and c_ <= 0.60, f"CPU, {name} BUSY with drums: {c_ * 100:.0f} % (limit 60 %), no halt, {r['stats']['notes_on'][0]} drum notes")
    rep.append(f"\nWorst CPU of the three: {worst * 100:.0f} %\n")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m13p6
def test_m13p6(rep):
    lines, st, check = m5.checker("M13 part 6: the screenshots (docs/step-M13/)")
    go = 6400
    cd = lambda name: bar_ms(PATTERNS[PNAME[name]]["bpm"])   # noqa: E731

    def shot(tag, name, lv, secs, extra=(), prog=0, **kw):
        pat = PNAME[name]
        sc = [f"4800:{K2}:{pat - 1}"] if pat != 1 else []
        sc += [f"4900:{K3}:{lv - 2}"] if lv != 2 else []
        sc += list(extra)
        if prog:
            sc += [f"5000:{K1}:{prog}"]
        return comp_run(f"m13-{tag}", int(go + cd(name) + secs), sc + P(go, "PLAY"), **kw)
    jobs = {
        "pop-eighths-medium": lambda: shot("pop-eighths-medium", "POP EIGHTHS", 2, 3300),
        "charleston-busy": lambda: shot("charleston-busy", "CHARLESTON", 3, 3200),
        "funk-stabs-busy": lambda: shot("funk-stabs-busy", "FUNK STABS", 3, 2700),
        "boogie-medium": lambda: shot("boogie-medium", "BOOGIE-WOOGIE", 2, 3000),
        "blues-strip": lambda: shot("blues-strip", "POP EIGHTHS", 2, 9500, prog=3),
        "jazz-bossa": lambda: shot("jazz-bossa", "BOSSA NOVA", 3, 5000, prog=2),
        "help": lambda: comp_run("m13-help", 7600, P(6400, "GLO")),
        "list": lambda: m5.run("m13-list", 5200, m12.PG + ["4400:e0:3"], mode=None, flash="empty11"),
        "popup": lambda: comp_run("m13-popup", 6800, [f"6500:{K2}:2"]),
        "hands": lambda: shot("hands-right", "POP EIGHTHS", 2, 2500, extra=[f"5000:{K4}:1"]),
    }
    R = run_all(jobs)
    SHOTS.mkdir(parents=True, exist_ok=True)
    for k, r in R.items():
        shutil.copy(m5.OUT / f"{r['name']}.png", SHOTS / f"{r['name'].replace('m13-', '')}.png")
    check(all(not r["halt"] for r in R.values()), f"{len(R)} screenshots written to docs/step-M13/: " + ", ".join(sorted(f"{r['name'].replace('m13-', '')}.png" for r in R.values())))
    rep += lines
    return st["ok"]


PARTS = {"m13p1": test_m13p1, "m13p2": test_m13p2, "m13p3": test_m13p3, "m13p4": test_m13p4, "m13p5": test_m13p5, "m13p6": test_m13p6}


def main():
    import time
    ap = argparse.ArgumentParser()
    ap.add_argument("--only")
    ap.add_argument("--pkg")
    ap.add_argument("--out")
    ap.add_argument("--jobs", type=int, default=1)
    a = ap.parse_args()
    m5.OUT = Path(a.out).resolve() if a.out else ROOT / "build/emu/m13"
    if a.pkg:
        m5.PKG = Path(a.pkg).resolve()
    m5.OUT.mkdir(parents=True, exist_ok=True)
    only = set(a.only.split(",")) if a.only else set(PARTS)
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
    text = [f"# M13 emulator tests (COMPING LAB only: D079)\n\nPackage: {m5.PKG}, sha256 {sha}\n"]
    for k in sorted(reports):
        text += reports[k]
    text.append(f"\n**{'ALL PASS' if all(results.values()) else 'FAILURES: ' + ', '.join(k for k, v in results.items() if not v)}**\n")
    (m5.OUT / "report.md").write_text("\n".join(text))
    (m5.OUT / "times.txt").write_text("".join(f"{k}: {v:.0f} s\n" for k, v in sorted(times.items())) + f"total: {time.time() - t0:.0f} s\n")
    print("\n".join(text))
    sys.exit(0 if all(results.values()) else 1)


if __name__ == "__main__":
    main()
