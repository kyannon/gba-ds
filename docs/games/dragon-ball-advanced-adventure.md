# Dragon Ball: Advanced Adventure (Dragon Ball: Advance Adventure in Japan and Korea)

| | |
|---|---|
| Releases | `BDVE` USA · `BDVJ` Japan · `BDVK` Korea · `BDVP` Europe (English, French, German, Spanish, Italian; a language screen the first time): the same addresses and screens |
| Dumps | `BDVE` cartridge `7d7306df` (tested) · `BDVJ` cartridge `8a06337a` (tested) · `BDVK` cartridge `4e2cc84d` (tested) · `BDVP` cartridge `6c135820` (tested) |
| Profile | `src/profiles.c`: the `BDVE` entry, for all four codes (`dba_pages`) |
| Tests | `tests/regress/dragon-ball-advanced-adventure.json` (`tools/regress.py dragon-ball-advanced-adventure`) |
| Toggle | `pages`: the collectibles screen's pages that have something on them (DBA-4) · GEN-14 |
| Status | supported since v1.9.3 (merged Dec 16, 2026); tested on the device in six side builds, the last (story mode and One-on-One in every region) Dec 16, 2026 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list dragon-ball-advanced-adventure`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

The game is Goku's story (and Krillin's) told in stages picked on a world map: side-scrolling stages on foot, boss fights inside them, a few on the Nimbus, and one-on-one fights in the style of a fighting game. In a stage, SELECT opens the **collectibles screen**: Goku's lives and the stage's score at the top, then 18 of the game's 54 collectibles in a grid (the life waters, the Dragon Balls, the items and outfits found in the stages), three pages of them that L and R turn once a direction has brought up the cursor, and the name of the one under the cursor below. It's the game's own status screen, so it goes on the second screen while you play, and the score leaves the HUD (the owner's request, Dec 15, 2026).

## Rules

**DBA-1. Logo.** The logo is the title's lettering, BG0 alone: DRAGON BALL ADVANCED ADVENTURE in the USA; DRAGON BALL over its red banner with the subtitle in kana (Japan) or hangul (Korea), or Advanced Adventure (Europe), each release its own; without the snowy mountains behind it, PRESS START or the copyright lines (sprites).

**DBA-2. In a stage: the collectibles screen, laid out around the HUD.** While a stage is being played (on foot, a boss fight inside a stage, on the Nimbus), the second screen shows SELECT's collectibles screen, opened on the hidden copy, at the game screen's size, its pieces placed to take the HUD too (the owner's layout, Dec 16, 2026, after side build 2 and two screenshots): the grid of collectibles over the blue checkerboard where the game draws it; the purple bar at the top gone, the checkerboard carrying on there, with the health bar (DBA-12) in the top left corner and the ki meter (DBA-12) in the top right, the top line of the health bar (the bar inside the cloud, where its colour starts) and the top line of the ki bar on one row; and below the grid, on the checkerboard where the name box was, the lives (Goku's head and the count) in the bottom left corner and the score in the bottom right. The screen is taken as soon as play begins, again about once a second, and at once when the score, the lives or the stage change.

**DBA-3. No prompts, no name box, no purple bar.** RETURN with its dragon ball at the top, the cursor and the L and R arrows at the grid's sides are left out of the second screen's picture: they're for the hidden copy, not the player (Philosophy, "nothing there should make you look twice"). The name box below the grid (its light purple box and the name in it, which only names the collectible under the hidden copy's cursor) and the purple bar at the top (its lives and score moved to the bottom corners) are left out too, the checkerboard carrying on in their place (the owner's requests, Dec 15 and 16, 2026).

**DBA-4. The pages: only those with something on them.** The first page (collectibles 1-18) always shows. The second (19-36) and the third (37-54) are added when at least one of theirs has been found; a page with nothing found is never shown. With more than one page they turn every 5 seconds, in the game's order and back to the first (Auto-rotate, GEN-14). With the first page alone, nothing turns.

**DBA-5. The HUD off the game screen.** While a stage is being played (as DBA-2), the score at the top right of the game screen, the health bar at the top left (Goku's portrait, the cloud, the bar and the character's name under it) and the ki meter at the bottom left (the 武 sign and its bar) are left out of the game screen: the second screen shows them (DBA-2, DBA-12). A boss's bar, which the game draws at the top right, moves to the top centre of the game screen (the owner's request, Dec 15, 2026), and only the bar: the hit counter (its figure, HITS and the bonus), the GO! arrow, the damage figures and START's pause box stay whole where the game draws them, the HITS and GO! that the game draws just below the bar's place too (found on the device, Dec 16, 2026: side build 3 moved their top rows with the bar). In a stage's scenes and out of a stage, the HUD is the game's own again.

**DBA-6. SELECT's screen open: the logo.** While the player has the collectibles screen open on the game screen, the second screen shows the logo at half strength, so the same screen is never on both. As it closes, the last picture comes back at once. A state loaded with it open shows the logo, and the collectibles screen once it's been taken after it closes.

**DBA-7. Paused: the picture stays.** With START's pause box up (Back to game, Back to map), the second screen keeps its picture, the health bar and the ki meter on it as the pause left them, and the game screen shows the pause box with the HUD still off it (DBA-5); nothing is taken while paused. A state loaded paused shows the logo until play goes on and the screen is taken.

**DBA-8. A stage's scenes: the last picture.** Through a stage's own scenes (its opening talk, a boss's words before a fight), where SELECT does nothing, the last picture stays (GEN-3); with none taken yet in the stage, the logo.

**DBA-9. Out of a stage: the logo.** On the boot logos, the title and its menus (the data and game menus, the options, the extras, link mode, the minigames), the story's telling before a stage and its scenes between fights, the world map and GAME OVER, the second screen shows the logo (GEN-1), and the last stage's picture is dropped. One-on-one fights are DBA-13.

**DBA-10. Toggle.** The Toggle row is `pages` (GEN-14): a press turns to the next page DBA-4 shows, the last back to the first. With one page (DBA-4), or anywhere else, the button is inactive.

**DBA-11. Every release.** The USA, Japanese, Korean and European releases keep the same addresses and screens, so every rule holds in each, the collectibles screen in its own language (Europe in the language chosen on its language screen).

**DBA-12. The health bar and the ki meter, live.** The health bar and the ki meter on the second screen (DBA-2) are the game's own, taken from the game screen every frame, so they move as they would there (a hit, a charge), not once a second as the rest of the picture. Paused, they're as the pause box leaves them; with the player's collectibles screen open (DBA-6) and out of a stage (DBA-9), they go with the picture.

**DBA-13. One-on-one fights: the HUD on the second screen.** In a one-on-one fight (the story's, such as Piccolo at Yajirobe's Prairie, and One-on-One mode's), from its first frame to its last, the fight's HUD leaves the game screen and is on the second screen, at its own size, each piece where the game puts it: along the top the two fighters' portraits, names and health bars and the round timer between them, along the bottom the two ki gauges with their 武 signs; between them the logo, centred, at its own size (every release's fits there; a bigger one would be made smaller to fit, never over the HUD) (the owner's request after side build 4, Dec 16, 2026, as Street Fighter Alpha 3's fights, SFA-3). What the game writes in the middle (the hit counter, K.O.) stays on the game screen. The game screen shows the stage and the fighters without the HUD, the game's own pause box included (it stays on the game screen). Before the HUD comes up (READY) the second screen is the logo alone; when the game fades the fight out to white, the HUD's last picture stays and fades to white with it (DBA-14; until Dec 24, 2026 it stayed lit), until the story's scene (DBA-9: the logo) or the menus come up. A state of a stage loaded during a fight (or a fight's loaded during a stage) brings that one's second screen at once, never the other's HUD (found on the device in side build 5: slot 6 loaded from slot 7 kept the fight's HUD). A fight is told by the game's own display: its stage drawn in the display's mode 1, which only fights use, with no stage being played (DBA-2); the character select, its VS screen and the scenes use other modes.

**DBA-14. Every fade on both screens.** Whenever the game fades its whole screen, the second screen fades with it, whatever it shows (the collectibles screen with the health bar and the ki meter, a fight's HUD, the logo): the same colour, black or white, the same step in the same frame, down and up again, and black or white for as long as the game screen is (the owner's request, Dec 24, 2026, from a cave's door in a stage: "the fade to black here should also happen on the second screen. same goes for fades in the game in general"). To black: a door in a stage, Back to map, the menus, the story's scenes, a stage's start, GAME OVER. To white: SELECT's collectibles screen opening and closing, a scene skipped, a stage picked on the map, a fight's end. The change from one picture to the other (the collectibles screen to the logo, or back) is made while both screens are black or white, never before the fade: with Back to map the collectibles screen and the bars stay, and the HUD stays off the game screen, until it's black. After a door the same picture comes back. An exception to GEN-30, by which a map that has the whole second screen stays lit through a fade (Tales of Phantasia, TOP-3) and fades to white aren't followed by one. A fade of only some of the game's layers (a picture coming up behind a text box) isn't followed.

## Addresses

The fades are all the game's blend registers': BLDCNT `0x00FF` (every layer, to black) or `0x00BF` (to white), BLDY 0 to 16. Back to map clears the stage's bit 5 14 frames before its fade begins; the profile counts the stage as played until DISPCNT stops being the stage's (`0x1F40`), which it does in the black (DBA-14).

The same in all four releases (found by comparing RAM dumps in the owner's two saves, USA and Japan, and a new game in Korea; checked in each; `tools/romxref.py` maps none of them, the game reaching them through structure pointers):

| Address | What |
|---|---|
| `0x02028118` (word) | the stage's state, bits: 5 (`0x20`) playing a stage (on foot, a boss, the Nimbus); 6 (`0x40`) a stage's scene; 18 (`0x40000`) SELECT's collectibles screen up, from the frame it's asked for to the frame it closes. Bit 0 stays on the world map, in the story's fights and on GAME OVER, where 5 and 6 are clear; the title's menus clear the word. Seen besides: bit 7 while a stage already cleared is played again; bits 1 and 2 while hurt or walking in; 4 knocked down; 10 walking in; 11 the Nimbus; 12 held in an arena until its enemies are beaten |
| `0x02020682` (byte) | why the stage stands still: bit 3 (`0x08`) START's pause box up, bit 2 (`0x04`) the collectibles screen up, bit 4 (`0x10`) Goku down for good (on the way to GAME OVER); 0 in play. (The first build read `0x03002202`, which was 4 in one pause and 0 in another: found on the second build's work, Dec 15, 2026; it only kept a capture from being tried while paused, so nothing showed it on the device) |
| `0x02020660` (word) | the score, a tenth of the figure shown (the HUD and the collectibles screen both show it with a 0 after it) |
| `0x02029F34` (byte) | the stage (0 Goku's House, 0x0E Above City, 0x0F Yajirobe's Prairie, 0x10 Chow Castle) |
| `0x02029F36` (byte) | the lives |
| `0x02029F5C` (54 bits) | the collectibles found, bit n the collectible n + 1 (USA, Europe); Japan's are at `0x02029F58`. Not read by the profile, which tells a page's collectibles by the sprites in its grid |

The HUD's layer is BG0 in a stage: the health bar (the portrait, the cloud, the bar and the name under it, x 0-111, rows 0-31; the bar inside the cloud from its black top line, row 16), the ki meter's bar (x 19-92, rows 144-151, its black top line row 144; its 武 sign is sprites in palette 1 from x 3, lit rows 136-154), a boss's bar (x 128-239, rows 11-28), the hit counter's HITS (x 185-221, rows 36-52; its figure and bonus are sprites), the GO! arrow when a stretch is cleared (x 157-239, rows 35-69, blinking) and START's pause box (x 72-176, rows 60-88). The HUD's score is 8x8 sprites in palette 4 along row 1, from x 228 leftward (up to 9 figures, from x 164), priority 0. On the collectibles screen, RETURN is sprites in rows 1-20 (its dragon ball palette 0, tiles 0-8, at x 82-98; the word palette 5 at x 100-140), the lives (Goku's head from x 31, the count to x 87, rows 18-41) and SCORE (from x 136) sprites under RETURN; a sprite under the bar's border below Goku's head shows only without the layers (it's left out); the cursor a 32x32 sprite in palette 5 over a cell, the arrows palette 1 at x 0 and x 208, rows 77-108; the collectibles are 16x16 pieces in palettes 7-10 in the grid (x 35-211, rows 48-133); the name box is BG1, rows 135-158, the checkerboard and the purple bar (inside rows 4-39) BG2.

## Not covered yet

- **The end of a stage** (its last enemy, the stage's results, the save after it), **continuing after GAME OVER**, the **credits**: not reached yet; the stage's bits there are unknown, so the profile's reading (the logo with bits 5 and 6 clear, the last picture in a scene) is a guess there.
- **A stage's area changes**: doors are DBA-14 (the stage's bits stay through them); the screen moving on after an arena isn't reached; if the bits drop for a moment there, the logo would flash up until the next picture.
- **Krillin's story**: the same stages and screen, not tried.
- **The title's other modes** (One-on-One, the minigames, link mode, the extras, the options) shot one by one: menus off the stages, expected to be the logo (DBA-9).
- **Europe's French, German, Spanish and Italian**: the same screens in other words; only English (the owner's save) tried.
- **A first page with nothing found but later ones with something** (only possible with odd saves): the empty first page shows, then the others.

## How the states were made

- USA (`us-*`): the owner's save (`.sps`, converted with `tools/sharkport.py`, as stored), loaded in the harness: Goku's House played again from the world map (score 400), Chow Castle's opening talk and boss fight, Above City on the Nimbus, Yajirobe's Prairie's fight with Piccolo, the title, the world map and the story's telling before Goku's House. `us-gameover.ss`: Goku's House with the lives and health poked to 0 and 1, walked into the first enemy. `us-house-page1.ss`: `us-house.ss` with the collectibles found poked to the first five (as a save early in the game would be).
- `us-cave-door.ss`: the owner's bug report from the device (Dec 24, 2026, GBA DS 1.9.6), at a cave's door; UP goes in.
- Japan (`jp-*`): the owner's Japanese save, Chow Castle (King Castle) from the world map.
- Europe (`eu-*`): the owner's USA save, which the European release reads (English), Chow Castle.
- Korea (`kr-*`): a new game (Korea doesn't read the other releases' saves), its first stage, nothing found.
