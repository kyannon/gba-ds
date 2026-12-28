# Need for Speed: Most Wanted

| | |
|---|---|
| Releases | `BNWE` USA, Europe (one release, four languages) |
| Dumps | `BNWE` cartridge `ea15a16e` (tested) |
| Profile | `src/profiles.c`: the `BNWE` entry |
| Tests | `tests/regress/need-for-speed-most-wanted.json` (`tools/regress.py need-for-speed-most-wanted`) |
| Toggle | none |
| Status | in testing (branch `game/need-for-speed-most-wanted`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list need-for-speed-most-wanted`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The three Need for Speed games on the GBA share an engine and the same screens, and so the same rules here. As the owner asked (Dec 27, 2026), the course map goes to the second screen at twice its size, with the place, the lap, the time and the split; since his device test of Dec 28, the rev dial too.

## Rules

**NSMW-1. Logo.** The logo is the title screen's white lettering, NEED FOR SPEED over MOST WANTED, without the black it's sprayed on (its edges run into the picture), the car or PRESS START.

**NSMW-2. Moved, not copied.** From the first frame of a race to its last, each frame is drawn twice: the game screen without the pieces that move and the second screen with only those.

**NSMW-3. Racing: game screen.** The game screen keeps the countdown and the turn signs, and nothing else of the HUD.

**NSMW-4. Racing: second screen.** The whole HUD, laid out as the owner chose (Dec 28, 2026): the time and the split at the top left, one and a half times their size, with the course map and every car's dot under them, twice as big; the place and lap discs at the top right, one and a half times their size; the rev dial with the gear and the speed at the bottom right, at its own size. In Tollbooth the time left and the bonus are at the top left, and there are no discs. Behind them is the course's own sky and scenery, without the player's car, taken as the race starts (GEN-29), at half brightness.

**NSMW-5. Pause.** START goes straight from the race to its menu, a page of its own: the race's picture is held for the few frames the game shows the sky's colour alone with its HUD on it. The second screen keeps the map and the figures as they were.

**NSMW-6. Logo elsewhere.** The flags, the title, every menu, the safehouse, the pages before a race and the results show the idle logo.

**NSMW-7. One screen.** With `layout = single` everything stays where the game draws it.

**NSMW-8. No stray line.** The game draws its road one row short, so the screen's last row shows the sky's colour. In a race that row is drawn as the one above it. On the New Nintendo 3DS it stays (a known issue).

## How it's told apart

As Underground, at other addresses: a race's flag `0x03005558`, its pause's `0x03005508`. The discs are 32x32 sprites in palette 5, their figures and the time in palette 7, the bonus in palette 12, the map one 64x64 sprite in palette 6 at 0,96, the cars' dots 8x8 sprites in palette 11.

## Not covered yet

- A police chase: races with police on were driven, and none met any. If a chase adds a meter, it stays on the game screen where the game draws it.
- Link play: it needs a link cable.
- A lap race driven to its end: Tollbooth was (it ends on the results page). The Blacklist's own events.
- A state loaded in the middle of a pause shows the logo until the race goes on, unless GBA DS saved it.

## Exceptions

- NSMW-4's course map at twice its size, as the other racing games' (GEN-29).

## For the merge

Changelog line (New games): "**Need for Speed: Most Wanted** (USA, Europe): in a race, the course map moves to the second screen at twice its size, with your place, the lap, the time and the split, over the course's own scenery, dimmed. The rev dial with the gear and speed is there too. Not yet tried: a police chase, link play."

`wiki/Supported-games.md`, the table: `| Need for Speed: Most Wanted | `BNWE` | in a race: the course map, twice as big, with the place, lap, time and rev dial | |`

Its section:

### Need for Speed: Most Wanted

In a race, the course map is on the second screen, twice as big, with your place, the lap, the time and the split, and the rev dial with the gear and the speed, over the course's own scenery. Tollbooth shows the time left and the bonus there.

The countdown and the turn signs stay on the game screen. While the game is paused, the second screen keeps the map as it was. The logo shows everywhere else.

`docs/games/README.md`, the table: `| [Need for Speed: Most Wanted](need-for-speed-most-wanted.md) | NSMW | `BNWE` |`
