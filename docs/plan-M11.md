# Milestone M11: instructions. SYNTH bells (LFO + GLIDE, MORPH + VARY, SCALE lock, HOLD, two fixes) and a sample THEORY mode with three lessons

From the planning chat, 2026-11-30. Scope: the user's request of 2026-11-30 (vault: Brainstorms/2026-11-25 Feature ideas and
THEORY mode, Decisions D077). This is a **try-it build**: the user installs it on their own FM-1 to try the SYNTH changes and
the THEORY mode. It is NOT published (no Firmware Hub release, no website FWID change) until the user says so.

State at the start: 0.10.7-m10.4 (FM-1_84001007) is installed, tagged v0.10.7, and equals origin/main (f47d6a3).

Version: **0.11.0** (`--release 0.11.0-m11`). FW_VERSION "0.11.0-m11", FW_MILESTONE "m11". Package
`build/step-M11/fm1acc-0.11.0-m11.fwsc`; identity FM-1_84001100 if the scheme holds. Record what you get.

## Read this first

- **MUST / MUST NOT** are hard rules. Everything else is the intended design. If something turns out impossible, or
  clearly worse in the code, choose the SMALLEST change that still passes the part's checks, then record it.
- **docs/decisions-M11.md (new; you write it)**, in the same format as decisions-M10.4.md, numbered M11-01, ...
- **MUST NOT** change:
  - the song store's flash code (store.c, store.h);
  - the USB song commands;
  - the update loader;
  - the rescue combos (OCT−/OCT+ at power-on);
  - the factory reset;
  - the settings record's layout;
  - the user-preset container's layout (upreset.h UP_*);
  - the song format, the compiler's output or any song or backtrack file (pytest's goldens stay identical);
  - the built-in pack's contents;
  - firmware/vendor/;
  - the hardware safety rules in CLAUDE.md.
- **MUST NOT** change SONG LEARN or BACKTRACK behaviour, except: the mode screen gains THEORY, and SONG LEARN /
  BACKTRACK's melody sound inherits LFO and GLIDE from a preset (they are preset parameters).
- **REC stays unused** (vault D021). Do not give REC a job in any mode where it has none today.
- **MUST NOT** refactor code a part does not need. No renames of existing functions or files.
- **Budget (MUST):**
  - At the start (M10.4): 30,748 B of app space free, 8,368 B of RAM free.
  - At the end: **app space free ≥ 16 KB**, **RAM .data+.bss free ≥ 4 KB**.
  - CPU worst case **≤ 60 %** of a block: SYNTH with 8 voices, all effects, LFO, glide and the arp; THEORY with the
    heaviest kit it uses.
  - Targets: Part 1 ≤ 6 KB, Part 2 ≤ 9 KB.
  - **If over, drop in this order and record it:** (1) VARY, (2) HOLD, (3) THEORY's lesson 3 step 5, (4) SCALE
    lock. Never drop a lesson, LFO, GLIDE or MORPH without asking.
- **Testing:**
  - Build after each part, with no new warnings.
  - Run the host tests named in each part.
  - Run the trimmed run of Part 5 ONCE on the final package, via the test-runner subagent. This is the emulator run
    CLAUDE.md requires before hardware.
  - Never relax a check to pass. A stale expectation is updated to the exact new value and recorded.
- **Never run a device command.** End by writing docs/step-M11-install.md and STOP.

## PART 0 — A restore point, housekeeping, baseline
1. **Restore point (the user asked for one before any change):**
   - `git status`. The only expected changes are three PNGs that earlier emulator runs re-rendered:
     docs/step-M10.4/bt-help.png, list-footer.png and splash.png. Discard them with `git checkout --` on those three
     files.
   - Anything else uncommitted: STOP and ask.
   - `git fetch`, then check that main equals origin/main and that tag v0.10.7 points at HEAD.
   - Create the annotated tag `pre-m11` ("restore point before M11") and push it: `git push origin pre-m11`.
   - Record HEAD's sha in LOG.
   - Also record where the 0.10.7 package is (build/ path and the GitHub release): it is the firmware rollback.
