/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hpcos.h -- what hooks.c calls in this game's other files. */
#ifndef HPCOS_H
#define HPCOS_H
#include <stdint.h>

/* filecache.c */
void hpcos_mark_game_thread(void);
int  hpcos_fc_trace(void);
int  hpcos_sync_loads_on(void);
int  hpcos_sync_wait(int n, const char *what);
int  hpcos_stream_sync(uint32_t stream);   /* proof runs: the stream poll's answer (filecache.c, HPCOS_STREAM_*) */
void hpcos_fc_request_alloc(void);
void hpcos_fc_hooked(void);
void hpcos_fc_callback_out(uint32_t request, uint32_t cb);
void hpcos_fc_callback_in(void);
void hpcos_fc_loader_in(uint32_t request);   /* a loader callback ran (hooks.c) */
void hpcos_fc_loader_sync(uint32_t request, uint32_t cb);   /* proof runs: after a loader hook, wait for its callback */
int  hpcos_fc_pending(void);
void hpcos_fc_pending_reset(void);
void hpcos_fc_moves_on(void);
void hpcos_fc_worker_top(void);
unsigned hpcos_fc_wait_ms(void);
int  hpcos_loader_order_on(void);
void hpcos_loader_cb(uint32_t state_va, uint32_t state, uint32_t store_va, uint32_t clear_va);
int  hpcos_save_log(void);

/* clock.c */
void hpcos_level_state(uint32_t machine);
void hpcos_present_probe(void);

/* tweaks.c (Skip Cutscenes) */
extern volatile int hpcos_skip_cutscenes;   /* the row (options.cpp); -1 until the settings load */
void hpcos_cuts_poll_begin(void);
void hpcos_cuts_poll_end(void);
void hpcos_cuts_pad(uint32_t state_va);
void hpcos_cuts_choice(void);
int  hpcos_cuts_hidden(void);
void hpcos_cuts_pass_end(int hidden);
void hpcos_cuts_loading(void);
void hpcos_apu_lock_start(void);   /* proof runs: the APU on the game's presents from the first level start */
void hpcos_apu_present(void);      /* a main-loop pass's end: the APU one console frame on */
void hpcos_field_status(uint32_t status);   /* clock.c: the XMV movie library's vblank count and field */
void hpcos_apu_movie(int playing); /* the movie player's start (1) and end (0): the lock off meanwhile */

/* game addresses used by more than one file */
#define HPCOS_SAVE_SLOT   0x0051DF64u   /* picked at New Game; -1: started without the save option */
#define HPCOS_HARRY_LINK  0x00530408u   /* [ +0xAC ] Harry's object: non-zero in a level */

#endif
