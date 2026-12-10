# Cartoon Network Speedway

| | |
|---|---|
| Releases | `ANRE` USA |
| Dumps | `ANRE` cartridge `066a2705` (tested) |
| Profile | `src/profiles.c`: the `ANRE` entry |
| Tests | `tests/regress/cartoon-network-speedway.json` (`tools/regress.py cartoon-network-speedway`) |
| Toggle | `none` |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list cartoon-network-speedway`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

The second screen follows [Mario Kart: Super Circuit](mario-kart-super-circuit.md)'s: the race HUD moves there, with the course map twice as big over the course's own scenery, and what you glance at while you drive (your place and the item you hold) stays on the game screen.

## Rules

**CNS-1. Logo.** The logo is the main menu's own: the CARTOON NETWORK block with speedway and its whole loop under it, drawn at twice its size, every pixel doubled and nothing added (the owner's choice, Dec 9, 2026). GBA DS takes it from the menu (it presses START at the title from power-on), from the menu's sprites alone, so the menu's icons and text and the title's sky, stands and racers aren't in it. Nothing of it is stored in GBA DS: its pixels come from the game.

**CNS-2. HUD moved, not copied.** While racing (Quick Race, Challenge and Championship races), each frame is drawn twice: the game screen without the HUD and the second screen with only the HUD, so nothing behind the HUD is lost. It starts as the race begins to fade in, while the screen is still black, so the HUD is never on the game screen first, and stays through the game's own fades (the finish, a restart). On the second screen nothing shows while the race fades in (not the HUD alone on a black screen): once it has, the HUD comes in with the scenery behind it, from black over 16 frames. The HUD is the game's top layer and the racers' dots on the course map. The countdown's traffic light, the karts, the items and everything else over the track stay on the game screen.

**CNS-3. Racing: game screen.** The game screen keeps your place in its top-left corner (OFF ROAD in its place while you're off the road), the item you hold in its top-right corner and your racer's portrait in its bottom-left corner (its face changes as things happen to you; the owner's choice, Dec 8, 2026): the place and the item the game's own 8 pixels from the edges, the portrait 8 pixels from the left and always the same 72 rows below where the game draws it, whatever its face, so it never moves, and your sidekick's picture box, once you've picked your sidekick up (the game draws it over the portrait's lower-left corner; sidekicks lie at fixed places on some courses, Plank is Ed's and Courage Muriel's), whole with it as the game draws them, its bottom on the screen's bottom edge, and nothing of it left on the second screen (the owner's choice, Dec 9, 2026), and whatever the game draws over the middle of the view where it draws it: the pause menu, "You have placed" at the finish, the green smoke when another racer's attack hits you, and in the Championship FAILED TO QUALIFY (Retry, Quit) with your tries left under it.

**CNS-4. Racing: second screen.** The second screen has the time, the points you've just scored and your star score along the top as the game draws them, the stars you've found and the lap at the bottom left, and the course map with every racer's dot, twice as big, in the middle; nothing else of what the game draws over the view. Behind it all is a dimmed picture of the course's sky and scenery, without the road, taken once the race has faded in (so it isn't dark; it comes in from black, the HUD with it) and smoothed to fill the screen, as Mario Kart's is (the owner's choice, Dec 8, 2026).

**CNS-5. Finish and results.** When you cross the line on the last lap, "You have placed" and your place stay on the game screen and the HUD on the second screen while your kart drives on. As the game turns to white for RESULTS, the second screen shows the logo, and it stays through RESULTS and the SUMMARY menu after it.

**CNS-6. Pause and menus.** The pause menu stays on the game screen, with the HUD on the second screen until the race goes on. Restart and Quit show the logo as soon as the game leaves the race (Restart: until the race begins to fade in again). The title, the menus, the character and course screens and RESULTS show the logo, as do the Championship's results and "Get ready for" between its races and a Challenge's RESULTS.

**CNS-7. One screen.** With `layout = single` the HUD stays where the game draws it.

**CNS-8. Rewind.** Rewinding inside a race keeps the scenery behind the HUD as it was taken: it isn't taken again from the rewound moment, so it doesn't change as the camera goes back. Rewinding to before the race (its fly-over, countdown or a menu) lets it go with the HUD, and the next start takes it afresh and fades it in as usual (the owner's report, Dec 9, 2026: rewinding took it again).

## How it's told apart

A race is display mode 1 (DISPCNT 0x1741) with the HUD on BG0 (BG0CNT 0x0700). Above the horizon the game switches to mode 0 for its sky and scenery (rows 0-53, then a flat band of the ground's colour down to the road at row 56 or 57; the switch is at line 53 or 54, and only drops to line 50 once you've finished, as the camera pulls back): BG3 (the city, Playground's hills, Bravo Burbs' skyline), BG1 (lamp posts and fences, trees, houses) and on Playground BG2 (the clouds), which below the horizon is the road. The title is mode 0 with BG2 alone (DISPCNT 0x1440; its logo has the loop's ends and the "s" hidden behind Johnny Bravo's hair and Courage, so it isn't used), the menus and RESULTS mode 0 too (0x1140, 0x1540). The main menu's logo is sprites alone, in rows 0-44 at the top left, 85 pixels wide; its icons and "Single Player" are sprites from row 56 down.

The race fades in from black with BLDY falling from 16 to 0 (BLDCNT 0x00FF) while the registers already say "race", from the first frame (still black) and with the game's HUD drawn from the second: the HUD turns on with the registers and stays on while they say so, through the game's own fades, and the scenery is taken when BLDY reaches 0 (`hud.backdropWhen`), the HUD held back on the second screen till then (`hud.backdropHud`). The pause menu, "You have placed", FAILED TO QUALIFY and the green smoke of an attack (Cow's: her portrait laughs in yours) are drawn on BG0 over the HUD, in a window in the middle of the screen (72-167 x 40-119; the smoke reaches its top, the pause box starts at row 56), and FAILED TO QUALIFY's tries below it (80-167 x 128-151); nothing of the HUD is between the top row and the bottom, between the portrait and the map, so everything there (72-179 x 24-159) goes back onto the game screen. Restart, Quit and the end of the finish leave mode 1 at once (DISPCNT 0x1B40, a light blue screen, then 0x0001 through the black or white); in a whole race logged frame by frame (7356 frames from GO to the end of "You have placed") the registers never left the race's values, so the logo comes back 4 frames after they change (`hud.goneAfter`), not the usual 20.

The HUD's pieces on BG0: the time 8-71 x 8-15, the portrait 8-63 x 16-71 (56 pixels square, 7 by 7 tiles from tile 0x43 in palette 14; the twelve racers have seven faces each, in the ROM from 0x3F168 as a palette and seven faces, 0x2B00 bytes a racer; no face is taller than the square, and the lowest lit row is 46 to 55 of its 56), the points 96-143 x 8-23, the star score 176-231 x 8-23, the item box 200-231 x 24-55 (only while you hold an item), the sidekick's picture box 3 tiles square (tiles 0x74-0x7C, palette 13) at 8-31 x 64-87, put into the map over the portrait's lower-left tiles and below them when the sidekick is picked up (and kept: in the owner's report "Sidekick unlock" it came up 193 frames into the replay and was still there 84 frames later), the place or OFF ROAD 9-39 x 104-119, the stars found 8-31 x 128-151, LAP 40-63 x 136-151, the course map within 185-230 x 116-156 on the twelve courses (Desert Drive's is the tallest, 41 rows; Alpine Antics' the widest, 46 columns). The racers' dots are the first six sprites, 8x8 and priority 0; every other sprite is priority 1. Their tiles and palette change from course to course (Big City: tiles 42 for the others and 43 for you, palette 10; Playground 288 and 290, palette 12; Bravo Burbs 43 and 302, palette 11).

Other addresses found (for tests and later rules): the racers' blocks at 0x02002978, 0x118 bytes each, six racers, you the last (the Y position at +0, X at +4, both 1/256ths; speed +0x1C; heading +0xA4, 0x10000 to a turn, smaller to the left). The test states for the finish were made by steering your kart along the path a CPU racer drove (the scripts are in the lane's notes).

## Accepted (not listed as a known issue)

- Far off the road at the course map's edge, your dot on the second screen's map can be cut at the map's edge (it's drawn from the map's box as measured when the race starts, as in Mario Kart).
- A state loaded during "You have placed" takes its scenery with the camera pulled back, so the scenery's lowest rows can show the far road.
- The scenery behind the HUD is about three times its size (Mario Kart's is about twice): its sky and scenery are only 54 rows above the road, so a smaller zoom wouldn't fill the second screen. It is softer than Mario Kart's for that; its sides are cut (the middle 80 of the 240 columns show).

## Not covered yet

- The sidekick box: seen with Johnny Bravo's sidekick in the owner's report and with Ed's Plank and Muriel's Courage in screenshots; how long it stays, and the other racers' sidekicks, aren't known. A face that doesn't reach the square's bottom row (some of Courage's, Cow's, Chicken's and Super Cow's) stands a little higher than the 16 rows above the edge, as the game draws it.
- All twelve courses were tried with everything unlocked (the owner's state, from the game's password): the same HUD and registers on each; cases for Big City, Playground, Bravo Burbs, Edopolis, Alpine Antics, Desert Drive and Movie Mayhem, the ones that differ (where the game switches modes, the horizon, the map's size). Down on the Farm, Farm Frolics, Hot Rod Johnny, Scary Speedway and Construction Derby were looked at once and have no case.
- The Championship's trophy after its last race: not reached (it's expected to be a menu, the logo).
- Two Player (link cable): not tried.

## Exceptions

- The course map drawn twice as big (as Mario Kart's and the F-Zero games'): a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution.

## For the merge

Changelog line (under the open version's What's new):

- Cartoon Network Speedway (USA) is supported: while racing, the race HUD moves to the second screen (the time, points and star score along the top, the stars found and the lap, and the course map twice as big over the course's scenery), and your place, the item you hold and your racer's portrait stay on the game screen, in its corners; the logo in the menus.

`docs/games/README.md`, the table row:

| [Cartoon Network Speedway](cartoon-network-speedway.md) | CNS | `ANRE` |

`wiki/Supported-games.md`, the table row and the section:

| Cartoon Network Speedway | `ANRE` | the race HUD: time, points, star score, stars, lap and the course map twice as big | |

### Cartoon Network Speedway

The USA release.

While racing (Quick Race, Challenge and the Championship), the game's HUD moves to the second screen, as in Mario Kart: Super Circuit: the time, the points you've just scored and your star score along the top, the stars you've found and the lap at the bottom left, and the course map with every racer's dot, twice as big, over a dimmed picture of the course's sky and scenery. Your place and the item you hold stay on the game screen in its top corners and your racer's portrait in its bottom-left corner, as do the countdown, the pause menu, an attack's smoke and "You have placed" at the finish. The title, the menus and the results show the logo.

Known issues: Two Player (link cable) hasn't been tried.
