/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hooks.c -- Harry Potter and the Chamber of Secrets' overrides of lifted functions. engine/tools/regen.sh passes this
 * file to the lifter: a `void sub_XXXXXXXX(void)` here replaces the lifted function, `extern void
 * sub_XXXXXXXX_gen(void);` keeps the lifted body under that name so a wrapper can call it. */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include "recomp_funcs.h"
#include "xdk/xdk_hooks.h"
#include "common/steplock.h"
#include "devtools.h"
#include "hpcos.h"
#include "hpcos_logic.h"
#include "pause.h"
#include "view.h"
#include <stdio.h>
#include <stdlib.h>

/* ---- XDK library (bodies in engine/src/xdk) ----------------------------------------------------------------------
 * The title is built with XDK 5028. tools/sigmatch.py finds memmove, the vblank and PGRAPH handlers, the DAC palette
 * load, the DSP post and the AC'97 reset from HP1's XBE (XDK 5659), one match each; D3D_BlockOnTime (0x1359D0) has
 * other code inside (5028), so it was compared by hand. What the shared bodies read is the same in 5028 (2026-12-19):
 * the device global's +0x2C fence written and +0x30 GPU semaphore, two stdcall arguments; the D3D block's +0x1BC
 * retired flips and +0x1C0 vblank count; the DSP scratch [[[ecx+8]+0x10]] + 0x810; the AC'97 reset's call layout
 * (return offsets 0x14, 0x67, 0x6F; NABM block table 0x14DB74). */
extern void sub_001359D0_gen(void);   /* D3D: wait for a fence (D3D_BlockOnTime) */
extern void sub_00139080_gen(void);   /* D3D: vblank handler */
extern void sub_00139690_gen(void);   /* D3D: PGRAPH software-method handler */
extern void sub_00138AC2_gen(void);   /* D3D: load the DAC palette */
extern void sub_001465D2_gen(void);   /* DirectSound: post a command to the DSP */

static const XdkAddrs k_xdk = {
    .d3d_device_ptr = 0x00140888u,
    .ac97_nabm_table = 0x0014DB74u,
    .ds_lock = sub_00144510,
    .ds_unlock = sub_00144543,
    .ac97_rearm = sub_0014C9B7,
    .ac97_reset_va = 0x0014CBADu,
    .ac97_ret_lock = 0x14, .ac97_ret_rearm = 0x67, .ac97_ret_unlock = 0x6F,
};

void sub_00127A00(void) { xdk_memmove_cdecl(); }   /* the C runtime's memmove */
void sub_001359D0(void) { xdk_d3d_fence(&k_xdk, sub_001359D0_gen); }
void sub_00139080(void) { xdk_d3d_vblank(sub_00139080_gen); }
void sub_00139690(void) { xdk_d3d_pgraph(sub_00139690_gen); }
void sub_00138AC2(void) { xdk_d3d_dac_palette(sub_00138AC2_gen); }
void sub_001465D2(void) { xdk_dsound_dsp_post(sub_001465D2_gen); }
void sub_0014CBAD(void) { xdk_ac97_reset(&k_xdk); }

/* ---- the step lock (clock.c, engine/src/common/steplock.c) ------------------------------------------------------ */

/* D3D Swap (cdecl, flags; from the main loop at 0x13272 once a pass, and from the movie player and the fatal-error
 * screen): the lock's frame and the once-a-pass tools. */
extern void sub_00134D70_gen(void);
void sub_00134D70(void)
{
    if (MEM32(esp) == 0x00013277u && hpcos_cuts_hidden()) {   /* Skip Cutscenes: a pass not shown (tweaks.c) */
        sl_world_update(0);
        hpcos_cuts_pass_end(1);
        eax = MEM32(MEM32(0x00140888u) + 0x2010u);   /* the swap count, as Swap returns it */
        esp += 8;                                     /* the return address and the flags (stdcall) */
        return;
    }
    int main_loop = MEM32(esp) == 0x00013277u;
    hpcos_view_frame();
    sl_lock_swap();
    sl_world_update(0);
    hpcos_present_probe();
    sub_00134D70_gen();
    if (main_loop)
        hpcos_cuts_pass_end(0);
}

