# Jet Grind Radio (Jet Set Radio in Europe)

| | |
|---|---|
| Releases | `AJRE` Jet Grind Radio (USA) · `AJRP` Jet Set Radio (Europe): the same screens and registers |
| Dumps | `AJRE` cartridge `ae4142b5` (tested) · `AJRP` cartridge `716dc010` (tested) |
| Profile | `src/profiles.c`: the `AJRE` entry, for both codes (`jg_compose`) |
| Tests | `tests/regress/jet-grind-radio.json` (`tools/regress.py jet-grind-radio`) |
| Toggle | `none`: one picture |
| Status | on its branch (`game/jet-grind-radio`), first side build Dec 16, 2026 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list jet-grind-radio`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

START pauses a level on the area's map: an isometric picture of the area on a green graffiti splash, an arrow where Beat is, and the pause screen's commands (SLEEP, RADIO, RESUME, RETRY). The map is what the player pauses to look at, so it goes on the second screen while skating, and the HUD along the top of the game screen (the health and spray meter, the can count, the countdown) goes there too, in a row below the map (the owner's request, Dec 16, 2026).

## Rules

**JGR-1. Logo.** The logo is the title's JET GRIND RADIO graffiti (JET SET RADIO in Europe), sprites, without the rooftops behind it or the menu below.

**JGR-2. Skating: the area's map.** While the player skates a level (the tutorial's streets too), the second screen shows the pause screen's map, opened on the hidden copy: the green splash, the area's map and the arrow where Beat is, without SLEEP, RADIO, RESUME or RETRY (the pause screen's commands, for the hidden copy, not the player: Philosophy, "nothing there should make you look twice"). It's taken on a frame with the arrow shown (it blinks), as soon as the player skates and again every few seconds.

**JGR-3. Skating: the HUD below the map.** While the player skates, the HUD's sprites along the top of the game screen (the meter and the can count at the left, the countdown at the right) leave the game screen and go to the second screen, in a row below the map (their top on row 112), where SLEEP and RADIO were. The tutorial's instructions along the bottom stay on the game screen.

**JGR-4. Paused in the game: the logo.** While the pause screen is open in the game, the second screen shows the logo, not the same map twice; the map and the HUD come back as it closes.

**JGR-5. Off the streets: the logo.** On the title and its menus, through the opening's comic and the screens between levels (anything that isn't skating), the second screen shows the logo.

## Addresses

None in RAM: the screens are told apart by DISPCNT's top six bits (the layers and windows), the same in both releases: `0xFC00` skating (BG2, BG3, sprites and the three windows), `0xF800` the pause screen (BG2 off). The title has `0x9C00`, the comic scenes `0x1000` / `0x1800`. The pause screen's commands are its sprites in palettes 3 (SLEEP's and RADIO's icons), 5 (RESUME and RETRY) and 6 (SLEEP and RADIO); the map is palette 2, its arrow the one 8x8 sprite there. The HUD is sprites with tiles 270-350 in the top 28 rows.

## Not covered yet

- The levels past the tutorial (Shibuya-cho, the races, the boss chases, Jet Graffiti and the other modes): no state of them; the cases are the tutorial's first street in both releases.
- The screens between levels (results, the garage): taken to be off the streets (no windows), not tried.

## For the merge

Changelog line (New games):

- Jet Grind Radio (Jet Set Radio in Europe): skating, the area's map from the pause screen, with the health meter, can count and countdown moved off the game screen into a row below it.

Wiki section (Supported games):

### Jet Grind Radio

While you skate, the second screen shows the area's map from the pause screen, with the arrow where Beat is, and the health and spray meter, the can count and the countdown in a row below it, off the game screen. While the pause screen is open, on the title and through the comic scenes, it shows the logo. Jet Grind Radio in the USA and Jet Set Radio in Europe.

## How the states were made

All from power-on in the harness, A every 90 frames through the opening: `title` (the title, settled), `comic` (the opening's comic, USA), `tutorial` (the tutorial's first street, UP held to skate), `paused` (START there).
