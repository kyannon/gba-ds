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

The three Need for Speed games on the GBA share an engine and the same screens, and so the same rules here. No race here has a course map (every event was looked at), so the figures go to the second screen as in [Need for Speed: Underground](need-for-speed-underground.md): the owner's second choice, Dec 27, 2026, with the dial and gauges since his device test of Dec 28.

## Rules

**NSU2-1. Logo.** The logo is the title screen's steel 2 with the plate across it, NEED FOR SPEED UNDERGROUND; without the TM, the street or the car.

**NSU2-2. Moved, not copied.** From the first frame of a race to its last, each frame is drawn twice: the game screen without the pieces that move and the second screen with only those.

**NSU2-3. Racing: game screen.** The game screen keeps the countdown, the turn signs and a drag race's reminder to shift, and nothing else of the HUD.

**NSU2-4. Racing: second screen.** Everything one and a half times its size (the owner's choice, Dec 28, 2026): POS and LAP at the top left, TIME and BEST at the top right, the rev dial with the gear, the speed and the N2O at the bottom, in the middle. Where the game has the times under LAP (a time trial, a free run, a drift event with its COMBO), they are at the top right all the same, their red border turned round so that it opens at the screen's edge there, as LAP's does at the left (the owner's request, Dec 28, 2026). In a drift event the total hangs from the very top of the screen, in the middle, as its box is drawn to; LAP, TIME and COMBO start just under it on either side, as in the game, and the points are in the middle, over the dial (the owner's report, Dec 28, 2026). A drag race keeps its gauges at their own size where the game draws them, its rev bar as tall as the screen, and has its POS, TIME and BEST at the top right. Behind them is the course's own sky and scenery, without the player's car, taken as the race starts (GEN-29), at half brightness.

**NSU2-5. Pause.** START goes straight from the race to its menu, a page of its own: the race's picture is held without the HUD till the page has its own words. The second screen keeps the figures as they were.

**NSU2-6. Logo elsewhere.** The flags, the title and its demo drives, every menu, the garage, the pages before an event, the minigames (Engine Tuning was tried) and the results show the idle logo.

**NSU2-7. One screen.** With `layout = single` everything stays where the game draws it.

**NSU2-8. No stray line.** The game draws its road one row short, so the screen's last row shows the sky's colour. In a race that row is drawn as the one above it. On the New Nintendo 3DS it stays (a known issue).

## How it's told apart

As Underground, at other addresses: a race's flag `0x03005598`, its pause's `0x03005540`. The boxes are 32x32 sprites in palette 4 with 8x8 figures in palette 5; a drift event's total is a row of 32x8 sprites at the top centre with 16x16 figures under it (palette 6).

## Not covered yet

- Link play: it needs a link cable.
- Nitrous Tuning, Dyno Run and Pressure Tuning: locked in a new game. They aren't races, so the logo is expected.
- A circuit race driven to its end: a drag race was (it ends on the results page). The tracks past the first, and Go Underground.
- A state loaded in the middle of a pause shows the logo until the race goes on, unless GBA DS saved it.

## For the merge

Changelog line (New games): "**Need for Speed: Underground 2** (USA, Europe): in a race, the whole HUD moves to the second screen, over the course's own scenery, dimmed: the position, lap, times, rev dial, gear, speed and N2O gauge, one and a half times their size. The turn signs stay on the game screen. Not yet tried: link play."

`wiki/Supported-games.md`, the table: `| Need for Speed: Underground 2 | `BNFE` | in a race: the whole HUD, 1½ times as big | |`

Its section:

### Need for Speed: Underground 2

In a race, the whole HUD is on the second screen, over the course's own scenery. It is one and a half times its size: the position and the lap at the top left, the times at the top right, and the rev dial with the gear, the speed and the N2O gauge at the bottom. In a drag race, the gauges keep their own size. The game has no course map in any event.

The countdown and the turn signs stay on the game screen. While the game is paused, the second screen keeps the figures as they were. The logo shows everywhere else, the minigames included.

`docs/games/README.md`, the table: `| [Need for Speed: Underground 2](need-for-speed-underground-2.md) | NSU2 | `BNFE` |`
