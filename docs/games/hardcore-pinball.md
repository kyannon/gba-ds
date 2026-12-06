# Hardcore Pinball

| | |
|---|---|
| Releases | `AH6E` USA, Europe |
| Dumps | `AH6E` cartridge `5466c757` (tested) |
| Toggle | none |
| Profile | `src/profiles.c`: the `AH6E` entry (logo-only, with `tall` and `tall.live.carry`: the table over both screens, twins.c `update_tall`) |
| Tests | `tests/regress/hardcore-pinball.json` (`tools/regress.py hardcore-pinball`) |
| Status | ready |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list hardcore-pinball`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-7).

All four Mode 4 bitmap tables (Station, Robomech, Soccer, Retro; 384 rows tall, camera Y `0..224` + 160 screen rows) are shown over both screens, live, as on the other pinball games ([pokemon-pinball.md](pokemon-pinball.md), [sonic-pinball-party.md](sonic-pinball-party.md), [muppet-pinball-mayhem.md](muppet-pinball-mayhem.md), [the-pinball-of-the-dead.md](the-pinball-of-the-dead.md), [pac-man-pinball-advance.md](pac-man-pinball-advance.md), [pinball-challenge-deluxe.md](pinball-challenge-deluxe.md)): two more copies of the game, taken from yours every frame, draw the rows your game's view doesn't.

## Rules

**HP-1. Logo.** On the title, table select, high-score and options screens, the second screen shows the logo: the "Hardcore Pinball" lettering from the intro screen (Mode 4 BG2, layer 2, `maxY = 82`, black background removed).

**HP-2. The table over both screens, live.** On all four tables (Station, Robomech, Soccer, Retro), the two screens show 320 rows of the table in one piece, as if on one tall screen, scrolling smoothly with the ball and never jumping; your game itself is never changed. While your game's view is in the table's upper part (rows 0 to 64), the top screen is your game and the bottom screen the 160 rows below it; further down, the view stops with the table's lowest rows on the bottom screen (rows 64 to 383, flippers and plunger). Because Mode 4 blits directly from ROM with no tile streaming, copies snap to their rows in a single frame.

**HP-3. Menus and non-table screens.** On menus, table select and high-score screens (`0x02002C54 == 0`), the top screen shows your game as it is and the second screen shows the logo.

**HP-4. Swapped screens.** With the screens swapped, the table's upper rows stay on the top screen and the lower ones on the bottom screen.

**HP-5. One screen.** With one screen, the game plays as it is; `pinball_live = 0` in `gba-ds.cfg` turns the copies off too (one screen, the logo on the other). On the New 3DS the copies are always off, whatever `pinball_live` says: the game on one screen, the logo on the other. *By hand: speed on the device (two copies, two frames each every frame, as on the other pinball games).*

**HP-6. Paused.** While the game is paused, both screens keep the table as it was when you paused, and CONTINUE / QUIT shows on the top screen where the game has it, as Sonic Pinball Party's pause menu does; never the logo. The pause's words are never drawn on the bottom screen, and the ball and flippers are never drawn on the top one. Back in play, both screens show the live table again.

**HP-7. The score and words on the top screen.** The score at the top left and the game's words over the table (Balls Left and the like) are drawn on the top screen, where they are on your game's screen, whatever part of the table the screens show; never on the bottom screen. The table's own lettering (STATION and the like) is part of the table and moves with it.

## Exceptions

HP-2 (the table over both screens, from copies of the game) is the same exception to the philosophy's GBA screen (a GBA has one 240×160 screen) and cost rules as the other pinball games', with `pinball_live = 0` as the way back.

## Not covered yet

Speed on the device to be checked.

## Facts found so far (for sessions)

| What | Where / value (USA, Europe `AH6E`) |
|---|---|
| On a main table | `DISPCNT` `0x1464`/`0x1474` (Mode 4 bitmap BG2 + OBJ, page-flip bit 4 masked out) and `0x02002C54 == 1` (`0` on menus, table select and high scores). In play it drops to `0` for 1 to 3 frames now and then (11 times in 4700 frames); off the table it stays `0` for 21 frames and more, so the profile's `onHold = 8` keeps a live table up through a drop (at a real exit the game fades to black first, so those frames are black on both screens). The word at `0x02002880` (the game's current handler, `0x0829C3D8`/`DB` in play, `0x03000000` on menus) doesn't drop, but it stays on the table's handler on the high-score screen, so it can't replace the flag |
| Camera & view | `0x02002C58` camera Y (u32, `0..224`, table height `384` rows; `viewBg = -1` reads RAM directly because Mode 4 has no hardware BG VOFS) |
| Copies (profile patches) | Camera Y stores NOP'd: `0x0800CF52` (live play), `0x0800CEFA`, `0x0800CF02`, `0x0800CF32` (opening pan). Ringless carry snap (`ringLo = 0, ringHi = 0`) |
| Title logo | Mode 4 BG2 (`layer = 2`, `maxY = 82`, `edgeClear = { 0x000000 }`) at frame 120 |
| Paused | `0x03000CB8 == 1` (`0` in play, on every table tried with the ball moving) |
| Sprites | Tiles `0x200`-`0x2FF` are the table's (the ball `0x200`, the flippers `0x208` and `0x248`), `0x300`-`0x3FF` the screen's (the score `0x308`, the words `0x3C4`-`0x3F4`, palette 5): `bannerTiles`. Paused, the game stops moving its sprites, so every copy has the ball and flippers where the game's screen has them, as if fixed to the screen: the copies' last pictures are kept (`pauseKeep`) and only the screen's tiles count as fixed |
| Copies' aim | The table is a Mode 4 bitmap the game draws in RAM and copies to VRAM at the vblank (no page flip: `DISPCNT` stays `0x1464`): the picture on screen after a frame is the one drawn in the frame before, so it shows the camera as it was before the frame (measured frame by frame against the bottom copy's picture, Dec 5). The view and the bottom copy's row are that camera (`viewLag`), known before the copies run, so the screens meet exactly. Aimed at the camera after the frame (by its last move, `aimAhead`, until Dec 5), the bottom screen was off by the frame's scroll: rows doubled or missing at the seam while the table scrolled (Jaxi's shimmer at the seam) |
| Copies' long frames | The page reaches VRAM (`DISPCNT` stays `0x1464`, no flip bit) only once the frame's logic has drawn it: a copy whose two frames both run long still shows the game's page, the game's rows, as taken from its state, and its screen flashed the other screen's rows for a frame (Dec 5 reports "Full screen flash", "Flipper flash"). A copy whose shown page is unchanged since it was taken, held at another row, keeps its last picture for that frame (twins.c `page_sum`) |

## For the merge

Changelog line:
- **Hardcore Pinball** (`AH6E`): all four tables (Station, Robomech, Soccer, Retro) over both screens, live (two copies of the game, as the other pinball games; off on the New 3DS).

Wiki (`wiki/Supported-games.md`):
- Table row: `| Hardcore Pinball | Live tall table over both screens | USA, Europe |`
- Section: explain the 384-row live tall view on all four tables (Station, Robomech, Soccer, Retro) and logo on menus and table select.
