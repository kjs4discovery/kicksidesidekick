# Step M17 install: 0.17.0, the user's M16 notes

**This build is for trying out. It is NOT for the Firmware Hub and NOT for the website** (the website's guides are out of date). Nothing was installed by Claude and no device command was run; the commands below are yours to run.
Install over 0.16.0: songs, presets and settings stay (Pop-ups is ON again after the update). **Nothing to send:** no song or backtrack file changed.

- Package: `build/step-M17/fm1acc-0.17.0.fwsc`, sha256 `a1542971be7e834fcfacef4770722ac49f388dc886d8001620b0a5c7f391e8dc`, identity FM-1_84001700, 611,527 B (two release builds, the same sha256).

## Install (writes the app and staging area only; you run it)

1. ```bash
   sha256sum build/step-M17/fm1acc-0.17.0.fwsc
   ```
2. ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M17/fm1acc-0.17.0.fwsc
   ```
3. Check (read-only), it should say `FM-1_84001700  [running]` and the splash `v0.17.0`:
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py --info
   ```

The new any-mode rule is for **song commands** and works from 0.17.0 on. This install is received by 0.16.0, through the firmware update path, which M17 did not change and the emulator did not test.

## Rollback

- To 0.16.0 (sha256 `7078a9688363111f455df1efe070a26820ef91b92d528d7faf2b0fca4a686ee0`; the settings record's layout and the preset container are unchanged):
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M16/fm1acc-0.16.0.fwsc
  ```
- Back to stock any time:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py backups/stock-firmware/FM-1_015.fwsc
  ```
- Code restore point: tag `pre-m17` (on adcb5ec). The push failed (no credentials); you run:
  ```bash
  git push origin main && git push origin pre-m17
  ```

## Budget and tests

- App space free **8,232 B** (image 577,496 B of 585,728; MUST >= 8,192; 12,372 before). **Only 40 B over the floor: the next build must make room first.**
- RAM free **4,736 B** (.data+.bss 93,568 of 98,304; MUST >= 4 KB), new RAM 148 B (<= 600). CPU (limit 60 %): SIMPLE SYNTH worst case 37 %, COMPING LAB BUSY 25 %, THE CIRCLE's key changes 9 %.
- Host: texts_test, playground_test (new: every game chord type and scale in 12 keys, the no-repeat rule, the circle's 24 keys, sharps and flats, blink notes and jump targets), comp_test, vsynth_test, rnd_test: pass. comp_test, vsynth_test and rnd_test were run before the last changes, which touch nothing they cover. pytest was not run.
- Emulator: `tools/m17_test.py` on the final package: **69 PASS, 0 FAIL** (report `build/emu/m17/report.md`, screenshots `docs/step-M17/`). Includes a **song send and a delete from the mode screen, SONG LEARN, BACKTRACK, SIMPLE SYNTH (drums and arp on) and all six THEORY nuggets**, LIST changing nothing, and a failing command. It was run **three times** in all (docs/decisions-M17.md M17-18).
- The emulator now needs one more patch for these tests (`tools/patches/fm1-emu-usb-host-at.patch`).
- Not run: regression suites, play-throughs, any listening.

## Dropped

**Nothing was dropped** from the drop order: m(add9), maj9 and chapter 4's PLAY scale are in. To fit, dead code went (M12's stop-time gaps, M16's player halt), and a few minor texts got shorter (two welcome texts, the Jump pop-up, the "Needs songs" box).

## Departures worth knowing (docs/decisions-M17.md)

- After a transfer the result stays on screen and the mode screen comes 2.5 s after the last command; nothing is read meanwhile.
- THE CIRCLE OF FIFTHS plays its own piano, bass and drums instead of backtracks; drums are on at the start in every chapter.
- The circle's banners are shorter than the plan's ("PLAY: hear 7 chords / ALGO: change key"), with "->" and "-" for the arrow and minus.
- SONG LEARN's lights had no one-frame blink, so nothing changed there.
- The visualizer's waveform, EQ and XY views no longer show the 808 / CHIP drums either.
- DRUM STRIP is saved (a spare byte in the settings record).

## By-hand checklist (one line per note)

- **Send a song** while in BACKTRACK playing, SIMPLE SYNTH with drums, a THEORY page, and on the mode screen: "Receiving songs...", the result, then the mode screen. Then a whole library send: no flicker between songs?
- COMPING LAB, LIGHTS BOTH: is the harmony bright enough now? BALLAD stays full; POP EIGHTHS flashes full then half: do you see *when* to press and *which* keys in between?
- Repeated notes (BASS LAB ROOTS, ROCK EIGHTHS; MAKE IT SAD; CALL & RESPONSE): is the dark gap visible but not annoying, also at fast tempos?
- SIMPLE SYNTH: SYNTHWAVE no longer reacts to the drums (try the 808 kit too); GLO, GLO: Drum strip OFF gives the view the whole box; it is still OFF after power-off.
- THE MAJOR/MINOR GAME: the Incorrect screen and the replay; no same example twice; the line after 5 right; levels 1-6 by ear (are BROKEN, COLOUR and the MIX registers good? loud enough?).
- CIRCLE ch. 1: 7 chords once, the numeral tags and the "B dim" box readable? ALGO mid-play.
- CIRCLE ch. 2: K2 -6..+6, K3's three landings, the arrow and the banner's words; drums and bass pleasant?
- CIRCLE ch. 3: the blue shape linking the two keys (it covers a little of the neighbours), the home note's flash.
- CIRCLE ch. 4: the count and the list; does the 3x blink read on the keys?
- Splash: only five shows; the new SPARKLE (the emulator checks the count, not the look).
