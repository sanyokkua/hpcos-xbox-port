/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * filecache.c -- the file cache's and the loaders' ordering fixes, and the save diagnostics (hooks.c calls these).
 *
 * File cache: the console's DVD latency between "queue a read" and "register its callback". The cache's worker thread
 * (0x1146C0, loop 0x1125A0) serves read requests that a game thread queues (0x1133F0 and its siblings, each allocating
 * its request in 0x113090) and then hooks with 0x112E20(request, callback). The hook finds the request queued, in
 * progress, or finished-but-not-reaped and attaches or calls the callback; a request the worker has already reaped
 * gets none, and the reader that chains 8 KB chunks through that callback (0x1136C0) never finishes: the main thread
 * polls it for good (a hang at a loading screen, about 1 boot in 8 in 0.1.0). On the console the worker blocks on the
 * DVD for milliseconds, so the hook always came first; here reads complete at once. So while the main thread is
 * between the two calls, the worker waits at the top of its loop (before it takes the queue's lock), 200 ms at most.
 * The main thread also queues reads it only polls: its next file-cache call (another request, a status poll) ends the
 * hold, as a hold kept to the bound starved the menu music. HPCOS_CACHE_HOLD=0 turns it off.
 *
 * The worker's wait for work (0x114A10) becomes 50 ms waits: a wake-up lost between the queue's SetEvent and the wait
 * left the main thread polling a request nobody served; a timeout only sends the worker round its loop.
 * HPCOS_FC_WAIT_MS=0: INFINITE as the title.
 *
 * Loader callbacks: the boot loader's and the level loader's file-cache callbacks (cb(id, status, value), cdecl, on the
 * worker thread) published the loader's next state first, then released the request (0x112BA0, which blocks on the
 * cache's lock) and stored its result. The main thread saw the new state, read the previous file's id and seeked a
 * closed file (a stall at boot, about 1 in 15-30). Same work, state last. HPCOS_LOADER_ORDER=0: the title's order.
 *
 * Callbacks out: the loaders' and the stream reader's callbacks hooked and not yet called (hpcos_fc_pending), for
 * Skip Cutscenes' passes (tweaks.c). HPCOS_FC_DELAY_US=<n> (proof switch): the worker waits n us at the top of its
 * loop, a slow disk. */
#define RECOMP_GENERATED_CODE 1
#include "recomp_funcs.h"
#include "hpcos.h"
#include "hpcos_logic.h"
#include "common/steplock.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

extern int xbox_gil_suspend(void);
extern void xbox_gil_resume(int depth);

static int env_on(const char *name, int dflt)
{
    const char *e = getenv(name);
    return e && *e ? *e != '0' : dflt;
}

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static pthread_t g_main;
static int g_main_set;
void hpcos_mark_game_thread(void) { g_main = pthread_self(); g_main_set = 1; }
static int on_game_thread(void) { return g_main_set && pthread_equal(pthread_self(), g_main); }

/* ---- the hold ---- */
static volatile int g_owner;          /* number of the thread between allocate and hook, 0 none */
static volatile uint64_t g_since;
static _Thread_local int t_number, t_is_worker;
static volatile int g_next_number;

static int thread_number(void)
{
    if (!t_number) t_number = __atomic_add_fetch(&g_next_number, 1, __ATOMIC_RELAXED);
    return t_number;
}

int hpcos_fc_trace(void)
{
    static int on = -1;
    if (on < 0) { const char *e = getenv("HPCOS_FC_TRACE"); on = e ? atoi(e) : 0; }
    return on;
}

static int hold_on(void)
{
    static int on = -1;
    if (on < 0) on = env_on("HPCOS_CACHE_HOLD", 1);
    return on;
}

void hpcos_fc_request_alloc(void)
{
    /* the main thread only: it hooks every request it queues; the music streamer queues and only polls */
    if (hold_on() && !t_is_worker && on_game_thread()) {
        g_since = now_ns();
        __atomic_store_n(&g_owner, thread_number(), __ATOMIC_RELEASE);
    }
}

/* Callbacks hooked and not yet called, of the loaders and the stream reader (hpcos_logic.h hpcos_fc_tracked_cb): a
 * Skip Cutscenes pass waits until they are in (tweaks.c). Counted out before the hook (which calls the callback at
 * once when its read is done) and in after the callback returned, its loader state written (hooks.c); the stream
 * reader's chunk callback hooks the next chunk inside, so the count holds while it chains. Never below 0: after a
 * reset (a callback that never came) a late one is not taken from the next. */
static int g_pending;

void hpcos_fc_hooked(void)
{
    if (g_owner == thread_number())
        __atomic_store_n(&g_owner, 0, __ATOMIC_RELEASE);
}

/* The loaders' callbacks only (not the stream reader's chunks), by request handle, for the load sync's wait after a
 * hook (below). The worker calls the callbacks, the game thread hooks them: under a mutex. */
static HpcosLoaderSet g_loader_open;
static pthread_mutex_t g_loader_mu = PTHREAD_MUTEX_INITIALIZER;

static int is_loader_cb(uint32_t cb) { return hpcos_fc_tracked_cb(cb) && cb != 0x001136C0u; }

void hpcos_fc_callback_out(uint32_t request, uint32_t cb)
{
    if (hpcos_fc_tracked_cb(cb))
        __atomic_add_fetch(&g_pending, 1, __ATOMIC_ACQ_REL);
    if (is_loader_cb(cb)) {
        pthread_mutex_lock(&g_loader_mu);
        hpcos_loader_set_add(&g_loader_open, request);
        pthread_mutex_unlock(&g_loader_mu);
    }
}

void hpcos_fc_loader_in(uint32_t request)
{
    pthread_mutex_lock(&g_loader_mu);
    hpcos_loader_set_remove(&g_loader_open, request);
    pthread_mutex_unlock(&g_loader_mu);
}

static int loader_open(uint32_t request)
{
    int r;
    pthread_mutex_lock(&g_loader_mu);
    r = hpcos_loader_set_has(&g_loader_open, request);
    pthread_mutex_unlock(&g_loader_mu);
    return r;
}

/* Proof runs, after a loader hooked its callback (hooks.c sub_00112E20): wait until that request's callback has run,
 * so the pass that first sees the loader's next state does not follow the host. At full speed the read is done and
 * the callback called inside the hook, in the same pass (traced 2026-12-21: the Burrow's second cutscene's loads at
 * ticks 1593-1601); with a slow disk (HPCOS_FC_DELAY_US=20000) or a busy Mac it came passes later and the cutscene
 * started a step late (rec3 at tick 1601, camera mode 7 against 0). A callback that never comes costs one wait
 * (1.5 s at most, logged); its handle stays in the set until it is reused or dropped. */
void hpcos_fc_loader_sync(uint32_t request, uint32_t cb)
{
    int n = 0;
    if (!is_loader_cb(cb))
        return;
    while (loader_open(request) && hpcos_sync_wait(n++, "loader read"))
        ;
}

void hpcos_fc_callback_in(void)
{
    int n = __atomic_load_n(&g_pending, __ATOMIC_ACQUIRE);
    while (n > 0 && !__atomic_compare_exchange_n(&g_pending, &n, n - 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        ;
}

int hpcos_fc_pending(void)
{
    return __atomic_load_n(&g_pending, __ATOMIC_ACQUIRE);
}

void hpcos_fc_pending_reset(void)
{
    __atomic_store_n(&g_pending, 0, __ATOMIC_RELEASE);
}

void hpcos_fc_moves_on(void)
{
    static int on = -1;
    if (on < 0) on = env_on("HPCOS_CACHE_RELEASE", 1);
    if (on && g_owner == thread_number())
        __atomic_store_n(&g_owner, 0, __ATOMIC_RELEASE);
}

void hpcos_fc_worker_top(void)
{
    int me, owner;
    static long delay_us = -1;
    if (delay_us < 0) { const char *e = getenv("HPCOS_FC_DELAY_US"); delay_us = e ? atol(e) : 0; }
    if (delay_us > 0) {             /* proof switch: a slow disk (each request waits) */
        int depth = xbox_gil_suspend();
        usleep((useconds_t)delay_us);
        xbox_gil_resume(depth);
    }
    if (!hold_on()) return;
    me = thread_number();
    t_is_worker = 1;
    while ((owner = __atomic_load_n(&g_owner, __ATOMIC_ACQUIRE)) && owner != me && now_ns() - g_since < 200000000ull) {
        int depth = xbox_gil_suspend();
        usleep(100);
        xbox_gil_resume(depth);
    }
}

unsigned hpcos_fc_wait_ms(void)
{
    static int ms = -1;
    if (ms < 0) { const char *e = getenv("HPCOS_FC_WAIT_MS"); ms = e ? atoi(e) : 50; }
    return ms > 0 ? (unsigned)ms : 0xFFFFFFFFu;
}

/* ---- load sync (proof runs) ----
 * The worker finishes reads on host time, and the game thread polls them once a pass (0x1129D0: 0 while queued or in
 * progress): the pass that first saw a read done moved between runs (traced 2026-12-19: the Burrow's second cutscene
 * started a pass earlier in one replay in three, its read 0x172FA done at the second poll instead of the third). With
 * HPCOS_SYNC_LOADS (on by default only with HPCOS_SEED) such a poll waits for the read (1 ms steps, guest lock released,
 * 1.5 s at most), so the game sees it done at its first poll in every run. Only where the game thread holds no guest
 * lock: a lock the worker may need would deadlock (HP1's lesson); such a poll is answered as the game's own. */
extern long xbox_cs_held(void);

int hpcos_sync_loads_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("HPCOS_SYNC_LOADS");
        on = e && *e ? *e != '0' : getenv("HPCOS_SEED") != NULL;
        if (on)
            fprintf(stderr, "[sync] the game thread's file-cache polls wait for their reads (replays run the same)\n");
    }
    return on;
}

int hpcos_sync_wait(int n, const char *what)
{
    struct timespec d = { 0, 1000000L };
    int depth;
    if (!hpcos_sync_loads_on() || !on_game_thread())
        return 0;
    if (xbox_cs_held() > 0) {
        static int said;
        if (said++ < 10)
            fprintf(stderr, "[sync] %s polled with %ld guest lock(s) held: the game polls it\n", what, xbox_cs_held());
        return 0;
    }
    if (n >= 1500) {
        fprintf(stderr, "[sync] %s not ready after 1.5 s: the game polls it\n", what);
        return 0;
    }
    depth = xbox_gil_suspend();
    nanosleep(&d, NULL);
    xbox_gil_resume(depth);
    return 1;
}

/* The stream reader's poll (0x1138B0, hooks.c) in proof runs: what a quiet run sees (hpcos_logic.h
 * hpcos_stream_poll_sync): HPCOS_STREAM_FIRST (answer "not done"), _WAIT (wait as the status poll does until the read
 * is done) or _GAME (the game's own answer; also with the load sync off). Without it the step that first saw a stream
 * done followed the host. The poll holds the stream reader's lock (0x54ADFC) only inside the call, so the wait between
 * two polls holds none of the game's. */
int hpcos_stream_sync(uint32_t stream)
{
    static HpcosStreamSync z;
    if (!hpcos_sync_loads_on() || !on_game_thread())
        return HPCOS_STREAM_GAME;
    return hpcos_stream_poll_sync(&z, stream, sl_race_steps());
}

/* ---- loader callbacks ---- */
int hpcos_loader_order_on(void)
{
    static int on = -1;
    if (on < 0) on = env_on("HPCOS_LOADER_ORDER", 1);
    return on;
}

extern void sub_00112BA0(void);
static uint32_t release_request(uint32_t id)
{
    esp -= 4; MEM32(esp) = id;
    esp -= 4; MEM32(esp) = 0;               /* return address */
    sub_00112BA0();                         /* cdecl: pops the return address */
    esp += 4;                               /* the argument */
    return eax;
}

void hpcos_loader_cb(uint32_t state_va, uint32_t state, uint32_t store_va, uint32_t clear_va)
{
    if (MEM32(esp + 8) == 1u) {             /* status 1: done */
        uint32_t r = release_request(MEM32(esp + 4));
        if (store_va) MEM32(store_va) = r;
        if (clear_va) MEM32(clear_va) = 0;
        MEM32(state_va) = state;
    }
    esp += 4;                               /* ret */
}

/* ---- saves ---- */
int hpcos_save_log(void)
{
    static int on = -1;
    if (on < 0) on = env_on("HPCOS_SAVE_LOG", 0);
    return on;
}

