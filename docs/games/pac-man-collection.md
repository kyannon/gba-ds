# Pac-Man Collection

| | |
|---|---|
| Releases | `APCE` USA (and its Wii U Virtual Console dump) · `APCP` Europe (and its Wii U Virtual Console dump) · `APCJ` Japan, in English (its Virtual Console dump, CRC32 0fcb1a0c, not in the fixtures yet: untested) |
| Dumps | `APCE` cartridge `6e5c16f4` (tested), Virtual Console `9a8e2eaa` (tested) · `APCP` cartridge `e1578d25` (tested), Virtual Console `1585b57b` (tested) · `APCJ` cartridge `b0fddb8f` (tested), Virtual Console `0fcb1a0c` |
| Profile | `src/profiles.c`: the `APCE` entry (`pmc_pick`: the game running), with a variant per game, each for its own logo: `APC1` Pac-Man, `APC2` Pac-Man Arrangement, `APC3` Pac-Attack, `APC4` Pac-Mania (`pmc_game`) |
| Tests | `tests/regress/pac-man-collection.json` (`tools/regress.py pac-man-collection`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | on its branch, `game/pac-man-collection`: first step, the logos (the two scrolling games' tall view is the next step) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list pac-man-collection`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Four games on one cartridge, picked from the collection's own menu: Pac-Man (1980; in full screen, the maze shrunk to fit, or scrolling), Pac-Man Arrangement (1996; its mazes taller than the screen, scrolling up and down), Pac-Attack (1993, a falling-block puzzle) and Pac-Mania (1987; a 3D-looking maze that scrolls with Pac-Man). START in any game opens the collection's pause menu.

- **Each game's own logo (Philosophy 2, 4).** The owner asked for the logos of Pac-Man and Pac-Attack on the second screen, and the collection's own logo for the collection. Each game's logo is its banner as the collection's game select shows it; the collection's is its title's PAC-MAN COLLECTION.
- **Pac-Man Arrangement's and Pac-Mania's mazes over both screens** (the owner's ask, as DK: King of Swing's and Mario Power Tennis's tall views): the next step, not in this one (PMC-3).

## Rules

**PMC-1. Logo.** The collection's logo is its title's lettering, PAC-MAN COLLECTION with its ™, white, without the red banner it's on (inside the letters' counters too: the O's, the P's, the A's; the owner's note, Dec 21) or the blue pattern and copyright below (taken at frame 600; the same in every release).

**PMC-2. Each game's logo.** While one of the four games runs (its own title, menus, attract mode and play, and the collection's pause menu over it), the second screen shows that game's logo instead, idle: its banner from the collection's game select (Pac-Man's on orange, Pac-Man Arrangement's with its ARRANGEMENT plate, Pac-Attack's on purple, Pac-Mania's on blue, each in its frame), without the arrows, PLAY and the button prompts under it. On the collection's own title and game select, and back there by the pause menu's Main Menu, the collection's logo (PMC-1). The switch comes within a quarter of a second of the game changing (GBW-4's way: the game running is looked at every 15 frames), its logo already there: the four games' logos are taken from a hidden copy as the collection starts, right after its own (the owner's note, Dec 21: no moment of the game's name in text the first time a game is played).

**PMC-3. No pictures yet.** Nothing is captured: the logo throughout (PMC-1, PMC-2), and the game screen untouched. *Next step:* Pac-Man Arrangement's and Pac-Mania's mazes over both screens.

**PMC-4. Every release.** The USA, European and Japanese releases and the two Virtual Console dumps show the same: the game running is a byte at 0x0200E980 (Japan: 0x0200EED8).

## Exceptions

None yet (the tall views of the next step will be).

## Addresses

- **The game running:** a byte at 0x0200E980 (USA, Europe, both Virtual Console dumps; Japan 0x0200EED8, `tools/romxref.py`): 0 Pac-Man Arrangement, 1 Pac-Mania, 2 Pac-Attack, 3 Pac-Man, 4 the collection's title and game select. It keeps the game's value in the collection's pause menu.
- **The title** (frame 600 on): DISPCNT 0x1140, BG0 alone (the banner, the pattern, the copyright); the banner's red 0x9B1635.
- **The game select** (START on the title): DISPCNT 0x1340; the game's banner, the arrows and PLAY are sprites, the pattern BG0; RIGHT steps Pac-Man Arrangement, Pac-Man, Pac-Attack, Pac-Mania (90 frames to settle); on Pac-Man, A is Full Screen and B Scroll.

## Not covered yet

- **Pac-Man in Scroll mode, Pac-Attack's Puzzle mode, each game's own options and high scores:** the logo, as everywhere in the game (PMC-2), not looked at one by one.
- **Japan's Virtual Console dump** (CRC32 0fcb1a0c): not in the fixtures; expected to be Japan's cartridge's game.
- **The tall views** (PMC-3's next step).

## For the merge

Changelog line: "**Pac-Man Collection:** the second screen shows the logo of the game you're playing (Pac-Man, Pac-Man Arrangement, Pac-Attack or Pac-Mania), and the collection's own on its menus."

Wiki section (`wiki/Supported-games.md`):

### Pac-Man Collection

The second screen shows the logo of whichever of the four games you're playing, taken from the collection's own game select, and the PAC-MAN COLLECTION logo on the collection's title and menus. Works in the USA, European and Japanese releases and their Virtual Console dumps.
