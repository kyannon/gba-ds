# Tom and Jerry in Infurnal Escape

| | |
|---|---|
| Releases | `AIFE` USA (4 MB) · `AIFP` Europe (English, French, German, Spanish, Italian; a language list at power-on; 8 MB) |
| Dumps | `AIFE` cartridge `11156d88` (tested) · `AIFP` cartridge `2db83271` (tested) |
| Profile | `src/profiles.c`: the `AIFE` entry (logo-only for now); `AIFP` is a variant of it (`tj_eur`: its language list and logo's frame) |
| Tests | `tests/regress/tom-and-jerry-in-infurnal-escape.json` (`tools/regress.py tom-and-jerry-in-infurnal-escape`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | on its branch, `game/tom-and-jerry-in-infurnal-escape`: first step, the logo (the levels' stitched map is the next step) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list tom-and-jerry-in-infurnal-escape`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Tom runs through side-scrolling levels (the first, Dog Army Camp, with his lives and the level's bones in the HUD), between story scenes. The game has no map. The owner asked for a stitched map of each level, made from the game's own screens by a hidden copy, as Mega Man Battle Network's net maps and the Spyro games' maps are (an exception, as theirs are): the next step, once the game's camera and level data are known. This first step shows the logo.

## Rules

**TJ-1. Logo.** The logo is the first title card without its background: Tom's head, Jerry, and TOM and JERRY (TOM, the small "and", JERRY) in yellow with all of their dark outline and shadow; left out, the orange rings behind them, and the shadow Tom and Jerry cast on the rings (the owner's note, Dec 21: a little more outline round the lettering, and the characters in). It's cut out by its shape (`tools/make_logo_masks.py`, tj: the rings are circles about the screen's middle, one colour at each distance); not the second card's INFURNAL ESCAPE. USA: taken at frame 2000; Europe: English chosen on the language list (A at frame 400), taken at frame 2404, once the card has faded in (from 2368 it's the USA's to the pixel).

**TJ-2. The logo off the levels.** From power-on through the language list, the publishers' logos, both title cards, the menus and the story scenes, the second screen shows the logo, idle. The game screen is untouched there; in a level its HUD moves to the second screen (TJ-6).

