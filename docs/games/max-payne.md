# Max Payne

| | |
|---|---|
| Releases | `BMEE` USA · `BMEP` Europe (Max Payne Advance: English, French, German) |
| Dumps | `BMEE` cartridge `296e1092` (tested) · `BMEP` cartridge `7d902b62` (tested) |
| Profile | `src/profiles.c`: the `BMEE` entry (a logo-only game with a HUD split); `BMEP` is a variant of it (`mp_eur`: its logo after the language screen), the same code |
| Tests | `tests/regress/max-payne.json` (`tools/regress.py max-payne`) |
| Toggle | `none`: one picture, the HUD (GEN-14) |
| Status | supported since v1.9.1 (tried on the device through four builds, Dec 8-10, 2026, the last played to level 3 with no faults; cases from Part 1's first chapter in all three modes, a doorway, dying and Continue Game, the pause, the menus, and Europe's levels 2 and 3) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list max-payne`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Max Payne is played from above at an angle, with its HUD drawn over the scene along the bottom: at the left the **health figure** (white, filling with red as Max is hurt), the **bullet-time hourglass** and, once Max has some, the **painkillers** with their count; at the right the **ammo** (in the gun / in reserve) over the **weapon's name**. New York Minute mode adds its **timer** at the top right. The game has no map or status screen of its own to open (its pause is a three-line box), so the HUD itself is what moves.

- **The HUD moves over, twice as big (Philosophy 1 and 2; the size an exception, 6).** The owner asked for the HUD along the bottom of the second screen at twice its size, otherwise where the game has it (Dec 8, 2026). The pieces are what the player glances at while shooting; on their own screen they stop covering the floor Max walks on. Checked with every weapon, the most ammo (255 / 300, Dual Ingram, the widest) and nine painkillers: at twice the size the left group and the right one are 32 pixels apart, and nothing is left on the game screen.
- **The title menu's picture behind the HUD (Philosophy 4, GEN-29; the owner's choice, Dec 22, 2026).** The HUD is a few pale figures; on black it looked unfinished, and the rooms' own floors compete with it. The title's portrait and skyline are the game's own, dark where the HUD sits, and need no logo beside them. New York Minute's timer takes the corner the logo had.
- **Steady through the pause and doorways (Philosophy 2).** The game hides its HUD while paused and fades it with the scene through doorways; on the second screen it stays as it was, so nothing there changes while the player isn't playing or the game screen is black (the owner's report on the first build).
- **What you read or act on stays on the game screen (Philosophy 2).** The message boxes ("I'd have to look for him") and the weapon wheel L opens are drawn with the HUD's sprites but stay where the action is.
- **Outside play, the logo (Philosophy 2).** The owner asked for logo-only outside play; the pause counts as play.

## Rules

**MP-1. Logo.** The logo is the title menu's red MAX PAYNE (BG0 alone), without Max, the city or the menu; in Europe, whose title reads MAX PAYNE ADVANCE, only MAX PAYNE, so both releases have the same logo (the owner's choice, Dec 8, 2026). Around the lettering it's clear, with nothing of the title's backdrop colour in its edges: drawn smoothly scaled (the game list), the lettering has no purple rim (until Dec 8, 2026's second build the clear pixels kept the title's magenta backdrop, which showed round the letters on the device; the logo is made again). USA: A at frame 1100 skips the opening comic to the menu, taken 150 frames later. Europe: A at frame 700 picks English on the language screen, A 600 frames later skips the comic, taken 300 frames after that. Its edge is cut and touched up by hand (`tools/logo_art.py`; the owner's notes, Dec 25 and 26, 2026): in Europe, the letters have a black outline, drawn by GBA DS.

**MP-2. Everywhere but play: the logo.** From power-on through the licence, Rockstar and Möbius screens, Europe's language screen, the opening comic, the menus (New Game, Choose Level and its modes, parts and chapters, Options, Extras), a chapter's comic pages and the Continue Game screen after Max dies, the second screen shows the logo at its own size, on dark grey. Within about two fifths of a second of the HUD going (the end of a chapter), the logo is back. The pause is play (MP-3). (Until Dec 8, 2026's second build the pause box showed the logo too.)

**MP-3. Play: the HUD twice as big along the bottom, over the title screen's picture.** While the game draws its HUD (in Fugitive, DOA and New York Minute; a message box up or not; the weapon wheel open or not; Max falling as he dies), the HUD leaves the game screen and is on the second screen at twice its size (GEN-29): the health figure, the hourglass and the painkillers with their count as one group, its left edge 4 pixels in as the game has it; the ammo and the weapon's name as the other, their right edge at 237 as the game has it (a melee weapon has its name only). Both groups' bottoms are on row 157, the game's lowest HUD row. Behind it is the title menu's own picture, held still at 55% of its brightness: the clouds, the city's skyline, Max's portrait and the red glow, in each release from its own title menu. The title, the menu, the Select prompt and the black band along the picture's top are left out, with the clouds and the picture behind them in their place, so both releases look alike; the slightly darker line across it at row 77 is the game's own. It's made once, when the logo is (MP-1): for the few seconds that takes the first time the game is started, the HUD is on black. The HUD stays as it was, unchanged, while the game is paused (START's pause box: the game hides its HUD then), so it never blinks or gives way to the logo then (the owner's report, Dec 8, 2026: until the second build the pause showed the logo). Through a doorway the HUD and the picture behind it fade out and back in with the game screen, as dark as it is at every moment, as every moved HUD does (GEN-30; the owner's decision, Dec 24, 2026: from Dec 8, 2026 until then they stayed lit through it). Only the HUD's own pieces move, each known by its place and shape; the things lying on the floor along the bottom of the scene (a dropped gun, a body, a pickup), which the game draws like the HUD in some rooms, stay on the game screen (the owner's report, Dec 9, 2026: in the subway's control room a rifle, a shotgun and part of a body went to the second screen beside the HUD, at twice their size). That includes the flash the game draws over the health figure while Max is being hit (the owner's report, Dec 10, 2026: until the fourth build it stayed on the game screen, in Max Payne Advance), the part of it at the figure's left too, and the figure and the rest of the HUD don't move for it (until Jan 1, 2027 that part, a thin red line, showed at the bottom left of the game screen). An explosion that flashes the whole game screen red changes nothing on the second (until Jan 1, 2027 it went dark for it). (Until Dec 22, 2026: over black.)

**MP-4. No logo in play.** While the HUD is on the second screen there is no logo there: MP-3's picture is its backdrop (GEN-29). (Until Dec 22, 2026 the logo was at the top left, at its own size.)

**MP-5. New York Minute's timer at the top left.** In New York Minute, the timer ("00:46") leaves the game screen and is on the second screen at twice its size, in the top left corner, as far in from the edges as the HUD is (its figures from 4 pixels in, row 2 down). (Until Dec 22, 2026: at the top right, with the logo at the other end of the row.)

**MP-6. The game screen.** In play only the HUD's pieces of MP-3 and MP-5 leave the game screen; the scene, Max and the enemies, the things on the floor wherever they are, the message boxes at the top, the weapon wheel and the pause box are as the game draws them. Coming back from the pause, the HUD never shows on the game screen, not for a frame (until Dec 8, 2026's second build it did for one, as the pause had turned the HUD off). Elsewhere the game screen is untouched. Quitting from the pause box, the HUD and the picture behind it fade out with the game screen, and the logo in with the menu (GEN-30).

## Addresses

Both releases have the same HUD (checked on each):

- The HUD is sprites, priority 0, drawn only in play; their tiles change with what's shown (New York Minute's ammo and timer, the wheel's hourglass, past a door), so the profile knows each piece by the exact place of its top-left corner and its shape, the same in every state seen (both releases, every mode, the wheel, past a door, the owner's report):

  | piece | top-left | shape |
  |---|---|---|
  | health figure (turns the HUD on) | 2,120 | 16x32 |
  | the figure's hurt flash, over it while Max is hit (palette 1) | 0,120 · 8,120 · 0,136 · 8,136 | 8x16 |
  | hourglass | 18,130 | 8x32 |
  | painkillers' bottle | 26,131 | 8x16 |
  | painkillers' count | 36,139 | 8x8 |
  | weapon's name | 142,142 · 174,142 · 206,142 | 32x16 |
  | ammo | 158,126 · 190,126 | 32x16 |
  | ammo's last piece | 222,126 | 16x16 |
  | New York Minute's timer | 195-227, rows 0-3 | 8x16 |

- In some rooms (the subway's control room) the scene's things are priority 0 too, and lie in the same rows: the owner's report had a 16x8 at 60,132 and 123,138 and a 32x32 at 101,106 (a rifle, a shotgun, a body). Until Dec 9, 2026's third build the profile took every priority-0 sprite in rows 104-159.
- Also priority 0 and left on the game screen: the message boxes (64x32, 32x32 and 8x32 pieces from 10,10) and the weapon wheel (16x16 pieces from about 20,14 to 130,60). The scene's sprites (Max at about 152,84, his shadow, enemies) are mostly priority 1 and below, but not in every room (above).
- `DISPCNT` is 0x1E40 in play (mode 0, BG1-3 and sprites); the title menu 0x1F41.
- START's pause box is priority 0 sprites across rows 68-92, the first in OAM slot 0: a 32x16 at 0,68 (attributes 0x4044 / 0x4000), where in play slot 0 is the health figure (0x8078 / 0x8002). Checked paused in every play state (both releases, New York Minute, a message box, the wheel, past a door); the frame after START again, the figure is back. The profile keeps the HUD on (`stay`) and its picture held (`freezeOr`) while it's there (MP-3).
- A doorway: the game steps its palettes down to black over 7 frames, holds black about 10 (the HUD's sprites stay in OAM), and steps back up; `DISPCNT` and the blend registers don't change. The HUD's white, OBJ palette 0 entry 15 (`0x0500021E`), is 0x7BDE in play and below it only then, but for an explosion's flash, which takes its green and blue away and leaves the red (0x001E): how dark it is goes by the strongest of the three (not in bullet time, firing, low health, SELECT, nor the dying fade, which is the blend registers'): the HUD's picture is held while it's below (`freeze`, MP-3).
- A byte of the game's own step through its screens: USA `0x0200381E`, Europe `0x0200382A`: menus 7 / 12, comics 6, play 5 or 3 (3 past a door), paused 21 to 27 depending on where. Its values aren't one per screen, so the profile doesn't read it.
- From the cheat file and the harness (USA, Part 1's first chapter): painkillers `0x02000034`, levels unlocked `0x02000030` (0x1F: every part and mode), bullet time `0x02005355`, health `0x0200C554`, the weapons held `0x0200C614` (14 bytes) and their ammo `0x0200C5F4` (7 x 4 bytes; these last three move from level to level); New York Minute's clock `0x02006B18` (frames, 16 bits) and `0x02006B20` (seconds). Not read by the profile.
- Weapons: L held opens the wheel; L and a direction picks.

## Not covered yet

- **Later levels, the end of a chapter, the credits**: a recorded run of Europe's release (Jan 1, 2027) plays the whole game, every weapon and the closing scene; the USA's release has the same code and was played to level 3.
- **DOA mode**: reached in the menus, not played; the HUD is expected to be the same as Fugitive's.
- **A HUD piece the game draws somewhere new** (a place or shape not in the Addresses table, as the hurt flash was until build 4) would stay on the game screen: every one seen is listed. The HUD split's 12 sprite rules are all in use; the weapon name's three can be made one to make room.
- **Options and Extras**: the logo, as every menu (MP-2), not shot.
