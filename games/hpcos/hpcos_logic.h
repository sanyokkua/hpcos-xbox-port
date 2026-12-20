/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hpcos_logic.h -- the game layer's pure parts (games/hpcos/tests/test_hpcos_logic.c): which movies are logos, and
 * the step lock's rules. */
#ifndef HPCOS_LOGIC_H
#define HPCOS_LOGIC_H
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
#define HPCOS_PAUSE_OPEN     0x100u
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
    if (s->choice || (s->pause & HPCOS_PAUSE_OPEN) || s->save || (s->next_level & 0xFFFFu) != 0xFFFFu ||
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

/* While it runs: present this pass? The first one, then one every HPCOS_CUT_PRESENT_US. */
static inline int hpcos_cut_present(unsigned long pass, uint64_t us_since_present)
{
    return pass == 0 || us_since_present >= HPCOS_CUT_PRESENT_US;
}
#endif
