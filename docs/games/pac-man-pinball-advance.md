# Pac-Man Pinball Advance

| | |
|---|---|
| Releases | `BP8E` USA, `BP8P` Europe (En,Fr,De,Es,It) |
| Dumps | `BP8E` cartridge `da4e1109` (tested) · `BP8P` cartridge `3e70bf4d` (tested) |
| Toggle | none |
| Profile | `src/profiles.c`: the `BP8E` entry (`BP8P` in `variants[]`; logo-only, with `tall` and `tall.live.carry`: the table over both screens, twins.c `update_tall`) |
| Tests | `tests/regress/pac-man-pinball-advance.json` (`tools/regress.py pac-man-pinball-advance`) |
| Status | ready |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list pac-man-pinball-advance`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-7).

Both main tables (Pac Village, 388 rows tall, and Haunted Board, 406 rows tall) are shown over both screens, live, as on the other pinball games ([pokemon-pinball.md](pokemon-pinball.md), [sonic-pinball-party.md](sonic-pinball-party.md), [muppet-pinball-mayhem.md](muppet-pinball-mayhem.md), [the-pinball-of-the-dead.md](the-pinball-of-the-dead.md)): two more copies of the game, taken from yours every frame, draw the rows your game's view doesn't. Because each table fits completely inside GBA's 256×512 tilemaps without tile streaming, the copies jump straight to their rows in a single frame.

## Rules

**PMPA-1. Logo.** On the title, menus, table select, intro cutscene and tutorial, the second screen shows the logo: the title's "PAC-MAN PINBALL ADVANCE" emblem (Mode 4 bitmap on BG2, layer 2, white background removed), without the "PRESS START" sprite below it. Both USA (`BP8E`) and Europe (`BP8P`) share the same title timing (Europe's language select appears after pressing START on the title screen).

**PMPA-2. The table over both screens, live.** On both main tables (Pac Village and Haunted Board), the two screens show 320 rows of the table in one piece, as if on one tall screen, scrolling smoothly with the ball and never jumping; your game itself is never changed. While your game's view is in the table's upper part (rows 0 to 68 on Pac Village, 0 to 86 on Haunted Board), the top screen is your game and the bottom screen the 160 rows below it; further down, the view stops with the table's lowest rows on the bottom screen (rows 68 to 387 on Pac Village, 86 to 405 on Haunted Board), so the ball stays on the top screen until it drops near the flippers. Wherever your game's own picture has the rows, it's what's shown; two copies of your game, taken from it every frame and held at their rows, draw the rest, sprites included (Pac-Man, flippers, Pac-Dots, ghosts and bumpers). Nudges move both screens together. When a copy misses its rows for a few frames without a pause (as a power-up ends), both screens keep their last pictures for up to 8 frames rather than showing the logo.

**PMPA-3. HUD and bottom marquee.** BG0's top HUD (lives at top left and score at top right, rows 0 to 15) stays at the top of the top screen, and BG0's bottom marquee ticker (rows 152 to 159, e.g. "Eat all Pac-Dots!" or "Press A Button to Start!") moves to the bottom of the bottom screen, as on one tall screen.

**PMPA-4. Pause menu and non-table screens.** While paused, the table stays on both screens as it was when you paused, and the Pause Menu (the game's BG1) shows on the top screen where it is on your game's screen, over the table, as Sonic Pinball Party's pause menu does (SPP-4; Jaxi's choice, Dec 5), with the lives and score at the top and the marquee at the bottom as in play: never on both screens, and never the logo. Back in play, only the menu goes. Menus, cutscenes and the tutorial play on one screen with the logo on the second screen.

**PMPA-5. Swapped screens.** With the screens swapped, the table's upper rows stay on the top screen and the lower ones on the bottom screen.

**PMPA-6. One screen.** With one screen, the game plays as it is; `pinball_live = 0` in `gba-ds.cfg` turns the copies off too (one screen, the logo on the other). On the New 3DS the copies are always off, whatever `pinball_live` says: the game on one screen, the logo on the other. *By hand: speed on the device (two copies, two frames each every frame, as on the other pinball games).*

## Exceptions

PMPA-2 (the table over both screens, from copies of the game) is the same exception to the philosophy's GBA screen (a GBA has one 240×160 screen) and cost rules as the other pinball games', with `pinball_live = 0` as the way back.

## Not covered yet

Bonus / mini-game rooms (if any change BG2CNT/BG3CNT they automatically fall back to one screen + logo) and speed on the device to be checked.

Known issue: the game-over menu shows the logo on the second screen. No flag for it was found (the pause flag stays 0 there, and BG1 is on all the time), so it isn't told apart from the menus.

## Facts found so far (for sessions)

| What | Where / value (USA `BP8E`; Europe `BP8P` has the same camera/OAM RAM, code shifted `+0xEC` in camera update, pause flag `+0x20`) |
|---|---|
| On a main table | `DISPCNT 0x1F40` (Mode 0, BG0..BG3 + OBJ). BG2CNT `0x9C41` (overhead rails, 4bpp, 256×512, map `0xE000`), BG3CNT `0x9E4B` (main playfield, 4bpp, 256×512, map `0xF000`). Both tables fit completely in VRAM with zero tile streaming |
| HUD layers | BG0 (`0x1B40`, prio 0): top lives/score (rows 0–15) and bottom marquee (rows 152–159), `hudBg = 0x01`, `hudRow = 152`. BG1 (`0x0F41`, prio 1): Pause Menu overlay |
| Camera & view | Struct at `0x03000CB0`: `+0x00` camera X (u32), `+0x04` (`0x03000CB4`) camera Y (u32, `0..228` Pac Village, `0..246` Haunted Board), `+0x0C` target Y, `+0x10` shake X, `+0x14` shake Y. Copied to BG2/BG3 shadow scrolls (`0x02002098`, `0x020028D0`) and hardware `BG2VOFS`/`BG3VOFS` (`viewBg = 2`) |
| Table height | Selected by `0x03000CA7`: `0` = Pac Village (388 rows, `0..228 + 160`), non-zero = Haunted Board (406 rows, `0..246 + 160`) |
| Shadow OAM | `0x02000400` (DMA3 to `0x07000000` at VBlank, identical in `BP8E` and `BP8P`) |
| Pause flag | `0x03002394 == 1` (`BP8E`), `0x030023B4 == 1` (`BP8P`) |
| Fade-in | A table fades in with the brightness down (`BLDCNT 0x00FF`, `BLDY` 16 to 0), which isn't a message: `keepDim`, so both screens show the table fading in rather than the game's screen twice |
| Copies (profile patches) | Camera Y follow store NOP'd: `0x08001FCC` (`BP8E`), `0x080020B8` (`BP8P`). No tile ring (`ringLo = 0, ringHi = 0`), so copies snap directly to their target row in one frame; shake store (`0x08001FDC` / `0x080020C8`) stays active so nudges move both screens together |
| Title logo | Mode 4 bitmap on BG2 (`layer = 2`, `flood = true`) at frame 1380 (identical in `BP8E` and `BP8P`; "PRESS START" is on OBJ layer 4) |

## For the merge

Changelog line:
- **Pac-Man Pinball Advance** (`BP8E`, `BP8P`): both tables (Pac Village and Haunted Board) over both screens, live, with the score/lives at the top and the marquee at the bottom (two copies of the game, as the other pinball games; off on the New 3DS).

Wiki (`wiki/Supported-games.md`):
- Table row: `| Pac-Man Pinball Advance | Live tall table over both screens | USA, Europe |`
- Section: explain the live tall view on Pac Village (388 rows) and Haunted Board (406 rows), with lives/score on the top screen, marquee on the bottom screen, and logo on menus, pause and tutorial.
