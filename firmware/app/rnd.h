/* SPDX-License-Identifier: GPL-3.0-or-later */
/* M16 Part 2.1: the one random source (the splash light show, CALL & RESPONSE's riffs, THE MAJOR/MINOR GAME, the fireworks). Plain C99, no platform:
 * tools/rnd_test.c tests it on the laptop. Not for anything that must be unpredictable to an attacker.
 * Seeded from things that vary from one power-on to the next (ui.c rnd_boot and app_frame): RAM_NOINIT words nothing initialises (their power-up
 * content, or what the last run left), the 24-bit timer, and the MASTER pot's reading (its last bits move) over the splash's first frames. */
#pragma once
#include <stdint.h>

static uint32_t rnd_s = 0x9E3779B9u;

static inline uint32_t rnd_hash(uint32_t x)   /* a 32-bit finaliser: every input bit moves about half the output's */
{
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    return x ^ x >> 16;
}

static inline void rnd_mix(uint32_t x) { rnd_s = rnd_hash(rnd_s ^ x) + x; }

static inline uint32_t rnd_next(void)
{
    rnd_s += 0x9E3779B9u;                /* (a Weyl sequence through the finaliser: no zero state) */
    return rnd_hash(rnd_s);
}

static inline uint32_t rnd_below(uint32_t n) { return n ? rnd_next() % n : 0u; }
