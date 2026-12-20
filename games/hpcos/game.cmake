# SPDX-License-Identifier: MIT
# Harry Potter and the Chamber of Secrets (Xbox, USA): what engine/CMakeLists.txt builds for -DGAME=hpcos.
# The step lock: steplock.c with this game's addresses in clock.c.
set(GAME_TARGET hpcos_recomp)
set(GAME_PREFIX HPCOS)
set(GAME_HOOKS_SRC ${GAME_DIR}/hooks.c)
set(GAME_SOURCES
    ${GAME_HOOKS_SRC}
    ${GAME_DIR}/game.c
    ${GAME_DIR}/filecache.c
    ${GAME_DIR}/clock.c
    ${GAME_DIR}/tweaks.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/steplock.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/boot.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/diag.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/xdk/xdk_hooks.c
)
set(GAME_OPTIONS_SRC ${GAME_DIR}/options.cpp)
set(GAME_PAD_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/common/xbox_pad.cpp)
