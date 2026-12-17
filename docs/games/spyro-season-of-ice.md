# Spyro: Season of Ice (Spyro Advance in Japan)

| | |
|---|---|
| Releases | `ASYE` USA · `ASYP` Europe (English, French, German, Spanish, Italian; a language list at power-on) · `A4SJ` Japan (Spyro Advance). Not covered: B54E Crash & Spyro Superpack (USA, with Crash Bandicoot: The Huge Adventure), B8SE Spyro Superpack (USA, with Spyro 2: Season of Flame) and B5AP Crash & Spyro Super Pack Volume 1 (Europe, with Crash Bandicoot 2: N-Tranced), two-in-one carts not in the fixtures |
| Dumps | `ASYE` cartridge `2f2389d2` (tested) · `ASYP` cartridge `afd25827` (tested) · `A4SJ` cartridge `42dd5dd9` (tested) |
| Profile | `src/profiles.c`: the `ASYE` entry (`soi_compose`, `soi_book`); `ASYP` and `A4SJ` are variants of it (`soi_eur`, `soi_jpn`: their logos' timing and the mode byte's place) |
| Tests | `tests/regress/spyro-season-of-ice.json` (`tools/regress.py spyro-season-of-ice`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | new, on its branch (`game/spyro-season-of-ice`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list spyro-season-of-ice`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Spyro walks the Fairy Homes and their levels from above. The game's HUD is three pieces along the top of the screen: the gems (a green gem and the total), the lives (Spyro's head and a count) and the fairies (a fairy and the count). They come down for a few seconds when a place loads, when the pause closes and when something is picked up, and they're always on the pause screen (START). SELECT opens the Atlas, an open book listing each place's gems and fairies.

- **The HUD, always up, on its own screen (Philosophy 1 and 2).** The owner asked for the three pieces on the second screen, and never on the game screen in play (Dec 16, 2026): the player sees them without waiting for them to come down, and they no longer cover the top of the play area.
- **On the Atlas's page, turned, one under another (Philosophy 4; an exception, 6).** The owner asked for the Atlas's open book as the backdrop, turned left to right, with the three pieces stacked on it instead of in a row (Dec 16, 2026). The page and the pieces are the game's own, unchanged but for the turn and their places.
- **Taken from the pause screen (Philosophy 3).** The pause screen is where the game always draws all three, finished; they're taken from it on the hidden copy, so they're the game's own pieces with its current counts.
- **The title and menus, the logo (Philosophy 2).**

## Rules

**SOI-1. Logo.** The logo is the title's lettering (BG0), without the snow behind it or PRESS START. USA: taken at frame 1150. Europe: A at frame 1100 picks English on the language list, taken 400 frames later. Japan: taken at frame 1500, after Konami's logo (SPYRO ADVANCE's own lettering).

**SOI-2. The title and menus: the logo.** From power-on through the logos, the language list, the title, its menu (Continue Game, New Game, Options, Dragonfly X) and their screens, the second screen shows the logo, idle.

**SOI-3. In the world: the HUD on the Atlas's page.** In a Fairy Home or a level, playing, paused or in the Atlas, the second screen shows the Atlas's open book without its words, turned left to right (its spine's shading at the right, the corner of the page folded at the top left), and on it the three HUD pieces as the pause screen draws them, one under another, each centred on the page: the gems and their total at the top, Spyro's head and the lives in the middle, the fairy and its count at the bottom. It's taken on the hidden copy every second (the map refresh), so a count shows its new value within a second. Japan's SELECT opens a map of the land instead of a book, so there the three pieces are on black. *An exception (Philosophy, 6): the page turned, and the pieces in a column rather than a row.*

**SOI-4. The book's page.** The page is taken once, the first time a picture is made, and kept for the rest of the game: the hidden copy opens the Atlas from play (closing the pause first if the game is paused), then pauses for the pieces.

**SOI-5. The game screen.** In play, the three HUD pieces never show on the game screen: not as a place loads, not as the pause closes, not when a gem, a life or a fairy is picked up. The level's own counts that pop up in the middle of the screen as things are picked up (a level's gems out of its total, its fairies) stay. The pause screen and the Atlas are as the game draws them.

**SOI-6. Between places and in conversations.** While the hidden copy can't open the pause (the flight between a portal and the next place, a conversation, a fade, Spyro standing at a portal with its name up, where START does nothing), the last picture stays.

## Addresses

- `0x0200000A` (the same in the three releases): 0 in the world (paused, the Atlas and conversations too), 2 the title and its menus, 3 the flight between a portal and the next place.
- `0x030014D4` (Europe `0x030014E4`, Japan `0x03001508`, found with `romxref.py`): 4 playing, 12 pausing, 8 paused, 20 the Atlas opening, 22 the Atlas, 0 in a conversation (checked over 300 random moves in Spring Fairy Home: 4 throughout).
- The HUD's pieces are sprites, at fixed places once down; they slide in from above and back out up. The gem is 32x32 at x 5, row 13, its count 16x16 digits from x 28 or 30; Spyro's head 32x32 at x 93, row -1, the lives from x 127 or 129; the fairy 16x32 at x 181 (213 with a one-digit count: the count ends at the right edge), row 7, its digits after it to x 226; the digits at row 12. Their tiles and palettes change from screen to screen, so they're known by place and shape. The level's own counts are the same kinds of sprites lower down (from row 31), left alone.
- The pause screen: its words BG0, the snow BG1-BG3, the HUD's sprites; it opens through black (DISPCNT 0) and fades in with BLDY. The Atlas: a cover with its coin (BG1 or BG2 alone), then the page (BG1) with its words (BG0) fading in; DISPCNT ends at 0x1340 (USA, Europe).
- From the cheat file (USA): each place's gems from `0x03001420` (2 bytes a place), the fairies `0x03001498`, lives `0x03001494`, health `0x03001C90`. Not read by the profile.

## Not covered yet

- **The Sparx levels, the Dragonfly X game, the boss fights, the credits**: not reached. The Sparx levels have a HUD of their own (keys, health); what the hidden copy's pause shows there isn't known.
- **A level proper** (Dusty Trails and the like): the states are in the Fairy Homes; the HUD is expected to be the same.
- **Europe's other languages**: only English tried.
- **The two-in-one carts**: not in the fixtures.

## For the merge

**Changelog line** (New games):

- Spyro: Season of Ice (USA and Europe; Spyro Advance in Japan): your gems, lives and fairies always up on the second screen, stacked on the Atlas's page, and never covering the top of the game screen; the logo on the title and menus.

**Wiki** (`wiki/Supported-games.md`, table and section):

### Spyro: Season of Ice

In the Fairy Homes and levels, the second screen shows your gems, lives and fairies, one under another on the Atlas's open book (turned the other way round), kept up to date. They no longer come down over the top of the game screen when you pick things up or unpause. In the Japanese release they're on black, as its SELECT opens a map instead of a book. The title and menus show the game's logo.

Known limitations: the Sparx levels, Dragonfly X, the boss fights and the credits haven't been tested yet.
