// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
//
// options.cpp: Harry Potter and the Chamber of Secrets' table for the settings overlay (overlay/overlay_options.h; spec:
// porting-kit docs/settings-overlay.md). The rows that act on the shared renderer, host and audio use the apply
// functions and value lists of games/common/engine_rows.inc, with this game's own help text where the shared text
// names racing things; Resolution Scale names its sizes from the game's measured base (below); Picture (view.c).
// Every row is proven in docs/settings-audit-hpcos.md. No Detail Distance row: the game has no distance table for detail
// (its rooms and portals and the camera's far plane decide what is drawn). No LFE row: the game sends nothing there
// (docs/settings-audit-hpcos.md). Square Pixels stays on (the renderer's default, no row): the 640 columns become 853 at
// 16:9 instead of being stretched.
#include <cstdlib>
#include <string>

#include "core/resolution_scale.h"
#include "overlay.h"
#include "overlay_options.h"

#ifndef PORT_COMMIT
#define PORT_COMMIT "local"
#endif
#ifndef GAME_SCALE_SMOOTH_MAX   // game.cmake: the highest step (whole x) measured at a steady 60 fps (0: no cap)
#define GAME_SCALE_SMOOTH_MAX 0
#endif

using namespace ov;

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

extern "C" {
void nv2a_mtl_post_reload(void);
void xa2_set_master_volume(float v);
void game_picture_set(const char *screen);   // apple/mac_main.c
// view.c keeps the front end 4:3 after a Picture change; this empty default serves the settings table test
__attribute__((weak)) void hpcos_view_picture(void) {}
extern volatile int nv2a_mtl_fps_overlay, nv2a_mtl_fps_corner, nv2a_mtl_fps_size;
extern volatile int nv2a_vk_scale_pct, nv2a_vk_fxaa, nv2a_vk_aniso, nv2a_vk_square;
void xbox_pad_set_vibration(int on);   // common/xbox_pad.cpp
// The live Tweaks row's switch, read by tweaks.c; -1 until the settings load (then tweaks.c reads the environment).
volatile int hpcos_skip_cutscenes = -1;
}

#include "../common/engine_rows.inc"

static const char *const k_screen[] = {"4:3", "16:9", "Screen"};
static const char *const k_screen_v[] = {"4:3", "fit", "screen"};
static void apply_picture(int choice, int at_start) {   // at start the host has set the shape already
  if (at_start) return;
  game_picture_set(k_screen_v[choice]);
  hpcos_view_picture();
}

static void vibration_apply(int choice, int) { xbox_pad_set_vibration(choice); }
static void skip_cutscenes_apply(int choice, int) { hpcos_skip_cutscenes = choice; }

// ---- Resolution Scale ----
// The base is the game's own 3D size, measured in the running game at 1x (docs/settings-audit-hpcos.md): the colour surface
// is 640x480 (pitch 2560), the whole picture, shown 4:3. The steps are the shared ones (1.5x and 2.5x too); each
// choice names its size and tier, and "What you will see" the chosen step's size and tier and the best step for the
// display (overlay/core/resolution_scale.cpp).
enum { BASE_W = 640, BASE_H = 480, ROW_SCALE_AT = 1, N_SCALE = COUNT(k_scale) };
static const char *k_hpcos_scale[N_SCALE] = {"1x", "1.5x", "2x", "2.5x", "3x", "4x", "5x", "6x", "7x", "8x"};
static int k_scale_pct[N_SCALE];   // k_scale_v as numbers (100 .. 800)
static int scale_row_update(void);
static void scale_steps(void) {
  for (int i = 0; i < N_SCALE; i++) k_scale_pct[i] = std::atoi(k_scale_v[i]);
}

// The picture's shape for the best step: a Picture choice (RECOMP_SCREEN's values; Screen follows the display up to
// 16:9), as view.c widens it. The height is always the 3D's full height (Hor+).
static void picture_shape(const char *s, int dw, int dh, int *aw, int *ah) {
  std::string v = s ? s : "screen";
  if (v == "4:3") { *aw = 4; *ah = 3; return; }
  if (v == "fit" || dw <= 0 || dh <= 0 || (long)dw * 9 >= (long)dh * 16) { *aw = 16; *ah = 9; return; }
  if ((long)dw * 3 <= (long)dh * 4) { *aw = 4; *ah = 3; return; }   // the picture is never narrower than 4:3
  *aw = dw; *ah = dh;                                     // between 4:3 and 16:9: the picture fills the display's height
}

