/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hpcos_logic.h -- the game layer's pure parts (games/hpcos/tests/test_hpcos_logic.c): which movies are logos, the
 * step lock's rules, the Hor+ angles and 2D placement (view.c), the gates of the game's pause (pause.c). */
#ifndef HPCOS_LOGIC_H
#define HPCOS_LOGIC_H
#include <math.h>
#include <stddef.h>
#include <stdint.h>

/* The boot sequence plays warner.xmv, then ea_logo_<language>.xmv, through the movie player 0x18D40; the story
 * introduction (hpengx.xmv and the other languages' own) is not a logo. The folder part and the case are ignored. */
static inline int hpcos_logo_movie(const char *name)
{
    static const char pre[] = "ea_logo_", ext[] = ".xmv", wb[] = "warner.xmv";
    char low[64];
    const char *p;
    size_t n = 0, i;
    if (!name)
        return 0;
    for (p = name; *p; p++)
        if (*p == '/' || *p == '\\')
            name = p + 1;
    for (; name[n]; n++) {
        char c = name[n];
        if (n >= sizeof low - 1)
            return 0;
        low[n] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
    }
    low[n] = 0;
    for (i = 0; wb[i] && low[i] == wb[i]; i++) {}
    if (!wb[i] && !low[i])
        return 1;
    if (n <= sizeof pre - 1 + sizeof ext - 1)
        return 0;
    for (i = 0; pre[i]; i++)
        if (low[i] != pre[i])
            return 0;
    for (i = 0; ext[i]; i++)
        if (low[n - (sizeof ext - 1) + i] != ext[i])
            return 0;
    return 1;
}

/* ---- Picture (view.c) ---- */

/* One horizontal half-angle of the camera (+0 / +4, radians, either sign) for a picture wider by `wide` (the picture's
 * aspect over 4:3): the same vertical view, tan of the half-angle times `wide`. */
static inline float hpcos_wide_angle(float a, float wide)
{
    float w;
    if (wide == 1.0f)
        return a;
    w = atanf(wide * tanf(fabsf(a)));
    return a < 0.0f ? -w : w;
}

/* The camera's aspect pair (+0xE4 / +0xE8) is 4:3: the title's (4, 3) or the level cameras' (1.3333, 1). */
static inline int hpcos_aspect_43(float num, float den)
{
    return den > 0.0f && num > 0.0f && fabsf(num / den - 4.0f / 3.0f) < 0.01f;
}

/* The entity draw stamps "drawn at step N" when its cull passes. Game logic reads that stamp, so it keeps the 4:3
 * answer: the stamp is put back when only the wider view drew the entity. */
static inline int hpcos_keep_stamp(int wide_visible, int stock_visible)
{
    return wide_visible && !stock_visible;
}

/* The 2D batch's quads by kind (view.c): how many quads from `from` on are of the kind of quad `from` (0 at the end). */
static inline unsigned hpcos_run(const unsigned char *kind, unsigned n, unsigned from)
{
    unsigned k = from;
    if (from >= n)
        return 0;
    while (k < n && kind[k] == kind[from])
        k++;
    return k - from;
}

/* The picture's shape for a level ([0x527B78]): the front end (51: the legal screen, the movies, the title, Options,
 * the loading screen) is 4:3 with bars, play keeps the Picture row's shape. The front end's backdrops are 4:3 pictures
 * (three 256-wide tiles) over a 3D sky; widened, the sky showed bright at the sides of the title's darkening and of
 * Options' black, and stretched they would distort the logos. */
static inline double hpcos_shape(uint32_t level, double picture)
{
    return level == 51u ? 4.0 / 3.0 : picture;
}

/* The screen objects' 2D (0x38A00, a sprite list) is HUD only when the world render draws it in play (its call returning
 * to 0x4B3ED: the action buttons). The render's other call (return 0x4B474) draws the in-play scroll menu (inventory,
 * TO DO, maps: 0x4E470 answers that it is open), whose check boxes belong on the scroll in the 4:3 middle; the front end
 * (0x4D2E0, return 0x4D42F) is the middle too. */
