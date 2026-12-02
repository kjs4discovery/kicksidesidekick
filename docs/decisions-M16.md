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

**M16-05 (Part 2.1) The random source** (firmware/app/rnd.h, one for the splash, the riffs, the game, the fireworks). Seed: 8 words of `.noinit` RAM (nothing writes them at start-up: their power-up content, or what the last run left; refreshed with new values at every start, so a restart that keeps the RAM also differs), the 24-bit timer, and the MASTER pot's reading, mixed at boot and in every frame until the splash show starts (300 ms in). Not the battery ADC (the converter belongs to the key readings; plat_master is already read by the platform; no vendored code touched). The emulator may start with the same RAM and timer every time (see the test log).

**M16-06 (Part 2.1) The 9 shows.** "A chase" is three keys with two dark between; "up then down" is 2 keys wide; the wave a block of 3. None dropped.

**M16-07 (Part 2.2) "go on".** The strings were: playground.c "Press PLAY to go on" (two) -> "Press PLAY to continue"; ui.c's hint rows "PLAY go on|..." (paused: SONG LEARN and BACKTRACK, two) -> "PLAY resume|...". texts.txt had none; the other hits are code comments.

**M16-08 (Part 2.3)** The DO THIS bar is 53 px (was 56); the 3 px are black between it and the content, which stays where it was.

**M16-09 (Part 2.4) BASS LAB's fit needed a register change too.** The plan expected a loop always to fit; with the bass's roots in E1..D#2 and then transposed, OCTAVE BOUNCE and ROCK EIGHTHS (19-22 semitones) did not fit 27 keys in 502 of 3,600 tested cases, whatever octave is chosen. So in BASS LAB only, the roots are now placed in the 12 semitones that start at F1 after the key's transposition (gen.c song_bass_window; a key change rebuilds the version at its bar line, as a level change does). Then every case fits (comp_test: 3,600 cases, widest 23 semitones). Audible: in some keys the line sits up to an octave differently than in 0.15.0. The octave of keys and lights is chosen at each bar / change (comping.c cl_fit, pg_bass_fit), nearest the old default -1; OCT- / OCT+ stay on top of it.

**M16-10 (Part 2.4) Lights through a fold** (ui.c lit_in): a key stays lit when the layer's next attack, at most a quarter of a beat away, lights it again from a pitch that was not sounding. The same pitch repeated flashes again (rhythm). Used by BASS LAB, COMPING LAB and MAKE IT SAD. CALL & RESPONSE's one-note call light is unchanged.

