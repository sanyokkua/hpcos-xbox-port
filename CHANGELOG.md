# Changelog

## 0.2.2 (2026-12-24)

### Fixes

- Movies no longer run on in slow motion with broken sound after the Mac was busy.
- After Skip Cutscenes the sound is on time again; it came about a tenth of a second late.
- Enter is only the A button now; it also pressed Start and could pause the game. Start is P. Keys you changed stay.
- Changing Picture no longer shows a stretched frame.
- A settings change that could not be saved is tried again when you quit.

### Improvements

- Less work for the graphics chip where smoke, fire or menus cover the screen, most of all at a high Resolution Scale.
- Installer: Rebuild and Remove in a copied install no longer touch the files of the original.
- macOS lists the game under adventure games.

### Technical changes

- The engine, settings menu, installer and tools now come from one shared code base (porting-kit), the same in all Xbox ports.
- The game's code is translated by the newer translator, which follows the Xbox processor more exactly.
- The game's memory is laid out the same way at every start.

Already installed? Open the new installer and choose **Rebuild**: it does not ask for the disc again. Your saves and settings stay.

## 0.2.1 (2026-12-21)

- The mouse pointer no longer stays in the middle of the picture: it is hidden over the game at once (also with a still
  mouse, after the start, full screen, Cmd+Tab and a window size change) and shows only while the settings menu is open
  (from the Sorcerer's Stone port; PORTING 3v).
- Resolution Scale starts at the best step for your display (5x on a 16" MacBook Pro; 2x if the display is unknown),
  at most 7x: the highest step that held 60 fps in every run of the busiest scene of the owner's session on an M1 Pro.
  A saved choice is kept; Reset all goes back to this step.
- Each Resolution Scale choice names its size and tier ("4x  2560×1920  2K"); the help names the best step for the
  display or for smooth 60 fps. A choice too long for its box is drawn smaller instead of cut.
- Engine fixes from the Sorcerer's Stone port (shared code, PORTING 3r):
  - Graphics: textures projected with a divide (PROJECT3D) are now divided like the Xbox does (this fixed the lake
    in the Sorcerer's Stone); bump-environment stages and textures with signed channels are emulated; a graphics
    memory leak (one cached view per texture, never freed) is gone.
  - The recompiler's integer multiply, divide, shift and rotate instructions now behave exactly as on the Xbox in the
    rare forms that were wrong (narrow widths, counts of 32 and up, a divisor in EAX/EDX), without undefined C.
  - Thread-safety and robustness fixes in the kernel, graphics and sound glue (the GPU's busy check, the guest's
    millisecond clock only moves forward, the GPU semaphore write, the sound thread's wake-up, a Mach port leak, the
    pad-replay loader for recordings).
- The guest's millisecond clock no longer stays at 0 for up to a minute when the game starts in the last minute
  before the Mac's 49.7-day clock wrap (found while porting the fixes above).
- Stutter fixes from the Sorcerer's Stone port (PORTING 3s): pad reports and their completion run at once instead
  of at the next tick or vblank, the event hand-off no longer spins, less overhead per kernel call. In this game the
  picture was already smooth in the tested places: slightly fewer late frames (a quarter fewer over 33 ms).
- Faster recompiled code (from the Sorcerer's Stone port, PORTING 3t): the game's CPU registers are kept in one
  block per thread instead of some 40 separate thread variables, so each recompiled function looks them up once
  instead of about eight times. The game thread needs about a quarter less CPU; frame times are unchanged (PORTING 3t).
- Shared fixes from the Sorcerer's Stone port's review: the event hand-off keeps the event alive while it waits, a
  bounds check on the GPU's semaphore, signed cube textures.
- Build: a lift that was stopped half way is lifted again instead of being built, and `GAME_XBE` may be a path
  relative to the repository.
- Test replays (proof runs only) no longer leave their recording when the Mac is busy: the sound chip's clock now
  follows the game's frames there, so a sound ends on the same frame in every run (PORTING 3u). The owner's second
  play-test recording replays identically under load and with a forced 500 ms stall. `HPCOS_APU_LOCK=0` turns it off;
  normal play is unchanged. New research switch: `HPCOS_RAND_TRACE`.
- Resolution Scale keeps following your display until you choose a step: settings.ini now holds only the settings you
  changed (a setting put back to its default is removed), so a new display or a new default reaches untouched
  settings (from the Sorcerer's Stone port; PORTING 3x).
- The scale labels show the real picture width for the Picture shape: at 16:9 the 3x choice reads 2560×1440 (this game
  keeps square pixels, so a wide picture is wider, not stretched).
- In a window, the pointer is hidden only over the game, not over the menu bar or other windows.
- The installer: Stop is greyed out once the last step (Finish) begins, so a Stop can no longer report a rollback after
  the new version is in place; it refuses (or waits for) a running game before it changes the app or moves the
  settings; if only the record of a rebuild cannot be written, the game stays in place and the installer says so.
- More engine fixes from the Sorcerer's Stone port's review (PORTING 3w): the recompiler keeps the flags of a shift
  or rotate by a count of 0 (none in this game), the guest's millisecond clock only moves forward also over long
  gaps, an event's hand-off ends only on a real waiter, a pad-replay row with junk after it is refused, the hitch log
  measures per frame period, more texture formats are decoded (bump maps; not seen in this game so far).
- Test replays (proof runs only) no longer leave their recording on a slow disk or a busy Mac: the stream reader's
  poll and the loaders' callbacks are now seen done on the same frame as in a quiet run (PORTING 3y). The seeded test
  recording replays identically at 8x beside ten busy loops and with a forced 20 ms disk delay. Normal play is unchanged.
- The game plays exactly as on 0.2.0: the owner's recordings and the seeded test recordings replay the same way (the
  owner's first recording still only to tick 3856, as on 0.2.0 and on its own build: PORTING 3y).

## 0.2.0 (2026-12-20)

- Owner play test (2026-12-20): 52 minutes from the Burrow to the flying lesson; new screenshots from it.

- New installer (the one shared by the Sorcerer's Stone and FlatOut ports): drop or pick the disc image, see each step,
  Stop, Rebuild and Remove. Installed 0.1.x? Open it and choose **Rebuild**: your saves move to the new saves folder,
  and only the settings you changed are kept (the old file stays as `settings-0.1.ini`).
- New settings menu: Graphics, Sound, Controls (pad picture, remapping, a controller test), Tweaks, Other; plain help on
  every row; Exit Game.
- The game runs at the Xbox's own 59.94 steps a second whatever the Mac does (step lock).
- Up to 8x resolution, still 60 fps on an M1 Pro (README).
- Fixed slow motion in Mulpeppers' Apothecary (30 steps a second) and Gambol & Japes (25-50): the graphics
  front end did needless work for every vertex. Both now run at 60 at 1x and 4x; the picture and the game are unchanged.
- Skip Logo Movies (off by default) rewritten.
- Removed two 0.1.x changes to the game that no longer had a cause: the save-slot keeper (the game never clears the slot
  in play; the silent scroll was a missing function fixed in 0.1.0) and the crate spawner's clean-up guard (its freeze
  was a missing function too).
- Widescreen: Picture 16:9 and Screen (the new default) show more of the world at the sides, at the game's own height;
  the HUD moves to the screen's edges, menus, the pause, subtitles and movies keep their 4:3 shape; the title and
  Options screens are shown 4:3 with bars (the title's dark fade covered only the middle), and the TO DO list's check
  boxes stay on the paper. Checked to play
  exactly as at 4:3. 4:3 is still there.
- Opening the settings menu in play pauses the game with its own pause menu (not in cutscenes).
- Resolution Scale shows the size each step draws (from the game's 640×480).
- Skip Cutscenes rewritten (now off by default): Start or Back in a cutscene runs it to its end about 4x as fast,
  silent. The game afterwards is exactly as without the skip (checked step by step), and no speech plays on after it.
  It no longer depends on how fast the computer reads the disk: a cutscene in two parts took one step more now and
  then, so a recording made with the skip could stop replaying.
- Lifter: no live branch is left on a flag nothing sets. The C runtime's asin/acos and pow now take their NaN and
  infinity paths, and a timer routine its 64-bit compare, like the Xbox; code that cannot run is no longer lifted.
  Flags cross a call only where they were written for that call; everywhere else a branch reads what it read
  before, and the lifter warns. `adc ax, -1` now carries at bit 16.

## 0.1.4 (2026-11-29)

- Fixed a skipped cutscene's speech playing on after the skip.
- Fixed **Rebuild** in the installer asking for the disc image again: it now finds the game files it imported before.
- Installed an earlier version? Open the new installer and choose **Rebuild**: it does not ask for the disc again, and your
  saves and settings stay.

## 0.1.3 (2026-11-28)

- Fixed the picture being stretched wider than the game draws it: with Picture set to Fit you now see the game's 4:3
  picture with bars at the sides.
- Removed the Frame Rate setting from the settings menu: the game already runs at 60 fps, so it changed nothing.
- Installed an earlier version? Open the new installer and choose **Rebuild**: it does not ask for the disc again, and your
  saves and settings stay.

## 0.1.2 (2026-11-26)

- Full screen from the first frame: the picture is laid out in the size of the frame it is drawn into, so the first frames
  after the window goes full screen can no longer fill only the top-left part of the screen (a fix from the Goblet of Fire
  port; not seen in this game's tests, where the screen had its full size from the first frame).

## 0.1.1 (2026-11-25)

Fixes and speed-ups carried over from the Prisoner of Azkaban port. On the routes tested for this game nothing looks different; the changes make the installer faster and the game more robust.

- Faster install: the game's shaders compile as Metal Shading Language 3.0, which compiles quicker.
- Rain: the Whomping Willow's rain and other single-point and line effects are drawn now.
- Controller sticks: the range of each stick is learned per direction, so a gentle push no longer reads as a full one (`RECOMP_STICK_RANGE=0.65` restores the old fixed value).
- Graphics accuracy: textures that change in place are noticed (full hash of paletted textures), depth is clamped per pixel, pixels outside the clip range are culled, the stencil "zero" operation works, the alpha test uses 8-bit alpha, lighting no longer flips normals toward the viewer, polygon offset scales with the resolution, and reflection and sphere-map texture effects are supported. Each has a switch to restore the old behaviour; none is reached on the routes tested.
- Under the hood: a more careful disassembler step (the lift of this disc is unchanged, 6,131 functions), the console region answered as North America, a wider stub check (13 stubs, no real code) and a tool that finds functions only reached by immediates (none on this disc). No change to the engine's design.

## 0.1.0 (2026-11-24)

First release: the Xbox USA disc of *Harry Potter and the Chamber of Secrets*, built on the player's Mac. Played from the
logos through the Burrow, Knockturn Alley, Diagon Alley and its shops, the Leaky Cauldron and the Whomping Willow to the first
day at Hogwarts; saving and loading work.

- Base: the engine of the Harry Potter and the Sorcerer's Stone port (sanyokkua/hp1-xbox-port v0.1.0), which is the NFS
  Underground 2 port's engine (xboxrecomp, nfsu2-sw, nfsu2-ios's Apple host and Metal renderer, NFSU2Deadware's Mac patches).
  This game's facts (177 hidden functions, the XInput functions, the movie overlay, the logo skip, the file-cache race) from
  HP-COS-Xbox-Recomp; the cutscene skip design from HP2-Recompiled.
- The game: the logos, the intro movie, the title, New Game and the save-slot screen, loading, the Burrow intro cutscene with
  subtitles and speech, free play at the Burrow (Harry walks and casts, the HUD, the Flipendo tutorial, Fred, George and Ron),
  the pause menu and the game's Options, sound. 60 fps at 3x on an M1 Pro.
- Engine work for this game (details in `docs/PORTING.md`): XDK 5028 glue found by byte signatures; missed functions seeded; the
  chip's callback registers latched; the movies drawn from the NV2A video overlay by a new layer in the Metal backend; viewport
  scale and offset also loaded as transform constants; a fog unit in the vertex shaders; opaque texture views for
  no-alpha render targets; skinned characters get the screen offset; no copy of a render-target page the combiners never read
  (24 fps to 60 fps); movie sound read from the right memory (the PCM movies screeched); a hold in the file cache that makes a load hang rare; one function patched after every lift.
- In-game settings menu (Back + Start, F1 or Cmd+,): Display, Graphics (anti-aliasing, anisotropic filtering, bloom and ambient
  occlusion, gamma), Audio, Input (vibration, keyboard), Tweaks and Advanced. Tweaks: Skip Logo Movies, Skip Cutscenes
  (press Start or Back in a cutscene: it runs to its end in a few seconds, about 30x, muted, nothing left out).
- Controller with rumble and keyboard, through XInput functions after HP-PS-Xbox-Recomp; a radial dead zone on the sticks.
- Everything the port is built from is in the repository (`engine/`): no download at build time.
- The app keeps everything in `~/Library/Application Support/Harry Potter Chamber of Secrets`; logs in `logs/`.
- Installer DMG (5.2 MB, no game code): imports the disc image, checks `default.xbe` by its section digests, lifts and compiles
  the game with Apple's Command Line Tools, puts the app in Applications. macOS 15+. A clean install took 1 min 27 s.
  `tests/dmg_no_game_code.sh` passes (2,263 disc files, 64 code windows).
- After the owner's first play test (2026-11-23): W-buffer depth (windows no longer flicker against their walls); ambient
  occlusion reads it as linear depth (no more haze over the sky, no dark halos sliding along walls); no line through the
  title picture; Skip Cutscenes on a single press and about 30x (was 8x on paper, ~1.3x in practice); LB / RB are White / Black (were swapped); short presses are no
  longer lost; a crash at boot (a GPU callback overwritten before it ran) and the "disc is dirty" screen after skipping the intro
  fixed; load stalls rarer (1 boot in 36 in tests, open).
- Second play test: save scrolls could do nothing (the save slot reset after End Day; now kept, still to confirm); the
  boot / loading-screen stall's cause found and fixed (loader callbacks published their state before their result);
  left stick without a second dead zone, with range compensation.
- Third play test: saving works. A SAVE GAME scroll asks for a save through a function the lifter had missed (0x4DD30: it
  copies the game state into the slot and opens the save screen); it was an empty stub, so the scroll did nothing. Now
  lifted: a save is written (`game/UDATA/4541000e/…/POTTER A`) and Continue on the title loads it (tested: save in the
  Burrow, Continue → "Potter A – The Burrow"). A new disc import keeps the saves. Every press reaches the game for at least
  two reads (~33 ms; `RECOMP_PAD_MIN_READS`).
- Fourth play test: Climb, Grab and Pull now come up from every side. The lifter read 80-bit floats (`fld tbyte`) as
  4-byte ones, so the C runtime's asin/acos returned about 0 instead of ±π/2 for an argument of exactly ±1. Harry's heading
  comes from the stick through it, so with the stick pointing straight along an axis (pushing into a crate or wall) he
  faced the wrong way and the action's facing test failed. Found with a new differential test (`tools/difftest.py`:
  the original x86 run in Unicorn from a memory snapshot, compared with the lifted code).
- Fifth play test: no more shadows sliding over walls and floors. Characters cast their shadows through a shadow map the
  game draws each frame around Harry, with a grey border colour (its "no shadow" value). Metal samplers only have black
  or white borders, so the port used white: everything outside the map was lit twice as bright, and the map's edges
  showed as dark bands moving with the camera. The pixel shader now returns each stage's own border colour.
- Sixth play test (2026-11-24): the crash or freeze after opening a door (Leaky Cauldron cellar, Knockturn Alley) is
  fixed. Picking up a Bertie Bott's bean or a coin ran code whose shared exit the lifter had missed and replaced with an
  empty stub: the game's entity update came back with its stack and loop registers wrong, then called through garbage
  and crashed or hung at the next door. All 47 such missed functions are lifted now, and the build stops if a stub is
  ever real code again (`tools/stubcheck.py`). Also from this test's audit: a skipped wild call keeps the stack
  balanced; file handles are held while in use and closed once; reads at an offset are atomic; a timer can no longer
  lose its wake-up; a crate's drops are not removed twice after a level streams (HP-COS's guard).
- Seventh play test (2026-11-24): 46 minutes from Diagon Alley to Hogwarts with no wild call and no crash. Screenshots of
  five more places. A clean install from the DMG found one more crash: when a controller disconnected (a pad going to
  sleep), the game's thread looked for pads again while the main thread did the same, and the app aborted (sdl2-compat keeps
  its pad list without a lock). Pads are now opened and closed on the main thread only; the game's thread just reads them.
  The keyboard's Q / E are White / Black again (they had stayed on the old, swapped bumpers).
- Known limits: the rest of the school year has not been played on the Mac; 4:3 only (no widescreen); the PAL disc is not
  supported.
