# Tales of Phantasia

| | |
|---|---|
| Releases | `AN8E` USA, Australia · `AN8P` Europe · `AN8J` Japan |
| Dumps | `AN8E` cartridge `01a0fca8` (tested) · `AN8P` cartridge `fa172a4a` (tested) · `AN8J` cartridge `d08819c1` (tested) |
| Profile | `src/profiles.c`: the `AN8E` entry (top_compose, top_virt); variants `AN8J` (the same) and `AN8P` (top_eur: its logo after the language screen and the warning) |
| Tests | `tests/regress/tales-of-phantasia.json` (`tools/regress.py tales-of-phantasia`) |
| Toggle | `none`: one picture, nothing to turn (GEN-14) |
| Status | on its branch (`game/tales-of-phantasia`), first side build Dec 18, 2026: the party only, the maps not reached yet |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list tales-of-phantasia`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why this screen

The owner's wish: the world or dungeon map (START) wherever there is one, and elsewhere the party's HP and TP, from the menu, its command list taken away and the party's boxes in the middle; the logo on the menus before the game, in scenes and the credits.

- **The party (Philosophy, 1 to 4).** The menu (SELECT) is the game's own screen, opened on the hidden copy. Taking its command list away and moving the four boxes to the middle is a small, mechanical change of the game's own window (principle 4: cropping, moving a block). The menu's hand and its ▼ (more members below: a scroll prompt) are hidden (principle 2).
- **The map** is the first build's open part: no state with a map START opens was reached (see Not covered yet).
- **No exception yet.** Keeping the party through a battle, as Breath of Fire does, would be one; it waits for a battle state (see Not covered yet).

## Rules

**TOP-1. The party.** Walking about (in a town, a building, a dungeon), the second screen shows the party's four boxes from the menu (SELECT): each member's portrait, name, level, HP and TP, and the experience to the next level, the game's own boxes at the game's size, in the middle of the screen on the menu's black, without the command list at its left, its hand or its ▼. It's opened on the hidden copy and taken again about once a second. With more than four members, the first four (the menu's own first view).

**TOP-2. The menu open.** With the menu open in the game, the same boxes are taken from it as they are.

**TOP-3. Last picture stays.** Where the player isn't walking about (a conversation, a scene, the menu's other pages, a battle), the last picture stays.

**TOP-4. Logo.** Before the first picture (the title, the opening, a state loaded in a conversation), the logo: the title's TALES OF PHANTASIA lettering (BG0) in its gold frame (sprites), above NEW GAME and the copyright lines, START skipping the opening.

**TOP-5. Europe and Japan.** Europe's release (English chosen on its language screen) and Japan's have the same menu and address and follow TOP-1 to TOP-4 the same way; Japan's menu has its words in Japanese, the boxes the same.

**TOP-6. Game screen untouched.** Nothing leaves the game screen.

## Facts about the game

- `0x03001A16` is 1 while the player walks about freely, 0 in conversations, scenes and with the menu open (the same IWRAM address in every release; checked in Totus, Cress's house, the Japanese save's last dungeon).
- The menu (SELECT): BG0CNT `0xD000`, BG1CNT `0xD403`, DISPCNT `0x1F60`; the command list on BG3 at the left (x 0 to 55), the four boxes on BG2 from x 56 (their gold `FFDE84` edge at 57) to the right edge, 182 pixels wide, 40 high each; the portraits are sprites; the hand is sprite tile 1, the ▼ below the fourth box tile 11 (palette 1).
- START opens nothing in towns, houses or the Japanese save's last dungeon (no map there).
- Europe asks the language first (A takes English), then a health and safety warning.
- Saves: the Japanese GameShark save (`saves/AN8J.sav`) is late in the game (Ratix, Klarth, Mint, Arche, Suzu...). The USA file given (`tales-of-phantasia.11053.sps`, a raw 8 KB file) isn't read by the game as it is, byte-swapped or padded to the 64 KB save, so the USA and European states are from new games.

## Known issues

- Conversations, scenes and battles keep the last party picture, its HP and TP from before (TOP-3); scenes and the credits don't show the logo yet.
- With more than four members, only the first four.

## Not covered yet

- **The world and dungeon maps (START).** No state reached one: the USA and European new games stop in Totus, the Japanese save is in the last dungeon, where START opens nothing. The owner's states of the world map and a dungeon with a map are asked for.
- **Battles**, the game over and the credits: no state yet.

## For the merge

Changelog line (New games):

- Tales of Phantasia: the party's boxes (HP, TP, level) from the menu while walking about.

Wiki section (Supported games):

### Tales of Phantasia

Walking about, the second screen shows your party's boxes from the menu (portrait, level, HP, TP and the experience to the next level), without the menu's command list. In conversations and scenes the last picture stays. USA, Europe and Japan.
