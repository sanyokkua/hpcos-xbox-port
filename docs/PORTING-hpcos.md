# How the port was made: Harry Potter and the Chamber of Secrets

**Status:** version 0.2.3. Playable up to the first flying lesson; the later chapters are not tested.

Each problem, its cause, the fix as it is in the code, and the lesson. The game is by Eurocom (2002). It uses its own engine,
not the one of the Sorcerer's Stone game: only the platform stack (Xbox kernel, D3D8, NV2A, DirectSound) is shared.
`engine/`, `overlay/`, `installer/`, `mac/`, `tools/`, `tests/` and `games/common/` are the porting kit's (`kit.lock`,
`tools/kit_check.py`). This game's layer is `games/hpcos/`.

## 1. The disc and the program

- Xbox, USA, title id `0x4541000E`, XDK 5028. `default.xbe` is 2,174,976 bytes, SHA-1
  `dd881f2c786464046f705bbe21f222e847d970ce`, entry `0x10E698`, `.text` 1,177,120 bytes.
- An XISO with 2,835 entries, about 2.5 GB: Eurocom engine files (`*.geo`, `*.gdt`, `*.sdt`, `*.snd`, `EAMusic/*.mus` and
  `*.mpf`, `langtext/*.bin`, `xbfat.fat`) and XMV movies (`ea_logo_*.xmv`, `warner.xmv`, the intro `hpengx.xmv`).
- The executable's `.text` matches its own stored digest: the image is not patched. The installer checks the title id and
  the size and stored digest of each section (`games/hpcos/game.json`, `mac/xbe_check.py`).

## 2. Lifting and building

`engine/tools/regen.sh hpcos` lifts with `games/hpcos/lift.env` (the MMIO sections `DSOUND` and `XPP`),
`seed_functions.json` and `hooks.c`. After every lift: `tools/stubcheck.py hpcos` (no stub may be real code) and
`tools/switchaudit.py hpcos` (switches with fewer arms than their table). `tools/relift.sh` runs the stub check and fails.

### Empty stubs on real code

- **Symptom:** file reads never completed; a SAVE GAME scroll showed its text and saved nothing; the game froze or crashed
  after Harry opened a door in the Leaky Cauldron cellar and in Knockturn Alley, soon after picking up beans or coins.
- **Cause:** a call or jump target that the disassembler did not see as a function got an empty body. `0x113670` finishes a
  file request. `0x4DD30` is the save request (no direct caller; it follows data). The bean and coin pick-up `0x721C0` ends
  with a tail jump to a shared exit at `0x72510` (three pops and `ret`); without them the entity update `sub_00042F70` got its
  stack back 12 bytes short and called through garbage.
- **Fix:** the missed functions are seeds in `games/hpcos/seed_functions.json`. `tools/stubcheck.py` classes every stub: an
  instruction start inside a function, or in `.text` outside every function, is real code. Seeding can split a function and
  make new stubs, so repeat until none is left. A skipped wild call keeps the stack balanced (`recomp_icall_skip_esp`).
- **Proof:** the save by script (`HPCOS_SAVE_NOW`) writes the slot and **Continue** loads it; the door route froze 3 of 3
  times before and passed 3 of 3 after.
- **Lesson:** an empty stub is silent and breaks the game later, somewhere else.

A seed inside an instruction cuts a function in two, and its switch cases become false functions without their tables.
`tools/seedcheck.py` checks that each seed is an instruction start.

### Harry could climb and pull on one side only

- **Cause:** Harry's heading from the stick (`0x62C74`, `sub_00036E10`, the CRT's asin at `0x12767C`) was 90 degrees off when
  the stick pointed along an axis: asin(1) loads pi/2 with `fld xword ptr [0x21336E]`, read as a 4-byte float (about 0).
- **Fix:** the lifter reads and writes 80-bit values (`recomp_ld_f80`, `recomp_st_f80`; unit test).
- **Proof:** a differential test (`games/hpcos/tools/difftest.py` runs the original bytes of one call in Unicorn and compares
  them with the lifted result; dumps from `HPCOS_DIFF_DIR`, `HPCOS_DIFF_AT`).
- **Lesson:** compare one real call with the original when a value is off by a fixed amount.

### Flags that nothing set

- **Cause:** branches read flags that no lifted instruction assigned, so they were never taken. Most sat in dead code or
  false alias entries. Live ones: the CRT's asin and acos (`0x12767C`, `0x128268`) read the zero flag that the called
  helper `0x129278` returned, a pow-like function (`0x127070`) did the same with `0x129235`, and an XAPI timer routine
  (`0x12E7A5`) needed OF from `sbb`.
