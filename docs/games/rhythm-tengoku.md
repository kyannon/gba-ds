# Rhythm Tengoku

| | |
|---|---|
| Releases | `BRIJ` Japan: the only release, with a Rev 1 |
| Dumps | `BRIJ` cartridge `349d7025` (tested), Rev 1 `a6cd88e1` (tested) |
| Mods | `BRIJ` Rhythm Heaven Silver beta 13a `baf7ffd2` (tested), Rhythm Heaven Silver beta 14 `bf10b2a7` (tested) |
| Titles | `baf7ffd2` Rhythm Heaven Silver · `bf10b2a7` Rhythm Heaven Silver |
| Profile | `src/profiles.c`: the `BRIJ` entry, `rt_card` and `rtLogos` |
| Tests | `tests/regress/rhythm-tengoku.json` (`tools/regress.py rhythm-tengoku`) |
| Toggle | `none`: one still card, or the logo (GEN-14) |
| Status | in v1.9.7 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list rhythm-tengoku`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why this screen

You play by ear, and every rhythm game fills the game screen. The owner's rule (Dec 27, 2026) is that nothing moves on the second screen while you play, since anything moving would pull your eyes off the beat. The game itself shows a full-screen title card before each rhythm game, with its name and a picture. That card, held still, is what the second screen shows. The owner confirmed the whole card, full size, on the device (Dec 28, 2026).

The game has no separate screen for medals or progress: the medals, the flow score and the ranks are on the game list itself, where you choose. So the list keeps the logo.

## Rules

**RTG-1. Logo.** The logo is the title's five characters in their linked circles, リズム天国, with their white rim. It leaves out the stars, the ™, the line above the name and the copyright. An English patch that changes the title has the patch's own logo (RTG-5).

**RTG-2. The title card, held still.** From the end of a rhythm game's title card, the second screen shows that card, whole, at full brightness. It stays the same picture through the practice, a practice skipped with SELECT, play, a pause, the fades, the results and the medal. Nothing on it moves. Each of the 41 rhythm games and 8 remixes shows its own card. A rhythm game and its harder version have a card each where the game draws two (The Clappy Trio), and the same one where it draws one (Karate Man).

**RTG-3. The logo everywhere else.** The second screen shows the logo, idle, on the title, the menus, the game list, the rhythm check, the library, the studio, the options, the drum lessons, the live, the staff and the café. It is also the logo while a title card is on the game screen, so the same picture is never on both. Quitting a rhythm game brings the logo back.

**RTG-4. Loading a state.** A state GBA DS saved during a rhythm game brings its card back with it. A state with no card in it (from another emulator, or from a GBA DS before this game was supported) shows the logo until the next title card. The card of the game played before the load is never shown.

**RTG-5. English patches.** Rhythm Heaven Silver, beta 13a and beta 14, follow the same rules. The cards are the patch's own, in English, and the logo is its own title.

## Addresses

The first dump's; Rev 1's are 0x30 lower in the cartridge and the same in RAM. The profile tells them apart by the version byte in the header (0x080000BC).

- **The scene running:** pointer at 0x03000000. A rhythm game's scene record has the halfword 0x5BC at +0x18.
- **The scene's data:** pointer at 0x030046A4. +0x10 is the part running. While a title card is up, it is between 0x089EA0D8 and 0x089EDE74; zero as the scene starts.
- **A skipped practice:** the same game goes on in the scene 0xDC further on.
- **Results:** scenes 0x089D7634 to 0x089D7C18; a perfect's 0x089CFD60.
- **The picture:** each frame of the card replaces the one before, unless it is all one colour (the fades' black or white). The last is the one shown. Night Walk's card is nearly black, so "nearly one colour" isn't used here.

## The recorded run

yamalpaca0412's run of every rhythm game with the fewest presses (84 minutes, BizHawk 2.9.1, first dump) was played through in the app with both screens, a picture every 20 seconds (Dec 27, 2026). Every button read matched, with 148 of the movie's own states loaded. It found two faults, both fixed: after a state was loaded, the card of the game before came up in place of the logo (RTG-4). It is in the fixtures' `movies/rhythm-tengoku/`, and three cases come from it (`rtg-run-...`).

## Not covered yet

- **The drum lessons, the live and the staff** have no title card, so the logo stays.
- **The endless games and toys**: the ones reached from the library weren't tried. They have no title card among the 49 known, so the logo is expected.
- **Rev 1 with the English patches**: the patches are made for the first dump.

## For the merge

Changelog line (New games): **Rhythm Tengoku** (Japan): in a rhythm game, the second screen holds that game's title card, still, from its practice to its results. Everywhere else it shows the logo. The English patch Rhythm Heaven Silver (beta 13a and 14) works too, with its own cards and logo.

Wiki section:

### Rhythm Tengoku

In a rhythm game, the second screen holds the game's title card. It doesn't move, so it won't distract you from the beat. The card stays from the practice to the results. On the menus and the game list, in the drum lessons and in the live, the second screen shows the logo.

The English translation Rhythm Heaven Silver (beta 13a and beta 14) works the same way, with English cards and its own logo. Use it with the first Japanese version, not Rev 1.

A save state from another emulator shows the logo until the next title card.
