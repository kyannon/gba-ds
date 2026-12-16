# Dragon Ball: Advanced Adventure (Dragon Ball: Advance Adventure in Japan and Korea)

| | |
|---|---|
| Releases | `BDVE` USA · `BDVJ` Japan · `BDVK` Korea · `BDVP` Europe (English, French, German, Spanish, Italian; a language screen the first time): the same addresses and screens |
| Dumps | `BDVE` cartridge `7d7306df` (tested) · `BDVJ` cartridge `8a06337a` (tested) · `BDVK` cartridge `4e2cc84d` (tested) · `BDVP` cartridge `6c135820` (tested) |
| Profile | `src/profiles.c`: the `BDVE` entry, for all four codes (`dba_pages`) |
| Tests | `tests/regress/dragon-ball-advanced-adventure.json` (`tools/regress.py dragon-ball-advanced-adventure`) |
| Toggle | `pages`: the collectibles screen's pages that have something on them (DBA-4) · GEN-14 |
| Status | new, on its branch (`game/dragon-ball-advanced-adventure`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list dragon-ball-advanced-adventure`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

The game is Goku's story (and Krillin's) told in stages picked on a world map: side-scrolling stages on foot, boss fights inside them, a few on the Nimbus, and one-on-one fights in the style of a fighting game. In a stage, SELECT opens the **collectibles screen**: Goku's lives and the stage's score at the top, then 18 of the game's 54 collectibles in a grid (the life waters, the Dragon Balls, the items and outfits found in the stages), three pages of them that L and R turn once a direction has brought up the cursor, and the name of the one under the cursor below. It's the game's own status screen, so it goes on the second screen while you play, and the score leaves the HUD (the owner's request, Dec 15, 2026).

## Rules

**DBA-1. Logo.** The logo is the title's lettering, BG0 alone: DRAGON BALL ADVANCED ADVENTURE in the USA; DRAGON BALL over its red banner with the subtitle in kana (Japan) or hangul (Korea), or Advanced Adventure (Europe), each release its own; without the snowy mountains behind it, PRESS START or the copyright lines (sprites).

**DBA-2. In a stage: the collectibles screen.** While a stage is being played (on foot, a boss fight inside a stage, on the Nimbus), the second screen shows SELECT's collectibles screen, opened on the hidden copy, as the game draws it at the game screen's size: the lives and the score on the purple bar, the grid of collectibles over the blue checkerboard, the name box below. It's taken as soon as play begins, again about once a second, and at once when the score, the lives or the stage change.

**DBA-3. No prompts.** RETURN with its dragon ball at the top, the cursor and the L and R arrows at the grid's sides are left out of the second screen's picture: they're for the hidden copy, not the player (Philosophy, "nothing there should make you look twice"). The name box stays, as the game draws it for where the hidden copy's cursor is: the first collectible of the page (No. 1, No. 19, No. 37), empty while that one hasn't been found.

**DBA-4. The pages: only those with something on them.** The first page (collectibles 1-18) always shows. The second (19-36) and the third (37-54) are added when at least one of theirs has been found; a page with nothing found is never shown. With more than one page they turn every 5 seconds, in the game's order and back to the first (Auto-rotate, GEN-14). With the first page alone, nothing turns.

**DBA-5. The score off the game screen.** While a stage is being played (as DBA-2), the score at the top right of the game screen (its figures) is left out: the collectibles screen on the second screen shows it. The rest of the HUD stays where the game draws it: Goku's face and health at the top left, a boss's bar at the top right, the ki gauge at the bottom left, the hit counter and the damage figures.

**DBA-6. SELECT's screen open: the logo.** While the player has the collectibles screen open on the game screen, the second screen shows the logo at half strength, so the same screen is never on both. As it closes, the last picture comes back at once. A state loaded with it open shows the logo, and the collectibles screen once it's been taken after it closes.

**DBA-7. Paused: the picture stays.** With START's pause box up (Back to game, Back to map), the second screen keeps its picture; nothing is taken while paused. A state loaded paused shows the logo until play goes on and the screen is taken.

**DBA-8. A stage's scenes: the last picture.** Through a stage's own scenes (its opening talk, a boss's words before a fight), where SELECT does nothing, the last picture stays (GEN-3); with none taken yet in the stage, the logo.

**DBA-9. Out of a stage: the logo.** On the boot logos, the title and its menus (the data and game menus, the options, the extras, link mode, One-on-One, the minigames), the story's telling before a stage, the world map, the story's one-on-one fights (Piccolo at Yajirobe's Prairie...) and GAME OVER, the second screen shows the logo (GEN-1), and the last stage's picture is dropped.

**DBA-10. Toggle.** The Toggle row is `pages` (GEN-14): a press turns to the next page DBA-4 shows, the last back to the first. With one page (DBA-4), or anywhere else, the button is inactive.

**DBA-11. Every release.** The USA, Japanese, Korean and European releases keep the same addresses and screens, so every rule holds in each, the collectibles screen in its own language (Europe in the language chosen on its language screen).

## Addresses

The same in all four releases (found by comparing RAM dumps in the owner's two saves, USA and Japan, and a new game in Korea; checked in each; `tools/romxref.py` maps none of them, the game reaching them through structure pointers):

| Address | What |
|---|---|
| `0x02028118` (word) | the stage's state, bits: 5 (`0x20`) playing a stage (on foot, a boss, the Nimbus); 6 (`0x40`) a stage's scene; 18 (`0x40000`) SELECT's collectibles screen up, from the frame it's asked for to the frame it closes. Bit 0 stays on the world map, in the story's fights and on GAME OVER, where 5 and 6 are clear; the title's menus clear the word. Seen besides: bit 7 while a stage already cleared is played again; bits 1 and 2 while hurt or walking in; 4 knocked down; 10 walking in; 11 the Nimbus; 12 held in an arena until its enemies are beaten |
| `0x03002202` (byte) | bit 2 while START's pause box is up |
| `0x02020660` (word) | the score, a tenth of the figure shown (the HUD and the collectibles screen both show it with a 0 after it) |
| `0x02029F34` (byte) | the stage (0 Goku's House, 0x0E Above City, 0x0F Yajirobe's Prairie, 0x10 Chow Castle) |
| `0x02029F36` (byte) | the lives |
| `0x02029F5C` (54 bits) | the collectibles found, bit n the collectible n + 1 (USA, Europe); Japan's are at `0x02029F58`. Not read by the profile, which tells a page's collectibles by the sprites in its grid |

The HUD's score is 8x8 sprites in palette 4 along row 1, from x 228 leftward (up to 9 figures, from x 164), priority 0. On the collectibles screen, RETURN is sprites in rows 1-20 (its dragon ball palette 0, tiles 0-8, at x 82-98; the word palette 5 at x 100-140), the cursor a 32x32 sprite in palette 5 over a cell, the arrows palette 1 at x 0 and x 208, rows 77-108; the collectibles are 16x16 pieces in palettes 7-10 in the grid (x 35-211, rows 48-137).

## Not covered yet

- **The end of a stage** (its last enemy, the stage's results, the save after it), **continuing after GAME OVER**, the **credits**: not reached yet; the stage's bits there are unknown, so the profile's reading (the logo with bits 5 and 6 clear, the last picture in a scene) is a guess there.
- **A stage's area changes** (doors, the screen moving on after an arena): not reached; if the stage's bits drop for a moment there, the logo would flash up until the next picture.
- **Krillin's story**: the same stages and screen, not tried.
- **The title's other modes** (One-on-One, the minigames, link mode, the extras, the options) shot one by one: menus off the stages, expected to be the logo (DBA-9).
- **Europe's French, German, Spanish and Italian**: the same screens in other words; only English (the owner's save) tried.
- **A first page with nothing found but later ones with something** (only possible with odd saves): the empty first page shows, then the others.

## How the states were made

- USA (`us-*`): the owner's save (`.sps`, converted with `tools/sharkport.py`, as stored), loaded in the harness: Goku's House played again from the world map (score 400), Chow Castle's opening talk and boss fight, Above City on the Nimbus, Yajirobe's Prairie's fight with Piccolo, the title, the world map and the story's telling before Goku's House. `us-gameover.ss`: Goku's House with the lives and health poked to 0 and 1, walked into the first enemy. `us-house-page1.ss`: `us-house.ss` with the collectibles found poked to the first five (as a save early in the game would be).
- Japan (`jp-*`): the owner's Japanese save, Chow Castle (King Castle) from the world map.
- Europe (`eu-*`): the owner's USA save, which the European release reads (English), Chow Castle.
- Korea (`kr-*`): a new game (Korea doesn't read the other releases' saves), its first stage, nothing found.

## For the merge

**Changelog line** (New games):

- Dragon Ball: Advanced Adventure (USA, Europe, Japan, Korea): in a stage, the collectibles screen (SELECT's: lives, score and the collectibles found) on the second screen, its pages turning when there's something on the later ones, and the score taken off the game screen's HUD; with the contextual toggle on, a press turns the pages.

**Wiki** (`wiki/Supported-games.md`, table and section):

### Dragon Ball: Advanced Adventure

While you play a stage, the second screen shows the game's collectibles screen (the one SELECT opens): your lives, the score and the collectibles you've found, kept up to date. Its pages turn every few seconds when the later ones have something on them, and the score leaves the top right of the game screen, since the second screen shows it. Open the collectibles screen yourself and the second screen shows the logo, so it isn't on both. The title, the menus, the world map, the one-on-one fights and GAME OVER show the game's logo. With the contextual toggle on, a press turns the pages.

Known limitations: the end of a stage, continuing after GAME OVER, Krillin's story and the credits haven't been tested yet.
