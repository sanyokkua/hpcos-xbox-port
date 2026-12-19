/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hpcos_logic.h -- the game layer's pure parts (games/hpcos/tests/test_hpcos_logic.c): which movies are logos, and
 * the step lock's rules. */
#ifndef HPCOS_LOGIC_H
#define HPCOS_LOGIC_H
#include <stddef.h>
#include <stdint.h>

/* The boot sequence plays warner.xmv, then ea_logo_<language>.xmv, through the movie player 0x18D40; the story
 * introduction (hpengx.xmv and the other languages' own) is not a logo. The folder part and the case are ignored. */
static inline int hpcos_logo_movie(const char *name)
{
    static const char pre[] = "ea_logo_", ext[] = ".xmv", wb[] = "warner.xmv";
    char low[64];
    const char *p;
    size_t n = 0, i;
    if (!name)
        return 0;
    for (p = name; *p; p++)
        if (*p == '/' || *p == '\\')
            name = p + 1;
    for (; name[n]; n++) {
        char c = name[n];
        if (n >= sizeof low - 1)
            return 0;
        low[n] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
    }
    low[n] = 0;
    for (i = 0; wb[i] && low[i] == wb[i]; i++) {}
    if (!wb[i] && !low[i])
        return 1;
    if (n <= sizeof pre - 1 + sizeof ext - 1)
        return 0;
    for (i = 0; pre[i]; i++)
        if (low[i] != pre[i])
            return 0;
    for (i = 0; ext[i]; i++)
        if (low[n - (sizeof ext - 1) + i] != ext[i])
            return 0;
    return 1;
}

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
