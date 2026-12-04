# LOG

Written by Claude Code, append-only, newest entry at the bottom. The planning
chat reads this. One entry after every step and before ending a session, in
this format:

```
YYYY-MM-DD HH:MM — Step X.Y —
Status: done | partial | blocked
Did: bullets
Learned / measured: bullets (versions, IDs, numbers, file paths)
Hardware touched: none | read-only | WRITE (what, by whom)
Questions for the planning chat: bullets, or "none"
Next: the next step as you understand it
```

---

*(Entries before Milestone M5: docs/archive/LOG-before-M5.md.)*

2026-11-06 16:08 — Milestone M5, Part 1 (fixes from the M4 test) —
Status: done (emulator); committed; tested release build kept
Did (docs/controls.md "M5 Part 1"):
- **Equal loudness:** every layer was measured alone at every level in every song, 12 s from the first bar, before
  and after (tools/m5_test.py level_loudness).
  - Generated levels: harmony L4/L5 velocities 58/48 → 70/58 (arpeggio 70/56), bass L1 84 → 97.
  - Imported parts: scaled to the loudness of the generated level they replace (importer.match_loudness, a model
    where amplitude goes with velocity squared).
- **Let It Be:** the harmony is the file's piano alone; it was piano + organ, and the organ held every chord.
- **Bass in its real octave:** generated roots E1–D#2 (tools/fm1song/arrange.py).
  - Setting "Bass sound: REAL / +1 OCTAVE", default +1 OCTAVE. The player sounds the bass layer +12 and releases
    its notes when the setting changes.
  - The bass-clef notation is written an octave up.
  - The bass tab chooses a hand position: 4 frets, the nearest string, a shift costing by its length, open strings
    free. The position comes from the 8 notes before, so a note never changes as the view scrolls.
  - The tab labels were already right (G at the top). The user saw the D/G strings because the bass was an octave
    high.
- **Harmony L4/L5 lights:** every note the harmony plays in the chord lights (the octave notes of the arpeggio
  were missing).
- **Top line:** the label is laid out first and the second line ends before it (no overlap).
- **Track boxes:** "L1" and "FULL" apart, in two colours.
- **Fresh start per song:** the view; the key and tempo were already reset.
- **Splash:** 4 s, plus a start-up melody: our own motif C5 E5 G5 B5 → E6 on electric piano, reverb send 70,
  channel volume 80, velocity 84/70.
- **Controls hint pop-up:** before a song's play screen, up to 10 times, then off; setting "Controls hint"; the
  stopped legend alternates with the short form.
- **Settings:** the record grew at its end (v2[8], hint_count). **An M4 record is read**, with the new fields set
  to their defaults (no reset this time). 10 rows, scrolling.
- **tools/m5_test.py** (from m4_test.py):
  - OPEN_MS 4400 / PLAY_MS 6200 for the 4 s splash, and early literal times moved.
  - The test flash has the controls hint turned off; a copy with it on is kept for the hint checks.
  - The new m5p1 group.
Learned / measured:
- **Level loudness, before (M4 build) → after (Part 1 build),** RMS per level:
  - generated songs: harmony L4/L5 were 0.70x of L1–L3 and bass L1 0.75x of L2–L4. Now every layer of all 9 songs
    is within 1.6x (worst Danny Boy harmony 1.40);
  - Let It Be harmony L3 3538 → 723 (the others about 740);
  - Creep bass L3 4231 → 1913 (1660–1733);
  - Rockin bass L4 5528 → 2051 (1950–2537);
  - True Colors harmony L3 1041 → 231 (about 580): now too soft;
  - Zombie harmony L3 651 → 236 (about 395), bass L4 1085 (about 2100): too soft.
  - The loudness model is approximate for strummed guitar parts. Within 2.5x everywhere, against up to 5x before.
- m5p1 on the dev build: ALL PASS.
  - The splash is still up at 3.9 s, and the melody plays its 5 notes.
  - The hint shows 10 times, then is off.
  - View, key and tempo reset when a song opens again.
  - The bass is written 28..46; it sounds 48 (+1 octave) or 36 (REAL).
  - L5 lights 4 keys.
- Release build build/step-M5/part1/fm1acc-0.5.1-m5p1.fwsc: FM-1_46000501, sha256
  34104a5b22fecce8124200b8592a2019586ca1d09378a2b9b3ddce1631f929fb. pytest 78 pass.
Choices (with reasons):
- **Loudness:** fixed velocity factors for generated levels, and a per-part scale at import. These are things the
  device's generator (Part 2) can repeat exactly; a whole-level normalization pass on the device would not be.
