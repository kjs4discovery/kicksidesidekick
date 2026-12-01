# Step M14 install: 0.14.0-m14, room made, the user's M13 notes

**This build is for trying out. It is NOT for the Firmware Hub and NOT for the website** (and **the website's guides are out of date** for it: PRESETS and K4 swapped in SONG LEARN and
BACKTRACK, SYNTH is SIMPLE SYNTH, THEORY PLAYGROUND is new). Nothing was installed by Claude; the commands below are yours to run. Nothing is sent to the unit (no songs, no USB commands: install over 0.13.0, the
songs, presets and settings stay; Pop-ups is ON again after the update).

- Package: `build/step-M14/fm1acc-0.14.0-m14.fwsc`, sha256 `228bdfd1f87855747f42c5ecb9546d8b7037ee8aaddef0e2d327f9b0acade5b7` (the same in two builds), identity FM-1_84001400, 611,527 B.
  The tree it was built from: docs and tests changed after the last code commit only (the final commit says which).

## Install (writes the app and staging area only; you run it)

1. Check the package:
   ```bash
   sha256sum build/step-M14/fm1acc-0.14.0-m14.fwsc
   ```
2. Install it over 0.13.0 (presets and settings stay):
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M14/fm1acc-0.14.0-m14.fwsc
   ```
3. Check (read-only): `--info` should say `FM-1_84001400  [running]`, the splash `v0.14.0-m14` (0.13.0 showed `v0.12.0-m12`: the string was never updated; fixed):
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py --info
   ```
4. Open it: the mode screen (play the keys: PARKER), THEORY PLAYGROUND, SONG LEARN > Settings > About.

## Rollback

- To 0.13.0 (sha256 `2f57cc2dfaed912ba8025080f89cd9adc0366d4cdb9df990748f6eaa3c4484e0`), you run:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M13/fm1acc-0.13.0-m13.fwsc
  ```
  (a copy of the same package is `build/step-M14/base/fm1acc-0.13.0-m13.fwsc`). The settings record and the presets are 0.13.0's layout, unchanged; presets saved by 0.14.0 read back on 0.13.0 (the five new stock
  sounds are firmware, not saved data).
- Back to stock any time:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py backups/stock-firmware/FM-1_015.fwsc
  ```
- Code restore point: git tag `pre-m14` (on 7e7663f). Push (no credentials here), you run:
  ```bash
  git push origin main && git push origin pre-m14
  ```

## What was done, and the budget

- **Part 1, room first** (docs/decisions-M14.md M14-03..05): the unity build at -Oz, the non-audio units (song, store, upreset, builtin, gen) in it, `-fdata-sections`: **575,412 -> 549,096 B (26,316 B saved)** before
  any feature; CPU unchanged (SYNTH 36 %, BACKTRACK ELECTRO 56.8 %), bt_prepare 72 -> 98 ms. The long texts are packed (`tools/texts.txt`, 25 texts, 3,963 -> 3,286 B).
- **The end:** app space free **23,784 B** (MUST >= 10,240; M13 had 10,316), RAM free **5,700 B** (>= 4 KB), CPU worst: see the test line below.
- **Tests (D079: only what is new or changed):** host: texts_test, comp_test (814,028 checks, 0 failures), playground_test, vsynth_test (the LFO case, the presets, the golden hashes): all pass.
  Emulator: `tools/m14_test.py` once on this package (report `build/emu/m14final/report.md`): **ALL PASS** (4 parts, 227 s; the checks: the boot, every fix, every nugget's welcome screen, PLAY, about 5 s without a halt and HOME, the PRESETS / K4 swap, the six deferred-change lines, About, BASS LAB's YOUR TURN muting the bass (0 of 119 notes), CALL & RESPONSE's 63 harmonica notes and the celebration after 36 bars, MAKE IT SAD flipping Saints to minor and Greensleeves to major, COMPING LAB's lights, hands and STRIDE, SIMPLE SYNTH's waveform box and the five presets). **CPU worst (limit 60 %): SYNTH 36 %, BACKTRACK ELECTRO 53 %, BASS LAB WALKING BUSY with drums 22 %, CALL & RESPONSE 21 %, COMPING LAB 22 %; bt_prepare 96 ms.** One screenshot per new screen in `docs/step-M14/`, read for legibility.
- **Not run:** the regression suites (m51, m5-m13; m12_test and m13_test are out of date for 0.14.0), the song play-throughs, song_fuzz and the store tests (D079). **Not heard:** no audio was listened to (no ears
  here): the harmonica call, the five new presets, the LFO sweep and every bass line are by-hand items below.

## Dropped (every item dropped in M14, with its size)

**Nothing from the plan's drop order was dropped** (M13's restorations, the waveform view, MAKE IT SAD's K3, the info windows' long texts and COMPING LAB's welcome screen all went in; the budget
was never in danger). The smaller departures, so that the planning chat can decide about them:

