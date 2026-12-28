# Sabre Wulf

| | |
|---|---|
| Releases | `AWUE` USA · `AWUP` Europe |
| Dumps | `AWUE` cartridge `73787a16` (tested) · `AWUP` cartridge `9e3eab8d` (tested) |
| Profile | `src/profiles.c`: the `AWUE` entry |
| Tests | `tests/regress/sabre-wulf.json` (`tools/regress.py sabre-wulf`) |
| Toggle | `views`, `HELD`: Treasure and the level's name, time and percentage (SW-2, SW-3) · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list sabre-wulf`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

START opens a parchment with the level's name, the time and percentage, and an Inventory. Creatures are chosen on the game screen in a level (a row along the top), so the second screen shows what the choice doesn't: the armor, camera and compass, the coins and keys, and the treasure.

## Rules

**SW-1. Logo.** The title's SABRE WULF, without the ™, the sky or Press Start.

**SW-2. In a level: what he has.** One parchment put together from two of the Inventory's pages, opened on the hidden copy: down the left the armor, the camera and the compass, as the Inventory shows them (pale till he has them), closer together; down the right the coins, the keys, then Gold, Silver and Bronze by name without the pictures of their heaps, each with its count. Taken again at once as the coins or the armor change.

**SW-3. In a camp or village: where you are.** The parchment with the level's name, the game time and the percentage in its middle, without the list of choices.

**SW-4. The toggle's other view.** Each has the other's page as its other view (GEN-14).

**SW-5. Conversations and the player's own parchment.** The last page stays. The second screen goes dark and comes back with the game: as the parchment opens and closes, and between places.

**SW-6. Logo elsewhere.** The makers' screens, the title, the study with the saves.

**SW-7. The coins and the armor leave the game screen.** The game shows Sabreman in his armor along the bottom while he wears it, and the coins for a moment as they change or as he is hit: the second screen has both.

## Addresses and how it was checked

A level: BG0CNT 0x1F01, BG1CNT 0x1E0A; a camp: 0x1F03, 0x1E0B. The parchment: DISPCNT 0x1440, BG2CNT 0x1E03; a list's chosen line is in palette 1 at x 28 (Continue row 20; Inventory row 36, or 52 in a level, which has Retry Level). The hidden copy checks each line before the next press. The recorded run (Jesse Lun, a test version of BizHawk) drifts on both cores tried (2.1 and 2.6.1), but reaches the first levels. The pages are the same in Europe's French and German but for the words' places (Argent begins at x 21, Silver at 29), so Treasure is told by Silver's figure at 76,120. What the bottom of the game screen shows is semi-transparent sprites at priority 0: Sabreman at 61-75,131-143, the coin at 96,140, its count at 113,143. The game fades by its whole palette.

## Not covered yet

- Creatures on the second screen: its page shows one creature at a time, and the choice is made on the game screen.
- Only the first two places were looked at.
- Bosses.

## For the merge

Changelog line:

- **Sabre Wulf** (USA, Europe): your armor, camera and compass, coins, keys and treasure on the second screen in a level, and where you are in the camps; the toggle turns to the other.

Wiki, Supported games:

**Sabre Wulf**. START opens a parchment with the level's name, the time and percentage, and an Inventory. Creatures are chosen on the game screen in a level (a row along the top), so the second screen shows what the choice doesn't: the armor, camera and compass, the coins and keys, and the treasure.