**TJ-3. In a level: the level's map.** The game has no map, so GBA DS makes one of each level from the game's own playfield (the owner's ask, Dec 21): once a level has been played for half a second (the lives counter's head up: not in the pause menu or its level select, whose layers are all on too), a hidden copy of the game is given that moment and its camera is walked over the whole level, row by row, the playfield layer (BG0) alone kept at each step; the hills and the sky behind (BG1-BG3) and every sprite are left out, so the map is the level's ground, platforms, fences and buildings over the game's sky colour. It takes a few seconds beside the game (meanwhile the HUD over black, TJ-6; the owner's ask, Dec 23), once per level. Then the second screen shows the map at a quarter of its size, centred on Tom and kept within the level's edges, moving as he moves. It stays up through the game's pause menu (drawn over the level). Kitties in the Castle's fourth level runs on past its walls in its data, sheared a tile a row (the owner's report of Dec 23): its map leaves out x 0-127 and from 1208 on, and Dog Army Camp's first level from 3608 on (the owner's report of Dec 23) (the walls' x, listed by level; Tom never gets there; in both the stale part starts 8 past the camera's furthest x, so another level may show it too: tell its name). The copy's camera is moved by the walk's own steps through the game's camera move (its move toward Tom read from a word the walk writes, in the copy alone), so the tiles the game streams are the ones for the copy's view: before Dec 24 they were streamed toward Tom while the camera was held elsewhere, and props came out twice, a strip off (the first level's first hut with two roofs, the owner's report of Dec 24). A new level is mapped afresh (every level: until Dec 23 only the first one played was, the rest kept the logo). The test state with every level open in the pause menu's Select Level (all eight and the Final Confrontation; the game keeps each level's progress at 0x03000910-0x03000918, 0xFF locked, as the Code Breaker code "Access All Levels" found) is `us-all-levels.ss` / `eu-all-levels.ss`. A level is told by the game showing all four of its layers (the title cards show one) and its camera's level being one of the game's levels with a plausible size; a level's size is the game's own, read from its level data.

**TJ-4. Tom marked on the map.** Where Tom is, the map shows the head from the game's lives counter (its 32 x 32 sprite at the top left), the size it is on the game screen (the owner's note, Dec 23: at half its size it was too small to find), centred on him: the game's own picture of him, as Spyro's maps mark him (SOI-8). It's taken from each level once it's lit and has held still for 8 frames: a level fades in from black, and a head taken then was a black shape (the owner's report of Dec 23, after finishing a level).

**TJ-6. The HUD on the second screen.** In play (the lives counter's head up, or up within the last second: it blinks as Tom picks up health, and the HUD flashed back onto the game screen then, the owner's report of Dec 23; and no menu's words in the screen's middle, where the HUD has nothing), the whole HUD (Tom's head and lives along the top, a timed level's clock there, the counter at the bottom left, a power-up's burst at the bottom right (the invisibility glasses: they stayed on the game screen, the owner's report of Dec 23): the game's palette-1 sprites at priority 0 in those places) is taken off the game screen and laid over the second screen's picture where it was (the owner's ask, Dec 23): over the map, the Final Confrontation's still, or black until they're made. The pause menu and its level select keep their own words on the game screen, the second screen then the map without the HUD (or the logo before a map). A thing of the level's in palette 1 passing those corners (a sparkle) would go across with the HUD while there; not seen.

**TJ-7. The Final Confrontation: a still.** The last level starts with Tom falling down a shaft into the boss's arena, which a map can't be made of (the owner's report of Dec 23): instead, a second after the arena comes up (BG0's x scroll jumps from the shaft's), the second screen shows the arena's background as it was then, without Tom or the boss (the moment drawn once by the map's copy with its background layers alone), the HUD over it; black under the HUD before that. (The owner asked for a snapshot from when you first load in; that moment is the shaft, so the arena, which the whole fight is in, was taken instead: to confirm.)

**TJ-5. Every release.** The USA's and Europe's releases (Europe's camera, Tom and the camera's code at other addresses: the same layout) map their levels the same way.

## Exceptions

TJ-3 and TJ-4 (the level's map, made from the game's own playfield by a copy of the game and shrunk, and the lives counter's head marking Tom) are exceptions to principles 3 and 4 (a screen the game never draws, put together from its own pictures), as Spyro's maps are (SOI-7, SOI-8): the owner's ask. TJ-6 (the HUD moved off the game screen onto the second one) is an exception to principle 1 (the game screen as the game draws it), as Yoshi Topsy-Turvy's HUD is (YTT-9): the owner's ask, Dec 23.

## Addresses

- **The title cards:** both full-screen pictures on BG0 alone (DISPCNT 0x1140): TOM and JERRY at frame ~1900 to ~2150 (USA), INFURNAL ESCAPE with Press start from ~2500.
- **The menu:** START on the title: New game, Continue, Options.
- **The first level** (New game, about 30 presses of A through the story): Dog Army Camp, a side-scroller; the HUD is Tom's head and lives (top left) and the bones (bottom left, 00/30).
- **A level's layers:** BG0 the playfield (a 256 x 256 ring of its tile map, streamed a column or row a frame at the edge the camera moves toward: a jump doesn't redraw it, and walking leftward leaves stale columns), BG1 empty in Dog Army Camp, BG2 and BG3 the parallax hills and sky; DISPCNT 0x1F40, the pause menu (Resume, Select level, Exit to menu) sprites over it with the same registers. The HUD: sprites in palette 1 at priority 0 (slots first); the level's own palette-1 things (sparkles, a whirlwind) elsewhere on screen. The Final Confrontation: level struct 0x0817E470 (Europe 0x082119B8), 50 x 80 tiles; its shaft scrolls BG0 with x 2, the arena's BG0 x about 0xD2. Kitties in the Castle's fourth level: 0x0817E4C4 (Europe 0x08211A0C), 180 x 220 tiles.
- **The camera** (USA; Europe 0x20 further on, 0x030015C0): an object at 0x030015A0: +0 its level's struct in ROM (+0x10 / +0x12 the level's size in tiles: Dog Army Camp 480 x 120), +0x18 / +0x1C x, y (the screen's top left, pixels << 8), set every frame by the setter at 0x080180D4 (Europe 0x080183E4): `str r1, [r0, #0x18]; str r2, [r0, #0x1c]; bx lr`.
- **Tom:** x, y at 0x03002918 / 0x0300291C (Europe 0x03002938), pixels << 8, y his feet.
- **The lives counter's head:** a 32 x 32 sprite at (2, 2), 1D mapping.

## Not covered yet

- **Later levels, bosses, the ending:** mapped as TJ-3 says, but only Dog Army Camp has been looked at; a level with another layout (a vertical one, BG1 used) may need its layers added.
- **A level paused within its first half second:** the copy is given a paused moment and may not walk; the map would be wrong until the next level. Not seen.
- **Europe's other languages:** only English tried.

## For the merge

Changelog line: "**Tom and Jerry in Infurnal Escape:** the game's logo on the second screen, and in a level its HUD and a map of the whole level, made from the game's own pictures, with Tom's head where he is."

Wiki section (`wiki/Supported-games.md`):

### Tom and Jerry in Infurnal Escape

In a level, the HUD moves to the second screen, over a map of the whole level at a quarter of its size, made from the game's own pictures by a hidden copy of the game in the first few seconds of the level (black meanwhile), with Tom's head from the lives counter where he is; in the Final Confrontation, over a still of its arena. Elsewhere, the game's TOM and JERRY logo. Works in the USA and European releases.