**M16-11 (Part 2.5) The fuzz** (vsynth.c; only under FUZZ > 0). High-pass follower ~150 Hz; gain 2..128 (was 2..64); hard knee +20,000 / -11,000 (was tanh); DC taken out after; tone ~5 kHz at little FUZZ to ~1.7 kHz at full (was ~3 kHz down); level envelopes fast up (0.7 ms) / slow down (46 ms), the ratio starting from its smallest and rising in quarter steps, make-up 0.8 x the dry envelope (a clipped wave is dense), and a limiter at 1.25 x the dry envelope.
Measured (host render of the firmware's vsynth.c, one note, attack 0, FUZZ 127; peak of the first 5 ms / steady peak): E-GUITAR **22.7 x -> 1.4-1.5 x**, EDS 13.8 x -> 1.3-1.5 x, POTATO 11.0 x -> 1.2-1.3 x, NEON PAD 11.8 x -> 0.5 x. Absolute first-5-ms peaks fell by about 18-20 dB. Brightness (rms of the first difference / rms) at FUZZ 127: E-GUITAR .070 -> .083, EDS .037 -> .061, POTATO .113 -> .156. RMS at FUZZ 127 is within -3..+6 dB of before. EDS and POTATO ship with FUZZ 0 (unchanged bit for bit unless turned up); stock presets with FUZZ: E-GUITAR (35) and NIGHT DRIVE. FUZZ 0 checked bit-identical on all 30 hashed presets (old vs new vsynth.c with FUZZ forced 0). vsynth_golden now marks fuzz presets as expected differences. The user judges by ear.

**M16-12 (Part 2.4, found while testing) A crash fixed before it shipped.** The first version of the BASS LAB fit asked player_pitch_of before the player had taken the new song: an exception on opening BASS LAB. cl_fit now computes the pitches from the file notes, the key and the small speaker's octave; player_pitch_of returns the note unchanged when it has no song.

**M16-13 (Part 3.1) MAKE IT SAD at once.** The player changes the mood in the block it is asked (not at a bar line); the notes sounding then are remembered (player.c held_was, 64 B) so their note-offs end the pitch they began with. K2 shows no pop-up (the welcome screen -> screen step as before).

**M16-14 (Part 3.2) CALL & RESPONSE.** E-SITAR (stock position 3) on opening; PRESETS still changes it. The 12 riffs are one table (step, semitones); A and B are drawn per chorus from the riffs this run has not used (rnd.h); a run is new when PLAY starts from stopped. The welcome text was cut to "The band calls 2 bars on harmonica. You answer 2 bars on the lit keys. A 12-bar blues, 3 times." (23 px font; the longer wording did not reach it).

**M16-15 (Part 3.3) COMPING LAB.** BOTH: bass keys F3-E4, harmony F4-G5. "The info text says so": one line added to each of the ten pattern info texts, and the K4 pop-up on BOTH says "bass low, harmony high". "SEQ adds drums" shows only with the drums off (otherwise the K2 / K3 line). Welcome text shortened (15 px font, was 12).

**M16-16 (Part 3.4) The "stray R"** on BASS LAB's LISTEN screen: the only R drawn there is cl_square's degree label (R = root) on the root squares; at beat 1 it sits right beside the "BASS" row label and reads as "BASS R". BASS LAB no longer labels root squares (3, 5, 8, A ... stay; COMPING LAB's LH keeps its R). If the user meant another R, please say where. The welcome text is the plan's, on two pages (15 px): PLAY turns the first, PLAY on the second starts.

**M16-17 (Part 4) SIMPLE SYNTH views.** RIPPLES removed. VOICES shows the 6 most recently started sounding voices, oldest left (vsynth_voice_age). SYNTHWAVE: "number of notes held" is the keys down (mountains from 2); "playing faster" is a note rate that falls away over about 2 s; "kick" is the drum sequencer's kick (synth_drum_kicks). Easter eggs: the shooting star after 4 rising notes spanning an octave, each within 0.5 s; "after 2 minutes of playing" counts time with a note in the last 5 s (this power-on), the car then comes every further 2 minutes; the palms stay from 5 minutes; the mascot at random, first not before 3 minutes of power-on time, then at most once in 3 minutes, drawn at a third of its size in an oval of its background. Eggs were checked once with shortened timers in a throw-away build; the real times are not run in the emulator.
Drum strip: 6 px a lane for the pattern's instruments (and a fill's), the bar playing, a playhead; the view above is squeezed (vr scales its y), VOICES lays itself out in the height.

**M16-18 (Part 5) THE CIRCLE OF FIFTHS** (firmware/app/fifths.c). POP, MEDIUM, tempo 100 (SELECT). A move or loop change (K2, K3 in move 2) loads that backtrack at once and, if it was playing, starts it again (with the count-in as set); an ALGO key change lands at the next bar (bt_live). The banner for the one changed note is "One note changed: F -> F#" (the font has no arrow); at the enharmonic seam the old key's letter is raised or lowered (B -> B#, C -> Cb); during the first 2 s the settings line shows the new scale with that note blinking, and its keys blink; the banner stays 4 s. RIDE IT HOME needed one player addition: player_halt_at(tick) pauses there; the band resumes with player_start at that tick, no count-in. The waits are before the progression's bars 4-7 (vi, ii, V, I of iii vi ii V I I); reaching I (the right press before bar 7) celebrates. K3 right = HINTS ON, left = OFF. PLAY while waiting stops. NEAR AND FAR jumps in the 4th bar of every 4, landing at its end; banner words for 2-5 notches: close, a lift, bright, bold. Wheel labels are in the 12 px font or larger (the smallest font has no lower case). The nugget list has 7 rows of 27 px (was 6 of 31).

**M16-19 (Part 6) THE MAJOR/MINOR GAME.** EASY / MEDIUM: GM Acoustic Grand on channel 12, sent straight to EAS; roots F... the 55..66 register; MEDIUM a chord a second. HARD: one of MAKE IT SAD's songs (full band, MEDIUM), its own mood or M12's remap as the answer asks, the first 4 bars (player_halt_at). The answer is the physical key (left 12 / right 15, whatever OCT says); keys are silent on the game screen (they play on the welcome screen). Both halves are lit at the middle level. A press while the example plays answers (the example stops). The faces are discs; the arrows are drawn. PLAY on the welcome screen starts the first round; during the wrong message or the celebration PLAY and the keys do nothing.

**M16-20 (budget)** No drop was needed: every item of the drop order is in.

**M16-21 (Part 8) The smoke run was made twice.** The first run of tools/m16_test.py on the final package broke in part 3 on a bug in the test (the fuzz check played "E3", below the keyboard's lowest key F3, so there was no sound to measure, in 0.15.0's runs too) before it had written any report: no result of any part. The test was fixed (A3; a part that breaks no longer loses the report) and run once more, in full, on the same package.

**M16-22 (Part 8, Part 2.5) The fuzz in the emulator.** In the smoke run's report the "0.15.0" fuzz figures are NOT 0.15.0's: the emulator boots the app a flash image holds, and the test gave the old package a flash image made by the new one, so both columns are 0.16.0 (equal to the digit). The 0.16.0 figures and the pass are valid. Measured afterwards, outside the smoke run, each package on a flash image of its own (one note A3, 16-bit output at the emulator's volume; EDS and POTATO with FUZZ turned to 74; peak of the first 5 ms / peak 0.3-0.9 s / their ratio / rms / brightness):

| Sound | 0.15.0 | 0.16.0 |
|---|---|---|
| E-GUITAR (FUZZ 35) | 1,905 / 1,732 / 1.10 / 608 / .097 | 1,070 / 1,034 / 1.03 / 354 / .107 |
| EDS | 23,656 / 16,686 / 1.42 / 868 / .137 | 2,079 / 2,182 / 0.95 / 755 / .103 |
| POTATO | 22,583 / 15,954 / 1.42 / 886 / .264 | 2,002 / 2,617 / 0.76 / 818 / .268 |

0.15.0's spikes (23,000 against an rms of 870, at the note's start and again while it is held) are gone: the highest peak is about 20 dB lower on EDS and POTATO. The level (rms) is -1.2 dB on EDS, -0.7 dB on POTATO and **-4.7 dB on E-GUITAR**: if E-GUITAR now sounds too quiet, FZ_MAKE in vsynth.c is the make-up. The user judges by ear. tools/m16_test.py now makes the old package its own flash image (changed after the run, not re-run).
