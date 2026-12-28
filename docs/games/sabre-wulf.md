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

The game draws no HUD: START opens a parchment with the level's name, the time and percentage, and an Inventory. Creatures are chosen on the game screen in a level (a row along the top), so the second screen shows what the choice doesn't: the treasure and keys.

## Rules

**SW-1. Logo.** The title's SABRE WULF, without the ™, the sky or Press Start.

**SW-2. In a level: Treasure.** Inventory's Treasure page (lives, gold, silver, bronze, keys), opened on the hidden copy.

**SW-3. In a camp or village: where you are.** The parchment with the level's name, the game time and the percentage in its middle, without the list of choices.

**SW-4. The toggle's other view.** Each has the other's page as its other view (GEN-14).

**SW-5. Conversations and the player's own parchment.** The last page stays.

**SW-6. Logo elsewhere.** The makers' screens, the title, the study with the saves.

## Addresses and how it was checked

A level: BG0CNT 0x1F01, BG1CNT 0x1E0A; a camp: 0x1F03, 0x1E0B. The parchment: DISPCNT 0x1440, BG2CNT 0x1E03; a list's chosen line is in palette 1 at x 28 (Continue row 20; Inventory row 36, or 52 in a level, which has Retry Level). The hidden copy checks each line before the next press. The recorded run (Jesse Lun, a test version of BizHawk) drifts on both cores tried (2.1 and 2.6.1), but reaches the first levels.

## Not covered yet

- Creatures on the second screen: its page shows one creature at a time, and the choice is made on the game screen.
- Only the first two places were looked at.
- Bosses.

## For the merge

Changelog line:

- **Sabre Wulf** (USA, Europe): your treasure and keys on the second screen in a level, and where you are in the camps; the toggle turns to the other.

Wiki, Supported games:

**Sabre Wulf**. The game draws no HUD: START opens a parchment with the level's name, the time and percentage, and an Inventory. Creatures are chosen on the game screen in a level (a row along the top), so the second screen shows what the choice doesn't: the treasure and keys.
