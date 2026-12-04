#!/usr/bin/env python3
# rc_test.py -- version 1.0.1, the release candidate: an end-to-end acceptance pass in the emulator on the final package (docs/plan-1.0.1.md
# Part 3.4): boot with the three flash IDs; every mode-screen row and back; every built-in song and backtrack; SIMPLE SYNTH; THEORY PLAYGROUND;
# settings and factory reset; songs over USB; the update from 0.18.0 and the rollback; a 30 minute soak; the CPU in every mode. Built on the
# earlier suites' runner. Laptop and emulator only: never touches the FM-1 (tools/fm1song.sh only ever with --emu-pipe).
# SPDX-License-Identifier: GPL-3.0-or-later
#
#   .venv/bin/python -I tools/rc_test.py [--only boot,..] [--pkg PKG] [--old PKG] [--out DIR] [--jobs 4]   -> DIR/report.md (default build/emu/rc)
import argparse
import re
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
import m11_test as m11                   # noqa: E402
import m14_test as m14                   # noqa: E402
import m16_test as m16                   # noqa: E402
import m17_test as m17                   # noqa: E402
import m18_test as m18                   # noqa: E402  (its stats parser: every word up to M18's)
from fm1song import compile_folder, read_compiled   # noqa: E402

V_LIST, V_PLAY, V_HELP, V_SETTINGS, V_MODE, V_SYNTH, V_SETUP, V_RESET, V_TLIST, V_ABOUT = 0, 1, 2, 3, 6, 7, 9, 10, 11, 12
PH_HOOK, PH_AHA, PH_PLAY = 0, 2, 3
B_ARP, B_SEL = 8, 1
P = m5.press_raw
cpu, rms, key = m14.cpu, m16.rms, m16.key
K1, K2, K3, K4, PRE, SEL, ALGO = m14.K1, m14.K2, m14.K3, m14.K4, m14.PRE, m14.SEL, m14.ALGO
cf, gm, lit = m18.cf, m18.gm, m18.lit
OLD = ROOT / "build/step-M18/fm1acc-0.18.0.fwsc"
JOBS = 4
CPU = {}                                  # mode -> the worst (render_max + synth_render_max) / budget seen
APP_LO, APP_HI = 0x4000, 0x97000          # what an update replaces (checked against two blank images in test_update)
STORE_LO, STORE_HI, PRE_LO, PRE_HI = 0x97000, 0xDC000, 0xDE000, 0xE0000
TH = ["4050:e0:2", "4200:PLAY", "4260:PLAY^"]     # the mode screen: SELECT to THEORY PLAYGROUND, PLAY
SY = ["4050:e0:3", "4200:PLAY", "4260:PLAY^"]     # ... to SIMPLE SYNTH
ROW = {"BASS": 0, "CALL": 1, "SAD": 2, "CIRCLE": 3, "GAME": 4, "COMP": 5}
T = 6400


def run_all(jobs, n=None):
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(n or JOBS) as ex:
        futs = {k: ex.submit(f) for k, f in jobs.items()}
        return {k: f.result() for k, f in futs.items()}


def job(*a, **kw):
    return lambda: m5.run(*a, **kw)


def th(name, ms, nug, sc, flash=None, **kw):
    """THEORY PLAYGROUND on this flash: nugget `nug` opened at its welcome screen (at 4600), then sc"""
    pre = TH + ([f"4400:e0:{ROW[nug]}"] if ROW[nug] else []) + P(4600, "PLAY")
    return m5.run(name, ms, pre + sc, mode=None, flash=flash or m8.bt_flash(), **kw)


def sy(name, ms, sc, flash="empty11", **kw):
    return m5.run(name, ms, SY + sc, mode=None, flash=flash, **kw)


def note(mode, runs):
    for r in runs:
        s = r["stats"]
        if s and s.get("budget"):
            CPU[mode] = max(CPU.get(mode, 0), cpu(r))


def clean(r):
    w = re.search(r"(\d+) watchdog resets", r["out"])
    return not r["halt"] and r["stats"] is not None and not (w and int(w.group(1)))


def keep(out, r, name):
    d = out / "shots"
    d.mkdir(parents=True, exist_ok=True)
    shutil.copy(m5.OUT / f"{r['name']}.png", d / f"{name}.png")
    return f"{name}.png"


def tail_rms(r, ms=1000):
    return rms(r, r["ms"] - ms, r["ms"])


def library():
    """songs/library.txt compiled -> (the songs sorted by title as the firmware lists them, the backtracks in the list's order)"""
    paths = [ROOT / l.strip() for l in (ROOT / "songs/library.txt").read_text().splitlines() if l.strip() and not l.startswith("#")]
    c = [(p, read_compiled(compile_folder(p)[0])) for p in paths]
    songs = sorted((x for x in c if "backtracks" not in str(x[0])), key=lambda x: x[1]["title"].lower())
    bts = [x for x in c if "backtracks" in str(x[0])]
    return songs, bts


def bar_ms(c, bpm=None):
    num = int(c["time_signature"][0])
    return num * 60000.0 / (bpm or m5.own_bpm(c))


def song_ticks(c):
    return max((e[0] for ly in c["layers"].values() for evs in ly["variants"].values() for e in evs), default=0)


# --------------------------------------------------------------------------------------------- boot: the three flash IDs
def test_boot(out, check):
    send = f"{m5.SEND} send --emu-pipe {ROOT}/songs/saints"
    jobs = {}
    for fid in ("856014", "b36014", "c84017"):
        jobs[f"mode-{fid}"] = job(f"boot-mode-{fid}", 5600, [], flash_id=fid, flash="empty", mode=None)
        jobs[f"play-{fid}"] = job(f"boot-play-{fid}", 12000, m5.open_song(0) + P(m5.PLAY_MS, "PLAY"), flash_id=fid, flash="empty")
        jobs[f"sy-{fid}"] = job(f"boot-sy-{fid}", 6400, SY + ["5000:C4"], flash_id=fid, flash="empty", mode=None)
        jobs[f"send-{fid}"] = job(f"boot-send-{fid}", 90000, [], flash_id=fid, flash="empty", host=send)
        jobs[f"blank-{fid}"] = job(f"boot-blank-{fid}", 5600, [], flash_id=fid, flash=None, mode=None)
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    empty = Path(m5.FLASH["empty"]).read_bytes()
    check(all(clean(r) for r in R.values()), f"{len(R)} boots and runs with 0x856014, 0xB36014 and the unknown 0xC84017: no halt, no watchdog reset")
    for fid in ("856014", "b36014"):
        s = S[f"send-{fid}"]
        wrote = Path(R[f"send-{fid}"]["flash"]).read_bytes()[STORE_LO:STORE_HI] != empty[STORE_LO:STORE_HI]
        check(S[f"mode-{fid}"]["ui_view"] == V_MODE and S[f"blank-{fid}"]["ui_view"] == V_MODE and S[f"play-{fid}"]["starts"] == 1 and tail_rms(R[f"play-{fid}"]) > 80
              and tail_rms(R[f"sy-{fid}"]) > 50 and wrote,
              f"flash ID 0x{fid.upper()}: the mode screen (also on a blank chip), a built-in song plays (rms {tail_rms(R[f'play-{fid}']):.0f}), the keys sound, a song is sent and stored ({wrote})")
    same = Path(R["send-c84017"]["flash"]).read_bytes() == empty
    refused = [l for l in R["send-c84017"]["out"].splitlines() if re.search(r"refus|storage|not stored|error|failed", l, re.I)][:2]
    check(S["mode-c84017"]["ui_view"] == V_MODE and same and tail_rms(R["sy-c84017"]) > 50,
          f"unknown ID 0xC84017: the mode screen, the keys sound (rms {tail_rms(R['sy-c84017']):.0f}), a send writes nothing (flash unchanged {same}): {refused}; "
          f"the built-in song: starts {S['play-c84017']['starts']}, rms {tail_rms(R['play-c84017']):.0f}")
    for fid in ("856014", "c84017"):
        keep(out, R[f"mode-{fid}"], f"boot-mode-{fid}")
        keep(out, R[f"play-{fid}"], f"boot-learn-{fid}")
    keep(out, R["send-c84017"], "boot-send-refused")
    for ms in (700, 2000, 3300):
        keep(out, m5.run(f"boot-splash-{ms}", ms, [], flash="empty", mode=None), f"splash-{ms}")


