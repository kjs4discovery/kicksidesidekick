# Milestone M15: instructions. The user's M14 notes: lights that show only what plays, SIMPLE SYNTH visualizers / arp
# sync / LFO sync / drum fills, BASS LAB and COMPING LAB additions, CALL & RESPONSE and MAKE IT SAD fixes, a splash light show

From the planning chat, 2026-12-01. Scope: the user's M14 notes (vault: Brainstorms/2026-11-04 Prototype feedback, "2026-12-01
(M14)"), their answers in the planning chat, vault Decisions D079 (amended: a short smoke run), D080 and D082 (this scope). A
**try-it build** for the user only.

State at the start: 0.14.0-m14 (FM-1_84001400, commit ff654e6), **23,784 B of app space free, 5,700 B of RAM free**.

Version: **0.15.0** (`--release 0.15.0-m15`), package `build/step-M15/fm1acc-0.15.0-m15.fwsc`, identity FM-1_84001500 if the
scheme holds.

## Read this first
- **MUST / MUST NOT** are hard rules. When the code fights an idea, make the SMALLEST change that keeps it and record it in
  **docs/decisions-M15.md** (M15-01, ...).
- **MUST NOT** change:
  - the song store's flash code;
  - the USB song commands;
  - the update loader;
  - the rescue combos;
  - the factory reset;
  - the settings record's layout;
  - the preset container;
  - `band_styles.txt`;
  - firmware/vendor/ sources;
  - any song or backtrack file **except songs/oh-susanna (tempo only, Part 7)**;
  - CLAUDE.md's hardware rules.
- **REC stays unused** (D021).
- **SONG LEARN's and BACKTRACK's key lights stay as they are.** SONG LEARN already lights the exact notes in rhythm (ui.c, the
  `pi.now` path), and BACKTRACK's scale guide shows allowed notes in every octave on purpose.
- **Budget (MUST):** app free **≥ 10,240 B**, **RAM free ≥ 4 KB** (5.7 KB now: **new RAM in this milestone ≤ 1,200 B in all**),
  CPU ≤ 60 %.
  - **If over, drop in this order:** (1) RIPPLES, (2) STEREO XY, (3) the drum fills' FILL 2, (4) SMOOTH LINE.
  - Never drop a fix.
  - Record every drop in decisions-M15.md AND in the install note's "Dropped" list.
- **Testing (D079, amended): a short smoke run.**
  - Build after each part.
  - The host tests named.
  - One `tools/m15_test.py` run ONCE on the final package via the test-runner subagent: the package boots; every new or
    changed screen opens, runs about 5 s with no halt, and HOME returns; a few checks on the riskiest changes (listed in
    Part 8); one screenshot per new screen.
  - No regression suites and no exhaustive combinations. The user tests by hand.
- **Restore point:** commit the plan and HANDOFF note, tag ff654e6 `pre-m15`, and push if credentials allow.
- **Never run a device command.** End with docs/step-M15-install.md and STOP.

## PART 1 — Small things everywhere
1. **Splash light show:** while the splash screen shows, the 27 key lights play one of **5 short sequences** (about 1.5 s
   each), picked at random at every power-on (seed from a timer or the ADC noise; record which):
   1. a run up the keys and back down;
   2. both ends inward, meeting in the middle, then back out;
   3. a C major arpeggio climbing in octaves (only the chord's keys);
   4. a random sparkle, about 20 keys at random fading;
   5. a "wave", a block of 3 lit keys travelling up and down twice.

   A few hundred bytes of code: a small table and a stepper. It must not delay the boot.
2. **Mode screen:** the sub line under SIMPLE SYNTH reads **"synth & drums"**.
3. **Welcome screens (every nugget and COMPING LAB):** use the biggest font that fits the text (the Call & Response note
   asked for it; apply to all). The last line reads **"Press PLAY to continue"**.
4. **One shared ending celebration:** only the fireworks and the words **"Great job!"**. No mascot.
5. **Key pop-ups on every THEORY page** show only the key's name ("E♭", "F♯"), never "-1" / "+2".
6. **No silent controls on THEORY pages:** every knob or button with no job on a page (e.g. K1–K4 in CALL & RESPONSE) shows
   the standard "not implemented" pop-up. Check every THEORY page and list in decisions any control that was silent.

## PART 2 — THEORY key lights: only what plays, in rhythm (the user's notes on four pages)
**The cause:** the THEORY pages light keys from pitch-class masks (`keys_of(mask)` in playground.c and comping.c), so every
octave lights and the lights hold for the chord or the bar.

**The rule for every THEORY page that shows what is playing or what to play:**
- Light **only the exact key of each note sounding** (or due), using SONG LEARN's method (`key_bit(note)` of the real
  notes).
