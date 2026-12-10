# GT Advance 2: Rally Racing

| | |
|---|---|
| Releases | `AGWE` USA · `AGWP` Europe · `AR7J` Japan (Advance Rally) |
| Dumps | `AGWE` cartridge `f335db88` (tested) · `AGWP` cartridge `73411578` (tested) · `AR7J` cartridge `86ed2599` (tested) |
| Profile | `src/profiles.c`: the `AGWE` entry (with `AGWP`; `AR7J` a variant) |
| Tests | `tests/regress/gt-advance-2-rally-racing.json` (`tools/regress.py gt-advance-2-rally-racing`) |
| Toggle | none |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list gt-advance-2-rally-racing`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-6).

The second screen follows the other racing games' ([Mario Kart: Super Circuit](mario-kart-super-circuit.md), [GT Advance Championship Racing](gt-advance-championship-racing.md), [V-Rally 3](v-rally-3.md)): the stage's HUD moves there, over the stage's own scenery, dimmed, as Mario Kart's is, and what you watch while you drive (the rev bar with your speed and gear, your position, the co-driver's pace notes) stays on the game screen. A rally stage has no course map: its "map" is the stage gauge, a bar up which your car's dot climbs from the start to the finish. Twice as big, it's the second screen's centrepiece, with the two clocks centred above and below it.

## Rules

**GT2-1. Logo.** The logo is the title screen's lettering, taken from the sprite layer above PRESS START from power-on: GT ADVANCE 2 RALLY RACING (USA, Europe) and Advance RALLY with its katakana (Japan).

**GT2-2. HUD moved, not copied.** While a stage is on (World Rally, Time Trial, Single Race, License: from the moment the stage's picture comes up, before the countdown, to the moment the game leaves it), each frame is drawn twice: the game screen without the HUD pieces that leave it, and the second screen with only those, so nothing behind them is lost. The HUD is the game's top row and figures, the stage gauge with your car's dot, and the bottom bar (Stage-Time, the rev bar). What the game puts over the road stays on the game screen: the country's banner and ROUND / LEG before a World Rally stage, the countdown (3, 2, 1, GO!), the pace notes (Hard Left...), YOU FAILED, the cars and the pause menu.

**GT2-3. Driving: game screen.** The game screen keeps the rev bar with your speed and gear where the game draws them (bottom right), and your place (Position, in World Rally and Single Race) moved into the top-left corner, where Total-Time was.

**GT2-4. Driving: second screen.** The second screen is laid out down its middle: Total-Time centred along the top (World Rally, Time Trial, Single Race), the stage gauge with your car's dot, twice as big, in the middle, and Stage-Time (a License test: its Time Limit) centred along the bottom. Behind them is the stage's own sky and scenery, without the road or its verge, taken as the stage starts (once the picture has faded in and, before a World Rally stage, the country's banner has gone): smoothed to fill the screen and dimmed (the owner's choice, Dec 8, 2026), so the HUD reads over it as Mario Kart's does. The HUD fades in from black with it as it's taken; until then (the stage's own fade-in and, before a World Rally stage, the banner) the second screen is black, nothing of the HUD on it yet (the owner's report on GT Advance, Dec 9, 2026). The game's fades in and out of a stage fade it with the game screen.

**GT2-5. Pause.** The pause menu (PAUSE, Cancel, Restart, Retire) stays on the game screen; the second screen keeps the HUD and the stage as they were before the game hid them, all through the pause and as it closes.

**GT2-6. Leaving a stage.** After Retire in the pause menu, or a License test's YOU FAILED, once the game leaves the stage for its RESULT or the menus, the second screen shows the logo.

**GT2-7. Logo elsewhere.** Wherever the stage's HUD is gone, the second screen shows the logo: the intro, the title, every menu (the game modes, the round and leg, the garage, the License's classes and chapters, options), the black loading screens and the results.

**GT2-8. One screen.** With `layout = single` the HUD stays where the game draws it.

**GT2-9. Practice.** Practice has no clocks or gauge, only the rev bar with your speed and gear, which stay on the game screen as the game draws them; the second screen shows the logo.

**GT2-10. Rewind.** Rewinding inside a race keeps the scenery behind the HUD as it was taken: it isn't taken again from the rewound moment, so it doesn't change as the camera goes back. Rewinding to before the race (its fly-over, countdown or a menu) lets it go with the HUD, and the next start takes it afresh and fades it in as usual (the owner's report, Dec 9, 2026: rewinding took it again).

## How it's told apart

All three releases (`AGWE` USA, `AGWP` Europe, `AR7J` Japan, *Advance Rally*) use the MTO race engine of GT Advance and GT Advance 3: display mode 1 with the picture split by line (an hblank interrupt): the sky on BG0, the scenery on BG1 at priority 1, the road on BG2 (affine); from line 80 BG1 is the bottom bar at priority 0 (`BG1CNT 0x5E48`). Above the road (BG2 from row 68) are the sky on BG0 (its rows 0 and 1 black, the backdrop's sky from row 2) and the scenery on BG1, its last two rows (66-67) a gravel verge, so the backdrop is BG0 and BG1's rows 0-65 (on Australia's first leg). The menus are mode 0. Japan's words differ (StageTime, LimitTime, km/h, Tight Left) in the same places.

The HUD's sprites are priority 0 in palettes 13 to 15:

- the top row (y 0-15): Total-Time (x 3-127) and Position (x 152-236), the words in palette 14 (tiles 645-667), the figures 8x16 in palette 15 (tiles 896-988);
- the stage gauge: 8x8 sprites at x 8 from y 67 down to 118, palette 13, tiles 640-644 (642 your car's dot);
- Stage-Time's (Time Limit's) figures at (68-131, 144), palette 15, on BG1's bar (x 3-134, rows 140-158); the speed and gear figures at x 218-234, palette 15, on the rev bar (BG1, x 152-237).

Addresses (`AGWE` and `AGWP` / `AR7J`):

- paused: `0x03000950` = 1 in every release (0 driving and in the menus). The game clears it a frame before its HUD is back on screen, so the picture stays a frame longer (`hud.freezeTail`).
- the stage's phase: `0x030069EC` / `0x0300626C`: 0 black, 2 to 6 fading in (5 the World Rally's banner), 7 the camera behind the car, 8 to 0x0A the countdown, 0x0B driving. The stage's backdrop is taken from 7.
- the mode: `0x03001A42` / `0x030019E2` (0 World Rally, 1 Time Trial, 2 Single Race, 3 License, 4 Practice; `0x03000C10` / `0x03000BC8` holds the menu's order).

`0x03000000` is the game's copy of the buttons (A is bit 0), not a pause flag.

## Accepted (not listed as a known issue)

- While paused, the empty bottom bar and rev bar aren't on the game screen (GT2-5): the game hides the figures there anyway, and the pause menu is clearer without them.
- Before a World Rally stage, while the country's banner is up, the second screen is black (GT2-4): the stage's picture is taken once the banner has gone and the camera is behind the car, and the HUD comes in with it.

## Not covered yet

- The end of a stage (crossing the finish, the game's own results after it) isn't in the tests: the harness can't drive a whole stage. A License test's end (YOU FAILED) is.
- Link play needs a link cable: not tried. Co-Driver mode has no driving.
- Stages tried: Australia's first leg, in World Rally in every release; its Time Trial and Single Race, the License's class B chapter 1 and Practice have cases in the USA release only (Practice in Japan's too).

## Exceptions

- The stage gauge drawn twice as big (as the other racing games' course maps are): a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution.
- The stage's own sky and scenery behind the HUD, twice as big and dimmed (as Mario Kart's is): the game's own pixels, only ever behind the HUD.

## For the merge

Changelog (games):

- **GT Advance 2: Rally Racing** (USA, Europe, and Advance Rally in Japan): on a stage (World Rally, Time Trial, Single Race, License), the HUD moves to the second screen, over the stage's own scenery, dimmed: the total time at the top, the stage gauge with your car's dot, twice as big, in the middle, and the stage time (a License test's time limit) at the bottom. The rev bar with your speed and gear, and your place, stay on the game screen, and so do the countdown, the pace notes and the pause menu. Practice, the menus, loading and results show the logo. Not yet tried: the end of a stage, and link play.

`docs/games/README.md`, the games table:

| [GT Advance 2: Rally Racing (Advance Rally in Japan)](gt-advance-2-rally-racing.md) | GT2 | `AGWE` + 2 |

`wiki/Supported-games.md`, the table:

| GT Advance 2: Rally Racing (Advance Rally in Japan) | `AGWE` `AGWP` `AR7J` | the stage's HUD over the stage's own scenery, with the stage gauge twice as big | |

and its section:

> ## GT Advance 2: Rally Racing
>
> The USA and European releases, and Japan's Advance Rally.
>
> The HUD is moved off the game screen rather than copied, so nothing behind it is lost.
>
> - **On a stage** (World Rally, Time Trial, Single Race, License):
>   - The game screen keeps the **rev bar** with your speed and gear (bottom right) and your **place** (Position) in the top-left corner.
>   - The second screen has **Total-Time** at the top, the **stage gauge** with your car's dot, twice as big, in the middle, and **Stage-Time** (a License test's Time Limit) at the bottom, over the stage's own scenery, dimmed.
>   - The countdown, the pace notes and YOU FAILED are drawn over the road and stay on the game screen.
> - The game's **pause menu** stays on the game screen, with the HUD on the second screen.
> - **Practice** has only the rev bar, which stays on the game screen; the second screen shows the logo, as it does everywhere else (the menus, loading and results).
> - With one screen (`layout = single`), the HUD stays where the game draws it.
