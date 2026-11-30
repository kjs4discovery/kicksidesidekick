# Milestone M12: instructions. THEORY PLAYGROUND: three playful, interactive nuggets replace M11's THEORY lessons

From the planning chat, 2026-11-30. Scope: the user tried M11 (0.11.0-m11) and found THEORY's design and lessons dull.
The new set came out of a Q&A with the user (vault: Brainstorms/2026-11-30 THEORY Playground, Decisions D078). This is a
**try-it build**: not for the Firmware Hub or the website.

State at the start: 0.11.0-m11 (FM-1_84001100) is installed. M11's SYNTH work (LFO + GLIDE, MORPH + VARY, SCALE lock,
HOLD, the chorus fix) **stays as it is**.

Version: **0.12.0** (`--release 0.12.0-m12`). FW_VERSION "0.12.0-m12", FW_MILESTONE "m12". Package
`build/step-M12/fm1acc-0.12.0-m12.fwsc`; identity FM-1_84001200 if the scheme holds.

## Read this first

- **MUST / MUST NOT** are hard rules. Everything else is the intended design. If something is impossible, or clearly
  worse in the code, choose the SMALLEST change that keeps the nugget's idea, then record it.
- **docs/decisions-M12.md (new; you write it)**, numbered M12-01, ...
- **MUST NOT** change:
  - the song store's flash code;
  - the USB song commands;
  - the update loader;
  - the rescue combos;
  - the factory reset;
  - the settings record's layout;
  - the preset record and container;
  - the song format, compiler output or any song or backtrack file (pytest goldens identical);
  - the built-in pack;
  - firmware/vendor/;
  - SYNTH's behaviour;
  - SONG LEARN's and BACKTRACK's behaviour (THEORY PLAYGROUND may call into the player and BACKTRACK, but those
    modes must behave exactly as in M11);
  - the hardware safety rules in CLAUDE.md.
- **REC stays unused** (vault D021).
- **Restore point first (Part 0):**
  - commit any planning files (this plan, the HANDOFF note), then tag the M11 commit (b07d70f, or HEAD if it equals
    it) `pre-m12`;
  - push main and the tag if credentials allow; if they don't, record it and carry on (the user pushes).
- **Budget (MUST):**
  - M11 left 16,812 B of app space (MUST 16,384: a 428 B margin) and 7,808 B of RAM.
  - **M11's THEORY code is removed and the new mode is built in the space it frees.** At the end, **app space free
    ≥ 16,384 B** and **RAM free ≥ 4 KB**. CPU worst case ≤ 60 %.
  - **If over, drop in this order and record it:** (1) the fireworks, (2) the key-light sweep, (3) the HOOK screens'
    second line. Never drop a nugget without asking.
- **Testing:**
  - Build after each part, with no new warnings.
  - Host tests as named.
  - The trimmed run of Part 5 ONCE on the final package, via the test-runner subagent.
  - Never relax a check. Stale expectations are updated to exact new values and recorded.
- **Never run a device command.** End with docs/step-M12-install.md and STOP.

## The idea (the user's choices, 2026-11-30)
- **Each lesson is a "nugget":** 60–90 s, **interactive** (you play or turn something with a goal), **playful with no
  scores** (nothing counts or grades you; misses cost nothing), **one big visual** per nugget, and short words only.
- **Flow of every nugget:**
  1. **HOOK** screen: a question as the title, one hint line, and "PLAY to start".
  2. **DO:** the goal shown as the big visual filling up.
  3. **AHA:** the celebration (below) and a one-line reveal.
  4. **PLAY WITH IT:** the loop goes on, free, until PLAY stops or HOME leaves.
