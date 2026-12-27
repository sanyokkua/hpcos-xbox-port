# Changelog

## 0.2.3 (2026-12-27)

This update adds settings for the picture and the sound. It also fixes a stop on a black screen during movies. The game plays as in 0.2.2.

### Game

- Fixed: the game could stop on a black screen in a movie.

### Settings

- New: **Sharpening**, **Saturation**, **Warmth** and **Mute**. The picture and the sound stay as they were until you change them.
- New: **HDR**, for screens that can show it. It is experimental and off.
- Improved: long button names and descriptions in the table of keys fit their column.
- Changed: two settings have new names. **Picture** is now **Aspect Ratio**, **Effects** is **Bloom**. What you chose stays.

### Installer

- Fixed: if the new app cannot be copied completely, for example because the disk is full, the old app comes back.

### Technical

- Changed: parts of the engine are written again, and the port uses the newest shared code of the porting kit.
- Changed: the project is now under the MIT license, except xemu's sound chip files (LGPL-2.1-or-later).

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

- Resolution Scale starts at the best step for your display, but not above 7x, until you choose a step. Each choice shows its size.
- Slightly fewer late frames, and less work for the processor.
- The mouse pointer is hidden over the game and shows only while the settings menu is open.
- The installer waits for a running game to end, or refuses, before it changes anything.
- Many small fixes in the engine; the game plays as in 0.2.0.

## 0.2.0 (2026-12-20)

- New installer: drop or choose the disc image and see each step. It can be stopped, and later offers Rebuild and Remove.
- New settings menu: Graphics, Sound, Controls (with a controller test), Tweaks and Other, with help for each setting, and Exit Game.
- **Picture** 16:9 and Screen (the default) show more of the world at the sides. Menus, subtitles and movies stay 4:3 in the middle. 4:3 is still there.
- The game keeps the Xbox's own speed, whatever the Mac does.
- Up to 8x the original resolution. Resolution Scale shows the size of each step.
- Fixed: slow motion in Mulpeppers' Apothecary and in Gambol & Japes.
- Opening the settings menu in play pauses the game.
- Skip Cutscenes is new and off by default: Start or Back runs a cutscene to its end, about four times as fast and without sound.
- Skip Logo Movies is off by default.
- Installed 0.1.x? Open the new installer and choose **Rebuild**. Your saves move to the new `saves` folder, and the settings you changed are kept.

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

- Full screen: the first frames can no longer fill only the top-left part of the screen.

## 0.1.1 (2026-11-25)

- The installation is faster.
- The rain at the Whomping Willow is drawn now.
- A gentle push of a controller stick no longer counts as a full one.
- Textures, light and depth are drawn more like on the Xbox.

## 0.1.0 (2026-11-24)

First release, for the Xbox USA disc of *Harry Potter and the Chamber of Secrets*. Played from the logos through the Burrow, Knockturn Alley, Diagon Alley and the Whomping Willow to the first day at Hogwarts.

- Saving and loading, a controller with vibration, and the keyboard.
- A settings menu over the game: picture, sound, controls, and tweaks to skip logo movies and cutscenes.
- An installer that builds the game from your own disc image.
- Known limits: 4:3 only; the PAL disc does not work.
