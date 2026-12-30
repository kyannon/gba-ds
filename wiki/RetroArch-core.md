If you'd rather play in RetroArch, you can add GBA DS to it as a **core**. You get the same second screens, along with RetroArch's own shaders, netplay, and everything else.

For most people, the GBA DS app is the better choice. It has two-screen pinball, more settings, and achievements, and the core doesn't.

## Install

1. From the [latest release](https://github.com/kyannon/gba-ds/releases/latest), download the ZIP for the system RetroArch runs on:

| Download | For |
|---|---|
| `gba_ds_libretro-v…-linux-aarch64.zip` | Rocknix and other handhelds that run Linux |
| `gba_ds_libretro-v…-linux-x86_64.zip` | A PC that runs Linux (Ubuntu 24.04, Fedora 39, Debian 13, or newer) |
| `gba_ds_libretro-v…-android-arm64.zip` | Android, including GammaOS |

2. Unzip it, and copy the core to your device. It's the file that ends in `.so`.
3. In RetroArch, go to **Main Menu > Load Core > Install or Restore a Core** and pick that file.
4. Load a game, and choose the **GBA DS** core.

### On Rocknix

- Start games from EmulationStation. RetroArch's own **Load Content** crashes on Rocknix, whichever core you use.
- To add the core to EmulationStation, copy `add-gba-ds-core.sh` from the ZIP to your device and run `bash add-gba-ds-core.sh` over SSH. Restart EmulationStation, then choose **retroarch** and **gba_ds** for the game.
- Both screens show on the top one, one above the other. Rocknix's RetroArch can't use the bottom screen for a game. The picture is sharper if you turn off **Separate Screens** (below).

### On GammaOS

With **Dual-Stack Display** on, RetroArch stretches one tall picture over both screens, so the two halves don't line up with the hinge. For proper dual-screen play on GammaOS, use the [app](Install-on-GammaOS).

## How the two screens are shown

The newest versions of RetroArch can show each screen by itself: side by side, stacked, in its own window, or on another display. Look in **Settings > Video > Game Screens** (older versions call it **Stereo 3D & Screens**). In other versions, both screens come as one picture, with the game on top.

## Core options

Open **Quick Menu > Core Options** while a game is running.

| Option | What it does |
|---|---|
| **Second Screen** | Turns the second screen on or off. |
| **Map Refresh (frames)** | How often it updates. 60 is once a second. If the sound crackles, choose a higher number. |
| **Screens** | Which screen the game is on. |
| **Separate Screens** | Shows each screen by itself, where RetroArch can. Off puts both in one picture. |
| **Use BIOS File** | Uses the `gba_bios.bin` in RetroArch's system folder. Changes with the next game. |
| **Solar Sensor Level** | How sunny it is in the Boktai games, from 0 to 10. |
| **Rumble** | For games with a motor in the cartridge. **Leave it off on the RG DS Plus:** a motor that works this hard can freeze it. |
| **Background Captures** | Makes the second screen's pictures alongside the game. Turning it off makes some frames slower. Changes with the next game. |

## What works

In-game saves, save states, run-ahead, rewind, and netplay all work. Save states go back and forth between this core and RetroArch's mGBA core.

Games you tilt, like WarioWare: Twisted! and Yoshi Topsy-Turvy, use your device's own motion sensors. The app's other ways to tilt aren't in the core.

## What's missing

- Games that stretch over both screens. Pokémon Pinball, Sonic Pinball Party, and DK: King of Swing show their logo on the second one.
- Turning the second screen's pages yourself.
- Achievements.
- Your own logos.
- GBA DS's bezels, Game Boy palettes, and Super Game Boy borders.
