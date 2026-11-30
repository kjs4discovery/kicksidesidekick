# Step M12 install: 0.12.0-m12, THEORY PLAYGROUND

**This build is for trying out. It is NOT for the Firmware Hub and NOT for the website.** Nothing was installed by Claude; the commands below are yours to run.

- Package: `build/step-M12/fm1acc-0.12.0-m12.fwsc`, sha256 `dad51f2870fdbabe15d78c40f48facfe6f1cb0e050e10c578af5ae3f2ff7b83f`, identity FM-1_84001200, 611,527 B (the same sha256 in two builds).
## Install (writes the app and staging area only; you run it)

1. Check the package:
   ```bash
   sha256sum build/step-M12/fm1acc-0.12.0-m12.fwsc
   ```
   It must give `dad51f2870fdbabe15d78c40f48facfe6f1cb0e050e10c578af5ae3f2ff7b83f`.
2. Install it over 0.11.0 (nothing to send; presets and settings stay; pop-ups are ON after the update):
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M12/fm1acc-0.12.0-m12.fwsc
   ```
3. Check (read-only): `--info` should say `FM-1_84001200  [running]` and the splash `v0.12.0-m12`:
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py --info
   ```

- Tests (final package): pytest 298 passed, goldens identical; make_songs changed no file; store, builtin, upreset, vsynth (LEVELS=1) and playground host tests pass; m12 parts 1-6 pass (audio of SONG LEARN and BACKTRACK sample-identical to 0.11.0; m104 p1/p3/p4 and m11 p2 pass; 0.11.0's package boots on 0.12.0's flash). Report: build/emu/m12-final/report.md. Not run: m51, m5-m10's full suites and every-song play-throughs (no store, song or USB change).
- Budget: app space free 16,476 B (MUST 16,384; margin 92 B), RAM free 7,232 B (MUST 4 KB), CPU 20-24 % (limit 60 %). Nothing from the drop list was dropped.

## Rollback

- To 0.11.0 (sha256 `b5245acb7170566e25ad98a004340b4066f88b731b4af85f48c6419ff94be8d8`; check it with `sha256sum`), you run:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M12/rollback/fm1acc-0.11.0-m11.fwsc
  ```
- To 0.10.7 (sha256 `ba70e1c02e276ecc1673330899200a38b5d688d0cffabaec88be9c374151dfad`), you run:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M12/rollback/fm1acc-0.10.7-m104.fwsc
  ```
- Back to stock any time:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py backups/stock-firmware/FM-1_015.fwsc
  ```
- Code restore point: git tag `pre-m12`. Push (no credentials here), you run:
  ```bash
  git push origin main && git push origin pre-m12
  ```

## By-hand checklist

- **BE THE BASS PLAYER:** Is it fun? Is the goal clear without reading? Does the celebration feel good or too long? Does the 150 ms window feel fair with the FM-1's keys?
- **MAKE IT SAD:** Is the major / minor difference clear on each song (K1: Happy Birthday, Saints, Oh! Susanna)? Does the face easing feel right? Is "next bar" too slow?
- **FILL THE GAP:** Are the gaps long enough at 92 BPM? Are the blue notes' lights easy to tell apart?
- Both bars (DO THIS on top, controls at the bottom) readable on the real screen? GLO help useful?

Which nugget ideas should come next? (The vault keeps the list.)