/* The level state machine (thiscall: the machine, state [+0x24]): its level init (state 3) is a level start. */
extern void sub_0004D850_gen(void);
void sub_0004D850(void)
{
    hpcos_level_state(ecx);
    sub_0004D850_gen();
}

/* The world step (thiscall, one argument), from the play states 4 and 5 (returns 0x4DAD1, 0x4DB29): the step log's
 * line, the stall and the shots, before the step. */
extern void sub_0004AEA0_gen(void);
void sub_0004AEA0(void)
{
    uint32_t ret = MEM32(esp);
    if (ret == 0x0004DAD1u || ret == 0x0004DB29u)
        sl_race_batch(0);
    sub_0004AEA0_gen();
}

/* XInputGetState (stdcall: handle, XINPUT_STATE*) from the pad poll 0x193E0 (return 0x1949F; port in ebx, state
 * buffers 0x438698 + 22 * port): the first port read with success is pad 1 (the host's pad sits on port 2) and feeds
 * the pad tools. Each new state buffer is logged once. */
extern void sub_0017743B_gen(void);
void sub_0017743B(void)
{
    static uint32_t seen[4];
    static int pad1 = -1;
    uint32_t state = MEM32(esp + 8), port = ebx, from_poll = MEM32(esp) == 0x0001949Fu, k;
    sub_0017743B_gen();
    if (!from_poll)
        return;
    for (k = 0; k < 4 && seen[k] != state; k++)
        if (!seen[k]) {
            seen[k] = state;
            fprintf(stderr, "[pad] XInputGetState: port %u, state buffer %08X, result %u\n", port, state, eax);
            break;
        }
    if (eax == 0 && pad1 < 0) {
        pad1 = (int)port;
        fprintf(stderr, "[pad] pad 1 is port %u\n", port);
    }
    if (eax == 0 && (int)port == pad1) {
        hpcos_pause_pad(state);   /* the settings menu's pause first: a recording keeps its Start press */
        sl_pad_state(state);
        hpcos_cuts_pad(state);    /* Skip Cutscenes after the replay wrote the state (tweaks.c) */
    }
}

/* The pad poll (from the main loop, return 0x1319A): Skip Cutscenes decides once a pass (tweaks.c). */
extern void sub_000193E0_gen(void);
void sub_000193E0(void)
{
    int main_loop = MEM32(esp) == 0x0001319Au;
    if (main_loop)
        hpcos_cuts_poll_begin();
    sub_000193E0_gen();
    if (main_loop) {
        hpcos_devtools_pass();   /* research switches (devtools.c), off unless set */
        hpcos_cuts_poll_end();
    }
}

/* Harry's update (thiscall, ecx = Harry): the position log, teleport and differential capture (devtools.c). */
extern void sub_00053710_gen(void);
void sub_00053710(void)
{
    hpcos_harry_update_pre();
    sub_00053710_gen();
    hpcos_harry_update_post();
}

/* The choice prompt's handlers (Harry's state: its entry and its update): no cut while one runs (tweaks.c). */
extern void sub_00054520_gen(void);
void sub_00054520(void) { hpcos_cuts_choice(); sub_00054520_gen(); }
extern void sub_000545B0_gen(void);
void sub_000545B0(void) { hpcos_cuts_choice(); sub_000545B0_gen(); }

/* ---- file cache and loaders (filecache.c) ------------------------------------------------------------------------ */

extern void sub_001133F0_gen(void);   /* queue a read (request, buffer...) */
void sub_001133F0(void)
{
    uint32_t ret = MEM32(esp), a0 = MEM32(esp + 4), a1 = MEM32(esp + 8);
    sub_001133F0_gen();
    if (hpcos_fc_trace()) fprintf(stderr, "[fc] t%ld queue(%08X,%08X) from %08X -> %08X\n", sl_race_steps(), a0, a1, ret, eax);
}

