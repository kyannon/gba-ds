# CIMA: The Enemy

| | |
|---|---|
| Releases | `BCME` USA · `BCMJ` Japan (Frontier Stories) |
| Dumps | `BCME` cartridge `ebd928ed` (tested) · `BCMJ` cartridge `4d6bf573` (tested) |
| Profile | `src/profiles.c`: the `BCME` entry; Japan's logo in `cima_jpn` |
| Tests | `tests/regress/cima-the-enemy.json` (`tools/regress.py cima-the-enemy`) |
| Toggle | `none`: one picture, the party screen (GEN-14) |
| Status | in development (first test build Dec 27, 2026; changed after the owner's device test, Dec 28, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list cima-the-enemy`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

Ark is a Gate Guardian: he and his partners lead a group of travellers out of each gate alive, and losing one of them ends the game. Everyone's health is on one screen, the party screen, which stops the game while it's open. A two-screen GBA would have kept that screen up, so the second screen does (Philosophy 1 and 2), as the game draws it (3 and 4). The owner asked for a dungeon map first if there was one: none has been found, in the game or its manual's commands, so the party screen is the only picture and the toggle has nothing to turn to.

## Rules

**CIMA-1. Logo.** The logo is the title screen's own lettering, without the picture behind it: CIMA The Enemy in the USA, Frontier Stories with the figure behind it in Japan. Japan's lettering is black and blue, so it has a thin white line round it to be seen on a dark screen.

**CIMA-2. The party screen while walking about.** While the player can walk about, in towns and in the gates, the second screen shows the game's party screen, whole: the leader with their name, health bar and equipment, the items and materials, and at the bottom everyone in the group with their health. It is taken again as soon as the leader's own health or the leader changes, and about once a second otherwise, so the others' health follows. It stays the same with one of the command rings open (START's or B's).

**CIMA-3. Nothing to press on it.** The pointer hand isn't on it. Japan's screen names the buttons L, R and SELECT; they are taken out, and the frame goes on where they were.

**CIMA-4. The player's own party screen: the logo.** While the player has the party screen open on the game screen, the second screen shows the logo, so the same screen is never on both, and it stays the logo while SELECT has an item's description open there. Closing the screen brings the party screen back.

**CIMA-5. The last party screen stays through talk and scenes.** While someone is talking, in scenes and in shops, the second screen keeps the party screen from just before. A state loaded in the middle of one shows the logo until the player can walk again.

**CIMA-6. The logo outside a game.** From power-on through the makers' logos, the title and its menu, the second screen shows the logo, idle, and the party of the game before never stays there.

**CIMA-7. The leader's name and health bar leave the game screen.** While the player can walk about, the leader's name and health bar aren't drawn in the top left of the game screen, as the party screen on the second one has both (the owner, Dec 28, 2026). They don't show for a moment either as a screen of the menu's closes. Everything else on the game screen is as the game draws it, the boxes people talk in included.

## Addresses

The same in both releases. The display registers hardly ever change in this game, so its screens are told by their tile maps.

- **BG3's tile map, `0x06007800`:** row 0 the leader's name, row 1 their health bar from column 1. `0xF177` at `0x06007842` is the bar's first notch, there while the leader has any health and the player can walk about: also when the two rows are left out of the game screen (CIMA-7).
- **BG2's tile map, `0x06007000`:** the party screen's frames: `0x2123` at column 0 of row 10, `0x2126` at its column 3 (`0x213B` while an item's description is open), `0x212A` at column 0 of row 11.
- Japan's button names are in those frames: rows 5 and 6, columns 0, 1, 6 and 7 (L, R), and row 9, columns 16 to 22 (SELECT).
- **The menus' own screens** have their wallpaper on BG0 (map `0x06005800`: tiles 1, 2, 3...). It's gone about 14 frames before the name and the bar are back, so they are left out from their first frame.
- The pointer: the one 16x16 sprite in palette 15.
- START opens the ring of commands with the party in its middle, where the choice starts; A opens the party screen. From an open ring, B puts it away first.
- `0x02019850` Ark's health (a byte; +1 its most). `0x02012A00` the characters' figures, `0xDC` bytes each.

## Not covered yet

- **A map of the gates:** none found. If the game has one later on, this page changes.
- **A group with one of them hurt or lost,** and the game over after it.
- **Shops and saving,** and most of the story: the states are from the train at the start and the first gate.
- **Japan beyond the train.**

## For the merge

Changelog, under New games: **CIMA: The Enemy** (Frontier Stories in Japan): while you walk about, the second screen shows the party screen, with the health of everyone you escort, and your own health bar is off the game screen. The logo elsewhere.

Wiki, `Supported-games.md`:

### CIMA: The Enemy

USA; Frontier Stories in Japan. While you walk about, in towns and in the gates, the second screen shows the game's party screen: Ark's health and equipment, your items, and the health of everyone in your group. Ark's name and health bar are there instead of on the game screen. It stays while people talk. On the title screen, and while you have the party screen open yourself, it shows the logo. The game has no map of the gates to show.
