/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * game.c -- Harry Potter and the Chamber of Secrets (Xbox, USA): identity and boot. */
#include "common/boot.h"
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"
#include "hpcos.h"

/* The player folder and app name: ~/Library/Application Support/Harry Potter Chamber of Secrets/ (as 0.1.x). */
const char *game_title(void) { return "Harry Potter Chamber of Secrets"; }
const char *game_log_name(void) { return "hpcos"; }

/* The step lock (game_steplock_*) is engine/src/common/steplock.c with this game's addresses in clock.c. */

/* The left stick walks, and runs past a threshold: a pad whose stick stops short of the edge would never run. The
 * kit's learned range (overlay/input/input_map.h) stretches each direction by the travel seen; 0.1.x did the same. */
int game_stick_range(void) { return 1; }

/* The title picture is three 256-wide tiles with WRAP addressing that overlap by half a console pixel: upscaled,
 * bilinear filtering pulls each tile's opposite edge into the seam (a dark line through the picture). The renderer's
 * screen-quad clamp (a heuristic, so a game switch) samples stage 0 of such quads clamp-to-edge. */
extern volatile int nv2a_mtl_quad_clamp;

/* The movies (the video overlay, placed in the title's 640x480 display) keep their 4:3 shape in the middle of a picture
 * widened by Picture 16:9 / Screen (view.c), with bars at the sides. */
extern volatile int nv2a_mtl_overlay_43;

int game_main(void)
{
    hpcos_mark_game_thread();   /* the guest's main thread runs here (filecache.c) */
    nv2a_mtl_quad_clamp = 1;
    nv2a_mtl_overlay_43 = 1;
    return recomp_boot("Harry Potter and the Chamber of Secrets (Xbox)", 0);
}