2. Create docs/decisions-M11.md and docs/step-M11/. Add a LOG entry.
3. **Baseline:** app size, free space, RAM, and SYNTH's worst-case CPU on the dev build. Record them.
4. **Read-only audit, no change (vault brainstorm P1):**
   - Report the flash erase and page-write timeouts that our song store, the preset object and the settings record
     use (fm1-base's driver and any wrapper).
   - Compare them with ChoralRoot 0.32's (sector erase 2 s, page write 50 ms) for the slower 0xB36014 / UC25HQ80 chip.
   - Write the result in decisions-M11.md. Do NOT change any flash code in M11.

## PART 1 — SYNTH: two fixes and five bells
**Rule for this part:** every bell is one button or one page, with a name a beginner understands. The main screen does
not change.

1. **Fix the chorus at CHORUS DEPTH ≥ 90** (vsynth.c chorus_tap).
   - The bug: the tap delay `154*256 + tri*220*depth/64` goes below zero at the LFO's low end. The unsigned position
     then reads the far end of the ring.
   - The fix: scale the sweep so DEPTH 127 stays inside the base delay (at least 1 sample), and keep DEPTH ≤ 64
     bit-identical to today.
   - Record which stock presets have DEPTH ≥ 90 (their sound changes; that is the fix).
2. **New preset parameters in the record's spare bytes. VS_REC_VERSION stays 1.**
   - Today the record is 64 B: version, engine, a 12-byte name, VP_N = 37 values, then 13 pad bytes.
   - Add VP_LFO_RATE, VP_LFO_DEPTH, VP_LFO_DEST and VP_GLIDE after VP_ARP_ON (VP_N 41; pad 9).
   - **0 MUST mean "off / today's sound"** for each one: LFO_DEPTH 0 = no LFO, GLIDE 0 = none, DEST 0 = PITCH,
     RATE 0 is a valid slow rate.
   - So every stock preset, every saved user preset (its pad bytes are 0) and every BACKTRACK / SONG LEARN melody
     sound plays exactly as before, and 0.10.7 reading a record saved by 0.11.0 just ignores the extra bytes. The
     rollback stays safe.
   - Check vsynth_record's copy-length logic still does this, and test it (Part 5).
   - Stock presets: the new values are all 0 (no stock sound changes in M11).
3. **LFO + GLIDE page** (new page PG_LFO, titled "LFO + GLIDE - <PRESET NAME>" like the other edit pages):
   - **K1 RATE** (about 0.1–10 Hz, triangle).
   - **K2 DEPTH** (0 = off; PITCH: up to ±1 semitone at 127; FILTER: up to about ±2 octaves of cutoff).
   - **K3 TARGET** (PITCH / FILTER / BOTH).
   - **K4 GLIDE** (0 = off, up to about 1 s; the new note's pitch slides from the last note played, using the voice's
     existing pitch_cur → pitch16 path).
   - **The LFO button** opens this page from the main screen or any page. Its light is on when DEPTH > 0.
   - The page is also in the EDIT / ALGO page cycle, after ARP.
   - The ANALOG engine's own PWM LFO (SOUND B: LFO RATE / PWM) stays as it is.
   - SAVE saves the new values like any other.
4. **MORPH page** (new page PG_MORPH, last in the page cycle):
   - **"A"** = the sound as it was when the page was entered (a RAM copy).
   - **K1 B:** a second preset from the preset list, limited to presets with **the same engine** as A (ANALOG and PHASE
     parameters mean different things). If there are none, the page says "NO PRESET WITH THE SAME ENGINE".
   - **K2 AMOUNT** 0–127: 0 = A exactly (bit-identical), 127 = B. Numeric parameters are interpolated. Named / switch
     parameters (SHOW_NAMES values, VP_FTYPE, VP_ARP_ON, ARP pattern and rate, LFO TARGET) take B's value from 64.
   - **K3 VARY** 0–127: how far a variation may go.
   - **K4 NEW:** each detent makes a new variation of the current mix. Each numeric parameter gets a random offset of
     up to ±(VARY/127 × 25 %) of its range, from a small deterministic PRNG.
   - VARY **never** changes LEVEL, FUZZ, CRUSH, the engine or the name, and never raises any FX mix by more than 16.
   - The result is the RAM sound, just like editing. Leaving the page keeps it. SAVE saves it as usual (the user names
     it). Nothing is written without SAVE.
5. **SCALE lock on SCL** (SYNTH only):
   - **The SCL button cycles:** OFF → MAJOR → MINOR → MAJ PENTA → MIN PENTA → BLUES → OFF.
   - The pop-up reads "Scale lock / C MAJOR" with a small line "(press a key to set the root)". While that pop-up is
     open, the next key pressed sets the root and is not played.
   - **When on:** a key outside the scale plays the nearest scale note below it, and the arpeggiator gets the snapped
     notes. The FM-1's key lights mark the scale. Reuse BACKTRACK's scale-mask and light code by calling it or by
     moving it to a shared function; do not copy it.
   - The SCL light is on while the lock is on. Not saved: OFF each time SYNTH is entered.
6. **HOLD** (latch), as a SYNTH setting on the GLO / settings screen ("HOLD: OFF / ON"). Session only: NOT in the
   settings record.
   - When on: released keys keep sounding. The next key-down after all keys are up starts a new held chord.
   - The arpeggiator latches the same way.
   - Turning HOLD off, HOME and leaving SYNTH release everything.
7. **Voice-steal click: measure, then fix only if needed.**
   - In vsynth_test, measure the largest sample-to-sample jump when an 8-voice pad is forced to steal, against a
     normal note-on.
   - If the steal's jump is more than 2× the normal one, make the smallest change that removes it (e.g. a 3–5 ms
     fade-in of the retriggered voice, or resetting its envelope from the current level). Otherwise record "no
     change".
   - SYNTH's own voices only; EAS is untouched.