static inline int hpcos_objects_hud(uint32_t ret)
{
    return ret == 0x0004B3EDu;
}

/* A HUD string (one call of the text drawer) is one piece: its kind in view.c's 2D table, 3..255, so two strings in a row
 * stay two runs. */
static inline unsigned char hpcos_text_kind(unsigned string_no)
{
    return (unsigned char)(3u + string_no % 253u);
}

/* x of a piece spanning [x0, x1], after the piece was moved to [n0, n1]. */
static inline float hpcos_span_map(float x, float x0, float x1, float n0, float n1)
{
    if (x1 <= x0)
        return n0 + (x - x0);
    return n0 + (x - x0) * ((n1 - n0) / (x1 - x0));
}

/* ---- the settings menu's pause (pause.c) ---- */

typedef struct {
    uint32_t mode_state;      /* [0x1E7FC0]: 4 in play */
    uint32_t harry_flags;     /* [0x5302A4]: bit 15, Harry held by a script (cutscenes, prompts): no pause */
    uint32_t pause_flags;     /* [0x52FF3C]: 0x100 the pause menu is open */
    uint32_t sub_mode;        /* [0x1E7FA8]: the save screen over the game */
    uint32_t level;           /* [0x527B78]: 51 the front end */
    float fade;               /* [0x51E024]: 1.0 black */
    uint32_t loading;         /* [0x52FF7C] */
    int32_t load_steps;       /* [0x52FF74]: at most 5 still loading */
    int level_no_pause;       /* the level table's flag 0x40000000: this level has no pause */
} HpcosPauseState;

enum { HPCOS_PAUSE_OK, HPCOS_PAUSE_NOT_PLAY, HPCOS_PAUSE_SAVE_SCREEN, HPCOS_PAUSE_OPEN, HPCOS_PAUSE_LOADING,
       HPCOS_PAUSE_FADE, HPCOS_PAUSE_HELD, HPCOS_PAUSE_LEVEL };

/* Why a Start press would not open the game's pause now (the checks of its pause check 0x4F0D0), 0 if it would. */
static inline int hpcos_pause_block(const HpcosPauseState *s)
{
    if (s->mode_state != 4 || s->level == 51)
        return HPCOS_PAUSE_NOT_PLAY;
    if (s->sub_mode)
        return HPCOS_PAUSE_SAVE_SCREEN;
    if (s->pause_flags & 0x100u)
        return HPCOS_PAUSE_OPEN;
    if (s->loading || s->load_steps <= 5)
        return HPCOS_PAUSE_LOADING;
    if (s->fade >= 1.0f)
        return HPCOS_PAUSE_FADE;
    if (s->harry_flags & 0x8000u)
        return HPCOS_PAUSE_HELD;
    if (s->level_no_pause)
        return HPCOS_PAUSE_LEVEL;
    return HPCOS_PAUSE_OK;
}

static inline const char *hpcos_pause_reason(int r)
{
    static const char *const k[] = { "in play", "not in play", "the save screen is up", "the pause is open already",
                                     "loading", "the screen is black", "a scene holds Harry", "this level has no pause" };
    return r >= 0 && r <= HPCOS_PAUSE_LEVEL ? k[r] : "?";
}

/* ---- the step lock (clock.c) ---- */

#define HPCOS_EUROCOM_B0 0x0573CEC9u   /* the pair's initial b in the XBE's data ([0x1E15AC]) */

/* A level descriptor's flags [desc+0x14] (0x4DAB8): bit 9 set runs the level's handler only (the front end); clear,
 * the world step 0x4AEA0 runs each pass. */
static inline int hpcos_level_has_world(uint32_t flags)
{
    return !((flags >> 9) & 1u);
}

/* The Eurocom pair's draw, as 0x35209..0x35214: a' = a + b, b' = b + a' + (a' >> 31). */
static inline void hpcos_eurocom_next(uint32_t *a, uint32_t *b)
{
    uint32_t na = *a + *b;
    *b = *b + na + (na >> 31);
    *a = na;
}