# --------------------------------------------------------------------------------------------- the mode screen: every row, and back
def test_modes(out, check):
    names = ("learn", "backtrack", "theory", "synth")
    views = (V_LIST, V_SETUP, V_TLIST, V_SYNTH)
    jobs = {"mode": job("modes-mode", 5000, [], flash="empty11", mode=None)}
    for i, n in enumerate(names):
        sc = ([f"4050:e0:{i}"] if i else []) + P(4200, "PLAY")
        jobs[n] = job(f"modes-{n}", 5600, sc, flash="empty11", mode=None)
        taps = P(5800, "HOME") + (P(6300, "HOME") if n in ("learn", "theory") else [])      # (their lists: first up to the folders / groups)
        jobs[f"{n}-home"] = job(f"modes-{n}-home", 7200, sc + taps, flash="empty11", mode=None)
        jobs[f"{n}-held"] = job(f"modes-{n}-held", 8600, sc + ["5800:HOME", "8100:HOME^"], flash="empty11", mode=None)
        jobs[f"{n}-glo"] = job(f"modes-{n}-glo", 6400, sc + P(5800, "GLO"), flash="empty11", mode=None)
    glo = P(4200, "PLAY") + P(4800, "GLO")
    jobs["learn-glo2"] = job("modes-learn-glo2", 6200, glo + P(5400, "GLO"), flash="empty11", mode=None)
    jobs["about"] = job("modes-about", 8000, glo + P(5400, "GLO") + [f"6000:{SEL}:20"] + P(6600, "PLAY"), flash="empty11", mode=None)
    jobs["views"] = job("modes-views", 8000, glo + P(5400, "GLO") + [f"6000:{SEL}:7"] + P(6600, "PLAY"), flash="empty11", mode=None)
    jobs["wipe"] = job("modes-wipe", 8000, glo + P(5400, "GLO") + [f"6000:{SEL}:13"] + P(6600, "PLAY"), flash="empty11", mode=None)
    jobs["settings-mid"] = job("modes-settings-mid", 7000, glo + P(5400, "GLO") + [f"6000:{SEL}:9"], flash="empty11", mode=None)
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(clean(r) for r in R.values()) and S["mode"]["ui_view"] == V_MODE, f"{len(R)} runs: no halt; the mode screen")
    for n, v in zip(names, views):
        check(S[n]["ui_view"] == v and S[f"{n}-home"]["ui_view"] == V_MODE and S[f"{n}-held"]["ui_view"] == V_MODE,
              f"{n}: opens (view {S[n]['ui_view']}), HOME comes back to the mode screen (tap {S[f'{n}-home']['ui_view']}, held {S[f'{n}-held']['ui_view']})")
    check(S["learn-glo2"]["ui_view"] == V_SETTINGS and S["about"]["ui_view"] == V_ABOUT, f"GLO, GLO: the settings ({S['learn-glo2']['ui_view']}); the last row: About ({S['about']['ui_view']})")
    for k, r in R.items():
        keep(out, r, f"modes-{k}")


# --------------------------------------------------------------------------------------------- SONG LEARN
def test_learn(out, check):
    songs, _ = library()
    check(len(songs) == 15, f"songs/library.txt: {len(songs)} songs")
    start = m5.PLAY_MS
    jobs = {}
    for i, (_, c) in enumerate(songs):
        ms = int(start + 2000 + 5 * bar_ms(c) + 500)
        jobs[c["slug"]] = (lambda i, c, ms: lambda: m5.run(f"learn-{c['slug']}", ms, m5.open_song(i) + m5.press(start, "PLAY"), flash=None))(i, c, ms)
        jobs[f"{c['slug']}-list"] = (lambda i, c: lambda: m5.run(f"learn-{c['slug']}-open", 5800, m5.open_song(i), flash=None))(i, c)
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(clean(r) for r in R.values()), f"{len(R)} runs on a blank chip: no halt")
    bad, rows = [], []
    for _, c in songs:
        s, r = S[c["slug"]], R[c["slug"]]
        bars = s["last_tick"] / (int(c["time_signature"][0]) * c["ppq"])
        loud = tail_rms(r, 3000)
        rows.append(f"{c['slug']} {bars:.1f} bars rms {loud:.0f}")
        if not (s["list_n"] == 15 and s["starts"] == 1 and (bars >= 4 or s["ends"] == 1) and loud > 60):
            bad.append((c["slug"], s["list_n"], s["starts"], round(bars, 1), round(loud)))
        keep(out, r, f"learn-{c['slug']}")
        keep(out, R[f"{c['slug']}-list"], f"learn-{c['slug']}-open")
    check(not bad, f"each of the 15 built-in songs opens and plays 4 bars: {'; '.join(rows)}; failing: {bad}")
    check(len({S[c['slug']]['song_crc'] for _, c in songs}) == 15, "15 different songs were opened")
    note("SONG LEARN", R.values())
    # one whole song to its end (the shortest)
    secs = lambda c: song_ticks(c) / c["ppq"] * 60.0 / m5.own_bpm(c)          # noqa: E731
    i = min(range(15), key=lambda k: secs(songs[k][1]))
    c = songs[i][1]
    r = m5.run("learn-whole", int(start + (secs(c) + 25) * 1000), m5.open_song(i) + m5.press(start, "PLAY"), flash=None)
    s = r["stats"]
    check(clean(r) and s["ends"] == 1 and tail_rms(r) < 40, f"one whole song, {c['slug']} ({secs(c):.0f} s): plays to its end (ends {s['ends']}), silent afterwards (rms {tail_rms(r):.0f})")
    keep(out, r, "learn-whole-end")
    # mute each layer once; the key, the tempo, the level
    i = next(k for k, (_, c) in enumerate(songs) if c["slug"] == "saints")
    base = m5.open_song(i) + m5.press(start, "PLAY")
    jobs = {"base": lambda: m5.run("learn-base", 20000, base, flash=None),
            "key": lambda: m5.run("learn-key", 12000, base + [f"8000:{K4}:2"], flash=None),
            "tempo": lambda: m5.run("learn-tempo", 12000, base + [f"8000:{SEL}:20"], flash=None),
            "level": lambda: m5.run("learn-level", 20000, base + [f"8000:{K2}:2", f"8100:{K3}:2"], flash=None),
            "master": lambda: m5.run("learn-master", 20000, base + ["8000:pot:600"], flash=None)}
    for li, b in enumerate(("FX", "SCL", "ENV", "LFO")):
        jobs[f"mute{li}"] = (lambda li, b: lambda: m5.run(f"learn-mute{li}", 20000, base + P(7500, b) + P(7900, b) + ([] if b == "ENV" else P(8300, b)), flash=None))(li, b)   # (pick the part, QUIET, MUTED; your part: one less)
    jobs["mute-all"] = lambda: m5.run("learn-mute-all", 20000, base + [e for li, b in enumerate(("FX", "SCL", "ENV", "LFO")) for k in range(2 if b == "ENV" else 3) for e in P(7000 + 1200 * li + 350 * k, b)], flash=None)
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(clean(r) for r in R.values()), "mute / key / tempo / level runs: no halt")
    skipped = [S[f"mute{li}"]["notes_skipped"][li] for li in range(4)]
    check(all(skipped), f"each layer muted once: its notes held back (drums, bass, harmony, melody: {skipped})")
    check(tail_rms(R["mute-all"], 3000) < 0.2 * tail_rms(R["base"], 3000), f"all four muted: rms {tail_rms(R['mute-all'], 3000):.0f} against {tail_rms(R['base'], 3000):.0f}")
    check(S["key"]["transpose"] == 2, f"K4 +2: the key moves up 2 semitones (transpose {S['key']['transpose']})")
    check(S["tempo"]["bpm"] > S["base"]["bpm"], f"SELECT: the tempo {S['base']['bpm']} -> {S['tempo']['bpm']} BPM")
    check(S["level"]["levels"] != S["base"]["levels"] if "levels" in S["base"] else R["level"]["left"] != R["base"]["left"],
          f"K2 / K3: the levels change ({S['base'].get('levels')} -> {S['level'].get('levels')})")
    check(tail_rms(R["master"], 3000) < 0.6 * tail_rms(R["base"], 3000), f"MASTER turned down: rms {tail_rms(R['master'], 3000):.0f} against {tail_rms(R['base'], 3000):.0f}")
    note("SONG LEARN", R.values())
    for k in ("base", "key", "tempo", "level", "mute2", "mute-all"):
        keep(out, R[k], f"learn-saints-{k}")
    # every view of every part, help, settings: screenshots for the audit
    jobs = {}
    for part, b in enumerate((None, "SCL", None, "LFO")):
        for v in range(6):
            sc = m5.open_song(i) + (m5.hold(5200, b) if b else []) + m5.press(start + 800, "PLAY") + [e for k in range(v) for e in P(7800 + 350 * k, "EDIT")]
            jobs[f"view-{part}-{v}"] = (lambda part, v, sc: lambda: m5.run(f"learn-view-{part}-{v}", 12000, sc, flash=None))(part, v, sc)
    jobs["help"] = lambda: m5.run("learn-help", 9000, base + P(8000, "GLO"), flash=None)
    jobs["paused"] = lambda: m5.run("learn-paused", 10000, base + P(8000, "PLAY"), flash=None)
    jobs["loop"] = lambda: m5.run("learn-loop", 14000, base + P(8000, "SEQ") + P(9500, "SEQ"), flash=None)
    jobs["list"] = lambda: m5.run("learn-list", 5000, [], flash=None)
    jobs["list-help"] = lambda: m5.run("learn-list-help", 5600, P(4800, "GLO"), flash=None)
    jobs["rec"] = lambda: m5.run("learn-rec", 8700, base + P(8200, "REC"), flash=None)
    jobs["knob"] = lambda: m5.run("learn-knob", 8700, base + [f"8200:{K1}:1"], flash=None)
    R = run_all(jobs)
    check(all(clean(r) for r in R.values()), f"{len(R)} views, help, pause, loop, list runs: no halt")
    for k, r in R.items():
        keep(out, r, f"learn-{k}")


