#!/usr/bin/env python3
# m12_test.py -- Milestone M12: headless emulator tests (built on tools/m11_test.py's runner and stats; same structure). Short runs only:
# THEORY PLAYGROUND (the mode row, the list, the three nuggets, the mood remap, the stop-time gaps), the regressions, the screenshots. Never touches the FM-1.
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/m12_test.py [--only m12p1,m12p2,..] [--pkg PKG] [--rollback PKG] [--out DIR]   -> DIR/report.md (default build/emu/m12)
import argparse
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import m5_test as m5                     # noqa: E402
import m8_test as m8                     # noqa: E402
import m104_test as m104                 # noqa: E402
import m11_test as m11                   # noqa: E402

V_LIST, V_PLAY, V_HELP, V_SETTINGS, V_MODE, V_SYNTH, V_SETUP, V_TLIST = 0, 1, 2, 3, 6, 7, 9, 11
PH_HOOK, PH_DO, PH_AHA, PH_PLAY = 0, 1, 2, 3
P = m5.press_raw
SHOTS = ROOT / "docs/step-M12"
ROLLBACK = ROOT / "build/step-M12/rollback/fm1acc-0.11.0-m11.fwsc"
PG = ["4050:e0:2", "4200:PLAY", "4260:PLAY^"]       # the mode screen: SELECT to THEORY PLAYGROUND (the third), PLAY
PG_FIELDS = ("pg_on pg_nugget pg_phase pg_goal pg_hits pg_late pg_cele pg_song pg_mood pg_gaps pg_gap_now pg_lit pg_mute pg_flags pg_pad").split()
PG_STRINGS = (("pg_do", 112), ("pg_ctl", 112))
PG_PLAYER = ("mood_cur", "gap_dropped", "gap_cuts", "nlog_n")
NLOG = 128

# --------------------------------------------------------------------------------------------- stats
_stats104 = m5.stats


def stats12(ram):
    s = _stats104(ram)
    if s is None:
        return s
    i = ram.find(b"PLST")
    while i >= 0 and struct.unpack_from("<I", ram, i + 4)[0] not in (3, 4):
        i = ram.find(b"PLST", i + 1)
    base = i + m5.STATS.size + m5.STATS4.size + 128 + (18 + 14) * 4
    at = base + 4 * len(m104.m10.M10_FIELDS) + sum(n for _, n in m104.m10.M10_STRINGS) + 48 + 64 + 48 + 4 * len(m104.M104_FIELDS)
    at += 4 * 9                                      # M11's SYNTH words (scl_kind .. glide)
    if at + 4 * len(PG_FIELDS) + 224 + 4 * (len(PG_PLAYER) + NLOG) <= len(ram):
        s.update(zip(PG_FIELDS, struct.unpack_from(f"<{len(PG_FIELDS)}I", ram, at)))
        at += 4 * len(PG_FIELDS)
        for name, n in PG_STRINGS:
            s[name] = ram[at:at + n].split(b"\0")[0].decode("latin-1")
            at += n
        s.update(zip(PG_PLAYER, struct.unpack_from(f"<{len(PG_PLAYER)}I", ram, at)))
        at += 4 * len(PG_PLAYER)
        w = struct.unpack_from(f"<{NLOG}I", ram, at)
        n = s["nlog_n"]
        order = [w[k % NLOG] for k in range(max(0, n - NLOG), n)]
        s["nlog"] = [(e & 0xFFFFF, e >> 20 & 127, e >> 27 & 3) for e in order]   # (tick, note, layer), oldest first
    return s


m5.stats = stats12
cpu = m104.cpu
run_all = m104.run_all


def pg_run(name, ms, sc, nugget=0, flash="empty11", **kw):
    """THEORY PLAYGROUND: the list, nugget `nugget` opened (its HOOK), then sc (times in ms of emulated time)"""
    pre = PG + ([f"4400:e0:{nugget}"] if nugget else []) + P(4600, "PLAY")
    return m5.run(name, ms, pre + sc, mode=None, flash=flash, **kw)


def hold_home(ms):
    return [f"{ms}:HOME", f"{ms + 2300}:HOME^"]


# --------------------------------------------------------------------------------------------- the nuggets' timing
# BASS: Four Chord Tune, 100 BPM, 4/4: a bar is 2400 ms; PLAY at T starts a one-bar count-in, so bar k's beat 1 is at T + 2400 (k + 1) (+ the start latency)
T = 6300
BAR0 = 2400
ROOTS = ["G3", "E4", "C4", "D4", "G3", "E4", "C4", "D4"]          # the verse's roots: G Em C D G Em C D
K1, K2 = "e2", "e3"                                                # the knobs in the bench's script ("e0" is SELECT)
KEY_LOW = 53


def keys(t, notes, off=0, hold=120):
    return [x for n in notes for x in (f"{t + off}:{n}", f"{t + off + hold}:{n}^")]


def bass_presses(n, off=0, t0=T):
    out = []
    for k in range(n):
        out += keys(t0 + BAR0 * (k + 1), [ROOTS[k]], off)
    return out


def bits(notes):
    """the FM-1's key bits (F3 = key 0, 27 keys) of every key whose note has the pitch class of one of `notes` (ui.c keys_of: all octaves)"""
    pcs = {n % 12 for n in notes}
    return sum(1 << k for k in range(27) if (KEY_LOW + k) % 12 in pcs)


