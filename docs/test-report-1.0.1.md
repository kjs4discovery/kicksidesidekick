# 1.0.1 test report (not completed: 1.0.1 was superseded by 1.0.2 before the classification was finished)

Package tested: sha256 3c10a450a0e7eef4aa4f466586a492b76d0e762f2cbc86db69a31c59e058f72b (Part 2 build). The old emulator suites were
also run against 0.18.0 as a baseline. Raw logs: build/rc101/ (not in git).

| suite | covers | result on 1.0.1 | notes |
|---|---|---|---|
| host: btgen, builtin, comp, playground, rnd, store, texts, upreset, vsynth (with vsynth_record), pytest tools/fm1song (298) | the C logic and the laptop tool | all pass (E: none) | vsynth 297 s |
| tools/song_fuzz.sh 660 s | the song reader | pass: 186,000 files, no sanitizer report | |
| m10_flash | settings sector | pass (6/0) | |
| m6 m8 m10 m101 m11 m13 m15 m101_flash m51 m104 m12 m14 m16 | earlier milestones | fail, **the same checks as on 0.18.0** | not introduced by 1.0.1; not classified one by one (backlog) |
| m17 | M17 | 26 fail, 24 as on 0.18.0 | the 2 new ones: S (plan-1.0.1 Part 1: the circle opens stopped) |
| m18 | M18 | 4 fail, 0 on 0.18.0 | S, all four: plan-1.0.1 Part 1 (opens stopped; 8 chords) |
| m9 | M9 | 31/8 on 1.0.1 | the 0.18.0 baseline timed out (90 min): not compared |
| m2 m3 m4 m5 m7 | M2-M7 | crash in an old group, report lost | not classified; no baseline (backlog) |
| tools/rc_test.py (on the build with R-12..R-16, sha256 e92e87f0…; soak 30 min, CPU worst 38 %) | end-to-end, soak, update / rollback | boot, modes, backtrack, synth, settings, update, soak, cpu pass; learn, theory, usb fail | theory "jumps (maj-2)": E, the test turned 3 clicks for 2 (fixed). usb: S (BASS / COMPING LAB open stopped, M18). learn "harmony muted: 0 held back" and CALL & RESPONSE "celebration 0": not yet explained (looked at in 1.0.2's smoke test) |

The update transfer itself and the update loader are not emulated: update / rollback is shown by composing flash images.
