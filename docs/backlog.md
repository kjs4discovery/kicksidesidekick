# Backlog

## UI (from docs/audit-1.0.1.md; screenshots there)

- **A2** The controls bar falls back to a tiny all-capitals font when over 236 px (SYNTH, BACKTRACK paused, THEORY list, the
  circle, loop setting). Shorten those bars.
- **A4** THE CIRCLE, KEY CHANGES: "+: brighter, more sharps" can contradict a relative / parallel landing.
- **A7** SYNTH CONTROLS help: left values in tiny capitals, right in mixed case.
- **A12** SYNTH header styles: "1 / 35 PHASE" against "1/11".
- **A13** SONG LEARN list help: "PRESETS -", "ALGORITHM -" rows.
- **A14** About: "built in" / "built-in", "1 yours".
- **A15** The harmony chart's title lacks the part name.
- **A16** Unknown flash chip: the built-in songs are not offered either.

## Tests

- The old emulator suites are stale: on 1.0.1 about 200 checks failed the same way as on 0.18.0, and m2, m3, m4, m5, m7
  crash part-way; m9 timed out on 0.18.0. Classify each, update or retire (docs/test-report-1.0.1.md; logs in build/rc101/).
- tools/rc_test.py: its theory and usb parts were written for 1.0.1's nugget openings; update for 1.0.2.

## To confirm

- 1.0.1 R-02: the plan's example "RELATIVE +1: C Em D Bm" contradicts its rule; the rule was built (... D F#m).

## Before publishing

- The 0xB36014 flash chip on real hardware; V16 units.
- The songs marked "check before publishing", by ear or score.
- The KickSide trademark check; the license.
- The website's guides and JavaScript engine (D036).
- The Firmware Hub files (fmhub.json and so on).
