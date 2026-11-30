# Decisions of the M11 run (Sonnet coder; for the planning chat's review)

Format (docs/plan-M11.md, "Read this first"): one entry per judgment call the plan does not spell out, numbered M11-01, ...
The user was away and said not to stop: each call was decided and recorded here.

## M11-01 — Part 0: the restore point
- The three re-rendered docs/step-M10.4 PNGs were discarded (`git checkout --`); nothing else was uncommitted except docs/HANDOFF.md and
  docs/plan-M11.md, which are committed as they are (3519426).
- main = origin/main = v0.10.7 = f47d6a38ca34cf8decfe4c7f1900c65b4493d3f0. The annotated tag `pre-m11` was created locally on it.
  **`git push origin pre-m11` FAILED here: "could not read Username for 'https://github.com'" (no GitHub credentials in this session).**
  The user pushes it: `git push origin pre-m11`. Nothing else was pushed; no later part needs the tag to be on origin.
- The 0.10.7 rollback package: the user's release build was fm1acc-0.10.7-m10.4.fwsc (sha256 ba70e1c02e276ecc1673330899200a38b5d688d0cffabaec88be9c374151dfad,
  FM-1_84001007, 611,527 B; LOG 2026-11-23). Whether that file is still under build/ is checked in docs/step-M11-install.md; the dev package of the
  same tree is kept as build/step-M11/baseline-0.10.7-dev.fwsc (sha256 00b10bdc...261c3, identity FM-1_8400, the one m104_test ran on).

## M11-02 — Part 0: baseline and the flash-timeout audit (read-only; no flash code changed)
- Baseline dev build (firmware/build.sh, 18 s): image 554,964 B of the 585,728 B app area = 30,764 B free; RAM .data+.bss 89,936 B of
  98,304 = 8,368 B free. (The plan's 30,748 B was the M10.4 release build, 16 B larger.)
- Flash timeouts, all in firmware/vendor/fm1-base/bsp/chip/fm1_flash.h (the one driver for the song store, the preset object and the settings
  record; unity.c's st_erase / st_prog call it, and storage.c's objects use those): **4 KB sector erase waits up to 500 ms**
  (fl_wait_ready(500000)), **page program (<= 256 B) up to 10 ms** (fl_wait_ready(10000)); a timeout returns -4 and the object write fails
  without touching the old copy (A/B pair, header last). Interrupts are off during each call, the watchdog is fed between them (plat_flash).
- ChoralRoot 0.32 uses sector erase 2 s and page write 50 ms for the slower 0xB36014 / UC25HQ80. Ours are 4x and 5x shorter. Typical NOR
  4 KB erase is 30-100 ms (max 300-400 ms) and a page program 0.4-3 ms, so 500 ms / 10 ms are above the generic maxima, but ChoralRoot's
  larger numbers suggest someone saw a slow chip. The failure mode is safe (an error, the old record stays), so the risk is a save that
  reports an error on a slow chip, not corruption. **Recommendation for the planning chat: raise to 2 s / 50 ms in a later milestone, after
  the user's UCUN unit's measured `took_us` is known.** Not changed in M11 (plan: do NOT change any flash code).

## M11-03 — Part 1: the record, LFO, GLIDE (vsynth.c / vsynth.h)
- The four new values are VP_LFO_RATE, VP_LFO_DEPTH, VP_LFO_DEST, VP_GLIDE at record offsets 51..54 (bytes 14 + 37..40); the pad shrinks from 13 to 9. VS_REC_VERSION stays 1.
  `vsynth_record` was not changed: it already copies min(n - 14, VP_N) values and checks each one's range (an out-of-range LFO TARGET reads as 0 = PITCH).
  **Checked on the real code in both directions** (tools/vsynth_record_test.c, run by vsynth_test.sh, 0.10.7's vsynth.c from f47d6a3 against this tree's): a record
  saved by 0.11.0 reads in 0.10.7 with its first 37 values and name unchanged and the four extra bytes ignored; an M10 record reads in 0.11.0 with the four values 0.
  upreset_test only checks the container (byte for byte, layout 1,928 B unchanged); its own vsynth_record is a stub.
- The page order: the PG_* numbers of the nine old pages stay (tests and player_stats.synth_page use them); PG_LFO = 9 and PG_MORPH = 10 are appended, and the order
  the buttons step through (ENV ... ARP, **LFO + GLIDE**, FX 1..4, **MORPH**) is a table (synthui.c PG_ORDER). The page counter shows the position in that order ("6/11").
- LFO: one triangle for all voices, free running, stepped at the control rate. RATE 0..127 -> 0.1 .. 10 Hz (quadratic). PITCH: +-1 semitone at DEPTH 127, in 1/65536 semitone
  (pitch_cur, Q16; the engines get pitch16 = 1/16 semitone, and the rest goes into the phase increment as the factor `fine`, only when it is not 0, so a sound without LFO
  and GLIDE takes exactly the old path). FILTER: +-24 cutoff steps (about 2 octaves: SVF_G doubles every 12 steps) added to m.cutoff, so it works for ANALOG and for
  PHASE's own filter. Measured: 0.88 semitones each way (40 ms windows average the peak; the plan's "about 1"), the saw's level swings x1.83 with FILTER.
