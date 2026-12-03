# M18 (0.18.0): judgment calls

## Part 1: the built-in backtracks generated on the FM-1

Measured (release builds, app limit 585,728 B):

| | image | app free | RAM free |
|---|---|---|---|
| before Part 1 (0.17.0) | 577,496 | 8,232 | 4,736 (this build of it: 4,728) |
| the generator, the 42 out of the pack, the old dictionary | 563,608 | 22,120 | 4,600 |
| the dictionary chosen again from the 15 songs | 561,400 | **24,328** | 4,600 |

**Net gain 16,096 B** (planning chat's estimate: 8-12 KB). The generator's code and constants are about 3.1 KB, its table 868 B.
The pack: 15 songs, 8,339 B packed + a 1,148 B dictionary (1 file); before: 22,162 + 3,712 B.
No extra savings were needed.

- **M18-01** New RAM: **128 B**, not 0. A generated backtrack's list row and numerals are made when asked for, into two small
  buffers used in turn (storing them as flash constants would have cost about 2 KB). `bt.c` no longer keeps a row's pointer
  across the next `lib_peek` while sorting.
- **M18-02** `songs/library.txt` is unchanged (it still lists the 42: `fresh_install.sh` and the website use it);
  `builtin_pack.py` packs only the songs, and `bt_pack.py` refuses a list that is not `backtracks.tsv`'s rows in order.
- **M18-03** The byte-for-byte check runs inside the build (`bt_pack.py`, skipped only when nothing it reads has changed), so a
  difference fails the build step. It needs a laptop C compiler.

## Part 2: fixes everywhere

- **M18-04 The knob leak.** Screens that did not read every encoder, so turns waited for the next screen: SIMPLE SYNTH's SET
  (K1-K4, PRESETS: the reverb case), HELP (all) and drum MENU (all but SELECT); outside SYNTH: the GLO help outside the
  nuggets, the SETTINGS and Views screens, the About page, the WIPE question, the splash. SYNTH's SAVE screen, the pop-ups, the
  nuggets' info windows and the mode screen already drained their own. Fix: **every encoder is read once at the
  start of each frame's input** (`ui.c input`) and screens take from that snapshot (`ui_enc`); what no screen takes goes with
  the frame. The separate drain loops are gone. (The first version drained after the screen's reads and lost turns that
  arrived in between; the first smoke run caught it: M18-23.) A turn made while the splash is up is thrown away too
  (0.17.0 applied it to the mode screen).
- **M18-05 Welcome screens:** only PLAY, HOME and GLO act. The keys are silent there too, and OCT- / OCT+ do nothing ("knobs,
  keys and other buttons do nothing").

## Part 3: THE MAJOR/MINOR GAME

- **M18-06 Patterns on chords of more than three notes:** "2 + 1" is all but the top note together, then the top; "1 + 2" the
  bottom, then the rest together; Alberti keeps "low, top, middle, top" and goes on with each further middle note and the top.
- **M18-07 Inversions of the color chords** are taken first (the 3rd, 5th or 6th / 7th in the bass; the 9th never), then M17's
  wider voicing is spread above that bass. So "1st inversion" always means the 3rd is lowest.
- **M18-08 "Never the same root twice in a row"** replaces M17's "same example" rule (it includes it).
- **M18-09** EVERYTHING plays the seven other levels, each with its own rules, in a random register (an octave down, middle
  or up). All examples stay within M17's voice range (host test: notes 43-97 of 31-97).
- **M18-10** A major add9 is named "C add9", the dominant 7th "G7" (as the plan's examples).

## Part 4: THE CIRCLE OF FIFTHS

- **M18-11 Voice leading** picks, among every inversion and octave of the triad that fits the keys F3-G5, the one with the
  smallest total distance from the chord sounding (voices paired from the bottom). The largest move over all keys and jumps
  in the host test is 9 semitones in all. RELATIVE MINOR keeps root position (its lights show the shared notes, not the chord).
- **M18-12** KEY CHANGES: the bass now plays the root once a chord (a chord is 2 beats). The drums are unchanged.
- **M18-13** K2 = 0 with a minor landing is allowed as asked; from a minor key, 0 with RELATIVE MINOR stays where it is.
  K2 +1 / K3 MAJOR are set again each time K1 opens the chapter.
- **M18-14 The margins' sizes:** columns 62 px wide, title 12 px, four rows of 26 px (name over numeral, the sounding chord on
  white). The staff: x 178-239, lines 8 px apart (E4 at y 78 of the 117 px wheel canvas), clef bitmap 8 x 44 px, sharps and
  flats 5 x 10 px, 7 px apart (seven end at x 237).
- **M18-15** SHARPS & FLATS' scale is now played in the same octave the keys light (for F and F# an octave lower than M17).

## Part 5: BASS LAB

- **M18-16 COMPING LAB also opens stopped** after its welcome screen ("Press PLAY to start"), for the same reason: choose
  first (the planning chat's call).
- **M18-17 Boogie.** Only BOOGIE-WOOGIE uses the letters S and 7, so they are the major 6th and the flat 7th again on every
  chord (M15's "the key's own" is gone) and T stays the chord's own 3rd. A diminished or half-diminished chord plays the line
  with root and flat 5th only (3rd -> root, 6th -> 5th, b7 -> octave). Level 3's last note stays the lead-in a semitone under
  the next root (that level's own feature). None of BASS LAB's five progressions has a diminished chord; the host test checks
  one with backtrack 35. COMPING LAB's BOOGIE-WOOGIE bass follows the same rule.
- **M18-18 Hit lights.** `HIT_OFFSET_MS` is in `firmware/app/comping.c`. Nothing before the music's start is owed (the
  count-in); a press during the count-in can only count, never flash red. Presses are judged in the main loop, against the
  player's rendered position minus the offset.

## Part 6: CALL & RESPONSE, MAKE IT SAD, the chime

- **M18-19 SYNC SCREAM** (stock preset 12 of the list) holds its arpeggiator **off** (pattern and rate stored, not on); HOLD
  is never stored in a preset and is off in the nuggets; `bt_sound` also switches the arpeggiator off.
- **M18-20 "10 % louder":** the keys were not at their maximum, so the key synth's output gain is 282/256 (x 1.10) in CALL &
  RESPONSE; the band is unchanged. `vsynth_gain` now accepts up to 288 for this. "Louder than today" is taken against the
  stored level of the sound chosen (the presets are level-matched). The welcome text fitted unshortened.
- **M18-21 MAKE IT SAD:** stopped (after the end, or by PLAY) the banner says "Press PLAY to hear it again"; K1 while stopped
  keeps that banner. K2 shows the new mood at once while stopped.
- **M18-22 The chime** plays with the game's "Good job!" and CALL & RESPONSE's "Great job!" (the only other ending that
  celebrates). Celesta, channel 15, CC7 80, velocity 80; home note: the example's root, or the key of the blues.

## The smoke run

- **M18-23 The smoke test was run twice.** Run 1 (package sha256 80ee8589...): 20 PASS, 33 FAIL. Cause: the first version of
  the knob drain (M18-04) lost turns that arrived during a frame, so the test's SELECT turns never reached the mode screen and
  nearly every run was in SONG LEARN; plus one fault in the test itself (it parsed the note log wrongly). Both fixed, rebuilt,
  and the whole smoke run run once more on the new final package.
- **M18-24 Run 2** (final package, sha256 f4288ed8...): **63 PASS, 3 FAIL**, all three faults of the test, each confirmed
  another way and corrected in `tools/m18_test.py` afterwards (the corrected test was **not** run again):
  the two BASS LAB banner checks read a status word the labs do not write (the banners are right in `bass-stopped.png` and
  `bass-listen-banner.png`, and the saved audio is silent when stopped and sounding after PLAY); the CALL & RESPONSE check
  wanted the built-in backtrack on a flash that holds the song store's copy (a separate single run on a blank chip: the
  generated backtrack 20, SYNC SCREAM, no arpeggio, "LISTEN to the call", sounding).
- **M18-25 Delays in the emulator.** A key is judged 2 ms after the script presses it (the key scan and main loop). The output
  delay could not be isolated: a key's sound appears about 30-45 ms after the press in the emulator's recording, which also
  holds the voice's attack and the recording's own alignment. `HIT_OFFSET_MS` stays at 15 (2 ms measured, about 9 ms of
  audio buffer from the code, some margin): **an estimate, to be tuned on the unit.**
- **M18-26 Nothing was dropped.** The finished build has 19,880 B free, well over the 12,288 B floor.
- **M18-27** `vsynth_test` and `rnd_test` were not run (the only change near them is `vsynth_gain`'s upper limit).
