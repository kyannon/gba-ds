# Spyro: Attack of the Rhynocs

| | |
|---|---|
| Releases | `AOWE` USA · `AOWP` Europe, as Spyro Adventure (English, French, German, Spanish, Italian, Dutch; a language list at power-on) |
| Dumps | `AOWE` cartridge `13f10a1e` (tested) · `AOWP` cartridge `1f62d660` (tested) |
| Profile | `src/profiles.c`: the `AOWE` entry (`isoAR`, `ar_live_view`: Digital Eclipse's engine's map code, shared with Spyro 2: Season of Flame); `AOWP` is a variant of it (`ar_eur`: its logo's timing) |
| Tests | `tests/regress/spyro-attack-of-the-rhynocs.json` (`tools/regress.py spyro-attack-of-the-rhynocs`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | new, on its branch (`game/spyro-attack-of-the-rhynocs`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list spyro-attack-of-the-rhynocs`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Spyro walks the Realms from above, one place at a time, and the game has no map. The pause screen (START) is an open book with Sparx's portrait in its top right corner and the breath Spyro has selected (fire, ice, lightning; SELECT changes it) at its bottom left.

- **A map of the place (an exception).** The owner asked for a map on the second screen, as Mega Man Battle Network's and Baldur's Gate's, in place of the pause screen's corner pieces (Dec 19, 2026): the place's whole ground at a quarter of its size, made from the game's own screens. Listed in the Philosophy's exceptions.
- **The breath selected marks Spyro (an exception).** This game has no lives counter with Spyro's head (Season of Flame's marker). Sparx's portrait marked him at first; the owner asked (Dec 19, 2026) for the breath he has selected instead, as the pause screen shows it, changing as SELECT changes it.
- **The game screen as the game draws it (Philosophy 2).** With the corner pieces no longer on the second screen, they stay where the game puts them.
- **The title, menus, the story and a place opening: the logo (Philosophy 2).**

## Rules

**AR-1. Logo.** The logo is the title's scroll and lettering (BG0), without the water behind it or PRESS START, nor the water's light blue along the scroll's edges (left out since Dec 19, 2026, the owner's request: teal to pale cyan pixels reached from outside the scroll). USA: taken at frame 1000. Europe: A at frame 1000 picks English on the language list, taken 400 frames later.

**AR-2. The title, menus, the story, a place opening: the logo.** From power-on through the logos, the language list, the title, its menus, the story and the moment a place opens (its name, the fade in), the second screen shows the logo, idle.

**AR-3.** *Retired Dec 19, 2026 (the place's map took its place, AR-6): in the world, the pause screen's book with the corner pieces in its middle.*

**AR-4.** *Retired Dec 19, 2026 (AR-8): the corner pieces left off the game screen in play.*

**AR-5.** *Retired Dec 19, 2026 (AR-6 says what shows meanwhile): the last book kept while the pause couldn't be opened.*

**AR-6. In the world: the place's map.** In a place of the Realms, playing or paused, the second screen shows a map of the whole place: its floors, walls, pipes, water and machines as the game draws them, at a quarter of their size, centred on Spyro and following him, stopping at the place's edges (the Professor's lab fits whole). GBA DS makes it as for Season of Flame (S2-6): a silent copy of the game, its camera moved over the whole place 8 pixels at a time, many times a frame, draws each part with the game's own tiles and colours; only the background layers are kept (no Spyro, Sparx, gems, enemies or characters). It's made each time he arrives in a place, once the game has shown it for half a second in play (a state loaded paused: the copy picks Continue first, and the map is made once, not again as the pause closes); the logo until it's ready. It stays up in the pause. A try spoilt by a conversation box as a place opens is made again 5 seconds later (the logo meanwhile). On the title, the menus, the story and as a place opens (AR-2), the logo. *An exception (Philosophy, 6): a screen the game never draws, put together by GBA DS.*

**AR-7. The breath selected marks the spot.** Spyro's place on the map (AR-6) is marked with the icon of the breath he has selected (fire, ice or lightning), as the bottom left corner of the pause screen shows it, at the game's own size (not a quarter); a flame at its fullest (the copy watches the icon for two seconds with the pause open and takes the picture with the most drawn). When SELECT changes the breath, the marker changes to the new one's: taken from the copy a quarter of a second after the change, the first time each breath is chosen (the last marker meanwhile, so about a second on the device the first time, at once after that). Its middle is at Spyro's feet, kept on the map's screen at its edges. It doesn't animate and moves only with him. *Sparx's portrait until Dec 19, 2026. An exception (Philosophy, 6): something on the second screen standing for Spyro, and a picture of the game's used for a purpose the game doesn't give it.*

**AR-8. The game screen.** The game screen is as the game draws it: the gems, Sparx and the breath slide in and out of its corners as the game shows them, the breath's icon too when SELECT changes it.

## Addresses

- `0x0300477C` (both releases): 3 playing, 4 paused, 0 the title, its menus, the story and a place as it opens.
- **The world (AR-6):** its address at `0x0300310C` (both releases), G. G+0: the camera (+0 its layers' list, each +0x08 the level data's ROM pointer, the place's key with its size; +0x20 / +0x24 its place, << 8; +0x28 / +0x2C the place's size in pixels, 960 x 640 for the lab; the camera stopping a screen short). Spyro: `*(G+0x1078)` +0 / +4 / +8 (a, b, height); x = 2 (a - b) + `*(G+0x10A8)`, y = a + b - height + `*(G+0x10AC)` (<< 8).
- **Moving the camera:** `0x0800A1CC` (Europe `0x0800A22C`; camera, dx, dy), at most 8 pixels a call, called once a frame from `0x0800A61E` (Europe `0x0800A67E`) with the camera in r5, when it's to move (`beq` at `0x0800A60E`, Europe `0x0800A66E`). On the copy: from `0x0800A610` (Europe `0x0800A670`) a call to the trampoline at `0x0203FF00` (as Season of Flame's), the test blanked; both put back once each map is made (left patched, the next place's map was only the screen Spyro arrived on: the owner's report of Dec 19, 2026).
- **The pause:** START opens it, A on Continue closes it. The breath's icon: a 32x32 sprite at x 3, row 124 (the flame animated). The breath selected: `0x0300291F` (1 fire, 2 ice, 4 lightning; Europe: 1 fire, 3 lightning, from the owner's bug report of Dec 19, 2026, ice untried; the same address, its values differing).
- The pause screen: the book BG1, its choices BG0; the corner pieces are sprites in the last tiles (960-1023): the gem 32x32 at x 3, row 4, its count's digits from x 33, row 12; Sparx; the breath 32x32 at x 3, row 124.

## Not covered yet

- **The Sparx levels, the minigames, the boss fights, the credits**: not reached.
- **Europe's other languages**: only English tried.
- **Places past the first hub**: the states are from the battery saves' Professor's lab and its first area; bigger places' maps (made in more screens, so longer on the device) are untried.
- **Conversations**: untried here; the code is Season of Flame's, which keeps the map through them.

## For the merge

**Changelog line** (New games):

- Spyro: Attack of the Rhynocs (USA) and Spyro Adventure (Europe): a map of the place you're in on the second screen, made from the game's own pictures, with the icon of the breath Spyro has selected marking where he is; the logo on the title and menus.

**Wiki** (`wiki/Supported-games.md`, table and section):

### Spyro: Attack of the Rhynocs

In the world, the second screen shows a map of the whole place you're in, at a quarter of its size, made from the game's own pictures by a hidden copy of the game, with the icon of the breath he has selected (as the pause screen shows it, changing when you press SELECT) marking where Spyro is. It follows him and stays up while paused. It's made each time you arrive in a place (the logo for a moment meanwhile). The title, the menus, the story and a place as it opens show the game's logo.

Known limitations: the Sparx levels, the boss fights and the credits haven't been tested yet. Characters, enemies and items aren't on the map.
