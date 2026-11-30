# Milestone M13: instructions. COMPING LAB: a fourth item in THEORY PLAYGROUND

From the planning chat, 2026-11-30. Scope: vault Specs/COMPING LAB Spec, Decisions D079 (test only the new section) and D080
(trial builds may go down to 10 KB of free app space). A **try-it build**: not for the Hub or the website.

State at the start: 0.12.0-m12 (FM-1_84001200) is built (commit d6a9dec), with 16,476 B of app space free.

Version: **0.13.0** (`--release 0.13.0-m13`). Package `build/step-M13/fm1acc-0.13.0-m13.fwsc`; identity FM-1_84001300 if the
scheme holds.

## Read this first

- **MUST / MUST NOT** are hard rules. Everything else is the intended design. If something is impossible, or clearly
  worse in the code, choose the SMALLEST change that keeps the idea, then record it in **docs/decisions-M13.md** (new,
  numbered M13-01, ...).
- **MUST NOT** change:
  - the song store's flash code;
  - the USB song commands;
  - the update loader;
  - the rescue combos;
  - the factory reset;
  - the settings record;
  - the preset record and container;
  - the song format or any song or backtrack file;
  - `tools/band_styles.txt` and its generated tables;
  - the built-in pack;
  - firmware/vendor/;
  - SONG LEARN, BACKTRACK, SYNTH and THEORY PLAYGROUND's three nuggets (behaviour);
  - CLAUDE.md's hardware rules.
- **REC stays unused** (D021).
- **Budget (MUST, D080):** app space free **≥ 10,240 B**, RAM free ≥ 4 KB, CPU worst case ≤ 60 %.
  - Target: COMPING LAB ≤ 6 KB.
  - If over, drop in this order and record it: (1) the per-level "what changed" lines, (2) ALBERTI, (3) STRIDE.
    Never the grid, the settings line or the instruction bars.
- **Testing (D079): only the new section.**
  - Build after each part, with no new warnings.
  - comp_test (host).
  - m13_test (emulator) ONCE on the final package via the test-runner subagent.
  - **No regression suites:** the full suite runs before a publish.
  - A failed group: fix it and re-run that group only.
- **Restore point (Part 0):** commit the plan and HANDOFF note, tag d6a9dec `pre-m13`, and push if credentials allow
  (if not, record it).
- **Never run a device command.** End with docs/step-M13-install.md and STOP.

## PART 0 — Restore point, decisions file, baseline (app, RAM, CPU)

## PART 1 — The pattern table and its generator
- **New `tools/comp_patterns.txt`** (the draft is below, written by the planning chat; the user edits it by ear) and
  **`tools/comp_patterns.py`** (GPL SPDX). The script generates `firmware/app/comp_patterns.h` (and a Python module for
  the website later), like band_styles.py, so they cannot drift. It refuses wrong lengths and unknown letters.
- **Notation:** as `band_styles.txt`.
  - **Right hand:** `x` chord · `o` softer · `g` ghost · `-` held · `.` rest.
  - **Left hand:** `R` root · `T` 3rd · `F` 5th · `O` octave · `A` a semitone below the next chord's root, plus two
    new letters for this table only: **`S` the 6th** and **`7` the ♭7th** (of the chord's root; a minor chord's 3rd
    is its minor 3rd).
  - Lower case = softer.
  - **Drum rows:** K S R H Y (kick 36, snare 38, rim 37, closed hat 42, ride 51).
  - **steps 4** = 16 a 4/4 bar; **steps 3 swing** = 12 (triplet eighths, swung).
  - Two bars: "bar 1 | bar 2".
- **Host `tools/comp_test`:**
  - every string's length and letters;
  - the header equals the text file;
  - S and 7 give the right notes in all 12 keys for major, minor and dominant 7th chords.

