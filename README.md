# Harry Potter Chamber of Secrets for Mac

*Harry Potter and the Chamber of Secrets* (Eurocom / Electronic Arts, 2002), the original Xbox version, running natively on Apple
Silicon Macs.

**Version 0.2.2.** Experimental, worked on when time allows; **not actively supported**. You need your own disc image;
this repository holds no game code or data.

## What it is

The game's own program, translated from the Xbox's x86 code into C and compiled for your Mac. It is not an emulator: there is no
virtual Xbox, the game runs as a normal Mac app, with the disc's own levels, voices, music, cutscenes and movies. On top of that it
has the things that make it play well on a Mac:

- **Resolution** up to 8x the Xbox's (base 640x480; the menu shows the size of each step).
- **Picture:** 4:3, 16:9 or Screen (the default: your display's shape, up to 16:9). The wide views show more of the world at the
  sides (Hor+) with the HUD at the screen's edges; the game's logic is unchanged (the same recorded play gave the same game
  at 4:3, 16:9, 16:10 and Screen).
- Anti-aliasing, sharper textures at an angle (anisotropic filtering), gamma, an optional bloom.
- **A settings menu over the game** (Back + Start or F1). In play it pauses the game with the game's own pause menu.
- **Controller and keyboard**, with rumble; the keyboard can act as a controller.
- **Tweaks:** skip the logo movies, and skip cutscenes.
- **An installer app** that checks your disc, builds the game, and can stop, rebuild or remove it.

**Status (2026-12-20):** played on 0.2.0 from the logos through the Burrow, Diagon Alley and its shops, the flying car and
the forest, to Hogwarts and the first flying lesson, with saves. The rest of the school year has not been played on the Mac.

- Apple Silicon and **macOS 15 or newer** only, and only the **Xbox USA disc** (the PAL edition is not supported).

How it was made, step by step: [docs/PORTING.md](docs/PORTING.md). Changes per version: [CHANGELOG.md](CHANGELOG.md).

## Requirements

- An Apple Silicon Mac with macOS 15 or newer.
- Apple's Command Line Tools (the installer checks and tells you how to get them). Xcode is not needed.
- Your own disc image (ISO) of the **USA Xbox release** of *Harry Potter and the Chamber of Secrets*.

Measured on an M1 Pro (2026-12-20, the Burrow, a recorded 4-minute session replayed at each Resolution Scale): the
game holds its 60 fps at every scale up to 8x. The graphics card work per frame grows from about 3 ms at 1x to 12 ms
at 8x (24 ms at the busiest moment); graphics memory from about 290 MB at 1x to 430 MB at 4x and 870 MB at 8x, plus
about 260 MB for the game itself. A slower Mac: start at 2x-3x. Disk space for the installed game is measured at the
release.

## Install and play

Nothing of the game is included: the installer builds it on your Mac from your disc.

1. Download `Harry-Potter-Chamber-of-Secrets-<version>.dmg` from [Releases](https://github.com/sanyokkua/hpcos-xbox-port/releases)
   (or build it with `tools/make_dmg.sh`, see below), open it. **Harry Potter Chamber of Secrets Installer** runs right from the
   disk image: copying it to Applications is not needed. It is not a launcher: once the game is installed you can delete it;
   open it from the DMG again to rebuild or remove the game.
2. **Open it.** The installer isn't notarized by Apple, so the first time macOS refuses. Close that message (don't move it to the
   Trash), go to **System Settings > Privacy & Security**, scroll to the message about it, click **Open Anyway** and confirm.
3. **Drop your disc image** on the window, or click Choose. The installer checks that it is the USA disc before anything is
   written. If Apple's Command Line Tools are missing, macOS offers to install them: click Install, and the installer goes on
   when they are there.
4. **Check where it goes** and press **Install**. It copies the game's files, translates the game's program to C, compiles it and
   builds the app. A window shows how far it is. You can press **Stop** at any time: it removes what it wrote.
5. **Harry Potter Chamber of Secrets** is put in Applications (in `~/Applications` when Applications isn't writable). Play it
   from there. You can delete the disc image afterwards. Opening the installer again offers **Rebuild** (keeps your saves and
   settings) and **Remove** (keeps your saves unless you tick the box).
6. **Installed 0.1.x?** Open the new installer: over a 0.1.x install it shows **Rebuild**, which does not ask for the disc again.
   Your saves move to `saves/xboxrecomp/`, and only the settings you had changed go to the new settings menu; the others take
   the new defaults (the old file stays as `player/settings-0.1.ini`).

### Controls

**A controller** works as on the Xbox: anything macOS knows (Xbox, PlayStation, MFi), with rumble. Connect it before or while
the game runs. A modern pad's bumpers stand in for the original controller's White and Black buttons: **LB is White, RB is
Black** (as in xemu).

**The keyboard** drives the game when no controller is connected (Controls > Keyboard as Controller can make it always or
never). The keys can be changed in the settings menu (Controls):

| Key | Xbox controller | In the game |
|---|---|---|
| W A S D, arrows | left stick, D-pad | walking; menus |
| Space, Enter | A | select |
| Esc, Backspace | B | back |
| Left Shift / F | X / Y | actions |
| Q / E | White / Black | |
| Z / X | left / right trigger | |
| Tab | Back | |
| P | Start | pause |
| I J K L | right stick | the camera |

What White, Black, the triggers and Back do in the game has not been checked yet; the controls page of the settings menu says
"Not checked yet" for them.

### The settings menu

Open it with **Back + Start** together on a controller, or **F1** (on a MacBook **fn+F1**, unless the F-keys are set as standard
keys) or **Cmd+,**. In play the game pauses behind it on its own pause menu (not in a cutscene); when you close the menu the
pause stays up and Start resumes the game, as on the Xbox. The menu has the pages Graphics, Sound, Controls, Tweaks and Other.
Up and Down choose, Left and Right change, **B** (Esc) goes back. The mouse reaches everything. Under the list, the chosen
setting says what it does, what you will see and what to watch out for. Every setting changes at once, except where marked.

| Page | Setting | Choices (default in bold) |
|---|---|---|
| Graphics | Display mode | Window, **Full Screen** (F11 also switches it) |
| | Resolution Scale | 1x (640x480), 1.5x, 2x, 2.5x, 3x, 4x, 5x, 6x, 7x, 8x, each with its size and tier ("4x  2560×1920  2K"); **the best step for your display, at most 7x** (see below) |
| | Picture | 4:3 (the Xbox's), 16:9, **Screen** (your display's shape, up to 16:9) |
| | Show FPS, FPS Corner, FPS Size | **Off**; Top left; Medium |
| | Anti-Aliasing | Off, **On** |
| | Anisotropic Filtering | Off ... **16x** |
| | Gamma | **Original**, Modern (brighter), Warm |
| | Effects | **Off**, Bloom |
| Sound | Master Volume | 0% to 100%, **100%** |
| Controls | Vibration | Off, **On** |
| | Keyboard as Controller | Off, **Without a controller**, Always |
| | Pad diagram, key list, Test controller and keys, Reset keys | |
| Tweaks | Skip Logo Movies | **Off**, On: no Warner Bros. and EA logos at the start (read at start: restart the game) |
| | Skip Cutscenes | **Off**, On: press **Start** or **Back** in a cutscene and it runs to its end, about 4x as fast and muted, with a picture now and then |
| Other | Game files, Saves, Logs; About; Reset all settings; Exit Game | |

**Resolution Scale on the first start** is the smallest step that fills your display's height (a 16" MacBook Pro needs
5x, a 1080p screen 2.5x, a 1440p screen 3x), but never above 7x: the highest step that kept 60 frames a second in every
test run of the busiest scene measured on an M1 Pro (8x dropped frames there once). A slower Mac may need a lower step.
If the display is not known it starts at 2x. The help under the setting names the best step for your display, or the
best one for smooth 60 fps when your display would need more. Every step stays selectable; your choice is saved and kept, and Reset all goes back to the first-start step. The mouse pointer is hidden
over the game and shows only while the settings menu is open.

Skip Cutscenes leaves the game unchanged: the cutscene still runs every step, so the game is in exactly the same state after it
as without the skip (checked step by step). A cutscene in two parts goes on into the second; choice prompts and the pause menu
are left alone. Start and Back in a cutscene do not reach the game while it is on.

No Ambient Occlusion row (it can band and was not proven here), no Detail Distance (the game has no detail table), no LFE row (the
game sends no sound there) and no Frame Rate row (the game already presents every frame). The game's own sliders for music, speech
and effects are in its **Options**. Proof for each row: [docs/settings-audit.md](docs/settings-audit.md).

### Saving and quitting

The game saves the way it always did: walk up to a **SAVE GAME** scroll and press A. It saves to the slot picked at New Game, and
**Continue** on the title loads it. To quit, use **Exit Game** in the settings menu, **Cmd+Q**, or close the window. Progress
since your last save in the game is lost, as when an Xbox is switched off.

### Your files

Everything is in `~/Library/Application Support/Harry Potter Chamber of Secrets/` (`game/`, `saves/` and `logs/` can be
elsewhere if you changed them at install; `paths.ini` says where):

| File or folder | What |
|---|---|
| `install.json`, `paths.ini` | the installer's record; where the game's files, saves and logs are |
| `game/` | the disc's files |
| `saves/` | the game's saves (`xboxrecomp/UDATA/`) |
| `player/` | `settings.ini` (the settings menu) |
| `cache/` | the shader cache |
| `logs/` | the game's log and the installer's logs (Other > Logs opens the folder) |

To remove the game, open the installer and choose **Remove**.

## Known issues and limits

- **Played on 0.2.0 by the owner for 52 minutes (2026-12-20):** the Burrow, Diagon Alley and its shops (Borgin & Burkes,
  Flourish & Blotts, the Leaky Cauldron, Gambol & Japes, Mulpeppers), the flying car and the forest, Hogwarts up to the
  Gryffindor common room and the flying lesson. Picture, sound, pad, vibration and saving at a scroll worked; no freeze in
  the Leaky Cauldron (0.1.x froze at its cellar door). Later chapters were not played yet.
- **Wide pictures (16:9, Screen)** are for play: the front end (title, Options) and the movies keep their 4:3 shape with
  bars, and the scroll menus (inventory, TO DO, maps) stay in the 4:3 middle, as on the Xbox.
- **Skip Cutscenes** replays the same way every time from 0.2.0's latest build on (a recording with a skipped cutscene
  replays identically). The owner's first play-test recording, made before that fix, replays only to its third minute.
  Test replays no longer depend on how busy the Mac or how slow the disk is (0.2.1, PORTING 3u and 3y).
