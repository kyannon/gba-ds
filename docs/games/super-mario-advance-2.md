# Super Mario Advance 2: Super Mario World

| | |
|---|---|
| Releases | `AA2E` USA · `AA2P` Europe · `AA2J` Japan (game mode 0x10 lower) |
| Dumps | `AA2E` cartridge `5206880a` (tested) · `AA2P` cartridge `fcfef343` (tested) · `AA2J` cartridge `901ce373` (tested) |
| Profile | `src/profiles.c`: the `AA2E` entry (with `AA2P`); variant `AA2J` |
| Tests | `tests/regress/super-mario-advance-2.json` (`tools/regress.py super-mario-advance-2`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list super-mario-advance-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**SMA-1. World map: level list.** On the world map the second screen shows the SELECT menu's list of the island's levels with time and score, captured on the hidden copy, held still (HELP! and the current level shown, not blinking), without the ◁ ▷ arrows at the screen's left and right edges that show once there are other worlds' lists to turn to (left out since v1.4.2's later test builds). It's taken again as soon as Mario stops on another level (GEN-6; in Japan too since v1.4.2). When a level is chosen the list, its title row too, fades to black with the game screen, step for step, and the second screen stays black through MARIO START!; then the level's status bar, its name and its own backdrop come up from black with the level, at the game's pace (SMA-2, GEN-30; the owner's request, Dec 24, 2026: until then the list stayed lit till the level was there). Coming back from a level, the list comes up with the map in the same way.

**SMA-2. Level: status bar.** In a level the status bar leaves the game screen for the second screen, laid out as one design (GEN-29): the lives with the Dragon Coins under them at the top left, TIME at the top right, the star count at the bottom left, and the coins with the score under them at the bottom right, all at 1½ times their size; and in the middle, twice its size, the blue item box with the reserve item in it. On the game screen what's behind the box shows. Each piece keeps its place whether a level's name is above it (SMA-7) or not, and whatever its figures are. Behind them is the level's own far background with its sky (the hills in Yoshi's Island 4), at half its brightness, held still, taken as GEN-29 says, for each level and room; where that is mostly black (a cave), it's at full brightness, the cave's rocks on black (the owner's request, Dec 25, 2026; until v1.9.6 half as bright, which left nothing to see); ground that moves on that layer (Donut Plains 2's rising floor) isn't taken for it: the rocks, which that cave has on the status bar's layer, are. A boss room, whose background is the platform turning, keeps the one before it. No logo. (Until Dec 22, 2026: along the top at its own size, over the logo on black, the item box left on the game screen.) Through a pipe or a door, as the game turns its picture into blocks and fades, the pieces stay whole, and only fade out and in with the level's name and the backdrop (GEN-30). At a level's end the circle closing on Mario closes on the second screen too, with no line left at its top edge; leaving by a keyhole, the keyhole's shape grows and shrinks on it in black, in the same place, the pieces whole around it, and then (as after a life lost) the status bar stays on the second screen only as both screens fade out together, and the world map's come in together (the owner's reports, Dec 24, 2026).

**SMA-3. Boxes stay.** Message boxes and the pause box stay on the game screen, and so does anything else a level puts on the status bar's layer below the status bar (some levels' scenery, a cave's rocks), drawn by the game as it draws it, in front or behind. (Until v1.4.1 that layer was laid back over the game's picture: a cave's scenery came out in front of everything.)

**SMA-4. Through doors and castles.** The status bar stays on the second screen through doors, pipes, castle rooms and boss fights.

**SMA-5. SNES layout.** The quick bar (swiped up from the bottom of the touchscreen) has Controls above its status row, centred: GBA or SNES. The second screen itself shows no picker. (Until v1.4.1: a Controls row at the bottom of the second screen.)

**SMA-6. Logo.** The logo (GEN-1) is Super Mario World's own, SUPER MARIO WORLD alone, taken from its title screen (Start for single player, A on Super Mario World) without the wooden frame round it or the copyright line. (Until v1.3.2's later test builds it was the first title's, with SUPER MARIO ADVANCE 2 under it.)

**SMA-7. Level name.** In a level, the top of the second screen (rows 0 to 13) keeps the level list's title row (its name, as the world map's list showed it when Mario last stood still: the level he went into), at its own size, held there all through the level, through doors and castles too (SMA-4), with the status bar's pieces (SMA-2) and their backdrop below it. With no list taken yet (a state loaded in a level), the backdrop is there instead.

## Exceptions

- SMA-7's level name: the title row of the world map's level list, held above the status bar all through the level, is a piece of one of the game's screens moved onto another (as Super Mario Advance's course board is, SMB2-8), so the second screen says which level you're in.


## Not covered yet

- Europe has a level only, Japan the world map and a level; their castles, doors and message boxes haven't been run.
- Ghost houses, Yoshi's houses, the Star Road and Special Zone, boss fights (Koopalings and Bowser's final fight) and the ending haven't been tried; castle rooms and doors are checked in the USA.

## For the merge

- Changelog (Changes): "Super Mario World: Super Mario Advance 2: in caves, the second screen shows the cave's rocks at full brightness behind the status bar, instead of black."
- Cases: shared code changed: `hud.still.orLayers` and `.dimDark` (profiles.h, hud.c), which only this game sets, in code every game with `hud.still` runs (`still_look`, `still_grabbed`). Cases to run at the merge: this game's and, for the shared part, the other games with `hud.still`. Fixtures: branch `game/super-mario-advance-2`.
