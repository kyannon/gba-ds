# Gunstar Super Heroes: full screen

This patch lets the game's picture fill the whole screen during play. It is for Gunstar Super Heroes (Game Boy Advance, 2005), which is called Gunstar Future Heroes in Europe. The game was developed by Treasure and published by Sega.

Without the patch, the top 15 lines of the screen belong to the health bar, score and weapon icons. The game never finished the picture behind them. GBA DS moves the health bar to the second screen, so it covers those lines with a black strip. This patch draws the missing part of the picture.

- **Patches:**
  - `Gunstar Super Heroes (USA, Europe) (Full screen) v1.0.ips`
  - `Gunstar Super Heroes (Japan) (Full screen) v1.0.ips`
- **Date:** December 29, 2026

The patches do not include the game. You need your own copy.

## Before you use it

- **GBA DS does not support this patch yet.** With the patch on, GBA DS still draws its black strip over the picture, and the weapon icons are missing from the second screen.
- **In other emulators, you will not see the health bar, score or weapons during play.** The patch takes them off the picture, and other emulators have no second screen to show them on. They come back when you pause.

## How to use it

### Check your ROM

The patch works only on an original ROM. Don't use it on a ROM that is already patched.

| | USA | Europe | Japan |
|---|---|---|---|
| Name | `Gunstar Super Heroes (USA).gba` | `Gunstar Future Heroes (Europe) (En,Ja,Fr,De,Es,It).gba` | `Gunstar Super Heroes (Japan).gba` |
| Patch | USA, Europe | USA, Europe | Japan |
| Size | 8 MB (8,388,608 bytes) | 8 MB (8,388,608 bytes) | 8 MB (8,388,608 bytes) |
| CRC32 | `7CD86B02` | `8C541D13` | `6D4307F7` |
| MD5 | `A5B75829DEBC9262B08076A94C8473EB` | `5A3DB0C384D089BDA397E395DF4270F8` | `ED09ECF8C9D1AE485CF3C12CF2184756` |
| SHA-1 | `5F3CE44716754BF0423AEDDE7CB1693CEA328A0D` | `F30AB501B09026AE045FAF8573220D4F9C113376` | `6894ED29AF5A1603C72E3B55047A5C9F5D5DDB6B` |
| CRC32 after patching | `3CCE788B` | `CC420E9A` | `C87E605C` |

### In GBA DS

GBA DS applies the patch each time the game starts. Your ROM file stays as it is.

1. Start the game once, then close it. GBA DS makes a folder for its patches inside `gba-ds/patches/`, named after the game.
2. Copy the patch for your version into that folder.
3. Start the game again. Open the pause menu, choose **Patches**, and switch the patch on.
4. Choose **Restart now** when GBA DS asks.

You can also put the patch in the same folder as your ROM and give it the same name as the ROM. For example, `Gunstar Super Heroes (USA).ips` goes with `Gunstar Super Heroes (USA).gba`. It is then always on.

### In other emulators, or on a flash cartridge

Apply the patch to a copy of your ROM with a program that reads `.ips` files, such as Lunar IPS or Flips. Then play the patched copy.

## What changes

- The scene fills all 160 lines of the screen in every stage, boss fight and board room.
- Backgrounds that tilt, spin, ripple or flash do so right up to the top edge.
- Where a room's picture stops short of the top, its last row carries on upward. This happens in the stage 1 factory and hall, the stage 3 train tunnel, and five rooms of the stage 4 board: the watch tower, steam room, turret room, hot spring and junk town.

Menus, story scenes and the pause screen are unchanged. So are the controls and the difficulty.

## Known issues

- **Last boss, and one moment in a stage 4 board room:** see-through effects are one frame later than in the original.
- **Hot spring (stage 4 board):** when the camera is at its highest, the slanted pipes have a small step near the top.
- **Last stage:** the blue frame around the picture, which the game draws itself, now also shows along the top edge.

## How it was tested

Everything below was done in an emulator (mGBA, the one inside GBA DS). It has not been tried on a real Game Boy Advance.

- **USA:** a recorded run of the whole game, played as Blue on Hard, reaches the ending. It takes the same time as in the original game, to within a fifth of a second.
- **USA, below the top lines:** 553 moments were compared with the original. The picture is the same, except for the see-through effects in "Known issues" and two lines in scenes that turn. Those two lines now show a layer that the original left out.
- **USA, what the run skips:** the story scenes between stages, the ending, the game over screen, a start as Red and the other board rooms were watched.
- **Europe and Japan:** every stage was started and played for about a minute with random buttons. In each version, 84 moments were compared with the original, with the same result as for the USA. The rooms of the stage 4 board that need extra rows were also checked. Neither version has been played from start to finish.

If something looks wrong, please [open an issue](https://github.com/kyannon/gba-ds/issues) with a screenshot.

## For developers: how it works

The game changes the display settings partway down the screen. Lines 0 to 13 use settings for the health bar, and an interrupt at line 14 switches to the scene's.

- **Scene settings from line 0.** The patch adds an interrupt at line 220, while nothing is being drawn. It sets up the scene for the top lines. The game's own switch at line 14 still runs, so the rest of the picture stays as it was.
- **Effects that change on each line.** The game's tables for these start at line 16. The patch works out the lines above by continuing the first lines of each table upward.
- **Scrolling maps.** In some layers the game loads new tiles only from the row below the health bar. The patch loads two more rows above.
- **Room for the code.** The code is 3,232 bytes at `0x7C0000` in the ROM, which is empty in all three versions. It uses memory from `0x0203F800` to `0x0203FFF0`, which the game never uses.
- **The health bar's data stays in memory.** GBA DS can still draw it on the second screen. Its layer setting is at `0x030062BC` (Japan: `0x03005F3C`), and its sprites are in the list at `0x020277D0`.

The source is in [`source/`](source). To build a patch from your own ROM, run `python3 build.py ROM OUT.ips`. You need clang with ARM support, lld and LLVM's tools.

## Credits

- **Idea and direction:** kyannon
- **Code and checks:** Claude, an AI model made by Anthropic
- **Recorded run used for testing:** TASVideos submission 2442

This is an unofficial fan patch. Gunstar Super Heroes belongs to its owners, who did not make or approve this patch.
