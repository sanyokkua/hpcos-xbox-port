/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt). */
#ifndef HPCOS_VIEW_H
#define HPCOS_VIEW_H
#include <stdint.h>

/* Picture 16:9 / Screen (view.c): the wide pass from the frame's projection to the render's return. */
void hpcos_view_open(void);
void hpcos_view_camera(void);           /* after a camera was installed into 0x50C1D4 */
void hpcos_view_close(void);
int  hpcos_view_logic_begin(const char *who); /* a game-logic reader of the camera: the stock 4:3 view for its call */
void hpcos_view_logic_end(int was);
void hpcos_view_stock_calls(int on);    /* frustum tests answer for the stock 4:3 view while on */
void hpcos_view_frustum_begin(uint32_t cam);   /* around a frustum test 0x34950 on camera cam */
void hpcos_view_frustum_end(void);
void hpcos_view_rng(uint32_t ret, int crt); /* a random draw (counted inside the pass, HPCOS_VIEW_LOG) */

/* the "last drawn" stamp: the entity draws, and their cull run with both views */
void hpcos_view_draw_begin(uint32_t ent);
void hpcos_view_draw_end(void);
int  hpcos_view_only_wide(void);        /* inside a draw only the wide view made */
int  hpcos_view_cull_twice(uint32_t ret);
void hpcos_view_cull_stock(int wide_culled, int stock_culled);

/* the front end's shape (4:3 with bars) */
void hpcos_view_frame(void);             /* once a present */
void hpcos_view_picture(void);           /* after the Picture row set a shape */

/* 2D */
void hpcos_view_hud(int on);
void hpcos_view_text(int on);             /* a text box (subtitles, hints): the middle even in the HUD */
void hpcos_view_flare(int on);
void hpcos_view_string(int on);         /* around the text drawer 0x33870: one string, one piece */
void hpcos_view_queued(uint32_t before);   /* after 0x1A360 queued quads from slot `before` on */
void hpcos_view_flush(void);               /* before the batch is drawn */
#endif
