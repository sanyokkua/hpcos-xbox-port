// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
//
// A game's settings table (games/<id>/options.cpp, built in with OVERLAY_PREFIX "FO1" / "FO2") against the porting kit's rules (docs/settings-overlay.md): every row has its three help
// parts and real choices, labels and keys are used once, choices rise from left to right with the original first
// (row_order_problem), and the rows that change the picture default to the Xbox's look. The host functions are stubbed.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <unistd.h>

#include "core/overlay_core.h"
#include "tests/test.h"

using namespace ov;

extern "C" {
void nv2a_mtl_post_reload(void) {}
void xa2_set_master_volume(float) {}
static std::string g_picture;
void game_picture_set(const char *screen) { g_picture = screen; }
volatile int nv2a_mtl_fps_overlay, nv2a_mtl_fps_corner, nv2a_mtl_fps_size;
volatile int nv2a_vk_scale_pct, nv2a_vk_fxaa, nv2a_vk_aniso, nv2a_vk_square = 1;
volatile int sl_fps60_want = -1;
volatile int xbox_pad_vibration = 1;
void xbox_pad_set_vibration(int on) { xbox_pad_vibration = on; }
void game_settings_flush(void);   // options.cpp: the quit-time save
// the display the window is on (overlay.h), set by the test: 0 x 0 is an unknown display
static int g_disp_w = 3456, g_disp_h = 2234;
int overlay_host_display_pixels(int *w, int *h) {
  if (!g_disp_w || !g_disp_h) return 0;
  *w = g_disp_w; *h = g_disp_h;
  return 1;
}
}

static bool filled(const char *s) { return s && *s; }
static const OverlayRow *find(const char *label) {
  int n = 0;
  const OverlayRow *rows = overlay_game_rows(&n);
  for (int i = 0; i < n; i++)
    if (!std::strcmp(rows[i].label, label)) return &rows[i];
  return nullptr;
}

