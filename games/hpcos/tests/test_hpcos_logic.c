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
    /* Skip Cutscenes' loads: the loaders' callbacks and the stream reader's chunk callback are waited for */
    CHECK(hpcos_fc_tracked_cb(0x000163E0u) && hpcos_fc_tracked_cb(0x000164C0u) && hpcos_fc_tracked_cb(0x000165A0u));
    CHECK(hpcos_fc_tracked_cb(0x001136C0u));
    CHECK(!hpcos_fc_tracked_cb(0x0012F5F0u) && !hpcos_fc_tracked_cb(0x000163E1u) && !hpcos_fc_tracked_cb(0));
    CHECK(hpcos_cut_present(0, 0));
    CHECK(!hpcos_cut_present(1, 1000));
    CHECK(!hpcos_cut_present(5, HPCOS_CUT_PRESENT_US - 1));
    CHECK(hpcos_cut_present(5, HPCOS_CUT_PRESENT_US));
    /* the APU on the game's presents: with the load sync (proof runs) unless HPCOS_APU_LOCK=0; =1 forces it */
    CHECK(hpcos_apu_lock_on(NULL, 1) && hpcos_apu_lock_on("", 1) && hpcos_apu_lock_on("1", 1));
    CHECK(!hpcos_apu_lock_on(NULL, 0) && !hpcos_apu_lock_on("0", 1) && hpcos_apu_lock_on("1", 0));
    /* proof runs: a stream's first poll says "not done", a poll from the next world step on waits for the read, the
     * other polls of the first poll's step get the game's answer; before the first level start always the game's */
    {
        HpcosStreamSync z = {{0}};
        CHECK(hpcos_stream_poll_sync(&z, 0x400Fu, 1592) == HPCOS_STREAM_FIRST);
        CHECK(hpcos_stream_poll_sync(&z, 0x400Fu, 1592) == HPCOS_STREAM_GAME);
        CHECK(hpcos_stream_poll_sync(&z, 0x400Fu, 1593) == HPCOS_STREAM_WAIT);
        CHECK(hpcos_stream_poll_sync(&z, 0x400Fu, 1600) == HPCOS_STREAM_WAIT);
        CHECK(hpcos_stream_poll_sync(&z, 0x3201u, 1) == HPCOS_STREAM_FIRST);   /* a level load's stream */
        CHECK(hpcos_stream_poll_sync(&z, 0x3201u, 1) == HPCOS_STREAM_GAME);
        CHECK(hpcos_stream_poll_sync(&z, 0x400Fu, 1601) == HPCOS_STREAM_WAIT); /* two streams keep their own steps */
        CHECK(hpcos_stream_poll_sync(&z, 0x3201u, 2) == HPCOS_STREAM_WAIT);
        for (unsigned i = 0; i < 20; i++)                                   /* a full table drops the oldest */
            CHECK(hpcos_stream_poll_sync(&z, 0x5000u + i, 3000) == HPCOS_STREAM_FIRST);
        CHECK(hpcos_stream_poll_sync(&z, 0x400Fu, 3001) == HPCOS_STREAM_FIRST);
        CHECK(hpcos_stream_poll_sync(&z, 0x5013u, 3001) == HPCOS_STREAM_WAIT);
        CHECK(hpcos_stream_poll_sync(&z, 0x6000u, -1) == HPCOS_STREAM_GAME);   /* before the first level start */
        CHECK(hpcos_stream_poll_sync(&z, 0x6000u, -1) == HPCOS_STREAM_GAME);
    }
    /* the loaders' open requests: the wait after a hook ends on its own callback, not on a late earlier one */
    {
        HpcosLoaderSet s = {{0}, 0};
        hpcos_loader_set_add(&s, 0x263A0u);                  /* A: its callback never came (timed out) */
        hpcos_loader_set_add(&s, 0x263C0u);                  /* B hooked */
        hpcos_loader_set_remove(&s, 0x263A0u);               /* A's late callback */
        CHECK(hpcos_loader_set_has(&s, 0x263C0u));           /* B still waits */
        hpcos_loader_set_remove(&s, 0x263C0u);
        CHECK(!hpcos_loader_set_has(&s, 0x263C0u) && s.n == 0);
        hpcos_loader_set_add(&s, 0x1u);
        hpcos_loader_set_add(&s, 0x1u);                      /* a handle once only */
        CHECK(s.n == 1);
        hpcos_loader_set_remove(&s, 0x99u);                  /* an unknown callback changes nothing */
        CHECK(s.n == 1);
        for (unsigned i = 0; i < 20; i++)
            hpcos_loader_set_add(&s, 0x100u + i);
        CHECK(s.n == HPCOS_LOADER_SET_N && !hpcos_loader_set_has(&s, 0x1u) && hpcos_loader_set_has(&s, 0x113u));
    }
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

    {   /* the screen objects (0x38A00) are HUD only from the world render in play (the action buttons); from the
         * in-play scroll menu (inventory, TO DO, maps) and from the front end they stay with the 4:3 middle */
        CHECK(hpcos_objects_hud(0x0004B3EDu));
        CHECK(!hpcos_objects_hud(0x0004B474u));
        CHECK(!hpcos_objects_hud(0x0004D42Fu));
    }

    {   /* the front end (level 51) is drawn 4:3 with bars; play keeps the Picture row's shape */
        CHECK(hpcos_shape(51, 1.547) == 4.0 / 3.0);
        CHECK(hpcos_shape(5, 1.547) == 1.547);
        CHECK(hpcos_shape(0, 16.0 / 9.0) == 16.0 / 9.0);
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