- **Fix, in the lifter:** flags are handed across a call (`g_call_zf` to `g_call_pf` in `recomp_cpu.h`) where every path of
  the callee sets them exactly; `adc` and `sbb` compute OF; blocks that no path enters are not lifted; an address read only
  inside another instruction makes no alias. Cases the lifter cannot prove give a `WARNING` at lift time. A few alias
  entries stay, because a data word names them; each logs `flag read on entry` if it ever runs.
- **Not proven:** the fixed CRT branches matter only for NaN or infinite arguments, the timer branch only for a very long
  due time. No run reached one.

### Guest registers cost a lot of CPU

- **Cause:** the registers of the lifted code were about 40 separate thread-local variables, and on macOS each access goes
  through its own `_tlv_get_addr` call.
- **Fix:** they are one `RecompCpu` block per thread (`engine/xboxrecomp/templates/runtime/recomp_cpu.h`).
  `tools/build_release.sh` lifts again when the lift's headers differ from the engine's, and `regen.sh` removes
  `recomp_dispatch.c` first, so a lift that stopped half way is not taken for a finished one.
- **Proof:** replays stay identical; the game thread used about a quarter less CPU in the comparison.

## 3. Facts about the game's program

### 3a. Start-up and XDK 5028

The XDK library functions are answered by `engine/src/xdk`; `games/hpcos/hooks.c` holds this program's addresses
(`XdkAddrs`). They were found by masked byte signatures from other titles (`tools/sigmatch.py`): memmove `0x127A00`,
`D3D_BlockOnTime` `0x1359D0` (by its prologue; its body differs), the device pointer `0x140888`, the vblank handler
`0x139080`, the PGRAPH handler `0x139690`, the DAC palette load `0x138AC2`, the DSOUND DSP post `0x1465D2`, the AC'97 reset
`0x14CBAD`. The DPC `0x1398D0` is a seed: only the DPC object reaches it. XDK 5028 is older than that of the other ports:
do not assume the behavior of a newer one (see the renderer entries below).

### 3b. The clock

