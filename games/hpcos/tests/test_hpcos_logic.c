/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt). */
#include <stdio.h>
#include "hpcos_logic.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void)
{
    /* the two boot logos: Warner Bros., and the EA logo of any language; case and a folder part ignored */
    CHECK(hpcos_logo_movie("warner.xmv"));
    CHECK(hpcos_logo_movie("WARNER.XMV"));
    CHECK(hpcos_logo_movie("movies\\warner.xmv"));
    CHECK(hpcos_logo_movie("ea_logo_english.xmv"));
    CHECK(hpcos_logo_movie("ea_logo_german.xmv"));
    CHECK(hpcos_logo_movie("ea_logo_italian.xmv"));
    CHECK(hpcos_logo_movie("ea_logo_spanish.xmv"));
    CHECK(hpcos_logo_movie("EA_Logo_French.xmv"));
    CHECK(hpcos_logo_movie("d:/x/ea_logo_french.xmv"));

    /* the story introduction and the other movies stay */
    CHECK(!hpcos_logo_movie("hpengx.xmv"));
    CHECK(!hpcos_logo_movie("test.xmv"));
    CHECK(!hpcos_logo_movie("ealogo.xmv"));
    CHECK(!hpcos_logo_movie("warner.xmv2"));
    CHECK(!hpcos_logo_movie("warner"));
    CHECK(!hpcos_logo_movie("ea_logo_english.bik"));
    CHECK(!hpcos_logo_movie("ea_logo_.xmv"));
    CHECK(!hpcos_logo_movie(""));
    CHECK(!hpcos_logo_movie(NULL));

    if (fails) return 1;
    puts("hpcos_logic: ok");
    return 0;
}
