# M18 (0.18.0): judgment calls

## Part 1: the built-in backtracks generated on the FM-1

Measured (release builds, app limit 585,728 B):

| | image | app free | RAM free |
|---|---|---|---|
| before Part 1 (0.17.0) | 577,496 | 8,232 | 4,736 (this build of it: 4,728) |
| the generator, the 42 out of the pack, the old dictionary | 563,608 | 22,120 | 4,600 |
| the dictionary chosen again from the 15 songs | 561,400 | **24,328** | 4,600 |

**Net gain 16,096 B** (planning chat's estimate: 8-12 KB). The generator's code and constants are about 3.1 KB, its table 868 B.
The pack: 15 songs, 8,339 B packed + a 1,148 B dictionary (1 file); before: 22,162 + 3,712 B.
No extra savings were needed.

- **M18-01** New RAM: **128 B**, not 0. A generated backtrack's list row and numerals are made when asked for, into two small
  buffers used in turn (storing them as flash constants would have cost about 2 KB). `bt.c` no longer keeps a row's pointer
  across the next `lib_peek` while sorting.
- **M18-02** `songs/library.txt` is unchanged (it still lists the 42: `fresh_install.sh` and the website use it);
  `builtin_pack.py` packs only the songs, and `bt_pack.py` refuses a list that is not `backtracks.tsv`'s rows in order.
- **M18-03** The byte-for-byte check runs inside the build (`bt_pack.py`, skipped only when nothing it reads has changed), so a
  difference fails the build step. It needs a laptop C compiler.

## Part 2: fixes everywhere

- **M18-04 The knob leak.** Screens that did not read every encoder, so turns waited for the next screen: SIMPLE SYNTH's SET
  (K1-K4, PRESETS: the reverb case), HELP (all) and drum MENU (all but SELECT); outside SYNTH: the GLO help outside the
  nuggets, the SETTINGS and Views screens, the About page, the WIPE question, the splash. SYNTH's SAVE screen, the pop-ups, the
  nuggets' info windows and the mode screen already drained their own. Fix: **one drain after every frame's input**
  (`ui.c input`), and the separate drain loops removed. No screen that reads a turn later than its frame exists.
- **M18-05 Welcome screens:** only PLAY, HOME and GLO act. The keys are silent there too, and OCT- / OCT+ do nothing ("knobs,
  keys and other buttons do nothing").
