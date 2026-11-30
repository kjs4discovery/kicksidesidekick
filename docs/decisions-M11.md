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