Draft `tools/comp_patterns.txt`:
```
# COMPING LAB (M13): 10 comping patterns x 3 levels, and one drum groove each (the same at every level).
# PATTERN <NAME> steps <3|4> [swing] bpm <default>
# ABOUT <one line>
# LEVEL <1|2|3> RH <steps> LH <steps> WHAT <what changed, one line>
# DRUMS <row> <steps> ...      (none: no DRUMS line)

PATTERN BALLAD steps 4 bpm 72
ABOUT Held chords leave room for a singer.
LEVEL 1 RH x--------------- LH R--------------- WHAT One chord, held all bar.
LEVEL 2 RH x-------x------- LH R-------F------- WHAT Two chords a bar; the bass steps to the 5th.
LEVEL 3 RH x-------x------- LH R.F.O.F.R.F.O.F. WHAT The left hand rolls root, 5th, octave.
DRUMS K x.......x....... R ....o.......o... H o...o...o...o...

PATTERN POP EIGHTHS steps 4 bpm 104
ABOUT A chord on every pulse drives the song.
LEVEL 1 RH x...x...x...x... LH R--------------- WHAT A chord on every beat.
LEVEL 2 RH x.o.x.o.x.o.x.o. LH R-------R------- WHAT Eighths: the "and"s fill in, softer.
LEVEL 3 RH x.o.x.o.x.o.x.o. LH R.O.R.O.R.O.R.O. WHAT The left hand bounces octaves in eighths.
DRUMS K x.......x....... S ....x.......x... H x.x.x.x.x.x.x.x.

PATTERN TRESILLO steps 4 bpm 100
ABOUT 3 + 3 + 2: almost a triplet, still straight.
LEVEL 1 RH x-----x-----x--- LH R--------------- WHAT Three hits: 3 + 3 + 2 eighths.
LEVEL 2 RH x-----x-----x--- LH R-----R-----F--- WHAT The bass plays the tresillo too.
LEVEL 3 RH x--x--x--x--x-x- LH R-----R-----F--- WHAT Double tresillo: 3+3+3+3+2+2 sixteenths.
DRUMS K x.....x.....x... S ....x.......x... H x.x.x.x.x.x.x.x.

PATTERN CHARLESTON steps 3 swing bpm 132
ABOUT Long on 1, short on the "and" of 2.
LEVEL 1 RH x----x...... LH R.....F..... WHAT The Charleston over a two-feel bass.
LEVEL 2 RH x----x.....x LH R.....F..... WHAT A push on the "and" of 4, ahead of the bar.
LEVEL 3 RH x----x...... | ..x---x..... LH R..T..F..A.. WHAT Bar 2 flips it (reverse Charleston); the bass walks.
DRUMS Y x..x.xx..x.x H ...x.....x..

PATTERN STRIDE steps 4 bpm 112
ABOUT Oom-pah: bass on 1 and 3, chord on 2 and 4.
LEVEL 1 RH ....x.......x... LH R.......R....... WHAT The oom-pah, root on 1 and 3.
LEVEL 2 RH ....x.......x... LH R.......F....... WHAT The bass alternates root and 5th.
LEVEL 3 RH ....x.......x... LH R.......F.F..... WHAT Oom-oom-pah: an extra bass note.
DRUMS K x.......x....... S ....x.......x...

PATTERN BOSSA NOVA steps 4 bpm 128
ABOUT The chords land ahead of the beat.
LEVEL 1 RH x---x-----x----- LH R-------F------- WHAT Three hits: 1, 2 and the "and" of 3.
LEVEL 2 RH x-----x-----x--- | ....x-----x----- LH R-----F-F------- WHAT A two-bar pattern; a dotted bass.
LEVEL 3 RH x-----x-----x--- | ....x-----x---x- LH R-----F-F------- WHAT A push on the "and" of 4 leads home.
DRUMS K x..xx..xx..xx..x R x..x..x...x..x.. H o.o.o.o.o.o.o.o.

PATTERN REGGAE SKANK steps 4 bpm 76
ABOUT Short chords off the beat; the beat is the bass's.
LEVEL 1 RH ....x.......x... LH R-------F------- WHAT Short chops on 2 and 4.
LEVEL 2 RH ..x...x...x...x. LH R--.....F--..... WHAT Every "and": the skank.
LEVEL 3 RH ..xo..xo..xo..xo LH R--.....F--..... WHAT Double skank: a soft 16th after each.
DRUMS K ........x....... R ........x....... H x.x.x.x.x.x.x.x.

PATTERN FUNK STABS steps 4 bpm 100
ABOUT Short stabs on the sixteenths, lots of space.
LEVEL 1 RH x.x..x.......... LH R............... WHAT Two eighths and a stab on the "e" of 2.
LEVEL 2 RH x.x..x..x.x..x.. LH R.....R...O..... WHAT The figure answers itself.
LEVEL 3 RH x.xg.xg.x.xg.xgg LH R..O..R.R..O.r.. WHAT Ghost notes fill the gaps; the bass syncopates.
DRUMS K x.....x...x..... S ....x.......x... H x.x.x.x.x.x.x.x.

PATTERN BOOGIE-WOOGIE steps 3 swing bpm 120
ABOUT The left hand walks up the chord and back.
LEVEL 1 RH x----------- LH R..T..F..S.. WHAT The walk in quarters: 1, 3, 5, 6.
LEVEL 2 RH ...x.....x.. LH R.TF.S7.SF.T WHAT Eight to the bar: 1 3 5 6 b7 6 5 3.
LEVEL 3 RH x.ox.ox.ox.o LH R.TF.S7.SF.T WHAT The right hand shuffles too.
DRUMS K x.....x..... S ...x.....x.. H x.ox.ox.ox.o

PATTERN ALBERTI steps 4 bpm 96
ABOUT Low, high, middle, high: Mozart's broken chord.
LEVEL 1 RH o-------o------- LH R...F...T...F... WHAT The pattern in quarters.
LEVEL 2 RH o-------o------- LH R.F.T.F.R.F.T.F. WHAT In eighths.
LEVEL 3 RH o-------o------- LH RFTFRFTFRFTFRFTF WHAT In sixteenths, as in Mozart's K. 545.
```
The ABOUT and WHAT lines are the meaning to keep; shorten them if they don't fit, and record it. In ALBERTI the left
hand's T sits between R and F (low C, high G, middle E).

