# Step M13 install: 0.13.0-m13, COMPING LAB

**This build is for trying out. It is NOT for the Firmware Hub and NOT for the website.** Nothing was installed by Claude; the commands below are yours to run. Nothing is sent to the unit (no songs, no USB commands).

- Package: `build/step-M13/fm1acc-0.13.0-m13.fwsc`, sha256 `2f57cc2dfaed912ba8025080f89cd9adc0366d4cdb9df990748f6eaa3c4484e0`, identity FM-1_84001300, 611,527 B (the same sha256 in two builds).

## Install (writes the app and staging area only; you run it)

1. Check the package:
   ```bash
   sha256sum build/step-M13/fm1acc-0.13.0-m13.fwsc
   ```
2. Install it over 0.12.0 (presets and settings stay):
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M13/fm1acc-0.13.0-m13.fwsc
   ```
3. Check (read-only): `--info` should say `FM-1_84001300  [running]`, the splash `v0.13.0-m13`:
   ```bash
   .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py --info
   ```
4. Open it: mode screen, THEORY PLAYGROUND, SELECT to the fourth item, COMPING LAB, PLAY. It needs backtracks 1, 15, 20 and 24 (built in).

## Tests and budget (D079: only the new section)

- comp_test.sh (host): 365,362 checks, 0 failures. m13_test.py parts 1-6 (emulator, once, on this package, via the test-runner): ALL PASS (report: build/emu/m13/report.md). CPU worst 25 % (limit 60 %).
- App space free **10,316 B** (MUST 10,240; margin 76 B; M12 had 16,476), RAM free 6,816 B (MUST 4 KB).
- **Dropped for the budget** (docs/decisions-M13.md M13-04..06): the per-level "what changed" lines, ALBERTI and STRIDE (commented out in `tools/comp_patterns.txt`), and, beyond the plan's list, the key lights, the Roman numerals under the chords and the BLUES "1/3" label.
- **Not run:** the regression suites (D079; the full suite before a publish; m12_test is out of date: the list now has four items). Not heard: no audio was listened to (no ears here), see the checklist.

## Rollback

- To 0.12.0 (sha256 `dad51f2870fdbabe15d78c40f48facfe6f1cb0e050e10c578af5ae3f2ff7b83f`), you run:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py build/step-M12/fm1acc-0.12.0-m12.fwsc
  ```
- Back to stock any time:
  ```bash
  .venv/bin/python -I firmware/vendor/fm1-base/bsp/tools/fm1_install.py backups/stock-firmware/FM-1_015.fwsc
  ```
- Code restore point: git tag `pre-m13` (on d6a9dec). Push (no credentials here), you run:
  ```bash
  git push origin main && git push origin pre-m13
  ```

## By-hand checklist

- Does each pattern sound like its style at each level (K2, K3)? Which to re-write by ear? Edit `tools/comp_patterns.txt`, then `.venv/bin/python -I tools/comp_patterns.py`, rebuild.
- Does each level add one clear thing you can hear and see?
- Are the squares easy to follow (RH / LH rows, the playhead, the degrees)? Is the screen legible?
- Do the drums (SEQ) fit, and are they quiet enough?
- BOOGIE-WOOGIE over MINOR and JAZZ (K1): does the minor 3rd / flat 7th line sound right? If not, say so and it gets limited to POP and BLUES.
- Does a K2 / K3 change land at the next bar, a K1 change at the next phrase? Are the pop-ups and "NEXT: ..." clear? Is GLO help useful?
- Is it worth the space to bring back the key lights, the numerals, ALBERTI, STRIDE?