- The CALL & RESPONSE ending is **one bar** (the backtrack's own Ending section), not two: the backtrack files may not change.
- The plan's name VIBRATO FLUTE is **VIBRA FLUTE** (the record's name is 12 characters).
- The new bass letter **D** is built and tested but no style uses it (the plan's lines use A).
- **MAKE IT SAD has no goal** and no celebration (the plan's Part 7 describes none; M12's "4 bars of MINOR and back" went with its code, about 600 B).
- SONG LEARN: the K4 level job of a melody layer with several levels is gone (K4 is the key; none of our songs has such a layer).
- The five new presets were **not voiced by ear**.
- Not converted to compressed text: the help tables, the pop-up texts, the legends (short strings; a packed copy would be larger).

## Still to restore from earlier builds

Nothing known: M13's drops (the level "what changed" lines, ALBERTI, STRIDE, the key lights, the Roman numerals, the BLUES "1/3" label) are all back (+2,496 B together).

## By-hand checklist (the user's M13 notes, one line each)

- Mode screen: do the keys play PARKER? Does "SIMPLE SYNTH / a simple synth & drums" read well; does "4 nuggets" follow the list?
- Is the version gone from "All songs" (and from the help), present on the splash and on SONG LEARN > Settings > About (counts right: songs and backtracks, built in and yours)?
- SONG LEARN and BACKTRACK: PRESETS = melody sound, K4 = key (SETUP and play). Are the hint rows and help screens right? While you set a loop, PRESETS still snaps A / B to a section.
- BACKTRACK: the progression list shows "POP 3" (no number). Does every waiting change say "will start at the next phrase / bar", bigger; does K2 always say it? Is DORIAN / PHRYGIAN / MIXOLYDIAN / LYDIAN
  shown as the mode, and does FULL SCALE show F# (A Dorian), Bb (A Phrygian), Bb (C Mixolydian), F# (C Lydian)?
- THEORY PLAYGROUND: the list and groups, "What are theory nuggets?", GLO info on a row and in each nugget; the welcome screens; one control map everywhere; an unused button gives the standard box; the celebration
  (mascot, fireworks, "Good job!", no blinking, the key-light sweep, then "PLAY again · HOME").
- BASS LAB: hear each of the 8 bass styles at each level; LISTEN, then K4 to YOUR TURN: is the bass muted at the next bar; are the lit keys (bright now, dim next) right; keys one octave down; the five bass
  sounds; the drums (SEQ).
- CALL & RESPONSE: is the harmonica call clear (R1, R2, R3 per chorus); do the lit keys help you echo it; the blues-scale lights in your turn; the ending and the celebration after 36 bars (the ending is one bar).
- MAKE IT SAD: K1 through your songs (folders, then titles); a major song to minor and a minor one to major (Greensleeves); K3 SIMPLE / MEDIUM / BUSY; K4 lights; the "changes key" note on a song that has chords outside its key.
- COMPING LAB: drums on and 60 %; K4 lights; EDIT hands; PRESETS sound; ALGO key; GLO info per pattern; the numerals, the level lines, "1/3" on the blues, STRIDE and ALBERTI. BOOGIE-WOOGIE over MINOR and JAZZ (M13's open item).
- SIMPLE SYNTH: is the LFO on FILTER now clearly audible (try TARGET FILTER, DEPTH 127, RATE 64 on a few presets)? SCL shows the waveform (the light is on); the five new sounds (WOBBLE BASS, VIBRA FLUTE, SIREN LEAD, PULSE PAD,
  PORTA BASS): do they match their names; is their loudness like the others?
- Is anything slower (the screens after a knob turn, a nugget opening: it takes about half a second; the key lights)? The unity build is -Oz now: UI code is a little slower, the audio path is not.
