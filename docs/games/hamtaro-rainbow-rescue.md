# Hamtaro: Rainbow Rescue

| | |
|---|---|
| Releases | `A84P` Europe (English, French, German, Spanish, Italian) · `A84J` Japan (*Tottoko Hamutarou 4: Nijiiro Daikoushin Dechu*) |
| Dumps | `A84P` cartridge `5d051081` (tested) · `A84J` cartridge `1b6e5617` (tested) |
| Profile | `src/profiles.c`: the `A84P` entry, with `A84J` in `variants[]` |
| Tests | `tests/regress/hamtaro-rainbow-rescue.json` (`tools/regress.py hamtaro-rainbow-rescue`) |
| Toggle | `views`, `HELD`: the town's map and the Items (HRR-2, HRR-3), both taken together · GEN-14 |
| Status | tested on the device on every release (Dec 28, 2026); the map's fades (HRR-5) since then, not yet |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list hamtaro-rainbow-rescue`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

Hamtaro walks about town looking for the rainbow's colours, with other Ham-Hams following him. The game's map of the town shows the places opened so far and who is with him, but only when he goes from one place to another. The Items he can trade or use are two screens away in the menu. A two-screen GBA would have kept the map up and had the Items a button away (Philosophy 1 and 2). Both are taken as the game draws them (Philosophy 3 and 4). Nothing is an exception to the Philosophy: leaving out the cursors and prompts is its rule 2. The Stickers and the Colouring Book aren't used: they are things to play with, not to look up.

## Rules

**HRR-1. Logo.** The logo is the title screen's lettering, HAMTARO with *Rainbow Rescue* under it (Japan: its own title), without the rainbow, the sky or the Ham-Hams. Europe's is the English one.

**HRR-2. The town's map during play.** While the player is in a place, the second screen shows the game's map of the town: a sunflower on each place that is open, and along the bottom Hamtaro and the Ham-Hams with him. The map's cursor and the name of the place it is on are left out, and the name's sign stays empty: the game always opens the map with the cursor on the Clubhouse, so it would say the wrong place.

**HRR-3. The other view: the Items.** With the toggle, the second screen turns to the Items: the things found so far, and the number of sunflower seeds from the menu, at the bottom left. The cursor, the chosen thing's picture and description, and the Return prompt are left out. While there are no items yet there is nothing to turn to. The number of seeds is taken again as soon as it changes.

**HRR-4. The logo outside a game.** The second screen shows the logo from power-on through the title, its menu and the opening, and in the ending. The map of the game before never stays there. From the moment the game starts, the logo fades to white and to black with the game screen, step for step.

**HRR-5. The last picture stays through what interrupts play.** In conversations and scenes, in the small games, and in the menu and its pages, the second screen keeps the picture from just before. It goes with the game's fades: when the game screen fades to black (at a door, into the menu and out of it, to the town's map), the second screen fades with it step for step, whatever it shows, and comes back with it.

**HRR-6. The same screen is never on both.** While the game screen shows the town's map, the second screen shows the Items (the map stays if there are none). While the player has the Items open, the second screen shows the map, even if it had been turned to the Items.

**HRR-7. Game screen untouched.** The game screen is the game as it draws itself.

## Addresses

Europe / Japan:

- **The screen up:** a pointer at `0x030015EC` / `0x0300159C`, 0 before a game starts. At +8 of what it points to, four letters say what it is: `GAME` a place, `Menu`, `ITEM`, `WMap` the town's map, `STRO` the stickers, `ENDM`, `ENDB` and `ENDR` the ending.
- **Sunflower seeds:** `0x0300160E` / `0x030015BE` (halfword).
- **The code that opens the menu** `0x080E1848` / `0x08092DAC`, **and the town's map** `0x080E8F14` / `0x0809A438`. No button opens the map, so on the hidden copy (its own ROM only) START's code is made to go to the map's, then put back.
- On the map: the cursor is a 32x32 sprite at priority 3, which always starts on the Clubhouse; the name on the sign is BG2.
- On the Items: BG1 has the title, sprites the things, the cursor and the chosen thing's picture.

## Not covered yet

- **By hand, real play:** the pictures come from a finished save and from the first part of the game, played by a script. Nobody has played it from start to end with GBA DS.
- **Japan** was tested in a new game only: its map, not its Items (none were found yet) nor a number of seeds.
- **The small games and the ending** haven't been seen with GBA DS.
- **Where Hamtaro is** isn't marked on the map (HRR-2).
- **Languages:** English, French and Japanese were looked at. The logo is always the English one in Europe's release.

## For the merge

Changelog: **Hamtaro: Rainbow Rescue** (Europe and Japan): the town's map on the second screen as you play, with the places opened so far and the Ham-Hams with you. The Items and your sunflower seeds are one press of the toggle away. Conversations, small games and menus keep the last picture; the title and the ending show the logo.

Wiki, table: `Hamtaro: Rainbow Rescue` | `A84P` (Europe), `A84J` (Japan) | the town's map; the Items by the toggle

Wiki, section:

- **In any place,** the second screen shows the town's map: the places opened so far, and the Ham-Hams with you. The game itself only shows it between two places.
- **The toggle** turns to the Items, with your sunflower seeds.
- **While the game shows the map or the Items itself,** the second screen has the other one.
- **Conversations, small games and the menu** keep the last picture. The title and the ending show the logo.
- Known issues: the map doesn't mark where you are. Europe's logo is the English one in every language.
