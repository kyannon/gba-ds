# Tales of Phantasia

| | |
|---|---|
| Releases | `AN8E` USA, Australia · `AN8P` Europe · `AN8J` Japan |
| Dumps | `AN8E` cartridge `01a0fca8` (tested) · `AN8P` cartridge `fa172a4a` (tested) · `AN8J` cartridge `d08819c1` (tested) |
| Profile | `src/profiles.c`: the `AN8E` entry (top_compose, top_virt); variants `AN8J` (the same) and `AN8P` (top_eur: its logo after the language screen and the warning) |
| Tests | `tests/regress/tales-of-phantasia.json` (`tools/regress.py tales-of-phantasia`) |
| Toggle | `none`: one picture, nothing to turn (GEN-14) |
| Status | on its branch (`game/tales-of-phantasia`), first side build Dec 18, 2026; the world map and the menu's fade from the owner's device reports, Dec 19 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list tales-of-phantasia`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why this screen

The owner's wish: the world or dungeon map (START) wherever there is one, and elsewhere the party's HP and TP, from the menu, its command list taken away and the party's boxes in the middle (widened to the full width, Dec 19); the logo on the menus before the game, in scenes and the credits.

- **The party (Philosophy, 1 to 4).** The menu (SELECT) is the game's own screen, opened on the hidden copy; with the menu open in the game, the logo (the player is looking at the menu already). Taking its command list away and widening the four boxes to the screen's width (their plain columns drawn more times, nothing new drawn) is a small, mechanical change of the game's own window (principle 4: cropping, stretching a plain part). The menu's hand and its ▼ (more members below: a scroll prompt) are hidden (principle 2).
- **The world map (Philosophy, 2 and 4).** The game's own little map (START: its framed MAP box in the corner, with the party's blinking position), opened on the hidden copy whether the player has it up or not, enlarged to fill the second screen: the owner's wish of Dec 19 (bug report 1). It's the game's own picture; the game screen keeps it or not as the player chose.
- **One exception: the little map moved and enlarged (TOP-7, TOP-8).** The game's corner map taken from the hidden copy and drawn 2½ times as big on the second screen and left off the game screen, as Grand Theft Auto Advance's minimap is (twice as big), the owner's wishes of Dec 19. Keeping the party through a battle, as Breath of Fire does, would be another; battles keep the last picture (TOP-3).

## Rules

**TOP-1. The party.** Walking about where the game has no map (a town, a building, a dungeon without one: TOP-7), the second screen shows the party's four boxes from the menu (SELECT): each member's portrait, name, level, HP and TP, and the experience to the next level, the game's own boxes widened to the screen's full width (the plain space left of each portrait and between the portrait and the name made wider: the owner, Dec 19), without the command list at its left, its hand or its ▼. It's opened on the hidden copy and taken again about once a second. With more than four members, the first four (the menu's own first view).

**TOP-2. The menu open: the logo.** With the menu open in the game (any of its pages: Status, Title, Items...), and on the name entry, which uses the menu's screens, the second screen shows the logo, idle; the party or the map comes back about a second after it closes (the owner, Dec 19: logo-only while navigating the menu; before, the boxes were taken from the open menu, and its Title page and Japan's name entry gave broken pictures).

**TOP-3. Last picture stays.** Where the player isn't walking about (a conversation, a scene, the menu's other pages, a battle), the last picture stays. So does it while the game's screen fades out or is faded to black (closing the menu with B, going through a door): the second screen doesn't fade with it (the owner's device report, Dec 19: slot 2). No picture is taken in a battle (the game's walking flag stays on there).

**TOP-4. Logo.** Before the first picture (the title, the opening, a state loaded in a conversation), the logo: the title's TALES OF PHANTASIA lettering (BG0) in its gold frame (sprites), above NEW GAME and the copyright lines, START skipping the opening.

**TOP-5. Europe and Japan.** Europe's release (English chosen on its language screen) and Japan's have the same menu and address and follow TOP-1 to TOP-4 the same way; Japan's menu has its words in Japanese, the boxes the same. The little map's flag is at another address in each (TOP-7): USA `0x02017B35`, Europe `0x02017D75`, Japan `0x02017B15` (the owner's reports, Dec 19: no map in Europe and Japan before).

**TOP-6. Game screen untouched.** Nothing leaves the game screen but the little map (TOP-8).

**TOP-7. The world map.** On the world map the second screen always shows the game's little map (START): its framed MAP box with the map and the party's position (the blinking mark, taken while it shows), enlarged to fill the second screen's height (2½ times, from the box's 64 pixels to 160), on black, whether the player has it up on the game screen or not (the owner's device report, Dec 19: bug report 1). It's opened on the hidden copy and taken again about once a second, so the mark follows the party. Where START opens no map (towns, buildings), the party (TOP-1).

**TOP-8. The little map off the game screen.** On the world map, whenever the game has its little map up (START), its framed box (the frame, the map in it and the party's blinking mark) and START's zoom outline as it opens or closes are left off the game screen, the field drawn whole there, while the second screen shows it enlarged (TOP-7): the owner's wish of Dec 19 (slot 4). START still puts it away and brings it back in the game; only the game screen doesn't draw it.

## Facts about the game

- `0x03001A16` is 1 while the player walks about freely, 0 in conversations, scenes and with the menu open (the same IWRAM address in every release; checked in Totus, Cress's house, the Japanese save's last dungeon).
- The menu (SELECT): BG0CNT `0xD000`, BG1CNT `0xD403`, DISPCNT `0x1F60`; the command list on BG3 at the left (x 0 to 55), the four boxes on BG2 from x 56 (their gold `FFDE84` edge at 57) to the right edge, 182 pixels wide, 40 high each; the portraits are sprites; the hand is sprite tile 1, the ▼ below the fourth box tile 11 (palette 1).
- START opens nothing in towns, houses or the Japanese save's last dungeon (no map there).
- The world map: display mode 1 (DISPCNT `0x3761`), the field on BG2; START toggles the little map, `0x02017B35` 1 while it's up (0 off; 0 in towns), its frame a 64x64 sprite (tile 32, palette 1, the party's mark blinking in it, about 16 frames on and off) at 172, 94, sliding in and out over some 8 frames, the map itself on BG0 (x 176 to 231, y 98 to 153), blended over the field.
- A battle: DISPCNT `0x1340`, BG0CNT `0x1502`, BG1CNT `0x5605`; `0x03001A16` stays 1 there. Battles run at 30 frames a second on a GBA too (the picture changes every other frame); a faster CPU (GTA-8's setting, 150 to 300 %) doesn't change that, so it isn't offered.
- Closing the menu (B): the menu's registers stay while the screen darkens (BLDCNT `0x3FFF`, BLDY up to 16 over 5 frames) and some 30 frames after, black, with `0x03001A16` already 1.
- Europe asks the language first (A takes English), then a health and safety warning.
- Saves: the Japanese GameShark save (`saves/AN8J.sav`) is late in the game (Ratix, Klarth, Mint, Arche, Suzu...). The USA file given (`tales-of-phantasia.11053.sps`, a raw 8 KB file) isn't read by the game as it is, byte-swapped or padded to the 64 KB save, so the USA and European states are from new games.

## Known issues

- Conversations, scenes and battles keep the last picture, its HP and TP from before (TOP-3); scenes and the credits don't show the logo yet.
- A message the game drew on BG0 over the world map while its little map is up would be left off the game screen with it (TOP-8); none was seen there (the world map's BG0 holds only the little map in the states tried).
- The little map is enlarged 2½ times, so its pixels are drawn alternately 2 and 3 wide.
- Battles feel slower than walking about: the game runs them at 30 frames a second, as on a GBA.
- With more than four members, only the first four.

## Not covered yet

- **Dungeon maps (START).** No dungeon with a map reached: whether START's map there is the same box (TOP-7 would then cover it) is untested.
- The game over and the credits: no state yet.

## For the merge

Changelog line (New games):

- Tales of Phantasia: the world map (the game's little map, enlarged) on the world map, and the party's boxes (HP, TP, level) from the menu while walking about elsewhere.

Philosophy page, its list of exceptions:

  - Tales of Phantasia's little world map, the game's own corner map taken off the game screen and drawn 2½ times as big on the second screen, whether the player has it up or not;

Wiki section (Supported games):

### Tales of Phantasia

On the world map, the second screen always shows the game's little map (START), enlarged, with your party's position. Walking about elsewhere, it shows your party's boxes from the menu (portrait, level, HP, TP and the experience to the next level), without the menu's command list. In conversations, scenes and battles the last picture stays. USA, Europe and Japan.
