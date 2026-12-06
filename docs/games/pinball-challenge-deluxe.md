# Pinball Challenge Deluxe

| | |
|---|---|
| Releases | `APLP` Europe |
| Dumps | `APLP` cartridge `bcb204b7` (tested) |
| Toggle | none |
| Profile | `src/profiles.c`: the `APLP` entry (logo-only, with `tall` and `tall.live.carry`: the table over both screens, twins.c `update_tall`) |
| Tests | `tests/regress/pinball-challenge-deluxe.json` (`tools/regress.py pinball-challenge-deluxe`) |
| Status | ready |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list pinball-challenge-deluxe`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-7).

All pinball tables (512 or 576 rows tall, the height at `0x02001BFC`: `BG0VOFS` `-16..352` or `-16..416` + 160 screen rows, with the 16-row LED DMD score bar on BG1 at the top) are shown over both screens, live, as on the other pinball games ([pokemon-pinball.md](pokemon-pinball.md), [sonic-pinball-party.md](sonic-pinball-party.md), [muppet-pinball-mayhem.md](muppet-pinball-mayhem.md), [the-pinball-of-the-dead.md](the-pinball-of-the-dead.md), [pac-man-pinball-advance.md](pac-man-pinball-advance.md)): two more copies of the game, taken from yours every frame, draw the rows your game's view doesn't.

## Rules

**PCD-1. Logo.** On the title, menus, table select and high-score screens, the second screen shows the logo: the title's "Pinball Challenge Deluxe" banner artwork (Mode 4 bitmap on BG2, layer 2, before "PRESS START" appears at frame 920).

**PCD-2. The table over both screens, live.** On every table (Ignition, Steel Wheel, Party Land, etc.), the two screens show 320 rows of the table in one piece, down to its flippers on the taller tables too, as if on one tall screen, scrolling smoothly with the ball and never jumping; your game itself is never changed. While your game's view is in the table's upper part (`BG0VOFS` `-16` to `192`), the top screen is your game and the bottom screen the 160 rows below it; further down, the view stops with the table's lowest rows on the bottom screen (`192` to `511`, flippers and plunger), so the ball stays on the top screen until it drops near the flippers. Sideways pans (the 320-pixel-wide table, `camX` `0..80`) and vertical nudges move both screens together.

**PCD-3. LED DMD bar.** The LED DMD score bar and its silver edge (rows 0 to 19) stay at the top of the top screen, with table rows continuing seamlessly beneath it across both screens; no row of the bar or its edge is drawn into the table.

**PCD-7. The score bar's words only on the score bar.** The score bar's words and digits (SHOOT THE BALL, the pause's QUIT GAME / YES / NO, the bonus count) show only in the bar at the top of the top screen: none of their letters or unlit segments ever show at the seam or anywhere else on the table, including while paused and as the table scrolls.

**PCD-4. Menus and non-table screens.** On menus, table select and post-game screens (Mode 4), the top screen shows your game as it is and the second screen shows the logo.

**PCD-5. Swapped screens.** With the screens swapped, the table's upper rows stay on the top screen and the lower ones on the bottom screen.

**PCD-6. One screen.** With one screen, the game plays as it is; `pinball_live = 0` in `gba-ds.cfg` turns the copies off too (one screen, the logo on the other). On the New 3DS the copies are always off, whatever `pinball_live` says: the game on one screen, the logo on the other. *By hand: speed on the device (two copies, two frames each every frame, as on the other pinball games).*

## Exceptions

PCD-2 (the table over both screens, from copies of the game) is the same exception to the philosophy's GBA screen (a GBA has one 240×160 screen) and cost rules as the other pinball games', with `pinball_live = 0` as the way back.

## Not covered yet

Speed on the device to be checked.

## Facts found so far (for sessions)

| What | Where / value (Europe `APLP`) |
|---|---|
| On a main table | `DISPCNT 0x1300` (Mode 0, BG0 + BG1 + OBJ). BG0CNT `0x5C82` (8bpp, 512×256, map `0xE000`, 21-row tile ring at `0x06000000..0x0600D1FF`). BG1CNT `0x1E80` (8bpp, 256×256, map `0xF000`). The LED DMD bar is sprites: the display on rows 0–15, its silver bevel 16–18 and a white edge on row 19, with BG0 scrolled apart behind them, so the game's own picture has table rows only from row 20 (`gameFrom = 20`; with 16, the bevel and edge were drawn into the table as a white line moving with the camera). Title and menus use Mode 4 (`DISPCNT 0x1504`/`0x1514`) |
| Camera & view | `0x020029C4` camera X (s32, `0..80`), `0x020029C8` camera Y (s32, `-16..352`, written to `BG0VOFS`; `cam32 = true`, `top = -16`, `gameFrom = 20`). `0x02003554` max camera Y (`352` on all tables). `0x020037AC` last streamed Y (s32). `0x02003840` / `0x02003844` horizontal/vertical shake (s16) |
| Tile streamer | `0x0800793C` diffs `0x020037AC - 0x020029C8` and calls `0x08007864` up to twice per frame (up to 16 rows/frame), streaming directly into VRAM `0x06000000..0x0600D1FF` and updating an IWRAM tilemap at `*0x020029CC` (`0x030057C0`) DMA'd to `0x0600E000` |
| Copies (profile patches) | Camera Y follow/sweep stores NOP'd: `0x080095A4`, `0x080089C8`, `0x080089FE`, `0x08008A0A`. Tilemap writer in `0x08007864` redirected straight to VRAM `0x0600E000` (`0x08007938 = 0xE000`, `0x0800793A = 0x0600`, `0x080078E8 = 0x1C30`, `0x08007906 = 0x1C30`, `0x08007920/22 = 0x46C0`) |
| Copies under the bar | The tile streamer fills only the map rows below the bar, so a copy's lines 0-18 are stale tiles (and the bar's sprites for a frame when its text changes). So the seam's first 19 rows come from a copy aimed 19 rows higher: the top copy while the game itself is the top screen, and once the camera is lower (the top copy back at `rows - 320`) the game's own picture, which reaches the seam until the camera is 20 rows from its lowest, then the bottom copy lifted 19 rows. A row no picture has (while the top copy walks between its two places, about 10 frames, or a few apron rows at the very bottom) comes from where it was last drawn, shifted by the table's sideways pan since (`aimBelowBar`). Until Dec 5 the bottom screen's first rows took the copy's lines under its bar: the bar's ghost text at the seam (Jaxi's broken text, faint digits, broken pause) |
| The partial tile row | Under the bar the streamer fills only whole tile rows below its edge, so the tile row straddling line 20 is stale too in a copy that walked up to its row: up to 7 lines more (a copy at 141: lines 20-26 stale), the black strip with the bar's tiles at the seam of the player's "horizontal glitch" reports (Party Land, Billion Gameshow, Stones and Bones, Dec 5). The copy lifted for the seam is lifted gameFrom + 7 = 27 rows, and the bottom screen's sources count lines from 27 as sure |
| Shake at the top | With the camera at its top (-16), the nudge as the ball enters a structure takes BG0VOFS a few rows above it (-19), which reads 493 (9 bits): taken as row 493, the view jumped to the table's bottom for a frame (the player's "Flash", Dec 5). Rows down to the top less 24 read as negative |
| Title logo | Mode 4 bitmap on BG2 (`layer = 2`) at frame 920 before "PRESS START" appears |

## For the merge

Changelog line:
- **Pinball Challenge Deluxe** (`APLP`): all tables over both screens, live, with the LED DMD score bar at the top of the top screen (two copies of the game, as the other pinball games; off on the New 3DS).

Wiki (`wiki/Supported-games.md`):
- Table row: `| Pinball Challenge Deluxe | Live tall table over both screens | Europe |`
- Section: explain the live tall view across all tables with the 16-row LED DMD bar at the top of the top screen, sideways pans and nudges synced, and logo on menus and table select.
