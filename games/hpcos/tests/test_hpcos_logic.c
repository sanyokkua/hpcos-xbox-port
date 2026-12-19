/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt). */
#include <stdio.h>
#include "hpcos_logic.h"

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main(void)
{
    /* the level descriptor's flags [desc+0x14]: bit 9 set = no world step (the front end runs its handler only) */
    CHECK(hpcos_level_has_world(0));
    CHECK(hpcos_level_has_world(0xFFFFFDFFu));
    CHECK(!hpcos_level_has_world(0x200u));
    CHECK(!hpcos_level_has_world(0x40000200u));

    /* the Eurocom pair's draw (0x351F0): a' = a + b, b' = b + a' + (a' >> 31) */
    {
        uint32_t a = 0x00C587C1u, b = 0x0573CEC9u;
        hpcos_eurocom_next(&a, &b);
        CHECK(a == 0x0639568Au);
        CHECK(b == 0x0BAD2553u);
        a = 0x80000000u; b = 0;
        hpcos_eurocom_next(&a, &b);
        CHECK(a == 0x80000000u && b == 0x80000001u);
    }
    /* HPCOS_SEED: a = the seed, b = the title's own initial b */
    {
        uint32_t a, b;
        hpcos_eurocom_seed(0x1234u, &a, &b);
        CHECK(a == 0x1234u && b == 0x0573CEC9u);
    }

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
