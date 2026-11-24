# FC2MouseFix

An FCSE plugin that fixes two problems with Far Cry 2's mouse input. You set both in-game, under
Options > Mod Configuration Menu > FC2MouseFix, or in `bin\fcse.ini`.

| Setting | Default | What it does |
|---|---|---|
| Mouse sensitivity scale | 100 | A percentage applied after the game's own sensitivity slider: 50 halves it. Range 1-100. Affects looking around on foot, in vehicles and on mounted guns. Menus are not affected. |
| Smooth menu cursor | on | The menu cursor follows slow and diagonal movement instead of snapping to the horizontal and vertical axes. |

## Install

Copy `FC2MouseFix.dll` into `<game>\bin\plugins\` and start the game with `FCSE.exe`.

## Build

Needs Visual Studio with the C++ workload. Run `.\build.ps1`, or `.\build.ps1 -Install` to also copy
the DLL into the Steam install's `bin\plugins`. The output is `out\Release\FC2MouseFix.dll`.

## How it works

- **Sensitivity.** Every `<MouseFilter>` in the game's action maps runs through one function. That
  function turns the mouse movement into look input: it applies the curve, the filter's
  sensitivity and the player's slider. A mid-hook multiplies each axis's final value by the scale,
  and it fires only for mouse filters (id `0xDE7832DA`, which is CRC-32 of `"MouseFilter"`). Gamepad
  filters and the menus are left alone.
- **Menu cursor.** The cursor moves by speed × axis × frame time, cut to whole pixels each frame.
  The menus run at over 1,000 fps, so almost every frame's movement is under a pixel and gets
  thrown away. A diagonal move splits its length across both axes, so it loses more than a straight
  one does. Each axis now carries the dropped fraction into the next frame. UFCP has the same fix,
  so this one turns itself off when `UFCP.dll` is loaded.

Every hook site is found by a byte pattern, so it works on both the Steam and GOG builds.