8. **Help and hints:**
   - SYNTH's help table: replace the row "LFO SCL REC / not yet" with "LFO / lfo + glide" and "SCL / scale lock". REC
     is not listed.
   - The bottom hint row mentions MORPH on the last page.
   - Fix the two overlapping help rows noted in the vault on 2026-11-14 if they still overlap.
9. Build. Run upreset_test and vsynth_test (LEVELS=1). Record the size delta (target ≤ 6 KB).

## PART 2 — THEORY: a fourth mode with three lessons
**Idea (vault brainstorm, from the 12-bar blues page):** show first, then tell. The band plays; one thing changes at
a time; a short caption names what you are hearing; the FM-1's key lights show it on keys you can press. THEORY is a
thin lesson layer **on the BACKTRACK engine**. It sets BACKTRACK's progression, style, complexity, key, tempo,
structure and scale guide, and it does not change how BACKTRACK switches or plays.

1. **Mode screen:** four items, in this order: SONG LEARN, BACKTRACK, THEORY, SYNTH. The cursor still starts on SONG
   LEARN, the screen still asks at every power-on (D030), and the mascot and title still fit. HOME's rules are as in
   the other modes (a tap goes up a level; from the lesson list it goes to the mode screen; held 2 s from anywhere
   goes to the mode screen).
2. **Files:** new firmware/app/lesson.c / lesson.h (GPL SPDX line).
   - The lessons are a **const table in the firmware** for this sample. Design its fields so a lesson could later
     become a file in the song store; don't build that.
   - BACKTRACK gets only the small setter / getter functions THEORY needs (e.g. bt_lesson_apply(...)). Its
     behaviour and its tests stay unchanged.
3. **Lesson list screen:** "THEORY", the three lesson names with their step counts, and SELECT to choose / PLAY or
   SELECT press to open.
