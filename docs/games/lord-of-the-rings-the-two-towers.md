# The Lord of the Rings: The Two Towers (Futatsu no Tou in Japan)

| | |
|---|---|
| Releases | `ALPE` USA and Europe (English, Dutch, French, German, Italian, Spanish; a language screen at power-on) · `ALPJ` Japan |
| Dumps | `ALPE` cartridge `a1e3bf33` (tested) · `ALPJ` cartridge `dc8d4667` (tested) |
| Profile | `src/profiles.c`: the `ALPE` and `ALPJ` entries (`tt_pages_at`; the same code, each release's own addresses, `ttE` / `ttJ`) |
| Tests | `tests/regress/lord-of-the-rings-the-two-towers.json` (`tools/regress.py lord-of-the-rings-the-two-towers`) |
| Toggle | `views`, `HELD`: the hero's Statistics page (TT-1) and the Backpack (TT-2), in a level with START's menu closed; with the menu or a shrine open, one picture (TT-3, TT-11) · GEN-14 |
| Status | new, on its branch (`game/lord-of-the-rings-the-two-towers`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list lord-of-the-rings-the-two-towers`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The game is played in levels, each a stretch of Middle-earth fought through with one hero (Aragorn, Legolas, Frodo, Gandalf or Éowyn), with narration and conversations along the way and clips from the film between chapters. START opens a menu of three pages, turned with L and R: the **Backpack** (the hero's equipment and the items carried; the menu opens on it), the **Skills**, and the **Statistics** (level, experience, hit and spirit points, damage, armour, to hit, dodge, shield block, the five abilities and points to spend, the hero's portrait, and the foes slain and the gems carried). The second screen shows the Statistics while you play, and the Backpack while you're looking at the Statistics yourself. It's modelled on The Return of the King's, made by the same studio with the same menu.

## Rules

**TT-1. In a level: the hero's Statistics.** While a level is being played (walking about, fighting), the second screen shows the Statistics page from START's menu, the whole screen at the game screen's size, as the game draws it: the hero's name, the figures, the portrait, the five abilities and points to spend, the foes slain and the gems. It's opened on the hidden copy at every refresh (START, then L), so it stays up to date without the player opening it: a level gained, an item equipped (an ability shown in green or red), hit and spirit points show within a second or two.

**TT-2. The Backpack, by hand (optional).** With the contextual toggle on (GEN-14), in a level, a press turns the second screen to the Backpack page, as the game draws it: the hero's equipment on the left and the items carried in their slots (without the chosen item's name and lines: TT-9). Another press brings the Statistics back. Both are taken in the same capture, so a press shows the other at once (`HELD`). The Statistics are what shows by default; with the toggle off, the Backpack shows only under TT-3.

**TT-3. START's menu open: the page it isn't showing.** While the player has START's menu open on the game screen, the second screen shows the page that isn't up there, so the same page is never on both screens: the **Backpack** while the game shows the **Statistics**, and the **Statistics** while it shows the **Backpack** or the **Skills**. It follows each turn of the menu (taken again once the new page is up, on the hidden copy from the moment as it is). While the menu is open there's one picture, so the toggle's button is inactive. As the menu closes, the last picture stays until the next refresh brings the Statistics back.

**TT-4. No prompts.** The pages' red arrows (one in each top corner, for L and R) and the Backpack's blinking slot cursor are left out of the second screen's pictures: they're for the hidden copy, not the player (Philosophy, "nothing there should make you look twice"). Everything else is as the game draws it.

**TT-5. Off-game: the logo.** Outside a level (the language screen, the notice and the studio logos, the title screen and its menus: New Game, Load Game, Multiplayer, Options; the hero's choice; and the clips from the film), the second screen shows the logo (GEN-1), and no captures are tried there. A picture from before is dropped once the title or a clip comes up. *Until Dec 16, 2026's second build, a level's opening narration showed the logo too, and the game's own scene word was read for all of this: it reads 0 in Caradhras' second stretch as on the title, so the second screen went to the logo there and stayed (the owner's bug report). Now a level is told by its map's layers, which every stretch has.*

**TT-6. Toggle.** The Toggle row is `views`, `HELD` (GEN-14): the Statistics and the Backpack, in a level with START's menu closed.

**TT-7. Logo.** The logo is the title's lettering, "THE LORD OF THE RINGS" over "THE TWO TOWERS" (in Japan "ロード・オブ・ザ・リング 二つの塔"), the fire showing through its letters as the title draws it, with its glow, without the ™ beside it, the title's dark red behind it, the bands at the top and bottom or Press START. The USA and Europe release is extracted with English chosen on the language screen.

**TT-8. Conversations, narration, SELECT's menu: the last picture.** When characters speak in a level or the narration tells the story (a portrait and lines in a box along the bottom, the game held still: Aragorn and Éowyn at Helm's Deep, "From Rivendell we headed east..." as Caradhras starts), and on SELECT's Game Paused menu and the screens it opens (Save Game, Options, Quit Game, Objectives, Artifacts), the second screen keeps the picture it had, the Statistics (or the Backpack, turned to by hand), and takes none. While the screen is faded to black (the next stretch of a level loading, a shrine opening or closing, a menu going) it keeps the picture too, and takes none; a black stretch the game draws without a fade is tried, and a capture that can't open START's menu keeps what was there. The Statistics are taken again once play goes on.

**TT-9. The Backpack without the item's text.** The Backpack on the second screen leaves out the chosen item's name and the lines about it (its damage, armour and powers: "Shortsword", "3-7 Damage"), so the black panel under the slots shows empty, as the game draws it with no item chosen. The title, the equipment and the items in their slots are as the game draws them. (As in The Return of the King: the text belongs to the cursor, which isn't on the second screen.)

**TT-10. The Statistics held still.** On the Statistics page the game scrolls its teal background slowly and, when the hero has points to spend, turns the chosen ability's colours (Strength first) and "Points" through white and greys. The second screen shows the page with the background at its starting place and every ability, and "Points", in the same yellow, so the picture doesn't jump at each refresh and nothing on it reads as chosen. The figures are as the game draws them.

**TT-11. Shrines: the Statistics alone.** While a shrine's shop is open (R beside one in a level: the Shrine, which sells attribute and skill points; the Forge and the Ent Water pool by the same screen), the second screen shows the Statistics, as with the Backpack open in START's menu, since the shop already shows the items carried; there's one picture, so the toggle's button is inactive. They're taken on the hidden copy by leaving the shop (B) and opening START's menu at its Statistics, and kept up to date as in play. Opening and closing the shop keep the picture up, not the logo (TT-8). (The owner's request and bug report, Dec 16, 2026: "like the forges in The Return of the King"; until the third build the second screen went to the logo as a shrine opened and stayed there.)

## Addresses

The game keeps a row of words in IWRAM, each a screen's object while it's up; the Japanese release has them 0x98 bytes further on:

| | `ALPE` | `ALPJ` | |
|---|---|---|---|
| pause (word) | `0x03003298` | `0x03003330` | SELECT's Game Paused menu while it's open, 0 otherwise |
| page (word) | `0x030032A0` | `0x03003338` | START's menu's page object (not used: the page is told by the layers, below) |
| menu (word) | `0x030032A4` | `0x0300333C` | START's menu while it's open, 0 otherwise (still set in its first frames of closing) |
| scroll (two halfwords) | `0x03003362`, `0x0300336A` | `0x030033F2`, `0x030033FA` | the Statistics' background scroll, the game's copies it writes to BG1VOFS each frame |

A word after these (`0x030032AC` / `0x03003344`) looked like the game's state (4 in play, 2 in a conversation, 3 loading, 0 on the title and in a level's narration) but isn't: it reads 0 in Caradhras' second stretch, in play. It's not read since build 2 (the owner's bug report, Dec 16, 2026).

Whether a level is up is told by the BG layers (masked BGxCNT bits 2-3 and 8-12, the same in both releases): a level's map has BG0 on screen block 0x1C and character block 3, BG1 0x1E / 2, BG2 0x1F / 0, BG3 0x1D / 3, through play, its conversations, its narration and the black while a stretch loads; the title, its menus, the hero's choice, the language screen and START's and SELECT's menus draw with others. A conversation's or the narration's box turns on window 0 (DISPCNT bit 13), which play doesn't. So: START's menu word set is START's menu; SELECT's set holds the last picture; no level's layers is the logo; window 0 on holds the last picture; anything else is play. `romxref.py` maps none of The Return of the King's addresses into this game; these were found by RAM differences and the registers between play, START's menu, SELECT's menu and the screens it opens, a conversation, the narration, the title, the language screen, the hero's choice and a clip in each release, checked in a new game as Aragorn (Helm's Deep's prologue, Caradhras' foothills, and the second stretch from the owner's bug report).

START's menu keeps its page in an object from a pool, so which page is up is told by the BG layers it draws with (masked BGxCNT bits, the same in both releases): each page has one layer on character base 2 (bits 2-3 = 2), the Backpack BG1 (its title and the chosen item's name and lines), the Statistics BG2, the Skills BG3. From the Backpack, L is the Statistics and R the Skills. A shrine's shop is the same menu object (its word set) drawn with the Backpack's layers (BG1 on character base 2) but without the corner arrows, so a page with those layers and no arrow sprite (row 3, palette 15) in the top left corner for 20 frames is a shrine; mid-turn, START's pages lose their arrows for a frame or two too, which is why the 20 frames. Its opening fades the level to black (BLDCNT darken, BLDY 15) and draws its layers for a few frames before the menu's word is set: faded black holds the last picture. The menu takes no L or R for a while after each turn, so the hidden copy presses again until the page changes, and takes a picture once the page is up and its fade-in done (BLDY's level 0) for 8 frames running: the menu fades in over 32 frames as it opens and as it turns (the picture itself never holds still on the Statistics, below). The pages' corner arrows and the Backpack's cursor are sprites in palette 15 at priority 0 (the equipment and the items are other palettes, priority 1). The Statistics' chosen-ability colours are BG palette 0's colours 1-3, turned every 4 frames (sometimes before the frame is drawn); the abilities' yellow is colours 4-6. Its picture is a frame drawn with the scroll's copies set to 0 and colours 1-3 set to 4-6, drawn again until the game hasn't turned the colours in it.

The cheats file (`.cht`) the owner gave (USA and Europe) has the hero's hit points at `0x03003648`, spirit points `0x0300364A`, attribute points to spend `0x03003657` and the abilities from `0x030036A2`, not used by the profile. The tests' state with points to spend (`us-points`) has 5 points set with its Infinite Attribute Points line.

## Not covered yet

- **The Forge and the Ent Water pool**: only the Shrine (Caradhras, from the owner's bug report) is in the tests; the others are expected to open the same screen (the Backpack's layers without the corner arrows) and get the same Statistics (TT-11).
- **Dying** (the level started again, some gems lost) and **the end of a level** (the clip from the film, saving): not reached yet; what the layers and the menu words read there is unknown.
- **Other heroes** (Legolas, Frodo, Gandalf, Éowyn) and **later chapters** (Moria, Lothlórien, Rohan, Helm's Deep, Emyn Muil, Mordor): only Aragorn's first two stretches are in the tests; the pages are drawn by the same code.
- **The clips between chapters, the ending film and the credits, Multiplayer, Misty Mountains, the secret film**: off-game by the layers as far as seen (the opening clips have no level's map); not shot.
- **The languages other than English** (USA and Europe): the same pages, other words.

## For the merge

**Changelog line** (New games):

- The Lord of the Rings: The Two Towers (USA and Europe, Japan): in a level, the hero's Statistics page on the second screen (at a shrine too), and the Backpack while you look at the Statistics in START's menu yourself; with the contextual toggle on, a press turns between the Statistics and the Backpack.

**Wiki** (`wiki/Supported-games.md`, table and section):

### The Lord of the Rings: The Two Towers

While you play a level, the second screen shows your hero's Statistics page from the START menu (level, hit and spirit points, damage, armour and abilities), kept up to date. Open the START menu yourself and the second screen shows the page you're not looking at: the Backpack while you read the Statistics, the Statistics while you're in the Backpack or the Skills. At a shrine the second screen shows the Statistics. With the contextual toggle on, a press turns the second screen between the Statistics and the Backpack. The title, the menus, the clips from the film and show the game's logo; conversations, the narration and the pause menu keep the last picture.

Known limitations: dying, the end of a level and the credits haven't been tested yet.
