# Decisions, Milestone M16 (v0.16.0: room again; the user's M15 notes; THE CIRCLE OF FIFTHS; THE MAJOR/MINOR GAME), 2026-12-02

Judgment calls the plan (docs/plan-M16.md) did not spell out. Numbered in order made. The user is away for this build; every call is made and recorded here, none is asked.

**M16-01 (Part 0) The push.** Plan and HANDOFF note committed (1b843a4), tag `pre-m16` on 98e4525. `git push` failed ("could not read Username": no GitHub credentials), as in M11-M15. The user pushes: `git push origin main && git push origin pre-m16`.

**M16-02 (Part 1) Savings, measured on release-shape builds** (start 567,624 B image = 18,104 B free):

| Step | Image | Saved |
|---|---|---|
| 1.1 COLD (clang `minsize`; this clang 4.0.1 has no per-function `optimize("Os")`) on the non-interrupt functions of synth.c, vsynth.c, player.c (firmware/app/cold.h) | 566,728 | 896 |
| 1.3 band_styles.h packed (each distinct bar once, a tier = 20 bar numbers; gen.c expands one style into the buffer COMPING LAB's patterns already used: no new RAM). All 880 entries verified equal to the old header | 564,584 | 2,144 |
| 1.3 jam_patterns.h packed (instrument mask + a row number a bar; 2 bits a step). All 940 step words verified equal | 563,400 | 1,184 |
| 1.2 help screens (CONTROLS x5, SYNTH CONTROLS) as table texts, the texts byte-pair coded instead of LZ77 | 561,656 | 1,744 |
| **Part 1 in all** | **561,656** | **5,968 -> 24,072 B free** |

RAM unchanged (.data+.bss 93,116 B).

**M16-03 (Part 1.2) What did not move.** Help tables with the old LZ77 packer were measured first: +128 B (as M14-05 found), so the packer was changed (byte pairs, 128 codes, decoder in texts_gen.h; builtin.c's LZ77 stays for the song library). Hint rows and short pop-up strings stay literal: each moved string costs about 10 B of call code and index against about 20 B saved on 40 characters, and the compiler already merges duplicate literals in the one unity unit (so merging duplicates across ui.c / playground.c / comping.c saves nothing).

**M16-04 (Part 1.3) Not packed / dead code.** COMP_PATS (about 400 B possible) left as is. Dead code from M11-M15: `-ffunction-sections --gc-sections -fdata-sections` and the unity's static elimination already drop unreferenced code; vsynth_scale_mask is still used (BACKTRACK's scale views, the blues mask). RIPPLES goes in Part 4.1.
