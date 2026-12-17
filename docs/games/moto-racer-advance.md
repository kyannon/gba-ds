# Moto Racer Advance

| | |
|---|---|
| Releases | `A9ME` USA · `A9MP` Europe |
| Dumps | `A9ME` cartridge `2fdbe7a8` (tested) · `A9MP` cartridge `8cb19da0` (tested) |
| Profile | `src/profiles.c`: the `A9ME` entry (`A9MP` a variant: `mr_eur`) |
| Tests | `tests/regress/moto-racer-advance.json` (`tools/regress.py moto-racer-advance`) |
| Toggle | none |
| Status | in progress (branch `game/moto-racer-advance`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list moto-racer-advance`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The second screen follows the other racing games' ([GT Advance 2: Rally Racing](gt-advance-2-rally-racing.md), [Racing Gears Advance](racing-gears-advance.md)): the race's HUD moves there, over the course's own sky, dimmed. As the owner asked (Dec 16, 2026), the whole HUD moves, the top bar as the game draws it and the bottom pieces (the nitro meter, the lap counter and the speedometer) twice as big.

## Rules

**MRA-1. Logo.** The logo is the title screen's big MRA letters with Motoracer Advance under them, without the white ground around them or PRESS START. Europe's title comes later (after its own licence screen); the logo is the same.

**MRA-2. HUD moved, not copied.** From the first frame of a race (the start lights) to the screen after it, in every solo mode (Single Race, Championship, League, Progression; Cross, GP, Traffic, Ultimate), each frame is drawn twice: the game screen without the HUD and the second screen with only the HUD, so nothing behind it is lost. The HUD is the game's top layer. The riders, the turn arrows and the scenery stay on the game screen.

**MRA-3. Racing: game screen.** The game screen keeps, where the game draws them: the start lights, the turn arrows, and, at the finish, the lap times (LAP 1, LAP 2, LAP 3, RACE) as they slide in. Its first row, which the game fills with garbage in a race (its track layer drawn there out of place: the road's texture over the sky), is drawn as the row under it (the owner's report from the device, Dec 16, 2026).

**MRA-4. Racing: second screen.** On the second screen: the top bar (the time, the riders' places along the course, POS) along the top, where the game draws it; the nitro meter up the left edge, the lap counter (LAP) in the bottom-left corner and the speedometer (the speed, the gear and the rev bar) in the bottom-right corner, each twice as big. Behind them is the course's own sky and horizon, without the track, taken once the race is on (the camera down behind your bike), smoothed to fill the screen and dimmed; until then (the start lights) the HUD is over black.

**MRA-5. Pause.** The pause box (PAUSE, CONTINUE, RESTART, ABORT) stays on the game screen; the HUD stays on the second screen.

**MRA-6. Finish.** As the race ends, the HUD stays on the second screen while the lap times slide in on the game screen; when the game leaves the race (Try again, the results) the logo comes back.

**MRA-7. Logo elsewhere.** Everywhere outside a race the second screen shows the idle logo: the intro, the title, the language list, every menu (the modes, the race types, the track, the bike), Top 5, the options and the screens after a race.

**MRA-8. One screen.** With `layout = single` the HUD stays where the game draws it.

## How it's told apart

A race is display mode 1 with BG2 the sky and the track (affine) and the riders and scenery as sprites. The HUD is a text layer at priority 0 with its map in screen block 30 (`0x0600F000`), character block 3: BG0 in the USA's release (`BG0CNT 0x1E0C`), BG1 in Europe's (`BG1CNT 0x1E0C`; its BG0 is on, at priority 1, and empty). In a race, the HUD's map's first cell of row 1 (`0x0600F040`) is the top bar's left end (`0xF078`: tile `0x078`, palette 15), from the start lights to the screen after the finish, paused too. The menus are mode 0 or mode-4 bitmaps.

The HUD's rows: the top bar, rows 8-15; the nitro meter, x 2-7, rows 101-138; LAP, x 0-31, rows 151-159; the speedometer, x 176-239, rows 135-159. The start lights (x 0-45, rows 24-50), the pause box (the middle) and the lap times at the finish (from the right, rows 40-105) are on the HUD's layer too. The sky is the backdrop colour, written line by line (a gradient), above the horizon at row 68. The first row of a race's picture shows the track layer out of place (the road's texture over the sky; plainer, as blocks, with the split's lines drawn again): `mr_place` copies row 1 over it while the split is on.

Addresses (USA; Europe's 0x208 lower, from the RAM around them):

- the race's phase, `0x0201A55B` (Europe `0x0201A353`): 0 as it loads, 3 the camera coming down behind the bike, 4 racing (the start lights and the pause too), 7 the race over (the `.cht` file's "End Race" writes 7: the lap times slide in, then Try again).

## Not covered yet

- Link play (multiplayer) wasn't tried: it needs a link cable.
- The finish was reached by setting the race's phase to its end (the `.cht` file's "End Race"), not by racing three laps; the results after a win weren't seen (Try again was).
- Tracks tried: Kenya (Cross, Single Race), in both releases.

## Exceptions

- MRA-4's nitro meter, lap counter and speedometer drawn twice as big (as the racing games' course maps are, and as Max Payne's HUD is): a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution (the owner's choice, Dec 16, 2026).
- The course's own sky behind the HUD, smoothed and dimmed (as the other racing games'): the game's own pixels, only ever behind the HUD.
- MRA-3's first row drawn as the second while the HUD is split off: the game's own garbage there hidden, nothing new drawn (the owner's report, Dec 16, 2026).

## For the merge

Changelog (New games): Moto Racer Advance (USA, Europe): in a race, the whole HUD moves to the second screen over the course's own sky, dimmed, with the nitro meter, lap counter and speedometer twice as big; the start lights, the turn arrows and the pause menu stay on the game screen.

Wiki (`wiki/Supported-games.md`):

### Moto Racer Advance

- **In a race**: the whole HUD is on the second screen: the top bar with your time and place along the top, and the nitro meter, lap counter and speedometer twice as big, over the course's own sky, dimmed. The start lights, the turn arrows, the lap times at the finish and the pause menu stay on the game screen.
- **Everywhere else** (the title, the menus, the screens after a race): the game's logo.
- **Not tried:** link play.
