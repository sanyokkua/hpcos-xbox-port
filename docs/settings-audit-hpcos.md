# Settings audit (Harry Potter and the Chamber of Secrets, Xbox, Mac port)

**Status:** version 0.2.3. One line per row of the settings menu (`games/hpcos/options.cpp`, `games/hpcos/menu.json`; the
kit's core adds Controls, the folders, About and Reset). The rule: a setting may only make the game better, never worse;
what cannot be proven is off by default or not offered; the original stays; choices rise from left to right, the original
or off first (`game_table_test`). Status words: `proven`, `partly` (what is missing is named). Measured on an Apple M1 Pro
(3456x2234 panel), macOS 27.

## 1. Method

- Throwaway HOME and an APFS clone of the game files for every run; `RECOMP_NO_DIALOG=1`; a smoke timer ends the run.
- **Replay** (`tools/record_play.sh`, PORTING "Replays and proofs"): seed 1234, one recording from New Game (the Burrow's two
  opening cutscenes and 4,500 steps of scripted walking, 12,000 world steps), replayed with one row changed and the
  step logs compared.
- **Live:** `HPCOS_OVERLAY_SCRIPT` opens the menu in play, changes a row, closes it; Start resumes the game's pause;
  `HPCOS_OVERLAY_SHOT` takes the presented picture. Each change logs `[overlay] <row> = <value>` and the renderer or
  host its own line.

## 2. The rows

| Row (key) | Choices, default | Code | Proof | Status |
|---|---|---|---|---|
| Display mode (`RECOMP_FULLSCREEN`) | Window, **Full Screen** | host | the shared host row; audit runs are in a window | partly: no live switch here |
| Resolution Scale (`HPCOS_SCALE`) | 1x … 8x (with 1.5x, 2.5x), **the display's best step, at most 7x** (the smooth-60 cap, section 6; 2x if the display is unknown) | renderer; labels, help and the first-run step from `overlay/core/resolution_scale.cpp` (step-list functions) and the display's native pixels (read before the settings load) | base `[GPU] surface … clip 640x480` (640×480 a step); live 2x → 1.5x → 1x logged (`[overlay] Resolution Scale = …`, `[MTL] rendering at 1x`). First run (no `settings.ini`, 16" MacBook Pro, full screen): `[MTL] rendering at 5x`, the row at `5x  3200×2400  4K` with "This is the best step for this display (3456×2234 pixels): the smallest step that fills its 2234 lines" (shot); Right gave `6x  3840×2880  4K`. `game_table`: 5x on 3456×2234, 2.5x on 1920×1080, 7x on 7680×4320 (capped), 2x unknown, a saved `HPCOS_SCALE=150` kept, Reset all gives the step of the default Aspect Ratio | proven |
| Aspect Ratio (`RECOMP_SCREEN`) | 4:3, 16:9, **Screen** | Hor+ in `view.c`, 2D by wideview | replay identical at 4:3, 16:9, 16:10 and Screen (12,000 steps); changed live (`[apple] picture fit: 1.778`, `4:3: 1.333`, `screen: 1.547`), the play shots show the wider view, HUD at the edges, round icons; movies with bars; title and Options 4:3 with bars at every shape; the TO DO list's check boxes stay on the paper; PORTING "Picture" | proven (the Burrow) |
| Show FPS, FPS Corner, FPS Size | Off / Top left / Medium | renderer counter | shared rows of the kit | as in the kit |
| Anti-Aliasing (`HPCOS_FXAA`) | Off, **On** | post pass | live On/Off three times at the same scene: edge measure 0.896 (On) and 1.053 (Off), the same in all three pairs | proven |
| Anisotropic Filtering (`HPCOS_ANISO`) | Off … **16x** | renderer samplers | live 16x/Off twice at 3x: edge measure 0.891 (16x) and 0.800 (Off), repeatable | proven |
| Gamma (`RECOMP_GAMMA`) | **Original**, Modern, Warm | post pass after the game's ramp | the game loads an identity DAC ramp once (`[xdk] DAC palette: r 0/128/255`); live Modern: `[post] gamma modern`, mean luma of the same play view 67.8 → 77.5; back to Original logged | proven |
| Bloom (`RECOMP_EFFECTS`) | **Off**, On | post pass, the renderer's scene votes | live Bloom: `[post] … bloom 0.35`, mean luma 67.8 → 69.7 (glow round the bright totem and sky); `[post] scene effects ran in 600 of the last 600 frames` in play | proven: subtle |
| Sharpening (`RECOMP_SHARPENING`) | **Off**, 25 … 100 % | present, `picture_colour.h` | picture test in the kit (`tests/post/run.sh`): at the default every result has the same checksum as before; other values equal the formula to 1 of 255 | proven for the formula; in play: changed to 25 % in the menu, no fault; the look is not compared by eye |
| Saturation (`RECOMP_SATURATION`) | 0 … **100** … 200 % | present, `picture_colour.h` | picture test in the kit (`tests/post/run.sh`): at the default every result has the same checksum as before; other values equal the formula to 1 of 255 | proven for the formula; in play: changed to 110 % in the menu, no fault; the look is not compared by eye |
| Warmth (`RECOMP_WARMTH`) | -100 … **+0** … +100 | present, `picture_colour.h` | picture test in the kit (`tests/post/run.sh`): at the default every result has the same checksum as before; other values equal the formula to 1 of 255 | proven for the formula; in play: changed to +10 in the menu, no fault; the look is not compared by eye |
| HDR (`RECOMP_HDR`) | **Off**, On | present, HDR drawable only on an HDR screen | formula checked in the same test; not yet judged by eye on an HDR screen | experimental |
| Ambient occlusion | not offered | | banding risk (kit pitfalls), no proof here | not offered |
| Master Volume (`RECOMP_VOLUME`) | 0 … **100 %** | APU output | live 100 → 90 %: `[overlay] Master Volume = 90%` | partly: no level measurement in this game |
| Mute (`RECOMP_MUTE`) | **Off**, On | APU output, gain 0 | table test: the row calls the mute and keeps the volume | switched on in the menu, no fault; not heard |
| Vibration (`RECOMP_VIBRATION`) | Off, **On** | `xbox_pad.cpp` | row present (shot); `RECOMP_RUMBLE_TRACE=1` saw no rumble report in the scripted runs | On: felt with a PS4 controller over Bluetooth. Off: not felt |
| Keyboard as Controller (`RECOMP_KEYBOARD`) | Off, **Without a controller**, Always | kit input | row present (shot) | partly: keys need a person |
| Skip Logo Movies (`HPCOS_SKIP_LOGOS`, Tweaks) | **Off**, On | `hooks.c` | every audit run used it; replay identical (section 4) | proven |
| Skip Cutscenes (`HPCOS_SKIP_CUTSCENES`, Tweaks) | **Off**, On | `tweaks.c`, `hpcos_logic.h` | seeded replay of the Burrow opening with the skip from step 1 (`HPCOS_SKIP_CUTSCENES_AUTO=1`, 2 runs) and from a Start press at step 601: step log identical to the run without it through 4,500 steps, the cut's 3,725 steps in 15.3 s instead of 62-66 s; voices on at the cut's end the same as without it; shots after the cut byte-identical from step 3730; a recording with a Start press in the cut replays identically plain, under load, with stalls and with a slow disk (`HPCOS_FC_DELAY_US`); PORTING "Skip Cutscenes" | proven (the Burrow); not seen: a choice prompt, a level-change cut |

Built-in rows seen in shots: Controls (the Xbox pad diagram with White (LB) / Black (RB), the key table, "Test
controller and keys", Vibration, Keyboard as Controller, "Keyboard keys: Reset to default"), Other (Game files, Saves,
Logs, the game's name and version, All settings: Reset to default), Exit Game and Close Menu. White, Black, L, R and
Back still read "Not checked yet" in the table.

Rows the game does not get: **Detail Distance** (no LOD table), **LFE** (section 3), **Frame rate** (the game already
presents every vblank), **Square Pixels** (stays on, no row), ambient occlusion (banding risk, no proof here).

`settings.ini` holds a row only when the player chose it and it differs from the row's default when saved; untouched rows
(Resolution Scale above all) follow their defaults on each start (`game_table`). The scale labels and help give the width
drawn for the Aspect Ratio with Square Pixels on: "3x  2560×1440  2K" at 16:9, "4x  2560×1920  2K" at 4:3.

## 3. Sound routing

`RECOMP_APU_BIN_STATS=1` over the logos, the intro, the opening cutscenes and play: busy bins 0 and 1 (front), 2
(centre, down to -27 dBFS), 4 and 5 (surround); bin 3 (LFE) never. The shared stereo mix folds the centre (-3 dB) and
the surrounds into left and right and drops only the LFE, so nothing is lost and no LFE row is offered.

## 4. Replay matrix

One recording from New Game (seed 1234: the Burrow's two opening cutscenes, then scripted walking; 14,227 world steps),
replayed with one setting changed at a time. "Identical" means that every step-log line's state (world step, level, camera
mode, both random states, Harry's position) matches the recording. The matrix was run once, during development; it was not
repeated per setting for this version.

| Replay | Result |
|---|---|
| defaults (Screen, 2x) | identical, 14,227 of 14,227 |
| Resolution Scale 1x, 4x, 8x (`HPCOS_SCALE`) | identical |
| Anti-Aliasing Off (`HPCOS_FXAA=0`) | identical |
| Anisotropic Filtering Off (`HPCOS_ANISO=0`) | identical |
| Gamma Modern, Warm | identical |
| Bloom On | identical |
| Aspect Ratio Screen (4:3, 16:9, 16:10 over 12,000 steps, section 2) | identical |
| Master Volume 0 % | identical |
| Skip Logo Movies On | identical |
| Skip Cutscenes On at every cut (`HPCOS_SKIP_CUTSCENES_AUTO=1`) | identical |

## 5. Base picture size

`[GPU] surface ... pitch 2560 clip 640x480` at 1x: 640x480 a step.

## 6. The smooth-60 cap on the first-run Resolution Scale

The first-run step is the display's best step, but never above `GAME_SCALE_SMOOTH_MAX` in `games/hpcos/game.cmake`: **7x**.
It was set on a MacBook Pro with an M1 Pro: a recording of a play session was replayed at one step at a time, at normal
load, and each frame was mapped to its world step. Threshold: p99 at most 17.5 ms and no second under 57 fps, in the
busiest room. 3x to 7x passed in every run (59 to 60 fps, p99 about 17 ms). 8x passed two runs of three; in one it fell to
42 fps (p99 33.5 ms). Steps below 3x were not timed: they draw less. The cap holds back only displays that need 8x. Not
measured: other Macs, full screen at 3456x2234, the newest renderer.