- A note outside the 27 keys (F3–G5) is folded into range **once** (the nearest octave that fits). In BASS LAB, fold into
  the octave the user's keys play with OCT (the keys start one octave down).
- The light comes on at the note-on and **goes off at the note-off**: rests are dark and the lights follow the rhythm. The
  "next" note may show dim in the last beat, as today.

**Pages:**
- **BASS LAB:** the bass note now (LISTEN) or due (YOUR TURN): one key, in rhythm (e.g. ROCK EIGHTHS flashes every
  eighth). The next note dim.
- **COMPING LAB:** the lights follow what is **audible**. A part muted with EDIT is never lit. LIGHTS BOTH / HARMONY / BASS /
  OFF as M14. The harmony shows the actual voicing's keys, in the pattern's rhythm.
- **MAKE IT SAD:** HARMONY shows the chord voicing actually playing, in its rhythm (no other octaves); MELODY and BASS
  likewise.
- **CALL & RESPONSE:** during the call, only the harmonica's note playing (exact key).
- **Scales showing *allowed* notes stay in every octave** (CALL & RESPONSE's response). There, **all allowed keys are fully
  lit** (no half-lit keys; the user found the two levels confusing).
  - Verify the set: the blues scale of the key the user chose with ALGO, i.e. 1 ♭3 4 ♭5 5 ♭7 (in C: C E♭ F G♭ G B♭).
  - A host test checks the mask for all 12 keys, including ALGO's transposition. Record what was off.

## PART 3 — SIMPLE SYNTH
1. **The ARP button cycles OFF → SYNC → FREE** (pop-up "Arp: SYNC" …; the light is on in SYNC and FREE).
   - **FREE** is today's arp.
   - **SYNC** puts every arp step on the drum sequencer's grid: steps start at the next grid step, and while the drums play
     they share its clock. With the drums off, the grid starts with the first key.
   - Saved in the preset as today's VP_ARP_ON (0 off, 1 FREE as before, 2 SYNC: an older firmware reads 2 as out of range →
     its default; record it).
2. **LFO RATE past 127:** SYNC 1 BAR, SYNC 1/2, SYNC 1/4, SYNC 1/8, SYNC 1/16 (values 128–132; the page shows the name).
   - The LFO's phase locks to the tempo clock and restarts on the bar line while the drums play.
   - 0.14 reads 128+ as out of range → its default (harmless for a rollback). Record it.
3. **No preset pop-up on the main screen:** turning PRESETS on the main screen changes the sound with no pop-up (the name
   is big already). On every other page the pop-up stays.
