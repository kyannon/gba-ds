# Street Fighter Alpha 3 (Street Fighter Zero 3 Upper in Japan)

| | |
|---|---|
| Releases | `AZUE` USA · `AZUP` Europe · `AZUJ` Japan (Street Fighter Zero 3 Upper) |
| Dumps | `AZUE` cartridge `80b707c2` (tested) · `AZUP` cartridge `93c5cf69` (tested) · `AZUJ` cartridge `8d5d0eab` (tested) |
| Profile | `src/profiles.c`: the `AZUE` entry; `AZUP` (`sfa3_eur`: Ubi Soft's logo before its title) and `AZUJ` (`sfa3_jpn`: its own title) are variants of it, the same HUD and VS screen |
| Tests | `tests/regress/street-fighter-alpha-3.json` (`tools/regress.py street-fighter-alpha-3`) |
| Toggle | `none`: one picture, nothing to turn (SFA-3) · GEN-14 |
| Status | being added (branch `game/street-fighter-alpha-3`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list street-fighter-alpha-3`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Asked what the game would have put on a second GBA screen: Street Fighter Alpha 3 is a one-on-one fighting game. Its one piece of live information is the fight's HUD: each fighter's health bar, guard meter, portrait and name, the timer, the score and the rounds won at the top, and each fighter's -ism gauge (its level, MAX, GO!, CHARGE, FULL) at the bottom. It has no status screen, map or move list to open on a hidden copy. Its fighting-game cousins on the DS and 3DS mostly turned the bottom screen into touch buttons for moves or a move list to tap (Super Street Fighter IV 3D Edition, Dead or Alive: Dimensions, BlazBlue: Continuum Shift II), which GBA DS doesn't do (Philosophy, 5); Super Smash Bros. for Nintendo 3DS moved its damage meters there, which is what this game gets.

- **In a fight: the HUD moves over (Philosophy, 1 and 2).** The bars and gauges are information, read at a glance; moved to the second screen they no longer cover the top and bottom of the stage, where fighters jump and sweep. They go together, as the game lays them out: the top block at the top, the gauges at the bottom. The model is Godzilla: Domination!'s bars (GZD-3) and Car Battler Joe's meters (CBJ-5).
- **What's said to the player stays (Philosophy, 2).** ROUND, the dare line, FIGHT, the hit counter, KNOCKOUT, SPECIAL FINISH, PERFECT, the round's bonus tally and the pause box are drawn in the middle of the screen, over the fight: they stay on the game screen, where the player is looking.
- **Behind the HUD, the VS screen (an exception, the owner's choice, Dec 8, 2026).** The two fighters' portraits, the bar and the VS emblem from the VS screen shown before the fight, kept for the fight, the HUD's bars and gauges over them (SFA-6). It breaks principle 2 a little (a picture held from before, mostly decoration: the HUD's own portraits and names already say who's fighting), as Breath of Fire's party overview (BOF-5) and Custom Robo GX's arena map (CRGX-3, CRGX-4) do, and earns its place twice: the second screen is the fight's own card rather than an idle logo, and the -ism gauges, which the game draws as outlines for its stages to show through, have a picture behind them again instead of black.
- **Everywhere else: the logo (Philosophy, 2).** The menus, the player and -ism select, Arcade's profile and the opponent's map, the VS screen itself, the win and lose quotes, the continue count and the demo fights have nothing live to show.

## Rules

**SFA-1. Logo.** The logo is the title's lettering: STREET FIGHTER, ALPHA (Japan: ZERO) in its white board with the letters in the title's yellow, the 3 and its arrow, as the series' own logo has them; not the (R) beside the arrow's tail, PRESS START, the copyright lines or the yellow round the lettering.

**SFA-2. Outside fights: the logo.** From power-on through the company screens (Capcom, Crawfish, and Ubi Soft in Europe), the title, the demo fights the game plays by itself after it, the Mode menu (Single, VS, Training, Option, Score Ranking), the player select, the -ism and speed select, Arcade's profile ("Personal data") and the opponent's map, the VS screen, the win and lose quotes and the continue count, the second screen shows the logo, idle (GEN-1). No captures are tried.

**SFA-3. Fights: the HUD on the second screen.** From the fight's first frame (as the stage fades in) to the end of its last round, the fight's HUD leaves the game screen and is on the second screen, at its own size, each piece where the game puts it: at the top (rows 0-31) both fighters' health bars and guard meters, their portraits and names, the timer, the score and the rounds won; at the bottom (rows 128-159) both -ism gauges with their labels, levels and words (MAX, GO!, CHARGE, FULL, the per cent). Nothing of the fighters goes with them: not their sprites, shadows, dust or sparks, wherever they are (a player's report, Europe, Dec 8, 2026: pieces of the fighters showed among the gauges). Behind them, the VS screen from before the fight (SFA-6), or, until there's been one, black with the logo at full strength between the blocks, seven eighths of its size so it fits (rows 35-126) (GEN-1). The game's Training mode is a fight too (its timer shows ∞).

**SFA-4. The game screen in a fight.** The game screen shows the stage and the fighters, their shadows and everything they throw, without the HUD; what the game writes in the middle of the screen (ROUND, the dare line and the seconds left before it, FIGHT, the hit counter and GOOD!, KNOCKOUT, SPECIAL FINISH, PERFECT, the round's bonus tally of VITAL, TIME VITAL and SCORE) stays where it is.

**SFA-5. Paused.** START in a fight shows the pause box (1P PAUSE, Continue, Button Config, Mode Menu) on the game screen, which the game shows without its HUD; the HUD stays on the second screen as it was, and so does the VS card. START again (or Continue): the fight goes on, nothing on the second screen changes but the HUD moving again. *Known issue:* a state saved while paused shows the logo, idle, until the pause ends: there's no HUD picture from before to keep.

**SFA-6. The VS screen behind the HUD (an exception, see "Why these screens").** When the game shows its VS screen before a fight (Arcade, Training and the other modes that show one), the second screen takes it the first frame its VERSUS bar and its VS emblem are both in place, and from the fight's first frame it's the second screen's whole picture, at its own size, behind the HUD (SFA-3): the two fighters' portraits filling each side, the world map between them, the orange bar down the middle and the big VS emblem across it, with the health bars and the -ism gauges drawn over them where the game puts them (the owner's request, Dec 8, 2026: the gauges, drawn for the stage behind them, are lost on black). Two things of the VS screen are left out: VERSUS's letters down the bar, painted out in the bar's own orange so it's plain (the owner's request), and the -ism names and the blue stripes along its bottom, which would sit under the gauges. It stays until the next VS screen. It's kept in GBA DS's states; a fight started from a state without it (a state from another emulator, or one saved before this) has the logo between the HUD's blocks, on black, until the next VS screen.

**SFA-7. Every release.** Europe and Japan follow the same rules as the USA release: the same HUD, VS screen and pause. Europe's title comes after Ubi Soft's logo; Japan's logo is its own title's (STREET FIGHTER ZERO 3, SFA-1), and its -ism gauges read Z-ISM.

## Addresses

All three releases (the same address and registers): `0x02000199` is 0x20 from a fight's first frame until its win quote is over and 0 on every other screen, the demo fights included. A fight's HUD is BG0 at priority 1, its map at screen base 5 or 6 (the game takes either, fight by fight: BG0CNT 0x0541 or 0x0641; the probes mask priority, 0x0003 = 1, and the screen base, 0x1F00 from 0x0500 to 0x0600), with the rest of the stage on BG1-3, mode 0 with every layer on (DISPCNT 0x1F40). Paused, BG0 shows the pause box from the next screen base at priority 0 (0x0640 or 0x0740), the HUD's map left as it was. The win quote's BG0 is at base 8 (0x0841), the VS screen's 0xC64B (base 6, priority 3), the menus' 0x400B.

The HUD's sprites are palette 0 with tiles 0 to 95 (the bars' fills, the guard meters, the timer at tile 44, the gauges' fills and words), in the top rows (y 0-31) and the bottom ones (y 128 on), and the two portraits, 16 by 16 sprites with tiles 36 and 40 in the fighters' own palettes (and 6 when one flashes), at (0, 5) and (224, 5). The hit counter sits lower (y 32 on) and stays. The fighters, their shadows (palette 3, y 133) and their dust and sparks (palettes 6 and 7) take tiles from wherever the game has room, under 96 too (seen in Europe's Ryu against Sakura: shadows at tiles 56-86, dust at 48-72, a fighter's piece at 88-90), so the palette is what tells the HUD apart.

The VS screen's portraits are BG1, the world map BG2; its orange bar is columns 104-135 (0xFF6B00) from top to bottom, VERSUS's letters down it in 0x212194, and the VS emblem crosses it in rows 67-86 with that blue in its outline (`sfa3_vs_card` paints the letters out outside those rows); the bar and the emblem are sprites in palette 1, the -ism names (palettes 4 and 5, from row 126) and the blue stripes (2 and 3, row 139) are left out by drawing the frame again without sprites in palettes 2-5 from row 110. The VS screen's probes, all releases: VERSUS's letters 0x212194 at (120, 44) and (120, 94), the emblem's cyan 0x21FFFF at (128, 76) and its orange 0xFF6B00 at (136, 70), (100, 86) and (136, 86): all six hold from the frame the emblem lands (about 400 frames after Arcade's profile is skipped) and none before.

From the owner's Code Breaker codes (checked): the first fighter's health `0x02000818` (a byte, 0x90 full), -ism gauge `0x0200090E`; the second's `0x02004428` and `0x0200451E` (the structure 0x3C10 on). `0x02000268` and `0x0200035E` are a third fighter's (Dramatic Battle's partner). The tests' states set health to end a round.

The title (the logo, SFA-1) is up about frames 900-1320 (USA), 1260-1620 (Europe, after Ubi Soft) and 840-1200 (Japan) from power-on with no button pressed; its backdrop is 0xFFCE18.

## Not covered yet

- **VS Mode** (two players, link): can't be played without a second GBA. Its fights should follow SFA-3 to SFA-6.
- **Dramatic Battle** (two against one, a third health bar), **Survival**, **World Tour**, **Final Battle**: not reached. The same HUD is expected (SFA-3); whether Survival shows a VS screen before each fight isn't known: if it doesn't, the card of the fight before stays.
- **Training's own menu**: not found (START and SELECT didn't open it); its fights follow SFA-3.
- **The endings, credits, Option and Score Ranking**: not reached past the menu; the logo is expected (SFA-2).

## For the merge

**Changelog** (New games):

- **Street Fighter Alpha 3** (USA, Europe and Japan's Street Fighter Zero 3 Upper): in a fight, the health bars, guard meters, timer, portraits and score move to the top of the second screen and the -ism gauges to its bottom, where the game draws them, over the VS screen from just before the fight: the two fighters' portraits, the bar and the VS emblem. ROUND, FIGHT, the hit counter, KNOCKOUT and the pause box stay on the game screen, which is left clear for the fight. Everywhere else (the menus, the select screens, the VS screen, the win quotes, the demo fights) the logo. Known: a state saved while paused shows the logo until you unpause. Not yet tried: VS Mode, Dramatic Battle, Survival, World Tour and the endings.

**Supported games** (table row):

| Street Fighter Alpha 3 | `AZUE` `AZUP` `AZUJ` (Japan: Street Fighter Zero 3 Upper) | in a fight: the health bars, timer and -ism gauges, over the VS screen from before it | |

**Supported games** (section):

## Street Fighter Alpha 3

The USA and European releases, and the Japanese one (Street Fighter Zero 3 Upper).

- **In a fight** (Arcade, Training), the HUD moves to the second screen: both health bars and guard meters, the portraits and names, the timer, the score and the rounds won at the top, and both -ism gauges at the bottom, each where the game puts it. The stage on the game screen is clear of them.
- Behind them, the VS screen the game shows before the fight, kept for the fight: the two fighters' portraits, the bar and the VS emblem. Until there's been one (a state loaded in the middle of a fight), the logo between them on black.
- ROUND, FIGHT, the hit counter, KNOCKOUT, PERFECT, the round's bonus tally and the pause box stay on the game screen. Paused, the HUD stays on the second screen as it was.
- Everywhere else (the title, the menus, the player and -ism select, Arcade's profile and map, the VS screen, the win and lose quotes, the continue count, the demo fights) the second screen shows the logo: the title's lettering.
- Known: loading a state saved while the game is paused shows the logo until you unpause. VS Mode, Dramatic Battle, Survival, World Tour and the endings haven't been tried yet.
