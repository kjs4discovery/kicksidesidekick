# Milestone M17 (v0.17.0): instructions. The user's M16 notes: songs install from any mode, THE MAJOR/MINOR GAME's levels,
# THE CIRCLE OF FIFTHS reworked into chapters, COMPING LAB lights, SIMPLE SYNTH's drum strip

From the planning chat, 2026-12-02. Scope: the user's M16 notes (vault: Brainstorms/2026-11-04 Prototype feedback, "2026-12-02
(M16)"), their answers in the planning chat, vault Decisions D079 (amended: short smoke run), D080 (amended: trial floor 8 KB) and
D084 (this scope). A **try-it build** for the user only.

State at the start: 0.16.0 (commit adcb5ec), **12,372 B of app space free, 4,884 B of RAM free**.

Version **0.17.0** (`--release 0.17.0`), package `build/step-M17/fm1acc-0.17.0.fwsc`, identity FM-1_84001700 if the scheme holds.

## Read this first
- **MUST / MUST NOT** are hard rules. When the code fights an idea, make the SMALLEST change that keeps it and record it in
  **docs/decisions-M17.md** (M17-01, ...).
- **MUST NOT** change:
  - the song store's flash code (store.c, store.h);
  - the USB song commands' bytes and replies (Part 1 changes only *when* they're accepted);
  - the update loader;
  - the rescue combos;
  - the factory reset;
  - the settings record's layout (a new setting is session-only unless it fits a spare byte; record which);
  - the preset container;
  - `band_styles.txt`;
  - any song or backtrack file;
  - firmware/vendor/ sources;
  - CLAUDE.md's hardware rules.
- **REC stays unused** (D021).
- **Budget (MUST, D080 amended):** app free **≥ 8,192 B**, RAM free ≥ 4 KB (new RAM ≤ 600 B), CPU ≤ 60 %.
  - If over, drop in this order and record it: (1) COLOUR CHORDS' m(add9) and maj9 (keep 6 / m6), (2) CIRCLE chapter 4's PLAY
    scale. Never drop a fix or a chapter.
- **Testing (D079, amended): a short smoke run.** Build after each part; the host tests named; one `tools/m17_test.py` run
  ONCE on the final package via the test-runner subagent; one screenshot per new screen. No regression suites and no
  exhaustive combinations. **Exception, Part 1:** a song send (and a delete) from **every** mode and the mode screen, because
  this is the area of M5's crash.
- **Restore point:** commit the plan and HANDOFF note, tag adcb5ec `pre-m17`, and push if credentials allow.
- **Never run a device command.** End with docs/step-M17-install.md and STOP.

## PART 1 — Install songs from any mode
- **The cause:** `sc_send` (library.c) answers SR_SYNTH whenever `vsynth_active()`, because vsynth's delay and reverb lines live
  in the song buffer. vsynth is on in SIMPLE SYNTH, BACKTRACK, every THEORY page (the keys) and, since M14, the mode screen
  (PARKER keys).
