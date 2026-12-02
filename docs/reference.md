<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->
<!-- Copyright: The KickSide author -->
# KickSide - Your Musical SideKick: controls reference

**For firmware 0.16.0 (a try-it build). controls.md is the history.** M16: THE CIRCLE OF FIFTHS and THE MAJOR/MINOR GAME, SIMPLE SYNTH's drum strip and SYNTHWAVE extras, a new fuzz, BASS LAB / COMPING LAB / CALL & RESPONSE / MAKE IT SAD changes. M14 swapped PRESETS and K4 in SONG LEARN and BACKTRACK and renamed SYNTH: **the website's guides are out of date** until they are updated for it. Written from the firmware's code (the help tables,
`learn_jobs`, the legends, the settings rows, the pop-up texts), not from controls.md. Every control is named as printed on the
panel. No screenshots.

The FM-1's panel, for orientation: left of the screen **MASTER**, **SELECT** (top row), **PRESETS**, **ALGORITHM** (second row),
**OCT-** **OCT+**; right of it **K1-K4** (top), then two rows of buttons: **FX SEL ENV LFO EDIT GLO** / **HOME SAVE ARP SEQ PLAY REC**.
The keys are the 13 keys below the screen.

## Everywhere

| Control | Does |
|---|---|
| MASTER | the volume |
| OCT- / OCT+ | the keys' octave, 3 down to 3 up (the message line says "OCTAVE 1") |
| keys | play (the sound depends on the mode: below; on the mode screen: PARKER) |
| GLO | the help for this screen (SONG LEARN and BACKTRACK; SYNTH has its own); GLO again on the help: the settings; any other button on the help: back |
| HOME, a tap (released within 2 s) | up one level (below); from a mode's first screen, to the mode screen |
| HOME, held 2 s | straight to the mode screen from any screen except the mode screen and the WIPE question; the song stops |

A button with no job on a screen opens a small box "NOT IMPLEMENTED" (any button closes it, or 2.5 s) - unless **Pop-ups** is OFF
(then it does nothing). The encoders never open it. HOME never opens it.

## The mode screen

The first screen after the splash (the logo for 4 s, with the firmware version at the lower right: the version appears only here and on the About page; during it a light show on the key lights, about 1.5 s, one of nine at random: up then down, down then up, a sparkle, two lights from the middle out and back, both ends in and out, a chase, rain, the C chord climbing, a wave), and where HOME ends. The title
"KickSide - Your Musical SideKick" ("Kick" in bold both times) and the mascot; beside it "modes:" and four choices.

| Control | Does |
|---|---|
| SELECT | move the cursor: SONG LEARN ("Play with a song"), BACKTRACK ("jam over a band"), THEORY PLAYGROUND ("4 nuggets": the count follows the nuggets there are), SIMPLE SYNTH ("a simple synth & drums") |
| keys | play the stock preset PARKER (four voices) |
| PLAY or EDIT | start the mode |
| other encoders | nothing (their turns are dropped) |

## SONG LEARN

The band plays drums, bass, harmony and melody from a song stored on the unit; you mute one layer and the screen shows what to play.

### The folders

The first screen of SONG LEARN when songs are stored: "All songs" and one folder for each category in the songs, each with its count.

| Control | Does |
|---|---|
| SELECT | choose |
| PLAY or EDIT | open the folder (the song list) |
| HOME | the mode screen |
| GLO | help |
| keys | play along (Electric Piano 1) |

### The song list

| Control | Does |
|---|---|
| SELECT | move the cursor (one song a click) |
| PLAY or EDIT | open the song: its play screen, stopped, at the song's own tempo |
| HOME | up to the folders (with no songs stored: to the mode screen) |
| GLO | help |
| keys, OCT- / OCT+ | play along |

Each row: the title, then key, metre, tempo. A song that fails its check stays in the list with "SONG ERROR: <reason> (send it again)".
After the last song, a footer (never selected): "Download and install more songs from our website". It is not a pop-up, so
Pop-ups OFF does not hide it. The folders screen has no footer.

### The play screen

The top line: the song's title and the bar. The middle: what to play, in the view of the layer that is **your part** (harmony when a song
opens). The bottom row: the controls that work now (pages of the instruction row change every 6 s when stopped).

**Stopped**: "PRESS PLAY" and, under it, "from bar 9 (Chorus 1)" (the start point). **Count-in**: the beat in the bar (1 2 3 4 | 1 2 3 for a 4/4 song with a one-beat
pickup). **Paused**: "PLAY: from bar N" when ALGORITHM has moved the start meanwhile, otherwise PLAY goes on from where it stopped.

