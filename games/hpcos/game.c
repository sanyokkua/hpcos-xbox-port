/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * game.c -- Harry Potter and the Chamber of Secrets (Xbox, USA): identity and boot. */
#include "common/boot.h"
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"

/* The player folder and app name: ~/Library/Application Support/Harry Potter Chamber of Secrets/ (as 0.1.x). */
const char *game_title(void) { return "Harry Potter Chamber of Secrets"; }
const char *game_log_name(void) { return "hpcos"; }

/* No step lock yet (bring-up): the game paces itself on the vblank. */
int game_steplock_on(void) { return 0; }
void game_steplock_vblank(void) {}
unsigned game_steplock_flip(unsigned asked_interval) { return asked_interval; }

/* The title picture is three 256-wide tiles with WRAP addressing that overlap by half a console pixel: upscaled,
 * bilinear filtering pulls each tile's opposite edge into the seam (a dark line through the picture). The renderer's
 * screen-quad clamp (a heuristic, so a game switch) samples stage 0 of such quads clamp-to-edge. */
extern volatile int nv2a_mtl_quad_clamp;

int game_main(void)
{
    nv2a_mtl_quad_clamp = 1;
    return recomp_boot("Harry Potter and the Chamber of Secrets (Xbox)", 0);
}
