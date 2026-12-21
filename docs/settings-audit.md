# Settings audit (Harry Potter and the Chamber of Secrets, Xbox, Mac port)

One line per row of the settings menu (`games/hpcos/options.cpp`; the kit's core adds Controls, the folders, About
and Reset). The rule: a setting may only make the game better, never worse; what cannot be proven is off by default
or not offered; the original stays; choices rise from left to right, the original or off first (`game_table_test`).
Status words: `proven`, `partly` (what is missing is named). Audit of 2026-12-20 on an Apple M1 Pro (3456×2234
panel), macOS 27, branch `migrate/view`.

## 1. Method

- Throwaway HOME and an APFS clone of the game files for every run; `RECOMP_NO_DIALOG=1`; a smoke timer ends the run.
- **Replay** (`tools/record_play.sh`, PORTING 3m / 3n): seed 1234, one recording from New Game (the Burrow's two
  opening cutscenes and 4,500 steps of scripted walking, 12,000 world steps), replayed with one row changed and the
  step logs compared.
- **Live:** `HPCOS_OVERLAY_SCRIPT` opens the menu in play, changes a row, closes it; Start resumes the game's pause;
  `HPCOS_OVERLAY_SHOT` takes the presented picture. Each change logs `[overlay] <row> = <value>` and the renderer or
  host its own line.

## 2. The rows

