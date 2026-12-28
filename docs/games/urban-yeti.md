# Urban Yeti!

| | |
|---|---|
| Releases | `AYIE` USA and Europe (one release, in English) |
| Dumps | `AYIE` cartridge `4c53ba49` (tested) |
| Profile | `src/profiles.c`: the `AYIE` entry |
| Tests | `tests/regress/urban-yeti.json` (`tools/regress.py urban-yeti`) |
| Toggle | `none`: one picture, the HUD (GEN-14) |
| Status | in development (first test build Dec 27, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list urban-yeti`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

The yeti walks the streets with a clock and his health in the top corners, and plays four kinds of minigame on the way, each with its own counters. None of them is something to watch while dodging, and the game has no map, so on two screens they would be on the other one (Philosophy 1 and 2). They are the game's own pieces, moved and made twice as big (4), over pictures the game itself draws: the painting of its pause screen, or the minigame's own place (GEN-29).

## Rules

**UY-1. Logo.** The logo is the title screen's URBAN YETI! lettering, without the picture behind it or the choices.

**UY-2. Walking about: the clock and the health.** While the yeti walks about (the city, the bridge, the mainland, downtown and the suburbs), the clock and his health are on the second screen, twice their size, one above the other in the middle, over the painting from the pause screen, without its words. They are gone from the game screen. The painting comes in within a second of a stage's start.

**UY-3. Minigames: their own counters.** In the soup kitchen, the discus rink, the sewer and the chicken ranch, the minigame's own counters (the money or the birds left with the time, the discs, the rings) are on the second screen, twice their size, in the middle over that minigame's own place, held still and darkened. They are gone from the game screen.

**UY-4. Paused: the last picture stays.** While the game is paused, the second screen keeps the picture from just before. So does the darkening on the way in.

**UY-5. The logo elsewhere.** On the makers' screens, the title and its menus, the password screen, the story's pictures, a stage's name and the end of a stage or the game, the second screen shows the logo.

**UY-6. What has to be acted on stays.** Warnings, arrows and the words people say stay on the game screen. Nothing but the clock, the health and the minigames' counters moves.

## Addresses

- **Walking:** display mode 0 with BG3 on (DISPCNT & `0x0807` = `0x0800`), and the clock's sprite up: tile 981, palette 4, 16x16, priority 0, at the left edge. The clock and the health are the sprites of tiles 976 to 1015 in palette 4, on rows 0 to 15.
- **The pause screen's painting:** display mode 4, a picture of 256 colours, told by its pixels at four places (`yeti_painting`). It is the same every time, so it's opened once a run, with START on the hidden copy, before its words (sprites) come.
- **The kitchen and the ranch:** display mode 4 with BG2 alone (DISPCNT & `0x0F07` = `0x0404`); the counters are one 64x64 sprite, tile 708 in palette 2 or tile 960 in palette 1. **The rink and the sewer:** mode 0 with BG1 and BG2 and BG3CNT = `0x0F0C`; the counters are BG1.
- `0x020044F6` the health.
- The stages' passwords, from BUZZWORD to PROVIDER, reach every stage from the title.

## Not covered yet

- **The game's ending,** and dying in a street: the logo is expected.
- The clock is the time of day in the streets, not a time limit; it moves all the same.

## For the merge

Changelog, under New games: **Urban Yeti!**: the clock and your health move to the second screen, twice as big, over the pause screen's painting; the minigames' counters move there too, over the minigame's own scenery.

Wiki, `Supported-games.md`:

### Urban Yeti!

USA and Europe. While you walk about, the second screen shows the clock and your health, twice as big, over the picture from the pause screen. In the four minigames it shows that minigame's score and time. They are gone from the game screen. While the game is paused, the last picture stays. Everywhere else, the logo.
