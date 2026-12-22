# Tom and Jerry in Infurnal Escape

| | |
|---|---|
| Releases | `AIFE` USA (4 MB) · `AIFP` Europe (English, French, German, Spanish, Italian; a language list at power-on; 8 MB) |
| Dumps | `AIFE` cartridge `11156d88` (tested) · `AIFP` cartridge `2db83271` (tested) |
| Profile | `src/profiles.c`: the `AIFE` entry (logo-only for now); `AIFP` is a variant of it (`tj_eur`: its language list and logo's frame) |
| Tests | `tests/regress/tom-and-jerry-in-infurnal-escape.json` (`tools/regress.py tom-and-jerry-in-infurnal-escape`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | on its branch, `game/tom-and-jerry-in-infurnal-escape`: first step, the logo (the levels' stitched map is the next step) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list tom-and-jerry-in-infurnal-escape`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Tom runs through side-scrolling levels (the first, Dog Army Camp, with his lives and the level's bones in the HUD), between story scenes. The game has no map. The owner asked for a stitched map of each level, made from the game's own screens by a hidden copy, as Mega Man Battle Network's net maps and the Spyro games' maps are (an exception, as theirs are): the next step, once the game's camera and level data are known. This first step shows the logo.

## Rules

**TJ-1. Logo.** The logo is the first title card without its background: Tom's head, Jerry, and TOM and JERRY (TOM, the small "and", JERRY) in yellow with all of their dark outline and shadow; left out, the orange rings behind them, and the shadow Tom and Jerry cast on the rings (the owner's note, Dec 21: a little more outline round the lettering, and the characters in). It's cut out by its shape (`tools/make_logo_masks.py`, tj: the rings are circles about the screen's middle, one colour at each distance); not the second card's INFURNAL ESCAPE. USA: taken at frame 2000; Europe: English chosen on the language list (A at frame 400), taken at frame 2404, once the card has faded in (from 2368 it's the USA's to the pixel).

**TJ-2. The logo throughout (first step).** From power-on through the language list, the publishers' logos, both title cards, the menus, the story scenes and the levels, the second screen shows the logo, idle; nothing is captured and the game screen is untouched. *Next step:* in a level, a stitched map of the level with Tom marked on it (the owner's ask).

## Exceptions

None yet (the stitched map of the next step will be, as Spyro's and Mega Man Battle Network's are).

## Addresses

- **The title cards:** both full-screen pictures on BG0 alone (DISPCNT 0x1140): TOM and JERRY at frame ~1900 to ~2150 (USA), INFURNAL ESCAPE with Press start from ~2500.
- **The menu:** START on the title: New game, Continue, Options.
- **The first level** (New game, about 30 presses of A through the story): Dog Army Camp, a side-scroller; the HUD is Tom's head and lives (top left) and the bones (bottom left, 00/30).

## Not covered yet

- **The stitched map** (the next step): the camera, the level's size and where its screens come from are still to find; the `.cht` files (USA, Europe) may name the level and position.
- **Later levels, bosses, the ending:** the logo (TJ-2), not looked at one by one.
- **Europe's other languages:** only English tried.

## For the merge

Changelog line: "**Tom and Jerry in Infurnal Escape:** the game's logo on the second screen."

Wiki section (`wiki/Supported-games.md`):

### Tom and Jerry in Infurnal Escape

The second screen shows the game's TOM and JERRY logo. Works in the USA and European releases. A map of each level is planned.
