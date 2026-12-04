# Version 1.0.1: instructions. The release candidate: the user's M18 notes (THE CIRCLE OF FIFTHS), out of beta, the FULL test
# suite and a UI audit

From the planning chat, 2026-12-03. Scope: the user's M18 notes (vault: Brainstorms/2026-11-04 Prototype feedback, "2026-12-03
(M18)"), their answers in the planning chat, vault Decisions D079 (the full suite before publishing), D080 (amended: the floor is
12 KB) and D086 (this scope). **This is a release candidate**, not a try-it build. Milestone letters end here: files are named
for the version (plan-1.0.1.md, decisions-1.0.1.md, step-1.0.1-install.md).

State at the start: 0.18.0 (commit ec41501), **19,880 B of app space free, 4,520 B of RAM free**. The user ran the push for main
and `pre-m18`. On the unit, the user accepted: BASS LAB's hit lights (HIT_OFFSET_MS stays 15), the Good job chime.

Version **1.0.1** (`--release 1.0.1`), package `build/1.0.1/fm1acc-1.0.1.fwsc`. Identity: follow the scheme. If 1.0.1 does
not map cleanly, choose the identity, make sure installing over 0.18.0 and rolling back to it both work, and record it.

## Read this first
- **MUST / MUST NOT** are hard rules. When the code fights an idea, make the SMALLEST change that keeps it and record it in
  **docs/decisions-1.0.1.md** (R-01, ...).
