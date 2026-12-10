# Max Payne

| | |
|---|---|
| Releases | `BMEE` USA · `BMEP` Europe (Max Payne Advance: English, French, German) |
| Dumps | `BMEE` cartridge `296e1092` (tested) · `BMEP` cartridge `7d902b62` (tested) |
| Profile | `src/profiles.c`: the `BMEE` entry (a logo-only game with a HUD split); `BMEP` is a variant of it (`mp_eur`: its logo after the language screen), the same code |
| Tests | `tests/regress/max-payne.json` (`tools/regress.py max-payne`) |
| Toggle | `none`: one picture, the HUD (GEN-14) |
| Status | supported (new; tried on the device through four builds, Dec 8-10, 2026, the last played to level 3 with no faults; cases from Part 1's first chapter in all three modes, a doorway, dying and Continue Game, the pause, the menus, and Europe's levels 2 and 3) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list max-payne`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Max Payne is played from above at an angle, with its HUD drawn over the scene along the bottom: at the left the **health figure** (white, filling with red as Max is hurt), the **bullet-time hourglass** and, once Max has some, the **painkillers** with their count; at the right the **ammo** (in the gun / in reserve) over the **weapon's name**. New York Minute mode adds its **timer** at the top right. The game has no map or status screen of its own to open (its pause is a three-line box), so the HUD itself is what moves.

- **The HUD moves over, twice as big (Philosophy 1 and 2; the size an exception, 6).** The owner asked for the HUD along the bottom of the second screen at twice its size, otherwise where the game has it (Dec 8, 2026). The pieces are what the player glances at while shooting; on their own screen they stop covering the floor Max walks on. Checked with every weapon, the most ammo (255 / 300, Dual Ingram, the widest) and nine painkillers: at twice the size the left group and the right one are 32 pixels apart, and nothing is left on the game screen.
- **The logo at the top left (Philosophy 4; the place an exception, 6).** Under the HUD the logo is at its own size in the top left corner, lined up with the HUD's left group, with New York Minute's timer at the other end of the row (the owner's choice, Dec 8, 2026, the second build; the first had it half as big in the middle). Europe's MAX PAYNE ADVANCE is cut to MAX PAYNE so the two releases match. The logo alone, outside play, is centred as usual (GEN-1).
- **Steady through the pause and doorways (Philosophy 2).** The game hides its HUD while paused and fades it with the scene through doorways; on the second screen it stays as it was, so nothing there changes while the player isn't playing or the game screen is black (the owner's report on the first build).
- **What you read or act on stays on the game screen (Philosophy 2).** The message boxes ("I'd have to look for him") and the weapon wheel L opens are drawn with the HUD's sprites but stay where the action is.
- **Outside play, the logo (Philosophy 2).** The owner asked for logo-only outside play; the pause counts as play.

## Rules

**MP-1. Logo.** The logo is the title menu's red MAX PAYNE (BG0 alone), without Max, the city or the menu; in Europe, whose title reads MAX PAYNE ADVANCE, only MAX PAYNE, so both releases have the same logo (the owner's choice, Dec 8, 2026). Around the lettering it's clear, with nothing of the title's backdrop colour in its edges: drawn smoothly scaled (the game list), the lettering has no purple rim (until Dec 8, 2026's second build the clear pixels kept the title's magenta backdrop, which showed round the letters on the device; the logo is made again). USA: A at frame 1100 skips the opening comic to the menu, taken 150 frames later. Europe: A at frame 700 picks English on the language screen, A 600 frames later skips the comic, taken 300 frames after that.

**MP-2. Everywhere but play: the logo.** From power-on through the licence, Rockstar and Möbius screens, Europe's language screen, the opening comic, the menus (New Game, Choose Level and its modes, parts and chapters, Options, Extras), a chapter's comic pages and the Continue Game screen after Max dies, the second screen shows the logo at its own size, on dark grey. Within about two fifths of a second of the HUD going (the end of a chapter), the logo is back. The pause is play (MP-3). (Until Dec 8, 2026's second build the pause box showed the logo too.)

**MP-3. Play: the HUD twice as big along the bottom.** While the game draws its HUD (in Fugitive, DOA and New York Minute; a message box up or not; the weapon wheel open or not; Max falling as he dies), the HUD leaves the game screen and is on the second screen at twice its size, on black: the health figure, the hourglass and the painkillers with their count as one group, its left edge 4 pixels in as the game has it; the ammo and the weapon's name as the other, their right edge at 237 as the game has it (a melee weapon has its name only). Both groups' bottoms are on row 157, the game's lowest HUD row. It stays as it was, unchanged, while the game is paused (START's pause box: the game hides its HUD then) and while the game fades out and back in through a doorway, so it never blinks, dims or gives way to the logo then (the owner's report, Dec 8, 2026: until the second build the pause showed the logo and the HUD faded with the doorway). Only the HUD's own pieces move, each known by its place and shape; the things lying on the floor along the bottom of the scene (a dropped gun, a body, a pickup), which the game draws like the HUD in some rooms, stay on the game screen (the owner's report, Dec 9, 2026: in the subway's control room a rifle, a shotgun and part of a body went to the second screen beside the HUD, at twice their size). That includes the flash the game draws over the health figure while Max is being hit (the owner's report, Dec 10, 2026: until the fourth build it stayed on the game screen, in Max Payne Advance). *An exception (Philosophy, 6): the HUD drawn twice as big.*

**MP-4. Play: the logo at the top left.** With the HUD of MP-3, the logo is at its own size at the top left, 4 pixels in from the left and the top as the HUD's left group is, at full strength; New York Minute's timer is clear of it at the right (the owner's choice, Dec 8, 2026; until the second build: half its size, centred, in rows 32-47). *An exception (Philosophy, 6): the logo in the corner rather than centred (GEN-1).*

**MP-5. New York Minute's timer at the top right.** In New York Minute, the timer ("00:46") leaves the game screen and is on the second screen at twice its size, its right edge at 237 and its top at the screen's top, as the game has it at its own size. The logo (MP-4) is at the other end of the row.

**MP-6. The game screen.** In play only the HUD's pieces of MP-3 and MP-5 leave the game screen; the scene, Max and the enemies, the things on the floor wherever they are, the message boxes at the top, the weapon wheel and the pause box are as the game draws them. Coming back from the pause, the HUD never shows on the game screen, not for a frame (until Dec 8, 2026's second build it did for one, as the pause had turned the HUD off). Elsewhere the game screen is untouched.

## Addresses

Both releases have the same HUD (checked on each):

- The HUD is sprites, priority 0, drawn only in play; their tiles change with what's shown (New York Minute's ammo and timer, the wheel's hourglass, past a door), so the profile knows each piece by the exact place of its top-left corner and its shape, the same in every state seen (both releases, every mode, the wheel, past a door, the owner's report):

  | piece | top-left | shape |
  |---|---|---|
  | health figure (turns the HUD on) | 2,120 | 16x32 |
  | the figure's hurt flash, over it while Max is hit | 8,120 · 8,136 | 8x16 |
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
- A doorway: the game steps its palettes down to black over 7 frames, holds black about 10 (the HUD's sprites stay in OAM), and steps back up; `DISPCNT` and the blend registers don't change. The HUD's white, OBJ palette 0 entry 15 (`0x0500021E`), is 0x7BDE in play and below it only then (not in bullet time, firing, low health, SELECT, nor the dying fade, which is the blend registers'): the HUD's picture is held while it's below (`freeze`, MP-3).
- A byte of the game's own step through its screens: USA `0x0200381E`, Europe `0x0200382A`: menus 7 / 12, comics 6, play 5 or 3 (3 past a door), paused 21 to 27 depending on where. Its values aren't one per screen, so the profile doesn't read it.
- From the cheat file and the harness (USA, Part 1's first chapter): painkillers `0x02000034`, levels unlocked `0x02000030` (0x1F: every part and mode), bullet time `0x02005355`, health `0x0200C554`, the weapons held `0x0200C614` (14 bytes) and their ammo `0x0200C5F4` (7 x 4 bytes; these last three move from level to level); New York Minute's clock `0x02006B18` (frames, 16 bits) and `0x02006B20` (seconds). Not read by the profile.
- Weapons: L held opens the wheel; L and a direction picks.

## Not covered yet

- **Later levels, the end of a chapter, the credits**: played on the device to level 3 (Dec 10, 2026), with cases from levels 2 and 3 (Europe); beyond that not reached. The HUD is the same sprites in every level seen.
- **DOA mode**: reached in the menus, not played; the HUD is expected to be the same as Fugitive's.
- **A message box or anything else reaching the bottom band** (rows 104 and below) would go to the second screen with the HUD; none seen.
- **Options and Extras**: the logo, as every menu (MP-2), not shot.

## For the merge

Changelog line (New games): **Max Payne** (USA) and **Max Payne Advance** (Europe): in play, the HUD (health, bullet time, painkillers, ammo and weapon, and New York Minute's timer) moves to the second screen at twice its size, with the game's logo at the top left, and stays put while paused and through doorways; the logo everywhere else.

Wiki (`wiki/Supported-games.md`), table row: Max Payne | USA, Europe (Max Payne Advance) | the HUD at twice its size in play, the logo elsewhere.

Wiki section:

### Max Payne

In play, the HUD leaves the game screen and goes along the bottom of the second screen at twice its size: the health figure, the bullet-time hourglass and the painkillers at the left, the ammo and the weapon's name at the right, and in New York Minute the timer at the top right. The game's logo sits at the top left. The HUD stays as it is while the game is paused and while the screen fades through a doorway. Message boxes and the weapon wheel stay on the game screen. Everywhere else (menus, comics, Continue Game) the second screen shows the logo.
