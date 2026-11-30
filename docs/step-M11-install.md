# Milestone M11: install on the FM-1 (a try-it build)

**Status: PREPARED, waiting for the user.** Nothing has been installed or sent. Claude Code ran no device command.
**The user runs every device command**, one at a time. Claude Code runs only read-only ones (`--info`, `fm1song list`) between steps.

**This build is for trying out. It is NOT for the Firmware Hub and NOT for the website** (no release, no FWID change) until you say so.

Install **over 0.10.7** (FM-1_84001007, M10.4). **Nothing to send** (no song changed). Saved presets and settings stay; **Pop-ups is ON again after the update**, as after every update.
Rules, pre-flight and restore paths as [step-M10.4-install.md](step-M10.4-install.md).

## What is new (docs/controls.md "M11", docs/reference.md; decisions docs/decisions-M11.md)
- SYNTH: LFO + GLIDE page (LFO button), MORPH page (last page; B, AMOUNT, VARY, NEW), SCALE lock (SCL), HOLD (GLO twice), the chorus fix for DEPTH above 89.
- THEORY, a fourth mode (beta): three lessons, five steps each, on BACKTRACK's band; a WAIT step stops the band and waits for the home note.

## What changes on the unit
| | Now | After |
|---|---|---|
| Firmware | **FM-1_84001007** | **FM-1_84001100**, v0.11.0-m11 |
| Step 1 writes | | The app area and the update staging area by our update loader, as every install. fm1-base is unchanged (`git diff f47d6a3 HEAD -- firmware/vendor` is empty). |
| Settings record | | Written once at first start (Pop-ups ON); layout unchanged |
| Song store, saved presets | | Not written. A preset saved by 0.11.0 keeps its LFO / glide values in its old pad bytes; 0.10.7 ignores them |

## Pre-flight (any failed row = stop)
| # | Check | State | Evidence |
|---|---|---|---|
| P1-P3 | backup, USB port 1-2, restore per D015 | ok | unchanged; vendor/ untouched |
| P4 | The package | ok | `build/step-M11/fm1acc-0.11.0-m11.fwsc`, sha256 `b5245acb7170566e25ad98a004340b4066f88b731b4af85f48c6419ff94be8d8`, identity FM-1_84001100, the same sha256 in two builds (`firmware/build.sh --release 0.11.0-m11`), 611,527 B |
| P4b | **Emulator (CLAUDE.md)** | ok | The trimmed run on this package (below): everything passes |
| P5 | Flash IDs | ok | the app's and the loader's flash-ID code is fm1-base's, unchanged; m5's flash group passed on this package |
| P6 | Unit state | (check) | `--info`: `FM-1_84001007  [running]` |
| P7 | Fallback | ok | 0.10.7, known good on this unit (see Rollback) |
| P8 | Size | ok | App 568,916 B, **16,812 B free** (MUST >= 16 KB); RAM 90,496 B of 98,304 (7,808 B free); CPU: SYNTH worst case 36 %, THEORY 28 % (limit 60 %) |

### P4b in numbers (times: build/step-M11/times.txt; reports build/step-M11/emu-*/report.md)
- Host: pytest tools/fm1song 298 passed (goldens identical); make_songs.py changed no file; store_test, builtin_test, upreset_test, lesson_test, vsynth_test LEVELS=1 pass (stock presets with chorus depth < 90 bit-identical to M10.4; a record saved by 0.11.0 read by 0.10.7's vsynth_record and the reverse: ok).
- Emulator: m11p1 (mode screen), m11p2 (SYNTH), m11p3 (THEORY; WAIT: the right key resumes with no count-in, a wrong key does not, 8 s resumes with "That was the home note"), m11p4 (**rollback: 0.10.7 boots on the flash 0.11.0 left, U01 is in its list and plays**), m11p5 (15 screenshots, docs/step-M11/); regressions m5 store/flash/boot, m104 p1/p3/p4, m10 p7 (saves and reloads a preset).
- **First run failed two checks of mine** (an LFO depth I scripted wrongly; a sound threshold too high for 0.10.7's E-PIANO); fixed in the test, only m11p2 / m11p4 re-run: pass. No firmware change followed.
- Not run: m51, m6-m9, song play-throughs (no song, store or USB change), song_fuzz (parser unchanged). Older tests that pick SYNTH on the mode screen were updated to the fourth item but not re-run (m5p3, m6, m101, m10_flash).

## Checklist
### Step 1 - Install over 0.10.7
1. Claude Code runs `--info` -> `FM-1_84001007  [running]`.
2. `sha256sum build/step-M11/fm1acc-0.11.0-m11.fwsc` must give the sha256 above.
3. You run (writes the app and staging area only):
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M11/fm1acc-0.11.0-m11.fwsc
   ```
4. `--info` -> `FM-1_84001100  [running]`; the splash shows `v0.11.0-m11`. There is no step 2 to send.

### Rollback (to 0.10.7)
- Package: `build/step-M11/rollback/fm1acc-0.10.7-m104.fwsc` (the same file as `firmware/app/build/fm1acc-0.10.7-m104.fwsc`; the GitHub release v0.10.7), sha256 `ba70e1c02e276ecc1673330899200a38b5d688d0cffabaec88be9c374151dfad`. Check it, then you run:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M11/rollback/fm1acc-0.10.7-m104.fwsc
  ```
- Presets saved with 0.11.0 survive (tested: m11p4); 0.10.7 ignores their LFO and glide values.
- Code restore point: git tag `pre-m11` (local only: **the push to GitHub was not possible here, no credentials; run `git push origin pre-m11` and `git push origin main` yourself**). Back to stock any time: `fm1_install.py backups/stock-firmware/FM-1_015.fwsc`.

### Step 2 - By hand
| Try | What you should see / hear |
|---|---|
| Chorus at high DEPTH (FX 1, K1 above 90) | a smooth chorus, no noise burst (VHS STRINGS, depth 100, sounds smoother) |
| LFO | the LFO button opens the page; DEPTH up: vibrato (PITCH), wobble (FILTER), both; the LFO light is on while DEPTH > 0 |
| GLIDE | K4 on that page: a new note slides from the last one |
| MORPH | ALGORITHM back from the main screen: B = another preset of the same engine, AMOUNT blends, K4 turned: new variations; SAVE keeps one |
| VARY | K3 on MORPH: higher = bigger variations; LEVEL, FUZZ, CRUSH never change |
| SCALE lock | SCL cycles the scales; press a key while the pop-up shows to set the root; wrong keys snap down; the scale's keys light |
| HOLD | GLO twice, row Hold ON: chords keep sounding; the next chord replaces them; HOME lets go |
| Voice-steal click | play 9 notes on a pad: measured no worse than a normal note-on (no change made); tell me if you hear a click |
| THEORY, each lesson | Does each caption match what you hear? Does the WAIT step (lessons 1 and 2) feel right: stops on G, the lit key brings it home? Can you read the grid and the captions? |
| Next topics | **Which lesson topics should come next?** |

**STOP.** Decisions for review: docs/decisions-M11.md (M11-01 .. M11-08).