extern void sub_00113090_gen(void);   /* every queue function allocates its request here */
void sub_00113090(void)
{
    hpcos_fc_request_alloc();
    sub_00113090_gen();
}

extern void sub_00112E20_gen(void);   /* hook a callback to a request */
void sub_00112E20(void)
{
    uint32_t ret = MEM32(esp), h = MEM32(esp + 4), cb = MEM32(esp + 8);
    hpcos_fc_callback_out(h, cb);    /* before: the hook calls the callback at once when the read is done */
    sub_00112E20_gen();
    if (hpcos_fc_trace()) fprintf(stderr, "[fc] t%ld hook(%08X,%08X) from %08X -> %08X\n", sl_race_steps(), h, cb, ret, eax);
    hpcos_fc_hooked();
    hpcos_fc_loader_sync(h, cb);     /* proof runs: a loader's callback has run before the pass goes on */
}

extern void sub_00114EB0_gen(void);   /* called at the top of the worker's loop (return 0x1125DE), before its lock */
void sub_00114EB0(void)
{
    if (MEM32(esp) == 0x001125DEu)
        hpcos_fc_worker_top();
    sub_00114EB0_gen();
}

/* The worker's wait for work (from 0x112636 when its queue is empty, return 0x11263B): WaitForSingleObject(event)
 * with a timeout (filecache.c) instead of INFINITE. Other callers keep INFINITE. */
extern void sub_0010E5D2(void);       /* WaitForSingleObject, stdcall */
void sub_00114A10(void)
{
    uint32_t ret = MEM32(esp), h = MEM32(MEM32(esp + 4) + 4);
    esp -= 4; MEM32(esp) = ret == 0x0011263Bu ? hpcos_fc_wait_ms() : 0xFFFFFFFFu;
    esp -= 4; MEM32(esp) = h;
    esp -= 4; MEM32(esp) = 0x00114A1Fu;     /* the title's own return address after its call */
    sub_0010E5D2();                         /* pops the return address and the 2 arguments */
    esp += 4;                               /* our own return */
}

/* The other status polls end the hold too; in proof runs the read status poll and the stream poll wait for their reads
 * (filecache.c). */
#define FC_POLL_TRACE(name) \
    if (hpcos_fc_trace() > 1) fprintf(stderr, "[fc] t%ld " name "(%08X) from %08X -> %08X\n", sl_race_steps(), a0, ret, eax)
extern void sub_001129D0_gen(void);
void sub_001129D0(void)
{
    uint32_t ret = MEM32(esp), a0 = MEM32(esp + 4);
    int n = 0;
    hpcos_fc_moves_on();
    sub_001129D0_gen();
    while (eax == 0 && hpcos_sync_wait(n++, "file-cache read")) {   /* proof runs: until the read is done */
        esp -= 4; MEM32(esp) = ret;
        sub_001129D0_gen();
    }
    if (eax == 0)
        hpcos_cuts_loading();
    FC_POLL_TRACE("status");
}
extern void sub_00112BA0_gen(void);
void sub_00112BA0(void)
{
    uint32_t ret = MEM32(esp), a0 = MEM32(esp + 4);
    hpcos_fc_moves_on();
    sub_00112BA0_gen();
    FC_POLL_TRACE("release");
}
/* The stream reader's chunk callback (cdecl, on the worker): releases its chunk and queues and hooks the next one
 * until the stream is read. Counted out after it returns, so the count holds while it chains (filecache.c). */