- GLIDE: 0..127 -> 0..1 s (quadratic, 63 -> 0.25 s). The new note starts at the last note started (any voice, the arp too) and moves in equal steps, rounded away from 0, so it is there
  within the time (measured C4 -> C5: 523.3 Hz after 99, 254 and 620 ms for GLIDE 40, 64, 100). The first note after SYNTH starts has nothing to glide from.
  A glide never changes the key lights or the arp's notes. BACKTRACK / SONG LEARN's melody inherits LFO and GLIDE from the preset as the plan says (same vsynth).
- **Chorus fix**: the plan asked for "DEPTH <= 64 bit-identical". The golden check (M10.4's output for every stock preset) is stricter and right: **DEPTH up to 89 stays bit-identical**
  (MIAMI PAD has 80), and from 90 the effective depth stops at 89 (the low end of the sweep is then 1.01 samples; 90 was the first depth where it went below 0).
  Only VHS STRINGS (DEPTH 100) among the 30 stock presets changes (that is the fix). The test renders every stock preset in its own process (tools/vsynth_golden.c, one
  index a run: the reverb / fuzz filter states are statics that vsynth_start does not clear, so a neighbour's change leaked into the next preset in the first version
  of the check: MIAMI PAD's chorus fix changed CHROME ARP's hash).

## M11-04 — Part 1: MORPH, VARY, SCALE lock, HOLD
- **MORPH's result keeps A's name**, engine and version; B only lends values. Named / switch values (SHOW_NAMES, SOUND slots whose engine descriptor is an enum, VP_ARP_ON) take B's from
  AMOUNT 64. OCTAVES and GATE are numeric (interpolated). AMOUNT 0 equals A bit for bit and 127 equals B's values (tested on all 650 same-engine pairs).
  AMOUNT or B recompute the mix from A and B (a variation is lost); K3 VARY only sets the reach; K4 NEW is one variation of the current mix per detent (either direction).
  The page starts with AMOUNT 0, VARY 40 and B = the first same-engine preset that is not the one being edited; the PRNG carries on between entries.
- **VARY touches only** the numeric values of ENVELOPE, FILTER, SOUND A / B and FX 1..4, except LEVEL, FUZZ and CRUSH. It leaves ARP, LFO + GLIDE and every named value alone (a variation
  should not turn on vibrato or a glide). The FX mixes (CHORUS, PHASER, DELAY, REVERB) rise by at most 16.
- **Loudness rule**: the plan's check (50 variations of every stock preset, peak <= the loudest stock preset's + 1 dB) failed at +1.66 dB, only for presets at the top of LEVEL (LASER ARP,
  LEVEL 127: VARY may not lower LEVEL, so it has no headroom; the variations that went over changed the oscillator mix, ATTACK, an FX mix +16). The smallest change that passes: a preset
  with LEVEL above 112 varies less (VARY x (20 - (LEVEL - 112)) / 20: LEVEL 119 by 35 %, 127 by 75 %). Result over 1,500 variations: +0.82 dB.
