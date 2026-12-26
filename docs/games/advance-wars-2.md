# Advance Wars 2: Black Hole Rising

| | |
|---|---|
| Releases | `AW2E` USA · `AW2P` Europe (the same RAM; a language menu first). No Japanese release. |
| Dumps | `AW2E` cartridge `5ad0e571` (tested), Virtual Console `b6ffdde0` · `AW2P` cartridge `5a09aae6` (tested), Virtual Console `bf33782f` |
| Profile | `src/profiles.c`: the `AW2E` entry (Advance Wars' code, its addresses in `awRegions`); variant `AW2P` |
| Tests | `tests/regress/advance-wars-2.json` (`tools/regress.py advance-wars-2`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list advance-wars-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward). It's set up as [Advance Wars](advance-wars.md) is; the rules are the same.

## Rules

**AW2-1. Unit intel or Battle Intel.** In a battle on your turn the second screen shows the intel of the unit under the cursor (the screen R opens: its panel at the right and its text box at the top left, wherever the game put them, as it moves both away from the cursor (until v1.4.7, where the game put them); and under the text box, at the bottom left, the battle's minimap, the one START opens (since v1.4.8; it was there once before, until v1.3.2's later test builds: AW2-2). The minimap shows the whole battle map as the game draws it, 4 pixels a tile: 30 by 20 squares take 120x80, which fits under the text and beside the panel. On a map too big for that (more than 21 rows, or too wide for the room beside the panel) the intel goes without the minimap (until Dec 24, 2026 it covered the text, and on the widest maps the weapons). Since v1.4.8 they're all in one frame across the whole screen, made of the game's own window graphics: its windows' background, with a 1-pixel edge in the colour of the panel's outline (the minimap a pixel in from it, at the left and the bottom), the text and its lines on it without the text box's own border, and the panel's contents likewise, without its own border, so everything reads as one window (the game keeps its windows small to leave the battle visible; the second screen has none to keep clear; in v1.4.8's first test builds the panel kept its border); the yellow corners blinking round the unit's picture left out, since v1.4.2's later test builds, and the map's cursor and targeting pointer where they reach into the text box, since v1.4.5's; and the low fuel and ammo warnings blinking on units in view, which until Dec 24, 2026 pushed the text out of its place) when there's a unit there, yours or the enemy's, or else the Battle Intel (SELECT > Intel > Status: the battle's name, the day, and each army's units, losses, bases, income and funds), across the whole screen as one window like the unit intel's: the game's window background with a 1-pixel edge in the army's colour, the text and numbers at their own size, the table's lines further apart (20 pixels each, not 16) and its last column a little wider so that it reaches both sides (until Dec 25, 2026 the game's own box, centred, with an empty band above and below it); both are brought up on the hidden copy. (Until v1.3.2's later test builds both were at the top, the minimap and the moved plate and info below them.) The same in the European release. (From v1.4.2 to v1.4.6 it showed only the logo there: the battle map was recognised by a routine at its USA address.)

**AW2-2.** *Retired in v1.3.2's later test builds:* the START minimap at the second screen's bottom left.

**AW2-3.** *Retired in v1.3.2's later test builds:* the CO plate and the terrain and unit info (and the DAMAGE box) moved to the bottom of the second screen (they stay on the game screen: AW2-8).

**AW2-4. The computer's turn.** From the moment you end your turn, through the day banner and the computer's moves, the second screen shows the logo: the cursor isn't yours, so there's no unit intel to bring up. On your next turn the pictures come back. (Until v1.4.2's later test builds the last picture stayed; the first of those told the computer's turn by its music.) Your army is taken to be the first (in the campaigns you always are). *Known limitation: in Versus, if you play a later army, or two people share the GBA, those turns show the logo too: the game keeps no record GBA DS could find of which armies a person plays.*

**AW2-5. Fights.** In a fight the second screen shows the logo (GEN-1).

**AW2-6. Title and menus.** On the title and menus, and once a battle's over (its results), the second screen shows the logo (the title's lettering, without PRESS START!, in its full colours: taken once the title has finished fading in from white; before v1.9.7 it was taken during the fade, pale). (Until v1.4.2's later test builds the last intel stayed through the results.) The logo's edge is soft: a pixel outside its outline, mixed with the title's background there, is the outline's colour, see-through by as much as it was background, so it shows neither stray dots on a dark screen nor a jagged edge on a light one (the owner's decision, Dec 26, 2026).

**AW2-7. Conversations.** A conversation during a battle stays on the game screen. While it's up, and as it slides in and out, nothing on the second screen changes (the panels can't be brought up behind it). (Until v1.3.2's later test builds it moved to the second screen.)

**AW2-8. Game screen untouched.** Nothing leaves the game screen: the CO plate, the terrain and unit info, the DAMAGE box, the cursor and conversations stay where the game draws them, as they would on one screen.

## Not covered yet

- Europe is checked on a unit's intel and an empty square (the same RAM as the USA); its computer turn, fights, conversations and results haven't been run.
- Weather (rain, snow, sandstorm) hasn't been tried in Advance Wars 2 (Advance Wars' rain is checked: aw-us-rain).
- Hard Campaign and the War Room. The whole normal campaign (fetofs's TAS, 68 minutes, `movies/advance-wars-2/` in the fixtures; fog of war, three armies in a battle, every CO's power, the cannons and lasers) was played in the app on Dec 24, 2026 and looked through, a picture every five seconds; the minimap over the text on the bigger maps was what was wrong.
