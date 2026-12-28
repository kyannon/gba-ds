# TMNT

| | |
|---|---|
| Releases | `BEXE` USA · `BEXP` Europe |
| Dumps | `BEXE` cartridge `916db9d5` (tested) · `BEXP` cartridge `89103893` (tested) |
| Profile | `src/profiles.c`: the `BEXE` entry |
| Tests | `tests/regress/tmnt.json` (`tools/regress.py tmnt`) |
| Toggle | `none`: one picture · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list tmnt`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

The 2007 film's street brawler. The game has no status screen in play and hides its HUD when paused, so the HUD goes to the second screen: the turtle's face, name, health and counts, the gauge, and the money.

## Rules

**TMNT-1. Logo.** The title's four green letters over the dark globe, without the globe's green fire or the city.

**TMNT-2. In an act: the HUD on the second screen.** The turtle's face with the name, health bar and counts at the top, the gauge under it, the money along the bottom: at twice their size, or one and a half where a longer health bar wouldn't fit. The game shows the money only for a moment, as it changes; here it is always there, taken from the hidden copy (which pauses and goes on, after which the game shows it) every second and at once as it changes. Behind them is the place itself without its characters, held still at half brightness (GEN-29).

**TMNT-3. What stays on the game screen.** Everything that isn't the HUD: the fighters, HITS and the count of a combo, GOOD! and its points beside them, GO!, the "!" over a turtle, signs. The points a combo won go to the second screen for the moment they are by the score, on their way into it.

**TMNT-4. The pause.** The game takes its HUD away and shows PAUSE; the second screen keeps the HUD as it was, and it never shows on the game screen as the pause starts or ends.

**TMNT-5. Logo elsewhere.** The language list, the title, the slots, the story and the acts' title pictures.

## Addresses and how it was checked

The HUD is a layer of its own (BG3, BG3CNT 0x3C00, priority 0); the pause turns BG3 off (DISPCNT 0x1740) and keeps its settings; the menus and scenes have BG3CNT 0. The game writes HITS, GOOD!, the points, GO! and the "!" on that same layer, in rows 28 to 137 or right of x 71 below them: those boxes stay on the game screen. The points by the score are 8x8 sprites of palette 8 at priority 0 from x 57, y 31 up to y 25. The money is in the layer's map from row 17, columns 0-8.

## Not covered yet

- Bosses, and whatever comes between acts, were not reached.
- No recorded run is known.

## For the merge

Changelog line:

- **TMNT** (USA, Europe): your turtle's face, health, gauge and money on the second screen, over the street.

Wiki, Supported games:

**TMNT**. The 2007 film's street brawler. The game has no status screen in play and hides its HUD when paused, so the HUD goes to the second screen: the turtle's face, name, health and counts, the gauge, and the money.
