/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * clock.c -- the step lock's addresses for this game (engine/src/common/steplock.c), on by default; HPCOS_STEPLOCK=0
 * turns it off for comparisons.
 *
 * The world is frame-locked: the main loop 0x13170 polls the pads (0x193E0), runs the logic 0x35110 (one world step
 * 0x4AEA0 in a level's play states), draws and presents (D3D Swap 0x134D70, called at 0x13272) once a pass, with no
 * clock, no measured dt and no catch-up. Every per-second quantity is a pass count over the constant 60.0 at
 * [0x51E088] (never changed here). The game asks for the presentation interval ONE (D3D's word [0x1407EC], logged at
 * run time), so one pass is one vblank, as on the Xbox. The lock has no timer to drive: it paces the flips to the
 * console's 59.94 Hz (a 60.00 Hz host vblank shows about one frame in a thousand twice) and counts one virtual vblank
 * per Swap for the proof tools.
 *
 * Proof tools (HPCOS_STEP_LOG, HPCOS_PAD_RECORD / _REPLAY / _STEPS / _FROM, HPCOS_SEED, HPCOS_STALL, HPCOS_SHOT_STEPS
 * with HPCOS_SHOT_DIR; steplock.c). A level start is the level init, state 3 of the level state machine 0x4D850
 * (the first pass after its load, before its first world step), for levels that run world steps (the front end, whose
 * descriptor has flag bit 9, runs its handler only: not a level start). There HPCOS_SEED=<hex> seeds both generators:
 * the Eurocom pair [0x1E15A8]/[0x1E15AC] (a = seed, b = its initial value; draws 0x351F0, 0x35230) and the main
 * thread's C runtime rand() state (its thread data block via 0x12A8D8, +0x14). Without the seed the pair carries
 * the boot's and the front end's draws (the loading screen's noise textures draw it per loading render, 0x1B7B0).
 *
 * Step log: one line per world step call (0x4AEA0 from the play states, return 0x4DAD1 / 0x4DB29, before the step;
 * paused passes too): world steps [0x51D12C], level [0x527B78], camera mode [0x50C2E4], the Eurocom pair, the main
 * thread's rand() state, and Harry's position (his object [[0x530408]+0xAC], +0x14/+0x18/+0x1C as hex).
 * HPCOS_SEED_PASSES=<n> (with the seed): the pass counters [0x51D130], [0x51DD98], [0x51DEA8] set to n there too. They
 * count every pass since the game mode's init, the front end's included (how many depends on the menu path and the
 * host's timing, 829-838 at the Burrow in 2026-12-20 runs), and game logic reads them (the draw stamps' age, timers
 * stored as counter + n, particle phases by its bits): two runs compare from the level start only with them equal.
 * Pad tools: pad 1's reads (XInputGetState from the pad poll, port 0) are recorded and replayed by their count since the
 * level's first world step. */
#define RECOMP_GENERATED_CODE 1
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "recomp_funcs.h"
#include "../common/movie_clock.h"
#include "common/steplock.h"
#include "hpcos.h"
#include "hpcos_logic.h"

#define EUROCOM_A    0x001E15A8u
#define EUROCOM_B    0x001E15ACu
#define WORLD_STEPS  0x0051D12Cu
#define LEVEL        0x00527B78u
#define CAMERA_MODE  0x0050C2E4u
#define PRESENT_WORD 0x001407ECu
#define PASSES       0x0051D130u   /* passes the game mode updated (draw stamps [obj+0xF8], timers, particle phases) */
#define UPDATES      0x0051DD98u   /* game updates (0x35140) */
#define RENDERS      0x0051DEA8u   /* world renders (0x351D3) */
#define LEVEL_DESC   0x001E3DF4u   /* 24-byte rows by level: +0 the descriptor (its flags at +0x14) */

static uint32_t s_crt;             /* the main thread's C runtime data block (rand state at +0x14); 0 not read */

static int guest_heap(uint32_t va)
{
    return (va >= 0x00010000u && va < 0x08000000u) || (va >= 0x80000000u && va < 0x84000000u);
}

static uint32_t harry(void)
{
    uint32_t link = MEM32(HPCOS_HARRY_LINK), obj = guest_heap(link) ? MEM32(link + 0xAC) : 0;
    return guest_heap(obj) ? obj : 0;
}

static void hpcos_step_fields(FILE *log)
{
    uint32_t h = harry();
    fprintf(log, "w%u lv%u cam%u eu%08x,%08x crt%08x", MEM32(WORLD_STEPS), MEM32(LEVEL), MEM32(CAMERA_MODE),
            MEM32(EUROCOM_A), MEM32(EUROCOM_B), s_crt ? MEM32(s_crt + 0x14) : 0);
    if (h)
        fprintf(log, " harry %08x,%08x,%08x", MEM32(h + 0x14), MEM32(h + 0x18), MEM32(h + 0x1C));
}

static void hpcos_seed(uint32_t seed)
{
    uint32_t a, b;
    const char *passes = getenv("HPCOS_SEED_PASSES");
    fprintf(stderr, "[lock] level start: the pass counters %u %u %u\n", MEM32(PASSES), MEM32(UPDATES), MEM32(RENDERS));
    hpcos_eurocom_seed(seed, &a, &b);
    MEM32(EUROCOM_A) = a;
    MEM32(EUROCOM_B) = b;
    if (s_crt)
        MEM32(s_crt + 0x14) = seed;
    if (passes && *passes) {
        uint32_t n = (uint32_t)strtoul(passes, NULL, 10);
        MEM32(PASSES) = MEM32(UPDATES) = MEM32(RENDERS) = n;
        fprintf(stderr, "[lock] level start: the pass counters set to %u\n", n);
    }
}

const StepLockAddrs game_steplock_addrs = {
    .present_word = PRESENT_WORD,
    .locked_rate = 61, .swap_frames = 1, .pace_ntsc = 1, .pad_by_poll = 1,
    .step_fields = hpcos_step_fields, .seed = hpcos_seed,
};

/* The C runtime's _getptd (0x12A8D8, cdecl, no arguments: the calling thread's data block), called as rand() does. */
static uint32_t crt_block(void)
{
    uint32_t sa = eax, sc = ecx, sd = edx, r;
    esp -= 4; MEM32(esp) = 0;   /* return address */
    sub_0012A8D8();             /* pops it */
    r = eax;
    eax = sa; ecx = sc; edx = sd;
    return r;
}

static int proof_run(void)
{
    static int on = -1;
    if (on < 0)
        on = getenv("HPCOS_STEP_LOG") || getenv("HPCOS_SEED");
    return on;
}

void hpcos_level_state(uint32_t machine)
{
    uint32_t level = MEM32(LEVEL), desc;
    if (MEM32(machine + 0x24) != 3)
        return;
    desc = MEM32(LEVEL_DESC + 24u * level);
    if (!guest_heap(desc) || !hpcos_level_has_world(MEM32(desc + 0x14))) {
        if (proof_run())
            fprintf(stderr, "[lock] level %u init: no world steps (not a level start)\n", level);
        return;
    }
    if (proof_run() && !s_crt)
        s_crt = crt_block();
    if (proof_run())
        fprintf(stderr, "[lock] level %u init (world step %u)\n", level, MEM32(WORLD_STEPS));
    sl_race_start();
    sl_race_load();
    hpcos_apu_lock_start();   /* proof runs (tweaks.c) */
}

void hpcos_present_probe(void)
{
    static uint32_t last = 0xFFFFFFFFu;
    if (MEM32(PRESENT_WORD) != last) {
        last = MEM32(PRESENT_WORD);
        fprintf(stderr, "[lock] the game's present interval [0x1407EC] = 0x%08X\n", last);
    }
}

/* The movie's vblank count and field (common/movie_clock.h), on the clock behind rdtsc. Proof runs (HPCOS_SEED) keep D3D's
 * own, so recordings replay as before. */
void hpcos_field_status(uint32_t status)
{
    static MovieClock movie;
    static uint32_t last;
    struct timespec t;
    uint32_t v;
    int first = !movie.started;
    if (getenv("HPCOS_SEED"))
        return;
    clock_gettime(CLOCK_MONOTONIC, &t);
    v = movie_clock_count(&movie, (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u, MEM32(status + 4));
    MEM32(status) = movie_clock_field(MEM32(status), first ? v : last, v);
    MEM32(status + 4) = v;
    last = v;
}
