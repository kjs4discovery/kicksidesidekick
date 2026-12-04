<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->
<!-- Copyright: The KickSide author -->
# KickSide changelog

What changed for players, newest first. Every release is on the GitHub Releases page. The firmware version is the number on the splash screen, lower right.

## 1.0.2 - 2026-12-04

**KickSide is out of beta.** This is the first public 1.0 release. It is a big update from 0.10.7, the last public version. 1.0.0 and 1.0.1 were never released.

### New: THEORY PLAYGROUND
A new fourth item on the mode screen: six short, hands-on nuggets about how music works. There are no scores and no pass or fail. Each has a welcome screen and a GLO info window, and each opens stopped, so press PLAY to start.

- **BASS LAB**: hear a bass line, then play it yourself. Ten bass styles, from ROOTS to WALKING, BOOGIE-WOOGIE and SMOOTH LINE. Your keys light up. Green or red lights tell you whether you hit the beat.
- **CALL & RESPONSE**: a harmonica plays a short riff over a 12-bar blues, and you answer it. There are 12 different riffs.
- **MAKE IT SAD**: pick one of eight familiar songs and flip it between major and minor. Watch the face change.
- **COMPING LAB**: how a pianist plays behind a band. Pick a chord progression, a comping pattern and a level (SIMPLE, MEDIUM or BUSY). The right-hand and left-hand rhythms show as squares with a moving playhead. You can hear both parts, the harmony alone or the bass alone.
- **THE CIRCLE OF FIFTHS**: four chapters. Hear the chords of a key, key changes (jump around the circle and hear where you land), the relative minor, and sharps and flats on a staff. ALGORITHM walks through all 24 keys.
- **THE MAJOR/MINOR GAME**: hear a chord and answer with OCT- for major or OCT+ for minor. There are eight levels, from simple chords up to scales, and a mix. A right answer gets fireworks and a "Good job".

### SIMPLE SYNTH (it was called SYNTH)
- **LFO + GLIDE** page. The LFO can lock to the tempo (1 bar down to 1/16).
- **MORPH** page: blend your sound into another preset of the same engine.
- The arpeggiator is now **OFF / SYNC / FREE**. SYNC puts every step on the drums' beat.
- **Drum fills and an ending** on the drum page.
- A **visualizer box** on SCL, on by default: WAVEFORM, EQ, VOICES, STEREO XY, SYNTHWAVE (it has hidden surprises) and FIREWORKS. A **drum strip** shows while the drums play. You can switch it off in the settings.
- **HOLD** keeps released keys sounding.
- A chorus fix at high DEPTH settings, and five new built-in sounds. There are now 35 built-in sounds, plus 30 places for your own.

### Everywhere
- **Send songs from any mode.** You no longer need to be on the mode screen when you send or delete a song.
- A **light show on the keys** at power-on. It differs from one power-on to the next.
- In SONG LEARN and BACKTRACK, **PRESETS now picks the melody sound and K4 picks the key** (they were the other way round).
- A new About page, a "Great job!" ending with fireworks, a chime, and clearer welcome screens ("Press PLAY to continue").
- Knob turns are no longer lost while a screen is busy.
- **REC no longer has a job.** It shows the usual "no job" pop-up.
- Many wording and screen fixes. Words are spelled out (HARMONY, COUNT-IN, "PLAY: resume"), the tab and piano-roll views no longer cover the string names, and the knob pop-ups sit over the new screen.
- The 42 built-in backtracks are now built on the FM-1 when needed, which frees room for the new features. They sound the same.
- **Oh! Susanna** is now 110 BPM. See the upgrade note below.

### Fixed
- RELATIVE MINOR in THE CIRCLE OF FIFTHS spells its chords from the key (in F# major it shows C# and E#dim).
- THE CIRCLE OF FIFTHS opens stopped, plays 8 chords in chapter 1, and its jumps stay between the two rings.

### Upgrading from 0.10.7
- Your songs, saved presets and settings stay.
- **Pop-ups turns ON again** after the update, as after every update.
- **Oh! Susanna:** if you sent that song to your FM-1 earlier, your copy still plays at the old tempo. To get the new one, delete your copy (the built-in one comes back) or send it again.
- The way back: install the 0.10.7 package from its GitHub release, or press **Back to official V15** on The Firmware Hub.

### Known limits
- **No tempo knob in the scrolling and staff views.** SELECT zooms there. To change the tempo, press EDIT to switch to another view.
- Tested on one real FM-1, with the Puya flash chip, on official firmware V15. The newer **UCUN flash chip** and units with official **V16** are covered by the same code but **untested on real hardware**. Do not update an FM-1 to V16 before installing KickSide.
- As with any custom firmware, install at your own risk. Read the README first.

## 0.10.7 - 2026-11-23
Identity changed to FM-1_84, because FM-1_58 clashed with another firmware on The Firmware Hub. Songs, presets and settings are unchanged. First version listed on The Firmware Hub.

## 0.10.6
First release on GitHub: SONG LEARN, BACKTRACK and SYNTH, a built-in library of 15 songs and 42 backtracks, and your own songs over USB.
