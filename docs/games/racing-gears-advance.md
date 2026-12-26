# Racing Gears Advance

| | |
|---|---|
| Releases | `BRAE` USA · `BRAP` Europe |
| Dumps | `BRAE` cartridge `bf648e5c` (tested) · `BRAP` cartridge `49a88e52` (tested) |
| Profile | `src/profiles.c`: the `BRAE` entry (`BRAP` a variant: `rga_eur`) |
| Tests | `tests/regress/racing-gears-advance.json` (`tools/regress.py racing-gears-advance`) |
| Toggle | none |
| Status | supported since v1.9.3 (merged Dec 15, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list racing-gears-advance`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The second screen follows the other racing games' ([V-Rally 3](v-rally-3.md), [Mario Kart: Super Circuit](mario-kart-super-circuit.md)): the race's HUD moves there and the course map is drawn twice as big. Unlike theirs, the whole HUD moves, as the game draws it (the owner's choice, Dec 15, 2026): your place and your speed too.

## Rules

**RGA-1. Logo.** The logo is the title screen's RACING GEARS ADVANCE, in white and orange on its dark shape with the chequered flag, and the light rim round all of it, cut from the title picture along that rim (without the small lettering along the top, the car or PRESS START). Europe's title comes after its language list and its first "Saving" screen, which the hidden copy passes with A; the logo is the same.

**RGA-2. HUD moved, not copied.** From the first frame of a race (the countdown) to the black screen after FINISHED!, in Championship, Quick Run and Practice, each frame is drawn twice: the game screen without the HUD and the second screen with only the HUD, so nothing behind it is lost. The HUD is the game's top layer and the racers' dots on the course map. The cars, the countdown, THIS WAY's arrow and everything else over the track stay on the game screen.

**RGA-3. Racing: game screen.** The game screen keeps the game's messages where the game draws them, in the middle of the screen: THIS WAY!, WEAPONS ENABLED, FINAL LAP! and FINISHED! with the lap's time, and the music's name as it slides up from the bottom (at a race's start, and when SELECT changes the music).

**RGA-4. Racing: second screen.** On the second screen, over the course itself from above as the race starts (without the cars or the HUD, held still at about a third of its brightness: GEN-29), where the game draws them: POS and your place in the top-left corner, the weapon you hold beside it, whole (nothing there without one), DAM and the damage bar in the top-right corner, LAP and the lap count in the bottom-left corner with the `$` sign beside it, MPH and your speed in the bottom-right corner. The course map with every racer's dot is in the middle, twice as big, between the weapon's rows and the bottom row (1.5x for a map too big for that: none of the 15 tracks' maps is).

**RGA-5. Pause.** The pause box (PAUSED, CONTINUE, EXIT GAME) stays on the game screen; the HUD stays on the second screen.

**RGA-6. Logo elsewhere.** Everywhere outside a race the second screen shows the idle logo: the intro (and Europe's language list and Saving screen), the title, every menu (the game type, the vehicles, the circuits and tracks, the weather, NEXT TRACK and its garage, RACE!), the starting grid, and after a race (RACE RANKINGS and the menus after it). Between the starting grid and the race the game cuts to black and back: the second screen cuts to black with it, and the race's HUD and track come up together with the race (the owner's choice, Dec 24, 2026).

**RGA-7. Finish.** As you cross the line on the last lap, the HUD stays on the second screen while FINISHED! and the lap's time show on the game screen; when the game goes black before RACE RANKINGS, the second screen goes black too, then the logo comes back.

**RGA-8. One screen.** With `layout = single` the HUD stays where the game draws it.

## How it's told apart

Both releases race in display mode 0 (`DISPCNT & 7 == 0`) with the HUD on BG0 at `BG0CNT = 0x1F08` (map in screen block 31, `0x0600F800`; priority 0). The title, every menu, the starting grid and RACE RANKINGS are mode-4 bitmaps. In a race, BG0's top-left cell is POS's first tile (`0xE2ED`: tile `0x2ED`, palette 14) and its bottom-left cell LAP's (`0xE2E5`, at `0x0600FCC0`): the messages and the pause box are drawn into BG0's middle and leave them alone, so a race, its countdown and its pause all match, Practice too. The black screen after FINISHED! keeps those registers but has nothing drawn: the logo comes back once the HUD has drawn nothing for a third of a second.

BG0's rows:
- the top bar, rows 0-15: POS and your place (x 0-53), DAM and the damage bar (x 162-239), each on a black tab;
- the weapon you hold, x 72-111, rows 0-23 (past the top bar): its icon a 4x3-cell block (cells 9-12 of rows 0-2, tiles `0x2C0`-`0x2CB`, palette 15, the icon changed by swapping those tiles) and a dot beside it (cell 13 of row 1); blank with no weapon. R fires it; every weapon seen fills the same box;
- the bottom bar, rows 152-159: LAP and the lap count (x 0-53), the `$` sign (x 57-62), MPH and the speed (x 179-239);
- the course map, a fixed corner of BG0: x 8-71, y 88-151 on every track (its lit part 41-64 pixels wide and 32-64 tall over the 15 tracks: drawn 2x, the tallest fills rows 24-151, between the weapon and the bottom bar);
- the messages and the pause box, in the middle (x 76-239 from row 84; the whole width above it from row 24, and rows 16-23 beside the weapon: the messages seen are on rows 32-39 and 48-63); the music's name, sliding up into the bottom bar's empty middle (x 64-178).

The racers' dots on the map are priority-0 8x8 sprites, tiles 942-956 (yours 942, the rivals' 944-956), palette 0. THIS WAY's arrow (tile 630, 32x32), the countdown and the cars (priority 1) and the scenery's sprites (priority 3) stay.

Other addresses (from the `.cht` files, the same in both releases; for tests): the laps, `0x02023CEE` (a halfword: `0x01FF` on the grid, the low byte the laps done, the high byte the lap shown; `0x0302` just before the line puts you on to FINISHED! as you cross it); the money `0x02032068`; the circuits open, `0x020380DC` and every 4 bytes after it (`0x6301` opens one; the classes in Quick Run: Alpha, Gamma, Delta, Epsilon, Omega, 3 tracks each).

## Not covered yet

- Link play (Multiplayer) wasn't tried: it needs a link cable.
- The finish was reached by setting the lap counter just before the line (`0x02023CEE`), not by racing three laps; the tracks other than Autobahn were reached in Quick Run with every circuit opened in memory, not by winning them.
- The weapons: one (a player's bug report, Dec 16, 2026, USA) was seen and fired with R; the others bought in the garage weren't tried, but the game draws each into the same 4x3-cell block.
- A music name longer than the bottom bar's empty middle (x 64-178) would have its ends on the second screen; the longest seen (HOTROD MEGASTYLE) fits.
- The Championship's end (after its last track) and any game over haven't been reached.

## Exceptions

- RGA-4's course map drawn twice as big, as Mario Kart: Super Circuit's is: a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution.
