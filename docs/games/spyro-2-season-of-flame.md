# Spyro 2: Season of Flame

| | |
|---|---|
| Releases | `A2SE` USA · `A2SP` Europe (English, French, German, Spanish, Italian; a language list at power-on). Not covered: B8SE Spyro Superpack (USA, with Spyro: Season of Ice) and B52P Crash & Spyro Super Pack Volume 2 (Europe), two-in-one carts not in the fixtures |
| Dumps | `A2SE` cartridge `37e120e7` (tested) · `A2SP` cartridge `104b4caa` (tested) |
| Profile | `src/profiles.c`: the `A2SE` entry (`s2_live_view`, the map made by `s2_worker`); `A2SP` is a variant of it (`s2_eur`: its logo's timing; the addresses by release in the code) |
| Tests | `tests/regress/spyro-2-season-of-flame.json` (`tools/regress.py spyro-2-season-of-flame`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | new, on its branch (`game/spyro-2-season-of-flame`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list spyro-2-season-of-flame`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Spyro walks the Dragon Realms from above, isometric areas bigger than the screen. The HUD is three pieces along the top: the gems (a green gem and the total), the lives (Spyro's head and a count) and the fireflies (a firefly and the count). They come down for a few seconds when a place loads, when the pause closes and when something is picked up, and they're always on the pause screen (START), which has them over a lava backdrop with its choices in the middle.

- **The area's map, centred on Spyro (Philosophy 2; an exception, 6).** The owner asked for a map on the second screen for the Spyro games, as Season of Ice got, in place of the HUD on the pause screen that was there before, at a quarter of the size, with Spyro's head from the game's own lives counter as the marker (Dec 18-19, 2026). The game has no map, so GBA DS makes one from the game's own screens, as for Season of Ice and Baldur's Gate.
- **The game screen untouched (Philosophy 2).** With the HUD no longer on the second screen, the game screen is as the game draws it.
- **The title and menus, the logo (Philosophy 2).**

## Rules

**S2-1. Logo.** The logo is the title's lettering (BG0), without the lava behind it or PRESS START. USA: taken at frame 1300. Europe: A at frame 1000 picks English on the language list, taken 400 frames later.

**S2-2. The title, menus and the story: the logo.** From power-on through the logos, the language list, the title, its menus and the opening story, the second screen shows the logo, idle.

**S2-3.** *Retired Dec 19, 2026 (the area's map took its place, S2-6): in the world, the pause screen, still, without its choices.*

**S2-4.** *Retired Dec 19, 2026 (S2-8): the HUD pieces left off the game screen in play.*

**S2-5.** *Retired Dec 19, 2026 (S2-6 says what shows in conversations): the last picture kept while the pause couldn't be opened.*

**S2-6. In the world: the area's map.** In an area of the Dragon Realms, playing, paused or in a conversation, the second screen shows a map of the whole area: its ground, paths, cliffs, water, fences, trees and buildings as the game draws them, at a quarter of their size. It's centred on Spyro and follows him as he walks, but stops at the area's edges. The game has no map, so GBA DS makes one from the game's own screens: a silent copy of the game, its camera moved over the whole area (8 pixels at a time, the most the game draws as it scrolls, many times a frame), draws each part as the game would, with the game's own tiles and colours. Only the background layers are kept: Spyro, Sparx, gems, enemies, characters and the HUD (all sprites) aren't on it. It's made in every area of the world (the game marks some areas differently from the first one: a map for those too, since Dec 19, 2026), each time he arrives in one, once the game has shown the area for half a second in play (paused: the copy picks Continue first); the logo until it's ready. It stays up in the pause and in conversations (through a portal, the logo: S2-9). In a conversation as an area opens (its box takes the bottom of the screen), no map is made until it's over (tried again every 5 seconds): the logo meanwhile. On the title, the menus and the story (S2-2), the logo. *An exception (Philosophy, 6): a screen the game never draws, put together by GBA DS.*

**S2-7. Spyro's head marks the spot.** Spyro's place on the map (S2-6) is marked with the head from the lives counter at the top of the pause screen, at the game's own size (not a quarter): the whole 32x32 picture as the cartridge holds it, its top rows too (the pause screen draws it three rows above the screen's top), with its eye fully open (the copy watches it for two seconds with the pause open and takes the picture with the most of the eye showing). It's taken from the copy when the first map of a game is made (where START does nothing, in a conversation, the copy tries again a second later, up to four times, and else with the next area's map, the map shown without it meanwhile). Its middle is at Spyro's feet; where he stands past the last row the camera shows (the ground goes on a little), it sits at the map's edge. It doesn't animate or blink, and moves only with him. *An exception (Philosophy, 6): something on the second screen standing for Spyro, and a picture of the game's used for a purpose the game doesn't give it.*

**S2-8. The game screen.** The game screen is as the game draws it: the HUD comes down over the top of it as the game shows it (as an area loads, as the pause closes, as things are picked up).

**S2-9. Through a portal: the logo.** From the moment Spyro steps into a portal (the screen closing in a diamond) through the flight that follows (Spyro flying, "Saving game", the treasure count) until the next area's map is ready, the second screen shows the logo: the last area's map goes as the screen starts to close, and the next one comes up as soon as it's made (S2-6). Standing at a portal with its name showing (a box at the bottom) still counts as a conversation: the map stays (S2-6). *The owner's request, Dec 19, 2026.*

## Addresses

- `0x03001156` (Europe `0x03001166`): 0 or 1 in the world (0 in the first area, 1 in the fenced sandy area of the owner's report of Dec 19, 2026; conversations too), 2 paused, 3 the title, its menus and the story. Through a portal: DISPCNT 0x6360 (the closing diamond, a window over BG0 and BG1) with the scene byte at 0 or 1, then 0x1740 (the flight; BG3 off, which the pause, 0x1F40, never has) with it at 2, then 3 for a moment (S2-9). A conversation: DISPCNT 0x4360 (BG0, BG1 and a window; its box at the bottom drawn with the layers set otherwise there); play: 0x1F40.
- **The world (S2-6):** its address at `0x030026B8` (Europe `0x030026C8`), G. G+0: the camera (`0x03004BDC` in both releases' states): +0 its layers' list (each +0 the next, +0x08 the level data's ROM pointer: the area's key with its size), +0x18 / +0x1C its place (<< 8), +0x20 / +0x24 the area's size in pixels (2432 x 1600 for the first area), the camera stopping 241 and 161 short. Spyro: `*(G+0x107C)` +0 / +4 / +8 his place (a, b, height); x = 2 (a - b) + `*(G+0x10A0)`, y = a + b - height + `*(G+0x10A4)` (<< 8), his feet, where the camera follows.
- **Moving the camera:** `0x08004770` (Europe `0x080047A0`; camera, dx, dy, << 8) moves it and its layers; each layer draws one column or row of tiles as it crosses one (into VRAM at once), so a step over 8 pixels leaves stripes. The follow `0x0804EE10` (Europe `0x0804EFAC`) calls it from `0x0804EF24` (Europe `0x0804F0C0`) when Spyro is more than 63 from the middle (`ble` at `0x0804EECE`, Europe `0x0804F06A`). On the copy: that call replaced (from `0x0804EF1C`, Europe `0x0804F0B8`) by a call to 44 bytes put at `0x0203FF00` (EWRAM's top, unused in play) that call the mover as often as asked with the step asked (`0x0203FFF0`: dx, dy, times); the 63 test blanked, and both put back once the map's made (the ROM isn't in a state: left patched, the next area's moment loaded on the same copy ran the patched call before its routine was in place, and the camera never moved: a map of only the screen Spyro arrived on, the owner's reports of Dec 19, 2026). Up to 30 calls a frame: the first area in about 230 frames and 110 screens, 0.4-0.8 s here (`tools/scout/s2pan.c`).
- **The pause:** START opens it (A on Continue closes it; START there does nothing). The lives counter's head: a 32x32 sprite at x 96, row -3, palette 0; its eye blinks by its tiles changing; the eye's cream 0x5BDF as Season of Ice's.
- The HUD's pieces are sprites at fixed places once down (they slide in from above, bounce, and slide back out up; the gem comes in from the top left corner, x -14 to 2): the gem 32x32 at x 2, row 5, its count's 16x16 digits from x 33, row 12; Spyro's head 32x32 at x 96, row 0, the lives from x 128; the firefly 32x32 at x 192, row 2, with a one-digit count (further left with more: the count ends at the right edge). Known by place and shape (their tiles change).
- The pause screen: the choices BG0, the lava BG1-BG3; Sparx beside the choices is its first sprites (tiles 0-14, palette 4, pieces of several shapes); it opens through black (DISPCNT 0) and fades in with BLDY, the counts bouncing into place over about 40 frames.
- From the cheat file (USA): gems `0x03001C58`, lives `0x03001C5E`, health `0x030043C4`, each place's gems from `0x03001650`. Not read by the profile.

## Not covered yet

- **The Sparx levels, the Agent-style minigames, the boss fights, the credits**: not reached.
- **A level proper and a later save**: the states are from a new game's first area (no save was in the fixtures); other areas are expected to map the same way.
- **The map while Spyro is hurt:** the copy's camera moves for under a second of the game's time; a hit on Spyro in that time would only show in the copy.
- **Europe's other languages**: only English tried.
- **The two-in-one carts**: not in the fixtures.

## For the merge

**Changelog line** (New games):

- Spyro 2: Season of Flame (USA and Europe): in the Dragon Realms, a map of the whole area on the second screen, a quarter of its size, following Spyro, with the head from the game's lives counter where he is; the logo on the title and menus.

**Wiki** (`wiki/Supported-games.md`, table and section):

### Spyro 2: Season of Flame

In the Dragon Realms, the second screen shows a map of the whole area, at a quarter of its size, following Spyro, with the head from the lives counter marking where he is. The game has no map, so GBA DS makes one from the game's own pictures as you arrive (the logo for a moment meanwhile; in a conversation as an area opens, until it's over); it shows the ground, paths and buildings, not gems, enemies or characters. Going through a portal, the logo shows from the moment the screen closes through the flight and the treasure count, until the next area's map is ready. The title, the menus and the story show the game's logo.

Known limitations: the Sparx levels, the boss fights and the credits haven't been tested yet.