extern void sub_001136C0_gen(void);
void sub_001136C0(void) { sub_001136C0_gen(); hpcos_fc_callback_in(); }
extern void sub_001138B0_gen(void);
void sub_001138B0(void)
{
    uint32_t ret = MEM32(esp), a0 = MEM32(esp + 4);
    int n = 0, how;
    hpcos_fc_moves_on();
    sub_001138B0_gen();
    how = hpcos_stream_sync(a0);     /* proof runs: as a quiet run sees it (filecache.c) */
    if (how == HPCOS_STREAM_FIRST)
        eax = 0;                     /* the poll has no side effect: it reports again at the next one */
    while (how == HPCOS_STREAM_WAIT && eax == 0 && hpcos_sync_wait(n++, "stream read")) {
        esp -= 4; MEM32(esp) = ret;
        sub_001138B0_gen();
    }
    if (eax == 0)
        hpcos_cuts_loading();
    FC_POLL_TRACE("stream");
}

/* The loaders' callbacks: every callback of this shape in the title (a scan for cmp [esp+8],1 / mov [state],n / call
 * 0x112BA0): the boot loader's state [0x1BE8C8] and the level loader's [0x436F2C]. Written out one by one: the lifter
 * finds overrides by their definitions. Each counts its callback in after it ran (filecache.c hpcos_fc_pending). */
extern void sub_000163E0_gen(void);
void sub_000163E0(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 4, 0, 0x00436F60u); else sub_000163E0_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_00016410_gen(void);
void sub_00016410(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 1, 0x00436F40u, 0); else sub_00016410_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_00016440_gen(void);
void sub_00016440(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 5, 0, 0); else sub_00016440_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_00016460_gen(void);
void sub_00016460(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 9, 0, 0x00436F60u); else sub_00016460_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_00016490_gen(void);
void sub_00016490(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 7, 0x00436F44u, 0); else sub_00016490_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_000164C0_gen(void);
void sub_000164C0(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 8, 0, 0); else sub_000164C0_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_000164E0_gen(void);
void sub_000164E0(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 12, 0x00436F58u, 0); else sub_000164E0_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_00016510_gen(void);
void sub_00016510(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 15, 0, 0); else sub_00016510_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_00016530_gen(void);
void sub_00016530(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 20, 0, 0); else sub_00016530_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_00016550_gen(void);
void sub_00016550(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 19, 0, 0); else sub_00016550_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_00016570_gen(void);
void sub_00016570(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 17, 0x00436F5Cu, 0); else sub_00016570_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }
extern void sub_000165A0_gen(void);
void sub_000165A0(void) { uint32_t id = MEM32(esp + 4); if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 18, 0, 0); else sub_000165A0_gen(); hpcos_fc_callback_in(); hpcos_fc_loader_in(id); }

/* ---- saves ------------------------------------------------------------------------------------------------------- */

/* HPCOS_SAVE_LOG=1: free space for a save (0x16D40 -> 1 enough), blocks short (0x18AD0(blocks) -> needed - free), saves
 * whose name is not POTTER A/B/C (0x18570, normally 0). */
extern void sub_00016D40_gen(void);
void sub_00016D40(void)
{
    uint32_t ret = MEM32(esp);
    sub_00016D40_gen();
    if (hpcos_save_log()) fprintf(stderr, "[save] enough space for a save? %d (from %08X)\n", (int)eax, ret);
}
extern void sub_00018AD0_gen(void);
void sub_00018AD0(void)
{
    uint32_t ret = MEM32(esp), need = MEM32(esp + 4);
    sub_00018AD0_gen();
    if (hpcos_save_log()) fprintf(stderr, "[save] blocks: need %u, short by %d (from %08X)\n", need, (int)eax, ret);
}
extern void sub_00018570_gen(void);
void sub_00018570(void)
{
    uint32_t ret = MEM32(esp);
    sub_00018570_gen();
    if (hpcos_save_log()) fprintf(stderr, "[save] saves with other names: %d (from %08X)\n", (int)eax, ret);
}

/* ---- tweaks ------------------------------------------------------------------------------------------------------ */

/* The movie player (cdecl: name, may-skip flag; the callers ignore the result). Skip Logo Movies (HPCOS_SKIP_LOGOS,
 * read at start): the Warner Bros. and EA logos are not played, everything else is. */
