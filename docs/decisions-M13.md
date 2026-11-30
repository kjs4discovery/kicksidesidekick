# Decisions, Milestone M13 (COMPING LAB), 2026-11-30

Judgment calls the plan (docs/plan-M13.md) did not spell out. Numbered in order made. The user is away for this build; every call is made
and recorded here, none is asked.

**M13-01 (Part 0) The push.** The plan and the HANDOFF note are committed (4ccad3d). The tag `pre-m13` is on d6a9dec (the M12 commit, 0.12.0-m12).
`git push origin main --tags` failed ("could not read Username": no GitHub credentials), as in M11 and M12. Local only; the user pushes:
`git push origin main && git push origin pre-m13`.

**M13-02 (Part 0) Baseline.** Nothing in firmware/ differs from d6a9dec, so the baseline is M12's recorded release build: image 569,252 B =
**16,476 B app space free**, RAM .data+.bss 91,072 B = 7,232 B free, CPU 20-24 %. The budget for this milestone: app free >= 10,240 B (so at most
6,236 B added; the plan's target for COMPING LAB is 6 KB), RAM free >= 4 KB, CPU <= 60 %.

**M13-03 (Part 1/2) Engine.** COMPING LAB is BACKTRACK's engine again (bt_load, bt_live, bt_plan, the seamless swap): `bt.style` is the pattern (a row of
`COMP_PATS`, 0..7), `bt.cplx` the level, `bt.prog` one of the four backtracks (numbers 1, 15, 24, 20 by their `number`, found in the list at entry; one that
the store lacks is skipped by K1; none: "Needs backtracks"). gen.c gets `song_comp_use(p)`: it builds a `band_style` in RAM (340 B) from the pattern (RH strings
-> harmony layer CLOSE voicing, LH strings -> bass layer, the DRUMS rows -> drums; tier 4 = tier 3) and `bt_harmony` / `bt_bass` / `bt_drums` read it instead of
`BAND_STYLES[s->style]`; in this mode the drums have no crash and no fill (the same groove at every level, as the plan says). `bt_prepare` calls it before
`song_restyle` (the note counts) and clears it after the builds, so BACKTRACK, SONG LEARN and every song file are byte for byte as before (comp_test builds
nothing without it). The bass letters `S` (6th, root + 9) and `7` (flat 7th, root + 10) are new in gen.c's `bass_pick`; `T` is the chord's own 3rd (minor over a
minor chord: `third_above`). The edits to bt.c are one-liners that read `pg.on && pg.nug == 3`: the style's tempo, the pattern's name in the pop-up and the NEXT
text, the pop-up titles. The metre is always 4/4 (song_restyle(4, 4)); a swung pattern is on a triplet grid (steps 3), so it swings over any progression.

**M13-04 (Part 2) Budget: the first drop, the WHAT lines.** The first build with everything in left 7,036 B (the MUST is 10,240). The per-level "what changed" lines
cost 1,136 B: dropped (the plan's first item). They stay in tools/comp_patterns.txt and in the Python module; `COMP_WHAT` (comp_patterns.h, default 0 from the
generator) puts them back into the firmware, and `cl_about` does not show them: with them dropped the about line is the pattern's ABOUT, or "NEXT: ..." while a
change waits.

**M13-05 (Part 2) Budget: ALBERTI and STRIDE.** Dropped next, in the plan's order (together 384 B): commented out in tools/comp_patterns.txt (remove the "# " of every
line of one to put it back). The table has 8 patterns: BALLAD, POP EIGHTHS, TRESILLO, CHARLESTON, BOSSA NOVA, REGGAE SKANK, FUNK STABS, BOOGIE-WOOGIE. Because of it the
plan's test "ALBERTI with SEQ shows the pop-up" has nothing to run on; the pop-up ("No drums for classical") is still in the code for a pattern with no DRUMS line.

**M13-06 (Part 2) Budget: beyond the plan's list.** Still 1.3 KB over after M13-04 / M13-05, so the least costly screen extras went, each recorded: the **key lights**
(the notes sounding now, right hand bright, left hand middle: 176 B), the **Roman numerals** under the chord names (144 B) and the **"1/3" line label** of the BLUES
strip (about 70 B). The grid, the settings line and the instruction bars are all in. Smaller savings, none of them visible: BACKTRACK's value pop-ups (`bt_vp`) and
NEXT text (`bt_next_text`) are used for the progression, level, key, tempo and pending changes (so the pop-ups read "Progression: 15 MINOR POP", "Level: BUSY" /
"Style: CHARLESTON, at the next bar" / "Key", "Tempo", and "NEXT: STYLE BOSSA NOVA", "NEXT: COMPLEXITY BUSY"); the screen functions are not `noinline`; THEORY
PLAYGROUND's list is one 144-row canvas with rows of 29 px (the canvas holds 144 rows); the chord strip's bars are the loop's (8 for a 4-chord progression, so it
shows the same four boxes twice; 12 for BLUES, three lines); the pop-up for an absent backtrack has no second line. Release image 575,412 B = **10,316 B free**
(MUST 10,240: a margin of 76 B), RAM .data+.bss 91,488 B = 6,816 B free (the 340 B table is in it).

