# Hamtaro: Ham-Ham Heartbreak

| | |
|---|---|
| Releases | `AH3E` USA · `AH3P` Europe (English, French, German, Spanish, Italian) · `AH3J` Japan (*Tottoko Hamutarou 3: Love Love Daibouken Dechu*) |
| Dumps | `AH3E` cartridge `cd48b673` (tested) · `AH3P` cartridge `ecbd80ea` (tested) · `AH3J` cartridge `c2945d42` (tested) |
| Profile | `src/profiles.c`: the `AH3E` entry, with `AH3P` and `AH3J` in `variants[]` |
| Tests | `tests/regress/hamtaro-ham-ham-heartbreak.json` (`tools/regress.py hamtaro-ham-ham-heartbreak`) |
| Toggle | `views`, `HELD`: the map and the Status (HHB-2, HHB-3), both taken together · GEN-14 |
| Status | tested on the device on every release (Dec 28, 2026); the wipes on the second screen (HHB-5) since then, not yet |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list hamtaro-ham-ham-heartbreak`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

Hamtaro and Bijou travel between seven places to put couples back together. The game has a map of those places, but shows it only on the way from one to the next. It also counts what the player is after (loves rescued, words learned, seeds, acorns, rocks) on the Status, which stops the game. A two-screen GBA would have kept the map up and had the Status a button away (Philosophy 1 and 2). Both are taken as the game draws them (Philosophy 3 and 4). Nothing is an exception to the Philosophy: leaving out the Status's choices and button names is its rule 2. The dictionary isn't used: its pages have a cursor on a word, and the list of words to say is part of the game screen's own play.

## Rules

**HHB-1. Logo.** The logo is the title screen's lettering, HAMTARO with *Ham-Ham Heartbreak* under it (Japan: its own title), without the pattern, the flower or the Ham-Hams behind it. Europe's is the English one.

**HHB-2. The map during play.** In any of the seven places, the second screen shows the game's map, whole: a sunflower on each place that can be visited, the Ham-Hams on the place they are in, and that place's name on the sign at the top. It is taken again on arriving somewhere else.

**HHB-3. The other view: the Status.** With the toggle, the second screen turns to the Status: loves rescued, Ham-Chat learned, sunflower seeds, acorns, rocks, and the friendship meter with its two faces. The choices along the bottom (Items, Gems, A-Box and End Game) and the names of the buttons are left out; the game's pink background goes on under them. Its counts are taken again as soon as one changes.

**HHB-4. The logo outside a game.** The second screen shows the logo from power-on through the title and its menu, while the player's name is chosen, through a new game's opening, in Ham-Jam and the dressing room, and in the ending. The map of the game before never stays there. From the moment the game starts, the logo fades to white and to black with the game screen, step for step.

**HHB-5. The last picture stays through what interrupts play.** While someone is talking, while the player chooses a word to say, in the dictionary, the Status and its pages, and in the scenes between, the second screen keeps the picture from just before. It goes dark with the game's wipes: as the game closes its screen in black (at a door, into the Status or the dictionary and out of them, to the map), the second screen, whatever it shows, darkens by as much as the wipe covers, is black while the game screen is, and comes back as the wipe opens. If there is none yet (a save state loaded in the middle of a conversation), it shows the logo until the player can move: never a half-drawn map.

**HHB-6. The same screen is never on both.** While the game screen shows the map, on the way between two places, the second screen shows the Status. While the player has the Status open, the second screen shows the map, even if it had been turned to the Status.

**HHB-7. Game screen untouched.** The game screen is the game as it draws itself.

## Addresses

The game is a set of screens, each a group and a number in it, run by a script. USA / Europe / Japan:

- **The screen up:** group `0x03002C48` / `0x03002C58` / `0x03002B28`, number `0x03001F58` / `0x03001F68` / `0x03001E38`. Groups 1 to 7 are the places. Group 10 has the screens over the game: 1 title, 2 naming, 3 map, 4 dictionary, 5 Status, 6 Ham-Jam, 7 dressing up, 10 the opening, 11 to 13 the ending and other scenes.
- **The script:** where it is, `0x03002C50` / `0x03002C60` / `0x03002B30`; the bytes it skips before the next command, `0x03000014`; that command, `0x03000010`.
- **The scripts' variables:** `0x02003990` / `0x02004520` / `0x02005550`. +0x0F: which screen of group 10 to go to. +0x6C: the place on the map (1 the Clubhouse, 2 Sunny Peak, 3 Fun Land, 4 Sandy Bay, 5 Boo Manor, 6 Wildwoods, 7 the castle), 0 before the map has been seen.
- **The command that goes to a screen of group 10** (bytes `0E 0A`): `0x0804D424` / `0x080202F4` / `0x0804C394`. The hidden copy runs it with 3 in the variable to bring up the map, which the player can't open.
- **What the Status counts:** `0x0201D0B0` / `0x0201DC40` / `0x0201EC70` (seeds at +0x12).
- SELECT or L opens the Status, START or R the dictionary. Nothing opens while someone talks, so the copy tries the Status first and takes neither picture if it doesn't open. It tries four times: the button isn't read while the Ham-Hams roll.
- Window 0 is the wipe that covers and uncovers a screen, and is on for nothing else. The Status's background never stops moving, so it is taken a set time after the wipe.
- On the Status, BG1 has the cards at the bottom and the word Status at the right; the choices are sprites.

## Not covered yet

- **By hand, real play:** the pictures come from finished or partly finished saves and from a recorded run up to the last tower (its buttons don't replay exactly here, so its own save states were looked at: 331 of them). Nobody has played it from start to end with GBA DS.
- **Japan** was tested in one place (Fun Land), reached through a menu its developers left in the game.
- **The ending** hasn't been seen: only that its screens are ones the logo is shown on.
- **Languages:** English, French and Japanese were looked at; German, Spanish and Italian weren't. The logo is always the English one in Europe's release.

## For the merge

Changelog: **Hamtaro: Ham-Ham Heartbreak** (USA, Europe and Japan): the map of the places on the second screen as you play, with the Status (loves rescued, words learned, seeds) one press of the toggle away. While the game shows the map itself, the Status takes its place. Conversations and menus keep the last picture; the title, Ham-Jam, dressing up and the ending show the logo.

Wiki, table: `Hamtaro: Ham-Ham Heartbreak` | `AH3E` (USA), `AH3P` (Europe), `AH3J` (Japan) | the map of the places; the Status by the toggle

Wiki, section:

- **In any place,** the second screen shows the game's map, with the Ham-Hams on the place you're in. The game itself only shows it between two places.
- **The toggle** turns to the Status: loves rescued, Ham-Chat learned, seeds, acorns, rocks and the meter.
- **While the game shows the map or the Status itself,** the second screen has the other one.
- **Conversations, the dictionary and menus** keep the last picture. The title, Ham-Jam, dressing up and the ending show the logo.
- Known issues: a save state loaded in a conversation shows the logo until you can move. Europe's logo is the English one in every language.
