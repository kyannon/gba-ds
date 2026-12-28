# Go! Go! Beckham! Adventure on Soccer Island

| | |
|---|---|
| Releases | `AGQP` Europe |
| Dumps | `AGQP` cartridge `dff3e861` (tested) |
| Profile | `src/profiles.c`: the `AGQP` entry |
| Tests | `tests/regress/go-go-beckham.json` (`tools/regress.py go-go-beckham`) |
| Toggle | `none`: one picture · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list go-go-beckham`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

The game has no status screen. In a level the count and the hearts are along the top, the coins between them, and the camera (whom the view follows) at the bottom: they go to the second screen, larger, over the level's own background.

## Rules

**GGB-1. Logo.** The title's GO! GO! BECKHAM! and Adventure On Soccer Island, without the island, the copyright line or Press START.

**GGB-2. In a level: the counters on the second screen.** The count at the top left and the hearts at the top right; under them the camera with the face or the ball at the bottom left, and the coins at the bottom right, all at twice their size, over the level's own far background held still at 55% of its brightness (GEN-29). The camera says who the view follows, Beckham or the ball he has kicked away.

**GGB-3. What stays on the game screen.** The coach's speech bubbles.

**GGB-4. The pause.** Continue, Restart, Quit and the level's number stay on the game screen; the counters stay on the second.

**GGB-5. Logo elsewhere.** The language list, the title and its demo, the island, the club, the trials' map and the results.

**GGB-6. Fades.** The second screen fades to white and to black and back with the game, whatever it shows: between the club, the trials' map and the cards, into a level and out of it.

## Addresses and how it was checked

A level: BG2CNT 0x5E02. The HUD is sprites at priority 0 at rows 8 and 24: hearts tile 406 at x 192-218 and the coin tile 414 at 104 in palette 11, the figures tiles 434-469 in palette 0. The camera, the face and the ball are tiles 418-429 at x 8 and 24, y 136. The pause's words are palette 0 from tile 734. The fades are the whole palette's: its first colour (black) says how far to white, its third (white) how far to black, in every place with BG0CNT 0x1A00.

## Not covered yet

- Only the second trial was played: leagues, bosses and other worlds were not. Two saves (100%, and the fourth league) are ready for them.
- The recorded run (BizHawk 1.9.1, VBA-Next) was not matched.

## For the merge

Changelog line:

- **Go! Go! Beckham! Adventure on Soccer Island** (Europe): the count, hearts, coins and camera on the second screen, over the level's own background.

Wiki, Supported games:

**Go! Go! Beckham! Adventure on Soccer Island**. The game has no status screen. In a level the count and the hearts are along the top, the coins between them, and the camera (whom the view follows) at the bottom: they go to the second screen, larger, over the level's own background.