extern void sub_00018D40_gen(void);
void sub_00018D40(void)
{
    static int on = -1;
    uint32_t name_va = MEM32(esp + 4);
    if (on < 0) {
        const char *e = getenv("HPCOS_SKIP_LOGOS");
        on = e && *e == '1';
    }
    if (on && name_va >= 0x10000u && hpcos_logo_movie((const char *)XBOX_PTR(name_va))) {
        fprintf(stderr, "[logos] %.40s not played (Skip Logo Movies)\n", (const char *)XBOX_PTR(name_va));
        eax = 0;
        esp += 4;
        return;
    }
    hpcos_apu_movie(1);   /* proof runs: the APU back on the wall clock while a movie plays (tweaks.c) */
    sub_00018D40_gen();
    hpcos_apu_movie(0);
}

/* D3D GetDisplayFieldStatus (stdcall: D3DFIELD_STATUS*; +0 Field, +4 VBlankCount), called only by the XMV movie
 * library: its pictures are due by the vblank count (hpcos_field_status). */
extern void sub_00133790_gen(void);
void sub_00133790(void)
{
    uint32_t status = MEM32(esp + 4);
    sub_00133790_gen();
    hpcos_field_status(status);
}

/* ---- the settings menu's pause (pause.c) ------------------------------------------------------------------------- */

/* ---- Picture 16:9 / Screen (view.c) ------------------------------------------------------------------------------ */

/* The projection (no arguments): from the frame loop (return 0x131E5) it is built from the wide view, alone. */
extern void sub_00011100_gen(void);
void sub_00011100(void)
{
    int frame = MEM32(esp) == 0x000131E5u;
    if (frame)
        hpcos_view_open();
    sub_00011100_gen();
    if (frame)
        hpcos_view_close();
}

/* The camera update (cdecl: the camera manager 0x50C0E8): the render 0x34D50 runs it first (return 0x34D66) with the
 * stock camera, as the world update does; the wide pass starts after it. */
extern void sub_00028230_gen(void);
void sub_00028230(void)
{
    int render = MEM32(esp) == 0x00034D66u;
    sub_00028230_gen();
    if (render)
        hpcos_view_open();
}

/* The render (no arguments, from the frame loop 0x131EB): the wide pass ends with it. */
extern void sub_00035190_gen(void);
void sub_00035190(void)
{
    sub_00035190_gen();
    hpcos_view_close();
}

/* A camera installed into 0x50C1D4 (thiscall: the camera object): widened in turn during the pass. */
extern void sub_00042990_gen(void);
void sub_00042990(void)
{
    sub_00042990_gen();
    hpcos_view_camera();
}

/* The frustum test (thiscall camera; matrix or 0, sphere, scale; 1 = visible): the stock answers asked for below get
 * the stock 4:3 window for the call (view.c). */
extern void sub_00034950_gen(void);
void sub_00034950(void)
{
    hpcos_view_frustum_begin(ecx);
    sub_00034950_gen();
    hpcos_view_frustum_end();
}

/* The entity cull (thiscall entity; camera or 0, matrix or 0; 1 = culled). In an entity draw during the pass it runs
 * a second time for the stock 4:3 view: that answer is the one the "last drawn" stamp keeps. */
extern void sub_00039880_gen(void);
void sub_00039880(void)
{
    uint32_t sp = esp, ret = MEM32(esp), cam = MEM32(esp + 4), mat = MEM32(esp + 8), self = ecx;
    int twice = hpcos_view_cull_twice(ret);
    sub_00039880_gen();
    if (twice && eax == 0) {
        uint32_t wide = eax;
        esp = sp;
        MEM32(esp) = ret;
        MEM32(esp + 4) = cam;
        MEM32(esp + 8) = mat;
        ecx = self;
        hpcos_view_stock_calls(1);
        sub_00039880_gen();
        hpcos_view_stock_calls(0);
        hpcos_view_cull_stock(0, eax != 0);
        eax = wide;
    }
}