/* HPCOS_SEED: a takes the seed, b the title's own initial value (never zero, so the pair cannot stall). */
static inline void hpcos_eurocom_seed(uint32_t seed, uint32_t *a, uint32_t *b)
{
    *a = seed;
    *b = HPCOS_EUROCOM_B0;
}

/* ---- Skip Cutscenes (tweaks.c) ----------------------------------------------------------------------------------
 * The game's state at a pad read (after the last pass's update). */
typedef struct {
    uint32_t camera;      /* camera mode [0x50C2E4]: 7 while a cutscene's camera track runs */
    uint32_t control;     /* player-control lock [0x5302A4]: bit 15 through a cutscene, its part gaps and prompts */
    uint32_t pause;       /* [0x52FF3C]: bit 8 while the pause menu is open */
    uint32_t save;        /* [0x1E7FA8]: non-zero while saving */
    uint32_t next_level;  /* the word [0x527B94]: 0xFFFF, or the level being changed to */
    uint32_t level;       /* [0x527B78]: 51 is the front end */
    uint32_t mode;        /* the game mode [0x1E7FC0]: 4 in a level */
    int choice;           /* a choice prompt's handler (0x54520, 0x545B0) ran since the last read */
} HpcosCutState;

#define HPCOS_CUT_CAMERA     7u
#define HPCOS_CUT_CONTROL    0x8000u
#define HPCOS_PAUSE_MENU     0x100u
#define HPCOS_FRONT_END      51u
#define HPCOS_MODE_LEVEL     4u
#define HPCOS_PAD_START_BACK 0x0030u   /* XInput's buttons word: Start 0x10, Back 0x20 */
#define HPCOS_CUT_PRESENT_US 100000u   /* while fast-forwarding, a picture every 0.1 s of wall time */

/* In a cutscene: the cut camera, or the control lock kept since the cut camera (the gap of a few passes between
 * two parts of a cut, camera 0). A choice prompt also locks control (and is letterboxed), so a prompt, the pause
 * menu, a save, a pending level change, the front end or another game mode is never a cut. *cut: the cut camera was
 * seen and the lock has held since. */
static inline int hpcos_cut_scene(const HpcosCutState *s, int *cut)
{
    if (s->choice || (s->pause & HPCOS_PAUSE_MENU) || s->save || (s->next_level & 0xFFFFu) != 0xFFFFu ||
        s->level == HPCOS_FRONT_END || s->mode != HPCOS_MODE_LEVEL)
        *cut = 0;
    else if (s->camera == HPCOS_CUT_CAMERA)
        *cut = 1;
    else if (!(s->control & HPCOS_CUT_CONTROL))
        *cut = 0;
    return *cut;
}

typedef struct {
    int ff;          /* fast-forwarding */
    int cut;         /* hpcos_cut_scene's latch */
    uint16_t held;   /* Start/Back swallowed: while it runs, then until let go */
} HpcosCutSkip;

/* One read of pad 1 (raw XInput buttons, and the previous read's): on = the row, autostart = the dev switch that
 * starts at every cut as a press would. It stops at the first read out of the cut (or with the row off) and starts
 * on a new press of Start or Back in one. Returns the buttons the game is given: Start and Back are taken out while
 * it runs and, if still held when it stops, until they are let go, so the press never reaches the game. */
static inline uint16_t hpcos_cut_read(HpcosCutSkip *k, const HpcosCutState *s, int on, int autostart,
                                      uint16_t buttons, uint16_t prev)
{
    int in = hpcos_cut_scene(s, &k->cut);
    uint16_t press = (uint16_t)(buttons & ~prev & HPCOS_PAD_START_BACK);
    if (k->ff && (!in || !on))
        k->ff = 0;
    else if (!k->ff && on && in && (autostart || press))
        k->ff = 1;
    k->held = (uint16_t)((k->ff ? buttons : k->held & buttons) & HPCOS_PAD_START_BACK);
    return (uint16_t)(buttons & ~k->held);
}

/* The file-cache callbacks a fast-forward pass waits for (tweaks.c): the boot and level loaders' callbacks (hooks.c,
 * each sets its loader's next state) and the stream reader's chunk callback 0x1136C0 (it queues the next 8 KB chunk
 * until the stream is read). */
