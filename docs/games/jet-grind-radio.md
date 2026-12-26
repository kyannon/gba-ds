# Jet Grind Radio (Jet Set Radio in Europe)

| | |
|---|---|
| Releases | `AJRE` Jet Grind Radio (USA) · `AJRP` Jet Set Radio (Europe): the same screens and registers |
| Dumps | `AJRE` cartridge `ae4142b5` (tested) · `AJRP` cartridge `716dc010` (tested) |
| Profile | `src/profiles.c`: the `AJRE` entry, for both codes (`jg_compose`) |
| Tests | `tests/regress/jet-grind-radio.json` (`tools/regress.py jet-grind-radio`) |
| Toggle | `none`: one picture |
| Status | supported since v1.9.4 (merged Dec 18, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list jet-grind-radio`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

START pauses a level on the area's map: an isometric picture of the area on a green graffiti splash, an arrow where Beat is, and the pause screen's commands (SLEEP, RADIO, RESUME, RETRY). The map is what the player pauses to look at, so it goes on the second screen while skating, and the HUD along the top of the game screen (the health and spray meter, the can count, the countdown) goes there too, in a row below the map (the owner's request, Dec 16, 2026).

## Rules

**JGR-1. Logo.** The logo is the title's JET GRIND RADIO graffiti (JET SET RADIO in Europe), sprites, the whole of it down to its bottom spike (the owner's note, Dec 17, 2026: it was cut off), without the rooftops behind it or the menu below.

**JGR-2. Skating: the area's map.** While the player skates a level (the tutorial's streets too), the second screen shows the pause screen's map, opened on the hidden copy: the green splash, the area's map and the arrow where Beat is, with its GRAFFITI LEFT box and count when the area has graffiti to spray (the owner's bug report, Dec 17, 2026: it was hidden with the commands), without SLEEP, RADIO, RESUME or RETRY (the pause screen's commands, for the hidden copy, not the player: Philosophy, "nothing there should make you look twice"). It's taken on a frame with the arrow shown (it blinks), as soon as the player skates and again every few seconds.

**JGR-3. Skating: the HUD below the map.** While the player skates, the HUD's sprites along the top of the game screen (the meter and the can count at the left, the countdown at the right) leave the game screen and go to the second screen, in a row below the map (their top on row 112), where SLEEP and RADIO were. The tutorial's instructions along the bottom stay on the game screen.

**JGR-4. Paused in the game: the moment, in greys.** When the player presses START while skating, the map and the HUD row on the second screen fade to black with the game screen, and as the pause screen fades in, so does the game screen as it was at that moment, in greys and held still (without the HUD, which isn't on the game screen: JGR-3), rather than showing the same map twice. As the pause closes, it fades to black with the pause screen, and the map and the HUD come in with the game (the owner's request, Dec 25, 2026: cross-fading straight between them was choppy; until v1.9.6 the second screen stayed black while paused). One never shows through the other: they change places only while both screens are black. Going back to the garage from the pause, the logo comes in instead. *An exception (Philosophy 1 and GEN-29):* the skater is in the picture, as it's a photograph of the moment, not a backdrop. A state saved while paused brings its picture back at once; one saved by v1.9.6 or before has none and comes up black, as does the pause on the Nintendo 3DS.

**JGR-5. Off the streets: the logo.** On the title and its menus, through the opening's comic and the screens between levels (anything that isn't skating or the pause screen), the second screen shows the logo, also when such a moment's state is loaded while skating: the map from before is put away (the owner's note, Dec 17, 2026: USA slots 3 and 4 kept the pause map).

## Addresses

The screens are told apart by the display's layers and one sprite each, the same in both releases: skating, BG2, BG3 and sprites on (DISPCNT `0x1C00`) with the HUD's meter (palette 0, 32x8, at 4,4); the pause screen, BG2 off with RESUME (palette 5, 64x32, at -12,94). The windows can't tell them (the tutorial has all three, `0xFC00`; the levels after it none, `0x9C40`: the owner's bug report, Dec 18, 2026, the second screen stayed empty there), nor can the display alone (the title's is a level's, `0x9C40`; the comic scenes and the character select have BG2 off). The pause screen's commands are its sprites in palettes 3 (SLEEP's and RADIO's icons), 5 (RESUME, RETRY and, after the tutorial, RETURN TO GARAGE) and 6 (SLEEP and RADIO, from row 52 down; GRAFFITI LEFT's count and words above them are palette 6 too, on a palette 11 box); the map is palette 2, its arrow the one 8x8 sprite there. The HUD is sprites with tiles 270-350 in the top 28 rows. START taken while skating: the bytes `0x02002948`, `0x02008E20`, `0x0201DB81` and `0x02021AD5` go from 1 to 0 on that frame (as the game's palette fade starts, before DISPCNT changes) and back to 1 as play goes on, the same in both releases; all four 0 with the skating layers counts as pausing (JGR-4).

## Not covered yet

- The levels past the tutorial (Shibuya-cho, the races, the boss chases, Jet Graffiti and the other modes): no state of them; the cases are the tutorial's first street in both releases.
- The screens between levels (results, the garage): taken to be off the streets (no HUD meter), not tried. Levels past the first after the tutorial, and Europe's past the tutorial: not tried.
- The four START bytes (JGR-4) were watched in the tutorial only: if a later level clears them all for something else while skating, the second screen would go dark there too.

## How the states were made

All from power-on in the harness, A every 90 frames through the opening: `title` (the title, settled), `comic` (the opening's comic, USA), `tutorial` (the tutorial's first street, UP held to skate), `paused` (START there).

## For the merge

- Changelog (Changes): "Jet Grind Radio: paused, the second screen shows the moment you paused at, in greys, instead of black."
- Cases: shared code changed: `blackShot` for `blackIf` (profiles.h, hud.c, hud.h, second.c; a SHOT section in states), which only this game sets. Cases to run at the merge: this game's and gunstar-super-heroes' (the other game with `blackIf`). It's an exception for the Philosophy page's list (the player's character on the second screen). Fixtures: branch `game/jet-grind-radio`.