4. **Visualizations.** The box is **taller** (as much as fits without crowding the preset name and the hint row; record the
   size) and **on by default**.
   - **SCL cycles:** WAVEFORM → EQ → VOICES → STEREO XY → SYNTHWAVE → FIREWORKS → RIPPLES → OFF. A small label shows the
     view's name for 1 s.
   - The choice lasts until power-off (session only).
   - **RAM:** share M14's 384-sample ring (store left/right pairs if STEREO XY needs them).
   - **Budget:** all views together ≤ 1 KB of new RAM.
   - **CPU:** check the worst view with 8 voices and all FX (MUST ≤ 60 %).
   - **The views:**
     - **WAVEFORM:** M14's, in the taller box.
     - **EQ:** 10 frequency bars from the ring (a small fixed-point FFT or Goertzel bands), log-spaced, each with a peak cap
       that falls slowly.
     - **VOICES:** 8 vertical meters (one per synth voice, its envelope level), each labelled with the note it plays
       ("C4").
     - **STEREO XY:** left against right as a dotted trace (a line in mono; a cloud with chorus / phaser).
     - **SYNTHWAVE:** a striped sunset sun over a perspective grid that scrolls toward you at the tempo. The sun's glow
       follows the output level, and each note-on flashes the horizon line.
     - **FIREWORKS:** each note-on launches a burst. Its height and colour come from the note's pitch, its size from the
       level. Reuse M12's firework code, up to 4 bursts at once.
     - **RIPPLES:** each note-on drops a ring on a dark pond, its position across the box set by the pitch. The rings grow
       and fade, and drum hits nudge the surface (a 1-px shake).