# --------------------------------------------------------------------------------------------- BACKTRACK
def test_backtrack(out, check):
    _, bts = library()
    check(len(bts) == 42, f"songs/library.txt: {len(bts)} backtracks")
    jobs = {}
    for n in range(1, 43):
        c = bts[n - 1][1]
        sc = m8.BT + ([f"4700:{K1}:{n - 1}"] if n > 1 else []) + P(5400, "PLAY")
        jobs[n] = (lambda n, sc, ms: lambda: m5.run(f"bt-{n}", ms, sc, mode=None, flash=None))(n, sc, int(5400 + 2500 + 6 * bar_ms(c)))
        jobs[f"{n}-setup"] = (lambda n, sc: lambda: m5.run(f"bt-{n}-setup", 5300, sc[:-2], mode=None, flash=None))(n, sc)
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(clean(r) for r in R.values()), f"{len(R)} runs on a blank chip: no halt")
    bad, rows = [], []
    for n in range(1, 43):
        c, s = bts[n - 1][1], S[n]
        bars = s["last_tick"] / (int(c["time_signature"][0]) * c["ppq"])
        loud = tail_rms(R[n], 3000)
        rows.append(f"{n}:{bars:.0f}/{loud:.0f}")
        if not (s["bt_n"] == 42 and s["bt_prog"] == n and s["starts"] == 1 and bars >= 4 and loud > 60):
            bad.append((n, c["slug"], s["bt_prog"], s["starts"], round(bars, 1), round(loud)))
        keep(out, R[n], f"bt-{n}")
        keep(out, R[f"{n}-setup"], f"bt-{n}-setup")
    check(not bad, f"each of the 42 built-in backtracks opens and plays 4 bars (number:bars/rms {' '.join(rows)}); failing: {bad}")
    note("BACKTRACK", R.values())
    # one whole form to its ending, at the top tempo
    r = m5.run("bt-whole", 330000, m8.BT + [f"4900:{ALGO}:-10", f"5000:{SEL}:127"] + P(5400, "PLAY"), mode=None, flash=None)
    s = r["stats"]
    check(clean(r) and s["ends"] == 1 and tail_rms(r) < 40, f"one whole form (structure {s['bt_structure']}, {s['bpm']} BPM) plays to its ending: ends {s['ends']}, silent afterwards (rms {tail_rms(r):.0f})")
    keep(out, r, "bt-whole-end")
    base = m8.BT + P(5400, "PLAY")
    jobs = {"base": lambda: m5.run("bt-base", 14000, base, mode=None, flash=None),
            "style": lambda: m5.run("bt-style", 30000, base + [f"8000:{K2}:1"], mode=None, flash=None),
            "key": lambda: m5.run("bt-key", 20000, base + [f"8000:{K4}:2"], mode=None, flash=None),
            "structure": lambda: m5.run("bt-structure", 5600, m8.BT + [f"5000:{ALGO}:1"], mode=None, flash=None),
            "structure0": lambda: m5.run("bt-structure0", 5600, m8.BT, mode=None, flash=None),
            "kit": lambda: m5.run("bt-kit", 12000, base + P(8000, "SEQ"), mode=None, flash=None),
            "paused": lambda: m5.run("bt-paused", 11000, base + P(9000, "PLAY"), mode=None, flash=None),
            "scale": lambda: m5.run("bt-scale", 11000, base + P(9000, "EDIT"), mode=None, flash=None),
            "scale2": lambda: m5.run("bt-scale2", 11500, base + P(9000, "EDIT") + P(9500, "EDIT"), mode=None, flash=None),
            "help": lambda: m5.run("bt-help", 10000, base + P(9000, "GLO"), mode=None, flash=None),
            "setup-help": lambda: m5.run("bt-setup-help", 5600, m8.BT + P(4900, "GLO"), mode=None, flash=None),
            "rec": lambda: m5.run("bt-rec", 9600, base + P(9100, "REC"), mode=None, flash=None),
            "home": lambda: m5.run("bt-home", 10500, base + P(9000, "HOME"), mode=None, flash=None),
            "home-quiet": lambda: m5.run("bt-home-quiet", 16000, base + ["9000:HOME", "11500:HOME^"], mode=None, flash=None)}
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(clean(r) for r in R.values()), "style / key / structure / kit / views: no halt")
    check(S["style"]["bt_style_now"] != S["base"]["bt_style_now"], f"K2: the style changes ({S['base']['bt_style_now']} -> {S['style']['bt_style_now']})")
    check(S["key"]["bt_key"] != S["base"]["bt_key"], f"K4: the key changes ({S['base']['bt_key']} -> {S['key']['bt_key']})")
    check(S["structure"]["bt_structure"] != S["structure0"]["bt_structure"], f"ALGORITHM: the structure changes ({S['structure0']['bt_structure']} -> {S['structure']['bt_structure']})")
    check(S["kit"].get("kit") != S["base"].get("kit"), f"SEQ: the band kit changes ({S['base'].get('kit')} -> {S['kit'].get('kit')})")
    check(S["home"]["ui_view"] == V_SETUP and S["home-quiet"]["ui_view"] == V_MODE and tail_rms(R["home-quiet"]) < 30,
          f"HOME: setup ({S['home']['ui_view']}); held: the mode screen ({S['home-quiet']['ui_view']}), silent (rms {tail_rms(R['home-quiet']):.0f}: no stuck note)")
    note("BACKTRACK", R.values())
    for k, r in R.items():
        keep(out, r, f"bt-{k}")