## PART 2 — COMPING LAB
- **Files:** new firmware/app/comping.c (GPL SPDX). THEORY PLAYGROUND's list gets a fourth item, **COMPING LAB**,
  after the three nuggets (the nuggets keep their behaviour). It has no goal and no celebration, but it uses the
  playground's fixed **DO THIS bar** and **controls bar** (the M12 MUST: clear instructions).
- **Music:**
  - The progression's backtrack verse loop: K1 = **POP** (backtrack 1), **MINOR** (15), **JAZZ** (24 TURNAROUND),
    **BLUES** (20 12-BAR BLUES).
  - The existing arranger renders the **right hand as the harmony layer** (CLOSE voicing with the usual voice
    leading, middle register) and the **left hand as the bass layer** (bass register), from the chord chart, with the
    level's strings.
  - Melody silent. Both hands on GM Acoustic Grand (program 1).
  - **Drums:** off by default. **SEQ** toggles them, using the pattern's DRUMS line on the GM kit (STUDIO), quieter than
    the piano, the same at every level. ALBERTI has none: SEQ shows the pop-up "No drums for classical".
  - The pattern's feel rules: swung patterns swing over any progression.
  - Every change takes effect **at the next bar**. If BACKTRACK's swap can only switch at a phrase, use it, show
    "NEXT: …" and record it.
  - **Musical guard:** BOOGIE-WOOGIE's `T` over a minor chord is that chord's minor 3rd (the S and 7 rule above).
    Listen to it over MINOR and JAZZ in the emulator's audio. If it sounds wrong, limit BOOGIE-WOOGIE to POP and BLUES
    (K1 skips the others while it's chosen) and record what you heard.
- **Controls:**
  - **K1:** progression.
  - **K2:** pattern (its default tempo is applied on change unless SELECT has been turned).
  - **K3 LEVEL:** SIMPLE / MEDIUM / BUSY.
  - **K4 HANDS:** BOTH / RIGHT ONLY / LEFT ONLY. The silent hand's notes are not sent, and its squares go dim.
  - **PRESETS:** key (12, as BACKTRACK). **SELECT:** tempo (60–160).
  - **SEQ:** drums. **PLAY:** start / stop. **GLO:** help.
  - **HOME:** back to the list (held 2 s: the mode screen).
  - Value pop-ups as BACKTRACK (e.g. "Style: CHARLESTON", "Level: MEDIUM", "Hands: LEFT ONLY", "Drums: ON").
- **Main screen** (240 × 240), top to bottom. MUST show the settings and the rhythm squares:
  1. **DO THIS bar:** "Turn K2 for a new style · K3 for more notes". After a few turns: "Try K4: one hand at a
     time". After a K4 turn: "SEQ adds drums".
  2. **Settings line:** progression · key · tempo · DRUMS ON/OFF on the left, then pattern · level · hands. All
     always visible.
  3. **Chord strip:** 4 boxes (chord name, Roman numeral below), the bar playing highlighted. BLUES shows the current
     4-bar line of the 12 with "1/3", "2/3", "3/3". A two-bar pattern shows "BAR 1/2" / "BAR 2/2".
  4. **Rhythm grid** (the centre, as big as fits): two labelled rows, **RH** and **LH**.
     - **Squares:** 16 for steps 4, 12 for steps 3.
     - **Fill:** bright where a note starts, lighter where held, empty for rest. A ghost is a small dot. LH squares
       show the note's degree (R 3 5 6 ♭7 8).
     - **Playhead:** the column playing is outlined, and its filled squares flash.
     - **Beat labels:** "1 e & a" (16) or "1 · a" (12).
     - **For a two-bar pattern:** the bar playing.
  5. **About line:** the pattern's ABOUT line; for 4 s after a K3 turn, the level's WHAT line.
  6. **Controls bar:** "K1 prog · K2 style · K3 level · K4 hands · SEL tempo · PRESETS key · SEQ drums · PLAY ·
     HOME". Two lines are allowed, never below the help text's size.
- **Key lights:** the notes sounding now, right hand bright and left hand middle.

## PART 3 — Docs and build
- docs/controls.md and docs/reference.md: a COMPING LAB section, version line "for firmware 0.13.0".
- Release build twice, with the same sha. Record:
  - app free (MUST ≥ 10,240 B) and RAM;
  - CPU: worst of FUNK STABS BUSY with drums, BOOGIE-WOOGIE BUSY with drums, BOSSA NOVA BUSY with drums (MUST ≤ 60 %).

## PART 4 — Tests, new section only (D079), via the test-runner subagent, once
- comp_test (host).
- **`tools/m13_test.py` (emulator):**
  - COMPING LAB opens from the list; HOME returns; the three nuggets still open (one smoke check each, no more);
  - every pattern × level plays 4 s over each progression with no halt (ALBERTI with SEQ shows the pop-up);
  - the RH / LH squares lit match the logged note-ons for one bar of 4 patterns (straight, swung, two-bar, ghosts);
  - K4 RIGHT ONLY sends no bass-layer notes, LEFT ONLY no harmony notes;
  - SEQ toggles drums;
  - PRESETS and SELECT change the key and tempo;
  - a change lands at the next bar (or phrase, as recorded).
- **Screenshots** (ppm2png) to docs/step-M13/: POP EIGHTHS MEDIUM, CHARLESTON BUSY (swung, two-bar), FUNK STABS BUSY
  (ghosts), BOOGIE-WOOGIE MEDIUM (LH degrees), the BLUES chord strip, the help. Read them, make sure every bar is
  legible, and fix overlaps.
- **Not run, and why (LOG):** regression suites (D079: the full suite before a publish).

## PART 5 — Install note, then STOP
- docs/step-M13-install.md: install over 0.12.0. Nothing to send. Rollback: the 0.12.0 package and tag `pre-m13`.
- **By-hand checklist:**
  - does each pattern sound like its style at each level;
  - does each level add one clear thing you can hear and see;
  - are the squares easy to follow;
  - do the drums fit;
  - which patterns or levels to re-write by ear (the user edits `tools/comp_patterns.txt`).
- LOG, commit after each part, push if credentials allow. STOP.
