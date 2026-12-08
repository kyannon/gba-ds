# Pinball Tycoon

| | |
|---|---|
| Releases | `A2TE` USA, `A2TP` Europe |
| Dumps | `A2TE` cartridge `1c4d3fdf` (tested) · `A2TP` cartridge `5d52be1e` (tested) |
| Toggle | none |
| Profile | `src/profiles.c`: the `A2TE` entry (`A2TP` shares the same entry; logo-only, with `tall` and `tall.live.carry`: the table over both screens, twins.c `update_tall`) |
| Tests | `tests/regress/pinball-tycoon.json` (`tools/regress.py pinball-tycoon`) |
| Status | ready |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list pinball-tycoon`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-7).

All four tables (360 playfield rows + 16-row bottom LED DMD bar = 376 rows, `BG0VOFS`/`BG1VOFS` `0..216`) are shown over both screens, live, as on the other pinball games ([pokemon-pinball.md](pokemon-pinball.md), [sonic-pinball-party.md](sonic-pinball-party.md), [muppet-pinball-mayhem.md](muppet-pinball-mayhem.md), [the-pinball-of-the-dead.md](the-pinball-of-the-dead.md), [pac-man-pinball-advance.md](pac-man-pinball-advance.md), [pinball-challenge-deluxe.md](pinball-challenge-deluxe.md), [hardcore-pinball.md](hardcore-pinball.md)): two more copies of the game, taken from yours every frame, draw the rows your game's view doesn't.

## Rules

**PT-1. Logo.** On the title, main menu, table select, player select and high-score screens, the second screen shows the logo: the whole "PINBALL TYCOON" silver ball, its lettering and lightning from the title screen (Mode 4 BG2, layer 2), without the floating dollar bills or "PRESS START". PRESS START is painted on the ball's bottom, so the ball is painted over where its letters were, and where its shadowed lower right falls to black at its edge, from the ball's own shading round them: one silver ball, round to its edge, with nothing drawn by hand (the owner's exception, Dec 7; until Dec 5 the ball was cut off flat above PRESS START).

**PT-2. The table over both screens, live.** On all four tables (California Gold Rush, etc.), the two screens show 304 rows of the table in one piece plus the 16-row bottom LED DMD bar, scrolling smoothly with the ball and never jumping; your game itself is never changed. Both BG0 and BG1 are 256×512 with zero tile streaming, so copies snap directly to their target rows in a single frame.

**PT-3. Bottom LED DMD bar.** The scanline-143 Mode 4 raster-split LED DMD bar (rows 144 to 159: score, ball count, messages, pause/retire prompt) is pinned cleanly to the bottom of the bottom screen while the copies bypass the raster split so all 160 rows of the top screen show the table seamlessly.

**PT-4. Menus and non-table screens.** On menus, table select and high-score screens (Mode 4), the top screen shows your game as it is and the second screen shows the logo.

**PT-5. Swapped screens.** With the screens swapped, the table's upper rows stay on the top screen and the lower ones (with the DMD bar) on the bottom screen.

**PT-6. One screen.** With one screen, the game plays as it is; `pinball_live = 0` in `gba-ds.cfg` turns the copies off too (one screen, the logo on the other). On the New 3DS the copies are always off, whatever `pinball_live` says: the game on one screen, the logo on the other. *By hand: speed on the device (two copies, two frames each every frame, as on the other pinball games).*

## Exceptions

PT-1's logo is painted over where the title puts PRESS START on the ball (the owner's choice, Dec 7): an exception to the philosophy's own graphics only, as Dragon Ball Z: The Legacy of Goku's redrawn Z is. Only the ball's own pixels are drawn, and those painted over are made from them (tools/make_logo_masks.py `a2t`: each the mean of its neighbours until settled, between the ball's pixels and a dark rim just outside it), where PRESS START was, where the shadowed lower right is the title's black, and the specks at the ball's lower edge. A hand touch-up of the result (`tools/a2t-logo.png`, Dec 5) was dropped on Dec 7.

PT-2 (the table over both screens, from copies of the game) is the same exception to the philosophy's GBA screen (a GBA has one 240×160 screen) and cost rules as the other pinball games', with `pinball_live = 0` as the way back.

## Not covered yet

Speed on the device to be checked.

## Facts found so far (for sessions)

| What | Where / value (USA `A2TE` and Europe `A2TP` have identical code and RAM) |
|---|---|
| On a main table | BG0CNT `0x9002` (256×512 playfield) and BG1CNT `0x920F` (256×512 overhead rails). A scanline-143 VCount IRQ (`0x08000510`) switches `DISPCNT` to Mode 4 (`0x0454`) for the bottom 16-row LED DMD bar (`hudRow = 144`, `hudBg = 0`) |
| Camera & view | `0x03000368` camera Y (u16, `0..216`), copied to VBlank shadow `0x0300036A` at `0x080092AC` and written to `BG0VOFS`/`BG1VOFS` at `0x080004BA`/`0x080004BE` |
| Shadow OAM | `0x03000864` (DMA0 to `0x07000000` at VBlank `0x080004CA`) |
| Copies (profile patches) | Camera Y store NOP'd: `0x08009148`. VCount IRQ bypassed (`bx lr`): `0x08000510 = 0x4770` so copies draw all 160 table rows without the bottom DMD bar. Ringless carry snap (`ringLo = 0, ringHi = 0`) |
| Title logo | Mode 4 BG2 (`layer = 2`, `maxY = 135`, `edgeClear = { 0x000000 }`) at frame 620 |

## For the merge

Changelog line:
- **Pinball Tycoon** (`A2TE`, `A2TP`): all four tables over both screens, live, with the LED DMD bar pinned to the bottom of the bottom screen (two copies of the game, as the other pinball games; off on the New 3DS).

Wiki (`wiki/Supported-games.md`):
- Table row: `| Pinball Tycoon | Live tall table over both screens | USA, Europe |`
- Section: explain the live tall view on all four tables with the bottom LED DMD bar pinned to the bottom screen and logo on menus and table select.
