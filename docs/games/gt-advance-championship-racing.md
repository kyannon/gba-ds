# GT Advance Championship Racing

| | |
|---|---|
| Releases | `ACAE` USA, Europe · `AG7J` Japan (Advance GTA) |
| Dumps | `ACAE` cartridge `8c411acc` (tested) · `AG7J` cartridge `fdc82e98`, Rev 1 `fca59484` (tested) |
| Profile | `src/profiles.c`: the `ACAE` entry (`AG7J` a variant) |
| Tests | `tests/regress/gt-advance-championship-racing.json` (`tools/regress.py gt-advance-championship-racing`) |
| Toggle | none |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list gt-advance-championship-racing`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-6).

The second screen follows the other racing games' ([Mario Kart: Super Circuit](mario-kart-super-circuit.md), [GT Advance 3: Pro Concept Racing](gt-advance-3-pro-concept-racing.md), [V-Rally 3](v-rally-3.md)): the race's HUD moves there, the course map twice as big, over the course's own scenery, dimmed, as Mario Kart's is; what you watch while you drive (the rev counter with your speed and gear, your place) stays on the game screen. It's laid out as GT Advance 3's, the same series' and engine's: the times and the lap along the top and bottom edges, as the game draws them, and the map in the middle.

## Rules

**GT1-1. Logo.** The logo is the title screen's lettering, taken from power-on: GT ADVANCE CHAMPIONSHIP RACING in yellow and black (USA, Europe) and Advance GTA with its bar and katakana (Japan), each cut out of the title picture along its outline (`src/logo_masks.c`), none of the car behind it.

**GT1-2. HUD moved, not copied.** While a race is on (Championship, Quick Race, Time Attack: from the moment the race's picture comes up, before the start lights, to the moment the game leaves the race), each frame is drawn twice: the game screen without the HUD pieces that leave it, and the second screen with only those, so nothing behind them is lost. The HUD is the game's top bar and figures, the course map with its dots, and the bottom bar (LAPTIME, the rev counter's dial). What the game puts over the track stays on the game screen: the course's name and the start lights, WRONG WAY, the cars and the pause menu.

**GT1-3. Racing: game screen.** The game screen keeps the rev counter with its needle, your speed and gear where the game draws them (bottom right), and your place (POSITION, in Championship and Quick Race) moved into the top-left corner, where TOTALTIME was.

**GT1-4. Racing: second screen.** On the second screen, where the game draws them: TOTALTIME (top left), LAP with the laps of the race (top right), LAPTIME (bottom left), and the course map with every car's dot, twice as big, in the middle: centred across the screen and, between TOTALTIME and LAP above and LAPTIME below, with as much room above it as below, so that a small map isn't low on the screen and the largest (Winding-2 Speedstar, Circuit-4 Drift Park) touch neither (the owner's choice, Dec 9, 2026, from every course's map side by side), a state of another course loaded included. The game slides the map in from the left after the green light, and on the second screen it slides in with it, in step, whole, from the screen's left edge to its place (the owner's reports, Dec 9, 2026: never cut off part way, nor popping in all at once); it stays there through the race, whichever way the cars' dots go past the track's edges (her report "It moved", the same day), and slides out the same way when the game slides it off at the finish. Where the cars' dots meet TOTALTIME, LAP or LAPTIME, they go under them (her report, the same day). Behind them is the course's own sky and scenery, without the road, taken as the race starts (once the picture has faded in and, before a Championship race, the camera has finished its turn round the car and settled behind it): smoothed to fill the screen and dimmed (the owner's choice, Dec 8, 2026), so the HUD reads over it as Mario Kart's does. The HUD fades in from black with it as it's taken; until then (the race's own fade-in and, before a Championship race, the turn round the car) the second screen is black, nothing of the HUD on it yet (the owner's report, Dec 9, 2026). The game's fades in and out of a race fade it with the game screen.

**GT1-5. Pause.** The pause menu (PAUSE, CANCEL, RESTART, RETIRE) stays on the game screen; the second screen keeps the HUD and the course as they were before the game hid them, all through the pause and as it closes. The game screen shows the pause menu over the track alone (the game hides the needle and figures; the rev counter's dial and the bottom bar go with the HUD).

**GT1-6. Retire.** After RETIRE in the pause menu, once the game leaves the race for its RESULTS, the second screen shows the logo.

**GT1-7. Logo elsewhere.** Wherever the race's HUD is gone, the second screen shows the logo: the intro, the title, every menu (the modes, the classes, the garage, the courses, options), the black loading screens and the results.

**GT1-8. One screen.** With `layout = single` the HUD stays where the game draws it.

**GT1-9. Practice.** Practice has no times, lap or map, only the rev counter with your speed and gear, which stay on the game screen as the game draws them; the second screen shows the logo.

**GT1-10. Rewind.** Rewinding inside a race keeps the scenery behind the HUD as it was taken: it isn't taken again from the rewound moment, so it doesn't change as the camera goes back. Rewinding to before the race (its fly-over, countdown or a menu) lets it go with the HUD, and the next start takes it afresh and fades it in as usual (the owner's report, Dec 9, 2026: rewinding took it again).

## How it's told apart

Both releases (`ACAE` USA and Europe, `AG7J` Japan, *Advance GTA*) use GT Advance 3's MTO race engine: display mode 1 with the picture split by line (an hblank interrupt): the sky on BG0, the scenery on BG1 at priority 1 and the road on BG2 (affine); from line 80 BG1 is the bottom bar at priority 0 (`BG1CNT 0x5E48`), which is what the registers hold as a frame ends. Above the road (BG2 from row 68) are the sky on BG0 (with its own dark band at rows 64-67) and the treeline on BG1 (rows 40-63), so the backdrop is BG0 and BG1's rows 0-63 (on Hornet). The menus are mode 0. Japan's words differ (km/h for MPH) in the same places, and its RAM is mostly 0x130 bytes lower from 0x03005000 (0x50 lower round 0x03001200).

The HUD's sprites are priority 0 in palettes 7 to 11:

- the top bar: eight 32x16 sprites in palette 8 (tiles 708-764) across the top (y 0-15): TOTALTIME (x 0-115), POSITION (x 118-178), LAP (x 180-239); their figures 8x16 in palette 7 (tiles 664-704);
- the course map, one 64x64 at (0, 16), tile 788, palette 10, sliding in from the left after the green light (on the second screen whole while it slides: the HUD draws the map and its dots as far right as the game has them left of (0, 16), and the big map goes that far left of its place in proportion, from off the second screen's edge: `hud.mapAt.with`, `hud.mapAt.slide`; drawn under the HUD's other pieces: `hud.mapAt.under`; the map's own rows (its sprite's, not the dots) centred between rows 15 and 142, the rows between TOTALTIME and LAPTIME: `hud.mapAt.top`); its dots 8x8, tile 852 (yours, red) and 853 (the rivals, blue), palette 11;
- LAPTIME's figures at (55-118, 141), palette 7, on BG1's bar (x 4-119, rows 143-158);
- the rev counter's dial on BG1 (x 174-236, rows 109-156), its needle (tile 772, palette 9) and the speed and gear figures (x 154-205, y 142, palette 7).

Addresses (`ACAE` / `AG7J`):

- paused: `0x03005D0C` / `0x03005BDC` = 1 (0 racing and in the menus). The game clears it a frame before its HUD is back on screen, so the picture stays a frame longer (`hud.freezeTail`).
- the course's fly-round before a Championship race: `0x03005628` / `0x030054F8` = 1 (0 from the moment the camera settles behind the car; 0 throughout in the other modes). The course's backdrop is taken once it's 0 and BLDY is 0 (the race faded in).
- the mode: `0x03001220` / `0x030011D0` (0 Championship, 1 Quick Race, 2 Time Attack, 3 Practice).

`0x03000000` is the game's copy of the buttons (A is bit 0), not a pause flag.

## Accepted (not listed as a known issue)

- While paused, the rev counter's dial and the empty bottom bar aren't on the game screen (GT1-5): the game shows them empty there, with the needle and figures hidden; the pause menu is clearer without.
- Before a Championship race, while the camera turns round the car, the second screen is black (GT1-4): the course's picture is taken once the camera is behind the car, where it stays for the race, and the HUD comes in with it.
- On the 3DS the course map doesn't slide in on the second screen: it comes up whole once it's in its place (GT1-4), as armGBA draws no shifted copy of a sliding map.

## Not covered yet

- The end of a race (crossing the line on the last lap, the game's own results and replay after it) isn't in the tests: the harness can't drive three laps. By hand: GOAL! should stay on the game screen and the map slide off the second screen with the game's own slide, then the logo.
- Link play (VS) needs a link cable: not tried.
- Courses: the fixtures have a state for every one of the game's 32 courses (both releases have the same 32, in the same order; the states are the USA and European release's, Japan has none of its own). The tests drive Hornet in every mode and in both releases, and check the map's place on Hornet, Winding-2 Speedstar (the tallest map), Dirt-3 Dirt Park and City-4 Yellow Post (the shortest), with a state of another course loaded over a race. The other courses' maps were checked once, outside the tests, from their states (centred, with as much room above as below), and have no case of their own.

## Exceptions

- The course map drawn twice as big (as the other racing games' are): a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution.
- The course's own sky and scenery behind the HUD, twice as big and dimmed (as Mario Kart's is): the game's own pixels, only ever behind the HUD.

## For the merge

Changelog (games):

- **GT Advance Championship Racing** (USA, Europe, and Advance GTA in Japan): in a race (Championship, Quick Race, Time Attack), the HUD moves to the second screen, over the course's own sky and scenery, dimmed: the total time and lap along the top, the lap time at the bottom left, and the course map with every car's dot, twice as big, centred between them. The rev counter with your speed and gear, and your place, stay on the game screen, and so do the start lights and the pause menu. Practice, the menus, loading and results show the logo. Not yet tried: the end of a race, and link play.

`docs/games/README.md`, the games table:

| [GT Advance Championship Racing (Advance GTA in Japan)](gt-advance-championship-racing.md) | GT1 | `ACAE` + 1 |

`wiki/Supported-games.md`, the table:

| GT Advance Championship Racing (Advance GTA in Japan) | `ACAE` (USA and Europe) `AG7J` | the race's HUD over the course's own scenery, with the course map twice as big | |

and its section:

> ## GT Advance Championship Racing
>
> The USA and European release, and Japan's Advance GTA.
>
> The HUD is moved off the game screen rather than copied, so nothing behind it is lost.
>
> - **Racing** (Championship, Quick Race, Time Attack):
>   - The game screen keeps the **rev counter** with your speed and gear (bottom right) and your **place** (POSITION) in the top-left corner.
>   - The second screen has **TOTALTIME** and **LAP** along the top, **LAPTIME** at the bottom left, and the **course map** with every car's dot, twice as big, in the middle, centred between the times above and below it (sliding in from the left with the game's own, the dots going under the times), over the course's own sky and scenery, dimmed.
>   - The course's name, the start lights and WRONG WAY are drawn over the track and stay on the game screen.
> - The game's **pause menu** stays on the game screen, with the HUD on the second screen.
> - **Practice** has only the rev counter, which stays on the game screen; the second screen shows the logo, as it does everywhere else (the menus, loading and results).
> - With one screen (`layout = single`), the HUD stays where the game draws it.