# --------------------------------------------------------------------------------------------- m12p1
def test_m12p1(rep):
    lines, st, check = m5.checker("M12 part 1: the mode screen, the list, each nugget opens, plays and HOME returns")
    jobs = {
        "mode": lambda: m5.run("m12p1-mode", 4700, [], mode=None, flash="empty11"),
        "list": lambda: m5.run("m12p1-list", 5200, PG, mode=None, flash="empty11"),
        "clamp": lambda: m5.run("m12p1-clamp", 4700, ["4100:e0:9"], mode=None, flash="empty11"),
    }
    for k in range(3):
        jobs[f"hook{k}"] = (lambda k: lambda: pg_run(f"m12p1-hook{k}", 6000, [], k))(k)
        jobs[f"n{k}"] = (lambda k: lambda: pg_run(f"m12p1-n{k}", T + 6000, P(T, "PLAY"), k))(k)
        jobs[f"home{k}"] = (lambda k: lambda: pg_run(f"m12p1-home{k}", T + 6800, P(T, "PLAY") + P(T + 6000, "HOME"), k))(k)
        jobs[f"hold{k}"] = (lambda k: lambda: pg_run(f"m12p1-hold{k}", T + 9000, P(T, "PLAY") + hold_home(T + 5000), k))(k)
    R = run_all(jobs)
    S = {k: r["stats"] for k, r in R.items()}
    check(S["mode"]["ui_view"] == V_MODE and S["clamp"]["mode_sel"] == 3 and not any(r["halt"] for r in R.values()),
          f"the mode screen: four rows; SELECT turned 9 clicks stops on the fourth ({S['clamp']['mode_sel']}) (m12p1-mode.png: THEORY PLAYGROUND in one row)")
    check(S["list"]["ui_view"] == V_TLIST and S["list"]["mode"] == 4 and S["list"]["pg_on"] == 1 and S["list"]["pg_nugget"] == 3,
          f"the third row opens THEORY PLAYGROUND's list (view {S['list']['ui_view']}, mode {S['list']['mode']}) (m12p1-list.png: the three nuggets)")
    for k in range(3):
        h, n, o, d = S[f"hook{k}"], S[f"n{k}"], S[f"home{k}"], S[f"hold{k}"]
        check(h["ui_view"] == V_PLAY and h["pg_nugget"] == k and h["pg_phase"] == PH_HOOK and h["starts"] == 0 and
              n["pg_phase"] == PH_DO and n["starts"] == 1 and n["pg_do"] and n["pg_ctl"] and
              o["ui_view"] == V_TLIST and o["pg_nugget"] == 3 and o["voices_after_stop"] in (0, 0xFFFFFFFF) and
              d["ui_view"] == V_MODE and d["mode"] == 0,
              f"nugget {k + 1}: opens at its HOOK (m12p1-hook{k}.png), PLAY starts it ({n['starts']} start, phase {n['pg_phase']}, DO THIS {n['pg_do']!r}), HOME 6 s in: the list "
              f"(view {o['ui_view']}), HOME held 2 s: the mode screen (view {d['ui_view']})")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m12p2
