/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * pause.c -- the settings menu pauses the game with its own pause menu.
 *
 * The overlay (render thread) only records the request (overlay_host_pause). On the game thread, after the game's
 * XInputGetState (0x17743B) from its pad poll for pad 1 (the first port read with success: the host's pad sits on
 * port 2, state buffer 0x438698 + 22 * port), Start (XINPUT_GAMEPAD word 0x0010) is held until the game's
 * pause flag ([0x52FF3C] & 0x100) is set, at most 12 polls, then released for one poll; each poll gets a new packet
 * number. The game's pause check 0x4F0D0 runs in the in-play update once a frame and opens on Start's rising edge;
 * its menu closes on the next edge only, so holding Start does not close it again. Only when the game would open
 * it (hpcos_pause_block, the check's own conditions): in play (game mode state 4, not the front end), no save screen,
 * not loading, the screen not black, Harry not held by a scene (cutscenes, letterboxed prompts) and a level with a
 * pause. Elsewhere nothing is pressed and the log says why. Exit Game is the overlay's own quit (overlay_host_quit):
 * the game's own Quit only goes back to its title. */
#define RECOMP_GENERATED_CODE 1
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include "recomp_funcs.h"
#include "hpcos_logic.h"
#include "pause.h"

#define PAUSE_FLAGS  0x0052FF3Cu
#define LEVEL        0x00527B78u
#define LEVEL_TABLE  0x001E3DF4u   /* 0x18 bytes a level; +0: the level's info, its +0x14 bit 30: no pause */

static _Atomic uint32_t s_pause_gen;

void overlay_host_pause(int paused)
{
    if (paused)
        atomic_fetch_add(&s_pause_gen, 1);
}

static int block_now(void)
{
    HpcosPauseState s;
    uint32_t level = MEM32(LEVEL), info = level < 64 ? MEM32(LEVEL_TABLE + level * 0x18u) : 0;
    s.mode_state = MEM32(0x001E7FC0u);
    s.harry_flags = MEM32(0x005302A4u);
    s.pause_flags = MEM32(PAUSE_FLAGS);
    s.sub_mode = MEM32(0x001E7FA8u);
    s.level = level;
    s.fade = MEMF(0x0051E024u);
    s.loading = MEM32(0x0052FF7Cu);
    s.load_steps = (int32_t)MEM32(0x0052FF74u);
    s.level_no_pause = info && (MEM32(info + 0x14) & 0x40000000u) != 0;
    return hpcos_pause_block(&s);
}

void hpcos_pause_pad(uint32_t port, uint32_t state)
{
    static uint32_t done_gen, packet = 0x20000000u;
    static int phase, polls, pad1 = -1;      /* phase 1: Start held; 2: released this poll */
    uint32_t gen = atomic_load(&s_pause_gen);

    if (pad1 < 0)
        pad1 = (int)port;
    if ((int)port != pad1)
        return;
    if (phase == 0 && gen != done_gen) {
        int why = block_now();
        done_gen = gen;
        fprintf(stderr, "[pause] menu opened: %s (mode %u, level %u, Harry %08X, pause %08X)\n",
                hpcos_pause_reason(why), MEM32(0x001E7FC0u), MEM32(LEVEL), MEM32(0x005302A4u), MEM32(PAUSE_FLAGS));
        if (why == HPCOS_PAUSE_OK) {
            phase = 1;
            polls = 0;
            fprintf(stderr, "[pause] pressing the game's pause (Start)\n");
        } else
            fprintf(stderr, "[pause] the game goes on\n");
    }
    if (phase == 1) {
        if ((MEM32(PAUSE_FLAGS) & 0x100u) || ++polls > 12) {
            fprintf(stderr, (MEM32(PAUSE_FLAGS) & 0x100u) ? "[pause] the game's pause menu is up after %d polls\n"
                                                          : "[pause] no pause menu after %d polls\n", polls);
            phase = 2;
        } else {
            MEM16(state + 4) = (uint16_t)(MEM16(state + 4) | 0x0010u);
            MEM32(state) = ++packet;
            return;
        }
    }
    if (phase == 2) {
        MEM16(state + 4) = (uint16_t)(MEM16(state + 4) & ~0x0010u);
        MEM32(state) = ++packet;
        phase = 0;
    }
}
