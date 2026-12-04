# HANDOFF

Written by the planning chat and the user. Claude Code reads this at the start
of every session and before every step, and never edits it except to tick a
checkbox the note asks it to tick.

---

*(Notes before Milestone M5: docs/archive/HANDOFF-before-M5.md.)*

---

## 2026-11-06 14:15 — from the planning chat — Milestone M5 planned: docs/plan-M5.md

The user tested M4 (notes in the vault). M5, in PRIORITY order with two early install points:
Part 1 fixes (level loudness, Let It Be L3, arpeggio key colours, bass tab labels + fingering,
layout overlap, track box spacing, fresh start per song, longer splash + start-up melody,
controls hint pop-up); Part 2 storage (D029: generate levels on the FM-1, play only the chosen
level, compact format 2.0, all songs back, private songs whole); Part 3 mode select + SYNTH
mode (D030, Felucca-Engines MIT only); Part 4 views (ukulele option, melody guitar/ukulele tab,
harmony bar view, zoom, rhythm icon on chord boxes); Part 5 tests + checklist. The user's
weekly usage is limited: respect "finish the current part, then stop".

---

## 2026-11-06 14:30 — from the planning chat — added to M5 Part 1: bass register

The generated bass is an octave too high (E2..D#3 roots); write it in the real octave, with a
setting "Bass sound: REAL / +1 OCTAVE (speaker)" (default +1 OCTAVE), tab = real notes,
bass-clef notation written an octave up (bass guitar convention). Details in docs/plan-M5.md.

---

## 2026-11-06 17:15 — from the planning chat — usage is nearly spent: trim Part 3, stop after it

The user is at ~90 % of their weekly usage and wants synth mode in. So:
1. Finish Part 2 and write docs/step-M5-early-install-1.md as planned.
2. Part 3, TRIMMED to a simple test: the mode screen (LEARN / SYNTH, mascot) and SYNTH mode
   with the ANALOG engine only (PHASE later), 8 voices, our own chorus + delay (reverb later),
   a simple arpeggiator (up / down / up-down, tempo rate), OCT, knobs (cutoff, resonance,
   attack, release, chorus, delay), SELECT for presets, **20 of our own synthwave presets**.
3. Write docs/step-M5-early-install-2.md (full suite on that build) and **STOP**. Do NOT start
   Part 4 (views) or Part 5; they move to the next milestone.
Keep LOG entries short to save usage.

---

## 2026-11-06 21:45 — from the planning chat — docs/step-M5-early-install-2.md APPROVED

Approved as written (supersedes -1). Superb result: 9 songs 168 KB -> 11 KB, all 14 fit,
private songs whole, golden tests identical. Parts 4-5 go to the next milestone.

---

## 2026-11-06 21:50 — from the planning chat — INCIDENT: M5 build crashed during song sends -> SAFE MODE

The user installed 0.5.3-m5p3 (FM-1_46000503). Sending songs failed ("the FM-1 was
disconnected" twice, then "stopped answering"); the unit then failed to start and is in
fm1-base's SAFE MODE. Likely: receive-to-flash / compaction in the new 512-byte block store,
then a crash at start-up on the half-written store. The emulator suite did not catch it.
1. READ-ONLY now: --info, kernel log, the crash record (plat_last_crash) if readable in
   safe mode. No install, send or delete. Record everything in LOG (time, outputs).
2. Give the user the exact M4 reinstall command (P7 fallback) from safe mode; record its result.
3. NEXT milestone (not now): find and fix the root cause; add a hardware-like test (the real
   USB timing / flash erase timing differ from the emulator); make start-up never depend on the
   store's state (scan lazily, and recover from any store content); consider a "store wipe"
   recovery action. Don't reinstall M5 until then.

---

## 2026-11-09 — from the planning chat — M5.1: fix the song-send crash (docs/plan-M5.1.md)

The user will start M5.1 with a short prompt. New: a Sonnet test-runner subagent at
.claude/agents/test-runner.md (written by the planning chat; commit it). Use it for full-suite
runs and long test output; keep design/debugging in the main session. Token saving: at the start
of each milestone the user may /clear; everything you need is in CLAUDE.md, this file, the plan
and LOG. Please also move HANDOFF notes and LOG entries older than M5 into docs/archive/ (keep
the live files short), as part of M5.1.

---

## 2026-11-13 — from the planning chat — Milestone M9 planned: docs/plan-M9.md

The user installed M8 (0.8.0-m8): all fine; the M8 notes are in the vault. M9, in priority order: count-in bugs
(test first), small fixes (the "All songs" count, mode screen text, LFO light, importer time/key signature), band
complexity tiers for backtracks (a table file, C = Python by generation), one knob map for BACKTRACK SETUP and PLAY
with changes on the phrase, 3 renamed + 6 new minor progressions. Saving presets and sound kits are M9.1 (not now).
**The coder for M9 is Sonnet:** the plan is prescriptive; every judgment call it does not spell out goes into
docs/decisions-M9.md (format in the plan) for the planning chat's review.


---

## 2026-11-13 — from the planning chat — Milestone M10 planned: docs/plan-M10.md

The user installed M9 (0.9.0-m9) and ran docs/step-M9-install.md steps 1-5: all fine (3 renamed backtracks deleted,
36 sent). M10, in priority order: M9-review fixes (M9-07 reversed: crash only; M9-17 changed: a change while paused
keeps the pause), BACKTRACK screens (value pop-up with titles, SIMPLE/MEDIUM/BUSY everywhere, NEXT spelled out,
"MELODY SOUND", the section indicator that blinks in the bar before a change), the mode screen title "Notami - Song
Sidekick", 6 progressions (42), a song info line on the Settings screen (INFO chunk), BACKTRACK band kits (SEQ on
SETUP), then saving user presets (D040, own store object at 0xDE000), docs + NOTICE, the full suite once.
**The 12 new songs were written by the planning chat** (songs/m10_songs.py + the 12 folders, uncommitted in the
working tree): commit them as they are; never change their notes. songs/hallelujah/ moves to songs/private/.
The coder is Sonnet again: every judgment call goes into docs/decisions-M10.md. One early install point after Part 6
(do not stop there). The full suite runs once on the final package (a beta candidate; M9-21 is suspended for M10 unless the user says otherwise in the prompt).

## 2026-11-13 (later) — from the planning chat — M10 amended before the run

The product name is now **Tuneka** (it replaces Notami; plan-M10.md Part 3). The user dropped 6 of the planning chat's
12 songs after listening: M10 has **6 new songs** (camptown-races, clementine, auld-lang-syne, drunken-sailor,
blow-the-man-down, michael-row); the other 6 stay in songs/m10_songs.py's DROPPED_SONGS, never generated or sent.
The full suite in Part 9 is trimmed and runs in three lanes (plan-M10.md Part 9).

Correction (the user, later): "Tuneka - Song Sidekick" (two words, Song and Sidekick) on every screen, as plan-M10.md says.

---

## 2026-11-14 — from the planning chat — M10 review: the song files re-sent (M10-01), camptown-races fixed (M10-03)

- **M10-01:** the planning chat's original songs/m10_songs.py is back (with DROPPED_SONGS), songs/make_songs.py's hook
  imports NEW_STYLE_OF from it, and the six song.yaml files were regenerated with make_songs.py: only their texts changed
  (credits, rights, info, chart layout), plus camptown-races below. Not committed. Delete tools/recover_m10_songs.py.
- **M10-03, camptown-races (the song changed, not a check):** (1) the 4-note attacks were its last bar: two chords
  (A7, D), and the held first chord of the final bar is counted by m4p4 / m5p1 (only the last chord is left out). Its
  ending is now "| D |". (2) The harmony loudness 1.64: the banjo (GM 106) decays fast, so the held L1 was too quiet; the
  harmony is now accordion (GM 22), as Clementine and Drunken Sailor (both pass). song.mid unchanged.
- To do: commit; HELD_BACK = {}; on the final package (no firmware change) run m5 --only m4p4,m5p1,part5 (part5's count
  becomes 15) and camptown-races' own playback group; if they pass, put camptown-races back in docs/step-M10-install.md's
  send list (six new songs) and in docs/step-M10-early-install.md; record in LOG. If a check still fails: record, keep it
  held back, do not relax.
- Reviewed and accepted: M10-02, M10-04 .. M10-14. M10-14's list-index shift in BACKTRACK K4 after a new save goes to the
  backlog. M10-15: m5p1's hint count (9 of 10) also fails on M9: not an M10 regression; it stays open for a later milestone.

---

## 2026-11-14 (evening) — from the planning chat — Milestone M10.1 planned: docs/plan-M10.1.md

The user installed 0.10.0-m10 and used it (saved a preset ZUNJET in SYNTH). M10.1 = their M10 notes, in parts:
screens and text (name "KickSide - Your Song SideKick", BACKTRACK first on the mode screen, 6 s hint pages, LOOP in
BACKTRACK's loop structure, the value pop-up in SONG LEARN and SYNTH); buttons (layer button: first press = your
part, next presses = volume, no hold; HOME single presses climb to the mode screen; SONG LEARN K4 = melody sound);
a READ-ONLY preset read-out over USB plus a factory reset; preset order, E-GUITAR, a new EDS (fuzz bass); five
public song fixes plus Creep (exact notes in the plan, type them literally); a clean-install script and
songs/library.txt. HAZE PAD -> ZUNJET waits for M10.2 (from the read-out). The coder is Sonnet: judgment calls go
into docs/decisions-M10.1.md. Light testing by the user's choice: per-part checks and one fast lane (Part 8), no
full suite. `fm1song.sh presets` (and `--save`) are approved as read-only from Part 3 on; factory-reset and
tools/fresh_install.sh write and are run by the user only.

Correction (the user, 2026-11-14 16:56; docs/plan-M10.1.md is updated): the mode screen order stays as it is (SONG
LEARN first); the tagline is "KickSide - Your Musical SideKick"; new: SYNTH's edit page titles name the preset
("FX 2 - POTATO"); Creep: only bars 8, 16, 40 change, bars 24 and 48 stay "Csus4 Cm7".

Correction 2 (the user, 2026-11-14 17:04; docs/plan-M10.1.md is updated): NO preset read-out in M10.1. ZUNJET replaces
HAZE PAD in this build, from the values the user read off the unit (the exact table row is in the plan, Part 4).
Part 3 is now the factory reset only; the clean-install script warns before erasing presets instead of saving them.

---

## 2026-11-14 (late) — from the planning chat — Milestone M10.2 planned: docs/plan-M10.2.md

The user installed 0.10.2-m10.1 and used it; their notes are in the vault. M10.2, mostly text and controls:
"Complexity" in SONG LEARN's level pop-ups; "Track Selected" + "(press again to control volume level)"; the stopped
play screen without the song title, a more readable start line; the "THE LAYER BUTTONS" screen removed; ALGO alone
sets the start (the pop-up names the section), PRESETS = the key (the SAVE/SELECT key mode goes); a paused start
change resumes from the new start; help screen and legends; a Pop-ups ON/OFF setting in the old "Controls hint"
slot, set ON again after every firmware update (the user's wish); the mode screen drains the knobs (K3 changed SYNTH's reverb); PLAY lit on BACKTRACK's SETUP; EDS and NIGHT
DRIVE swap their sounds; Oh! Susanna's chorus bars 2 and 6 become "D A7". Optional Part 6 (**): the count-in shows
the beat in the bar instead of the beats left. **No test cycle (the user's choice):** build, pytest and the
make_songs diff only; update stale test strings without running the tests. Coder Sonnet; judgment calls in
docs/decisions-M10.2.md. Never run a device command.

---

## 2026-11-15 — from the planning chat — Milestone M10.3 planned: docs/plan-M10.3.md (revised the same day)

The user installed 0.10.3-m10.2 and used it; their notes are in the vault. M10.3: BACKTRACK's indicator leaves LOOP
as soon as ALGO picks another structure; HOME from playing or paused goes straight to SETUP; SEQ steps the band kit
while playing (bass and harmony programs re-sent by the player); the kit pop-up keeps "Band Kit". SONG LEARN: a footer
at the end of the song list; the empty song / backtrack screens point to the website; the keys play the melody's
sound; the Start pop-up's section name bigger. POTATO's CRUSH 127. The new splash logo (no name line, the version
lower right) and mode-screen mascot; "Kick" bold in the mode screen's title. Open source (vault D071): LICENSE,
LICENSES/, SPDX lines, REUSE.toml, NOTICE, one contact comment (no joke comment). **The built-in starter library**
(songs/library.txt inside the firmware, compressed, the store wins on the same slug; USB commands and store code
unchanged). Docs: docs/reference.md (current controls, from the code) and a staleness check. **Testing: one trimmed
run at the end** (Part 9: pytest, host tools, a new builtin_test and m103_test, trimmed m5/m10/m101; no m51, no
every-song play-through). Coder Sonnet; judgment calls in docs/decisions-M10.3.md. Never run a device command.

---

## 2026-11-15 (later) — from the planning chat — Milestone M10.4 planned: docs/plan-M10.4.md

Answers M10.3-01. The revised plan-M10.3.md never reached this disk (a copy problem on the planning chat's side), so
M10.3 was correctly built from the first version. The note above describes the revised M10.3, and that work now
lives in M10.4: the built-in starter library, the trimmed test run (covering M10.3 too: it was never run in the
emulator), the knock-knock comment removed, and the kit pop-up back to "Band Kit". M10.3's package is never
installed; M10.4 installs over M10.2. Coder Sonnet; judgment calls in docs/decisions-M10.4.md.

---

## 2026-11-30 — from the planning chat — Milestone M11 planned: docs/plan-M11.md (a try-it build)

The user wants a restore point first, then the SYNTH changes from the vault's 2026-11-25 brainstorm and a sample
THEORY mode with three lessons, to install and try. Part 0: discard the three re-rendered docs/step-M10.4 PNGs,
confirm main = origin/main = v0.10.7, push the tag `pre-m11`; a read-only report of the flash timeouts (no flash
change). Part 1, SYNTH: the chorus fix at DEPTH >= 90; LFO + GLIDE (a page on the LFO button; four new preset values
in the record's pad bytes, 0 = off, record version stays 1 so 0.10.7 can still read saved presets); MORPH + VARY (the
last page); SCALE lock on SCL; HOLD as a session setting; measure the voice-steal click and fix only if needed. REC
stays unused (D021). Part 2, THEORY: a fourth mode on the BACKTRACK engine (BACKTRACK's behaviour unchanged), three
lessons in a const table (HOME AND AWAY, SAME CHORDS NEW HOME, THE 12-BAR BLUES) with one new interaction (WAIT: the
band stops and waits for you to play the home note). Budget: >= 16 KB app space and >= 4 KB RAM left (30.7 KB free
now), CPU <= 60 %; a drop order if over. One trimmed test run incl. a rollback check (0.10.7 boots on 0.11.0's
flash). Version 0.11.0-m11; not for the Hub or website. Judgment calls in docs/decisions-M11.md. Never run a device
command.

---

## 2026-11-30 (later) — from the planning chat — Milestone M12 planned: docs/plan-M12.md (a try-it build)

The user installed M11 and found THEORY's design and lessons dull. In a Q&A they chose a new set: THEORY PLAYGROUND,
three playful, interactive "nuggets" (60-90 s each, no scores, one big visual each, mascot + randomized fireworks +
key-light sweep when you succeed): BE THE BASS PLAYER (you play the lit root on beat 1; the band builds up from drums
to the full band), MAKE IT SAD (K1 song, K2 mood in four notches lowering the 3rd, 6th, 7th; a face that frowns),
FILL THE GAP (12-bar blues with stop-time gaps on beats 3-4 of even bars; you fill 4 gaps with lit blues keys).
M11's THEORY lessons are removed and the new mode is built in the space they free (16,812 B free now; MUST >= 16,384).
M11's SYNTH work stays. Part 0 tags pre-m12. Version 0.12.0-m12; not for the Hub or website. Judgment calls in
docs/decisions-M12.md. Never run a device command.

---

## 2026-11-30 (evening) — from the planning chat — Milestone M13 planned: docs/plan-M13.md (a try-it build)

COMPING LAB: a fourth item in THEORY PLAYGROUND. K1 one of 4 progressions (POP, MINOR, JAZZ, BLUES backtrack loops),
K2 one of 10 comping patterns, K3 SIMPLE / MEDIUM / BUSY, K4 hands (both / right / left), PRESETS key, SELECT tempo,
SEQ optional drums (one simple groove per pattern, the same at every level). The main screen shows every setting and
the RH / LH rhythm squares with the playhead. Patterns in a new tools/comp_patterns.txt (draft in the plan) with a
generator; two new LH letters (S 6th, 7 flat 7th) for that table only; band_styles.txt untouched. New user decisions:
D079, test only the new section (no regression suites; the full suite before a publish); D080, trial builds may go
down to 10 KB of free app space (16 KB again before a publish). Version 0.13.0-m13. Judgment calls in
docs/decisions-M13.md. Never run a device command.

---

## 2026-12-01 — from the planning chat — Milestone M14 planned: docs/plan-M14.md (a try-it build)

The user's M13 notes, one build. **Part 1 makes room first** (-Os for every non-audio unit, gc-sections, duplicates,
long texts compressed with the built-in pack's decoder from a new tools/texts.txt), then in priority order: fixes in every
mode (SIMPLE SYNTH name, About page, PARKER on the mode screen, PRESETS/K4 swap in SONG LEARN and BACKTRACK, names-only
progression list, "will start at the next phrase / bar", modal labels and scales, one control map and pop-up for THEORY,
a calmer celebration); SIMPLE SYNTH (the LFO-to-filter fix, a waveform view on SCL replacing scale lock, 5 new presets);
THEORY's list with groups and "What are theory nuggets?", info windows and welcome screens; BASS LAB (replaces BE THE BASS
PLAYER: hear it, then your turn); CALL & RESPONSE (replaces FILL THE GAP: a harmonica call for 2 bars, your answer for 2,
36 bars then an ending); MAKE IT SAD and COMPING LAB updates; then M13's drops if room is left. Every drop goes in the
install note's "Dropped" list. Testing: new or changed screens only (D079). Version 0.14.0-m14. Judgment calls in
docs/decisions-M14.md. Never run a device command.

---

## 2026-12-01 (night) — from the planning chat — Milestone M15 planned: docs/plan-M15.md (a try-it build)

The user's M14 notes. THEORY key lights show only the exact keys of the notes sounding, in rhythm (the pages used
pitch-class masks; SONG LEARN already does it right and BACKTRACK's scale guide is meant to show every octave: both stay).
A random splash light show (5 sequences); "synth & drums"; bigger welcome fonts and "Press PLAY to continue"; one ending
("Great job!" + fireworks, no mascot); no silent controls on THEORY pages. SIMPLE SYNTH: ARP OFF / SYNC / FREE, LFO SYNC
divisions past 127, no preset pop-up on the main screen, a taller box on by default with 7 views on SCL, drum fills and an
ending on the drum page (FX / SCL / ENV, per style family). BASS LAB: PASSING NOTES and SMOOTH LINE back, a boogie fix
(diatonic 6th/7th except on BLUES), 50S added (also COMPING LAB). COMPING LAB: EDIT = PARTS (BOTH / HARMONY / BASS),
instant. CALL & RESPONSE: the chord name by CHORUS n/3, key names only. MAKE IT SAD: K2 toggles every click, 8 chosen
songs; Oh! Susanna to 110 BPM (the only song change). New RAM <= 1,200 B. Short smoke test (D079 amended). Version
0.15.0-m15. Judgment calls in docs/decisions-M15.md. Never run a device command.

---

## 2026-12-02 — from the planning chat — Milestone M16 (v0.16.0) planned: docs/plan-M16.md (a try-it build)

The user's M15 notes plus two new nuggets. **Part 1 makes room again** (function-level -Os in the audio files, more texts
compressed, tables, dead code). Then: a real random source (.noinit RAM + ADC noise) for 9 splash light shows, the riffs,
the game and fireworks; "Press PLAY to continue" / "PLAY resume" everywhere; banners 3 px shorter; BASS LAB picks the octave
so the loop fits the keys (no double flashes); the fuzz's pop and tone. MAKE IT SAD switches at once with no pop-up;
CALL & RESPONSE 12 random riffs, E-SITAR, bigger font; COMPING LAB BOTH = a split keyboard; BASS LAB's welcome and the stray
"R". SIMPLE SYNTH: RIPPLES gone, VOICES 6 left to right, SYNTHWAVE extras and Easter eggs, a split box with a drum strip
when the drums play. New: THE CIRCLE OF FIFTHS (4 moves) and THE MAJOR/MINOR GAME (left keys MAJOR, right keys MINOR;
right = fireworks + "Good job!", wrong = "Incorrect, please try again"). Version 0.16.0 with no -m suffix. Short smoke test.
Judgment calls in docs/decisions-M16.md. Never run a device command.

---

## 2026-12-02 (later) — from the planning chat — Milestone M17 (v0.17.0) planned: docs/plan-M17.md (a try-it build)

The user's M16 notes. Songs install from any mode (stop the music and vsynth, "Receiving songs...", the command as
today, then the mode screen; store code untouched; a send and delete tested from every mode). COMPING LAB lights: BOTH
full bright, struck = full at the attack then half, held = full; a visible re-press gap (~80 ms dark) on THEORY pages
and SONG LEARN if needed. SIMPLE SYNTH: drums don't touch SYNTHWAVE; a DRUM STRIP ON/OFF setting. THE MAJOR/MINOR GAME:
its own Incorrect screen, no repeats, a 5-in-a-row nudge, six levels (CHORDS, BROKEN CHORDS, SEVENTHS, COLOUR CHORDS,
SCALES, MIX). THE CIRCLE OF FIFTHS reworked: K1 chapters (CHORDS OF THE KEY, KEY CHANGES with K2 jump -6..+6 and K3
major/relative/parallel, RELATIVE MINOR, SHARPS & FLATS), ALGO through 24 keys, an outline circle; RIDE IT HOME removed.
Trial floor 8 KB (D080 amended). Version 0.17.0. Judgment calls in docs/decisions-M17.md. Never run a device command.

---

## 2026-12-02 16:30 — from the planning chat — M17 addition: PART 4b (splash light shows)

The user wants only five splash sequences (up-down, down-up, a new SPARKLE, middle-out-and-back, ends-in-and-out) and a
new sparkle that fades keys in and out at random, ramps up to about half the keys lit, then fades all out. Details in
docs/plan-M17.md, PART 4b (appended). Do it before Part 5's build; if Part 5 is done, add it in a small commit and
rebuild.

---

## 2026-12-03 — from the planning chat — Milestone M18 (v0.18.0) planned: docs/plan-M18.md (a try-it build)

**Part 1 makes room:** the 42 built-in backtracks are no longer stored in the pack. A small generator (firmware/app/btgen.c)
builds each one from its row of tools/backtracks.tsv, **byte-identical** to the compiled file (a host test checks all 42). The
pack keeps the 15 songs with a new dictionary. **The floor is now 12 KB (12,288 B) for this build and for publishing** (D080
amended again, D085): the user wants a release candidate within two builds. Then the user's M17 notes:
- **Fixes:** unused knob turns drained on every screen (SYNTH settings -> reverb on return); welcome screens go on with PLAY only;
  SYNTH's octave lights; the grid's "1 e & a 2 e & a ..."; "Jam with a band", "Synth & drums".
- **THE MAJOR/MINOR GAME:** OCT- = MAJOR, OCT+ = MINOR, keys dark; K1 = level (no wrap, no replay at the ends); eight levels;
  "Root: C" each round (never major/minor); Good job names the chord.
- **THE CIRCLE OF FIFTHS:** 2 beats a chord; voice-led inversions; K2 skips 0 unless K3 is a minor landing (default +1); a new
  RELATIVE MINOR chapter (I-IV-V-I, a silent bar, i-iv-v-i, no loop, both columns); SHARPS & FLATS with K2 / K3 rings, a mini
  staff and one lit octave.
- **BASS LAB:** opens stopped; the banner's "Turn K4 to try it yourself!"; boogie by chord quality; green / red hit lights
  (+-100 ms).
- **CALL & RESPONSE:** a new welcome text, SYNC SCREAM, response 10 % louder.
- **MAKE IT SAD:** no loop, a clearer level / lights line.
- **A Good job chime.**

Version 0.18.0. Short smoke test. Judgment calls in docs/decisions-M18.md. Never run a device command.

---

## 2026-12-03 (night) — from the planning chat — Version 1.0.1 planned: docs/plan-1.0.1.md (THE RELEASE CANDIDATE)

The user's M18 notes, then the candidate. Milestone letters end: files are named for the version. **Feature freeze:** no new
features. The only behaviour changes:
- **THE CIRCLE OF FIFTHS:**
  - it opens stopped;
  - chapter 1 plays 8 chords, ending on I, with "vii°" only;
  - chapter 2:
    - a minor key plays i-iv-v-i (natural v);
    - jumps bounce between the rings (fixes RELATIVE getting stuck at 0 and PARALLEL drifting);
    - side panels: the jump and from -> to on the left, its feel on the right;
  - chapter 3 plays every chord of the key, then of its relative minor, 1 beat each, ending at home, with only the playing
    chord lit;
- **Out of beta:** version 1.0.1; README keeps its risk warning.

Then the **FULL test suite** (host, fuzz, every emulator suite with each failure classified R / S / E, a new rc_test.py
end-to-end pass with a soak and the update / rollback path) and a **UI audit** (docs/audit-1.0.1.md): fix only small clear bugs,
report the rest. On the unit, the user accepted M18's hit lights (HIT_OFFSET_MS stays 15) and the chime. The user pushed main
and pre-m18. Tag pre-1.0.1 on ec41501, and v1.0.1-rc1 at the end if there are no blockers. Never run a device command.