The world is frame-locked. The main loop `0x13170` polls the pads (`0x193E0`), runs the logic `0x35110` (one world step
`0x4AEA0` in a level's play states), draws and presents (D3D Swap `0x134D70` at `0x13272`) once a pass: no stopwatch, no dt,
no catch-up. Per-second values are pass counts over the constant 60.0 at `[0x51E088]`. The game asks for presentation
interval ONE. A late picture is slow motion, as on the Xbox. The step lock (`games/hpcos/clock.c` on
`engine/src/common/steplock.c`) paces the pictures at 59.94 Hz; `HPCOS_STEPLOCK=0` turns it off. There is no frame rate
setting: the game already shows every vblank.

### 3c. The file cache and the loaders

A worker thread (`0x1146C0`, loop `0x1125A0`) serves reads that a game thread queues (`0x1133F0` and others, each
allocating its request in `0x113090`) and then hooks with `0x112E20(request, callback)`. The boot loader's state is
`[0x1BE8C8]`, the level loader's `[0x436F2C]`. The stream reader `0x1136C0` chains 8 KB chunks; its poll is `0x1138B0`, the
status poll `0x1129D0`.

### 3d. Saves

The game has no save menu. It saves to the slot chosen at New Game (A, B or C) when Harry uses a SAVE GAME scroll:
`0x54DB0` tail-jumps to `0x4DD30`. The slot is at `[0x51DF64]`; -1 means "started without the save option", and then the
scroll only plays its animation. **Continue** appears on the title once a save exists. Files are under
`saves/xboxrecomp/UDATA/4541000e`.

### 3e. Movies

XMV movies use the NV2A video overlay (PVIDEO, YUY2 frames), and the game does not flip while one plays. The library
times sound by the real-time clock and pictures by D3D's vblank count (`D3DDevice_GetDisplayFieldStatus` `0x133790`). The
movie player is `0x18D40`.

### 3f. The picture

The base picture is 640x480, 4:3. The game's 3D uses the W-buffer (`SET_CONTROL0` bit 16). 2D quads go through `0x1A360`
into one batch, drawn by `0x1A630`. The game loads an identity DAC ramp once.

### 3g. Random numbers

The engine's own pair `[0x1E15A8]` / `[0x1E15AC]` is drawn by `0x351F0` and `0x35230`; the world render draws from it, and
so do sound emitters and entity callbacks. The C runtime's `rand` is `0x127747`.

### 3h. Levels

The level number is `[0x527B78]`, the next one `[0x527B94]`. The level table is at `0x1E3DE8` (24 bytes a level,
description at +0xC). Numbers seen in runs: 0 the Burrow, 4 Borgin & Burkes, 5 Diagon Alley, 7 Mulpeppers, 8 the Leaky
Cauldron, 10 Gambol & Japes, 12 the Whomping Willow, 30 the Gryffindor common room, 51 title and options.
`HPCOS_WARP=<level>[:start]` loads a level as the game's debug level selector does (`games/hpcos/devtools.c`). Give a start
point (`HPCOS_WARP=5:0`): without one Harry can stand outside every room, and only objects are drawn.

## 4. Problems and fixes

### A hang at a loading screen

- **Cause:** on the Xbox the DVD read always took longer than the time between "queue a read" and "hook its callback". Here
  a read completes at once, the worker reaps the request before the hook, no callback is ever called, and the main thread
  polls for good.
- **Fix** (`games/hpcos/filecache.c`): while the main thread is between the two calls, the worker waits at the top of its
  loop, 200 ms at most (`HPCOS_CACHE_HOLD=0` off). The main thread's next file-cache call ends the hold
  (`HPCOS_CACHE_RELEASE=0`); a hold kept for every thread starved the menu music, whose reads are only polled. The worker's
  endless wait for work is now 50 ms waits (`HPCOS_FC_WAIT_MS`), so a lost wake-up costs 50 ms.
- **Lesson:** the console's slow disc is a hidden contract.

### A stall while a level or the boot loads

- **Cause:** the loaders' callbacks published the next state first, then released the request and stored the file id. The
  main thread saw the new state, read the previous id and seeked a closed file.
- **Fix:** the twelve callbacks of this shape store first and publish last (`hooks.c`; `HPCOS_LOADER_ORDER=0` off).
- **Proof:** 36 short and 18 full boots without a stall (3 in 36 before).

### "The disc is dirty" after a skipped intro

- **Cause:** closing the movie's file while the movie's reader thread still read it gave STATUS_INVALID_HANDLE, a disc error
  to the game.
- **Fix:** a read on a handle closed in the last 2 s returns STATUS_END_OF_FILE (`kernel_bridge.c`).

### Movie sound screeched and clicked

- **Cause:** 16-bit PCM packets sit in a heap buffer. `MmGetPhysicalAddress` returned the heap address unchanged, which lies
  in the range of the contiguous arena, so the sound chip read other memory.
- **Fix:** a heap address comes back with a tag bit (`kernel/xbox_phys_tag.h`), and `apu_phys` reads it as a plain address.
- **Found with:** a dump of the output (`RECOMP_AUDIO_DUMP`) and a voice log (`RECOMP_APU_VOICE_LOG`).
- **Lesson:** two views of one RAM on the console are two memories here.

### A movie could stop on a black screen

- **Cause** (`voice_get_samples`, `engine/xboxrecomp/src/apu/apu_vp.c`): DirectSound feeds a stream voice with two packet
  lists by turns and learns from a DONE mark that a list was played. A voice waiting on an empty list wrote DONE again and
  again. When the game filled the list in the same moment, DONE landed on an unplayed packet; the voice then waited forever,
  and so did the movie timed by it.
- **Fix:** a waiting voice writes no DONE (test `engine/tests/test_apu_stream_wait.c`). No wait of this game depends on it
  (read in the code). The kit also no longer reports a voice as finished when the game has just switched it on.
- **Proof:** with the refill of a list made late on purpose, 6 of 8 starts stopped without the fix and 0 of 8 with it. No
  such stop was seen in normal play of this game.

### A movie ran long after a slowdown

- **Cause:** the console's vblank never stops; ours drops the ticks it is late for, so the movie library's picture count
  stayed behind its sound clock.
- **Fix:** `hpcos_field_status` (`clock.c`, with `games/common/movie_clock.h`) gives the count in real time. Proof runs
  (`HPCOS_SEED`) keep D3D's count.
- **Proof:** with the game stopped 12 ms of every 32 ms, the intro still played 101 s after its start (normally 73 s) with
  71 s of gaps; with the fix it ended at 73 s with one 0.1 s gap.

### Movies did not show

- **Cause:** nothing scans out the video overlay, and the game flips nothing while it plays.
- **Fix:** the Metal renderer reads the PVIDEO registers, converts YUY2 and presents the overlay itself
  (`nv2a_metal/mtl_render.m`); frame dumps include it. `RECOMP_PVIDEO_TRACE=1` logs the registers.
- **Lesson:** a dump taken only at flips cannot prove that a movie is missing.

### A graphics callback called a null address

- **Cause:** XDK 5028 passes a callback and its argument (`InsertCallback`) through `SET_ZSTENCIL_CLEAR_VALUE` and
  `SET_COLOR_CLEAR_VALUE`, which the chip latches into two PGRAPH registers. Written at once, a later Z clear overwrote the
  pair before the deferred handler read it.
- **Fix:** the executor holds the pair and writes it when the trap is raised, after D3D's GPU DPC is idle
  (`kernel/nv2a_clear_latch.h`; `RECOMP_PB_CLEAR_LATCH=0` is a diagnostic only).

### All 3D in one pixel, characters invisible

- **Cause:** `SET_VIEWPORT_SCALE` and `SET_VIEWPORT_OFFSET` also load transform constants 58 and 59 on the chip. XDK 5028
  relies on it; the skinning programs add `c59`.
- **Fix:** the viewport methods write the transform context (`nv2a_pb_exec.c`, `xfp_viewport_method`).

### Other renderer features this game needs

| Symptom | Cause | Fix |
|---|---|---|
| No fog | the game uses the fog unit | fog in the Metal shaders (`mtl_translate.c`) |
| The yard's ground vanished | a render target sampled as R5G6B5 must read alpha 1 | an opaque texture view (`RECOMP_MTL_XALPHA=0` off) |
| 24 fps in places | the 1024x1024 shadow page being drawn to stayed bound, unread, on stage 1, and every draw copied it and split the pass | such a stage gets a blank texture when the combiners never read it |
| Windows flickered into their walls | with the W-buffer the depth is w, not z/w | such draws write depth from w (`RECOMP_MTL_WDEPTH=0` off) |
| Dark bands moved across the world | the shadow map uses border addressing with color `FF808080` | the shader returns the stage's border color outside [0, 1] |
| A dark line through the title picture | three WRAP tiles overlap by half a pixel | screen quads are sampled clamp-to-edge (`nv2a_mtl_quad_clamp`, set in `game.c`) |
| The rain was missing | 2-vertex line batches were dropped | point and line batches are kept |

### Slow motion in Mulpeppers and Gambol & Japes

- **Cause:** not the GPU. These rooms draw about 640 batches of 830 vertices a frame. The pushbuffer thread tested all 16
  attributes of every vertex and called `memcpy` with a variable size for each position, more than 16.7 ms of CPU a frame.
- **Fix** (`nv2a_pb_exec.c` `send_raw`, `nv2a_vtx.c` `nv2a_attr_box`): only the attributes that need converting are walked,
  and the copies have constant sizes. The same values reach the renderer.
- **Proof:** level 7 went from about 30 to 60 fps; level 10 from 31-55 to about 59. A seeded replay and its pictures were the
  same before and after.
- **Lesson:** sample the threads before blaming the GPU, and measure with no other game on the Mac.

### Input

- **A short press was lost** (a press between two reads of the game, in a slow frame or a load): presses are latched until
  read and held for at least two reads (`RECOMP_PAD_LATCH=0`, `RECOMP_PAD_MIN_READS`; `engine/src/common/xbox_pad.cpp`).
- **A stick that stops short of the edge never ran:** the game has its own dead zone and a run threshold. The port adds no
  dead zone; it learns each of 8 directions' furthest reach (at least 0.60) and stretches to it (`game_stick_range`,
  `overlay/input/input_map.h`; `RECOMP_STICK_RANGE=0` off).
