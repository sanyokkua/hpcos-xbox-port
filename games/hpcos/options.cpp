// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
//
// options.cpp: Harry Potter and the Chamber of Secrets' table for the settings overlay (overlay/overlay_options.h; spec:
// porting-kit docs/settings-overlay.md). The rows that act on the shared renderer, host and audio use the apply
// functions and value lists of games/common/engine_rows.inc. Every row is proven in docs/settings-audit.md.
// DRAFT (migration bring-up): the help texts, the Resolution Scale base and the Tweaks are filled in from the proofs.
#include <cstdlib>
#include <string>

#include "core/resolution_scale.h"
#include "overlay.h"
#include "overlay_options.h"

#ifndef PORT_COMMIT
#define PORT_COMMIT "local"
#endif

using namespace ov;

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

extern "C" {
void nv2a_mtl_post_reload(void);
void xa2_set_master_volume(float v);
void game_picture_set(const char *screen);   // apple/mac_main.c
extern volatile int nv2a_mtl_fps_overlay, nv2a_mtl_fps_corner, nv2a_mtl_fps_size;
extern volatile int nv2a_vk_scale_pct, nv2a_vk_fxaa, nv2a_vk_aniso, nv2a_vk_square;
void xbox_pad_set_vibration(int on);   // common/xbox_pad.cpp
// The live Tweaks row's switch, read by tweaks.c; -1 until the settings load (then tweaks.c reads the environment).
volatile int hpcos_skip_cutscenes = -1;
}

#include "../common/engine_rows.inc"

static void vibration_apply(int choice, int) { xbox_pad_set_vibration(choice); }
static void skip_cutscenes_apply(int choice, int) { hpcos_skip_cutscenes = choice; }

static OverlayRow g_rows[] = {
  ROW_DISPLAY
  ROW_SCALE("HPCOS")
  ROW_SHOW_FPS
  ROW_FPS_CORNER
  ROW_FPS_SIZE
  ROW_FXAA("HPCOS")
  ROW_ANISO("HPCOS")
  ROW_GAMMA
  ROW_EFFECTS
  ROW_VOLUME
  {OV_CONTROLS, 0, "Vibration",
   "Lets the game rumble your controller.",
   "You feel the pad shake when the game asks for it, as on the Xbox.",
   "None. Off keeps the motors still; the game does not notice. Pads without motors never shake.",
   k_off_on, COUNT(k_off_on), 1, 0, 0, "RECOMP_VIBRATION", k_01, vibration_apply, 0, 0, 0, 0, 0},
  {OV_TWEAKS, 0, "Skip Logo Movies",
   "Does not play the Warner Bros. and EA logo movies when the game starts.",
   "At the next start the game skips the two logos and goes on to the story introduction; it and every other movie "
   "still play.",
   "None for the game: it carries on as if the logos had played to their end. Read at start: restart the game.",
   k_off_on, COUNT(k_off_on), 0, 1, 1, "HPCOS_SKIP_LOGOS", k_01, 0, 0, 0, 0, 0, 0},
  {OV_TWEAKS, 0, "Skip Cutscenes",
   "Start or Back in a cutscene plays the rest of it fast and silent, to its own end.",
   "Press Start or Back while a cutscene runs: it goes by in a few seconds, a picture now and then, no sound; play "
   "goes on where the cutscene ends, with its music. Choice prompts and the pause menu are left alone.",
   "None for the game: the cutscene still runs every step, so what it sets up is the same; only seeing and hearing "
   "it is skipped. Start and Back in a cutscene no longer reach the game.",
   k_off_on, COUNT(k_off_on), 0, 0, 1, "HPCOS_SKIP_CUTSCENES", k_01, skip_cutscenes_apply, 0, 0, 0, 0, 0},
  ROW_KEYBOARD("Arrows or WASD move Harry and the menus; Enter acts and selects, Esc goes back. The full list is under Controls.")
};

static void hpcos_paths(OverlayPaths *out) {
  out->game = getenv("RECOMP_GAME_DIR");
  out->saves = getenv("XDG_DATA_HOME");
}
static const OverlayGameInfo g_info = {"Harry Potter Chamber of Secrets", "Xbox", OV_PAD_XBOX, hpcos_paths, 0};

// Default keys by pad position. What each button does is checked in the running game (docs/settings-audit.md).
static const OverlayControl g_controls[] = {
  {XB_A, "Select", "Space|Return|Keypad Enter", nullptr},
  {XB_B, "Back", "Escape|Backspace", nullptr},
  {XB_X, "Action", "Left Shift", nullptr},
  {XB_Y, "Action", "F", nullptr},
  {XB_WHITE, "Not checked yet", "Q", nullptr},
  {XB_BLACK, "Not checked yet", "E", nullptr},
  {XB_L, "Not checked yet", "Z", nullptr},
  {XB_R, "Not checked yet", "X", nullptr},
  {XB_START, "Pause menu", "P|Return|Keypad Enter", nullptr},
  {XB_BACK, "Not checked yet", "Tab", nullptr},
  {XB_UP, "Menus", "Up", nullptr},
  {XB_DOWN, "Menus", "Down", nullptr},
  {XB_LEFT, "Menus", "Left", nullptr},
  {XB_RIGHT, "Menus", "Right", nullptr},
  {XB_LSTICK_X, "Move Harry", "D|Right", "A|Left"},
  {XB_LSTICK_Y, "Move Harry", "W|Up", "S|Down"},
  {XB_RSTICK_X, "Camera", "L", "J"},
  {XB_RSTICK_Y, "Camera", "I", "K"},
};

static const char *const g_about[] = {
  "Built on xboxrecomp (sp00nz, MIT), parts of xemu (LGPL-2.1) and nfsu1-sw (antoxa2584x). Full credits: the README.",
  "Not affiliated with Eurocom, Electronic Arts, Warner Bros. or Microsoft. Build " PORT_COMMIT ", macOS arm64, Metal.",
  nullptr,
};

namespace ov {
bool settings_save();
}

extern "C" {
void game_settings_flush(void) { ov::settings_save(); }

const OverlayRow *overlay_game_rows(int *count) { *count = COUNT(g_rows); return g_rows; }
const OverlayGameInfo *overlay_game_info(void) { return &g_info; }
const OverlayControl *overlay_game_controls(int *count) { *count = COUNT(g_controls); return g_controls; }
const char *const *overlay_game_about(void) { return g_about; }
}
