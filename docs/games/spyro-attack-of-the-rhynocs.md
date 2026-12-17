# Spyro: Attack of the Rhynocs

| | |
|---|---|
| Releases | `AOWE` USA · `AOWP` Europe, as Spyro Adventure (English, French, German, Spanish, Italian, Dutch; a language list at power-on) |
| Dumps | `AOWE` cartridge `13f10a1e` (tested) · `AOWP` cartridge `1f62d660` (tested) |
| Profile | `src/profiles.c`: the `AOWE` entry (`ar_compose`); `AOWP` is a variant of it (`ar_eur`: its logo's timing) |
| Tests | `tests/regress/spyro-attack-of-the-rhynocs.json` (`tools/regress.py spyro-attack-of-the-rhynocs`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | new, on its branch (`game/spyro-attack-of-the-rhynocs`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list spyro-attack-of-the-rhynocs`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Spyro walks the Realms from above. The pause screen (START) is an open book: its choices on the page, and in its corners the gems with their count (top left), Sparx (top right) and the breath Spyro has (bottom left). The same pieces show in play, over the corners of the game screen.

- **The corner pieces, always up, on their own screen (Philosophy 1 and 2).** The owner asked for the HUD and the pause screen's corner pieces on the second screen, on the pause screen's book (Dec 16, 2026).
- **In the middle of the page, one under another (an exception).** The owner asked for them in the middle of the book rather than in its corners (Dec 16, 2026): the pieces are the game's own, only moved; listed in the Philosophy's exceptions.
- **The book without its choices.** The choices are what the pause acts on; they stay on the game screen's own pause.
- **The title, menus, the story and a place opening: the logo (Philosophy 2).**

## Rules

**AR-1. Logo.** The logo is the title's scroll and lettering (BG0), without the water behind it or PRESS START. USA: taken at frame 1000. Europe: A at frame 1000 picks English on the language list, taken 400 frames later.

**AR-2. The title, menus, the story, a place opening: the logo.** From power-on through the logos, the language list, the title, its menus, the story and the moment a place opens (its name, the fade in), the second screen shows the logo, idle.

**AR-3. In the world: the book, with the corner pieces in its middle.** In the world, playing or paused, the second screen shows the pause screen's book, without its choices, with the gems and their count, then Sparx, then the breath one under another in the middle of the page, right of the green spine. It's taken on the hidden copy every second (the map refresh), once the pause is lit and its pieces have slid into place, so a count shows its new value within a second.

**AR-4. The game screen.** In play, the corner pieces (the gems and their count, Sparx, the breath) never show on the game screen, also as they slide in and out of their corners (the new breath coming up as SELECT changes it). The pause screen is as the game draws it.

**AR-5. Fades, portals, conversations and a changing breath.** While the hidden copy can't open the pause, the pause it opens isn't lit, or one of its pieces isn't in place (a portal, a conversation, a fade, the moment after a place opens, the breath changing with SELECT), the last picture stays, so the old breath shows until the new one is in place; at the very start, before any, the logo.

## Addresses

- `0x0300477C` (both releases): 3 playing, 4 paused, 0 the title, its menus, the story and a place as it opens.
- The pause screen: the book BG1, its choices BG0; it opens through black (DISPCNT 0) and its corner pieces slide in from the corners over a few frames. The pieces are sprites in the last tiles (960-1023): the gem 32x32 at x 3, row 4, its count's 16x16 digits from x 33, row 12; Sparx 32x32 at x 214, row 5; the breath 32x32 at x 3, row 124. In play the pieces slide in and out of those corners in other tiles and shapes (the breath 32x32 from tile 944, coming up from below as SELECT changes it; the gem 32x16 and 8x8 from 1008), all at priority 0, Spyro's own sprites in the same tiles at priority 1.
- The book's page is brown (0x946B08) in its middle when lit.

## Not covered yet

- **The Sparx levels, the minigames, the boss fights, the credits**: not reached.
- **Europe's other languages**: only English tried.
- **Places past the first hub**: the states are from the battery saves' Professor's lab and its first area.

## For the merge

**Changelog line** (New games):

- Spyro: Attack of the Rhynocs (USA) and Spyro Adventure (Europe): your gems, Sparx and breath always up on the second screen, in the middle of the pause screen's book, and never covering the corners of the game screen; the logo on the title and menus.

**Wiki** (`wiki/Supported-games.md`, table and section):

### Spyro: Attack of the Rhynocs

In the world, the second screen shows the pause screen's book without its menu, with your gems, Sparx and breath one under another in the middle of the page, kept up to date. They no longer cover the corners of the game screen. The title, the menus, the story and a place as it opens show the game's logo.

Known limitations: the Sparx levels, the boss fights and the credits haven't been tested yet.
