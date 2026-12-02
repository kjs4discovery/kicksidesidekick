# Step M15 install: 0.15.0-m15, the user's M14 notes

**This build is for trying out. It is NOT for the Firmware Hub and NOT for the website** (the website's guides are out of date, and its Oh! Susanna is at the old tempo, 125 BPM). Nothing was installed by Claude and no device command was run;
the commands below are yours to run. Install over 0.14.0: songs, presets and settings stay (Pop-ups is ON again after the update).

- Package: `build/step-M15/fm1acc-0.15.0-m15.fwsc`, sha256 `50e91d2b0c330a98558e2020f35501d364e86b0f597062d7a2b592d61df5ad3b`, identity FM-1_84001500, 611,527 B.

## Install (writes the app and staging area only; you run it)

1. ```bash
   sha256sum build/step-M15/fm1acc-0.15.0-m15.fwsc
   ```
2. ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M15/fm1acc-0.15.0-m15.fwsc
   ```
3. Check (read-only), it should say `FM-1_84001500  [running]` and the splash `v0.15.0-m15`:
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py --info
   ```
4. **Re-send Oh! Susanna** (the unit's stored copy wins over the built-in one and is still at 125 BPM). This writes the unit's song area; you run it, nothing else is sent. To undo, `tools/fm1song.sh delete oh-susanna` brings back the built-in copy:
   ```bash
   tools/fm1song.sh send songs/oh-susanna
   ```

## Rollback

- To 0.14.0 (sha256 `228bdfd1f87855747f42c5ecb9546d8b7037ee8aaddef0e2d327f9b0acade5b7`; the settings record and the preset container are unchanged):
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M14/fm1acc-0.14.0-m14.fwsc
  ```
  Presets saved with ARP SYNC (2) or LFO RATE 128+ read back on 0.14.0 as out of range: their defaults (arp off, LFO rate 0). Harmless.
- Back to stock any time: `.venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py backups/stock-firmware/FM-1_015.fwsc`
- Code restore point: tag `pre-m15` (on ff654e6). The push failed again (no credentials); you run: `git push origin main && git push origin pre-m15`

## Budget and tests

- App space free **18,104 B** (image 567,624 B of 585,728; MUST >= 10,240), RAM free **5,188 B** (MUST >= 4 KB), **new RAM 512 B** (<= 1,200). CPU worst: SIMPLE SYNTH 36 % (8 voices, every effect, LFO SYNC 1/16, EQ view), SYNTH with ARP SYNC and drums 21 %, BASS LAB BUSY 22 %, COMPING LAB BUSY 22 % (limit 60 %).
- Host: comp_test (1,128,569 checks, 0 failures: 2,736 SMOOTH LINE notes all chord tones within a 4th of the last V; 2,928 boogie S / 7 notes, none clashes), vsynth_test (the blues scale mask of all 12 keys), playground_test, texts_test, pytest (298): pass.
- Emulator: `tools/m15_test.py` once on the package built just before the last edit (report `build/emu/m15final/report.md`): **39 PASS, 1 FAIL, and the FAIL was the test's own K2 count** (it picked STRIDE, style 8, for BOOGIE-WOOGIE, style 7; the test file is fixed, not re-run). Passed: the splash light show, every welcome screen,
  exact-note lights (BASS LAB, COMPING LAB, MAKE IT SAD, CALL's call), the response's blues mask, the knob pop-up, key names, SMOOTH LINE, PASSING NOTES, PARTS at once, 8 songs and K2 both ways, all 8 views, ARP SYNC within 1 control tick of the drums, LFO SYNC, FILL 1 / 2, the ending, the CPU. Screenshots in `docs/step-M15/`.
- The package was rebuilt after that run for one label fix (SMOOTH LINE's squares showed "B7" instead of "N"; comping.c only, +16 B). Not re-tested. **Not run:** regression suites, play-throughs, any listening.

## Dropped

**Nothing was dropped** (RIPPLES, STEREO XY, FILL 2 and SMOOTH LINE are all in; the budget was never in danger). Departures (docs/decisions-M15.md): SMOOTH LINE's V follows the previous *chord's* V (not the previous bass note, which jumped at a section boundary);
MAKE IT SAD's songs are found by title; key names are "Eb", "F#" (the font has no flat / sharp signs); the endings of five families got a SNARE on the landing step; Oh! Susanna's mp3 previews are still at 125 BPM.

## By-hand checklist (one line per note)

- Splash: does a light show play at power-on and differ between power-ons (5 sequences)? Does it delay anything?
- "synth & drums"; welcome screens: biggest font, "Press PLAY to continue"; the ending: fireworks and "Great job!" only.
- THEORY: key pop-ups show names only; every silent knob / button gives the NOT IMPLEMENTED box (CALL's K1-K4).
- Lights: BASS LAB, COMPING LAB, MAKE IT SAD, CALL's call light only the key sounding, in rhythm, rests dark; muted parts never lit; the response lights the blues scale fully.
- SIMPLE SYNTH: ARP cycles OFF / SYNC / FREE and SYNC stays on the drums; LFO RATE past 127 (SYNC 1/8 ...) locks to the tempo; no pop-up when turning PRESETS on the main screen; the box taller, on by default; SCL through the 7 views (is anything too busy or slow?); drum page FX / SCL / ENV fills and ending (drafts: edit docs/drum-patterns.txt by ear).
- BASS LAB: PASSING NOTES, SMOOTH LINE (is the line smooth? slash chords), BOOGIE-WOOGIE over POP / MINOR / JAZZ / 50S now clash-free and the flat 7th kept on BLUES; 50S in both labs.
- COMPING LAB: EDIT = PARTS, instant. CALL & RESPONSE: the chord name beside CHORUS n/3. MAKE IT SAD: K2 flips on every click; the 8 songs; Oh! Susanna at 110 BPM (after the re-send).
