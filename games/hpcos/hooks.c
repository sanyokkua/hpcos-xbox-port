/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hooks.c -- Harry Potter and the Chamber of Secrets' overrides of lifted functions. engine/tools/regen.sh passes this
 * file to the lifter: a `void sub_XXXXXXXX(void)` here replaces the lifted function, `extern void
 * sub_XXXXXXXX_gen(void);` keeps the lifted body under that name so a wrapper can call it. */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include "recomp_funcs.h"
#include "xdk/xdk_hooks.h"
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

/* Guest addresses the game's own C code answers for indirect calls (none). */
recomp_func_t recomp_lookup_manual(uint32_t va)
{
    (void)va;
    return (recomp_func_t)0;
}
