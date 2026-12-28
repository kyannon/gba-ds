# Lilo & Stitch

| | |
|---|---|
| Releases | `ALTE` USA · `ALTP` Europe (and its Rev 1) |
| Dumps | `ALTE` cartridge `542aa4ac` (tested) · `ALTP` cartridge `2a10f7e4` (tested), Rev 1 `e7bc4ef1` (tested) |
| Profile | `src/profiles.c`: the `ALTE` entry |
| Tests | `tests/regress/lilo-and-stitch.json` (`tools/regress.py lilo-and-stitch`) |
| Toggle | `none`: one picture · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list lilo-and-stitch`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

START opens a blue panel with three boxes: the choices, the password (seven small faces) and a line of advice. The HUD is one thin row along the top of the level. On the second screen the panel's boxes are empty and hold the HUD's pieces instead.

## Rules

**LAS-1. Logo.** The title's surfboard with the name on it.

**LAS-2. In a level: the HUD in the pause panel's boxes.** The panel, opened on the hidden copy, without its password, advice or choices: in its bottom box the face, lives and health at twice their size, in the middle one the shots and grenades at one and a half times, in the top one the charge and the points at twice their size. The same for Stitch, Lilo and the ship; Lilo has no shots, so that box is empty. Europe's panel is its own (a moon, wider boxes). The HUD is never on the game screen, not for a frame either as a level comes up after its story.

**LAS-3. The password is never on the second screen.** Nor the advice or the choices.

**LAS-4. The pause.** The game's panel is on the game screen; the last picture stays on the second, through the fade to black and back, which it follows. The HUD never shows on the game screen as the pause comes and goes, and the logo doesn't show in between.

**LAS-5. Logo elsewhere.** The title, the menu, passwords, the story.

## Addresses and how it was checked

The HUD is sprites of palette 14, priority 0, rows 2-18; the face is 16x16 at 0,2, whatever its tile. The panel is BG0 (0x0004), told by the green edges of its boxes. The ship's levels are display mode 1. Levels were reached with the passwords on cheatcc.com (seven icons; DOWN goes through Stitch, Lilo, Scrump, gun, UFO, flower, rocket, pineapple). The recorded run (Corvus, a test version of BizHawk) plays right on none of 2.1, 2.6.1 and 2.9.1's cores. The sprites for the next frame are ready at 0x02006184 in the USA and both European releases: the HUD is known there a frame before it is drawn.

## Not covered yet

- Bosses.
- Europe's later levels (the same HUD in the USA).

## For the merge

Changelog line:

- **Lilo & Stitch** (USA, Europe): your lives, health, shots, grenades and points on the second screen, in the pause screen's own panel.

Wiki, Supported games:

**Lilo & Stitch**. START opens a blue panel with three boxes: the choices, the password (seven small faces) and a line of advice. The HUD is one thin row along the top of the level. On the second screen the panel's boxes are empty and hold the HUD's pieces instead.
