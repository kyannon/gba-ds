# Ottifanten Pinball

| | |
|---|---|
| Releases | `BOFD` Germany |
| Dumps | `BOFD` cartridge `77a84969` (tested) |
| Toggle | none |
| Profile | `src/profiles.c`: the `BOFD` entry (logo-only, with `tall` and `tall.live.carry`: the table over both screens, twins.c `update_tall`) |
| Tests | `tests/regress/ottifanten-pinball.json` (`tools/regress.py ottifanten-pinball`) |
| Status | ready |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list ottifanten-pinball`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-7).

Both tables (Stadt and Küste; 425 rows tall, `BG1VOFS` `0..265` + 160 screen rows) are shown over both screens, live, as on the other pinball games ([pokemon-pinball.md](pokemon-pinball.md), [sonic-pinball-party.md](sonic-pinball-party.md), [muppet-pinball-mayhem.md](muppet-pinball-mayhem.md), [the-pinball-of-the-dead.md](the-pinball-of-the-dead.md), [pac-man-pinball-advance.md](pac-man-pinball-advance.md), [pinball-challenge-deluxe.md](pinball-challenge-deluxe.md), [hardcore-pinball.md](hardcore-pinball.md), [pinball-tycoon.md](pinball-tycoon.md)): two more copies of the game, taken from yours every frame, draw the rows your game's view doesn't.

## Rules

**OP-1. Logo.** On the title, table select (Tischauswahl), high scores and credits screens, the second screen shows the logo: the "Ottifanten Pinball" lettering from the top of the title screen (BG1, layer 1, `maxY = 58`).

**OP-2. The table over both screens, live.** On both tables (Stadt and Küste), the two screens show 320 rows of the table in one piece, as if on one tall screen, scrolling smoothly with the ball and never jumping; your game itself is never changed. Because the tile streamer (`0x080038F8`) fills all 22 visible tile rows into VRAM in a single frame, copies snap directly to their target rows without needing VRAM carry. On a frame where the game's work runs long (the spinner turning), a copy's picture would come out torn, its top rows and sprites placed for your game's view (the table's lower part and its elephants at the top of the top screen): that copy's last picture is shown again instead, for at most two frames.

**OP-3. Menus and non-table screens.** On the title, table select and menu screens (`DISPCNT 0x1200`), the top screen shows your game as it is and the second screen shows the logo.

**OP-4. Swapped screens.** With the screens swapped, the table's upper rows stay on the top screen and the lower ones on the bottom screen.

**OP-5. One screen.** With one screen, the game plays as it is; `pinball_live = 0` in `gba-ds.cfg` turns the copies off too (one screen, the logo on the other). On the New 3DS the copies are always off, whatever `pinball_live` says: the game on one screen, the logo on the other. *By hand: speed on the device (two copies, two frames each every frame, as on the other pinball games).*

**OP-6. Paused.** While the game is paused (PAUSE, Weiter / Beenden over the table), the table stays on both screens and the pause's words show on the top screen where they are on your game's screen, over the table, as Sonic Pinball Party's pause menu does (SPP-4; Jaxi's choice, Dec 5): never on the bottom screen or on both, and never the logo. Back in play, only the words go.

**OP-7. Balls and score at the top.** While the table is over both screens, the balls left and the score (the game's own sprites, at the bottom of its screen) are at the top of the top screen, two rows down, as they are two rows up from the bottom on the game's; they're never drawn in the table, on either screen. Paused or off the table, your game is shown as it is, its balls and score in place. *By hand: the balls and score at the top of the top screen as the table scrolls, fast too, and never in the middle or at the seam.*

**OP-8. TILT and GAME OVER.** What the game puts on its screen rather than on the table (its !TILT! and GAME OVER words, sprites) shows on the top screen where it is on the game's screen, over the table, as Sonic Pinball Party's banners do (SPP-4; Jaxi's choice, Dec 5): it never moves between the screens or shows on both. The copies leave it out, so it isn't drawn twice. *By hand: tilt the table (shake it with L or R until !TILT!), then lose the last ball: both words whole on the top screen.*

## Exceptions

OP-2 (the table over both screens, from copies of the game) is the same exception to the philosophy's GBA screen (a GBA has one 240×160 screen) and cost rules as the other pinball games', with `pinball_live = 0` as the way back.

## Not covered yet

Speed on the device to be checked.

## Facts found so far (for sessions)

| What | Where / value (Germany `BOFD`) |
|---|---|
| On a main table | `DISPCNT 0x1E00` (Mode 0, BG1 + BG2 + BG3 + OBJ) and `BG1CNT 0x1D83` (8bpp, 256×256, map `0xE800`). Title and menus use `DISPCNT 0x1200` |
| Camera & view | Heap-allocated camera object pointed to by `0x0300770C` (e.g. `0x020067D0` on Stadt, `0x02006468` on Küste): `+0x08` holds 8.8 fixed-point camera Y (`(BG1VOFS + 80) << 8`, range `80..345`, so `BG1VOFS` `0..265` and table height `425` rows) |
| Tile streamer | `0x080038F8` updates all 22 visible tile rows via DMA3 into VRAM `0x06000000` and writes BG1's tilemap directly to `0x0600E800` in a single frame |
| Copies (profile patches) | Camera-follow loop bypassed with `b 0x08008ED6` (`0x08008EAC = 0xE013`). Indirect 8.8 camera write (`camPtr = 0x0300770C`, `cam = 8`, `camShift = 8`, `camOff = 80`), `viewBg = 1`, ringless carry snap |
| Title logo | BG1 (`layer = 1`, `maxY = 58`) at frame 720 |
| Paused | Sprite 0 is the PAUSE word: its y is 56 while paused and 160 (off screen) in play, so the probe reads OAM (`0x07000000 == 0x38`). The pause keeps no flag in RAM (no byte differs between pause and play with the ball moving) |
| Copies' aim | As Hardcore Pinball's: `aimAhead`. At a ball's end the camera object goes as the game fades out and the copies can't be held: the logo then, not their rows |
| HUD | Four sprites at y 150 (rows 151-157 drawn), first tiles 132, 140, 148, 156 (32x8): "Balls x2" at x 8 and 40, the score at x 180 and 212. `hudUpFrom = 150`, `hudUpTo = 2`, `hudUpTiles = { 132, 159 }`: found by row and tile every frame (fixed-sprite detection misses them as the table speeds up, and a copy at the game's own camera takes them for the table's) |

## For the merge

Changelog line:
- **Ottifanten Pinball** (`BOFD`): both tables (Stadt and Küste) over both screens, live (two copies of the game, as the other pinball games; off on the New 3DS).

Wiki (`wiki/Supported-games.md`):
- Table row: `| Ottifanten Pinball | Live tall table over both screens | Germany |`
- Section: explain the 425-row live tall view on Stadt and Küste and logo on menus and table select.
