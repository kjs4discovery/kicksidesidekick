# Milestone M14: instructions. Make room first, then the user's M13 notes: fixes in every mode, SIMPLE SYNTH,
# THEORY PLAYGROUND reworked (BASS LAB, CALL & RESPONSE, MAKE IT SAD and COMPING LAB updates, info screens, groups)

From the planning chat, 2026-12-01. Scope: the user's M13 notes (vault: Brainstorms/2026-11-04 Prototype feedback, "2026-12-01"),
their answers in the planning chat, vault Decisions D079 (test only what's new or changed), D080 (trial builds ≥ 10 KB free) and
D081 (this scope). A **try-it build**: not for the Hub or the website.

State at the start: 0.13.0-m13 (FM-1_84001300, commit 7e7663f), with **10,316 B of app space free** (M13-06).

Version: **0.14.0** (`--release 0.14.0-m14`), package `build/step-M14/fm1acc-0.14.0-m14.fwsc`, identity FM-1_84001400 if
the scheme holds.

## Read this first
- **MUST / MUST NOT** are hard rules. Everything else is the intended design. Choose the SMALLEST change that keeps an idea
  when the code fights it, and record it in **docs/decisions-M14.md** (M14-01, ...).
- **MUST NOT** change:
  - the song store's flash code;
  - the USB song commands;
  - the update loader;
  - the rescue combos;
  - the factory reset;
  - the settings record's layout (new settings are session-only unless they fit a spare byte; record which);
  - the preset record or container layout;
  - the song format or any song or backtrack file;
  - `band_styles.txt`;
  - firmware/vendor/ sources;
  - CLAUDE.md's hardware rules.
- **REC stays unused** (D021).
- **Order of work = priority.** Do the parts in order. **Part 1 (making room) comes before any feature.**
- **Budget (MUST, D080):** app free **≥ 10,240 B**, RAM free ≥ 4 KB, CPU ≤ 60 %.
  - **If a later part does not fit, drop in this order:**
    1. the M13 restorations (Part 8);
    2. the waveform view;
    3. MAKE IT SAD's K3 complexity;
    4. the info windows' long texts (keep the one-line DO THIS versions);
    5. COMPING LAB's welcome screen (its info window stays).
  - Never drop a fix (Part 2), the About page, BASS LAB or CALL & RESPONSE without asking.
  - **Every drop is recorded in decisions-M14.md AND in the install note's "Dropped" list.** The planning chat adds them to
    the backlog.
- **Testing (D079), short:** build after each part, then one short smoke run at the end (Part 9). No regression suites
  and no exhaustive combinations: the user tests by hand.
- **Restore point:** commit the plan and HANDOFF note, tag 7e7663f `pre-m14`, and push if credentials allow.
- **Never run a device command.** End with docs/step-M14-install.md and STOP.

## PART 0 — Restore point, decisions file, baseline
- Record the baseline: app, RAM, CPU (SYNTH worst, BACKTRACK ELECTRO worst), and bt_prepare's time.

## PART 1 — Make room (before anything else)
1. **Compiler settings.** fm1.toml compiles our synth.c, vsynth.c, player.c, song.c, gen.c, store.c, upreset.c and
   builtin.c, plus about 20 EAS units, at -O2. Only the audio path needs speed.
   - Move to -Os every unit (or function, with `__attribute__((optimize("Os")))` if a unit mixes both) that isn't on the
     audio interrupt's path: store.c, upreset.c, builtin.c, song.c, gen.c, and EAS's config, data, MIDI parsing, mididata,
     pan and any non-render unit.
   - Measure the bytes saved per unit, the CPU (MUST ≤ 60 %) and bt_prepare's time (it must stay under the knobs' 300 ms
     idle + 250 ms lead; record it).
   - Revert any move that breaks timing.
2. **Linker and duplicates.** Check that `-ffunction-sections -fdata-sections` and `--gc-sections` are on (turn them on if
   not, with a full emulator boot check). Find duplicated strings and tables (`nm --size-sort`, `strings`), and merge the
   obvious ones.
