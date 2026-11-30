# Decisions, Milestone M12 (THEORY PLAYGROUND), 2026-11-30

Judgment calls the plan (docs/plan-M12.md) did not spell out. Numbered in order made. The user is away for this build; every call is made
and recorded here, none is asked.

**M12-01 (Part 0) The push.** `git push origin main` and `git push origin pre-m12` fail here ("could not read Username": no GitHub
credentials), as in M11. The tag `pre-m12` is local (on b07d70f, the M11 commit); the user pushes: `git push origin main && git push origin pre-m12`.

**M12-02 (Part 0/1) Baseline and space freed.** Dev build before any change (the M11 tree): image 568,900 B, app space free 16,828 B
(capacity 585,728 B), RAM .data+.bss 90,496 B (7,808 B free). After Part 1 (M11's THEORY removed, a stub in its place, plus the player's new
mood / gap / note-log code): image 561,556 B (**7,344 B freed**, app space free 24,172 B), RAM 90,976 B (7,328 B free: the player's 128-entry
note-on log costs 528 B). That leaves **7,788 B of code** for THEORY PLAYGROUND if the MUST of 16,384 B free is to hold.

**M12-03 (Part 1) What was removed, what stayed.** Removed: lesson.c/h, theory.c, tools/lesson_test.c/.sh (the lesson table, the step screen, the WAIT
machinery, the knob-per-step logic). Kept: the mode screen's third row and V_TLIST's slot (view numbers did not shift), BACKTRACK's choices saved on
entering and given back on leaving, the "not implemented" pop-up (its text for a knob turn is now "NOT IN THIS NUGGET"). The player-stats words M11's THEORY used
(15 words and two 112-byte texts) are reused in place by the `pg_*` words, so every older test's offsets are unchanged.

**M12-04 (Part 2) Engine.** BASS and SAD open a SONG LEARN song with lib_open + open_play (the song room is the same as BACKTRACK's, bt.on stays 1,
the keys play a vsynth preset on 4 voices); GAP opens backtrack 20 through bt_load (SHUFFLE, MEDIUM, 92 BPM, loop on). Keys' sounds: BASS = DRIVE BASS (the stock
preset nearest a bass; GM fingered bass on EAS was not used because BACKTRACK's keys route is vsynth), SAD = E-PIANO, GAP = E-GUITAR (it suits the blues).
OCT keeps its setting (BASS does not move it).

**M12-05 (Part 2) Player hooks.** In player.c, off by default (SONG LEARN and BACKTRACK are sample for sample as in 0.11.0, checked in m12p5):
`player_mood`: the remap is applied in `pitch()` (layers 1..3, not the drums) relative to the song's key_root. **No hung notes: the sounding notes of
layers 1..3 are released at the switch** (at the next bar line, inside the audio block that holds it; at once while stopped or paused) instead of latching the
remap per note. A note held across the bar line is therefore cut at the line when the mood changes (a tied note's off can in theory silence a new note of the same
mapped pitch: not seen). `player_gaps`: a gap mask (origin tick + the pure rule in playground.h); note-ons in the silent half-bar are withheld on all layers and the
gap's start cuts the sounding notes. A 128-entry note-on log (tick, note as sent, layer) in the stats serves the tests (528 B of RAM).

**M12-06 (Part 2/3) Controls.** PLAY while playing stops and keeps the progress; PLAY again starts from the loop's start (with the count-in as set). SELECT (the
button) restarts the nugget from its HOOK. SAD's K1 reopens the song and, if it was playing, restarts it at once without a count-in; SAD's K2 turns right =
MINOR, left = MAJOR (a two-way switch). The knobs' pop-ups: "Song / HAPPY BIRTHDAY", "Mood / MINOR". K3, K4, PRESETS, ALGORITHM, SELECT's turn and K1/K2 of the other
nuggets show "NOT IN THIS NUGGET" (pop-up). In a pop-up's time the clock (goals, lights) keeps running.

**M12-07 (Part 3) Goals.** BASS: the press is judged at the audio position (player_tick(0)); the target bar is the nearest bar line; at the loop's wrap the
target is the song's first bar. Presses count only while PL_PLAYING (not in the count-in). SAD: the goal watches the mood that SOUNDS (published by the player), so the
face, lights and goal follow the band, not the knob; fewer than 4 bars of MINOR then back starts the goal over; the goal fires once. GAP: a gap is filled by one or more
notes in it; presses outside a gap play and count for nothing; "gaps filled" shows 4 dots. The AHA lasts 3 s from the goal; the key-light sweep is its first second.

**M12-08 (Part 3) Screens.** DO THIS bar: black FONT_M text on an amber bar (flashing amber/white for GAP's "YOUR TURN"), two lines at most (the same size as BACKTRACK's
pop-up value text; no line is ever set smaller). Controls bar: two draw_legend rows (FONT_XS, button names amber): BASS and GAP "OCT-/OCT+ octave, PLAY start|stop,
SELECT restart, GLO help, HOME back"; SAD "K1 song, K2 major/minor, PLAY .., SELECT restart, GLO help, HOME back" (SAD's list omits OCT-/OCT+, which also works:
it did not fit in two rows). The picture is 132 rows (y 56..187). The mood face has no accent marks: ">" for the lowered notes ("B>Bb  E>Eb"), because the fonts
have no flat sign. The list shows the nugget name (FONT_B) and its question (FONT_XS). The mode row: "THEORY PLAYGROUND" in one 20 px row, sub line "3 nuggets".
**GLO (help)** is the nugget's HOOK screen again (the question, what you do, the controls, "any button: back" in the label) instead of a separate text page: it saved about 1.3 KB.

**M12-09 (Part 3/4) Budget.** The first full build left 14,172 B (MUST 16,384). Savings, in this order, none of them a nugget or the plan's drop list: the help
reuses the HOOK screen (M12-08); the controls bar uses draw_legend instead of its own segment drawing; text wrapping is a two-line split; the picture drawing is simpler
(one pulse disc, not an equalizer); the screen functions are `noinline` (the compiler's inlining made the unity build larger); the hashes of the bar texts are pointer
compares. **No drop-order item was dropped: the fireworks, the key-light sweep and the HOOK screens' second line are all in.** Final: release image 569,252 B =
**16,476 B free** (a margin of 92 B), RAM .data+.bss 91,072 B = **7,232 B free** (MUST 4 KB).

**M12-10 (Part 4) Version.** 0.12.0-m12, identity FM-1_84001200, package build/step-M12/fm1acc-0.12.0-m12.fwsc, sha256
dad51f2870fdbabe15d78c40f48facfe6f1cb0e050e10c578af5ae3f2ff7b83f in two builds. Not for the Firmware Hub or the website.