- **Enter after an update:** a settings file written by 0.2.0 may still list Enter for Start; Controls > Reset keys
  makes it A only.
- **A rare crash at the title screen**, seen once in about 30 test runs (2026-12-21, on 0.2.0's build); cause not
  found yet. Start the game again if it happens.
- **No reverb.** The stand-in for the Xbox's sound chip runs no effect programs; this affects every port on this engine.
- **Only the USA Xbox disc.** The PAL edition is not supported.

If something breaks, the log (Other > Logs) says where; please attach it to an issue.

## Screenshots

From the owner's play test of 0.2.0 on an M1 Pro (2026-12-20), Picture: Screen, 60 fps (the counter in the corner); the
Resolution Scale shot from a test run of 0.2.1 at its first-start step.

| | |
|---|---|
| ![Fred, George and Ron at the Burrow (a cutscene)](docs/screenshots/burrow-cutscene.webp) | ![De-gnoming the Burrow's garden at sunset](docs/screenshots/burrow-gnomes.webp) |
| Fred, George and Ron at the Burrow (a cutscene) | De-gnoming the Burrow's garden at sunset |
| ![Spell practice in the Burrow's barn](docs/screenshots/burrow-barn.webp) | ![Diagon Alley](docs/screenshots/diagon-alley.webp) |
| Spell practice in the Burrow's barn | Diagon Alley |
| ![Flourish & Blotts](docs/screenshots/flourish-blotts.webp) | ![Collecting Bertie Bott's beans in a cellar](docs/screenshots/leaky-cellar.webp) |
| Flourish & Blotts | Collecting Bertie Bott's beans in a cellar |
| ![A shop in Diagon Alley](docs/screenshots/apothecary.webp) | ![Gambol & Japes](docs/screenshots/shop-counter.webp) |
| A shop in Diagon Alley | Gambol & Japes |
| ![The forest by night](docs/screenshots/forest-mushrooms.webp) | ![Rescuing Ron in the forest (a cutscene)](docs/screenshots/forest-ron.webp) |
| The forest by night | Rescuing Ron in the forest (a cutscene) |
| ![Ron and Harry at Hogwarts (a cutscene)](docs/screenshots/hogwarts-door.webp) | ![Hogwarts' entrance hall](docs/screenshots/hogwarts-hall.webp) |
| Ron and Harry at Hogwarts (a cutscene) | Hogwarts' entrance hall |
| ![The flying lesson](docs/screenshots/flying-lesson.webp) | ![Flying through the rings](docs/screenshots/flying-rings.webp) |
| The flying lesson | Flying through the rings |
| ![The game's own pause, opened from the settings menu](docs/screenshots/game-paused.webp) | ![The intro movie](docs/screenshots/intro-movie.webp) |
| The game's own pause, opened from the settings menu | The intro movie |
| ![The settings menu: Graphics](docs/screenshots/settings-graphics.webp) | ![Controls: the pad, the keys, what each button does](docs/screenshots/settings-controls.webp) |
| The settings menu: Graphics | Controls: the pad, the keys, what each button does |
| ![Tweaks: Skip Logo Movies and Skip Cutscenes](docs/screenshots/settings-tweaks.webp) | ![The main menu](docs/screenshots/main-menu.webp) |
| Tweaks: Skip Logo Movies and Skip Cutscenes | The main menu |
| ![The settings menu, Resolution Scale](docs/screenshots/settings-resolution-scale.webp) | |
| The settings menu: Resolution Scale at the first-start step | |

## How it works

The Xbox runs the game's program, an x86 file called `default.xbe`, on an Intel CPU with Microsoft's kernel and an NVIDIA
graphics chip. A Mac has none of these, so:

- **The program is translated once, on your Mac.** xboxrecomp's translator (Python) reads `default.xbe`, finds its functions and
  writes each as a C function. Apple's compiler turns that C into ARM code. The download holds none of the game.
- **A runtime stands in for the Xbox.** What the game asked of the Xbox's kernel (threads, files, saves, timers) is done with
  macOS. The memory layout is the Xbox's own, so the game's pointers work unchanged.
- **Graphics:** the game still writes the Xbox graphics chip's command lists. The runtime reads them and this project's Metal
  renderer draws them on your Mac's GPU at a higher resolution, with the picture effects on top. For this game the renderer
  learned fog, the chip's video overlay (for the movies) and a few details of the XDK this game was built with.
- **The game clock (step lock):** the game's frames are paced at 59.94 Hz, so the game runs the same at every setting.
- **Sound:** the Xbox's audio chip is emulated (xemu's code) and played through SDL. The movies are the game's own XMV files,
  decoded by the game and drawn by the renderer.
- **Hand-written parts:** a few dozen functions are replaced or wrapped by hand in `games/hpcos/` (`hooks.c`, `filecache.c`,
  `clock.c`, `view.c`, `pause.c`, `tweaks.c`): the wide view, the pause from the settings menu, the step lock, the file-cache
  hold, the logo and cutscene skips. They are written from facts about this game, not from other ports' code.

## Architecture

### From your disc to the app (once, when you install)

```mermaid
flowchart LR
    ISO["your disc image<br/>(Xbox, USA)"] -->|"read-only check"| GAME["the disc's files<br/>Application Support"]
    GAME -->|"default.xbe"| LIFT["xboxrecomp's translator<br/>(Python + Capstone)"]
    LIFT --> C["the game's code as C"]
    C --> CLANG["clang<br/>(Command Line Tools)"]
    KIT["installer kit: the runtime, the Mac host,<br/>the game's hooks and the settings menu, compiled; SDL"] --> CLANG
    CLANG --> APP["Harry Potter Chamber of Secrets.app"]
```

### While you play

```mermaid
flowchart TB
    subgraph mac["Mac host (engine/src/apple, overlay/)"]
        EV["main thread: window, keyboard,<br/>controllers (SDL)"]
        MENU["settings menu (overlay/)"]
        PLAYER["player folder, settings.ini"]
    end
    subgraph game["the game (translated to C)"]
        CODE["the game's functions<br/>+ hand-written hooks (games/hpcos)"]
    end
    subgraph runtime["Xbox runtime (engine/xboxrecomp)"]
        KRN["kernel: threads, files, saves, timers"]
        LOCK["step lock (engine/src/common)"]
        PAD["controller (USB pad)"]
        APU["audio chip (from xemu)"]
        PB["graphics command lists"]
    end
    EV --> PAD --> CODE
    EV -->|"Back+Start, F1"| MENU
    CODE --> KRN
    LOCK --> CODE
    CODE --> APU --> OUT["SDL sound"]
    CODE --> PB --> MTL["Metal renderer<br/>+ picture effects"]
    MENU -->|"drawn over the frame"| MTL
    MTL --> SCREEN["your screen"]
```

### The repository

| Folder | What |
|---|---|
| `engine/` | shared code: the runtime and translator (`xboxrecomp/`), the Mac host (`src/apple/`), boot, pad and step lock (`src/common/`), the XDK library hooks (`src/xdk/`). It names no game |
| `games/hpcos/` | this game: hooks, wide view, pause, tweaks, settings table (`options.cpp`), seeds, game facts (`game.json`) |
| `overlay/` | the porting kit's settings menu (Dear ImGui and the Roboto font) |
| `installer/`, `mac/` | the installer app, its disc probe and the scripts it runs on your Mac (copy, build, icon, app, settings upgrade) |
| `tools/` | for developers: dependencies, release build, boot check, play, recording and replay, the DMG, the publish check |
| `tests/` | the DMG holds no game code or data; the shared engine names no game; tests of the scripts |
| `docs/` | how the port was made, the settings proofs, screenshots |

Everything the port is built from is in this repository; nothing is downloaded at build time but SDL's pinned source and
Capstone (pip). The repository and the DMG hold no game files and no translated code.

### Build from source (macOS, Apple Silicon)

```sh
brew install cmake ninja
python3 -m venv .venv && .venv/bin/pip install 'capstone==5.0.9' pytest
python3 mac/copy_disc.py --game hpcos <your .iso> game/hpcos   # the disc's files, checked
tools/build_deps.sh                   # SDL3 + sdl2-compat -> build/deps
GAME_XBE=game/hpcos/default.xbe tools/build_release.sh hpcos   # translate and build -> build/release/hpcos
RECOMP_NO_DIALOG=1 tools/smoke.sh hpcos 75   # boot check with frame dumps
tools/play.sh hpcos                   # play this build (its own player folder)
tools/make_dmg.sh <your .iso>         # the installer DMG, checked by tests/dmg_no_game_code.sh
ctest --test-dir build/release/hpcos  # the game's unit tests
installer/test.sh                     # the installer's tests (temp folders only)
```

Check the exact options of each script at its top. Lift audits after every lift: `tools/stubcheck.py hpcos`,
`tools/switchaudit.py hpcos`. Proof runs (`HPCOS_SEED`, `HPCOS_STEP_LOG`, `HPCOS_PAD_RECORD` / `HPCOS_PAD_REPLAY`,
`tools/record_play.sh hpcos <dir>`) and the other switches are in [AGENTS.md](AGENTS.md) and
[docs/PORTING.md](docs/PORTING.md). The installer without a window: `HPCOS_NO_UI=1` with `HPCOS_IMPORT_ISO=<image>` and
`HPCOS_INSTALL_DIR=<folder>`.

## Documentation

| Document | What |
|---|---|
| [CHANGELOG.md](CHANGELOG.md) | changes per version |
| [docs/PORTING.md](docs/PORTING.md) | how the port was made: each problem, its cause, the fix and the evidence; the 0.2.0 migration (section 0) |
| [docs/settings-audit.md](docs/settings-audit.md) | how each setting was proven in the running game, and the replay matrix |
| [AGENTS.md](AGENTS.md) | for developers and coding agents working on this repository |
| [porting kit](https://github.com/sanyokkua/porting-kit) | the method, the installer and settings-menu templates, and the lessons from this and the other ports |

## Thanks

This port is built on other people's work. The shared engine is that of this series' [Sorcerer's
Stone port](https://github.com/sanyokkua/hp1-xbox-port) (0.2.0), which took it from the
[FlatOut port](https://github.com/sanyokkua/flatout-xbox-port), which took it from the
[NFS Underground port](https://github.com/sanyokkua/nfsu-xbox-port). The two Harry Potter games are by different studios and have
different engines; only the Xbox platform stack is shared.

| Project | Author | What it gives this port | License |
|---|---|---|---|
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) | sp00nz | the Xbox translator and runtime | MIT |
| [nfsu1-sw](https://github.com/antoxa2584x/nfsu1-sw) | antoxa2584x (Anton Artemov) | how an Xbox game is translated, and the lifter and runtime fixes that remain in the shared engine (the kernel and timing code are rewritten and ours) | no license file; used with credit under this project's GPL-3.0-or-later |
| [nfsu2-ios](https://github.com/myUdav4iik/nfsu2-ios) | myUdav4iik | generic engine changes in `engine/xboxrecomp`, as far as they remain (the renderer and Mac host here are written from scratch) | no license file; as above |
| [nfsu1-android](https://github.com/cherepavel/nfsu1-android) | cherepavel | ideas behind runtime fixes in the shared engine (our code is written from descriptions) | GPL-3.0-or-later |
| [HP-COS-Xbox-Recomp](https://github.com/MiddleDucky/HP-COS-Xbox-Recomp), [HP2-Recompiled](https://github.com/Barthes-Recompiled/HP2-Recompiled), [HP-PS-Xbox-Recomp](https://github.com/MiddleDucky/HP-PS-Xbox-Recomp) | MiddleDucky, Barthes-Recompiled | facts about this game (hidden functions, the controller functions, the file-cache race, the logo movies) and the idea of a cutscene fast-forward. Versions up to 0.1.4 carried code that followed theirs; since 0.2.0 none of their code is here | MIT (nothing copied) |
| [xemu](https://github.com/xemu-project/xemu) | xemu team | the audio chip in xboxrecomp | LGPL-2.1-or-later |
| [reUndr-ps5](https://github.com/bystritskiy/reUndr-ps5) | bystritskiy | the idea of the disc check by the executable's section digests | MIT |
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut | draws the settings menu | MIT |
| [Roboto](https://fonts.google.com/specimen/Roboto) | Google | the settings menu's font | Apache-2.0 |
| [Capstone](https://github.com/capstone-engine/capstone) | Capstone team | reads the x86 code for the translator | BSD-3-Clause |
| [SDL](https://github.com/libsdl-org/SDL), [sdl2-compat](https://github.com/libsdl-org/sdl2-compat) | SDL team | window, input, controllers, sound | Zlib |

Other ports in this series: [Sorcerer's Stone](https://github.com/sanyokkua/hp1-xbox-port),
[FlatOut](https://github.com/sanyokkua/flatout-xbox-port), [NFS Underground](https://github.com/sanyokkua/nfsu-xbox-port),
[NFS Underground 2](https://github.com/sanyokkua/nfsu2-xbox-port), [NFS Hot Pursuit 2](https://github.com/sanyokkua/nfs-hp2-ps2-port).

The license texts are in [LICENSES/](LICENSES/) and in the installer; details in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

GPL-3.0-or-later as a whole ([LICENSE](LICENSE), [NOTICE](NOTICE)). The installer, the settings menu, `games/hpcos/` and the
parts of `engine/` written for this project (named in [NOTICE](NOTICE)) are MIT. The files of nfsu1-sw and nfsu2-ios that remain
keep their authorship and have no license file upstream. **If you reuse this code, keep the credit to those projects and their
links.** xboxrecomp's xemu parts stay under the LGPL-2.1: the installer links them on your Mac, so they can be relinked with
your own versions.

## Legal notice

Unofficial fan project, not affiliated with or endorsed by Warner Bros., Electronic Arts, Eurocom or Microsoft. Harry Potter characters,
names and related indicia are trademarks of and © Warner Bros. Entertainment Inc.; the game was developed by Eurocom and published by Electronic Arts Inc.;
Xbox is a trademark of Microsoft. This repository and its releases contain no game code and no game data: you need your own
legally obtained copy of the game, and the game is built from it on your own Mac.
