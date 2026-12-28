# Game & Watch Gallery 4

| | |
|---|---|
| Releases | `AQWE` USA · `AQWP` Europe, Game & Watch Gallery Advance |
| Dumps | `AQWE` cartridge `7e90cea2` (tested), Virtual Console `0a517352` · `AQWP` cartridge `85c837af` (tested), Virtual Console `f1098a5f` |
| Profile | `src/profiles.c`: the `AQWE` entry (`gwg_live_view`: the name and the pattern; `gwg_pick`: how each game lays out its counters), `AQWP` a variant (`gwg_eur`) |
| Tests | `tests/regress/game-and-watch-gallery-4.json` (`tools/regress.py game-and-watch-gallery-4`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | in v1.9.7 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list game-and-watch-gallery-4`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Eleven games, each in a Modern version (Mario and his friends, in colour) and a Classic one (the LCD handheld it was made from). In a Modern game the score and the misses are the only information on the screen, on a layer of their own along the top, so they can move over and the game fills the space they leave. In a Classic game the score is part of the LCD picture, so it stays there.

What ties the two together is the game's name. Game Select shows it on a sign with a gold frame, over a pattern of mushrooms, stars and question blocks. The second screen is made from those two pieces, so it looks like one more screen of the game (Philosophy 4, GEN-29). The owner confirmed the pattern on the device (Dec 28, 2026).

## Rules

**GWG-1. Logo.** The logo is the title's lettering and ribbon: GAME & WATCH GALLERY 4 (USA), GAME & WATCH GALLERY ADVANCE (Europe). It leaves out the crowd round it, the sky and PRESS A BUTTON OR START.

**GWG-2. In a Modern game: the name, the score and the misses.** The second screen shows the game's name as Game Select shows it, twice its size, at the top. The score is under it, and the misses under that, both twice their size. Behind them is Game Select's pattern, dimmed and still: pink for the games on its right-hand list, blue for those on its left-hand one. The score and the misses are the game's own, moved off the game screen, so they change as the game changes them. Everything you act on stays on the game screen. In each game:

- **Chef, Mario Bros., Octopus, Fire Attack, Fire, Rain Shower, Mario's Cement Factory, Donkey Kong Jr.:** the score, and Miss with a face for each one.
- **Donkey Kong:** the score, and the Marios you have left.
- **Donkey Kong 3:** the score alone. The two spray gauges stay on the game screen, as you play by them.
- **Boxing:** no score: both boxers' hearts and faces move over, at their own size (they are as wide as the screen).
- **Staying on the game screen:** the small picture in a corner that says how hard the game is, Rain Shower's gauge, the flames in Fire.

**GWG-3. In a Classic game: the name.** The second screen shows the game's name, twice its size, in the middle of the same pattern. The LCD picture on the game screen is untouched.

**GWG-4. Everywhere else: the logo.** The title, Game Select, the card where you choose Modern or Classic, the rules pages, the Gallery Corner and the older games played from it (they have no sign on Game Select) show the logo, idle.

**GWG-5. The start and end of a game.** A game opens through mushrooms (or other shapes) that grow until they fill the screen. The logo stays until the screen is whole; the name and the counters then come up together. Until then the counters are on the game screen. When the player leaves a game, the logo is back at once.

**GWG-6. Paused, and GAME OVER.** The box stays on the game screen. The second screen keeps the name, the score and the misses.

**GWG-7. Every release.** Europe follows the same rules as the USA release.

## Addresses

Both releases have the same RAM.

- **The scene:** a byte at 0x03001314. Modern / Classic: Fire 04 / 03, Octopus 05 / 06, Rain Shower 0C / 0B, Chef 0E / 0D, Donkey Kong 10 / 0F, Mario Bros. 12 / 11, Donkey Kong Jr. 14 / 13, Boxing 16 / 15, Fire Attack 18 / 17, Mario's Cement Factory 1A / 19, Donkey Kong 3 1D / 1B. Game Select 07, the title 08, a game's card 09, a rules page 0A, the Gallery Corner 2A. It changes as the card starts to fade, before the game is set up.
- **The game is up:** DISPCNT & 0x6000 = 0x6000 (windows 0 and 1), paused and at GAME OVER too; while the game opens only the sprite window is on (0x9F00).
- **The counters:** BG0, but Mario Bros.: BG2, whose windows start at row 17. The pause and GAME OVER boxes are on BG0, rows 48 to 87. Score: rows 0 to 15, its last digit at x 47, 55, 79 or 159 by game; Donkey Kong 3's at rows 14 to 23, x 135. Misses: rows 0 to 15 from x 164; Fire and Fire Attack use two rows; Donkey Kong Jr.'s are at rows 144 to 159. Boxing's hearts: the band on BG0, rows 8 to 31, the full hearts sprites (palette 4, priority 0).
- **The game chosen:** 0x030014A0 (0 Fire, 1 Octopus, 4 Rain Shower, 5 Chef, 6 Donkey Kong, 7 Mario's Cement Factory, 8 Boxing, 9 Donkey Kong Jr., 0A Mario Bros., 0B Fire Attack, 0C Donkey Kong 3); not used.
- **Game Select's pictures, in the cartridge** (compressed, LZ77; the same place in both releases unless noted): the list's sprites 0x082CFCD8 and their colours 0x082D58AC; the pattern's tiles 0x082D3FDC, map 0x082D56D0, colours 0x082D59A8 (pink) and 0x082D5A90 (blue). Each name's tiles and colours: `gwgGames` in the profile (Europe's 4 bytes lower); Fire's are among the list's own.
- **Chef's score:** 0x0203A3A4 (a halfword), used to make the long score's state.

## Not covered yet

- **Link play** (Boxing's and Donkey Kong 3's two-player games): needs a second GBA.
- **The games played from the Gallery Corner:** the logo (GWG-4), not looked at one by one.
- **Scores of four figures:** tried in Chef only.
- **Virtual Console dumps** (USA, Europe, and Japan's Game Boy Gallery 4, `AQWJ`, which has no cartridge): not in the fixtures. The USA's and Europe's are expected to be the same game; Japan's isn't supported.
- **The recorded run** (Zelda, 7:13): not played through: it starts from a battery save, and Zelda is one of the Gallery Corner's games.

## For the merge

Changelog line (New games): **Game & Watch Gallery 4** (USA, and Game & Watch Gallery Advance in Europe): in a Modern game the score and the misses move to the second screen, twice as big, under the game's name from Game Select. In a Classic game the second screen shows the name, and the LCD picture stays as it is.

Wiki section:

### Game & Watch Gallery 4

In a Modern game, the second screen shows the game's name, your score and your misses. In a Classic game it shows the name alone, since the score is part of the LCD picture. Elsewhere it shows the game's logo, also in the older games played from the Gallery Corner.