| Control | Does |
|---|---|
| PLAY | stopped: play from the start point (count-in as set); playing: pause; paused: go on (from the new start if ALGORITHM moved it; the hint row says "PLAY resume") |
| HOME, a tap | playing, count-in or paused: stop and back to the start point; stopped: back to the song list; while setting a loop: back one step (B to A, A: cancelled) |
| K1, K2, K3 | the complexity level of drums, bass, harmony: pop-up "Drums Complexity Level" / "2 of 3" (a layer with one level: no job) |
| K4 | the key, a semitone a click (-5 to +6): pop-up "Key" / "E (+2)", "D (song key)" at 0 (M14: it was PRESETS; the K4 level job of a melody layer with several levels is gone) |
| FX, SEL, ENV, LFO | the layers drums, bass, harmony, melody. A press on a layer that is not your part makes it your part ("Track Selected", with "(press again to control volume level)"); a press on your part cycles its volume FULL, QUIET, MUTED ("Bass Volume") |
| SELECT | tempo, a BPM a click (five when turned fast), pop-up "Tempo"; in the scrolling and staff views SELECT zooms instead, and REC switches SELECT to tempo for 4 s |
| REC | the tempo mode on / off (see SELECT) |
| PRESETS | **Melody Sound** (M14: it was K4): SONG (the song's own melody instrument; the default) then the presets (the 35 stock ones, then your saved ones). A preset plays the melody layer on the synth ("no room: keeps SONG" if the song leaves no memory for it). The keys play the same sound (four voices shared with the melody layer). Kept until another song is opened. **While setting a loop** (SEQ) it snaps A or B to a section instead |
| ALGORITHM | the start point, a bar a click: pop-up "Start" / "BAR 9" with the section's name under it when that bar begins a section. While setting a loop, A or B by bar; with a loop A-B on: "LOOP ON / SEQ: OFF FIRST" |
| ARP | the count-in on / off |
| EDIT | the next view of your part (views hidden in the settings are skipped) |
| SEQ | the loop, step by step: whole song, then A (a press sets it), then B (a press sets it), then A-B on, then off |
| SAVE | no job (the box) |
| GLO | help; GLO again: the settings |
| keys | play along; the song's melody sound, or the preset chosen with K4 |

Views, by layer (EDIT steps through them): drums MAIN, DRUM GRID, DRUM NOTATION; bass MAIN, KEYBOARD, CHART, BASS TAB, NOTATION; harmony MAIN, KEYBOARD,
CHART, GUITAR (UKULELE with that setting), NOTATION, BAR VIEW; melody MAIN, KEYBOARD, CHART, MELODY ROLL, NOTATION, GUITAR TAB (the names the screen shows).

Setting a loop (SEQ with no loop): the bottom row says "ALGO bar A|PRESETS section|SEQ set|HOME cancel" (PRESETS keeps this job while a loop is being set), then "... bar B ... HOME back".

### The song help and settings

GLO shows every control of the screen you came from (the song list, the play screen) and CPU and voices (the version is on the About page). The settings (GLO again):
SELECT moves the row, ALGORITHM, PLAY or EDIT changes its value, GLO or HOME leaves (saved).

| Row | Values (default first where it is one) |
|---|---|
| Key lights blink | ON, OFF |
| Count-in length | 1 BAR, 2 BARS |
| Count-in volume | MEDIUM, LOW, HIGH |
| Note names (notation) | ON, OFF |
| Zoom at start | 1.5 BARS, 3 BARS |
| Quiet level | 50 %, 25 % |
| Key lights | ON, OFF |
| Views (hide some) | a screen: SELECT a view, PLAY, EDIT or ALGORITHM shows / hides it; each layer keeps at least one |
| Bass sound | +1 OCTAVE, REAL |
| **Pop-ups** | ON, OFF (see below) |
| Switch mode | PLAY: the mode screen |
| Chord boxes, tab | GUITAR, UKULELE |
| Scale guide | PENTATONIC, FULL SCALE, CHORD TONES |
| Wipe song store | a question; PLAY held 2 s erases every stored song (HOME or any other button: no) |
| **About** | the last row: PLAY, EDIT or ALGORITHM opens the About page: "KickSide", the version, the songs installed (songs and backtracks, each counted as built in and yours: a built-in a stored song replaces counts as yours) and "For more, visit kicksidesidekick.com". Any key or button closes it (back to the settings) |

## BACKTRACK

A band plays a chord progression in a style; you play the melody on the keys with the scale marked on the screen. Backtracks are stored songs
sent from the computer.

### SETUP (the first screen)

Rows: K1 PROGRESSION (the name only: "POP 3", never "4 POP 3"; a MAJOR / MINOR badge, **or the mode for a modal progression: DORIAN (19), PHRYGIAN (37), MIXOLYDIAN (11), LYDIAN (41)**; the numerals), K2 STYLE (POP, ROCK, INDIE POP, BALLAD, SHUFFLE, STRIDE, WALTZ (3/4), COUNTRY,
BOSSA NOVA, FUNK, REGGAE), K3 COMPLEXITY (SIMPLE, MEDIUM, BUSY), K4 KEY with its chords, PRE (PRESETS) MELODY SOUND, ALG (ALGORITHM) STRUCTURE (LOOP,
VERSE/CHORUS, FULL), SEL (SELECT) TEMPO, SEQ KIT.

| Control | Does |
|---|---|
| K1 | the progression (pop-up with its name and badge) |
| K2 | the style (the tempo follows the style until SELECT has been turned) |
| K3 | the complexity |
| K4 | the key (M14: it was PRESETS) |
| PRESETS | the melody sound: the 35 stock presets, then your saved ones (M14: it was K4) |
| ALGORITHM | the structure |
| SELECT | the tempo (60-200 BPM) |
| SEQ | the band kit: STUDIO, ACOUSTIC, ELECTRO, CHIP, STUDIO ... (pop-up "Band Kit") |
| PLAY | start (lit when there are backtracks) |
| HOME, a tap | the mode screen |
| GLO | help; GLO again: the settings |
| keys | play the melody sound (four voices) |

The kit sets the drums (STUDIO and ACOUSTIC: the General MIDI kit; ELECTRO: an 808; CHIP) and the bass and harmony sounds (STUDIO: the song's own).

### The play screen

The top line: the progression and, at the right end, the **section indicator**: the section playing (INTRO, VERSE, CHORUS, BRIDGE, ENDING), blinking in the last
bar before a different section. It says **LOOP** only while the structure is LOOP and no other structure is waiting; the frame ALGORITHM is turned to
VERSE/CHORUS or FULL it shows the section playing. Under it: what waits ("NEXT: STYLE REGGAE +1") or the style, structure and complexity.

| Control | Does |
|---|---|
| K1, K2, ALGORITHM | progression, style, structure: wait for the next phrase boundary (marked * in the help) |
| K3, K4 | complexity, key: at the next bar line |
| PRESETS, SELECT, SEQ | at once: the melody sound; the tempo; the band kit (drums from the next hit, bass and harmony programs sent at the player's next event; notes sounding keep their sound until released) |
| PLAY | pause / go on (stopped: start) |
| HOME, a tap | in any state (playing, count-in, paused, stopped): stop and back to SETUP, in one press |
| FX, SEL, ENV | choose drums, bass, harmony as your part, again: its volume |
| LFO | the melody is yours (you play it with the keys: no volume) |
| ARP | the count-in on / off |
| EDIT | the next view (SCALE KEYBOARD, SCALE FRETBOARD) |
| REC | the tempo mode as in SONG LEARN (SELECT is the tempo here anyway) |
| GLO | help; GLO again: the settings |

Every change that waits says so in its pop-up while the band plays, one size bigger than before: "will start at the next phrase" (progression, style, structure) or "will start at the next bar" (complexity, key); the top line says "NEXT: ..." in the same larger text. (The line used to follow the difference between the wanted and the playing value, so it was missing whenever that difference was zero at that moment, for instance a swap taken the instant before: it now follows the knob.) The FULL SCALE guide of a modal progression is that mode's scale: A Dorian has F#, A Phrygian Bb, C Mixolydian Bb, C Lydian F#, moved with the key.

The settings are the same rows as in SONG LEARN.

### No backtracks

"NO BACKTRACKS / Please visit our website / to download songs." (the BACKTRACK screen); PLAY does nothing.

## THEORY PLAYGROUND (for firmware 0.16.0, a try-it build)

Short, hands-on music lessons ("nuggets"): the band plays real music while you turn a knob or play the lit keys, nothing is scored, a miss costs nothing. It runs on BACKTRACK's engine; BACKTRACK's choices are kept and given back when you leave. The wording of every info window and welcome screen is `tools/texts.txt` (edit it, rebuild).

**One control map on every nugget:** PRESETS the sound of the keys you play, ALGORITHM the key, SELECT the tempo, PLAY start / stop, GLO info about what is selected, HOME back (held 2 s: the mode screen). K1-K4 and SEQ / EDIT are the nugget's own (below). A button with no job opens the same "NOT IMPLEMENTED" box as in the other modes. OCT- / OCT+ work.

### The list

It opens in **ALL NUGGETS**. The first row is "What are theory nuggets?" (PLAY: its info window); then the nuggets (BASS LAB, CALL & RESPONSE, MAKE IT SAD, CIRCLE OF FIFTHS, MAJOR/MINOR GAME, COMPING LAB, each with a line). HOME goes up to the **groups** (ALL NUGGETS, PLAY ALONG: BASS LAB and CALL & RESPONSE; HARMONY: MAKE IT SAD, CIRCLE OF FIFTHS, MAJOR/MINOR GAME; RHYTHM: COMPING LAB; each with its count), HOME again to the mode screen.

| Control | Does |
|---|---|
| SELECT | move the cursor |
| PLAY, EDIT, SELECT (press) | open the row (a group, a nugget, the info window) |
| GLO | the info window of the row (a nugget: what it is and how to use it) |
| HOME | the groups; from them the mode screen |

### The welcome screen and the info window

Every nugget opens on a **welcome screen**: its name, a few lines about it, the controls that work, "Press PLAY to continue"; the text is in the biggest font that fits (M15). BASS LAB's has two pages (PLAY turns the first). PLAY starts the band; any other control (but HOME and GLO) leaves the welcome screen for the nugget's screen and does its job. **GLO** on any nugget opens its **info window** (a title, wrapped text, "Press any key to close"): BASS LAB and COMPING LAB show the text of the style selected, MAKE IT SAD the major / minor explanation, CALL & RESPONSE what call and response is. Any key or button closes it.

### BASS LAB (PLAY ALONG)

Hear a bass line, then play it. Five progressions (POP, 50S, MINOR, JAZZ, BLUES), ten bass **styles** at three **levels** (SIMPLE, MEDIUM, BUSY), the band's drums and a quiet chord comp. **M16:** the keys' octave is chosen so the whole bass line of the loop (this level, key, progression, style) lies on the 27 keys, so the lit key is exactly the key that sounds that pitch; it is checked at each bar; your OCT- / OCT+ stay on top of it (the octave from before is given back when you leave). The bass's register moves with the key to make that possible. In **LISTEN** the band plays the bass line; in **YOUR TURN** the bass layer is muted and you play it.

| Control | Does |
|---|---|
| K1 | the progression (POP, 50S, MINOR, JAZZ, BLUES): at the next phrase |
| K2 | the bass style: ROOTS, ROOT & FIFTH, ROCK EIGHTHS, OCTAVE BOUNCE, ARPEGGIO, WALKING, PEDAL POINT, BOOGIE-WOOGIE, PASSING NOTES, SMOOTH LINE (its tempo too, unless SELECT has been turned): at the next bar |
| K3 | the level: at the next bar |
| K4 | LISTEN (left) or YOUR TURN (right), starts on LISTEN: at the next bar |
| PRESETS | your bass sound: DRIVE BASS, OUTRUN BASS, EDS, WOBBLE BASS, PORTA BASS |
| ALGORITHM | the key: at the next bar |
| SELECT | the tempo, 60-160 BPM |
| SEQ | the drums on / off (on at the start; the style's groove) |
| PLAY | start / stop |
| GLO | the style's info window |

The screen: the DO THIS bar (LISTEN: the style's line, e.g. "Play the chord's root.", and "Turn K4 when ready"; YOUR TURN: "Play the lit keys"), the settings, the chord strip (with the Roman numerals; a line label "1/3" for the 12-bar blues), **one row of squares for the bass line** (the root unlabelled since M16; 3, 5, 8 octave, A approach, 6, b7, P the key's home note; the playhead outlined) and the controls bar. **Lights, always:** the bass note due now bright, the next one dim (100 ms ahead).

### CALL & RESPONSE (PLAY ALONG)

A 12-bar blues (backtrack 20, SHUFFLE, 92 BPM), three choruses (36 bars) and the ending bar, then the celebration. In every 4-bar line bars 1-2 are the **call**: a 2-bar riff on a GM **harmonica** (M16: 12 riffs; each chorus draws two at random, not yet used in this run while there are such: calls 1 and 2 play the first, call 3 the second; a new run, a new draw); bars 3-4 are your **response** on your own sound (default E-SITAR). The riffs are `RIFF` in `firmware/app/playground.c`. **Lights:** during the call the riff's notes as they play; during the response the blues scale with the blue notes (b3, b5, b7) brighter. DO THIS: "LISTEN to the call" / "Get ready..." (one beat) / "YOUR TURN: answer with the lit keys". The picture: two speech bubbles (BAND, YOU; your notes spark) and CHORUS n/3.

| Control | Does |
|---|---|
| PRESETS | your sound |
| ALGORITHM | the key (the riffs follow) |
| SELECT | the tempo (default 92) |
| PLAY | start / stop; HOME the list |

The ending is the backtrack's own ending bar (one bar, the I chord held). **The shared celebration (M15, every nugget): fireworks and "Great job!", nothing blinks, no mascot,** about 3 s; then "PLAY again, or HOME". **The chord playing** ("C7", "F7": as the file spells it) is shown left of "CHORUS n/3". K1-K4 have no job here: the NOT IMPLEMENTED pop-up (as every knob or button with no job on a THEORY page).

### MAKE IT SAD (HARMONY)

Pick a song, then switch it between major and minor. **Eight songs (M15), in this order:** Happy Birthday, When the Saints, Auld Lang Syne, Clementine, Oh! Susanna, Scarborough Fair, Amazing Grace, Michael Row the Boat Ashore (one the unit does not have is skipped; the first is the start). The screen shows the mode the file says; **K2** switches to the other: a **major** song flips to MINOR (the key's 3rd and 6th lowered a semitone), a **minor** song flips to MAJOR (its b3, b6 and b7 raised), on bass, harmony and melody (never the drums), **at once** (M16: notes already sounding keep their pitch to their end; no pop-up, the screen says it). A song that changes key or leaves its key a lot says "This song changes key: only its first key flips."

| Control | Does |
|---|---|
| K1 | the song |
| K2 | MAJOR <-> MINOR: every detent, either way, toggles (M15) |
| K3 | the band's complexity, harmony, bass and drums together: SIMPLE (harmony 1, bass 1, drums 1), MEDIUM (3, 2, 2), BUSY (5, 4, 3), limited to what the song has |
| K4 | the key lights: HARMONY (default: the keys of the voicing sounding), MELODY, BASS, OFF: only the exact keys of the notes sounding, in rhythm (M15) |
| PRESETS, ALGORITHM, SELECT | the sound of your keys, the key, the tempo |
| PLAY | start / stop |

### COMPING LAB (RHYTHM)

How a pianist plays behind a band, to hear and to see: no goal. The band is one of four progressions' verse loops (backtracks 1, 15, 24, 20); your two hands are the band's harmony layer (right hand) and bass layer (left hand) on GM Acoustic Grand (M15: five progressions, K1: POP, 50S, MINOR, JAZZ, BLUES), from the **pattern** (BALLAD, POP EIGHTHS, TRESILLO, CHARLESTON, STRIDE, BOSSA NOVA, REGGAE SKANK, FUNK STABS, BOOGIE-WOOGIE, ALBERTI) at one of three levels. The melody is silent; the **drums are on at the start**, 60 % of their loudness (M13: off, 50 %).

| Control | Does |
|---|---|
| K1 | the progression: at the next phrase |
| K2 | the pattern (its default tempo too, unless SELECT has been turned): at the next bar |
| K3 | the level: at the next bar; the line under the grid says what the level changed, for 4 s |
| K4 | the key lights: BOTH (default; M16: **a split keyboard**: the bass on the lowest 12 keys F3-E4, bright, the harmony on the upper 15 F4-G5, at the middle level, each folded into its own zone), HARMONY, BASS (the whole keyboard), OFF: the exact keys of the notes sounding, in the pattern's rhythm; a part muted with EDIT is never lit (M15) |
| EDIT | **PARTS** (M15, was HANDS): BOTH / HARMONY / BASS, at once (on a piano the right hand is the harmony, the left hand the bass; pop-up "Parts: HARMONY") |
| PRESETS | the sound of your keys (default E-PIANO) |
| ALGORITHM | the key: at the next bar |
| SELECT | the tempo, 60-160 BPM |
| SEQ | the drums on / off, at once (ALBERTI has none: "No drums for classical") |
| PLAY | start / stop |
| GLO | the pattern's info window |

A key that two different notes fold onto one after the other stays lit through both (M16, also BASS LAB and MAKE IT SAD). The screen: the DO THIS bar ("SEQ adds drums" only while they are off), the settings (progression, key, tempo, drums; pattern, level, hands, lights), the chord strip (chord names with their Roman numerals; "1/3" for the blues), the rhythm grid (**RH** and **LH** rows of 16 squares, 12 for a swung pattern: a bright square where a note starts, lighter where it is held, an outline for a rest, a dot for a ghost; the left hand's squares carry the degree; the column playing outlined; "BAR 1/2" for a two-bar pattern), the pattern's about line (a change that waits shows "NEXT: ..." there, bigger) and the controls bar. The patterns are in `tools/comp_patterns.txt` (edit them by ear; `tools/comp_patterns.py` makes the firmware's table).

### THE CIRCLE OF FIFTHS (HARMONY, M16)

The 12 keys on one wheel: the major keys outside, clockwise from the top C G D A E B F# Db Ab Eb Bb F, their relative minors inside. The current key glows, it and its neighbours are drawn bigger, a pointer marks the chord playing. The band is a backtrack (POP, MEDIUM, 100 BPM) in the wheel's key.

| Control | Does |
|---|---|
| ALGORITHM | the key, one notch a click (it changes at the next bar) |
| K2 | the move (below); the band starts it over |
| K3 | the move's option |
| K4 | the key lights: SCALE (default: the key's scale in every octave), CHORD (the chord's keys, in rhythm), OFF |
| PRESETS, SELECT | your sound, the tempo |
| SEQ | the drums on / off (on at the start) |
| PLAY | start / stop; GLO the move's info window; HOME the list |
| K1 | no job |

1. **ONE NOTE CHANGES** (backtrack 7, I-IV-V-I): each notch changes one note of the scale: the banner names it ("One note changed: F -> F#"), the scale is shown with it blinking and its keys blink, 2 s. K3: no job.
2. **YOUR CHORDS ARE NEIGHBOURS**: the key, its two neighbours (IV, V) and the three minors under them are lit on the wheel. K3: I-IV-V-I, I-V-vi-IV (backtrack 1), ii-V-I (backtrack 23).
3. **RIDE IT HOME** (backtrack 25, bars 3-8: iii vi ii V I I, looped): before each of vi, ii, V and I the band stops and **waits for you to play that chord's root** (any octave); right: it goes on; wrong: the note sounds and it keeps waiting. K3: HINTS ON (the root lit at once) / OFF (lit after 4 s). Reaching I: the celebration, then another round.
4. **NEAR AND FAR** (backtrack 7): every 4 bars the key jumps K3 (1-6) notches clockwise; an arrow shows the jump, the banner names it ("1 notch: smooth" ... "6 notches: far away").

### THE MAJOR/MINOR GAME (HARMONY, M16)

The band plays a short example in a random key, major or minor (never the same answer 4 times running). **A key on the left half (F3-E4) answers MAJOR, on the right half (F4-G5) MINOR**; both halves are lit; the keys make no sound. Right: fireworks and "Good job!", then the next one. Wrong: "Incorrect, please try again" (2 s), then the same example. No score.

| Control | Does |
|---|---|
| K3 | the level: **EASY** (one triad, 2 s, piano), **MEDIUM** (I-IV-V-I or i-iv-V-i, a second a chord), **HARD** (the first 4 bars of one of MAKE IT SAD's songs, in its own mood or the other) |
| PLAY | the example again (on the welcome screen: the first one) |
| GLO | the info window; HOME the list |
| other knobs | no job |

## SIMPLE SYNTH (M14: it was SYNTH)

The keys play a synthesizer with 35 stock presets and 30 places for your own (U01-U30). The mode screen says "a simple synth & drums".

### The main screen

| Control | Does |
|---|---|
| PRESETS | the sound (a pop-up on every page but the main screen, where the name is big already, M15; the list: 1 E-PIANO, 2 E-GUITAR, 3 E-SITAR, 4 PARKER, 5 POTATO, 6 EDS, 7 STAB 84, 8 NEON PAD, 9 DUSK STRINGS, 10 OCT BOUNCE, 11 SUNSET LEAD, 12 SYNC SCREAM, 13 CHROME BRASS, 14 GLASS PLUCK, 15 VAPOR KEYS, 16 RISER, 17 CHIP BLIP, 18 DRIVE BASS, 19 ZUNJET, 20 LASER ARP, 21 NIGHT DRIVE, 22 SAW STRINGS, 23 HORIZON PWM, 24 TAPE CHOIR, 25 GRID PULSE, 26 OUTRUN BASS, 27 MIAMI PAD, 28 CHROME ARP, 29 NEON BELLS, 30 VHS STRINGS, **31 WOBBLE BASS, 32 VIBRA FLUTE, 33 SIREN LEAD, 34 PULSE PAD, 35 PORTA BASS (M14; LFO and GLIDE set)**, then U01...) |
| SELECT | the tempo (arpeggio, delay and drums follow) |
| K1-K4 | cutoff, resonance, reverb mix, delay mix (pop-up with the name and value) |
| ALGORITHM | the edit pages, forward and back through the main screen |
| EDIT | the next edit page; after the last, the main screen |
| ENV | the ENVELOPE page (on it: the main screen) |
| FX | the first FX page; on an FX page the next, after FX 4 the main screen |
| ARP | the arpeggiator: **OFF -> SYNC -> FREE -> OFF** (M15; pop-up "Arp: SYNC"; the light is on in SYNC and FREE). FREE is the arpeggio as before; **SYNC** puts every step on the drum sequencer's grid (steps start at the next grid step; with the drums off the grid starts with the first key); 1/8T is on the beat grid. Saved in the preset (0 off, 1 FREE, 2 SYNC: 0.14.0 reads a 2 as out of range, its default) |
| PLAY | the drums on / off |
| SEQ | the drum pattern menu: SELECT, SEQ chooses, PLAY chooses and plays, HOME back; **while the drums play (M15): FX = FILL 1, SCL = FILL 2, ENV = ENDING**, each at the next bar line (a fill replaces one bar and the pattern goes on; the ending plays one bar, then the drums stop; the families are in docs/drum-patterns.txt: ROCKPOP, DANCE, FUNK, LATIN, REGGAE, SHUFFLE, BALLAD, TRIPLE) |
| SAVE | save this sound (below) |
| HOME, a tap | an edit page: the main screen; the main screen: the mode screen |
| GLO | the SYNTH help; GLO again: SYNTH settings |
| LFO | the LFO + GLIDE page (on it: the main screen); its light is on while LFO DEPTH is above 0 |
| SCL | the **visualizer** box (220 x 100 px, on by default): SCL cycles **WAVEFORM, EQ (10 bands with falling peak caps), VOICES (M16: 6 meters, the 6 voices started last, the oldest on the left), STEREO XY (right against left, dots), SYNTHWAVE (a striped sun over a grid scrolling at the tempo; the sun follows the level, a note flashes the horizon; M16: each note sends a line in its colour down the grid, chords raise mountains, fast playing speeds the grid and brings stars, kicks light it, and there are surprises for those who keep playing), FIREWORKS (a burst a note at a random place: colour from the pitch, size from the level), OFF**; the view's name shows for 1 s; the choice lasts until power-off; the SCL light is on while a view is shown. **While the drums play (M16) the box splits:** the view above, shorter, and a **drum strip** below (a lane for each instrument of the pattern, its hits flashing as the playhead passes); with the view OFF the strip alone |
| REC | no job |

### The edit pages

ENVELOPE, FILTER, SOUND A, SOUND B, ARP, **LFO + GLIDE**, FX 1, FX 2, FX 3, FX 4, **MORPH** (the order EDIT and ALGORITHM step through): K1-K4 are the page's four values. The title
names the preset ("ENVELOPE - E-PIANO", "ENVELOPE - U05 ZUNJET"); the page's place in the order is at the right.

**LFO + GLIDE**: K1 RATE (0.1-10 Hz, a triangle; **past 127 (M15): SYNC 1 BAR, 1/2, 1/4, 1/8, 1/16**: the LFO's phase locks to the tempo and restarts on the drums' bar line; 0.14.0 reads these as out of range, its default), K2 DEPTH (0 = off; pitch up to +-1 semitone; the cutoff up to about +-4 octaves, its centre moved so the whole sweep stays in the filter's range: a preset with an open cutoff sweeps down from its middle and back; M14: it was +-2 octaves and, on an open cutoff, inaudible), K3 TARGET (PITCH, FILTER, BOTH), K4 GLIDE (0 = none, up to about 1 s,
the new note slides from the last one). Saved with the preset; 0 means off, so older presets sound as before.

**MORPH**: A is the sound when you came to the page. K1 B (a preset with the same engine; "NO PRESET WITH THE SAME ENGINE" when there is none), K2 AMOUNT (0 = A, 127 = B; names and switches change
over at 64), K3 VARY (how far a variation may go), K4 NEW (each detent, a new variation of the current mix). The result is the sound now: leaving the page keeps it, SAVE saves it; nothing else writes.

### Save (SAVE)

"SAVE TO Unn": SELECT picks the slot (U01-U30), K1 moves the cursor in the name (up to 12 characters), K2 changes the character, **SAVE** saves (a slot that is taken asks
"REPLACE Unn name?" and SAVE again replaces), **HOME** cancels (nothing is written). The pop-up "SAVED U05" confirms.

### SYNTH settings

Drum volume 0-10, Drum kit ACOUSTIC / 808 / CHIP, **Hold** OFF / ON (released keys keep sounding; the next key after all are up starts a new chord; the arpeggiator latches too; off, HOME and
leaving SYNTH release everything; not saved). SELECT moves, ALGORITHM, PLAY or EDIT changes, GLO or HOME leaves (saved).

## Pop-ups

A **value pop-up** is the box over the screen with a title and a value, opened when a knob or button changes a setting (K1-K4, SELECT, PRESETS, ALGORITHM, the
layer buttons, SEQ in BACKTRACK ...). It closes 1.5 s after the last turn, or by a press, which then does its job; the music and the lights go on.
The **Start** pop-up shows the section's name large under the bar number.

The setting **Pop-ups** (GLO twice): ON or OFF. OFF silences the value pop-ups, the "Track Selected" box and the "NOT IMPLEMENTED" box. It does not silence
confirmations and errors ("SAVED U05", "NOT SAVED"), questions, warnings, FACTORY RESET and WIPE. SYNTH's bottom row shows the turned value instead.
**Pop-ups is ON again after every firmware update.**

## Built-in songs

From 0.10.5 the firmware itself holds the starter library, `songs/library.txt`: **15 songs and 42 backtracks**, packed small inside the firmware (about 26 KB). They are
a second source beside the song store, so a **new FM-1, or one after a factory reset, already has them**: SONG LEARN lists the 15 songs and BACKTRACK the 42 backtracks,
folders and categories as for any song, and they open and play exactly like a sent song. Private songs are never built in.

- **The store wins.** A song you send with the same slug as a built-in (for example `oh-susanna`) replaces its built-in copy in the lists; **deleting** it brings the built-in back.
  There is never a duplicate in the list.
- **Sending** a song that is not built in adds it to the store as before. **Deleting** a song that is only built in does nothing (it is not in the store: `fm1song delete`
  answers "not found"); a built-in cannot be removed except by a different firmware.
- **WIPE SONG STORE and the factory reset** erase the store (and the presets and settings, for the reset) but not the built-ins: the screen then says "Only the built-in songs now."
- **`fm1song list` shows only the store**, never the built-ins: its song count is the store's. A unit with nothing sent lists "0 song(s)" and still plays the 57 built-ins.
- The built-ins use no song-store space. Each is unpacked into a small buffer when it is opened (SONG LEARN one at a time, BACKTRACK two while it swaps versions);
  a built-in that failed to unpack or check would show SONG ERROR and the rest would work.
- If the flash chip is not usable ("NO SONG STORAGE") the lists stay empty, built-ins included.

## When there is nothing to show

With the built-ins, the two empty screens below appear only if the built-in pack itself is damaged (and the store is empty), or after nothing is left to list.

| Screen | Text |
|---|---|
| SONG LEARN, no songs | "NO SONGS YET / Please visit our website / to download songs. / They stay here when it is off." |
| BACKTRACK, no backtracks | "NO BACKTRACKS / Please visit our website / to download songs." |
| the flash chip is not usable | "NO SONG STORAGE / The flash chip is not usable / (RAM ONLY): songs cannot be kept." The settings and presets are not kept either |

## A clean install and the factory reset

A **factory reset** (`tools/fm1song.sh factory-reset --yes`, run by you; without `--yes` it only explains) erases the song store, both preset sectors (U01-U30) and puts the
settings back to their defaults; the unit then shows "FACTORY RESET DONE / SWITCH OFF AND ON" and reads nothing until it is switched off and on. It is refused in SYNTH and
BACKTRACK. The firmware and the panel calibration stay. `tools/fresh_install.sh PACKAGE` does the install, the reset and the song library in one go. After a reset the unit
shows the built-in songs only (the empty screens appear only if the built-in pack is damaged); the `fresh_install.sh` library send then stores copies of the same 57 files.

## The fuzz (M16)

FUZZ (the FX 3 page; E-GUITAR and NIGHT DRIVE use it) drives harder into a clipper with different limits up and down, with the lows taken out before it and a brighter tone after (darker as FUZZ rises). A note's start no longer pops.
