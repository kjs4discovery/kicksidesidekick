# Decisions, Milestone M14 (making room; fixes in every mode; SIMPLE SYNTH; THEORY PLAYGROUND reworked), 2026-12-01

Judgment calls the plan (docs/plan-M14.md) did not spell out. Numbered in order made. The user is away for this build; every call is made and
recorded here, none is asked. Nothing was dropped from the plan's drop order (the budget was never in danger: 23,784 B free at the end);
the install note's "Dropped" list says so and lists the smaller departures.

**M14-01 (Part 0) The push.** The plan and the HANDOFF note are committed (bd56131). The tag `pre-m14` is on 7e7663f (the M13 commit, 0.13.0-m13).
`git push origin main pre-m14` failed ("could not read Username": no GitHub credentials), as in M11-M13. Local only; the user pushes:
`git push origin main && git push origin pre-m14`.

**M14-02 (Part 0) Baseline** (0.13.0-m13 rebuilt from 7e7663f, sha256 2f57cc2d...84e0, saved as build/step-M14/base/): image 575,412 B = **10,316 B app space
free**, RAM .data+.bss 91,488 B = 6,816 B free. New tool `tools/m14_measure.py` (emulator, one package): CPU = (EAS render max + synth render max) / one block,
SYNTH worst (8 voices, every effect, LFO on BOTH, glide) **36.1 %**, BACKTRACK on the ELECTRO kit worst (FULL, BUSY, a chorus, MIAMI PAD x 4 voices, a live
switch; the M10 worst case) **56.7 %** (POP style; 52.2 % for style 9), bt_prepare **72 ms** (52 ms). Budget for the milestone: app free >= 10,240 B, RAM free >= 4 KB, CPU <= 60 %.

**M14-03 (Part 1.1) Compiler settings.** Measured one step at a time (release builds, image bytes):

| Step | Image | Saved |
|---|---|---|
| baseline | 575,412 | |
| `unity_opt = "z"` (the whole unity build: the platform, ui.c, bt.c, comping.c, playground.c ... at -Oz instead of -Os) | 563,660 | **11,752** |
| song.c, store.c, upreset.c, builtin.c out of the -O2 list, included by app.c (so: the unity, -Oz) | 558,540 | **5,120** |
| gen.c too (two statics renamed: `u16` -> `gen_u16`, `voicing` -> `gen_voicing`, they clashed with ui.c's) | 552,988 | **5,552** |
| `o2_cflags = ["-fdata-sections"]` (with the -ffunction-sections and --gc-sections that were already on) | 549,096 | **3,892** (RAM -272 B) |
| **Part 1 in all** | **549,096** | **26,316 -> 36,632 B free** |

The only units still at -O2 are the audio path: synth.c, vsynth.c, player.c, eas_host_fw.c and the EAS render units (chorus, reverb, filter, math, mixbuf, mixer, pcm, smf, voicemgt,
wtengine, wtsynth, the sample set). CPU after: SYNTH 36.1 % (unchanged: the render is -O2), ELECTRO 56.8 % (+0.1), **bt_prepare 98 ms** (72 before; gen.c is -Oz now), 66 ms (52):
well under the knobs' 300 ms idle + 250 ms lead. The audio of a run is not bit-identical to 0.13.0's (the UI and the player run at slightly different instants of the emulated clock),
its level per second is within 1 %. The emulator boots and plays (the m14_test runs on this build). Not kept: no move was reverted for timing. **Tried and reverted:** (a) EAS's
non-render units (config, data, midi, mididata, pcm data, public, sndlibmgt, chorus / reverb data) compiled in the unity (-Oz): the link overflowed RAM by 12,788 B (their statics
come out differently sized there) and eas_smf.c clashes with another EAS header (`EAS_SMF_Parser`): reverted, they stay -O2 units. (b) Clang's `#pragma clang attribute push (minsize)`
around a vendored unit: this clang does not know the pragma. firmware/vendor/ is untouched.

**M14-04 (Part 1.2) Linker and duplicates.** `-ffunction-sections` and `--gc-sections` were already on (fm1-base's build.py); `-fdata-sections` for the unity cannot be set (build.py is
vendored: CFLAGS is its own), for the o2 units it is the line above (3,892 B). `strings | uniq -c` of the image: the only repeats are short (the drum rows in band_styles.h, "Backtracks",
"Sea shanties", a slug): under 100 B in all, nothing worth merging.

**M14-05 (Part 1.3) Compressed text.** `tools/texts.txt` (25 texts: the info windows, the welcome screens, "What are theory nuggets?") -> `tools/texts.py` -> `texts_gen.h` at every build (fm1.toml's
gen): each text packed with builtin_pack's LZ77 and a 133-byte dictionary of common words; 3,963 B raw -> 3,286 B packed. builtin.c's `bi_unpack` decodes one on demand into a
512-byte buffer (`tx_buf`, RAM). `tools/texts_test.sh`: every text round-trips in Python, fits its screen's line budget (measured with the TTF's own widths: a welcome screen at most 6 lines
of 226 px, an info window 10 lines in the 15 px font else 12 in the 12 px one), and the firmware's decoder under ASan + UBSan returns exactly what texts.py says (length and CRC-32 of
all 25), plus 20,000 random corruptions give errors only. **Not moved:** the help screens (two-column tables of two- and three-word strings: a compressed copy would be larger), the pop-up
texts, the legends. Format and budget are at the top of texts.txt.

