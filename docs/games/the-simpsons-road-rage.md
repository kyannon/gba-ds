# The Simpsons: Road Rage

| | |
|---|---|
| Releases | `A4AE` USA, Europe (English) · `A4AX` Europe (five languages) |
| Dumps | `A4AE` cartridge `409e8252` (tested) · `A4AX` cartridge `44548b33` (tested) |
| Profile | `src/profiles.c`: the `A4AE` entry (`A4AX` a variant: `srr_eur`) |
| Tests | `tests/regress/the-simpsons-road-rage.json` (`tools/regress.py the-simpsons-road-rage`) |
| Toggle | none |
| Status | in testing (branch `game/the-simpsons-road-rage`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list the-simpsons-road-rage`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

As the owner asked (Dec 27, 2026), the town map goes to the second screen with the money; since his device test of Dec 28, 2026, so do the time left and everything about the passenger. The map does show where the passenger wants to go: a second red dot. Both releases have the same screens and addresses.

## Rules

**SRR-1. Logo.** The logo is the title screen's road sign, THE SIMPSONS with ROAD RAGE across it, whole. In the USA's release Homer, Bart, Krusty and the burger cover parts of it, most of the E among them: those parts are drawn in, in the sign's own colours, with the five-language release's sign as the stencil, which is the same drawing with nothing over it (the owner's idea, Dec 28, 2026; an exception). All that shows on the title is the game's own. The five-language release has its whole sign from its opening, in the title's colours.

**SRR-2. Moved, not copied.** While you drive (Road Rage, Performance, Sunday Drive, Mission Mode), each frame is drawn twice: the game screen without the pieces that move and the second screen with only those.

**SRR-3. Driving: game screen.** The game screen keeps the big arrow that shows the way, whole, the start lights and the game's messages (what a passenger pays, as AVERAGE +$50, and GAME OVER), whole too, where the game draws them.

**SRR-4. Driving: second screen.** All one and a half times their size (the owner's choice, Dec 28, 2026): at the left the money, the town map with its dots (you, and where the passenger wants to go) under it, and the time left under that; at the right, with a passenger aboard, their own time over their face. Performance has its guest and mood gauge at the right; Mission Mode has the count to reach (Newspaper Boxes 0/12) instead of the money; Sunday Drive has the map alone. Behind them is the place's own sky and hills, taken as the drive starts (GEN-29), at half brightness.

**SRR-5. Pause.** START's menu stays on the game screen; the second screen keeps the map, its dots and the money or the count as they were (the game takes all but the bare map off while paused).

**SRR-6. Logo elsewhere.** The companies, the languages, the title, every menu, the choice of driver and place, the rating, the progress and the password show the idle logo, and so does the demo drive the five-language release plays at its title.

**SRR-7. One screen.** With `layout = single` everything stays where the game draws it.

## How it's told apart

Driving is display mode 1 with everything written over the picture on BG0 (`BG0CNT 0x1E08`, its map at `0x0600F000`), the sky on BG1 and the road on BG2. The mode is `0x03000C20` (0 Road Rage, 1 Performance, 2 Sunday Drive, 3 Mission Mode); `0x03000C30` is 1 in the title's demo. The pause has no flag that held in every state: it is told by its title's cells on BG0 (`0x0600F090`, palette 14, which nothing else there uses; the cells to its right have the traffic light of the start), and in Mission Mode from the frame the stopwatch's cell (`0x0600F042`) is cleared. The dots are 8x8 priority-0 sprites over the map.

## Not covered yet

- Head to Head: it needs a link cable.
- A mission past the first, and a mission completed or failed. A count written longer than the space above the map would be cut.
- Mission Mode and Sunday Drive in the five-language release, and its other four languages.
- A fare of more than seven figures: its last ones would be under the arrow.

## Exceptions

- SRR-4's town map at one and a half times its size, as the other driving games' (GEN-29).

## For the merge

Changelog line (New games): "**The Simpsons: Road Rage** (USA, Europe): while you drive, the town map moves to the second screen, one and a half times its size, with the money (or a mission's count), the time left, and your passenger's face and time, over the place's own sky and hills, dimmed. The arrow stays on the game screen. Not yet tried: Head to Head."

`wiki/Supported-games.md`, the table: `| The Simpsons: Road Rage | `A4AE` `A4AX` | driving: the town map, 1½ times as big, with the money, the time and your passenger | |`

Its section:

### The Simpsons: Road Rage

While you drive, the town map is on the second screen, one and a half times its size, with your money above it and the time left below. It shows where you are and where your passenger wants to go. In Mission Mode, the count to reach is there instead of the money. With a passenger aboard, their face and their own time are at the right.

The arrow that shows the way and the game's messages stay on the game screen. While the game is paused, the second screen keeps the map. The logo shows everywhere else.

`docs/games/README.md`, the table: `| [The Simpsons: Road Rage](the-simpsons-road-rage.md) | SRR | `A4AE` + 1 |`
