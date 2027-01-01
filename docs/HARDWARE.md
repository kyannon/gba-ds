# Hardware support: what exists for which device

The devices, systems and peripherals GBA DS explicitly supports, each as a
numbered rule (HW-n), with the code, settings and tests that exist for it.
The point is to stop one device's fix from quietly breaking another's: before
changing anything a rule names, read the rule, and say in the commit which
rules the change touches.

The player-facing list is `wiki/Supported-hardware.md`. Keep the two in step:
the wiki says *what works and when it was last tried*, this page says *why it
works and where*.

## How to use this page

- **A change for a device** (an issue labelled `hardware-support`, a device in
  a bug report, a new system in `dist/launch.sh`): add or update its HW rule
  here and its row on the wiki page in the same branch. A new rule gets the
  next free number; numbers are never reused.
- **A change to code a rule names** (grep this page for the file or function):
  check the rule still holds, and list the rules in the commit message. Where
  the rule has a desktop check, run it.
- **Code markers.** Device-specific code carries a comment naming its rule
  (`/* HW-7 */`, `// HW-7`, `# HW-7`), so `grep -rn "HW-7" src android dist`
  finds all of it. Mark code as you touch it; the rules below name the places
  that existed when this page was written (Nov 30, 2026).
- **Latest version tested** (wiki column) changes only when someone actually
  runs that version on the device: the owner, a player on an issue, or a
  pull request's author. Never bump it at release time on its own. Record the
  evidence (issue, comment date, build) in the rule's *Tested* line. The one
  exception is the primary test environment (HW-1, the RG DS Plus on
  BananaOS): every build is tested there, so its row moves to each release's
  version as part of the release. A version pencilled in for a test the owner
  has planned is marked so on the *Tested* line until it's done.
- **Status words** (wiki): *Tested on every build* (only the RG DS Plus on
  BananaOS, the primary test environment), *Tested now and then* (the owner's
  RG DS Plus on another system),
  *Confirmed by a player* (a player ran it and said it works), *Should work*
  (code exists, nobody has confirmed it), *In progress* (on a branch, not
  released), *Known problems* (open issue).

## The owner's device

### HW-1: Anbernic RG DS Plus on BananaOS (the reference device)

Two 1024x768 screens, the bottom a touchscreen; Mali-G52 GPU (HW-15). The
owner plays and tests every build here (since v1.4 at the latest); the other
rules must not change what it does. BananaOS also runs on the RG DS.

