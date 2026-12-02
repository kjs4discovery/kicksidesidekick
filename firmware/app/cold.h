/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M16 Part 1.1: the audio units are compiled at -O2; a function marked COLD (setters, UI helpers, preset handling, stats: nothing on the audio
 * interrupt's path) is compiled for size (clang's minsize; this clang, 4.0.1, has no per-function optimize("Os")). */
#pragma once
#ifdef __clang__
#define COLD __attribute__((minsize))
#else
#define COLD
#endif
