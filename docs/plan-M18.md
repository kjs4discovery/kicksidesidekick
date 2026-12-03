# Milestone M18 (v0.18.0): instructions. Make room first (the built-in backtracks built on the FM-1), then the user's M17 notes:
# fixes everywhere, THE MAJOR/MINOR GAME, THE CIRCLE OF FIFTHS, BASS LAB, CALL & RESPONSE, MAKE IT SAD, a Good job chime

From the planning chat, 2026-12-03. Scope: the user's M17 notes (vault: Brainstorms/2026-11-04 Prototype feedback, "2026-12-03
(M17)"), their answers in the planning chat, vault Decisions D079 (amended: short smoke run), D080 (amended again: **the floor is
12 KB, for trial builds and for publishing**) and D085 (this scope). A **try-it build** for the user only. The user wants a release
candidate within two builds, so this build MUST end at >= 12 KB free.

State at the start: 0.17.0 (commit 5c654ee), **8,232 B of app space free, 4,736 B of RAM free**.

Version **0.18.0** (`--release 0.18.0`), package `build/step-M18/fm1acc-0.18.0.fwsc`, identity FM-1_84001800 if the scheme holds.

## Read this first
- **MUST / MUST NOT** are hard rules. When the code fights an idea, make the SMALLEST change that keeps it and record it in
  **docs/decisions-M18.md** (M18-01, ...).
- **MUST NOT** change:
  - the song store's flash code (store.c, store.h);
  - the USB song commands' bytes and replies;
  - the update loader;
  - the rescue combos;
  - the factory reset;
  - the settings record's layout (a new setting is session-only unless it fits a spare byte; record which);
  - the preset container;
  - `band_styles.txt`;
  - any song file, and any backtrack's *content* (Part 1 changes how the built-in backtracks are stored, not what they are; the
    files in `songs/backtracks/` stay in the repo for the website and `fm1song send`);
  - firmware/vendor/ sources;
  - CLAUDE.md's hardware rules.