static OverlayRow g_rows[] = {
  ROW_DISPLAY
  {OV_GRAPHICS, 0, "Resolution Scale",
   "Draws the game's 3D, the HUD and the menus at a multiple of the Xbox's own size (640×480): real extra detail, not "
   "a stretched picture.",
   "Sharper edges and text.",   /* rewritten each frame by scale_row_update */
   "Each step costs more graphics power; busy scenes and slower Macs may drop frames. Steps above the best one only "
   "smooth edges. Movies keep their own size.",
   k_hpcos_scale, N_SCALE, 2 /* the display's best step: overlay_game_rows */, 0, 0, "HPCOS_SCALE", k_scale_v, apply_scale, 0, 0, 0, 0, scale_row_update},
  {OV_GRAPHICS, 0, "Aspect Ratio",
   "Chooses the shape of the picture. 4:3 is the Xbox's own; 16:9 and Screen show more of the world at the sides.",
   "16:9 and Screen widen the view in play, in cutscenes and behind the menus (the height stays as on the Xbox). In "
   "play the HUD moves to the screen's edges; menus, the pause, subtitles and movies keep their 4:3 shape in the "
   "middle. Screen matches your display, up to 16:9.",
   "None for the game: it plays exactly as at 4:3 (the same replay gave the same game at 4:3, 16:9, 16:10 and "
   "Screen). Wider views draw more, so they cost a little speed.",
   k_screen, COUNT(k_screen), 2, 0, 0, "RECOMP_SCREEN", k_screen_v, apply_picture, 0, 0, 0, 0, 0},
  ROW_SHOW_FPS
  ROW_FPS_CORNER
  ROW_FPS_SIZE
  {OV_GRAPHICS, "Quality", "Anti-Aliasing",
   "Smooths the jagged edges of the picture.",
   "Cleaner edges on Harry, walls, fences and trees; at 1x the most, from 3x up hardly at all.",
   "A little slower on older Macs. Small text gets a touch softer.",
   k_off_on, COUNT(k_off_on), 1, 0, 0, "HPCOS_FXAA", k_01, apply_fxaa, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "Anisotropic Filtering",
   "Keeps textures sharp when you see them at a slant.",
   "Floors, paths and walls farther away stay clearer, most of all at 1x and 2x. Textures the game made without "
   "smaller copies do not change.",
   "16x costs a little speed on older Macs.",
   k_aniso, COUNT(k_aniso), 4, 0, 0, "HPCOS_ANISO", k_aniso_v, apply_aniso, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, "Look", "Gamma",
   "Changes how bright the whole picture is.",
   "Original is the Xbox's look, with the game's own screen curve. Modern is brighter, so dark rooms and corridors are "
   "easier to see. Warm is yellower and darker.",
   "Movies and menus change too.",
   k_gamma, COUNT(k_gamma), 0, 0, 0, "RECOMP_GAMMA", k_gamma_v, apply_gamma, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "Bloom",
   "Bloom adds a soft glow around bright things: the sky, lamps, windows and spells.",
   "A soft haze round bright light; a scene with no bright light hardly changes. The HUD, the menus and the movies do "
   "not change.",
   "Costs a little speed, mostly at big scales.",
   k_fx, COUNT(k_fx), 0, 0, 0, "RECOMP_EFFECTS", k_fx_v, apply_fx, 0, 0, 0, 0, 0},
  ROWS_LOOK
  {OV_SOUND, 0, "Master Volume",
   "Sets how loud the whole game is.", "Music, speech and sound effects all change together, movies too.",
   "None. The game's own volume options still work on top.",
   k_pct, COUNT(k_pct), 10, 0, 0, "RECOMP_VOLUME", k_pct_v, apply_volume, 0, 0, 0, 0, 0},
  ROW_MUTE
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

// Read every frame (a dynamic row that is always visible): each step's size in its choice, and the chosen step's size
// and tier and the best step for the display the window is on in "What you will see". The sizes are what the renderer
// draws for the Picture shape now: Square Pixels stays on in this game (no row), so 16:9 at 1x is 853×480; the switch
// is passed as it is, so the labels stay right if that changes.
static int scale_row_update(void) {
  static std::string labels[N_SCALE], see;
  scale_steps();
  int dw = 0, dh = 0, aw = 4, ah = 3, chosen = 0, square = nv2a_vk_square != 0;
  if (!overlay_host_display_pixels(&dw, &dh)) dw = dh = 0;
  picture_shape(std::getenv("RECOMP_SCREEN"), dw, dh, &aw, &ah);   // the Picture now
  for (int i = 0; i < N_SCALE; i++) {
    labels[i] = scale_choice_label_pct(BASE_W, BASE_H, k_scale_pct[i], aw, ah, square);
    k_hpcos_scale[i] = labels[i].c_str();
  }
  for (int i = 0; i < N_SCALE; i++)
    if (k_scale_pct[i] == nv2a_vk_scale_pct) chosen = i;
  see = scale_help_steps(BASE_W, BASE_H, k_scale_pct[chosen], k_scale_pct, N_SCALE, dw, dh, aw, ah,
                         GAME_SCALE_SMOOTH_MAX * 100, 60, square);
  g_rows[ROW_SCALE_AT].see = see.c_str();
  return 1;
}

static void hpcos_paths(OverlayPaths *out) {
  out->game = getenv("RECOMP_GAME_DIR");
  out->saves = getenv("XDG_DATA_HOME");
}
static const OverlayGameInfo g_info = {"Harry Potter Chamber of Secrets", "Xbox", OV_PAD_XBOX, hpcos_paths, 0};

// Default keys by pad position. What each button does is checked in the running game (docs/settings-audit-hpcos.md).
// Enter is A only: with Start on it too, one press would select and pause.
static const OverlayControl g_controls[] = {
  {XB_A, "Select", "Space|Return|Keypad Enter", nullptr},
  {XB_B, "Back", "Escape|Backspace", nullptr},
  {XB_X, "Action", "Left Shift", nullptr},
  {XB_Y, "Action", "F", nullptr},
  {XB_WHITE, "Not checked yet", "Q", nullptr},
  {XB_BLACK, "Not checked yet", "E", nullptr},
  {XB_L, "Not checked yet", "Z", nullptr},
  {XB_R, "Not checked yet", "X", nullptr},
  {XB_START, "Pause menu", "P", nullptr},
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
  "Built on xboxrecomp (sp00nz, MIT), with the sound chip of xemu (LGPL-2.1). Full credits: the README.",
  "Not affiliated with Eurocom, Electronic Arts, Warner Bros. or Microsoft. Build " PORT_COMMIT ", macOS arm64, Metal.",
  nullptr,
};

namespace ov {
bool settings_save();
}

extern "C" {
void game_settings_flush(void) { ov::settings_save(); }

// Resolution Scale starts at the best step for the display the game opens on, no higher than the step this game held
// 60 fps at in its heaviest room (GAME_SCALE_SMOOTH_MAX, game.cmake), when the player has saved no choice
// (settings.ini, or the 0.1 settings the installer moved; a saved value wins in the core). The host reads the
// display before it loads the settings; an unknown display keeps 2x. Reset all goes back to this step too. The step
// is for the default Picture (Screen), the one Reset all also goes back to: the settings are not read yet here.
const OverlayRow *overlay_game_rows(int *count) {
  int dw = 0, dh = 0, aw = 4, ah = 3;
  if (!overlay_host_display_pixels(&dw, &dh)) dw = dh = 0;
  picture_shape("screen", dw, dh, &aw, &ah);
  scale_steps();
  g_rows[ROW_SCALE_AT].def = default_scale_step(BASE_H, k_scale_pct, N_SCALE, 2, dw, dh, aw, ah,
                                                GAME_SCALE_SMOOTH_MAX * 100);
  *count = COUNT(g_rows);
  return g_rows;
}
const OverlayGameInfo *overlay_game_info(void) { return &g_info; }
const OverlayControl *overlay_game_controls(int *count) { *count = COUNT(g_controls); return g_controls; }
const char *const *overlay_game_about(void) { return g_about; }
}