- LB is the Xbox's White button and RB its Black button, as on the Controller S.
- **An abort when a controller disconnected:** sdl2-compat keeps one pad list without a lock. Only the thread that pumps
  SDL's events may open, close or list pads. `RECOMP_PAD_HOTPLUG_TEST=<ms>` stresses it with a virtual pad.

### The mouse pointer stayed over the picture

SDL2 hides the pointer with cursor rects, which AppKit applies only on a mouse event. The host hides it at once
(`overlay_host_cursor`, `engine/src/apple/apple_window.m`) at the start, at each close of the menu and after focus or size
changes.

### Resolution Scale started at 2x, and stayed there

The first-run step is the display's best one, at most 7x (`GAME_SCALE_SMOOTH_MAX`, `games/hpcos/game.cmake`;
`options.cpp`). `settings.ini` stores only rows that the player chose and that differ from the default, so a first-run value
is not frozen as a choice.

## 5. Picture: the wide view (Hor+)

The game draws 4:3 only; its own 16:9 code is dead (`0xAE1F0` always answers no). `games/hpcos/view.c` widens the view;
`engine/src/common/wideview.c` places the 2D. **Aspect Ratio** offers 4:3, 16:9 and Screen (default). Square Pixels is
always on.

- **3D.** The camera `0x50C1D4` holds the horizontal half-angles at +0 and +4 (the frustum test `0x34950`) and the aspect
  pair at +0xE4 and +0xE8 (the projection `0x11100`). Each frame the loop updates the world, sets the projection and renders
  (`0x35190`). The render first runs the camera update `0x28230` again, and its camera modes set the field of view from the
  aspect. So the camera is widened only around the projection call and from the end of that update to the render's return.
