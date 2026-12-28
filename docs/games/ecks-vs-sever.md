# Ecks vs. Sever

| | |
|---|---|
| Releases | `AESE` USA (English, French, German, Spanish, Italian) |
| Dumps | `AESE` cartridge `86a861f1` (tested) |
| Profile | `src/profiles.c`: the `AESE` entry; what it needs is in `src/ecks.inc` |
| Tests | `tests/regress/ecks-vs-sever.json` (`tools/regress.py ecks-vs-sever`) |
| Toggle | `none`: one picture, the HUD (GEN-14) |
| Status | new, on its branch `game/ecks-vs-sever`: tried on the device twice (Dec 28, 2026), good; the two-stick controls still to try on a device with two sticks |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list ecks-vs-sever`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

The game has no map, and no page of objectives once a mission has begun: its pause is three lines over the view. What can move is the HUD: the health bar, the ammunition and the clips along the top of the game screen.

- **The HUD moves over, twice as big (Philosophy 1 and 2; the size an exception, 6).** It's read at a glance there, and the game screen is clear.
- **The menus' own picture behind it (Philosophy 4, GEN-29).** The blueprint and the city of the game's menus, dimmed and still, so the second screen isn't a few figures on black.
- **What you aim with stays (Philosophy 2).** The crosshair, the weapon and the messages stay on the game screen.

## Rules

**EVS-1. Logo.** The logo is the title's ECKS SEVER with the torn red V behind it, without the picture around them or PRESS START. The words are almost black, so they have a thin light edge, drawn by GBA DS.

**EVS-2. In a mission: the HUD.** While you play, the health bar with its number, the ammunition and the clips leave the game screen and are on the second screen at twice their size, as one block: the ammunition and the clips above, the health bar under them. A number that gets wider moves nothing else. The sniper rifle's scope changes nothing there.

**EVS-3. Behind it, the menus' picture.** Behind the HUD is the picture of the game's menus (a blueprint and a city) without their text, held still at 45% of its brightness. It's made once, with the logo: for the few seconds that takes the first time, the HUD is on black.

**EVS-4. Paused: the HUD stays.** While the game is paused the second screen stays as it is.

**EVS-5. Everywhere else: the logo.** The title, the menus, the briefings and a mission's end show the logo.

**EVS-6. Two-stick controls.** With **FPS** under Controls (GEN-36): the left stick walks and sidesteps; the right stick turns; R1 fires; the bottom and left buttons act (doors, switches); the right button and L1 crouch while held; the top button and SELECT take the next weapon. With the sniper rifle, R1 raises the scope and then fires; the right stick aims, up and down too, and the left stick zooms (up is closer).

**EVS-7. Fades.** As a mission starts, as it's completed, and as you leave it from the pause menu, the second screen fades with the game screen, and the HUD never shows on the game screen. After the black, the logo comes up.

## Addresses

- `0x0200B7B0` (32 bits): `0x28` a briefing, `0x2A` and `0x2B` a mission fading in, `0x2C` playing, `0x2D` to `0x31` the pause and the ways in and out of it (`0x2F` leaving the mission), `0x36` and `0x37` a mission complete. The game draws its HUD in all of them from `0x2A` on.
- `0x02012750`: the player (a pointer), 0 outside a mission; at +0x38 the weapon in hand, whose halfword at +0x22 is 0 while the sniper rifle's scope is up.
- The HUD is sprites of priority 0 in palettes 13 (numbers, ammunition, clips) and 14 (the bar), their tops in rows 2 to 10. The crosshair is palette 6, messages and the pause menu 0 and 1, the weapon priority 1.

## Not covered yet

- **Europe's release (`AESP`).** Its ROM wasn't in the files, so it isn't supported. It should need only a variant: the two addresses above, and the title's timing.
- **A mission's end** was seen by setting the game's state to it, not by playing one through. **Mission Failed** wasn't reached.
- **Multiplayer.** Not looked at.

## For the merge

- **Changelog (New games):** **Ecks vs. Sever** (USA): your health, ammunition and clips, twice as big, on the second screen. With two analog sticks, pick **FPS** controls: left stick to move, right stick to turn, R1 to fire.
- **Wiki, Supported games:** Ecks vs. Sever (USA). In a mission: health, ammunition and clips at twice their size. Controls: GBA or FPS (two sticks).
- **Philosophy, exceptions:** the HUD at twice its size; the two-stick controls (GEN-36), in the exceptions list beside the four-button and SNES layouts (written on the shared branch).
