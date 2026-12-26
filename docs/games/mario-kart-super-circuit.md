# Mario Kart: Super Circuit

| | |
|---|---|
| Releases | `AMKE` USA · `AMKP` Europe · `AMKJ` Japan (Mario Kart Advance) |
| Dumps | `AMKE` cartridge `ed316e37` (tested), Virtual Console `c0e1cf38` · `AMKP` cartridge `20025842` (tested), Virtual Console `0dd2f94d` · `AMKJ` cartridge `30e99fcd` (tested), Virtual Console `3bd8a4f0` |
| Profile | `src/profiles.c`: the `AMKE` entry (with `AMKP`, `AMKJ`) |
| Tests | `tests/regress/mario-kart-super-circuit.json` (`tools/regress.py mario-kart-super-circuit`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list mario-kart-super-circuit`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**MK-1. HUD moved, not copied.** Each frame is drawn twice: the game screen without the HUD and the second screen with only the HUD, so nothing behind the HUD is lost.

**MK-2. Racing: game screen.** While racing, the game screen shows the track and karts, with the item box (and item) in its top-left corner and the place in its top-right corner; turn-ahead signs stay where the game puts them.

**MK-3. Racing: second screen.** The second screen has the coins, lap and time along the top, the top-four faces centred down the left and the course map with every racer's dot, twice as big (1.5x if it wouldn't fit), in the middle, over a dimmed picture of the course's sky and scenery captured as the race starts.

**MK-4. Results.** After the finish the lap times and the results table are on the second screen.

**MK-5. Podium.** After a cup, CONGRATULATIONS!, the cup name, the portrait, place, rank and cup table are on the second screen, over the podium's own scene (the sky, the castle, the road and the stand, without the drivers, crowd or trophy) at half its brightness, held still (GEN-29; until Dec 25, 2026 on black, until v1.4.11's later test builds on dark grey, and until v1.3.2's later test builds over the game's logo, as large as fitted and dimmed: at its own size, GEN-1, the place and cup table couldn't be read over it); the podium, crowd and trophy stay on the game screen.

**MK-6. Pause and menus.** The pause menu stays on the game screen with the last HUD below it; in the menus the second screen shows the logo.

**MK-7. One screen.** With `layout = single` the HUD stays where the game draws it.

## Exceptions

- MK-3's course map drawn twice as big (1.5x where it wouldn't fit), as the F-Zero games', Crash Nitro Kart's, V-Rally 3's and GT Advance 3's are: a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution.


## Not covered yet

- Europe and Japan are checked at a race's start and on the menus; their last lap, results, podium and pause haven't been run.
- Time Trial (its ghost), Quick Run and Battle mode haven't been tried.
- Link play needs a link cable: not tried.

## For the merge

- Changelog (Changes): "Mario Kart: Super Circuit: the cup podium's words and table are over the podium's own scene, dimmed, instead of black."
- Cases: this game's; src/hud.c changed (hud.scene.layers, nothing without it): the HUD games' cases. Fixtures: branch `game/mario-kart-super-circuit`.
