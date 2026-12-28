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

In a stage a bar of readouts runs along the top and the time is at the bottom right. SELECT opens the Omega Factor, a honeycomb of the characters met so far. The readouts go to the second screen, larger, over the honeycomb.

## Rules

**ABOF-1. Logo.** The title's ASTRO BOY and OMEGA FACTOR (Japan's own lettering), without the ™ or Astro's face.

**ABOF-2. In a stage: the readouts over the honeycomb.** Astro's portrait with LIFE and the gauge at one and a half times their size at the top, SUPER and SCORE under it and TIME at the bottom at twice theirs. Behind them is the Omega Factor, opened on the hidden copy, at 45% of its brightness, without its page arrows: it fills up as characters are met. The same on foot and flying.

**ABOF-3. A boss's health** (ten small lights at the bottom left) stays on the game screen.

**ABOF-4. Pauses, scenes and the player's own Omega Factor.** Through the pause, a scene inside a stage and SELECT's own pages, the last picture stays, until the screen goes black.

**ABOF-5. Logo elsewhere.** The languages, the title, the files, stage select, a stage's title and the story.

## Addresses and how it was checked

The readouts are BG0 (BG0CNT 0x1F0C) and the portrait, a sprite at 0,-1 (palette 11, 15 in Japan). The pause: CONTINUE's last letter, tile 923 in palette 14, the first sprite. The Omega Factor: BG0CNT 0x1F82, BG1CNT 0x1E09, BG2CNT 0x1D0B. The whole first campaign (Drakodan's run on the USA release, 23 minutes, matched read for read: 80,954 of 80,954) was played in the app to the credits and looked through every 7.5 seconds.

## Not covered yet

- The second campaign (a save has it).
- While the player's own honeycomb is open, the darkened one is behind the readouts too.

## For the merge

Changelog line:

- **Astro Boy: Omega Factor** (USA, Europe, Japan): your life, super moves, score and time on the second screen, over the honeycomb of the characters you've met.

Wiki, Supported games:

**Astro Boy: Omega Factor (Tetsuwan Atom: Atom Heart no Himitsu in Japan)**. In a stage a bar of readouts runs along the top and the time is at the bottom right. SELECT opens the Omega Factor, a honeycomb of the characters met so far. The readouts go to the second screen, larger, over the honeycomb.
