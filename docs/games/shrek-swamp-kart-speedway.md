# Shrek: Swamp Kart Speedway

| | |
|---|---|
| Releases | `AS4E` USA, Europe, and the USA's Rev 1 (one code, six languages) |
| Dumps | `AS4E` cartridge `91483d87` (tested), Rev 1 `41f55560` (tested) |
| Profile | `src/profiles.c`: the `AS4E` entry |
| Tests | `tests/regress/shrek-swamp-kart-speedway.json` (`tools/regress.py shrek-swamp-kart-speedway`) |
| Toggle | none |
| Status | in testing (branch `game/shrek-swamp-kart-speedway`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list shrek-swamp-kart-speedway`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

It follows [Crash Nitro Kart](crash-nitro-kart.md) and [Konami Krazy Racers](konami-krazy-racers.md): your place and the item box stay, and the course map goes to the second screen at twice its size, with the time and the lap (the owner's request, Dec 27, 2026). The map shows every kart's dot: a race's eight are all there, on top of each other at the start.

## Rules

**SKS-1. Logo.** The logo is the title screen's lettering, SHREK over the Swamp Kart Speedway sign, with its TM; without Shrek in his kart or the sky.

**SKS-2. Moved, not copied.** From the first frame of a race to its last, each frame is drawn twice: the game screen without the pieces that move and the second screen with only those.

**SKS-3. Racing: game screen.** The game screen keeps your place, the item box with its item, the start lights and the turn signs.

**SKS-4. Racing: second screen.** All at twice their size: the time at the top left, the lap at the top right, and the course map with every kart's dot in the middle under them. Behind them is the course's own sky and trees, without the road, taken as the race comes up (GEN-29), at half brightness.

**SKS-5. Pause.** START's menu (Pause, Resume, Restart, Main Menu) stays on the game screen, whole; the second screen keeps the time, the lap and the map with its dots as they were (the game takes the dots off while paused).

**SKS-6. Logo elsewhere.** The companies, the languages, the title, every menu, the choice of racer and course, and the screens after a race show the idle logo.

**SKS-7. One screen.** With `layout = single` everything stays where the game draws it.

## How it's told apart

A race ends each frame in display mode 1 (`DISPCNT 0x1741`; `0x7741` as it fades out) with `BG0CNT 0x1F47` and `BG2CNT 0xF3C0`, which no menu has. Above the horizon it is mode 0: BG2 is the HUD there (rows 0-51) and the road below, BG0 the sky and the trees, BG1 and BG3 what stands before them. The dots are 8x8 priority-0 sprites in palette 0. The pause menu's words are 64x32 sprites, and its title blinks over the item box, so it goes with BG2 and back with it. The item held is `0x0202320F` (from the `.cht` file, for tests).

## Not covered yet

- A race's end and its results: a race needs driving.
- The other courses, and Training.
- Multiplayer: it needs a link cable.

## Exceptions

- SKS-4's course map at twice its size, as the other racing games' (GEN-29).

## For the merge

Changelog line (New games): "**Shrek: Swamp Kart Speedway** (USA, Europe): in a race, the course map with every kart's dot moves to the second screen at twice its size, with the time and the lap, over the course's own sky and trees, dimmed. Your place and the item box stay on the game screen. Not yet tried: a race's end, multiplayer."

`wiki/Supported-games.md`, the table: `| Shrek: Swamp Kart Speedway | `AS4E` | in a race: the course map, twice as big, with the time and lap | |`

Its section:

### Shrek: Swamp Kart Speedway

In a race, the course map with every kart's dot is on the second screen, twice as big, with the time and the lap, over the course's own sky and trees.

Your place and the item box stay on the game screen. While the game is paused, the second screen keeps the map. The logo shows everywhere else.

`docs/games/README.md`, the table: `| [Shrek: Swamp Kart Speedway](shrek-swamp-kart-speedway.md) | SKS | `AS4E` |`
