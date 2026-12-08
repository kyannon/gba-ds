# Max Payne

| | |
|---|---|
| Releases | `BMEE` USA · `BMEP` Europe (Max Payne Advance: English, French, German) |
| Dumps | `BMEE` cartridge `296e1092` (tested) · `BMEP` cartridge `7d902b62` (tested) |
| Profile | `src/profiles.c`: the `BMEE` entry (a logo-only game with a HUD split); `BMEP` is a variant of it (`mp_eur`: its logo after the language screen), the same code |
| Tests | `tests/regress/max-payne.json` (`tools/regress.py max-payne`) |
| Toggle | `none`: one picture, the HUD (GEN-14) |
| Status | supported (new; Part 1's first chapter in all three modes, dying and Continue Game, the pause and the menus checked) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list max-payne`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Max Payne is played from above at an angle, with its HUD drawn over the scene along the bottom: at the left the **health figure** (white, filling with red as Max is hurt), the **bullet-time hourglass** and, once Max has some, the **painkillers** with their count; at the right the **ammo** (in the gun / in reserve) over the **weapon's name**. New York Minute mode adds its **timer** at the top right. The game has no map or status screen of its own to open (its pause is a three-line box), so the HUD itself is what moves.

- **The HUD moves over, twice as big (Philosophy 1 and 2; the size an exception, 6).** The owner asked for the HUD along the bottom of the second screen at twice its size, otherwise where the game has it, and the logo at half its size at the top (Dec 8, 2026). The pieces are what the player glances at while shooting; on their own screen they stop covering the floor Max walks on. Checked with every weapon, the most ammo (255 / 300, Dual Ingram, the widest) and nine painkillers: at twice the size the left group and the right one are 32 pixels apart, and nothing is left on the game screen.
- **The logo half as big, near the top (Philosophy 4; the size an exception, 6).** Under the HUD the logo is at half its size, centred, just below where New York Minute's timer is, so it never meets it in any mode or release (the owner's choice, Dec 8, 2026: Europe's longer MAX PAYNE ADVANCE reached the timer at the very top). The logo alone, outside play, keeps its own size (GEN-1).
- **What you read or act on stays on the game screen (Philosophy 2).** The message boxes ("I'd have to look for him") and the weapon wheel L opens are drawn with the HUD's sprites but stay where the action is.
- **Anywhere the HUD isn't drawn, the logo (Philosophy 2).** The owner asked for logo-only outside play.

## Rules

**MP-1. Logo.** The logo is the title menu's red lettering (BG0 alone: MAX PAYNE in the USA, MAX PAYNE ADVANCE in Europe), without Max, the city or the menu. USA: A at frame 1100 skips the opening comic to the menu, taken 150 frames later. Europe: A at frame 700 picks English on the language screen, A 600 frames later skips the comic, taken 300 frames after that.

**MP-2. Everywhere but play: the logo.** From power-on through the licence, Rockstar and Möbius screens, Europe's language screen, the opening comic, the menus (New Game, Choose Level and its modes, parts and chapters, Options, Extras), a chapter's comic pages, the pause box, and the Continue Game screen after Max dies, the second screen shows the logo at its own size, on dark grey. Within about two fifths of a second of the HUD going (the pause, the end of a chapter), the logo is back.

**MP-3. Play: the HUD twice as big along the bottom.** While the game draws its HUD (in Fugitive, DOA and New York Minute; a message box up or not; the weapon wheel open or not; Max falling as he dies), the HUD leaves the game screen and is on the second screen at twice its size, on black: the health figure, the hourglass and the painkillers with their count as one group, its left edge 4 pixels in as the game has it; the ammo and the weapon's name as the other, their right edge at 237 as the game has it (a melee weapon has its name only). Both groups' bottoms are on row 157, the game's lowest HUD row. *An exception (Philosophy, 6): the HUD drawn twice as big.*

**MP-4. Play: the logo half as big above the HUD.** With the HUD of MP-3, the logo is at half its size (each pixel the average of the four it covers), centred across the screen in rows 32-47, at full strength. *An exception (Philosophy, 6): the logo at half its size (GEN-1).*

**MP-5. New York Minute's timer at the top right.** In New York Minute, the timer ("00:46") leaves the game screen and is on the second screen at twice its size, its right edge at 237 and its top at the screen's top, as the game has it at its own size. The logo (MP-4) is below it.

**MP-6. The game screen.** In play only the HUD's pieces of MP-3 and MP-5 leave the game screen; the scene, Max and the enemies, the message boxes at the top and the weapon wheel are as the game draws them. Elsewhere the game screen is untouched.

## Addresses

Both releases have the same HUD (checked on each):

- The HUD is sprites, priority 0, drawn only in play; their tiles change with what's shown (New York Minute's ammo and timer, the wheel's hourglass), so the profile knows them by where they are. The bottom band (top-left corners in rows 104-159): the health figure 16x32 at 2,120 (shape 2, size 2: what turns the HUD on, MP-3), the hourglass 8x32 at 18,130, the painkillers' bottle and count beside it (from about 26,130), the ammo (32x16 pieces from 142 to 238, rows 126-141) and the weapon's name (rows 142-157). New York Minute's timer: 8x16 pieces at 195-234, rows 0-15.
- Priority 0 too, and left on the game screen: the message boxes (64x32, 32x32 and 8x32 pieces from 10,10) and the weapon wheel (16x16 pieces from about 20,14 to 130,60). The scene's sprites (Max at about 152,84, his shadow, enemies) are priority 1 and below.
- `DISPCNT` is 0x1E40 in play (mode 0, BG1-3 and sprites); the title menu 0x1F41.
- A byte of the game's own step through its screens: USA `0x0200381E` (menus 7, comics and message boxes 6, play 5, pause 22, loading 1, 8, 10, 12, 13, 16), Europe `0x0200382A` with other values (menu 12, comic 6, play 3, pause 21). Not read by the profile: the HUD's own sprite says play in both.
- From the cheat file and the harness (USA, Part 1's first chapter): painkillers `0x02000034`, levels unlocked `0x02000030` (0x1F: every part and mode), bullet time `0x02005355`, health `0x0200C554`, the weapons held `0x0200C614` (14 bytes) and their ammo `0x0200C5F4` (7 x 4 bytes; these last three move from level to level); New York Minute's clock `0x02006B18` (frames, 16 bits) and `0x02006B20` (seconds). Not read by the profile.
- Weapons: L held opens the wheel; L and a direction picks.

## Not covered yet

- **Later chapters and Parts 2 and 3, the end of a chapter, the credits**: not reached. The HUD is the same sprites in every level seen (Part 1's first chapter in all three modes).
- **DOA mode**: reached in the menus, not played; the HUD is expected to be the same as Fugitive's.
- **A message box or anything else reaching the bottom band** (rows 104 and below) would go to the second screen with the HUD; none seen.
- **Options and Extras**: the logo, as every menu (MP-2), not shot.

## For the merge

Changelog line (New games): **Max Payne** (USA) and **Max Payne Advance** (Europe): in play, the HUD (health, bullet time, painkillers, ammo and weapon, and New York Minute's timer) moves to the second screen at twice its size, with the game's logo above it; the logo everywhere else.

Wiki (`wiki/Supported-games.md`), table row: Max Payne | USA, Europe (Max Payne Advance) | the HUD at twice its size in play, the logo elsewhere.

Wiki section:

### Max Payne

In play, the HUD leaves the game screen and goes along the bottom of the second screen at twice its size: the health figure, the bullet-time hourglass and the painkillers at the left, the ammo and the weapon's name at the right, and in New York Minute the timer at the top right. The game's logo sits above them at half its size. Message boxes and the weapon wheel stay on the game screen. Everywhere else (menus, comics, the pause box, Continue Game) the second screen shows the logo.
