# Crash Bandicoot Purple: Ripto's Rampage

| | |
|---|---|
| Releases | `BD4E` USA · `BD4P` Europe, as Crash Bandicoot Fusion (English, French, German, Spanish, Italian; a language list at power-on) · `BKDJ` Japan, as Crash Bandicoot Advance: Wakuwaku Tomodachi Daisakusen!. Not covered: BD4E Rev 1 (not in the fixtures) and the Crash & Spyro Superpack with Spyro Orange (USA, a two-in-one cart with no code of its own) |
| Dumps | `BD4E` cartridge `fc284e05` (tested), Rev 1 `3ddf07a1` · `BD4P` cartridge `f24c8e77` (tested) · `BKDJ` cartridge `0e6a4fee` (tested) |
| Mods | `BD4P` Polish translation `7bb8f83e` (tested), Brazilian Portuguese translation 1.0 by Tradu-Gamex `15f796ab` (tested) |
| Profile | `src/profiles.c`: the `BD4E` entry (`cbp_compose`); `BD4P` and `BKDJ` are variants of it (`cbp_region`: their own code's addresses) |
| Tests | `tests/regress/crash-bandicoot-purple.json` (`tools/regress.py crash-bandicoot-purple`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | supported since v1.9.5 (merged Dec 19, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list crash-bandicoot-purple`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Crash runs and jumps across the space station's areas and the worlds beyond. The HUD is a row along the top: the wumpa fruit and their count, the purple crystals and the gems (found of the total). The game shows it whole only while SELECT is held up; otherwise each piece comes down on its own for a moment when its thing is picked up.

- **The HUD, whole and always up, on its own screen (Philosophy 1 and 2).** The owner asked for the HUD SELECT shows along the top of the second screen, kept up to date as things are picked up, and never coming down over the game screen (Dec 16, 2026).
- **The HUD in a column, twice as big, over the level's own picture (an exception).** At first the HUD ran along the top with the logo below it; the owner asked (Dec 19, 2026) for its three pieces in a column, each twice its size (the wumpa fruit, then the gems, then the crystals), centred, over a picture of the level as it first appears, without its sprites and dimmed, in place of the logo. Listed in the Philosophy's exceptions, as the racing games' HUDs over their dimmed scenery.
- **The title, menus, shops, minigames and the story: the logo alone.**

## Rules

**CBP-1. Logo.** The logo is the title's lettering (sprites), without PRESS START or the fire behind it. USA: taken at frame 600. Europe: A at frame 600 picks English on the language list, taken 400 frames later. Japan: taken at frame 900, once its lettering has slid in.

**CBP-2. Out of play: the logo.** On the title, the file and main menus, the story's pictures, a shop (the Spinning Wheel Shop), the minigames, the bonus stages, the boss fights and the credits, the second screen shows the logo, idle. A minigame, a bonus stage or a boss fight has a HUD of its own (its fruit and crates, sheep, or time): it's the game's business and stays on the game screen, whole. (Until Jan 1, 2027, in some of them the fruit and the crates were on neither screen, and the second one kept the last area's HUD.) Back from one, the HUD's last picture comes back within about a second, until the next is taken. In play means in any of the station's or the worlds' areas, whichever area Crash walks into. On arriving in a new world, the HUD comes up within about a second of the game's fade (until Jan 1, 2027: up to ten).

**CBP-3.** *Retired Dec 19, 2026 (CBP-7 and CBP-8 took its place): in play, the HUD as SELECT opens it along the top of a 320x212 picture, the logo below it.*

**CBP-4. The game screen.** In play, the HUD never shows on the game screen: not as a piece comes down when something is picked up, not with SELECT however often it's pressed (the crystal's icon glints as two 16x16 pieces, one reaching row 25; the gem turns with a 16x8 piece at row 22), not as a fruit picked up flies to the counter, squashes the icon and sparkles (pieces down to row 32 at the left). Scenery in the HUD's tiles stays. A conversation's box (Coco, Moneybags) and the pause screen are as the game draws them, whole: their pieces are in the HUD's tiles, so nothing is left off while one is up.

**CBP-5. Conversations, fades, deaths and the moment a place opens.** While the hidden copy can't open the HUD whole and still (a conversation, a fade, a door, a death with its HUD flashing white and the platform coming down), the last picture stays, and nothing of a conversation's box goes to the second screen; at the very start, before any, the logo.

**CBP-6. Europe's fan translations.** The Polish and Brazilian Portuguese translations (mods of Crash Bandicoot Fusion) play as Europe: CBP-1, CBP-2, CBP-4, CBP-5, CBP-7 and CBP-8 hold as written, with their own title lettering's logo (the same lettering).

**CBP-7. In play: the HUD in a column, twice as big.** In play (the station's areas and the levels, paused too), the second screen shows the HUD as SELECT opens it on the hidden copy, whole (taken only once every piece has finished coming down and sits still, never part-way down or with only some pieces down), its three pieces one above another, each at twice the game's size and centred across the screen: the wumpa fruit with its count at the top, the gems (found of the total, with the gem) in the middle, the purple crystals (found of the total, with the crystal) at the bottom. The pieces are cut from the HUD's row where they stand in it (the fruit left of x 84, the gems to x 165, the crystals from there: the gaps in the row in every release). It's taken again at once when the fruit's count changes (GEN-6). The picture is 480x320, the GBA's shape at twice its size (shown at 2x on the RG DS Plus): the pieces drawn at 3x in it, six screen pixels to the game's one there, twice the three of before.

**CBP-8. Behind the HUD: the level as it first appears.** Behind the column (CBP-7) is the area or level as it first appeared: its background layers alone (no Crash, no enemies, no fruit or crates: no sprites), at twice the GBA's size, dimmed to half. It's taken on the hidden copy the first time the HUD is taken in an area (arriving there, or a state loaded in it), and kept while Crash stays in that area, a minigame in between or not; a new area gets its own. An area is a place with colours of its own: a world's indoors and outdoors share one. (Until Jan 1, 2027 the picture changed with the music, in worlds whose tune has several parts.) *An exception (Philosophy, 6): a still of the game's own scenery behind its HUD, as the racing games' dimmed scenery.*

## Addresses

USA (Europe, Japan where they differ):

- `0x0200F1F0` (`0x0200F2D8`, `0x0200F7D8`; `0xE4` past what Crash is doing, below): the kind of place, a pointer: `0x02005B14` (`0x02005BF8`, `0x02005C38`) in every area of the station and the worlds; another value in a shop, each sort of minigame, a bonus stage, a boss fight, the story, the title and the credits (14 seen). Checked over a whole run of the Japanese release, at 205 moments.
- `0x0200ADB4` (`0x0200AE9C`, `0x0200B39C`; `0x4358` before it): the place's colours, a ROM address: one for each area (nine in the whole run), the same again after a minigame.
- `0x030016E4`: not the place, as it was taken to be until Jan 1, 2027: the music's pattern, which changes as a tune goes on and is 0 in silence.
- `0x03000F6F` (`0x03000F1F`): 1 while the pause (RESUME / OPTIONS / QUIT) is up; it opens on RESUME.
- `0x0200F10C` (`0x0200F1F4`, `0x0200F6F4`): what Crash is doing: 1 free (a shop too), `0x14` paused, `0x12` in a conversation, 4 the title, 8 the main menu, `0x16` the story; the same values in every release. A death reads 1. In play: 1 or `0x14`, with the kind of place an area's.
- `0x02006E4C` (`0x02006F2C`, `0x02006F6C`): the wumpa fruit's count.
- The HUD: sprites in the first tiles (0-115, palettes 11-15; shapes 16x16 and 8x16 for the digits, 16x32 for the wumpa fruit's and the crystal's icons, 32x16 or 32x32 for the gem's at x 135, two 16x16 for the crystal's glint at x 212-218, rows 9 and 25, a 16x8 of the gem at row 22; a fruit picked up flies to the counter as a 16x16 in palette 11 with a 32x32 sparkle in palette 10, the icon squashing to 32x16 and an 8x8 at row 22), sliding down from above the screen to rows 1-10; two sets of the icons, one shown a frame. Its pixels reach row 40 (the purple crystal's icon at the right edge). A conversation's box and the pause's choices are sprites in the same tiles and palettes (the box's corners in rows 0-9 too). At a death the wumpa fruit's piece comes down alone, flashing white, with the respawn platform (also in those tiles) above Crash.
- The title's lettering: sprites in palette 14; PRESS START in palette 15, tiles 0-47, at row 140.

## Not covered yet

- **Scenery at the very top of the screen**: when the HUD is down the game lends its tiles to scenery (the Spinning Wheel Shop's tent, Moneybags). Pieces in the HUD's own shapes (16x16, 8x16, 16x32, 32x16; 32x32 only where the gem is) with their top in the HUD's rows (0-12) are left off the game screen with it; the tent's top (32x32) is not.
- **The worlds beyond the station's first areas, the bosses and the credits in the USA and Europe**: played in Japan only, from power-on to the credits (a recorded run, Jan 1, 2027).
- **The Rev 1 cart and the Superpack**: not in the fixtures.
- **Europe's other languages**: only English tried.