- **The logic reads the renderer.** Entity draws stamp the world step in `[entity+0xF8]` when their cull `0x39880` passes, and
  logic reads "steps since drawn". In the wide pass the cull runs twice: the wide answer decides the draw, the 4:3 answer
  decides the stamp. For an entity that only the wide view sees, the stamp, the flags at +0xE8, +0x114, +0x117 and the random
  pair are put back. The off-screen test `0xF55D0` and the screen-to-world helper `0xF2960` see the 4:3 camera.
- **2D.** In play the HUD (`0xAC370`) and the action buttons (`0x38A00` from the world render) go to the picture's edges,
  each text string as one piece; menus, the pause and text boxes go to the 4:3 middle; cutscene bars and fades stay full
  width. The scroll menu (TO DO list, maps) draws through `0x38A00` too; its sprites stay with the scroll in the middle.
- **Title and options stay 4:3.** Their sky is 3D, but the dark layers over it are 2D screen objects of 4:3 size. While the
  level is 51 the shape is 4:3 (`hpcos_view_frame`). Movies are placed in the 4:3 middle (`nv2a_mtl_overlay_43`).
- **Proof:** one seeded recording replayed at 4:3, 16:9, 16:10 and Screen gave the same game over 12,000 world steps, and the
  pictures show more at the sides. **Not proven:** levels other than the Burrow, saves and loads.
- **Lesson:** find out what game logic reads from the renderer before widening a view.

## 6. Skip Cutscenes

`games/hpcos/tweaks.c`, the decision in `hpcos_logic.h` (`hpcos_cut_read`), off by default. In a cutscene (camera mode
`[0x50C2E4]` 7, or Harry held by a scene `[0x5302A4] & 0x8000`), a press of Start or Back starts a fast run; the press is
kept from the game. It does not run during a choice prompt, the pause, a save, a level change or on the title, and stops at
the first pad read out of the cutscene. The game has no skip of its own to call.

Nothing of the scene is left out: every pass runs, the world render too, because it draws from the random pair. Most passes
are only not shown (no Swap; the executor drops their draws), one picture every 0.1 s. The sound is muted.

| Problem | Cause | Fix |
|---|---|---|
| Leaving out the render changed the game | the render draws random numbers | keep the render, drop only the GPU work |
| The game drifted after some seconds | sound emitters poll their sound's end, then draw the next one; the sound chip ran on the Mac's clock | the chip's clock follows the passes (`mcpx_apu_ff_*`); each pass waits for its block |
| Speech went on after the skip | the scene ran faster than its sound | the same: sound and scene run at one speed |
| A two-part cutscene took a different number of passes | the next part loads between them, by callbacks timed by the disk | each pass ends once the loaders' and stream reader's callbacks hooked so far have come (`hpcos_fc_pending`; 2 s at most) |
| Sound late after the skip | silence filled the output queue | `xa2_pause(0)` empties it |

- **Proof:** the step log with the skip is identical to the one without it through 4,500 world steps; the cut's 3,725 steps
  take 15 s instead of about 62. A recording with a skip replays identically under load, with stalls and with a slow disk
  (`HPCOS_FC_DELAY_US`).
- **Not proven:** a choice prompt in a cutscene, a cut that ends in a level change, the pause in a cut (unit tests only);
  levels other than the Burrow.

## 7. The settings menu's pause

`games/hpcos/pause.c`. Opening the menu in play presses the game's own Start until its pause flag (`[0x52FF3C] & 0x100`) is
set, at most 12 polls, only when the game would open its pause menu: in play, no save screen, not loading, the screen not
black, Harry not held by a scene, a level with a pause. Closing the settings leaves the game's pause up. **Exit Game** quits
the app; the game's own Quit only returns to its title. The press comes before the pad recorder, so a recording keeps it.

