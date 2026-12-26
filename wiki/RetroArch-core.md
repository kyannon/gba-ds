GBA DS also comes as a **libretro core for RetroArch**: `gba_ds_libretro.so` plays Game Boy Advance and Game Boy games in RetroArch with GBA DS's second screen (the game's map, HUD or logo, as in the app). It's for when you'd rather play in RetroArch, with its shaders, run-ahead, netplay and the rest, than in the GBA DS app.

## Downloads

Each [release](https://github.com/kyannon/gba-ds/releases) from v1.7.1 on has a zip for each platform:

| Zip | For |
|---|---|
| `gba_ds_libretro-vX.Y.Z-linux-aarch64.zip` | ROCKNIX and other 64-bit ARM Linux systems |
| `gba_ds_libretro-vX.Y.Z-linux-x86_64.zip` | desktop Linux on a PC (needs glibc 2.38 or newer: Ubuntu 24.04, Fedora 39, Debian 13 or newer) |
| `gba_ds_libretro-vX.Y.Z-android-arm64.zip` | RetroArch on Android (64-bit ARM), GammaOS included |

The Linux cores don't load in Android's RetroArch, and the Android one doesn't load on Linux: take the zip for the system RetroArch runs on.

## Installing

1. Unzip the zip and copy the core (`gba_ds_libretro.so`, or `gba_ds_libretro_android.so` on Android) to the device.
2. In RetroArch: **Main Menu** > **Load Core** > **Install or Restore a Core**, and pick the file.
3. Load a game with the **GBA DS** core.

### ROCKNIX

- Start games from EmulationStation, not from RetroArch's own **Load Content** menu, which crashes on ROCKNIX with any core.
- To add the core to EmulationStation's Game Boy Advance list, copy `add-gba-ds-core.sh` from the zip to the device and run it over SSH: `bash add-gba-ds-core.sh`. Restart EmulationStation, then choose **retroarch** and **gba_ds** as the game's emulator and core. To undo it, delete `/storage/.config/emulationstation/es_systems_gbadscore.cfg` and restart EmulationStation.
- Both screens show on the top screen, one above the other: ROCKNIX's RetroArch can't put a game screen on the bottom one, which keeps ROCKNIX's own touch menu. For a sharp picture there, turn **Separate Screens** off (below).

### GammaOS (Android) on the RG DS Plus

- With GammaOS's **Dual-Stack Display**, RetroArch spans both screens, but the two game screens don't meet the hinge: RetroArch stretches them over the two panels as one tall picture, so part of the second screen shows at the bottom of the top panel. On one screen, both game screens show there, one above the other.

## The two screens

Where RetroArch can show a game's screens apart (its newest builds), each screen is a view of its own: in its own window or on another display, or arranged side by side or one above the other (RetroArch's **Settings** > **Video** > **Game Screens**, or **Stereo 3D & Screens** in older builds). Elsewhere both screens come in one frame, one above the other, with the game on top.

## Core options

In RetroArch's **Quick Menu** > **Core Options**:

| Option | What it does |
|---|---|
| **Second Screen** | The game's map, HUD or logo on the second screen. Off: nothing there, the game plays like an ordinary GBA game. |
| **Map Refresh (frames)** | How often the map is captured again (60: every second). Shorter can make the sound crackle on a slow device. |
| **Screens** | Which screen the game is on; the second screen is the other one. |
| **Separate Screens** | Each screen in a view of its own where RetroArch can show two. Off: the two screens in one frame, one above the other. |
| **Use BIOS File** | RetroArch's system folder's `gba_bios.bin` instead of mGBA's built-in BIOS (for states made with one). From the next game on. |
| **Solar Sensor Level** | The sunlight a cartridge's sun sensor reads (Boktai): 0 dark, 10 full sun. |
| **Rumble** | Rumble for the games with a motor in the cartridge (Drill Dozer, WarioWare: Twisted!), as strong and as often as the game asks. Off by default. Leave it off on the RG DS Plus: a motor worked this hard can freeze it. |
| **Background Captures** | Map captures and logo extraction on threads of their own. Off: inside the frame, which then takes longer. From the next game on. |

## What works

Battery saves (with the Game Boy cartridge clock), save states (they load in RetroArch's mGBA core too, and its states in this one), run-ahead (also with a second instance), rewind and netplay.

WarioWare: Twisted!, Yoshi Topsy-Turvy and Kirby Tilt 'n' Tumble (and other Game Boy tilt cartridges) are played by moving the device, where RetroArch can read its gyro and accelerometer. The app's other ways to tilt (the left stick, L and R, the touchscreen) aren't in the core.

## Not in the core yet

- Pokémon Pinball's and Sonic Pinball Party's table over both screens, and DK: King of Swing's level above the game: these games show their logo on the second screen.
- The contextual toggle (the button that turns a second screen's pages).
- Your own logos and the logo background setting: the core keeps GBA DS's grey.
- RetroAchievements.
- The app's overlays, Game Boy palettes and the Super Game Boy border.
