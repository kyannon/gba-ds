# Pac-Man Collection

| | |
|---|---|
| Releases | `APCE` USA (and its Wii U Virtual Console dump) · `APCP` Europe (and its Wii U Virtual Console dump) · `APCJ` Japan, in English (its Virtual Console dump, CRC32 0fcb1a0c, not in the fixtures yet: untested) |
| Dumps | `APCE` cartridge `6e5c16f4` (tested), Virtual Console `9a8e2eaa` (tested) · `APCP` cartridge `e1578d25` (tested), Virtual Console `1585b57b` (tested) · `APCJ` cartridge `b0fddb8f` (tested), Virtual Console `0fcb1a0c` |
| Profile | `src/profiles.c`: the `APCE` entry (`pmc_pick`: the game running), with a variant per game, each for its own logo: `APC1` Pac-Man, `APC2` Pac-Man Arrangement, `APC3` Pac-Attack, `APC4` Pac-Mania (`pmc_game`) |
| Tests | `tests/regress/pac-man-collection.json` (`tools/regress.py pac-man-collection`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | on its branch, `game/pac-man-collection`: the logos, and the mazes of Pac-Man's Scroll mode and Pac-Man Arrangement over both screens, and Pac-Mania's maze below the game's view |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list pac-man-collection`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Four games on one cartridge, picked from the collection's own menu: Pac-Man (1980; in full screen, the maze shrunk to fit, or scrolling), Pac-Man Arrangement (1996; its mazes taller than the screen, scrolling up and down), Pac-Attack (1993, a falling-block puzzle) and Pac-Mania (1987; a 3D-looking maze that scrolls with Pac-Man). START in any game opens the collection's pause menu.

- **Each game's own logo (Philosophy 2, 4).** The owner asked for the logos of Pac-Man and Pac-Attack on the second screen, and the collection's own logo for the collection. Each game's logo is its banner as the collection's game select shows it; the collection's is its title's PAC-MAN COLLECTION.
- **The scrolling mazes over both screens** (the owner's ask, Dec 21: "the extended views", as Mario Power Tennis's court). Pac-Man's Scroll mode and Pac-Man Arrangement scroll a maze taller than the GBA's screen up and down; on two screens the whole maze fits, as on the arcade's tall screen, so it stands still and you see all of it, the score bar above it and the lives below (PMC-5, PMC-6). Pac-Mania's maze scrolls every way and is far bigger than two screens: the next step (PMC-7).

## Rules

**PMC-1. Logo.** The collection's logo is its title's lettering, PAC-MAN COLLECTION with its ™, white, without the red banner it's on (inside the letters' counters too: the O's, the P's, the A's; the owner's note, Dec 21) or the blue pattern and copyright below (taken at frame 600; the same in every release).

**PMC-2. Each game's logo.** While one of the four games runs (its own title, menus, attract mode and play, and the collection's pause menu over it), the second screen shows that game's logo instead, idle: its banner from the collection's game select (Pac-Man's on orange, Pac-Man Arrangement's with its ARRANGEMENT plate, Pac-Attack's on purple, Pac-Mania's on blue, each in its frame), without the arrows, PLAY and the button prompts under it. On the collection's own title and game select, and back there by the pause menu's Main Menu, the collection's logo (PMC-1). The switch comes within a quarter of a second of the game changing (GBW-4's way: the game running is looked at every 15 frames), its logo already there: the four games' logos are taken from a hidden copy as the collection starts, right after its own (the owner's note, Dec 21: no moment of the game's name in text the first time a game is played).

**PMC-3.** *Retired (Dec 22, 2026): replaced by PMC-5 to PMC-7.* No pictures yet: the logo throughout.

**PMC-4. Every release.** The USA, European and Japanese releases and the two Virtual Console dumps show the same logos: the game running is a byte at 0x0200E980 (Japan: 0x0200EED8). The mazes over both screens (PMC-5, PMC-6) are the USA's, Europe's and both Virtual Console dumps' (the same code and RAM); Japan's code is elsewhere, so Pac-Man's Scroll mode and Arrangement keep the logo there for now (PMC-7); Pac-Mania's view (PMC-8) is Japan's too, at its own addresses.

