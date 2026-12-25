# Advance Wars

| | |
|---|---|
| Releases | `AWRE` USA · `AWRP` Europe (its language menu comes later). No Japanese release. |
| Dumps | `AWRE` cartridge `dbef116c` (tested), Rev 1 `26fd0fc9`, Virtual Console `bde36f98` · `AWRP` cartridge `66fb29e9` (tested), Virtual Console `8400759c` |
| Profile | `src/profiles.c`: the `AWRE` entry; variant `AWRP` |
| Tests | `tests/regress/advance-wars.json` (`tools/regress.py advance-wars`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list advance-wars`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**AW-1. Unit intel or Battle Intel.** In a battle on your turn the second screen shows the intel of the unit under the cursor (the screen R opens: its panel at the right and its text box at the top left, wherever the game put them, as it moves both away from the cursor (until v1.4.7, where the game put them); and under the text box, at the bottom left, the battle's minimap, the one START opens (since v1.4.8; it was there once before, until v1.3.2's later test builds: AW-2). The minimap shows the whole battle map as the game draws it, 4 pixels a tile: 30 by 20 squares take 120x80, which fits under the text and beside the panel. On a map too big for that (more than 21 rows, or too wide for the room beside the panel) the intel goes without the minimap (until Dec 24, 2026 it covered the text, and on the widest maps the weapons). Since v1.4.8 they're all in one frame across the whole screen, made of the game's own window graphics: its windows' background, with a 1-pixel edge in the colour of the panel's outline (the minimap a pixel in from it, at the left and the bottom), the text and its lines on it without the text box's own border, and the panel's contents likewise, without its own border or its INTEL label (SPEC in Game Boy Wars Advance), so everything reads as one window (the game keeps its windows small to leave the battle visible; the second screen has none to keep clear; in v1.4.8's first test builds the panel kept its border); the yellow corners blinking round the unit's picture left out, since v1.4.2's later test builds, and the map's cursor and targeting pointer where they reach into the text box, since v1.4.5's; and the low fuel and ammo warnings blinking on units in view, which until Dec 24, 2026 pushed the text out of its place) when there's a unit there, yours or the enemy's (still while yours moves and picks an action), or else the Battle Intel (the battle's status panel), centred on the screen; both are brought up on the hidden copy. (Until v1.3.2: the Unit list with the unit highlighted. Until v1.3.2's later test builds both were at the top, the minimap and the moved plate and info below them.) The same in the European release. (From v1.4.2 to v1.4.6 it showed only the logo there: the battle map was recognised by a routine at its USA address.)

The Battle Intel is opened with SELECT > Intel > Status, wherever Status is in that menu: the campaign's has Terms, Status, CO, other modes Status, CO, Rules, and the game remembers the last row picked (until v1.4.8 only one place was tried, so in some modes the second screen kept the last picture on an empty tile).

**AW-2.** *Retired in v1.3.2's later test builds:* the START minimap at the second screen's bottom left.

**AW-3.** *Retired in v1.3.2's later test builds:* the CO and day plate and the terrain and unit info moved to the bottom of the second screen (they stay on the game screen: AW-8).

**AW-4. The computer's turn.** From the moment you end your turn, through the day banner and the computer's moves, the second screen shows the logo: the cursor isn't yours, so there's no unit intel to bring up. On your next turn the pictures come back. (Until v1.4.2's later test builds the last picture stayed; in those, until the last ones, the intel stayed through the day banner, until the computer's first move.) Your army is taken to be the first (in the campaigns you always are). *Known limitation: in Versus, if you play a later army, or two people share the GBA, those turns show the logo too: the game keeps no record GBA DS could find of which armies a person plays.*

**AW-5. Fights.** In a fight the second screen shows the logo (GEN-1).

**AW-6. Title and menus.** On the title and menus, and once a battle's over (its results), the second screen shows the logo.

**AW-7. Conversations.** Conversations during a battle stay on the game screen. (Until v1.3.2's later test builds they moved to the top of the second screen.)

**AW-8. Game screen untouched.** Nothing leaves the game screen: the CO and day plate, the terrain and unit info with its darkened box, the DAMAGE box and conversations stay where the game draws them, as they would on one screen.

## Not covered yet

- Europe is checked on a unit, an empty square, End and a French Battle Intel; its fights, conversations and the computer's moves haven't been run.
- Fog of war hasn't been tried.
- Later campaign maps and the Advance Campaign: only early maps were used.

## Known issues

Known issue (won't fix): in Field Training the tutorial blocks R (which opens the unit intel), SELECT and START, so the panels can't be brought up: the second screen keeps the logo. That's the game's tutorial doing what it does on one screen, so it stays as it is.
