# Astro Boy: Omega Factor (Tetsuwan Atom: Atom Heart no Himitsu in Japan)

| | |
|---|---|
| Releases | `BTAE` USA · `BTAP` Europe · `BTAJ` Japan (Tetsuwan Atom: Atom Heart no Himitsu) |
| Dumps | `BTAE` cartridge `e8619031` (tested) · `BTAP` cartridge `1e2e8937` (tested) · `BTAJ` cartridge `e2d94b0d` (tested) |
| Profile | `src/profiles.c`: the `BTAE` entry |
| Tests | `tests/regress/astro-boy-omega-factor.json` (`tools/regress.py astro-boy-omega-factor`) |
| Toggle | `none`: one picture · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list astro-boy-omega-factor`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

In a stage a bar of readouts runs along the top and the time is at the bottom right. SELECT opens the Omega Factor, and L there Astro's own page (LIFE, PUNCH, LASER...) on a dark blue grid. The readouts go to the second screen, larger, over that grid.

## Rules

**ABOF-1. Logo.** The title's ASTRO BOY and OMEGA FACTOR (Japan's own lettering), without the ™ or Astro's face.

**ABOF-2. In a stage: the readouts over the blue grid.** The portrait with LIFE and the gauge, and SUPER to their right as in the game, across the whole width at the very top, at one and a half times their size; TIME in the middle and SCORE at the bottom in the middle, at twice theirs. Behind them is the grid of Astro's own page (SELECT, then L), without anything that's written on it. The same on foot and flying.

**ABOF-3. A boss's health** (ten small lights, which the game has at the bottom left) stays on the game screen, in the middle of its bottom edge.

**ABOF-4. Pauses, scenes and the player's own Omega Factor.** In the pause the last picture stays, darkened evenly as the game is, whichever line is chosen. Through a scene inside a stage and SELECT's own pages it stays as it was, until the screen goes black.

**ABOF-5. Logo elsewhere.** The languages, the title, the files, stage select, a stage's title and the story.

## Addresses and how it was checked

The readouts are BG0 (BG0CNT 0x1F0C) and the portrait, a sprite at 0,-1 (palette 11, 15 in Japan). The pause: CONTINUE's last letter, tile 923 in palette 14, the first sprite. How dark the game is is read from the readouts' white (0x050001C2, 0x7FFF when lit). The Omega Factor: BG0CNT 0x1F82, BG1CNT 0x1E09, BG2CNT 0x1D0B. The whole first campaign (Drakodan's run on the USA release, 23 minutes, matched read for read: 80,954 of 80,954) was played in the app to the credits and looked through every 7.5 seconds. The grid is Astro's page's BG2. The HUD slides in from the top in three frames; the sprites for the next frame are ready at 0x03004010 (Japan 0x03000F18), by which it is known.

## Not covered yet

- The second campaign (a save has it).
- As a stage begins, and as a boss does, the top of the HUD is on the game screen for one frame: nothing tells it is coming before it is drawn.

## For the merge

Changelog line:

- **Astro Boy: Omega Factor** (USA, Europe, Japan): your life, super moves, time and score on the second screen, over the grid of Astro's own page.

Wiki, Supported games:

**Astro Boy: Omega Factor (Tetsuwan Atom: Atom Heart no Himitsu in Japan)**. In a stage a bar of readouts runs along the top and the time is at the bottom right. SELECT opens the Omega Factor, and L there Astro's own page (LIFE, PUNCH, LASER...) on a dark blue grid. The readouts go to the second screen, larger, over that grid.
