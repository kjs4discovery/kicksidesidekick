# Step M16 install: 0.16.0, the user's M15 notes, THE CIRCLE OF FIFTHS, THE MAJOR/MINOR GAME

**This build is for trying out. It is NOT for the Firmware Hub and NOT for the website** (the website's guides are out of date). Nothing was installed by Claude and no device command was run; the commands below are yours to run.
Install over 0.15.0: songs, presets and settings stay (Pop-ups is ON again after the update). **Nothing to send:** no song or backtrack file changed. The two new nuggets use the built-in backtracks 1, 7, 23, 25 and MAKE IT SAD's songs.

- Package: `build/step-M16/fm1acc-0.16.0.fwsc`, sha256 `7078a9688363111f455df1efe070a26820ef91b92d528d7faf2b0fca4a686ee0`, identity FM-1_84001600, 611,527 B (two release builds, the same sha256).

## Install (writes the app and staging area only; you run it)

1. ```bash
   sha256sum build/step-M16/fm1acc-0.16.0.fwsc
   ```
2. ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M16/fm1acc-0.16.0.fwsc
   ```
3. Check (read-only), it should say `FM-1_84001600  [running]` and the splash `v0.16.0`:
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py --info
   ```

## Rollback

- To 0.15.0 (sha256 `50e91d2b0c330a98558e2020f35501d364e86b0f597062d7a2b592d61df5ad3b`; the settings record and the preset container are unchanged):
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M15/fm1acc-0.15.0-m15.fwsc
  ```
- Back to stock any time:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py backups/stock-firmware/FM-1_015.fwsc
  ```
- Code restore point: tag `pre-m16` (on 98e4525). The push failed (no credentials); you run:
  ```bash
  git push origin main && git push origin pre-m16
  ```

## Budget and tests

- App space free **12,372 B** (image 573,356 B of 585,728; MUST >= 10,240; 18,104 before). Part 1 alone freed 5,968 B (24,072 free before any feature). RAM free **4,884 B** (.data+.bss 93,420 of 98,304; MUST >= 4 KB), **new RAM 304 B** (<= 800).
- CPU (limit 60 %): SIMPLE SYNTH with SYNTHWAVE, the drum split, 8 voices and the effects **37 %**; THE CIRCLE OF FIFTHS (POP, MEDIUM) **23 %**.
- Host: texts_test, comp_test (1,133,969 checks, 0 failures; BASS LAB's octave fit: 3,600 style x level x progression x key cases all on the 27 keys), playground_test (the one-note change for all 12 keys both ways; the game's pick), rnd_test (4,096 different inputs, no equal seed), vsynth_test (the fuzz's pop; golden hashes; FUZZ 0 bit-identical): pass. pytest was not run.
- Emulator: `tools/m16_test.py` on the final package (sha256 above), report `build/emu/m16/report.md`: **46 PASS, 0 FAIL**. It was run **twice**: the first run broke in part 3 on a bug in the test (it played a note below the keyboard) before writing any report. Screenshots in `docs/step-M16/`.
- One part of that report is empty: its "0.15.0" fuzz figures were 0.16.0 again (the test's fault). The real before / after, measured separately: EDS and POTATO's peaks about 20 dB lower, the level -1 dB; **E-GUITAR 4.7 dB quieter** (docs/decisions-M16.md M16-22).
- Splash: 5 emulator boots gave the same seed (0xf65e82ab, show 8): the emulator is deterministic, so **whether the show really varies can only be seen on the unit**.
- Not run: regression suites, play-throughs, any listening; the Easter eggs' real timings (2 / 5 minutes; checked once with shortened timers in a throwaway build).

## Dropped

**Nothing was dropped:** Synthwave's Easter eggs, all 9 splash shows, THE CIRCLE OF FIFTHS' four moves and the game's three levels are in.

Departures worth knowing (docs/decisions-M16.md):

- BASS LAB's loop did not always fit the 27 keys (OCTAVE BOUNCE and ROCK EIGHTHS in some keys), so BASS LAB also moves the bass's register with the key: in some keys the line sounds in another octave than in 0.15.0.
- The "stray R" was taken to be the root label in BASS LAB's squares (beside the word BASS it reads "BASS R"); root squares are now unlabelled there. Tell me if you meant another R.
- Help screens did compress, but only after the text packer was changed (byte pairs); hint rows and short pop-ups stayed as they were (moving them would cost space).
- CALL & RESPONSE's welcome text and COMPING LAB's were cut to reach the bigger font.
- The one-note banner reads "F -> F#" (the font has no arrow).

## By-hand checklist (one line per note)

- Splash: does the show differ from one power-on to the next (9 shows)? This is the thing the emulator cannot tell.
- "Press PLAY to continue" everywhere; SONG LEARN / BACKTRACK paused: "PLAY resume"; the orange bar a little shorter.
- BASS LAB: OCTAVE BOUNCE in several keys (ALGO): the lit key is the key that plays that pitch, no double flash; is the line's register fine in every key? OCT- / OCT+ still move keys and lights.
- Fuzz (E-GUITAR; FUZZ up on EDS, POTATO): no pop at a note's start; fuzzy enough? Is E-GUITAR loud enough now (measured 4.7 dB quieter)?
- MAKE IT SAD: K2 flips at once, no pop-up, no stuck note.
- CALL & RESPONSE: E-SITAR; the bigger welcome text; the riffs differ between runs, A A B each chorus (R5-R12 are new: by ear).
- COMPING LAB: LIGHTS BOTH split (bass low, harmony high); "SEQ adds drums" only with the drums off; the welcome text.
- BASS LAB: two welcome pages; no stray R.
- SIMPLE SYNTH: SCL: no RIPPLES; VOICES 6, oldest left; SYNTHWAVE: coloured lines, mountains with chords, faster grid and stars when you play fast, kick flashes; a shooting star on a fast run up; after 2 minutes the car, after 5 the palms, now and then the mascot; FIREWORKS spread out; drums on: the drum strip under the view (and alone with the view OFF).
- THE CIRCLE OF FIFTHS: the four moves; RIDE IT HOME: is waiting and resuming comfortable? NEAR AND FAR's banner words; is the wheel readable?
- THE MAJOR/MINOR GAME: EASY / MEDIUM / HARD; keys silent; "Good job!" and "Incorrect, please try again"; are the examples loud enough?
