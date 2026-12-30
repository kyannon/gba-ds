GBA DS runs on the **New Nintendo 3DS**, **New 3DS XL**, and **New 2DS XL**. The game is on the top screen, and its map or stats are on the bottom one.

*This version is experimental. Players have run it on a real console, but the newest changes are often only tried in an emulator first.*

**An original 3DS or 2DS won't do.** It starts, but it's far too slow to play.

## Before you start

You need a console with custom firmware and the Homebrew Launcher. For sound, you also need the DSP firmware file, `sdmc:/3ds/dspfirm.cdc`, as all 3DS homebrew does.

## Install

1. From the [latest release](https://github.com/kyannon/gba-ds/releases/latest), download **one** of these:
   - `gba-ds-3ds-v….cia`, to get an icon on the HOME Menu
   - `gba-ds-3ds-v….3dsx`, to start it from the Homebrew Launcher
2. Install the `.cia`, or copy the `.3dsx` to `sdmc:/3ds/`.
3. Put your games in `sdmc:/roms/gba/`. They can be `.gba` files, or `.zip` files with one game in each.

The 3DS version has its own version number, so don't worry that it's lower than the others.

## Update

Download the new version and install it over the old one. It can't update itself.

## Buttons

| Button | What it does |
|---|---|
| D-pad or Circle Pad | D-pad |
| A, B, L, R, START, SELECT | The same as on a GBA |
| **ZL** | Pause menu |
| **ZR** (hold) | Fast forward |
| ZL + R / ZL + L | Save / load a quick state |
| ZL + X | Quick bar |
| ZL + Up | Swap the screens |
| ZL + B | Close the game |
| ZL + START | Close GBA DS |

Wherever these pages say HOME, press ZL.

## What's missing

The 3DS has less memory and power than the other devices, so it goes without a few things:

- Game Boy and Game Boy Color games
- Rewind and rumble
- Shaders, and the scaling filters other than Smooth
- RetroAchievements
- `.7z` files
- Two-screen pinball. Those games play on the top screen, with their logo on the bottom one. DK: King of Swing does too.

## Good to know

- **Save states from other devices don't work here,** or the other way round. In-game saves do, so use those to move between devices.
- **The first start is slow** if you have a lot of games. After that, the list opens right away.
- **Very big games** (Kingdom Hearts, MOTHER 3, and Yu-Gi-Oh! Ultimate Masters) need the New 3DS's extra memory. Both versions ask for it. If something stops them getting it, MOTHER 3 starts without its map, and its save states may not load.
- **Your files:** in-game saves are next to your games. Everything else is in `sdmc:/3ds/gba-ds/`.