**M14-06 (Part 2.1) The mode screen's keys.** The keys play PARKER (stock list position 3) on the synth, four voices: `mode_keys()` starts vsynth (the song buffer is its memory) the
first frame the mode screen is up and loads PARKER; `mode_keys_off()` stops it (all notes off, vsynth_stop, 20 ms for a running block) before any mode starts. A key still down when a
mode starts sends its release to the GM keys (harmless). The mode screen's THEORY PLAYGROUND sub line is "<pg_count()> nuggets" (4). SYNTH is SIMPLE SYNTH on the mode screen and in
its top line (the sub line "a simple synth & drums"); the other texts say SYNTH only where the plan did not ask (help of SYNTH keeps "SYNTH CONTROLS").

**M14-07 (Part 2.2) About.** The version is gone from the "All songs" page, from the CONTROLS help and from SYNTH's help; it is on the splash and the About page. A new row "About" ends
Settings (value ">"; S_ABOUT after S_WIPE; the record's layout is the same, the row's byte is never changed). It opens V_ABOUT: "KickSide" (big), "version <FW_VERSION>", "installed" and
"Songs 15 (n built in, m yours)", "Backtracks 42 (...)", "For more, visit kicksidesidekick.com", "Press any key to close"; any key or button closes it. "Yours" are the store's songs: a
built-in that a stored song replaces (same slug) is counted as yours, so a unit with the whole library sent shows "0 built in" (library.c `lib_tally`). **Found on the way:**
`FW_VERSION` in app.h still said 0.12.0-m12 in M13 (the splash showed it; the identity FM-1_84001300 was right): corrected to 0.14.0-m14, which also puts Pop-ups ON again after this
update (the settings marker is a hash of it).

**M14-08 (Part 2.3) PRESETS and K4 swapped.** SONG LEARN and BACKTRACK (SETUP and play screen): PRESETS = the melody sound, K4 = the key. Pop-up titles unchanged ("Melody Sound", "Key");
BACKTRACK SETUP's rows: K4 KEY (with the chords under it), PRE MELODY SOUND; the help tables, hint pages ("PLAY|ALGO start|K4 key|PRESETS sound"), bt.c's header, docs/reference.md are
updated; docs/controls.md has an M14 section. **Two consequences:** (a) while a loop is being set (SEQ in SONG LEARN) PRESETS still snaps A or B to a section (a modal state; otherwise
sections could not be reached), the bottom row says so; (b) the K4 level job of a SONG LEARN melody layer with more than one level (none of our songs has one) is gone, K4 is always the
key. **The website's guides are out of date** for the swap and for the renamed modes (SIMPLE SYNTH): the install note says so.

