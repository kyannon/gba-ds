# The Legend of Zelda: A Link to the Past & Four Swords

| | |
|---|---|
| Releases | `AZLE` USA · `AZLP` Europe (language menu after the title) · `AZLJ` Japan |
| Dumps | `AZLE` cartridge `8e91cd13` (tested) · `AZLP` cartridge `5a164321` (tested) · `AZLJ` cartridge `81e42bee` (tested) |
| Profile | `src/profiles.c`: the `AZLE` entry; variants `AZLP`, `AZLJ` |
| Tests | `tests/regress/zelda-a-link-to-the-past.json` (`tools/regress.py zelda-a-link-to-the-past`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list zelda-a-link-to-the-past`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**LTTP-1. World map outdoors.** Outdoors, the second screen shows the zoomed-out whole-world map (the one L opens), which doesn't scroll with Link.

**LTTP-2. Dungeon map.** In a dungeon, once Link has its map, the second screen shows the dungeon map.

**LTTP-3. Where L does nothing.** Indoors (houses, caves, dungeons without their map) the last map stays up, dimmed; with no map yet, the logo stays.

**LTTP-4. Logo at the menus.** At the title and file menus, and after Save and Quit, the second screen shows the logo.

**LTTP-5. A Link to the Past only.** The game list shows only A Link to the Past (Four Swords needs linked GBAs), and maps are only captured while A Link to the Past is played. *By hand: Four Swords needs linked GBAs, which the tests can't emulate; check on the device that the game list shows one entry and that Four Swords gets no map (checked for v1.4.2).*

**LTTP-6. Still, with every marker showing.** The map never animates (the other games' maps always do): everything that blinks on the game's map screen (the floor buttons, Link's and the goal's markers, the room brackets), each at its own rate, is shown in its visible state, all at once and without moving. The X marking where to go, which fades between red and white, is shown at its reddest.

**LTTP-7. SNES layout.** The quick bar has Controls: GBA or SNES; the first time the game is played it asks which (GEN-32). SNES puts the buttons where the SNES game had them. While Link is in play:

| Button | Does | GBA button |
|---|---|---|
| A (right) | talks, reads, lifts, pulls, dashes | R |
| B (bottom) | swings the sword | B |
| Y (left) | uses the item | A |
| X (top) | opens the map | L |
| START | opens the item screen | SELECT |
| SELECT | opens the save menu | START |

L and R, which did nothing on the SNES, keep the GBA's map and action. On the item screen and the maps the buttons are the same, but A gives GBA A, the button those screens go by: START, A or B closes the item screen, X or B a map (outdoors X first shows the whole world, as L does). In conversations, the save menu, the title and file menus, after a game over and in Four Swords the buttons are the player's own (GEN-10), so A chooses. A button held as the game goes from one to the other keeps what it was giving until it's let go: the press that talks to someone doesn't also skip their first words, and the one that ends a talk doesn't start another. GBA keeps the GBA layout everywhere. Every release.

## Not covered yet

- Europe and Japan are checked in a house, outdoors and on the file menus; their dungeons haven't been run.
- With the SNES layout, the game's own words and the item screen still name the GBA's buttons ("Press the A Button to light torches" is Y; the item screen's A and R): they are the game's own (GEN-2).
- The Dark World's map outdoors, and dungeons past the first ones (Hyrule Castle and the floors case), haven't been tried.
