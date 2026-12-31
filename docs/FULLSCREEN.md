# Full screen patches

Status: merged into `dev` (v2.0), Dec 30, 2026, after the owner tried it on the device. Three patches so far: Gunstar Super Heroes (GSH-6), Klonoa: Empire of Dreams (KEOD-8, tried by the owner on the device Dec 31, 2026) and Yoshi Topsy-Turvy (YTT-10, tried by the owner on the device Dec 31, 2026; its own code handles its bar, so its marker's HUD fields are zero). Rule: GEN-42 ([games/README.md](games/README.md)).

Some GBA games keep a bar on the screen and never finish the picture behind it, because no one could see it. GBA DS moves the bar to the second screen, so what's behind it has to be covered. A full screen patch changes the game so that it draws that part properly. GBA DS then has nothing to cover.

The work is split in two:

- **The patch** finishes the picture and takes the bar off it. It's in the patch collection, [kyannon/gba-patches](https://github.com/kyannon/gba-patches), in `fullscreen/`, one folder per game, with its source.
- **GBA DS** leaves the game screen alone, and still shows the bar on the second screen. This is a small, shared change. It knows nothing about the game's scenes.

| | |
|---|---|
| Code | `src/emu.c`: `emu_full_find` (the marker), `emu_hud_full` (the HUD drawn from memory). `src/hud.c`: `hud_setup`. `src/profiles.h`: `hud.fullObjs` |
| Tests | the game's own cases with the patch beside the ROM (`gsh-*-patch-fullscreen`); the patches are in the fixtures' `patches/` |

## The marker

32 bytes, on a 16-byte boundary, anywhere in the ROM. Numbers are little-endian.

| Offset | Size | |
|---|---|---|
| 0x00 | 16 | `GBADS-FULLSCREEN` |
| 0x10 | 4 | the address where the game keeps the HUD's BG0CNT, or 0 |
| 0x14 | 4 | the address of the HUD's sprites, as the game copies them to OAM (1 KB): the first of two lists |
| 0x18 | 4 | the address of a halfword whose lowest bit says which list is on screen |
| 0x1C | 2 | how far apart the two lists are, in bytes |
| 0x1E | 1 | version: 1 |
| 0x1F | 1 | 0 |

A UPS patch hides the marker, so use an IPS or BPS.

## What GBA DS does with it

As a game with a moved HUD starts, GBA DS looks for the marker in the ROM as it is played. When it's there:

1. The game screen keeps every row and layer. `hud.rowsBlack` and the HUD's rows (`hud.rows`) no longer take anything off it.
2. The second screen's HUD is drawn from memory: BG0 with the BG0CNT the marker points to, at no scroll, and the sprites in the list that is on. The game's own writes to the screen's registers don't reach it.
3. The profile's `hud.fullObjs` says which sprites in that list are the HUD's.

The rest of the profile works as before: when the HUD shows, when it's held, and what's behind it.

With 0 for the BG0CNT, only the first step applies. That is for a patch whose game's profile moves the HUD in another way. The next two words are then the game's own, for its profile to read (`profilesFull`), and its rules file says what they are. Klonoa: Empire of Dreams: the second word is where the game keeps its strip's map.

## Adding one

1. Make the patch, with the marker, and put it in the patch collection on a branch. On its `main`, GBA DS offers it to players.
2. Write the game's rule, then its `fullObjs` if the HUD has sprites.
3. Add the patch to [patches.md](patches.md), and the results to the game's Mods row, then run `tools/make_dumps.py`.
4. Add cases with the patch: the second screen must look the same as without it.

## Not covered

- **The 3DS.** Its core (armGBA) draws whole frames and has no HUD from memory yet. With a patch on there, the second screen's HUD would be wrong.
- A HUD on another layer than BG0, or with a scroll.