5. **Drum fills and endings** (the user's backlog idea, done now).
   - **Where:** on the drum menu page (SEQ) while the drums play, **FX** = FILL 1, **SCL** = FILL 2, **ENV** = ENDING.
   - **How they play:** a fill plays for one bar starting at the next bar line, then the pattern goes on. The ending plays
     one bar from the next bar line and then the drums stop.
   - Pop-ups: "Fill 1 at the next bar", "Ending at the next bar". The hint row on that page lists them.
   - **Grouped by style family** (the planning chat's choice, to keep it small): every pattern names its family, and each
     family has FILL1, FILL2 and END.
     - Add them to docs/drum-patterns.txt as `fill FAMILY NAME BEATS STEPS` blocks, in the same notation, generated by
       jam_patterns.py.
     - The kits have no crash, so endings land on KICK + SNARE + OHH.
   - Drafts below, from common practice (a half-bar or full-bar fill; 16ths moving from snare to toms; the house snare
     roll; shuffle triplets in the Bonham style). The user edits them by ear.

   | Family | Patterns |
   |---|---|
   | ROCKPOP | ROCK1-3, POP1-3, TRAIN, MARCH |
   | DANCE | DISCO, HOUSE, TECHNO, SYNTHWAVE1-2 |
   | FUNK | FUNK1-2, HIPHOP1-2 |
   | LATIN | SALSA, BOSSA |
   | REGGAE | REGGAE |
   | SHUFFLE | SHUFFLE, BLUES |
   | BALLAD | BALLAD |
   | TRIPLE | WALTZ, 6/8 (12 steps; rewrite the 3/4 drafts for 6/8's 2 x 6 if they sound wrong, and record it) |

   ```
   fill ROCKPOP FILL1 4 16
   CHH   x.o.x.o.........
   SNARE ....x...xxxx....
   TOMHI ............xx..
   TOMLO ..............xx
   KICK  x.......x.......
   fill ROCKPOP FILL2 4 16
   SNARE xxxx........x.x.
   TOMHI ....xxxx........
   TOMLO ........xxxx....
   KICK  x.......x...x.x.
   fill ROCKPOP END 4 16
   SNARE x.x.xxxxx.......
   KICK  x.......x.......
   OHH   ........x.......
   fill DANCE FILL1 4 16
   KICK  x...x...x...x...
   SNARE ....x.x.xxxxxxxx
   OHH   ..o...o.........
   fill DANCE FILL2 4 16
   KICK  x...x...x...x...
   CLAP  ....x.......xxxx
   OHH   ..x...x...x...x.
   fill DANCE END 4 16
   KICK  x...x...x.......
   CLAP  ....x...x.......
   OHH   ........x.......
   fill FUNK FILL1 4 16
   KICK  x.....x...x.....
   SNARE ....x..g.gx.g.xx
   fill FUNK FILL2 4 16
   KICK  x.....x.........
   TOMHI ..x..x..x.x.....
   TOMLO ............x.x.
   SNARE ....x...........
   fill FUNK END 4 16
   KICK  x...............
   SNARE x...............
   OHH   x...............
   fill LATIN FILL1 4 16
   RIM   x..x..x...x..x..
   TOMLO ............x.x.
   KICK  x..xx..xx..x....
   fill LATIN FILL2 4 16
   TOMHI ..x.x.x.........
   TOMLO ..........x.x.x.
   KICK  x...............
   fill LATIN END 4 16
   RIM   x..x..x.........
   KICK  x..x..x.........
   fill REGGAE FILL1 4 16
   RIM   ........x.x.x.x.
   KICK  ........x.......
   fill REGGAE FILL2 4 16
   TOMHI ........x..x..x.
   TOMLO ..........x..x..
   KICK  ........x.......
   fill REGGAE END 4 16
   KICK  ........x.......
   RIM   ........x.......
   fill SHUFFLE FILL1 4 12
   CHH   x.ox.ox.o...
   SNARE ...x.....xxx
   KICK  x.....x.....
   fill SHUFFLE FILL2 4 12
   KICK  x..x..x..x..
   SNARE .x..x..x..x.
   TOMLO ..x..x..x..x
   fill SHUFFLE END 4 12
   SNARE x..x.xx.....
   KICK  x.....x.....
   OHH   ......x.....
   fill BALLAD FILL1 4 16
   KICK  x.......x.......
   TOMHI ............x...
   TOMLO ..............x.
   fill BALLAD FILL2 4 16
   SNARE ........x.x.x.x.
   TOMLO ..........x...x.
   KICK  x...............
   fill BALLAD END 4 16
   KICK  x...............
   OHH   x...............
   fill TRIPLE FILL1 3 12
   KICK  x...........
   SNARE ........xxxx
   fill TRIPLE FILL2 3 12
   TOMHI ....xx......
   TOMLO ......xx....
   SNARE ........x.x.
   KICK  x...........
   fill TRIPLE END 3 12
   KICK  x...........
   OHH   x...........
   ```

## PART 4 — BASS LAB
1. **Lights:** Part 2's rule.
2. **Two styles back** (from the Bass lines reference; the letter D is built since M14, V is new):
   - **PASSING NOTES** (pop, soul, gospel) · S `R-------F---D---` · M `R...F...R...D...` · B `R.F.R.F.R.F.R.D.` ·
     drums POP EIGHTHS.
     - Short: "Step into the next chord."
     - Info: "Root and 5th, then on the last beat a scale note that steps into the next chord's root. The line leans into
       each change."
   - **SMOOTH LINE** (pop, singer-songwriter) · S `V---------------` · M `V...V...V...V...` · B `V.V.V.V.V.V.V.A.` ·
     drums BALLAD.
     - New letter **V**: the chord's note (root, 3rd or 5th) **nearest the previous bass note**; the loop's first bar takes
       the root.
     - Short: "The nearest chord note."
     - Info: "Each chord takes whichever of its notes is closest to the last bass note, so the bass moves by step instead
       of jumping: C, G/B, Am, F/A. Those are slash chords: a chord with a note other than its root in the bass."
     - Host-test V on every progression (it must always be a chord tone and never jump more than a 4th, except the first
       bar).
3. **BOOGIE-WOOGIE fix** (also COMPING LAB's boogie):
   - the flat 7th (`7`) and the 6th (`S`) are **the key's own notes** (diatonic: the scale note a 6th / 7th above the
     chord's root) on every progression **except BLUES**, where they stay the dominant ♭7 and major 6th;
   - `T` stays the chord's own 3rd.
   - Reason (tell it in the info text): the ♭7 comes from the blues's dominant chords; it is not what makes boogie-woogie
     (the eight-to-the-bar walk is), and it clashes over POP, MINOR, JAZZ and 50S.
   - Host-test every bass note against its chord and key for no clash (a note outside the key and the chord gets flagged).
4. **A fifth progression, 50S** (I–vi–IV–V, backtrack 3), in BASS LAB **and** COMPING LAB: K1 = POP, 50S, MINOR, JAZZ, BLUES.

## PART 5 — COMPING LAB
1. **EDIT = PARTS: BOTH / HARMONY / BASS** (renamed from HANDS). The pop-up says "Parts: HARMONY". The info texts explain:
   "On piano: right hand = harmony, left hand = bass."
2. **The change is instant:** muting or unmuting a part happens at once, not at the next bar.
3. **Lights:** Part 2's rule (the audible parts only).
4. **50S** (Part 4.4), and the boogie fix (Part 4.3).

## PART 6 — CALL & RESPONSE
1. The welcome screen's font, as Part 1.3; "Press PLAY to continue".
2. The lights, as Part 2: the call's exact note; the response's blues scale all fully lit, verified for all 12 keys.
3. The K knobs and other unused controls show the "not implemented" pop-up (Part 1.6).
4. **Left of "CHORUS 1/3", the name of the chord playing** ("C7" or "F", as the file spells it), updated at each bar.
5. Key pop-up: the key's name only (Part 1.5).
6. The ending: Part 1.4.

## PART 7 — MAKE IT SAD
1. **K2 toggles on every detent, in either direction** (MAJOR ↔ MINOR each click; a continuous knob).
2. **Songs: only these (the user changed their mind; D082 replaces D081's "every song"):** Happy Birthday, When the Saints,
   Auld Lang Syne, Clementine, Oh! Susanna, Scarborough Fair, Amazing Grace, Michael Row the Boat Ashore, in that order, by
   slug (`happy-birthday`, `saints`, `auld-lang-syne`, `clementine`, `oh-susanna`, `scarborough-fair`, `amazing-grace`,
   `michael-row`). A missing one is skipped. The default is the first.
3. **Oh! Susanna's default tempo is 110 BPM everywhere:**
   - `songs/oh-susanna/song.yaml` tempo_bpm 125 → 110;
   - recompile it; the built-in pack picks it up;
   - update pytest's golden **for that song only**, and record it.
   - **The unit's store holds its own copy of Oh! Susanna, which wins over the built-in one:** the install note tells the
     user to re-send it (`tools/fm1song.sh send songs/oh-susanna`, printed, not run).
4. **Lights:** Part 2's rule (HARMONY = the voicing playing, in rhythm).

## PART 8 — Docs, build, smoke test, install note
- Docs: controls.md and reference.md for every change (ARP modes, LFO SYNC, visualizers, fills, PARTS, the songs list,
  version 0.15.0).
- Release build twice. Record app free (MUST ≥ 10,240 B), RAM free (MUST ≥ 4 KB) and CPU (SYNTH worst with the heaviest
  view, arp SYNC and LFO SYNC; BASS LAB and COMPING LAB BUSY with drums).
- **Host:** the light masks (CALL & RESPONSE blues scale ×12 keys); the V and boogie bass checks; jam_patterns' fills parse;
  the pytest golden for oh-susanna.
- **`tools/m15_test.py`** (once, short):
  - the boot, with the splash light show;
  - every changed THEORY page opens and runs 5 s, with one check that the lit keys are the exact notes sounding (no other
    octave) in BASS LAB, COMPING LAB, MAKE IT SAD and CALL & RESPONSE's call;
  - COMPING LAB's PARTS mute at once;
  - MAKE IT SAD's K2 toggling both ways and its 8 songs;
  - SIMPLE SYNTH: each view 3 s, ARP SYNC staying on the drum grid, LFO SYNC 1/8, one fill and the ending;
  - screenshots: each view, the drum page hint row, BASS LAB with SMOOTH LINE, CALL & RESPONSE with the chord name, one
    welcome screen.
- **docs/step-M15-install.md:** install over 0.14.0. **Re-send Oh! Susanna** (the command). Rollback: the 0.14.0 package and
  tag `pre-m15`. A by-hand checklist (one line per user note); **"Dropped"**; a note that the website's Oh! Susanna is at
  the old tempo.
- LOG; commit after each part; push if credentials allow. STOP.
