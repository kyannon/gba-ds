# Spyro: Season of Ice (Spyro Advance in Japan)

| | |
|---|---|
| Releases | `ASYE` USA · `ASYP` Europe (English, French, German, Spanish, Italian; a language list at power-on) · `A4SJ` Japan (Spyro Advance). Not covered: B54E Crash & Spyro Superpack (USA, with Crash Bandicoot: The Huge Adventure), B8SE Spyro Superpack (USA, with Spyro 2: Season of Flame) and B5AP Crash & Spyro Super Pack Volume 1 (Europe, with Crash Bandicoot 2: N-Tranced), two-in-one carts not in the fixtures |
| Dumps | `ASYE` cartridge `2f2389d2` (tested) · `ASYP` cartridge `afd25827` (tested) · `A4SJ` cartridge `42dd5dd9` (tested) |
| Profile | `src/profiles.c`: the `ASYE` entry (`soi_live_view`, the map made by `soi_worker`); `ASYP` and `A4SJ` are variants of it (`soi_eur`, `soi_jpn`: their logos' timing and addresses; Japan's map is the game's own, `soi_jp_compose`) |
| Tests | `tests/regress/spyro-season-of-ice.json` (`tools/regress.py spyro-season-of-ice`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | new, on its branch (`game/spyro-season-of-ice`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list spyro-season-of-ice`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Spyro walks the Fairy Homes and their levels from above, an isometric world bigger than the screen. The game's HUD is three pieces along the top of the screen (the gems, the lives, the fairies) that come down for a few seconds when a place loads, when the pause closes and when something is picked up. SELECT opens the Atlas, an open book listing each place's gems and fairies; in the Japanese release (Spyro Advance) SELECT opens a map of the place instead.

- **The place's map, centred on Spyro (Philosophy 2; an exception, 6).** The owner asked for a map on the second screen, as Mega Man Battle Network's net and Baldur's Gate have, in place of the HUD on the Atlas's page that was there before (Dec 18, 2026). The places are big, with paths, raised floors and water between them, and the USA and European releases give no map. So GBA DS makes one from the game's own screens, as for Baldur's Gate, at a quarter of their size, with the head from the game's lives counter where Spyro is.
- **Japan: the game's own map (Philosophy 3, 4).** Spyro Advance draws a map of the place itself (SELECT), with an arrow where Spyro is: that screen is taken on the hidden copy as the game draws it.
- **The game screen untouched (Philosophy 2).** With the HUD no longer on the second screen, the game screen is as the game draws it, the HUD coming down as it always does.
- **The title and menus, the logo (Philosophy 2).**

## Rules

**SOI-1. Logo.** The logo is the title's lettering (BG0), without the snow behind it or PRESS START. USA: taken at frame 1150. Europe: A at frame 1100 picks English on the language list, taken 400 frames later. Japan: taken at frame 1500, after Konami's logo (SPYRO ADVANCE's own lettering).

**SOI-2. The title and menus: the logo.** From power-on through the logos, the language list, the title, its menu (Continue Game, New Game, Options, Dragonfly X) and their screens, the second screen shows the logo, idle.

**SOI-3.** *Retired Dec 18, 2026 (the place's map took its place, SOI-7): in the world, the three HUD pieces on the Atlas's open book, turned left to right, one under another.*

**SOI-4.** *Retired Dec 18, 2026: the Atlas's page taken once a game.*

**SOI-5.** *Retired Dec 18, 2026 (SOI-10): the HUD pieces left off the game screen in play.*

**SOI-6.** *Retired Dec 18, 2026 (SOI-7 says what shows between places and in conversations): the last picture kept while the pause couldn't be opened.*

**SOI-7. In the world: the place's map (USA, Europe).** In a Fairy Home or a level, playing, paused, in the Atlas or in a conversation, the second screen shows a map of the whole place: its ground, paths, cliffs, water, trees and buildings as the game draws them, at a quarter of their size. It's centred on Spyro and follows him as he walks, but stops at the place's edges: near an edge the map stays put rather than show what's beyond it. The game has no map, so GBA DS makes one from the game's own screens: a silent copy of the game, its camera moved over the whole place a screen at a time, draws each part as the game would if Spyro stood there, with the game's own tiles and colours. Only the background layers are kept: Spyro, Sparx, gems, enemies, characters, fairies and the HUD (all sprites) aren't on it. The map is whole as soon as it's made, parts Spyro hasn't reached yet too. It's made each time he arrives in a place, once the game has shown the place for half a second (playing, paused or in the Atlas: the copy closes the pause or the Atlas first); the logo until it's ready. It stays up in the pause, the Atlas and conversations. On the title and menus (SOI-2) and in the flight between a portal and the next place, the logo. *An exception (Philosophy, 6): a screen the game never draws, put together by GBA DS.*

**SOI-8. Spyro's head marks the spot.** Spyro's place on the map (SOI-7) is marked with the head from the lives counter at the top of the pause screen, at the game's own size (not a quarter): the whole 32x32 picture as the cartridge holds it, its top row too (the pause screen draws it a row above the screen's top), with its eye fully open. The eye blinks, so the copy watches it for two seconds with the pause open and takes the picture with the most of the eye showing. It's taken from the copy when the first map of a game is made (where START does nothing yet, as Spyro arrives in a place, the copy tries again a second later, up to four times, and else with the next place's map, the map shown without it meanwhile), so it's the game's own picture in its own colours. Its middle is where the game's camera centres on him. It doesn't animate or blink, and moves only with him. Nothing else is added: no names, no frame. (Until Dec 18, 2026's second map build: his walking sprite facing down, cut off at his chin; it looked odd on the device.) *An exception (Philosophy, 6): something on the second screen standing for Spyro, and a picture of the game's used for a purpose the game doesn't give it.*

**SOI-9. Japan: the game's own map.** In Spyro Advance, in a Fairy Home or a level, the second screen shows the map SELECT opens, as the game draws it (the place, its paths, the arrow where Spyro is), taken on the hidden copy every second (the map refresh), so the arrow follows him within a second. The copy closes the pause first if the game is paused. Where SELECT does nothing (a conversation, a fade, the flight between places), the last picture stays.

**SOI-10. The game screen.** The game screen is as the game draws it: the HUD comes down over the top of it as the game shows it (as a place loads, as the pause closes, as things are picked up).

## Addresses

- `0x0200000A` (the same in the three releases): 0 in the world (paused, the Atlas and conversations too), 2 the title and its menus, 3 the flight between a portal and the next place.
- `0x030014D4` (Europe `0x030014E4`, Japan `0x03001508`, found with `romxref.py`): 4 playing, 12 pausing, 8 paused, 20 the Atlas opening, 22 the Atlas, 0 in a conversation (checked over 300 random moves in Spring Fairy Home: 4 throughout).
- The HUD's pieces are sprites, at fixed places once down; they slide in from above and back out up. The gem is 32x32 at x 5, row 13, its count 16x16 digits from x 28 or 30; Spyro's head 32x32 at x 93, row -1, the lives from x 127 or 129; the fairy 16x32 at x 181 (213 with a one-digit count: the count ends at the right edge), row 7, its digits after it to x 226; the digits at row 12. Their tiles and palettes change from screen to screen, so they're known by place and shape. The level's own counts are the same kinds of sprites lower down (from row 31), left alone.
- The pause screen: its words BG0, the snow BG1-BG3, the HUD's sprites; it opens through black (DISPCNT 0) and fades in with BLDY. The Atlas: a cover with its coin (BG1 or BG2 alone), then the page (BG1) with its words (BG0) fading in; DISPCNT ends at 0x1340 (USA, Europe).
- **The camera (SOI-7):** a heap object, its address at `0x03001C14` (Europe `0x03001C24`, Japan `0x03001C64`): +0x14 / +0x18 its place (the screen's top left in the place, pixels << 10), +0x20 / +0x24 its target (where it centres on Spyro, less 120 and 80 pixels: so Spyro is at the target + 120, 80, not held within the edges), copied over its place each frame by the `stm` at `0x0801874C` (Europe `0x08018810`, Japan `0x08019B78`), then held within the place's edges; +0x34 / +0x36 the place's width and height in pixels (2400 x 1600 in every place tried). With that `stm` blanked (`mov r8, r8`), the place written moves the camera anywhere, the layers' tiles drawn in full even for a jump of a whole screen (`tools/scout/spyropan.c`).
- **The layers:** four structs of 0x44 bytes, their address at `*0x03000888 + 0x28` (Europe `*0x03000898 + 0x28`): +0x04 / +0x06 the layer's size in tiles (300 x 200; BG3's water 32 x 32), +0x0A a count that differs from place to place (the same through the pause and the Atlas); +0x10 / +0x14 its scroll, set from the camera by `0x080069D0`. The place is known by BG0-BG2's sizes and counts and the place's size.
- **The lives counter's head (SOI-8):** on the pause screen a 32x32 sprite at x 93, row -1 (tile 0, palette 12 in the USA save), 1D mapping; its eye blinks by its tiles changing (six pictures in two seconds, the open eye up about two thirds of the time); the eye's cream is palette entry 11, 0x5BDF.
- **Japan's map (SOI-9):** SELECT from play: the mode goes to 20, then 22 with the map up, as the Atlas does in the other releases, the whole place in one screen with an arrow (a sprite) where Spyro is.
- From the cheat file (USA): each place's gems from `0x03001420` (2 bytes a place), the fairies `0x03001498`, lives `0x03001494`, health `0x03001C90`. Not read by the profile.

## Not covered yet

- **The Sparx levels, the Dragonfly X game, the boss fights, the credits**: not reached. The Sparx levels have a HUD of their own (keys, health); what the hidden copy's pause shows there isn't known.
- **A level proper** (Dusty Trails and the like): the states are in the Fairy Homes; a level's map is expected to be made the same way.
- **The map while Spyro is hurt:** the copy's camera moves for under a second of the game's time; an enemy hurting or a fall killing Spyro in that time would leave the place without a map (the logo) until he arrives somewhere else.
- **Europe's other languages**: only English tried.
- **The two-in-one carts**: not in the fixtures.

## For the merge

**Changelog line** (New games):

- Spyro: Season of Ice (USA and Europe; Spyro Advance in Japan): a map of the whole place on the second screen, centred on Spyro with the lives counter's head where he is (in Japan, the game's own map from SELECT); the logo on the title and menus.

**Wiki** (`wiki/Supported-games.md`, table and section):

### Spyro: Season of Ice

In the Fairy Homes and levels, the second screen shows a map of the whole place, at a quarter of its size, following Spyro, with the head from the lives counter marking where he is. The game has no map, so GBA DS makes one from the game's own pictures as you arrive (the logo for a moment meanwhile); it shows the ground, paths and buildings, not gems, enemies or characters. In the Japanese release (Spyro Advance), it's the map the game itself shows on SELECT. The title and menus show the game's logo.

Known limitations: the Sparx levels, Dragonfly X, the boss fights and the credits haven't been tested yet.
