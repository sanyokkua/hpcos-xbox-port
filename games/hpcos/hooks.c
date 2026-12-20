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
#include "hpcos.h"
#include "hpcos_logic.h"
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
        sl_pad_state(state);
        hpcos_cuts_pad(state);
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
    if (main_loop)
        hpcos_cuts_poll_end();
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
    sub_00112E20_gen();
    if (hpcos_fc_trace()) fprintf(stderr, "[fc] t%ld hook(%08X,%08X) from %08X -> %08X\n", sl_race_steps(), h, cb, ret, eax);
    hpcos_fc_hooked();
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

/* The other status polls end the hold too; in proof runs the read status poll waits for its read (filecache.c). */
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
void sub_00112BA0(void) { uint32_t ret = MEM32(esp), a0 = MEM32(esp + 4); hpcos_fc_moves_on(); sub_00112BA0_gen(); FC_POLL_TRACE("release"); }
extern void sub_001138B0_gen(void);
void sub_001138B0(void)
{
    uint32_t ret = MEM32(esp), a0 = MEM32(esp + 4);
    hpcos_fc_moves_on();
    sub_001138B0_gen();
    if (eax == 0)
        hpcos_cuts_loading();
    FC_POLL_TRACE("stream");
}

/* The loaders' callbacks: every callback of this shape in the title (a scan for cmp [esp+8],1 / mov [state],n / call
 * 0x112BA0): the boot loader's state [0x1BE8C8] and the level loader's [0x436F2C]. Written out one by one: the lifter
 * finds overrides by their definitions. */
extern void sub_000163E0_gen(void);
void sub_000163E0(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 4, 0, 0x00436F60u); else sub_000163E0_gen(); }
extern void sub_00016410_gen(void);
void sub_00016410(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 1, 0x00436F40u, 0); else sub_00016410_gen(); }
extern void sub_00016440_gen(void);
void sub_00016440(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 5, 0, 0); else sub_00016440_gen(); }
extern void sub_00016460_gen(void);
void sub_00016460(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 9, 0, 0x00436F60u); else sub_00016460_gen(); }
extern void sub_00016490_gen(void);
void sub_00016490(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 7, 0x00436F44u, 0); else sub_00016490_gen(); }
extern void sub_000164C0_gen(void);
void sub_000164C0(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x001BE8C8u, 8, 0, 0); else sub_000164C0_gen(); }
extern void sub_000164E0_gen(void);
void sub_000164E0(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 12, 0x00436F58u, 0); else sub_000164E0_gen(); }
extern void sub_00016510_gen(void);
void sub_00016510(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 15, 0, 0); else sub_00016510_gen(); }
extern void sub_00016530_gen(void);
void sub_00016530(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 20, 0, 0); else sub_00016530_gen(); }
extern void sub_00016550_gen(void);
void sub_00016550(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 19, 0, 0); else sub_00016550_gen(); }
extern void sub_00016570_gen(void);
void sub_00016570(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 17, 0x00436F5Cu, 0); else sub_00016570_gen(); }
extern void sub_000165A0_gen(void);
void sub_000165A0(void) { if (hpcos_loader_order_on()) hpcos_loader_cb(0x00436F2Cu, 18, 0, 0); else sub_000165A0_gen(); }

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

/* The save slot (picked at New Game; -1: "started without the save option"; a save scroll does nothing then, 0x80EB0).
 * The game systems' init (0x4ABF0, from the game mode's init 0x34D00) sets it to -1 with the rest; in play it is kept
 * (an owner's game, after the Burrow's End Day, had saving off and its scrolls did nothing). HPCOS_KEEP_SLOT=0: the
 * title's way. */
extern void sub_0004ABF0_gen(void);
void sub_0004ABF0(void)
{
    uint32_t slot = MEM32(HPCOS_SAVE_SLOT), link = MEM32(HPCOS_HARRY_LINK);
    int in_play = link && MEM32(link + 0xAC);
    sub_0004ABF0_gen();
    fprintf(stderr, "[save] game systems init: slot %d -> %d (in play: %d)\n", (int)slot, (int)MEM32(HPCOS_SAVE_SLOT),
            in_play);
    if (hpcos_keep_slot() && slot != 0xFFFFFFFFu && in_play) {
        MEM32(HPCOS_SAVE_SLOT) = slot;
        fprintf(stderr, "[save] slot %d kept\n", (int)slot);
    }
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
    sub_00018D40_gen();
}

/* Guest addresses the game's own C code answers for indirect calls (none). */
recomp_func_t recomp_lookup_manual(uint32_t va)
{
    (void)va;
    return (recomp_func_t)0;
}

