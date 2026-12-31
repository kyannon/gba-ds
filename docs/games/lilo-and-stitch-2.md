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

**LAS2-2. In a level: the HUD over the map.** The face, lives and health bar, the score under them, and under that the picture and count of each other weapon Stitch has found, one under the other, at one and a half times their size at the top right, over the map the game shows before the level (the pause's Exit to Map), opened on the hidden copy once in each level and held still at 60% of its brightness. Each level has its own map, with that level under the glass: the last level's is dropped on the map between levels. Till it has been taken (about a second) the pieces are on black.

**LAS2-3. What stays on the game screen.** Conversations and the tutorial's lines, whole: the speaker's face, the words and the bar behind them. The second screen keeps the HUD as it was meanwhile.

**LAS2-4. The pause and fades.** The pause menu is on the game screen; the second keeps the HUD as it was, and follows the white fade into the menu and back.

**LAS2-5. Logo elsewhere.** The title, the high scores, the menus, the map between levels, the story.

**LAS2-6. An ally's health.** While Stitch has an ally, the ally's face and health bar are on the second screen too, whole, under the score, where the first item goes; the weapon in hand stays under them. None of it is left on the game screen. (The game has two rows there: an ally or an item in the first, the weapon in the second.)

## Addresses and how it was checked

The HUD is BG3 (BG3CNT 0x0604) with the face a 32x32 sprite, tile 976, at 5,3. The pause: BG0CNT 0x0007, DISPCNT 0x0F40. The fades are the display's brightness (BLDCNT 0x00BF). A conversation is on the HUD's layer too, moved in by its scroll (BG3VOFS other than 0x1FE). The other weapons' counts are on the HUD's layer at x 192-239, rows 8 and 25, their pictures 16x16 sprites of priority 0 at x 192-200. An ally's health bar is on the HUD's layer too, x 160-239, row 10; the face is a 32x32 sprite, tile 960, priority 0, at 149,1, and its lowest rows (24 and 25) are beside the weapon's picture. The level's own sprites use tile 960 as well, at priority 1.

The map between levels: BG0CNT 0x400B, BG2CNT 0x170C, DISPCNT 0x1500 (of 0x1F07). BG3 is off there, and its register is what the screen before left: 0x4409 after the pause, 0x1A0C after a story scene.

The level's record, in RAM (USA): score 0x0200ACB4, weapon 0x0200ACC0 and its count 0x0200ACC4, item 0x0200ACE8, ally 0x0200ACEC.

## Not covered yet

- Past the start of the second level: the game opens the others one by one, and there is no save, code or recorded run for them.
- Other allies than the first: a face wider than hers could be cut on the left. An ally in Europe's and Japan's releases (the same code, no state with one).
- If a flying or driving level draws its HUD another way, it stays on the game screen there, with the logo on the second.