# --------------------------------------------------------------------------------------------- SIMPLE SYNTH
def test_synth(out, check):
    n = len(m8.PRESETS)
    jobs = {f"p{i}": (lambda i: lambda: sy(f"sy-p{i}", 6300, ([f"4500:{PRE}:{i}"] if i else []) + ["5000:C4", "6200:C4^"]))(i) for i in range(n)}
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(clean(r) for r in R.values()), f"{n} presets: no halt")
    bad = [(i, m8.PRESETS[i], S[f"p{i}"]["synth_preset"], round(rms(R[f"p{i}"], 5000, 6200))) for i in range(n)
           if S[f"p{i}"]["synth_preset"] != i or rms(R[f"p{i}"], 5000, 6200) < 30]
    levels = sorted((round(rms(R[f"p{i}"], 5000, 6200)), m8.PRESETS[i]) for i in range(n))
    check(n == 35 and not bad, f"every stock preset ({n}) plays a note; quietest {levels[:3]}, loudest {levels[-3:]}; failing: {bad}")
    note("SIMPLE SYNTH", R.values())
    for i in (0, 11, 34):
        keep(out, R[f"p{i}"], f"synth-preset-{i + 1}")
    chord = ["6030:C4", "6031:E4", "6032:G4", "9300:C4^", "9300:E4^", "9300:G4^"]
    views = ("waveform", "eq", "voices", "stereo-xy", "synthwave", "fireworks", "off")
    jobs = {"arp-off": lambda: sy("sy-arp-off", 9500, P(4400, "PLAY") + chord),
            "arp-sync": lambda: sy("sy-arp-sync", 9500, P(4400, "PLAY") + P(5000, "ARP") + chord),
            "arp-free": lambda: sy("sy-arp-free", 9500, P(4400, "PLAY") + P(4800, "ARP") + P(5100, "ARP") + chord),
            "arp-3": lambda: sy("sy-arp-3", 6400, P(4500, "ARP") + P(4800, "ARP") + P(5100, "ARP")),
            "lfo": lambda: sy("sy-lfo", 8000, P(4500, "LFO") + [f"4800:{K1}:70", f"4900:{K2}:30", "5500:C4", "7500:C4^"]),
            "drums": lambda: sy("sy-drums", 9000, P(4400, "PLAY")),
            "menu": lambda: sy("sy-menu", 6000, P(4400, "PLAY") + P(5000, "SEQ")),
            "fill": lambda: sy("sy-fill", 10500, P(4400, "PLAY") + P(5000, "SEQ") + P(5500, "FX")),
            "ending": lambda: sy("sy-ending", 16000, P(4400, "PLAY") + P(5000, "SEQ") + P(5500, "ENV")),
            "env": lambda: sy("sy-env", 5400, P(4600, "ENV")), "fx": lambda: sy("sy-fx", 5400, P(4600, "FX")),
            "edit": lambda: sy("sy-edit", 5400, P(4600, "EDIT")), "help": lambda: sy("sy-help", 5400, P(4600, "GLO")),
            "settings": lambda: sy("sy-settings", 6200, P(4600, "GLO") + P(5200, "GLO")),
            "save": lambda: sy("sy-save", 5600, P(5000, "SAVE")),
            "rec": lambda: sy("sy-rec", 5400, P(4900, "REC")),
            "oct": lambda: sy("sy-oct", 5600, P(4800, "OCTUP")),
            "knob": lambda: sy("sy-knob", 5400, [f"4900:{K1}:3"]),
            "morph": lambda: sy("sy-morph", 6400, [f"4600:{ALGO}:-1"]),
            "leave": lambda: sy("sy-leave", 14000, P(4400, "PLAY") + P(5000, "ARP") + ["5600:C4", "5700:E4"] + ["7000:HOME", "9500:HOME^"])}
    for k in range(1, 8):
        jobs[f"view-{views[k % 7]}"] = (lambda k: lambda: sy(f"sy-view{k}", 8400, [e for i in range(k) for e in P(4500 + 250 * i, "SCL")] + P(5900, "PLAY") +
                                                           ["6200:C4", "6300:E4", "6400:G4", "7800:G4^", "8000:A3"]))(k)
    for k in range(1, 8):
        jobs[f"page{k}"] = (lambda k: lambda: sy(f"sy-page{k}", 5600, [f"4600:{ALGO}:{k}"]))(k)
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(clean(r) for r in R.values()), f"{len(R)} runs: no halt")
    check(S["arp-off"]["arp_steps"] == 0 and S["arp-sync"]["arp_steps"] > 8 and S["arp-free"]["arp_steps"] > 8 and S["arp-sync"]["arp_grid_off"] <= 2
          and not S["arp-3"]["btn_lit"] >> B_ARP & 1,
          f"ARP OFF ({S['arp-off']['arp_steps']} steps) / SYNC ({S['arp-sync']['arp_steps']}, off the grid {S['arp-sync']['arp_grid_off']} ticks) / FREE ({S['arp-free']['arp_steps']}); a third press: off")
    check(S["lfo"]["lfo_sync"] >= 1 and rms(R["lfo"], 5600, 7400) > 50, f"LFO: the page, RATE into sync (division {S['lfo']['lfo_sync']}), sounding")
    check(rms(R["drums"], 7000, 9000) > 60 and S["fill"]["drum_fills"] >= 1 and S["ending"]["drum_fill_last"] == 3 and tail_rms(R["ending"]) < 40,
          f"drums (rms {rms(R['drums'], 7000, 9000):.0f}), a fill ({S['fill']['drum_fills']}), the ending (kind {S['ending']['drum_fill_last']}), then silent (rms {tail_rms(R['ending']):.0f})")
    on = [(k, S[f"view-{v}"]["scl_kind"]) for k, v in enumerate(views)]
    check(all(S[f"view-{v}"]["ui_view"] == V_SYNTH for v in views), f"SCL: every visualizer view runs (box on per press count {on})")
    check(tail_rms(R["leave"]) < 30 and S["leave"]["ui_view"] == V_MODE, f"HOME held with arp, drums and keys held: the mode screen, silent (rms {tail_rms(R['leave']):.0f}: no stuck note)")
    note("SIMPLE SYNTH", R.values())
    for k, r in R.items():
        keep(out, r, f"synth-{k}")
    # the CPU's worst case: the heaviest effects, 8 keys, arp, drums, LFO sync
    c8 = ["F3", "G3", "A3", "C4", "D4", "E4", "F4", "A4"]
    on_ = lambda t: [f"{t}:{k}" for k in c8]                # noqa: E731
    off_ = lambda t: [f"{t}:{k}^" for k in c8]              # noqa: E731
    fx = (P(4500, "FX") + [f"4600:{K2}:30", f"4610:{K4}:20"] + P(4700, "FX") + [f"4800:{K3}:30", f"4810:{K4}:20"] + P(4900, "FX") + [f"5000:{K3}:30", f"5010:{K4}:20"] +
          P(5100, "FX") + [f"5200:{K3}:30"] + P(5300, "LFO") + [f"5400:{K2}:30", f"5480:{K2}:30", f"5410:{K3}:4", f"5420:{K4}:20", f"5430:{K1}:70"])
    jobs = {}
    for i in (3, 7, 8, 26, 33):
        sc = [f"4400:{PRE}:{i}"] + fx + P(5600, "HOME") + P(5800, "SCL") + on_(6000) + off_(9000) + on_(9500) + off_(12000)
        jobs[f"w{i}"] = (lambda i, sc: lambda: sy(f"sy-worst{i}", 13000, sc))(i, sc)
        sc2 = [f"4400:{PRE}:{i}"] + fx + P(5600, "HOME") + P(5700, "PLAY") + P(5800, "ARP") + on_(6000) + off_(12000)
        jobs[f"a{i}"] = (lambda i, sc: lambda: sy(f"sy-worst-arp{i}", 13000, sc))(i, sc2)
    R = run_all(jobs)
    check(all(clean(r) for r in R.values()), "the heavy runs: no halt")
    note("SIMPLE SYNTH", R.values())
    # save to a user slot (U05), power-cycle, load (the first saved one follows the 35 stock presets)
    r = sy("sy-save1", 7600, P(5000, "SAVE") + [f"5400:{K1}:2", f"5450:{K2}:1", "5500:e0:4"] + P(6000, "SAVE"))
    s = r["stats"]
    b = sy("sy-save-boot", 6600, [f"4500:{PRE}:35", "5200:C4"], flash=str(r["flash"]))
    t = b["stats"]
    check(clean(r) and clean(b) and s["preset_saves"] == 1 and t["preset_used"] == 1 and t["synth_preset"] == 35 and t["preset_name"].startswith("U05") and tail_rms(b, 800) > 30,
          f"a preset saved ({s['vp_title']!r}), power-cycled, loaded: {t['preset_name']!r} (preset {t['synth_preset']}, {t['preset_used']} saved), sounds (rms {tail_rms(b, 800):.0f})")
    keep(out, r, "synth-saved")
    keep(out, b, "synth-loaded")


