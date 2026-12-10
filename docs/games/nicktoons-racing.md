# Nicktoons Racing

| | |
|---|---|
| Releases | `ANQE` USA · `ANQP` Europe |
| Dumps | `ANQE` cartridge `50ab9bb6` (tested) · `ANQP` cartridge `babccefd` (tested) |
| Profile | `src/profiles.c`: the `ANQE` entry (`ANQP` a variant) |
| Tests | `tests/regress/nicktoons-racing.json` (`tools/regress.py nicktoons-racing`) |
| Toggle | `none` |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list nicktoons-racing`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

The second screen follows [Mario Kart: Super Circuit](mario-kart-super-circuit.md)'s: the race HUD moves there, with the course map twice as big over the course's own sky and scenery, and what you glance at while you drive (the item you hold, your place and the Speedburst meter) stays on the game screen, in its corners.

## Rules

**NTR-1. Logo.** The logo is the title's NICKTOONS RACING sign (its orange frame, NICKTOONS and the blue RACING panel), without the chequered flag and PRESS START behind and under it, taken from power-on (Europe: after English is picked on its language menu). Both releases have the same title.

**NTR-2. HUD moved, not copied.** While racing (in a Cup or Time Trial, from the countdown to the finish line on the last lap), each frame is drawn twice: the game screen without the HUD and the second screen with only the HUD, so nothing behind the HUD is lost. It starts on the last frame of the course's fly-over, the one before the game puts its HUD up, so the HUD is never on the game screen first, not even for a frame (the owner's choice, Dec 9, 2026). The HUD is the game's top layer and the racers' dots on the course map and the place numbers beside the portraits. The karts, the items and everything else on the track stay on the game screen.

**NTR-3. Racing: game screen.** The game screen keeps the item you hold in its top-left corner, your place in its top-right corner, as Mario Kart's, and the Speedburst meter in its bottom-right corner, all 4 pixels from the edges (the owner's choice, Dec 9, 2026), coming with the HUD on the second screen as it fades in, not before it (the game draws them half-built on its first frame), and whatever the game shows in the middle of the screen where it draws it: the countdown, FINAL LAP! and the lap time as you cross the line.

**NTR-4. Racing: second screen.** The second screen has the lap at the top left and the time with the lap times under it at the top right, as the game draws them; the three leading racers' portraits with their places down the left (not in Time Trial, which has none); and the course map with every racer's dot, twice as big, in the middle. Behind it all is a dimmed picture of the course's sky and scenery (not the road), in whole GBA pixels, taken as the countdown begins: till then the second screen is black, and the HUD fades in together with the scenery over 16 frames, never on a dark screen or without it, nor on the last course's scenery in a Cup's next course (the owner's choice, Dec 9, 2026).

**NTR-5. Pause.** The pause menu (and Try Again's question) stays on the game screen, with the last HUD on the second screen until the race goes on.

**NTR-6. Finish and results.** When you cross the line on the last lap, in a Cup, in Race for Fun or in Time Trial, in either release, RACE RESULTS moves to the second screen, over the course's sky and scenery, with the racers' places and times filling in there as they cross the line, while the karts drive on on the game screen, with PRESS START! under them, whole in every language (the French APPUIE SUR START ! is wider than the English text; the owner's request, Dec 9, 2026: Europe left it on the game screen); in a Cup, CUP RANKINGS after it the same way (or, if you don't qualify, FAILED TO QUALIFY with the retries you have left). The next course's fly-over with its name, the white fade after Try Again or Quit, Time Trial's Enter Name, the title and the menus show the logo.

**NTR-7. Europe.** The European release's races, pause, results and rankings look as the USA release's; only its BG tiles are numbered differently.

**NTR-8. One screen.** With `layout = single` the HUD stays where the game draws it.

**NTR-9. The title's demo.** When the title waits long enough, the game plays a race by itself. It stays as the game draws it, HUD and all on the game screen, and the second screen keeps the logo: no HUD is split off for it (the owner's report, Dec 9, 2026: its first frame showed on the game screen).

**NTR-10. A state saved on the pause menu.** A state saved while the pause menu is up comes back with the HUD on the second screen as it was when the game paused, fading in over the course's scenery (taken as the state loads) as at a race's start, and the pause menu on the game screen, with no piece of the HUD on it (the owner's report, Dec 9, 2026: it showed the logo). The game clears its HUD from its screen while paused, so GBA DS keeps the last HUD picture in the state, and holds it from the load to the end of the pause. Loaded into another course's race, it takes its own scenery, not that course's. A state saved paused before this has no picture of it: the second screen shows the course's dimmed scenery, with no HUD, until the race goes on, and then the HUD, as after any pause (the owner's report state is one).

**NTR-11. Rewind.** Rewinding inside a race keeps the scenery behind the HUD as it was taken: it isn't taken again from the rewound moment, so it doesn't change as the camera goes back. Rewinding to before the race (its fly-over, countdown or a menu) lets it go with the HUD, and the next start takes it afresh and fades it in as usual (the owner's report, Dec 9, 2026: rewinding took it again).

## How it's told apart

A race is display mode 1 (DISPCNT 0x9741): the sky on BG0 (priority 3), the scenery above the horizon and the road on the affine BG2 (the road from row 73 on every course seen: rows 0-72 are the sky and scenery), and the HUD on BG1 (BG1CNT 0x1808, its map at 0x0600C000). The fly-over before each race, the pause menu, RACE RESULTS and CUP RANKINGS keep those registers and are drawn on BG1 in the HUD's place, so the screens are told apart by what's on BG1 and in memory:

- racing, not the demo (0x03004820, 0 in every menu and race, 1 or more while the title's demo plays; the same in Europe): the LAP label at BG1's top left (map row 1, column 0: 0xC081; Europe 0xC0A1), and one frame before it, the fly-over's last, its timer (0x03005600, 2 more each frame from the fly-over's start; Europe 0x03005310) at 200 with that cell still empty (`hud.alt.onOr`). The game draws the HUD, and sets the rest of the race up, in one go after the frame's first line, on the frame its timer reaches 202, so nothing of the race alone leads it, and BG1 is put whole into the HUD from that frame's first line (`memLayers` decides at line 0, and the label isn't there yet). The fly-over lasts 100 or 101 frames by when you pressed A, so its length can't say; the timer is 202 on the HUD's first frame in every start tried: the two courses' Cup starts, Try Again and Time Trial, with the button pressed up to 7 frames apart, and Europe's Cup start. A race flag (0x03004EE8; Europe 0x03004BE0) is 0 from the menus to that frame and 1 from it through the results (`hud.backdropWhen`), but stays 1 into a Cup's next course, so the last course's scenery is dropped as the HUD comes on (`hud.backdropFresh`);
- paused: 0x030047C0 is 1, from the frame the game clears the HUD for the menu (the darkening, BLDCNT 0x00FD, comes a frame later); it stays 1 through Try Again's and Quit's fade to white (BLDCNT 0x00BF), which shows the logo;
- RACE RESULTS and CUP RANKINGS: 0x03004874 (Europe 0x03004888: its 0x03004874 is a constant) is 3 (1 from the fly-over through the race), from the frame RACE RESULTS replaces the HUD, in a Cup, in Race for Fun and in Time Trial (2 through a Time Trial's race);
- the fly-over: none of these (but its last frame, above).

The HUD's pieces on BG1: LAP 2-56 x 6-25, the portraits 2-31 x 32-119, the time 168-231 x 9-23 and the lap times under it (to row 39), the item box 112-135 x 8-31 (only while you hold an item), the place 8-31 x 129-143, the course map 196-227 x 108-141 on Mrs. Puff's Driving School, the meter 200-231 x 144-153, PRESS START! at the results 64-175 x 140-155 in English and German, 48-192 in French; in the middle the countdown, FINAL LAP! (80-158 x 48-55) and the lap time (88-150 x 64-71). The racers' dots on the map (tiles 981, yours, and 982) and the place numbers beside the portraits (989-991) are the only priority-0 sprites, palette 15; a whole race was scanned for others.

While paused the game has no HUD in its memory at all (BG1 holds only the pause menu, and no priority-0 sprite is in the object list); it draws it again from the game's variables once the race goes on, so a state saved paused can't give the HUD back by itself.

The game redraws BG1 as it changes screens, so BG1 goes into the HUD only on frames that start with the LAP label or the results (`hud.memLayers`): the pause menu stays on the game screen, and the HUD isn't drawn on the game screen for a frame as the race goes on again, nor RACE RESULTS at the finish.

Other addresses found (for tests and later rules): the six racers' blocks at 0x03005C50, 0x18C bytes each, you the last (X at +0, Y at +4, 16.16; speed +0x10; heading +0x42, 4096 to a turn, LEFT lowers it). The test states for the finish were made by steering your kart along the path a CPU racer drove (the scripts are in the lane's notes).

## Accepted (not listed as a known issue)

- The scenery behind the HUD is taken from the countdown's first frames.
- When the race goes on after a pause, the game draws its HUD back over two frames (the time's digits and the map's dots last), so the second screen shows it so too.
- RACE RESULTS and CUP RANKINGS are over the scenery taken as you cross the line. From a state loaded while they're up, it's taken then, from the camera that rises behind the karts after the finish, so it can show some of the road.

## Not covered yet

- The tests and fixtures cover only Cup 1's first two courses (Mrs. Puff's Driving School and the next). The owner has also played through every easy cup on the Linux desktop build (Dec 9, 2026), by hand. The other courses are expected to draw the same HUD, to have their road from row 73 and to count the fly-over the same way. If one doesn't, its HUD shows on the game screen for the one frame as the countdown starts, as it did before the owner's choice of Dec 9, 2026.
- Multiplayer (link cable): not tried.

## Exceptions

- The course map drawn twice as big (as Mario Kart's and the F-Zero games'): a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution.

## For the merge

Changelog line (under the open version's What's new):

- Nicktoons Racing (USA, Europe) is supported: while racing, the race HUD moves to the second screen (the lap and the times along the top, the leading racers' portraits, and the course map twice as big over the course's sky and scenery), and the item you hold, your place and the Speedburst meter stay on the game screen; RACE RESULTS and CUP RANKINGS on the second screen; the logo in the menus.

`docs/games/README.md`, the table row:

| [Nicktoons Racing](nicktoons-racing.md) | NTR | `ANQE` + 1 |

`wiki/Supported-games.md`, the table row and the section:

| Nicktoons Racing | `ANQE` `ANQP` | the race HUD: lap, times, the leading racers and the course map twice as big; the results | |

### Nicktoons Racing

The USA and European releases.

While racing, the game's HUD moves to the second screen, as in Mario Kart: Super Circuit: the lap and the time with your lap times along the top, the three leading racers' portraits down the left, and the course map with every racer's dot, twice as big, over a dimmed picture of the course's sky and scenery that it fades in with as each race starts. The item you hold and your place stay on the game screen, in its top corners, and the Speedburst meter in its bottom-right corner, as do the countdown, FINAL LAP! and the pause menu. At the finish, in a Cup, in Race for Fun and in Time Trial, RACE RESULTS (and in a Cup, CUP RANKINGS or FAILED TO QUALIFY) is on the second screen while the karts drive on, in both releases. The title and the menus show the logo.

Known issues: Multiplayer (link cable) hasn't been tried.