def test_m12p2(rep):
    lines, st, check = m5.checker("M12 part 2: BE THE BASS PLAYER")
    full = bass_presses(8)
    jobs = {
        "b3": lambda: pg_run("m12p2-b3", T + BAR0 * 4 - 500, P(T, "PLAY") + full, 0),
        "b4": lambda: pg_run("m12p2-b4", T + BAR0 * 4 + 3000, P(T, "PLAY") + bass_presses(4), 0),
        "b7": lambda: pg_run("m12p2-b7", T + BAR0 * 7 + 1200, P(T, "PLAY") + full, 0),
        "b8": lambda: pg_run("m12p2-b8", T + BAR0 * 8 + 1000, P(T, "PLAY") + full, 0),
        "b8b": lambda: pg_run("m12p2-b8b", T + BAR0 * 8 + 1700, P(T, "PLAY") + full, 0),
        "full": lambda: pg_run("m12p2-full", T + BAR0 * 8 + 5000, P(T, "PLAY") + full, 0),
        "late": lambda: pg_run("m12p2-late", T + BAR0 * 8 + 1500, P(T, "PLAY") + bass_presses(8, 300), 0),
        "early": lambda: pg_run("m12p2-early", T + BAR0 * 8 + 1500, P(T, "PLAY") + bass_presses(8, -300), 0),
        "wrong": lambda: pg_run("m12p2-wrong", T + BAR0 * 5, P(T, "PLAY") + keys(T + BAR0, ["A3"]) + keys(T + BAR0 * 2, ["F3"]), 0),
        "lit": lambda: pg_run("m12p2-lit", T + BAR0 + 900, P(T, "PLAY"), 0),
        "next": lambda: pg_run("m12p2-next", T + BAR0 * 2 - 300, P(T, "PLAY"), 0),
        "restart": lambda: pg_run("m12p2-restart", T + BAR0 * 5, P(T, "PLAY") + full + P(T + BAR0 * 5 - 800, "SCL"), 0),
        "stop": lambda: pg_run("m12p2-stop", T + BAR0 * 4 + 4000, P(T, "PLAY") + full + P(T + BAR0 * 4 + 1500, "PLAY"), 0),
    }
    R = run_all(jobs)
    S = {k: r["stats"] for k, r in R.items()}
    a, b, c, d = S["b3"], S["b4"], S["b7"], S["b8"]
    check(a["pg_hits"] == 3 and a["pg_mute"] == 0x0E and a["notes_on"][0] > 0 and a["notes_on"][2] == 0 and a["notes_on"][3] == 0,
          f"3 good hits: drums only (drums {a['notes_on'][0]} note-ons, harmony {a['notes_on'][2]}, melody {a['notes_on'][3]}, muted {a['pg_mute']:#x})")
    check(b["pg_hits"] == 4 and b["pg_mute"] == 0x0A and b["notes_on"][2] > 0 and b["notes_on"][3] == 0 and b["pg_do"] == "Chords joined! Keep going",
          f"the 4th hit: the chords join (harmony {b['notes_on'][2]} note-ons, melody {b['notes_on'][3]}), DO THIS {b['pg_do']!r}")
    check(c["pg_hits"] == 7 and c["notes_on"][3] == 0 and c["pg_cele"] == 0,
          f"7 hits: the melody has not joined ({c['notes_on'][3]} note-ons), no celebration yet")
    check(d["pg_hits"] == 8 and d["pg_cele"] == 1 and d["pg_phase"] == PH_AHA and d["pg_flags"] == 3 and d["pg_mute"] == 0x02,
          f"the 8th hit: the celebration runs (celebrations {d['pg_cele']}, phase {d['pg_phase']}, flags {d['pg_flags']}); the bass stays muted ({d['pg_mute']:#x}) "
          f"(m12p2-b8.png, m12p2-b8b.png: mascot and fireworks)")
    f = S["full"]
    check(f["pg_phase"] == PH_PLAY and f["pg_flags"] == 1 and f["notes_on"][3] > 0 and f["notes_on"][1] == 0 and f["notes_skipped"][1] > 0 and
          f["pg_do"] == "Melody joined! You're the bass" and not R["full"]["halt"],
          f"after the celebration (3 s): PLAY WITH IT (phase {f['pg_phase']}): the melody plays ({f['notes_on'][3]}), the bass layer never ({f['notes_on'][1]} sent, "
          f"{f['notes_skipped'][1]} held back); DO THIS {f['pg_do']!r}")
    check(S["late"]["pg_hits"] == 0 and S["late"]["pg_late"] == 8 and S["late"]["pg_cele"] == 0 and S["late"]["notes_on"][2] == 0,
          f"presses 300 ms late do not count ({S['late']['pg_hits']} hits, {S['late']['pg_late']} misses): the band never builds up")
    check(S["early"]["pg_hits"] == 0 and S["wrong"]["pg_hits"] == 0 and S["wrong"]["pg_late"] == 2,
          f"presses 300 ms early, and the wrong notes on beat 1, do not count either ({S['early']['pg_hits']}, {S['wrong']['pg_hits']}); a miss costs nothing: "
          f"the song goes on (phase {S['wrong']['pg_phase']})")
    check(S["lit"]["lit_keys"] == bits([55]) and S["next"]["lit_keys"] == bits([55]) and S["next"]["dim_keys"] == bits([64]),
          f"the lit keys: the chord's root (G: {S['lit']['lit_keys']:#x} = every G); in the last beat of the bar the next root dim (E: {S['next']['dim_keys']:#x})")
    check(S["restart"]["pg_phase"] == PH_HOOK and S["restart"]["pg_hits"] == 0 and S["stop"]["starts"] == 1 and S["stop"]["pg_hits"] == 4 and
          S["stop"]["voices_after_stop"] in (0, 0xFFFFFFFF),
          f"SELECT restarts from the HOOK (phase {S['restart']['pg_phase']}, hits {S['restart']['pg_hits']}); PLAY stops the band and keeps the progress "
          f"({S['stop']['pg_hits']} hits)")
    check(cpu(R["full"]) <= 0.60 and cpu(R["b8b"]) <= 0.60, f"CPU with the full band (the keys on vsynth, the celebration up): {cpu(R['full']) * 100:.0f} % / {cpu(R['b8b']) * 100:.0f} % "
          f"(limit 60 %)")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m12p3
SAD_SONGS = ("Happy Birthday to You", "When the Saints Go Marching In", "Oh! Susanna")
SAD_ROOT = (7, 5, 2)                                               # G, F, D
SAD_MOVED = ((11, 4), (9, 2), (6, 11))                             # the 3rd and 6th of each key, as pitch classes
SAD_BAR_MS = (3 * 60000 / 104, 4 * 60000 / 135, 4 * 60000 / 125)   # 3/4 at 104, 4/4 at 135, 4/4 at 125
T3 = 7000


def sad_run(name, ms, sc, song=0, minor_first=False, **kw):
    """MAKE IT SAD: song `song` (K1 steps from Happy Birthday), MINOR set before PLAY (the stopped band takes it at once) or not"""
    pre = ([f"5000:{K1}:{song}"] if song else []) + ([f"5600:{K2}:1"] if minor_first else [])
    return pg_run(name, ms, pre + sc, 1, **kw)


