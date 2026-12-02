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

**M15-04 (Part 2) THEORY lights follow the notes.** The cause was the pitch-class masks. Now the player keeps the notes sounding per layer (its `active` set, which already existed to release notes) and
the UI lights `key_bit(note)` of each (SONG LEARN's method; folded into the 27 keys once; BASS LAB's keys are one octave down through ui.oct, so the fold lands there). The note-on lights, the note-off
darkens, so rests are dark. A muted layer's note-ons now also set its bit in `active` (never sent; note-offs release as before), so BASS LAB's YOUR TURN shows the bass note due; COMPING LAB skips a layer
muted with EDIT (`ui.muted`). BASS LAB: one bass key, next note dim when it comes within a beat (`next_key`, the file's next attack through `player_pitch_of`). COMPING LAB: BOTH = bass bright + harmony
voicing at the middle level, HARMONY / BASS one layer, OFF. MAKE IT SAD: the chosen layer's sounding notes (mood, transposition and voicing are the player's, so exactly what is heard; no dim next note).
CALL & RESPONSE: the call lights `key_bit` of the harmonica's note; the response lights the blues scale of ALGO's key, all fully lit, every octave (`blues_mask`). The blues mask was right for all 12
keys (host test in tools/vsynth_test.c); only the two light levels were confusing. Cost: +0 B RAM (player_stats +4 B), the image shrank 224 B.

