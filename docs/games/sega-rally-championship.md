# SEGA Rally Championship

| | |
|---|---|
| Releases | `AYLE` USA · `AYLJ` Japan · `AYLP` Europe |
| Dumps | `AYLE` cartridge `1ae3eb16` (tested) · `AYLJ` cartridge `e57c16f7` (tested) · `AYLP` cartridge `d125a6bb` (tested) |
| Profile | `src/profiles.c`: the `AYLE` entry (with `AYLJ`, `AYLP`) |
| Tests | `tests/regress/sega-rally-championship.json` (`tools/regress.py sega-rally-championship`) |
| Toggle | none |
| Status | in progress (branch `game/sega-rally-championship`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list sega-rally-championship`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The second screen follows the other racing games' ([GT Advance 2: Rally Racing](gt-advance-2-rally-racing.md), [Racing Gears Advance](racing-gears-advance.md)): the race's HUD moves there, over the stage's own scenery, dimmed. As the owner asked (Dec 16, 2026), the whole HUD moves, the rev dial to the bottom-right corner and the gear box with the speed in the bottom-left, both twice as big.

## Rules

**SR-1. Logo.** The logo is the title screen's red SEGA RALLY CHAMPIONSHIP badge with its TM, without the white ground around it or the car below it. The three releases' titles are the same.

**SR-2. HUD moved, not copied.** From the moment a race's picture comes up (its fade-in, before the camera swings round the car) to the moment the game clears the HUD (TIME IS UP, the finish), in Championship and Time Attack, each frame is drawn twice: the game screen without the HUD and the second screen with only the HUD, so nothing behind it is lost. The HUD is the game's top layer and the rev dial's needle. The turn signs, the 3, 2, 1, the cars and the scenery's sprites stay on the game screen.

**SR-3. Racing: game screen.** The game screen keeps the turn signs and the 3, 2, 1 where the game draws them, and, on the snow stages, all of the falling snow, inside the HUD's corners too: no flake on the second screen (the game draws the snow on the HUD's layer; the owner's report from the device, Dec 16, 2026: flakes in the HUD's corners went to the second screen).

**SR-4. Racing: second screen.** On the second screen, where the game draws them: TOTAL TIME, the checkpoint countdown and POSITION along the top, LAP TIME under TOTAL TIME (in Time Attack, TOTAL TIME and RECORD). The rev dial with its needle and RPM x1000 is twice as big, in the bottom-right corner; the gear box (AT or MT and the gear) and the speed are twice as big in the bottom-left corner, where the game has them (the owner's layout after the first device test, Dec 16, 2026: at first all three went to the bottom right). Behind them is the stage's own sky and land, without the road, taken as the countdown starts (once the picture has faded in and the camera has swung round to behind the car), smoothed to fill the screen and dimmed. Until then the HUD is over black, and the scenery fades in under it.

**SR-5. Pause.** The pause box (PAUSE, CONTINUE, RESTART, QUIT RACE) stays on the game screen; the second screen keeps the HUD and the scenery as they were before the game cleared them, all through the pause.

**SR-6. Leaving a race.** When the game clears the HUD (TIME IS UP, the finish) the logo comes back on the second screen, and stays through the results (YOU RETIRED, the ranks).

**SR-7. Logo elsewhere.** Everywhere outside a race the second screen shows the idle logo: the intro, the title, the attract mode's DEMO race, name entry, every menu (the modes, the cup, the course, the car, the transmission, ARE YOU READY?, INFORMATION), the records and the options.

**SR-8. One screen.** With `layout = single` the HUD stays where the game draws it.

## How it's told apart

All three releases (Japan's is in English, with km/h) have the same RAM and screens. A race is display mode 1: BG0 is the HUD at priority 0 (`BG0CNT 0x1E08`: its map in screen block 30, `0x0600F000`), BG1 the sky and the land behind (priority 2), BG2 the road (affine, priority 1). In a race, BG0's first cell of row 1 (`0x0600F040`) is TOTAL TIME's T (`0xB138`: tile `0x138`, palette 11); the game clears it for the pause, TIME IS UP, the finish and the results, and the attract mode's DEMO race doesn't draw it. The title and every menu are mode 1 with other BG0 registers.

BG0's rows: TOTAL TIME, the countdown and POSITION, rows 8-29; LAP TIME, x 0-94, rows 32-47; the rev dial and RPM x1000, x 0-46, rows 96-141; the gear box and the speed, x 0-63 (km/h; mph ends at 58), rows 143-159. The snow stages' falling snow is BG0 too, in palette 15 (entries 240-255), which the HUD doesn't use (its text is palette 11, the dial palette 12): BG0's pixels in palette 15 go back onto the game screen, over everything there, wherever they are (hud.key). The rev dial's needle is a rotated sprite, tile 270, palette 5, priority 0, over the dial; the 3, 2, 1 is priority 0 as well (tile 278, palette 7, in the middle).

Addresses (for the backdrop and the tests):

- the race's phase, `0x03001BB8`: 0 while the picture fades in and the camera swings round, `0x21` from the 3 of the countdown, `0x61` racing (the pause and the results too).
- paused: `BLDCNT` (`0x04000050`) `0x3EFE` (the darken effect on every layer but BG0), `0x3FFF` racing. (`0x03001536` is 2 paused, but also during the fade-in and the results.)
- the checkpoint countdown `0x030005D8` (a halfword, hundredths: `0x2EE` holds it at 7.5 s), from the `.cht` files.

## Not covered yet

- Link play (MULTI PLAY) wasn't tried: it needs a link cable.
- A race's finish wasn't reached in the harness (the stages are long and the harness can't drive them); TIME IS UP is. The finish clears the HUD as TIME IS UP does.
- Stages tried: Desert (Championship) in every release, Snow (Time Attack) in the USA release.

## Exceptions

- SR-4's rev dial, gear box and speed drawn twice as big, the dial moved to the bottom-right corner (as the racing games' course maps are, and as Max Payne's HUD is): a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution (the owner's choice, Dec 16, 2026).
- The stage's own sky and land behind the HUD, smoothed and dimmed (as the other racing games'): the game's own pixels, only ever behind the HUD.

## For the merge

Changelog (New games): SEGA Rally Championship (USA, Japan, Europe): in a race, the whole HUD moves to the second screen over the stage's own scenery, dimmed, with the rev dial twice as big in the bottom-right corner and the gear and speed twice as big in the bottom-left; the turn signs, the countdown and the pause menu stay on the game screen.

Wiki (`wiki/Supported-games.md`):

### SEGA Rally Championship

- **In a race** (Championship and Time Attack): the whole HUD is on the second screen: the times, the checkpoint countdown and your position along the top, and the rev dial (bottom right) and the gear and speed (bottom left) twice as big, over the stage's own sky and land, dimmed. The turn signs, the 3-2-1, the snow and the pause menu stay on the game screen.
- **Everywhere else** (the title, the demo, the menus, the results): the game's logo.
- **Not tried:** link play.
