/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * view.c -- the picture's shape (Picture 4:3 / 16:9 / Screen). The title draws 4:3 only (its 16:9 code is dead: the
 * test 0xAE1F0 always answers no), so the port widens the view itself (Hor+; the shared 2D part is
 * engine/src/common/wideview.c). The hooks are in hooks.c.
 *
 * 3D. The main camera 0x50C1D4 holds the horizontal half-angles at +0 / +4 (the frustum test 0x34950 reads them) and
 * the aspect as a pair at +0xE4 / +0xE8 (the projection 0x11100 and the CPU projection 0x15540 read it). Each frame
 * the loop 0x13170 updates the world, then sets the projection (0x11100, from 0x131E0) and renders (0x35190, from
 * 0x131EB). The render 0x34D50 first runs the camera update 0x28230 again (game state: its camera modes set the FOV
 * from the aspect and save the camera for the render), then draws; the draw installs cameras into 0x50C1D4 with
 * 0x42990 (the world's own, saved by that update, or the front end's). The wide pass runs from the end of that camera
 * update to the render's return, and around the projection call alone: the aspect and both half-angles of a 4:3
 * camera in 0x50C1D4 are widened at its start and after each install, and the stock values are put back at its end.
 * Projection, frustum culling and the portal walk then agree, and what comes into view at the sides is drawn. Game
 * logic that reads the camera runs outside the pass and sees the stock 4:3 camera: the camera updates, the off-screen
 * test 0xF55D0 and the screen-to-world helper 0xF2960 (both check that the pass is closed, and get the stock angles if
 * not). A camera that is not 4:3 at the pass's start is logged (a leak of the wide view into the game).
 *
 * The "last drawn" stamp. The entity draws 0x20210 and 0x31E20 store the world step [0x51D130] in [entity+0xF8] when
 * their cull 0x39880 passes, and game logic reads "steps since drawn" (0xCCEE8, 0xCE1FB, 0xECFAA, 0x10BC41). The cull
 * of a draw therefore runs twice in the pass: the wide answer decides the draw, the stock answer the stamp. The cull
 * tests the camera of the entity's room (a heap copy that the render's room walk 0x49EB0 / 0x48A10 cuts from 0x50C1D4
 * to the portals it was seen through, so from the wide view); for the stock answer its window is cut to the stock
 * half-angles for the call (0x34950). When only the wide view sees an entity, the draw's writes that the stock game
 * would not have made are put back after the draw: the stamp, 0x31E20's flags at +0xE8, +0x114, +0x117, and the
 * Eurocom random pair (the draw runs the entity's own callback, which can draw from it; no such draw was seen). The
 * step-log replay at 4:3, 16:9, 16:10 and Screen gave the same game (docs/PORTING-hpcos.md, "Picture").
 *
 * 2D. All 2D quads go through 0x1A360 into one batch (quads of four 0x1C-byte vertices at 0x4A0D78, count
 * [0x4BCDF4]) in a 640x480 space, drawn by 0x1A630 once a frame. Each quad is marked when it is queued: the HUD
 * (0xAC370 and the screen objects 0x38A00 with the action buttons, from the world render) goes to the picture's edges,
 * each of its strings (the text drawer 0x33870) as one piece (a subtitle's justified words are far apart, and the 2D
 * grouping would send the first and last word to opposite edges); its text boxes (0xAC450) stay in the middle; the
 * lens flare (0x31930), placed with the widened camera already, stays; everything else (menus, the pause, the front
 * end's text) goes to the 4:3 middle. Full-width quads (the cutscene bars, fades) stay full width.
 *
 * Drawing only: no game state is read or written but the camera during the pass, the stamp and flags of an entity
 * only the wide view drew (put back), and the 2D vertices being drawn. */
#include <stdio.h>
#include <stdlib.h>
#include "recomp_funcs.h"
#include "common/wideview.h"
#include "hpcos_logic.h"
#include "view.h"

#define CAM         0x0050C1D4u   /* the main camera: +0/+4 horizontal half-angles, +0xE4/+0xE8 the aspect pair */
#define CAM_NUM     (CAM + 0xE4u)
#define CAM_DEN     (CAM + 0xE8u)
#define QUADS       0x004A0D78u   /* the 2D batch: 0x70 bytes a quad */
#define QUAD_COUNT  0x004BCDF4u
#define QUAD_MAX    1024u         /* the batch's room up to the count word */

static int s_log = -1;   /* HPCOS_VIEW_LOG=1: what the view does (dev) */

static int view_log(void)
{
    if (s_log < 0)
        s_log = getenv("HPCOS_VIEW_LOG") ? atoi(getenv("HPCOS_VIEW_LOG")) : 0;
    return s_log;
}

/* ---- 3D ---------------------------------------------------------------------------------------------------------- */

static struct {
    int open;            /* the pass: from the frame's projection to the render's return */
    int wide;            /* the camera in 0x50C1D4 is widened now */
    float wide_by;       /* the widening of this pass */
    float stock[3];      /* +0, +4, +0xE4 as the game set them */
    float widened[3];    /* what the pass wrote */
    unsigned only_wide;  /* entities drawn only by the wide view this pass (log) */
    unsigned rng;        /* random draws made inside the pass (log) */
    unsigned rng_kept;   /* wide-only draws whose random draws were taken back (log) */
    unsigned room_cams;  /* stock answers on a room's camera (log) */
} V;

static int s_depth;

static void widen_camera(void)
{
    V.wide = 0;
    if (V.wide_by == 1.0f || !hpcos_aspect_43(MEMF(CAM_NUM), MEMF(CAM_DEN)))
        return;
    V.stock[0] = MEMF(CAM);
    V.stock[1] = MEMF(CAM + 4);
    V.stock[2] = MEMF(CAM_NUM);
    V.widened[0] = hpcos_wide_angle(V.stock[0], V.wide_by);
    V.widened[1] = hpcos_wide_angle(V.stock[1], V.wide_by);
    V.widened[2] = V.stock[2] * V.wide_by;
    MEMF(CAM) = V.widened[0];
    MEMF(CAM + 4) = V.widened[1];
    MEMF(CAM_NUM) = V.widened[2];
    V.wide = 1;
}

/* The stock values back. Something in the render that rewrote a widened field (none seen) gets it narrowed again. */
static void unwiden_camera(void)
{
    int k;
    if (!V.wide)
        return;
    for (k = 0; k < 2; k++) {
        float a = MEMF(CAM + 4u * k);
        if (a == V.widened[k])
            MEMF(CAM + 4u * k) = V.stock[k];
        else {
            MEMF(CAM + 4u * k) = hpcos_wide_angle(a, 1.0f / V.wide_by);
            fprintf(stderr, "[view] the camera's angle %d changed in the pass (%g)\n", k, (double)a);
        }
    }
    if (MEMF(CAM_NUM) == V.widened[2])
        MEMF(CAM_NUM) = V.stock[2];
    else
        fprintf(stderr, "[view] the camera's aspect changed in the pass (%g): kept\n", (double)MEMF(CAM_NUM));
    V.wide = 0;
}

void hpcos_view_open(void)
{
    if (V.open)
        return;
    V.open = 1;
    V.wide_by = wv_wide();
    if (V.wide_by != 1.0f && !hpcos_aspect_43(MEMF(CAM_NUM), MEMF(CAM_DEN))) {
        static int said;
        if (said++ < 5)   /* a wide camera outside the pass would reach game logic: never seen */
            fprintf(stderr, "[view] the camera is not 4:3 at the pass's start (%g / %g)\n", (double)MEMF(CAM_NUM),
                    (double)MEMF(CAM_DEN));
    }
    widen_camera();
}

void hpcos_view_camera(void)
{
    if (V.open)
        widen_camera();   /* a camera was installed with its stock values: widen it in turn */
}

void hpcos_view_close(void)
{
    static unsigned frames;
    if (!V.open)
        return;
    unwiden_camera();
    V.open = 0;
    if (!view_log() || ++frames % 600 != 0)
        return;
    fprintf(stderr, "[view] passes %u-%u (wide x%.3f): %u entity draws only the wide view made (%u with random draws "
            "taken back), %u random draws inside the passes\n", frames - 599, frames, (double)V.wide_by, V.only_wide,
            V.rng_kept, V.rng);
    fprintf(stderr, "[view] stock answers on a room's camera: %u\n", V.room_cams);
    V.room_cams = 0;
    V.only_wide = 0;
    V.rng = 0;
    V.rng_kept = 0;
}

/* The stock half-angles in 0x50C1D4 for one call (and the wide ones back after it). */
static int stock_in(void)
{
    if (!V.open || !V.wide || MEMF(CAM) != V.widened[0] || MEMF(CAM + 4) != V.widened[1])
        return 0;
    MEMF(CAM) = V.stock[0];
    MEMF(CAM + 4) = V.stock[1];
    return 1;
}

static void wide_back(int was)
{
    if (!was)
        return;
    MEMF(CAM) = V.widened[0];
    MEMF(CAM + 4) = V.widened[1];
}

/* >0: frustum tests answer for the stock 4:3 view (the stamp's second cull, game logic) */
static int s_stock_calls;

int hpcos_view_logic_begin(const char *who)
{
    static int said;
    if (!V.open)
        return 0;
    if (said++ < 5)
        fprintf(stderr, "[view] %s ran inside the wide pass: it gets the stock 4:3 camera\n", who);
    s_stock_calls++;
    return 1 + stock_in();
}

void hpcos_view_logic_end(int was)
{
    if (!was)
        return;
    wide_back(was - 1);
    s_stock_calls--;
}

void hpcos_view_stock_calls(int on)
{
    s_stock_calls += on ? 1 : -1;
}

/* A frustum test 0x34950 (thiscall camera) in the pass, while stock answers are asked for. The entity draws test
 * against the camera of the entity's room, which the render's room walk (0x49EB0, 0x48A10) builds from 0x50C1D4 (so from
 * the wide view) and narrows to the portals it was seen through. Its stock 4:3 equal is the same window cut to the stock
 * half-angles: the walk only ever narrows the camera's window, and the stock one is narrower still. A window that is
 * then empty (seen only through a portal at the sides) culls. 0x50C1D4 itself gets its stock angles. The test is not
 * re-entered, so one saved pair is enough. */
static struct { uint32_t cam; float a0, a1; int on; } F;

void hpcos_view_frustum_begin(uint32_t cam)
{
    F.on = 0;
    if (!V.open || !V.wide || s_stock_calls <= 0 || !cam)
        return;
    F.cam = cam;
    F.a0 = MEMF(cam);
    F.a1 = MEMF(cam + 4);
    if (cam == CAM) {
        if (F.a0 != V.widened[0] || F.a1 != V.widened[1])
            return;
        MEMF(cam) = V.stock[0];
        MEMF(cam + 4) = V.stock[1];
    } else {
        float lo = F.a0 > V.stock[0] ? F.a0 : V.stock[0], hi = F.a1 < V.stock[1] ? F.a1 : V.stock[1];
        MEMF(cam) = lo;
        MEMF(cam + 4) = hi;
        V.room_cams++;
    }
    F.on = 1;
}

void hpcos_view_frustum_end(void)
{
    if (!F.on)
        return;
    MEMF(F.cam) = F.a0;
    MEMF(F.cam + 4) = F.a1;
    F.on = 0;
}

void hpcos_view_rng(uint32_t ret, int crt)
{
    static uint32_t seen[32];
    static int said;
    unsigned k;
    if (!V.open)
        return;
    if (crt && hpcos_view_only_wide() && !said++)   /* not seen: the C runtime's rand is only used by particle spawns */
        fprintf(stderr, "[view] the C runtime's rand drawn in a draw only the wide view made (from %08X)\n", ret);
    V.rng++;
    if (!view_log())
        return;
    for (k = 0; k < 32 && seen[k] && seen[k] != ret; k++)
        ;
    if (k < 32 && !seen[k]) {
        seen[k] = ret;
        fprintf(stderr, "[view] a random draw inside the pass, from %08X\n", ret);
    }
}

/* The entity draws (0x20210, 0x31E20), nested: the entity and what the draw may write to it, and the Eurocom random
 * pair (the draw calls the entity's own callback [entity+0x124], which can draw from it: 0xC0140, 0x1E980). A draw
 * inside one only the wide view made is one the stock game did not make either. */
#define RNG_A 0x001E15A8u
#define RNG_B 0x001E15ACu
#define DRAW_DEPTH 16
static struct { uint32_t ent, f8, e8, f114, rng_a, rng_b; uint8_t f117; int only_wide; } s_draw[DRAW_DEPTH];

void hpcos_view_draw_begin(uint32_t ent)
{
    if (s_depth < DRAW_DEPTH) {
        s_draw[s_depth].ent = ent;
        if (ent) {
            s_draw[s_depth].f8 = MEM32(ent + 0xF8);
            s_draw[s_depth].e8 = MEM32(ent + 0xE8);
            s_draw[s_depth].f114 = MEM32(ent + 0x114);
            s_draw[s_depth].f117 = MEM8(ent + 0x117);
        }
        s_draw[s_depth].rng_a = MEM32(RNG_A);
        s_draw[s_depth].rng_b = MEM32(RNG_B);
        s_draw[s_depth].only_wide = s_depth > 0 && s_draw[s_depth - 1].only_wide;
    }
    s_depth++;
}

void hpcos_view_draw_end(void)
{
    s_depth--;
    if (s_depth >= 0 && s_depth < DRAW_DEPTH && s_draw[s_depth].only_wide) {
        uint32_t ent = s_draw[s_depth].ent;
        if (ent) {
            MEM32(ent + 0xF8) = s_draw[s_depth].f8;
            MEM32(ent + 0xE8) = s_draw[s_depth].e8;
            MEM32(ent + 0x114) = s_draw[s_depth].f114;
            MEM8(ent + 0x117) = s_draw[s_depth].f117;
        }
        if (MEM32(RNG_A) != s_draw[s_depth].rng_a || MEM32(RNG_B) != s_draw[s_depth].rng_b)
            V.rng_kept++;
        MEM32(RNG_A) = s_draw[s_depth].rng_a;
        MEM32(RNG_B) = s_draw[s_depth].rng_b;
        V.only_wide++;
    }
    if (s_depth < 0)
        s_depth = 0;
}

int hpcos_view_only_wide(void)
{
    return s_depth > 0 && s_depth <= DRAW_DEPTH && s_draw[s_depth - 1].only_wide;
}

int hpcos_view_cull_twice(uint32_t ret)
{
    return V.open && V.wide_by != 1.0f && s_depth > 0 && s_depth <= DRAW_DEPTH
           && (ret == 0x00020271u || ret == 0x000202AFu || ret == 0x00031EC8u);
}

void hpcos_view_cull_stock(int wide_culled, int stock_culled)
{
    if (s_depth > 0 && s_depth <= DRAW_DEPTH && hpcos_keep_stamp(!wide_culled, !stock_culled))
        s_draw[s_depth - 1].only_wide = 1;
}

/* ---- the front end's shape -------------------------------------------------------------------------------------- */

extern double xbox_video_aspect(void);
extern void xbox_video_set_aspect(double want);

static double s_picture;   /* the Picture row's shape, put back when play begins */
static int s_shape_level = -1;

/* Once a present: the front end is drawn 4:3 with bars (hpcos_shape), play at the Picture row's shape. */
void hpcos_view_frame(void)
{
    int front = MEM32(0x00527B78u) == 51;
    if (s_picture == 0.0)
        s_picture = xbox_video_aspect();
    if (front == s_shape_level)
        return;
    s_shape_level = front;
    xbox_video_set_aspect(hpcos_shape(front ? 51u : 0u, s_picture));
    if (view_log())
        fprintf(stderr, "[view] %s: picture %.3f\n", front ? "front end" : "play", xbox_video_aspect());
}

/* The Picture row set a shape: kept for play, the front end stays 4:3. */
void hpcos_view_picture(void)
{
    s_picture = xbox_video_aspect();
    if (s_shape_level == 1)
        xbox_video_set_aspect(4.0 / 3.0);
}

/* ---- 2D ---------------------------------------------------------------------------------------------------------- */

enum { K_MIDDLE, K_HUD, K_FLARE };   /* then 3..255: a HUD string (hpcos_text_kind) */
static unsigned char s_kind[QUAD_MAX];
static int s_hud, s_flare, s_text, s_string;
static unsigned s_strings;

/* The HUD goes to the edges in play only (game mode state 4, not the front end, level 51): the front end draws it too
 * (its legal screen two empty tiles at the top, which moved apart show their edges). */
void hpcos_view_hud(int on)
{
    static unsigned char counted[8];   /* per open HUD call: whether it was in play */
    static int depth;
    if (on) {
        int play = MEM32(0x001E7FC0u) == 4 && MEM32(0x00527B78u) != 51;
        if (depth < 8)
            counted[depth] = (unsigned char)play;
        depth++;
        s_hud += play;
    } else if (depth > 0) {
        depth--;
        s_hud -= depth < 8 ? counted[depth] : 0;
    }
}

void hpcos_view_text(int on)
{
    s_text += on ? 1 : -1;
}

void hpcos_view_string(int on)
{
    if (on && s_string == 0)
        s_strings++;
    s_string += on ? 1 : -1;
}

void hpcos_view_flare(int on)
{
    s_flare += on ? 1 : -1;
}

void hpcos_view_queued(uint32_t before)
{
    uint32_t n = MEM32(QUAD_COUNT), k;
    unsigned char kind = s_flare > 0 ? K_FLARE
                       : s_hud <= 0 || s_text > 0 ? K_MIDDLE
                       : s_string > 0 ? hpcos_text_kind(s_strings) : K_HUD;
    for (k = before; k < n && k < QUAD_MAX; k++)
        s_kind[k] = kind;
}

static int hud_edges(void)
{
    return 1;
}

static const uint32_t k_frustum_rets[] = { 0 };   /* the 3D is widened above, not through wv_frustum */
const WideViewAddrs game_wideview_addrs = { k_frustum_rets, 0, 0, 640.0f, hud_edges, 0.0f };

/* A HUD string goes to its side as one piece: the words of a justified line (a subtitle) are far apart, and wideview's
 * grouping would send the outer ones to the picture's edges. */
static void place_string(uint32_t first, uint32_t nverts)
{
    float x0 = 1e9f, x1 = -1e9f, n0, n1;
    uint32_t k;
    for (k = 0; k < nverts; k++) {
        float x = MEMF(first + 0x1Cu * k);
        x0 = x < x0 ? x : x0;
        x1 = x > x1 ? x : x1;
    }
    n0 = x0;
    n1 = x1;
    if (!wv_span(&n0, &n1))
        return;
    for (k = 0; k < nverts; k++)
        MEMF(first + 0x1Cu * k) = hpcos_span_map(MEMF(first + 0x1Cu * k), x0, x1, n0, n1);
}

void hpcos_view_flush(void)
{
    uint32_t n = MEM32(QUAD_COUNT), from = 0, run;
    if (n == 0 || n > QUAD_MAX || wv_wide() == 1.0f)
        return;
    while ((run = hpcos_run(s_kind, n, from)) > 0) {
        if (view_log() >= 2) {   /* dev: the 2D runs of every 600th flush (HPCOS_VIEW_LOG=2) */
            static unsigned flushes;
            if (from == 0)
                flushes++;
            if (flushes % 600 == 0 || view_log() >= 3) {
                float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
                uint32_t k, at = QUADS + 0x70u * from;
                for (k = 0; k < run * 4u; k++) {
                    float x = MEMF(at + 0x1Cu * k), y = MEMF(at + 0x1Cu * k + 4);
                    x0 = x < x0 ? x : x0; x1 = x > x1 ? x : x1; y0 = y < y0 ? y : y0; y1 = y > y1 ? y : y1;
                }
                fprintf(stderr, "[view] 2D run kind %u, %u quads, x %.0f..%.0f y %.0f..%.0f\n", s_kind[from], run, x0, x1,
                        y0, y1);
            }
        }
        if (s_kind[from] > K_FLARE) {
            place_string(QUADS + 0x70u * from, run * 4u);
        } else if (s_kind[from] != K_FLARE) {
            if (s_kind[from] == K_MIDDLE)
                wv_middle(1);
            wv_flush_verts(QUADS + 0x70u * from, run * 4u, 0x1Cu, 4u);
            if (s_kind[from] == K_MIDDLE)
                wv_middle(0);
        }
        from += run;
    }
}