3. **Compressed text.** The user wants many info screens (Parts 4–7). Store all long texts compressed with the built-in
   pack's decoder (M10.4: LZ77 with a dictionary, bounds-checked), decoded on demand into a small buffer: the help screens,
   the info windows, the welcome screens and the "What are theory nuggets?" text.
   - Generate them from one text file, `tools/texts.txt`, so the user can edit wording.
   - A host test checks that every text decodes and fits its screen's line budget.
4. Record each step's saving and the new free space. **The rest of the plan is sized against that number.**

## PART 2 — Fixes in every mode (the user's notes)
1. **Mode screen:**
   - The keys play a sound: the stock preset **PARKER**.
   - The THEORY PLAYGROUND sub line counts its items automatically (never a hard-coded "3 nuggets").
   - **SYNTH is renamed SIMPLE SYNTH**, with the sub line "a simple synth & drums".
2. **Version number:** remove it from the "All songs" page. It appears only on the splash and on a new **About** page.
   - The About page is a new row at the end of SONG LEARN's Settings, opening a screen with: "KickSide", the version, the
     songs installed (songs and backtracks, built-in and yours, counted), and "For more, visit kicksidesidekick.com".
   - Any key or HOME closes it.
3. **SONG LEARN and BACKTRACK: swap PRESETS and K4.** PRESETS = the melody sound (the preset list) everywhere; K4 = the key.
   Update every hint row, help screen, pop-up title, docs/controls.md and docs/reference.md. Record that the website's guides
   are now out of date.
4. **BACKTRACK progression list:** names only ("POP 3", not "4 POP 3").
5. **BACKTRACK deferred changes:**
   - Every change that waits says so in its pop-up, always: "will start at the next phrase" (progression, style, structure)
     or "will start at the next bar" (complexity, key). Fix the case where K2 (style) sometimes didn't show it, and say what
     caused it.
   - The waiting text is one size bigger than today.
6. **Modal progressions are labelled by their mode, not MAJOR / MINOR:** DORIAN (19), PHRYGIAN (37), MIXOLYDIAN (11),
   LYDIAN (41).
   - The FULL SCALE scale guide uses that mode's scale: A Dorian has F♯, A Phrygian B♭, C Mixolydian B♭, C Lydian F♯,
     transposed with the key.
   - Do this with a small firmware table keyed by backtrack number. The files stay unchanged.
   - Check the rest of the 42 for any other modal progression and list them in decisions.