- **The fix:**
  - When a SEND, DELETE, WIPE or FACTORY command arrives in any mode (including the mode screen), the UI first stops what's
    playing: the player stopped, `vsynth_all_off`, `vsynth_stop`, SONG LEARN's melody synth off (`lm_off`), the audio muted
    for the moment.
  - It shows a "Receiving songs…" screen, then runs the command exactly as today.
  - When the transfer ends (or fails), it goes to the **mode screen** (a clean start; record it if returning to the previous
    mode's first screen is simpler and as safe).
  - LIST works in any mode with no screen change.
  - The SR_SYNTH reply stays in the protocol but is no longer sent in normal use; record when it still can be.
- **MUST:**
  - nothing else in the transfer path changes (store.c untouched; watchdog feeding as today);
  - no audio interrupt touches the song buffer while it is reused (wait for the render that may be running, as `vsynth_stop`
    says);
  - the emulator test sends one song and deletes one from each of: the mode screen, SONG LEARN (playing), BACKTRACK (playing),
    SIMPLE SYNTH (drums and arp on), and each THEORY page (playing). Each one completes, the song lists correctly afterwards,
    and nothing halts.

## PART 2 — Lights and small fixes
1. **COMPING LAB, LIGHTS BOTH:** the harmony keys are **fully bright**, not the dull level. The split stays: bass on the lowest
   12 keys, harmony on the upper 15.
2. **Struck vs held (COMPING LAB, and BASS LAB and MAKE IT SAD where the same light code is used):**
   - a note or chord **held** in the pattern (`-` after the hit) lights **full** for its whole length;
   - one **struck and not held** lights **full at its attack** (about 120 ms, or the step's length if shorter) and then
     **half bright** until its next attack or until the part moves on.

   So the user sees *when* to press, and *which keys* in between. Record the timings.
3. **Re-press gap:** when the same key is struck again while lit, its light goes **dark about 80 ms before the new attack** and
   back on at the attack (the lights already run 100 ms ahead). Today's gap is one frame, too quick to see.
   - Apply it on every THEORY page and in SONG LEARN's play screen if it has the same one-frame blink (check and record).
   - The gap scales down at fast tempos so it is never more than half the time between the two attacks.
4. **SIMPLE SYNTH:**
   - the **drums no longer affect SYNTHWAVE** (remove the kick flash); no top view reacts to drums;
   - a new setting **"DRUM STRIP: ON / OFF"** (default ON) on SIMPLE SYNTH's settings screen (GLO). OFF keeps the whole box for
     the chosen view even while the drums play.

## PART 3 — THE MAJOR/MINOR GAME
1. **Its own screens:**
   - **"Incorrect, please try again"** is a full screen of its own (about 2 s; no fireworks), then the same example plays
     again.
   - "Good job!" stays the celebration (fireworks).
2. **Never the same example twice in a row:** the same root + quality + chord type + trick is never repeated back to back (and
   the same answer at most 3 times in a row, as M16).
3. **5 in a row:** after 5 right answers in a row, "Good job!" adds a line: **"5 in a row! Try a harder level (K3)"**. At MIX
   it reads **"5 in a row! You've got it."**. A wrong answer resets the count.
4. **Levels (K3), replacing M16's EASY / MEDIUM / HARD (no song level):**
   1. **CHORDS:** a major or minor triad, block, root position, middle register, held about 2 s.
   2. **BROKEN CHORDS:** the triad as single notes, about 4 a beat at 90 BPM, going up or down at random, starting from a
      random chord note (root, 3rd or 5th), over about 1½ octaves.
   3. **SEVENTHS:** MAJOR = maj7 or dominant 7; MINOR = m7. Block or broken at random, in a random inversion.
   4. **COLOUR CHORDS:** MAJOR = 6, add9, maj9; MINOR = m6, m(add9), m9. Wider voicings (spread across about 2 octaves).
   5. **SCALES:** a major or natural-minor scale, one octave up, or up and back down, at about 4 notes a beat.
   6. **MIX:** each round picks a random trick from levels 1–5, with a random key, register and inversion.
   - The level's name shows on screen. The welcome text says the levels get harder from 1 to 6.
   - The examples are sent straight to EAS on the game's own channel (as M16), with no song files.
   - Every chord type's notes are host-tested in all 12 keys.

## PART 4 — THE CIRCLE OF FIFTHS, reworked into chapters (replaces M16's four moves; RIDE IT HOME is removed)
- **Look:** an **outline circle around the wheel**, and one around the inner ring. Labels as M16 (no ♯ ♭ in the font).
- **K1 = CHAPTER** (1–4; the pop-up names it). **ALGO = key, through all 24 keys in wheel order, each major then its relative
  minor:** C, Am, G, Em, D, Bm, A, F#m, E, C#m, B, G#m, F#, Ebm, Db, Bbm, Ab, Fm, Eb, Cm, Bb, Gm, F, Dm, and around again.
  - The glow sits on the outer ring for a major key and the inner ring for a minor one.
  - PRESETS = your sound, SELECT = tempo, SEQ = drums, GLO = the chapter's info window, PLAY, HOME. Unused controls show the
    standard pop-up.
- **The banner** (DO THIS) always names what to do in this chapter, including which knob does what.

**Chapter 1 · CHORDS OF THE KEY** (the chapter the page opens on)
- **PLAY** plays the key's 7 chords **once**, in order, about 1 bar each (piano, block):
  - major: I ii iii IV V vi vii°;
  - minor (natural): i ii° III iv v VI VII.

  Each chord lights its exact keys, and its spot on the wheel lights with a Roman numeral beside it. The diminished chord isn't
  on the wheel: it shows in a small box ("B dim") under it.
- After the seventh chord it stops. PLAY plays them again.
- **ALGO during playback starts over in the new key.**
- **Banner:** "PLAY: hear the 7 chords of the key · ALGO: change key".
- **Info:** "Every key has 7 chords built from its own notes. On the circle, its main chords sit side by side: the key, its two
  neighbours, and the minor chords inside them. Only the diminished chord sits off the wheel."

**Chapter 2 · KEY CHANGES** (M16's NEAR AND FAR, reworked)
- **The loop:** the band plays a simple 4-bar progression (I–IV–V–I in the current key; the minor form i–iv–V–i for a minor
  key), then **jumps** and plays it again in the new key, and so on.
- **K2 = JUMP:** −6 … +6 notches (minus = counter-clockwise; 0 = no jump).
- **K3 = LAND ON:** MAJOR (the major key K2 notches away) / RELATIVE MINOR (that key's inner-ring minor) / PARALLEL MINOR
  (the minor key on the same home note).
- **The wheel** draws an arrow from the old key to the new one at each jump. The banner names the change ("C → G: 1 notch,
  smooth" / "C → F#: 6 notches, far away" / "C → Am: relative minor" / "C → Cm: parallel minor").
- **Banner:** "K2: jump size (− = back) · K3: major or minor".
- **Info:** "Moving one notch keeps almost every note, so it sounds smooth; the far side of the wheel shares few notes and
  sounds bold. The relative minor uses the same notes as its major; the parallel minor keeps the home note but changes three
  notes."

**Chapter 3 · RELATIVE MINOR** (listen only, the user's choice)
- **The wheel:** a line links the current major key on the outer ring to its relative minor on the inner ring (if ALGO is on a
  minor key, its relative major).
- **The keys:** the 7 shared notes light (every octave: allowed notes), and the current section's home note is brighter.
- **PLAY alternates 4 bars in the major key** (I–V–vi–IV) **with 4 bars in its relative minor** (i–VI–III–VII), looping.
  The home note flashes on each section's first beat, and the glow moves between the two rings.
- **Banner:** "C major and A minor: the same 7 notes, a different home" (with the current names).
- **Info:** "Every major key has a relative minor three notes down (C major and A minor). They use exactly the same notes; what
  changes is which note feels like home."

**Chapter 4 · SHARPS & FLATS**
- **The count:** turning ALGO shows the key and a big count of its sharps or flats, listing them in order ("2 SHARPS: F# C#",
  "3 FLATS: Bb Eb Ab"). A minor key adds "same as Eb major".
- **The keys:** the scale lights, and **the sharp or flat that was just added (or removed) blinks 3 times**.
  - Clockwise adds a sharp or removes a flat; counter-clockwise adds a flat or removes a sharp.
  - Moving between a major key and its relative minor changes nothing: say "no change: same notes".
- **PLAY** plays the scale up once.
- **Banner:** "ALGO: turn the circle and watch the sharps and flats".
- **Info:** "Each step clockwise adds one sharp, and each step counter-clockwise adds one flat. That's why the circle is the
  map of key signatures."
- **Host test:** the sharps and flats for all 24 keys, and the blinking note for every ALGO step.

## PART 5 — Docs, build, smoke test, install note
- **Docs:** controls.md and reference.md for every change, version 0.17.0; texts.txt for every new text.
- **Release build twice.** Record app free (MUST ≥ 8,192 B), RAM (MUST ≥ 4 KB) and CPU.
- **Host:** the game's chord types ×12 keys and the no-repeat rule; the circle's 24-key order, sharps and flats, and relative /
  parallel targets; texts_test.
- **`tools/m17_test.py`** (once, short):
  - Part 1's send and delete from every mode (MUST);
  - the game: one right, one wrong (the Incorrect screen, then the replay), 5 right in a row (the line), and each level once;
  - the circle: each chapter (ch. 1 plays 7 chords and stops; ALGO mid-play restarts; ch. 2 a −3 jump and a parallel-minor
    landing; ch. 3 one major / minor swap; ch. 4 one sharp added with the blink);
  - COMPING LAB: the BOTH lights full, struck vs held levels, the re-press gap;
  - SIMPLE SYNTH: DRUM STRIP OFF, and SYNTHWAVE ignoring the drums;
  - screenshots of each new screen.
- **docs/step-M17-install.md:** install over 0.16.0 (or install it while any mode is open, now that it works), nothing to send.
  Rollback: the 0.16.0 package and tag `pre-m17`. A by-hand checklist (one line per user note) and **"Dropped"**.
- LOG; commit after each part; push if credentials allow. STOP.

## PART 4b — Splash light shows: only five, and a new sparkle (added by the planning chat, 2026-12-02 16:30)
Do this before Part 5's build. If you read it after the build, do it in a small extra commit and rebuild.
- **Keep only these 5 sequences**, picked at random as today: (1) up then down, (2) down then up, (3) **SPARKLE (new
  behaviour, below)**, (4) two lights from the middle out to the ends and back to meet, (5) both ends inward, then out.
  Remove the chase, the rain, the C-chord climb and the wave (code and table). `SPLASH_SEQS` 5.
- **The new SPARKLE.** Keys fade in and out at random across the keyboard. The number lit at once **ramps up to about half
  the keys** (13–14 of the 27), then **everything fades out together** to end.
  - **"Fade" with the hardware's levels:** the key lights have off, dim, middle and bright, with no smooth fade (M15-02). So a
    fade in is off → dim → middle → bright (about 70 ms a step), and a fade out the reverse.
  - **Timing:** keys start at random moments (the shared PRNG), so the count of lit keys grows over the first ~2/3 of the
    show, each key holding bright for a random 150–400 ms and fading out before it may start again. Keep the count at or
    under 14.
  - **The ending:** every lit key steps down together (bright → middle → dim → off) and the show ends dark.
  - **Length:** the sparkle may run about 2.0 s (the others stay about 1.5 s); it must still end well before the splash's 4 s
    and never delay the boot.
- **Test:** the smoke run boots once with the sparkle forced (a test hook is fine) and checks that the most keys lit at once
  is 12–14 and that all are off at the end. One sequence of each of the other four in the log is enough.
