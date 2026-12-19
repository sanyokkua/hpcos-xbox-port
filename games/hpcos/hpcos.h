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
void hpcos_fc_request_alloc(void);
void hpcos_fc_hooked(void);
void hpcos_fc_moves_on(void);
void hpcos_fc_worker_top(void);
unsigned hpcos_fc_wait_ms(void);
int  hpcos_loader_order_on(void);
void hpcos_loader_cb(uint32_t state_va, uint32_t state, uint32_t store_va, uint32_t clear_va);
int  hpcos_save_log(void);
int  hpcos_keep_slot(void);

/* clock.c */
void hpcos_level_state(uint32_t machine);
void hpcos_present_probe(void);

/* game addresses used by more than one file */
#define HPCOS_SAVE_SLOT   0x0051DF64u   /* picked at New Game; -1: started without the save option */
#define HPCOS_HARRY_LINK  0x00530408u   /* [ +0xAC ] Harry's object: non-zero in a level */

#endif
