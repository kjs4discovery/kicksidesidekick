# Milestone M16 (v0.16.0): instructions. Make room again, then the user's M15 notes, THE CIRCLE OF FIFTHS and THE
# MAJOR/MINOR GAME

From the planning chat, 2026-12-02. Scope: the user's M15 notes (vault: Brainstorms/2026-11-04 Prototype feedback, "2026-12-02
(M15)"), their answers in the planning chat, vault Decisions D079 (amended: short smoke run), D080 and D083 (this scope). A
**try-it build** for the user only.

State at the start: 0.15.0-m15 (commit 98e4525), **18,104 B of app space free, 5,188 B of RAM free**.

**Version: 0.16.0, no milestone suffix any more** (the user's choice). FW_VERSION "0.16.0" (the milestone stays in LOG and
in FW_MILESTONE if the code needs it), `--release 0.16.0`, package `build/step-M16/fm1acc-0.16.0.fwsc`, identity
FM-1_84001600 if the scheme holds. A second try build of the same round would be 0.16.1.

## Read this first
- **MUST / MUST NOT** are hard rules. When the code fights an idea, make the SMALLEST change that keeps it and record it in
  **docs/decisions-M16.md** (M16-01, ...).
- **MUST NOT** change:
  - the song store's flash code;
  - the USB song commands;
  - the update loader;
  - the rescue combos;
  - the factory reset;
  - the settings record's layout;
  - the preset container;
  - `band_styles.txt`;
  - any song or backtrack file;
  - firmware/vendor/ sources;
  - CLAUDE.md's hardware rules.
- **REC stays unused** (D021).
- **Order = priority:** Part 1 (making room) comes before any feature.
- **Budget (MUST):** app free **≥ 10,240 B**, RAM free **≥ 4 KB** (new RAM ≤ 800 B in all), CPU ≤ 60 %.
  - **If short after Part 1, drop in this order:**
    1. Synthwave's Easter eggs (Part 4.3);
    2. the splash sequences beyond the first five (Part 2.1);
    3. THE CIRCLE OF FIFTHS' move 4 NEAR AND FAR;
    4. THE MAJOR/MINOR GAME's HARD level.
  - **Never drop** a fix, THE CIRCLE OF FIFTHS' moves 1–3, or the game's EASY and MEDIUM levels.
  - Record every drop in decisions AND in the install note's "Dropped" list.
- **Testing (D079, amended): a short smoke run.** Build after each part; the host tests named; one `tools/m16_test.py` run
  ONCE on the final package via the test-runner subagent (boot; every new or changed screen opens and runs about 5 s; the
  checks in Part 8; one screenshot per new screen). No regression suites and no exhaustive combinations.
- **Restore point:** commit the plan and HANDOFF note, tag 98e4525 `pre-m16`, and push if credentials allow.
- **Never run a device command.** End with docs/step-M16-install.md and STOP.

## PART 1 — Make room, second pass (before any feature)
1. **Function-level size settings in the files that must stay -O2** (synth.c, vsynth.c, player.c): everything not on the
   audio interrupt's path (setters, UI helpers, preset handling, stats) gets `optimize("Os")`. Keep the render, the voices and
   the player's tick fast, and measure the CPU.