**M15-05 (Part 3.1-3.3, 3.5) ARP SYNC, LFO SYNC, the main screen's pop-up, fills.** *The grid:* synth.c's drum sequencer tells vsynth (`vsynth_grid`: stopped / started / a bar line at control tick c of the block)
and vsynth counts `g_pos`, the position from the bar line in 1/256 control ticks. ARP SYNC's steps are the arp's own accumulator (the same arithmetic as the drums' `sq_left`), started at the next grid step
(`arp_align`: `arp_left` = the ticks to the next multiple of the step length) when a key is pressed or the arp or the drums start; with the drums off the first key starts the grid (a step now). The
8T rate is on the beat grid (a 16-step bar has no triplet steps). `player_stats.arp_grid_off` is the farthest a SYNC step fell from the grid (control ticks; the test expects <= 2). ARP button: OFF -> SYNC ->
FREE -> OFF, values 0 / 2 / 1 ("Arp: SYNC"); the light follows VP_ARP_ON != 0. An older firmware reads the 2 in a saved preset as out of range and takes the default (OFF) *(recorded as asked)*.
*LFO RATE 128..132* = SYNC 1 BAR, 1/2, 1/4, 1/8, 1/16: one cycle in that division of the 4-beat bar, `bpm x d x 12986` phase units a control tick (5 ppm off), restarted at its peak on every
drum bar line (from `vsynth_grid`); 0.14.0 reads 128+ as out of range and takes the default (0), harmless for a rollback. The page shows "SYNC 1/8" etc. (`vsynth_value_text`).
*PRESETS* on the SIMPLE SYNTH main screen: no pop-up (the other pages keep it). *Fills:* `docs/drum-patterns.txt` has `family NAME PATTERN...` lines (8 families: ROCKPOP, DANCE, FUNK, LATIN, REGGAE,
SHUFFLE, BALLAD, TRIPLE, as the plan's table) and the plan's 24 `fill FAMILY KIND BEATS STEPS` blocks (one bar each); `tools/jam_patterns.py` generates `JAM_FILL[family][FILL1, FILL2, END][16]` (768 B) and the
family number in the pattern record (the old pad byte). The plan said endings land on KICK + SNARE + OHH: five drafts lacked the SNARE (DANCE, LATIN, REGGAE, BALLAD, TRIPLE: the landing step got a SNARE row), the rest were as drafted;
the 3/4 drafts for TRIPLE fit 6/8's 2 x 6 steps as they are (a fill on the last third of the bar), so they were not rewritten. synth.c: a request (`synth_drum_fill`, only while the drums play) starts at the next bar line, replaces
that one bar's hits (the pattern's phase goes on), the ending's bar is followed by the drums stopping. On the drum menu page FX = FILL 1, SCL = FILL 2, ENV = ENDING (pop-ups "Fill 1 at the next bar", "Ending at
the next bar"; with the drums off "Fills need drums"); the page shows 7 rows now and a second hint row.

**M15-06 (Part 3.4) The visualizer box.** 220 x 100 px at y 84 (M14's was 220 x 34), on by default; the preset name moved up (y 34, the BPM line under it at y 69, HOLD at its left) to make room, the drum line is at
y 188. SCL cycles WAVEFORM, EQ, VOICES, STEREO XY, SYNTHWAVE, FIREWORKS, RIPPLES, OFF (the name shows 1 s at the box's top left); the view lasts until power-off (`sy.vw`, kept when the mode is left and entered). All
views draw at 15 frames a second from vsynth's ring (M14's 384 left samples at 11 kHz, plus **384 B for the right channel of the newest 192**: STEREO XY), its voices (`vsynth_voice_info`: note and envelope level) and a
note-on log (`vsynth_note_log`, 8 B; the arp's steps are note-ons too). **New RAM in the whole milestone so far: 512 B** (92,604 -> 93,116; the box's state `vz` about 90 B, the right ring 384 B, stats and logs the rest;
the plan's allowance is 1,200 B in all, 1 KB for the views). EQ: Goertzel (float, the FPU is single precision) on 10 log-spaced bands, 100 Hz .. 4.8 kHz (100 154 236 363 559 859 1,321 2,031 3,122 4,800), a triangle
window over the newest 256 samples; the bar is 1.5 dB a pixel-step from a floor of about 10 in the ring's units to about 3,000; a bar falls 6 px a frame, its cap 1 px. VOICES: 8 meters on a concave scale (quiet
notes still show), the note's name under each ("--" before the voice has played). STEREO XY: dots, the older ones dim. SYNTHWAVE: sun radius 30 + level / 6, striped on its lower 60 %, the glow halo above a level of
12, 6 cross lines scrolling one cell a beat (the BPM), 9 lines to the vanishing point, the horizon flashes white for 3 frames at a note-on. FIREWORKS: up to 4 bursts of 12 particles (M12's directions), height and
colour from the pitch, size 2..4 from the level, 14 frames. RIPPLES: up to 6 flat rings, place across the box from the pitch, 20 frames, a drum hit shakes the surface 1 px for 3 frames. Looked at in the emulator
(8 screenshots, all views): all draw inside the box. The audio interrupt only writes the ring (the UI draws), so the CPU number is the render's: measured in Part 8.

**M15-07 (Part 4, 5) BASS LAB and COMPING LAB.** *Styles:* PASSING NOTES and SMOOTH LINE are appended to `tools/comp_patterns.txt` after BOOGIE-WOOGIE (BASS LAB has 10 styles now; the info texts I_BS8 / I_BS9 follow I_BS7), with the
plan's lines (S / M / B levels), PASSING NOTES at 96 BPM on POP EIGHTHS' drums, SMOOTH LINE at 72 BPM on BALLAD's. *The letter V:* the chord's root, 3rd or 5th (in any octave of E1..A2) nearest the *previous chord's V note*,
the first chord's the root. The plan said "nearest the previous bass note"; with that, a section that plays one level up (a chorus plays tier + 1: the streams of the four levels are built separately) joined its line to another level's
last note and jumped more than a 4th at the boundary (found by comp_test: bt01 bar 28), so the chain is kept at chord level, the same at every level. Within a chord every V is the same note. The level 3 approach note A (a semitone below the next root) is
not part of the chain. Host test (comp_test, 5 progressions x 12 patterns x 3 levels, 300 builds): 2,736 V notes, each a chord tone and at most a 4th (5 semitones) from the last V, the first the root. The info text's example is the POP progression's
real result, not the plan's "C, G/B, Am, F/A" (the nearest rule gives C, G/B, Am/C, F/C there). *BOOGIE-WOOGIE:* `S` (6th) and `7` are the key's own notes: the 6th above the chord's root is 9 semitones if that is in the key's scale (major, or natural minor for a minor
file), else 8; the 7th is 10 if in the scale, else 11 (a root outside the key: the major 6th and flat 7th, or whichever of the two is in the key); on a BLUES backtrack (`scale == BLUES`) they stay 9 and 10. `bass_pick` takes a mode word (bit 0 minor, bit 1 blues:
`bass_mode`). comp_test checks every S / 7 note of every build against the key and the chord (the blues: chord, blues scale, major 6th): 2,928 notes, none clashes. The info texts I_BS7 and I_CP7 say why. *50S:* backtrack 3 is the second item of K1 (POP, 50S, MINOR,
JAZZ, BLUES; skipped when the store lacks it) in both labs. *COMPING LAB's EDIT = PARTS* (BOTH / HARMONY / BASS; pop-up "Parts: HARMONY", the welcome text says: on a piano the right hand is the harmony, the left hand the bass): applied at once (`cl_apply`), as is SEQ's drums;
the progression, pattern, level and key still wait for their bar or phrase, and BASS LAB's LISTEN / YOUR TURN still starts at the next bar. The lights are Part 2's (M15-04).

**M15-08 (Part 6, 7) CALL & RESPONSE and MAKE IT SAD.** CALL & RESPONSE: the chord playing (`chord_name` of the chord at the player's tick, as the file spells it: C7, F7 ...) is drawn at the left of "CHORUS n/3" in FONT_B while the band plays;
welcome, lights, silent knobs, key names and the ending are Part 1 and 2's (M15-03, M15-04). MAKE IT SAD: K2 toggles MAJOR <-> MINOR on every detent, either way (`flip ^= |d| & 1`: a quick turn of several clicks toggles that many times); the DO THIS bar says
"Turn K2: hear the other mood" / "Turn K2 again: hear the original". The song list is the eight songs of D082, in the plan's order, looked up by title (the library has no slug in its list rows: "Happy Birthday to You", "When the Saints Go Marching In", "Auld Lang Syne",
"Oh My Darling, Clementine", "Oh! Susanna", "Scarborough Fair", "Amazing Grace", "Michael, Row the Boat Ashore"), a missing one skipped, the first the default (it was Saints). **Oh! Susanna's tempo: 125 -> 110** (the only song change): `songs/make_songs.py` (the generator of
song.yaml and song.mid: "edit that script, not this file") has tempo=110, `make_songs.py oh-susanna` rewrote the two files: the diff is `tempo_bpm: 110` and the 3 bytes of the MIDI tempo event (the compiler refuses a file whose two tempos differ). The built-in pack takes it from the folder at every build. The pytest suite
(tools/fm1song/tests, 298 tests) passes; it has no golden for Oh! Susanna (its only golden is Amazing Grace's), so nothing was updated there. The two mp3 previews in songs/oh-susanna/previews are still at 125 BPM (regenerating them is not a tempo change: left; the website's copy is at the old tempo too).
The unit's own copy of the song wins over the built-in one: the install note has the re-send command.
