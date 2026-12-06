# Godzilla: Domination! (Gojira: Kaijuu Dairantou Advance in Japan)

| | |
|---|---|
| Releases | `AG4E` USA · `AG4P` Europe · `AG4J` Japan |
| Dumps | `AG4E` cartridge `eade083f` (tested) · `AG4P` cartridge `7c43545e` (tested) · `AG4J` cartridge `3157a4fc` (tested) |
| Profile | `src/profiles.c`: the `AG4E` entry; `AG4P` (`gzd_eur`: the language screen before the title) and `AG4J` (`gzd_jpn`: its own title) are variants of it, the same HUD |
| Tests | `tests/regress/godzilla-domination.json` (`tools/regress.py godzilla-domination`) |
| Toggle | `none`: one picture, nothing to turn (GZD-3) · GEN-14 |
| Status | in progress (branch `game/godzilla-domination`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list godzilla-domination`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Asked what the game would have put on a second GBA screen: Godzilla: Domination! is a fighting game for two to four monsters in a city, seen from above at an angle. Its one piece of information is the battle's HUD: each monster's health bar with its name under or over it, in its own corner of the screen (the top two always, the bottom two with three or four monsters), and the round's timer at the top centre. The game has no status screen, map or pause menu of its own to open on the hidden copy.

- **In a battle: the bars move over (Philosophy, 1 and 2).** The bars are information, read at a glance; moved to the second screen they no longer cover the city's top and bottom, where monsters walk and buildings stand. They go together, as the game lays them out, each in its own corner, with the timer: nothing of the HUD is split between the screens. The logo sits between them at full strength (GEN-1: a live second screen). The model is Car Battler Joe's battle meters (CBJ-5).
- **What's said to the player stays (Philosophy, 2).** READY!, FIGHT!, PAUSE, WINNER! (YOU WIN! in Japan) and DEFEAT! are drawn in the middle of the screen, over the fight: they stay on the game screen, where the player is looking.
- **Everywhere else: the logo (Philosophy, 2).** The menus, the monster select, the news scenes of Story Mode, the results and Game Over have nothing live to show.

- **In a battle, the arena between the bars (an exception, the owner's request, Dec 5, 2026).** The whole city the battle is fought in, which the game never shows at once, made by a copy of the game from its own screens and shrunk to fit between the bars; on it, the coloured 1P, 2P, 3P and 4P tags the game puts on its battle results, each where that monster stands. It breaks principles 1, 2 and 4 (a picture smaller than the game's, made by GBA DS, with the game's tags put where it doesn't put them), as Baldur's Gate: Dark Alliance's maps and their red X do (BGD-10, BGD-11), and earns its place the same way: where everyone is in a fight that the game's screen follows only part of.

## Rules

**GZD-1. Logo.** The logo is the title's lettering, sprites taken alone: GODZILLA DOMINATION! with its ® (USA, and Europe after its language screen), without the blue rim round its black outline (the owner, Dec 5, 2026: on the second screen's black the outline itself doesn't show, which is fine), ゴジラ 怪獣大乱闘 アドバンス on its silver star with its ™ (Japan), without the grid of cyan lines behind Press Start, Press Start, the Licensed by Nintendo line or the monsters' picture behind.

**GZD-2. Outside battles: the logo.** From power-on through the company screens (Infogrames and Atari, or Atari Japan; WayForward), Europe's language screen, the title, the main menu (Story Mode, VS Mode, Custom Mode, Options) and its pages, Japan's choice of rules, the monster select, Custom Mode's four slots, Story Mode's news scenes, the VS screen before a battle, the battle results, Game Over (Continue / Quit) and the credits, the second screen shows the logo, idle (GEN-1). No captures are tried.

**GZD-3. Battles: the bars on the second screen.** From the battle's first frame (as the city fades in) to its last (as it fades out after the winner), the health bars, the monsters' names and the round's timer leave the game screen and are on the second screen, at their own size, each where the game puts it: the first monster's at the top left, the second's at the top right, a third's at the bottom left and a fourth's at the bottom right, the timer at the top centre; on black, with the arena between them (GZD-7), or the logo at full strength until the arena's ready (rows 38 to 124; Japan's taller logo 25 to 136). A monster knocked out loses its bar as the game takes it off; the others stay until the battle ends. They're the game's BG3 (rows 0 to 23 and 136 to 159), drawn there as it draws them, so they change as the game changes them (the bars going down, the timer counting).

**GZD-4. The game screen in a battle.** The game screen shows the city and everything in it without the bars: the monsters, their attacks, the buildings and vehicles, and what the game writes in the middle of the screen (READY!, FIGHT!, PAUSE, WINNER! or YOU WIN!, DEFEAT!), which stays where it is.

**GZD-5. Paused.** START in a battle shows PAUSE in the middle of the game screen (GZD-4); the bars stay on the second screen as they were. START again: the battle goes on, nothing on either screen changes but PAUSE going. *Known issue:* a state saved while paused and loaded as the game starts (or from the game list) has the bars on the game screen too until the pause ends: the game draws nothing new while paused, and the emulator only redraws a line of the game screen when the game changes something on it. Loaded during a battle, or paused in play, it's right. (A fix in shared code was tried on the branch: it changes two other games' pictures, so it's for `dev`, the owner's call.)

**GZD-6. Every release.** Europe and Japan follow the same rules as the USA release: the same HUD, in the same place (Japan's names in katakana). Europe's language screen comes before its title and shows the logo (GZD-2). Japan's logo is its own title's (GZD-1).

**GZD-7. The arena (an exception, see "Why these screens").** In a battle, the middle of the second screen, between the top and bottom bars (rows 24 to 135), shows the whole city the battle is in, shrunk to fit: the game's own ground layer (BG0) with the skyline behind it (BG1) where the city's edge lets it show, from the city's top edge (the first row the ground layer draws) to its bottom, across its whole width, each pixel the mean of the city's under it (about half its size: Tokyo's 512 by 208 pixels are 240 by 98), centred in that band with black round it. It has no sprites: no monsters, attacks, tanks, planes or items. A copy of the game makes it beside the game, walking its camera across the city a few pixels a frame (the game draws the city as its camera reaches it) and taking the screen at each stop: once the battle's HUD is up (until it's made, the logo shows there), again every 10 seconds of the battle (buildings the monsters wreck shown wrecked; the old picture stays until the new one's made), and again when a state is loaded. It isn't taken while the game fades (the battle's start and end): a state loaded as a battle ends (WINNER!, DEFEAT! fading) shows the logo there, as the copy's battle fades before its arena is made; in play, the arena made earlier in the battle stays up to its end. A state saved while paused shows the logo there until the battle goes on (the copy of a paused game can't walk its camera; it tries again every second). It darkens with the game's own fades to black.

**GZD-8. Where each monster is.** On the arena, each monster still in the fight has its tag from the battle results, at its own size: 1P (red) the first monster, 2P (blue) the second, 3P (magenta) the third, 4P (green) the fourth, each in the order of the bars (GZD-3), centred where the monster stands (its feet), moving as it moves, every frame. A monster knocked out loses its tag as it loses its bar. The tags are the cartridge's own graphics and colours (the results screen's sprites), drawn by GBA DS where the game doesn't put them. They darken with the arena as the game fades to black (the battle's end, WINNER! or DEFEAT!), by the same amount on the same frame, so nothing is left on the black screen once the fade's done.

## Addresses

All three releases: a battle's HUD is BG3, mode 0 (DISPCNT bits 0-2 = 0, bit 11 on), BG3CNT 0x3D4C (screen 0x1D, tiles 3, priority 0; the probes mask its screen and tile bases and priority, 0x1F0F = 0x1D0C). Its tiles, loaded for a battle only, are in BG3's tile block at 0x0600C000: tile 1 (the bar frame's corner, its second row 0xEEE00000 at 0x0600C024) and tile 10 (the frame's edge, 0xEEEEEEEE at 0x0600C144). They are there from the battle's fade-in to the end of its fade-out, and nowhere else (checked every half second through the menus, the monster select, the news, the VS screen, a battle with a pause, the results and the next news; then Game Over). The bars' map is at 0x0600E800: the top-left bar's frame at row 0, columns 0 to 10 (tile 1, tile 10 nine times, tile 1 flipped); it's cleared when that monster is knocked out, so it isn't what the profile looks at.

The monsters' table (from the owner's Code Breaker codes): a 0xF8-byte entry per monster from 0x03002F00 (Japan: 0x03002F60), health the byte at +2 (0x48 full); rage the byte at 0x03001825 + 0x24 per monster. Positions in the arena (16.16 x and y) are in another table from 0x03003408 (0xF8 apart). The tests' states use health to end a battle (health 0). The arena (GZD-7, GZD-8) uses: each monster's health (+2: 0x01 to 0x48 in the fight, 0 knocked out, 0xFF a slot not in play) and its place, 16.16 x at +0x30 and y at +0x34, in the camera's coordinates.

The camera (all three releases; Japan's IWRAM 0x60 higher): each layer's x at 0x03004300 + 4 n and y at 0x03004310 + 4 n (16.16), written by 0x0801A0xx-0x0801A1Cx (USA) between the layer's bounds, halfwords: least x at 0x030042D8 + 2 n, its right edge (the most + 240) at 0x030042E0 + 2 n, least y at 0x030042E8 + 2 n, its bottom edge at 0x030042F0 + 2 n. BG0's in Tokyo: x 384 to 896, y 0 to 608 (the city from row 406: above it BG0 is empty and BG1's skyline shows). A copy's camera is held where it's wanted by setting both bounds of an axis to it; a jump leaves the ground layer unstreamed (the game copies only the rows and columns the camera crosses), so the copy walks it there, 8 pixels a frame.

The results' tags: 16 by 8 sprites, 4 bits, 0x40 bytes each in the order 1P, 2P, 3P, 4P, and their 16 colours: USA 0x0826DAFC and 0x08114C78, Europe 0x0826C7B4 and 0x08114C10, Japan 0x0823FC90 and 0x0806725C.

The title's lettering is the sprites with tiles 0 to 427 (Japan 0 to 537), 256 colours; the grid behind Press Start starts at tile 428 (538), Press Start and the Licensed line come after it.

## Not covered yet

- **Other arenas than Tokyo's** (Story Mode's later cities, Custom Mode's other choices): the arena is made from each one's own bounds, but only Tokyo was tried.
- **The arena while it's being made again** shows the last picture: wrecked buildings show up to 10 seconds late.
- **VS Mode** (Single Pak and Multi-Pak link): link battles can't be played without a second GBA. They're the same battles, so GZD-3 to GZD-5 should hold.
- **Later Story Mode battles, other arenas and partners** (Story Mode's two-against-two fights), the credits: not reached. The same HUD is expected (GZD-3); the credits should show the logo (GZD-2).
- **Europe in French, German, Italian and Spanish**: only English was tried; the HUD is the same layer.
- **A state saved while paused** (GZD-5's known issue).
- **Options' Timer: off** (no timer at the top centre) and **Ally DMG**: not tried.

## For the merge

Changelog line (New games):

- **Godzilla: Domination!** (USA, Europe and Japan's Gojira: Kaijuu Dairantou Advance): in a battle, every monster's health bar and name and the round's timer move to the second screen, each in its own corner as the game lays them out, and between them the whole city the battle is in, shrunk to fit, with the 1P to 4P tags from the battle results showing where each monster is. READY!, FIGHT!, PAUSE and the winner stay on the game screen, which is left clear for the fight. Everywhere else (the menus, the monster select, Story Mode's news, the results, Game Over) the logo. Known: the city is made again every 10 seconds, so a wrecked building can show standing for a moment; loading a state saved while paused shows the bars on both screens until you unpause. Not yet tried: link battles (VS Mode), later Story Mode battles and cities, and the credits.

Wiki (`wiki/Supported-games.md`), table row:

| Godzilla: Domination! | `AG4E` `AG4P` `AG4J` (Japan: Gojira: Kaijuu Dairantou Advance) | in a battle: every monster's health bar and name, the timer, and the whole city with each monster's tag | |

Section:

## Godzilla: Domination!

The USA and European releases, and the Japanese one (Gojira: Kaijuu Dairantou Advance).

- **In a battle** (Story Mode or Custom Mode, two to four monsters), the health bars move to the second screen, each with its monster's name in the corner where the game puts it, with the round's timer at the top. The city on the game screen is clear of them.
- Between the bars, the whole city the battle is in, shrunk to fit, with each monster's tag from the battle results (1P red, 2P blue, 3P magenta, 4P green) where it stands. GBA DS makes it from the game's own screens with a second copy of the game, when the battle starts and again every 10 seconds (so wrecked buildings show up), with the logo there for the moment it takes.
- READY!, FIGHT!, PAUSE, WINNER! and DEFEAT! stay on the game screen.
- Everywhere else (the title, the menus, the monster select, Story Mode's news scenes, the results, Game Over) the second screen shows the logo: the title's lettering.
- Known: loading a state saved while the game is paused shows the bars on both screens until you unpause. Link battles (VS Mode), later Story Mode battles and cities, and the credits haven't been tried yet.
