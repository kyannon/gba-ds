# Digimon Racing

| | |
|---|---|
| Releases | `BDGE` USA · `BDGP` Europe · `BDJJ` Japan |
| Dumps | `BDGE` cartridge `dadd4c10` (tested) · `BDGP` cartridge `4f1b0157` (tested) · `BDJJ` cartridge `c50468a8` (tested) |
| Profile | `src/profiles.c`: the `BDGE` entry (with `BDGP`; `BDJJ` in `variants[]`: `dr_jpn`) |
| Tests | `tests/regress/digimon-racing.json` (`tools/regress.py digimon-racing`) |
| Toggle | `none` |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list digimon-racing`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-6).

## Rules

**DR-1. Logo.** The logo is the title's lettering, taken from power-on: DIGIMON Racing in the USA and Europe (past the language list, English), デジモンレーシング on its chequered flag in Japan. Without the menu under it, the kart that drives across the title or the blue background.

**DR-2. HUD moved, not copied.** While racing (from the countdown to the finish, in every course and mode), only LAP and the course map move to the second screen. The rest of the HUD, the game's blue frame with everything in it, stays on the game screen where the game draws it, so nothing is on both screens.

**DR-3. Racing: game screen.** The game screen shows the course and the karts in the game's whole blue frame, as the game draws it: your place in the top-left corner, the time along the top (with the last lap's time under it after each lap), the energy gauge down the left side with the item you hold (its box) and your Digimon's own item (which comes with a full gauge), and the frame's right edge, plain: the socket the game cuts in it for LAP's pipe is filled in from the edge round it. Only LAP (with the little pipe it hangs on the frame by, which goes with it) and the course map are missing: the course shows through where they were. The countdown's lights, FINISH, the arrows and wrong-way signs over the track, and Digivolving are where the game draws them. In a boss battle, its dots stay in the place's corner.

**DR-4. Racing: second screen.** LAP, in its own box with the little pipe it hangs by, in the top-right corner (the pipe against the screen's edge as it is against the frame's in the game, five pixels down as the frame's top bar is thick), and the course map with every racer's dot, twice as big and centred on the screen, and nothing else: in the countdown LAP isn't drawn yet, so there is only the map, and a boss battle has no LAP, only its arena's map. Behind them is a dimmed picture of the course's own sky and scenery, taken as the race starts (or as a state is loaded mid-race) and kept through pauses: after RESUME RACE it is the same picture, not a new one.

**DR-5. Digivolving.** When you Digivolve, the game flashes its HUD white: the frame on the game screen and LAP and the map on the second screen flash with it, and each is laid out the same before and after.

**DR-6. Results.** After the finish, YOUR RESULTS (your lap times, then the racers' faces as they finish) is on the second screen as the game draws it, over the same scenery, while your kart drives on and the fireworks go off on the game screen. Nothing of the HUD flickers as it goes: the last HUD picture is held while the game swaps them.

**DR-7. Pause.** The pause menu (RESUME RACE, QUIT RACE) stays on the game screen, as the game draws it; the last LAP and map stay on the second screen. When you resume, LAP and the map go on from there, back on the second screen and nowhere else: not on the game screen even for the first frame (the pause menu stays that one frame longer instead), with the same scenery behind them and the racers' dots on the map the whole time: the game draws its sprites again two frames after the HUD, and the map keeps the dots it had until then.

**DR-8. Logo elsewhere.** The title, the menus (game modes, character, cup and track select, a course's preview), the zoom into the course before the countdown, RACE RESULTS and CUP STANDINGS after a race, and after QUIT RACE: the logo.

**DR-9. One screen.** With `layout = single` the HUD stays where the game draws it.

**DR-10. Rewind.** Rewinding inside a race keeps the scenery behind the HUD as it was taken: it isn't taken again from the rewound moment, so it doesn't change as the camera goes back. A pause and its resume after the rewind don't take it again either. Rewinding to before the race (its fly-over, countdown or a menu) lets it go with the HUD, and the next start takes it afresh and fades it in as usual (the owner's report, Dec 9, 2026: rewinding took it again).

## Exceptions

- DR-4's course map drawn twice as big, as Mario Kart's and the F-Zero games' are: a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution.

## Known issues

- A state loaded mid-race takes the scenery behind the HUD from the view at that moment; it stays until the next race.
- Underwater's sky is the sea's surface, which the game pales line by line; the picture behind the HUD doesn't follow that, so there it comes out dark and speckled.

## Not covered yet

- The Western Cup's courses (Desert Oasis, Toy Town, Desert Cliffs, Swamp Bog) were raced; the other eleven (and the Burning Cup's Desert Cliffs) were tried from their start (USA) with a save that opens every cup.
- The finish and results were reached by setting the lap counter in a test state (the race then finishes as it would after three laps), not by driving three laps; Trophy Room, a boss battle's end and link play haven't been tried. Time Trial was tried on Desert Oasis only.
- Europe and Japan are checked on their logos, a race's start and the pause; their finish and results haven't been run.

## For the merge

- Changelog (New games): **Digimon Racing** (USA, Europe and Japan): while racing, the game screen keeps the game's whole blue frame (your place, the time, the energy gauge, your items), and only LAP and the course map move to the second screen, the map with every racer's dot twice as big, over a dimmed picture of the course's scenery. After the finish, YOUR RESULTS is on the second screen; pausing keeps the menu on the game screen and LAP and the map on the second, and they go on after RESUME RACE; the title and the menus show the logo. Known limitation: only the Western Cup's courses and Time Trial's Desert Oasis have been raced so far.
- Rulesets table (docs/games/README.md), after Konami Krazy Racers: `| [Digimon Racing](digimon-racing.md) | DR | `BDGE` + 2 |`
- Supported games table: `| Digimon Racing | `BDGE` `BDGP` `BDJJ` | the whole blue frame on the game screen, LAP and the course map (twice as big) on the second; the results | |`
- Supported games section:

  ## Digimon Racing

  The HUD is moved off the game screen rather than copied, as in Mario Kart: Super Circuit.

  - **Racing:**
    - The game screen shows the course and the karts in the game's whole blue frame: your **place**, the **time**, the **energy gauge** and the **items** you hold, as the game draws them, with the countdown, FINISH, the signs over the track and Digivolving.
    - The second screen has only **LAP** (top left) and the **course map** with every racer's dot, twice as big.
    - Behind them is a dimmed picture of the course's own sky and scenery, captured as each race starts and kept through pauses.
  - **After the finish**, YOUR RESULTS is shown on the second screen while your kart drives on.
  - The game's **pause menu** stays on the game screen, with LAP and the map kept on the second screen. The title, the menus, RACE RESULTS and CUP STANDINGS show the logo.
  - With one screen (`layout = single`), the HUD stays where the game draws it.
  - Tried so far: the Western Cup's four courses, in Cup Race and Quick Race, Time Trial's Desert Oasis, and every other course and boss battle from its start. Not tried yet: a boss battle's end and link play.
