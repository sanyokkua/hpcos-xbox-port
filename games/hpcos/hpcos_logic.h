/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hpcos_logic.h -- the game layer's pure parts (games/hpcos/tests/test_hpcos_logic.c): which movies are logos. */
#ifndef HPCOS_LOGIC_H
#define HPCOS_LOGIC_H
#include <stddef.h>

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
#endif
