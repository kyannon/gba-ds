# Spyro 2: Season of Flame

| | |
|---|---|
| Releases | `A2SE` USA · `A2SP` Europe (English, French, German, Spanish, Italian; a language list at power-on). Not covered: B8SE Spyro Superpack (USA, with Spyro: Season of Ice) and B52P Crash & Spyro Super Pack Volume 2 (Europe), two-in-one carts not in the fixtures |
| Dumps | `A2SE` cartridge `37e120e7` (tested) · `A2SP` cartridge `104b4caa` (tested) |
| Profile | `src/profiles.c`: the `A2SE` entry (`s2_compose`); `A2SP` is a variant of it (`s2_eur`: its logo's timing and the scene byte's place) |
| Tests | `tests/regress/spyro-2-season-of-flame.json` (`tools/regress.py spyro-2-season-of-flame`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | new, on its branch (`game/spyro-2-season-of-flame`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list spyro-2-season-of-flame`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Spyro walks the Dragon Realms from above. The HUD is three pieces along the top: the gems (a green gem and the total), the lives (Spyro's head and a count) and the fireflies (a firefly and the count). They come down for a few seconds when a place loads, when the pause closes and when something is picked up, and they're always on the pause screen (START), which has them over a lava backdrop with its choices in the middle, Sparx beside them, the breath's snowflake (or flame) at the left and Sparx's health at the bottom.

- **The HUD, always up, on its own screen (Philosophy 1 and 2).** The owner asked for the three pieces on the second screen and never on the game screen in play (Dec 16, 2026).
- **The pause screen, still, as its backdrop (Philosophy 4).** The owner asked for a still of the pause screen behind them, without its usual choices (Dec 16, 2026). It's the game's own screen with the HUD already where it belongs; only the choices and Sparx beside them (what's acted on) are left out.
- **The title and menus, the logo (Philosophy 2).**

## Rules

**S2-1. Logo.** The logo is the title's lettering (BG0), without the lava behind it or PRESS START. USA: taken at frame 1300. Europe: A at frame 1000 picks English on the language list, taken 400 frames later.

**S2-2. The title, menus and the story: the logo.** From power-on through the logos, the language list, the title, its menus and the opening story, the second screen shows the logo, idle.

**S2-3. In the world: the pause screen, still.** In the world, playing or paused, the second screen shows the game's pause screen as it is once open and settled: the lava backdrop, the gems, lives and fireflies along the top, the breath's snowflake (or flame) at the left and Sparx's health at the bottom, without the choices (Continue, Atlas, Save Game, Options, Exit Level, Quit Game) and without Sparx beside them, wherever he flies. It's taken on the hidden copy every second (the map refresh), so a count shows its new value within a second; the backdrop is a still of its own moment.

**S2-4. The game screen.** In play, the three HUD pieces never show on the game screen: not as a place loads, not as the pause closes, not when a gem, a life or a firefly is picked up, at any point as its piece comes in, bounces and goes back. The pause screen is as the game draws it.

**S2-5. Conversations and fades.** While the hidden copy can't open the pause (a conversation, a fade), the last picture stays; at the very start, before any, the logo.

## Addresses

- `0x03001156` (Europe `0x03001166`): 0 in the world (conversations too), 2 paused, 3 the title, its menus and the story.
- The HUD's pieces are sprites at fixed places once down (they slide in from above, bounce, and slide back out up; the gem comes in from the top left corner, x -14 to 2): the gem 32x32 at x 2, row 5, its count's 16x16 digits from x 33, row 12; Spyro's head 32x32 at x 96, row 0, the lives from x 128; the firefly 32x32 at x 192, row 2, with a one-digit count (further left with more: the count ends at the right edge). Known by place and shape (their tiles change).
- The pause screen: the choices BG0, the lava BG1-BG3; Sparx beside the choices is its first sprites (tiles 0-14, palette 4, pieces of several shapes); it opens through black (DISPCNT 0) and fades in with BLDY, the counts bouncing into place over about 40 frames.
- From the cheat file (USA): gems `0x03001C58`, lives `0x03001C5E`, health `0x030043C4`, each place's gems from `0x03001650`. Not read by the profile.

## Not covered yet

- **The Sparx levels, the Agent-style minigames, the boss fights, the credits**: not reached.
- **A level proper and a later save**: the states are from a new game's first area (no save was in the fixtures).
- **Europe's other languages**: only English tried.
- **The two-in-one carts**: not in the fixtures.

## For the merge

**Changelog line** (New games):

- Spyro 2: Season of Flame (USA and Europe): your gems, lives and fireflies always up on the second screen, on a still of the pause screen without its choices, and never covering the top of the game screen; the logo on the title and menus.

**Wiki** (`wiki/Supported-games.md`, table and section):

### Spyro 2: Season of Flame

In the Dragon Realms, the second screen shows the game's pause screen, still, without its menu: your gems, lives and fireflies along the top, with your breath and Sparx, kept up to date. They no longer come down over the top of the game screen when you pick things up or unpause. The title, the menus and the story show the game's logo.

Known limitations: the Sparx levels, the boss fights and the credits haven't been tested yet.