4. **Step screen** (240 × 240):
   - **Top line:** the lesson name and the step ("3/5").
   - **Chord grid:** one cell per bar of the progression (4 bars = one row, 8 = two rows, 12 = three rows). Each cell
     shows the Roman numeral and the chord name ("V7 / G7"). The bar playing is boxed.
   - **Knob row:** only the knobs this step enables, each with its current value's name.
   - **Caption:** at most 3 lines, in a size and colour that is easy to read. If a caption does not fit, shorten the
     words but keep the meaning, and record the new text.
   - The value pop-ups work as in BACKTRACK.
5. **Controls:**
   - **SELECT turn:** previous / next step. A new step applies its settings, at BACKTRACK's boundaries.
   - **PLAY:** start / stop, with the count-in as in BACKTRACK.
   - **K1 PROGRESSION:** only from the step's allowed list, shown by name.
   - **K2 STYLE:** only from the step's allowed list.
   - **K3 COMPLEXITY:** SIMPLE / MEDIUM / BUSY.
   - **K4 KEY LIGHTS:** OFF / SCALE / CHORD TONES. SCALE is the scale guide's PENTATONIC setting, so a blues
     backtrack shows the BLUES SCALE.
   - A knob the step does not enable does nothing; it shows the "not in this step" pop-up, reusing the "not
     implemented" pop-up style.
   - **Your part:** the melody layer is muted. The keys play the stock preset E-PIANO at 4 voices, as in BACKTRACK.
   - **Fixed per lesson:** the key (C major / A minor as the files are), the tempo, LOOP structure and the STUDIO kit.
6. **One new interaction, the WAIT step:**
   - **The stop:** at the end of bar N of the loop, the band stops and holds. Let the last chord ring out under the
     release, or as the player does at a pause.
   - **The lights:** the keys of one pitch class light, and the caption asks for it.
   - **The right key:** the band resumes from bar 1 **with no count-in** (D055's count-in-after-pause must not fire
     here; use an internal resume or a flag, and record which).
   - **Another key:** it plays but doesn't resume.
   - **No key for 8 s:** the band resumes anyway, and the caption says "That was the home note: C" (the right name).
   - **After the resume:** the caption changes to the step's "after" line.
