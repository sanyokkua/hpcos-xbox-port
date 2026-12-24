/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * tweaks.c -- Skip Cutscenes (HPCOS_SKIP_CUTSCENES, the Tweaks row in options.cpp, live; off by default).
 *
 * With it on, Start or Back in a cutscene makes the cutscene run to its own end, fast and silent. Nothing of it is
 * cut: the main loop 0x13170 runs pass after pass as always (pad read, game update, world render: the render draws
 * from the game's random pair, so it stays), only most passes are not shown: D3D Swap 0x134D70 is left out and the
 * NV2A executor drops their draws (nv2a_pb_skip_draws), so the passes follow each other as fast as the host runs
 * them. One picture every 0.1 s shows the cut going by. The press that starts it is not given to the game (the
 * retail cut skip and the pause menu read Start and Back); Start and Back stay taken out while it runs and until
 * let go.
 *
 * Two clocks the game reads outside its passes are kept in step with the passes, so the game does exactly what it
 * does at its own speed (the step log is identical, world step by world step):
 * - the APU: the game's sound emitters poll their sounds' end (0x415A0 -> 0x1D230) and then draw their next sound
 *   from the random pair; the APU's clock follows the passes while it runs (mcpx_apu_ff_*, its blocks counted from
 *   the start), one console frame of sound produced per pass, the pass waiting for it;
 * - file loads: a cut in two parts loads the next part between them (the boot loader at 0x1BE8C8, one read a pass,
 *   each read's callback setting its next state; the stream reader 0x1136C0 chaining 8 KB chunks). Each pass ends
 *   once every such callback hooked so far has come (filecache.c hpcos_fc_pending), as at the game's own speed,
 *   where a read is done well within a console frame: how many passes the load takes no longer depends on how fast
 *   the host reads (HPCOS_FC_DELAY_US, a slow disk, proves it). A hidden pass while a read is not done or a loader
 *   runs also lasts a console frame (time for what is not counted, as the music streamer's reads).
 * The sound is muted while it runs (xa2_set_mute). Speech is played at the passes' rate, so the cut's lines end
 * with it, as without the skip (voice logs: the same voices on at the cut's end).
 *
 * In a cut, when it starts and when it stops: hpcos_logic.h hpcos_cut_read. It stops at the first pad read out of
 * the cut (back in play, paused, saving, a level change, a choice prompt), and at once with the row turned off.
 *
 * Dev switches: HPCOS_SKIP_CUTSCENES_AUTO=1 starts it at every cut as a press would (for proofs: the same pad input
 * with and without it); HPCOS_SKIP_CUTSCENES_LOG=1 logs each start and stop (world step, passes, passes per
 * second, wall time), =2 every pass too (shown, the loads, the callbacks out, the APU's lag). */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "recomp_funcs.h"
#include "hpcos.h"
#include "hpcos_logic.h"

void xa2_set_mute(int on);   /* apu_xaudio2.h */
void xa2_pause(int on);      /* 0: the output runs, with its queue emptied */
int xbox_nv2a_pb_idle(void);                 /* kernel/xbox_memory_layout.h */
extern volatile int nv2a_pb_skip_draws;
void mcpx_apu_ff_start(void);                /* apu/apu.h */
void mcpx_apu_ff_advance(int64_t us);
int64_t mcpx_apu_ff_behind_us(void);
int mcpx_apu_ff_ready(void);
void mcpx_apu_ff_stop(void);
extern int xbox_gil_suspend(void);
extern void xbox_gil_resume(int depth);
extern long xbox_cs_held(void);

#define CAMERA_MODE  0x0050C2E4u
#define CONTROL      0x005302A4u
#define PAUSE        0x0052FF3Cu
#define SAVE_FLOW    0x001E7FA8u
#define NEXT_LEVEL   0x00527B94u
#define LEVEL        0x00527B78u
#define GAME_MODE    0x001E7FC0u
#define WORLD_STEPS  0x0051D12Cu
#define BOOT_LOADER  0x001BE8C8u   /* the boot loader's state (filecache.c): 2 idle */
#define BOOT_LOADER_IDLE 2u
#define LEVEL_LOADER 0x00436F2Cu   /* the level loader's state: 0 idle */

/* hpcos_skip_cutscenes: defined with the row (options.cpp); -1 until the settings load. */

static int env_on(const char *name)
{
    const char *e = getenv(name);
    return e && *e == '1';
}

/* HPCOS_SKIP_CUTSCENES_LOG: 1 each start and stop, 2 every pass too. */
static int cut_log(void)
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("HPCOS_SKIP_CUTSCENES_LOG");
        on = e && (*e == '1' || *e == '2') ? *e - '0' : 0;
    }
    return on;
}

static uint64_t now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

static int skip_on(void)
{
    if (hpcos_skip_cutscenes < 0)
        hpcos_skip_cutscenes = env_on("HPCOS_SKIP_CUTSCENES");
    return hpcos_skip_cutscenes;
}

static void late(const char *what, long n);

static HpcosCutSkip s_k;
static int s_choice;                 /* a choice prompt's handler ran since the last read */
static int s_read;                   /* pad 1 was read in this poll */
static uint16_t s_prev;              /* pad 1's last raw buttons */
static int s_present = 1;            /* this pass is shown */
static unsigned long s_passes;       /* passes since the start */
static uint64_t s_t0, s_shown;       /* the start, the last picture (us) */
static uint32_t s_w0;

static void state(HpcosCutState *s)
{
    s->camera = MEM32(CAMERA_MODE);
    s->control = MEM32(CONTROL);
    s->pause = MEM32(PAUSE);
    s->save = MEM32(SAVE_FLOW);
    s->next_level = MEM16(NEXT_LEVEL);
    s->level = MEM32(LEVEL);
    s->mode = MEM32(GAME_MODE);
    s->choice = s_choice;
}

static int s_apu_lock;   /* the APU is on the game's presents for the rest of the run (proof runs, from the first level) */

/* The APU's clock on ours from now (its blocks counted from here), before the first pass on it. */
static void apu_clock_start(void)
{
    uint64_t t0 = now_us();
    int depth;
    mcpx_apu_ff_start();
    depth = xbox_gil_suspend();
    while (!mcpx_apu_ff_ready() && now_us() - t0 < 100000u) {   /* its blocks on our clock before the first pass */
        struct timespec d = { 0, 50000L };
        nanosleep(&d, NULL);
    }
    xbox_gil_resume(depth);
    if (!mcpx_apu_ff_ready())
        late("the APU's start", 0);
}

static void started(void)
{
    xa2_set_mute(1);                 /* before the switch: no block of the skip is heard */
    if (!s_apu_lock)                 /* with the lock the APU is on the passes already */
        apu_clock_start();
    s_passes = 0;
    s_t0 = now_us();
    s_shown = 0;
    s_w0 = MEM32(WORLD_STEPS);
    if (cut_log())
        fprintf(stderr, "[cutscene] fast-forward from world step %u (camera %u, control %08X)\n", s_w0,
                MEM32(CAMERA_MODE), MEM32(CONTROL));
}

static void stopped(void)
{
    double s = (now_us() - s_t0) / 1e6;
    if (!s_apu_lock)
        mcpx_apu_ff_stop();
    xa2_pause(0);   /* the skip filled the queue with silence faster than it plays: kept, all later sound is ~0.1 s late */
    xa2_set_mute(0);
    if (cut_log())
        fprintf(stderr, "[cutscene] back to normal at world step %u: %lu passes in %.2f s (%.0f a second)\n",
                MEM32(WORLD_STEPS), s_passes, s, s > 0 ? s_passes / s : 0.0);
}

/* The executor's draws off for a pass not shown, on for a shown one. The switch waits until the executor has run
 * all that came before (0.2 s at most): the last shown frame is drawn whole, and the hidden passes' batches still
 * queued are dropped, not drawn late. */
static void draws(int off)
{
    if (nv2a_pb_skip_draws == off)
        return;
    {
        uint64_t t0 = now_us();
        int depth = xbox_gil_suspend();
        while (!xbox_nv2a_pb_idle() && now_us() - t0 < 200000u) {
            struct timespec d = { 0, 100000L };
            nanosleep(&d, NULL);
        }
        xbox_gil_resume(depth);
    }
    nv2a_pb_skip_draws = off;
}

/* One read: the decision, the buttons the game gets, and whether this pass is shown. */
static uint16_t decide(uint16_t buttons)
{
    static int autostart = -1;
    HpcosCutState st;
    int was = s_k.ff;
    uint16_t out;
    if (autostart < 0)
        autostart = env_on("HPCOS_SKIP_CUTSCENES_AUTO");
    state(&st);
    out = hpcos_cut_read(&s_k, &st, skip_on(), autostart, buttons, s_prev);
    s_prev = buttons;
    s_choice = 0;
    if (s_k.ff && !was)
        started();
    else if (!s_k.ff && was)
        stopped();
    if (s_k.ff) {
        uint64_t t = now_us();
        s_present = hpcos_cut_present(s_passes, t - s_shown);
        if (s_present)
            s_shown = t;
        s_passes++;
    } else
        s_present = 1;
    draws(!s_present);
    return out;
}

/* XInputGetState for pad 1 from the pad poll, after the step lock's tools (the replay) wrote the state. */
void hpcos_cuts_pad(uint32_t state_va)
{
    uint32_t w = state_va + 4;   /* XINPUT_GAMEPAD: the buttons word */
    MEM16(w) = decide(MEM16(w));
    s_read = 1;
}

void hpcos_cuts_poll_begin(void)
{
    s_read = 0;
}

/* After the poll: with no pad 1 read in it, the decision on no buttons (the dev switch; the stop). */
void hpcos_cuts_poll_end(void)
{
    if (!s_read)
        (void)decide(0);
}

void hpcos_cuts_choice(void)
{
    s_choice = 1;
}

int hpcos_cuts_hidden(void)
{
    return !s_present;
}

/* A pass's end (D3D Swap, or in its place for a hidden pass), shown or not. While it runs, the pass waits until the
 * loads' callbacks hooked so far are in (the file cache's worker serves them on host time: the loaders move one
 * state a pass, as at the game's own speed), then the APU's clock moves on by one pass (one console frame,
 * 1/59.94 s) and the pass waits until the APU has produced it: voices start, play and end in step with the passes
 * (the game polls its sounds' end: 0x1D230 from the sound emitters' update 0x415A0, which then draws its next sound
 * at random). A hidden pass while a file read is not done or a loader runs also lasts a console frame, as shown.
 * The waits release the guest lock (the file cache's worker and the DirectSound threads run guest code); one that
 * gives up (2 s, 1 s) is logged. */
static int s_loading;   /* a file-cache poll found its read not done in this pass */

void hpcos_cuts_loading(void)
{
    s_loading = 1;
}

#define PASS_US 16683u   /* 1/59.94 s */

/* A wait that gave up: the pass goes on without it, and the skip is no longer the game at its own speed (logged). */
static void late(const char *what, long n)
{
    static int said;
    if (said++ < 10)
        fprintf(stderr, "[cutscene] world step %u: a pass went on without %s (%ld)\n", MEM32(WORLD_STEPS), what, n);
}

void hpcos_cuts_pass_end(int hidden)
{
    static uint64_t last;
    uint64_t t = now_us(), t0 = t;
    int loading = s_loading, loaders, depth;
    s_loading = 0;
    if (!s_k.ff) {
        if (s_apu_lock) {
            hpcos_apu_present();
            t = now_us();
        }
        last = t;
        return;
    }
    if (cut_log() == 2)
        fprintf(stderr, "[cutscene] pass: world step %u, %s, read not done %d, loaders %u/%u, callbacks out %d, %llu us,"
                " APU %lld us behind\n", MEM32(WORLD_STEPS), hidden ? "hidden" : "shown", loading, MEM32(BOOT_LOADER),
                MEM32(LEVEL_LOADER), hpcos_fc_pending(), (unsigned long long)(t - last), (long long)mcpx_apu_ff_behind_us());
    loaders = MEM32(BOOT_LOADER) != BOOT_LOADER_IDLE || MEM32(LEVEL_LOADER) != 0u;   /* read under the guest lock */
    if (xbox_cs_held() > 0) {        /* a guest lock the worker may need: no waits (not seen at Swap) */
        late("its waits (a guest lock held)", xbox_cs_held());
        if (s_apu_lock)              /* the lock's clock still moves one pass (no wait) */
            mcpx_apu_ff_advance(PASS_US);
        last = now_us();
        return;
    }
    depth = xbox_gil_suspend();
    if (hidden && (loading || loaders) && t - last < PASS_US) {
        struct timespec d = { 0, (long)(PASS_US - (t - last)) * 1000L };
        nanosleep(&d, NULL);
    }
    while (hpcos_fc_pending() > 0 && now_us() - t0 < 2000000u) {   /* the loads' callbacks in (2 s at most) */
        struct timespec d = { 0, 50000L };
        nanosleep(&d, NULL);
    }
    if (hpcos_fc_pending() > 0) {
        late("a file-cache callback", (long)hpcos_fc_pending());
        hpcos_fc_pending_reset();   /* one lost callback costs one wait, not one per pass */
    }
    t0 = now_us();
    mcpx_apu_ff_advance(PASS_US);
    while (mcpx_apu_ff_behind_us() >= 0 && now_us() - t0 < 1000000u) {   /* the block due now too; 1 s at most */
        struct timespec d = { 0, 50000L };
        nanosleep(&d, NULL);
    }
    if (mcpx_apu_ff_behind_us() >= 0)
        late("the APU", (long)mcpx_apu_ff_behind_us());
    xbox_gil_resume(depth);
    last = now_us();
}

/* ---- the APU on the game's presents (proof runs) ----
 * Out of the skip the APU runs on the wall clock, and the game reads it: its sound emitters (0x415A0) poll their
 * sounds' end (0x1D230) once a pass and then draw their next sound from the random pair. When the host is slow (other
 * programs running, a stall) the passes fall behind the wall clock, the sounds end some passes earlier, and the pair
 * is drawn at another world step (owner2 left its recording at tick 5097 of its second level only on a busy Mac, and
 * at tick 5098 with HPCOS_STALL=5070:500, 2026-12-21). With HPCOS_APU_LOCK (on by default with the load sync, so in
 * every seeded run; =0 off) the APU's clock follows the game's presents from the first level start to the end of the
 * run, as in the skip: each main-loop pass's end (shown or hidden; the loading screen is drawn by these passes too)
 * moves it on one console frame and waits until the APU has produced it (1 s at most; no wait while the caller holds a
 * guest lock, the APU's thread may need it). A sound then lasts as many passes in every run. A movie (the player
 * 0x18D40) presents through the video overlay, not Swap, and its decoder waits for its sound: while one plays the APU
 * is back on the wall clock, and on the passes again from its end. Normal play is unchanged. */
static int apu_lock_wanted(void)
{
    static int on = -1;
    if (on < 0) {
        on = hpcos_apu_lock_on(getenv("HPCOS_APU_LOCK"), hpcos_sync_loads_on());
        if (on)
            fprintf(stderr, "[sync] the APU follows the game's presents from the first level start (replays run the same)\n");
    }
    return on;
}

void hpcos_apu_lock_start(void)
{
    if (s_apu_lock || !apu_lock_wanted())
        return;
    if (!s_k.ff)                     /* in a skip the APU is on the passes already */
        apu_clock_start();
    s_apu_lock = 1;
    fprintf(stderr, "[sync] the APU on the game's presents from world step %u\n", MEM32(WORLD_STEPS));
}

static int s_apu_movie;   /* a movie plays: the lock is off */

void hpcos_apu_movie(int playing)
{
    if (!s_apu_lock || s_k.ff || s_apu_movie == playing)
        return;
    s_apu_movie = playing;
    if (playing)
        mcpx_apu_ff_stop();
    else
        apu_clock_start();
    fprintf(stderr, "[sync] the APU %s at world step %u (a movie)\n", playing ? "on the wall clock" : "on the presents again",
            MEM32(WORLD_STEPS));
}

void hpcos_apu_present(void)
{
    uint64_t t0;
    int depth;
    if (!s_apu_lock || s_apu_movie)
        return;
    mcpx_apu_ff_advance(PASS_US);
    if (xbox_cs_held() > 0) {        /* a guest lock the APU's thread may need: no wait (it catches up at the next) */
        late("its APU wait (a guest lock held)", xbox_cs_held());
        return;
    }
    t0 = now_us();
    depth = xbox_gil_suspend();
    while (mcpx_apu_ff_behind_us() >= 0 && now_us() - t0 < 1000000u) {
        struct timespec d = { 0, 50000L };
        nanosleep(&d, NULL);
    }
    xbox_gil_resume(depth);
    if (mcpx_apu_ff_behind_us() >= 0)
        late("the APU", (long)mcpx_apu_ff_behind_us());
}