def test_m12p3(rep):
    lines, st, check = m5.checker("M12 part 3: MAKE IT SAD")
    jobs = {}
    for s in range(3):
        jobs[f"maj{s}"] = (lambda s: lambda: sad_run(f"m12p3-maj{s}", T3 + 8500, P(T3, "PLAY"), s))(s)
        jobs[f"min{s}"] = (lambda s: lambda: sad_run(f"m12p3-min{s}", T3 + 8500, P(T3, "PLAY"), s, True))(s)
    bar = SAD_BAR_MS[0]
    k2t = int(T3 + bar * 3 + 600)                                   # inside a bar of the music, well after the first note
    goal = P(T3, "PLAY") + [f"{k2t}:{K2}:1", f"{int(k2t + bar * 5)}:{K2}:-1"]
    rnd = [(9000 + 700 * i, 1 if (i * 7 + 3) % 3 else -1) for i in range(10)]          # ten K2 turns, a pseudo-random mix
    jobs["pre"] = lambda: sad_run("m12p3-pre", k2t + 60, P(T3, "PLAY") + [f"{k2t}:{K2}:1"])
    jobs["post"] = lambda: sad_run("m12p3-post", k2t + int(bar * 1.3), P(T3, "PLAY") + [f"{k2t}:{K2}:1"])
    jobs["short"] = lambda: sad_run("m12p3-short", int(k2t + bar * 3.5), P(T3, "PLAY") + [f"{k2t}:{K2}:1", f"{int(k2t + bar * 2)}:{K2}:-1"])
    jobs["goal"] = lambda: sad_run("m12p3-goal", int(k2t + bar * 5.2), goal)
    jobs["goalb"] = lambda: sad_run("m12p3-goalb", int(k2t + bar * 6.3), goal)
    jobs["goalc"] = lambda: sad_run("m12p3-goalc", int(k2t + bar * 8.8), goal)
    jobs["rand"] = lambda: sad_run("m12p3-rand", 19800, P(T3, "PLAY") + [f"{t}:{K2}:{d}" for t, d in rnd] + P(17400, "PLAY"))
    jobs["lit-maj"] = lambda: sad_run("m12p3-lit-maj", T3 + 4500, P(T3, "PLAY"))
    jobs["lit-min"] = lambda: sad_run("m12p3-lit-min", T3 + 4500, P(T3, "PLAY"), 0, True)
    jobs["song1"] = lambda: sad_run("m12p3-song1", 6200, [], 1)
    jobs["wrap"] = lambda: sad_run("m12p3-wrap", 6200, [], 4)
    jobs["do-min"] = lambda: sad_run("m12p3-do-min", int(k2t + bar * 3), P(T3, "PLAY") + [f"{k2t}:{K2}:1"])
    jobs["do-maj"] = lambda: sad_run("m12p3-do-maj", T3 + 5500, P(T3, "PLAY"))
    R = run_all(jobs)
    S = {k: r["stats"] for k, r in R.items()}
    for s in range(3):
        a, b = S[f"maj{s}"]["nlog"], S[f"min{s}"]["nlog"]
        root, moved = SAD_ROOT[s], SAD_MOVED[s]
        bad = n_moved = n_drums = 0
        aligned = len(a) == len(b) and all(x[0] == y[0] and x[2] == y[2] for x, y in zip(a, b))
        for x, y in zip(a, b):
            if x[2] == 0:
                n_drums += 1
                bad += x[1] != y[1]
                continue
            want = x[1] - 1 if (x[1] + 12 - root) % 12 in (4, 9) else x[1]
            n_moved += want != x[1]
            bad += y[1] != want
        check(aligned and len(a) > 20 and bad == 0 and n_moved > 0 and n_drums > 0 and S[f"min{s}"]["mood_cur"] == 1 and S[f"maj{s}"]["mood_cur"] == 0,
              f"{SAD_SONGS[s]} (key pc {root}): MAJOR and MINOR played from the same start: {len(a)} note-ons each, aligned {aligned}; in MINOR every 3rd and 6th "
              f"({n_moved} of them) is one semitone down (pcs {moved[0]}, {moved[1]} -> {moved[0] - 1}, {moved[1] - 1}), the rest and all {n_drums} drum notes unchanged ({bad} wrong)")
    p, q = S["pre"], S["post"]
    check(p["pg_mood"] == 0 and p["mood_cur"] == 0 and q["pg_mood"] == 1 and q["mood_cur"] == 1,
          f"K2 right turns MINOR on at the next bar: 60 ms after the turn the band is still in MAJOR ({p['mood_cur']}), a bar later in MINOR ({q['mood_cur']})")
    check(S["short"]["pg_goal"] <= 2 and S["short"]["pg_cele"] == 0 and S["short"]["pg_mood"] == 0,
          f"MINOR for under 4 bars and back is no goal (bars heard {S['short']['pg_goal']}, celebrations {S['short']['pg_cele']})")
    g, gb, gc = S["goal"], S["goalb"], S["goalc"]
    check(g["pg_cele"] == 0 and gb["pg_cele"] == 1 and gb["pg_phase"] == PH_AHA and gc["pg_phase"] == PH_PLAY and gc["pg_do"] == "K1: try another song" and gc["pg_cele"] == 1,
          f"the goal (MINOR, 4+ bars, back to MAJOR): none at the turn back ({g['pg_cele']}), the celebration runs once the band is back in MAJOR (phase {gb['pg_phase']}), "
          f"then PLAY WITH IT: DO THIS {gc['pg_do']!r} (m12p3-goalb.png)")
    r = S["rand"]
    tail = m5.rms(R["rand"]["left"][int(18.6 * m5.RATE):int(19.6 * m5.RATE)])
    check(r["voices_after_stop"] in (0, 0xFFFFFFFF) and tail < 30 and r["mood_cur"] in (0, 1) and not R["rand"]["halt"],
          f"ten K2 turns while it plays, then PLAY: no hung notes (voices 1 s after the stop {r['voices_after_stop']}, rms of the second after {tail:.0f}), no halt")
    lm, ln = S["lit-maj"], S["lit-min"]
    check(lm["lit_keys"] == bits([59, 64]) and ln["lit_keys"] == bits([58, 63]),
          f"the lit keys are the notes that move: MAJOR the 3rd and 6th of G (B, E: {lm['lit_keys']:#x}), MINOR their lowered versions (Bb, Eb: {ln['lit_keys']:#x})")
    check(S["song1"]["pg_song"] == 1 and S["wrap"]["pg_song"] == 1 and S["song1"]["vp_title"] == "Song" and S["song1"]["vp_value"] == "SAINTS",
          f"K1 steps the song and wraps (Saints: song {S['song1']['pg_song']}, pop-up {S['song1']['vp_title']!r} / {S['song1']['vp_value']!r}; 4 clicks wrap to {S['wrap']['pg_song']})")
    check(cpu(R["goalb"]) <= 0.60 and cpu(R["maj1"]) <= 0.60, f"CPU: {cpu(R['goalb']) * 100:.0f} % / Saints {cpu(R['maj1']) * 100:.0f} % (limit 60 %)")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m12p4