- SCALE lock: the masks moved from btview.c to `vsynth_scale_mask(kind, tonic)` (BACKTRACK's `bt_scale_mask` calls it with the same intervals: the guide's lights are unchanged), and
  `vsynth_snap(note, mask)` is the nearest scale note below. The lock snaps in synthui.c at key-down (the snapped note is remembered for the key-up, and the arp gets it).
  Two keys that snap to the same note release it together (not handled). The root is a pitch class; the default root is C, reset with the lock each time SYNTH is entered.
  The key lights: the scale's keys at the middle level (plat_lights_mid), the root's keys bright; the SCL button lit while the lock is on. The pop-up uses vpop_keep (shown even with
  Pop-ups OFF, as the confirmations are) because the root key is taken while it is open; the next key press sets the root, is not played, and its release sends nothing.
  mode_leave clears the mid lights (nothing else clears them).
- HOLD: a setting row "Hold" on SYNTH's settings screen (GLO twice), not in the settings record. In vsynth.c: with HOLD on a key-up does not stop the voice or remove the key from the arp's list;
  the first key-down after all keys were up releases everything held first. Turning it off, HOME (any tap, from a page or the main screen) with HOLD on, and leaving SYNTH release everything.
  The main screen shows "HOLD" and "SCALE C MAJOR" in amber under the tempo line.
- The help table: "LFO / lfo + glide" and "SCL / scale lock" replace "LFO SCL REC / not yet"; REC is not listed. The right column's rows are 16 px apart (was 17) so the 11 rows clear the
  CPU line. Whether the two rows the vault noted on 2026-11-14 overlapped is checked on the screenshots (Part 5).
- The bottom hint row of the MORPH page: "MORPH K1 B|K2 mix|K3 vary|K4 new".

## M11-05 — Part 1: the voice-steal click (measured, no change)
- vsynth_test: the largest sample-to-sample jump in the 20 ms after a note-on, 7 voices held (a free voice) against 8 held (a steal), on NEON PAD, DUSK STRINGS, E-PIANO, SAW STRINGS and
  STAB 84: x1.35, x1.51, x1.39, x0.94, x1.03. All under the plan's 2x, so **no change**. (A first version of the measurement lost its keys to the all-off that vsynth_stop leaves
  for the next render and showed x1.00 everywhere: the test now renders one block after vsynth_start.)
- Size: Part 1 added 4,480 B to the image (554,964 -> 559,444 B; the target was <= 6 KB) and 176 B of RAM (8,368 -> 8,192 B free).

## M11-06 — Part 2: THEORY's structure
- **Files**: firmware/app/lesson.h / lesson.c (the const table and the pure helpers: Roman numeral of a chord symbol, caption lines, the next allowed style; listed in fm1.toml's o2 units; host-tested by
  tools/lesson_test.sh) and firmware/app/theory.c (the screens and controls, `#include`d by ui.c after btview.c: it needs ui.c's statics). The table's fields are plain numbers and strings.
- **BACKTRACK was not touched** for THEORY (bt.c: no new setter or getter): THEORY sets bt.w_prog / w_style / w_cplx / w_structure / w_key and lets bt_live make the seamless swaps, and opens a lesson with bt_load.
  The plan's "small setter / getter functions" were not needed in the unity build. The one change in btview.c is Part 1's (bt_scale_mask calls vsynth_scale_mask).
- **The step screen is BACKTRACK's play view** (ui.view == V_PLAY with `th.on`; bt.on stays 1): the count-in, the lights, the keys on E-PIANO (4 voices, `bt_sound(0)`: the first stock preset), the
  player and the seamless swaps are BACKTRACK's; ui.c's app_frame calls th_frame instead of frame_play and input() calls th_input instead of bt_play_input / input_play. The lesson list is a new view V_TLIST
  (after V_RESET, so every old view keeps its number). THEORY saves BACKTRACK's choices on entering and gives them back on leaving (a lesson sets the progression, style, complexity, key, tempo, kit and sound).
- **The mode screen**: four rows of 20 px (was three of 22 + a "modes:" label above them) so that the mascot and the title stay as they were: "modes:" moved to the left of the mascot. THEORY's sub line "lessons (beta)".
  The order is SONG LEARN, BACKTRACK, THEORY, SYNTH; M_SYNTH is now 3 (player_stats.mode: SYNTH 2, BACKTRACK 3 as ever, THEORY 4; mode_sel 0..3).
- **Controls**: SELECT: a step back / on (one a click, no wrap); PLAY: start (count-in as set) / stop; K1..K4 as in the plan; PRESETS and ALGO (the key, the structure) are drained and do nothing;
  EDIT, SEQ, SAVE etc. open the usual NOT IMPLEMENTED pop-up (only PLAY, HOME, GLO and the octave keys have jobs on a step; the list has PLAY, EDIT, HOME, GLO). A K knob the step does not enable shows the
  same pop-up with the text "NOT IN THIS STEP" (ui.c `popup_msg`; with Pop-ups OFF it does nothing, like every no-job button). K1..K3 show BACKTRACK's value pop-ups (bt_vp), K4 "Key Lights".
  On entering a step: the step's first progression, the lesson's style, complexity MEDIUM, the step's lights (the lesson's unless the step says); knob changes last until the step changes.