7. **THEORY PLAYGROUND, everywhere:**
   - The pop-up for a button with no job is **the same as in the other modes** (text and look).
   - No screen says "SELECT restarts" (it doesn't).
   - The help never shows the same text twice.
   - **One control map for every theory page:** PRESETS = the sound of the keys you play · ALGO = key · SELECT = tempo ·
     PLAY = start / stop · GLO = info about what's selected · HOME = back. K1–K4 and SEQ / EDIT per page as below.
8. **The celebration** is simpler: the mascot, the fireworks and "Good job!", **with no blinking** (nothing flashes on and
   off), then "PLAY again · HOME". The key-light sweep stays.

## PART 3 — SIMPLE SYNTH
1. **The LFO on FILTER is inaudible (user report).**
   - Measure, in vsynth_test, the brightness change (e.g. spectral centroid or the filter's cutoff over time) with TARGET
     FILTER, DEPTH 127, RATE 64 on every stock preset, on both engines.
   - Find the cause. Suspects: ±24 cutoff steps is too little; the presets' open cutoff; the PHASE engine's filter not
     receiving `m.cutoff`.
   - Fix it so FILTER at DEPTH 127 sweeps about ±4 octaves and is clearly audible on both engines. Record before and after.
2. **Waveform view replaces SCALE lock on SCL** (the user's choice).
   - SCL toggles a live oscilloscope box on the main screen: the synth's output, the last frame's samples, triggered on a
     rising zero crossing so the shape stands still, scaled to the box.
   - The SCL light is on while it's shown.
   - **Remove SCALE lock's code, pop-up and settings** (keep the shared scale-mask function BACKTRACK uses). Update help and
     docs.
3. **Five new stock presets**, appended **after** the 30 (positions 31–35, so saved references don't shift; check `pl_ref`).
   Voice them by ear in the emulator, at the same loudness as the others (vsynth_test LEVELS).
   - **WOBBLE BASS:** ANALOG saw bass, low cutoff with resonance, LFO FILTER about 2 Hz deep.
   - **VIBRATO FLUTE:** a soft, breathy lead, LFO PITCH 5 Hz shallow, gentle attack.
   - **SIREN LEAD:** a bright lead, LFO PITCH slow and deep, GLIDE long.
   - **PULSE PAD:** a wide pad, LFO FILTER 0.3 Hz, slow attack and release, chorus.
   - **PORTA BASS:** a mono-style bass, short GLIDE, punchy envelope.

## PART 4 — THEORY PLAYGROUND frame
1. **List with groups**, like the song library's folders:
   - first row **"What are theory nuggets?"**;
   - then the groups **ALL NUGGETS** (the default, open), **PLAY ALONG** (BASS LAB, CALL & RESPONSE), **HARMONY** (MAKE IT
     SAD) and **RHYTHM** (COMPING LAB).
   - Each nugget has a group field, so new nuggets just name a group.
2. **"What are theory nuggets?"** opens an info window; any key or button closes it. Text (keep the meaning; fit the
   window):
   > Theory nuggets are short, hands-on music lessons. Each one plays real music while you turn a knob or play the lit
   > keys, so you hear an idea before you read about it. Pick one, press PLAY and follow the yellow bar at the top. Press
   > GLO in any nugget to learn more about what you're hearing.
3. **Info window** (one component for every info text): a title, wrapped text, and "Press any key to close".
4. **Welcome screens:** every nugget opens on a welcome screen that says what it is and how to use it: the title, 3–4
   short lines, the controls that work, and "PLAY to start".

## PART 5 — BASS LAB (replaces BE THE BASS PLAYER)
An explorer like COMPING LAB, built for learning bass. The user chose **hear it, then your turn**.
- **Music:**
  - the same four progressions as COMPING LAB (POP, MINOR, JAZZ, BLUES);
  - the band plays drums (on by default; SEQ toggles them) and a quiet chord comp (COMPING LAB's BALLAD MEDIUM on the
    harmony layer);
  - the bass layer plays the chosen **bass line** in LISTEN, and is muted in YOUR TURN.
- **Controls:**
  - **K1** progression · **K2** bass style (below) · **K3** level (SIMPLE / MEDIUM / BUSY).
  - **K4 LISTEN / YOUR TURN** (starts on LISTEN).
  - **PRESETS:** your bass sound, from the bass presets only: DRIVE BASS, OUTRUN BASS, EDS, WOBBLE BASS, PORTA BASS
    (default DRIVE BASS).
  - **ALGO** key · **SELECT** tempo · **SEQ** drums · **GLO** the style's info window · PLAY · HOME.
  - The keys start **one octave down** (OCT− on entry; OCT± still work).
- **Lights (always):** the bass note due now bright, the next one dim (100 ms lead, as BACKTRACK).
- **Screen:**
  - DO THIS bar: in LISTEN, the style's short line plus "Turn K4 when ready"; in YOUR TURN, "Play the lit keys".
  - The settings line (all values).
  - The chord strip.
  - **One row of squares for the bass line** (COMPING LAB's grid, LH row only, with degree letters and the playhead),
    bigger since it's alone.
  - The controls bar.
- **Data:** the bass lines go in COMPING LAB's table format (tools/comp_patterns.txt, a `BASS` section, LH only). The new
  LH letters are **P** (the key's home note, for the pedal) and **D** (a scale note a step above or below the next root).
  Reuse COMPING LAB's engine and grid.
- **The 8 bass styles** (steps 4 = 16 a bar; steps 3 swing = 12). A short line goes in the DO THIS bar; the info text goes
  in the GLO window (from tools/texts.txt; checked against sources by the planning chat):
  1. **ROOTS** (ballad) · S `R---------------` · M `R-------R-------` · B `R...R...R...R...`
     - Short: "Play the chord's root."
     - Info: "The plainest bass line: the root of each chord, the note the chord is named after. It tells your ear which
       chord is playing and leaves room for everything else."
  2. **ROOT & FIFTH** (country, folk) · S `R-------F-------` · M `R...F...R...F...` · B `R...F...R...A...`
     - Short: "Root, then the 5th."
     - Info: "Root on beat 1, the 5th on beat 3: the classic country and folk two-beat. The 5th is in the chord and sits
       far from the root, so it's the safest second note. BUSY adds a note on beat 4 that leads into the next root."
  3. **ROCK EIGHTHS** (rock) · S `R...R...R...R...` · M `R.R.R.R.R.R.R.R.` · B `R.R.R.R.R.R.O.R.`
     - Short: "The root on every eighth."
     - Info: "Driving eighth notes on the root under every chord: all push, no decoration. BUSY pops up an octave before
       the end of the bar."
  4. **OCTAVE BOUNCE** (disco, funk) · S `R...O...R...O...` · M `R.O.R.O.R.O.R.O.` · B `R.O.R.O.R.O.A.O.`
     - Short: "Low root, high root."
     - Info: "The root, then the same note an octave up, bouncing on every eighth: the sound under disco's four-on-the-
       floor."
  5. **ARPEGGIO** (pop ballad) · S `R...T...F...T...` · M `R...T...F...O...` · B `R.T.F.O.F.T.F.A.`
     - Short: "Walk up the chord."
     - Info: "The chord played one note at a time: root, 3rd, 5th, octave. You hear the whole chord in the bass line."
  6. **WALKING** (jazz, blues) · swung · S `R.....F.....` · M `R..T..F..A..` · B `R..T..F.fA..`
     - Short: "A note on every beat."
     - Info: "A walking bass plays a note on every beat. The root lands on beat 1, chord or scale notes fill beats 2 and 3,
       and beat 4 leads into the next root, often a half step above or below it. It never stops moving. SIMPLE is the
       'two-feel' (half notes) that jazz bassists use before they walk."
  7. **PEDAL POINT** (film, rock intros) · S `P---------------` · M `P...P...P...P...` · B `P.P.P.P.P.P.P.P.`
     - Short: "Hold the home note."
     - Info: "A pedal point holds one note, usually the key's home note, while the chords above it change. The bass
       refuses to move and the tension builds until it lets go."
  8. **BOOGIE-WOOGIE** (blues) · swung · S `R..T..F..S..` · M `R.TF.S7.SF.T` · B `R.TF.S7.SF.A`
     - Short: "Up the chord and back."
     - Info: "Eight notes to the bar: root, 3rd, 5th, 6th, flat 7th, then back down. It outlines each chord and swings."
- Drums per style: reuse COMPING LAB's grooves (ROOTS → BALLAD, ROOT & FIFTH → POP EIGHTHS, ROCK EIGHTHS → POP EIGHTHS,
  OCTAVE BOUNCE → FUNK STABS, ARPEGGIO → BALLAD, WALKING → CHARLESTON, PEDAL POINT → POP EIGHTHS, BOOGIE-WOOGIE →
  BOOGIE-WOOGIE).
- No goal and no celebration.

## PART 6 — CALL & RESPONSE (replaces FILL THE GAP)
The goal is to demonstrate call and response. The band keeps playing all the time.
- **Form:**
  - a 12-bar blues (backtrack 20), SHUFFLE, played **3 times (36 bars)**, then a 2-bar ending, then the celebration;
  - in every 4-bar line, bars 1–2 are the **call** and bars 3–4 your **response** (2 bars each, the user's choice). That's
    the blues's own call-and-response shape.
- **The call:** a **band melody** on GM **Harmonica** (program 23, 0-based 22) plays a 2-bar riff from the table below, over drums,
  bass and chords. The same riff repeats in the line's three calls (the blues AAB habit), and each chorus takes the next
  riff.
- **The response:** the band keeps playing drums, bass and chords. You answer on the keys with **your own sound**
  (PRESETS: default E-PIANO, never the harmonica).
- **Lights:**
  - during the call, the riff's notes as they play (so you can echo them);
  - during the response, the blues scale, with the blue notes (♭3, ♭5, ♭7) at their own brightness.
- **DO THIS bar:** "LISTEN to the call" / "YOUR TURN: answer with the lit keys" (with a one-beat "get ready" before your
  turn).
- **Controls:** ALGO key · SELECT tempo (default 92) · PRESETS your sound · PLAY · HOME · GLO info.
- **Info text:** "Call and response is a conversation in music. One player plays a phrase, the call, and another answers
  it, the response. The blues is built on it: in each 4-bar line the singer calls for two bars and an instrument answers
  for two. Copy the call, change it, or answer it your own way."
- **Visual:** M12's BAND / YOU speech bubbles (sparks for your notes), with a small "CHORUS 1/3" counter.
- **Ending:** the band plays a 2-bar ending on the I chord, then the simplified celebration (Part 2.8).
- **Call riffs** (original, from the blues scale; semitones above the key's home note at step: the 12-step swung grid,
  "-" holds). Name them in the table so the user can edit them:
  - R1 `bar1 0:12 3:10 5:7 6:5 9:3 | bar2 0:0 -`
  - R2 `bar1 0:0 3:3 5:5 6:6 9:7 | bar2 0:10 3:7 -`
  - R3 `bar1 0:3 2:4 3:7 6:12 9:10 | bar2 0:7 3:5 5:3 6:0 -`
  - R4 `bar1 0:7 3:7 6:10 9:7 | bar2 0:5 2:3 3:0 -`

  Chorus 1 uses R1, chorus 2 R2, chorus 3 R3 (R4 spare). The riffs are relative to the key, not to each chord: the blues
  scale fits all three chords.

## PART 7 — MAKE IT SAD and COMPING LAB updates
**MAKE IT SAD:**
- **Every song** (built-in and the user's), sorted as the library with its groups.
- The screen shows the mode the file says, and K2 switches to the other:
  - a **major** song flips to MINOR (the 3rd and 6th lowered, as M12);
  - a **minor** song flips to MAJOR (the ♭3, ♭6 and ♭7 raised).
  - A song whose file names a key change, or whose chords leave the key a lot, gets a small note: "This song changes key:
    only its first key flips."
- **Welcome text:** "Pick a song, then switch it between major and minor and hear how the mood changes."
- **K3 COMPLEXITY:** SIMPLE / MEDIUM / BUSY, the band's harmony, bass and drums **at the same level together** (map to
  SONG LEARN's levels: SIMPLE H1 B1 D1 · MEDIUM H3 B2 D2 · BUSY H5 B4 D3; record the mapping).
- **K4 LIGHTS:** HARMONY (default: the chord playing) / MELODY / BASS / OFF.
- K1 song · K2 MAJOR / MINOR · PRESETS your sound · SELECT tempo · GLO info (the major / minor explanation).

**COMPING LAB:**
- A **welcome screen**: "Comping means playing the chords under a tune. The same chords can sound like a ballad, bossa or
  boogie, depending only on the rhythm. Pick a progression, then turn K2 for a style and K3 for more notes."
- **K4 LIGHTS:** BOTH (default: harmony and bass) / HARMONY / BASS / OFF. This brings back M13's dropped key lights.
- **EDIT = HANDS:** BOTH / RIGHT ONLY / LEFT ONLY (moved off K4).
- **Drums on by default, 20 % louder** than M13 (M13: `player_quiet(1, 50)` → 60, or the nearest).
- **PRESETS:** your keys' sound. **ALGO:** key (moved off PRESETS).
- **GLO:** the pattern's info window (texts below, in tools/texts.txt). The about line stays.
  - **BALLAD:** "Held chords leave space for a singer. Whole and half notes; the bass steps to the 5th. The simplest comp,
    and often the best."
  - **POP EIGHTHS:** "A chord on every eighth note drives a pop or rock song. Keep the right hand close so the top note
    barely moves."
  - **TRESILLO:** "3 + 3 + 2: three hits spread over the bar, almost a triplet but still straight. It's everywhere in pop,
    Latin and reggaeton."
  - **CHARLESTON:** "Long on beat 1, short on the 'and' of 2: the classic jazz comping rhythm from the 1920s. Flip it to
    the 'and' of 1 and beat 3 for the reverse Charleston."
  - **BOSSA NOVA:** "Brazilian, calm and syncopated: the chords land just ahead of the beat over a steady root-and-5th
    bass. Usually a two-bar pattern."
  - **REGGAE SKANK:** "Short chords on the off-beats; the beat itself belongs to the bass and drums. Reggae's drummer often
    leaves beat 1 empty (the one drop)."
  - **FUNK STABS:** "Short, tight stabs on the sixteenths with lots of space between. Funk is about where you DON'T play."
  - **BOOGIE-WOOGIE:** "The left hand walks up the chord and back, eight notes to the bar, while the right hand shuffles.
    Swung."
  - (ALBERTI and STRIDE: their texts too, if Part 8 restores them.)

## PART 8 — Restore M13's drops, if the budget allows (in this order)
1. COMPING LAB's Roman numerals under the chord names.
2. The level "what changed" lines (COMP_WHAT).
3. BLUES's "1/3" line label.
4. STRIDE.
5. ALBERTI.

Whatever doesn't fit goes on the install note's Dropped list.

## PART 9 — Docs, build, tests, install note
- **Docs:** controls.md and reference.md (every change above, version 0.14.0), README's mode names.
- **Release build twice.** Record app free (MUST ≥ 10,240 B), RAM and CPU (SYNTH worst with the waveform view; BACKTRACK
  ELECTRO; BASS LAB and CALL & RESPONSE BUSY with drums).
- **Tests: a short smoke run only** (the user, 2026-12-01: this build is for them alone, so keep the testing cycle short).
  - **Host, only where a mistake would be silent:**
    - texts_test: every text decodes and fits;
    - comp_test: the tables, plus the P and D letters;
    - one vsynth_test case: the LFO FILTER sweep before / after, as the fix's evidence.
  - **`tools/m14_test.py` (emulator), once, short:**
    - the package boots;
    - every new or changed screen opens, plays about 5 s with no halt, and HOME returns;
    - one check each for the riskiest changes: the PRESETS / K4 swap in SONG LEARN and BACKTRACK, CALL & RESPONSE's harmonica
      call and its ending after 36 bars, BASS LAB's YOUR TURN muting the bass, MAKE IT SAD flipping one major and one minor song;
    - the CPU worst cases from Part 9's build line.
  - **No exhaustive combinations:** not every style × level × progression; one of each is enough.
  - **Screenshots:** one per new screen, read for legibility.
  - **The rest is the user's by-hand check on the unit.**
- **docs/step-M14-install.md:**
  - install over 0.13.0, nothing to send; rollback: the 0.13.0 package and tag `pre-m14`;
  - a by-hand checklist, one line per user note;
  - **"Dropped" (every item dropped in M14, with its size)** and **"Still to restore from earlier builds"**;
  - say plainly that the website guides need updating for the PRESETS / K4 swap and the renamed modes.
- LOG; commit after each part; push if credentials allow. STOP.