7. **The lessons.**
   - Progression numbers are tools/backtracks.tsv's.
   - Grid names assume the files' key (C major / A minor).
   - Captions are the meaning to keep. Lines are separated by " / ".
   - Sources for the content are in the vault: Research/2026-11-30 THEORY lesson topics.

   **Lesson 1 — HOME AND AWAY** (5 steps; 96 BPM; style POP; lights CHORD TONES unless a step says otherwise)
   1. LISTEN · prog 7 FOLK (I IV I V) · K3 · "Three chords: C, F and G. / C feels like home: / the music rests there."
   2. LISTEN · prog 7 · K3, K4 · "Watch the lit keys: / each chord lights / its own three notes."
   3. WAIT at the end of bar 4 (G) for **C** · "It stops on G and hangs. / Press the lit C / to bring it home." ·
      after: "Home! G pulls to C: / the V chord wants / to go to I."
   4. LISTEN · prog 30 PLAGAL (IV iv I I) · K4 · "F to C goes home too: / the 'amen' ending. Pop / uses it as much as G-C."
   5. TRY · K1 from {7 FOLK, 28 COUNTRY 8} · K2 from {POP, BALLAD, COUNTRY} · K4 · "K1: end on G or on C. / Which one sounds finished?"

   **Lesson 2 — SAME CHORDS, NEW HOME** (5 steps; 100 BPM; style POP; lights SCALE unless a step says otherwise)
   1. LISTEN · prog 1 POP 1 (C G Am F) · "C G Am F: the most used / pop progression. / It starts at home, on C."
   2. LISTEN · prog 2 POP 2 (Am F C G) · K4 · "The same four chords, / starting on Am. / Does it sound sadder?"
   3. LISTEN · prog 15 MINOR POP (A minor: Am F C G) · K4 · "Now home is A. / Look: the lit keys are / the same as for C!"
      (C major pentatonic and A minor pentatonic are the same five notes. Check that the scale guide lights the same
      keys for prog 1 and prog 15 and record it. If it doesn't, keep the step and change the caption to say which
      notes differ.)
   4. WAIT · prog 15 · at the end of bar 4 (G) for **A** · "It stops on G. / Press the lit A: / home is A now." ·
      after: "Same chords as POP 1, / but your ear now / hears A as home."
   5. TRY · K1 from {1 POP 1, 15 MINOR POP} · K2 from {POP, BALLAD, ROCK} · K4 · "Play the lit keys over / both. Same notes, /
      a different home."

   **Lesson 3 — THE 12-BAR BLUES** (5 steps; 92 BPM; style SHUFFLE; the grid is 3 × 4)
   1. LISTEN · prog 20 12-BAR BLUES · lights OFF · "12 bars, 3 chords: / C7, F7 and G7. / Watch the box move."
   2. LISTEN · prog 20 · K3 · lights OFF · "Turn K3: the bass and / drums get busier. / The chords stay the same."
   3. TRY · prog 20 · lights SCALE (the blues scale) · K4 · "The lit keys: the blues / scale. Play any of them: / none sound wrong."
      If the key lights can show a second colour or brightness, mark the blue notes (♭3, ♭5, ♭7) differently from
      the other scale notes and add "Blue notes: E♭ G♭ B♭" as the caption's last line. If they can't, skip that and
      record it.
   4. TRY · prog 20 · lights CHORD TONES · K4 · "Now only this chord's / notes light. Land on one / as the chord changes."
   5. TRY · K1 from {20 12-BAR BLUES, 21 12-BAR QUICK, 22 MINOR BLUES} · K2 from {SHUFFLE, ROCK} · K3, K4 ·
      "K1: other blues forms. / K2: swing or straight. / Keep playing the lit keys."

   Use the progression names the firmware shows on screen. The chord names in the captions (e.g. "C7, F7 and G7")
   MUST match the chords the backtrack file really plays; if prog 20 plays triads, write "C, F and G" and record it.
   Before writing step 2's caption, check the SHUFFLE tiers in
   tools/band_styles.txt: the caption MUST describe what the tiers really do (record the wording).
8. **Help:** a THEORY help screen (the knob map, SELECT = steps, PLAY, HOME), in the style of BACKTRACK's.
9. Build. Record the size delta (target ≤ 9 KB).

## PART 3 — Docs
- docs/controls.md: an "M11" section (SYNTH: the LFO + GLIDE page, MORPH page, SCL, HOLD; THEORY: the screens and
  controls).
- docs/reference.md: THEORY, the new SYNTH controls, and the version line "for firmware 0.11.0".
- README.md: one line that there is a THEORY mode (beta).

## PART 4 — Build
- Make the release build twice, with the same sha. Record:
  - app size and free space (MUST ≥ 16 KB);
  - RAM (MUST ≥ 4 KB free);
  - SYNTH's worst-case CPU and THEORY's worst-case CPU (MUST ≤ 60 %).

## PART 5 — The trimmed test run (once, on the final package, via the test-runner subagent)
Ask the subagent for its usual summary (under 30 lines). Times go to build/step-M11/times.txt. Run two lanes, each with
its own --out folder.

