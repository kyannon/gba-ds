# Taxi 3

| | |
|---|---|
| Releases | `AXQF` France (French only) |
| Dumps | `AXQF` cartridge `2d2b0c11` (tested) |
| Mods | `AXQF` Taxi 3 English Translation v1.0 `39f2e6fd` (tested) |
| Profile | `src/profiles.c`: the `AXQF` entry |
| Tests | `tests/regress/taxi-3.json` (`tools/regress.py taxi-3`) |
| Toggle | none |
| Status | in testing (branch `game/taxi-3`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list taxi-3`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The second screen follows [James Bond 007: Everything or Nothing](007-everything-or-nothing.md): the mission's current goal, which the game keeps in START's menu, always in view, with the time and the speed beside it (the owner's request, Dec 27, 2026). The goal's words are the ROM's own, so the English translation shows in English without anything being done for it, and nothing here reads a word or where the text is stored.

## Rules

**TX3-1. Logo.** The logo is the title screen's orange TAXi and white 3 in its ring, with their black shadow; without the taxi. The English translation's title is the same.

**TX3-2. Moved, not copied.** While you drive, the time, the speed and the panel at the top right (the distance to the next stop, or your place in a race) leave the game screen: each frame is drawn twice.

**TX3-3. Driving: game screen.** The game screen keeps the revs and the gear, the turn signs, the countdown and the game's messages.

**TX3-4. Driving: second screen.** The time, the speed and the distance or place are along the top, at their own size, where the game draws them. Under them is the blue taxi meter with the mission's current goal (OBJECTIF), as START's menu shows it, without the menu's choices or its > cursor. Behind them is the street the mission starts in, taken as the drive starts (GEN-29), dimmed. The goal is taken again about every second, and at once when a pause closes, so a new one shows by itself.

**TX3-5. Pause.** START's meter is on the game screen; the second screen keeps the goal, the time and the speed as they were (the game slides them off the top as it pauses).

**TX3-6. One screen.** With `layout = single` everything stays where the game draws it.

**TX3-7. Logo elsewhere.** The companies, the title, the menus, the briefings, the map before a mission and the results show the idle logo, and the goal is forgotten.

**TX3-8. The English translation.** Everything here holds with it on: the logo, the pieces, and the goal in English.

**TX3-9. The gauges.** The gas gauge, and the thin red bar beside it in the missions that have one, are to the right of the goal and no longer on the game screen (the owner's request, Dec 28, 2026). They are taken with the goal, so they can be a second behind. With one screen they stay on the game screen.

## How it's told apart

The game's screen is `0x03007018`: `0x1D` driving, its pause too. The pause is `0x03000164`, its cursor `0x03000165` (0 Continuer, 1 Objectif, 2 Quitter), Objectif's page `0x03000428`; the page's value is set before its picture is drawn, so the capture waits for a picture that isn't the menu's and holds still. The gauges are painted into the street's picture by two calls (`0x08010264` the gas, `0x08010282` the red bar), taken out of the played copy's ROM and left in the hidden copy's, whose next street has them. The meter is painted into the road's mode 4 picture (rows 20-123, x 54-181), so it is cut out along its own rounded outline. The time, the speed and their panels are priority-0 sprites in rows 2-25; the distance's panel is priority 1 in palettes 9 and 10. The mission is `0x03000150` (0 to 11).

## Not covered yet

- A mission's end ("Well done!", "Too late") and its results.
- Missions 3, 5, 7 and 10 (as the game numbers them); the others were started by telling the game their number.
- What the thin red bar counts: it was full whenever it was seen.

## For the merge

Changelog line (New games): "**Taxi 3** (France, and in English with the translation patch): while you drive, the mission's current goal is on the second screen, on the taxi's blue meter, with the time, the speed and the distance to the next stop above it and the gas gauge beside it."

`wiki/Supported-games.md`, the table: `| Taxi 3 | `AXQF` | driving: the mission's goal, with the time, speed and distance | |`

Its section:

### Taxi 3

While you drive, the second screen shows the mission's current goal on the taxi's blue meter, as the game's own menu does. The time, the speed and the distance to the next stop (or your place in a race) are above it, and the gas gauge is beside it.

The game came out only in French. With the English translation patch on, the goal is in English too. While the game is paused, the second screen keeps everything as it was. The logo shows everywhere else.

`docs/games/README.md`, the table: `| [Taxi 3](taxi-3.md) | TX3 | `AXQF` |`

`translations/taxi-3/README.md`: take out "Taxi 3 is not on GBA DS's list of supported games ... It plays on one screen."