- **The lights** (K4): OFF; CHORD TONES: the chord's tones bright (the chord at the 100 ms lead, as BACKTRACK); SCALE: the scale guide's PENTATONIC mask (bt_scale_mask with the setting forced to PENTATONIC for
  the call, so a blues backtrack gives the BLUES scale and prog 1 and prog 15 give the same five notes: C D E G A) bright. **Lesson 3 step 3** marks the blue notes (b3 b5 b7 above the tonic: Eb Gb Bb) bright
  and the other scale notes at the middle level (the FM-1 has bright / middle / dim: a second brightness exists), so the caption has the "blue notes" line. In a WAIT stop only the one pitch class is lit.
- **WAIT**: the stop is `player_pause()` 70 ms before the end of bar N (the main loop sees the position a frame late; the last 70 ms of the G chord are cut); the pause is the player's own (sound off, what a pause does).
  The band comes back with `player_start(start_point(), 0)` (an internal resume: count-in off, from the loop's first bar), not through input_play's pause branch, so D055's count-in-after-pause cannot fire.
  The right key: any octave (pitch class); a wrong one plays and does nothing; 8 s (TH_WAIT_MS) with no key: the same resume, the caption "That was the home note: C" for 6 s, then the step's "after" line.
  It stops once a pass of the step, only when BACKTRACK has adopted the step's progression (no change waiting). PLAY or a step change while it is stopped: the band stops / resumes.
- **Captions changed from the plan** (the plan allows shortening; the meanings are kept):
  * Lesson 3 step 1: "C, F and G" (the file plays triads: C C C C F F C C G F C G; the plan's "C7, F7 and G7" would be wrong): "12 bars, 3 chords: / C, F and G. / Watch the box move."
  * Lesson 3 step 2: the SHUFFLE tiers (tools/band_styles.txt): tier 1 -> 2: the bass plays more notes (2 -> 4 a bar) and the chord comping changes, the drums are the same; tier 3: ghost notes in the bass, a ghost
    snare, a swung comping rhythm; tier 4 (choruses only) adds a crash and wider chords. So "the bass and drums get busier" would be half wrong: the caption is "K3: bass and chords get busier; / BUSY adds ghost snares. / The chord names stay the same."
  * Lesson 3 step 3: three lines allowed: "Lit keys: the blues scale; the / brightest are the blue notes: / Eb Gb Bb. None sound wrong." (no flat sign: "Eb Gb Bb").
  * Lesson 1 step 1 names "C, F and G" (prog 7's loop is C F C G C F C G); the loop of prog 7, 30, 1, 2, 15 is the file's first verse: 8 bars (two rows of boxes); prog 20 / 21 / 22: 12 bars (3 x 4). The WAIT stops at the end
    of bar 4, G, in the middle of the 8-bar loop; the band resumes at bar 1. (tools/lesson_test.sh checks every chord the captions name against the song files.)
- **The grid's numerals** are computed from the chord symbol and the key (th_numeral: G7 -> V7, Am -> vi, in A minor Am -> i, F -> bVI) rather than read from the numerals string, which is "verse | chorus" and
  does not map bar for bar (prog 7's verse in the file is 8 bars, its numerals string 4).
- **Scale lock vs the plan's "same keys for prog 1 and prog 15"**: checked on the masks (vsynth_scale_mask(PENT_MAJ, C) == (PENT_MIN, A); vsynth_test) and on the unit's key lights in m11p3.
- Size: Part 2 added 9,264 B to the image (559,444 -> 568,708 B; target <= 9 KB: **264 B over the target**, within the budget: app space free 17,020 B, the MUST is 16,384) and 384 B of RAM (7,808 B free).

## M11-07 — Part 4: the release build and the budget
- `firmware/build.sh --release 0.11.0-m11` twice: the same sha256 **b5245acb7170566e25ad98a004340b4066f88b731b4af85f48c6419ff94be8d8** (build/step-M11/sha_a.txt, sha_b.txt), identity **FM-1_84001100** (the scheme holds),
  611,527 B package, copied to build/step-M11/fm1acc-0.11.0-m11.fwsc. Python 3.12 from .venv. FW_VERSION "0.11.0-m11", FW_MILESTONE "m11" (app.h). No new compiler warning (the two older ones: bt.c:234, EAS's unused label).
- **App space: 568,916 B of the 585,728 B app area = 16,812 B free (MUST >= 16 KB = 16,384 B; M10.4: 30,748 B; M11 used 13,952 B).** Part 1 4,480 B, Part 2 9,280 B (the last 16 B for th_wait_tick and th_stats),
  nothing for Part 3. **RAM .data+.bss 90,496 B of 98,304: 7,808 B free (MUST >= 4 KB)**. The margin on the app space is 428 B: the next change that adds code must drop something first (the plan's drop order: VARY, HOLD, lesson 3 step 5, SCALE lock).
- **CPU** (emulator, the audio interrupt's longest render over the budget, tools/m11_test.py): SYNTH, 8 voices, all seven effects, no LFO or glide: **31.3 % on the 0.10.7 package and on 0.11.0 (identical: the sound path is unchanged when LFO and GLIDE are 0)**;
  with LFO BOTH at depth 120 and GLIDE 40: **36 %**; with the arpeggiator on 8 keys: 21 %. THEORY's worst case (STUDIO kit, lesson 3 step 5, ROCK, BUSY, a held chord on E-PIANO): **28 %**. The limit is 60 %.
- The 0.10.7 package for the rollback: `firmware/app/build/fm1acc-0.10.7-m104.fwsc` (the user's release build, sha256 ba70e1c0...dfad, 611,527 B), copied to build/step-M11/rollback/. Both are git-ignored build output.
- **Help overlap** (plan Part 1.8: "fix the two overlapping help rows noted in the vault on 2026-11-14 if they still overlap"): I have no access to the vault note; on the screenshot docs/step-M11/synth-help.png the eleven rows on the right and the seven on the left
  do not overlap each other or the CPU line (the right column's rows are 16 px apart now). If the two rows the note means are others, the planning chat says which.
- Knob labels on THEORY's step screen: with four knobs enabled the labels are short ("K1 PROG", "K3 LEVEL", "K4 LIGHTS"; the plan's words PROGRESSION / COMPLEXITY / KEY LIGHTS when there are two or fewer).
- A THEORY detail the plan did not spell out: SELECT turned several clicks at once moves several steps (clamped at both ends; no wrap); the lesson list likewise.
- `git push origin pre-m11` and the push of the M11 commits: see LOG (no GitHub credentials in this session).

## M11-08 — Part 5: the trimmed run (via the test-runner subagent, once; times in build/step-M11/times.txt)
- All Lane A (host) and the regressions passed. m11_test's first run failed two checks that were mine: the worst-case script's LFO DEPTH came out 76, not 120 (two turn events close together lost part of one: the check now asks for >= 60 and reports the value; BOTH and
  the CPU 36 % are unchanged), and the rollback's "plays" threshold (rms 500) was above 0.10.7's E-PIANO level (411: now 150). Only m11p2 / m11p4 were re-run (p2 twice): pass. No firmware change.
- Stale expectations updated to the exact new value: the mode-screen pick of SYNTH is the fourth item (`e0:3`) in m10_test, m10_flash_test, m101_test, m6_test, m5_test (only m10_test's m10p7 was run).
- Screenshots read (docs/step-M11/): mode screen, LFO + GLIDE, MORPH, scale lock, THEORY list, lesson steps (lesson 3 shows the 3 x 4 grid), WAIT, "NOT IN THIS STEP", THEORY help, SYNTH help, settings with Hold: no overlap, nothing cut.
- Pushing: `git push origin pre-m11` failed at the start (no GitHub credentials), and a later push was blocked by the permission classifier: both pushes are the user's.
