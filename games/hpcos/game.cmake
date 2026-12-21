# SPDX-License-Identifier: MIT
# Harry Potter and the Chamber of Secrets (Xbox, USA): what engine/CMakeLists.txt builds for -DGAME=hpcos.
# The step lock: steplock.c with this game's addresses in clock.c.
# Hor+ (wideview.c, addresses in view.c) and the settings menu's pause (pause.c).
set(GAME_TARGET hpcos_recomp)
set(GAME_PREFIX HPCOS)
set(GAME_HOOKS_SRC ${GAME_DIR}/hooks.c)
set(GAME_SOURCES
    ${GAME_HOOKS_SRC}
    ${GAME_DIR}/game.c
    ${GAME_DIR}/filecache.c
    ${GAME_DIR}/clock.c
    ${GAME_DIR}/tweaks.c
    ${GAME_DIR}/devtools.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/steplock.c
    ${GAME_DIR}/view.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/wideview.c
    ${GAME_DIR}/pause.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/boot.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/diag.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/xdk/xdk_hooks.c
)
set(GAME_OPTIONS_SRC ${GAME_DIR}/options.cpp)
# The highest Resolution Scale step that held 60 fps in the busiest rooms of the owner's session (M1 Pro, the owner2
# replay, docs/settings-audit.md section 6): every step did, so the first-run step is the display's best one. 0 = no cap.
set(GAME_SCALE_SMOOTH_MAX 8)
set(GAME_PAD_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/common/xbox_pad.cpp)