# --------------------------------------------------------------------------------------------- THEORY PLAYGROUND
def test_theory(out, check):
    jobs = {"list": job("th-list", 5000, TH, flash="bt", mode=None), "list-info": job("th-list-info", 5600, TH + P(4900, "GLO"), flash="bt", mode=None),
            "groups": job("th-groups", 5600, TH + P(4900, "HOME"), flash="bt", mode=None),
            "blank-sad": lambda: m5.run("th-blank-sad", 6600, TH + ["4400:e0:2"] + P(4600, "PLAY") + P(5800, "PLAY"), mode=None, flash=None)}
    end = {"BASS": 17000, "COMP": 15000, "CALL": 5800 + 1600 + 37 * 1500 + 3000, "SAD": 90000, "CIRCLE": 19000}
    flows = {"BASS": P(5800, "PLAY") + P(T, "PLAY") + P(7300, "PLAY"),
             "COMP": P(T, "PLAY") + P(7000, "PLAY"),
             "CALL": [f"{T - 400}:{SEL}:68"] + P(T, "PLAY"),
             "SAD": P(T, "PLAY"),
             "CIRCLE": P(T, "PLAY") + P(7000, "PLAY")}
    for n, sc in flows.items():
        jobs[f"{n}-welcome"] = (lambda n: lambda: th(f"th-{n}-welcome", 5800, n, []))(n)
        jobs[f"{n}-info"] = (lambda n: lambda: th(f"th-{n}-info", 6400, n, P(5600, "GLO")))(n)
        jobs[f"{n}-opened"] = (lambda n: lambda: th(f"th-{n}-opened", 6900 if n != "BASS" else 7100, n, (P(5800, "PLAY") if n == "BASS" else []) + P(T if n == "BASS" else 5800, "PLAY")))(n)
        jobs[f"{n}-playing"] = (lambda n, sc: lambda: th(f"th-{n}-playing", 11000, n, sc))(n, sc)
        jobs[f"{n}-end"] = (lambda n, sc: lambda: th(f"th-{n}-end", end[n], n, sc))(n, sc)
        jobs[f"{n}-home"] = (lambda n, sc: lambda: th(f"th-{n}-home", 13500, n, sc + P(11500, "HOME")))(n, sc)
        jobs[f"{n}-rec"] = (lambda n, sc: lambda: th(f"th-{n}-rec", 11400, n, sc + P(11000, "REC")))(n, sc)
    cele = 5800 + 1600 + 36 * 1500 + 1500 + 1500
    jobs["CALL-cele"] = lambda: th("th-CALL-cele", cele, "CALL", flows["CALL"])
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(clean(r) for r in R.values()) and S["list"]["ui_view"] == V_TLIST, f"{len(R)} runs: no halt; the list")
    for n in flows:
        w, p, h, e = S[f"{n}-welcome"], S[f"{n}-playing"], S[f"{n}-home"], S[f"{n}-end"]
        loud = rms(R[f"{n}-playing"], 9000, 11000)
        check(w["ui_view"] == V_PLAY and w["pg_phase"] == PH_HOOK and loud > 60 and h["ui_view"] == V_TLIST and tail_rms(R[f"{n}-home"], 800) < 30,
              f"{n}: welcome (phase {w['pg_phase']}) -> PLAY -> plays (rms {loud:.0f}) -> HOME: the list ({h['ui_view']}), silent (rms {tail_rms(R[f'{n}-home'], 800):.0f})")
    check("Press PLAY to hear it again" in S["SAD-end"]["pg_do"] and tail_rms(R["SAD-end"]) < 30, f"MAKE IT SAD plays to its end: {S['SAD-end']['pg_do']!r}")
    check(S["CALL-cele"]["pg_cele"] > 0 and S["CALL-cele"]["chimes"] > 0 and S["CALL-end"]["pg_goal"] and tail_rms(R["CALL-end"], 500) < 40,
          f"CALL & RESPONSE: 36 bars, the celebration ({S['CALL-cele']['pg_cele']}), the chime ({S['CALL-cele']['chimes']} notes), then {S['CALL-end']['pg_do']!r}")
    check(not cf(S["CIRCLE-end"])["playing"] and tail_rms(R["CIRCLE-end"]) < 30, "THE CIRCLE OF FIFTHS: chapter 1 plays to its end and stops")
    check(cf(S["CIRCLE-opened"])["playing"] == 0 and rms(R["CIRCLE-opened"], 6000, 6900) < 30, f"THE CIRCLE OF FIFTHS: PLAY on the welcome screen only opens it, stopped (rms {rms(R['CIRCLE-opened'], 6000, 6900):.0f})")
    for k, r in R.items():
        keep(out, r, f"th-{k}")
    note("THEORY PLAYGROUND", R.values())

    # THE MAJOR/MINOR GAME: every level once; an answer to its celebration, then HOME
    go = P(T, "PLAY")
    jobs = {f"l{n + 1}": (lambda n: lambda: th(f"game-l{n + 1}", 7900, "GAME", go + ([f"7000:{K1}:{n}"] if n else [])))(n) for n in range(8)}
    jobs["welcome"] = lambda: th("game-welcome", 5800, "GAME", [])
    jobs["info"] = lambda: th("game-info", 8600, "GAME", go + P(7600, "GLO"))
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    check(all(clean(r) for r in R.values()), "the game: no halt")
    for n in range(8):
        g = gm(S[f"l{n + 1}"])
        check(g["level"] == n and rms(R[f"l{n + 1}"], 7100, 7600) > 60, f"game level {n + 1}: an example sounds ({g['notes']} notes, rms {rms(R[f'l{n + 1}'], 7100, 7600):.0f})")
    minor = gm(S["l1"])["minor"]
    good, bad = ("OCTUP", "OCTDN") if minor else ("OCTDN", "OCTUP")
    M = run_all({"right": lambda: th("game-right", 8600, "GAME", go + P(7200, good)),
                 "home": lambda: th("game-home", 9400, "GAME", go + P(7200, good) + P(8600, "HOME")),
                 "wrong": lambda: th("game-wrong", 7900, "GAME", go + P(7200, bad)),
                 "rec": lambda: th("game-rec", 7500, "GAME", go + P(7100, "REC")),
                 "knob": lambda: th("game-knob", 7500, "GAME", go + [f"7100:{K2}:1"]),
                 "master": lambda: th("game-chime", 12000, "GAME", go + P(7200, good))})
    r, h, w = M["right"]["stats"], M["home"]["stats"], M["wrong"]["stats"]
    check(all(clean(x) for x in M.values()) and r["pg_phase"] == PH_AHA and gm(r)["right"] == 1 and r["chimes"] > 0 and h["ui_view"] == V_TLIST and gm(w)["wrong"] == 1,
          f"the game: welcome -> PLAY -> an example -> the right answer: Good job! and the chime ({r['chimes']} notes) -> HOME ({h['ui_view']}); a wrong answer counted")
    for k, x in list(R.items()) + list(M.items()):
        keep(out, x, f"game-{k}")

    # THE CIRCLE OF FIFTHS: every chapter, with Part 1's checks (100 BPM: an eighth 300 ms)
    inside = P(5300, "PLAY")
    ch = {1: inside, 2: inside + [f"5600:{K1}:1"], 3: inside + [f"5600:{K1}:2"], 4: inside + [f"5600:{K1}:3"]}
    am = inside + [f"5500:{ALGO}:1"]
    go = P(8000, "PLAY")
    at = lambda eighth, off=120: 8000 + eighth * 300 + off        # noqa: E731
    jobs = {"opened": lambda: th("cf-opened", 7900, "CIRCLE", inside)}
    for i in range(8):
        jobs[f"c1-{i}"] = (lambda i: lambda: th(f"cf-c1-{i}", at(i * 4, 500), "CIRCLE", ch[1] + go))(i)
    jobs["c1-end"] = lambda: th("cf-c1-end", at(34), "CIRCLE", ch[1] + go)
    for i in range(4):
        jobs[f"c2am-{i}"] = (lambda i: lambda: th(f"cf-c2am-{i}", at(i * 4, 500), "CIRCLE", am + [f"5700:{K1}:1"] + go))(i)
    for name, land, turn in (("rel0", 1, -1), ("par0", 2, -1), ("rel1", 1, 0), ("par1", 2, 0), ("maj-2", 0, -2)):
        sc = ch[2] + ([f"5800:{K3}:{land}"] if land else []) + ([f"6000:{K2}:{turn}"] if turn else []) + go
        for j in range(4):
            jobs[f"{name}-{j}"] = (lambda name, j, sc: lambda: th(f"cf-{name}-{j}", at(16 * j + 2), "CIRCLE", sc))(name, j, sc)
    jobs["c2-stopped"] = lambda: th("cf-c2-stopped", 7900, "CIRCLE", ch[2])
    for i in range(16):
        e = i * 2 if i < 8 else 24 + (i - 8) * 2
        jobs[f"c3-{i}"] = (lambda i, e: lambda: th(f"cf-c3-{i}", at(e, 350), "CIRCLE", ch[3] + go))(i, e)
    jobs["c3-gap"] = lambda: th("cf-c3-gap", at(20), "CIRCLE", ch[3] + go)
    jobs["c3-end"] = lambda: th("cf-c3-end", at(44), "CIRCLE", ch[3] + go)
    jobs["c4"] = lambda: th("cf-c4", 9500, "CIRCLE", ch[4] + [f"5800:{K2}:1"] + go)
    for i in range(1, 5):
        jobs[f"c{i}-info"] = (lambda i: lambda: th(f"cf-c{i}-info", 7400, "CIRCLE", ch[i] + P(6600, "GLO")))(i)
    R = run_all(jobs)
    S = {k: v["stats"] for k, v in R.items()}
    C = {k: cf(v) for k, v in S.items()}
    L = {k: lit(v["lit_keys"]) for k, v in S.items()}
    check(all(clean(r) for r in R.values()), f"the circle: {len(R)} runs, no halt")
    check(not C["opened"]["playing"] and not L["opened"] and rms(R["opened"], 6500, 7900) < 30, "Part 1.1: opens stopped and silent, keys dark")
    pcs = lambda notes: sorted({n % 12 for n in notes})           # noqa: E731
    tri = lambda *ns: sorted(n % 12 for n in ns)                  # noqa: E731
    want1 = [tri(0, 4, 7), tri(2, 5, 9), tri(4, 7, 11), tri(5, 9, 0), tri(7, 11, 2), tri(9, 0, 4), tri(11, 2, 5), tri(0, 4, 7)]
    got1 = [pcs(L[f"c1-{i}"]) for i in range(8)]
    check(got1 == want1 and all(C[f"c1-{i}"]["playing"] for i in range(8)) and not C["c1-end"]["playing"] and not L["c1-end"],
          f"Part 1.2: chapter 1 plays 8 chords ending on I, then stops: {[L[f'c1-{i}'] for i in range(8)]}")
    got2 = [pcs(L[f"c2am-{i}"]) for i in range(4)]
    check(got2 == [tri(9, 0, 4), tri(2, 5, 9), tri(4, 7, 11), tri(9, 0, 4)], f"Part 1.3: A minor plays Am Dm Em Am (natural v): {[L[f'c2am-{i}'] for i in range(4)]}")
    for name, want in (("rel0", [0, 1, 0, 1]), ("par0", [0, 19, 0, 19]), ("rel1", [0, 3, 4, 7]), ("par1", [0, 21, 4, 1]), ("maj-2", [0, 20, 16, 12])):
        got = [C[f"{name}-{j}"]["k"] for j in range(4)]
        check(got == want, f"Part 1.3 jumps ({name}): keys {got}, wanted {want} (0 C, 1 Am, 3 Em, 4 G ...)")
    got3 = [pcs(L[f"c3-{i}"]) for i in range(16)]
    minor = [tri(9, 0, 4), tri(11, 2, 5), tri(0, 4, 7), tri(2, 5, 9), tri(4, 7, 11), tri(5, 9, 0), tri(7, 11, 2), tri(9, 0, 4)]
    check(got3 == want1 + minor and all(len(L[f"c3-{i}"]) == 3 for i in range(16)), f"Part 1.4: chapter 3 plays C's 8 chords then Am's 8, only the playing chord lit: {[L[f'c3-{i}'] for i in range(16)]}")
    check(not L["c3-gap"] and not L["c3-end"] and not C["c3-end"]["playing"] and rms(R["c3-gap"], R["c3-gap"]["ms"] - 100, R["c3-gap"]["ms"]) < rms(R["c3-4"], R["c3-4"]["ms"] - 100, R["c3-4"]["ms"]),
          "Part 1.4: dark in the silent bar and after the end, then stopped")
    check(C["c4"]["playing"] and L["c4"], "chapter 4: SHARPS & FLATS plays the scale")
    for k, r in R.items():
        keep(out, r, f"circle-{k}")
    note("THEORY PLAYGROUND", R.values())
    # the CPU: the labs at their busiest
    R = run_all({"bass-busy": lambda: th("cpu-bass", 16000, "BASS", [f"5700:{K2}:-1", f"5750:{K3}:1", "5800:e0:68"] + P(6000, "PLAY") + P(6400, "PLAY") + P(7000, "PLAY")),
                 "comp-busy": lambda: th("cpu-comp", 16000, "COMP", [f"5700:{K2}:5", f"5750:{K3}:1", "5800:e0:68"] + P(6200, "PLAY") + P(6800, "PLAY")),
                 "call-keys": lambda: th("cpu-call", 20000, "CALL", P(T, "PLAY") + ["12000:C4", "12000:E4", "12000:G4", "12000:C5", "14000:C4^", "14000:E4^", "14000:G4^", "14000:C5^"]),
                 "sad-busy": lambda: th("cpu-sad", 20000, "SAD", [f"5800:{K3}:2", f"5900:{SEL}:68"] + P(T, "PLAY") + ["9000:C4", "9000:E4", "9000:G4"])})
    check(all(clean(r) for r in R.values()), "the busiest nuggets: no halt")
    note("THEORY PLAYGROUND", R.values())
    for k, r in R.items():
        keep(out, r, f"cpu-{k}")