**M14-09 (Part 2.4) Names only.** `bt_prog_name()` (the title): the SETUP row, the play screen's top line, the value pop-up and "NEXT: PROG POP 3". The number is nowhere on screen any more (the
file's number is still `bt_prog` in the test stats).

**M14-10 (Part 2.5) The deferred changes' text, and the K2 bug.** `bt_when(knob)`: while the band plays the pop-up of K1 / K2 (style) / ALGO says "will start at the next phrase", of K3 / K4 "will start at the next bar", always (COMPING LAB and BASS LAB: only K1 waits for a phrase, K2, K3 and the key for a bar). **Cause of the missing K2 line (read from the code, not reproduced):** the sub line was `bt_pending() & 2`, the *difference*
between the style asked for (`w_style`) and the one playing (`style`); `bt_adopt()` copies the prepared swap's values onto `bt.*` when the player takes a swap, so a K2 turn in the
frame after a swap, or a turn back to the playing style, found a difference of zero and the line was empty. It now follows the knob, not the difference. One size bigger: the pop-up's sub line
FONT_XS -> FONT_S (XS if it does not fit), the top line's "NEXT: ..." FONT_XS -> FONT_S (shortened in FONT_S widths, XS as the last fallback), COMPING LAB's line under the grid likewise.
m14_test checks the six knobs.

