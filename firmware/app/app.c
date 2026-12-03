/* SPDX-License-Identifier: GPL-3.0-or-later */
/* fm1-accompaniment: the app (fm1-base's unity build includes this file after the platform).
 * M2: the song list and play screen (ui.c), the songs in the flash (library.c, store.c), the song player (player.c),
 * the parser (song.c), the synth (synth.c).
 * The Step 0.7 prototype (proto_*.c, EAS's MIDI file player) is gone; it is in git at 98fc08c. */
/* M14: the units that are not on the audio path are part of this unity build (-Oz): see fm1.toml */
#include "song.c"
#include "gen.c"
#include "store.c"
#include "upreset.c"
#include "builtin.c"
#include "btgen.c"                     /* M18: the built-in backtracks, generated */
#include "ui.c"