static inline int hpcos_fc_tracked_cb(uint32_t cb)
{
    static const uint32_t k[] = { 0x163E0u, 0x16410u, 0x16440u, 0x16460u, 0x16490u, 0x164C0u, 0x164E0u, 0x16510u,
                                  0x16530u, 0x16550u, 0x16570u, 0x165A0u, 0x1136C0u };
    unsigned i;
    for (i = 0; i < sizeof k / sizeof k[0]; i++)
        if (cb == k[i])
            return 1;
    return 0;
}

/* While it runs: present this pass? The first one, then one every HPCOS_CUT_PRESENT_US. */
static inline int hpcos_cut_present(unsigned long pass, uint64_t us_since_present)
{
    return pass == 0 || us_since_present >= HPCOS_CUT_PRESENT_US;
}

/* The APU on the game's presents (tweaks.c): HPCOS_APU_LOCK "0" off, "1" on, else with the load sync (proof runs). */
static inline int hpcos_apu_lock_on(const char *env, int sync_loads)
{
    return env && *env ? *env != '0' : sync_loads;
}

/* Proof runs (filecache.c): the stream reader's poll 0x1138B0 (0 while its 8 KB chunks are still read) answers as a
 * quiet run does, whatever the host's disk and load: the stream's first poll says "not done" (at full speed it is
 * always 0: the first chunk has just been queued; traced 2026-12-21), a poll from the next world step on waits for the
 * read (at full speed a stream polled in the level is done at its second poll, the next step), and the other polls of
 * the first poll's step keep the game's answer (a level load polls in a loop without world steps). Before the first
 * level start (step < 0) every poll keeps the game's answer. A few streams are remembered, the oldest dropped. */
#define HPCOS_STREAM_SYNC_N 8
enum { HPCOS_STREAM_GAME = 0, HPCOS_STREAM_WAIT = 1, HPCOS_STREAM_FIRST = 2 };
typedef struct { uint32_t id[HPCOS_STREAM_SYNC_N]; long step[HPCOS_STREAM_SYNC_N]; unsigned used, next; } HpcosStreamSync;

static inline int hpcos_stream_poll_sync(HpcosStreamSync *z, uint32_t stream, long step)
{
    unsigned i;
    if (step < 0)
        return HPCOS_STREAM_GAME;
    for (i = 0; i < z->used; i++)
        if (z->id[i] == stream)
            return step > z->step[i] ? HPCOS_STREAM_WAIT : HPCOS_STREAM_GAME;
    i = z->used < HPCOS_STREAM_SYNC_N ? z->used++ : z->next++ % HPCOS_STREAM_SYNC_N;
    z->id[i] = stream;
    z->step[i] = step;
    return HPCOS_STREAM_FIRST;
}

/* Proof runs (filecache.c): the loaders' requests whose callback has not run yet, by request handle, so the wait after
 * a hook ends on its own callback, not on a late one of an earlier request. Full: the oldest is dropped. */
#define HPCOS_LOADER_SET_N 16
typedef struct { uint32_t id[HPCOS_LOADER_SET_N]; unsigned n; } HpcosLoaderSet;

static inline int hpcos_loader_set_has(const HpcosLoaderSet *s, uint32_t id)
{
    unsigned i;
    for (i = 0; i < s->n; i++)
        if (s->id[i] == id)
            return 1;
    return 0;
}

static inline void hpcos_loader_set_remove(HpcosLoaderSet *s, uint32_t id)
{
    unsigned i, j;
    for (i = 0; i < s->n; i++)
        if (s->id[i] == id) {
            for (j = i + 1; j < s->n; j++)
                s->id[j - 1] = s->id[j];
            s->n--;
            return;
        }
}

static inline void hpcos_loader_set_add(HpcosLoaderSet *s, uint32_t id)
{
    if (hpcos_loader_set_has(s, id))
        return;
    if (s->n == HPCOS_LOADER_SET_N)
        hpcos_loader_set_remove(s, s->id[0]);
    s->id[s->n++] = id;
}
#endif
