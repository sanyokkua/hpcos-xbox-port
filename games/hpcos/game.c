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

int game_main(void)
{
    hpcos_mark_game_thread();   /* the guest's main thread runs here (filecache.c) */
    return recomp_boot("Harry Potter and the Chamber of Secrets (Xbox)", 0);
}
