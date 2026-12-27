# Game notes: Harry Potter and the Chamber of Secrets (Xbox)

Facts about this game for developers and AI agents. How each was found: [the log](../PORTING-hpcos.md).

## The game

| | |
|---|---|
| Developer, publisher | Eurocom, Electronic Arts ([reference](https://en.wikipedia.org/wiki/Harry_Potter_and_the_Chamber_of_Secrets_(video_game))) |
| Year | 2002 (same reference) |
| Engine | Eurocom's own (porting kit: `docs/engines/eurocom-hp2.md`) |
| Original picture and speed | 640×480, 4:3; 59.94 pictures and world steps a second |
| Files on the disc | `default.xbe` (the program), about 1,000 files at the top of the disc (`.geo`, `.gdt`, `.sdt`, `.snd`), `EAMusic`, `EASound`, `langtext`, `_USA`, movies (`.xmv`); 2.5 GB |

## Supported discs

| Version | Works | Program | SHA-1 or SHA-256 of the program |
|---|---|---|---|
| Xbox, USA, title id `0x4541000E` | yes | `default.xbe`, 2,174,976 bytes | SHA-1 `dd881f2c786464046f705bbe21f222e847d970ce` |
| Xbox, Europe | no | not checked | |

How the installer recognises the disc: the title id and the size and digest of 13 sections of the program
([`games/hpcos/game.json`](../../games/hpcos/game.json), `mac/xbe_check.py`). The digest of the whole file can differ, because tools
that make disc images change a few bytes of `.text`.

## What is special in this game

- **Clock.** One world step for each picture, with no stopwatch in the step: the game trusts the 60 Hz of the television. The port
  paces the pictures at 59.94 Hz. A late picture is slow motion, as on the Xbox.
- **60 pictures a second** are the game's own speed. There is no frame rate setting.
- **Loading.** A worker thread reads files, and the main thread learns of it by callbacks. The slow disc of the Xbox kept them in
  order; the port keeps that order itself (`filecache.c`).
- **Picture shape.** The game draws 4:3 only. The port widens the camera in the render call and gives the game's own logic the 4:3
  values. The title and the options stack full-screen pictures, so they stay 4:3. No Square Pixels setting: always on.
- **The logic reads the renderer.** Drawn objects get a time stamp, and the game's logic uses it. A wide view must not change it.
- **Cutscenes** are skipped by running every step of them fast. Leaving out the render would change the game's random numbers.
- **Saves:** a SAVE GAME scroll, to the place chosen at New Game. Files: `saves/xboxrecomp/UDATA/4541000e`. Update from 0.1.x: Rebuild
  moves them from `game/UDATA`, never over a save that is already there.

## Traps

| What happens | Why | What to do |
|---|---|---|
| The game breaks far from the cause, without a message | An empty stub stands for a function that is real code | Run the stub check ([Development](../development.md#build-and-run)) after every lift and after every new seed |
| A replay differs only on a busy Mac or a slow disk | Sound or loading followed the Mac's time | Use `HPCOS_SEED`: it ties both to the game's steps, [Replays](../PORTING-hpcos.md#8-replays-and-proofs) |
| Harry stands outside every room after a warp | `HPCOS_WARP` without a start point | Give the start point: `HPCOS_WARP=5:0` |
| A wide picture shows bright sky beside the title | The dark layers of the title are only 4:3 wide | Keep the title and the options 4:3, [Picture](../PORTING-hpcos.md#5-picture-the-wide-view-hor) |
| A graphics callback goes to a null address | XDK 5028 passes callbacks through the clear-color registers | Keep the shared renderer's rule for it, [the log](../PORTING-hpcos.md#a-graphics-callback-called-a-null-address) |

## Addresses and hooks

Valid only for the program above. How we know: read in the code, seen in a run, or concluded. The full list is in the comments of
`games/hpcos/*.c`.

| What | Address | How we know |
|---|---|---|
| Main loop | `0x13170` | read in the code |
| Logic; game update; world render | `0x35110`; `0x35140`; `0x35190` | read in the code |
| Show the picture (Swap) | `0x134D70` | read in the code |
| Level number; next level | `0x527B78`; `0x527B94` | seen in a run |
| Level table (24 bytes a level; description at +0xC) | `0x1E3DE8` | seen in a run |
| Camera mode (0 play, 7 cutscene) | `0x50C2E4` | seen in a run |
| Pause flags (`0x100`: paused); pause check | `0x52FF3C`; `0x4F0D0` | seen in a run |
| Pad read (`XInputGetState`) | `0x17743B` | read in the code |
| Random numbers of the engine | `0x351F0`, `0x35230` | seen in a run |
| File cache worker; stream reader | `0x1146C0`; `0x1136C0` | seen in a run |
| Movie player (the logos are skipped here) | `0x18D40` | seen in a run |
| Save scroll; save routine | `0x54DB0`; `0x4DD30` | seen in a run |
| Harry's update | `0x53710` | seen in a run |

Level numbers: 0 the Burrow, 4 Borgin & Burkes, 5 Diagon Alley, 7 Mulpeppers, 8 the Leaky Cauldron, 10 Gambol & Japes, 12 the Whomping Willow,
30 the Gryffindor common room, 51 title and options.

## Fixes

| Problem | Cause | Fix | Log |
|---|---|---|---|
| Harry could climb and pull on one side only | an 80-bit number was read as 32 bits, so he turned 90° wrong | the translator reads all 80 bits | [climb](../PORTING-hpcos.md#harry-could-climb-and-pull-on-one-side-only) |
| Freeze after a door in the Leaky Cauldron | the end of a function was an empty stub | the function is translated whole | [stubs](../PORTING-hpcos.md#empty-stubs-on-real-code) |
| The speech of a skipped cutscene played on | the scene ran faster than its sound | sound and scene run at one speed | [Skip Cutscenes](../PORTING-hpcos.md#6-skip-cutscenes) |
| Slow motion in two shops | the renderer did needless work for every corner point | only the data that needs converting is walked | [speed](../PORTING-hpcos.md#slow-motion-in-mulpeppers-and-gambol--japes) |
| Replays differed on a busy Mac | the sound chip followed the Mac's clock | it follows the game's steps in proofs | [Replays](../PORTING-hpcos.md#8-replays-and-proofs) |
| Replays differed on a slow disk | loads ended on the Mac's time | loads answer at fixed steps in proofs | [Replays](../PORTING-hpcos.md#8-replays-and-proofs) |
| Sound late after a skipped cutscene | silence filled the sound queue | the queue is emptied at the end | [Skip Cutscenes](../PORTING-hpcos.md#6-skip-cutscenes) |