GBAR = 4 * 60000 / 92                                              # the 12-bar blues at 92 BPM: a bar of 2609 ms
BT_ = 1920                                                         # a bar's ticks (4/4, 480 a quarter)


def gap_presses(n, notes=("C4", "E4", "G4", "A4"), bar_from=1.75):
    out = []
    for k in range(n):
        out += keys(int(T + GBAR + (bar_from + 2 * k) * GBAR), [notes[k % 4]])
    return out


def test_m12p4(rep):
    lines, st, check = m5.checker("M12 part 4: FILL THE GAP")
    full = gap_presses(4) + keys(int(T + GBAR + 0.5 * GBAR), ["C4"]) + keys(int(T + GBAR + 2.3 * GBAR), ["G4"])   # + two presses outside the gaps
    jobs = {
        "run": lambda: pg_run("m12p4-run", int(T + GBAR * 11), P(T, "PLAY") + full, 2),
        "nokey": lambda: pg_run("m12p4-nokey", int(T + GBAR * 9), P(T, "PLAY"), 2),
        "gap1": lambda: pg_run("m12p4-gap1", int(T + GBAR * 2.9), P(T, "PLAY") + gap_presses(1), 2),
        "gap2": lambda: pg_run("m12p4-gap2", int(T + GBAR * 4.9), P(T, "PLAY") + gap_presses(2), 2),
        "cele": lambda: pg_run("m12p4-cele", int(T + GBAR * 9.0), P(T, "PLAY") + gap_presses(4), 2),
        "cele2": lambda: pg_run("m12p4-cele2", int(T + GBAR * 9.4), P(T, "PLAY") + gap_presses(4), 2),
        "after": lambda: pg_run("m12p4-after", int(T + GBAR * 11.2), P(T, "PLAY") + gap_presses(4), 2),
        "listen": lambda: pg_run("m12p4-listen", int(T + GBAR + 0.3 * GBAR), P(T, "PLAY"), 2),
        "ready": lambda: pg_run("m12p4-ready", int(T + GBAR + 1.3 * GBAR), P(T, "PLAY"), 2),
        "ingap": lambda: pg_run("m12p4-ingap", int(T + GBAR + 1.8 * GBAR), P(T, "PLAY"), 2),
        "spark": lambda: pg_run("m12p4-spark", int(T + GBAR + 1.85 * GBAR), P(T, "PLAY") + keys(int(T + GBAR + 1.7 * GBAR), ["C4", "E4"]) + keys(int(T + GBAR + 1.75 * GBAR), ["F4"]), 2),
        "off": lambda: pg_run("m12p4-off", int(T + GBAR * 3), P(T, "PLAY") + keys(int(T + GBAR + 0.5 * GBAR), ["C4"]), 2),
    }
    R = run_all(jobs)
    S = {k: r["stats"] for k, r in R.items()}
    r = S["run"]
    origin = r["pg_pad"]
    log = r["nlog"]
    in_gap = [e for e in log if ((e[0] - origin) // BT_) % 2 == 1 and (e[0] - origin) % BT_ >= BT_ // 2 and e[0] >= origin]
    back = [e for e in log if (e[0] - origin) % BT_ < 60 and (e[0] - origin) // BT_ >= 2 and ((e[0] - origin) // BT_) % 2 == 0]
    check(len(log) > 60 and not in_gap and r["gap_dropped"] > 0 and r["gap_cuts"] >= 4 and len(back) > 0,
          f"stop-time: of the last {len(log)} note-ons (all layers) none falls on beats 3-4 of an even bar ({len(in_gap)}); {r['gap_dropped']} were withheld and the gap's start cut the sounding "
          f"notes {r['gap_cuts']} times; the band is back on the next bar's beat 1 ({len(back)} note-ons there); the loop's first tick {origin}")
    check(S["gap1"]["pg_gaps"] >= 1 and S["gap1"]["pg_goal"] == 1 and S["gap2"]["pg_goal"] == 2 and S["gap2"]["pg_phase"] == PH_DO,
          f"a gap with a note in it fills a dot: one press in gap 1: {S['gap1']['pg_goal']} filled; two: {S['gap2']['pg_goal']} (m12p4-gap2.png)")
    c, c2, af = S["cele"], S["cele2"], S["after"]
    check(c["pg_goal"] == 4 and c["pg_cele"] == 1 and c["pg_phase"] == PH_AHA and af["pg_phase"] == PH_PLAY and af["pg_do"] == "Keep answering the band" and af["pg_cele"] == 1,
          f"4 filled gaps: the celebration runs once (phase {c['pg_phase']}), then PLAY WITH IT (phase {af['pg_phase']}), DO THIS {af['pg_do']!r}; the loop goes on "
          f"({af['pg_gaps']} gaps passed) (m12p4-cele.png, m12p4-cele2.png)")
    check(r["pg_late"] == 2 and r["pg_hits"] == 4 and r["pg_goal"] == 4, f"the two presses outside the gaps play but count for nothing ({r['pg_late']} misses; {r['pg_hits']} in gaps)")
    check(S["nokey"]["pg_goal"] == 0 and S["nokey"]["pg_gaps"] >= 4 and S["nokey"]["pg_cele"] == 0 and S["off"]["pg_goal"] == 0,
          f"no key in a gap: no dot ({S['nokey']['pg_goal']} after {S['nokey']['pg_gaps']} gaps); a press outside a gap: no dot ({S['off']['pg_goal']})")
    lis, rdy, ing = S["listen"], S["ready"], S["ingap"]
    check(lis["pg_do"] == "Listen..." and rdy["pg_do"] == "Listen..." and ing["pg_do"] == "YOUR TURN: play lit keys!" and ing["pg_gap_now"] == 1 and lis["pg_gap_now"] == 0,
          f"DO THIS: {lis['pg_do']!r} while the band plays, {ing['pg_do']!r} in a gap (m12p4-ingap.png)")
    scale = bits([60, 63, 65, 66, 67, 70])
    blue = bits([63, 66, 70])
    check(ing["lit_keys"] == blue and ing["mid_keys"] == scale & ~blue and lis["dim_keys"] == scale and lis["lit_keys"] == 0 and rdy["lit_keys"] == scale,
          f"lights: in a gap the blue notes (Eb, Gb, Bb: {ing['lit_keys']:#x}) bright and the rest of the C blues scale at the middle level ({ing['mid_keys']:#x}); outside all dim "
          f"({lis['dim_keys']:#x}); the beat before a gap flashes the scale ({rdy['lit_keys']:#x})")
    check(cpu(R["after"]) <= 0.60 and cpu(R["cele"]) <= 0.60, f"CPU with SHUFFLE MEDIUM and the celebration running: {cpu(R['cele']) * 100:.0f} % / {cpu(R['after']) * 100:.0f} % (limit 60 %)")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m12p5
def test_m12p5(rep, rollback):
    lines, st, check = m5.checker("M12 part 5: regressions: SONG LEARN and BACKTRACK as in M11, SYNTH, the rollback")
    slugs = [c["slug"] for c in m5.songs()]
    i = slugs.index("four-chords")
    learn = lambda name, pkg: m5.run(name, m5.PLAY_MS + 8000, m5.open_song(i) + m5.press(m5.PLAY_MS, "PLAY"), flash="empty11", pkg=pkg)           # noqa: E731
    bt20 = lambda name, pkg: m5.run(name, 14000, m8.BT + ["4450:e2:19", "4460:e3:4"] + P(4700, "PLAY"), mode=None, flash="empty11", pkg=pkg)       # noqa: E731
    jobs = {
        "learn-old": lambda: learn("m12p5-learn-old", rollback),
        "learn-new": lambda: learn("m12p5-learn-new", None),
        "bt-old": lambda: bt20("m12p5-bt-old", rollback),
        "bt-new": lambda: bt20("m12p5-bt-new", None),
        "pg": lambda: pg_run("m12p5-pg", T + 6000, P(T, "PLAY") + hold_home(T + 4500), 0),
    }
    R = run_all(jobs)
    S = {k: r["stats"] for k, r in R.items()}
    for k in ("learn", "bt"):
        a, b = R[f"{k}-old"]["left"], R[f"{k}-new"]["left"]
        same = len(a) == len(b) and all(x == y for x, y in zip(a, b))
        n = S[f"{k}-new"]
        check(same and len(a) > 100000 and n["starts"] == 1 and not R[f"{k}-new"]["halt"] and n["mood_cur"] == 0 and n["gap_dropped"] == 0 and n["gap_cuts"] == 0,
              f"{'SONG LEARN: Four Chord Tune' if k == 'learn' else 'BACKTRACK: No. 20 12-BAR BLUES, SHUFFLE'}: the audio of 0.12.0 is sample for sample the audio of 0.11.0 "
              f"({len(a)} samples, identical {same}); the remap and the gaps are off (mood {n['mood_cur']}, withheld {n['gap_dropped']}, cuts {n['gap_cuts']})")
    pg = R["pg"]
    old_learn = m5.run("m12p5-rb-learn", m5.PLAY_MS + 5000, m5.open_song(i) + m5.press(m5.PLAY_MS, "PLAY"), flash=str(pg["flash"]), pkg=rollback)
    old_th = m5.run("m12p5-rb-theory", 5400, m11.TH + P(4600, "PLAY"), mode=None, flash=str(pg["flash"]), pkg=rollback)
    ol, ot = old_learn["stats"], old_th["stats"]
    check(not pg["halt"] and not old_learn["halt"] and not old_th["halt"] and ol["starts"] == 1 and ol["notes_on"][1] > 0 and ot["ui_view"] == V_PLAY and ot["mode"] == 4,
          f"the rollback: 0.11.0's package boots on the flash 0.12.0 left, plays Four Chord Tune ({ol['notes_on'][1]} bass notes) and opens its THEORY lesson (view {ot['ui_view']}); "
          f"no halt")
    sub = {}
    for name, cmd in (("m104", ["tools/m104_test.py", "--only", "m104p1,m104p3,m104p4"]), ("m11", ["tools/m11_test.py", "--only", "m11p2"])):
        out = m5.OUT / f"sub-{name}"
        r = subprocess.run([str(ROOT / ".venv/bin/python"), "-I", *cmd, "--pkg", str(m5.PKG), "--out", str(out)], cwd=ROOT, capture_output=True, text=True)
        sub[name] = (r.returncode, (r.stdout.strip().splitlines() or [""])[-1])
    check(all(v[0] == 0 for v in sub.values()),
          f"older suites on this package: m104 --only m104p1,m104p3,m104p4: {sub['m104'][1]!r} (exit {sub['m104'][0]}); m11 --only m11p2 (SYNTH): {sub['m11'][1]!r} (exit {sub['m11'][0]})")
    rep += lines
    return st["ok"]


# --------------------------------------------------------------------------------------------- m12p6
def test_m12p6(rep):
    lines, st, check = m5.checker("M12 part 6: screenshots (docs/step-M12/)")
    gt = int(T + GBAR)
    jobs = {
        "mode": lambda: m5.run("m12p6-mode", 4700, [], mode=None, flash="empty11"),
        "mode2": lambda: m5.run("m12p6-mode2", 4700, ["4050:e0:2"], mode=None, flash="empty11"),
        "list": lambda: m5.run("m12p6-list", 5200, PG, mode=None, flash="empty11"),
        "list2": lambda: m5.run("m12p6-list2", 5200, PG + ["4400:e0:1"], mode=None, flash="empty11"),
        "hook0": lambda: pg_run("m12p6-hook0", 6000, [], 0),
        "hook1": lambda: pg_run("m12p6-hook1", 6000, [], 1),
        "hook2": lambda: pg_run("m12p6-hook2", 6000, [], 2),
        "help0": lambda: pg_run("m12p6-help0", 6500, P(6000, "GLO"), 0),
        "help1": lambda: pg_run("m12p6-help1", 6500, P(6000, "GLO"), 1),
        "help2": lambda: pg_run("m12p6-help2", 6500, P(6000, "GLO"), 2),
        "bass-do0": lambda: pg_run("m12p6-bass-do0", T + BAR0 + 900, P(T, "PLAY"), 0),
        "bass-now": lambda: pg_run("m12p6-bass-now", T + BAR0 * 3 + 40, P(T, "PLAY") + bass_presses(2), 0),
        "bass-chords": lambda: pg_run("m12p6-bass-chords", T + BAR0 * 5 + 900, P(T, "PLAY") + bass_presses(8), 0),
        "bass-stop": lambda: pg_run("m12p6-bass-stop", T + BAR0 * 5, P(T, "PLAY") + bass_presses(4) + P(T + BAR0 * 4 + 800, "PLAY"), 0),
        "bass-cele": lambda: pg_run("m12p6-bass-cele", T + BAR0 * 8 + 450, P(T, "PLAY") + bass_presses(8), 0),
        "bass-cele2": lambda: pg_run("m12p6-bass-cele2", T + BAR0 * 8 + 1100, P(T, "PLAY") + bass_presses(8), 0),
        "bass-cele3": lambda: pg_run("m12p6-bass-cele3", T + BAR0 * 8 + 1700, P(T, "PLAY") + bass_presses(8), 0),
        "bass-play": lambda: pg_run("m12p6-bass-play", T + BAR0 * 8 + 4500, P(T, "PLAY") + bass_presses(8), 0),
        "notin": lambda: pg_run("m12p6-notin", T + 800, P(T, "PLAY") + [f"{T + 400}:e4:1"], 0),
        "sad-do": lambda: sad_run("m12p6-sad-do", T3 + 5000, P(T3, "PLAY")),
        "sad-min": lambda: sad_run("m12p6-sad-min", int(T3 + SAD_BAR_MS[0] * 6), P(T3, "PLAY") + [f"{int(T3 + SAD_BAR_MS[0] * 3 + 600)}:{K2}:1"]),
        "sad-ease": lambda: sad_run("m12p6-sad-ease", int(T3 + SAD_BAR_MS[0] * 4 + 100), P(T3, "PLAY") + [f"{int(T3 + SAD_BAR_MS[0] * 3 + 600)}:{K2}:1"]),
        "sad-saints": lambda: sad_run("m12p6-sad-saints", T3 + 6000, P(T3, "PLAY"), 1, True),
        "sad-susanna": lambda: sad_run("m12p6-sad-susanna", T3 + 6000, P(T3, "PLAY"), 2),
        "sad-stop": lambda: sad_run("m12p6-sad-stop", T3 + 5000, P(T3, "PLAY") + P(T3 + 4000, "PLAY")),
        "sad-popup": lambda: sad_run("m12p6-sad-popup", T3 + 5000, P(T3, "PLAY") + [f"{T3 + 4400}:{K1}:1"]),
        "sad-cele": lambda: sad_run("m12p6-sad-cele", int(T3 + SAD_BAR_MS[0] * 3 + 600 + SAD_BAR_MS[0] * 5 + 2400), P(T3, "PLAY") + [f"{int(T3 + SAD_BAR_MS[0] * 3 + 600)}:{K2}:1", f"{int(T3 + SAD_BAR_MS[0] * 3 + 600 + SAD_BAR_MS[0] * 5)}:{K2}:-1"]),
        "gap-listen": lambda: pg_run("m12p6-gap-listen", int(gt + 0.3 * GBAR), P(T, "PLAY"), 2),
        "gap-ready": lambda: pg_run("m12p6-gap-ready", int(gt + 1.3 * GBAR), P(T, "PLAY"), 2),
        "gap-in": lambda: pg_run("m12p6-gap-in", int(gt + 1.85 * GBAR), P(T, "PLAY") + keys(int(gt + 1.7 * GBAR), ["C4", "E4"]) + keys(int(gt + 1.75 * GBAR), ["F4"]), 2),
        "gap-in2": lambda: pg_run("m12p6-gap-in2", int(gt + 3.85 * GBAR), P(T, "PLAY") + gap_presses(2), 2),
        "gap-cele": lambda: pg_run("m12p6-gap-cele", int(T + GBAR * 9.15), P(T, "PLAY") + gap_presses(4), 2),
        "gap-play": lambda: pg_run("m12p6-gap-play", int(T + GBAR * 11.4), P(T, "PLAY") + gap_presses(4), 2),
        "gap-stop": lambda: pg_run("m12p6-gap-stop", int(gt + 1.0 * GBAR), P(T, "PLAY") + P(T + 3000, "PLAY"), 2),
    }
    R = run_all(jobs, 3)
    SHOTS.mkdir(parents=True, exist_ok=True)
    for k in jobs:
        f = m5.OUT / f"m12p6-{k}.png"
        if f.exists():
            shutil.copy(f, SHOTS / f"{k}.png")

    def crashed(r):          # fm1-base's crash screen: a dark red page
        px = r["lcd"].convert("RGB").resize((240, 240)).getpixel((120, 200))
        return px[0] > 120 and px[1] < 40 and px[2] < 40
    check(not any(r["halt"] or crashed(r) for r in R.values()) and all((SHOTS / f"{k}.png").exists() for k in jobs),
          f"{len(jobs)} screenshots in docs/step-M12/ ({', '.join(jobs)}), no crash screen, no halt")
    rep += lines
    return st["ok"]


PARTS = {"m12p1": test_m12p1, "m12p2": test_m12p2, "m12p3": test_m12p3, "m12p4": test_m12p4, "m12p6": test_m12p6}


def main():
    import time
    ap = argparse.ArgumentParser()
    ap.add_argument("--only")
    ap.add_argument("--pkg")
    ap.add_argument("--rollback")
    ap.add_argument("--out")
    ap.add_argument("--jobs", type=int, default=2)
    a = ap.parse_args()
    m5.OUT = Path(a.out).resolve() if a.out else ROOT / "build/emu/m12"
    if a.pkg:
        m5.PKG = Path(a.pkg).resolve()
    rollback = Path(a.rollback).resolve() if a.rollback else ROLLBACK
    m5.OUT.mkdir(parents=True, exist_ok=True)
    only = set(a.only.split(",")) if a.only else {"m12p1", "m12p2", "m12p3", "m12p4", "m12p5", "m12p6"}
    m11.blank_flash()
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
    if "m12p5" in only:
        reports["m12p5"] = []
        results["m12p5"] = timed("m12p5", test_m12p5, reports["m12p5"], rollback)
    sha = subprocess.run(["sha256sum", str(m5.PKG)], capture_output=True, text=True).stdout.split()[0]
    text = [f"# M12 emulator tests\n\nPackage: {m5.PKG}, sha256 {sha}\n"]
    for k in sorted(reports):
        text += reports[k]
    text.append(f"\n**{'ALL PASS' if all(results.values()) else 'FAILURES: ' + ', '.join(k for k, v in results.items() if not v)}**\n")
    (m5.OUT / "report.md").write_text("\n".join(text))
    (m5.OUT / "times.txt").write_text("".join(f"{k}: {v:.0f} s\n" for k, v in sorted(times.items())) + f"total: {time.time() - t0:.0f} s\n")
    print("\n".join(text))
    sys.exit(0 if all(results.values()) else 1)


if __name__ == "__main__":
    main()