2. **More text compressed:** every help screen, hint row and long pop-up string that is not already in `tools/texts.txt` moves
   there (M14's decoder). Merge duplicate strings across ui.c, playground.c and comping.c.
3. **Tables:** pack the drum patterns, fills and comping tables tighter if a smaller encoding (e.g. 2 bits a step) is
   simple. Remove dead code left from M11–M15 (e.g. scale-lock remnants, M12's removed parts).
4. Measure and record each saving. The rest of the plan is sized against the result.

## PART 2 — Fixes everywhere
1. **Random source + splash light shows.**
   - M15 seeds from the time since power-on, which is nearly the same at every start on the unit, so the user sees nearly
     the same show.
   - Seed one shared PRNG from things that really vary: a few words of RAM left uninitialised at power-up (a `.noinit` buffer,
     hashed) and the low bits of an analog input read a few times (the MASTER pot or a battery ADC). Record what was used, and
     log the first 5 seeds of 5 emulator boots (the emulator may be deterministic; say so).
   - The splash, CALL & RESPONSE's riffs, THE MAJOR/MINOR GAME and the fireworks use this PRNG.
   - **Splash sequences, 9** (one at random each power-on, about 1.5 s, never delaying the boot):
     1. up then down;
     2. down then up;
     3. random sparkle across the key-bed;
     4. two lights from the middle out to the ends, then back to meet in the middle;
     5. both ends inward, then out;
     6. a chase (3 lit keys running up, then down);
     7. "rain" (short runs falling from the top at random);
     8. the C chord climbing in octaves;
     9. the wave (a block of 3 travelling up and back).
2. **"Press PLAY to go on" becomes "Press PLAY to continue" on every screen** (playground.c had two left). SONG LEARN and
   BACKTRACK's hint "PLAY go on" (resume from pause) becomes **"PLAY resume"**. Grep the whole firmware and texts.txt for "go
   on" and record each change.
3. **Orange banners (the DO THIS bars):** 3 px less tall everywhere, the text re-centred, the space gained added between the
   banner and the content below.
4. **Lights fit, never fold twice (the user's octave-bounce report):**
   - **BASS LAB:** whenever the key, progression, style or level changes, choose **one octave offset for the user's keys AND
     the lights together**, so the whole loop's bass line (every note of the current level) lies on the 27 keys (F3–G5,
     shifted by OCT). A bass loop spans at most about 1½ octaves, so it always fits. Then no note folds, and the lit key is
     exactly the key that plays that pitch. The user's OCT± still works, and the lights follow it.
   - **Everywhere a note might still fold:** if two consecutive notes would light the same key, it **stays lit through
     both** (no double flash); a key never flashes for a note that doesn't play. Check BASS LAB (every style), COMPING LAB
     and MAKE IT SAD, and record what changed.
5. **The fuzz** (SIMPLE SYNTH; it also affects the melody sound elsewhere):
   - **The pop:** the level normalisation (`fz_norm` from two 12 ms envelope followers) lags at attack 0, so a note's first
     milliseconds come out over-boosted. Replace it with a fast-attack / slow-release follower (or a limiter), and keep
     `fz_norm` from jumping at a note start from silence. Measure the peak in the first 5 ms against the steady state, before
     and after (vsynth_test).
   - **"Not fuzzy":**
     - a high-pass (about 150 Hz) before the clipper;
     - harder, asymmetric clipping (e.g. a hard knee with a different threshold for positive and negative) and more gain at
       high FUZZ;
     - a brighter tone filter after (about 5 kHz at low FUZZ, darker as FUZZ rises).
   - Keep FUZZ 0 bit-identical. Check E-GUITAR, EDS and POTATO in the emulator's audio and record how they changed. The
     user judges by ear.

## PART 3 — Small THEORY changes
1. **MAKE IT SAD:**
   - on the main screen, no pop-up when K2 switches MAJOR / MINOR (the screen's own text is big enough; other screens keep
     their pop-ups);
   - **the switch is immediate**, not at the next bar. Notes already sounding keep their pitch until their note-off (no hung
     notes); new notes use the new mode.
2. **CALL & RESPONSE:**
   - the user's sound defaults to **E-SITAR**;
   - the landing page's font one size bigger;
   - **12 riffs, picked at random:** for each chorus pick A and B (A ≠ B, avoiding riffs already used in this run when
     possible); calls 1 and 2 of the chorus play A, call 3 plays B (the blues AAB habit). A new run gets a new draw.
   - **Riffs** (semitones above the key's home note at step: the 12-step swung grid, a bar each; "-" holds to the end; R1–R4
     as M14; R5–R12 new, original, from the blues scale with an occasional major 3rd or 6th):
     - R5  `0:7 2:10 3:12 6:10 9:7 | 0:5 3:3 6:0 -`
     - R6  `0:0 2:0 3:3 6:0 9:3 11:5 | 0:6 2:5 3:3 6:0 -`
     - R7  `3:12 5:12 6:10 9:12 | 0:10 3:7 6:5 9:7 -`
     - R8  `0:-2 3:0 6:3 9:5 | 0:7 6:0 -`
     - R9  `0:3 1:4 3:7 5:9 6:10 | 0:9 2:7 3:4 6:0 -`
     - R10 `0:12 3:12 5:10 6:12 9:15 | 0:12 3:10 6:7 -`
     - R11 `0:5 3:6 6:7 9:10 | 0:12 6:7 -`
     - R12 `0:7 3:5 5:3 6:0 9:3 | 0:0 -`
3. **COMPING LAB:**
   - **LIGHTS BOTH = a split keyboard:** the bass on the lowest 12 keys (F3–E4) and the harmony on the upper 15 (F4–G5),
     like a pianist's left and right hands, each folded into its own zone only. HARMONY and BASS alone use the whole keyboard.
     The info text says so.
   - The banner "SEQ adds drums" only shows while the drums are off.
   - The welcome screen's text is tightened so its font can be one size bigger.
4. **BASS LAB:**
   - remove the stray "R" on the LISTEN screen (find what draws it and record what it was);
   - **a fuller welcome text** (in texts.txt; fit it at the biggest font that works, over two screens if needed):
     > BASS LAB. The bass player holds the band together: it plays the chord's root and walks between chords. Pick a
     > progression (K1) and a bass style (K2), then LISTEN to the band's bass line and watch the lit key move with it. When
     > you're ready, turn K4 to YOUR TURN: the band's bass goes quiet and the lit key shows the note to play, in time. K3
     > makes the line simpler or busier; GLO tells you about the style. Press PLAY to continue.

## PART 4 — SIMPLE SYNTH views
1. **Remove RIPPLES** (no replacement). The cycle is WAVEFORM → EQ → VOICES → STEREO XY → SYNTHWAVE → FIREWORKS → OFF.
2. **VOICES:** 6 meters, filling **left to right** (the oldest sounding voice on the left), showing the 6 most recent voices.
   The synth keeps its 8 voices; only the display changes.
3. **SYNTHWAVE, more going on:**
   - each note-on sends a **coloured line from the horizon toward the viewer** as one of the grid's lines (its colour from the
     note's pitch class, a 12-colour wheel);
   - **chords raise a mountain silhouette** on the horizon: its height follows the number of notes held, and it settles when
     they're released;
   - **playing faster** (notes a second) speeds the grid up and brings out a few twinkling stars;
   - **with the drums on**, each kick flashes the grid;
   - **Easter eggs** (all our own drawings, no film or brand references):
     - a **shooting star** after a fast run up an octave or more;
     - after **2 minutes** of playing, a small original wireframe sports car drives up the grid;
     - after **5 minutes**, palm-tree silhouettes roll past the road's sides;
     - now and then (at random, at most once every 3 minutes), the **KickSide mascot surfs** across the grid.
   - **Budget:** small shapes, no images except the mascot (already in the firmware); ≤ 300 B of RAM.
4. **FIREWORKS:** the bursts land at more random positions (the PRNG of Part 2.1), avoiding the box's edges.
5. **Drums on = a split box:** while the drums play, the box splits.
   - **Top:** the chosen view, shorter.
   - **Bottom:** a **drum strip**, one lane per instrument the current pattern uses (only those; up to 8), each flashing on
     its hits, with a moving step playhead.
   - With the view OFF and the drums on, only the drum strip shows. Drums off: the whole box is the view again.

## PART 5 — THE CIRCLE OF FIFTHS (new nugget, group HARMONY)
- **Welcome:** "The 12 keys on one wheel. Neighbours share almost every note, and that explains key signatures, the chords in
  a key, and why music pulls toward home. Press PLAY to continue."
- **Screen:**
  - **The wheel:** 12 major keys outside, clockwise from the top: C G D A E B F# Db Ab Eb Bb F (the font has no ♯ ♭). Their
    relative minors are on an inner ring (a e b f# c# g# eb bb f c g d).
  - The current key glows. A pointer marks the chord playing.
  - The DO THIS banner; the settings line (move · key · tempo); the controls bar.
  - The current key and its neighbours are drawn bigger than the rest.
- **Controls:**
  - **ALGO** = the key (turns the wheel; changes land at the next bar);
  - **K2** = MOVE (1–4 below); **K3** = the move's option; **K4** = LIGHTS (SCALE / CHORD / OFF);
  - PRESETS = your sound; SELECT = tempo; SEQ = drums (on by default); GLO = the move's info window; PLAY; HOME.
  - Unused controls show the standard pop-up.
- **The band:** BACKTRACK's engine, style POP (MEDIUM), the progression per move, in the wheel's key.
- **Lights:** M15's rule. SCALE shows the key's scale in every octave (allowed notes); CHORD shows the chord playing's exact
  keys in rhythm.
- **The four moves:**
  1. **ONE NOTE CHANGES** (backtrack 7 FOLK, I–IV–I–V).
     - Each ALGO click moves the key one notch.
     - The one scale note that changed **flashes** for 2 s (the old scale vs the new: clockwise adds a sharp, e.g. F → F#;
       counter-clockwise adds a flat).
     - The banner names it: "One note changed: F → F#".
     - K3: none (show the pop-up).
     - Info: "Neighbouring keys share 6 of their 7 notes. Each step clockwise raises one note (a new sharp); each step
       counter-clockwise lowers one (a new flat). That's where key signatures come from."
  2. **YOUR CHORDS ARE NEIGHBOURS.**
     - The slice lights: the key, its two neighbours (IV and V), and the three inner minors under them (vi, ii, iii).
     - **K3** picks the loop: I–IV–V–I (backtrack 7), I–V–vi–IV (backtrack 1) or ii–V–I (backtrack 23). The pointer jumps
       to each chord as it plays.
     - Info: "A key's six main chords sit side by side: the key, the keys either side of it, and the three minor chords
       inside them. Almost every song in a key uses only these."
  3. **RIDE IT HOME.**
     - Backtrack 25 CIRCLE, **bars 3–8 only** (iii vi ii V I I, e.g. Em Am Dm G C C), looped. Each step goes one notch
       counter-clockwise.
     - **The wait:** before each of bars 4–7 the band stops at the bar's end and **waits for the user to press the next
       chord's root** (any octave).
       - Right: the band goes on from that bar, with no count-in (M11's internal resume), and the pointer moves.
       - Wrong: the note plays and the band keeps waiting.
       - **K3 HINTS ON / OFF:** ON lights the right root at once; OFF lights it after 4 s.
     - Reaching I ends the round: the celebration (fireworks + "Great job!"), then it loops for another go.
     - Info: "Going down a 5th, one notch counter-clockwise, is the strongest pull in music. Each chord here wants the
       next, all the way home."
  4. **NEAR AND FAR.**
     - Backtrack 7, and **every 4 bars the key jumps K3 notches clockwise** (K3 1–6).
     - The wheel draws an arrow from the old key to the new. The banner names it ("1 notch: smooth", "6 notches: far
       away"), and the scale lights follow.
     - Info: "Moving to a neighbouring key sounds smooth because almost every note stays. The far side of the wheel shares
       few notes, so that change sounds bold, even jarring."

## PART 6 — THE MAJOR/MINOR GAME (new nugget, group HARMONY)
- **Welcome:** "Can you hear major from minor? The band plays a short example. Press a key on the left half for MAJOR, or on
  the right half for MINOR. Press PLAY to continue."
- **Rounds:**
  - A random key (12) and a random mode (major / minor), from Part 2.1's PRNG; avoid the same answer 4 times in a row.
  - The example plays at once. **PLAY replays it** any time.
- **Answering:**
  - The **left half of the keys (F3–E4, 12 keys) = MAJOR**, lit at the middle level; the **right half (F4–G5, 15 keys) =
    MINOR**, lit at the middle level.
  - The screen shows big "◀ MAJOR" and "MINOR ▶" labels (draw the arrows if the font lacks them), and a simple happy / sad
    face over each half.
  - **The answer keys make no sound.**
- **Right:** fireworks and **"Good job!"** (the shared celebration with this text), then the next round after about 3 s.
- **Wrong:** the message **"Incorrect, please try again"** (about 2 s, no fireworks), then the same example plays again.
- **No score** (the playground's rule).
- **K3 LEVEL:**
  - **EASY:** one triad held about 2 s (piano, root position, middle register).
  - **MEDIUM:** a short progression, I–IV–V–I against i–iv–V–i (the minor V kept major so it resolves), about 4 s.
  - **HARD:** the first 4 bars of a random song from MAKE IT SAD's eight, in its own mode or flipped with M12's remap, so the
    answer is the mode it plays in.
- **Sending the notes:** EASY and MEDIUM may send their notes straight to EAS on a channel of their own (as CALL &
  RESPONSE's harmonica does), with no song file needed. HARD uses the player.
- **Controls:** K3 level; PRESETS, SELECT and the K1/K2/K4 knobs show the standard pop-up (unused here); PLAY replay; GLO
  info; HOME.
- **Info:** "Major usually sounds bright or happy, minor darker or sad. The difference is mostly one note: the chord's middle
  note (the 3rd) is one key lower in minor."

## PART 7 — Docs
- controls.md and reference.md: every change, the two nuggets, version 0.16.0. texts.txt: every new text.

## PART 8 — Build, smoke test, install note
- **Release build twice, the same sha.** Record app free (MUST ≥ 10,240 B), RAM (MUST ≥ 4 KB) and CPU (SIMPLE SYNTH
  SYNTHWAVE + drums split + 8 voices + FX; THE CIRCLE OF FIFTHS POP MEDIUM).
- **Host:** texts_test; the PRNG (distinct seeds from distinct inputs); the fuzz's first-5-ms peak before / after and FUZZ 0
  identical; the BASS LAB octave fit (every style × level × progression × key fits the 27 keys); the one-note-change table for
  the 12 keys.
- **`tools/m16_test.py`** (once, short):
  - boot (log the splash sequence picked);
  - every changed screen opens and runs about 5 s;
  - THE CIRCLE OF FIFTHS: each move; one wait answered right and one wrong; ALGO's one-note flash;
  - THE MAJOR/MINOR GAME: one right answer (fireworks + "Good job!"), one wrong answer ("Incorrect, please try again" and
    the example replays), each level once;
  - MAKE IT SAD's instant switch with no pop-up;
  - COMPING LAB's split lights;
  - BASS LAB OCTAVE BOUNCE in a key that used to fold (no double flash);
  - SIMPLE SYNTH's split box with the drums;
  - screenshots of each new screen.
- **docs/step-M16-install.md:**
  - install over 0.15.0, nothing to send;
  - rollback: the 0.15.0 package and tag `pre-m16`;
  - a by-hand checklist, one line per user note;
  - **"Dropped"**.
- LOG; commit after each part; push if credentials allow. STOP.