**Lane A (host):**
- pytest tools/fm1song: the goldens must be identical (no song changed).
- `songs/make_songs.py` changes no file.
- store_test and builtin_test (unchanged code, as a guard).
- **upreset_test, new cases:**
  - an M10 record (pad bytes 0) loads with the four new values 0;
  - a record with the new values set, read with VP_N = 37 (0.10.7's view), loads its first 37 values and ignores the
    rest.
- **vsynth_test LEVELS=1, plus new cases:**
  - every stock preset with CHORUS DEPTH < 90 renders bit-identical to M10.4 (all four new values 0);
  - LFO PITCH at depth 127 moves the pitch by about ±1 semitone; FILTER moves the cutoff;
  - GLIDE reaches the new note within its time;
  - MORPH at 0 is bit-identical to A, and at 127 equals B's parameter values;
  - VARY never changes LEVEL, FUZZ, CRUSH, the engine or the name, and the peak of 50 random variations of every stock
    preset stays ≤ the loudest stock preset's peak + 1 dB;
  - SCALE lock maps all 12 pitch classes as specified for each scale;
  - the steal-click measurement of Part 1.7.

**Lane B (emulator): a new `tools/m11_test.py`** (the structure of m104_test.py), short runs only:
- **m11p1, the mode screen:** four items; each mode opens and HOME returns; the cursor starts on SONG LEARN.
- **m11p2, SYNTH:**
  - the LFO button opens the LFO page and its light follows DEPTH;
  - glide, SCALE lock (pop-up, root by key press, lights on), MORPH (A, B, AMOUNT, NEW) and HOLD each run 5 s with
    no halt;
  - worst-case CPU (8 voices, all FX, LFO BOTH, glide, arp) ≤ 60 %;
  - SAVE a morphed sound with LFO and glide set to U01; after a restart of the emulator it loads with the same values.
- **m11p3, THEORY:**
  - each lesson opens and plays 6 s per step through every step, with no halt;
  - K1 / K2 only change within the step's lists;
  - each WAIT step: the right key resumes from bar 1 with no count-in; a wrong key doesn't resume; no key resumes
    after 8 s with the "home note" caption;
  - worst-case CPU ≤ 60 %.
- **m11p4, rollback:** with the flash left by m11p2 (U01 saved by 0.11.0), boot the **0.10.7 package**: it boots, U01
  is in the list and plays, and nothing halts. This is the user's way back.
- **m11p5:** one screenshot each (ppm2png) to docs/step-M11/: the mode screen, the LFO + GLIDE page, the MORPH page,
  the SCALE lock pop-up, the THEORY lesson list, and one step screen of each lesson (lesson 3 showing the 3 × 4
  grid). Read them, record what you see, and fix any overlap or text that doesn't fit before finishing.
- **Regressions, trimmed:** m5 --only store,flash,boot; m104 --only m104p1,m104p3,m104p4; and from m10 / m101 the
  group that saves and reloads a user preset (pick it and name it in LOG).

**Not run, and why (write it in LOG):** m51, m6–m9, every-song play-throughs (no song, store or USB change); song_fuzz
(the parser is unchanged).

A stale expectation: fix it to the exact new value and re-run only that group. A real failure: fix it, then re-run
only the failed group (plus the host test for the code changed). Record each re-run.

## PART 6 — Install note, then STOP
- docs/step-M11-install.md:
  - Install over **0.10.7**. Nothing to send.
  - Saved presets and settings stay. Pop-ups are ON again after the update, as after every update.
  - Pre-flight as M10.4's, with P4b being this run's result.
- **Rollback, written out:**
  - the 0.10.7 package's path and its sha256, and the install command for it (printed, not run);
  - saved presets survive the rollback (m11p4), with LFO / glide ignored by 0.10.7;
  - the code's restore point is tag `pre-m11`.
- **A by-hand checklist** for the user:
  - one line per SYNTH change (chorus at high DEPTH, LFO, GLIDE, MORPH, VARY, SCALE lock, HOLD, the steal click);
  - for each THEORY lesson: does each caption match what you hear, does the WAIT step feel right, can you read the
    grid and captions;
  - one line asking which lesson topics to add next.
- **Say plainly:** this build is for trying out, not for the Hub or the website.
- LOG; commit after each part; push main and the M11 commits to origin when the run passes (do not tag a release).
  STOP.