- **Feature freeze.** The only behaviour changes are Part 1 (the user's notes), Part 2 (out of beta), and the bug fixes that
  Parts 3-4 allow. **No new features**; an idea goes into the audit report, not the code.
- **MUST NOT** change:
  - the song store's flash code (store.c, store.h);
  - the USB song commands' bytes and replies;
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
- **Budget (MUST, D080):** app free **>= 12,288 B**, RAM free >= 4 KB, CPU <= 60 % in every mode. If a part would break it,
  shorten the new texts first; never drop a fix. Record the numbers after each part.
- **Testing: the FULL suite (Part 3).** This replaces the smoke run. It takes hours: use the test-runner subagent; emulator runs
  may go in parallel if the machine allows. Every failure is classified (Part 3) and none is left unexplained.
- **Restore point:** commit the plan and HANDOFF note, tag ec41501 `pre-1.0.1`, push if credentials allow. When everything
  passes, tag the final commit **`v1.0.1-rc1`** (not `v1.0.1`: that tag is the user's, at publishing).
- **Never run a device command.** End with docs/step-1.0.1-install.md and STOP.

## PART 1 — THE CIRCLE OF FIFTHS (the user's M18 notes)
1. **It does not play when it opens.** Today PLAY on the welcome screen both opens the chapter and starts the band
   (`circle_input`: `pg.phase = PH_PLAY; circle_start(now)`). From now on, PLAY on the welcome screen **only opens the
   chapter**, with the band stopped. The next PLAY starts it. (Check the other five nuggets behave the same after their welcome
   screen; record it.)
2. **Chapter 1 · CHORDS OF THE KEY:**
   - It plays **8 chords**: the key's 7, then **I (or i) again** to end at home, voice-led as now, 2 beats each.
   - The banner: "PLAY: hear the key's chords" / "ALGO: change key".
   - **The diminished chord gets only its numeral:** a **white box with "vii°"** (minor key: "ii°") like every other chord's,
     placed beside the wheel level with its root's outer-ring spot (no glow on the wheel, since it has no spot).
   - Remove the black box with the chord's name.
   - The font has no "°": draw a small ring (about 3 px) after the numeral.
3. **Chapter 2 · KEY CHANGES:**
   - **A minor key plays i-iv-v-i** with the natural minor v (Am Dm **Em** Am), not the major V (`pg_cf_chord(..., major_v)`:
     off here). Every chord's spot is then a neighbour on the wheel, so the highlight no longer leaps 4 notches. Host test: in
     chapter 2, no highlighted chord is more than 1 notch from the key's position, in all 24 keys.
   - **The jumps bounce between the rings** (the user's choice). It replaces today's rule, which reads a minor key's position as
     its relative major's: with RELATIVE and jump 0 it got stuck (C, Am, Am, ...), and with PARALLEL it drifted down a minor third
     each time (C, Cm, Ebm, F#m, Am: a bug). With jump J (K2) and landing L (K3), from key k:
     - **k major** (at position p):
       - MAJOR: the major key at p+J;
       - RELATIVE: the minor key on the inner ring at p+J;
       - PARALLEL: the minor key whose home note is the home note of the major at p+J.
     - **k minor:**
       - RELATIVE: back to the outer ring, the major at (k's position)+J (jump 0: its relative major);
       - PARALLEL: back to major on k's own home note, then J notches (jump 0: its parallel major);
       - MAJOR: the major at (k's position)+J.
     - Examples the host test MUST check:
       - RELATIVE, 0: C -> Am -> C -> Am;
       - PARALLEL, 0: C -> Cm -> C;
       - RELATIVE, +1: C -> Em -> D -> Bm;
       - PARALLEL, +1: C -> Gm -> D -> Am;
       - MAJOR, -2: C -> Bb -> Ab;
       - and starting from a minor key chosen with ALGO.
     - K2's rule stays: it skips 0 with MAJOR, allows 0 with a minor landing; the default is +1.
   - **The side panels** (the wheel spans x 63-177; each margin is about 62 x 117 px):
     - **left:** "JUMP" and the value big ("+2", "-3", "0"), then "C -> D". While playing, after a jump it shows the jump just
       made. Before the first jump, and when stopped, it shows the next jump from the current key.
     - **right:** what that jump feels like:
       - a word for the distance: 1 "Smooth", 2 "Close", 3 "A lift", 4 "Bright", 5 "Bold", 6 "Far away"; 0 none;
       - **"Shares N of 7 notes"**, computed from the two keys' scales (no table typed by hand);
       - a ring line when the ring changes: "to the minor" or "back to major". Relative at 0: "Same 7 notes, a new home".
         Parallel at 0: "Same home note, 3 notes lower";
       - a direction line for J != 0: "+: brighter, more sharps", "-: softer, more flats".

       Wrap to fit. A host test checks every combination fits the margin.
     - **The banner always shows** "K2: Change jump size" / "K3: Change jump tonality". The from -> to and feel text leave the
       banner.
4. **Chapter 3 · RELATIVE MINOR:**
   - It plays **every chord of the key**, at **1 beat a chord** (twice as fast as chapter 1), each side ending at home:
     - major I ii iii IV V vi vii° I (2 bars);
     - one bar of silence (as M18);
     - relative minor i ii° III iv v VI VII i (2 bars), natural minor;
     - then it stops, as M18.
   - Voice-led like chapter 1, inside F3-G5.
   - **The columns:** 8 rows each, one line a chord, name then numeral ("C  I", "Bdim  vii°"; the ring as in 1.2), the
     sounding chord highlighted. A title row ("MAJOR" / "MINOR") stays. It must fit 117 px; record the row height.
   - **The keys light only the chord playing** (its exact keys, with the re-press gap as chapters 1-2), not the scale's notes.
     Dark during the silent bar and after the end.
   - The wheel's highlight follows each chord as in chapter 1 (a diminished chord: no spot).
   - The banner and info text: update to "every chord of the key" wording (tools/texts.txt).
5. **The welcome text** W_FIFTH: restore the wording M17 shortened to save space ("The 12 keys on one wheel, in four short
   chapters (K1): the chords of a key, key changes, relative minors, and sharps and flats."), if texts_test says it fits.

## PART 2 — Out of beta: version 1.0.1
- FW_VERSION 1.0.1 everywhere it shows (splash, About page, the laptop tool's messages if they name versions); controls.md and
  reference.md say 1.0.1.
- **README.md:** remove "Beta software (0.x)" and THEORY PLAYGROUND's "(beta)". **Keep** the risk warning ("Installing any
  custom firmware is at your own risk ...") and every safety and rollback instruction.
- Do not touch the website or the Firmware Hub files (`fmhub.json` etc.); list in the install note what would need updating
  there at publishing.

## PART 3 — The full test suite
Write **docs/test-report-1.0.1.md** as a table: suite, what it covers, runtime, result, notes. **Every** failure is classified:
- **R (regression):** a real bug. Fix it if the fix is small and safe (record R-nn). Otherwise **stop and record it at the top
  of the install note as a blocker**.
- **S (stale test):** the test expects behaviour that was changed on purpose. Cite the decision (D0xx, Mnn-xx), then update the
  test or retire it, saying why.
- **E (environment):** the emulator or the laptop. Show the evidence.

The suites:
1. **Host:** every test in tools/ (btgen, builtin, comp, playground, rnd, store, texts, upreset, vsynth, vsynth_record) and
   **pytest** for tools/fm1song.
2. **Song parser fuzz:** `tools/song_fuzz.sh` for at least 10 minutes under ASan/UBSan. No crash, no hang, no sanitizer report.
3. **Every emulator suite once**, m2_test to m18_test, m51_test (store/USB) and the flash tests (m10_flash, m101_flash), each on
   the 1.0.1 package with a flash image made by that package (M16's lesson: the emulator boots the app the flash image holds).
   Old suites will hit S failures: classify them, and do not "fix" the firmware to match an old expectation.
4. **New `tools/rc_test.py`: an end-to-end acceptance pass** on the final package:
   - **boot:** with flash ID 0x856014, with 0xB36014, and with an unknown ID (refused cleanly, no crash);
   - **the mode screen:** every row opens and comes back with HOME;
   - **SONG LEARN:** each of the 15 built-in songs opens and plays 4 bars. One whole song plays to its end. Mute each layer once;
     change the key, the tempo and the level;
   - **BACKTRACK:** each of the 42 built-in backtracks opens and plays 4 bars. One whole form plays to its ending. The style, key,
     structure and kit each change once;
   - **SIMPLE SYNTH:** every stock preset plays a note; arp OFF / SYNC / FREE; LFO; the drums with a fill and the ending; every
     visualizer view; save a preset to a user slot, power-cycle, load it;
   - **THEORY PLAYGROUND:** every nugget goes welcome -> PLAY -> plays -> its end or celebration -> HOME. Also every game level
     once, and every circle chapter once with the Part 1 checks;
   - **settings:** change, power-cycle, still there; factory reset gives the defaults;
   - **songs over USB:** send and delete from every mode (M17's test), LIST, a whole-library send;
   - **the update path in the emulator:** a unit on 0.18.0 with songs, presets and settings gets 1.0.1, and all three survive.
     Then roll back to 0.18.0: it still boots with the same data;
   - **a soak:** 30 emulated minutes cycling the modes (BACKTRACK playing, SYNTH with arp and drums, a nugget), with no halt,
     no watchdog reset and no RAM growth. Record the RAM high-water mark;
   - **CPU:** the worst case in every mode, all <= 60 %.
5. **Release build twice**, the same sha256.

## PART 4 — The UI audit (the user's request: "a once-over, and alert me of any problems or UI inconsistencies")
Walk **every screen of every mode**, using rc_test's screenshots and the code. Write **docs/audit-1.0.1.md**: one row per
finding with severity (**BUG** / **INCONSISTENT** / **POLISH**), mode and screen, what is wrong, a screenshot path, and a
suggested fix. Check at least:
- **Text:**
  - clipped or overlapping text (check text bounds against their boxes in code, not only by eye);
  - spelling and typos;
  - **one spelling system** (today the texts mix US and UK: "COLOR CHORDS" but "neighbours", "colour". Report every UK form;
    the user writes US English);
  - capitalisation of the same label in different places;
  - version strings.
- **Banners (DO THIS):**
  - the same wording for the same action everywhere ("Press PLAY to start / continue / hear it again", "PLAY resume");
  - banner height and centring;
  - two-line banners that fit.
- **Controls:**
  - every unused control shows the standard pop-up, or nothing on welcome screens (M18);
  - the controls bar and controls.md match what the code actually does, screen by screen;
  - knob turns are never lost or carried over (M18-04);
  - OCT-/OCT+, PLAY, SEQ, GLO lights behave the same in every mode.
- **Screens:**
  - welcome screens (font sizes, "Press PLAY to continue");
  - info windows (GLO) close the same way;
  - celebrations ("Good job!" / "Great job!" wording, the chime where specified);
  - pop-up titles and value names;
  - fonts and colours used for the same kind of thing.
- **Sound:**
  - level jumps between modes (the chime, the game's examples, the circle's band, CALL & RESPONSE's keys);
  - any stuck note after HOME, a mode change, or a song send.
- **Anything else that looks wrong.**

**What to fix:**
- **Fix only** BUGs that are clearly wrong and small: a typo, clipped text, a wrong label, a missing pop-up, a lost light, a
  stuck note. Record each fix (R-nn) and mark it "fixed" in the audit.
- **Spelling:** change UK forms to US only in on-screen texts and docs.
- **Everything else is reported, not changed:** the user decides at the top of the audit, which lists the top 10 findings in
  order of importance.

## PART 5 — Docs, install note
- **Docs:** controls.md, reference.md, README (Part 2), tools/texts.txt. Also docs/test-report-1.0.1.md and
  docs/audit-1.0.1.md.
- **docs/step-1.0.1-install.md:**
  - "Release candidate 1.0.1". **Blockers first** (or "no blockers");
  - install over 0.18.0; nothing to send; rollback to 0.18.0 and tag `pre-1.0.1`;
  - the budget numbers;
  - the test summary (link to the report) and the audit's top 10 (link to the audit);
  - **a by-hand acceptance checklist for the unit**: one short pass through every mode, plus the Part 1 changes;
  - **"Before publishing (not done by this build)":**
    - the 0xB36014 flash chip on real hardware;
    - V16 units;
    - the "check before publishing" songs by ear or score;
    - the KickSide trademark check;
    - the licence;
    - the website guides and its JavaScript engine (D036);
    - the Firmware Hub files;
  - **"Dropped"**: anything not done, or "nothing".
- LOG; commit after each part; tag `v1.0.1-rc1` on the final commit when there are no blockers; push if credentials allow.
  STOP.
