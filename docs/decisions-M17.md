# Decisions, Milestone M17 (v0.17.0: songs install from any mode; the M16 notes), 2026-12-02

Judgment calls the plan (docs/plan-M17.md) did not spell out. Numbered in order made. The user is away for this build; every call is made and recorded here, none is asked.

**M17-01 (Part 0) The push.** Plan and HANDOFF note committed, tag `pre-m17` on adcb5ec. `git push` failed ("could not read Username": no GitHub credentials), as before. The user pushes: `git push origin main && git push origin pre-m17`.

**M17-02 (Part 1) After a transfer: the mode screen, after a hold.** Before a SEND, DELETE, WIPE or FACTORY RESET the running mode is left exactly as HOME held 2 s leaves it (mode_leave: the player stopped, vsynth stopped and the render waited for, SONG LEARN's melody synth off, settings saved if a settings screen was open), with the output faded out until the command has run. A laptop sends many songs one command each, so the result ("SONG STORED", ...) stays on the screen and the mode screen follows **2.5 s after the last command** (a "making room" compaction keeps the hold). Meanwhile no button or knob is read: otherwise the mode screen's PARKER keys would take the song buffer between two songs. Chosen over returning to the previous mode (the plan allows it). FACTORY RESET keeps its "SWITCH OFF AND ON" screen. LIST changes nothing.

**M17-03 (Part 1) SR_SYNTH.** The check stays in sc_send and sc_factory; every mode now stops vsynth before it, so it is not sent in normal use. It could only be sent if a command arrived after a FACTORY RESET with the synth still on, which cannot happen (the reset itself stopped it). The laptop tool's text for it now names 0.16.0 and older. The one transfer-path text changed: "RECEIVING SONG" is now "Receiving songs..." (the font has no "…").

**M17-04 (Part 1, testing) The emulator patch.** To send from a mode that is already playing, the emulated laptop must start at a known emulated time: tools/patches/fm1-emu-usb-host-at.patch (FM1_USB_HOST_AT=MS), applied by tools/apply_patches.sh. Emulator only.