# --------------------------------------------------------------------------------------------- settings; factory reset
def test_settings(out, check):
    open_set = P(4200, "PLAY") + P(4800, "GLO") + P(5400, "GLO")        # SONG LEARN's list, GLO (help), GLO (settings)
    change = open_set + [f"6000:{SEL}:4", "6300:e1:1"] + P(6800, "GLO")  # ZOOM at start
    d = job("set-default", 6200, open_set, flash="empty", mode=None)()
    c = job("set-change", 8000, change, flash="empty", mode=None)()
    a = job("set-after", 6200, open_set + [f"6000:{SEL}:4"], flash=str(c["flash"]), mode=None)()
    z = lambda r: (r["stats"]["settings"] >> 16) & 15              # noqa: E731
    check(all(clean(r) for r in (d, c, a)) and z(c) != z(d) and z(a) == z(c) and a["stats"]["settings"] == c["stats"]["settings"],
          f"a setting changed (Zoom at start: {z(d)} -> {z(c)}), power-cycled: still there ({z(a)}); settings word {c['stats']['settings']:#x} = {a['stats']['settings']:#x}")
    keep(out, d, "settings-default")
    keep(out, a, "settings-after-power-cycle")
    # songs, a preset and a setting, then a factory reset
    send = job("set-send", 120000, [], flash=str(c["flash"]), host=f"{m5.SEND} send --emu-pipe {ROOT}/songs/saints {ROOT}/songs/camptown-races")()
    p = sy("set-preset", 7600, P(5000, "SAVE") + [f"5400:{K1}:2", f"5450:{K2}:1", "5500:e0:4"] + P(6000, "SAVE"), flash=str(send["flash"]))
    before = job("set-before", 5200, [], flash=str(p["flash"]))()
    rs = job("set-reset", 40000, [], flash=str(p["flash"]), host=f"{m5.SEND} factory-reset --emu-pipe --yes")()
    img = Path(rs["flash"]).read_bytes()
    boot = job("set-boot", 6200, open_set, flash=str(rs["flash"]), mode=None)()
    bsy = sy("set-boot-sy", 5600, [], flash=str(rs["flash"]))
    blank = all(x == 0xFF for x in img[STORE_LO:STORE_HI]) and all(x == 0xFF for x in img[PRE_LO:PRE_HI])
    check("factory reset done" in rs["out"] and rs["stats"]["ui_view"] == V_RESET and blank and boot["stats"]["settings"] == d["stats"]["settings"]
          and bsy["stats"]["preset_used"] == 0 and clean(boot) and clean(bsy),
          f"factory reset: the DONE screen ({rs['stats']['ui_view']}), the song store and presets blank ({blank}), after a power cycle the default settings "
          f"({boot['stats']['settings']:#x} = {d['stats']['settings']:#x}) and {bsy['stats']['preset_used']} presets (before: {before['stats']['list_n']} list entries)")
    keep(out, rs, "factory-reset-done")


