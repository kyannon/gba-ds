# Need for Speed: Underground 2

| | |
|---|---|
| Releases | `BNFE` USA, Europe (one release, four languages) |
| Dumps | `BNFE` cartridge `9a0c5090` (tested) |
| Profile | `src/profiles.c`: the `BNFE` entry |
| Tests | `tests/regress/need-for-speed-underground-2.json` (`tools/regress.py need-for-speed-underground-2`) |
| Toggle | none |
| Status | in testing (branch `game/need-for-speed-underground-2`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list need-for-speed-underground-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The three Need for Speed games on the GBA share an engine and the same screens, and so the same rules here. No race here has a course map (every event was looked at), so the figures go to the second screen as in [Need for Speed: Underground](need-for-speed-underground.md): the owner's second choice, Dec 27, 2026.

## Rules

**NSU2-1. Logo.** The logo is the title screen's steel 2 with the plate across it, NEED FOR SPEED UNDERGROUND; without the TM, the street or the car.

**NSU2-2. Moved, not copied.** From the first frame of a race to its last, each frame is drawn twice: the game screen without the pieces that move and the second screen with only those.

**NSU2-3. Racing: game screen.** The game screen keeps the rev dial with the gear, the speed and the N2O gauge, the countdown and the turn signs. In a drag race it keeps the rev gauge, the N2O gauge and the speed.

**NSU2-4. Racing: second screen.** The game's own boxes at twice their size: the top-left one (POS and LAP; LAP and TIME in a time trial) against the top-left edge, the top-right one (TIME and BEST) against the bottom-right edge. A drag race has its one box (POS, TIME, BEST) at the bottom right. A drift event has LAP, TIME and COMBO at the top left, and the total with the slide's points under them. Behind them is the course's own sky and scenery, without the player's car, taken as the race starts (GEN-29), at half brightness.

**NSU2-5. Pause.** START's menu, a page of its own, is on the game screen; the second screen keeps the figures as they were.

**NSU2-6. Logo elsewhere.** The flags, the title and its demo drives, every menu, the garage, the pages before an event, the minigames (Engine Tuning was tried) and the results show the idle logo.

**NSU2-7. One screen.** With `layout = single` everything stays where the game draws it.

## How it's told apart

As Underground, at other addresses: a race's flag `0x03005598`, its pause's `0x03005540`. The boxes are 32x32 sprites in palette 4 with 8x8 figures in palette 5; a drift event's total is a row of 32x8 sprites at the top centre with 16x16 figures under it (palette 6).

## Not covered yet

- Link play: it needs a link cable.
- Nitrous Tuning, Dyno Run and Pressure Tuning: locked in a new game. They aren't races, so the logo is expected.
- A circuit race driven to its end: a drag race was (it ends on the results page). The tracks past the first, and Go Underground.
- A state loaded in the middle of a pause shows the logo until the race goes on, unless GBA DS saved it.

## For the merge

Changelog line (New games): "**Need for Speed: Underground 2** (USA, Europe): in a race, the position, lap, time and best time move to the second screen at twice their size, over the course's own scenery, dimmed. Drag and drift events move their own figures. The rev dial, the N2O gauge and the turn signs stay on the game screen. Not yet tried: link play."

`wiki/Supported-games.md`, the table: `| Need for Speed: Underground 2 | `BNFE` | in a race: the position, lap and time, twice as big | |`

Its section:

### Need for Speed: Underground 2

In a race, the position, the lap, the time and the best time are on the second screen, twice as big, over the course's own scenery. Drag and drift events show their own figures there. The game has no course map in any event.

The rev dial, the N2O gauge, the countdown and the turn signs stay on the game screen. While the game is paused, the second screen keeps the figures as they were. The logo shows everywhere else, the minigames included.

`docs/games/README.md`, the table: `| [Need for Speed: Underground 2](need-for-speed-underground-2.md) | NSU2 | `BNFE` |`