| Row (key) | Choices, default | Code | Proof | Status |
|---|---|---|---|---|
| Display mode (`RECOMP_FULLSCREEN`) | Window, **Full Screen** | host | the shared host row; audit runs are in a window | partly: no live switch here |
| Resolution Scale (`HPCOS_SCALE`) | 1x … 8x (with 1.5x, 2.5x), **the display's best step, at most 7x** (the smooth-60 cap, section 6; 2x if the display is unknown) | renderer; labels, help and the first-run step from `overlay/core/resolution_scale.cpp` (step-list functions) and the display's native pixels (read before the settings load) | base `[GPU] surface … clip 640x480` (640×480 a step); live 2x → 1.5x → 1x logged (`[overlay] Resolution Scale = …`, `[MTL] rendering at 1x`). First run (2026-12-21, no `settings.ini`, 16" MacBook Pro, full screen): `[MTL] rendering at 5x`, the row at `5x  3200×2400  4K` with "This is the best step for this display (3456×2234 pixels): the smallest step that fills its 2234 lines" (shot, README); Right gave `6x  3840×2880  4K`. `game_table`: 5x on 3456×2234, 2.5x on 1920×1080, 7x on 7680×4320 (capped), 2x unknown, a saved `HPCOS_SCALE=150` kept, Reset all gives the default Picture's step | proven |
| Picture (`RECOMP_SCREEN`) | 4:3, 16:9, **Screen** | Hor+ in `view.c`, 2D by wideview | replay identical at 4:3, 16:9, 16:10 and Screen (12,000 steps); live Screen → 16:9 → 4:3 → 16:9 → Screen (`[apple] picture fit: 1.778`, `4:3: 1.333`, `screen: 1.547`), the play shots after each change show the wider view, HUD at the edges, round icons; movies with bars; the front end (legal screen, title, Options) 4:3 with bars at every shape, play at the row's shape (shots 2026-12-20); the in-play TO DO list's check boxes on the paper at Screen, 16:9 and 4:3; rec3 replay at Screen identical after both fixes; PORTING 3n | proven (the Burrow) |
| Show FPS, FPS Corner, FPS Size | Off / Top left / Medium | renderer counter | shared rows, unchanged | as in the kit |
| Anti-Aliasing (`HPCOS_FXAA`) | Off, **On** | post pass | unchanged from 0.1.x | as before |
| Anisotropic Filtering (`HPCOS_ANISO`) | Off … **16x** | renderer samplers | unchanged from 0.1.x | as before |
| Gamma (`RECOMP_GAMMA`) | **Original**, Modern, Warm | post pass after the game's ramp | the game loads an identity DAC ramp once (`[xdk] DAC palette: r 0/128/255`); live Modern: `[post] gamma modern`, mean luma of the same play view 67.8 → 77.5; back to Original logged | proven |
| Effects (`RECOMP_EFFECTS`) | **Off**, Bloom | post pass, the renderer's scene votes | live Bloom: `[post] … bloom 0.35`, mean luma 67.8 → 69.7 (glow round the bright totem and sky); `[post] scene effects ran in 600 of the last 600 frames` in play | proven: subtle |
| Ambient occlusion | not offered | | banding risk (kit pitfalls), no proof here | not offered |
| Master Volume (`RECOMP_VOLUME`) | 0 … **100 %** | APU output | live 100 → 90 %: `[overlay] Master Volume = 90%` | partly: no level measurement in this game |
| Vibration (`RECOMP_VIBRATION`) | Off, **On** | `xbox_pad.cpp` | row present (shot); `RECOMP_RUMBLE_TRACE=1` saw no rumble report in the scripted runs | partly: needs the owner's pad and a rumbling scene |
| Keyboard as Controller (`RECOMP_KEYBOARD`) | Off, **Without a controller**, Always | kit input | row present (shot) | partly: keys need a person |
| Skip Logo Movies (`HPCOS_SKIP_LOGOS`, Tweaks) | **Off**, On | `hooks.c` | every audit run used it; replay identical (section 4) | proven |
| Skip Cutscenes (`HPCOS_SKIP_CUTSCENES`, Tweaks) | **Off**, On | `tweaks.c`, `hpcos_logic.h` | seeded replay of the Burrow opening with the skip from step 1 (`_AUTO`, 2 runs) and from a Start press at step 601: step log identical to the run without it through 4,500 steps, the cut's 3,725 steps in 15.3 s instead of 62-66 s; voices on at the cut's end the same as without it (none of the cut's); shots after the cut byte-identical from step 3730; Off: identical to the build without the feature. Host timing (2026-12-20): a recording with a Start press in the cut replays identically plain, under load, with stalls and with a slow disk (`HPCOS_FC_DELAY_US`); each pass waits for the loads' callbacks and the APU (before: the part gap took 13 steps instead of 12 in about 1 replay in 10). The owner's recording still differs at tick 3857 in every replay (cause in the live session, not found); PORTING 3o | proven (the Burrow); not seen: a choice prompt, a level-change cut |

Built-in rows seen in shots: Controls (the Xbox pad diagram with White (LB) / Black (RB), the key table, "Test
controller and keys", Vibration, Keyboard as Controller, "Keyboard keys: Reset to default"), Other (Game files, Saves,
Logs, the game's name and version, All settings: Reset to default), Exit Game and Close Menu. White, Black, L, R and
Back still read "Not checked yet" in the table.

Rows the game does not get: **Detail Distance** (no LOD table), **LFE** (section 3), **Frame rate** (the game already
presents every vblank), **Square Pixels** (stays on, no row).

**Only changes are stored (2026-12-21, PORTING 3x).** settings.ini holds a row only when the player chose it and it
differs from the row's default when saved; untouched rows (Resolution Scale above all) follow their defaults on each
start (`game_table`: a quit with nothing changed stores no `HPCOS_SCALE`; the next start on a 1080p display takes
2.5x). Rows and choices are unchanged. The scale labels and help now give the width drawn for the Picture shape with
Square Pixels on (always on here): "3x  2560×1440  2K" at 16:9, "4x  2560×1920  2K" at 4:3.

## 3. Sound routing

`RECOMP_APU_BIN_STATS=1` over the logos, the intro, the opening cutscenes and play: busy bins 0 and 1 (front), 2
(centre, down to -27 dBFS), 4 and 5 (surround); bin 3 (LFE) never. The shared stereo mix folds the centre (-3 dB) and
the surrounds into left and right and drops only the LFE, so nothing is lost and no LFE row is offered.

## 4. Replay matrix (2026-12-20, merged build `migrate/kit-0.2.0` 521eb34 and its parent)

One recording from New Game (seed 1234: the Burrow's two opening cutscenes, then scripted walking; 14,227 world
steps), replayed with one setting changed at a time. "Identical" = every step-log line's state fields (world step,
level, camera mode, the engine's random pair, the C runtime's random state, Harry's position) match the recording.

| Replay | Result |
|---|---|
| defaults (Screen, 2x) | identical, 14,227 of 14,227 |
| Resolution Scale 8x (`HPCOS_SCALE=800`) | identical, 14,227 |
| Anti-Aliasing Off (`HPCOS_FXAA=0`) | identical, 14,227 (a first run under load hit the recording's 270 s time limit at 14,209 with no difference; rerun with a longer limit) |
| Anisotropic Filtering Off (`HPCOS_ANISO=0`) | identical, 14,227 |
| Gamma Modern / Warm | identical, 14,227 each |
| Effects Bloom | identical, 14,227 |
| Picture Screen | identical, 14,227 (4:3, 16:9, 16:10 also identical over 12,000 steps, section 2) |
| Master Volume 0 % | identical, 14,227 |
| Skip Logo Movies On | identical, 14,227 |
| Skip Cutscenes On at every cut (`HPCOS_SKIP_CUTSCENES_AUTO=1`) | identical, 14,227 |

Earlier on the step-lock branch: 3 replays, a 700 ms stall at step 6000, and Resolution Scale 1x and 4x, each identical
to the end.

## 5. Benchmark ladder (2026-12-20, M1 Pro, build 8d28fb7)

The 14,227-step Burrow recording (rec3) replayed at each Resolution Scale, one run each, no other game running;
`RECOMP_FPS_LOG=1` ([perf] lines every 10 s) and the renderer's [gpu] lines. Every run replayed IDENTICAL.

| Scale | fps median (10 s windows) | frame ms p99 median | GPU ms avg (median of windows) / max | GPU MB peak |
|---|---|---|---|---|
| 1x | 60.0 | 17.79 | 2.8 / 3.7 | 293 |
| 2x | 59.9 | 17.81 | 3.5 / 5.4 | 322 |
| 3x | 59.9 | 17.77 | 5.4 / 8.9 | 368 |
| 4x | 59.9 | 17.77 | 7.6 / 12.7 | 432 |
| 6x | 59.9 | 17.77 | 9.8 / 19.3 | 618 |
| 8x | 60.0 | 17.75 | 12.1 / 23.9 | 873 |

The lowest window at every scale (about 41.5 fps) is the same level load; stutters (flip over 33.4 ms) 12-17 per run
at every scale, all at loads and cut changes. The process's resident memory stayed about 257 MB (ps; it does not count
the GPU's buffers). Not measured: a slower Mac, the busiest later levels.

## 6. The smooth-60 cap on the first-run Resolution Scale (2026-12-21, M1 Pro, 16" MacBook Pro)

The first-run step is the display's best step but never above the highest step that held 60 fps in the busiest room of
the owner's session: `GAME_SCALE_SMOOTH_MAX` in `games/hpcos/game.cmake` (a per-game value; the shared code takes it as
a parameter). Method as in HP1: the owner2 recording (13,993 ticks; recorded at 8x with FXAA, 16x, Gamma Modern, Bloom,
Picture Screen, Skip Cutscenes; replayed in a 1280×752 window) at one step at a time under the game lock, started only
at a load average under 9 (other agents' builds and games ran on this Mac), `RECOMP_FRAME_CSV`, and a sampler of the
step log's length on the same clock, so each frame maps to a world tick. Only windows where the world ran at about 60
ticks a second count as play (cutscenes passed by Skip Cutscenes and loads run faster or slower). The busiest room is
**ticks 4,500-6,000** (the second level, lv26), where one 8x run fell to 42 fps; ticks 12,300-12,900 (lv0) are the
busiest at 8x otherwise. Threshold: p99 at most 17.5 ms and no second under 57 fps. Every replay below was IDENTICAL to
the recording. Build: ux/overlay-sync on main 99cf748.

| Scale | Run (load avg at start) | ticks 4,500-6,000: p95 / p99 ms, slowest second, seconds < 57 | ticks 12,300-12,900: p99 ms, slowest second |
|---|---|---|---|
| 3x | 1 (5.6) | 16.9 / 17.0, 59 fps, 0 of 25 | 17.0, 59 |
| 4x | 1 (6.7) | 16.9 / 17.0, 59 fps, 0 of 24 | 16.9, 59 |
| 4x | 2 (4.5) | 16.9 / 17.0, 59 fps, 0 of 25 | 17.0, 59 |
| 5x | 1 (3.1) | 16.9 / 17.0, 59 fps, 0 of 25 | 17.0, 59 |
| 5x | 2 (5.4) | 16.9 / 17.0, 59 fps, 0 of 24 | 17.0, 59 |
| 5x | 3 (5.0) | 16.9 / 17.0, 60 fps, 0 of 25 | 16.9, 59 |
| 6x | 1 (5.6) | 16.9 / 17.0, 59 fps, 0 of 24 | 17.0, 59 |
| 6x | 2 (6.5) | 16.9 / 17.0, 59 fps, 0 of 24 | 17.0, 59 |
| 7x | 1 (4.6) | 16.8 / 16.8, 59 fps, 0 of 25 | 16.8, 59 |
| 7x | 2 (5.9) | 16.8 / 16.8, 59 fps, 0 of 25 | 17.0, 59 |
| 8x | 1 (3.3) | 16.9 / 16.9, 59 fps, 0 of 25 | 17.0, 59 |
| 8x | 2 (5.6) | **33.3 / 33.5, 42 fps, 11 of 26** (the world slowed to 52 ticks/s) | 16.9, 59 |
| 8x | 3 (5.6) | 16.9 / 16.9, 59 fps, 0 of 25 | 17.0, 59 |

Cap: **7x** (5x, 6x and 7x passed in every run; 8x failed once at normal load). The rec3 Burrow walk agrees: at 8x one
second at 55 fps (ticks 1,500-2,400, p99 33.4 ms), at 5x and 2x none. Runs under heavy load (load average 13-42 with
other agents' builds, games and a `yes` load test) fell to 35-45 fps at 8x in the same places; those are left out, as
the Mac, not the step, set them. Lower steps (1x-2.5x) were not timed: they draw less than 3x. On the 16" MacBook Pro
the cap does not bind (its best step is 5x); it holds back only displays that need 8x (more than 3,360 lines). Not
measured: other Macs, full screen at 3456×2234 (the replays run in a window; the render scale sets the GPU cost).

