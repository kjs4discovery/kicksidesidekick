# M18 emulator tests (a short smoke run: D079, amended)

Package: /home/kjs/dev/fm1-accompaniment/build/step-M18/fm1acc-0.18.0.fwsc, sha256 f4288ed868403c790c2306c40cee5f89c65cfa7bf06ca393f610a39970a8da12


## Part 1: the built-in backtracks generated (against 0.17.0's stored ones)

- PASS: 89 runs: no halt
- PASS: a blank store: 57 built-ins, 42 backtracks, 15 songs
- PASS: BACKTRACK's 42 setup screens, K1 through the list: identical to 0.17.0's (name, numerals, number, key): differing []
- PASS: SONG LEARN's first screen: identical to 0.17.0's
- PASS: backtrack 1: a built-in (open_src 2), playing (rms 2275)
- PASS: backtrack 20: a built-in (open_src 2), playing (rms 2237)
- PASS: backtrack 42: a built-in (open_src 2), playing (rms 2402)
- PASS: screenshots: backtrack-20-setup.png, backtrack-42-playing.png

## Part 2: knob turns, welcome screens, SYNTH's octave lights, the grid's count, mode texts

- PASS: 12 runs: no halt
- PASS: SYNTH settings with K1-K4 and PRESETS turned, then GLO: reverb 40 (untouched 40), the same preset, no pop-up
- PASS: SYNTH help with the knobs turned, then back: nothing changed
- PASS: SYNTH's octave lights: OCT- 0x1002, OCT+ 0x2002, none at octave 0 (0x2)
- PASS: call's welcome screen: knobs, keys and other buttons do nothing (phase 0, pop-ups 0)
- PASS: circle's welcome screen: knobs, keys and other buttons do nothing (phase 0, pop-ups 0)
- PASS: bass's welcome screen: knobs, keys and other buttons do nothing (phase 0, pop-ups 0)
- PASS: screenshots: mode-screen.png, synth-settings.png, bass-lab-listen.png, comping-lab.png, bass-welcome.png

## Part 3: THE MAJOR/MINOR GAME; the Good job chime

- PASS: no halt
- PASS: the welcome screen and the info window
- PASS: level 1: an example of level 1, 3 notes, root 11, minor, inv 0, pattern 0 (rms 1282)
- PASS: level 2: an example of level 2, 3 notes, root 2, minor, inv 2, pattern 0 (rms 2737)
- PASS: level 3: an example of level 3, 3 notes, root 2, minor, inv 2, pattern 4 (rms 2600)
- PASS: level 4: an example of level 4, 4 notes, root 2, minor, inv 0, pattern 0 (rms 2763)
- PASS: level 5: an example of level 5, 4 notes, root 2, minor, inv 1, pattern 4 (rms 2606)
- PASS: level 6: an example of level 6, 6 notes, root 10, major, inv 0, pattern 5 (rms 2254)
- PASS: level 7: an example of level 7, 8 notes, root 4, minor, inv 0, pattern 1 (rms 2419)
- PASS: level 8: an example of level 1, 3 notes, root 0, minor, inv 0, pattern 0 (rms 2942)
- PASS: K1 turned past the last level: no new round (id 0x10 = 0x10), pop-ups 0
- PASS: waiting: both OCT lit (0x3000), the keys dark
- PASS: a piano key: no answer
- PASS: OCTUP (right): Good job, the chime's 4 notes, both OCT dark, the keys' octave untouched
- PASS: OCTDN (wrong): Incorrect, no chime, OCT dark
- PASS: 2 s later the same example again
- PASS: screenshots: game-welcome.png, game-level1.png, game-level8.png, game-info.png, game-good-job.png, game-incorrect.png

## Part 4: THE CIRCLE OF FIFTHS

- PASS: 18 runs: no halt
- PASS: chapter 1: I [60, 64, 67], 2 beats later ii [62, 65, 69] (voice led: root position here too)
- PASS: chapter 1: 7 chords of 2 beats, then it stops (chord 7)
- PASS: chapter 2: opens at +1 MAJOR; after 2 bars: G (key 2)
- PASS: K2 -1 from +1 with MAJOR skips 0: -1
- PASS: with RELATIVE MINOR 0 is allowed (0); back to MAJOR: +1 (1)
- PASS: chapter 3: major (eighth 5), a silent bar (eighth 19, rms 0 against 3156), minor (32), then stopped
- PASS: chapter 4: K2 +1: G, one octave of its scale [55, 57, 59, 60, 62, 64, 66, 67]
- PASS: K3 +1 from G: B minor (key 5) [59, 61, 62, 64, 66, 67, 69, 71]
- PASS: K2 -1: F (key 22) [53, 55, 57, 58, 60, 62, 64, 65]
- PASS: chapter 4: PLAY plays the octave
- PASS: screenshots: circle-ch1.png, circle-ch2.png, circle-ch2-jump.png, circle-ch3-columns.png, circle-ch4-sharp.png, circle-ch4-flat.png

## Part 5: BASS LAB: stopped, the banner, the hit lights, boogie

- PASS: no halt
- FAIL: PLAY from the welcome screen: the lab, stopped ('')
- FAIL: PLAY: the band; the banner ''
- PASS: YOUR TURN: a due bass note heard at 10647 ms (tick 7680)
- PASS: no press: 2 notes flash red, none green
- PASS: a press on: green; (green, red) = (1, 1), without it (0, 2)
- PASS: a press plus90: green; (green, red) = (1, 1), without it (0, 2)
- PASS: a press minus90: green; (green, red) = (1, 1), without it (0, 2)
- PASS: a press plus130: red, and the note still missed: (0, 3)
- PASS: a press minus130: red, and the note still missed: (0, 3)
- PASS: a press on the note and one between notes: (1, 2) (one more red than the on-time run)
- PASS: the emulator's key delay (script time to judged): 2 ms
- PASS: BOOGIE-WOOGIE over POP: 25 bass notes, each 1 3 5 6 b7 of its chord (b3 over Am); wrong: []
- PASS: screenshots: bass-stopped.png, bass-listen-banner.png, bass-hit-green.png, bass-hit-red.png, bass-boogie.png

## Part 6: CALL & RESPONSE, MAKE IT SAD; the CPU (limit 60 %)

- PASS: no halt
- PASS: CALL & RESPONSE: the keys' sound is preset 12 (SYNC SCREAM: 12)
- FAIL: ... no arpeggio; backtrack 20 built in, playing
- PASS: MAKE IT SAD plays once: at 90 s stopped, 'Press PLAY to hear it again'
- PASS: K2 while stopped: stays stopped
- PASS: CPU: synth 37 %, circle 9 %, bass-turn 21 %, call 26 %
- PASS: screenshots: call-welcome.png, call-response.png, sad.png, sad-end.png, sad-stopped-minor.png

**FAILURES: p5, p6**
