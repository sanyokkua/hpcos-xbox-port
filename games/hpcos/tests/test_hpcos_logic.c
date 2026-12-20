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

    /* Skip Cutscenes: in a cut, the start on a Start/Back press, the stop, the swallowed buttons */
    {
        HpcosCutState play = { 0, 0, 0, 0, 0xFFFF, 3, 4, 0 }, cut = play, gap = play, prompt = play, s;
        HpcosCutSkip k = { 0, 0, 0 };
        uint16_t b;
        cut.camera = 7; cut.control = 0x8000;
        gap.control = 0x8000;                        /* between two parts: camera 0, control still locked */
        prompt.control = 0x8000; prompt.choice = 1;  /* a choice prompt: letterboxed, control locked */

        /* play, a prompt and a lone control lock are not a cut */
        CHECK(!hpcos_cut_scene(&play, &k.cut));
        CHECK(!hpcos_cut_scene(&prompt, &k.cut));
        CHECK(!hpcos_cut_scene(&gap, &k.cut));
        /* the cut camera is; the lock carries the cut over a gap between its parts, not a prompt */
        CHECK(hpcos_cut_scene(&cut, &k.cut) && k.cut);
        CHECK(hpcos_cut_scene(&gap, &k.cut));
        CHECK(!hpcos_cut_scene(&prompt, &k.cut) && !k.cut);
        CHECK(!hpcos_cut_scene(&gap, &k.cut));
        /* the camera's own 7 with a prompt up is still no cut */
        s = cut; s.choice = 1;
        CHECK(!hpcos_cut_scene(&s, &k.cut));
        /* paused, saving, a level change pending, the front end, another game mode: no cut */
        s = cut; s.pause = 0x100;         CHECK(!hpcos_cut_scene(&s, &k.cut));
        s = cut; s.pause = 0x8000;        CHECK(hpcos_cut_scene(&s, &k.cut));   /* other pause bits: not the menu */
        s = cut; s.save = 0x00123456;     CHECK(!hpcos_cut_scene(&s, &k.cut));
        s = cut; s.next_level = 5;        CHECK(!hpcos_cut_scene(&s, &k.cut));
        s = cut; s.level = 51;            CHECK(!hpcos_cut_scene(&s, &k.cut));
        s = cut; s.mode = 3;              CHECK(!hpcos_cut_scene(&s, &k.cut));

        /* off: nothing starts, nothing is swallowed */
        k.ff = 0; k.cut = 0; k.held = 0;
        CHECK(hpcos_cut_read(&k, &cut, 0, 0, 0x10, 0) == 0x10 && !k.ff);
        /* on, in play: Start reaches the game (the pause menu) */
        k.cut = 0;
        CHECK(hpcos_cut_read(&k, &play, 1, 0, 0x10, 0) == 0x10 && !k.ff);
        /* on, in a cut: held Start is no new press */
        CHECK(hpcos_cut_read(&k, &cut, 1, 0, 0x10, 0x10) == 0x10 && !k.ff);
        /* a press of Start starts it and the game does not see it, nor while it is held */
        CHECK(hpcos_cut_read(&k, &cut, 1, 0, 0x00, 0x10) == 0 && !k.ff);
        CHECK(hpcos_cut_read(&k, &cut, 1, 0, 0x10, 0x00) == 0 && k.ff);
        CHECK(hpcos_cut_read(&k, &cut, 1, 0, 0x10, 0x10) == 0 && k.ff);
        /* other buttons pass; Back is swallowed while it runs */
        CHECK(hpcos_cut_read(&k, &cut, 1, 0, 0x0001, 0x10) == 0x0001 && k.ff);
        CHECK(hpcos_cut_read(&k, &cut, 1, 0, 0x0020, 0x00) == 0 && k.ff);
        /* it runs over a gap between parts */
        CHECK(hpcos_cut_read(&k, &gap, 1, 0, 0, 0) == 0 && k.ff);
        /* back in play it stops; a Start still held from the press stays swallowed until it is let go */
        CHECK(hpcos_cut_read(&k, &cut, 1, 0, 0x10, 0) == 0 && k.ff);
        CHECK(hpcos_cut_read(&k, &play, 1, 0, 0x10, 0x10) == 0 && !k.ff);
        CHECK(hpcos_cut_read(&k, &play, 1, 0, 0x10, 0x10) == 0 && !k.ff);
        CHECK(hpcos_cut_read(&k, &play, 1, 0, 0x00, 0x10) == 0 && !k.ff);
        CHECK(hpcos_cut_read(&k, &play, 1, 0, 0x10, 0x00) == 0x10 && !k.ff);   /* a new press: the pause menu */
        /* Back starts it too */
        k.ff = 0; k.cut = 0; k.held = 0;
        CHECK(hpcos_cut_read(&k, &cut, 1, 0, 0x20, 0) == 0 && k.ff);
        /* it stops at the pause menu, a save, a level change, a prompt; the row turned off stops it */
        {
            uint32_t pause = 0x100, save = 1, next = 7;
            int i;
            for (i = 0; i < 5; i++) {
                k.ff = 0; k.cut = 0; k.held = 0;
                hpcos_cut_read(&k, &cut, 1, 0, 0x10, 0);
                CHECK(k.ff);
                s = cut;
                if (i == 0) s.pause = pause;
                if (i == 1) s.save = save;
                if (i == 2) s.next_level = next;
                if (i == 3) { s.camera = 0; s.choice = 1; }
                hpcos_cut_read(&k, &s, i != 4, 0, 0, 0x10);
                CHECK(!k.ff);
            }
        }
        /* never on a prompt, even with the cut camera's mode left at 7 */
        k.ff = 0; k.cut = 1; k.held = 0;
        s = cut; s.choice = 1;
        CHECK(hpcos_cut_read(&k, &s, 1, 0, 0x10, 0) == 0x10 && !k.ff);
        CHECK(hpcos_cut_read(&k, &prompt, 1, 1, 0, 0) == 0 && !k.ff);
        /* the dev switch starts it at every cut as a press would; not in play */
        k.ff = 0; k.cut = 0; k.held = 0;
        CHECK(hpcos_cut_read(&k, &play, 1, 1, 0, 0) == 0 && !k.ff);
        CHECK(hpcos_cut_read(&k, &cut, 1, 1, 0, 0) == 0 && k.ff);
        CHECK(hpcos_cut_read(&k, &play, 1, 1, 0, 0) == 0 && !k.ff);
        CHECK(hpcos_cut_read(&k, &play, 1, 1, 0x10, 0) == 0x10 && !k.ff);
    }

    /* while it runs, a picture now and then: the first pass, then every HPCOS_CUT_PRESENT_US of wall time */
    CHECK(hpcos_cut_present(0, 0));
    CHECK(!hpcos_cut_present(1, 1000));
    CHECK(!hpcos_cut_present(5, HPCOS_CUT_PRESENT_US - 1));
    CHECK(hpcos_cut_present(5, HPCOS_CUT_PRESENT_US));

    if (fails) return 1;
    puts("hpcos_logic: ok");
    return 0;
}