**PMC-5. Pac-Man's Scroll mode: the maze over both screens.** Playing Pac-Man in Scroll mode (B on the game select), the two screens show the whole maze as one tall picture, standing still: the top screen from the top of the maze, the bottom screen the rest, so Pac-Man and every ghost are always in view. The lives and fruit are at the bottom of the bottom screen, as on the game's own screen, and the score (1UP, the score, HIGH) just above them (the owner's choice, Dec 22: all of the HUD together under the maze). Two copies of your game, taken from it every frame and held one screen apart, draw the two screens; your game itself is never changed and plays exactly as on one screen. It's on from READY! through deaths to GAME OVER. The game's title, its CHARACTER / NICKNAME screen and its attract demo, the collection's pause menu (START) and its opening, and Full Screen mode (A on the game select: the maze shrunk on one screen) are the game as it is with the logo (PMC-2) on the second screen. After loading a state, the view comes up two thirds of a second later (as Mario Power Tennis's court).

**PMC-6. Pac-Man Arrangement: the maze over both screens.** The same in Pac-Man Arrangement: from the ROUND card at a round's start through play and deaths, in every round (round 2 on as well: found on the device, Dec 22), and in the attract demo the title's instructions run into (no clean sign of the demo was found, so it's shown as a round played), the whole maze on the two screens, standing still, with the score bar at the top of the top screen and the bar under the maze (lives, WORLD, fruit) at the bottom of the bottom screen. What the game shows over its maze at a moment (ROUND, the points for a ghost) is on the top screen where it is on the game's own. CONTINUE? (after the last life), the title, its instructions and its menus, and the pause menu are the game as it is with the logo.

**PMC-7. Everything else: the logo.** Pac-Attack, Pac-Mania off its play (its title, menus, pause menu) and Japan's release's Pac-Man Scroll mode and Arrangement (whose camera code is elsewhere: their copies don't open) show the logo of the game being played (PMC-2), nothing captured.

**PMC-8. Pac-Mania: the game on the bottom screen, the maze above it on the top.** Pac-Mania plays on the bottom screen, from its title on (the logo on the top screen off play), and in play the top screen shows the maze one screen higher, live, as one tall view: its blocks, dots and power pellets as they are this moment, and the ghosts that are up there, where they are (the owner's asks, Dec 22 and 23: turned round on Dec 23 so Pac-Man, who starts near the maze's bottom, has more maze and less floor past its edge above him). It's drawn by a copy of your game, taken from it every frame with its view, and the point its characters are placed from, a screen higher; your game itself is never changed. Pac-Man is only on the game screen (the copy's own Pac-Man, at the same place on its screen, is left out), as are the lives and fruit, at the bottom of the bottom screen where the game draws them; the score (the game's top 8 rows: 1UP, HI-SCORE) is taken off the game screen and laid over the top of the top screen, where it was on the game's (the owner's ask, Dec 23: at the top of the bottom screen it sat under the seam). If no score is caught for 2 seconds in play, it's left on the game screen for the rest of the game rather than shown on neither (the owner's device showed it on neither, Dec 24, not reproduced on the host; the log says what the split caught). Where the maze ends, the top screen shows what the game draws past its edge (its floor). Japan's release has the same view, its code 0x19FC on (the camera's stores) and 0x1A04 on (the display place) and its RAM 0x558 on (the owner's report of Dec 24: its view was missing). The player's swap of the screens still works (it turns this round too).

**PMC-9. (Retired Dec 23.)** Pac-Mania's lives and fruit were moved to the bottom of the second screen; with the game on the bottom screen (PMC-8) they're there in its own picture.

## Exceptions

PMC-5, PMC-6 and PMC-8 (the mazes over both screens, from copies of the game, and Pac-Mania on the bottom screen, its maze above on the top one with the score moved over it) are exceptions to the philosophy's GBA screen and cost rules and to "nothing split across the screens", as Mario Power Tennis's court and the pinball games' tables are: the owner's request, with `pinball_live = 0` as the way back (the logo, as before).

## Addresses

- **The game running:** a byte at 0x0200E980 (USA, Europe, both Virtual Console dumps; Japan 0x0200EED8, `tools/romxref.py`): 0 Pac-Man Arrangement, 1 Pac-Mania, 2 Pac-Attack, 3 Pac-Man, 4 the collection's title and game select. It keeps the game's value in the collection's pause menu.
- **The title** (frame 600 on): DISPCNT 0x1140, BG0 alone (the banner, the pattern, the copyright); the banner's red 0x9B1635.
- **The game select** (START on the title): DISPCNT 0x1340; the game's banner, the arrows and PLAY are sprites, the pattern BG0; RIGHT steps Pac-Man Arrangement, Pac-Man, Pac-Attack, Pac-Mania (90 frames to settle); on Pac-Man, A is Full Screen and B Scroll.
- **The collection's pause menu** (START in a game): BG0CNT 0x0005 (play's 0x8004 / 0x9002), its background scrolling; as it opens, DISPCNT 0 (no layers) for 14 frames.
- **Pac-Man, Scroll mode** (USA, Europe, both Virtual Console dumps): 0x02009084 the mode (0 Scroll, 1 Full Screen), 0x02008F90 1 in a game being played (0 on the title and in the attract demo). The camera, a halfword at 0x02009082, is BG0's and BG1's VOFS (256x512 maps; the maze rows 10-254): clamp(Pac-Man's y (0x0200E530 + 0x1C) - 0x48, 0, 0x68), stored at 0x08004FEC and 0x08005006, after 0x08004DD0 stores 0x68 every frame. The score, lives and fruit are sprites; the shadow sprite table is at 0x02009088.
- **Pac-Man Arrangement:** 0x02014B5A 1 in a round (from its ROUND card; the attract demo's too), 0 on the title, whose registers are play's (DISPCNT 0x1740, BG0CNT 0x9002). 0x0300053E is 1 in the attract demo but also from round 2 on, so it isn't a demo flag; 0x02016FDC, 1 in every sample of play, is an animated object's field cycling 1, 1, 1, 0. The camera, a halfword at 0x0200FBA0, is eased toward Pac-Man at 0x08012A2E and clamped to 8-0x80 at 0x08012A3E and 0x08012A4A; BG0's VOFS (the dots) is it + 16, BG1's (the blocks) + 12, and BG2 (the bars) is fixed at 16. The maze is rows 24-311. The shadow sprite table is at 0x03000000.
- **Pac-Mania:** play DISPCNT 0x1740, BG0CNT 0x1D03 (the pause menu 0x1340 / 0x0005, the title 0x0340 / 0x1082); BG0 the floor's pattern (the scroll registers only its fine 0-7), BG2 the score and lives; the maze's blocks and the dots are 32x32 sprites placed from the camera. The camera routine (0x0803545C) makes a focus from Pac-Man's place (0x0200FF40 x, 0x0200FF44 y, 32-bit, stored at 0x08035496 / 0x0803547C) and the camera from it (0x02009080 x = 0x110 - focus x, 0x02009082 y = focus y + 0x30, at 0x080354A2 / 0x080354A8). The characters are placed from Pac-Man's place as the display has it (base 0x02016650 + 0x174 / + 0x176, big-endian, made by 0x08040CB0 from his own place at base + 0x5151 / + 0x5153 less 0xD8 and 0xB5), not from the camera; on screen y = the display's y + 57, x = its y / 2 - its x + 777.5. The sprite table pads with 8 x 8s at y -16; the blocks sit on a lattice fixed by the camera. USA, Europe and both Virtual Console dumps the same; Japan's code elsewhere.

## Not covered yet

- **Pac-Attack's Puzzle mode, each game's own options and high scores:** the logo (PMC-2), not looked at one by one.
- **Later mazes, the arcade's intermissions (Scroll mode) and a round's end (the maze flashing):** not reached here; expected to be as play (PMC-5, PMC-6): checked by hand.
- **Japan's Virtual Console dump** (CRC32 0fcb1a0c): not in the fixtures; expected to be Japan's cartridge's game.

## For the merge

Changelog line: "**Pac-Man Collection:** the second screen shows the logo of the game you're playing (Pac-Man, Pac-Man Arrangement, Pac-Attack or Pac-Mania), and the collection's own on its menus. In Pac-Man's Scroll mode and in Pac-Man Arrangement, the whole maze is shown over both screens, as on the arcade's tall screen; in Pac-Mania, the game is on the bottom screen and the top one shows the maze above it, with the score moved to its top."

Wiki section (`wiki/Supported-games.md`):

### Pac-Man Collection

The second screen shows the logo of whichever of the four games you're playing, taken from the collection's own game select, and the PAC-MAN COLLECTION logo on the collection's title and menus. In Pac-Man's Scroll mode and in Pac-Man Arrangement, the whole maze stands still over both screens, the score above it and the lives below, as on the arcade's tall screen; it's drawn by two more copies of the game, and the Pinball two-screen view setting turns it off (`pinball_live = 0`). Works in the USA, European and Japanese releases and their Virtual Console dumps (the mazes over both screens not yet in the Japanese release).