# --------------------------------------------------------------------------------------------- songs over USB
def test_usb(out, check, lines):
    base_states = m17.states

    def states():
        s = base_states()
        sc, mode, *rest = s["circle"]
        s["circle"] = (sc + P(7000, "PLAY"), mode, *rest)             # (1.0.1: the welcome PLAY only opens it)
        return s
    m17.states = states
    m17.SHOTS = out / "shots/usb"
    m8.bt_flash()
    sub = []
    ok = m17.test_m17p1(sub)
    lines += sub
    check(ok, "M17's test: a song send and a delete from every mode, LIST, a failing delete (its checks above)")
    paths = [str(ROOT / l.strip()) for l in (ROOT / "songs/library.txt").read_text().splitlines() if l.strip() and not l.startswith("#")]
    r = job("usb-library", 600000, [], flash="empty", mode=None, host=f"{m5.SEND} send --emu-pipe {' '.join(paths)} && {m5.SEND} list --emu-pipe")()
    listed = re.findall(r"^\s+([\w-]+)\s+\d+ bytes.*\bok\b", r["out"], re.M)
    want = {read_compiled(compile_folder(Path(p))[0])["slug"] for p in paths}
    check(clean(r) and want <= set(listed), f"a whole-library send ({len(paths)} entries) then LIST: {len(want & set(listed))} listed 'ok', missing {sorted(want - set(listed))[:5]}")
    b = job("usb-library-boot", 6000, [], flash=str(r["flash"]))()
    check(clean(b) and b["stats"]["list_n"] == 15, f"... power-cycled: the list has {b['stats']['list_n']} songs")
    keep(out, r, "usb-library-sent")


# --------------------------------------------------------------------------------------------- the update from 0.18.0, and back
def blank_image(pkg, name):
    d = m5.OUT / "flash"
    d.mkdir(parents=True, exist_ok=True)
    f = d / f"{name}.bin"
    f.unlink(missing_ok=True)
    subprocess.run([str(m5.EMU), "--fwsc", str(pkg), "--flash", str(f), "--bench", "1500"], env={**__import__('os').environ, "FM1_BENCH_NOKEYS": "1"}, capture_output=True, check=True)
    return f


def swap_app(data, app, name):
    """what an update does to a flash: the app's area from `app` (a blank image of the new package), everything else as it was"""
    b = bytearray(Path(data).read_bytes())
    b[APP_LO:APP_HI] = Path(app).read_bytes()[APP_LO:APP_HI]
    f = m5.OUT / "flash" / f"{name}.bin"
    f.write_bytes(b)
    return f


def test_update(out, check):
    old0, new0 = blank_image(OLD, "blank-old"), blank_image(m5.PKG, "blank-new")
    a, b = old0.read_bytes(), new0.read_bytes()
    diff = [o for o in range(0, len(a), 4096) if a[o:o + 4096] != b[o:o + 4096]]
    outside = [hex(o) for o in diff if not APP_LO <= o < APP_HI]
    check(any(APP_LO <= o < APP_HI for o in diff) and all(o == "0xfc000" for o in outside),
          f"the two packages' blank images differ in the app area and the settings sector only (outside {APP_LO:#x}..{APP_HI:#x}: {outside})")
    # a unit on 0.18.0 with songs, a saved preset and a changed setting
    send = job("up-send", 150000, [], flash=str(old0), pkg=OLD, host=f"{m5.SEND} send --emu-pipe {ROOT}/songs/saints {ROOT}/songs/camptown-races {ROOT}/songs/backtracks/{m8.BTS[0].name}")()
    open_set = P(4200, "PLAY") + P(4800, "GLO") + P(5400, "GLO")
    se = job("up-setting", 8000, open_set + [f"6000:{SEL}:4", "6300:e1:1"] + P(6800, "GLO"), flash=str(send["flash"]), pkg=OLD, mode=None)()
    pr = m5.run("up-preset", 7600, SY + P(5000, "SAVE") + [f"5400:{K1}:2", f"5450:{K2}:1", "5500:e0:4"] + P(6000, "SAVE"), mode=None, flash=str(se["flash"]), pkg=OLD)

    def look(tag, flash, pkg):
        lst = job(f"up-{tag}-list", 6000, [], flash=str(flash), pkg=pkg)()
        st = job(f"up-{tag}-set", 6200, open_set, flash=str(flash), pkg=pkg, mode=None)()
        s = m5.run(f"up-{tag}-sy", 6600, SY + [f"4500:{PRE}:35", "5200:C4"], mode=None, flash=str(flash), pkg=pkg)
        ab = job(f"up-{tag}-about", 8000, open_set + [f"6000:{SEL}:20"] + P(6600, "PLAY"), flash=str(flash), pkg=pkg, mode=None)()
        pl = job(f"up-{tag}-play", 12000, m5.open_song(0) + P(m5.PLAY_MS, "PLAY"), flash=str(flash), pkg=pkg)()
        for r, k in ((lst, "list"), (st, "settings"), (s, "preset"), (ab, "about")):
            keep(out, r, f"update-{tag}-{k}")
        ok = all(clean(x) for x in (lst, st, s, ab, pl))
        v = (lst["stats"]["list_n"], (st["stats"]["settings"] >> 16) & 15, s["stats"]["preset_used"], s["stats"]["preset_name"], pl["stats"]["starts"])
        return ok, v, ab, st

    ok0, v0, ab0, _ = look("old", pr["flash"], OLD)
    check(ok0 and clean(pr) and v0[2] == 1, f"on 0.18.0: (list entries, Zoom, saved presets, preset 35, a song starts) = {v0}")
    updated = swap_app(pr["flash"], new0, "updated")
    ok1, v1, ab1, st1 = look("new", updated, m5.PKG)
    check(ok1 and v1 == v0, f"updated to the new package: songs, the preset and the setting survive: {v1}")
    check(ab1["lcd"].tobytes() != ab0["lcd"].tobytes(), "the About page differs: the new app is the one running (update-old-about.png, update-new-about.png)")
    after = st1["flash"]                  # (what 1.0.1 left in the flash)
    u = Path(after).read_bytes()
    check(u[STORE_LO:STORE_HI] == Path(pr["flash"]).read_bytes()[STORE_LO:STORE_HI] and u[PRE_LO:PRE_HI] == Path(pr["flash"]).read_bytes()[PRE_LO:PRE_HI],
          "after the new package ran: the song store and the preset object are byte for byte as 0.18.0 left them")
    back = swap_app(after, old0, "rolled-back")
    ok2, v2, ab2, _ = look("back", back, OLD)
    check(ok2 and v2 == v0 and ab2["lcd"].tobytes() == ab0["lcd"].tobytes(), f"rolled back to 0.18.0: it boots with the same data: {v2}")


# --------------------------------------------------------------------------------------------- the soak
def stacks(ramfile):
    """the deepest each stack has been (bytes), from the RAM left behind (the emulator's RAM starts at zero): user, interrupt"""
    ram = Path(ramfile).read_bytes()
    out = []
    for lo, hi in ((0x74100, 0x7A000), (0x7A100, 0x7C000)):
        i = next((k for k in range(lo, hi) if ram[k]), hi)
        out.append(hi - i)
    return tuple(out)


def pool_used(ramfile):
    nm = subprocess.run([str(ROOT / "third_party/jieli/toolchain/pi32v2/bin/nm"), str(ROOT / "firmware/app/build/fm1acc.elf")], capture_output=True, text=True).stdout
    m = re.search(r"^([0-9a-f]+) \w pool_used$", nm, re.M)
    return struct.unpack_from("<I", Path(ramfile).read_bytes(), int(m[1], 16) - 0x01C00000)[0] if m else -1


