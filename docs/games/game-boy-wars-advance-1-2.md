# Game Boy Wars Advance 1+2

| | |
|---|---|
| Releases | `BGWJ` Japan only: Advance Wars (Game Boy Wars Advance) and Advance Wars 2 (Game Boy Wars Advance 2) on one cartridge, the only Japanese release of either. |
| Dumps | `BGWJ` cartridge `49ee1fdd` (tested), Virtual Console `f8d3b3c6` |
| Profile | `src/profiles.c`: the `BGWJ` entry (the compilation's own menus) and its `pick`, which switches to the `BGW1` or `BGW2` variant (Advance Wars' and Advance Wars 2's profiles at this cartridge's addresses, in `awRegions`) |
| Tests | `tests/regress/game-boy-wars-advance-1-2.json` (`tools/regress.py game-boy-wars-advance-1-2`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list game-boy-wars-advance-1-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The two games each run their own code at their own RAM addresses; which one is running is told by where the interrupt handler is (game 1 runs it from IWRAM, game 2 from the ROM).

## Rules

**GBW-1. The compilation's menus.** On the compilation's title and the screen picking a game, the second screen shows the logo (the compilation's title lettering, GAME BOY WARS ADVANCE 1+2, without PRESS START!). Both games use this logo on their own titles and menus too. The logo's edge is soft: a pixel outside its outline, mixed with the title's background there, is the outline's colour, see-through by as much as it was background, so it shows neither stray dots on a dark screen nor a jagged edge on a light one (the owner's decision, Dec 26, 2026).

**GBW-2. Game 1 is Advance Wars.** Once Game Boy Wars Advance is picked, the second screen follows [Advance Wars' rules](advance-wars.md) (AW-1 to AW-8), the computer's turn included (AW-4, AW2-4: the logo from ending your turn; in game 1 from the banner's end until v1.4.2's last test builds), with its known issue (won't fix): in Field Training the tutorial blocks SELECT and START, so the panels can't be brought up.

**GBW-3. Game 2 is Advance Wars 2.** Once Game Boy Wars Advance 2 is picked, the second screen follows [Advance Wars 2's rules](advance-wars-2.md) (AW2-1 to AW2-8): the unit intel or the Battle Intel, with everything else (the CO plate, the terrain and unit info, conversations) left on the game screen, and the logo on the computer's turn (AW2-4; not yet seen in game 2: no state of its computer's turn).

**GBW-4. Switching.** The second screen is set up again whenever the game running changes (a game picked, or back to the compilation's menus): it shows the logo until the new game's first picture.

## Not covered yet

Game 2's computer's turn (game 1's is checked: gbw-jp-1-computer-turn).
