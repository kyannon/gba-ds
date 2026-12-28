# Lilo & Stitch 2: Hämsterviel Havoc (Lilo & Stitch in Japan)

| | |
|---|---|
| Releases | `BLSE` USA (Hämsterviel Havoc) · `BLSP` Europe · `BLSJ` Japan (Lilo & Stitch) |
| Dumps | `BLSE` cartridge `021a5755` (tested) · `BLSP` cartridge `a88587a6` (tested) · `BLSJ` cartridge `db1e7311` (tested) |
| Profile | `src/profiles.c`: the `BLSE` entry |
| Tests | `tests/regress/lilo-and-stitch-2.json` (`tools/regress.py lilo-and-stitch-2`) |
| Toggle | `none`: one picture · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list lilo-and-stitch-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

The game has no status screen: START is a menu. In a level the face, lives, health bar and score are along the top; they go to the second screen, larger, over the map of the island with the level under its magnifying glass.

## Rules

**LAS2-1. Logo.** The title's surfboard with the name on it, the badge with the 2, and in the USA the Hämsterviel Havoc box; Japan's own lettering, without a badge. Without the green towel, the characters or the beach.

**LAS2-2. In a level: the HUD over the map.** The face, lives and health bar, the score under them, and under that the picture and count of each other weapon Stitch has found, one under the other, at one and a half times their size at the top right, over the map the game shows before the level (the pause's Exit to Map), opened on the hidden copy once in each level and held still at 60% of its brightness. Till it has been taken (about a second) the pieces are on black.

**LAS2-3. What stays on the game screen.** Conversations and the tutorial's lines, whole: the speaker's face, the words and the bar behind them. The second screen keeps the HUD as it was meanwhile.

**LAS2-4. The pause and fades.** The pause menu is on the game screen; the second keeps the HUD as it was, and follows the white fade into the menu and back.

**LAS2-5. Logo elsewhere.** The title, the high scores, the menus, the map between levels, the story.

## Addresses and how it was checked

The HUD is BG3 (BG3CNT 0x0604) with the face a 32x32 sprite, tile 976, at 5,3. The pause: BG0CNT 0x0007, DISPCNT 0x0F40. The fades are the display's brightness (BLDCNT 0x00BF). A conversation is on the HUD's layer too, moved in by its scroll (BG3VOFS other than 0x1FE). The other weapons' counts are on the HUD's layer at x 192-239, rows 8 and 25, their pictures 16x16 sprites of priority 0 at x 196.

## Not covered yet

- Only the first level: the game opens the others one by one, and there is no save, code or recorded run for them. If a flying or driving level draws its HUD another way, it stays on the game screen there, with the logo on the second.

## For the merge

Changelog line:

- **Lilo & Stitch 2: Hämsterviel Havoc** (USA, Europe, Japan): Stitch's lives, health, score and weapons on the second screen, over the map that shows where the level is.

Wiki, Supported games:

**Lilo & Stitch 2: Hämsterviel Havoc (Lilo & Stitch in Japan)**. The game has no status screen: START is a menu. In a level the face, lives, health bar and score are along the top; they go to the second screen, larger, over the map of the island with the level under its magnifying glass.
