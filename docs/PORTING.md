# How the port was made

A log of the steps, the decisions and what went wrong. Up to 0.1.4 the port ran on the tree of the Harry Potter and the
Sorcerer's Stone port ([hp1-xbox-port](https://github.com/sanyokkua/hp1-xbox-port) v0.1.0, itself the NFS Underground 2
port's engine). **0.2.0 moved it to the porting kit's standard** (section 0): the shared code of hp1-xbox-port 0.2.0
(FlatOut's tree), this game's own layer in `games/hpcos/`, and code that had followed other ports rewritten from facts.
The game is by Eurocom (2002), not Warthog's engine of HP1 (2003): only the platform stack (Xbox kernel, D3D8, NV2A,
DSOUND) is shared. Sections 1-3k describe 0.1.x and stay as the record; where 0.2.0 changed a fix, section 0 says so.

## 0. The 0.2.0 migration to the porting kit (2026-12-19/20)

- **Transplant:** engine/, overlay/, installer/, mac/, tools/, tests/ from hp1-xbox-port 0.2.0 (`e1879e7`); the old
  `engine/src/*`, the bash installer, `mac/xiso.py`, `import_disc.py` and `docs/upstream-patches/` removed (history
  stays in git). This game's layer: `games/hpcos/` (`game.json`, `lift.env`, `seed_functions.json`, `hooks.c`,
  `filecache.c`, `clock.c`, `view.c`, `tweaks.c`, `devtools.c`, `options.cpp`, `hpcos_logic.h` with tests).
- **Lifter fixes found on this disc** (kit lifter, shared with HP1): switch arms lost when a function was cut before
  its table, and false entries from data words that began on a flag nothing set. They replace the 0.1.x hand patch of
  `sub_000C0001` (`patch_gen.py`, gone) and 22 seeds added only to hide them.
- **Renderer features CoS needs** in the shared renderer: the fog unit, W-buffer depth, the XDK 5028 `InsertCallback`
  clear-value latch, no-alpha formats read alpha 1, a quad clamp for 2D (3l for movies).
- **Not carried over:** the spawner clean-up guard of 0.1.x (3g, item 6). Its "3 of 3" proof belonged to the stub fix
  of `0x72510`, which the new lift has as real code (`sub_00072510`: the three pops and `ret`); with no measured
  failure left and a change to the title's behaviour, it was dropped.
- **Rewritten from facts (clean room, `porting-kit/docs/migration.md`):** Skip Logo Movies, Skip Cutscenes (3o), the
  controller (the kit's pad code), the movie layer (the kit's PVIDEO model, 3l). A name gate against a list taken from
  the old code found 0 hits in each.
- **New:** the step lock and its proof tools (3m), Picture with Hor+ (3n), the game's own pause and Exit Game (3n),
  the kit installer with the upgrade from 0.1.x (saves moved from `game/UDATA`, only changed settings carried).
- **Checks:** a seeded 14,227-step recording replays identically at every setting (`docs/settings-audit.md` section
  4); 50 of 50 boots under load reached the same frame; a 60-minute session kept fewer than 1,024 live handles with no
  table full and no wild call; an independent Claude and Codex audit (section 6).

## Sources (pinned)

| What | Where | Pin |
|---|---|---|
| Shared code (engine, overlay, installer, tools) | [sanyokkua/hp1-xbox-port](https://github.com/sanyokkua/hp1-xbox-port) 0.2.0 (FlatOut's tree; credits in NOTICE) | `e1879e7` (2026-12-19) |
| This game's facts (addresses, hidden functions, the file-cache race, which movies are logos) | [MiddleDucky/HP-COS-Xbox-Recomp](https://github.com/MiddleDucky/HP-COS-Xbox-Recomp), its fork [HP2-Recompiled](https://github.com/Barthes-Recompiled/HP2-Recompiled) (the idea of a cutscene fast-forward), [HP-PS-Xbox-Recomp](https://github.com/MiddleDucky/HP-PS-Xbox-Recomp) | facts only since 0.2.0 |
| Disc | Xbox USA, `default.xbe` 2,174,976 bytes, SHA-1 `dd881f2c786464046f705bbe21f222e847d970ce`, title `0x4541000E`, XDK 5028, entry `0x10E698`, `.text` 1,177,120 bytes | section digests in `mac/xbe_check.py` |

HP-COS-Xbox-Recomp's function list gave most of the indirect-call seeds (addresses of the same NTSC executable, used as
they are) and the lesson on the file-cache race.

## 1. The disc

- An XISO, 2,835 entries, about 2.5 GB. `default.xbe`, Eurocom engine files (`*.geo`, `*.gdt`, `*.sdt`, `*.snd`,
  `EAMusic/*.mus` and `*.mpf`, `langtext/*.bin`, `xbfat.fat`) and XMV movies (`ea_logo_*.xmv`, `warner.xmv`, the `hpengx.xmv`
  intro).
- The executable's `.text` matches its own stored digest: the image is pristine. (The NFS and HP1 discs were media-patched.)
  The check still compares the title, each section's size and stored digest (`mac/xbe_check.py`).

## 2. Lift, build, the XDK glue

- **Lift:** `engine/tools/regen.sh hpcos` with `games/hpcos/lift.env` (MMIO sections) and `seed_functions.json`. After
  every lift: `tools/stubcheck.py hpcos` (0 real-code stubs), `tools/switchaudit.py hpcos`, and no `if (_flags` left
  in the lifted C (section 6).
- **XDK 5028:** the shared XDK hooks (`engine/src/xdk`) with this executable's addresses in `games/hpcos/hooks.c`
  (`XdkAddrs`); the 0.1.x glue below (section 3) is the record of how they were found.

## 3. Bring-up, in the order the bugs appeared

Each was a hang or a black screen.

1. **XDK 5028 glue.** Found by masked byte signatures from HP1 and NFSU1 (`tools/sigmatch.py`): memmove `0x127A00`,
   `D3D_BlockOnTime` `0x1359D0` (by its prologue pattern), the device pointer `0x140888`, the vblank ISR `0x139080`, the PGRAPH
   handler `0x139690`, the DPC `0x1398D0` (seeded: only the DPC object reaches it), the DSOUND DSP post `0x1465D2`, the AC'97
   reset `0x14CBAD` (its internals remapped).
2. **99 "unresolved call target" no-op stubs.** 50 were real functions the scan missed (after nop padding or tail jumps).
   `0x113670`, the file request's finish, was one: reads never completed. Seeded (`tools/seedcheck.py`, `tools/addseed.py`).
3. **`InsertCallback`.** XDK 5028 passes a callback pointer and argument through `SET_ZSTENCIL_CLEAR_VALUE` and
   `SET_COLOR_CLEAR_VALUE`, which the chip latches into PGRAPH `0x1A88` and `0x186C`. The trap called a null pointer and the
   interrupts stayed masked. The executor now latches them.
4. **Movies.** They use the NV2A video overlay (PVIDEO), which nothing scans out. `UpdateOverlay` and `EnableOverlay` are
   replaced: frames are converted from YUY2 to RGB and drawn by a new movie layer in the Metal backend, which the executor
   thread presents again while the title flips nothing.
5. **All 3D vertices in one pixel.** `SET_VIEWPORT_SCALE` and `SET_VIEWPORT_OFFSET` also load transform constants 58 and 59 on
   the chip, and XDK 5028 relies on it (newer XDKs wrote the constants).
6. **Fog.** A fog unit (mode, generation mode, parameters) added to the Metal vertex shaders. The NFS games never used fog.
7. **The yard's ground vanished.** A render target sampled through a no-alpha format (R5G6B5) must read alpha 1: an opaque
   texture view. 16-bit clear colours are now decoded by the surface format.
8. **The load hang, about 1 boot in 8.** The file cache worker (thread `0x1146C0`) can reap a finished request before the game
   thread hooks its callback (`sub_00112E20`). On the console the DVD read always took longer than that. Now the worker waits at
   the top of its loop while a game thread is between allocating a request (`sub_00113090`) and hooking it, 200 ms at most
   (`HPCOS_CACHE_HOLD=0` turns it off). `NtSetEvent` also hands the guest lock to the thread it wakes. First version held
   for every thread: the music streamer queues reads it only polls, and the title-menu music played 0.25 s of every second.
   Now only the main thread, and its next file-cache call (another request, a status poll) ends the hold
   (`HPCOS_CACHE_RELEASE=0` keeps it to the hook). Rate: about 1 hang in 30 boots with 6 at once (about 4 in 30 with no hold).
12. **Movie sound screeched and clicked** (owner report): the EA logo and the intro have 16-bit PCM sound (the WB logo, Xbox
    ADPCM, was fine). Their packets sit in a heap buffer; `MmGetPhysicalAddress` returned the heap VA unchanged, which falls
    inside the contiguous arena's physical range, so the APU read the contiguous window's bytes (short noise bursts, the music
    missing). On the console both views are the same RAM; here they are two memories. For DirectSound's callers
    (`xbox_SetDsoundRange`, the DSOUND section) a heap address now comes back with bit 26 set and `apu_phys` reads it as a plain
    VA (`HPCOS_DS_TAG=0` off). Found by dumping the output PCM (`RECOMP_AUDIO_DUMP`), classifying 10 ms windows (high-frequency
    to RMS ratio), then logging each stream segment's samples at both addresses (`RECOMP_APU_VOICE_LOG`).
9. **Characters invisible.** Bone matrices lack the screen offset that static matrices bake in, so the skinning program adds
   `c59`, which only `SET_VIEWPORT_OFFSET` filled.
10. **24 fps.** The character-shadow draws render into a 1024x1024 page that stays bound (unread) on stage 1. Each draw copied
    the 4x page and split the render pass: 132 splits, 6.8 GB of tile traffic per frame. There is no copy now for a stage the
    combiners never read: 60 fps.
11. **The patched function:** see section 2 (`patch_gen.py`).

## 3b. After the owner's first play test (2026-11-23)

The owner played about 10 minutes from a recording and a log. What was wrong, and the fixes:

1. **Windows flickered** (decals z-fighting their walls). The game draws its 3D with the W-buffer on (`SET_CONTROL0` bit 16,
   `Z_PERSPECTIVE_ENABLE`: control0 `0x00110001`), where the depth is w, not z/w. The renderer stored z/w, whose precision far
   off is too poor for a window a few centimetres in front of its wall. Now such draws write depth = w / zmax from the fragment
   shader (a perspective-correct varying, so exact; a pipeline variant, `RECOMP_MTL_WDEPTH=0` off). A burst of 11 frames 0.1 s
   apart over the intro's house: 3 flickered before, none after. HP-COS does the same with a log2(1 + w) depth.
2. **Shadows that slid with the camera, and a haze over some scenes**: the ambient occlusion (Settings > Graphics > Effects,
   "Bloom + Ambient Occlusion") linearised the depth with NFS's near and far planes. With W-depth its sky dome read as near,
   so the sky behind the trees darkened (the haze) and dark halos ran along walls. AO now reads the W-buffer as linear depth
   with w_far = 480 world units (`NFSU2_AO_WFAR`; measured: Harry 4 m away reads 0.0092, a debug probe
   `NFSU2_POST_PROBE=1`). The occlusion term now shows contact shadows only.
3. **A line through the title picture** (and one more at 80 %): the 640-wide picture is three tiles 256 wide with WRAP
   addressing that overlap by half a console pixel. Upscaled, the overlap's sub-pixels sample just past u = 1, blended with
   the tile's opposite (dark) edge. A screen quad (no depth test, 3-6 vertices) whose texture coordinates span [0, 1] samples
   stage 0 clamped to its edge (`RECOMP_MTL_QUADCLAMP=0` off; HP-COS holds them half a texel inside).
4. **Cutscenes were not skipped**: the hold-for-half-a-second design was missed in play (13 Start presses, none held). Now one
   press of Start or Back in a cutscene (camera mode `[0x50C2E4]` 7) starts it, and that press is hidden from the game. Speed
   (owner's second test: "FPS drops to 4 and it doesn't skip"): the vblank speed-up alone gave 1.3x, and drawing only every
   250 ms on the GPU 2.4x. A sample showed why: 93 % of the game thread in the world render `sub_00035190` waiting on the GPU
   (push-buffer and vertex-buffer space, `BlockOnTime`), and Swap `sub_00134D70` waits for the previous frame and the vblank.
   The frame loop (0x13170) is logic (`sub_00035110`), render, Swap; while skipping, the render's scene draw (its virtual
   call; its prep `sub_00038C80` and counters stay) and Swap are made only every 250 ms. A pass is then the logic alone:
   1,500-2,400 passes a second, the intro's remaining minute in about 2 s, the same state after it as without the skip. It
   stops at the first pass out of mode 7 (any grace would be seconds of fast gameplay) and goes on into a next part that
   starts within 2.5 s. The vblank and APU run 6x (10x+ starves the timer thread). HP2-Recompiled leaves out `sub_00032980`;
   its caller `sub_00032B70` loops until it returns 0.
5. **Controller**: LB / RB were Black / White; the Controller S has White on the left: LB is White, RB is Black now (xemu,
   HP-COS). "Presses ignored now and then": a press that begins and ends between two reads of the game (a slow frame, a load)
   was lost. The controller events now latch presses until the next read (`RECOMP_PAD_LATCH=0` off). The play-test log has
   timestamps on `[pad]` lines now, for the next report.
6. **A crash, 1 boot in ~6 under load**: D3D's DPC called 0xFFFFFF00. InsertCallback's pair went straight into PGRAPH
   0x1A88 / 0x186C (item 3 of section 3), and a later Z clear (0xFFFFFF00) overwrote it before the deferred DPC read it. The
   pair is now held by the executor and written when its NOP trap is raised, once the NV2A DPC is not queued or running.
7. **The load hang** (a stall at boot or a loading screen, the main thread polling a request whose callback never ran):
   the worker's wait for work (`sub_00114A10`, INFINITE) is now 50 ms waits (`HPCOS_FC_WAIT_MS`), so a lost wake-up costs
   50 ms instead of the game. That was not the whole cause: 1 stall in 36 boots (6 at once) remains, at boot while
   `egos.geo` opens (the hook of request 0xC00 ran, its callback 0x163E0 never did). Open.
   **"The disc is dirty"**: skipping the intro movie closes its file while the movie's reader thread still reads it; the read
   failed with STATUS_INVALID_HANDLE, a disc error to the game (seen 1 boot in 18 with the A press at 24 s). A read on a handle
   closed in the last 2 s now ends the file instead (STATUS_END_OF_FILE).
8. **Saves**: the game has no save menu. It saves by itself to the slot chosen at New Game (Slot A/B/C, "Continue" on the
   title); the "Save Game" text in the disc belongs to a debug menu ("Level Selector", "Cheats"). The Burrow has no save
   point; the save code is the same XAPI path as HP1's, where saving works.

## 3c. After the owner's second play test (2026-11-23)

1. **Saves did nothing.** A save scroll first tests the slot picked at New Game, `[0x51DF64]` (0x80EB0); at -1 ("started
   without the save option") it plays its animation and returns. New Game sets it (0x101CA5, after the free-space check
   `sub_00016D40`). The game systems' init `sub_0004ABF0` (from the game mode's init 0x34D00) sets it to -1; the owner's
   game had saving off in Borgin & Burkes, after the Burrow's End Day. 0.1.x then kept the slot through that reset in
   play (`HPCOS_KEEP_SLOT`); **0.2.0 removed it** (section 6: the reset runs only at start-up on the Xbox; End Day keeps
   the slot; the silent scroll matches the empty-stub bug of 3d). Retail has no save menu: autosave-free, scrolls only; "Continue" on the title
   appears once a save exists (bit 0x10 of `[0x547030]`).
