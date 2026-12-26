GBA DS runs on the **New Nintendo 3DS** and **New 2DS XL** (and the New 3DS XL), with the game on the top screen and its map or logo on the bottom one, as on other dual-screen devices. It is built on the armGBA emulator rather than mGBA, and it has its own version number, starting at 0.0.x. *Support is experimental: it has been tried on the desktop and in the Azahar emulator, and players have run its earlier releases on a New 2DS XL. Report anything that doesn't work (see [Troubleshooting](Troubleshooting)).*

An original (not New) 3DS or 2DS starts it, but far too slowly to play: the port uses the New models' extra processor cores.

## Install

You need a 3DS with custom firmware and the Homebrew Launcher (or a way to install `.cia` files), and the DSP firmware dump for sound (`sdmc:/3ds/dspfirm.cdc`), as all 3DS homebrew does.

1. From the [Releases page](https://github.com/kyannon/gba-ds/releases), download `gba-ds-3ds-v….3dsx` or `gba-ds-3ds-v….cia`.
2. Either put the `.3dsx` in `sdmc:/3ds/` and start it from the Homebrew Launcher, or install the `.cia` (it then has its own icon on the HOME Menu).
3. Put your games (`.gba`, or one game in a `.zip`) in `sdmc:/roms/gba/`. Another folder: `rom_dir` in `sdmc:/3ds/gba-ds/gba-ds.cfg`, which is written the first time the app runs.

Battery saves go beside the games (`.sav`, the same as on other systems). Save states and settings are in `sdmc:/3ds/gba-ds/states/`, the log in `sdmc:/3ds/gba-ds/log.txt`.

## Buttons

A, B, L, R, START, SELECT and the D-pad (or the Circle Pad) are the GBA's. **ZL** is GBA DS's menu button: on its own, the pause menu; held with another button, the hotkeys (ZL + R saves a state, ZL + L loads it, ZL + X the quick menu, ZL + Up swaps the screens, ZL + B closes the game, ZL + START closes GBA DS). **ZR** is fast-forward. The menus also work by touch.

## What's different on the 3DS

- Only Game Boy Advance games: no Game Boy or Game Boy Color games, Super Game Boy border or widescreen patches.
- No rewind, RetroAchievements, updates, `.7z` archives or bug reports' ten seconds of history.
- The menus are made for the 3DS's smaller screens: larger text drawn sharp on its pixels, five settings a page with the chosen setting's help on the top screen, and only the settings and pause menu buttons the 3DS can use. They name the 3DS's buttons (ZL, ZR, the Circle Pad).
- The pinball games (Pokémon Pinball, Sonic Pinball Party, Muppet Pinball Mayhem) play on the top screen with their logo on the bottom one: their table across both screens needs more than the console has. DK: King of Swing's view of the level above is left out for the same reason.
- Save states are the 3DS version's own: a state from GBA DS on another system doesn't load here, nor the other way round. Battery saves are shared.
- 32 MB games (Kingdom Hearts: Chain of Memories, MOTHER 3, Yu-Gi-Oh! Ultimate Masters 2006) need the New 3DS's larger memory mode, which the `.cia` asks for and the Homebrew Launcher gives the `.3dsx`. If something forces the console's older mode for the launch, MOTHER 3 starts without its map on the second screen, and loading a save state in it may fail.
- The first time a folder of games is read, each file is opened once ("Reading games"), which takes a few seconds for a big folder; later starts list the folder at once. Each game's logo is made the first time, in the background, and waits while you use the game list, so the list stays quick: a game you start within a few seconds of moving through the list, before its logo is made, takes longer to start the first time.
- A game that can't start (not enough memory, a damaged file) says "Couldn't load the game" at the top of the game list.
