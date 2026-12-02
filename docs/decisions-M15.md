# Decisions, Milestone M15 (the user's M14 notes: lights that show what plays, SIMPLE SYNTH views / sync / fills, BASS LAB, COMPING LAB, CALL & RESPONSE, MAKE IT SAD, splash light show), 2026-12-01

Judgment calls the plan (docs/plan-M15.md) did not spell out. Numbered in order made. The user is away for this build; every call is made and recorded here, none is asked.

**M15-01 (Part 0) The push.** The plan and the HANDOFF note are committed (e2e9f67). The tag `pre-m15` is on ff654e6 (the M14 commit, 0.14.0-m14). `git push origin main --tags` failed
("could not read Username": no GitHub credentials), as in M11-M14. Local only; the user pushes: `git push origin main && git push origin pre-m15`.

**M15-02 (Part 1.1) The splash light show.** `splash_keys(now)` in ui.c, called from `lights()` while `ui.splash` (the splash shows 4,000 ms; the show runs from 300 ms to 1,800 ms, so it
ends before the start-up tune's last note and never delays the boot: it is a switch over 5 cases, no waiting). The sequence is picked in `app_ui_init` from `plat_ticks24()` (the 24 MHz
timer, free-running since boot) times a prime, xor `plat_ms()` times a prime: on the unit the boot reaches this point at a slightly different microsecond each power-on. It is
recorded in `player_stats.splash_seq` (0 run up and down, 1 both ends inward, 2 C major arpeggio, 3 sparkle, 4 wave). Costs about 330 B of code, 5 B of RAM. The FM-1's key lights have
on / dim / mid levels, no fade, so "fading" in the sparkle is each key lit for 220 ms and then dark. The arpeggio's keys are C4 E4 G4 C5 E5 G5 (then back down: G4, C4... the table's
first and last steps); the keys' numbers are F3 = 0, so C4 = 7 (and the table lists 7, 11, 14, 19, 23, 26, 14, 7: C, E, G, C, E, G, G, C).

**M15-03 (Part 1.2-1.6)** Sub line "synth & drums". Welcome screens: `pg_hook` tries FONT_L, M, S, XS and takes the first whose wrapped text fits 114 px under the title (the canvas is
144 px tall; the legends sit at 158). The last line is "Press PLAY to continue". The celebration: no mascot, fireworks anywhere across the width, "Great job!" in FONT_L. Key pop-ups on
THEORY pages: the key's name as spelled in the key now ("Eb", "F#": the firmware's fonts carry the letters b and #, not the flat and sharp signs); BASS LAB and COMPING LAB (bt_vp VK_KEY) show
the name without " major" / " minor" (a minor progression: "Am"). Silent controls (a knob with no job: the NOT IMPLEMENTED pop-up through `popup_open`): CALL & RESPONSE's K1-K4 (silent
before), THEORY PLAYGROUND's list (every knob but SELECT). BASS LAB, COMPING LAB and MAKE IT SAD use all seven knobs (K1-K4, PRESETS, ALGO, SELECT); their free buttons already opened the pop-up
(learn_jobs). CALL & RESPONSE's SEQ, EDIT and SELECT-as-a-button likewise.