- **Celebration (the AHA), the same for every nugget:**
  - the KickSide **mascot** (reuse the mode screen's art and drawing function; no new image) pops up with the
    one-line aha;
  - **randomized fireworks** behind it (a few procedural bursts of pixel particles, about 2 s, random positions and
    colours from a small PRNG; no images);
  - a **key-light sweep** across the 27 keys (left to right and back, about 1 s).
  - The music keeps playing. After about 3 s the screen returns to the nugget's visual.
- **Mode name: THEORY PLAYGROUND** (the user's choice). On the mode screen use one row if it fits the 20 px row, else
  "THEORY" with a small "playground" sub line (record which). Inside the mode the list's title is "THEORY PLAYGROUND".
- **Clear instructions on screen (the user's MUST, 2026-11-30):** at every moment it MUST be obvious what to do and
  what the options are, without the manual.
  - **HOOK screen:** the question, then "What you'll do:" in one line, then the controls that work in this nugget
    (e.g. "K1 song · K2 major/minor · PLAY start"), then "PLAY to start".
  - **DO and PLAY WITH IT screens:** two fixed bars, always visible and never covered by the visual (the celebration
    may cover them for its ~3 s only):
    - a **DO THIS bar** at the top, in large, high-contrast text: the action right now, in plain words that change
      with the state (e.g. "Play the lit key on beat 1", then "Chords joined! Keep going", then "Full band! Keep
      playing or try a new rhythm");
    - a **controls bar** at the bottom: every control that does something in this nugget, and nothing else (e.g.
      "K1 SONG · K2 MAJOR/MINOR · PLAY stop · SELECT restart · HOME back").
  - The knobs' value pop-ups show the option names (e.g. "Song: HAPPY BIRTHDAY", "Mood: MINOR").
  - Text sizes: the DO THIS bar at least the size of BACKTRACK's pop-up value text; nothing smaller than the existing
    help text.
  - If a line doesn't fit, shorten the words, never the font below that size, and record it.
  - Part 5's screenshots MUST show both bars legible in every state of every nugget. Read them and fix them before
    finishing.
- **No step lists, no chord grid, no knob row.** One screen per nugget. SELECT is unused on a nugget except that its
  press restarts the nugget from its HOOK.

## PART 0 — Restore point, housekeeping, baseline
- The tag `pre-m12` as above. Create docs/decisions-M12.md and docs/step-M12/. Add a LOG entry.
- Baseline: app, RAM, CPU on the dev build (record them).

## PART 1 — Remove M11's THEORY lessons
- Remove M11's lesson table, its step screen, the WAIT machinery and the knob-per-step logic: lesson.c / lesson.h,
  theory.c, and tools/lesson_test.sh unless reused.
- Keep anything the new mode can reuse: the mode-screen row, V_TLIST's slot (view numbers must not shift), the
  save / restore of BACKTRACK's choices on entering and leaving, and the "not implemented" pop-up.
- Build. Record the space freed.

## PART 2 — THEORY PLAYGROUND: the frame and the celebration
- **Files:** new firmware/app/playground.c (+ .h if needed; GPL SPDX).
- **List screen:** "THEORY PLAYGROUND", then the three nuggets by their HOOK titles. SELECT to choose, PLAY or a
  SELECT press to open. HOME goes to the mode screen.
- **Nugget frame:**
  - HOOK → DO → AHA → PLAY WITH IT, as above.
  - **Controls:** PLAY starts / stops (count-in as the settings say); HOME goes back to the list (held 2 s: the mode
    screen); GLO opens a one-screen help for that nugget; SELECT press restarts it.
  - Unused buttons and knobs show the "not implemented" pop-up, as today.
  - The keys play a sound chosen per nugget (below), on vsynth with 4 voices, as in BACKTRACK.
- **The celebration** (mascot + fireworks + key sweep), as one function every nugget calls.
- **Host test (playground_test):** the pure logic of each nugget's goal counter and the hit-window check, driven with
  synthetic beat times and key events.

## PART 3 — The three nuggets

### Nugget 1 — "BE THE BASS PLAYER"
- **HOOK:** "What does the bass do?" / "Play the lit key on beat 1."
- **Music:** SONG LEARN's song **four-chords** (the "Four Chord Tune", in G, 100 BPM: one chord a bar; verse
  G Em C D, chorus C D G Em) at the song's tempo, as a loop. The bass layer is muted: **you are the bass**.
  - The keys play a bass sound: the stock preset nearest a bass (record the choice; GM fingered bass on the EAS keys
    channel if that is simpler).
  - OCT− / OCT+ work as usual, so the user can play low.
- **Lights:** the **root of the current chord** bright (from 100 ms before the bar, as BACKTRACK leads). In the last
  beat of a bar, the next root dim.
- **The goal: the band builds up.**
  - It starts with **drums only** (harmony and melody muted).
  - A "good hit" = the root's pitch class (any octave) within **±150 ms of beat 1** of a bar.
  - After **4 good hits** the chords (harmony) join; after **4 more** the melody joins. That is the full band, with
    you on bass.
  - Misses do nothing; no hint text beyond the lit key.
- **Big visual:** a stack of three blocks, bottom to top: DRUMS (lit from the start), CHORDS and MELODY. Each block
  fills with 4 pips, one per good hit, and "switches on" (fills with colour) when its layer joins. A small pulse on
  beat 1 shows when to play.
- **DO THIS bar:** "Play the lit key on beat 1", then "Chords joined! Keep going", then "Melody joined! You're the
  bass". **Controls bar:** "OCT-/OCT+ octave · PLAY stop · SELECT restart · HOME back".
- **AHA** (when MELODY joins): "The bass is the floor / the whole band stands on."
- **PLAY WITH IT:** the full band minus the bass loops; you keep playing.

### Nugget 2 — "MAKE IT SAD"
- **HOOK:** "Can two notes make a song sad?" / "Switch a song between major and minor."
- **Music:** a SONG LEARN song, picked with **K1: HAPPY BIRTHDAY / SAINTS / OH! SUSANNA** (the song's own tempo;
  every layer on). The keys play E-PIANO; the user may play along.
- **Each song plays in its original key** (Happy Birthday G, Saints F, Oh! Susanna D). Nothing is transposed: the
  point is to hear the **same song switch between major and minor**.
- **K2 MOOD: MAJOR / MINOR** (a two-way switch; the user's request). MINOR lowers the song key's **3rd and 6th** by a
  semitone on every pitched layer (melody, harmony, bass; never drums). That is harmonic minor: the V chord stays
  major, so the minor version still resolves strongly.
  - In G: B→B♭, E→E♭. In F: A→A♭, D→D♭. In D: F♯→F, B→B♭.
- **How:**
  - A pitch-class remap in the player's note path, next to the transpose (player.c, the "note as sent" function),
    relative to the song's key_root. It is active only in THEORY PLAYGROUND, so SONG LEARN and BACKTRACK are
    bit-identical.
  - The change takes effect **at the next bar**.
  - **MUST: no hung notes:** a note-off uses the same pitch its note-on used (latch the remap per note, or release
    the sounding notes at the switch; record which).
  - If a song isn't in a major key, skip it in K1's list and record it.
- **Lights:** the notes that move. MAJOR lights the 3rd and 6th (e.g. B and E) bright; MINOR lights their lowered
  versions (B♭ and E♭) bright. Every octave on the keys.
- **Big visual:** a **face** drawn with primitives (circle, eyes, a mouth curve): a smile for MAJOR, a frown for
  MINOR, easing over about 300 ms. Big labels "MAJOR" / "MINOR" beside it. Under the face, one line names the notes
  that moved, in the song's key, e.g. Happy Birthday in MINOR: "B → B♭ · E → E♭".
- **The goal:** switch to MINOR, listen at least 4 bars, and switch back to MAJOR (any song).
- **AHA:** "Minor is just a few notes / moved down one key."
- **PLAY WITH IT:** K1 and K2 stay live.
- **DO THIS bar:** "Turn K2 to MINOR and listen", then "Now back to MAJOR. Hear it?", then "K1: try another song".
- **Check by ear in the emulator's audio** (record what you hear): Happy Birthday in MINOR should sound like the
  well-known "minor Happy Birthday" (a minor tonic, a major V).

### Nugget 3 — "FILL THE GAP"
- **HOOK:** "How does the blues talk?" / "Fill the silence with lit keys."
- **Music:** BACKTRACK's progression **20 12-BAR BLUES**, style **SHUFFLE**, complexity MEDIUM, about 92 BPM, as a
  loop. **Stop-time:** in every even bar (2, 4, 6, 8, 10, 12) the whole band is silent on beats 3–4 (no new notes;
  cut the drums' and sounding notes' tails at the gap's start), then comes back on the next bar's beat 1.
  - Implement this in THEORY PLAYGROUND's use of the player only (a gap mask), so BACKTRACK is unchanged.
  - The keys play E-GUITAR (stock preset) if it suits the blues, else E-PIANO (record it).
- **Lights:**
  - **In a gap:** the C blues scale bright, with the blue notes (E♭, G♭, B♭) at their own brightness, as M11
    did with bright / middle.
  - **Outside a gap:** all dim. A one-beat "get ready" flash before each gap.
- **Big visual:** two speech bubbles, BAND (left) and YOU (right).
  - The BAND bubble pulses while the band plays.
  - In a gap the YOU bubble opens, and each note you play adds a spark inside it (a blue note's spark is blue).
  - A gap with at least one note counts as **filled**: a row of 4 small dots under the bubbles fills, one per
    filled gap.
- **The goal:** 4 filled gaps (no grading).
- **DO THIS bar:** "Listen..." while the band plays, then "YOUR TURN: play lit keys!" (flashing) in each gap; after
  the goal, "Keep answering the band". **Controls bar:** "OCT-/OCT+ octave · PLAY stop · SELECT restart · HOME back".
- **AHA:** "That's call and response: / the heart of the blues."
- **PLAY WITH IT:** the stop-time loop goes on.

## PART 4 — Docs and build
- docs/controls.md: an "M12" section. docs/reference.md: THEORY PLAYGROUND, with the version line "for firmware
  0.12.0". README.md: the mode's name.
- Release build twice, with the same sha. Record app free (MUST ≥ 16,384 B), RAM (MUST ≥ 4 KB) and CPU (MUST
  ≤ 60 %; nugget 1 with the full band, nugget 3 with SHUFFLE MEDIUM and the celebration running).

## PART 5 — The trimmed test run (once, on the final package, via the test-runner subagent)

**Lane A (host):**
- pytest tools/fm1song: the goldens must be identical.
- make_songs changes no file.
- store_test, builtin_test, upreset_test and vsynth_test LEVELS=1 (guards).
- playground_test.
- A host check of the mood remap: for each of the three songs, every pitch class maps as specified in MAJOR and
  MINOR, and drums never change.

**Lane B (emulator): `tools/m12_test.py`:**
- **m12p1:** the mode screen shows THEORY PLAYGROUND; the list shows the three nuggets; each opens, plays 6 s and
  HOME returns.
- **m12p2, BASS:**
  - scripted root presses on beat 1: harmony joins after 4, melody after 8, the celebration runs;
  - presses 300 ms late don't count;
  - the bass layer stays muted throughout.
- **m12p3, SAD:**
  - MAJOR and MINOR on each song: the notes sent match the remap (from the player's stats or a MIDI log);
  - drums unchanged;
  - no hung notes after 10 random K2 turns (all notes off within 1 s of PLAY stop);
  - the goal and the celebration run.
- **m12p4, GAP:**
  - in the gaps, no band note-ons on beats 3–4 of even bars;
  - scripted presses in 4 gaps fill the 4 dots and the celebration runs;
  - presses outside gaps play but count for nothing.
- **m12p5, regressions:**
  - SONG LEARN plays four-chords bit-identically to M11 (the remap off); BACKTRACK prog 20 SHUFFLE likewise;
  - m104 --only m104p1,m104p3,m104p4; m11 --only m11p2 (SYNTH);
  - the rollback check: 0.11.0's package boots on 0.12.0's flash.
- **m12p6:** screenshots (ppm2png) to docs/step-M12/: the mode screen, the list, each HOOK, each DO visual mid-goal,
  and the celebration (with fireworks) for one nugget. Read them, fix any overlap, and record what you see.

**Not run, and why (write it in LOG):** m51, m5–m10's full suites and every-song play-throughs (no store, song or USB
change).

## PART 6 — Install note, then STOP
- docs/step-M12-install.md:
  - Install over 0.11.0. Nothing to send.
  - Presets and settings stay. Pop-ups are ON after the update.
  - Rollback: the 0.11.0 package and the 0.10.7 package (paths, sha256, commands printed, not run), and the tag
    `pre-m12`.
- **A by-hand checklist for each nugget:**
  - Is it fun? Is the goal clear without reading? Does the celebration feel good or too long?
  - BASS: does the ±150 ms window feel fair with the FM-1's keys?
  - SAD: is the major / minor difference clear on each song?
  - GAP: are the gaps long enough at 92 BPM?
- One line asking which nugget ideas to add next (the vault keeps the list).
- LOG; commit after each part; push if credentials allow. STOP.