- **Start-up melody:** our own rising major-7th motif (the plan's suggestion).
- **Controls hint:** saving its count writes the settings sectors at most 10 times.
Hardware touched: none
Questions for the planning chat:
- The private songs' file parts are now within 2.5x but some are softer than the rest. Is that good enough for test
  songs, or worth a measured calibration later?
Next: Part 2 (storage: generate levels on the FM-1, play only the chosen level, format 2.0, store packing).

2026-11-06 19:40 — Step M5 Part 2 (storage, D029 A+B+C) —
Status: done (emulator); committed; early checklist 1 written
Did:
- Format 2.0: chart, sections, melody, style (STYL) and only the stored levels (NT chunks, bars as patterns); the
  FM-1 generates harmony L1-5, bass L1-4, drums L1-3 (firmware/app/gen.c, a port of arrange.py + arrange.canonical).
- Plays one level a layer (song_build into a region per layer, 192 KiB; player_hold while a level is rebuilt).
- Store v2: 512 B blocks, several songs a sector, delete = magic zeroed, receive straight into flash, compaction
  (dry run on a model, one sector kept free), M4's FM1R records still read. Up to 200 songs.
- fm1song: 2.0 by default; to an M4 FM-1 it sends 1.3; SEND carries the slug. Importer: no cutting.
- Tests: pytest 93 (golden C vs Python), store_test ALL PASS, fuzz, m5_test p2 checks; docs updated.
Learned / measured:
- Our 9 songs 168,712 B (1.3) -> 11,312 B (2.0), 28 blocks in 4 sectors. All 14 songs (5 private, whole): 252 of
  552 blocks. C and Python generators: identical events, all 14 songs, every level.
- Package build/step-M5/part2/fm1acc-0.5.2-m5p2.fwsc, FM-1_46000502, sha256 968f0650...3301 (rebuilt from the
  commit's tree: the same hash). Full suite on it: 276 checks ALL PASS (build/step-M5/part2/emu-full/report.md).
  Fuzz 600 s: 768,000 files, no report. RAM .data+.bss 74,736, pool 289,312 of 344,064.
- Choices made while away: delete writes zeros over a record's magic (NOR bit-clearing, as fl_write allows); a
  record of <= 8 blocks stays inside its sector; 2.0 needs ppq 480 and notes in both voicings of a rooted chord.
- HANDOFF 17:15 (trim Part 3, stop after it) followed: it narrows the prompt; checklist named
  docs/step-M5-early-install-1.md.
Hardware touched: none
Questions for the planning chat: none
Next: Part 3 trimmed (mode screen, SYNTH with ANALOG, chorus, delay, arp, 20 presets), early checklist 2, STOP.

2026-11-06 21:30 — Step M5 Part 3 (trimmed per HANDOFF 17:15: mode screen + SYNTH) —
Status: done (emulator); committed; early checklist 2 written; STOP for review (Parts 4-5: next milestone)
Did:
- Mode screen after the splash (mascot, LEARN / SYNTH, cursor on LEARN; SELECT, PLAY). Rescue unaffected.
- SYNTH: Felucca-Engines' ANALOG only (MIT files vendored in firmware/vendor/felucca-engines, VENDORED.md); our
  host (8 voices, ADSR, PWM LFO), chorus, ping-pong delay (dotted eighth at the tempo), arpeggiator (up/down/up-down,
  1/4 1/8 1/16, 60-200 BPM), OCT, knobs (K1-K4 cut res atk rel, ALGO chorus, PRESET delay), 21 presets of ours.
- Delay/chorus lines reuse the song buffer; a SEND in SYNTH mode is refused (result 9); LIST reports the mode.
- tools/vsynth_test.sh (laptop, ASan/UBSan): 21 presets sound, no clipping, voices end, arp steps.
Learned / measured:
- Package build/step-M5/part3/fm1acc-0.5.3-m5p3.fwsc, FM-1_46000503, sha256 ee11165d...d4ce. Full suite on it:
  286 checks ALL PASS (build/step-M5/part3/emu/report.md).
- Budget: image 448,736 B; RAM .data+.bss 76,032 of 98,304; pool 289,312 of 344,064; SYNTH 8 voices (SYNC SCREAM,
  chorus + delay): longest render 24 % of a block (emulated).
- Choices: no reverb, no PHASE, no random/latch (trimmed); mode fixed until power-off; ARP toggles on release (so
  ARP held + SELECT sets the tempo); fixed velocity (the keys have none).
Hardware touched: none
Questions for the planning chat:
- Review docs/step-M5-early-install-2.md (it supersedes -1 unless that was run).
Next: STOP. Parts 4 (views) and 5 move to the next milestone, per HANDOFF.

2026-11-06 21:50 — Incident: M5 0.5.3-m5p3 in SAFE MODE after song sends (HANDOFF 21:50) — read-only diagnosis —
Status: partial (diagnosed read-only; M4 reinstall command given to the user; root cause for the next milestone)
Did (all read-only, Claude Code):
- lsusb (21:46:38): 1209:0001 present (our app's USB ID; safe mode keeps USB on).
- Kernel log, port 1-2, no -110 errors: 21:40:50 M4 app; 21:42:04 update loader 1209:0002 (the M5 install);
  21:42:58 M5 app; 21:43:31 disconnect (sending); 21:43:32 app; 21:43:41 disconnect; 21:43:42 app (= safe mode).
- fm1_install.py --info: `FM-1_46000503  [running]  port: FM-1 Accompaniment:FM-1 Accompaniment MIDI 1 24:0`.
- fm1_remote.py log (one read-only question, F0 7D 4C 47 F7; build/step-M5/part3/crash-log.txt):
  `no crash recorded`; `last watchdog reset in USB`; rails boot 0B 1B now 0F 1F; clock/pll as before.
Learned / measured:
- Not a fault: a watchdog reset (armed 0x0D, ~8 s) while the main loop was in its USB step, i.e. inside our song
  SEND handler (library.c sc_send). Two such resets soon after start-up count as failed boots -> SAFE MODE; the third
  send got no answer ("stopped answering"). Start-up itself is probably not the problem (the store is scanned only
  when LEARN shows the list), but that is not proven.
- Why the emulator missed it: fm1-emu models the watchdog, but flash erase / program are instantaneous there, and its
  XIP reads cost nothing like the real chip's. fm1-base's ota_read feeds the watchdog while waiting, so the transfer
  is not it; the long stretches without a feed are ours: store_begin (scan, tidy, the compaction dry run of up to
  1173 planning steps, moves = page programs that do not feed, a full rescan after every step), then the in-place
  check (CRC, song_open with the 2.0 counting) and store_commit (two rescans, deletes). Each rescan reads 552 blocks
  through XIP. Unverified which one passed 8 s.
- The song store may now hold a partly written M5 record; M4 reads only whole-sector FM1R heads and erases before it
  writes, so it is expected to cope; M4 sees M5's songs as absent.
- Fallback package build/step-M4/final/fm1acc-0.5.0-m4.fwsc sha256 c811e0f7...195b (checked); fm1-base unchanged
  since 98fc08c. After the install the boot guard may show SAFE MODE once more (failed-boot count in RAM that a
  reset keeps): PLAY ("try again") or power off/on clears it.
Hardware touched: read-only (--info, the log question, lsusb, kernel log). No install, send or delete.
Questions for the planning chat:
- For the fix (next milestone): feed the watchdog in the store's long loops and between flash operations (or move
  compaction out of the SEND path, e.g. a "make room" step with its own progress), measure each step on hardware
  timing (add erase/program delays and XIP read cost to the tests), make start-up independent of the store, add a
  "wipe the song store" recovery action. Don't reinstall M5 until then.
Next: the user reinstalls M4 (command given in chat), Claude Code checks with --info and records the result.

2026-11-06 22:10 — Incident follow-up —
Status: done
Did: the user reinstalled M4 from safe mode; --info (Claude Code, read-only): `FM-1_46000500  [running]`.
The user asked to try M5 again until Monday (accepting a fallback to M4): advised 0.5.3-m5p3 with NO song sends or
deletes from M5 (the hang was in the SEND handler; M5 reads M4's stored songs and SYNTH needs no store), knowingly
against HANDOFF 21:50 "don't reinstall M5" at the user's explicit request.
Hardware touched: read-only (--info); the reinstall was the user's.
Questions for the planning chat: none (the fix stays for the next milestone).
Next: the user's trial; fix the watchdog stretches next milestone.

2026-11-09 — Step M5.1.1 (honest emulator; the crash reproduced) —
Status: done
Did:
- tools/patches/fm1-emu-flash-timing.patch (applied by tools/apply_patches.sh): FM1_FLASH_TIMED=1 (or "E,P" us):
  status WIP set 8000 us after a 4 KiB erase, 2000 us after a page program (Puya P25Q-H series typical tSE / tPP:
  the P25Q40H datasheet and the P25Q80H distributor listing; no P25Q80H datasheet table found), a busy end is an
  event (no loop skip past it); data-area XIP reads cost ~300 cycles a 64-byte line miss (the cache harbor measured
  on an FM-1; FM1_STRICT's own cache otherwise); every run prints the watchdog's longest unfed stretch. New, and the
  key: a read of the XIP window while a flash command has it off (SFC_CON 0 + pins to SPI0) stalls the core until
  the watchdog resets it (FM1_XIP_OFF=warn: only counted).
- Reproduced on 0.5.3-m5p3 with the unit's likely store (M4's 9 songs + 2 private, 68 of 69 sectors), sending ours:
  `xip off: a read of 0x02033cb8 at 1832 ms ... the core stalls`, `chip reset at 9826 ms (watchdog)`, fm1song
  `the FM-1 was disconnected` (the user's message). Timing alone (default and FM1_STRICT, the M4 store, all 14 in
  one command) did NOT reproduce it: longest gap 590 ms (boot) / 765 ms (strict), 699 flash ops, busy 1452 ms.
Learned / measured:
- ROOT CAUSE: store.c kill() wrote its zeros from `static const uint8_t zero[4]` = .rodata in the XIP flash
  (nm: kill.zero 0x02033cb8). felucca-bsp's fl_prog_ram runs from RAM with XIP off and reads src while sending
  the page: on the chip that read cannot complete -> core stalled, IRQs off -> watchdog (~8 s, "last watchdog reset
  in USB", no crash record). First hit: the first resend's delete of the song's M4 copy (store_commit kill_slug).
  M2-M4 never wrote from .rodata (deletes erased); the emulator read XIP freely while it was "off".
Hardware touched: none
Questions for the planning chat: none
Next: M5.1.2 fixes (RAM sources, compaction out of SEND, incremental table, yields, wipe).

2026-11-09 — Step M5.1.2–4 (fixes, tests, release 0.5.4-m5p4, install checklist) —
Status: done; STOPPED for review (nothing installed, nothing sent; the FM-1 was not touched)
Did:
- store.c / library.c: every flash write's source copied to RAM (store_prog; kill's zeros on the stack); compaction out
  of SEND (store_begin -> STORE_BUSY, SEND answers result 10, lib_poll does store_step ~40 ms a main-loop round with
  "MAKING ROOM step n of about m"; fm1song resends each 1 s, up to 10 min); the store's table kept up to date (no
  552-block rescans); store_yield (watchdog feed) in scan / planning / receive loops; WIPE SONG STORE: Settings last
  row, GLO+HOME at power-on (a fresh PLAY press held 2 s; held keys never count), USB 0x75 + `fm1song wipe --yes`.
- tools/m51_test.py (`make m51-test`), store_test.c (BUSY/steps, wipe, table == rescan after 254 ops).
- Archived HANDOFF notes and LOG entries before M5 to docs/archive/ (verbatim), as the 2026-11-09 note asked;
  committed .claude/agents/test-runner.md.
- Release build/step-M5.1/fm1acc-0.5.4-m5p4.fwsc, FM-1_46000504, sha256 197b84a5...0a187d, from 902eaa7.
- docs/step-M5.1-install.md: over 0.5.3-m5p3 or M4; ONE song first, then ours, then the private ones; fallback M4.
Learned / measured (release package):
- m5_test 286 PASS ALL PASS; m51_test (timed) 17 PASS ALL PASS over 116 runs: longest watchdog gap after boot 71 ms
  (limit 8000), 0 resets, 0 XIP-off reads; store_test 35 ALL PASS; pytest 93; vsynth ALL PASS; fuzz 10 min 1,118,000
  files clean. Image 451,744 B, .data+.bss 76,344, pool 289,864.
- Decisions taken while the user was away: wipe combo GLO+HOME (REC, OCT-+OCT+ are fm1-base's); wipe as the last
  settings row (m5_test's hint-off row moved to e0:9); BUSY + resend chosen over keep-alives. At the user's request
  the extra timed re-run of the M5 suite was dropped. A first m51 run on the release aborted on a test-fixture race
  (two parts writing frag.bin at once); fixed, rerun clean.
Hardware touched: none
Questions for the planning chat:
- Review docs/step-M5.1-install.md.
- Erase/program timings are Puya P25Q-H typical (P25Q40H datasheet, P25Q80H distributor listing); a hardware
  measurement (fl_erase4k's took_us) would confirm them.
Next: STOP for review; then the user runs the checklist.

2026-11-09 23:35 — Step M5.1 install (the user's report) —
Status: done
Did: the user installed 0.5.4-m5p4 (FM-1_46000504) and ran docs/step-M5.1-install.md steps 1-5: all 14 songs
sent and working. device.md "Currently installed" updated (it still said M1).
Learned / measured: the user's report only; Claude Code ran no device command this session.
Hardware touched: WRITE by the user (install, song sends), per the checklist.
Questions for the planning chat: none
Next: M6 Parts 1-4 (docs/plan-M6.md), the early install point after Part 2 skipped at the user's request.

2026-11-10 — Step M6 Parts 1-2 (learning-mode fixes, views) —
Status: done (emulator); committed 71e608a (one commit: the two parts' ui.c changes interleave); no install point
(skipped at the user's request)
Did:
- HOME held 2 s from any screen (not the WIPE question; a HOME held since power-on never counts) and Settings > Switch
  mode: the mode screen; leaving SYNTH stops the synth and gives the song buffer back; leaving LEARN stops the song.
- QUIET box: dark amber box, light amber text (was grey on brown, 1.5:1); every layer-box text >= 4.5:1 (checked).
- Melody roll: a vertical piano keyboard on the left, a key per pitch row, sounding keys lit, each C named.
- Harmony L3 loudness: imported parts were NOT skipping M5's normalisation (x0.45 Let It Be, x0.47 True Colors), but it
  was one factor for the whole song. The importer now matches every 4 bars (tools/fm1song/importer.py; private songs
  re-imported, the report gives each part's 4-bar spread before/after).
- Ukulele: setting "Chord boxes, tab" GUITAR / UKULELE (default GUITAR); firmware/app/ukulele.h (own table, 43 open +
  19 movable shapes); tools/guitar_check.py --uke. Melody tab view (guitar or ukulele, by the setting); harmony BAR
  VIEW (the roll); SELECT zooms the scrolling and staff views (0.8..6 bars; notation up to 2x); the chord boxes'
  rhythm icon under the x/o lines.
Learned / measured:
- Loudness, emulator, 25 s from bar 1, harmony alone L1..L5: Let It Be 737 735 710 725 714 (A-weighted 558 558 569 557
  550): equal. True Colors 628 688 358 630 624: its L3 is quieter in the intro. Model per 4 bars, M5 -> now: True
  Colors 0.37..1.43x -> 0.98..1.02x, Creep 0.68..1.42 -> 0.99..1.01, Zombie 0.36..1.51 -> 0.99..1.01, Rockin
  0.45..1.26 -> 0.98..1.02, Let It Be 0.96..1.04 -> 0.99..1.01.
- Most likely cause of the user's note: it came from the 0.5.3 trial, when the unit still held M4's imports (before
  M5's normalisation, up to 5x louder). Since M5.1 the songs on the unit are the normalised ones.
Decisions (the user away):
- SELECT is the tempo in the views that do not zoom; in the scrolling and staff views it zooms, and REC turns on a
  TEMPO mode (4 s, like SAVE's KEY mode). REC is free at run time (fm1-base uses it only at power-on).
- One melody tab view whose instrument follows the ukulele setting (not two views). "Zoom at start" (was "Scrolling
  views show") keeps 1.5 / 3 bars as the starting zoom; zoom is fresh per song, not saved.
- Settings rows: Switch mode (10), Chord boxes, tab (11), Wipe song store last (12).
Hardware touched: none
Questions for the planning chat:
- Ask the user whether Harmony L3 is still louder with the songs sent at M5.1 (Let It Be measured equal); resending the
  5 private songs after M6 gives the 4-bar matching.
Next: Part 3 (synth round 2).

2026-11-10 — Step M6 Part 3 (SYNTH round 2) —
Status: done (emulator); committed 667c4f7
Did:
- Reverb (ours: 4 damped combs + 2x2 all-passes, ~1.5 s, lines after the delay's in the song buffer) and bit-crush
  (16..7 bits, 1..8 samples held); nothing from Felucca's GPL files, not EAS's reverb.
- Arp: rates 1/4 1/8 1/8T 1/16 (step timing in 1/256 control ticks: triplets keep time), RANDOM pattern.
- SHIFT = EDIT held: K1 reverb, K2 bit-crush, K3 arp rate (a step per 2 clicks), K4 detune; the screen shows that set.
- Drum jam: PLAY on/off, FX style (WALTZ BALLAD SHUFFLE MARCH POP TRAIN), SCL level 1-3, the tempo shared with the
  arp (ARP held + SELECT). tools/jam_songs.py compiles a tiny 2.0 song per style (364 B each, drums only, 8 bars +
  closing bar) into firmware/app/jam_songs.h; the song player loops bars 1-8; EAS renders under the synth only while
  it plays (synth_mix_eas).
Learned / measured:
- vsynth_test ALL PASS (21 presets; rates 8/16/24/32 steps in 4 s at 120 BPM; reverb tail silent after 8.5 s; crush).
- m6p3 12 PASS; m5p3 10 PASS on the same build. CPU: 8 voices SYNC SCREAM + chorus + delay + reverb 127 + jam L3:
  synth render + EAS render 34 % of a block (emulated). Image 460,480 B.
- First reverb version had a rounding limit cycle (>> on negatives: the tail never reached silence); now / (toward 0).
Decisions: SHIFT on EDIT; jam on PLAY / FX / SCL; reverb and crush defaults per preset (PRESET_REV, PRESET_CRUSH).
Hardware touched: none
Questions for the planning chat: none
Next: Part 4 (tests, budget, install checklist), then STOP.

2026-11-10 — Step M6 Part 4 (final package, full suite, install checklist) —
Status: done (prepared; not installed)
Did:
- The full suite (test-runner subagent) on 0.6.0-m6 from 6f8ffe0 (sha256 6451c638…): store, pytest (93), vsynth, guitar/ukulele, fuzz (210,000 files), m51 all PASS; m5 FAIL (part3 "HOME while setting", m5p1 hint 11 openings), m6 FAIL (m6p1 loudness over all songs incl. private).
- The m5 failures were a real bug (mine, M6 part 1): the HOME hold's start `now | 1u` can be 1 ms ahead of now, and a second input() pass in that ms read now - t as ~4e9 ms, so a HOME tap opened the mode screen. Fixed with held_ms() (negative = 0); commit 920fa67. Added an m6p1 check (24 quick HOME/PLAY taps: never the mode screen).
- The same pattern was in M5.1's WIPE question (`wipe_t0 = now | 1u`): fixed in the same commit.
- Decided (user away): didn't re-run the whole 4 h suite for a two-line fix; re-ran the groups the fix touches on the final package: m5 part3,m5p1,boot; m6 --quick; m51 wipe: ALL PASS.
- docs/step-M6-install.md written (Known section, P4/P5, budget).
Learned / measured:
- Package build/step-M6/fm1acc-0.6.0-m6.fwsc, FM-1_46000600, sha256 8944fb02a725978306754601e053e7c1f8b96f0280e13deed23201335888abec, from 920fa67, reproducible (two builds).
- App 460,496 B; RAM .data+.bss 78,888; pool 289,864. SYNTH worst (8 voices SYNC SCREAM, chorus+delay+reverb 127, jam L3) 34 % of a block. Longest no-watchdog stretch while sending (timed emu) 67 ms.
- Open: the generated levels of private songs: rockin drums L1 2.15x quieter than L2/L3, harmony L1 (held block chords, distortion gtr) 2.06x louder than L3–L5; zombie drums 1.68x. Public songs, Let It Be and True Colors within 1.6x. M6 didn't change gen.c; M5 never measured private songs. The m6p1 check is left failing on purpose (not relaxed).
Hardware touched: none
Questions for the planning chat:
- M5.1 (on the unit now) has the WIPE-question timer bug: a PLAY tap there could wipe the song store without the 2 s hold. Until 0.6.0-m6 is installed the user shouldn't open Settings > Wipe song store or GLO+HOME at power-on. Please confirm the install soon.
- Loudness of generated L1 for sustaining/sparse cases (rockin harmony/drums): fix in gen.c's level matching (M7?), or accept?
- Please review docs/step-M6-install.md.
Next: the user runs docs/step-M6-install.md steps 1–6; Claude Code runs only --info / fm1song list and records.

2026-11-10 — Step M6 install (the user's report) —
Status: done
Did: the user installed 0.6.0-m6 (FM-1_46000600) and ran docs/step-M6-install.md steps 1-6, all fine, including the
optional step 5 (the 5 private songs resent with the 4-bar loudness matching). device.md "Currently installed" updated.
Learned / measured: the user's report only; Claude Code ran no device command this session.
Hardware touched: WRITE by the user (install, private song resends), per the checklist.
Questions for the planning chat: none
Next: M7 Parts 0-6 (docs/plan-M7.md).

2026-11-10 — Step M7 Part 0 (measure first; no behaviour change) —
Status: done
Did: built 0.6.0-m6 from HEAD (dev build) and measured; checked the flash area 0xDE000..0xDFFFF.
Learned / measured:
- App image 460,480 B; slot 0x4000..0x92FFF = 585,728 B -> 125,248 B free. RAM .data+.bss 78,888 of 98,304; pool 289,864.
- vsynth.o (engine host, effects, arp, 21 presets): 9,720 B code + 4,393 rodata + 48 data = 14,161 B in the image
  (+1,790 B bss). synth.c: 798 B code (3,127 bss). EAS host (eas/eas_host_fw.c): 1,006 B code (41,236 B bss).
  jam_songs.h: 6 x 364 B + a 72 B table = 2,256 B. synthui.c (unity build, inlined into input/app_frame): measured by
  building with synth_input / draw_synth / synth_hash stubbed: 460,480 - 454,016 = 6,464 B (incl. what only they reach).
  Part 2 is measured the same way.
- SYNTH CPU worst case (step-M6-install.md, m6p3-cpu on the 0.6.0-m6 package, the same code): 8 voices SYNC SCREAM,
  chorus + delay + reverb 127 + jam L3: synth + EAS render 34 % of a block (emulated).
- 0xDE000..0xDFFFF: unused. Code: the song store ends at STORE_HI 0xDC000 and refuses anything outside it; OBJ_PANEL
  (fm1-base, APP_STORE_MAP 0xDC000) takes the A/B pair 0xDC000 + 0xDD000; OBJ_SETTINGS 0xFC000/0xFD000; no
  APP_STORE_POOL; nothing in firmware/app or fm1-base device/ names 0xDE000 (only fm1-base's examples/template).
  PLAT_DATA_HI is 0xE0000, so it is inside the data area. Dumps: the unit's backup has 0xDC000..0xDFFFF all 0xFF;
  1,207 emulator flash images under build/emu (M2..M6 and M5.1's timed runs): none has a byte written there.
  Not used in M7.
Hardware touched: none
Questions for the planning chat: none
Next: Part 1 (learning mode).

2026-11-10 — Step M7 Part 1 (learning mode) —
Status: done (emulator); committed
Did:
- Rockin' removed: songs/private/ is git-ignored (never committed), so `git rm` had nothing to remove: deleted the local
  folder songs/private/rockin and its line in songs/private/import_all.sh; import/private/Rockin_in_the_Free_World.mid
  kept. The loudness checks glob songs/private/*: its rows are gone. The unit: `tools/fm1song.sh delete
  rockin-free-world` (the user, in the checklist).
- Format 2.1 (additive): song.yaml layers.<layer>.start_level (1..levels, style songs only); stored in LAYR's flags byte
  r[5] (2..levels, 0 = L1); header 2.1 only when a layer has one, else 2.0 byte for byte (golden tests unchanged).
  Parser (song.c), the song's open (library.c / ui.c open_song: each layer built and played at its start level),
  Python reader + writer, `compile --format 2.1/2.0`, song_fuzz.sh (a 2.1 seed), pytest (3 new tests, the 2.1 seeds in
  the C-vs-Python agreement test), docs/song-format.md 2.6. The song list's END message gets byte 12 = 1 ("reads
  2.1"); `fm1song send` sends 2.0 (no start level) to an FM-1 that does not say so (M5/M6), so no refusal.
- Zombie: bass start_level 2; melody volume 88 (was 100). import_all.sh re-applies both after a re-import.
- The NOT IMPLEMENTED pop-up (D044) in LEARN: list (free: FX SCL ENV LFO SAVE ARP SEQ REC; HOME on the folder list,
  on release), settings and views screens (the same 8), play screen (only the layer buttons of layers the song lacks),
  help (none: any button goes back). Never: splash, mode screen, hint, WIPE, a button held since power-on. Any button
  closes it (that press and its release do nothing else); it also closes itself after 2.5 s (decided: the screen under
  it is frozen while it is open); encoder turns are dropped while it is open; HOME held 2 s works; keys play.
Learned / measured:
- Zombie's melody plays only in bars 28-32, 92-96 and 168-200 (the lead): measured from bar 168 (PRESETS to Part 22),
  20 s, each alone, level 1. Melody / (harmony + bass) before: rms 1.05, A-weighted 2.80; the 9 public songs (first
  21 s): rms 0.56..2.52 (median 1.23), A-weighted 1.12..4.16 (median 2.90). So by the numbers it already sat at the
  public median. Decided (the user hears it too loud; an overdrive lead is louder than its rms): volume 88 -> after
  (with bass L2): rms 0.90, A-weighted 2.40, the public songs' lower quartile.
- pytest 96 passed; fuzz 20 s 62,000 files clean (the full run: Part 6); m7p1 11 PASS. Image 461,216 B.
Hardware touched: none
Questions for the planning chat:
- Zombie's lead measured at the public median before any change; I lowered it to the lower quartile (volume 88) on
  the user's ear. Please ask the user after the install whether it is right now.
Next: Part 2 (the SYNTH UI on the parameter table).

2026-11-10 — Step M7 Part 2 (the SYNTH UI on the parameter table) —
Status: done (emulator); committed
Did:
- vsynth.h/.c: one parameter table (VS_PARAMS: name, page, range, display) for 36 settings on 9 pages + ARP on; the
  preset record (u8 version, u8 engine, name[12], 37 values, padded to 64 B; vsynth_record reads one back, an older
  version's new values from the defaults, out-of-range values to the default); stock presets are const records, the
  sound plays from a RAM copy (vsynth_load / vsynth_set). M6's 21 presets converted value for value (chorus depth 64,
  delay 1/8D feedback 64, reverb size / damping 64 = M6's fixed values). Arp: OCTAVES 1-3 and GATE (new).
- synthui.c rewritten, table-driven: main screen (preset big, tempo, drum pattern, instruction row; the quick knob's
  value in the bottom row 1.2 s), 9 edit pages (2 x 2 cells: name, value, bar), drum pattern menu, SYNTH help, SYNTH
  settings (drum volume 0..10, drum kit; in OBJ_SETTINGS: the record grows 36 -> 40 B, an M5/M6 record reads the
  defaults). The control map as approved; the SHIFT layer gone.
- M6's drum jam removed already here (library.c lib_jam*, jam_songs.h, tools/jam_songs.py): the new UI drives synth.c's
  drum API (stubs in this commit; the sequencer is Part 4). docs/drum-patterns.txt + tools/jam_patterns.py ->
  jam_patterns.h (25 patterns) added now (the menu lists them).
Decisions (the user away):
- ANALOG's own CUT and RES are the FILTER page's; its SOUND B shows our LFO's rate and PWM depth in their place (the
  same knob in two places would confuse). PHASE (Part 5) gets all eight of its own.
- K1..K4 cells as 2 x 2 (K1 K2 / K3 K4). Values 0..127 move 2 a click; short lists (<= 16 values) one per 2 clicks.
- HOME (a tap) on the main screen is its job (stay on it), so no pop-up there. The pattern menu: PLAY chooses and
  starts the drums, SEQ only chooses. SELECT is the tempo on the pages too; PRESET changes the preset everywhere.
- Renamed to fit 12 characters: MIDNIGHT STRINGS -> DUSK STRINGS, OCTAVE BOUNCE -> OCT BOUNCE, SOFT SAW STRINGS ->
  SAW STRINGS, NIGHT DRIVE SUB -> NIGHT DRIVE.
Learned / measured:
- The synth UI measured as in Part 0 (synth_input, draw_synth, synth_hash stubbed): 8,320 B (M6: 6,464 B). The aim
  "not bigger" is missed by 1,856 B: it now has five screens (main, pages, pattern menu, help, settings) instead of one.
- Image 465,952 B. m7p2 19 PASS (main, preset, tempo, quick knob, EDIT through the 9 pages, ALGO, ENV, FX, HOME, menu,
  PLAY, help, settings saved over a power-off, ARP, the 4 pop-up buttons, keys).
Hardware touched: none
Questions for the planning chat: none
Next: Part 3 (effects).

2026-11-10 — Step M7 Part 3 (effects) —
Status: done (emulator); committed
Did:
- New, ours: fuzz (2x..64x into dsp.c's tanh curve, a one-pole tone filter, its level following the dry sound's
  envelope x 1.2 so FUZZ changes the colour, not the loudness), tremolo (sine 0.1..12 Hz, ramped per control block),
  phaser (6 first-order all-passes, no buffer, swept 300 Hz .. +2.5 kHz by a 0.05..5 Hz triangle). Kept: chorus (now
  DEPTH and MIX), delay (TIME as note values 1/16..1/2 at the tempo, halved until it fits; FEEDBACK), reverb (SIZE,
  DAMPING, MIX), bit-crush. Chain: voices -> fuzz -> crush -> tremolo -> phaser -> chorus -> delay -> reverb -> LEVEL.
  Nothing from Felucca's fx.c or EAS's reverb.
- Each effect at 0 is skipped; the delay and reverb only once their lines have gone silent (else a later mix would
  play stale sound). The delay's feedback rounding changed to toward-zero: M6's arithmetic shifts left a +-2 limit
  cycle in the lines, so they never went silent.
- tools/vsynth_test.c on the new API: every preset (held, released, its arpeggio), arp rates / RANDOM / OCTAVES, each
  effect alone and all together (differs from the dry waveform by >= 0.2 of it, ran, no clipping, silent after the
  release), nothing running with every mix at 0.
Learned / measured:
- vsynth_test ALL PASS (difference from dry: fuzz 127 0.55, crush 0.32, tremolo 0.62, phaser 0.78, chorus 1.03, delay
  0.76, reverb 2.52, all 1.24; every tail ends at peak <= 1,024 of 8,388,607).
- Emulator: every effect at its top + 8 voices of SYNC SCREAM: synth render 32 % of a block. m7p3 3 PASS; m7p2 rerun
  ALL PASS. Image 466,992 B.
- The build's ROM-address check refused one build (a clamp after / 128 compiled to the constant 0xFFC00001); the line
  needs no clamp (bounded). That failed build left the previous package in place and one test run used it: from now
  on I check the "package" line, not only "image".
Hardware touched: none
Questions for the planning chat: none
Next: Part 4 (drums).

2026-11-11 — Step M7 Part 4 (drums) —
Status: done (emulator); committed
Did:
- docs/drum-patterns.txt (25 patterns, ours, from genre conventions; x accent, o normal, g ghost, . rest; 8 instruments)
  -> tools/jam_patterns.py -> firmware/app/jam_patterns.h (4 + 12 + up to 64 B a pattern; 1 or 2 bars; 12 or 16 steps).
  ROCK1 first and default at every SYNTH start.
- synth.c: the step sequencer in the audio interrupt, before anything renders: steps counted in 1/256 control ticks at
  the shared tempo; ACOUSTIC sends GM notes on channel 10 to EAS (CC7 = drum volume; note-offs at the next step) and
  EAS is mixed under the synth only then (and 2 s after, for the tails); 808 / CHIP hits go to vsynth's own drum voices
  at their control tick. A pattern chosen while playing starts at the next bar.
- vsynth.c: 6 drum voices of their own. 808: our sine-sweep kick and toms (150->48 Hz, 140->95, 220->150), NOISE for
  snare (+ a 200 Hz body), hats (band-pass high; closed chokes open), clap (3 bursts 12 ms apart), rim (sine click +
  noise). CHIP: LOFI (triangle with its pitch sweep for kick and toms, its noise wave, a pulse rim). After the
  preset's LEVEL, not through the synth's effects.
- Vendored eng_noise.c and eng_lofi.c (MIT, unchanged, the same commit d026007); VENDORED.md updated (eng_phase.c is
  listed already: Part 5).
Learned / measured:
- m7p4 8 PASS: each kit 26 hits in 4 s of ROCK1 at 120 BPM (13 a bar); at 200 BPM 44 (43 wanted); a mid-bar change
  plays to the bar's end; PLAY off silent; volume 0 silent, 10 louder than 7; 8 synth voices + 4 drum voices.
  Loudness (ROCK1, volume 7, rms): ACOUSTIC 1,238, 808 1,538, CHIP 1,277 (CHIP got x3.5, NOISE x2: they sat
  4x / 15 dB low). vsynth_test: every 808 and CHIP sound alone and all eight together sound and end (ALL PASS).
- Image 474,800 B (+7.8 KB: NOISE, LOFI, the kits, the sequencer).
Hardware touched: none
Questions for the planning chat: none
Next: Part 5 (PHASE, the 30 presets).

2026-11-11 — Step M7 Part 5 (engines, the 30 presets) —
Status: done (emulator); committed
Did:
- Vendored eng_phase.c (MIT, unchanged, the same commit). A preset chooses ANALOG or PHASE; SOUND A / B show the
  engine's own parameters from its descriptors (PHASE: WAVE WAVE2 DCW ENV | DTN LINE SUB FOLD). PHASE has no filter:
  the FILTER page drives our SVF after it (ANALOG's LP/BP/HP taps, per voice; skipped when wide open).
- 30 stock presets: M6's 21 minus DEEP SUB and ANALOG BELL, plus E-PIANO (PHASE double-sine, DCW from the envelope,
  tremolo, chorus), E-GUITAR (ANALOG saw pluck into the fuzz), E-SITAR (PHASE resonant saw, bright, short, a little
  chorus), POTATO (ANALOG sub-osc, low cutoff, driven, a slow tremolo and phaser: warm and lumpy), PARKER (ANALOG PWM
  with LFO, a little noise, filter envelope: breathy), EDS (square, bit-crushed 60, its own up-down 1/16 arp over 2
  octaves), and mine: OUTRUN BASS (ANALOG saw bass, resonant envelope), MIAMI PAD (PHASE saw + saw-pulse, slow,
  chorus, phaser, reverb), CHROME ARP (PHASE pulse arp 1/16 over 2 octaves, delay), NEON BELLS (PHASE resonant
  triangle, decaying, reverb; takes ANALOG BELL's place), VHS STRINGS (ANALOG detuned saws, deep chorus, a little
  tremolo and crush). The user may rename or re-voice POTATO / PARKER / EDS.
- LEVEL made logarithmic (100 = as made, half a dB a step: 127 = x4.76, 0 = -50 dB): the linear 0..1.27 could not lift
  the arpeggio presets (one note at a time) to the chords'. Each preset's LEVEL set from its measured loudness
  (tools/vsynth_test.c LEVELS=1: a C E G B chord, or its arpeggio, the loudest 100 ms; the median as the target).
- m5p3 (M5's SYNTH checks) ported to M7's controls: presets by PRESET, 30 presets, arp pattern/rate on the ARP page.
  m6p3 RETIRED (not run; header note): it tested the SHIFT layer and the jam, both replaced by D039 / D041; its checks
  live on in m7p2-m7p4, m7p6 and vsynth_test.
Learned / measured:
- Laptop: the 30 presets' loudest 100 ms 928k..987k (+-0.3 dB of the median) after matching (before: 0.20x..6.4x;
  MIAMI PAD had a deep reverb: its size 80 -> 64, mix 70 -> 55). vsynth_test ALL PASS (30 presets, effects, drums).
- Emulator: m7p5 6 PASS (every 3rd preset sounds, the loudest 100 ms within 1.42x; 30 presets; E-PIANO is PHASE and
  its SOUND A page differs; a PHASE chord); m5p3 10 PASS on this build. 8 voices SYNC SCREAM + chorus + delay: 30 %.
- Image 479,920 B: 105,808 B free in the slot (the M7.1 reserve of 32 KB is there).
Hardware touched: none
Questions for the planning chat: none
Next: Part 6 (census, budget, the full suite once, the install checklist).

2026-11-11 — Step M7 Part 6 (tests, budget, the full suite once, install checklist) —
Status: done (prepared; not installed). STOPPED for review.
Did:
- m7p6: the button census (13 screens x 14 buttons, both modes: each its job or the pop-up; only the mode screen's
  others do nothing, D044), the power-on rescues with M7 (OCT-+OCT+, REC: fm1-base's; GLO+HOME: WIPE, no pop-up),
  24 quick HOME/PLAY taps in SYNTH never the mode screen, leaving SYNTH with the drums on. The census found two gaps,
  fixed: ENV pressed on the ENVELOPE page did nothing (now: the main screen; FX on an FX page: the next one) and the
  HOME press that opens the folder list opened the pop-up on its release (now only a press begun on that screen).
  HOME tapped on the SYNTH main screen shows a hint. m7cpu: the budget.
- Version 0.7.0-m7; docs/controls.md "M7" (control map, census table, the 25 pattern grids, presets, 19 screenshots
  from the release package in docs/step-M7/); docs/step-M7-install.md.
- The full suite once on the release package (test-runner subagent), then 3 stale expectations fixed and only their
  groups re-run on the same package (see below).
Learned / measured:
- Package build/step-M7/fm1acc-0.7.0-m7.fwsc, FM-1_46000700, sha256 8478a955eb29c1de7474274a94ff6d96e4f7e2b0bfb8d98580012764bbfdb512,
  from d1140ba, reproducible (two builds). App 479,968 B (105,760 B free in the slot); RAM .data+.bss 81,128; pool
  289,864. fm1-base unchanged since 98fc08c.
- CPU worst (8 voices of the heaviest preset, MIAMI PAD, every effect at its top, SYNTHWAVE2): ACOUSTIC 35 %, 808 44 %,
  CHIP 42 % of a block (limit 60 %): nothing dropped. 8 voices as made: 9..34 %.
- Suite: store ALL PASS; pytest 94/1; vsynth ALL PASS; guitar+uke ok; fuzz 600 s 2,452,000 files clean; m7 52/1;
  m6 21/1; m51 16/1; m5 283/1. Longest stretch without a watchdog feed 92 ms, 0 resets, 0 XIP-off reads.
- Failures: (1) pytest golden test and (2) m5 m4p5 asserted every private song is 2.0 (Zombie is 2.1 by design):
  fixed to the exact expectation (Zombie 2.1, its generated levels still compared), re-run: pytest 95 passed, m4p5 9
  PASS. (3) m51 sends: the M4 incident store keeps Rockin' (never deleted in that scenario): 14 songs all ok vs 13
  expected; the check now expects the repo's songs plus the fixture's own; re-run: sends ALL PASS. (4) m6p1 Zombie
  drums L1 1.68x: known, the plan accepts it (backlog); left failing. (5) m7p5 preset loudness in the emulator 1.88x
  (my fast checks had sampled every 3rd preset); holding the chord 2.1 s as the laptop matching does: 1.78x, DUSK
  STRINGS +2.3 dB, GLASS PLUCK -2.7 dB (the laptop: all within 0.3 dB). Left failing, not relaxed, not re-levelled
  (it would change the package after its one full run). In the checklist's Known.
- Laptop tools: `fm1song list` now says "2.0..2.1" for an M7 FM-1.
Hardware touched: none
Questions for the planning chat:
- Review docs/step-M7-install.md (install over M6; then the user deletes Rockin' and resends Zombie 2.1).
- Preset levels: re-level DUSK STRINGS / GLASS PLUCK by the emulator's measure in M7.1, or by the user's ear?
- The synth UI is 1,856 B bigger than M6's (5 screens instead of 1): acceptable?
Next: STOP. The user runs docs/step-M7-install.md; Claude Code runs only --info / fm1song list and records.

2026-11-12 — Step M7 install (reported by the user) —
Status: done
Did:
- The user installed 0.7.0-m7 (FM-1_46000700, package sha256 8478a955…bfdb512) and ran docs/step-M7-install.md:
  all fine. Rockin' deleted on the unit, Zombie resent (2.1); Zombie's quieter lead sounds right.
- docs/device.md "Currently installed" updated (M7; fallback M6, then M5.1).
Learned / measured:
- The user's report only; Claude Code recorded no device outputs.
Hardware touched: WRITE (install, delete, send; by the user)
Questions for the planning chat: none
Next: Milestone M8 (docs/plan-M8.md), Part 0.

2026-11-12 — Step M8 Part 0 (measure first) —
Status: done
Did:
- tools/m8_test.py m8p0 (on the M7 sources, package 00d850e3…, no behaviour change): the song buffer per song, LEARN
  with every layer at its top level for 30 s (13 songs, the private ones too), SYNTH's MIAMI PAD x 4 voices.
Learned / measured:
- App 479,952 B: 105,776 B free in the slot (585,728). RAM .data+.bss 81,128 of 98,304; pool 289,864 of 344,064.
- Song buffer (196,608 B) in LEARN: largest Zombie 141,616 B; then Creep 64,752; ours at most 28,128 (Oh! Susanna).
- LEARN, EAS alone, every layer at its top: busiest Zombie / Creep 18 % of a block (17 / 13 voices); ours 12-15 %.
- SYNTH, MIAMI PAD x 4 voices: as made 22 %, without delay/reverb 17 %, delay + reverb at their top 22 %, every effect
  at its top 23 %. Sum with the busiest song: 42 % (limit 60 %).
- Decision (D049): BACKTRACK's melody sound = the 30 SYNTH presets, 4 voices, mixed over EAS. The song buffer is split:
  the backtrack's levels first (up to 112,896 B), the synth's effect lines after them with the delay's maximum halved
  in BACKTRACK (16,384 frames = 0.37 s; 149,248 -> 83,712 B; a longer delay time is halved until it fits, as in M7).
  tools/backtracks.py checks every backtrack in every style fits that room. GM fallback not needed.
Hardware touched: none
Questions for the planning chat: none
Next: Part 1 (renames).

2026-11-12 — Step M8 Part 1 (renames, D050) —
Status: done (emulator); committed
Did:
- Mode screen: SONG LEARN, BACKTRACK, SYNTH (a row each under the mascot); the cursor on SONG LEARN at power-on and
  whenever the screen opens (HOME held 2 s, Switch mode); SELECT steps and stops at the ends. (BACKTRACK: Part 4.)
- APP_NAME "Notami - SongSidekick" (splash in FONT_B: it fits; the help line; words.tsv), the splash's second line
  "m8"; FW_VERSION 0.8.0-m8. USB / MIDI names, identity, package name unchanged.
- Presets: E-PIANO, E-GUITAR, E-SITAR are 1-3 (SYNTH starts on E-PIANO). Tests now name presets by name
  (m7_test PI / OLD keeps M7's samples); m5p3 / vsynth_test indices moved; SYNTH = e0:2 on the mode screen.
- Titles: "12-Bar Blues", "Four Chord Tune" (make_songs.py; slugs unchanged).
Learned / measured:
- Fast checks on that build: m5p3 ALL PASS; m6p1 only the known Zombie drums 1.68x; m7p2, m7p5, m7p6 ALL PASS;
  vsynth_test ALL PASS; pytest 95.
- (Decided: leaving a mode puts the cursor on SONG LEARN, not on "the other one" as M7 did with two choices.)
Hardware touched: none
Questions for the planning chat: none
Next: Part 2.

2026-11-12 — Step M8 Part 2 (format 2.2, energy, five styles; D047, D048) —
Status: done (laptop: C = Python); committed
Did:
- Format 2.2 (docs/song-format.md 2.7), additive: header 2.2; STYL 6..10 = rock, indie, bossa, funk, reggae; FORM
  (required in 2.2): kind (song / backtrack), a backtrack's number, scale (major / minor / blues) and numerals, per
  section role (intro verse chorus bridge ending other) and energy 0..2. 2.2 is written only for a backtrack, a role /
  energy, or a new style: every existing song stays 2.0 / 2.1 byte for byte. Compiler, reader, C parser, fuzzer.
- Energy, the clean way (no fallback needed): gen.c's note filter keeps, per bar, the level L + the bar's section
  energy (capped at the top level); a note belongs to the bar it starts in. So the higher bars are generated when the
  level is built (no rebuild, no gap); the buffer need counts them. Only for layers with no stored level (D: an NT
  level is a bar pattern of its own level; documented).
- Five styles, table-driven in gen.c and arrange.py (16th grid, repeated / cut for other metres, 2-bar tables by bar
  parity): harmony L2/L3 rhythm (+ "upper" voicing for funk / reggae), bass L4 line, drums L2 groove from ROCK1, POP3,
  BOSSA, FUNK1, REGGAE (x 92, o 70, g 34); L1 the pulse, L3 + crashes / fills as every style.
- song_restyle (for BACKTRACK, Part 4): any of the 11 styles and a metre (WALTZ 3/4), chord ticks scaled bar for bar.
- fm1song send refuses 2.2 to an FM-1 before M8 ("install M8 first"; there is no older form); LIST END byte 12 = 2.
Learned / measured:
- pytest 123 passed: the 13 songs' golden events unchanged; each new style (4/4, 3/4, 5/4, 7/4, swing, two chords a
  bar, energy 1 and 2) C = Python at every level; energy changes the chorus/bridge bars to the next level(s) and no
  other bar; the FM-1's restyle of a POP backtrack = the chart compiled in each of the 11 styles (WALTZ in 3/4).
- song_fuzz 60 s clean (with 2.2 seeds and a random restyle of every accepted file).
Hardware touched: none
Questions for the planning chat:
- Energy applies only to layers with no stored level (a hand-made / imported level is a different part): OK?
Next: Part 3.

2026-11-12 — Step M8 Part 3 (the 30 backtracks; D046, D047) —
Status: done; committed
Did:
- tools/backtracks.tsv (the user's 30, one table) -> tools/backtracks.py -> songs/backtracks/btNN-<name>/song.yaml +
  song.mid (a conductor track only). C major / A minor, kind backtrack, POP, category Backtracks; the full form with
  repeats stored once (a chart part per progression): INTRO (verse's last 4), VERSE 1 (x2), CHORUS 1 (x2, +1),
  VERSE 2, CHORUS 2 (+1), BRIDGE (the rule; last bar V), CHORUS 3 (+1), ENDING (I / i). Blues: INTRO, 3 rounds
  (0, +1, +1; roles verse, chorus, chorus), ENDING. A progression under 4 bars is doubled first (DORIAN, TWO CHORD).
- Names for the unnamed: 10 FOLK ROCK, 12 CLASSIC ROCK, 16 MINOR ROCK, 18 MINOR SOUL (drafts, <= 15 chars).
Learned / measured:
- 30 backtracks: 39,036 B, 92 blocks; 37 bars (4-bar progressions), 65 (8-bar), 41 (blues); 1,084..1,904 B each.
- The song store: the user's 13 songs 172 blocks + 92 = 264 of 552 (288 free).
- Every backtrack in every style (WALTZ in 3/4) needs at most 54,032 B (bt28 COUNTRY 8 in FUNK) of BACKTRACK's 112,896.
- Golden test: all 30 C = Python.
Hardware touched: none
Questions for the planning chat: none
Next: Parts 4-6 (BACKTRACK mode).

2026-11-13 — Step M8 Parts 4-6 (BACKTRACK: setup and play, the scale views, the melody sound; D046, D048, D049) —
Status: done (emulator); committed together (one module, bt.c / btview.c, and the same ui.c hooks; tested part by part)
Did:
- Part 4: bt.c. SETUP (K1 progression + numerals, K2 style (11), K3 structure, K4 key (+ the verse's chords in it),
  SELECT tempo (the style's own until turned), PLAY starts, GLO help, HOME held: modes); defaults 1 POP 1 / POP /
  LOOP / C / 100; kept until power-off. PLAY: lib_open + lib_restyle (WALTZ 3/4) + SONG LEARN's play screen
  (open_song split into open_play), the key by player_transpose, LOOP = verse 1, VERSE/CHORUS = verse 1 + chorus 1 (as
  an A-B loop: SEQ works as in SONG LEARN), FULL = no loop. HOME stopped -> SETUP. SONG LEARN's list skips
  backtracks; sends refused in BACKTRACK (the synth holds part of the buffer). Help screens for SETUP and its play.
- Part 6 (Part 0's choice): the song buffer split (lib_room 112,896 B; vsynth_start on the rest, VS_MEM_BT: the
  delay's maximum halved), vsynth_voices(4), synth_band(1): EAS + the player under the synth every block. K4 on the
  play screen: the melody sound (30 presets, arp off), its name shown; the keys play it.
- Part 5: btview.c. Melody (nothing else your part; LFO held brings it back): SCALE KEYBOARD (27 keys) and SCALE
  FRETBOARD (guitar / ukulele, frets 0-12), EDIT between them; scale notes dark amber, chord tones bright, the next
  chord's a ring in its last beat; key lights the same (bright / mid / dim). Settings > Scale guide (row 13; Wipe
  stays last): PENTATONIC / FULL SCALE / CHORD TONES.
- player_stats: 18 M8 words (tools/m8_test.py); tools/m8_test.py m8p1, m8p4, m8p5, m8p6, m8census, m8cpu, m8sweep.
Learned / measured:
- A first build crashed on SETUP (names() read ui.s before any song was open): names_of(); found in the emulator.
- (The emulator boots the app already in the flash image: a test flash must be made with the build under test.)
- On the dev build: m8p1, m8p4, m8p5, m8p6, m8census ALL PASS; m8cpu: worst 37 % of a block (INDIE POP, FULL, every
  layer at its top, MIAMI PAD x 4; EAS 15 %).
- Image 493,152 B (+13 KB); RAM .data+.bss 81,416; pool 291,464 (+1,600: the list's backtrack fields).
Hardware touched: none
Questions for the planning chat:
- Mode screen cursor after leaving a mode: always SONG LEARN (decided). The melody sound's arp is switched off
  (EDS, OCT BOUNCE... play notes, not arpeggios): OK?
Next: Part 7 (release build, the full suite once, step-M8-install.md).

2026-11-13 — Step M8 Part 7 (tests, budget, the full suite once, install checklist) —
Status: done (prepared; not installed). STOPPED for review.
Did:
- Before the release build, on the dev build: m8sweep (11 styles x LOOP, VERSE/CHORUS, FULL x backtracks 1, 9, 20 at
  250 BPM: 99 runs) ALL PASS, worst 26 % of a block.
- Release build: build/step-M8/fm1acc-0.8.0-m8.fwsc, FM-1_46000800, sha256
  19e054002de21a3a204611b553fad6997a944db2f3fa83c08da651725e91665f, from 13c759e, reproducible (two builds).
  fm1-base unchanged since 98fc08c.
- The full suite once on it (test-runner subagent; build/step-M8/times.txt, *.log, emu-*/report.md): store ALL PASS;
  fuzz 600 s 822,000 files clean; pytest 153 passed; vsynth ALL PASS; guitar ok; m8 42/0; m7 53/0; m6 21/1; m51 17/0
  (`make m51-test`'s test on this package; longest stretch without a watchdog feed 92 ms, 0 resets, 0 XIP-off reads);
  m5 283/1.
- Failures: (1) m6p1 Zombie drums L1 1.68x: known, left failing. (2) m5p3 "a song sent in SYNTH mode" expected the
  laptop's text "SYNTH mode"; it now says "SYNTH or BACKTRACK mode": fixed to the exact new text, m5p3 re-run on this
  package: ALL PASS (build/step-M8/m5p3-rerun.log). Firmware unchanged after the build.
- docs/controls.md "M8" (controls, census, 18 screenshots from the release run in docs/step-M8/);
  docs/step-M8-install.md.
Learned / measured:
- App 493,312 B: 92,416 B free (M7.1's 32 KB there). RAM .data+.bss 81,416; pool 291,464.
- BACKTRACK CPU worst 37 % (INDIE POP, FULL, every layer at its top, MIAMI PAD x 4 voices; EAS 15 %); limit 60 %.
- Song store with 13 songs + 30 backtracks: 264 of 552 blocks.
Hardware touched: none
Questions for the planning chat:
- Review docs/step-M8-install.md (install over M7; then the user sends songs/backtracks/*/ and resends twelve-bar-blues
  and four-chords, in SONG LEARN).
- The styles / progressions / names are unheard drafts: the user's ear decides (one table each).
- Energy only for generated layers; the melody sound's arp off; the mode cursor always back on SONG LEARN: OK?
Next: STOP. The user runs docs/step-M8-install.md; Claude Code runs only --info / fm1song list and records.

2026-11-13 — Step M8 install (reported by the user) —
Status: done
Did:
- The user installed 0.8.0-m8 (FM-1_46000800, package sha256 19e05400…1665f) and ran docs/step-M8-install.md: all
  fine. The 30 backtracks sent; 12-Bar Blues and Four Chord Tune resent.
- docs/device.md "Currently installed" updated (M8; fallback M7, M6, M5.1).
Learned / measured:
- The user's report only; Claude Code recorded no device outputs.
Hardware touched: WRITE (install, sends; by the user)
Questions for the planning chat: none
Next: Milestone M9 (docs/plan-M9.md), Part 0.

2026-11-13 — Step M9 Part 0 (measure first) —
Status: done
Did:
- Measured with a TEMPORARY build (tools/patches/m9-part0-measure.patch: bt.c, player.h; reverted, the firmware is
  unchanged): a style change's work done from the main loop while the player plays on (song_open + song_restyle + the
  three layers' level 1 built, into the song room's second half), for backtracks 1, 5, 9, 20, 28 in all 11 styles.
- Free app space 92,432 B (slot 585,728 - dev build 493,296); RAM .data+.bss 81,416 B of 98,304; pool 291,464 B.
Learned / measured:
- The largest build need: 54,032 B (bt28, FUNK; COUNTRY 49,168; ROCK 46,528; POP 42,432). Two copies: 108,064 B <=
  112,896 B (BACKTRACK's song room): they fit, each in half (56,448 B).
- bt28 FUNK: song_open 11 ms, song_restyle 12 ms, build of 3 layers 38 ms = 61 ms (10.5 blocks); rebuilding 3 levels
  62 ms (FUNK, COUNTRY), 23-50 ms for the other styles. 37-bar POP 1: 7 + 6 + 15 ms, rebuild 27 ms.
- The audio did not miss a block while it ran (168 blocks made in 972 ms, 167 expected; render_max 17,841 of 139,296).
- Decision M9-01: (A) SEAMLESS (docs/decisions-M9.md). To re-check after Part 3 (the tier tables change the needs).
Hardware touched: none
Questions for the planning chat: none
Next: Part 1 (count-in bugs, failing check first).

2026-11-13 — Step M9 Part 1 (the count-in bugs, both modes) —
Status: done
Did:
- The failing check first (tools/m9_test.py m9p1, on the M8 player + a counter of count-ins, player_stats.countins): (a)
  BACKTRACK POP 3, LOOP and FULL, K4 and K1-K3 turned while playing: PASSED already (count-ins 1; K4 is not a second
  path: it only loads a melody sound); (b) BACKTRACK LOOP, pause in bar 3, PLAY, 3 wraps: FAILED, count-ins 5, clicks 29
  (expected 2); (c) SONG LEARN, LOOP SONG with the start point at bar 4: FAILED, count-ins 2 (one at the wrap); BARS A-B
  pause / resume, 3 wraps: FAILED, count-ins 8, clicks 50; (d) count-in OFF: FAILED, clicks after the first start (d-off-pause
  4 count-ins / 28 clicks; d-off-song 1 / 9, the wrap's).
- The fix (player.c): a flag `counting`, set by start() when a count-in is scheduled (from < s0), cleared when the position
  reaches music_from; the click test and the state test (PL_COUNT_IN) both need it. A loop jump back below music_from (the
  loop starts before the resume point) no longer counts in.
- m9p1 ALL PASS: (a) count-ins 1; (b) 2 (the start's and the resume's); (c) 1, and 2 with 6 wraps; (d) count-in OFF: 0 clicks
  at wraps (BACKTRACK 1 count-in, 1 click: the first start's, stopped at once).
- Fast checks on that build: m8p4 + m8p6 ALL PASS; m5p3 ALL PASS; m6p1 only the known Zombie failure (drums 1.68x).
Learned / measured:
- The user's "K4 restarts the count-in from 20-something" was the loop wrap after a pause / resume or a later start point
  (the wrap went back below music_from); K4 itself cannot do it. Decision M9-02.
Hardware touched: none
Questions for the planning chat: none
Next: Part 2.

2026-11-13 — Step M9 Part 2 (small fixes and text) —
Status: done
Did:
- "All songs" count (ui.c draw_folders): the count loop skips lib_is_backtrack(k); new lib_song_count() (the songs, not
  the backtracks) for the two other "are there songs?" tests (HOME in the list, the list's button jobs). Failing check first
  (m9p2, on the build before the fix): All songs showed 39 (9 songs + 30 backtracks); a store with only the backtracks
  answered HOME as a non-empty store (no pop-up) instead of as an empty one (pop-up). After: All songs 9, every category's
  count = the songs it lists when opened, bt-only = empty store.
- Mode screen: "modes:" (FONT_XS, x 10, y 158, the subtitle colour), the rows not moved (they end at 240); SONG LEARN's
  subtitle "Play with a song". BACKTRACK play screen: the LFO light is on steadily (like a layer that is on).
- Importer: _meta reads smf.py's a / b (time signature: a = numerator, b = denominator; key signature: a = sharps / flats,
  b = minor). Failing tests first (pytest, tools/fm1song/tests/test_import.py: a 3/4 file, a 6/8 file, a key signature):
  3 failed, then 6 passed. The key signature decides the spelling (flats or sharps), the key itself stays by the notes.
- The importer re-run on every file in import/ (4 private songs as songs/private/import_all.sh makes them, the Rockin' file,
  the 4 files of import/test/), old code against new: songs/private/{creep, true-colors, let-it-be, zombie} song.yaml
  UNCHANGED; Rockin' unchanged; import/test: Hallelujah changes (a 6/8 file: 4/4 -> 2/4, its report line now says
  "read as 2/4"), the other three unchanged. No private song to resend.
Learned / measured:
- Pop-up numbers: the HOME pop-up on an empty list is button 6.
Hardware touched: none
Questions for the planning chat: none
Next: Part 3.

2026-11-13 — Step M9 Part 3 (band complexity for backtracks: the tier tables; D052) —
Status: done
Did:
- tools/band_styles.txt: the plan's tier tables copied exactly (11 styles x 4 tiers); tools/band_styles.py reads it, rejects (with
  the line number) a bar of the wrong length, an unknown character, a missing tier, a style not in M8's 11, and writes
  firmware/app/band_styles.h and tools/fm1song/band_styles_data.py ("generated by tools/band_styles.py, do not edit"). pytest:
  generated files up to date, the validator's refusals, C = Python.
- Generators: gen.c bt_harmony / bt_bass / bt_drums and arrange.band_harmony / band_bass / band_drums, for a song of kind
  BACKTRACK only (4 levels = tiers in each layer: LAYR's level count 4 for a backtrack, kind-aware GEN_LEVELS in song.c,
  binformat.py, source.py); kind song: the old code, untouched. Energy (chorus: one tier up, capped at 4) only for kind
  backtrack: the compiler now refuses it in a song ("energy is for backtracks only"). Crash with kick at tiers 2-4 on a
  section's first bar (not INTRO), a snare fill at tiers 3-4 (tom at 4) in the last bar of a section followed by another, the
  final bar held with kick and crash at every tier.
- Tests (tools/fm1song/tests/test_band_styles.py): every backtrack in each of the 11 styles at tiers 1-4, C (song_fuzz --events
  with song_restyle) = Python (binformat.restyled + generate): 30 backtracks x 11 styles x 3 layers x 4 tiers identical; the 13
  songs' golden tests identical (pytest 191 passed). M8's test_m8_energy_changes_the_chorus_and_nothing_else now runs on
  backtracks (test_m9_...); test_m8_restyle_on_the_fm1_is_a_recompile runs on a SONG (a backtrack's restyle is the tier
  tables'); the CASES of test_m8_styles_c_and_python_the_same have no energy (a song cannot). song_fuzz.sh's saints-v22 seed has
  roles but no energy.
- song_fuzz 60 s: 80,000 files, 3,542 accepted, clean (also the tier tables with random restyle).
- Backtracks regenerated (descriptions: 4 tiers a layer). The M8 golden files for backtracks changed by design (the old ones were
  the learning ladder).
Learned / measured:
- The largest need (backtracks.py --check): 54,448 B (bt28 COUNTRY; was 54,032 B FUNK); two copies in BACKTRACK's room (half =
  56,448 B each): they fit (M9-01 stays A). tools/band_styles.h adds about 14 KB to the image with Part 4 (below).
Hardware touched: none
Questions for the planning chat: decisions M9-03 .. M9-12 (docs/decisions-M9.md)
Next: Part 4 (the knob map and the live switch; m8p4 is superseded by m9p4: the knob map it tests changed).

2026-11-13 — Step M9 Part 5 (progressions: renames, 6 new minor ones; D054) —
Status: done
Did:
- tools/backtracks.tsv: 6 LA BAMBA -> FIESTA, 13 MARIO -> HEROIC, 14 CREEP -> BITTERSWEET (names and slugs; the folders
  bt06-la-bamba, bt13-mario, bt14-creep git rm'd); 31 MINOR FOLK, 32 EPIC, 33 AEOLIAN, 34 HARMONIC, 35 MINOR 2-5-1, 36 MINOR
  FUNK added (minor; bridges by M8's rule). backtracks.py accepts ii7b5 (Bm7b5 in A minor); i7 / iv7 were accepted already
  (Am7, Dm7); the device's chord line spells ii7b5 too (bt.c bt_chords).
- Generated and compiled all 36: total 46,496 B, 110 blocks of the song store's 552; with the 13 songs (172 blocks in M8) the store
  holds 282 of 552 blocks (270 free). The largest need in any style 54,448 B (two copies fit).
- Names checked: none is a song title or a trademark; doubts in decisions-M9.md (M9-13: CANON is the name of a piece (Pachelbel's);
  FIESTA is a common word).
- pytest: the 36 backtracks C = Python in 11 styles x 4 tiers (40 test cases of band_styles + gen golden: 77 passed); m9p4: progressions
  31-36 each play (drums, bass, harmony) in A minor; the setup screen shows 35 as "Bm7b5 E7 Am Am" (m9p4-setup-35.png).
Hardware touched: none
Questions for the planning chat: M9-13 (names)
Next: Part 4's commit (the knob map, live switch), then Part 6, 7.

2026-11-13 — Step M9 Part 4 (BACKTRACK: one knob map, changes on the phrase; D053) —
Status: done
Did:
- Switch method (M9-01) A, SEAMLESS: the song room's BACKTRACK part is two halves (BT_HALF 56,448 B); bt_prepare builds a version
  (song_open + song_restyle + the three layers' level) in the other half while one plays; the player swaps to it at a bar line
  (player_swap / player_swaps; player.c, in the audio interrupt: events up to the line, notes released, new song, position
  carried, loop and transposition from the request, levels set; a request the position has passed is dropped).
- The map on SETUP and on the play screen: K1 progression, K2 style, K3 complexity (1-3, default 2), K4 melody sound, PRESETS key,
  ALGO structure, SELECT tempo. On PLAY: K4 and SELECT at once; key and complexity at the next bar line; progression, style and
  structure at the next phrase boundary (the bar in its section a multiple of 4, or the loop's wrap); the top line shows
  "NEXT: ...", waiting changes together; turning back cancels. SETUP: the 7 rows (MAJOR / MINOR badge); play: top line, layers row
  with the tier (a chorus one more). SEQ / SAVE: the pop-up; K1-K3 are no longer level knobs, no start point, loops or KEY mode;
  input_play does not read the knobs (M9-19: found by m9p4: a turn between bt.c's read and input_play's was lost).
- m9p4 (build/emu/m9/m9p4-*.png): ALL PASS: every row of the map on SETUP; style, progression, structure (LOOP -> FULL; FULL ->
  LOOP from outside the loop: to the loop's start), complexity (verse tier = C, chorus C+1), key, WALTZ (3/4 from the same bar, the
  loop in 3/4 ticks), K4 at once, turn-back and cancel, K1+K2 together, K1 (phrase) + K3 (bar) as two switches, SEQ / SAVE pop-ups,
  stopped changes, progressions 31-36; each with 1 count-in only and no block over its time (worst 27 % of a block).
- M8's m8p4 / m8p5 / m8p6 / m8census / m8cpu / m8sweep expect M8's map (K3 structure, K4 key, per-layer levels, levels L543): they
  are superseded by m9p4 / m9census / m9cpu / m9sweep (Part 7); the SONG LEARN parts of m8p4 stay in the m8 suite.
Learned / measured:
- bt_prepare of the largest version about 47 ms in the emulator; no xrun while it runs. Image 507,392 B (+14 KB); app space left
  78,336 B (>= 32 KB). RAM .data+.bss 82,456.
Hardware touched: none
Questions for the planning chat: M9-15 .. M9-20 (decisions-M9.md)
Next: Part 6 (version, docs), Part 7.

2026-11-13 — Step M9 Part 6 (version, docs) —
Status: done
Did:
- FW_VERSION 0.9.0-m9 (identity FM-1_46000900), the splash's second line "m9"; USB / MIDI names unchanged.
- docs/controls.md "M9" (the mode screen, SETUP, the play screen, the help screens, the progressions, the census); docs/song-format.md
  (energy for backtracks only; the tiers of a backtrack, no format change).
- bt.c: a swap withdrawn after the player has made it is adopted (sw_pending 2: the withdrawal reaches the player first); m9p4 ALL PASS
  again.
- tools/m8_test.py: the M8 expectations that the M9 map changed are updated (the structure is ALGO, the key PRESETS, the harmony
  level 2 at open, 36 backtracks); m8census, m8cpu, m8sweep test M8's map and levels and are superseded by m9census, m9cpu,
  m9sweep: not in its default set any more (on request still).
Hardware touched: none
Questions for the planning chat: none
Next: Part 7 (the release build, the full suite once, the install checklist).

2026-11-13 — Step M9 Part 7 (tests, budget, install checklist) —
Status: done (prepared; not installed). STOPPED for review.
Did:
- Release build build/step-M9/fm1acc-0.9.0-m9.fwsc, FM-1_46000900, sha256 8a1c341d28eff7ba112463f8e633bc6828a4e703f7fa1e21313fdc8bcde3cf91, from 03ffd12, reproducible (two builds); fm1-base unchanged since 98fc08c.
- Tests, only M9's (the user's instruction mid-run, decision M9-21; m5-m8 and m51 were stopped and NOT run): store rc 0; pytest 203 passed;
  vsynth, guitar rc 0; song_fuzz 60 s clean; tools/m9_test.py on the package: m9p1, m9p2, m9p4, m9census, m9cpu pass; m9sweep 384 of 396
  passed, the other 12 (WALTZ, FULL: the run was timed for 3-beat bars but the live style change makes it 4/4) failed on a test timing
  error, fixed in the test and re-run on the same package: pass. No firmware change after the build.
- docs/controls.md "M9" and 14 screenshots in docs/step-M9/; docs/step-M9-install.md (install over M8; delete bt06-la-bamba, bt13-mario,
  bt14-creep; send all 36; known items).
Learned / measured:
- App 507,440 B: 78,288 B free (M9.1 needs 32 KB). RAM .data+.bss 82,456. BACKTRACK CPU worst 44 % of a block (POP/ROCK, complexity 3,
  MIAMI PAD x 4, a switch in the run; EAS 22 %); limit 60 %; no tier thinning needed. Largest need 54,448 B of 56,448 per half. Store:
  13 songs + 36 backtracks = 282 of 552 blocks.
- The M8 backtracks on the unit are refused by M9 until resent (4 tiers a layer): step 2 of the checklist.
Hardware touched: none
Questions for the planning chat:
- Decisions for review: M9-01 ... M9-21 (docs/decisions-M9.md). Especially M9-07 (crash also forces a kick), M9-08/09 (fill rules), M9-13
  (CANON), M9-21 (test scope: only the new milestone, from now on).
- Review docs/step-M9-install.md.
Next: STOP. The user runs docs/step-M9-install.md; Claude Code runs only --info / fm1song list and records.

2026-11-13 — Step M9, m51 on the package, and a correction (planning chat's request) —
Status: done
Did:
- m51 (the timed-flash store test; run as tools/m51_test.py --pkg ... so as not to rebuild) on build/step-M9/fm1acc-0.9.0-m9.fwsc
  (sha256 8a1c341d..., unchanged). First two runs FAILED 3 checks (the fragmented-store sends and the power-cut re-send): the test's own
  fixture (make_frag) laid every song one sector apart, and the untracked songs/hallelujah/ (21,864 B, not mine) overwrote itself, leaving
  a head with a broken body that the store lists UNREADABLE and never tidies. Fixed in tools/m51_test.py (the older live copies and the
  stale fill take as many sectors as a song needs / skip big songs). Re-run: sends 6/6 and cuts 2/2 PASS, ALL PASS (build/step-M9/emu-m51c);
  junk and WIPE passed in the earlier run (emu-m51b, 14 PASS). Longest stretch without a watchdog feed 79 ms (goal under 1000), 0 resets, 0
  XIP reads with the flash command running. Firmware and package not touched.
- docs/step-M9-install.md: P5 corrected (the flash-ID check was NOT run on this package; no flash / store code changed in M9), the
  budget's watchdog line and the test results updated.
- CORRECTION: my attempt to stop the full-suite script (the user said: test only M9) did not take effect, so m8, m7, m6, m5 and a fuzz stage ran
  anyway: m8 37/0, m7 53/0, m6 21/1 (known Zombie), m5 298/3, fuzz did not start (songs/hallelujah compiles to more than 1.3's EZ limit). Those
  runs overlapped with my other runs and the m5 / fuzz failures involve songs/hallelujah/ (untracked, the user's) and one m5 check (Happy
  Birthday's expectation) I did not trace. Not claimed. If the unit shows a problem, run m5-m8 on a clean tree.
- The 60 s song_fuzz I ran earlier (clean) was before songs/hallelujah/ existed; song_fuzz.sh now stops on that folder's 1.3 compile.
Hardware touched: none
Questions for the planning chat:
- songs/hallelujah/ is an untracked import in the working tree (from the importer fix, 6/8 -> 2/4): do you want it in the repo, ignored, or
  kept out of the tests? It breaks song_fuzz.sh and some m5 checks as it is.
Next: STOP. The user installs M9 (step 1); Claude Code runs only --info / fm1song list.
                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                              

2026-11-13 22:58 — Step M10 Part 0 (housekeeping) —
Status: done (one trace item open: the hint count, M10-04)
Did:
- device.md: M9 (FM-1_46000900) recorded as installed by the user (docs/step-M9-install.md steps 1-5, all fine: bt06-la-bamba, bt13-mario,
  bt14-creep deleted, the 36 backtracks sent; no outputs recorded by Claude Code). Hardware touched: none.
- INCIDENT (decisions M10-01): the planning chat's staged files had EMPTY git objects; a stray `git stash` of mine deleted them from the
  working tree. Recovered: plan-M10.md and device.md BYTE-IDENTICAL (git hashes match), the six song.mid BYTE-IDENTICAL (hashes match);
  the six song.yaml and songs/m10_songs.py rebuilt from the compiled files (all four compiled formats byte-identical; credits / rights /
  info texts are placeholders); make_songs.py = HEAD + a 4-line import. For the planning chat: re-send m10_songs.py, the make_songs.py
  change and the six song.yaml files. Git repaired (empty objects removed, fsck clean).
- songs/hallelujah was already in songs/private/hallelujah (git-ignored); no test reads it any more (M10-04).
- make_songs.py regenerates the six songs; tools/fm1song.sh validate: all six ok.
- Traced M9's m5 failures on the M9 package (build/step-M10/part0-m5.log): part5 = a stale count (9; now 14); m4p4 and m5p1's two level
  checks = camptown-races (a new song): held back from the suites and the send list (M10-03); the hint count 9 of 10: open (M10-04).
Learned / measured:
- App image 507,648 B (dev build with Part 1): free app space 78,080 B (M9: 78,288 of 585,728). RAM .data+.bss 82,456 B.
- BACKTRACK CPU worst case re-measured on the M9 package: 44 % of a block (ROCK, complexity 3, MIAMI PAD x 4, a live switch; EAS 22 %).
- Song store with everything (tools/store_blocks.py): 19 songs (15 tracked + 4 private) 179 blocks + 42 backtracks 128 blocks = 307 of
  552 (M9: 282).
Hardware touched: none
Questions for the planning chat: M10-01 (re-send the lost files), M10-03 (camptown-races fails m5's level checks).
Next: Part 1.

2026-11-13 23:00 — Step M10 Part 1 (M9-review fixes, test first) —
Status: done
Did:
- (a) the section's crash adds no kick (gen.c bt_drums, arrange.band_drums). Failing first: tools/fm1song/tests/test_band_styles.py
  test_m10_a_* (12 failed: every style, incl. REGGAE tier 2); after the fix 12 passed; C = Python (build/fuzz/song_fuzz rebuilt):
  test_band_styles + test_gen_golden 137 passed.
- (b) a change while PAUSED keeps the pause (player_park, bt.c bt_live). Failing first on the M9 package: m10p1 "PLAY: the music
  starts in bar 3 of that verse" got tick 7680, wanted 11520; after the fix PASS (the pause kept, starts 1, resume at 11520 with the
  count-in, STOPPED unchanged). Decision M10-02.
- m9p1 / m9p4 on the fixed build: run again on the final early build (the first run was overtaken by a rebuild).
Hardware touched: none
Questions for the planning chat: none
Next: Part 2.

2026-11-13 23:05 — Step M10 Parts 2-4 (BACKTRACK screens, mode screen, 42 progressions) —
Status: done (checks m10p2, m10p3, m10p4 on package build/step-M10/pkgs/p4.fwsc)
Did:
- Part 2: the value pop-up (ui.c vpop; bt.c bt_vp), SIMPLE / MEDIUM / BUSY everywhere, the spelled-out NEXT line, "MELODY SOUND", the
  section indicator with the blink one bar before each change (decisions M10-05 .. M10-08). m10p2: ALL PASS except an expectation I
  fixed in the test (the pop-up of PRESETS on a minor progression says C minor: key 3 of A minor) and the indicator check's timing,
  re-run: see the report in build/step-M10/emu-p2b.
- Part 3: "Tuneka - Song Sidekick" (app.h, words.tsv, m8_test, controls.md), the mode screen's title and the 4:5 mascot, the splash
  "m10" (M10-09). m10p3 PASS. No "Notami" left outside history.
- Part 4: 42 progressions (tools/backtracks.tsv), the numeral parser (maj7 / 6 on a minor numeral; any unknown extension is an error),
  songs/backtracks/ 42 folders: the 36 old ones unchanged (source and compiled). m10p4 PASS (K1 reaches 42, each new one plays in POP
  and its own style). Pytest: tools/fm1song/tests/test_backtracks.py 28 passed. Decisions M10-10, M10-11.
Learned / measured: the six new backtracks 1,100-1,380 B each; the largest need in any style 54,352 B (bt28 COUNTRY) of 56,448 per half.
Hardware touched: none
Questions for the planning chat: none
Next: Part 5.

2026-11-13 23:40 — Step M10 Part 5 (the song info line) —
Status: done
Did:
- info= on the 9 older songs (songs/make_songs.py, the plan's texts exact; the 6 new songs' are placeholders, M10-01); song.yaml `info:`;
  the compiler's optional INFO chunk (last, 2.x only, format unchanged), the Python reader, firmware/app/song.c (info[40]); the Settings
  screen's last line (ui.c draw_settings). Limit 39 characters (M10-12). docs/song-format.md 2.8.
- Tests: tools/fm1song/tests/test_info.py (25 passed: each older song's file minus INFO = the M9 file, byte for byte, events identical;
  damaged INFO refused; 39 limit); m10p5 ALL PASS on build/step-M10/pkgs/p5.fwsc: the line for saints, none for a song without INFO,
  none with no song loaded, none in BACKTRACK, the M9 package opens and plays a file with INFO (send ok, starts 1, no halt).
Learned / measured: an M9 FM-1 ignores INFO (song.c looks chunks up by name; MAX_CHUNKS 24 unchanged).
Hardware touched: none
Questions for the planning chat: the website's JavaScript port (D036) must read / write INFO (docs/song-format.md 2.8); the plan's
  amazing-grace info text is 39 characters, the plan's limit 38 (M10-12).
Next: Part 6 (band kits).

2026-11-14 00:30 — Step M10 Part 6 (band kits for BACKTRACK) —
Status: done
Did:
- STUDIO / ACOUSTIC / ELECTRO / CHIP: SEQ on SETUP steps the kit (pop-up "Band Kit", the KIT row on SETUP), the drum layer of ELECTRO and
  CHIP plays on vsynth's 808 / CHIP voices, the bass and harmony programs per kit; the tier tables and every note unchanged. SEQ on the play
  screen: still NOT IMPLEMENTED. The census expectation for SETUP updated (M10-13).
- m10p6 ALL PASS on build/step-M10/pkgs/p6.fwsc: SEQ cycles (and 4 presses back to STUDIO); every kit in all 11 styles at FULL, BUSY: kit
  hits counted (ELECTRO / CHIP), the note-ons of drums, bass and harmony identical across the four kits; CPU (EAS + synth) STUDIO 44 %,
  ACOUSTIC 41 %, ELECTRO 57 %, CHIP 47 % of a block (limit 60 %). Two test timing mistakes of mine fixed (SEQ presses collided with PLAY).
Learned / measured: ELECTRO is the heaviest kit (57 %): little room left under 60 %.
Hardware touched: none
Questions for the planning chat: decisions M10-13.
Next: the early install point (0.10.1-m10a), then Part 7.

2026-11-14 02:10 — Step M10 Part 7 (saving user presets, D040) —
Status: done
Did:
- OBJ_PRESETS at 0xDE000 (an A/B pair; nothing else uses it: grep of every flash address, M10-14), firmware/app/upreset.c / .h (the object:
  header + 30 x 64-byte records = 1,928 B; the list; start-up reads only), SYNTH's SAVE screen (slot, name editor, REPLACE question, "SAVED U05"),
  the PRESET knob and BACKTRACK's K4 on the stock + saved list, synth_mute around the write.
- Tests: tools/upreset_test.c (host, ASan/UBSan; `make upreset-test`, tools/upreset_test.sh): all ok, a cut at every flash operation over
  three saves (a save = 10 operations): old or new, never mixed. m10p7 (tools/m10_test.py) ALL PASS on build/step-M10/pkgs/p7.fwsc: the
  SAVE flow, the REPLACE question and HOME, the list, BACKTRACK's K4, a power cycle, junk at boot (no preset, no flash operation), a
  hand-made record with parameters out of range loads with the defaults. tools/m10_flash_test.py (timed emulator) ALL PASS: 30 saves in a
  run (object read back, 0 watchdog resets, 0 XIP reads, longest unfed stretch 34 ms, the song store and the settings sector byte for
  byte unchanged), a power cut at each of the 20 flash operations of two saves (both copies) with a boot after each: always a whole
  object, junk at boot, the object untouched by a send, a delete and WIPE, 30 presets after a power cycle.
Learned / measured: RAM +3.9 KB (the object buffers). A save is 10 flash operations.
Hardware touched: none
Questions for the planning chat: decisions M10-14 (SAVE screen details; BACKTRACK keeps its sound as a list index).
Next: Part 8 (docs, NOTICE), then Part 9.

2026-11-14 04:00 — Step M10 Parts 8-9 (docs, NOTICE, the suite on the final package, install checklist) —
Status: done (prepared; not installed). STOPPED for review.
Did:
- NOTICE, docs/controls.md "M10" with screenshots in docs/step-M10/, song-format.md.
- Release build build/step-M10/fm1acc-0.10.0-m10.fwsc, FM-1_46001000, sha256 27128989d16660ae7f40fee55b4b0c561540fa4c6661fe162d631080dcbf60c8, commit f9fcc40
  (only the untracked user folder import/ beside it), reproducible (two builds). Early package: build/step-M10/early/fm1acc-0.10.1-m10a.fwsc, sha256 832c0bcf...a03a.
- The trimmed suite once, in lanes, via the test-runner subagent (times in build/step-M10/times.txt): pytest 298 passed, fuzz 600 s clean, store / upreset /
  vsynth / guitar rc 0, m6 21/0, m8 37/0, m9 39/0, m10 38/0, m51 17/0, m10_flash 6/0; m5 and m7 had three failures: two stale expectations
  (fixed, re-run on the same package: pass), and m5p1's hint count 9 of 10 (open, also on M9; M10-15).
- docs/step-M10-install.md written (install over M9 or M10a, sends, the SAVE test by hand, fallbacks; a preset object is ignored by M9 and M10a).
Learned / measured: app 516,036 B, 69,692 B free (rule >= 16 KB); RAM .data+.bss 88,928; preset object 1,928 B; store about 304 of 552 blocks; CPU per kit
  44 / 41 / 57 / 47 %; longest unfed stretch 34 ms (30 saves).
Hardware touched: none
Questions for the planning chat: decisions M10-01 (re-send the lost song files), M10-03 (camptown-races), M10-12 (info limit 39), M10-15 (m5p1 hint count);
  review docs/step-M10-install.md.
Next: STOP. The user installs; Claude Code runs only --info / fm1song list and records.

2026-11-14 08:50 — Step M10 review (the planning chat's re-sent song files, camptown-races) —
Status: done
Did:
- make_songs.py for the six new slugs: yaml byte-identical to the re-sent ones, no song.mid changed, validate ok; tools/recover_m10_songs.py deleted;
  HELD_BACK = {}; part5 counts 15; committed e0945ac.
- On build/step-M10/fm1acc-0.10.0-m10.fwsc (no rebuild), via the test-runner: m5 --only m4p4,m5p1,part5,camptown-races 30 PASS / 0 FAIL (camptown-races'
  own group 15 PASS; harmony loudness 1.39); pytest tools/fm1song 298 passed (no test expects the old song files).
- camptown-races added to the send lists of docs/step-M10-install.md and docs/step-M10-early-install.md (six new songs).
Learned / measured: m5p1's hint count passed this time (10 of 11 openings): flaky, M10-15 stays open. decisions M10-16.
Hardware touched: none
Questions for the planning chat: none (M10-15 still open).
Next: STOP. The user installs; Claude Code runs only --info / fm1song list and records.

2026-11-14 17:25 — Step M10.1 Part 0 (record the M10 install, start) —
Status: done
Did:
- The user installed 0.10.0-m10 (FM-1_46001000) and used it: no problems reported (install details not given). They saved a user preset ZUNJET in
  SYNTH. Recorded in docs/device.md ("Currently installed").
- Read docs/HANDOFF.md (newest note + both corrections) and docs/plan-M10.1.md; docs/decisions-M10.1.md started.
Learned / measured: HANDOFF's evening note still says "HAZE PAD -> ZUNJET waits for M10.2"; its Correction 2 and the plan (Part 4.4) override it: ZUNJET goes in now.
Hardware touched: none
Questions for the planning chat: none
Next: Part 1.

(The entries for Parts 1-7 of M10.1 were written together when Part 7 was done, from the commits and the test logs of each part: 9fd953a, e1c568e, f7d67f1, fd6d7d8, 3f4afe5, c17c62f, db81fa8.)

2026-11-14 18:18 — Step M10.1 Part 1 (screens and text) —
Status: done
Did:
- The name "KickSide - Your Musical SideKick" (app.h, words.tsv, so the generated words list too; FW_VERSION 0.10.2-m10.1, milestone m10.1); SYNTH's edit page titles name the preset
  ("FX 2 - POTATO", "ENVELOPE - U05 ZUNJET"; font B, then XS, then T, never cut); HINT_PAGE_MS 6000u (one constant, ui.c / synthui.c); LOOP indicator in BACKTRACK; the
  value pop-up in SONG LEARN (K1-K3, SELECT, PRESETS, ALGO) and SYNTH (PRESET, SELECT, K1-K4 on the main screen).
- tools/m101_test.py (new, copy of m10_test's structure): m101p1 ALL PASS on the dev package (13 checks incl. hint pages 5.9 s / 6.1 s / 8.9 s / 9.1 s, the long title, a pop-up per control).
  Two stale m10_test expectations updated (the name and milestone, LOOP says LOOP): decisions M10.1-02.
Learned / measured: the name is about 222 px in the larger type (fits 232); the long-name title (12 W's) needs the next smaller type (24 px gap to "1/9").
Hardware touched: none
Questions for the planning chat: decisions M10.1-02 .. M10.1-06.
Next: Part 2.

2026-11-14 18:18 — Step M10.1 Part 2 (buttons) —
Status: done
Did:
- Layer buttons (D066): a press on a non-selected layer = your part (volume unchanged), on your part cycles FULL / QUIET / MUTED; no hold; the same code in BACKTRACK (the melody button only selects). HOME acts on RELEASE
  (a tap under 2 s; a 2 s hold goes straight to the mode screen without acting first) and climbs: play -> list -> folders -> mode screen; BACKTRACK: stop -> SETUP -> mode screen; SYNTH page -> main -> mode screen.
  HOME no longer opens the NOT IMPLEMENTED pop-up anywhere. SONG LEARN's K4 = Melody Sound (SONG, then the preset list; the melody layer plays on vsynth, EAS under it; a reference, reset when a song opens).
  BACKTRACK's K4 keeps a reference too (M10-14 closed).
- m101p2 ALL PASS (incl. HOME climbs and holds, REPLACE + HOME writes nothing (10 flash operations), K4 cycles, melody note-ons identical with a preset (7 vs 7), BACKTRACK reference U20 stays U20 after a save).
Learned / measured: CPU (EAS render + vsynth render, each at its own maximum) with the melody on MIAMI PAD at levels 3 / 4 / 5: worst public song **35 %** of a block (limit 60 %); the same with SONG: 14 %. A sweep of all 30
  stock presets on twelve-bar-blues at the busiest levels (build/emu/m101sweep): MIAMI PAD 34 % (EAS 12 + synth 22) is the heaviest, NEON BELLS 31 %, POTATO 31 %, the rest 28-30 %. Every public and private song has exactly one melody level
  (K4 is free everywhere). Zombie (private, 172 KB of level buffers) does not fit beside the synth's 84 KB: K4 keeps SONG there. RAM .data+.bss +112 B.
Hardware touched: none
Questions for the planning chat: decisions M10.1-07 .. M10.1-10 (HOME on release; BACKTRACK melody button).
Next: Part 3.

2026-11-14 18:18 — Step M10.1 Part 3 (FACTORY RESET) —
Status: done
Did:
- SysEx 0x78 + `fm1song factory-reset --yes`: song store (lib_wipe), both preset sectors, settings saved as "none yet" (its defaults); refused in SYNTH / BACKTRACK (result 9); the DONE screen
  "FACTORY RESET DONE / SWITCH OFF AND ON" (view V_RESET) reads nothing more. m101p3 ALL PASS; tools/m101_flash_test.py (timed emulator): the reset is 5 flash operations on the test image, a power cut at each, then a boot in
  SONG LEARN and in SYNTH: always boots, no watchdog reset, nothing came back after the complete reset. ALL PASS.
Learned / measured: there is no existing settings-reset command or rescue combination (reused nothing); an erase of 0xFC000 is outside the platform's data windows, so the settings are reset by saving a record that is not ours.
Hardware touched: none (emulator only; the command is for the user)
Questions for the planning chat: decision M10.1-11.
Next: Part 4.

2026-11-14 18:18 — Step M10.1 Part 4 (preset sounds) —
Status: done
Did:
- The list order (E-PIANO, E-GUITAR, E-SITAR, PARKER, POTATO, EDS, STAB 84, then the rest), E-GUITAR attack 12 / fuzz 35, EDS (new fuzz bass), ZUNJET in HAZE PAD's place (the plan's row, value for value); vsynth_test names its two presets by name.
  m101p4 ALL PASS (27 of the old rows byte for byte; the screen shows E-GUITAR's 12 and 35 and ZUNJET's nine pages as the user read them).
Learned / measured (vsynth_test LEVELS=1, median loudest 100 ms 970,535): **E-GUITAR 806,299 (-1.6 dB; its LEVEL 100 would be 103 to match)**; **ZUNJET 1,167,054 (+1.6 dB; its LEVEL 97 would be 94)**; EDS 985,424 with LEVEL 94 (peak 6.1 M of 8.39 M); all within the test's 3 dB, rc 0.
  Neither E-GUITAR's nor ZUNJET's LEVEL was changed (the user's words).
Hardware touched: none
Questions for the planning chat: decision M10.1-12 (EDS's final values; judged by numbers, not by ear).
Next: Part 5.

2026-11-14 18:18 — Step M10.1 Part 5 (song fixes) —
Status: done
Did:
- The five public songs typed from the plan (camptown-races, michael-row, oh-susanna 125, saints 135, scarborough-fair 18-bar verse) + creep's three bars (private, git-ignored, not committed); make_songs.py run for the five; validate ok for all six;
  make_songs.py for ALL slugs changes no other song; pytest 298 passed. m101p5 ALL PASS (the chords and tempos from the compiled files, each of the five opened and played to its end at level 1, no halt, creep's lines).
Learned / measured: songs/make_songs.py: bars() moved above SCARBOROUGH_VERSE (nothing else). Previews of saints, oh-susanna and scarborough-fair regenerated.
Hardware touched: none
Questions for the planning chat: none
Next: Part 6.

2026-11-14 18:18 — Step M10.1 Part 6 (clean install) —
Status: done
Did:
- songs/library.txt (15 public songs, 42 backtracks, the header the plan gave) and tools/fresh_install.sh (the user runs it; y/n before each write; stops at the first failure with the fallback line).
  m101p6 ALL PASS: the whole script once on the emulator (no install step, no power cycle): reset done, 57 of 57 entries sent and listed ok, no private song; a boot after it: 15 songs, 42 backtracks, no presets.
Hardware touched: none (the script was never run against the unit)
Questions for the planning chat: decision M10.1-14.
Next: Parts 7 and 8.

2026-11-14 18:18 — Step M10.1 Part 7 (docs) —
Status: done
Did:
- docs/controls.md "M10.1" with the emulator screenshots (docs/step-M10.1/, 24 files); song-format.md unchanged (the format did not change); NOTICE unchanged (no new third-party file); songs/README.md: oh-susanna 125 BPM.
Hardware touched: none
Questions for the planning chat: none
Next: the release build and the fast lane (Part 8).

2026-11-14 19:50 — Step M10.1 Part 8 (the fast lane, the install note) —
Status: done (prepared; not installed). STOPPED for the user.
Did:
- Release build build/step-M10.1/fm1acc-0.10.2-m10.1.fwsc (`--release 0.10.2-m101`, the dot is not allowed in the suffix: M10.1-15), identity FM-1_46001002, sha256 7ff839308734740be83175a204f204ab46702a9fbb4a943aa63548c9db77b5af,
  commit db81fa8, same sha in two builds; app 519,092 B (66,636 B free), RAM .data+.bss 89,088 B.
- The fast lane once via the test-runner subagent: pytest 298 passed; store, upreset, vsynth LEVELS=1 ok; m10 38/0; m10_flash 6/0; m101_flash 3/0; m51 17/0 (1,437 s); m101 59/2 on the first run: both failures were
  harness faults in the new tests (parts running at once shared one preset image file; a wall-clock sleep too short under load); fixed in the tests, re-run: 60/1, then Part 3 alone 6/0. Firmware unchanged. Times in build/step-M10.1/times.txt.
- docs/step-M10.1-install.md written (install over M10, then tools/fresh_install.sh or the five songs, a by-hand list).
Learned / measured: see Parts 2 and 4 for the CPU (35 %) and loudness numbers (E-GUITAR -1.6 dB, ZUNJET +1.6 dB, left as the user has them).
Hardware touched: none
Questions for the planning chat: decisions M10.1-01 .. M10.1-15; EDS was judged by numbers, not by ear.
Next: STOP. The user installs; Claude Code runs only --info / fm1song list and records.

2026-11-14 20:30 — Step M10.2 Part 0 (housekeeping) —
Status: done
Did:
- Recorded in docs/device.md: the user installed 0.10.2-m10.1 (FM-1_46001002, sha256 7ff83930...b5af) and used it; notes in the vault (install details not given).
- Created docs/decisions-M10.2.md. Version of this milestone: 0.10.3 (`--release 0.10.3-m102`).
Hardware touched: none
Questions for the planning chat: none
Next: Part 1.

2026-11-14 21:00 — Step M10.2 Part 1 (text and screens) —
Status: done
Did:
- Complexity pop-up titles, "Track Selected" + sub line, stopped play screen (no title, FONT_B start line), the "THE LAYER BUTTONS" screen removed. Builds with no new warnings (bt.c:234 warning is old). Stale test strings updated, not run (decisions M10.2-01..03).
Hardware touched: none
Questions for the planning chat: none
Next: Part 2.

2026-11-14 21:40 — Step M10.2 Part 2 (start point and key) —
Status: done
Did:
- ALGO alone sets the start (pop-up names the section), PRESETS is the key (KEY mode removed), paused start resumes from the new start, help and legends (stopped legend on three pages). Builds, no new warnings. Tests updated, not run (M10.2-04).
Hardware touched: none
Questions for the planning chat: none
Next: Part 3.

2026-11-14 22:05 — Step M10.2 Part 3 (Pop-ups setting) —
Status: done
Did:
- Settings row "Pop-ups" ON/OFF (the old "Controls hint" slot), gated value pop-ups and the controls pop-up, ON again after each firmware update (FNV-1a marker of FW_VERSION in hint_count + pad[3]); SYNTH's bottom row shows the value with OFF. Builds clean. Every call classified in decisions M10.2-05.
Hardware touched: none
Questions for the planning chat: none
Next: Part 4.

2026-11-14 22:20 — Step M10.2 Part 4 (small fixes) —
Status: done
Did:
- Mode screen drops the other encoders (and once more before a mode starts); PLAY lit on BACKTRACK's SETUP with backtracks; EDS and NIGHT DRIVE swapped their sounds (rows before / after in decisions M10.2-06). Builds clean.
Hardware touched: none
Questions for the planning chat: none
Next: Part 5.

2026-11-14 22:45 — Step M10.2 Parts 5 and 6 (Oh! Susanna, the count-in) —
Status: done
Did:
- Part 5: oh-susanna's chorus bars 2 and 6 "D A7" (the planning chat's chart, typed exactly); make_songs.py for all slugs changes only oh-susanna's files; validate ok; previews regenerated.
- Part 6 (**): the count-in shows the beat in the bar (1 2 3 4 | 1 2 3), draw_big and draw_count_view alike; player.c unchanged. Builds clean.
Hardware touched: none
Questions for the planning chat: none
Next: Part 7.

2026-11-14 23:10 — Step M10.2 Part 7 (docs, build, install note) —
Status: done (prepared; not installed). STOPPED for the user.
Did:
- Release build build/step-M10.2/fm1acc-0.10.3-m10.2.fwsc (`--release 0.10.3-m102`), identity FM-1_46001003, sha256 0c38fc04c4cd7653fc0212101a4782c6f5869be7a132e10811a92fd476e0c320, commit abbfc72, same sha in two builds; app 519,284 B (66,444 B free), RAM .data+.bss 89,120 B; no new compiler warnings.
- Checks the plan names: build ok; pytest tools/fm1song 298 passed; make_songs.py for all slugs changes only oh-susanna's files (validate ok). No suite, no fast lane, no emulator run, no new test (the user's choice).
- docs/controls.md "M10.2", docs/step-M10.2-install.md (install over M10.1, then `tools/fm1song.sh send songs/oh-susanna/`, a by-hand list; it states that the emulator was not run).
Learned / measured: the stale test strings in tools/m5_test.py, m7_test.py, m10_test.py, m101_test.py were updated, not run; m2_test.py and m4_test.py still have the old SAVE + SELECT key sequences (decisions M10.2-04). The user's own M10.1 notes are in the vault (not readable here): the by-hand list follows the plan's items.
Hardware touched: none
Questions for the planning chat: decisions M10.2-01 .. M10.2-08 (notably: the stopped legend on three pages; V_HINT's enum slot kept as V_HINT_UNUSED; the marker is a hash of FW_VERSION).
Next: STOP. The user installs; Claude Code runs only --info / fm1song list and records.

2026-11-15 14:40 — Step M10.3 Part 0 (housekeeping) —
Status: done
Did:
- Recorded the user's install of 0.10.3-m10.2 (FM-1_46001003): "installed and used; notes in the vault" (docs/device.md, here).
- Created docs/decisions-M10.3.md.
- Source conflict found: the user's prompt (parts 0-10, built-in starter library, builtin_test, a trimmed test run) and the older text in docs/HANDOFF.md describe a larger M10.3 than docs/plan-M10.3.md (written last: parts 0-7, "Not in M10.3: the built-in starter library", no test cycle, D072). The user is away and said not to stop: following the plan file (the newest, most specific, and it states the user's choice); recorded as M10.3-01.
Hardware touched: none
Questions for the planning chat: M10.3-01 (which scope is wanted: the plan's, or the HANDOFF's with the library and the test run)
Next: Part 1.

2026-11-15 15:55 — Step M10.3 Parts 1-7 (BACKTRACK, SONG LEARN, POTATO, artwork, open source, docs, build) —
Status: done (prepared; not installed). STOPPED for the user.
Did:
- Part 1 BACKTRACK: the indicator says LOOP only while structure and the waiting structure are LOOP; HOME in any state of the play screen stops and goes to SETUP; SEQ steps the band kit while it plays (player.c: kit_programs_due, sent at the next dispatch); "Band Drum Kit"; the help's button tables are ten rows now.
- Part 2 SONG LEARN: list footer; empty screens "Please visit our website / to download songs."; the keys play the melody preset (route per key) or the song's melody program; the Start pop-up's section name big.
- Part 3 POTATO CRUSH 127. Part 4 artwork (logo_to_c.py --palette/--prefix/--preview; docs/step-M10.3/splash-logo.png and mode-mascot.png looked at; logo 5,643 B, mascot 2,264 B); splash and mode screen. Part 5 LICENSE, LICENSES/, SPDX lines (81 files), REUSE.toml, NOTICE, the contact comment. Part 6 docs/reference.md, controls.md M10.3, staleness fixes.
- Part 7: release build `--release 0.10.4-m103`, two builds, same sha256 59ea0e6d012cd4715067664b70a9bfd226234ea024f2968dba752cefce3c3234, identity FM-1_46001004, commit b13125b, build/step-M10.3/fm1acc-0.10.4-m10.3.fwsc. docs/step-M10.3-install.md.
- Checks: build with no new warnings; pytest tools/fm1song 298 passed; make_songs.py for all slugs changed no song file. No emulator run, no suite (the plan: no test cycle). Stale test strings updated in m10_test.py and m101_test.py, not run.
Learned / measured: app 523,444 B (62,284 B free; M10.2 66,444 B), RAM .data+.bss 89,152 B; the network was available, so LICENSES/CC-BY-SA-4.0.txt is the real text; `reuse` is not installed (no lint).
Hardware touched: none
Questions for the planning chat: M10.3-01 (the prompt and the older HANDOFF note name the built-in starter library, builtin_test and a trimmed final test run; docs/plan-M10.3.md says none of them are in M10.3 and has only Parts 0-7: I followed the plan; is the library M10.4 now?), and M10.3-06 (the extra REUSE annotations; the comment in __init__.py is a # block because the file has no docstring), M10.3-02 (help tables to ten rows).
Next: STOP. The user installs per docs/step-M10.3-install.md; Claude Code runs only --info / fm1song list and records.

2026-11-15 15:10 — Step M10.4 Part 0 (housekeeping) —
Status: done
Did:
- M10.3 (commits b13125b, a3de01f; 0.10.4-m10.3, FM-1_46001004) recorded as built, superseded by M10.4, never installed (docs/device.md). M10.3-01 is answered by docs/plan-M10.4.md: the built-in starter library, the trimmed test run, the knock-knock comment removed, the kit pop-up back to "Band Kit".
- Created docs/decisions-M10.4.md; committed the planning chat's plan-M10.4.md and HANDOFF note.
Hardware touched: none
Questions for the planning chat: none
Next: Part 1.

2026-11-15 15:25 — Step M10.4 Part 1 (two fixes to M10.3) —
Status: done
Did:
- The knock-knock joke removed from firmware/app/app.h (the contact paragraph stays); the kit pop-up's title is "Band Kit" again (bt.c, tools/m10_test.py, docs/reference.md, controls.md note).
- Build: ok, no new warnings (dev build: app 523,428 B).
Hardware touched: none
Questions for the planning chat: none
Next: Part 2.

2026-11-15 17:10 — Step M10.4 Part 2 (the built-in starter library) —
Status: done
Did:
- tools/builtin_pack.py (gen at every build -> builtin_gen.h; refuses private and unlisted paths; compile route checked identical to `fm1song send`'s), firmware/app/builtin.c/.h (LZ77 + shared dictionary decoder, bounds-checked), library.c (source indices, store wins by slug, lib_file with two 2 KB slots), bt.c (bt_prepare through lib_file), ui.c (uint16_t lists, helpers), player.h stats (builtins, open_src), WIPE text. USB commands and store code unchanged.
- tools/builtin_test.c + builtin_test.sh (ASan + UBSan): all 57 built-ins unpack byte-identical, CRC and metadata equal song_peek, song_open and every level builds; 500,000 corrupt packs in 5 s give errors only (the full 30 s run is Part 5's).
Learned / measured: 57 files 73,336 B raw -> 22,162 B packed + 3,712 B dictionary; image 554,900 B (dev build; ~30.8 KB of the app area free), RAM .data+.bss 89,920 B (8.4 KB free). Decisions M10.4-03.
Hardware touched: none
Questions for the planning chat: M10.4-03 (the dictionary rule; no built-ins when the store's flash is unusable)
Next: Part 3 (docs).

2026-11-15 17:30 — Step M10.4 Part 3 (docs) —
Status: done
Did:
- docs/reference.md: version line "for firmware 0.10.5", a "Built-in songs" section (what a new FM-1 has; sending, deleting, wipe and factory reset; `fm1song list` shows only the store), the empty screens' note, the clean-install note. docs/controls.md: "M10.4" section. No NOTICE / REUSE.toml change (the decoder is ours, no third-party code).
Hardware touched: none
Questions for the planning chat: none
Next: Part 4 (version bump, release build).

2026-11-15 17:50 — Step M10.4 Part 4 (release build) —
Status: done
Did:
- Version 0.10.5-m10.4 (commit ac96f73); `firmware/build.sh --release 0.10.5-m104` twice: the same sha256 7904930c8653a2ff03dbc2d4b977daece88d8a89e5fa21b440a4a2961ebc39b0, identity FM-1_46001005, build/step-M10.4/fm1acc-0.10.5-m10.4.fwsc.
Learned / measured: app 554,916 B, 30,812 B free of the app area (>= 16 KB MUST met), RAM .data+.bss 89,920 B (8,384 B free, >= 4 KB), pack 25,874 B; no new warnings.
Hardware touched: none
Questions for the planning chat: none
Next: Part 5 (the trimmed test run, once).

2026-11-15 19:30 — Step M10.4 Parts 4-6 (build, the trimmed run, install note) —
Status: done (prepared; not installed). STOPPED for the user.
Did:
- Package build/step-M10.4/fm1acc-0.10.5-m10.4.fwsc, `--release 0.10.5-m104`, two builds, the same sha256 769c87bfdf746dcb1aa39571ca40dbf4d58fbcfae66f1cd8a3f278cc3559cc43, identity FM-1_46001005, commit 6adc7ee. App 554,980 B (30,748 B free, MUST >= 16 KB), RAM .data+.bss 89,936 B (8,368 B free), pack 22,162 B + 3,712 B dictionary. The first release build (4ccaea14, commit 801ad75) was tested first; it was replaced because the run found a crash (below).
- The trimmed run (test-runner subagent; times in build/step-M10.4/times.txt). Lane A (laptop): pytest 298 passed; store_test, upreset_test, vsynth_test LEVELS=1 (POTATO level 104 -> 105, no change made), builtin_test (30 s: 2,166,640 corrupt packs, errors only) all pass; make_songs.py for all slugs changed no file (run by the main session: it writes into songs/). Lane B (emulator): m104p1-p5, m5 boot/flash, m10 p2/p3, m101 p6 passed; m5 store, m10p5, m101p3 failed.
- **Found by the run: M10.3's help tables had nine initialisers where ten rows are drawn, so a NULL string crashed every help screen except BACKTRACK's play help (also on M10.3's package, not on M10.2's).** Fixed in ui.c (the three tables get their empty rows), a new check in m104p5 (help of list, play, SETUP, Settings: no crash screen); m5 store-empty was also a stale expectation (the run ended before PLAY). Package rebuilt; only the failed groups re-run on it (m5 store 11/11, m10p5 5/5, m101p3 6/6) plus m104p5: all pass. Not re-run (the fix touches three const tables): the other groups of the first run.
- Screenshots in docs/step-M10.4/ looked at: splash (logo, version lower right), mode screen (mascot, Kick bold twice), BACKTRACK help (ten rows readable), list footer.
- Not run, and why: m51 (store and USB commands unchanged; m101p6 sends all 57 through the same path); m6-m9; m10p1/p4/p6/p7; m10_flash and m101_flash (presets untouched); song_fuzz (parser unchanged; the decoder has builtin_test); every-song play-throughs (pytest's goldens: no song changed).
- docs/step-M10.4-install.md written (install over M10.2; no factory reset; nothing to send).
Learned / measured: `fm1song list` shows only the store (the built-ins are not in it); built-ins play sample-identically to the store's copies in the emulator, CPU the same.
Hardware touched: none
Questions for the planning chat: M10.4-03 (dictionary rule; no built-ins when the store's flash is unusable), M10.4-06 (the crash in M10.3's help tables; M10.3's package was never installed)
Next: STOP. The user installs per docs/step-M10.4-install.md; Claude Code runs only --info / fm1song list and records.

2026-11-15 21:00 — Step M10.4 install (by the user; Claude Code ran only read-only commands) —
Status: done (installed; the user's feedback comes tomorrow)
Did:
- The user installed build/step-M10.4/fm1acc-0.10.5-m10.4.fwsc over M10.2. `fm1song list`/`delete` answered with identity FM-1_46001005, so 0.10.5-m10.4 is running.
- The user ran `tools/fm1song.sh delete oh-susanna` (a store write): "oh-susanna: deleted"; Oh! Susanna stayed in SONG LEARN's list (the built-in copy), as designed.
- The user ran `tools/fm1song.sh wipe --yes` (a store write; the first `wipe` without --yes only explained). Claude Code then ran `fm1song list` (read-only): the first try found no FM-1 on USB (the unit had not restarted yet), the second answered: "0 song(s); 552 of 552 blocks free (512 bytes each; longest run 69 sectors); reads format 1.0..1.3 and 2.0..2.2". The unit is now in the state of a new user's: empty store, built-in library only.
Learned / measured: store area 552 blocks, all free after the wipe; `fm1song list` shows only the store, as documented.
Hardware touched: WRITE (by the user): firmware install, one song delete, store wipe. Claude Code: read-only (`list`).
Questions for the planning chat: none yet; the user's first-use notes on the built-in lists follow tomorrow.
Next: the user's feedback on the new-user state (SONG LEARN 15 songs, BACKTRACK 42, help screens, playing); then a later milestone.

2026-11-17 19:55 — Publishing prep (A2-A6 of the vault's Publishing Guide; not a milestone step; by the planning chat with the user) —
Status: partial (the public repo is not created or pushed yet)
Did:
- Committed `import/test/` in .gitignore (copyrighted test MIDI), the redaction of the USB serial in docs/device.md and docs/archive/LOG-before-M5.md, and the contact line in firmware/app/app.h (contact: websiteInfo@KickSideSideKick.com).
- **Rewrote the whole git history** (git filter-branch): author and committer email of all 140 commits is now the GitHub noreply address; the USB serial is replaced by `<redacted>` in every commit (it was also in docs/LOG.md). **Every commit hash changed**: the hashes quoted in this LOG and in docs/decisions-*.md and docs/step-*.md (for example M10.4's `6adc7ee`, now `c0b905f`) are from before the rewrite. A copy of the old history is in `.history-backup-2026-11-17.git` (git-ignored, never to be pushed).
- Added README.md, CONTRIBUTING.md, CODE_OF_CONDUCT.md, TRADEMARKS.md and .github/ISSUE_TEMPLATE/ (bug report, song request, config).
Learned / measured: the rewritten history is 39 MB; the build does not need to change. Whether a rebuild from the rewritten tree gives the same sha256 as the tested package (769c87bf...cc43) is NOT yet checked (Publishing Guide B6).
Hardware touched: none
Questions for the planning chat: none
Next: the user creates the GitHub repo and pushes; then rebuild, compare the checksum, test the release file on the FM-1, and submit to The Firmware Hub (Publishing Guide, Part B).

2026-11-17 21:00 — Publishing prep: identity change FM-1_46 -> FM-1_58 (by the planning chat with the user; not built, not run, not installed) —
Status: partial (edits made, uncommitted until the user commits; nothing built or tested yet)
Did:
- thefirmwarehub.com's "Is my identity free?" check reported FM-1_46001005 as "inside the range of FIZZ" (FIZZ by Quixotic7 is FM-1_46001300 and uses FM-1_46 + its version digits). FM-1_58 + 6 digits was free across the whole range on that day (FM-1_61 is not: MNM-1 uses FM-1_61000100).
- Changed: firmware/app/fm1.toml id_prefix "FM-1_58"; tools/fm1song/device.py OURS "FM-1_58" (the gate that decides which firmware gets songs: it must never be a prefix another firmware uses); firmware/app/app.h FW_VERSION "0.10.6-m10.4" and a comment; docs/reference.md and the bug report form's examples. The next release is 0.10.6 = FM-1_58001006.
- The GitHub release v0.10.5 (FM-1_46001005, sha256 769c87bf...cc43) is superseded.
Learned / measured: identities are FM-1_ + 3 to 8 digits, so with our 6 version digits the prefix can only have 2 digits. The Hub's FAQ allows the same asset name and number every release, or a version-based number, as long as the front part is ours.
Hardware touched: none
Questions for the planning chat: none
Next: build firmware/build.sh --release 0.10.6-m104; run it in the emulator (CLAUDE.md) including m2_test (the song gate) and pytest; then the user tests the release file on the FM-1 and installs it over FM-1_46001005 (the laptop song tool refuses the old identity until then).

2026-11-23 08:55 — Step H.3 (identity FM-1_84, version 0.10.7) —
Status: partial (edits made, uncommitted; nothing built, tested or installed yet)
Did:
- Sven (the Hub) wrote back on 2026-11-23: GIO-1 counts its versions the same way (58 + version; its 0.3.1 is FM-1_58000301), so our FM-1_58001006 clashes for real; GIO-1 was there first and is live. He gave us FM-1_84 ("nobody uses it"): 0.10.7 = FM-1_84001007. After the release the user presses "check again" on the status page.
- Changed: firmware/app/fm1.toml id_prefix "FM-1_84" (history comment); firmware/app/app.h FW_VERSION "0.10.7-m10.4" and the identity comment; tools/fm1song/device.py OURS "FM-1_84" plus LEGACY = ("FM-1_58001006",) matched in full (never by the FM-1_58 prefix, which is GIO-1's range) and is_ours(); .github/ISSUE_TEMPLATE/bug_report.yml and docs/reference.md (0.10.7, FM-1_84001007).
- Untouched on purpose: the flash store map (APP_STORE_MAP), the song format, the USB names, fmhub.json.
Learned / measured: the only places that test the identity are device.py (the song gate) and the website's ks-midi.js (OURS); no test file names FM-1_58. docs/step-M10.4/*.png show as modified (regenerated by earlier emulator runs); not part of this change.
Hardware touched: none
Questions for the planning chat: none
Next: the user builds firmware/build.sh --release 0.10.7-m104 (twice, same sha256), runs song-test, m2_test, m104_test in the emulator, then installs the release file on the FM-1 over FM-1_58001006 and checks songs/presets with tools/fm1song.sh list before and after; then tag v0.10.7 and publish; then the website (ks-midi.js accepts FM-1_84 and the exact old identity; cache fix; 0.10.7 pages) and Check again on the Hub.

2026-11-23 09:20 — Step H.3 (build preview) —
Status: partial
Did:
- Built a preview in a scratch copy (outside the repo, because deleting is blocked in the connected folder): PYTHON=python3 firmware/build.sh --release 0.10.7-m104 -> fm1acc-0.10.7-m104.fwsc, identity FM-1_84001007, 611527 B. Twice, the same sha256 ba70e1c02e276ecc1673330899200a38b5d688d0cffabaec88be9c374151dfad (Python 3.10.12, system Pillow/fontTools).
Learned / measured: pytest, mido and Python 3.12 are not available in that environment (tools/m10_test.py has a 3.12 f-string), so song-test, m2_test and m104_test were NOT run. The user's own build (.venv, Python 3.12) must give the same sha256 or the difference must be explained before publishing.
Hardware touched: none
Questions for the planning chat: none
Next: the user runs the build and the tests in .venv, compares the sha256, installs on the FM-1, checks songs before and after, tags v0.10.7.

2026-11-23 09:35 — Step H.3 (tests for 0.10.7 / FM-1_84)
Status: partial (tests done; release build, install and tag are the user's)
Did:
- User ran tools/song-test (298 passed) and tools/m104_test.py on the rebuilt dev package (firmware/app/build/fm1acc.fwsc, identity FM-1_8400, 611,527 B): ALL PASS, parts 1-5 (sha256 00b10bdc83cf7996899504e26f774c77bc1cfaa59fd31b16829b40a752b261c3).
- First m104 failures came from a stale dev package (identity FM-1_5800, 2026-11-18) that the new song gate refuses; rebuilding it fixed them.
- tools/m2_test.py (test_store, recs[0] IndexError) is an obsolete M2 test: it parses "FM1R" records, but the store has written "FM2R" since M5. Known stale since M10.2 (docs/decisions-M10.2.md, M10.3). Not caused by this change.
- Scratch emulator run (all 15 songs/ folders sent to the dev package through the gate): all stored, 15 songs, 506 blocks free; the flash holds FM2R heads.
Learned / measured: m2_test and m4_test are not part of the regression set; m104_test is the current one. --release builds do not refresh fm1acc.fwsc.
Hardware touched: none
Questions for the planning chat: should m2_test.py / m4_test.py be retired or updated to FM2R?
Next: user builds the release .fwsc, compares its sha256 with ba70e1c02e27...dfad, runs tools/fm1song.sh list, installs, lists again, commits and tags v0.10.7.

2026-11-23 09:40 — Step H.3 (install of 0.10.7 on the unit)
Status: done
Did:
- Release build (firmware/build.sh --release 0.10.7-m104) by the user: sha256 ba70e1c02e276ecc1673330899200a38b5d688d0cffabaec88be9c374151dfad, identity FM-1_84001007, 611,527 B; identical to the scratch build.
- User installed it over 0.10.6 with bsp/tools/fm1_install.py (the path is firmware/vendor/fm1-base/bsp/tools/, not .../tools/).
Learned / measured: before: FM-1_58001006, 3 songs (let-it-be, creep, the-beatles-yesterday), 472/552 blocks free. After: FM-1_84001007 [running], same 3 songs, 472/552 free: the store survived the identity change. fm1song's gate accepted the old unit by its exact identity.
Hardware touched: WRITE (firmware install, by the user)
Questions for the planning chat: none
Next: commit, tag v0.10.7, GitHub release; website update; Hub "check again".

2026-11-30 09:10 — Step M11 Part 0 (restore point, baseline, audit) —
Status: partial (the pre-m11 tag is local only: the push needs the user's GitHub login)
Did:
- Discarded the three re-rendered docs/step-M10.4 PNGs; committed plan-M11.md and the HANDOFF note (3519426).
- main = origin/main = v0.10.7 = f47d6a38ca34cf8decfe4c7f1900c65b4493d3f0. Created annotated tag pre-m11 on it. `git push origin pre-m11` failed: no GitHub credentials here ("could not read Username").
- Baseline dev build: 554,964 B image, 30,764 B app space free, RAM 89,936 B (8,368 B free). Saved as build/step-M11/baseline-0.10.7-dev.fwsc (sha256 00b10bdc83cf7996899504e26f774c77bc1cfaa59fd31b16829b40a752b261c3).
- Flash timeout audit (read-only): sector erase 500 ms, page program 10 ms (fm1_flash.h); ChoralRoot has 2 s / 50 ms. Details and a recommendation in docs/decisions-M11.md M11-02. No flash code changed.
Learned / measured: rollback package = the user's release fm1acc-0.10.7-m10.4.fwsc, sha256 ba70e1c0...dfad (LOG 2026-11-23).
Hardware touched: none
Questions for the planning chat: raise the flash waits to 2 s / 50 ms later? (M11-02)
Next: Part 1 (SYNTH fixes and bells).

2026-11-30 14:30 — Step M11 (SYNTH bells, THEORY; try-it build 0.11.0-m11) —
Status: done (not installed; nothing pushed: no credentials, and a push was blocked)
Did:
- Part 1 SYNTH: chorus fix, LFO + GLIDE page (record bytes 51..54, version 1), MORPH + VARY, SCALE lock, HOLD, help rows; steal click measured (x1.5 at most, no change). Part 2 THEORY: lesson.c/h, theory.c, three lessons, WAIT step; bt.c untouched. Part 3 docs. Part 4 release build twice: sha256 b5245acb7170566e25ad98a004340b4066f88b731b4af85f48c6419ff94be8d8, FM-1_84001100. Part 5 trimmed run, all pass (two of my own test expectations fixed first). Part 6 docs/step-M11-install.md.
Learned / measured: app 568,916 B, 16,812 B free (MUST 16,384; M10.4 30,748); RAM 7,808 B free; CPU SYNTH 8 voices all FX 31 % (unchanged) / with LFO + glide 36 %, THEORY 28 %. Flash waits (500 ms erase, 10 ms page) vs ChoralRoot's 2 s / 50 ms: no change. Rollback package build/step-M11/rollback/fm1acc-0.10.7-m104.fwsc (sha ba70e1c0...dfad). Older tests picking SYNTH by e0:2 changed to e0:3; only m10p7 re-run. Not run: m51, m6-m9, song play-throughs, song_fuzz.
Hardware touched: none
Questions for the planning chat: raise the flash waits? (M11-02); which lesson topics next; the vault's help-overlap note (M11-07); the app-space margin is only 428 B above the MUST.
Next: the user pushes (git push origin main; git push origin pre-m11), installs per docs/step-M11-install.md and tries it.

2026-11-30 22:30 — Step M12 (THEORY PLAYGROUND; try-it build 0.12.0-m12) —
Status: done (not installed; nothing pushed: no credentials)
Did:
- Part 0: committed plan and HANDOFF note, tag pre-m12 (b07d70f, local only; push failed: no credentials). Part 1: M11's THEORY removed (lesson.c/h, theory.c, lesson_test). Parts 2-3: playground.c (list, nugget frame, celebration with mascot, fireworks, key sweep; BASS, SAD, GAP), playground.h (pure logic), player.c hooks (mood remap at a bar line, stop-time gaps, note-on log; off by default), tools/playground_test.c, tools/m12_test.py. Part 4: docs, release build twice. Part 5: one final run via test-runner, all pass. Part 6: docs/step-M12-install.md. Judgment calls: docs/decisions-M12.md (M12-01..10).
Learned / measured:
- Dev baseline 568,900 B image (16,828 B free), RAM 90,496 B. After Part 1: 561,556 B (7,344 B freed). Release: image 569,252 B = 16,476 B free (MUST 16,384), RAM 91,072 B = 7,232 B free, CPU 20-24 %. Package build/step-M12/fm1acc-0.12.0-m12.fwsc, sha256 dad51f28...7b83f, FM-1_84001200.
- Budget needed code trimming (help = the HOOK screen again, draw_legend for the controls bar, noinline screen functions); no drop-order item dropped.
- Not run, and why: m51, m5-m10 full suites, every-song play-throughs: no store, song or USB change. The audio of SONG LEARN (Four Chord Tune) and BACKTRACK (No. 20 SHUFFLE) is sample-identical to 0.11.0.
- The test run regenerated docs/step-M10.4/list-footer.png; I restored it.
Hardware touched: none
Questions for the planning chat: which nugget ideas next; is the 92 B app-space margin acceptable for the next milestone (it is a MUST of 16,384 B).
Next: the user pushes, installs per docs/step-M12-install.md and tries it.

2026-11-30 23:50 — Step M13 (COMPING LAB; try-it build 0.13.0-m13) —
Status: done (not installed; nothing pushed: no credentials)
Did:
- Part 0: committed plan and HANDOFF note (4ccad3d), tag pre-m13 on d6a9dec (local only: push failed, no credentials). Part 1: tools/comp_patterns.txt/.py -> comp_patterns.h and fm1song/comp_patterns_data.py; gen.c song_comp_use, letters S and 7; tools/comp_test.c/.sh. Part 2: comping.c, THEORY PLAYGROUND's fourth item, hooks in bt.c / playground.c / ui.c. Part 3: docs. Part 4: tools/m13_test.py, run once via test-runner: ALL PASS; comp_test 365,362 checks, 0 failures. Part 5: docs/step-M13-install.md. Judgment calls: docs/decisions-M13.md (M13-01..13).
Learned / measured: release image 575,412 B = 10,316 B app space free (MUST 10,240; was 16,476), RAM 91,488 B = 6,816 B free, CPU worst 25 % (limit 60 %). Package build/step-M13/fm1acc-0.13.0-m13.fwsc, sha256 2f57cc2d...84e0 in two builds, FM-1_84001300. The full build needed cuts: WHAT lines, ALBERTI, STRIDE (the plan's order), then key lights, chord numerals, BLUES line label. Pattern / level / key land at the next bar, the progression at a phrase.
Not run, and why: regression suites (D079); m12_test is stale (list has 4 items); the audio was not listened to (BOOGIE-WOOGIE's guard over MINOR / JAZZ is a by-hand item); the plan's ALBERTI "no drums" pop-up test (pattern dropped).
Hardware touched: none
Questions for the planning chat: bring back the dropped pieces (needs ~1.3 KB, i.e. a 16 KB budget again or other savings)? Raise the margin (76 B)?
Next: the user pushes, installs per docs/step-M13-install.md and tries it.

2026-12-01 23:30 — Step M14 (making room; the user's M13 notes; try-it build 0.14.0-m14) —
Status: done (not installed; nothing pushed: no credentials)
Did:
- Part 0: committed plan and HANDOFF note (bd56131), tag pre-m14 on 7e7663f (local only: push failed, no credentials). Part 1: unity build at -Oz, song / store / upreset / builtin / gen into it, -fdata-sections for the o2 units: 575,412 -> 549,096 B before any feature; tools/texts.txt + texts.py (25 long texts packed), tools/m14_measure.py.
- Part 2: mode screen (PARKER on the keys, "4 nuggets", SIMPLE SYNTH), About page (version off the lists), PRESETS / K4 swap in SONG LEARN and BACKTRACK, names-only progressions, "will start at the next phrase / bar" always (cause of the K2 gap found), modal labels and scales, one control map, calmer celebration. Part 3: LFO FILTER fixed (+-4 octaves, centre kept in range; vsynth_test case), waveform box on SCL (scale lock removed), five presets (31-35). Parts 4-7: list with groups, info windows, welcome screens (tools/texts.txt), BASS LAB (8 bass styles: a BASS section in comp_patterns.txt, letters P and D), CALL & RESPONSE (harmonica call, 36 bars, ending, celebration), MAKE IT SAD (any song, major <-> minor), COMPING LAB updates. Part 8: all five M13 drops restored. Part 9: docs (reference, controls, README, decisions-M14, step-M14-install), release build twice (same sha256), tests.
Learned / measured:
- Release image 561,944 B = **23,784 B app space free** (MUST 10,240; baseline 10,316), RAM 92,604 B = 5,700 B free, CPU worst SYNTH 36 %, BACKTRACK ELECTRO 53 %, BASS LAB / CALL / COMPING LAB BUSY 21-22 %, bt_prepare 72 -> 96 ms. Package build/step-M14/fm1acc-0.14.0-m14.fwsc, sha256 228bdfd1...e5b7, FM-1_84001400.
- Part 1 savings: -Oz 11,752 B, song/store/upreset/builtin 5,120, gen.c 5,552, -fdata-sections 3,892 (RAM -272). Reverted: EAS non-render units in the unity (RAM overflow 12,788 B). Parts 2-8 cost +12,848 B on top.
- LFO on FILTER before: smallest effect x1.02 (ten presets under x1.6); after x1.12 (CHROME ARP, a sound the filter barely changes) and every other x1.56+. FW_VERSION in app.h had stayed 0.12.0-m12 through M13 (fixed: 0.14.0-m14).
- Tests: texts_test, comp_test (814,028 checks, 0 failures), playground_test, vsynth_test ALL PASS; m14_test.py once on the final package via the test-runner: ALL PASS (227 s).
- Dropped: nothing from the plan's drop order. Departures: the C&R ending is one bar (the file's), VIBRA FLUTE (12-char name), bass letter D unused, MAKE IT SAD has no goal, presets not voiced by ear.
Hardware touched: none
Questions for the planning chat: the 1-bar ending (or a 2-bar one needs a backtrack file change); should MAKE IT SAD get a goal back; the other modal-ish progressions (12 CLASSIC ROCK, 13 HEROIC, 14 BITTERSWEET, 17 ANDALUSIAN) in decisions-M14 M14-11; the website guides need the PRESETS / K4 swap and the renamed modes.
Next: the user pushes, installs per docs/step-M14-install.md and tries it.

2026-12-02 00:01 — Step M15 (the user's M14 notes; try-it build 0.15.0-m15) —
Status: done (not installed; nothing pushed: no credentials)
Did:
- Part 0: plan and HANDOFF committed (e2e9f67), tag pre-m15 on ff654e6 (local; push failed). Parts 1-7: splash light show, welcome fonts, Great job, key names, silent knobs; THEORY lights from the player's sounding notes; ARP SYNC, LFO SYNC, 7 visualizer views, drum fills and ending; BASS LAB PASSING NOTES / SMOOTH LINE / boogie fix / 50S; COMPING LAB PARTS instant; CALL chord name; MAKE IT SAD K2 toggle and 8 songs; Oh! Susanna 110 BPM. Part 8: docs, tools/m15_test.py, release build, install note. Judgment calls: docs/decisions-M15.md (M15-01..08).
Learned / measured: release image 567,624 B = 18,104 B app space free (MUST 10,240), RAM 93,116 B = 5,188 B free (new RAM 512 B), CPU worst 36 % (SYNTH). Package build/step-M15/fm1acc-0.15.0-m15.fwsc sha256 50e91d2b...ad3b, FM-1_84001500. m15_test once: 39 PASS, 1 FAIL (a wrong K2 count in the test, fixed, not re-run). A label fix (V squares) came after the run.
Nothing dropped from the drop order.
Hardware touched: none
Questions for the planning chat: the fills and endings are drafts; the V rule at chord level instead of note level (M15-07); the website's Oh! Susanna and the previews are at the old tempo.
Next: the user pushes, installs per docs/step-M15-install.md (re-send Oh! Susanna) and tries it.

2026-12-02 13:21 — Step M16 (making room; the user's M15 notes; THE CIRCLE OF FIFTHS, THE MAJOR/MINOR GAME; try-it build 0.16.0) —
Status: done (not installed; push: see below)
Did:
- Part 0: plan and HANDOFF committed (1b843a4), tag pre-m16 on 98e4525. Part 1: COLD (minsize) in the audio units, band styles and drum patterns packed (verified equal), texts byte-pair coded, help screens packed. Part 2: one random source (.noinit RAM, timer, MASTER pot), 9 splash shows, "Press PLAY to continue" / "PLAY resume", banners 3 px shorter, BASS LAB's octave fit and bass register, lights bridged over folds, a new fuzz. Part 3: MAKE IT SAD at once, 12 C&R riffs + E-SITAR, COMPING LAB split lights, BASS LAB welcome on two pages, root label gone. Part 4: SIMPLE SYNTH views and drum strip. Parts 5-6: the two nuggets (firmware/app/fifths.c). Part 7: reference.md, controls.md, version 0.16.0. Part 8: tools/rnd_test.c, tools/m16_test.py, release build twice, install note. Judgment calls: docs/decisions-M16.md (M16-01..22).
- Found and fixed during the build: an exception on opening BASS LAB (the new octave fit asked the player before it had the song).
Learned / measured:
- Release image 573,356 B = 12,372 B app space free (MUST 10,240), Part 1 saved 5,968 B; RAM .data+.bss 93,420 B = 4,884 B free (new RAM 304 B); CPU 37 % (SYNTH worst), 23 % (CIRCLE). Package build/step-M16/fm1acc-0.16.0.fwsc sha256 7078a9688363111f455df1efe070a26820ef91b92d528d7faf2b0fca4a686ee0 (two builds), FM-1_84001600.
- Host tests pass (texts, comp, playground, rnd, vsynth). m16_test via the test-runner: first run broke on a test bug (a note below the keyboard), no report; fixed and run once more: 46 PASS, 0 FAIL. Its 0.15.0 fuzz column was vacuous (flash image); measured separately: EDS / POTATO spikes about 20 dB lower, E-GUITAR rms -4.7 dB.
- The emulator boots the app a flash image holds: comparing an old package needs a flash image made by that package (earlier test scripts that pass pkg= with a new package's flash would have the same fault).
- The emulator is deterministic (same splash seed every boot).
- Dropped: nothing from the drop order.
Hardware touched: none
Questions for the planning chat: E-GUITAR's loudness after the new fuzz; which "R" was meant on BASS LAB's LISTEN screen (we removed the root label); BASS LAB's bass register now moves with the key (OK by ear?).
Next: the user pushes, installs per docs/step-M16-install.md and tries it.

2026-12-02 18:30 — Step M17 (songs install from any mode; the user's M16 notes; Part 4b splash; try-it build 0.17.0) —
Status: done (not installed; push: see below)
Did:
- Part 0: plan and HANDOFF committed (ca01d05), tag pre-m17 on adcb5ec. Part 1: SEND / DELETE / WIPE / FACTORY leave the running mode first ("Receiving songs..."), then the mode screen; store.c and the USB bytes untouched. Part 2: struck / held lights, re-press gap, BOTH full bright, drums out of the visualizer, DRUM STRIP setting. Part 3: the game's six levels, Incorrect screen, no repeats, 5 in a row. Part 4: THE CIRCLE OF FIFTHS in four chapters with its own small band. Part 4b (added mid-run by the planning chat): five splash shows, new SPARKLE. Part 5: docs, host tests, tools/m17_test.py, release build twice, docs/step-M17-install.md. Judgment calls: docs/decisions-M17.md (M17-01..18).
- Removed dead code to fit: M12's stop-time gaps and M16's player_halt_at (player.c). New emulator patch tools/patches/fm1-emu-usb-host-at.patch (FM1_USB_HOST_AT).
Learned / measured:
- Release image 577,496 B = 8,232 B app space free (MUST 8,192: only 40 B over), RAM 93,568 B = 4,736 B free (new 148 B), CPU worst 37 % (SYNTH). Package build/step-M17/fm1acc-0.17.0.fwsc sha256 a1542971be7e834fcfacef4770722ac49f388dc886d8001620b0a5c7f391e8dc (two builds), FM-1_84001700.
- m17_test via the test-runner, three runs: 56/13 (test faults), 69/0, then 69/0 on the final package after two display fixes found in the screenshots. Host tests pass.
- THEORY's key lights were never run 100 ms ahead (the plan says they were); the re-press gap ends at the heard attack. SONG LEARN has no one-frame blink.
- Nothing dropped from the drop order.
Hardware touched: none
Questions for the planning chat: room for the next build (40 B margin): raise the floor question or a savings milestone first? The circle's own band (no backtracks) and its drums being on by default: OK?
Next: the user pushes if needed, installs per docs/step-M17-install.md and tries it.

2026-12-03 15:30 — Step M18 (room made: the backtracks generated; the user's M17 notes; try-it build 0.18.0) —
Status: done (not installed; push: failed, no credentials)
Did:
- Part 0: plan and HANDOFF committed (cc07161), tag pre-m18 on 5c654ee. Part 1: firmware/app/btgen.c + tools/bt_pack.py: the 42 built-in backtracks generated on the FM-1; tools/btgen_test (run by every build). Part 2: unused knob turns dropped, welcome screens go on with PLAY only, SYNTH octave lights, grid count, mode texts. Part 3: THE MAJOR/MINOR GAME (OCT- / OCT+, K1, eight levels, root line, named Good job). Part 4: THE CIRCLE OF FIFTHS (2 beats, voice leading, K2 skip, new RELATIVE MINOR, staff, one lit octave). Part 5: BASS LAB / COMPING LAB open stopped, banner, boogie by chord quality, hit lights. Part 6: CALL & RESPONSE, MAKE IT SAD, the Good job chime. Part 7: docs, tools/m18_test.py, release build twice, docs/step-M18-install.md. Judgment calls: docs/decisions-M18.md (M18-01..27).
- Found by the smoke run and fixed: the first knob drain lost turns that arrived during a frame; the encoders are now read once at the start of each frame.
Learned / measured:
- Part 1: image 577,496 -> 563,608 (generator, old dictionary) -> 561,400 B (dictionary from the 15 songs): net gain 16,096 B; all 42 byte-identical; generator about 3.1 KB + table 868 B; new RAM 128 B.
- Release image 565,848 B = 19,880 B app space free (MUST >= 12,288), RAM 93,784 B = 4,520 B free (new 216 B), CPU worst 37 % (SYNTH). Package build/step-M18/fm1acc-0.18.0.fwsc sha256 f4288ed868403c790c2306c40cee5f89c65cfa7bf06ca393f610a39970a8da12 (two builds), FM-1_84001800.
- Host: btgen_test, playground_test, comp_test, texts_test pass (builtin_test once after Part 1).
- m18_test via the test-runner: run 1 20/33 (the knob bug + a test fault); run 2 on the final package 63 PASS / 3 FAIL, all three test faults, confirmed from the saved screens and audio and one blank-chip run; the corrected test not run again.
- Emulator: key judged 2 ms after the press; output delay not cleanly measurable; HIT_OFFSET_MS 15 is an estimate.
- Nothing dropped from the drop order. Not run: regression suites, vsynth_test, rnd_test, pytest, listening.
Hardware touched: none
Questions for the planning chat: is 15 ms right for HIT_OFFSET_MS (the user's ear on the unit)? A knob turned during the splash is now discarded: OK? Boogie level 3 keeps its lead-in note: OK?
Next: the user pushes (git push origin main && git push origin pre-m18), installs per docs/step-M18-install.md and tries it.

2026-12-04 08:39 — Step 1.0.1 —
Status: partial (superseded by 1.0.2; no rc tag, no 1.0.1 install note)
Did:
- Plan and HANDOFF committed, tag pre-1.0.1 on ec41501. Part 1 (the circle of fifths) and Part 2 (version 1.0.1, out of beta). Part 3: the full suite plus a 0.18.0 baseline and the new tools/rc_test.py. Part 4: docs/audit-1.0.1.md, small fixes R-12..R-16, US spelling (commit 3ebab28).
Learned / measured:
- Host tests and an 11 min song fuzz pass. Old emulator suites: about 200 stale failures, the same as on 0.18.0 apart from 6 expected ones (the circle changes); five older suites crash part-way. rc_test: 30 min soak with no stack or pool growth, CPU worst 38 %. docs/test-report-1.0.1.md (classification not completed).
Hardware touched: none
Questions for the planning chat: R-02 (the plan's "RELATIVE +1" example contradicts its rule; the rule was built).
Next: 1.0.2.

2026-12-04 08:39 — Step 1.0.2 —
Status: done (not installed; not pushed)
Did:
- The user's choices from the audit: A3 REC removed, A5 every nugget opens stopped, A6 chord spelling, A8 tab / roll labels, A9 names, A10 wording, A11 circle pop-ups. A2, A4, A7, A12-A16 and the test debt in docs/backlog.md. Decisions docs/decisions-1.0.2.md; install note docs/step-1.0.2-install.md; tag pre-1.0.2 on 3ebab28.
Learned / measured:
- Image 566,504 B (19,224 free), RAM free 4,568 B. Package build/1.0.2/fm1acc-1.0.2.fwsc sha256 a9bfbac194f88c4e9a47586ba69d7ba56d2e3e70a9e0f4f69cbf60b428a0fb32 (two builds), FM-1_84010002.
- Smoke only, as asked: tools/m102_test.py all pass; rc_test boot, settings, update / rollback all pass; playground_test, texts_test pass. Full suite and CPU not run on 1.0.2.
- With REC gone there is no tempo control in the zooming views (EDIT to another view).
Hardware touched: none
Questions for the planning chat: is losing tempo control in the scrolling / staff views acceptable?
Next: the user installs per docs/step-1.0.2-install.md and tries it.

2026-12-04 10:58 — Step 1.0.2 CHANGELOG —
Status: done (the file is committed; the fact check found claims to correct, listed below; the text was not changed)
Did:
* Wrote CHANGELOG.md: README.md's two SPDX comment lines, then the approved text, copied byte for byte from the prompt.
* Licence: `reuse` is not installed; the file carries its own SPDX header, so REUSE.toml needs no entry (unchanged).
* Committed CHANGELOG.md only (8670627, signed off). Nothing pushed, tagged or released. This LOG entry is not committed.
Learned / measured (fact check against the code, docs and tags; nothing run in the emulator for this step):
* Confirmed: the six nuggets and their names; ten BASS LAB styles; 12 CALL & RESPONSE riffs; MAKE IT SAD's eight songs;
  COMPING LAB's parts BOTH / HARMONY / BASS and levels SIMPLE / MEDIUM / BUSY; the game's eight levels; the circle's four
  chapters and 24 keys on ALGORITHM; LFO SYNC 1 BAR to 1/16; ARP OFF / SYNC / FREE; the six views; the DRUM STRIP setting;
  HOLD; PRESETS = melody sound and K4 = key (swapped since 0.10.7); the About page (new); REC's pop-up in SONG LEARN,
  BACKTRACK, SIMPLE SYNTH and the nuggets; the 42 backtracks made on the FM-1, byte for byte the same (M18's host check).
* Presets: 30 at v0.10.7, 35 now: exactly five new (WOBBLE BASS, VIBRA FLUTE, SIREN LEAD, PULSE PAD, PORTA BASS).
* Oh! Susanna: 125 BPM at v0.10.7, 110 now; a stored copy wins over the built-in one.
* Releases (GitHub's public API, read only): v0.10.6 was public, marked pre-release, published 2026-11-18 02:42 UTC
  (11-17 local), 57 built-ins (15 + 42). v0.10.7 published 2026-11-23 14:48 UTC; its tag's commit is 2026-11-23. No 1.0.x
  release or tag exists.
Hardware touched: none
Questions for the planning chat: please decide on these in CHANGELOG.md.
* WRONG: "A new fourth item on the mode screen": there are four items, and THEORY PLAYGROUND is the THIRD (SONG LEARN,
  BACKTRACK, THEORY PLAYGROUND, SIMPLE SYNTH).
* WRONG: "You no longer need to be on the mode screen when you send or delete a song." From v0.10.7's source (not run):
  it refused a send only while its synth ran (SIMPLE SYNTH, BACKTRACK); SONG LEARN took sends. The mode-screen refusal
  came with the unreleased M14. Suggested: "You can now send or delete songs from SIMPLE SYNTH and BACKTRACK too."
  (docs/reference.md's "0.16.0 and older refuse ... on the mode screen" is likewise not true of 0.10.7.)
* WRONG: the power-on light show "differs from one power-on to the next": it is one of five at random, so it can repeat.
* NOT SUPPORTED: "Knob turns are no longer lost while a screen is busy." The recorded change (M18-04) is that turns a
  screen does not use are now thrown away instead of reaching the next screen. The lost-turn bug (M18-23) was only in a
  development build.
* MISLEADING: under "Everywhere", the "Great job!" ending, the chime and the "Press PLAY to continue" welcome screens
  exist only in THEORY PLAYGROUND (0.10.7 had no welcome screens, so "clearer" compares with nothing public).
* MISLEADING: "the knob pop-ups sit over the new screen" was changed only in THE CIRCLE OF FIFTHS. That, and both items
  under "Fixed", repair a nugget that no public version had.
* PRECISION: BASS LAB's green / red lights are squares on the screen, in YOUR TURN only. "You can switch it off in the
  settings" is true of the drum strip; the visualizer box is switched off with SCL. The REC box reads "NOT IMPLEMENTED",
  does not appear on the mode screen, and not with Pop-ups OFF.
* UNVERIFIED: "Your songs, saved presets and settings stay" from 0.10.7: the 1.0.2 emulator update check started from
  0.18.0, not 0.10.7.
* UNVERIFIED: "Tested on one real FM-1": the last version recorded as used on the unit is 0.18.0; neither 1.0.1 nor 1.0.2
  is recorded as installed.
* UNVERIFIABLE from the repo: "First version listed on The Firmware Hub"; the Hub's "Back to official V15" button (README
  says it too). "Every release is on the GitHub Releases page" becomes true for 1.0.2 only once it is released.
Next: README, fmhub.json and card image, the repo clean-up items, the release folder.

2026-12-04 11:00 — Step 1.0.2 CHANGELOG, corrections drafted —
Status: done (a draft only; CHANGELOG.md is unchanged)
Did:
* At the user's request, drafted corrections for the fact check's WRONG, NOT SUPPORTED, MISLEADING and PRECISION items, in
  a copy outside the repo (the session's scratchpad: CHANGELOG-draft.md). The "Fixed" section is dropped in the draft (both
  items concern a nugget no public version had).
Learned / measured:
* From v0.10.7's source: its SYNTH settings screen did not read K1-K4 or PRESETS, so those turns reached the next screen;
  the draft's knob line describes that fix. "Great job!" with fireworks ends CALL & RESPONSE; the game says "Good job!".
Hardware touched: none
Questions for the planning chat: approve the draft's wording; the UNVERIFIED lines above (upgrade from 0.10.7, tested on a
real FM-1, The Firmware Hub) are left as they were.
Next: the user's approval, then replace CHANGELOG.md; then README, fmhub.json and card image, clean-up, release folder.

2026-12-04 11:00 — Step 1.0.2 CHANGELOG, corrections applied —
Status: done
Did:
* The user approved the draft ("Apply and commit"): CHANGELOG.md replaced with it and committed alone (32aae40, signed
  off). Nothing pushed, tagged or released. docs/LOG.md's CHANGELOG entries are not committed.
Learned / measured:
* none new
Hardware touched: none
Questions for the planning chat: CHANGELOG.md now differs from the text approved on 2026-12-04 (the corrections listed in
the entries above). Still unverified in it: songs, presets and settings staying on an upgrade from 0.10.7 to 1.0.2; 1.0.2
tested on a real FM-1; the two statements about The Firmware Hub.
Next: README, fmhub.json and card image, the repo clean-up items, the release folder.

2026-12-04 11:01 — Step 1.0.2 hardware test (the user's report) —
Status: done
Did:
* Recorded the user's statement: "I did test on a real machine", in answer to the open point that 1.0.2 was not recorded
  as tested on a real FM-1.
Learned / measured:
* CHANGELOG.md's "Tested on one real FM-1" is confirmed by the user. No details given (date, what was tried).
Hardware touched: none by Claude Code (the user's own test)
Questions for the planning chat: still unverified in CHANGELOG.md: songs, presets and settings staying on an upgrade from
0.10.7 (unless the user's test covered it); the two statements about The Firmware Hub.
Next: README, fmhub.json and card image, the repo clean-up items, the release folder.

2026-12-04 11:09 — Step 1.0.2 release prep —
Status: done (nothing pushed, tagged or released)
Did:
* HANDOFF read: no conflict. Commits, all signed off: f1b524a (LOG: CHANGELOG steps), 171ea24 (README for 1.0.2),
  108c1bc (fmhub.json and card), 8600b4b (fm1.toml: licence GPL-3.0-or-later); then this entry.
* README: 1.0.2 intro, "What's new" with a link to CHANGELOG.md, the six nuggets, SIMPLE SYNTH, sending from any mode,
  "Upgrading from 0.10.7", The Firmware Hub's KickSide page, the browser emulator. "Supported hardware", the risk warning,
  the licenses and the AI note unchanged.
* README lines fixed to match docs/reference.md: THEORY PLAYGROUND listed four nuggets (six); MAKE IT SAD said "any song"
  (eight songs); SIMPLE SYNTH said "a live waveform view" (a visualizer box, six views) and "an arpeggiator" is now OFF /
  SYNC / FREE.
* fmhub.json: the new "what" (239 characters) and "author"; kinds, color, sounds unchanged; the JSON loads.
* docs/card.png: captured in the emulator from build/1.0.2/fm1acc-1.0.2.fwsc on a blank chip, 5.6 s after power-on (the
  mode screen): the title, the mascot, "modes:", SONG LEARN (selected), BACKTRACK, THEORY PLAYGROUND ("6 nuggets"), SIMPLE
  SYNTH. No pop-up (popups 0). 480x480 PNG, 15,511 bytes.
* Release folder build/release-1.0.2/ (git-ignored): fm1acc-1.0.2.fwsc, SHA256SUMS (sha256sum -c: OK), NOTICE.
  build/1.0.2/ not touched.
Learned / measured:
* Two builds with firmware/build.sh --release 1.0.2 from the clean tree at 8600b4b, both
  a9bfbac194f88c4e9a47586ba69d7ba56d2e3e70a9e0f4f69cbf60b428a0fb32 = the tested package (build/1.0.2). Identity
  FM-1_84010002; image 566,504 B; RAM .data+.bss 93,736 B. The licence field does not change the package.
* The three links answer HTTP 200: the Hub's KickSide page, kicksidesidekick.com/emulator.html, the Hub's rescue page.
Hardware touched: none
Questions for the planning chat:
* CHECK BEFORE PUBLISHING (left unchanged, outside this step): README "Going back to the official firmware" says "If the
  FM-1 will not start: hold OCT- while switching it on. It then waits for a USB update". I found nothing in our firmware
  that does this. fm1-base's code (device/main_fm1.c) and docs/firmware.md "Rescue": REC held at power-on = the chip's
  update mode; OCT- and OCT+ together = the panel calibration; crashing twice at start = safe mode. OCT- alone is the
  rescue of other projects in third_party (fm1-dock, foma). Not tried on hardware, and what the unit's own boot code
  does with OCT- is not known to me. Which wording should the README have?
* "Your songs, saved presets and settings stay" (now in README too): no direct 0.10.7 -> 1.0.2 check is recorded.
* "Back to official V15" on The Firmware Hub: not checked by me.
* The package was built at 8600b4b; later commits change only docs/LOG.md. Name 8600b4b in the release notes, or the
  commit that gets the tag.
Next: the user's "go", then the push, the release and the checks (the user does them).

2026-12-04 11:13 — Step 1.0.2 release prep, README recovery lines —
Status: done (nothing pushed, tagged or released)
Did:
* The user approved changing the README's "hold OCT-" recovery line to REC. Commit ff9a896 (signed off). The new text: REC at
  power-on enters the chip's update mode ("WL82 UBOOT1.00"), the usual installers do not work there, the Hub's rescue page
  lists tools; safe mode after two failed starts, the chip's update mode by itself when safe mode fails too.
Learned / measured:
* fm1-emu with build/release-1.0.2's package: no key held and OCT- held at power-on both reach the mode screen (view 6);
  REC held: our screens never start. The emulator runs the app, not the unit's own boot code or ROM.
* The REC check runs after the app's start-up, so it helps when the app starts; an app that dies earlier relies on the
  failed-start counter (fm1-base device/main_fm1.c).
* The Hub's rescue page (read 2026-12-04) lists tools for "WL82 UBOOT1.00". It also says an FM-1 that does not start waits
  for an update with OCT- held; that is the rescue of the Felucca-platform firmwares as far as the repos here show, and
  fm1-base (ours) does not have it.
* build/release-1.0.2/ is unchanged (documentation only).
Hardware touched: none
Questions for the planning chat: do the website's guides say "hold OCT-" for KickSide? If so, change them too. Not tried on
a real FM-1: any of the recovery paths.
Next: the user's "go", then the push, the release and the checks (the user does them).
