# AGENTS.md: Harry Potter and the Chamber of Secrets (Xbox) for Mac

*Harry Potter and the Chamber of Secrets* (Xbox, USA, 2002, Eurocom, XDK 5028, title id `0x4541000E`) as a native
Apple Silicon macOS app by static recompilation: xboxrecomp's lifter turns the game's `default.xbe` into C, a runtime
stands in for the Xbox (kernel, NV2A, APU, USB pad), a Metal renderer and a Mac host run it. The player supplies their
own disc image; the DMG holds no game code. Read [README.md](README.md), then [docs/PORTING.md](docs/PORTING.md) (cause,
fix, evidence for every step) and the porting kit (https://github.com/sanyokkua/porting-kit): `docs/platforms/xbox.md`,
`docs/engines/eurocom-hp2.md`, `docs/games/hp2-chamber-of-secrets-xbox.md`, `docs/migration.md`.

This is **not** HP1's engine (HP1 Xbox is Warthog, XDK 5659). Only the platform stack is shared with
[hp1-xbox-port](https://github.com/sanyokkua/hp1-xbox-port); every game hook here was found on this disc.

## Status (2026-12-20: 0.2.0 released)

| Area | State |
|---|---|
| Engine, lifter, renderer | HP1 0.2.0's tree (itself FlatOut's) plus CoS's needs: fog unit, W-buffer, XDK 5028 `InsertCallback` latch, lifter fixes for lost switch arms and false alias entries |
| Boot, movies, menus, saves | work in scripted runs; boot 20 of 20; logo, Warner and intro movies through the video overlay |
| Game speed | step lock at 59.94 Hz on by default; a 14,227-step seeded recording replays identically (3 runs, a stall, 1x and 4x) |
| Installer, DMG | kit SwiftUI installer; headless install / Stop / Remove and the upgrade from a 0.1.3 folder (saves moved, changed settings kept) checked |
| Tweaks | Skip Logo Movies done; Skip Cutscenes rewritten: off by default, identical to no skip (step log), about 4x |
| Picture, pause, rows | done: Hor+ (Screen default), the game's pause from the menu, Exit Game, all rows; 2D fixes at wide pictures in work |
| Overlay (0.2.1) | as HP1 main: pointer hidden over the game (shown with the menu), Resolution Scale choices with size and tier, first run at the display's best step, at most 7x (the measured smooth-60 cap), shared step-list help (3v) |
| HP1 backport (0.2.1, branch) | engine review fixes (3w) and the shared settings/installer fixes (3x): settings.ini stores only changes, labels with the real width, Finish without Stop, game-running guard |
| Owner play test | 2026-12-20, 52 min up to the flying lesson, 9/10: slow motion in two shops (fixed: per-vertex CPU work, 3q), two 2D spots (fixed, 3n), Skip Cutscenes now replay-deterministic (load gap and APU clock tied to the skip, 3o); owner1 itself still splits at tick 3857 (not the APU clock, the wide view or the pass counters; not found); owner2 now replays identically on a busy Mac too (APU lock, 3u); rec3 at 8x under load and on a slow disk too (loads and streams on the passes, 3y); owner1 also splits on its own build ee2a56c (3y); PORTING section 7 |

## Layout

- `engine/`: shared code. `xboxrecomp/` runtime and lifter; `src/apple/` Mac host; `src/common/` boot, pad, step lock;
  `src/xdk/` XDK library hooks. It names no game (`tests/shared_neutral.sh`).
- `games/hpcos/`: `game.cmake`, `game.json`, `lift.env`, `seed_functions.json`, `hooks.c` (the one file of hand-written
  replacements the lifter reads), `clock.c` (step lock), `filecache.c`, `options.cpp`, `hpcos_logic.h` and its tests.
- `overlay/`, `installer/`, `mac/`, `tools/`, `tests/`, `docs/`.

## Build and test

- Python: `.venv` (`capstone==5.0.9`, `pytest`). Lift: `engine/tools/regen.sh hpcos` with `GAME_XBE`, `RECOMP_GEN_DIR`
  outside the repo and an absolute `PYTHON` (`LIFT_ONLY=1` after editing `hooks.c`).
- Build: `GAME_XBE=<xbe> tools/build_release.sh hpcos`; tests: `ctest --test-dir build/release/hpcos`;
  `installer/test.sh` (not plain `swift test` under the Command Line Tools); Python tests from the repo root:
  `python3 -IB -m unittest discover -s tests -p 'test_*.py'`.
- Smoke: `RECOMP_NO_DIALOG=1 GAME_DIR=<extracted game> TMPDIR=<scratch> tools/smoke.sh hpcos 75`. Look at the frame
  dumps it writes: a run can pass and still draw the wrong picture.
- Lift audits after every lift: `tools/stubcheck.py hpcos`, `tools/switchaudit.py hpcos`, no lifted function opening on
  `if (_flags`.
- Proof runs: `HPCOS_SEED`, `HPCOS_STEP_LOG`, `HPCOS_PAD_RECORD/REPLAY`, `HPCOS_STALL`, `HPCOS_SHOT_STEPS` +
  `HPCOS_SHOT_DIR`; `tools/record_play.sh hpcos <dir>` records a session, `--replay` compares it live and prints the
  first differing tick. A replay is progress only while identical to its recording.

## Working rules

- Throwaway `HOME` for every run of a built game or the installer; `RECOMP_NO_DIALOG=1` for scripted runs. No game code
  or data in any commit (`tools/publish_check.sh`). Never run Windows executables.
- Determinism check before merging changes that can touch the game's logic, clock, input or graphics commands: the
  seeded replay at the default and at 4x must stay identical.
- No physics or gameplay changes in the default. A setting may only make the game better; what cannot be proven is off
  by default and marked experimental.
- Clean-room rule: no code from other ports (HP-COS / HP-PS by MiddleDucky, HP2-Recompiled, nfsu2-ios, NFSU2Deadware);
  their facts and ideas only, through the kit's method (`docs/migration.md`).
- Git: small commits on a feature branch; push, tag, release or a repo change only with the owner's OK, each time.

## Licence

GPL-3.0-or-later as a whole while it holds inherited GPL parts; files written for this project are MIT (SPDX line). See
NOTICE and THIRD_PARTY_NOTICES.md (their credits are updated at the end of the 0.2.0 migration).
