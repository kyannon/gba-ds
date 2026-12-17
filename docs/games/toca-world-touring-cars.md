# TOCA World Touring Cars

| | |
|---|---|
| Releases | `ATQP` Europe |
| Dumps | `ATQP` cartridge `d8125874` (tested) |
| Profile | `src/profiles.c`: the `ATQP` entry |
| Tests | `tests/regress/toca-world-touring-cars.json` (`tools/regress.py toca-world-touring-cars`) |
| Toggle | none |
| Status | in progress (branch `game/toca-world-touring-cars`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list toca-world-touring-cars`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The game came out in Europe only. Its second screen follows the other racing games' ([GT Advance 2: Rally Racing](gt-advance-2-rally-racing.md), [Racing Gears Advance](racing-gears-advance.md)): the race's HUD moves there, over the track's own sky and scenery, dimmed. As the owner asked (Dec 16, 2026), the rev dial with the gear and speed goes to the bottom-left corner, and the course map to the bottom-right, twice as big.

## Rules

**TOCA-1. Logo.** The logo is TOCA World Touring Cars in its blue pill, from the top of the main menu (the title screen's own lettering is painted into its busy, moving picture).

**TOCA-2. HUD moved, not copied.** From the first frame of a race (the start lights) to the moment the game leaves it for the results, in Quick Race, Free Race, Time Trial and the championships, each frame is drawn twice: the game screen without the HUD and the second screen with only the HUD, so nothing behind it is lost. The HUD is the game's sprites in its four corners (told apart by their tiles too). The cars, the start lights, the track's signs and the course's own sprites in the HUD's colours (the floodlights beside the track) stay on the game screen, even where they pass through a corner (the owner's device test, Dec 16, 2026: they went to the second screen). The rev dial's needle, which the game draws into the kerbs' layer, goes with the dial; the kerbs stay (the owner's request, Dec 16, 2026).

**TOCA-3. Racing: game screen.** The game screen keeps the start lights (top middle), the cars and the corner signs where the game draws them.

**TOCA-4. Racing: second screen.** On the second screen: LAP and POS in the top-left corner and TIME in the top-right corner, where the game draws them; the rev dial with its needle, the gear and the speed in the bottom-left corner; the course map with the cars' dots in the bottom-right corner, twice as big. Behind them is the track's own sky, hills and trees, without the road, taken as the race comes up (once its colours are in), smoothed to fill the screen and dimmed; until then the HUD is over black, and the scenery fades in under it.

**TOCA-5. Pause.** START's pause box (CONTINUE, ABORT RACE, QUIT GAME) stays on the game screen; the second screen keeps the HUD as it was before the pause, the map and the dial too (the game hides those while paused), and nothing of the HUD shows on the game screen.

**TOCA-6. Leaving a race.** When the race ends and the game goes to the results, the logo comes back on the second screen.

**TOCA-7. Logo elsewhere.** Everywhere outside a race the second screen shows the idle logo: the intro, the title, every menu (the modes, the track, the car, options), the PRESS A screen before a race and the results.

**TOCA-8. One screen.** With `layout = single` the HUD stays where the game draws it.

## How it's told apart

A race is display mode 1 (`DISPCNT 0x3741`): BG0 the sky (`BG0CNT 0x1F0E`), BG3 the hills, BG2 the trees and the road (affine, `BG2CNT 0xBC81`), BG1 a picture the game draws itself (the kerbs, the rev dial's needle, the pause box): two of them in turn, `BG1CNT 0x1E04` and `0x1E08`, each kept up a few frames, so a race is told by `0x1E00` with those bits masked. The HUD is all priority-0 sprites in palettes 13-15: LAP and POS at the top left (rows 4-55), TIME at the top right (from x 184, rows 4-20), the course map (a semi-transparent 64x64 disc, tile 960, at 4,88, with the cars' dots) at the bottom left, the rev dial (64x64, tile 72, palette 14, at 160,107) with the gear and the speed at the bottom right. The cars are priority-0 sprites in palettes 0-5; the start lights are palette 14, in the top middle (x 64-160, row 24), so the HUD's sprites are told apart by their corners and their tiles: 64-127 (the digits, the dial, the map's dots) and 880-1023 (the labels, the boxes, the map's disc, the gear). The course's floodlights by the track are palettes 14 and 15 too, tiles 681-697, and pass through the top corners. The rev dial's needle is BG1's black, palette entry 242 (palette 15, colour 2), which nothing else in the layer uses; the kerbs are its other colours. The needle's pixels inside the dial's corner (x 150-239, rows 96-159) go to the second screen by that colour, and where it showed, the game screen shows the road behind it (hud.key). While paused the game hides the map and the dial, and keeps LAP, POS and TIME.

A race's first ~18 frames are drawn with every colour black (palette entry 1, `0x05000002`, is 0 then); the scenery is taken once it isn't.

Addresses (from the `.cht` file, for tests): `0x030040CE` is the race's laps (3 set there ends a race at once: "1 Lap Race").

## Not covered yet

- Link play (MULTI-PAK LINK) wasn't tried: it needs a link cable.
- The race's end was reached by setting the laps (`0x030040CE`), not by racing to the line.
- Tracks tried: the Quick Race's first track.

## Exceptions

- TOCA-4's course map drawn twice as big (as the racing games' course maps are): a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution.
- The rev dial and the course map swapped between the bottom corners (the owner's choice, Dec 16, 2026).
- The rev dial's needle taken out of the kerbs' layer by its colour (the owner's request, Dec 16, 2026): the game's own pixels, the road behind it drawn in its place.
- The track's own sky and scenery behind the HUD, smoothed and dimmed (as the other racing games'): the game's own pixels, only ever behind the HUD.

## For the merge

Changelog (New games): TOCA World Touring Cars (Europe): in a race, the HUD moves to the second screen over the track's own scenery, dimmed, with the rev dial in the bottom-left corner and the course map twice as big in the bottom-right; the start lights and the pause menu stay on the game screen.

Wiki (`wiki/Supported-games.md`):

### TOCA World Touring Cars

- **In a race**: the HUD is on the second screen: lap, position and time along the top, the rev dial with the gear and speed in the bottom-left corner, and the course map twice as big in the bottom-right, over the track's own sky and scenery, dimmed. The start lights and the pause menu stay on the game screen.
- **Everywhere else** (the title, the menus, the results): the game's logo.
- **Not tried:** link play.
