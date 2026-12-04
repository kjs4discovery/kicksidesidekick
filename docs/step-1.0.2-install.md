# Version 1.0.2 install

**Smoke tested only** (your choice): the full suite was not run on this build. Nothing was installed by Claude and no device
command was run; the commands below are yours to run. Install over 0.18.0 (or 1.0.1): songs, presets and settings stay
(Pop-ups is ON again after the update). **Nothing to send:** no song or backtrack file changed.

- Package: `build/1.0.2/fm1acc-1.0.2.fwsc`, sha256 `a9bfbac194f88c4e9a47586ba69d7ba56d2e3e70a9e0f4f69cbf60b428a0fb32`, identity FM-1_84010002 (two release builds, the same sha256).

## Install (writes the app and staging area only; you run it)

1. ```bash
   sha256sum build/1.0.2/fm1acc-1.0.2.fwsc
   ```
2. ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/1.0.2/fm1acc-1.0.2.fwsc
   ```
3. Check (read-only), it should say `FM-1_84010002  [running]` and the splash `v1.0.2`:
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py --info
   ```

The update is received by the firmware already on the unit, through the firmware update path, which was not changed and which
the emulator does not test.

## Rollback

- To 0.18.0 (sha256 `f4288ed868403c790c2306c40cee5f89c65cfa7bf06ca393f610a39970a8da12`):
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M18/fm1acc-0.18.0.fwsc
  ```
- Back to stock any time:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py backups/stock-firmware/FM-1_015.fwsc
  ```
- Code restore points: tags `pre-1.0.1` (on ec41501) and `pre-1.0.2` (on 3ebab28). To push:
  ```bash
  git push origin main && git push origin pre-1.0.1 pre-1.0.2
  ```

## What changed since 0.18.0

**1.0.1:** THE CIRCLE OF FIFTHS (opens stopped; 8 chords in chapter 1; jumps that bounce between the rings, with side panels;
every chord of a key and of its relative minor in chapter 3); out of beta; four small screen fixes; US spelling.

**1.0.2:**
- **REC has no job** (A3). **In the scrolling and staff views SELECT zooms, so to change the tempo there, press EDIT to
  another view first.**
- **Every theory nugget opens stopped** (A5).
- RELATIVE MINOR spells chords from the key: F# major shows C# and E#dim (A6).
- Tab views: nothing covers the string names; the piano roll's "C4" is whole (A8).
- "PRESETS sound", "HARMONY", "HOME held: mode" (A9); "COUNT-IN", "PLAY: resume" (A10). On a long SONG LEARN top line
  "- YOURS" is left out (usual with HARMONY).
- The circle's knob pop-ups lie over the new screen (A11).

## Budget

- App space free **19,224 B** (image 566,504 B of 585,728; MUST >= 12,288).
- RAM free **4,568 B** (.data+.bss 93,736 of 98,304; MUST >= 4 KB).
- CPU: not measured again on 1.0.2. On 1.0.1 the worst was 38 % (limit 60 %).

## Tests

- 1.0.2: `tools/m102_test.py` all pass ([smoke report](step-1.0.2/smoke-report.md), screenshots in `docs/step-1.0.2/`);
  `tools/rc_test.py --only boot,settings,update` all pass (three flash IDs, factory reset, update from 0.18.0 and rollback by
  flash image); host `playground_test`, `texts_test` pass.
- 1.0.1's full run ([report](test-report-1.0.1.md)): host tests and the fuzz pass; the old emulator suites have many stale
  failures that were **not** classified one by one.

## By-hand checklist

- Each of the six nuggets: PLAY on the welcome screen opens it silently; the next PLAY starts it.
- The game: K1 before PLAY changes the level without a sound.
- SONG LEARN and BACKTRACK: REC shows the no-job pop-up; SELECT still sets the tempo.
- SONG LEARN bass and melody tab and roll views: the labels at the left.
- SONG LEARN with HARMONY as your part: the top line reads well; pause: "PLAY: resume".
- Circle: chapter 1 (8 chords), chapter 2 (K2 / K3, the side panels), chapter 3 in F# (K1, ALGORITHM).
- One pass through SONG LEARN, BACKTRACK, SIMPLE SYNTH and the settings.

## Before publishing

See [backlog.md](backlog.md).

## Dropped

**Nothing** of the seven items. A2, A4, A7 and A12-A16 are in the backlog, as asked.