/* The entity draws (0x20210 thiscall, 0x31E20 cdecl; the entity first): what the draw stamps on an entity only the
 * wide view drew is put back after it. */
extern void sub_00020210_gen(void);
void sub_00020210(void) { hpcos_view_draw_begin(MEM32(esp + 4)); sub_00020210_gen(); hpcos_view_draw_end(); }
extern void sub_00031E20_gen(void);
void sub_00031E20(void) { hpcos_view_draw_begin(MEM32(esp + 4)); sub_00031E20_gen(); hpcos_view_draw_end(); }

/* Game logic that reads the camera (the off-screen test, the screen-to-world helper): the stock 4:3 angles. */
extern void sub_000F55D0_gen(void);
void sub_000F55D0(void) { int was = hpcos_view_logic_begin("the off-screen test 0xF55D0"); sub_000F55D0_gen(); hpcos_view_logic_end(was); }
extern void sub_000F2960_gen(void);
void sub_000F2960(void) { int was = hpcos_view_logic_begin("the screen-to-world helper 0xF2960"); sub_000F2960_gen(); hpcos_view_logic_end(was); }

/* The two random generators (the Eurocom pair 0x351F0 / 0x35230, the C runtime's rand 0x127747): draws made inside
 * the pass are counted (HPCOS_VIEW_LOG); a wide-only draw's Eurocom draws are taken back (view.c). */
extern void sub_000351F0_gen(void);
void sub_000351F0(void) { uint32_t r = MEM32(esp); hpcos_view_rng(r, 0); sub_000351F0_gen(); hpcos_rand_trace(0, r); }
extern void sub_00035230_gen(void);
void sub_00035230(void) { uint32_t r = MEM32(esp); hpcos_view_rng(r, 0); sub_00035230_gen(); hpcos_rand_trace(1, r); }
extern void sub_00127747_gen(void);
void sub_00127747(void) { hpcos_view_rng(MEM32(esp), 1); sub_00127747_gen(); }

/* 2D: the HUD (0xAC370, and the screen objects 0x38A00 with the action buttons, from the world render in play, not from
 * its scroll menu) goes to the edges, each of its strings
 * (the text drawer 0x33870) as one piece, but its text boxes (0xAC450) to the middle; the lens flare (0x31930) stays
 * where the wide camera put it; the rest goes to the 4:3 middle. Each quad is marked when 0x1A360 queues it and placed
 * at the flush. */
extern void sub_000AC370_gen(void);
void sub_000AC370(void) { hpcos_view_hud(1); sub_000AC370_gen(); hpcos_view_hud(0); }
extern void sub_00038A00_gen(void);   /* the screen objects' 2D ([0x51E040] list, callback +0xCC): the action buttons */
void sub_00038A00(void)
{
    int hud = hpcos_objects_hud(MEM32(esp));   /* not the in-play scroll menu's check boxes */
    if (hud)
        hpcos_view_hud(1);
    sub_00038A00_gen();
    if (hud)
        hpcos_view_hud(0);
}
extern void sub_00033870_gen(void);
void sub_00033870(void) { hpcos_view_string(1); sub_00033870_gen(); hpcos_view_string(0); }
extern void sub_000AC450_gen(void);
void sub_000AC450(void) { hpcos_view_text(1); sub_000AC450_gen(); hpcos_view_text(0); }
extern void sub_00031930_gen(void);
void sub_00031930(void) { hpcos_view_flare(1); sub_00031930_gen(); hpcos_view_flare(0); }
extern void sub_0001A360_gen(void);
void sub_0001A360(void) { uint32_t n = MEM32(0x004BCDF4u); sub_0001A360_gen(); hpcos_view_queued(n); }
extern void sub_0001A630_gen(void);
void sub_0001A630(void) { hpcos_view_flush(); sub_0001A630_gen(); }

/* Guest addresses the game's own C code answers for indirect calls (none). */
recomp_func_t recomp_lookup_manual(uint32_t va)
{
    (void)va;
    return (recomp_func_t)0;
}
