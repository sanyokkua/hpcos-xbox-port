/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * devtools.h -- research switches (devtools.c lists them). */
#ifndef HPCOS_DEVTOOLS_H
#define HPCOS_DEVTOOLS_H
void hpcos_devtools_pass(void);      /* once a main-loop pass, after the pad poll: WARP, SAVE_NOW, PEEK, MEMSNAP */
void hpcos_harry_update_pre(void);   /* Harry's update 0x53710 (ecx = Harry): POS_LOG, TP, DIFF capture "pre" */
void hpcos_harry_update_post(void);  /* after it: DIFF capture "post" */
void hpcos_rand_trace(int which, uint32_t ret);   /* research: HPCOS_RAND_TRACE */
#endif
