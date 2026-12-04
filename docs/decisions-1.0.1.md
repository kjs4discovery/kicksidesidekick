# Version 1.0.1 (release candidate): judgment calls

## Budget after each part (release builds; app limit 585,728 B; RAM limit 98,304 B)

| | image | app free (MUST >= 12,288) | RAM free (MUST >= 4,096) |
|---|---|---|---|
| start (0.18.0) | 565,848 | 19,880 | 4,520 |
| Part 1 (the circle of fifths) | 566,296 | 19,432 | 4,584 |
| Part 2 (version 1.0.1) | 566,296 | 19,432 | 4,584 |

CPU is measured on the final package (docs/test-report-1.0.1.md).

## Part 1: THE CIRCLE OF FIFTHS

- **R-01 The other nuggets after their welcome screen** (the plan asked to check and record; **nothing changed**, feature freeze):
  they do **not** all behave like the circle. BASS LAB and COMPING LAB open stopped ("Press PLAY to start", M18).
  CALL & RESPONSE and MAKE IT SAD start the band on that same PLAY. THE MAJOR/MINOR GAME plays its first example on that same
  PLAY. THE CIRCLE OF FIFTHS now opens stopped. The difference is in the audit for you to decide.
- **R-02 One of the plan's examples disagrees with the plan's rule.** "RELATIVE, +1: C -> Em -> D -> **Bm**": by the rule
  (from major: the minor on the inner ring at p+J) the step after D is **F#m**; Bm is D's relative at jump **0**. All the other
  examples follow the rule exactly, so **the rule was built** and the host test checks "C Em D F#m". Please confirm.
- **R-03 Parallel at jump 0 from a minor key:** the panel says "Same home note, 3 notes **higher**" (Cm -> C); the plan's one
  text, "... lower", is true only from major to minor.
- **R-04 Jump 0:** the relative / parallel sentence stands in the ring line's place ("to the minor" / "back to major" is not
  shown as well). "Relative" or "parallel" is told from the two keys (the same 7 notes or not).
- **R-05 The panels keep the plan's direction line** for every landing. With RELATIVE / PARALLEL landings "+: brighter, more
  sharps" can contradict the keys shown (C -> Gm is +1 and gains flats). Listed in the audit.
- **R-06 Banner fonts:** "PLAY: hear the key's chords" is 254 px in the banner's big font (the screen is 240), so chapter 1's
  banner is in the smaller font, wording unchanged. Chapter 3's: "PLAY: every chord of the key, / then of its relative minor",
  the same smaller font.
- **R-07 RELATIVE MINOR's voicing:** each side is its own run: root position first (also the minor's i after the silent bar),
  then voice led. Rows are **13 px** (title 13 px + 8 x 13 = 117 px); name at x 3, numeral at x 38 of the 62 px margin.
- **R-08 Chord names** keep the wheel's spelling (F# major's V is "Db", its vii° "Fdim"), as before. In the audit.
- **R-09 The degree ring** is a 4 x 4 px circle (the fonts have no "°"). The diminished chord's box is the same 34 x 20 px white
  box as the others, at the side and height of its root's outer-ring spot.
- **R-10** `pg_cf_chord` lost its `major_v` argument (nothing uses a major V any more).

## Part 2: version 1.0.1

- **R-11 Identity FM-1_84010001** (the scheme maps cleanly: FM-1_84 + 01 00 01). `fm1_install.py` compares no versions (only the
  package's own checks and the model), so installing over 0.18.0 and going back to 0.18.0 are the same kind of write.
- Release package: `build/1.0.1/fm1acc-1.0.1.fwsc` (a copy of `firmware/app/build/fm1acc-1.0.1.fwsc`).
- "Pop-ups" is ON again after the update (M10.2's rule: the version string changed).
- Beta wording removed from README.md; docs/reference.md says "For firmware 1.0.1". The risk warning and every rollback
  instruction are kept. `fmhub.json` and the website are untouched (listed in the install note).

## Part 4: small bugs fixed (docs/audit-1.0.1.md)

- **R-12** WIPE SONG STORE: the frame ends inside the 144-row canvas. **R-13** the empty song list: the rest is painted, the
  last line moved up. **R-14** "FX..LFO" -> "FX-LFO" in the SONG LEARN help. **R-15** the loop-setting box clears its whole line.
  **R-16** "neighbours" -> "neighbors"; the user docs converted to US spelling (plans and the log left as written).
