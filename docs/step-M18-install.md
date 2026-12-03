# Step M18 install: 0.18.0, room made, the user's M17 notes

**This build is for trying out. It is NOT for the Firmware Hub and NOT for the website** (the website's guides are out of date). Nothing was installed by Claude and no device command was run; the commands below are yours to run.
Install over 0.17.0: songs, presets and settings stay (Pop-ups is ON again after the update). **Nothing to send:** no song or backtrack file changed.

- Package: `build/step-M18/fm1acc-0.18.0.fwsc`, sha256 `f4288ed868403c790c2306c40cee5f89c65cfa7bf06ca393f610a39970a8da12`, identity FM-1_84001800, 611,527 B (two release builds, the same sha256).

## Install (writes the app and staging area only; you run it)

1. ```bash
   sha256sum build/step-M18/fm1acc-0.18.0.fwsc
   ```
2. ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M18/fm1acc-0.18.0.fwsc
   ```
3. Check (read-only), it should say `FM-1_84001800  [running]` and the splash `v0.18.0`:
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py --info
   ```

This install is received by 0.17.0, through the firmware update path, which M18 did not change and the emulator did not test.

## Rollback

- To 0.17.0 (sha256 `a1542971be7e834fcfacef4770722ac49f388dc886d8001620b0a5c7f391e8dc`; the settings record's layout and the preset container are unchanged):
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M17/fm1acc-0.17.0.fwsc
  ```
- Back to stock any time:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py backups/stock-firmware/FM-1_015.fwsc
  ```
- Code restore point: tag `pre-m18` (on 5c654ee). The push failed (no credentials); you run:
  ```bash
  git push origin main && git push origin pre-m18
  ```

## Budget

- App space free **19,880 B** (image 565,848 B of 585,728; MUST >= 12,288; 8,232 before).
- RAM free **4,520 B** (.data+.bss 93,784 of 98,304; MUST >= 4 KB), new RAM 216 B (<= 400).
- CPU (limit 60 %): SIMPLE SYNTH worst case 37 %, CALL & RESPONSE 26 %, BASS LAB YOUR TURN 21 %, THE CIRCLE's key changes 9 %.

## Part 1: the built-in backtracks are made on the FM-1

| | image | app free |
|---|---|---|
| before (0.17.0) | 577,496 B | 8,232 B |
| the generator in, the 42 out of the pack, the old dictionary | 563,608 B | 22,120 B |
| the dictionary chosen again from the 15 songs | 561,400 B | **24,328 B** |

**Net gain 16,096 B** (estimate was 8-12 KB). Generator code and constants about 3.1 KB, its table 868 B, new RAM 128 B. Parts 2-6 then used 4,448 B. All 42 generated files are **byte-identical** to the compiled ones (`tools/btgen_test.sh`; the build runs it). How to add one: `docs/backtrack-generator.md`.

## HIT_OFFSET_MS (BASS LAB's hit lights)

**15 ms**, in `firmware/app/comping.c` (`#define HIT_OFFSET_MS 15u`): the audio buffer (about 9 ms) plus the key scan and main loop (a few ms). In the emulator a key is judged 2 ms after it is pressed; the output delay could not be measured cleanly there (a key's sound shows 30-45 ms after the press, which includes the voice's attack and the recording's alignment), so **treat 15 as an estimate**.
If well-timed presses flash **red when you are slightly late**, raise it; **red when slightly early**, lower it (try steps of 10). Then rebuild with `firmware/build.sh --release 0.18.1`.

## Tests

- Host, all pass: `btgen_test` (42 of 42 byte-identical), `playground_test` (the game's chord types and patterns in 12 roots and the no-repeat rules; the circle's voice leading, K2 skip, staff positions and lit octave; the hit windows), `comp_test` (boogie by chord quality, all 12 keys), `texts_test`. `builtin_test` was run once after Part 1.
- Emulator: `tools/m18_test.py`, run **twice** (docs/decisions-M18.md M18-23, M18-24). Run 1: 20 PASS, 33 FAIL (the knob bug below, and one test fault). Run 2, on this package: **63 PASS, 3 FAIL, all three faults of the test**, each confirmed another way (BASS LAB's two banners in the screenshots and audio; CALL & RESPONSE with the generated backtrack 20 in one run on a blank chip). The corrected test was not run again. Report `docs/step-M18/smoke-report.md`, screenshots `docs/step-M18/`.
- Not run: regression suites, vsynth_test, rnd_test, pytest, play-throughs, any listening.

## Dropped

**Nothing was dropped.**

## One bug found by the smoke run and fixed

The first version of the knob fix threw away turns that arrived while a frame was being processed: **knob clicks would have been lost at random**. The encoders are now read once at the start of each frame (docs/decisions-M18.md M18-04, M18-23).

## Departures worth knowing (docs/decisions-M18.md)

- A knob turned during the splash is now thrown away (0.17.0 applied it to the mode screen).
- Welcome screens: the keys are silent and OCT- / OCT+ do nothing there too.
- COMPING LAB also opens stopped.
- Boogie level 3 still ends each bar on its lead-in note, a semitone under the next root.
- CALL & RESPONSE's "10 % louder" is the key synth's output gain (x 1.10); the band is unchanged.
- The chime plays with the game's "Good job!" and CALL & RESPONSE's "Great job!".

## By-hand checklist (one line per note)

- The list: 15 songs and 42 backtracks as before; open a few backtracks, change style and key.
- SIMPLE SYNTH: GLO, GLO, turn K1-K4, GLO: nothing changes on the main screen. Turn knobs quickly everywhere: are any clicks lost?
- Welcome screens (all six nuggets): only PLAY goes on; HOME leaves; GLO info.
- SIMPLE SYNTH: OCT- / OCT+ lights follow the octave.
- BASS LAB and COMPING LAB grid: "1 e & a 2 e & a ..." (BOOGIE-WOOGIE "1 . a ...").
- Mode screen: "Jam with a band", "Synth & drums".
- Game: OCT- = MAJOR, OCT+ = MINOR, keys dark; K1 eight levels, nothing past the ends; "Root: C"; the name under "Good job!"; levels by ear.
- Circle ch. 1: does the voice leading sound and look smooth at 2 beats a chord?
- Circle ch. 2: K2 skips 0 with MAJOR; allows it with a minor landing; the new banner.
- Circle ch. 3: MAJOR column, a silent bar, MINOR column, stop; readable?
- Circle ch. 4: K2 / K3 round the rings; the staff and the small clef; one octave lit; the blink.
- BASS LAB: opens stopped; "Turn K4 to try it yourself!"; boogie over POP and a ballad; **the hit lights: is the timing fair?**
- CALL & RESPONSE: the new welcome text; SYNC SCREAM; your keys loud enough?
- MAKE IT SAD: stops at the end; the LEVEL / LIGHTS line.
- The Good job chime: pleasant, and loud enough?