**M13-07 (Part 2) Timing.** BACKTRACK's swap puts the progression, style and structure at a phrase boundary and the key and complexity at a bar line. For COMPING LAB
only the progression waits for a phrase (a bar of the loop that is a multiple of 4, or the wrap); the pattern, level and key land at the next bar line (`bt_plan`
reads `pg.nug == 3`), so a K2 turn is heard within about a bar. They are swaps of a prepared version (about 54 ms to build), so they wait the knobs' 300 ms idle time
and BACKTRACK's 250 ms planning lead: a turn in the last half second of a bar goes to the bar after. The hands (K4) and the drums (SEQ) are the mute mask, changed at
the next bar line by `comp_tick` (at once while stopped); their pop-ups show the value at once. The tempo is a SELECT turn at once; K2 puts the pattern's default
tempo in at once (not at the bar the pattern lands in) unless SELECT has been turned (BACKTRACK's `bpm_turned`).

**M13-08 (Part 2) Sound.** Both hands GM Acoustic Grand (`player_kit(0, 0, 0)`: the STUDIO drums route, bass and harmony programs 0 = Acoustic Grand Piano). The drums
are at 50 % (`player_quiet(1, 50)`, the setting's higher QUIET step) and play the pattern's own DRUMS line; off by default (mute bit 0). The keys play whatever sound
BACKTRACK last had (4 voices, vsynth). The melody layer is muted (bit 3).

**M13-09 (Part 2) Screen** (240 x 240, y): DO THIS bar 0-55 (as the nuggets'); the settings 56-85 (two lines of the small font: "POP | C | 104 BPM | DRUMS OFF",
"BOSSA NOVA | BUSY | BOTH"; "|" separates the fields: the font has no middle dot); the chord strip 86-115; the rhythm grid 117-171 (beat labels, the RH row, the LH row;
squares 10 px wide at 12 px pitch for 16 steps, 14 at 16 for 12; the playhead is a white outline round the column, its filled squares flash white; the LH squares
carry R 3 5 8 A 6 b7; a ghost is a 3 px dot; a held step is a darker fill; a silent hand's squares are the outline colour); "BAR 1/2" / "BAR 2/2" at the right of the
grid for a two-bar pattern; the about line 172-187; the controls bar (two rows, the nuggets' draw_legend): "K1 prog | K2 style | K3 level | K4 hands | PLAY" and
"SEL tempo | PRESETS key | SEQ drums | HOME" in the small font (the bar text is the plan's; GLO is not on it, it is the help button as everywhere). GLO is the help: the
HOOK screen again ("What is comping?", "Try styles, levels, hands.") with the same two rows. The DO THIS bar: "Press PLAY to start" while stopped, else "Turn K2 for a
new style, K3 for more notes", after four turns of K1-K3 "Try K4: one hand at a time", after a K4 turn "SEQ adds drums". The mode screen's sub line still reads
"3 nuggets" (three nuggets and the lab). SEQ is not lit on the panel (the light edit cost 12 B).

**M13-10 (Part 2) Defaults.** COMPING LAB opens stopped on POP, POP EIGHTHS, MEDIUM, both hands, drums off, key C, the pattern's tempo, every time (nothing is kept
between visits). K1 steps the present progressions in order POP, MINOR, JAZZ, BLUES and counts every click of a fast turn.

**M13-11 (Part 2) BOOGIE-WOOGIE's musical guard.** The plan asks to listen over MINOR and JAZZ in the emulator's audio. This session has no ears: the audio was not
heard. What was checked instead (tools/comp_test.sh, 365,362 checks): every bass note over every one of the four progressions is the right pitch for its letter, `T`
is the minor 3rd over a minor chord and the major 3rd over a major or dominant chord, `S` and `7` are the 6th and flat 7th in all 12 keys. Over MINOR the walk is R, minor 3rd, 5th, 6th, flat 7th: a Dorian line, which suits a minor boogie; over JAZZ the flat 7th meets the maj7 chords' major 7th (a blue note, sounds bluesy
or sour by taste). BOOGIE-WOOGIE is therefore **not limited** to POP and BLUES; the by-hand checklist (docs/step-M13-install.md) asks for exactly this listen.

**M13-12 (Part 3/4) Tests (D079).** Only the new section: tools/comp_test.sh (host: the table, S and 7 in 12 keys, 96 builds) and tools/m13_test.py (emulator, parts 1-6:
the open / HOME / the three nuggets' smoke checks, 4 progressions x 8 patterns x 3 levels audible with no halt, the squares drawn = the pattern's (pixels) and the notes
sent = the pattern's (the note log), the hands, SEQ, PRESETS, SELECT, the timings, the DO THIS stages, the CPU, the screenshots), once, on the final package by the test-runner
subagent. The regression suites (m51, m5-m12, the song play-throughs, song_fuzz, the store tests) were **not run**: D079 (the full suite before a publish). The m12 test
still expects three items in the list (it asserts the list's clamp at 3): it is out of date for 0.13.0 and was not run.

**M13-13 (Part 4) Version.** 0.13.0-m13, identity FM-1_84001300, package build/step-M13/fm1acc-0.13.0-m13.fwsc, sha256
2f57cc2dfaed912ba8025080f89cd9adc0366d4cdb9df990748f6eaa3c4484e0 in two builds (to be confirmed after the last change). Not for the Firmware Hub or the website.
