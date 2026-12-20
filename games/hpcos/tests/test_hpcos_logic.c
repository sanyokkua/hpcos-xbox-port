/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt). */
#include <math.h>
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

    /* Hor+: a horizontal half-angle widened by the picture's factor keeps its sign; tan grows by the factor */
    {
        float h = 0.6067f, w = (16.0f / 9.0f) / (4.0f / 3.0f);
        CHECK(fabsf(tanf(hpcos_wide_angle(h, w)) - w * tanf(h)) < 1e-5f);
        CHECK(fabsf(hpcos_wide_angle(-h, w) + hpcos_wide_angle(h, w)) < 1e-7f);
        CHECK(hpcos_wide_angle(h, 1.0f) == h);
        /* 55 degrees vertical: 69.5 degrees across at 4:3, 85.6 at 16:9 (the research's figures) */
        CHECK(fabsf(2.0f * hpcos_wide_angle(0.6067f, w) * 57.29578f - 85.57f) < 0.1f);
    }
    /* only a 4:3 camera is widened: the title's (4, 3) and the level cameras' (1.3333, 1) */
    CHECK(hpcos_aspect_43(4.0f, 3.0f));
    CHECK(hpcos_aspect_43(1.3333334f, 1.0f));
    CHECK(!hpcos_aspect_43(16.0f / 9.0f, 1.0f));
    CHECK(!hpcos_aspect_43(1.0f, 0.0f));
    CHECK(!hpcos_aspect_43(0.0f, 0.0f));

    /* the "last drawn" stamp keeps the 4:3 answer: put back only when the wide view drew what 4:3 culled */
    CHECK(hpcos_keep_stamp(1, 0));
    CHECK(!hpcos_keep_stamp(1, 1));
    CHECK(!hpcos_keep_stamp(0, 0));

    /* the settings menu's pause: the game's own gates, in its order */
    {
        HpcosPauseState s = { 4, 0, 0, 0, 3, 0.0f, 0, 6, 0 };
        CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_OK);
        s.mode_state = 3;  CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_NOT_PLAY);  s.mode_state = 4;
        s.sub_mode = 0x1E8058u; CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_SAVE_SCREEN); s.sub_mode = 0;
        s.level = 51;      CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_NOT_PLAY);  s.level = 3;
        s.pause_flags = 0x100; CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_OPEN);  s.pause_flags = 0;
        s.loading = 2;     CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_LOADING);   s.loading = 0;
        s.load_steps = 5;  CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_LOADING);   s.load_steps = 6;
        s.fade = 1.0f;     CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_FADE);      s.fade = 0.5f;
        CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_OK);
        s.harry_flags = 0x8000; CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_HELD); s.harry_flags = 0x7FFF;
        CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_OK);
        s.level_no_pause = 1; CHECK(hpcos_pause_block(&s) == HPCOS_PAUSE_LEVEL);
        CHECK(hpcos_pause_reason(HPCOS_PAUSE_HELD)[0] != 0);
    }

    /* the 2D batch: runs of quads of one kind, so each run is placed as one call */
    {
        static const unsigned char k[] = { 1, 1, 0, 0, 0, 2, 1 };
        unsigned from = 0, n;
        n = hpcos_run(k, 7, from); CHECK(n == 2); from += n;
        n = hpcos_run(k, 7, from); CHECK(n == 3); from += n;
        n = hpcos_run(k, 7, from); CHECK(n == 1); from += n;
        n = hpcos_run(k, 7, from); CHECK(n == 1); from += n;
        CHECK(hpcos_run(k, 7, from) == 0);
    }

    if (fails) return 1;
    {   /* a string moved as one piece: its span [x0, x1] to [n0, n1], every x in it mapped linearly */
        CHECK(hpcos_span_map(100.0f, 100.0f, 300.0f, 180.0f, 330.0f) == 180.0f);
        CHECK(hpcos_span_map(300.0f, 100.0f, 300.0f, 180.0f, 330.0f) == 330.0f);
        CHECK(hpcos_span_map(200.0f, 100.0f, 300.0f, 180.0f, 330.0f) == 255.0f);
        CHECK(hpcos_span_map(5.0f, 5.0f, 5.0f, 9.0f, 9.0f) == 9.0f);     /* no width: moved only */
        CHECK(hpcos_text_kind(0) == 3 && hpcos_text_kind(252) == 255 && hpcos_text_kind(253) == 3);
    }
    puts("hpcos_logic: ok");
    return 0;
}
