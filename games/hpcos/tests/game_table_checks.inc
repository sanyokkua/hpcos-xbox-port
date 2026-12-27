// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
//
// Harry Potter and the Chamber of Secrets: its part of games/common/tests/table_test.cpp.

// Picture defaults to Screen: this game's Hor+ is proven to leave the game as at 4:3 (docs/PORTING-hpcos.md).
static const char *const kPictureDefault = "screen";

static void game_table_checks(const OverlayRow *) {
  // No key drives two buttons (Enter on A and Start selected and paused at once). The D-pad and the left stick share
  // the arrows.
  {
    int nc = 0;
    const OverlayControl *controls = overlay_game_controls(&nc);
    std::set<std::string> used;
    CHECK(nc > 0);
    for (int i = 0; i < nc; i++) {
      const OverlayControl &c = controls[i];
      if (c.console_control == XB_LSTICK_X || c.console_control == XB_LSTICK_Y) continue;
      std::string all = c.default_key;
      for (size_t at = 0, end; at <= all.size(); at = end + 1) {
        end = all.find('|', at);
        if (end == std::string::npos) end = all.size();
        CHECK(used.insert(all.substr(at, end - at)).second);
      }
    }
    for (int i = 0; i < nc; i++) {   // Enter is A's, not Start's
      const bool enter = std::string(controls[i].default_key).find("Return") != std::string::npos;
      CHECK(enter == (controls[i].console_control == XB_A));
    }
  }
  CHECK(find("Bloom"));
  // Resolution Scale starts at the best step for the display the game opens on (CoS: 480 lines, steps 1x 1.5x 2x 2.5x
  // 3x 4x..8x; MacBook Pro 16" 3456x2234: 5x; a 1080p monitor: 2.5x), no higher than the game's smooth-60 cap
  // (game.cmake GAME_SCALE_SMOOTH_MAX), at 2x when the display is unknown, and a saved choice is kept.
  {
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
    if (FILE *f = std::fopen(ini.c_str(), "w")) { std::fputs("HPCOS_SCALE=150\n", f); std::fclose(f); }
    core_load();
    CHECK(nv2a_vk_scale_pct == 150);                        // a choice for Reset all to undo
    setenv("RECOMP_SCREEN", "fit", 1);
    menu_open();
    core().sec = OV_OTHER; core().zone = ZONE_ROWS;
    core().item = (int)items(OV_OTHER).size() - 1;
    act(ACT_ACCEPT);                                        // All settings: Reset to default
    CHECK(std::to_string(nv2a_vk_scale_pct) == capped(250));
    menu_close();
    unsetenv("RECOMP_SCREEN");
  }
}
