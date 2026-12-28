# Need for Speed: Underground

| | |
|---|---|
| Releases | `BNSE` USA, Europe (one release, four languages) |
| Dumps | `BNSE` cartridge `828020e9` (tested) |
| Profile | `src/profiles.c`: the `BNSE` entry |
| Tests | `tests/regress/need-for-speed-underground.json` (`tools/regress.py need-for-speed-underground`) |
| Toggle | none |
| Status | in testing (branch `game/need-for-speed-underground`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list need-for-speed-underground`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

A race is a picture of the road the game draws whole, with its figures laid over it in sprites, so the figures can leave without leaving a hole. The three Need for Speed games on the GBA share an engine and the same screens, and so the same rules here. As the owner asked (Dec 27, 2026), the figures go to the second screen; since his device test of Dec 28, 2026, all of them do, the rev dial and the N2O gauge too.

## Rules

**NSU-1. Logo.** The logo is the title screen's white lettering, NEED FOR SPEED over UNDERGROUND, with its own dark edge; without the lights behind it, the TM or PRESS START.

**NSU-2. Moved, not copied.** From the first frame of a race (its fade in) to its last, each frame is drawn twice: the game screen without the pieces that move and the second screen with only those, so nothing is on both and nothing behind them is lost.

**NSU-3. Racing: game screen.** The game screen keeps the countdown and the turn signs, and nothing else of the HUD.

**NSU-4. Racing: second screen.** The whole HUD. Your place is at the top right, twice its size, and the N2O gauge is at the bottom right, beside the rev dial (the owner's choices, Dec 28, 2026). The rest is at its own size where the game draws it: the clock with the lap under it at the top left, the rev dial with the speed at the bottom right. A drag race's gauges, gear and N2O stay at the left, its speed under the place; a drift event has its points at the top and its target over the place. Behind it is the course's own sky and buildings, without the player's car, taken as the race starts (GEN-29), scaled to fill the screen and at half brightness.

**NSU-5. Pause.** START goes straight from the race to its menu, a page of its own: the race's picture is held without the HUD for the few frames the game leaves it standing with the HUD on. The second screen keeps the figures as they were, also through the menu's QUIT question and its settings, and they go on as the race does.

**NSU-6. Logo elsewhere.** The languages, the title and its demo drives, every menu, the garage and the results show the idle logo. So does a race with the game's own HUD option off: there is nothing to move.

**NSU-7. One screen.** With `layout = single` everything stays where the game draws it.

## How it's told apart

A race's own flag is `0x03005B18` (1 from its loading to its last frame, through its pause; 0 from the results on, in the menus and in the title's demo drives), and its pause's `0x03005ACC`. Registers can't tell: races, pauses and menus are all mode 4 pictures (`DISPCNT 0x1F44` / `0x1F54`). The HUD is priority-0 sprites in palette 8. Its tiles are handed out by the race type, so the pieces are told by place, size and not being scaled (the countdown is). The road's picture has the cars in it, so the backdrop is its rows 0 to 79, above the player's car; the sky is the backdrop colour, written line by line.

## Not covered yet

- Link play: it needs a link cable.
- A circuit race driven to its end: a drag race was (it ends on the menu). The tracks past the first of each kind, and Go Underground.
- The other cameras (Settings > Camera): a camera that shows more of the car could put it in the backdrop.
- A state loaded in the middle of a pause shows the logo until the race goes on, unless GBA DS saved it.

## For the merge

Changelog line (New games): "**Need for Speed: Underground** (USA, Europe): in a race, the whole HUD moves to the second screen (the clock, lap, N2O gauge and rev dial, with your place twice as big, or a drag race's or drift event's own), over the course's own sky and buildings, dimmed. The turn signs stay on the game screen. Not yet tried: link play."

`wiki/Supported-games.md`, the table: `| Need for Speed: Underground | `BNSE` | in a race: the whole HUD, rev dial and N2O gauge included | |`

Its section:

### Need for Speed: Underground

In a race, the whole HUD is on the second screen: the clock, the lap, your place (twice as big), the N2O gauge and the rev dial with the speed. Drag races and drift events show their own figures there. Behind it are the course's own sky and buildings.

The countdown and the turn signs stay on the game screen. While the game is paused, the second screen keeps the figures as they were. The logo shows everywhere else.

`docs/games/README.md`, the table: `| [Need for Speed: Underground](need-for-speed-underground.md) | NSU | `BNSE` |`
