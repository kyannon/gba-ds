# Banjo-Pilot

| | |
|---|---|
| Releases | `BAJE` USA · `BAJP` Europe |
| Dumps | `BAJE` cartridge `6e4030a1` (tested) · `BAJP` cartridge `b98de3a4` (tested) |
| Profile | `src/profiles.c`: the `BAJE` entry (with `BAJP`) |
| Tests | `tests/regress/banjo-pilot.json` (`tools/regress.py banjo-pilot`) |
| Toggle | none |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list banjo-pilot`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-6).

The second screen works as [Mario Kart: Super Circuit](mario-kart-super-circuit.md)'s does: what you watch while flying stays on the game screen, and the lap and the course map go to the second screen, the map twice as big, over the course's own scenery.

## Rules

**BP-1. Logo.** The logo is the title screen's winged BANJO-PILOT emblem, taken from the sprite layer (`OBJ`) from power-on once the intro settles and before `PRESS START` or flying characters cross it.

**BP-2. HUD moved, not copied.** While a race is on, each frame is drawn twice: the game screen without `LAP`, the course map (with the racers' heads on it), Time Trial's time and the Jiggy Challenge's puzzle, and the second screen with only those, so nothing behind them is lost.

**BP-3. Racing: game screen.** While racing, the game screen shows the course and the planes with your place (`1ST` to `8TH`) in its top-right corner and the item you hold in its bottom-left corner, where the game draws them (in Time Trial, `BEST LAP` and `BEST TIME` in that corner); `GET READY`, `GO!`, the banner at each new lap, `FINISH!` and the pause menu stay there too.

**BP-4. Racing: second screen.** The second screen has `LAP` and the lap number in its top-left corner (in every language: Europe's French, German, Spanish and Italian words are longer, with the number further right) (in Time Trial the race's time in its top-right corner) and the course map with every racer's head, twice as big, centred below it, over a picture of the course's sky and scenery captured as the race starts, without the track: smoothed to fill the screen and dimmed, as Mario Kart's is (the owner's choice, Dec 8, 2026). It is always that band of sky and scenery: taken while the plane flies level (the horizon where the race starts it), so the track's sand never shows in it, which for a race loaded in progress while the plane climbs or dives means as it levels out, the second screen is black for a moment, then the lap and the map show over black and the scenery fades in under them once the plane levels out. At a race's start the lap, the map and the course's scenery come up from black together, the race before's never showing; once taken the scenery stays as it was through a pause and a resume; a state loaded, or a rewind, takes it again from the moment it lands on (another course's at once, the old one dropped first where the plane is climbing or diving there). In the Jiggy Challenge the jiggies are on the map too, and the puzzle the jiggies you collect fill is down the left side. The racers' heads stay on the map in every frame, whatever the game does to its tiles.

**BP-5. Pause.** The pause menu (`PAUSE OPTIONS`: continue, restart, quit) stays on the game screen while the second screen keeps showing `LAP` and the course map and the scenery behind them, unchanged when the game is resumed.

**BP-6. Menus and quit.** Everywhere outside a race (intro, title, the menus, `RACE RESULTS`, and after quitting a race), the second screen shows the idle logo.

**BP-7. One screen.** With `layout = single` the HUD stays where the game draws it.

**BP-8. Start and finish.** Before a race, while the course flies past with its name and the camera swings round behind your plane, the second screen shows the idle logo. At `GET READY` the game slides the course map into its corner; it never shows on the game screen, and comes up on the second screen once it's in place. `LAP` slides onto the second screen at `GO!`. At `FINISH!` the second screen keeps its last picture while `LAP` and the map slide away, then shows the idle logo while your final place shows on its own at the top of the game screen.

**BP-9. Boss duels.** The one-on-one duel after a Grand Prix's four races (in the clouds, with both racers' health bars at the bottom) stays on the game screen as the game draws it, and the second screen shows the idle logo.

**BP-10. Effects stay.** A crash's stars and dust, the burst and sparks of an item box you fly into, and an item's blast and its sparks stay on the game screen where they happen, whatever is in the corner where the course map is or at the left edge where the puzzle goes; nothing of them shows on the second screen.

**BP-11. Rewind.** Rewinding inside a race keeps the scenery behind the HUD as it was taken: it isn't taken again from the rewound moment, so it doesn't change as the camera goes back. Rewinding to before the race (its fly-over, countdown or a menu) lets it go with the HUD, and the next start takes it afresh and fades it in as usual (the owner's report, Dec 9, 2026: rewinding took it again).

## How it's told apart

A race is display mode 1 (`DISPCNT & 7 == 1`) and the race's state byte, `0x0201749C` in both releases, is 5 (`GET READY`), 6 (`GO!`), 7 (racing, also while paused) or 8 (`FINISH!`); 2 and 4 are the course's fly-over and the camera swinging round, 9 the finished race with the place alone, 10 `RACE RESULTS`. The menus and `RACE RESULTS` are display mode 0, a boss duel display mode 2. The split starts once the course map's 64x64 sprite is at its place (172, 92), and stays on through `FINISH!` (state 8, when the last picture is held) while the map is shown. From `GET READY` until the split starts, the HUD's sprites are kept off the game screen (`hideBefore`), so the map sliding in doesn't show there.

The HUD is all plain (not rotated) priority-0 sprites, with the tiles and palettes handed out afresh each frame, so its pieces are told by shape and place: `LAP` (16x16 letters on row 4, the lap number as far right as x 82 in Spanish), Time Trial's time (16x16 and 8x16 on row 4, right), the place (16x16 on row 8, right), the item (32x32 at 4, 124), the Jiggy Challenge's puzzle (32x32 and 32x16 at 4, 72), the course map (64x64 at 172, 92) and the racers' heads and jiggies (8x8 on the map). Everything in the world (planes, trees, pickups, shadows) is rotated sprites in the same priority, but close trees and the dust behind your plane are plain sprites too, so the rules are kept to plain sprites of those shapes and places (an effect passing a HUD piece's place is rotated, or a plain one with other tiles). The game hands the sprites' tiles out from tile 44 in drawing order, so the HUD's tiles move up with whatever is drawn before it (the Conga's music note, a 64x64 sprite, moves them by 64), and the heads are told as the plain (not rotated) 8x8 sprites in tiles 44 to 255: the dust and stars use fixed tiles below 44, and the rotated effects (item boxes' sparks and blasts) are never plain (BP-10).

The horizon moves with the plane's pitch (from row 38 climbing to row 87 diving; the track's sand starts below it), and the pitch is a halfword at `0x020024C0` in both releases and every language (about 844 level, more climbing): the backdrop waits for it to be 740 to 1000 (`backdropWhen`), where the track starts at row 60 to 66 as it does at every course's start. The course's picture: the scenery is BG0, BG1 and the upper rows of BG2 (the game rewrites BG2's settings on every line), down to row 61; the track is BG2 from row 64. The sky is the backdrop colour, which the game writes on every line, so the backdrop keeps it (`backdropSky`). Rows 0 to 61 are the backdrop, smoothed to fill the second screen and dimmed.

## Not covered yet

- Multiplayer (link play) wasn't tried.
- A Jiggy Challenge's puzzle with jiggies collected, and Time Trial's last lap and record screens, weren't run.
- A plain 8x8 piece of the world in tiles 44 to 255 in the map's corner would be taken for a head (BP-10); one was seen above 255 (the Jiggy Challenge's sparkle), none inside in about 3,900 frames.

## Exceptions

- BP-4's course map drawn twice as big (as the other racing games' course maps are): a GBA pixel per 2x2 of the second screen's GBA screen.

## For the merge

Changelog (Added): Banjo-Pilot (USA, Europe): racing, your place and item stay on the game screen and the lap and the course map (twice as big) are on the second screen, over the course's own sky and scenery.

Wiki, `Supported-games.md`, the table:

| Banjo-Pilot | `BAJE` `BAJP` | while racing, the lap and the course map with every racer's head, twice as big, over the course's scenery | |

Wiki, `Supported-games.md`, the game's section:

## Banjo-Pilot

The USA and European releases.

The race HUD is moved off the game screen rather than copied, so nothing behind it is lost.

- **While racing:** the game screen keeps your place and the item you hold; the second screen shows `LAP` and the course map with every racer's head, twice as big, over a dimmed picture of the course's sky and scenery.
- **Paused:** the pause menu stays on the game screen while the second screen keeps showing the lap and the map.
- **Elsewhere** (the menus, the course's fly-over before a race, the results): the logo.

`docs/games/README.md`, the list: `| [Banjo-Pilot](banjo-pilot.md) | BP | `BAJE` + 1 |`