def soak_script(cycles, each):
    """from power-on: BACKTRACK playing, SIMPLE SYNTH with the arpeggiator and the drums, a nugget (BASS LAB), `cycles` times, `each` ms apiece"""
    sc, t = [], 4500
    leave = lambda t: [f"{t}:HOME", f"{t + 2400}:HOME^"]        # noqa: E731
    for _ in range(cycles):
        sc += [f"{t}:{SEL}:1"] + P(t + 200, "PLAY") + P(t + 900, "PLAY")                         # BACKTRACK
        sc += leave(t + each - 3000)
        t += each
        sc += [f"{t}:{SEL}:3"] + P(t + 200, "PLAY") + P(t + 900, "PLAY") + P(t + 1300, "ARP") + [f"{t + 1700}:C4", f"{t + 1700}:E4", f"{t + 1700}:G4"]
        sc += [f"{t + each - 4000}:C4^", f"{t + each - 4000}:E4^", f"{t + each - 4000}:G4^"] + leave(t + each - 3000)
        t += each
        sc += [f"{t}:{SEL}:2"] + P(t + 200, "PLAY") + P(t + 900, "PLAY") + P(t + 2100, "PLAY") + P(t + 2700, "PLAY") + P(t + 3300, "PLAY")   # BASS LAB, playing
        sc += leave(t + each - 3000)
        t += each
    return sc, t


def test_soak(out, check):
    each = 100000
    short_sc, short_t = soak_script(1, each)
    long_sc, long_t = soak_script(6, each)                          # 6 x 300 s = 30 minutes
    R = run_all({"short": lambda: m5.run("soak-short", short_t + 4000, short_sc, mode=None, flash=m8.bt_flash()),
                 "long": lambda: m5.run("soak-long", long_t + 4000, long_sc, mode=None, flash=m8.bt_flash())}, 2)
    d = m5.OUT / "runs"
    a, b = R["short"], R["long"]
    sa, sb = stacks(d / "soak-short.ram"), stacks(d / "soak-long.ram")
    pa, pb = pool_used(d / "soak-short.ram"), pool_used(d / "soak-long.ram")
    check(clean(a) and clean(b) and b["stats"]["ui_view"] == V_MODE, f"{(long_t + 4000) / 60000:.1f} emulated minutes cycling BACKTRACK, SIMPLE SYNTH (arp, drums) and BASS LAB 6 times: no halt, no watchdog reset, ends on the mode screen ({b['stats']['ui_view']})")
    seg = [round(rms(b, 4500 + k * each + 40000, 4500 + k * each + 60000)) for k in range(18)]
    check(all(v > 40 for v in seg), f"every segment sounds (rms in the middle of each of the 18): {seg}")
    end = rms(b, long_t + 1000, long_t + 4000)
    check(end < 30, f"silent on the mode screen at the end (rms {end:.0f}: no stuck note)")
    check(pa == pb and sb[0] <= sa[0] + 256 and sb[1] <= sa[1] + 256 and sb[0] < 0x7A000 - 0x74100 and sb[1] < 0x1F00,
          f"RAM: no growth. Stack high-water after 5 min / 30 min: main {sa[0]} / {sb[0]} B of {0x7A000 - 0x74100}, interrupt {sa[1]} / {sb[1]} B of {0x7C000 - 0x7A100}; pool used {pa} / {pb} B of 344064")
    note("soak (all three modes)", R.values())
    keep(out, b, "soak-end")


# --------------------------------------------------------------------------------------------- the CPU
def test_cpu(out, check):
    r = m5.run("cpu-mode", 9000, ["5000:C4", "5000:E4", "5000:G4", "5000:C5", "5000:F3", "5000:A3"], flash=m8.bt_flash(), mode=None)
    note("mode screen (PARKER on the keys)", [r])
    # the heaviest BACKTRACKs: every one at K3's top with keys held
    chord = ["6000:C4", "6000:E4", "6000:G4", "6000:C5"]
    jobs = {n: (lambda n: lambda: m5.run(f"cpu-bt-{n}", 16000, m8.BT + ([f"4700:{K1}:{n - 1}"] if n > 1 else []) + [f"5000:{K3}:9", f"5100:{SEL}:127"] + P(5400, "PLAY") + chord,
                                        mode=None, flash=None))(n) for n in range(1, 43)}
    songs, _ = library()
    for i in range(15):
        jobs[f"s{i}"] = (lambda i: lambda: m5.run(f"cpu-learn-{i}", 24000, m5.open_song(i) + [f"{m5.OPEN_MS + 800}:{K1}:9", f"{m5.OPEN_MS + 820}:{K2}:9", f"{m5.OPEN_MS + 840}:{K3}:9", f"{m5.OPEN_MS + 860}:{SEL}:127"]
                                                 + m5.press(m5.PLAY_MS, "PLAY") + [f"9000:C4", "9000:E4", "9000:G4"], flash=None))(i)
    R = run_all(jobs)
    check(all(clean(x) for x in R.values()) and clean(r), "the CPU runs: no halt")
    note("BACKTRACK", [R[n] for n in range(1, 43)])
    note("SONG LEARN", [R[f"s{i}"] for i in range(15)])
    top = sorted(((round(cpu(R[n]) * 100), n) for n in range(1, 43)), reverse=True)[:3]
    check(all(v <= 0.60 for v in CPU.values()), "CPU, the worst case seen in each mode (limit 60 %): " + ", ".join(f"{k} {v * 100:.0f} %" for k, v in sorted(CPU.items())) + f"; the busiest backtracks {top}")


PARTS = {"boot": test_boot, "modes": test_modes, "learn": test_learn, "backtrack": test_backtrack, "synth": test_synth, "theory": test_theory,
         "settings": test_settings, "usb": test_usb, "update": test_update, "soak": test_soak, "cpu": test_cpu}


def main():
    global OLD, JOBS
    ap = argparse.ArgumentParser()
    ap.add_argument("--only")
    ap.add_argument("--pkg", default=str(ROOT / "build/1.0.1/fm1acc-1.0.1.fwsc"))
    ap.add_argument("--old")
    ap.add_argument("--out")
    ap.add_argument("--jobs", type=int, default=4)
    a = ap.parse_args()
    out = Path(a.out).resolve() if a.out else ROOT / "build/emu/rc"
    m5.OUT = out
    m5.PKG = Path(a.pkg).resolve()
    if a.old:
        OLD = Path(a.old).resolve()
    JOBS = a.jobs
    out.mkdir(parents=True, exist_ok=True)
    only = a.only.split(",") if a.only else list(PARTS)
    m5.songs()
    m5.prepare_flash()                    # (flash images made by this package: M16's lesson)
    m11.blank_flash()
    m8.bt_flash()
    sha = subprocess.run(["sha256sum", str(m5.PKG)], capture_output=True, text=True).stdout.split()[0]
    text = [f"# 1.0.1 acceptance pass (tools/rc_test.py)\n\nPackage: {m5.PKG}, sha256 {sha}\n"]
    results = {}
    for k in only:
        lines, st, check = m5.checker(k)
        t = time.time()
        try:
            PARTS[k](out, check, lines) if k == "usb" else PARTS[k](out, check)
            results[k] = st["ok"]
        except (Exception, SystemExit):      # (a part that breaks is a failure in the report; the others still run)
            import traceback
            lines.append("- FAIL: the test itself broke:\n```\n" + traceback.format_exc()[-3000:] + "```")
            results[k] = False
        lines.append(f"  ({k}: {time.time() - t:.0f} s)")
        text += lines
        print("\n".join(lines), flush=True)
        (out / "report.md").write_text("\n".join(text))
    text.append("\nCPU worst per mode: " + ", ".join(f"{k} {v * 100:.0f} %" for k, v in sorted(CPU.items())))
    text.append(f"\n**{'ALL PASS' if all(results.values()) else 'FAILURES: ' + ', '.join(k for k, v in results.items() if not v)}**\n")
    (out / "report.md").write_text("\n".join(text))
    print(text[-1])
    sys.exit(0 if all(results.values()) else 1)


if __name__ == "__main__":
    main()