**M14-11 (Part 2.6) Modal progressions.** `BT_MODAL[]` in ui.c, keyed by the backtrack's number: 19 DORIAN (0x6AD), 37 PHRYGIAN (0x5AB), 11 MIXOLYDIAN (0x6B5), 41 LYDIAN (0xAD5), intervals from
the tonic. The badge (value pop-up and SETUP) says the mode (blue for the minor-like two, amber for the others); the FULL SCALE guide uses the mode's scale moved with the key (A Dorian has
F#, A Phrygian Bb, C Mixolydian Bb, C Lydian F#). The pentatonic guide is as before. The files are unchanged. **The rest of the 42 looked at** (none changed, listed for the planning chat):
12 CLASSIC ROCK (I bVII IV IV: Mixolydian, but a rock progression: left MAJOR), 13 HEROIC (I bVI bVII I: Mixolydian b6, borrowed chords), 14 BITTERSWEET (I III IV iv: borrowed iv), 17 ANDALUSIAN
(i bVII bVI V: Phrygian dominant), 32 EPIC and 33 AEOLIAN (natural minor already: AEOLIAN's scale guide is the natural minor), 38 LINE CLICHE (a minor line cliche). Only the four modal
two-chord vamps have a scale of their own.

**M14-12 (Part 2.7) One control map for the theory pages.** PRESETS = the sound of the keys, ALGO = key, SELECT = tempo, PLAY, GLO = info, HOME = back on every nugget; a button with no job gets the
standard NOT IMPLEMENTED box (`learn_jobs()` lists each nugget's buttons: PLAY, HOME, GLO, OCT; SEQ on BASS LAB and COMPING LAB; EDIT on COMPING LAB; the SELECT *press* does nothing now); an
encoder with no job does nothing (the old custom "NOT IN THIS NUGGET" box is gone). No text says "SELECT restarts". GLO opens an info window (M14-17), never the help table (so no text twice).

**M14-13 (Part 2.8) The celebration.** The mascot, the fireworks (each burst grows, then shrinks and is gone; no text or picture is switched on and off in turn: M12's flashing "YOUR TURN" bar is a steady bar now), "Good job!", the key-light
sweep, 3 s, then "PLAY again, or HOME" in the DO THIS bar. It plays only in CALL & RESPONSE (after the ending). **MAKE IT SAD no longer has a goal or a celebration** (the plan's Part 7 describes none for
the new flip-any-song design; the M12 goal "4 bars of MINOR and back" is gone with its code); BASS LAB and COMPING LAB have none (plan).

**M14-14 (Part 3.1) The LFO on FILTER.** Evidence, `tools/vsynth_test.c` (one new case: every stock preset holds C4 for 3 s with LFO TARGET FILTER, DEPTH 127, RATE 64, and again with DEPTH 0; per 46 ms window the
brightness = sum of the second differences / sum of the samples, and the loudness; the LFO's effect = the largest |ratio| of either against the same window without the LFO; also what CUT 20 alone does
to the preset). Before (the original code, the corrected harness): smallest effect **x1.02** (CHIP BLIP), ten presets under x1.6 (CHIP BLIP 1.02, DRIVE BASS 1.34, NIGHT DRIVE 1.23, OCT BOUNCE 1.28, EDS 1.42,
POTATO 1.40, E-GUITAR 1.49, MIAMI PAD 1.49, CHROME ARP 1.09, ...). **Cause:** the sweep was +-24 steps (about +-2 octaves) around the preset's own cutoff; a cutoff near 127 (open) or low had half the sweep
clipped and the rest below what a low note shows. The PHASE engine's filter does receive the LFO (the cutoff is read before `m.cutoff` is zeroed for PHASE). **Fix** (vsynth.c): +-51 steps (about +-4 octaves) at
DEPTH 127, and the sweep's centre is the preset's cutoff moved into [amplitude, 127 - amplitude] so that the whole sweep stays inside the filter's range (an open cutoff sweeps down from its middle and back).
After: smallest effect x1.12 (CHROME ARP, a nearly sine-like sound the filter hardly changes: CUT 20 alone moves it only x1.7); every other preset x1.56 to x350; the pass rule is x1.6 or 0.6 of what the cutoff
alone does. The presets without an LFO render bit for bit as before (the golden hashes still pass). The test was first wrong in a way worth knowing: `vsynth_load` takes effect at the next render, so values set
before that render are overwritten (the case now renders one block first).

**M14-15 (Part 3.2) The waveform box.** SCL (the B_SEL button) toggles it. vsynth.c keeps a ring of the last 384 output samples (the left channel, four samples averaged: 11 kHz; 768 B of RAM, written only while
the box is on); the UI draws 200 points from the first rising zero crossing in the older half, scaled to the box by the window's peak (a floor of 400 so silence is a flat line, not noise made large), as a
line in a framed box (220 x 34 at y 152; the drum line moves from 170 to 188 while it is on), redrawn alone 15 times a second (the rest of the screen only when it changes). The SCL light follows it; it is off
each time SIMPLE SYNTH is entered. **Removed:** SCALE lock's state, pop-up ("Scale lock", the root key press), key snapping and lights, `vsynth_snap` and its test block; the shared mask function
(`vsynth_scale_mask`) stays. HOLD stays.

**M14-16 (Part 3.3) Five presets** appended as stock positions 31-35 (the first 30 and `pl_ref` do not move; the M11 check that every stock preset has LFO values 0 now covers the first 30): WOBBLE BASS (saw bass,
detuned pair, CUT 44 RES 72, LFO FILTER about 2 Hz DEPTH 120), **VIBRA FLUTE** (sine, breath noise, slow attack, LFO PITCH about 5 Hz DEPTH 30: about +-25 cents; the plan's name "VIBRATO FLUTE" is 13
characters and the record's name is 12: shortened), SIREN LEAD (detuned saws, LFO PITCH about 0.7 Hz DEPTH 127, GLIDE 90), PULSE PAD (PWM, slow attack and release, chorus, LFO FILTER about 0.3 Hz), PORTA BASS (saw,
punchy filter envelope, GLIDE 40: about 0.1 s). **Not voiced by ear** (no ears in this session): the values are set from what the parameters mean; the loudness is matched with `LEVELS=1` (all five within 3 dB of
the median, `vsynth_test.sh` passes). Listening to them is a checklist item.

**M14-17 (Part 4) THEORY PLAYGROUND's frame.** The list is two levels like the song library: it opens in ALL NUGGETS with "What are theory nuggets?" first; HOME goes to the groups (ALL NUGGETS, PLAY ALONG, HARMONY,
RHYTHM, each with its count), HOME again to the mode screen. A nugget names its group (`PG_GROUP[]`), so a new one is a table row. The list order is BASS LAB, CALL & RESPONSE, MAKE IT SAD, COMPING LAB (internal numbers
unchanged: 0 BASS, 1 SAD, 2 CALL, 3 COMP). GLO on a nugget's row: its welcome text as an info window. **The info window** is one function (`info_window(title, id)`): the title (bold, centred), the text word-wrapped in place
in the decode buffer (15 px, else 12 px if it needs more than 10 lines), "Press any key to close"; any key or button, GLO and HOME too, closes it and the nugget goes on under it (it is V_HELP with `pg.on`). **Welcome
screens:** the title, the text from texts.txt, the controls rows, "PLAY to start"; PLAY starts; any other control but HOME / GLO leaves the welcome screen for the nugget's screen and does its job (a knob
turn while on it is not lost).

**M14-18 (Part 5) BASS LAB.** Rides on COMPING LAB's engine: the 8 bass styles are rows of the same table (`tools/comp_patterns.txt`: `PATTERN <NAME> steps N [swing] bpm B bass groove <COMPING PATTERN>`, after all comping
patterns; ABOUT = the DO THIS line, RH = the quiet chord comp (BALLAD MEDIUM's, or its 12-step swung form), LH = the bass line per level, the drums are the named groove's: the generator copies them and checks
the grid). The new letters: **P** the key's home note (the tonic: C of a major file, A of a minor one) and **D** a scale note (major or natural minor) one or two semitones from the next chord's root, below it when
that root is above this chord's, else above it, the nearest scale note, the semitone if neither is: `bass_pick`, host-tested for all 12 x 12 roots in both keys. The plan's tables use A, not D, so D is implemented
and tested but no style uses it. Defaults I chose: tempos ROOTS 72, ROOT & FIFTH 92, ROCK EIGHTHS 100, OCTAVE BOUNCE 100, ARPEGGIO 76, WALKING 110, PEDAL POINT 88, BOOGIE-WOOGIE 100 (slower than the grooves'
own, to learn at); the bass layer on GM Electric Bass (finger) (33), the chord comp on Acoustic Grand; the drums on at the start; the drums and the chord comp at 50 % (`player_quiet` has one percentage for its layers);
LISTEN / YOUR TURN is the mute mask at the next bar (K4: left LISTEN, right YOUR TURN); the lights show the bass note due now (the latest note-on at the playhead 100 ms ahead) bright and the next dim, in both
turns (the pitch class from `song_bass_pc`, moved with the key); the keys go one octave down on entry and back on leaving (`pg.oct0`); PRESETS cycles DRIVE BASS, OUTRUN BASS, EDS, WOBBLE BASS, PORTA BASS (stock
positions 17, 25, 5, 30, 34). One row of squares, bigger (38 px).

**M14-19 (Part 6) CALL & RESPONSE.** Backtrack 20 in SHUFFLE, **structure FULL started at Round 1** (the 4-bar intro is skipped; the file has Intro 4, Round 1-3 of 12 bars, Ending 1), so the 36 bars are
the file's own three rounds and the ending is its Ending section, **one bar, not two** (the file may not change: "No song changes"). The band is the backtrack's (drums, bass, harmony); the call is **not** a layer of
the file: `cr_tick()` sends the harmonica's notes straight to EAS (GM Harmonica, program 22, channel 13) when the player's tick reaches each note (10 ticks ahead; the frame is 16 ms, so a note can be up to a frame
late: audible only as a very slight looseness, not measured by ear), the riffs R1-R3 per chorus as the plan lists them (RIFFS[] in playground.c, named R1-R4, R4 spare), moved with ALGO (the key). The response window
is bars 3-4 of each line; the lights are the call's note, then the blues scale with the blue notes bright; DO THIS has the one-beat "Get ready..."; "CHORUS n/3"; the sparks as in M12. After the last bar the ending
plays, the player stops, and the celebration runs (a stop earlier celebrates nothing). The tempo default is 92 (SELECT, 60-160); the test runs it at 160 to keep the run short.

**M14-20 (Part 7) MAKE IT SAD.** The order of K1: every song, folders sorted (`folders_build`), then by title (so the position of Saints is 11 of 15 in the test library); a category past the 16 folders keeps comes
last. K2: the flip (`player_mood` 1: a major song's 3rd and 6th down, as M12; 2: a minor song's b3, b6, b7 up): "minor-like" are the modes minor, dorian, phrygian, locrian (`key_mode` 1, 2, 5, 6); a flip asked
during the count-in lands one bar late (the player applies it at a bar line). K3: SAD_LEVEL_H/B/D = SIMPLE (H1 B1 D1), MEDIUM (3, 2, 2), BUSY (5, 4, 3), limited to what the song has, applied with `lib_level`. K4: HARMONY
(the chord's tones, remapped with the mood, the next chord dim in its last beat), MELODY, BASS (the note of the attack now, remapped), OFF. "This song changes key": the song format has no key-change field, so only the
second test is made: more than a quarter of the chords' roots outside the song's major or natural-minor scale. The default song is Saints (when there), K3 MEDIUM, lights HARMONY.

**M14-21 (Part 7) COMPING LAB.** Drums on at the start and 60 % (`player_quiet(1, 60)`); K4 = LIGHTS (BOTH = the bass note bright and the chord's tones at the middle level, HARMONY, BASS, OFF); EDIT = HANDS;
PRESETS = the keys' sound (default E-PIANO); ALGO = key; GLO = the pattern's info window (the about line stays). The info text is chosen by the pattern's name (`CP_NAME[]`, so STRIDE and ALBERTI, back in the
table, have theirs). K3's pop-up says "will start at the next bar" and the line under the grid shows the level's "what changed" for 4 s.

**M14-22 (Part 8) M13's drops, all restored** (the budget had 23.8 KB left): the Roman numerals under the chord names (the verse's numerals, one a bar), the level "what changed" lines (`COMP_WHAT 1`), the BLUES "1/3"
line label (shown for any loop of more than four bars: "1/2" over a 4-chord progression's 8 bars), STRIDE and ALBERTI (their texts too). Together +2,496 B (not measured one by one). "No drums for classical" is back for ALBERTI.

**M14-23 (Part 9) Tests (D079).** New or changed only: `texts_test.sh` (M14-05), `comp_test.sh` (the generator, the tables incl. the 8 bass patterns and ALBERTI / STRIDE, 216 builds, the P and D letters: 814,028
checks, 0 failures), `playground_test.sh` (the mood remap's new direction), `vsynth_test.sh` (M14-14, the presets' loudness, the golden hashes), and `tools/m14_test.py` once on the final package (below). **Not run
(D079):** the regression suites (m51, m5-m13), the song play-throughs, the store and fuzz tests. m12_test.py and m13_test.py are out of date for 0.14.0 (the nuggets and their order changed). store.c, song.c, gen.c,
upreset.c, builtin.c are compiled in the unity at -Oz now: the emulator run sends all 15 songs and 42 backtracks over USB into the store at its start (every m14 run), which exercises them; the host store tests were not rerun.

**M14-24 (Part 9) The build.** `firmware/build.sh --release 0.14.0-m14`, twice, the same sha256 (below), identity FM-1_84001400, 611,527 B. App space free **23,784 B** (image 561,944 B of 585,728 B; the budget >= 10,240 B;
M13 had 10,316), RAM .data+.bss 92,604 B = **5,700 B free** (>= 4 KB). The cost of Parts 2-8 on top of Part 1's 549,096 B: +12,848 B.