2. **The boot/load stall, found.** The loaders' file-cache callbacks (`[0x1BE8C8]` boot, `[0x436F2C]` level) published
   their next state, then released the request and stored its result (the file id). The release blocks on the cache's lock
   while the main thread holds it to poll; the main thread saw the new state, read the previous file's id and seeked a
   closed file (STATUS_INVALID_HANDLE, found by tracing the worker's list operations with each request's status). The 12
   callbacks of that shape now store first and publish last (`HPCOS_LOADER_ORDER=0` off). Boots: 0 stalls in 36 short and
   18 full (3 in 36 before). The handle table is also locked now.
3. **Moving shadows**: with the camera held still the ground's dark patches still drift: the game's own cloud shadows.
4. **Sticks**: no second dead zone on the left stick (the title has 0.35 and a run threshold); HP-COS's range compensation
   (since 3h: learned per direction, `RECOMP_STICK_RANGE=<fraction>` fixes it at the old 0.65 behaviour, 1 = off). The right stick keeps the radial dead zone.
5. **Dev switches** for tests: `HPCOS_WARP=<level>[:start]` (the debug level selector's call; 4 Borgin & Burkes),
   `HPCOS_POS_LOG`, `HPCOS_TP="x,z;..."`, `HPCOS_PAUSE_OPTS` (the pause menu's debug rows), `HPCOS_SAVE_LOG`.

## 3d. After the owner's third play test (2026-11-23)

1. **Saves**: a SAVE GAME scroll ends in `sub_0004DD30` (copy the game state into the slot, open the save screen). The
   lifter had missed it (no direct caller, it follows data) and `recomp_stubs_unresolved.c` held an empty stub, so the
   scroll showed its tutorial and then did nothing. Seeded in `engine/config/seed_functions.json`. Tested by script:
   `HPCOS_SAVE_NOW=4` in the Burrow writes `game/UDATA/4541000e/<id>/POTTER A`; the next run's title shows Continue →
   "Potter A – The Burrow" and loads it. `mac/import_disc.py` keeps `UDATA`/`TDATA` across a new import.
2. **Stub audit**: of the 46 stubs, only 0x4DD30 was a missed function (`tools/seedcheck.py` says "free"); the others are
   reached from duplicate or misdecoded copies of functions.
3. **Short presses**: each press reaches the game for at least two reads (`RECOMP_PAD_MIN_READS`, default 2).
4. **Moving shadows**: not a texgen or AO bug (same picture with AO on and off); found later, see 3f.

## 3e. After the owner's fourth play test (2026-11-23): one-sided Climb/Grab/Pull

1. **Differential test** (`tools/difftest.py`, needs `pip install unicorn` in `.venv`): `HPCOS_DIFF_DIR=<dir>
   HPCOS_DIFF_AT="n,..."` dumps registers, x87 state and guest memory around those calls of Harry's update
   (`sub_00053710`); the script runs the original bytes from the "pre" dump in Unicorn and compares with "post".
   `DIFF_WATCH=<va>` prints the instruction that writes an address, `DIFF_TRACE=<file>` the block path. Writes by other
   threads during the call show as "written by lifted" noise (thread stacks, timers).
2. **Bug**: Harry's heading from the stick (0x62C74 → `sub_00036E10` → the CRT's asin at 0x12767C) came out 90° off when
   the stick pointed straight along an axis: asin(±1) loads π/2 with `fld xword ptr [0x21336E]`, which the lifter read as
   a 4-byte float (≈ 0). Fixed in the lifter (`fld`/`fstp` m80 → `recomp_ld_f80` / `recomp_st_f80` in `recomp_types.h`;
   19 loads, 4 stores in this game) with a unit test; after the relift every capture matches.
3. Audit: the four game functions replaced outright are platform ones (memmove, the AC'97 reset, rumble, the cache
   worker's wait); every other override calls the original. No x87/SSE instruction is left as a TODO.


## 3f. After the owner's fifth play test (2026-11-23): sliding shadows

Controls confirmed. The "moving shadows" were the character shadow map's border. Each frame the game renders the
characters' shadows into a 1024x1024 R5G6B5 target (836D4000 in Diagon Alley), cleared to grey, and every world draw
samples it on stage 1 (projected, address mode 4 = border) with border colour `FF808080`. Metal has only transparent
black, opaque black and opaque white borders; the old code picked white, so outside the map the world was lit at double
brightness and the map's edges were dark bands that moved with Harry and the camera. Now `wrap_mode(4)` clamps to the
edge and the fragment shader's `nv2a_samp()` returns the stage's `SET_TEXTURE_BORDER_COLOR` (`Nv2aMslFs.bc/bm`) when a
coordinate is outside [0,1]. Found with `RECOMP_DRAW_LOG` (now prints `bc`) and `RECOMP_GL_DUMP_SURF=836D4000`; checked by
painting the border red (the far floor through the arch) and by before/after dumps. Test with the owner's save:
`build/t/gr1` (POTTER B, Continue → down → A).

## 3g. After the owner's sixth play test (2026-11-24): the freeze after a door

**Symptom.** In the Leaky Cauldron cellar (and once in Knockturn Alley) the game crashed or froze for good right after Harry
opened a door, a few seconds after he had picked up Bertie Bott's beans or coins. The log showed `[ICALL]` wild calls from the
entity update and then the NOP trap repeating.

**Reproduction.** `HPCOS_WARP=8` (the Leaky Cauldron) from the owner's save, `HPCOS_PAD_REPLAY=<log>,<t0>,0` with
`HPCOS_REPLAY_AT_WARP=1` (the owner's own pad input, its clock started when the warped level is in play) and `HPCOS_FF_AUTO=1`
(every cutscene skipped as it starts, as the owner did): 3 of 3 froze at the door.

**Cause: an empty stub on real code.** `engine/gen/recomp_stubs_unresolved.c` gives every call or jump target the disassembler
did not see as a function an empty body (`g_esp += 4`). The bean and coin pick-up (`0x721C0`) ends with a tail jump to a shared
exit at `0x72510` (`pop esi; pop ebp; pop edi; ret`) that no function owned, so it got such a stub. The three pops never ran: the
entity update (`sub_00042F70`) got its stack back 12 bytes short and its loop registers replaced by pointers, walked off the
entity list and called through `[garbage+0x74]`. The improved wild-call log (the guest return address, the last 16 indirect
call targets, the pool slot the target falls in) pointed at the pick-up every time.

**Fix.** `tools/stubcheck.py` classes every stub: an instruction start inside a detected function (`BOUNDARY`) or a stub in
`.text` outside every function (`code`) is real code; inside an instruction (`mid-insn`) or outside `.text` (`data`) it is a
misdecode and harmless. 33 of 45 stubs were real code. 31 of them are in HP-COS's function list. Seeding a stub can split a
function and turn its jumps into new stubs, so it took three rounds: 47 seeds, now 13 stubs and 0 real.
`tools/relift.sh` runs the check after every lift and fails when one is real code. After the fix: 3 of 3 through the door,
8 of 8 boots to play, a save written, and the owner played 46 minutes from Diagon Alley to Hogwarts with no wild call.

**The audit that came with it** (the owner asked for every similar pattern to be checked):
1. A wild call that is skipped keeps the stack balanced: `recomp_icall_skip_esp()` reads the return site, and when it is
   `add esp, n` (a cdecl call) it pops the return address only.
2. File handles: a handle count apart from the reference count, `CloseHandle` drops one handle once, a closed object is never
   found again, `WaitForSingleObject` and `NtReadFile`/`NtWriteFile` hold a reference while they use one. Reads and writes at an
   offset are `pread`/`pwrite` (atomic).
3. Timers: firing signals inside the timer lock before the DPC, and `KeSetTimer` resets inside it, so a wake-up is never lost.
   256 timers, 65,536 handles, a log when either runs out.
4. Kernel objects: a stale host shadow is dropped when the guest re-initialises the header as another type; Ke*Initialize*
   writes the header before the shadow.
5. The heap refuses a size larger than itself (a 64-bit top check).
6. The crate spawner's clean-up skips entities that are no longer its own (HP-COS's guard, `sub_000FC830`).

**The release check found one more** (a clean install, 2026-11-24): the installed app aborted in `SDL_NumJoysticks`
(`pointer being freed was not allocated`), called from `xbox_InputGetState` -> `xbox_InputInit` on the game's thread, right as
the controller disconnected. sdl2-compat refreshes one global pad list, without a lock, both there and while it turns an add
or remove into an event on the main thread. Now `xbox_input_rescan()` opens and closes the pads on the host's main thread (at
start and on every add or remove); the game's thread only reads them, under a lock, and no longer pumps SDL. Stress test:
`NFSU2_PAD_HOTPLUG_TEST=<ms>` attaches and detaches a virtual pad that often (37 ms: 1,600 cycles in 2 minutes, no crash).

## 3h. Backports from the Prisoner of Azkaban port (2026-11-24, released in 0.1.1)

Three fixes hppoa-xbox-port found (its `7b59edc`, `c053b83`, `79c7af5`); none changes this game's lift or smoke result.

1. **Disassembler** `_prune_data_call_targets`: calls made by functions that are themselves call targets called only from data no longer
   count as a real caller, so they cannot keep a start that splits an instruction. Two tests; the 62 disasm tests pass. Relift: `functions.json`
   before and after identical (6,131 starts, no start dropped or added, no end moved), so nothing to explain here.
2. **Kernel** `XC_FACTORY_AV_REGION` (0x103) = 0x00400100 (NTSC-M). This port does not pick a region: it fixes `XC_DVD_REGION` 1 and
   `XC_FACTORY_GAME_REGION` 1 (USA disc only), so the fixed NTSC-M value is consistent. Only matters if the game calls `XGetVideoStandard`.
3. **`tools/stubcheck.py`**: range `0x11000..0x17DA80` (`.text` plus D3D, D3DX, XGRPH, DSOUND, XMV, XPP), bytes past a section's raw data
   are data. Before, the stubs in the XDK sections were classed "data" without a look. Result: 13 stubs, 0 real code, nothing seeded.
   Smoke (`tools/smoke.sh 60`): OK before (4 frames, mean 77) and after (4 frames, mean 68).

### 3h, round 2 (released in 0.1.1)

4. **Metal shaders as MSL 3.0** (`nv2a_metal.m`; `RECOMP_MTL_LANG=<maj>.<min>`, 0 = Metal's default). Log: `[MTL] shader language 3.0`, no
   `shader failed` or `pipeline creation failed` line. hppoa measured a combiner shader at 540 ms (default) vs 43 ms (3.0). Not reproduced
   here: the smoke route (`tools/smoke.sh 90`, fresh HOME, 2 runs each, default here is MSL 4.0) has the same hitches with both (a 350-520 ms one
   at frame ~1247 with 0 ms of pipelines, so not a shader compile) because Metal's compile cache is warm after the first run; only the very
   first 3.0 run showed 12 programs / 22 pipelines in one 617 ms frame (233 ms pipelines). The hitch log now also counts pipelines. A cold-cache
   play route is still needed to confirm the gain.
5. **`tools/immscan.py`** (from hppoa, plus the XMV section this XBE has): 310 immediates into code, 0 missed functions, as before.
6. **Learned stick range** (`stick_deadzone.h`): 8 directions each keep the furthest reach seen (at least 0.60, at most 1), radial scaling by it.
   Tests in `engine/xboxrecomp/tests/stick_deadzone` (all pass). The executor's inline fixed-function change is not taken (still being checked in PoA).

### 3h, round 3: the pushbuffer executor (released in 0.1.1)

7. **hppoa's executor fix** (its `006d8a3`, three parts): inline and SET_VERTEX batches in fixed-function mode are transformed
   (`RECOMP_INLINE_FF=0` = the old rule), `SET_VERTEX_DATA4F(3)` diffuse is used, and 1-vertex point and 2-vertex line batches are kept.
   Not taken: the round-2 debug aids and the overlay `capture` action.
   **Safety check** (temporary probes, not committed): routes = logos, intro, title, New Game to the Burrow (HUD, pause), and
   `HPCOS_WARP` 4, 8, 12, 20 (Borgin & Burkes, Leaky Cauldron, Whomping Willow, ...), with START pulses and FF_AUTO. Result:
   - **Inline/SET_VERTEX batches in fixed-function mode: 0 draws** in every route, and **SET_VERTEX_DATA4F(3) diffuse: 0**. For these
     two parts the new and the `RECOMP_INLINE_FF=0` binaries run the same code on this game's routes. Screenshot pairs of the
     two runs (logos, title identical to the pixel; Burrow, HUD, pause differ only where the game state differs: runs are not
     frame-locked, pause/scene timing and lighting flicker move) are therefore no evidence either way beyond that.
   - **Short batches: only in the Whomping Willow level (12)**, ~280 per frame, all 2-vertex `LINES` through a vertex program.
     Controlled A/B in one process (lines dropped on alternate frames, `RECOMP_GL_DUMP_AT` 16 consecutive frames): same-parity
     frames differ by 8 px, alternating ones by ~2,370 px, and the difference is exactly thin slanted streaks over the whole
     screen: the rain. A fix (the rain was missing), nothing else changes.
8. Smoke (`tools/smoke.sh 60`): OK.

### 3h, round 4: shared Metal renderer fixes from hppoa (released in 0.1.1)

9. **P8 textures hashed in full** (`bytes_hash_all`, hppoa `b010ad5`), **polygon offset slope x render-target px / game px**
   (`RECOMP_MTL_ZSLOPE=0` off) and **reflection / normal / sphere map texgen** (0x8512, 0x8511, 0x2402; `RECOMP_MTL_TEXGEN_MAPS=0` off)
   (hppoa `918dac2`). Not taken: its skin second-layer matcher (`RECOMP_SKIN_LAYER`, PoA only).
   **Check** (Burrow route and `HPCOS_WARP` 4, 8, 12, 20, scale 300, 80 s each; baseline, all fixes on, `RECOMP_MTL_TEXGEN_MAPS=0`,
   `RECOMP_MTL_ZSLOPE=0`): none of the three code paths is reached on these routes, so nothing visible changes:
   - P8: `RECOMP_TEX_CHANGES=1` lists only format 06 changes (9,696 lines over the runs), no format 0B, before or after.
   - Texgen: no `texgen ... not generated` line at baseline (that line is what any of the three modes printed), none after; the new code
     only acts on those modes.
   - Polygon offset: no `polygon offset in use` line before or after (the title never enables it on these routes).
   Screenshots of on/off runs differ by as much as any two runs (they are not frame-locked); static scenes (w8, 2-9 k px) match.
   No crash, `tools/smoke.sh 60` OK. A scene that uses these (a reflective or env-mapped surface, a polygon-offset decal) is untested.

### 3h, round 5: NV2A renderer fixes from hppoa's xemu audit (released in 0.1.1)

10. **Five fixes** (hppoa `0961689`, patch hand-merged; each has a switch): depth clamped per pixel (`nv2a_clip`;
    `RECOMP_MTL_ZCLAMP_PIXEL=0` old per-vertex clamp, `=0ab` alternates every 2 s), clip-range pixel cull in CULL mode
    (`RECOMP_MTL_ZCULL=0`; **skipped for W-buffer draws** via `key.wdepth`), stencil op 0 = ZERO (`RECOMP_MTL_STENCIL_ZERO=0`),
    alpha test on rounded 8-bit alpha (`gl_psh.c` is shared with Metal; `RECOMP_ATEST_ROUND=0`), no FF normal flip toward the eye
    (`RECOMP_FF_FLIP_NORMALS=1` restores it). Not taken: four dev-log hunks (`RECOMP_MTL_ZCLAMP_LOG`, `RECOMP_DL_ATTRS`,
    `[dl]` clip/stencil fields, per-vertex screen position) that did not apply; the two debug switches (`RECOMP_MTL_SKIP_TEX`,
    `RECOMP_GL_DUMP_SURF`) came with the patch.
    **Check** (temporary counters and a per-frame parity switch, not committed): route = `HPCOS_WARP=<level>:0 HPCOS_FF_AUTO=1
    RECOMP_PAD_PRESS=0x1010,2500,200` (without the pad press the game stays in the movies: no 3D draws at all, which also means the
    rounds 2-4 routes reached little 3D). In 3D (levels 12 and 4, ~5,300 frames): **CoS uses the W-buffer for ~88 % of draws**
    (3.1 M of 3.6 M), so the cull applies to the other ~12 % (~420 k draws); **stencil op 0: 0 uses; FF lighting normals: 0 calls**
    (CoS lights with vertex programs), so those two fixes change nothing here. Controlled A/B in one process (clamp or cull
    alternating per frame, `RECOMP_GL_DUMP_AT` 6 consecutive frames at 60 s and 85 s): alternating frames differ no more than
    same-parity ones (~0.7-4 k px of animation; the larger steps are scene changes, not parity). No visible change, no regression.
    The alpha rounding is a shader-text change (cannot alternate); it is untested beyond smoke. `tools/smoke.sh 60` OK.

## 3i. Checks against the Goblet of Fire port (2026-11-26, released in 0.1.2)

GoF found two renderer bugs in the shared Metal backend and backported lifter, disassembler and kernel fixes (local branch
`gof-backports`). Tested here:
- **Movie freeze (GoF `8acec1d`, linear textures hashed in full): not needed.** CoS movies never reach `tex_get`: the XMV
  frames go through the video-overlay movie layer (`nv2a_mtl_movie_frame`), uploaded every frame with no hash. A temporary
  log of every linear (pitch) texture drawn counted **0** through the logos, the intro and 120 s in level 12. Screenshots every
  0.2 s through the EA logo, the WB logo and the intro: no two consecutive shots alike inside the movies (the only repeats are
  the screen before the first movie and the static legal-text screen).
- **First frames full screen (GoF `c5131c0`): taken.** `present()` now lays out the frame in the drawable's texture size, not the
  `drawableSize` read before `nextDrawable`. A temporary log of the two sizes found no mismatch in 3 runs here, so the fix is a
  no-op on these routes; the code had the same race as GoF.
- **`gof-backports` (7 commits): not merged.** The lift with it is byte-identical to `main`'s (6,151 functions, 13 stubs,
  0 real code; only the runtime header `recomp_types.h` gains unused SSE helpers). Its kernel timer fixes are unreachable:
  this XBE imports neither `NtCreateTimer` (193) nor `NtSetTimerEx` (229). The rest are dev aids (crash report, offscreen
  screenshots with no drawable, seed/pointer scan tools, a stricter DMG test).
- Verified: `tools/smoke.sh 75` OK; `HPCOS_WARP=12:0 HPCOS_FF_AUTO=1 RECOMP_PAD_PRESS=0x1010,2500,200` 120 s at the Whomping
  Willow, 0 wild calls.

## 3j. Overlay audit (2026-11-28)

Every row of the settings overlay, proven in the running game (dev build, M1 Pro, 2560x1440 window), in a throwaway HOME
and game copy, the method of hp1-xbox-port's PORTING 3g: rows changed live with `NFSU2_OVERLAY_SCRIPT` or set at launch,
shots of the presented frame (`NFSU2_OVERLAY_SHOT`), sound from `RECOMP_AUDIO_DUMP`. Most shots: the Whomping Willow
(`HPCOS_WARP=12:0`) with the game's pause menu up, so the scene stands still under the overlay; "edge" is the mean |dx|
of green in the strip left of the panel.

| Row | How proven | Evidence | Verdict |
|---|---|---|---|
| Display | live Window -> Full Screen -> Window | `[metal] drawable 3456x2234`, then `3456x2104` (from 2560x1440) | works |
| Resolution Scale | live 3x -> 2x -> 1.5x -> 3x | `[MTL] rendering at 2x`, `1.5x`, `3x`; full-frame PSNR against the 3x shot 33.1 dB (2x), 32.7 dB (1.5x), 37.0 dB back at 3x | works |
| Picture | A/B at launch, Whomping Willow | **Was wrong:** Fit showed the 4:3 picture stretched to 16:9 (the button circles wide); now 4:3 with bars, Fill stretched | fixed, works |
| Frame Rate | `HPCOS_FPS=60` vs Original, `RECOMP_FPS_LOG=1` | Original already 60.0 fps after the logos (59.9-60.0 in the intro); at "60" the interval rewrite never fired: the title asks for every vblank | **hidden** (did nothing) |
| Anti-Aliasing | live On/Off x3 | edge 0.896 (On) / 1.053 (Off), lower part 1.268 / 1.540, the same in all three pairs | works |
| Anisotropic Filtering | live 16x/Off x2, at 3x | edge 0.891 / 0.800, lower part 1.264 / 1.110, repeatable | works |
| Effects | live Bloom -> AO -> Off, x2 | `[post] ... ambient occlusion on` / `bloom 0.00`; luma 13.42 -> 11.60 (AO); Bloom vs Off equal in this dark scene (no bright lights) | works (AO shown; bloom by log) |
| Gamma | live Original/Modern/Warm x2 | `[post] gamma modern` / `warm`; luma 13.41 / 17.07 / 10.09, repeatable | works |
| Master Volume | live 100 -> 0 -> 100 % in the level | output RMS 900-1600, falling to 0 for 2.5 s, back to 700-1300 | works |
| Vibration | `RECOMP_RUMBLE_TRACE=1` | XInputSetState (`sub_001774A7`) sends the game's rumble through `usb_gamepad_output` (the row's scale) to `SDL_GameControllerRumble`; the game rumbles when Harry is hit, not reached by script | proven to SDL by code; motors not tried |
| Keyboard as Controller | launch with no pad | `[keyboard] on: ...` (virtual pad on port 0) | kept; keys into the game need a person |
| Skip Logo Movies | `HPCOS_SKIP_LOGOS=1` | `[movie] skipped D:\ea_logo_english.xmv`, `warner.xmv (Skip Logo Movies)`; `hpengx.xmv` (the intro) still plays | works |
| Skip Cutscenes | default On, New Game with Start pulses | `[skip] cutscene fast-forward on` / `off` around each intro cutscene | works |
| Performance Overlay | live On, menu closed; Off | box top left `59` fps `25` ms; gone after Off | works |
| Logs | live Open (a `logs/` folder next to the run's `player/`) | Finder opened the window "logs" | works |
| settings.ini | Anisotropic Filtering set to 8x, restart | next start `[overlay] settings: ... aniso=8 ...` | works |

Found and fixed:
- **Picture Fit stretched the picture to 16:9**, as in HP1: `engine/src/main.c` now defaults `RECOMP_WIDESCREEN=0`.
- **Frame Rate removed:** the row could not change anything. `HPCOS_FPS=60` stays as a test switch.

## 3k. A skipped cutscene's sound played on (2026-11-29)

**Symptom:** after Skip Cutscenes the picture is back in the game, but the cutscene's speech goes on for several seconds.

**Cause** (found with `RECOMP_APU_VOICE_LOG=1`, a voice's on and end times, and the `[skip] <ms>` stamps): the skip runs
the game's logic about 30x (no render, no Swap), but the vblank and the APU only 6x (`FF_SCALE`; at 10x and above the
timer thread starves the game). The cutscene's script does not wait for its lines, so it reaches its end while the lines it
started are part-played: 4 one-shot voices were still on 0.8 to 10.7 s after the skip ended (New Game, the Burrow's intro,
two parts). Muting the output during the skip only hid their first part.

**Fix:** a voice switched on while a fast-forward runs carries that fast-forward's number
(`engine/xboxrecomp/src/apu/apu_vp.c`, `mcpx_apu_fast_forward`, called from `ff_set`). When the skip ends, the next APU
frame ends those still playing, as a buffer that reaches its end does (`voice_off`: DirectSound sees a finished buffer).
Streams (music) and looping buffers stay, and so does every sound started after the skip. The game has no skip of its own
to call (the press is hidden from it; HP-COS and HP2-Recompiled also fast-forward). `[APU] fast-forward over: N sounds it
started ended` in the log. Off: `RECOMP_FF_END_VOICES=0`.

**Check** (`HPCOS_FF_AUTO=1 RECOMP_PAD_PRESS=0x10,2500,200`, 100 s, A/B with the switch): voice log, off: 4 voices on
0.8-10.7 s after the skip; on: all 5 ended within 1 ms of it, 72 voices started after it either way. Output PCM
(`RECOMP_AUDIO_DUMP`), RMS per second after the skip: off 1,400-2,300 for 9 s, on 225-900 from the first second (the
Burrow's ambience, which the off run falls back to after 9 s). Skipping itself unchanged (same `[skip]` on/off pairs, the
game plays on). `tools/stubcheck.py` 0 real code, `tools/smoke.sh 75` OK.

## 3l. Movies on the 0.2.0 engine (2026-12-19)

**Report:** after the move to the shared 0.2.0 engine the XMV movies seemed not to show: every `RECOMP_GL_DUMP` frame in the
first 25 s was the legal screen, no `video overlay` log line, about 360 frames counted in 25 s.

**Cause:** wrong evidence, not a broken overlay. The 5028 D3D's UpdateOverlay writes the PVIDEO block the kit models
(`RECOMP_PVIDEO_TRACE=1`: BUFFER 1, two surfaces alternating, SIZE_IN 01E00280, FORMAT 00010500 = YUY2, pitch 1280, no
colour key), and the renderer drew it: `RECOMP_SHOT_EVERY=2` shots during the movies are the EA logo, the Warner logo and
the intro. But the title does not flip while a movie plays, and the dumps were taken only at flips, of the title's own
target; the frame counter counts flips. The overlay's log lines reported only problems.

**Fix** (`engine/xboxrecomp/src/nv2a_metal/mtl_render.m`): with no flips, `overlay_tick` writes a dump every dump period
of its presents, the shown target with the overlay drawn over it (`<stem><frame>_ov<n>.bmp`); a dump at a flip composes
the overlay too while one shows; `[MTL] video overlay: showing WxH` when it starts. The presented picture is unchanged.

**Check** (30-40 s runs, dumps every 90): `m00065_ov00090/180` EA logo, `m00367_ov00270..540` Warner logo,
`m00369_ov00630..` the intro (moonlit clouds); `RECOMP_PAD_PRESS=0x10,22000,200` skips the intro to the title menu
(`m00450`); without it the intro still plays at 40 s. Output PCM RMS per second: 600-1,000 during the EA logo, 0 on the legal
screen, 2,000-3,300 during the Warner logo, 1,000-2,000 during the intro, 44 after the skip. `tools/smoke.sh hpcos 75`
OK, ctest 28/28, `tests/shared_neutral.sh` ok. Not done: a nonzero PVIDEO POINT_IN (a surface not 64-byte aligned) is
still ignored with a log line; CoS's surfaces are aligned.

## 3m. The step lock and its proof tools (2026-12-19)

**Clock** (static research, two independent reads): the world is frame-locked. The main loop 0x13170 polls the pads
(0x193E0), runs the logic 0x35110 (one world step 0x4AEA0 in a level's play states), draws and presents (D3D Swap
0x134D70 at 0x13272) once a pass: no stopwatch, no dt, no catch-up. Per-second values are pass counts over the constant
60.0 at [0x51E088] (left alone). The game asks for presentation interval ONE (D3D's word [0x1407EC] = 1, logged).
So the lock (`games/hpcos/clock.c` on `engine/src/common/steplock.c`, HP1's swap-frame mode) has no timer to drive: it
paces the flips to 59.94 Hz and counts a virtual vblank per Swap. On by default; `HPCOS_STEPLOCK=0` off.

**Proof tools** (HP1's): `HPCOS_STEP_LOG` (a line per world step call, paused passes too: world steps [0x51D12C], level
[0x527B78], camera mode [0x50C2E4], the Eurocom pair [0x1E15A8/AC], the main thread's rand() state, Harry's position
[[0x530408]+0xAC]+0x14..0x1C), `HPCOS_PAD_RECORD` / `_REPLAY` / `_STEPS` / `_FROM` (pad 1 = the first port read with
success, port 2 here, keyed by its reads since the level's first world step), `HPCOS_SEED` (at the level init, state 3 of
0x4D850, for levels with world steps; the front end, level 51, is not a level start: both generators, the pair as a =
seed, b = its initial value, and rand()'s state via 0x12A8D8), `HPCOS_STALL`, `HPCOS_SHOT_STEPS` + `HPCOS_SHOT_DIR`,
`HPCOS_PROBE_FLIP`. `tools/record_play.sh hpcos` records and replays.

**Load sync** (`HPCOS_SYNC_LOADS`, on by default only with `HPCOS_SEED`): one replay in three started the Burrow's second
cutscene a pass early (tick 1602 instead of 1603). `HPCOS_FC_TRACE=2` showed the game thread's poll of its read
(0x1129D0 from 0x172FA) answering "done" at the second poll instead of the third; the music streamer's reads, queued on
the EA 100 Hz timer's host time, shared the worker. With the sync the poll waits (1 ms steps, guest lock released, 1.5 s
at most) until the read is done, never while the game thread holds a guest lock (HP1's deadlock lesson). Off in normal play.
The EA timer itself needed no change: no replay differed after the sync.

**Check** (after the merge of the 0.2.0 kit branch and a full relift; scripted session: Start presses through the menus
to New Game, the Burrow's two opening cutscenes (3,727 steps) and about 2 minutes of walking by `HPCOS_PAD_STEPS`, 21
pad changes, seed 1234): three replays, run at the same time: identical over all 14,227 world steps; a 700 ms stall at
step 6000: identical; Resolution Scale 1x and 4x (`HPCOS_SCALE=100/400`, the recording 2x): identical. No hang in 8
proof runs. Step rate (a replay timed with one other game running, load 6.5): 59.955-59.974 steps/s in play over
67-167 s windows (+0.02 to +0.06 % against 59.94; the pacer lets the game lead by up to 3 vblanks, and late host flips
reset its base), 58.08/s over the opening cutscenes (129 late flips, most there).
Not proven: other levels and level changes, cutscene skip, saves and loads, a natural level end; audio and XMV keep host
time (the sync covers the reads the game thread polls; the level loader's own states are set by worker callbacks before
the seed point).

## 3n. Picture (Hor+), the settings menu's pause, the 0.2.0 rows (2026-12-20)

**Picture** (`games/hpcos/view.c`, hooks in `hooks.c`; the 2D placement is the shared `engine/src/common/wideview.c`).
The title draws 4:3 only. Its main camera 0x50C1D4 keeps the horizontal half-angles at +0 / +4 (read by the frustum test
0x34950) and the aspect pair at +0xE4 / +0xE8 (read by the projection 0x11100 and the CPU projection 0x15540). Each
frame the loop 0x13170 updates the world, sets the projection (0x11100 from 0x131E0) and renders (0x35190 from
0x131EB); the render 0x34D50 first runs the camera update 0x28230 once more (its camera modes set the FOV from the
aspect: a wide aspect there reached the game, logged as a camera that is not 4:3 at the next pass), then draws. The
wide pass is therefore the projection call alone and the draw after that camera update up to the render's return:
the aspect and both half-angles (h' = atan(w tan h), w = picture aspect / (4/3)) are widened at its start and after
each camera install 0x42990, and put back at its end. Game logic that reads the camera runs outside it; the off-screen
test 0xF55D0 and the screen-to-world helper 0xF2960 check that and get the stock camera if not (never seen).

*The "last drawn" stamp.* The entity draws 0x20210 / 0x31E20 store the world step in [entity+0xF8] when their cull
0x39880 passes, and logic reads "steps since drawn". The cull tests the camera of the entity's room (a heap copy that
the room walk 0x49EB0 / 0x48A10 cuts from the main camera to the portals it was seen through, so from the wide view).
In the pass the cull of a draw runs twice: the wide answer decides the draw, the stock answer (the room's window cut to
the stock half-angles for that call) the stamp. When only the wide view sees an entity, the stamp, 0x31E20's flags
(+0xE8, +0x114, +0x117) and the Eurocom random pair are put back after the draw. In the walk below 1,500 (Screen at
1.16) to 3,900 (16:9) such draws per 600 passes; none of them drew a random number.

*2D.* All 2D quads go through 0x1A360 into one batch (four 0x1C-byte vertices a quad at 0x4A0D78, count [0x4BCDF4],
640x480 space), drawn by 0x1A630. Quads are marked when queued: in play (mode state 4, not level 51) the HUD 0xAC370
and the screen objects 0x38A00 when the world render draws them (the A / B / X / Y action buttons) go to the picture's edges, each string of the text
drawer 0x33870 as one piece (a subtitle's justified words were split to both edges before), text boxes 0xAC450 to the
middle; the lens flare 0x31930 stays where the wide camera put it; everything else (menus, pause, front end) goes to
the 4:3 middle; full-width quads (cutscene bars, fades) stay full width. Movies are the video overlay, placed in the
title's 640x480 display: the renderer drew them from the picture's left edge; the game switch `nv2a_mtl_overlay_43`
(set in `game.c`) puts them in the 4:3 middle with bars.

*Proof* (step lock, `tools/record_play.sh`, seed 1234): one recording at 4:3 from New Game: the Burrow's two opening
cutscenes, then 4,500 steps of walking, turning, a jump and a spell by `HPCOS_PAD_STEPS` (23 pad changes, 12,000 world
steps). Replays at 4:3, 16:9 (window 1280x720), 16:10 (`RECOMP_ASPECT=1.6`, 1280x800) and Screen, run at the same
time: IDENTICAL over all 12,000 steps (world steps, level, camera mode, the Eurocom pair, rand()'s state, Harry's
position). Repeated with the final build at 4:3, 16:9 and Screen: IDENTICAL again (16:9: 3,900 wide-only entity draws per 600 passes, none with a random draw). Presented pictures
at the same steps show the same scene with more at the sides (Ron, barrels, the far wall), round button icons, the
action buttons at the right edge, whole subtitles. **Default: Screen** (`table_test` checks it).
Not proven: other levels than the Burrow (the stamp and room logic are the same code everywhere), saves and loads.

*After the owner's play test (2026-12-20): the title's dark rectangle and the TO DO list's check boxes.*
Title: the clouds filled the wide screen but the dark fade over their lower part covered only the 4:3 middle. Cause:
the front end's backdrop is a 3D sky (widened with the camera, so it fills the picture) under 2D screen objects
(0x38A00 from 0x4D2E0, sprite callback 0x38030): two full-screen layers of three 256x512 tiles each, the logo
(sprite textures 0x11-0x13) and the darkening (0x22-0x24; a dev dump of the queued quads and their objects, not kept). Both went to the
4:3 middle, so the sides showed the bright sky. Options is the same (one opaque layer: black and the band art).
Stretching the darkening alone looked right on the title but needs the textures named; stretching all layers distorts
the logos. Fix (`view.c` `hpcos_view_frame`, from the Swap hook; `hpcos_shape` in `hpcos_logic.h`): while the level
is 51 (legal screen, movies, title, Options) the picture's shape is 4:3, so the renderer draws the whole front end
4:3 with bars, as on the Xbox; play (from the loading screen of New Game on) keeps the Picture row's shape. A Picture
change on the front end is kept for play (`options.cpp` calls `hpcos_view_picture`). This also removes the legal
screen's two faint lines (the edges of two empty tiles) seen before at Screen.
TO DO: the check boxes were drawn left of the paper, on the scroll's left roller. Cause: they are screen objects,
and 0x4B290 draws the screen objects from two places: the world render in play (call returning to 0x4B3ED: the action
buttons) and the in-play scroll menu (inventory, TO DO, maps; 0x4E470 answers that it is open; return 0x4B474). Both
were HUD, so the boxes (x 103 of 640, left third) went to the left edge while the 3D scroll and its text stayed in
the middle. Fix (`hooks.c`, `hpcos_objects_hud`): only the world render's screen objects are HUD; the scroll menu's
stay with the scroll in the 4:3 middle (its action buttons too, where the Xbox draws them over the scroll's corner).
Check (presented shots at the owner's display, 3456x2234 drawable, before = the `migrate/kit-0.2.0` build): title at
Screen and 16:9 before: bright sky at the sides, after: bars (first lit column 239 = (3456 - 2234 x 4/3) / 2); title
at 4:3 the same before and after; Options after: bars; TO DO (Diagon Alley, `HPCOS_WARP=5:0`, Back then R three
times) at Screen, 16:9 and 4:3: the box next to its task on the paper; in play the action buttons still at the right
edge at Screen and 16:9; a subtitle in the Burrow's opening cutscene whole and centred before and after; movies keep
their bars. The rec3 replay (Picture Screen, 14,227 ticks): IDENTICAL. ctest 28/28, `tests/shared_neutral.sh` ok,
`tools/smoke.sh hpcos 75` OK. Not checked: the in-play pause's Quit Game back to the title (the level becomes 51
again, so the title is 4:3 again by the same check), the Picture row changed live on the front end.

**Pause** (`pause.c`, HP1's pattern). Opening the settings menu in play presses the game's own Start for pad 1 after
its XInputGetState until its pause flag ([0x52FF3C] & 0x100) is set, then releases it, only when the pause check
0x4F0D0 would open it: mode state 4, not the front end, no save screen, not loading, the screen not black, Harry not
held by a scene ([0x5302A4] & 0x8000) and a level with a pause. Logged: `[pause] menu opened: in play ... the game's
pause menu is up after 1 polls`; in a cutscene `a scene holds Harry ... the game goes on`; on the title `not in play`.
Closing the menu leaves the game's pause up (Start resumes, as on the Xbox). Exit Game is the overlay's own quit: the
game's Quit Game only returns to its title. The press comes before the pad recorder, so a recording keeps it.

**Rows.** Measured base: `[GPU] surface ... pitch 2560 clip 640x480`, so Resolution Scale names 640x480 per step
(the 1x shot is 640x480 at the window's shape). Gamma: the game loads an identity DAC ramp once (`[xdk] DAC palette:
r 0/128/255`), so Original is the Xbox's look. Effects: Off / Bloom with the renderer's default scene votes (bloom ran
in 600 of 600 frames in play, 367 in the window with a load); no AO row. Sound: `RECOMP_APU_BIN_STATS=1` over the
logos, intro, cutscenes and play shows bins 0, 1, 2 (centre), 4 and 5 busy, never 3 (LFE): the stereo mix folds the
centre and surrounds in, so no LFE row. No Detail Distance (no LOD table). Row-by-row evidence: `docs/settings-audit.md`.

## 3o. Skip Cutscenes, rewritten (2026-12-20)

**Design** (`tweaks.c`, decision in `hpcos_logic.h` `hpcos_cut_read`, row in `options.cpp`, off by default). In a cut
(camera mode `[0x50C2E4]` 7, or Harry held by a scene `[0x5302A4]` & 0x8000 once the cut has begun; never with a choice
prompt's handler 0x54520 / 0x545B0 seen since the last read, the pause `[0x52FF3C]` & 0x100, a save, a level change
`[0x527B94]`, the front end or a mode other than 4) a new press of Start or Back starts the fast-forward; the press and
Start/Back until let go are taken from the game. The main loop 0x13170 runs every pass as always, including the world
render (it draws from the game's random pair 0x351F0 / 0x35230: leaving it out changed the step log at step 3). Most
passes are not shown: Swap 0x134D70 from the loop (return 0x13277) is left out and the NV2A executor drops their draws
and clears (`nv2a_pb_skip_draws`, switched once the executor is idle); one picture every 0.1 s. It stops at the first
pad read out of the cut.

**Two host clocks the game reads, kept in step with the passes.** First try: identical through world step 3178, then
the random pair differed at 3179, and not when logging slowed the passes. Cause: the sound emitters' update 0x415A0
polls its voices' end (0x1D230 -> sound library 0x116F30) and then draws the next sound from the random pair; at 4x the
APU, on the wall clock, had not finished the sound yet. Fix: the APU's clock follows the title while it runs
(`mcpx_apu_ff_start/advance/behind_us/stop` in `apu_core.c`): each pass end moves it on 16,683 us and waits until the
frame thread has produced it (0.1 s at most); at the stop the deadline goes back to the wall clock. Second: the cut's
second part loads between the parts (boot loader `[0x1BE8C8]` 1, 4..9 -> 2) with file-cache callbacks on host time
(the gap took 17 passes instead of 12); a hidden pass while a read is not done (polls 0x1129D0 / 0x1138B0) or a loader
runs (`[0x1BE8C8]` != 2, `[0x436F2C]` != 0) lasts a console frame, the guest lock released (the worker needs it).
Proof runs also need `HPCOS_SEED_PASSES=<n>`: the pass counters before the level start vary by run (829-838) and the
game reads one (`[0x51D130]`, draw stamps compared with 50 and 10).

**Proof** (seed 1234, idle pad replay, the Burrow from New Game, `HPCOS_SEED_PASSES=1000`, M1 Pro): the step log
(fields before `|`) of the skip from step 1 (`HPCOS_SKIP_CUTSCENES_AUTO=1`, 2 runs) and from a Start press at step 601
is identical to the run without it and to the build before this change, **through 4,500 world steps**; the cut
(3,725 steps) took 15.3 / 15.4 s instead of 62.1-66.3 s (241-253 passes a second, about 4x). Shots at 3730, 3740,
3760, 3800, 3900, 4100, 5000 are byte-identical with and without the skip (3727, the first after it, shows the camera a
frame apart: the presented frame's latency); the world is drawn at once (this cut ends with its letterbox retracting,
no black). Voices (`RECOMP_APU_VOICE_LOG=1`, which now also logs a voice's natural end): at the cut's last step the
same 10 voices are on in both runs, all started before the cut, none of the cut's; the voice starts after it come at
the same offsets (+340, +691, +957, +5,840 ms ... within 30 ms). The output dump is silent during the skip and back
right after it. A 4.5x pass rate was measured before the APU wait (276/s).

**Host timing (2026-12-20).** The owner's 52-minute recording (Skip Cutscenes on, Start pressed at world step 1034,
one fast-forward to 3726 across the part gap) replays identically only to tick 3856: at 3857 the Eurocom pair differs,
Harry and the C runtime's rand equal. Searched with the replay tools:
- The replays agree with each other. 21 replays of it reached 3857, identical to each other through about 3,980 steps
  and all different from the recording there with the same values (two more left it at the part gap, below): plain, two at once with six busy loops, 300 ms stalls
  at steps 1030, 2000 and 3800, Resolution Scale 1x, 5x (the scale the owner had then) and 6x, the pass counters set to
  the recording's (2,892 and 2,893 instead of 832), the logo movies played (as in the owner's session), the APU's block
  phase moved by 0-4 ms. The step log's right part (passes, vblanks) differs between replays too (94 to 114 pictures
  shown in the fast-forward): not a cause. The cause is in the live session and was not found.
- What differs: counting the pair's steps between step lines, the recording made one draw more at step 3856 and one
  fewer every step from 3858. In the replays (a log of every draw with its caller), the draws per step there are the
  particles (0x3F1F0, six sites) and the entity draw callback 0xC0140 (from the render's entity draw 0x20210), which
  draws random(100) when its sound call 0x1E060 gives a handle; it drops from 3 to 2 a step at 3860. So in the
  recording a sound of that callback ended or did not start about two steps earlier: the sound state differed.

Found and fixed (both only while it runs):
- **The part gap's length followed the host's disk.** Between the cut's parts the boot loader moves one state a pass
  (each read's callback sets the next), and the stream reader 0x1136C0 chains 8 KB chunks on the file cache's worker.
  The hidden passes lasted a console frame of wall time, so the gap's length was the load's wall time in frames: 2
  replays of about 20 had 13 steps instead of 12 (DIFFER at tick 1601), and a slow disk (`HPCOS_FC_DELAY_US=3000`,
  the worker waiting 3 ms a request) made it longer every time (DIFFER at 1601). Now every pass, shown or not, ends
  once the loaders' and the stream reader's callbacks hooked so far have come (`filecache.c` `hpcos_fc_pending`,
  `hpcos_logic.h` `hpcos_fc_tracked_cb`; counted out before the hook, which calls a done read's callback at once, and
  in after the callback returned with its loader state written; the chunk callback hooks the next chunk inside, so
  the count holds while it chains; never below 0; a callback that never comes costs one 2 s wait, logged). With 3 ms and 10 ms a request the gap is 12 steps, identical to the recording. The game at its own speed
  (no skip) still takes as many passes as its reads take frames: that is the game's own timing, unchanged.
- **The APU's blocks started on the wall clock's deadline.** `mcpx_apu_ff_start` now starts them on the title's clock
  (block edges at the same offsets from the first pass in every run), and the first pass waits until the APU is on it
  (`mcpx_apu_ff_ready`). The sound already played before the skip stays on the wall clock, as without it. No step of the Burrow changed with the phase
  moved by 0-4 ms; done because the end of a sound that falls near a pass edge would.
- A pass that gives up a wait (2 s for the callbacks, 1 s for the APU, was 0.1 s), or skips them with a guest lock
  held (the worker may need it; not seen), is logged; `HPCOS_SKIP_CUTSCENES_LOG=2`
  logs every pass (shown, the loads, the callbacks out, the APU's lag).

**Proof** (seed 1234, M1 Pro): a new recording with Start pressed in the cut (`RECOMP_PAD_SCRIPT`; the skip from world
step 85 to 3726, 10,014 steps) replays IDENTICAL 4 times: plain, two at once with six busy loops, the same with a 400 ms
stall in the skip (step 2000), and a slow disk (5 ms, and with the final build 8 ms, a request) with a stall (500 ms at
step 5000; 300 ms in the part gap at 1595). The short replays of the owner's recording to tick 1,700 (across the gap)
are identical with 3 ms and 10 ms a request. The skip took
13.8-16.7 s for 3,641 passes (213-264 a second, about 4x); the voice log shows no speech after it (only the yard's
short sounds); shots at 1000, 3730, 3900 and 5000 look right (3730: the next scene with its subtitle). The 14,227-step
recording without the skip (rec3) replays IDENTICAL, and so with the skip at every cut (`_AUTO`). The owner's recording
still differs at 3857 as before (nothing in this change moved it); recordings made with the build before this change
that cross a part gap may not replay with it where their gap took a frame more.

**Left on host time (review, 2026-12-20):** a hook on a request the worker already reaped attaches nothing (the hold
makes it rare): its count stays out, the next pass waits 2 s, logs and resets, and a callback that comes after the
reset takes the place of a newer one (also logged by the wait). The audio block that was being made when the skip
starts is the game's own speed (wall clock), as is all sound before the skip. The music streamer's reads are not
counted.

**Not proven:** a choice prompt in a cut, a cut that ends in a level change, the pause in a cut (unit tests only);
other levels than the Burrow; owner play.

## 3p. Flag reads with no source (2026-12-20)

The audit (section 6) found 148 `_flags` conditions in the lift; 8 are REPE/REPNE compares (`_flags` is assigned
there). The other 140 read a variable nothing assigns, so the branch never went. Classified by the lifter itself
(a probe of `_warn_flag_misses` with the block's preds, dead and entry status):

| Class | Count | What | Fix |
|---|---|---|---|
| Dead code | 131 | Bodies that run past their last `ret` into another function's code (e.g. eleven copies of 0x7DA02 in bodies ending at 0x7E000, 0x61AF4 in `sub_000619B0`); nothing enters it from that entry, and the owner's body lifts it right | Blocks no path enters are not lifted (a comment marks the range) |
| False alias entries | 6 | `sub_00020020`, `00040358`, `00040400`, `00040A60`, `00040A6C`, `00080072`: aliases inside a flag test. 0x80072 decodes inside `mov esi, [esp+8]`; 0x40400 is a bit mask (`test reg, 0x40400`, `push 0x40400` to 0x39C10); the other four are D3D push-buffer words or arguments (`mov ecx, 0x40358` and `mov [eax], 0x40A60`/`0x40A6C` into the command buffer written by 0x130720 and 0x133D8D; `mov ecx, 0x20020` as an argument to 0x13DEA0). None is called or jumped through | disasm: a read decoded inside another instruction, or named only by an arithmetic/test immediate, makes no alias. A seed, a data word or a `mov`/`push` immediate keeps it (it may be a pointer): 0x80072 goes, the other five stay, with 18 more named by data words (0x18001, 0x20005, 0xC0001, ...: small numbers in data tables). Each kept one gets a lift-time WARNING and logs `flag read on entry` if it ever runs |
| Real entries reading the caller's flags | 2 | CRT asin/acos `0x12767C`/`0x128268`: `call 0x129278; call 0x127699`, and 0x127699 opens with `push edx; wait; fnstcw; je` on the ZF (NaN or infinity) that 0x129278 returned | Flags handed across a call (below) |
| A setter that could not answer | 1 | XAPI timer `0x12E7A5`: `sub; sbb; js; jg` (0x12E936); the lifter had no OF for `sbb` | `adc`/`sbb` compute OF |

A third, silent shape came up with the CRT: `call 0x129235; je` in pow-like `0x127070` (0x12709F) read the caller's own
compare from before the call (the lifter kept flags across calls), never taken.

**Flags across a call:** the translator plans, over all bodies, which entries read flags before setting them (and are
called, jumped, branched or fallen into) and which calls' flags the code after them reads (every read on every path
while the flag is still live: `inc` keeps CF, `lahf` reads four; a leading `adc`/`sbb` reads the carry), or may read
(the path leaves the body, runs off its end or meets an instruction not known to keep the flags). A callee hands its
flags back only when every path from its entry to each `ret` sets all of them itself, last, by `cmp`, `test`, `and`,
`or`, `xor`, or a 32-bit `add`, `sub`, `adc` or `sbb` (these two only after a certain CF; not `neg`, whose OF, and
not the SSE compares, whose CF and double lane, are not exact in the lifter), with no call and without leaving its body, following paths over `int3`/`int`/`ud2`/`hlt` (the lift may step over
them), and is not replaced or wrapped (9 functions in CoS, among them the CRT helpers 0x129235 and 0x129278); it
then writes all five into per-thread `g_call_zf`..`g_call_pf` at each `ret` with `g_call_sp`, the stack pointer its
caller will have, and the 16 calls whose code reads or may read them load them (plus 2 entry hand-overs) (each clears `g_call_sp` first). A caller with its own flags writes them before calling, jumping or branching
to a flag-reading entry, with `g_call_in_sp` (a branch not taken clears it). A reader takes them only when the slot
holds its own `esp`; otherwise it reads 0 and logs `flags read, none handed over` (none in the smoke run, where these
hand-overs run 16 times). Any other callee whose flags are read (a flag-preserving body, `inc`, a shift, a tail jump,
an import, a replaced or indirect call) keeps the caller's flags across the call, as before, with a lift-time
`WARNING flag join` (none in CoS or HP1); so does every `_flags` fallback left. Every function in a hand-over computes
`_cf`; an export that would need a carry the function does not track writes nothing and warns, and so does any
hand-over to or from a function with a flag writer the lifter may model wrong: only a body whose every flag writer is
`cmp`, `test`, `add`, `sub`, `and`, `or`, `xor`, `adc`, `sbb`, `inc`, `dec` or a shift by a non-zero immediate hands
flags to an entry, loads a hand-back or takes flags on entry (so not after `neg`'s OF, a shift by a count that may be
0, a rotate's stale carry, the SSE and x87 compares, `sahf` or `popf`); those sites keep the old lift's flags.

**Result:** 23 never-set conditions left, all in the kept alias entries above (each warned; none logged
`flag read on entry` in the smoke run); 3 more are real REPE/REPNE ones. Against the lift before this work 1,215
bodies changed: 892 lose dead blocks, 173 compute OF in `adc`/`sbb` or the 8/16-bit `add`/`sub`/`adc`/`sbb` carry at
the operand width, 113 both, 27 hand flags across a call, 4 get the 16-bit `adc` fix, 6 aliases only log an entry read; 1 alias body gone
(0x80072), 17 added (the data-word aliases). The lift is 52 MB instead of 65. `stubcheck` 3 stubs, 0 real code;
`switchaudit` loses only dispatchers in dead code (495 -> 371 switches; the 2 short ones outside alias copies were
dead copies). Lifter tests: the 11 known failures, nothing new; ctest 28/28; smoke OK (the Burrow intro at 50 and
60 s); the 14,227-step Burrow replay is IDENTICAL. HP1 (same lifter): 215 -> 206 `_flags` conditions: 199 in D3DX
data decoded as code (`sub_001F20D0`), 1 REPE, 6 in kept alias entries named by data words (0x20010..0x200BE,
0x41E54), each warned.

**Closed after the last review (2026-12-20):** an entry takes no carry from a function with `inc`/`dec` (the CF they
keep may come from further up the call chain), an entry running `lahf` takes no flags (AF is not handed over), and a
shift counts as exact only by an immediate from 1 to below the operand width. None of them occurs in CoS: its lift is
byte-identical before and after.

**Not proven:** the fixed CRT branches only matter for NaN or infinite arguments (the Burrow intro runs the changed
CRT functions, with ordinary arguments), and the timer branch only for a due time 2^32 or more ticks away with a
zero low half; no run reached one. The plan reads the bodies linearly; a read after a call in code only the
translator's recovered control flow reaches keeps the caller's flags without a warning (the lift before did the same
everywhere). `longjmp` or SEH between a hand-over and its read is not modelled.

## 3q. Slow motion in Mulpeppers and Gambol & Japes (2026-12-20)

The owner's play test: Mulpeppers' Apothecary (level 7) at exactly 30 steps a second, Gambol & Japes (level 10) at
25-50, at every Resolution Scale, 1x included. The world is frame-locked, so this was slow motion.

**Not the GPU, not the W-buffer.** Reproduced with `HPCOS_WARP=7:0` (M1 Pro, 640x480): 30.5-33.5 fps with the GPU
at 2-5 ms a command buffer, one per frame; `RECOMP_MTL_WDEPTH=0` gave the same 30-34 fps. (An earlier reading of
8-18 ms GPU and 60 fps without the W-buffer was taken while other game instances shared the Mac; it did not repeat.)

**Cause: the pushbuffer thread's vertex work.** `sample` of the game in level 7: the game thread waits 93% of the
time for the pushbuffer (`KeWaitForSingleObject`); the pushbuffer thread is busy all the time, ~70% of it in
`draw_primitive` -> `send_raw`, ~20% waiting for a retire, and only ~9% in the Metal draw itself. Level 7 draws ~640
batches a frame over ~830 vertices each (`[cull] ... 832 vertices/draw`). `send_raw` tested all 16 attributes of
every vertex to find the few the backend cannot read in place (packed normals), ~8.6M loop steps a frame, and the
off-screen box test (`nv2a_attr_box`) called `memcpy` with a variable size for every position (6.6 us a draw). A
frame took more than 16.7 ms of CPU, so every flip waited for the second vblank.

**Fix (engine, output unchanged):** `send_raw` builds the mask of attributes to convert once per batch (all 16 without
direct arrays, else present and not direct, as before) and loops over its set bits only, and not at all when it is
empty; `nv2a_attr_box` reads 4, 8, 12 or 16 bytes by a constant size. The same values reach the backend.

| Level, scale | fps before | fps after | GPU ms a frame (before / after) |
|---|---|---|---|
| 7 Mulpeppers, 1x | 30.5-33.5 | 59.8-59.9 | 2-5 / 2.5-9 |
| 7 Mulpeppers, 4x | 29.8-43.9 | 59.1-59.7 | 6-11.5 / 6-10 |
| 10 Gambol & Japes, 1x | 31-55 | 58.6-59.9 (one window 53.4) | 2.7-7.3 / 2.8-7.4 |
| 10 Gambol & Japes, 4x | 44-53 | 58.0-59.7 | 5-9 / 4.5-6.9 |

Rechecked after the merge on a quiet Mac (no other game running): level 7 with Bloom 59.9-60.0 fps at 1x, 59.5-59.6 at
5x (the owner's settings); rec3 IDENTICAL over 14,227 steps.

10 s windows after the warp, `RECOMP_FPS_LOG=1`; the Mac was shared with other game runs the whole time, which is
what moves the GPU column. Off-screen test 6.6 -> 3.1 us a draw (level 7), 4.0 -> 2.1 (level 10).

**Same picture, same game:** the 14,227-step seeded Burrow replay is IDENTICAL with both builds, and its pictures at
8 steps (`HPCOS_SHOT_STEPS`) are byte-identical between them. In the W-buffer levels themselves (warp, `HPCOS_SEED=1234`,
pictures at 600-3600 steps after the level start): level 7 byte-identical between the builds at 600-2400 (from 3000 on
two runs of the old build differ too); level 10 identical in a second run of each pair. Its one difference is the
shopkeeper's pose behind the counter, which changes from run to run with the old build as well (a 400 ms host stall
moves it): a timing-dependent animation, not this change. Tests: ctest 28/28, `tests/shared_neutral.sh`, smoke.
Reviewed by Codex (gpt-6.2-sol, high): no issues.

The same executor runs HP1, FlatOut, NFSU and NFSU2 (identical `send_raw` and `nv2a_attr_box`); the change is a
speed-up there too and changes nothing they draw.

## 3r. Shared fixes from the HP1 port: lake, leak, code audit (2026-12-21, 0.2.1)

**Taken:** hp1-xbox-port main fc3c90a (its PORTING 3p, 3q, 3r), one commit here per HP1 commit, without HP1's game
files and docs. Before them every shared file here (engine/, overlay/) was byte-identical to HP1's copy (HP1 had
already taken CoS's XDK 5028 latch, W-buffer and movie layer in its 3m-3o), so nothing needed a hand merge: after the
commits engine/ and overlay/ equal HP1 fc3c90a. In short: the Metal alpha-1 view cache emptied at each flip (a texture
leak); PROJECT3D divides by q, BUMPENVMAP(_LUMINANCE) emulated, signed texture channels uploaded as RGBA16Float; the
lifter's movsx from bp/sp, narrow mul/imul/div/idiv, shift/rotate count masking, CF/OF only where read, `div` reading
its divisor first and `recomp_div_fault` on #DE; the vertex-shader constant bound; GPU DPC busy as one count
(`dpc_busy.h`); KeTickCount forward only (`ke_tick.h`); the GPU semaphore word atomic and written only where guest memory
is mapped (`guest_span.h`); the pad-replay loader's checks; APU atomics and a 10 ms idle re-check; an autorelease pool;
the SDL duplicate open; `%lu` casts; `RECOMP_PB_CLEAR_LATCH=0` (diagnostic only: CoS's trap handler reads the latched
pair, so with it off the InsertCallback payload is wrong too). CoS's own files needed nothing: no float-to-int log key,
and its `%ld`/`%lu` arguments are `long`.

**Found here and fixed (shared):** a never-written KeTickCount refused the first samples when the host's 32-bit
millisecond clock was in the minute before its 2^32 wrap (they looked stale against the zero), so the guest clock stayed 0
until the wrap. A zero slot now takes any sample. `test_kernel_parts` (failed before). HP1 has the same `ke_tick.h`.

**Lift:** full re-lift; 3,792 lines added, 2,514 removed in the lifted C (mostly 454 shift-by-CL guards, the rewritten
95 `div` and 90 `idiv`, unsigned narrow multiplies). No `div`/`idiv` with divisor EAX or EDX. Audits as before: stubcheck
3 stubs, 0 real code; switchaudit output byte-identical to 0.2.0's lift; the same 26 `if (_flags` sites (alias entries).

**Does CoS draw what the renderer change touches?** A temporary build (not committed) counted the texture stage modes
of every draw and every signed upload: owner2's replay (4.5 M draws; the flying lesson, Hogwarts, the Burrow) and
`HPCOS_WARP` 12, 13, 14, 26, 28, 29, 30 (70 s each, Skip Cutscenes auto; in play at the Whomping Willow, the forest,
the grounds, the castle hall, the common room) used only modes 0 and 1 (none, PROJECT2D) and no signed texture. So the
PROJECT3D, bump and signed changes draw nothing differently in those places. Not reached: the lake and the flying car
over water (owner1 leaves its recording at tick 3857, before them); not verified there.

**Proof** (game lock held, throwaway HOME, `RECOMP_NO_DIALOG=1`, replays of `cp -c` copies, Apple M1 Pro shared with
another session's runs between ours):

| Recording | v0.2.0 (main 1a61bd0) | branch |
|---|---|---|
| owner1 (221,794 ticks, Skip Cutscenes on) | identical up to tick 3856, differs at 3857 (2 runs) | identical up to tick 3856, differs at 3857 with the same values (2 runs) |
| owner2 (13,993 ticks, 3 level starts) | IDENTICAL | IDENTICAL (and the diagnostic build) |
| rec-ffskip (10,014, Skip Cutscenes) | IDENTICAL (3o) | IDENTICAL |
| rec3 at 4x (14,227) | IDENTICAL (3q) | IDENTICAL |

The baseline and branch replays of owner1 are identical to each other over all 3,937 lines both wrote (past the split
too). Shots at fixed steps (owner1 every 200 to 3800, owner2 every 250 to 6750 per level, 55): every gameplay shot is
byte-identical between the builds; the shots that differ are cutscenes (letterbox, subtitles), and the same steps differ
between two runs of v0.2.0 itself (owner1: 1200-3600 in every pair base/base, new/new, base/new; 200-1000 and 3800
identical in every pair): a cutscene's camera and animations (Harry's face, a fade from black) are drawn at a
host-timed point of the step, not from this change. ctest 28/28, lifter tests 670/670, Python 146 OK (6 skipped),
installer 136, `tests/shared_neutral.sh` ok.

**Review** (Codex gpt-6.2-sol, high, read-only; asked for CoS-only interactions): no regression in the default path.
Its points: the clear-latch switch (above, diagnostic only), the KeTickCount wrap (fixed above), and a possible overlap
of the GPU DPC wait (up to 500 ms) with Skip Cutscenes' 200 ms draw switch under heavy load (not seen in any log;
rec-ffskip identical; left as is).

## 3s. Stutter fixes from the HP1 port (2026-12-21, 0.2.1)

**Taken:** hp1-xbox-port main 3442544 (its PORTING 3s), the 10 code commits on fc3c90a; every file they touch was
identical to HP1 fc3c90a here, so they apply as they are: the OHCI ISR's DPC runs when the ISR returns
(`xbox_DpcQueueKick`); the OHCI thread makes a pass at once when the driver fills the control or bulk list or
acknowledges a done list, retries a held-back interrupt after 1 ms, and owes the periodic list per tick; the
NtSetEvent hand-off waits for the event's satisfied-wait count (`w32_event_wakes`), taken inside SetEvent; thread
cancellation is turned off only around the guest lock's wait; the dispatcher's summary clock is read every 256th call;
`RECOMP_HITCH_PROF=<file>` (dev, off) and `tools/hitch_report.py`. The lifter is unchanged: the re-lift is
byte-identical to 3r's.

**Proof:** ctest 28/28, lifter tests 670/670, Python 148 OK (6 skipped; `test_hitch_report` new),
`tests/shared_neutral.sh` ok. owner2 IDENTICAL (13,993 ticks; five runs of this build); owner1 identical up to tick 3856
and differs at 3857 as v0.2.0 does, identical to v0.2.0's replay over all 3,937 lines both wrote.

**Frame times** (game lock held, `RECOMP_FRAME_CSV`, the first 300 flips left out, M1 Pro):

| Recording, runs alternated | v0.2.0 | branch |
|---|---|---|
| rec3, 14,227 ticks of play (Burrow), 2 + 2 | frames over 33.4 ms 16, 15; of 100 ms or more 5, 5; p95 / p99 / p99.9 17.6 / 18.0 / 33.4 ms | 12, 12; 5, 4; 16.9 / 17.9 / 33.3 ms |
| owner2, 13,993 ticks, Skip Cutscenes on, 2 + 3 | of 50 ms or more 258, 255; of 100 ms or more 140, 130 | 259, 258, 256; 142, 142, 138 |

Every run identical to its recording. Time in frames of 50 ms or more: rec3 1.5 s in all four (the level load); the game
thread 13.7-14.0% of a core in both builds (HP1 went from 14 to 10%; not here). CoS had no stutter of HP1's size to
remove in these recordings: the gain is a slightly shorter tail (p95 -0.7 ms, a quarter fewer frames over 33.4 ms).

owner2 shows nothing either way: its long frames are Skip Cutscenes' hidden passes (the hitch profile's game thread
waits in `hpcos_cuts_pass_end` and the front end's `SleepEx`), which are long by design. CoS has no rumble wait like
HP1's 0x167A00 in these recordings.

**Seen once, v0.2.0, not this change:** one of the v0.2.0 replays of owner2 (`RECOMP_FPS_LOG=1`) crashed 14 s in, in
the front end before the first level: a guest pointer 0xC5982190 read in sub_00039970 on the game thread (main
loop sub_0010E624 > sub_000130F0 > ... ; the EA music stream `strlndlb.mpf` was being opened just before). In 7
other v0.2.0 runs and 21 branch runs it did not happen. Cause not found.

## 3t. Guest registers in one thread-local block, from the HP1 port (2026-12-21, 0.2.1)

**Taken:** hp1-xbox-port main (its PORTING 3t), the code commits 1abacd5, 8902b9c, 7cabae0, applied as they are
(`git am`; engine/ was identical to HP1 3442544). The lifted code's registers (g_eax .. g_edi, ebp, x87 stack and status,
DF, the flags handed across a call, xmm0-7, mm0-7, the fs base) were about 40 separate `__thread` variables, each reached
on macOS through its own `_tlv_get_addr` call. They are now fields of one `RecompCpu` per thread
(`engine/xboxrecomp/templates/runtime/recomp_cpu.h`), the old names macros for its fields; a lifted function that keeps
registers in C locals `#undef`s the names after `RECOMP_PREEMPT();` and defines them back before its closing brace.
`tools/build_release.sh` lifts again when the lift's `recomp_types.h` / `recomp_cpu.h` are not the engine's.
`games/hpcos` declares none of the names (no `extern RECOMP_TLS ... g_*`; its only thread-local is the file cache's own).

Also taken, so engine/ stays equal to HP1 main: 99a8132 (step-lock helpers for a title's loading screens; CoS does not
call them), 332205b (the NtSetEvent hand-off's counts hold a reference on the event), bf8186a (the semaphore span check
caps the tiled window at the size the view is mapped), 8afd526 (a signed cube texture records its signed channels).

**Found here (Codex review) and fixed:** a lift stopped half way (after the new headers, before the C chunks) passed
the re-lift check, and its old chunks would not compile against the new headers. `engine/tools/regen.sh` now removes
`recomp_dispatch.c`, the lifter's last file, before it lifts, so an unfinished lift is lifted again. A relative
`GAME_XBE` failed in `regen.sh` (it runs from the toolkit's folder); `build_release.sh` makes it absolute. Checked: with
the dispatch file removed and a relative `GAME_XBE`, `build_release.sh` lifted again; lift and binary byte-identical.

**Lift:** a fresh lift is byte-identical to main's fresh lift (75710b1, same day) once the 66,104 added `#undef` /
`#define g_*` lines are taken out, apart from the copied `recomp_types.h` and the new `recomp_cpu.h`. Audits as before:
stubcheck 3 stubs, 0 real code; the same `if (_flags` sites. `blr` in the binary 43,087 -> 8,235, binary 10.7 -> 9.0 MB.

**Tests:** lifter 670 -> 674, ctest 28/28, Python 148 OK (6 skipped), `tests/shared_neutral.sh` ok,
`tools/publish_check.sh` PASS.

**Replays** (throwaway HOME, `RECOMP_NO_DIALOG=1`, `cp -c` copies of the recordings; the final branch build unless
marked "first build", which lacked only the four commits above):

| Recording | main 75710b1 | branch |
|---|---|---|
| rec3 at 1x (`HPCOS_SCALE=100`, 14,227 ticks) | IDENTICAL (2 runs + 3 timing runs) | IDENTICAL (1 + first build 1 + 3 timing runs) |
| rec-ffskip (10,014, Skip Cutscenes) | IDENTICAL (2) | IDENTICAL (1 + first build 1) |
| owner1 (221,794, Skip Cutscenes) | identical up to tick 3856, differs at 3857 (2) | the same, same values (1 + first build 1); identical to main's replay over all 3,923 lines both wrote |
| owner2 (13,993, 3 level starts) | IDENTICAL once; 3 runs split at line 5870 (second level, tick 5097, `eu` only) | IDENTICAL (1 + first build 1); first build split the same way twice |

owner2 splits only under load and in both builds: every split run (main 3, first build 2) was started while other
sessions ran three or four games on the same Mac (load 10-16), and all split at the same line with the same value; the
split runs of main and the branch are identical to each other past it. The quiet runs were identical. So a host-timed
path still reaches the game state in that level with Skip Cutscenes on (pre-existing, not this change; cause not
looked for; HP1 found one of this kind in a loading screen inside a level, its PORTING 3u).

**Shots** (`HPCOS_SHOT_STEPS`, FPS counter corner left out, pixel compare): rec3 every 500 steps: 27 of 28 identical;
rec-ffskip every 500: 14 of 20, owner1 every 200 to 3800: 4-7 of 16-19, owner2 every 250 per level: 23-25 of 55. Every
differing shot is a letterboxed cutscene frame, and every one that main reached twice differs between two main runs as
well, except two. owner1 400 differs in 961 pixels between the two branch runs too (run-to-run). The same moment of
the Burrow's opening cutscene (rec3 2500, owner2 s2 2750) shows the camera a little further on in both branch runs of
each recording, identical between the branch runs. The step log (game state) is identical
there; the branch passes 4 more front-end frames before the first level (829 against 825 at the level start, constant
after it), and a cutscene's camera is drawn at a host-timed point of the step (3r). Not proven further.

**Frame times** (game lock held, rec3 at 1x, `RECOMP_FRAME_CSV`, all flips including the boot, M1 Pro, main and the
branch alternated, every run identical):

| | main 75710b1 (2 runs) | branch (2 runs) |
|---|---|---|
| frames over 33.4 ms | 16, 14 | 14, 13 |
| frames of 50 ms or more / 100 ms or more | 8, 8 / 7, 7 | 6, 7 / 6, 7 |
| time in frames of 50 ms or more | 2.9, 2.8 s | 2.8, 2.8 s |
| boot frames (flips 51-55) | 783 + 502, 783 + 501 ms | 784 + 502, 783 + 518 ms |
| level start (the load) | 950, 917 ms | 933, 933 ms |
| p95 / p99 / p99.9 | 16.9 / 17.8-17.9 / 33.4-33.5 ms | 16.9 / 17.9 / 33.3-33.4 ms |
| seconds with fewer than 24 world steps | 0 of 237 | 0 of 236-237 |
| game thread, % of a core | 9.6, 9.4 | 7.3, 7.4 |

One more run each with `RECOMP_HITCH_PROF` (not in the table): in the game thread's busy samples of the frames of 100 ms
or more, `_tlv_get_addr` 233 of 457 on main (51%; 102 from lifted code), 153 of 465 on the branch (33%; 19 from lifted
code, the rest the runtime's own thread-locals on the kernel-call path: `GetCurrentThreadId`, `kernel_thunk_dispatch`,
the kernel depth, the IRQL, the guest lock).

What changed for the player: the game thread needs about a quarter less CPU; the frame times are the same. CoS has no
boot wait like HP1's 600 ms frame: its long boot frames (783 and 500 ms) and the level-start load (about 930 ms) are
waits (the game thread sleeps in `KeDelayExecutionThread` during the load), not register access.

**Review** (Codex gpt-6.2-sol, high, read-only): no register-macro collisions in the game's code, the hooks' wrappers
correct, every new thread starts with the block's initial values. Its two build findings are fixed above. It also
noted a pre-existing path: a guest worker thread that cannot get a TIB of its own runs on the main thread's (an
allocation failure; not seen; left as is).

Not done: the runtime's own thread-locals on the kernel-call path; the 4x and 8x settings (only 1x was timed). Not
built here: the Windows-only kernel tests and the conformance harness the HP1 commits touch.

## 3u. A replay that left its recording only on a busy Mac: the APU's wall clock (2026-12-21, 0.2.1)

**Symptom.** owner2 (13,993 ticks, 3 level starts) replayed identically on a quiet Mac, but every replay started while
other sessions ran three or four games (load 10-16) split at step-log line 5870 (level 26, tick 5097), only the
Eurocom pair (`eu`) differing, with the same values each time (3t). Not the build: v0.2.0 split the same way.

**Reproduced on purpose.** `yes` x12 (load 15) and two other replays plus `yes` x8 (load 25-45) did not split it on
main: CPU load alone does not slow the game enough. A host stall does, every time: `HPCOS_STALL=5070:500` (500 ms after
tick 5070 of each level) on main: DIFFER at tick 5098 of level 26, `eu` only; `HPCOS_STALL=5080:300` on main under
the other sessions' load (12-22): DIFFER at tick 271 of level 26 (camera mode 7 against 0).

**Found** with a new research switch, `HPCOS_RAND_TRACE=<file>` (devtools.c: every draw of the pair with the world
step, the return address, the thread and the value). The quiet replay and the stalled one drew the same sequence up to
world step 5386, where the stalled one drew four more times from 0x4165C: the sound emitters' update 0x415A0, which
polls its sound's end (0x1D230 -> the sound library 0x116F30) and then draws the next sound from the pair (the same
path Skip Cutscenes had to tie to its passes, 3o). All draws came from the game thread. The APU runs on the wall
clock; the step lock paces the passes to 59.94 Hz but a pass that comes late (a stall, a busy host) is not caught up,
so after it the APU is that far ahead of the passes and a sound ends some passes earlier. On a quiet Mac the passes
keep up with the wall clock and the sound ends on the same pass as in the recording.

Nothing of HP1's kind (its PORTING 3u: a loading screen presenting and reading the pad from another thread) is in this
game: Swap 0x134D70 has three callers (the main loop 0x13272, the fatal-error loop 0x16F0F, the movie player 0x18CE3)
and the pad poll 0x193E0 two (the main loop, the movie player); the loading screen (its noise textures, 0x1B7B0) is
drawn by main-loop passes.

**Fix (proof runs only):** `HPCOS_APU_LOCK`, on by default with the load sync (so with `HPCOS_SEED`, in every
`tools/record_play.sh` run), `=0` off. From the first level start to the end of the run the APU's clock is the game's,
as in the skip (`mcpx_apu_ff_*`): each main-loop pass's end, shown or hidden, moves it on 1/59.94 s and waits until the
APU has produced it (guest lock released, 1 s at most; no wait while the game thread holds a guest lock). A sound then
lasts as many passes whatever the host does. Skip Cutscenes leaves the clock to the lock while it is on. A movie (the
player 0x18D40) presents through the video overlay, not Swap, and its decoder waits for its sound, so the lock is off
while one plays (no movie plays after a level start in this game's normal path; review finding). The log says
`[sync] the APU on the game's presents from world step N`. Normal play is unchanged (the lock never starts without the
load sync); in proof runs the sound slows down with the game when the host is late.

**World steps of proof runs: unchanged** for every recording tried (they were made at full speed, where wall clock and
passes agree); `HPCOS_APU_LOCK=0` gives the old behaviour for a recording made on a busy Mac, if one ever needs it.

**Proof** (`tools/record_play.sh --replay`, `cp -c` copies of the recordings, the branch build; load averages are the
Mac's, other sessions ran games at the same time for most of it):

| Run | main 9226934 (or main + the trace switch) | branch (b484f27, then 3a1c2c6 with the movie change) |
|---|---|---|
| owner2, `HPCOS_STALL=5070:500` | DIFFER at tick 5098 of level 26 (`eu` only) | IDENTICAL (1 + 1; load 26-31) |
| owner2, `HPCOS_STALL=5080:300` | DIFFER at tick 271 of level 26 (camera mode; load 12-22) | IDENTICAL (load 20-27) |
| owner2, no stall | IDENTICAL (load 5-7; and with `yes` x12, load 15) | IDENTICAL (2 + 2; load 7-21) |
| owner2, two rec3 replays at 4x and `yes` x8 beside it | IDENTICAL (load 12-29: this load did not split main) | IDENTICAL (2 + 2; load 12-45) |
| rec3 at 1x (`HPCOS_SCALE=100`, 14,227 ticks) | | IDENTICAL |
| rec-ffskip (10,014 ticks, Skip Cutscenes) | | IDENTICAL |
| owner1 (221,794 ticks) | differs at tick 3857 | differs at tick 3857, the same values (5 runs: Screen x2, 4:3, `HPCOS_SEED_PASSES` 880 and 2000) |

ctest 28 of 28 (`test_hpcos_logic` with `hpcos_apu_lock_on`), lifter tests 674, repo Python OK (6 skipped),
`tests/shared_neutral.sh` ok, `tools/publish_check.sh` PASS.

**owner1** (221,794 ticks, the owner's first play test, build ee2a56c) still differs at tick 3857 with the same values
on this build, at Picture 4:3 too (no wide view, so not the Hor+ take-back of 3n), so this is another cause. The trace:
the replay draws three times from 0xC01DA (0xC0140, an entity's render callback that spawns from a pool, 0x1E060, and
then draws) before the step line of tick 3857, the recording had drawn once more by then. The pass counters are not it either (`HPCOS_SEED_PASSES=880` and `=2000`: the same
split). owner1 is identical up to tick 3856; its cause is still not found (its recording build did not log the pass
counters or the sound states, so the live run cannot be compared further).

**Review** (Codex gpt-6.2-sol, high, read-only): the movie hang (fixed above) and the skip's guest-lock pass that did
not move the lock's clock (fixed). Left as they are: guest audio work (the DirectSound interrupt, voice-list edits from
other guest threads) runs while the APU produces the pass's blocks, and the last block's interrupt may still be pending
when the pass goes on, so a sound's end is tied to the passes by the produced blocks, not proven for every interrupt;
a start that times out (100 ms) still turns the lock on (logged). No issue found in the guest-lock hand-off or in
Skip Cutscenes' ownership of the clock.

## 3v. Overlay from the HP1 port: the pointer, the first-run scale, tier names (2026-12-21, 0.2.1)

**Taken:** hp1-xbox-port main's overlay polish (its PORTING 3v): 2e9010b (pointer) and 9926b80 (tier names) as they
are (`git am`; overlay/ and the Mac host were identical to HP1's before them); 62f3d3a and 86384b7 (first-run step,
smooth-60 cap) adapted, because CoS has its own ten steps (1x, 1.5x, 2x, 2.5x, 3x, 4x ... 8x) and HP1 eight whole ones.

**The mouse pointer stayed visible over the game.** Same cause as in HP1: SDL2 hides the pointer with cursor rects,
which AppKit applies only on a mouse event, so a still mouse stayed in the picture after the start or full screen.
The SDL adapter now tells the host (`overlay_host_cursor`), which hides it at once (`NSCursor
setHiddenUntilMouseMoves:`) at the first tick, on each close of the menu and after focus or size changes.
Proof on this game (16" MacBook Pro, `screencapture -C`, the pointer placed before the start and left still, mouse
events posted with CGEvent): **before** (main 9226934, full screen) the pointer shows over the title at 10 s; **after**,
full screen: hidden over the game at 10 and 18 s, shown with the menu open (still mouse and after a move), hidden after
closing (still), after a move over the game and after a second close. In a window (the app active): hidden at 10 s,
shown with the menu, hidden after closing. A window of an app that is not active keeps the pointer (macOS lets only the
active app hide it; a game started from Finder is active). `sdl2_key_test` (ctest) checks the calls.

**Resolution Scale started at 2x on every Mac; its help was a copy.** `options.cpp` had its own best-step loop over the
ten steps. The shared `resolution_scale.cpp` now has step-list versions (steps in percent: `scale_name`,
`scale_choice_label_pct`, `scale_step_text_pct`, `default_scale_step`, `scale_help_steps`); the whole-step functions
HP1 uses are these over 1x..max (`resolution_scale_test` checks that they give the same text). CoS's row uses them:
each choice names its size and tier ("1.5x  960×720  HD", "4x  2560×1920  2K"), the help the chosen step's tier and the
best step for the display ("This is the best step for this display" when chosen), and `overlay_game_rows()` sets the
row's default to the display's best step for the default Picture (Screen), at most `GAME_SCALE_SMOOTH_MAX` (game.cmake),
2x when the display is unknown. The host reads the display before the settings load; a saved `HPCOS_SCALE` wins; 0.1.x
values still at their 0.1 default are not migrated, so they get the best step too.

**CoS's cap is 7x.** Measured as in HP1 (settings-audit section 6): the owner2 replay (the owner's session, recorded
at 8x with Bloom, FXAA, 16x, Gamma Modern, Picture Screen; in a window) at one step at a time under the game lock at
normal load, `RECOMP_FRAME_CSV`, and a sampler of the step log's length on the same clock, so frames map to world
ticks. The busiest room is ticks 4,500-6,000 (the second level): 3x-7x held 60 fps there in every run (p99 16.8-17.0
ms, no second under 59 fps); 8x held it in two runs of three and fell to 42 fps in one (p99 33.5 ms, the world slowed to
52 ticks a second). Runs under heavy load (load average 13-42: other agents' builds, games and a `yes` load test) fell
to 35-45 fps at 8x and are left out. On the 16" MacBook Pro the first run is 5x (the display's best step); the cap holds
back only displays that need 8x.

**After review (Codex):** the first-run step is for the default Picture, the one Reset all goes back to (it read the
current Picture); Reset all asks the game for its defaults again (the display may have changed since the start); a
choice wider than its box ("2.5x  1600×1200  Full HD") is drawn smaller instead of cut (shared `value_cell`); the capped
help names a listed step and does not say a display past 8x is "filled"; the table test keeps to its own HOME
(`HPCOS_PLAYER_DIR` unset). A second review: Reset all refreshes the defaults without replacing the row table the
quit-time save may read; a cap below every step names the first step. Left as in HP1: the pointer is hidden at a menu close even when it is outside
the window; the first-run step uses the display AppKit reports before the window opens (with two displays it can be the
other one); in a very small window the longest choice can reach into the row's name.

**Seen, not caused here:** one rec3 replay at 8x (load 5.8 rising to 9.4) left its recording at tick 1601 (camera mode
7 against 0, the engine's random pair different), as owner2 did under load before 3u; four other rec3 replays on the same
build (2x twice, 5x, 8x) and all 13 owner2 timing replays were IDENTICAL. The overlay changes do not touch the game's
logic; the split is for the replay work (3u) to follow (found and fixed in 3y).

**Checked:** ctest 29 of 29 (`game_table`: 5x on 3456×2234, 2.5x on 1920×1080, 2x unknown, a saved `HPCOS_SCALE=150`
kept, Reset all with Picture 16:9 at start gives Screen's 2.5x on 1600×1200, 7x on 7680×4320); the lifter tests; Python tests;
`installer/test.sh`; `tests/shared_neutral.sh`; `tools/publish_check.sh`; rec3 replayed IDENTICAL on the rebased
build (at its own 2x, and at 8x, 5x and 2x in the timing runs); a 75-s smoke at the new default (5x, full screen)
with its frame dumps looked at (the Burrow, its cutscene with subtitles); the Resolution Scale shot in the README.

## 3w. Engine review fixes from the HP1 port (2026-12-21, 0.2.1)

hp1-xbox-port's engine review (its PORTING 3w, range 39ef497..13068b2), moved with `git am -3`. The shared engine was
identical to HP1's 39ef497 before (`diff -r engine`), so every commit applied as it is; after them `engine/` is
byte-identical to HP1's 13068b2.

| HP1 item | Here |
|---|---|
| Lifter: a shift or rotate by CL that masks to 0 keeps the previous setter's flags (d4e139e, 4d11a83) | taken. 0 sites in this lift: the fresh relift's output (`build/gen/hpcos`) is byte-identical to main's, no `WARNING shift zero` line |
| KeTickCount strictly forward, 64-bit samples, a lock that yields (4715e5b, 645c804) | taken; they replace this repo's first version (ba98b4b, the slot compared modulo 2^32) |
| Guest span check: RAM starts at a fixed page (cfa8702) | taken (latent here too: only host threads call it) |
| Wake hand-off ends only on a waiter the set found blocked (49c5d3e) | taken |
| Step lock: a pad row with anything after its fields is refused (3f42751) | taken; the recordings here have no such rows (all replays below read their pad files as before) |
| Hitch profiler limits per flip period (511f17b, fa199c3) | taken |
| Texture decoders 0x3A/0x3B/0x3C, G8B8, R6G5B5 (b1502e6, 3dad5d5) | taken. Not seen in this game so far (no ripple-map format in the scripted runs; nothing changed in the shots of the smoke run) |
| A note for signed channels read unsigned (a9b5d0b) | taken; no such line in any run below |
| #DE logged, not delivered | as HP1 (no change); no `[DIV]` line in any run below |

## 3x. Shared overlay and installer fixes from the HP1 port (2026-12-21, 0.2.1)

hp1-xbox-port's UX fixes (its PORTING 3x, range 13068b2..f35becf), moved with `git am -3 --exclude='games/*'`; the game
side written here. After them `overlay/`, `installer/`, `engine/src/apple/` and the shared tests are HP1's f35becf
except the two points below.

- **settings.ini stores only what the player chose** and what differs from the row's default (f97a7ed, 74210e3,
  af9a10c). In this game too the first-run Resolution Scale was frozen: a quit wrote every row, so the display's best
  step was stored as a choice and a later display or default never reached it. The table test now checks that a
  quit with nothing changed stores no `HPCOS_SCALE` line and that the next start on a 1080p display takes 2.5x. A
  scale chosen in the menu is stored; put back to its default it is removed (`overlay_core_test`).
- **The scale labels show the width drawn** (`render_width`, e788785). This game keeps Square Pixels on (no row), so at
  16:9 the 640 columns become 853 a step: the 3x choice now reads "3x  2560×1440  2K" at 16:9 (it said 1920×1440) and
  "1.5x  960×720  HD" at 4:3. `options.cpp` passes the Picture's shape and `nv2a_vk_square`; the table test checks
  both switch states. The first-run step stays the default Picture's (Screen), as decided in 3v.
- **One step-list version** (f90e3be): this repo had FlatOut's step-list functions from 3v (09ce51c), HP1 took them
  from the same source with `smooth_fps`. The merged `resolution_scale.cpp` is HP1's plus this repo's review fix (a
  cap below every step names the first step; its test kept). HP1's whole-step functions and tests pass unchanged on
  it, and so do this game's.
- **Left (review, Codex):** with two displays of different shapes and Picture Screen, the labels follow the window's
  display while the renderer keeps the shape of the main display it read at the start (`picture_aspect` in
  `mac_main.c` reads display 0); the label can then name another width than the one drawn. Shared host behaviour
  (HP1 and FlatOut read it the same way); one display is unaffected.
- **Pointer** (5e114a7): hidden only while it is over the game's picture (the key window's content), not over the
  menu bar or another window.
- **Installer** (a5017ec, 6f8612e, af9a10c): no Stop in Finish (greyed, the session refuses, a SIGKILL already armed is
  called off), a run that ended with every step done is done even after a Stop, a record that cannot be written
  after a rebuild keeps the files and says so. **install_steps.sh** (5983904): the Disc step and Finish refuse while
  the game runs from the app being replaced; the App step waits for it (`PORT_GAME_WAIT`). **migrate_settings**
  (3ee53ae): a write that fails after the backup is retried by the next install, then done once (test, this game's
  key).

## 3y. The last replay split under load: loads that finished on host time (2026-12-21, 0.2.1)

**Symptom.** After the APU lock (3u) one rec3 replay at 8x on a busy Mac (load 6-9) left its recording at tick 1601:
camera mode 7 against 0 and the Eurocom pair different (3v). Tick 1601 is the first step of the Burrow's second
cutscene: the replay started it a step late.

**Reproduced on purpose:** a slow disk, `HPCOS_FC_DELAY_US=20000` (the file cache's worker waits 20 ms a request),
splits rec3 at tick 1601 every time, with the same fields as the loaded 8x replay (camera mode 0 against 7). The
pair trace (`HPCOS_RAND_TRACE`) of a quiet replay and the slow one agree to world step 1600, where the quiet one draws
from the cutscene's spawns (0xC0202) and the slow one not yet. Pass counters are not it (`HPCOS_SEED_PASSES=5140`, the
slow run's value: IDENTICAL).

**Found** with `HPCOS_FC_TRACE=2` (every file-cache call with its world step), quiet against slow. Two things the load
sync (3m, the status poll 0x1129D0) did not cover, both on the cutscene's way in:
- The stream reader's poll 0x1138B0 (from 0x16641; 0 while its 8 KB chunks are still read on the worker). Quiet: a
  stream polled in the level is done at its second poll, the next step (all seven in rec3: ticks 1027, 1283, ... 1593).
  On a slow disk it is done steps later.
- The boot loader's state machine (the cutscene's files, state [0x1BE8C8]): each state hooks a callback (0x163E0 ...
  0x164C0) that the worker calls when the read is done, and the next state starts from it. Quiet: the callback is
  called inside the hook, in the same pass (ticks 1593, 1594, 1595, 1597, 1598, ...). Slow: the hook at 1593, its
  callback at 1596, every later state three steps late, so the cutscene's first step moved from 1601 to 1604.

**Fix (proof runs only, with the load sync, so with `HPCOS_SEED`; `HPCOS_SYNC_LOADS=0` off):** each answers as a
quiet run does. The stream poll (`hpcos_stream_poll_sync` in `hpcos_logic.h`, `filecache.c` `hpcos_stream_sync`):
a stream's first poll says "not done" (at full speed it always is: its first chunk was just queued), a poll from the
next world step on waits for the read, and the other polls of the first poll's step keep the game's answer (a level
load polls in a loop without world steps; before the first level start every poll is the game's). After a loader
hooks one of its callbacks, the game thread waits until that request's callback has run (`hpcos_fc_loader_sync`; the
open requests by handle, `HpcosLoaderSet`, so a late callback of an earlier request cannot end the wait). Both wait
as the status poll does: 1 ms steps with the guest lock released, 1.5 s at most (logged), never while the game thread
holds a guest lock. Normal play is unchanged (the waits need the load sync, which needs `HPCOS_SEED`); the poll's
answer is the game's there. **Review** (Codex gpt-6.2-sol, high, read-only): the first version (e3bc66f) waited
only after a poll that said 0, so a stream already done at its first poll would be seen a step early, and it counted
loader callbacks, so a late callback of an earlier request could end a later wait: both fixed (60074b6, a second
review found nothing more).

**Proof** (`tools/record_play.sh --replay`, `cp -c` copies of the recordings, this branch; load averages are the
Mac's, other sessions ran games and builds at the same time):

| Run | before the fix (this branch at 1d97b01) | after (60074b6) |
|---|---|---|
| rec3, `HPCOS_FC_DELAY_US=20000` | DIFFER at tick 1601 (camera mode 0 against 7), 2 of 2; with only the stream poll synced (a first try) still 2 of 2 | IDENTICAL, 14,227 ticks, 2 of 2 (e3bc66f and 60074b6; `RECOMP_SMOKE_SECONDS` raised: the slow disk makes the run longer than rec3's own 270 s) |
| rec3 quiet (2x, its own scale) | IDENTICAL (2 runs, load 6-10; one with the pass counters set to 5,140) | IDENTICAL, 14,227 ticks (load 13-19) |
| rec3 at 8x, `yes` x10 beside it | | IDENTICAL 3 of 3 (load 8-34; other sessions ran their own `yes` loads and games too), and 3 of 3 on the first version of the fix (e3bc66f, load 10-39). Before: 1 split in 5 such replays on 0.2.1 main (3v); not retried before the fix, the slow disk above is the reproducible case |
| owner2 (13,993 ticks) | | IDENTICAL, 13,993 ticks over 3 level starts (load 16-19; also on e3bc66f) |
| rec-ffskip (10,014 ticks, Skip Cutscenes) | | IDENTICAL, 10,014 ticks (load 16-19; also on e3bc66f) |
| owner1 (221,794 ticks) | identical up to tick 3856 | identical up to tick 3856, then the same split as before (tick 3857, the Eurocom pair only) |

**owner1 is still not found.** Identical up to tick 3856 on this build, also with Skip Cutscenes off in the replay
(the same values: the current skip is identical to no skip), with the recording's pass counters (2,893), and on the
recording's own build ee2a56c (rebuilt 2026-12-21: the same split, the same values). Its file-cache trace near 3857
has only the music streamer's reads (0x12F902, on the EA timer), no stream poll and no loader state. Ruled out so far
(3o, 3u, here): the APU clock, the wide view, the pass counters, Resolution Scale, the stall points, the loads and
streams, the build. Left: the live session itself. It was recorded with the first Skip Cutscenes (before 47a5f74 and
ff40a87, 3o), one fast-forward from step 1034 to 3726, whose hidden passes and sound blocks ran on the wall clock;
3o's trace says a sound of the entity callback 0xC0140 ended about two steps earlier in the recording. The recording build splits the same way on a quieter Mac (load 6-13) as under load, so it is not this replay's host timing either; owner1 stays a recording to compare up to tick 3856 only.

**Checked (whole branch, 60074b6 + docs):** ctest 29 of 29 (`game_table`: the labels at 4:3 and 16:9 with and
without Square Pixels, an untouched scale not stored; `test_hpcos_logic`: the stream and loader sync tables); the
lifter tests (679 passed); Python tests (158, 6 skipped); `installer/test.sh` (143 tests); `tests/shared_neutral.sh`;
`tools/switchaudit.py` (2 short tables, both in alias copies, as before); stubcheck 0 real stubs; a 75-s smoke with its
frame dumps looked at (the Burrow yard, the house through the trees, the cutscene with "Beds empty! No note! Car
gone!"). DMG 0.2.1 (`tools/make_dmg.sh`, `tests/dmg_no_game_code.sh` PASS: 349 files against 2,821 disc files).
**Fresh install** (headless, throwaway HOME; the DMG of 68da154 and again the final one of 5dac787): done; two starts of the installed app with nothing changed, both at 5x
on the 16" MacBook Pro's display, leave settings.ini with only its title line. **Upgrade from the released 0.2.0**
(its own DMG and installer, a 0.2.0 run with Gamma Modern and 4x set, the owner1 session's saves put in, 319 files):
Rebuild refused while the 0.2.0 game ran ("Quit Harry Potter Chamber of Secrets first (it is running), then press Try
again.", the app untouched); after it quit, install exits 2 (already installed) and Rebuild is done; every save file
identical, settings.ini untouched by the rebuild; the 0.2.1 app then renders at 4x, and its quit leaves only the
changed rows (`RECOMP_FULLSCREEN=0`, `HPCOS_SCALE=400`, `RECOMP_GAMMA=modern`; 0.2.0 had written every row). A
0.2.0 file whose scale was frozen at a step that is not this display's best stays a choice: 0.2.0 cannot tell.
`tools/publish_check.sh` PASS.

## 4. Port features (0.2.0)

- **Settings menu:** the porting kit's overlay; rows and their proof in `docs/settings-audit.md`.
- **Picture:** 4:3, 16:9, Screen (default; Hor+ inside the render call only, 3n).
- **Skip Logo Movies** (off by default) and **Skip Cutscenes** (off by default; 3o: about 4x, the game unchanged).
- **Controller:** the kit's pad code through the game's own XInput (LB = White, RB = Black, the learned stick range).
- **Step lock** at 59.94 Hz (3m), the game's own pause from the menu, Exit Game.

## 5. A self-contained repository and the installer (0.2.0)

The kit's SwiftUI installer (`installer/`, `installer/installer.json`): the disc check by section digests
(`games/hpcos/game.json`), `copy_rest` (this disc keeps about 1,000 loose files at its root), the build on the player's
Mac, Stop / Rebuild / Remove, and the upgrade from a 0.1.x folder (legacy marker `game/default.xbe`; saves moved from
`game/UDATA` and `game/TDATA` to `saves/xboxrecomp/`; only the settings the player changed from the 0.1 defaults
carried, `mac/migrate_settings.py`). Headless proof from the DMG: clean install, Stop, Remove, and the upgrade of a
0.1.3 install with a save written by the 0.1.3 app, which Continue then lists and loads.

## Tools

Dev scripts: `tools/stubcheck.py` (is any empty stub real code; `tools/relift.sh` runs it), `tools/switchaudit.py`
(switches with fewer arms than their table), `tools/ptrscan.py` (code addresses held in data), `tools/seedcheck.py`
(is every seed an instruction start), `tools/sigmatch.py` and `tools/immscan.py` (find code by bytes and immediates),
`tools/difftest.py` (run the original x86 of one call in Unicorn and compare with the lifted result),
`tools/record_play.sh` (record and replay a session, compared live), `tools/smoke.sh` (boot gate with frame dumps).

Debug switches added for this game:

| Switch | What |
|---|---|
| `RECOMP_IRQ_LOG` | interrupts |
| `HPCOS_TRAP_LOG` | the chip's traps and callbacks |
| `RECOMP_EVT_TRACE` | kernel events |
| `HPCOS_FC_TRACE=1\|2` | the file cache by world step (2: its polls too) |
| `RECOMP_VS_DUMP=<dir>` | vertex programs |
| `RECOMP_DL_CONST=1\|2` | transform constants in the command lists |
| `RECOMP_MTL_NODEPTH`, `RECOMP_MTL_NOATEST` | depth and alpha test off, to find what hides a draw |
| `RECOMP_SPLIT_WHO` | what splits a render pass |
| `RECOMP_VPOFF_LOG` | viewport offset writes |
| `HPCOS_WARP=<level>[:start]` | load a level 3 s into play, as the pause menu's debug level selector does (the level numbers are HP-COS's trainer's) |
| `HPCOS_SAVE_NOW=<secs>` | ask for a save once, as a SAVE GAME scroll does |
| `HPCOS_POS_LOG=1`, `HPCOS_TP="x,z;..."` | Harry's position twice a second / teleport him, one place per 1.5 s, the first 20 s after a warp |
| `HPCOS_DIFF_DIR=<dir>`, `HPCOS_DIFF_AT="n,..."` | differential-test dumps around Harry's update `0x53710` (`tools/difftest.py` is not in this tree yet: only the dumps exist) |
| `HPCOS_PEEK="addr:f\|x\|d,..."`, `HPCOS_MEMSNAP=<dir>` | guest words every 60 passes / `.data` snapshots every 120 passes |

The dev tools (`HPCOS_WARP`, `SAVE_NOW`, `POS_LOG`, `TP`, `DIFF_*`, `PEEK`, `MEMSNAP`) are in `games/hpcos/devtools.c`, all off
unless set. The old tree's `HPCOS_PAUSE_OPTS` was not carried.
Level numbers (table at `0x1E3DE8`, checked by warp 2026-12-20): 0 The Burrow, 4 Borgin & Burkes, 5 Diagon Alley, 7 Mulpeppers,
8 Leaky Cauldron (start 0 and 1 both put Harry at -14.35 0.46 -5.41, in its front hall), 12 Whomping Willow, 30 Gryffindor Common
Room. No level of its own for the cellar was found in the table (it is likely a part of 8).
| `HPCOS_STEPLOCK=0` | step lock off (flips not paced to 59.94 Hz) (3m) |
| `HPCOS_STEP_LOG=<file>` | a line of state per world step (3m) |
| `HPCOS_PAD_RECORD=<file>`, `HPCOS_PAD_REPLAY=<file>` | pad 1 recorded / replayed read by read (3m; `tools/record_play.sh`) |
| `HPCOS_PAD_STEPS=<step>:<buttons>:<steps>,...`, `HPCOS_PAD_FROM=<n>` | scripted pad by world step; from the n-th level start |
| `HPCOS_SEED=<hex>` | both generators seeded at the level init; turns on `HPCOS_SYNC_LOADS` |
| `HPCOS_SYNC_LOADS=0\|1` | the game thread's read polls wait for their reads (3m), the stream poll and the loaders' callbacks answer as in a quiet run (3y) |
| `HPCOS_APU_LOCK=0\|1` | the APU's clock on the game's passes from the first level start (on with the load sync) (3u) |
| `HPCOS_RAND_TRACE=<file>` | every draw of the Eurocom pair: world step, caller, thread, value (3u) |
| `HPCOS_STALL=<step>:<ms>`, `HPCOS_SHOT_STEPS=<s,...>` + `HPCOS_SHOT_DIR` | a host stall / pictures at world steps |
| `HPCOS_PROBE_FLIP=1` | present intervals and late flips |
| `HPCOS_REPLAY_AT_WARP=1` | start the replay's clock once the warped level is in play |
| `HPCOS_FF_AUTO=1` | skip every cutscene as it starts |
| `HPCOS_VIEW_LOG=1\|2` | Hor+ counts every 600 passes (2: the 2D runs and their kinds every 600th flush) (3n) |
| `RECOMP_FF_END_VOICES=0` | a skipped cutscene's sounds play on after the skip (3k) |

## Verification (0.2.0, 2026-12-20; the 0.1.x record follows)

- Seeded replays: one 14,227-step recording (the Burrow's opening cuts and play) identical at every setting
  (`docs/settings-audit.md` section 4), under a 700 ms stall, and with Skip Cutscenes at every cut.
- Boots: 50 of 50 under heavy load reached the same frame of the Burrow's opening (0.1.x: about 1 in 30 stalled).
- A 60-minute session in the Burrow: no crash, fewer than 1,024 live handles, no table full, no wild call.
- Installer: headless clean install, Stop, Remove and the upgrade from 0.1.3 from the DMG; DMG 5.7 MB, no game code
  (2,821 disc files checked).
- 0.1.x record: the owner's play tests through the Burrow, Knockturn Alley, Diagon Alley, the Whomping Willow and
  Hogwarts' first day; a 46-minute session with no wild call.

## Not verified, known limits

- **Played on the 0.2.0 build:** the owner's 52-minute session (section 7) up to the flying lesson; later chapters not
  yet. The Leaky Cauldron was passed without a freeze; whether the bean pick-up at its cellar door was in the route is not
  checked frame by frame.
- **Sound effects:** the APU's DSP runs no effect programs (no reverb); engine-wide.
- **PAL disc:** not supported.

## 6. Independent audit (2026-12-20)

A Claude and a Codex reviewer read the tree and a 60-minute log separately; their lists were merged:
- **Lifter:** conditions on a flag nothing sets (`if (_flags`) were left in the lifted C without a warning: about 145
  sites. Most are in alias copies that nothing enters; live ones include the C runtime's asin/acos (a branch on a flag
  set inside the called function) and a timer routine. Fixed in the lifter (section 3p): none left in live code; 23
  in alias entries kept for a possible pointer, each warned and logged if one ever runs.
- **`HPCOS_KEEP_SLOT`** (on by default since 0.1.x) restored the save slot when the game-systems init (0x4ABF0) cleared
  it in play. A read of the code (Codex, 2026-12-20) found that init only in the top-level game init (0x34D00, from
  0x352B0 before the frame loop): no path reaches it in play, and End Day (script opcode 0x66, day advance 0x4D740 to
  0x4ADB0) keeps the slot. The owner's "scroll does nothing" matches the 0.1.x empty stub at 0x4DD30 (the scroll's save
  request, 3d), fixed before. The hook never acted (its logs show only `in play: 0`), so it was removed; the 14,227-step
  replay is identical without it. A scroll after End Day is still on the owner's check list.
- **Screen:** draws that only the wider view adds restore the fields the game's logic reads and the engine's random
  pair; the C runtime's `rand` is only logged. Identical over 14,227 steps in the Burrow; other levels in the play test.
- **NV2A state the renderer ignores** (shade mode, point size, polygon mode, window clip, alpha kill, colour key):
  measured on the Burrow route, all at values that need nothing.
- Kernel shortcuts the game calls (a file-system control stub, `NtClose` always succeeding, timer rounding): low;
  recorded.

## 7. Owner play test (2026-12-20)

Build `ee2a56c`, recorded with `tools/record_play.sh hpcos` (seed 1234), 52 minutes, 221,794 world-step lines. Settings
changed in the menu: Resolution Scale 5x-6x (1x-6x tried in play), Picture Screen, Show FPS, Gamma Modern, Effects Bloom,
Skip Logo Movies, Skip Cutscenes, Vibration. Levels in order (the step log's level word): 51 front end, 0 the Burrow,
4/5/9/8/10/11/7 Diagon Alley and its shops, 12/13/14 the car and the forest, 26-30 Hogwarts up to the Gryffindor common
room and the flying lesson. The owner's verdict: stable picture, no glitches, sound, pad, vibration and scripts work.

Found:
- **Slow motion** at video 21:41-22:31 and 28:51-30:02. The step log's host times put them in Gambol & Japes (level 10:
  25-50 steps/s, in bursts) and Mulpeppers (level 7: exactly 30 steps/s for 11 s and 30 s, Harry standing still in one
  of them, the settings menu open in the other, at Resolution Scale 1x as well). The world is frame-locked (3m), so a
  late pass is slow motion, as on the Xbox. Reproduced by `HPCOS_WARP=7:0` at 1x: 30.0 fps, GPU 8-18 ms per frame for
  603 draws in 3 passes, no staging flushes. A/B: `RECOMP_MTL_WDEPTH=0` gives GPU 3-5 ms and 58-60 fps,
  `RECOMP_MTL_ZCLAMP_PIXEL=0` GPU ~3 ms. That A/B was wrong: it ran beside other games' replays on the
  same GPU. A clean measurement (section 3q) showed GPU 2-5 ms and the pushbuffer thread's per-vertex attribute loop as
  the cost; fixed there: 60 fps in both shops at 1x, 4x and 5x with Bloom.
- **2D at wide pictures:** the TO DO scroll's checkboxes left of the paper; the title menu's dark panel narrower than
  the menu. Fixed (3n): the front end is 4:3 with bars; scroll-menu sprites stay on the scroll.
- **Replay** of the session differs at tick 3857 (the Burrow, after both opening cutscenes were skipped): the pair of
  Eurocom generators differs while Harry and rand() agree. The fast-forward's passes per flip are host-timed; in work
  (Skip Cutscenes must be deterministic before recordings made with it on can be replayed).

## 8. The porting kit's shared code (2026-12-23 and 24, 0.2.2)

`engine/`, `overlay/`, `installer/`, `mac/`, `tools/`, `tests/` and `games/common/` are now a byte-identical copy of the
porting kit's `shared/` (`kit.lock` names the kit commit, `tools/kit_check.py` checks it; 93 files the kit does not have
were removed: unused parts of the vendored toolkit, the NFS Underground 2 bench tools). Of this repo's own content in
shared files only game names differed; the game-neutral kit reads them from `games/hpcos/game.json`. Moved into
`games/hpcos/`: the settings-table checks, the 0.1.x upgrade (`installer/`, run by the shared install script), its
tests, and `tools/difftest.py`.

Changes for this game:
- **Lifter:** 2 functions differ from 0.2.1's lift (`in al, dx` now reads the port); all other lifted code is the same.
- **Enter** is A only (it was A and Start). `games/hpcos/tests/game_table_checks.inc` checks that no key drives two
  buttons. A and Start presses alone both get from the title into the first level.
- **Sound after a skip:** the fast-forward filled the output queue with silence faster than it plays, so all later
  sound came late. `xa2_pause(0)` at the end of the skip empties it. Measured (256-frame units, one real-time run
  through the opening cutscenes): 4-7 before the skip; after it 28-32 without the call, 5-8 with it.
- **Picture:** the shape now travels with its frame (shared). This game's front-end 4:3 switch runs just before the
  step lock's frame end, so it needed no change. Picture changed in play and on the title: 1.547, 4:3 (1.333) and back.

Replays of the owner's recordings, 0.2.1 and this tree, same Mac, every world step compared with the recording:

| Recording | World steps | 0.2.1 | This tree |
|---|---|---|---|
| rec3 (the owner's play) | 14,227 | identical | identical |
| owner2 (three levels, from a save) | 13,993 | identical | identical |
| rec-ffskip (Skip Cutscenes) | 10,014 | identical | identical |

Pictures: the title screen is byte-identical to 0.2.1's. In-level pictures at a given step are not, because the shared
picture tool now takes the frame of that step's Swap, where 0.2.1 took whatever the renderer had in flight: this tree's
picture at step N is byte-identical to 0.2.1's at step N+2 (rec3, steps 596-602, `RECOMP_SHOT_PRESENTED=0`; two runs of
0.2.1 give identical pictures). So the renderer, with its per-draw shader specialisation, draws the same pixels there.

A real 0.2.1 `settings.ini` (written by the released build's menu) and a real save folder (334 files) are byte-identical
after the install script's Finish step, and the new build reads that file.

## Pitfalls (each cost a run)

- **A seed inside an instruction** cuts a function in two; its switch cases become fake functions without their tables. Run
  `tools/seedcheck.py`.
- **The console's timing is a hidden contract.** The file-cache race never showed on the Xbox because the DVD was slow.
- **XDK versions differ** in what the driver writes: XDK 5028 leaves transform constants to the chip. Do not assume a newer XDK's
  behaviour.
- **Sampling a video at 1 fps** hides which part of a scene is slow; use 3 fps around the moment.
- **zsh** reads `$t:shot` as a variable modifier: write `${t}` in generated scripts.
- **Frame dumps at 4x are 11-20 MB each:** dump sparsely and delete them.
- **An empty stub is silent.** The lifter's "not detected" stubs return at once. On a shared exit that another function jumps to,
  the caller's registers and stack come back wrong and the game breaks much later, somewhere else. Run `tools/stubcheck.py`
  after every lift, and repeat after seeding (a seed can split a function).
- **A warp without a start point** (`HPCOS_WARP=30`) can leave Harry outside every room: only objects are drawn. Give one
  (`HPCOS_WARP=30:0`).
- **SDL from two threads.** sdl2-compat's pad list (`SDL_NumJoysticks`) has no lock. Only the thread that pumps SDL's events
  may open, close or enumerate pads; other threads read open ones.

**Final kit (6abe594, 2026-12-24):** the guest heap's order no longer depends on the host scheduler, idle sound voices
take turns, and the movie clock is shared. The three replays above are identical on this build too.

**A movie after a slowdown** (`hpcos_field_status`, `games/common/movie_clock.h`, on D3DDevice_GetDisplayFieldStatus
0x133790; one caller, the XMV library). The library times sound by the real-time clock and pictures by D3D's vblank
count, and our vblank drops late ticks. Measured on the intro `hpengx.xmv` (the own game stopped 12 ms of every 32 ms for
15 s, sound captured 95 s, two runs each): before, the movie was still playing 101 s after its start (normally 73 s)
with 39 gaps in the sound, 71 s together; after, it ends at 73 s with one 0.1 s gap, as a run with no slowdown does.
Proof runs (`HPCOS_SEED`) keep D3D's count.