- **REC stays unused** (D021).
- **Budget (MUST, D080 amended 2026-12-03):** app free **>= 12,288 B (12 KB)**, RAM free >= 4 KB (new RAM <= 400 B), CPU <= 60 %.
  - Part 1 makes the room. Then the parts in priority order (2, 3, 4, 5, 6).
  - If the finished build is under 12,288 B, drop in this order and record each drop: (1) the Good job chime everywhere except THE
    MAJOR/MINOR GAME; (2) the mini staff's treble clef (keep the five lines and the sharps or flats); (3) BROKEN CHORDS' grouped
    patterns (keep single-note arpeggios); (4) the game's second line on Good job (the inversion and how it was played; keep the
    chord's name). **Never drop a fix, a level, a chapter change or BASS LAB's hit lights.**
  - If it is still under 12,288 B after the whole drop order, look for more savings (Part 1's list). If it is still under but
    >= 8,192 B, finish anyway and say so **at the top** of the install note ("not a release-candidate base: N B short").
- **Testing (D079, amended): a short smoke run.** Build after each part; the host tests named; one `tools/m18_test.py` run ONCE
  on the final package via the test-runner subagent; one screenshot per new or changed screen. No regression suites and no
  exhaustive combinations. **Exception, Part 1:** the host test that compares all 42 generated backtracks byte for byte (it is
  cheap, and it is what keeps Part 1 safe).
- **Restore point:** commit the plan and HANDOFF note, tag 5c654ee `pre-m18`, push if credentials allow.
- **Never run a device command.** End with docs/step-M18-install.md and STOP.

## PART 1 — Make room: build the built-in backtracks on the FM-1 instead of storing them
**Today:** the built-in pack (`tools/builtin_pack.py` -> `builtin_gen.h`) holds 57 files: 15 songs (7,972 B packed) and **42
backtracks (14,190 B packed, 54,428 B raw)**, plus a 3,712 B shared dictionary (bt05, blow-the-man-down, bt39). Every backtrack is
made by `tools/backtracks.py` from **one row of `tools/backtracks.tsv`** (number, name, verse numerals, chorus numerals, mode),
so the file is fully determined by about 20-25 bytes.

**The change:**
1. **A table:** a build step (like `builtin_pack.py`) turns `tools/backtracks.tsv` into a compact C table (`bt_gen.h`: per backtrack
   the number, name, the verse and chorus as packed numerals, the mode; plus the CRC-32 the store would record).
2. **A generator** (`firmware/app/btgen.c`, plain C99 with no platform calls, so it also builds on the laptop): given a row, it
   writes **exactly the bytes that `fm1song` compiles from that backtrack's folder today** into the buffer the built-in decoder
   already uses (`BUILTIN_MAX`). It is a port of only what `tools/backtracks.py` + the compiler do for `kind: backtrack`.
3. **The pack** no longer holds the backtracks; its dictionary is chosen again from the songs alone. `library.c` asks the
   generator for a built-in backtrack where it asked the decoder. The list (order, titles, numerals, categories, numbers, keys)
   is unchanged; a backtrack's `lib_item` may be derived from the table.
- **MUST:**
  - **host test `tools/btgen_test`:** for all 42 rows, the generated file is **byte-identical** to the compiled
    `songs/backtracks/<slug>` file and its CRC-32 matches. Any difference fails the build step (fix the generator, never the
    expected files);
  - the list on the unit is unchanged (the emulator lists the same 57 items in the same order);
  - CALL & RESPONSE still finds backtrack No. 20; BACKTRACK, BASS LAB and COMPING LAB open their backtracks as before;
  - a backtrack the user sent to the song store earlier still behaves as today (duplicates with built-ins: the existing rule);
  - new RAM for Part 1: 0 B, or record it (the output buffer is the existing one).
- **Measure first and record:** the image before Part 1, after the generator, after the dictionary re-pick; the generator's code
  size; the net gain. *(Planning chat's estimate, not measured: 8-12 KB net.)* If the net gain is under 4 KB, record why and
  carry on with the extra savings below.
- **Extra savings, only if needed to end >= 12,288 B** (pick the cheapest, record each): dead code and tables found while doing
  Part 1; the songs pack's dictionary size; long texts not yet in `tools/texts.txt`; then the drop order above.

## PART 2 — Fixes everywhere
1. **Unused knob turns are thrown away on every screen.** The cause of the user's note: SIMPLE SYNTH's settings screen (GLO) never
   reads K1-K4 (`synthui.c`, `SY_SET`), so the turns pile up in `plat_enc` and the main screen applies them on return (the
   **reverb really changed**, it was not only the pop-up). Every screen that does not use an encoder drains it each frame (as
   `save_input` already does) or shows the standard "not used here" pop-up where it does today. Check SIMPLE SYNTH's HELP, SET,
   MENU and SAVE screens, the info windows (GLO) and the pop-ups everywhere; record which screens had the leak.
2. **Welcome screens: only PLAY goes on.** Today any control except HOME or GLO leaves a nugget's welcome screen and does its job
   (`playground.c` pg_input, PH_HOOK; and `comp_input` for BASS LAB / COMPING LAB). From now on, on every welcome screen (all six
   nuggets, both pages of BASS LAB's): **PLAY goes on, HOME leaves, GLO opens the info; knobs, keys and other buttons do nothing**
   (knob turns drained, no pop-up).
3. **SIMPLE SYNTH's octave lights:** OCT- lit when the keys' octave is below 0, OCT+ when above, as in every other mode (the
   SYNTH light code, `synthui.c` near `plat_lights`, lacks the two `ui.oct` lines that `ui.c` has).
4. **The rhythm grid's count (BASS LAB and COMPING LAB, `comping.c` cl_grid):** the labels read **"1 e & a 2 e & a 3 e & a 4 e & a"**
   (today every beat shows "1"). Triplet patterns (12 steps): "1 . a 2 . a 3 . a 4 . a". A two-bar pattern counts 1-4 in each bar.
5. **Mode screen texts:** BACKTRACK's sub line **"Jam with a band"**; SIMPLE SYNTH's **"Synth & drums"**.

## PART 3 — THE MAJOR/MINOR GAME
1. **Answer with the octave buttons:** **OCT- = MAJOR** (left face), **OCT+ = MINOR** (right face).
   - Both octave buttons are lit while the game waits for an answer, and dark on the Incorrect screen and during the celebration.
   - In the game they do not change the keys' octave (`ui.oct` untouched).
   - **The piano keys** don't answer, make no sound and stay **dark**, except for the celebration's key sweep (as today).
   - The screen shows "OCT-" under MAJOR and "OCT+" under MINOR in place of today's outward arrows. Update the welcome text and
     the info (GLO) to match (`tools/texts.txt`).
2. **K1 = LEVEL** (moved from K3). K3 and the other unused controls show the standard pop-up. **The level does not wrap.** A
   turn past the first or last level does nothing: no pop-up, no new round. A new round starts **only when the level actually
   changes** (today every click past the end replays).
3. **Eight levels** (the user's list and names; levels 1 to 8 get harder; the name shows on screen):
   1. **CHORDS (ROOT):** a major or minor triad, block, root position, middle register, held about 2 s (today's level 1).
   2. **CHORDS (INVERSIONS):** the triad, block, in a random position (root, 1st or 2nd inversion).
   3. **BROKEN CHORDS:** the triad in root position or an inversion, played broken. Pick one pattern at random:
      - **arpeggio**: one note at a time, up or down;
      - **2 + 1**: two notes together, then the third;
      - **1 + 2**: one note, then the other two together;
      - **Alberti**: low, top, middle, top.

      About 4 notes a beat at 90 BPM; the last note or group is held.
   4. **7THS (ROOT):** MAJOR = maj7 or dominant 7; MINOR = m7. Root position, block.
   5. **7THS (INVERSIONS):** the same chords, a mix of root position and inversions, block or broken (level 3's patterns).
   6. **COLOR CHORDS:** MAJOR = 6, add9, maj9; MINOR = m6, m(add9), m9. A mix of root position and inversions, block and broken,
      with the wider voicings of M17.
   7. **SCALES:** a major or natural-minor scale (as M17).
   8. **EVERYTHING:** each round a random trick from levels 1-7, with a random register.
   - Keep M17's rules (no example twice in a row; the same answer at most 3 times in a row). **New: never the same root twice in
     a row.**
   - Host test: every chord type and pattern, in all 12 roots, stays inside the voice range M17 used, and each pattern has the
     right notes.
4. **Show the root each round:** a line **"Root: C"** on the game screen while you listen. It names the note the chord or scale is
   built on, **never major or minor** (the user's choice). Spelling: C, Db, D, Eb, E, F, F#, G, Ab, A, Bb, B. The root is already
   random each round (`pg_ex_new`); this just makes it visible.
5. **Good job names what was played.** Under "Good job!": the full name in a readable font, e.g. "C major", "A minor", "F major 7",
   "G7", "D minor 7", "Bb 6", "E minor add9", "A major 9", "C major scale", "F# minor scale". A small second line says how it was
   played when that's not plain block root position, e.g. "1st inversion", "broken", "2nd inversion, broken". (Drop order 4
   removes only the second line.)
6. **"5 in a row!"** now says **"Try a harder level (K1)"**; at EVERYTHING it says **"You've got it."** as in M17.
7. **The Good job chime** (Part 6) plays with "Good job!".

## PART 4 — THE CIRCLE OF FIFTHS
**Everywhere in the nugget:** the band plays **twice as fast as M17**. A chord lasts **2 beats** (M17: 1 bar) in every chapter that
plays chords. Chapter 4's scale plays in eighth notes (M17: quarters). The tempo (SELECT) stays as it is; only the note lengths change.

**Chapter 1 · CHORDS OF THE KEY**
- **Voice leading:** the first chord in root position in the middle register. Each next chord takes the **inversion whose notes
  move least** from the previous chord (the smallest total distance), so the chords stay together on the keys. All notes inside
  the keys that light (F3-G5). The lights show the exact keys played (as M17). Host test: all 24 keys stay inside the keys, and no
  move is larger than the root-position move would be.
- Everything else as M17 (7 chords once, then stop; ALGO mid-play starts over).

**Chapter 2 · KEY CHANGES**
- 2 beats a chord: the 4-chord progression takes 2 bars, then the jump. The same voice leading as chapter 1, also across the jump.
- **K2 (JUMP) and 0** (the user's choice):
  - with K3 on **MAJOR**, K2 skips 0: -6 ... -1, +1 ... +6;
  - with K3 on **RELATIVE MINOR** or **PARALLEL MINOR**, 0 is allowed (C -> Am, C -> Cm: the plain relative / parallel demo);
  - turning K3 to MAJOR while K2 is 0 sets K2 to +1;
  - **the default when the chapter opens is +1** (K3 MAJOR).
- **Banner (two lines, the user's words):** "K2: Change jump size" / "K3: Change jump tonality". After each jump the banner still
  names the change for 4 s as M17, then goes back to these two lines.

**Chapter 3 · RELATIVE MINOR** (reworked; no loop)
- **The progressions** (the user's choice; each ends on its own home chord):
  - major: **I-IV-V-I** (C F G C);
  - relative minor: **i-iv-v-i** (Am Dm Em Am; natural minor, so all 7 notes are shared).
- **PLAY:**
  1. The major progression plays once, 2 beats a chord. The **left margin** shows the title **"MAJOR"** and the four chords, each
     with its Roman numeral under it (C / I, F / IV, G / V, C / I). The chord sounding is highlighted.
  2. **One bar of silence:** the drums, bass and piano all stop for a bar.
  3. The relative minor progression plays once. The **right margin** shows **"MINOR"** and its four chords with numerals (Am / i,
     Dm / iv, Em / v, Am / i). The left column stays on screen, so both can be compared.
  4. **It stops.** It does not loop. PLAY plays it all again; ALGO changes the key and clears both columns (if pressed during
     playback, it starts over in the new key, as chapter 1).
- The wheel glow and the blue link between the two keys stay as M17, the glow on the ring of the side playing. The key lights
  stay as M17.
- If ALGO is on a minor key, the chapter shows that key's relative major first (left) and the minor key second (right), so the
  order is always MAJOR then MINOR.
- Update the banner and info text; the margins are about 62 px wide each (the wheel spans x 63-177). Screenshot both columns.

**Chapter 4 · SHARPS & FLATS**
- **Changing the key:** ALGO as today (all 24 keys). **K2 moves round the outer ring** (major keys only, one notch a click, wraps).
  **K3 moves round the inner ring** (minor keys only). Both step from the current wheel position (from Am, K2 +1 goes to G).
- **Banner:** "Use ALGO, K2 or K3 to change key".
- **Left:** the big count, as M17.
- **Right: a mini music staff** in place of the "same as" text:
  - five lines, a small treble clef, and the key's sharps or flats at their standard staff positions;
  - sharps F C G D A E B (F5 C5 G5 D5 A4 E5 B4); flats B E A D G C F (B4 E5 A4 D5 G4 C5 F4);
  - the font has no sharp or flat, so draw small bitmaps;
  - fit the right margin (about 62 x 117 px; 7 accidentals must fit; record the sizes).

  Remove the "same as ... major" and "no change: same notes" texts.
- **The keys show one octave of the scale only**, home note to home note (C major: C D E F G A B C, 8 keys), at the lowest home
  note inside the keys that light. The note that blinks 3 times (M17) is inside that octave. A move between relatives (no new note)
  blinks nothing.
- PLAY plays that octave up once, in eighth notes.
- Host test: the staff positions of every sharp and flat for all 24 keys; the lit octave for all 24 keys inside the keys.

## PART 5 — BASS LAB
1. **Welcome text** (`tools/texts.txt` W_BASS): remove "it plays the chord's root and walks between chords". It now reads: "The bass
   player holds the band together. Pick a progression (K1) and a bass style (K2), then LISTEN to the band's bass line and watch the
   lit key move with it." (Let texts_test check the fit; a larger font is fine if it now fits.)
2. **PLAY from the welcome screen opens the lab, stopped.** The banner says "Press PLAY to start". K1 / K2 / K3 and the other
   settings can be changed first; PLAY starts the band. **Do the same in COMPING LAB** (the same reason: choose first; planning
   chat's call, record it).
3. **The LISTEN banner:** line 1 stays (the style's line); **line 2 in a smaller font: "Turn K4 to try it yourself!"** (replaces
   "Turn K4 when ready").
4. **Boogie-woogie on every progression: the line follows the chord's quality** (the cause: boogie is a blues line built for
   dominant 7th chords; M15's "the key's own 6th and 7th" gives a major 7th over a major chord, which no longer sounds like boogie):
   - **major chord:** 1 3 5 6 b7 6 5 3 (the rock'n'roll boogie, as on BLUES);
   - **minor chord:** 1 b3 5 6 b7 6 5 b3;
   - **diminished or half-diminished chord:** root and 5th of that chord (no 6th / b7);
   - BLUES as today.

   Applies in BASS LAB (and COMPING LAB's bass, where it uses the same style). Host test: every progression in all 12 keys gives
   only those notes per chord. Expect it to sound bluesy over ballad progressions: that is what the style is.
5. **Hit lights in YOUR TURN** (a visual guide only: no score, nothing saved). Research: vault Research/2026-12-03 Hit-light timing
   tolerance.
   - **The window:** a press counts as **on time** if it lands within **+-100 ms** of a due bass note's attack. The window is capped
     at **45 % of the time to the neighbouring due note** on each side, so two windows never overlap.
   - **Timing only.** Any key counts; a wrong key is not judged in this build.
   - **Green:** the due note's box in the rhythm grid flashes green (about 150 ms, or until the next step if shorter).
   - **Red:**
     - a due note whose window closes with no press: its box flashes red;
     - a press outside every window: the box under the playhead flashes red.
   - A second press inside a window that already counted is ignored (forgiving). A held note is judged on its attack only.
   - **The clock:** judge against the time the note is **heard**: the player's tick of the audio being output, plus the render
     buffer's delay. Measure the key-scan and output delays in the emulator and record them as one constant (`HIT_OFFSET_MS`) for
     the user to tune on the unit.
   - Colours: a clear green and red, readable on the black grid, and drawn over the playhead outline.
   - Smoke test: on-time presses at +-0, +-90 ms are green; +-130 ms and a skipped note are red; a press between notes is red.

## PART 6 — CALL & RESPONSE, MAKE IT SAD, the Good job chime
1. **CALL & RESPONSE:**
   - **The welcome text** (the planning chat's proposal; the user asked for one): "The band plays a short phrase on harmonica.
     Then it's your turn: answer it on the lit keys. Copy it, change it or make up your own. Three rounds of the blues." Let
     texts_test check the fit, and shorten only if it doesn't fit (record it).
   - **The user's default sound is SYNC SCREAM** (M16 used E-SITAR). If that preset has its arpeggiator or HOLD on, they stay
     **off** here (the keys play plain notes); record what the preset holds.
   - **The response (the user's keys) 10 % louder** than today, relative to the band: raise the key sound's level by 10 %, or lower
     the band by 10 % if the keys are already at their maximum; record which.
   - The welcome screen's knob turn is fixed by Part 2.2.
2. **MAKE IT SAD:**
   - **No loop:** the song plays once and stops at its end. The banner says "Press PLAY to hear it again"; PLAY starts it from
     the top. K2's major / minor switch still works while it plays, and also while stopped, for the next play.
   - **The line under the title** (level and lights): add a thin divider under the title. Lay the line out as two labelled values,
     e.g. "LEVEL" (grey) "2" (white), then a gap, "LIGHTS" (grey) "HARMONY" (white), with even spacing and contrast. Screenshot it.
3. **The Good job chime:** a short, pleasant sound with every **"Good job!"** (the game) and every **"Great job!"** ending (the
   other nuggets).
   - The notes: celesta (GM program 9), 1-3-5-8 of a major chord, about 70 ms apart, the top note ringing about 300 ms.
   - It is built on the current key's home note (in the game, the example's root), in the octave above middle C, about 20 %
     quieter than the band.
   - It plays only after the music has stopped (the game: after the example is silenced).
   - Sent straight to EAS on a free channel; no file.
   - Drop order 1 keeps it in the game only.

## PART 7 — Docs, build, smoke test, install note
- **Docs:** controls.md and reference.md for every change, version 0.18.0; tools/texts.txt for every new or changed text; a short
  note in docs/ on the built-in backtrack generator (how to add a backtrack: edit backtracks.tsv, both paths follow).
- **Release build twice.** Record app free (MUST >= 12,288 B), RAM (MUST >= 4 KB) and CPU, and Part 1's measurements.
- **Host:** `btgen_test` (all 42, byte for byte); the game's chord types and patterns x 12 roots and the no-repeat rules; the circle's
  voice leading, K2 skip rule, staff positions and lit octave; the boogie by chord quality; texts_test.
- **`tools/m18_test.py`** (once, short):
  - Part 1: the list shows the same 57 items in order; open backtrack 1, 20 and 42 and play a bar; CALL & RESPONSE starts;
  - Part 2: SIMPLE SYNTH settings with K1-K4 turned, then GLO: no pop-up and the reverb unchanged; a knob on two welcome screens
    does nothing; the octave lights in SYNTH; the grid labels (one screenshot each lab);
  - the game: OCT- right, OCT+ wrong (Incorrect, then the replay), K1 at the last level turned further (no new round), the root
    line, the Good job name, each level once;
  - the circle: ch. 1 voice-led chords, 2 beats each; ch. 2 K2 skipping 0 with MAJOR and allowing 0 with RELATIVE; ch. 3 plays
    major, one silent bar, minor, then stops (both columns in the screenshot); ch. 4 K2 and K3 moves, the staff for one sharp key
    and one flat key, the one-octave lights;
  - BASS LAB: PLAY from the welcome stays stopped; the banner's second line; the hit lights (Part 5.5's cases); one boogie bar over
    POP 1;
  - CALL & RESPONSE: SYNC SCREAM chosen, no arp; MAKE IT SAD: stops at the end; the chime: one note-on burst after a Good job;
  - screenshots of each new or changed screen.
- **docs/step-M18-install.md:**
  - install over 0.17.0; **nothing to send** (no song or backtrack file changed);
  - rollback: the 0.17.0 package and tag `pre-m18`;
  - a by-hand checklist (one line per user note);
  - Part 1's numbers;
  - `HIT_OFFSET_MS` and how to change it;
  - **"Dropped"**: every drop, or "nothing was dropped".
- LOG; commit after each part; push if credentials allow. STOP.
