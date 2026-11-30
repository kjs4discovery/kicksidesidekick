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
