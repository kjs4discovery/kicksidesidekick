# 1.0.1 UI audit (docs/plan-1.0.1.md Part 4)

**1.0.2:** A3, A5, A6, A8, A9, A10, A11 are **fixed** (docs/decisions-1.0.2.md). A2, A4, A7 and A12-A16 are in docs/backlog.md.

From the emulator screenshots of every mode (tools/rc_test.py and the m18 suite) and from the code. Screenshots are in
docs/audit-1.0.1/ (`before-*` = before the fix). "Reported" = **not changed** (feature freeze): yours to decide.

## Top 10 for you

1. **A2** The controls bar silently switches to a tiny all-capitals font when its text is too long (SYNTH, BACKTRACK paused,
   THEORY list, the circle, loop setting): two looks for the same bar.
2. **A3** REC is a tempo control in SONG LEARN and BACKTRACK, though D021 / controls.md say REC is unused.
3. **A4** THE CIRCLE, KEY CHANGES: "+: brighter, more sharps" can contradict a relative / parallel landing (C to Gm gains flats) (R-05).
4. **A5** After the welcome screen the nuggets start differently: some open stopped, some start the band or an example (R-01).
5. **A6** Chord names use the wheel's spelling: F# major's V is "Db", its vii "Fdim" (R-08).
6. **A7** SYNTH CONTROLS help: the left column's values are tiny capitals, the right column's mixed case.
7. **A8** BASS and MELODY tab views: the held-note bar covers the string labels at the left edge; the roll's "C4" is clipped.
8. **A9** The same thing is named differently: "PRESET sound" / "PRESETS", "HARM" / "HARMONY", "HOME hold: modes" / "HOME held: mode".
9. **A10** "CNT" on the SONG LEARN play screen (count-in) and "PLAY: on (count-in, bar 0)" when paused are cryptic.
10. **A11** A chapter's pop-up in THE CIRCLE OF FIFTHS shows the old chapter frozen behind it.

## All findings

| # | severity | mode, screen | what is wrong | screenshot | suggested fix / state |
|---|---|---|---|---|---|
| A1a | BUG | settings, WIPE SONG STORE | the frame lost its bottom edge (a canvas taller than the 144 rows it holds) | audit-1.0.1/before-modes-wipe.png | **fixed** (R-12) |
| A1b | BUG | SONG LEARN, empty list | rows below 176 not repainted; the last line clipped by 1 px | (from the code: draw_list_empty) | **fixed** (R-13) |
| A1c | BUG | SONG LEARN, CONTROLS help | "FX..LFO" runs into "your part, volume" | audit-1.0.1/before-learn-help.png | **fixed**: "FX-LFO" (R-14) |
| A1d | BUG | SONG LEARN, setting a loop | the "LOOP: SET A" box leaves the end of the tempo line showing | audit-1.0.1/before-learn-loop.png | **fixed** (R-15) |
| A1e | INCONSISTENT | THEORY, circle information | UK "neighbours" on screen among US texts | | **fixed**: "neighbors"; user docs converted to US spelling too (R-16) |
| A2 | INCONSISTENT | several, the controls bar | over 236 px the bar falls back to the tiny capitals font (draw_legend) | audit-1.0.1/synth.png | shorten those bars so all stay mixed case |
| A3 | INCONSISTENT | SONG LEARN, BACKTRACK | REC works as a tempo mode (reference.md says so too); D021 / controls.md: REC unused | audit-1.0.1/learn-rec.png | decide: keep and amend D021, or remove |
| A4 | INCONSISTENT | THEORY, circle ch. 2 | the direction line can contradict relative / parallel landings | | word the line from the notes gained, not from the jump's sign |
| A5 | INCONSISTENT | THEORY, after the welcome | circle, BASS LAB, COMPING LAB open stopped; CALL & RESPONSE, MAKE IT SAD, MAJOR/MINOR start sound | | open all stopped |
| A6 | POLISH | THEORY, circle | enharmonic chord names follow the wheel ("Db" as F#'s V, "Fdim") | | spell from the key (C#, E#dim) |
| A7 | POLISH | SYNTH, CONTROLS help | two fonts / cases in one table | audit-1.0.1/synth-help.png | shorten the left values |
| A8 | POLISH | SONG LEARN, bass and melody views | string labels under the held bar; "C4" partly clipped on the roll | audit-1.0.1/learn-view-1-1.png | a left margin for the labels |
| A9 | INCONSISTENT | SYNTH, BACKTRACK | "PRESET sound" (bar) vs "PRESETS" (panel); "HARM" vs "HARMONY"; "HOME hold: modes" vs "HOME held: mode" | audit-1.0.1/synth.png | one name each (check bar widths) |
| A10 | POLISH | SONG LEARN, play screen | "CNT"; paused text "PLAY: on (count-in, bar 0)" | audit-1.0.1/learn-paused.png | "COUNT-IN"; "PLAY: go on" |
| A11 | POLISH | THEORY, circle chapters | the pop-up freezes the previous chapter behind it | | redraw the new chapter first |
| A12 | INCONSISTENT | SYNTH, header | "1 / 35 PHASE" beside "1/11" styles | audit-1.0.1/synth.png | one style |
| A13 | POLISH | SONG LEARN, list help | "PRESETS -", "ALGORITHM -" rows | audit-1.0.1/learn-list-help.png | drop the rows or say "no job" |
| A14 | POLISH | settings, About | "built in" / "built-in"; "1 yours" | audit-1.0.1/modes-about.png | "built-in", "1 of yours" |
| A15 | POLISH | SONG LEARN, chart | the harmony chart's title lacks the part name bass and melody have | audit-1.0.1/learn-view-2-0.png | add it |
| A16 | POLISH | unknown flash chip | no built-in songs either ("NO SONG STORAGE"); documented in reference.md | audit-1.0.1/boot-learn-c84017.png | built-ins live in the app: could still be listed |

## Checked and found in order

- Every banner's width (all fit 240 px).
- Version strings: splash and About show 1.0.1; the identity is FM-1_84010001.
- Level jumps and stuck notes: see docs/test-report-1.0.1.md (tools/rc_test.py, the soak part).
- Not checked: how anything sounds by ear; the screen on real hardware; every pop-up for every unused control one by one
  (covered where the m-suites cover them).