int main() {
  char tmpl[] = "/tmp/game_table_test_XXXXXX";
  if (!mkdtemp(tmpl)) return 2;
  setenv("HOME", tmpl, 1);
  unsetenv(OVERLAY_PREFIX "_PLAYER_DIR");                // the settings go to the throwaway HOME only
  core_load();
  core_init(0);

  int n = 0;
  const OverlayRow *rows = overlay_game_rows(&n);
  std::set<std::string> keys, labels;
  CHECK(n > 0);
  for (int i = 0; i < n; i++) {
    const OverlayRow &r = rows[i];
    if (r.visible) r.visible();                        // a dynamic row writes its real choices and help first
    CHECK(filled(r.label) && filled(r.what) && filled(r.see) && filled(r.risk));
    CHECK(labels.insert(r.label).second);
    CHECK(r.choices && r.n > 0 && r.def >= 0 && r.def < r.n);
    // rows that change the game are Tweaks, off by default; 60 fps is one of them
    if (!std::strcmp(r.label, "60 fps")) CHECK(r.tweak);
    if (r.tweak) CHECK(r.section == OV_TWEAKS && r.def == 0);
    const char *why = row_order_problem(&r);
    if (why) std::fprintf(stderr, "order: %s: %s\n", r.label, why);
    CHECK(why == nullptr);
    if (r.key) {
      CHECK(r.values != nullptr);
      CHECK(keys.insert(r.key).second);
      for (int c = 0; c < r.n; c++) CHECK(filled(r.values[c]));
    }
  }
  // the Xbox's look by default: 4:3, original gamma, no effects. The rows with a game hook (Picture, 60 fps,
  // Square Pixels) are checked where the game has them.
  // The Harry Potter games' Picture defaults to Screen: their Hor+ is proven to leave the game as at 4:3
  // (docs/PORTING.md).
  const OverlayRow *pic = find("Picture");
  if (pic) CHECK(!std::strcmp(pic->values[pic->def], std::string(OVERLAY_PREFIX) == "HP1" || std::string(OVERLAY_PREFIX) == "HPCOS" ? "screen" : "4:3"));
  CHECK(find("Gamma") && find("Gamma")->def == 0);
  if (std::string(OVERLAY_PREFIX) == "FO2") CHECK(!find("Effects"));                 // its own bloom; ours showed nothing
  else CHECK(find("Effects") && find("Effects")->def == 0);
  // 60 fps reaches the step lock (taken over there in the menus only)
  const OverlayRow *fps = find("60 fps");
  if (fps) {
    CHECK(std::string(fps->key) == std::string(OVERLAY_PREFIX) + "_FPS60");
    fps->apply(1, 0);
    CHECK(sl_fps60_want == 1);
    fps->apply(0, 0);
    CHECK(sl_fps60_want == 0);
  }
  // Square Pixels: on by default (the renderer's own default), live
  const OverlayRow *sq = find("Square Pixels");
  if (sq) {
    CHECK(sq->def == 1);
    sq->apply(0, 0);
    CHECK(nv2a_vk_square == 0);
  }
  // Resolution Scale starts at the best step for the display the game opens on (CoS: 480 lines, steps 1x 1.5x 2x 2.5x
  // 3x 4x..8x; MacBook Pro 16" 3456x2234: 5x; a 1080p monitor: 2.5x), no higher than the game's smooth-60 cap
  // (game.cmake GAME_SCALE_SMOOTH_MAX), at 2x when the display is unknown, and a saved choice is kept.
  if (std::string(OVERLAY_PREFIX) == "HPCOS") {
    CHECK(GAME_SCALE_SMOOTH_MAX == 7);                     // measured (settings-audit 6)
    const int cap = GAME_SCALE_SMOOTH_MAX * 100;
    auto capped = [cap](int pct) { return std::to_string(cap > 0 && pct > cap ? cap : pct); };
    const OverlayRow *rs = find("Resolution Scale");
    CHECK(rs && std::string(rs->values[rs->def]) == capped(500));
    g_disp_w = 7680; g_disp_h = 4320;                      // an 8K display would need 8x: the cap holds it back
    rs = find("Resolution Scale");
    CHECK(rs && std::string(rs->values[rs->def]) == capped(800));
    g_disp_w = 1920; g_disp_h = 1080;
    rs = find("Resolution Scale");
    CHECK(rs && std::string(rs->values[rs->def]) == capped(250));
    g_disp_w = g_disp_h = 0;
    rs = find("Resolution Scale");
    CHECK(rs && std::string(rs->values[rs->def]) == capped(200));
    // the label names the size drawn for the Picture shape now and the tier: CoS keeps Square Pixels on, so 4:3 is
    // 640 wide at 1x and 16:9 853 (the renderer's square grid); with the switch off the 640 would stay
    setenv("RECOMP_SCREEN", "4:3", 1);
    if (rs && rs->visible) rs->visible();
    CHECK(rs && std::string(rs->choices[1]) == "1.5x  960×720  HD");
    CHECK(rs && std::string(rs->choices[5]) == "4x  2560×1920  2K");
    setenv("RECOMP_SCREEN", "fit", 1);
    nv2a_vk_scale_pct = 300;
    if (rs && rs->visible) rs->visible();
    CHECK(rs && std::string(rs->choices[4]) == "3x  2560×1440  2K" && std::string(rs->see).rfind("3x = 2560×1440", 0) == 0);
    nv2a_vk_square = 0;
    if (rs && rs->visible) rs->visible();
    CHECK(rs && std::string(rs->choices[4]) == "3x  1920×1440  2K" && std::string(rs->see).rfind("3x = 1920×1440", 0) == 0);
    nv2a_vk_square = 1;
    unsetenv("RECOMP_SCREEN");
    // a saved choice wins over the display's best step; with none saved the game starts at the best step
    g_disp_w = 3456; g_disp_h = 2234;
    std::string ini = settings_path();
    std::system(("mkdir -p \"" + ini.substr(0, ini.rfind('/')) + "\"").c_str());
    unsetenv("HPCOS_SCALE");
    std::remove(ini.c_str());
    core_load();
    CHECK(std::to_string(nv2a_vk_scale_pct) == capped(500));
    if (FILE *f = std::fopen(ini.c_str(), "w")) { std::fputs("HPCOS_SCALE=150\n", f); std::fclose(f); }
    unsetenv("HPCOS_SCALE");
    core_load();
    CHECK(row_value(find("Resolution Scale")) == 1);
    CHECK(nv2a_vk_scale_pct == 150);
    // an untouched step is not stored by a quit (game_settings_flush), so it follows the next display
    std::remove(ini.c_str());
    unsetenv("HPCOS_SCALE");
    core_load();
    game_settings_flush();
    std::string text;
    if (FILE *f = std::fopen(ini.c_str(), "r")) { char b[4096]; size_t n = std::fread(b, 1, sizeof b, f); text.assign(b, n); std::fclose(f); }
    CHECK(text.find("HPCOS_SCALE=") == std::string::npos);
    CHECK(text.rfind("; Harry Potter Chamber of Secrets\n", 0) == 0);
    g_disp_w = 1920; g_disp_h = 1080;                        // a 1080p display: 2.5x
    unsetenv("HPCOS_SCALE");
    core_load();
    CHECK(row_value(find("Resolution Scale")) == 3 && nv2a_vk_scale_pct == 250);
    g_disp_w = 3456; g_disp_h = 2234;
    unsetenv("HPCOS_SCALE");
    // The first-run step is for the default Picture (Screen), the one Reset all goes back to, also when the game started
    // with another: a 1600x1200 display is 1200 lines at Screen (4:3 there): 2.5x; 16:9 would be 900 lines: 2x.
    g_disp_w = 1600; g_disp_h = 1200;
    setenv("RECOMP_SCREEN", "fit", 1);
    menu_open();
    core().sec = OV_OTHER; core().zone = ZONE_ROWS;
    core().item = (int)items(OV_OTHER).size() - 1;
    act(ACT_ACCEPT);                                        // All settings: Reset to default
    CHECK(std::to_string(nv2a_vk_scale_pct) == capped(250));
    menu_close();
    unsetenv("RECOMP_SCREEN");
  }
  // the Picture row reaches the host live
  if (pic) {
    pic->apply(1, 0);
    CHECK(g_picture == "fit");
  }
  return TEST_RESULT();
}