- `dist/launch.sh`, the `/etc/banana` branch: KMSDRM with a window per panel
  (`SDL_KMSDRM_FIRST`, `--touch-map=screen`), backlight back on, Banana's
  paths, `.srm` saves in `/data/saves/gba` (CLAUDE.md, "Device facts").
  `GBADS_BANANA_VIDEO=evdev / offscreen` are the slow fallbacks. With Settings >
  Layout > Screens used: One screen (`one_screen`, GEN-28, issue #159) the bottom panel's
  backlight stays off and `--layout=dual` isn't passed (`one_screen` in launch.sh).
  The backlight to turn on is the first line of `/run/banana/panel-off`: from
  BananaOS 0.8.1 `run-port` writes the panel's connector (`DSI-1`) on a second
  line, for bananad to light the panel while a port draws on it. Reading the
  whole file left the bottom screen dark for GBA DS started from Ports (the
  Store's app starts from its own entry, which doesn't write the file).
- `dist/gamecontrollerdb.txt`: `retrogame_joypad` (Banana ships no SDL
  mapping).
- `esinteg.c` `banana_*` and `dist/banana-play.sh`: Banana's GBA list; `ra.c`
  libcurl fallback (no curl program); second SD card's `roms/gba` (v1.5.1).
- **One stick, the left** (the RG DS has two). Both have the `retrogame_joypad` driver and
  the same mapping, with a right stick in it, so `ui.c` `device_one_stick` knows the Plus
  by its name or its 1024x768 screens, on every system: the shooters' FPS layout isn't
  offered (GEN-38). A controller with two sticks plugged in has it.
- Performance: Banana sets its own clocks (`clocks.c`; the setting is hidden
  there).
  In play the second screen is drawn and handed to its panel only when its
  picture changes (`ui.c` `ui_still_view`, KMSDRM only; `GBADS_STILL=2` checks
  each frame left out against the one shown), with the quick bar up too (`game.c`
  `draw_bar` makes and sends the bar's picture only when something on it
  changes, `BarLook`), and its pictures are sent to
  their textures by the rows that changed (`game.c` `send_picture`, every
  system but the 3DS). On the device (Dec 31, 2026): every game at full speed with
  Frame buffer off.
- `ui.c` `knownDevices[]`: its screens' sizes and diagonals
  (`docs/devices.csv`), for `screen_match = size`.
- Rumble: the built-in motor is a force-feedback input device SDL lists as
  haptic (`ui.c`, issue #83). The RG DS Plus freezes when it's commanded often
  (WWT-11, GB-19, GEN-36): every game's rumble is sent as single short pulses. The RetroArch core's
  Rumble option sends the game's level as it comes, so it is off by default and
  its text says to leave it off here.
- Known issue: unsupported games play without Banana's own second screen.
- *Tested:* every build, by the owner (v1.9.6 on the wiki). A player, issue #61 (Nov 19).

### HW-5: Anbernic RG DS Plus on Android (GammaOS)

- Two displays of one size: the activity's (display 0) is the bottom screen
  (`ui.c` `layout_screens`, `top_screen` overrides).
- GammaOS reports face buttons by their printed labels: SDL's A and B swapped
  back to position (`ui.c`, `#ifdef __ANDROID__`, "GammaOS reports the face
  buttons"); digital L2 / R2 as raw buttons 15 / 16.
- The game activity in its own task (`LauncherActivity`, singleTask): GammaOS
  put the launcher's task on either display.
- GammaOS's launcher needs the explicit intent template (`docs/ANDROID.md`,
  "Launching from GammaOS"; `wiki/Launching-from-Android-frontends.md`).
- Swap interval 1 is never used on the Presentation surface (the BLAST buffer
  hang, `docs/ANDROID.md`); `pin_cores` off by default (no gain measured).
- Dual-Stack Display (issue #36): with it off (GammaOS's default for every
  app but its own list, `persist.gammaos.dualstack.pkgs`, which an app can't
  set) GammaOS gives the second display to its Control Center and the app one
  1024x1536 window over both screens. GBA DS logs which (`android.c`
  `android_gammaos_dualstack`) and says once how to switch it on (`library.c`
  `gammaos_note`, marker `states/gammaos-dualstack-noted`).
- GammaOS rearranges the screens as the app starts: `LauncherActivity` takes
  those configuration changes itself and starts the game once (two started
  it twice, and quitting hung on the hidden one: issue #36).
- Memory (issue #36): 950 MB, `ro.config.low_ram`, swappiness 100, zram and
  a 2 GB swap partition on the eMMC, and a 160 MB soft limit per app. GBA DS
  keeps under it: a core's ROM copy for writing is the ROM's size, not
  mGBA's 32 MB (`emu.c` `rom_small`); rewind holds ~2 MB a second. The
  system still swaps the app out when it's short overall: hitches it can't
  remove (the trace's `memory` and `pressure` lines show them).
- The diagnostic trace on Android is on in `-dev` builds (`GBA DS/trace-off`
  turns it off) and off in releases (`GBA DS/trace-on` turns it on): `trace.c`,
  `Trace.java`; `docs/ANDROID.md`, "Diagnostic trace".
- *Tested:* the KWin fixes by the reporter on ROCKNIX 7.3.5 (KWin), side build
  `rocknix-kwin` 362622a, Dec 18, 2026: both panels on, the game where
  Screens puts it (Kingdom Hearts, Pokemon Pinball's table), touch. Now and
  then, by the owner (not every build): v1.7.1's release
  build (planned, Nov 30, 2026; pencilled in on the wiki); issue #36's test
  APKs, Dec 1, 2026 (Pokemon Pinball's live view, the game list, quitting);
  dev's APK at 76cff72 (Android run 46799841208), Dec 2, 2026: Pokemon
  Pinball's Pokemart and other screens that hold the table, no notable
  slowdown (the logo above them drawn once).

## Other systems on the RG DS family

### HW-3: Anbernic RG DS Plus on ROCKNIX / ROCKNIXDS

The system GBA DS was first built for (and the zip's name and paths still
assume), but not the one the owner tests on since v1.4.

- `dist/screens.sh` (run by launch.sh): powers DSI-1 (stock ROCKNIX keeps it
  off), places it right of DSI-2, maps touch to the whole layout, puts it all
  back on exit; its `"Anbernic RG DS" | "Anbernic RG DS Plus"` case (also
  HW-2). CLAUDE.md, "Device facts". Not run with Layout: One screen (GEN-28).
- **ROCKNIX on KWin** (ROCKNIX's compositor since its Dec 5, 2026 change, pull
  request ROCKNIX/distribution#3682; sway before): there is no sway, so
  `screens.sh` only logs "no sway". KWin keeps DSI-1 enabled below DSI-2
  (`kwin-session` `dual_screen_defaults`), lights its backlight only while a
  window covers it (`kwin-active-window --watch`, `second_screen_power`), and
  its script `dualscreen.js` sends every fullscreen window to the top panel
  unless its title matches `Secondary|[w2]|Sub|Bottom|Screen 2|GamePad`. So
  `ui.c` titles the window on the display named by `DEVICE_SECOND_SCREEN`
  (the device quirks' second panel, exported by /etc/profile) "GBA DS Bottom
  screen". Without it both windows went to the top panel and the bottom one
  stayed dark (a player's report, Dec 18, 2026). KWin also numbers DSI-1
  display 0, at 0,768 below DSI-2: `ui.c` `layout_screens` makes the top
  screen the window whose display is higher in the layout (displays side by
  side or all at 0,0, as SDL's KMSDRM gives on BananaOS, keep display 0 on
  top), `top_screen = app / second` overriding as on Android; logged as
  "screens: display N on top". Before it, every game came up the wrong way
  round there (the reporter's second report, the same day).
- `dist/launch.sh`: services that get in the way and the system's clocks while
  GBA DS runs (issue #50); Performance setting (`clocks.c`).
- Must work on stock ROCKNIX on its own, not only ROCKNIXDS.
- *Tested:* now and then, by the owner (not every build): v1.7.1's release
  build (planned, Nov 30, 2026; pencilled in on the wiki); a player on
  ROCKNIXDS, v1.2.1 (issue #1, Oct 22, 2026).

### HW-2: Anbernic RG DS on ROCKNIX / ROCKNIXDS

Two 640x480 screens.

- `ui.c`: `SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS` = 1, since under sway with
  both panels the window may never get focus (issue #45).
- `screens.sh`: the same case as HW-3.
- 640x480 is the smallest layout the menus are made for (`ui.c`
  `list_part_fits`, library.c's unrounded units: 2.67 to a GBA pixel at Full
  Width).
- Won't fix: the LCD grid shader is uneven at Fit to screen (non-integer scale,
  issue #74).
- Sharp at Fit to screen (640x427): the picture is made at 3x and shrunk, not
  made at 2x and stretched x1.33, which blurred every pixel's edges (`ui.c`
  `draw_pixels`: the whole multiple nearest the picture's size; a player's
  report, Dec 2026). Checked by the owner on an RG DS, Dec 18, 2026.
- *Tested:* a player, v1.5.3 (issue #50, Nov 16, 2026); ROCKNIXDS, issue #74
  (Nov 22, version not given).

### HW-4: RG DS Plus on Anbernic's Stock Linux OS (experimental)

- `dist/launch.sh` "another system" branch: `anbernic_misc/tpctrl` on for the
  run and put back; `GBADS_VOLUME` + raw volume buttons 16 / 15 when
  `ANBERNIC-rk3568-keys` is present; HOME as raw 13; `AUDIODEV=pulse`.
- `dist/gamecontrollerdb.txt`: `ANBERNIC-rk3568-keys`, `leftx:a0` unflipped
  (issue #104: `a0~` swapped the stick).
- `touch_device` read straight from the gt9xx device.
- Known issue: some runs silent, cause unknown (launch.sh logs the sinks).
- *Tested:* a player, v1.6.4 (issue #104, Nov 26, 2026).

### HW-6: Anbernic RG DS on Android (stock, GammaOS Nano)

- Raw stick presses 7 / 8 as L3 / R3 when the pad's mapping lacks them
  (`ui.c` `padStickRaw`, `rawStickTap`).
- Known problems (issue #70, open): on GammaOS Nano the second screen keeps
  GammaOS's Control Center; a player's workaround is starting on the primary
  screen and swapping.
- *Tested:* a player, issue #70 (not working as of Nov 27, 2026).

## Other dual-screen handhelds

### HW-7: AYN Thor on Android

1920x1080 top, 1240x1080 bottom (AMOLED).

- The larger display goes on top (`ui.c` `layout_screens`: `appOnTop` when the
  app's display is over 10% bigger; issue #13: Pinball's table was upside
  down).
- `knownDevices[]` entry (screen sizes, for `screen_match`).
- Back and Select both on the pad: `GbaDsActivity.dispatchKeyEvent` sends a
  gamepad's Back as the keyboard Back when the device `hasKeys` Select too
  (not tried on a Thor).
- The second display hidden while the app is in the background (issue #28,
  Thor report).
- Its OLED Screen Protection (the pixel refresher, firmware 1.0.0.360 on) must
  not start while the player is using the menus, and may start once they stop.
  It goes by how still the picture is, and never starts in a game. A menu is
  drawn only when something changes, about once a second, so it passed for an
  idle device after about 30 seconds of button presses (a 2.0-dev tester's
  recordings, Dec 29, 2026). On an AYN device both screens are drawn every
  frame for 10 seconds after each press or touch in a menu or the game list
  (`ui.c` `menu_in_use`, `android.c` `android_still_watch`). How the firmware
  measures stillness isn't published: this is from what it did.
  *Not officially confirmed on a device yet:* no one has tried it on a Thor
  (merged on Dec 30, 2026, at the owner's decision). To confirm: use setup,
  Settings and the pause menu with buttons only for two minutes each (the
  protection stays off), then leave a menu alone for longer than the time limit
  in Handheld settings > OLED Screen Protection (it starts).
- Trade-off to keep in mind: with a TV plugged in as well, the display chooser
  (HW-13) picks the TV (a plugged-in display comes first since issue #124);
  `second_display` in gba-ds.cfg sets it back.
- *Tested:* a player, v1.6.1.1 (issue #92, Nov 25, 2026); issue #13 (v1.4.6).

### HW-8: AYN Thor on Armada OS (experimental)

- `dist/launch.sh`: `/usr/libexec/armada/device-env` gives the bottom panel's
  connector and touchscreen; in Game Mode `GBADS_DRM_LEASE` and
  `GAMESCOPE_WAYLAND_DISPLAY=gamescope-primary`.
- `src/drmlease.c`: the bottom panel leased from gamescope
  (`wp_drm_lease_device_v1`), a software view on it, turned by the panel's
  orientation; `ui.c` `touch_rotate`, `evdev_touch_poll` opening with the
  `openat` system call (Steam's overlay broke `open`).
- Desktop check: docs/TESTING.md, "The leased panel's second screen".
- *Tested:* pull request #96's author, on a Thor in Game Mode (merged for
  v1.6.4).

### HW-9: Retroid Pocket Duo and Duo Lite on Android

1920x1080 top, 1280x960 bottom.

- A second display of another size: `android_second_begin` sizes the buffer to
  it, `ui.c` lays view 1 out at its size (`view_size`) and draws it through a
  viewport (issue #8).
- ARMv8.0 CPUs (Duo Lite: QCS6125): native code built with
  `-march=armv8-a -mtune=cortex-a55` (`scripts/build-android.sh`; issue #4: an
  illegal instruction before any log).
- The device's name on GammaOS: HW-19. The Duo Lite is told from the Duo and the
  Duo Lite Plus by its chip (QCS6125; the other two have the Q-7790).
- `knownDevices[]`: the three share resolutions; the nearer reported
  density wins.
- Trade-off to keep in mind: with a TV plugged in as well, the display chooser
  (HW-13) picks the TV (issue #124); `second_display` sets it back.
- Untried: both screens take touch on these.
- *Tested:* a player, Duo Lite, v1.4.1 (issues #4 and #8, Oct 29, 2026). The
  owner, Duo Lite on GammaOS Next Lite 1.5.2, v1.9.6 and v2.0 dev builds (Dec
  29 and 30, 2026; HW-19), with Dual-Stack Display switched on (HW-5's note).
  Duo: nobody has confirmed.

### HW-16: AYANEO Pocket DS, Anbernic RG DDS

- Only their screens are known (`knownDevices[]`, `docs/devices.csv`); nothing
  else is device-specific. *Tested:* nobody yet.

## One display

### HW-10: Microsoft Surface Duo and Duo 2

One Android display spanned over two screens with a hinge.

- `android.c` `android_hinge_gap`: by `ro.product.model` and the spanned width
  (2784: 84 px; Duo 2, 2754: 66 px); `ui.c` leaves the gap out, span-v held
  tall, span-h held wide.
- No orientation lock in the manifest: `GbaDsActivity.orientationWanted` (a
  landscape lock takes a spanned app back to one screen).
- Opening spanned: `GbaDsHereActivity` in the launcher's task (issue #48,
  branch `issue-48`).
- *Tested:* a player, v1.5.3-dev (rotation right; opening spanned fixed after,
  not confirmed).

### HW-11: Phones and tablets (one display)

- One display layouts (issue #84), the game list keeping both screens (issue
  #108), Rotation (issue #60, `rotation.cfg`, `ROW_ROTATION` only when
  `android_one_display()`), Show FPS sized to the screen (issue #117).
- *Tested:* a player, Lenovo Legion Y700 Gen 5 (Snapdragon 8 Elite Gen 5,
  Adreno 840; issues #84, #108, #117; last report Nov 28, 2026, on v1.6.5 or
  v1.6.6: confirm). All the heavy scaling filters at full speed there (HW-15).

### HW-12: 8BitDo FlipPad

- `ui.c`: a controller whose name has "flippad" / "flip pad" sets `flipPadIn`;
  `pad_cover` (auto / on / off, `pad_cover_mm`) keeps that many rows free at
  the bottom of a phone held upright (issue #107).
- *Tested:* nobody has confirmed (shipped in v1.6.4).

## Second displays and input on Android

### HW-19: The device's name on a system made for many devices (GammaOS)

GammaOS gives "Unknown" as the maker and its own name as the model
("GammaOS Next Lite"), whatever the handheld is. Setup's step 2 (GEN-18), bug
reports ("Known as") and Map Buttons' comment name the device by, in order
(`ui.c` `device_name_android`):

1. Android's maker and model, unless the maker is unknown or the model is
   GammaOS's or a generic system image's.
2. The vendor's model (`ro.product.vendor.model`, then `ro.product.odm.model`),
   when it is a known device's name (`knownDevices[]`). It is on a partition a
   generic system image normally leaves alone.
3. The two screens' resolutions, with the chip (`ro.soc.model`,
   `ro.board.platform`) where several devices share them, when exactly one known
   device fits.
4. The system's name without "Unknown" ("GammaOS Next Lite"). A Duo and a Duo
   Lite Plus with no vendor model end here: they share screens and chip, and GBA
   DS doesn't guess.

- gba-ds.log has a `device:` line with the name, how it was found and every
  value read; bug reports have the values too.
- Only the name depends on this: nothing else is switched by it.
- Desktop check: `GBADS_PROPS="ro.product.model=...;ro.soc.model=..."` stands in
  for Android's properties (cases `aw-device-*`).
- *Tested:* the owner, a Duo Lite on GammaOS Next Lite, test APK bdbbac1d
  (2.0-dev), Dec 30, 2026: named "Retroid Pocket Duo Lite". Whether the vendor's
  model or the chip did it isn't known (the `device:` line wasn't seen); the chip
  names (6125, trinket) come from the published specifications.

### HW-13: External and USB-C second displays (AYN Odin 2 + Retroid Dual Screen Add-on)

- `GbaDsActivity.openSecondScreen`: every display logged to `launch.log`; the
  choice scores presentation +2, on +1 (issue #65).
- Hot-plug: `watchDisplays` restarts the game with the new layout, where the
  player was (issue #90, `relayout.flag`).
- `chooseSecondDisplay` (issue #124, merged Dec 1, 2026): external +4 (hidden
  `Display.getType()` by reflection, else API 31+ `getConnectionToSinkType()`),
  displays under 240x160 left out (`LauncherActivity.bigEnough`, issue #87),
  and `gba-ds.cfg` `second_display` (number or part of the name) wins. On the
  Odin 2, display 4 "Built-in Screen" is INTERNAL with FLAG_PRESENTATION and no
  panel; the add-on is display 9. There `getType()` tells them apart and
  `getConnectionToSinkType()` returns 0 for both: if a later Android blocks the
  reflection, `second_display` is what's left.
- Desktop check to add: the display lists from players' `launch.log`s as data,
  each run through the chooser.
- *Tested:* a player, 1.7.1-dev test build (issue #124, Nov 30, 2026).

### HW-14: CAT S22 Flip (keypad, 32-bit Android)

- **In progress, branch `issue-87`:** Map Buttons takes keys (`mapper.c` keys
  mode, `states/keys.txt`, `ui_load_keys`); displays under 240x160 skipped
  (`LauncherActivity.bigEnough`: its 128x128 cover display); the APK carries
  armeabi-v7a beside arm64-v8a (`GBADS_ANDROID_ABIS`).
- Built-in keys while there's no `keys.txt`: `ui.c` `deviceKeys[]` by
  `ro.product.model` "S22 FLIP" (the player's layout: A 3, B 1, X 2, Y 5, L 4,
  R 6, L2 7, R2 9, Select 8, Start 0; the arrows are the built-in D-pad);
  `GBADS_KEYS_MODEL` stands in for the model on the desktop.
- A small display cut in two by itself (`ui.c` `layout_screens`, `smallSplit`,
  Android only, no hinge, `layout = auto`): each half under the game list's
  640x480 (`list_part_fits`), as the S22's 480x640, is cut as one display is
  (GEN-19) instead, with One display's Game only (the default) standing for
  automatic: the list under the strip, menus over the whole display, the game
  stacked 50/50, except a game with nothing but its logo for the second
  screen (`second_logo_only_game`, set by game.c `ss_setup` through
  `ui_set_game_alone`), which has the whole display. Its picture keeps its
  shape by default (the owner's choice, Dec 1, 2026: GEN-5; Game screen
  scale > Stretch fills the display). Bigger phones' halves fit the list, so
  they're cut as before (HW-11).
- Desktop check: `tools/androidtest` with `GBADS_WINDOW=480x640
  STUB_SECOND=none` (and `GBADS_KEYS_MODEL="S22 FLIP"`): the list with the
  strip, Settings whole, Advance Wars 2 and Pokémon Pinball stacked, Mother
  1+2's game picker alone (log "screens: one window, 480x640 small").
- *Tested:* a player, the first test APK (1.6.6-dev, 8b161b1; Dec 1, 2026):
  installed, keys set with Map Buttons, the cover display left out, Pokémon
  Pinball at 59.7 fps on both halves. Asked then for the built-in keys and the
  layout above.

## GPUs

### HW-15: Mali-G52 (RG DS Plus, every system)

- `upscale.c` `tooWeak[]`: the heavy scaling filters (MMPX, xBR-lv2 / lv3,
  OmniScale) shown greyed and drawn as Sharp (issue #89). `triedFine[]` lists
  the chips they were tried on at full speed (HW-17); any other GPU runs them
  with a warning. `GBADS_GPU=NAME` tests it.
- *Tested:* the owner, BananaOS (Panfrost), Nov 26, 2026.

### HW-17: Adreno 840 (Snapdragon 8 Elite Gen 5)

- Every heavy scaling filter runs at full speed: confirmed by the Lenovo
  Legion Y700 Gen 5's owner (issue #84, Nov 2026). In `upscale.c`
  `triedFine[]` ("Adreno (TM) 840", Qualcomm's driver's name, and "Adreno 840"),
  so the filters show no "not tried" warning there. `GBADS_GPU="Adreno (TM) 840"`
  tests it.
- *Tested:* a player, Lenovo Legion Y700 Gen 5.

### HW-18: New Nintendo 3DS, New 2DS XL (a build of its own)

- A separate program (`3ds/`, PR #52 by ratherDashing, merged Dec 3, 2026): the
  same `src/` with `#ifdef __3DS__` parts, on the armGBA recompiler
  (`3ds/emu/emu_armgba.c`, the `third_party/armgba` submodule) instead of
  libmgba, and a shim of the SDL calls the app makes (`3ds/ctr/sdl_ctr.c`). Its own
  version, `3ds/VERSION`. What it leaves out and why: `3ds/README.md`, "What isn't
  there"; players' page `wiki/Install-on-Nintendo-3DS.md`.
- Built by `.github/workflows/3ds.yml` (`.3dsx` and `.cia`, the run's artifact
  and "3DS SHA-256" annotations) and, without a console, as a desktop program on
  armGBA by `.github/workflows/3ds-sim.yml` (`3ds/sim`), which also plays a test
  ROM; `3ds/test/dualrun.py` compares it with the libmgba app.
- **Its menus** (issue #112's, Dec 17, 2026; `ui_ctr_menus()`, always on in its build; on the desktop
  `GBADS_CTR_MENUS=1` with 400 x 240 and 320 x 240 screens tests them): text large enough for its 320 x 240
  bottom screen, and nothing it can't do. Settings use a larger unit (five rows), with the chosen row's
  note and what the rows apply to on the top screen (`set_draw_top`; in a game, a band over its lower
  part). Hidden there: Rewind, Rewind length, Rumble strength, Game Boy Player, the Game Boy games rows,
  Screens used, Use both screens as one, Screen placement, Screen shapes, Map buttons, SELECT + START
  opens the menu, Shader and Shader pattern strength (no shaders at all there, `shader_now()` gives Off:
  its screens are too coarse for the patterns to show, the owner, Dec 25, 2026), and the shader and rewind
  hotkeys; Scaling filter steps Sharp / Smooth only. The pause menu has three switches (Fast
  forward, Swap screens, Screen scale) and three screens (Cheats, Patches, Bug report). The game list has
  no three-across grid. First-time setup skips How do you play, asks for the frame and the game screen's size in Your
  screens, and its Like a GBA screen has no LCD grid. A bug report has no picture of the screens (GEN-34). Every text names its buttons (`i18n_ctr_words`: HOME is ZL, R2 ZR, the left stick the Circle
  Pad) and a few long values are shortened. Drawn on whole pixels (Dec 23, 2026: anti-aliased Jost and
  the scaled disc corners came out blurred there): text from `src/ctrfont.c` (upright Jost Medium for every style (`assets/fonts/Jost-500-Medium.ttf`; Semi Bold, kept in
  `assets/fonts/Jost-600-Semi.ttf` for `tools/make_ctrfont.py`'s BOLD_FROM, read as choppy, Dec 25), drawn on whole pixels at
  fixed sizes by `tools/make_ctrfont.py`: italics don't read at its pixel sizes, the owner, Dec 23, 2026,
  and the bolder weight didn't either, Dec 24; under 8 pixels tall, pixfont, one weight), its own pixel
  icons for the settings tabs and the game list's header and pixel button prompts (game.c `iconPx`,
  library.c `ctrGear`..., Dec 24), larger text where there's room and first-time setup at 2 pixels a unit
  (library.c `su_px`), every
  rounded shape's corners stepped (`fill_round_px`) and keys in whole-pixel layers (`key_px`); Chinese,
  Japanese and Korean stay anti-aliased. Why, and what to check: `docs/3DS-MENUS.md`.
- **Wipes are fades on its second screen** (GEN-30, Dec 26, 2026): its core says how much of the game
  screen a wipe hides (`emu_hud_wipe`, counted from the window registers of each line), not its shape, so
  hud.c's `hud_wipe_step` darkens the picture by that much (`hud_wipe_fade`). Meanwhile the HUD and its
  backdrop are drawn without the game's windows and mosaic, as on libmgba (`secondWindowless`, armgba-patches 0032). A
  shape made with sprites alone (the object window) isn't followed. On the desktop `--hud_layers=1` does the same.
- *Tested:* the contributor, desktop and the Azahar emulator (0.0.8-dev); a
  player (cmyksoda), 0.0.7-alpha on a New 2DS XL, 78 of 81 games from power-on
  (PR #52, Nov 26, 2026); the owner, the Azahar emulator (0.1.1-dev, the wipes' fades,
  Dec 26, 2026; the pictures' memory, Dec 31, 2026). Not on a console by the owner.
- **Pictures' memory.** Every picture shares 12 MiB (linear memory), and the 480x320 picture behind a game's HUD needs 1 MiB
  in one piece. Pictures that only the menus draw are let go while a game is played (`ui.c` `ui_menu_pictures_drop`,
  called from `game.c`), and a screen that loads the built-in images outside the menus lets them go as it closes
  (`library_controls_ask`). When a picture still has no room, the spare copies pictures are sent through are freed and it's
  tried again (`3ds/ctr/sdl_ctr.c` `stages_drop`). The log says what holds the memory, every 15 seconds and as a game closes: that
  last line should say 0 pictures. Found Dec 31, 2026: what the menus had left there kept Super Mario Advance 2's second screen
  black in levels, as the second game of a session.

## Adding a device

1. The issue gets the `hardware-support` label.
2. A rule here: what the device does differently, the code that handles it,
   how to check it without the device (if at all), who tested which version.
3. A row on `wiki/Supported-hardware.md`, status *In progress* until released.
4. Its screens in `docs/devices.csv` and `ui.c` `knownDevices[]` if it has two.
5. At the merge: the status and version on the wiki row.
