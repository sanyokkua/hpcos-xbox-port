/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hpcos_logic.h -- this game's pure rules (no guest memory), tested by tests/test_hpcos_logic.c. */
#ifndef HPCOS_LOGIC_H
#define HPCOS_LOGIC_H
#include <stdint.h>

#define HPCOS_EUROCOM_B0 0x0573CEC9u   /* the pair's initial b in the XBE's data ([0x1E15AC]) */

/* A level descriptor's flags [desc+0x14] (0x4DAB8): bit 9 set runs the level's handler only (the front end); clear,
 * the world step 0x4AEA0 runs each pass. */
static inline int hpcos_level_has_world(uint32_t flags)
{
    return !((flags >> 9) & 1u);
}

/* The Eurocom pair's draw, as 0x35209..0x35214: a' = a + b, b' = b + a' + (a' >> 31). */
static inline void hpcos_eurocom_next(uint32_t *a, uint32_t *b)
{
    uint32_t na = *a + *b;
    *b = *b + na + (na >> 31);
    *a = na;
}

/* HPCOS_SEED: a takes the seed, b the title's own initial value (never zero, so the pair cannot stall). */
static inline void hpcos_eurocom_seed(uint32_t seed, uint32_t *a, uint32_t *b)
{
    *a = seed;
    *b = HPCOS_EUROCOM_B0;
}
#endif