## 8. Replays and proofs

`tools/record_play.sh` records and replays a session: pad 1 read by read, and a line of state for each world step
(`HPCOS_STEP_LOG`). `HPCOS_SEED=<hex>` seeds both random generators at a level start and makes proof runs independent of
host timing. Normal play is unchanged by all of this.

| A replay differed because | Fix in proof runs |
|---|---|
| pass counters before the level start vary by menu path, and the game reads them | `HPCOS_SEED_PASSES=<n>` |
| a status poll saw a read done a pass earlier or later (a cutscene started a step off) | the game thread waits for its read (`HPCOS_SYNC_LOADS`) |
| a stream poll and the loaders' callbacks followed the disk's speed | each answers as on a quiet Mac (`filecache.c` `hpcos_stream_sync`, `hpcos_fc_loader_sync`) |
| a host stall let the sound chip run ahead, and a sound ended passes earlier | the chip's clock follows the passes from the first level start (`HPCOS_APU_LOCK`); off while a movie plays |

The loaders never wait while the game thread holds a guest lock: the worker may need it.

**Lesson:** CPU load alone did not reproduce a split; a forced stall (`HPCOS_STALL=<step>:<ms>`) and a slow disk
(`HPCOS_FC_DELAY_US`) did. Trace every random draw with its caller (`HPCOS_RAND_TRACE`) to find the draw that moved.

A replay compares game state, not pictures: a cutscene's camera and animations are drawn at a host-timed point of a step,
so their pictures can differ between two runs of one build.

## 9. Tools and switches

`tools/stubcheck.py`, `switchaudit.py`, `seedcheck.py`, `ptrscan.py` (code addresses held in data), `sigmatch.py` and
`immscan.py` (find code by bytes and immediates), `games/hpcos/tools/difftest.py`, `tools/record_play.sh`, `tools/smoke.sh`
(start check with frame dumps), `tools/hitch_report.py` (with `RECOMP_HITCH_PROF`). The variables are in
[development.md](development.md#diagnostics); research switches are described in `games/hpcos/devtools.c`. More:
`HPCOS_FC_TRACE=1|2`, `HPCOS_VIEW_LOG=1|2`, `HPCOS_SAVE_LOG=1`, `HPCOS_PROBE_FLIP=1`, `RECOMP_EVT_TRACE`.

Lessons for the work itself: frame dumps at 4x are 11 to 20 MB each, so dump sparsely. In zsh, write `${t}` before a `:` in
generated scripts.

## 10. Known limits and what is not proven

- Play went up to the first flying lesson. Later chapters are not tested. A save scroll after the Burrow's End Day is not
  checked.
- One crash at the title screen in about 30 starts: a bad guest pointer in `sub_00039970` while the music stream was being
  opened. Cause not found.
- One long recording, made with the first form of Skip Cutscenes, leaves its replay at world step 3857, always with the same
  values: only the engine's random pair differs, Harry's position and `rand()` agree. Ruled out: the sound chip's clock, the wide
  view, the pass counters, Resolution Scale, stalls, loads and streams. A lead: a sound of the entity callback `0xC0140` ended
  about two steps earlier in the recording. Today's code may not have this fault.
- The renderer ignores some NV2A state: shade mode, point size, polygon mode, window clip, alpha kill, color key. This was
  checked only on the way through the Burrow.
- Some kernel calls are shortcuts: a file-system control stub, `NtClose` always succeeds, timer rounding.
- The sound chip's effect programs do not run (no reverb).
- What LB, RB, the triggers and Back do in the game is not checked.
- With two displays of different shapes and **Screen**, the Resolution Scale labels can name another width than the one
  drawn (the renderer reads the main display at the start).
- The PAL disc is not supported.

## 11. Facts first found by others

Some facts about this game (addresses, hidden functions' entries, controller functions, the file-cache race, which movies
are logos) were first found by HP-COS-Xbox-Recomp (https://github.com/MiddleDucky/HP-COS-Xbox-Recomp), its fork
HP2-Recompiled (https://github.com/Barthes-Recompiled/HP2-Recompiled) and HP-PS-Xbox-Recomp
(https://github.com/MiddleDucky/HP-PS-Xbox-Recomp). The port uses the facts only; no code of theirs is in it. Credits of the
code in the port: [NOTICE](../NOTICE) and [THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).
