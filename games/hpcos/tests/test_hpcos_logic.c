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
    if (fails)
        fprintf(stderr, "%d check(s) failed\n", fails);
    return fails != 0;
}
