# The Lord of the Rings: The Return of the King (Ou no Kikan in Japan)

| | |
|---|---|
| Releases | `BLRE` USA and Europe (English, French, German, Italian, Spanish; a language screen before the logos the first time, then Options > Language Select) · `BLRJ` Japan. Not covered: "Lord of the Rings, The - The Return of the King (USA)", which No-Intro lists as an unlicensed 4 MB cartridge with no game code (`5a5ef8e3`, "(Unl)"): not in the fixtures, and not this game's code, so GBA DS treats it as a game it doesn't know |
| Dumps | `BLRE` cartridge `7590ebfa` (tested) · `BLRJ` cartridge `465f2753` (tested) |
| Profile | `src/profiles.c`: the `BLRE` and `BLRJ` entries (`lotr_pages_at`; the same code, each release's own two addresses) |
| Tests | `tests/regress/lord-of-the-rings-the-return-of-the-king.json` (`tools/regress.py lord-of-the-rings-the-return-of-the-king`) |
| Toggle | `views`, `HELD`: the hero's stats page (LOTR-1) and the backpack (LOTR-2), in a level with START's menu closed; with the menu open, one picture (LOTR-3) · GEN-14 |
| Status | new, on its branch (`game/lord-of-the-rings-the-return-of-the-king`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list lord-of-the-rings-the-return-of-the-king`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The game is played in levels, each a stretch of Middle-earth fought through with one hero (Aragorn, Gandalf, Frodo and the others), with the story told between them in pictures from the film. START opens a menu of three pages, turned with R (L back, and round from the first to the last): the **Backpack** (the hero's equipment and the items carried; the menu opens on it), the **skills**, and the **stats** ("Aragorn - Level 1": experience, hit and spirit points, armour, the five abilities, the hero's portrait). The second screen shows the stats while you play and the backpack when you're looking at the stats yourself.

## Rules

**LOTR-1. In a level: the hero's stats.** While a level is being played (walking about, fighting, talking), the second screen shows the stats page from START's menu, the whole screen at the game screen's size as the game draws it: the hero's name and level along the top, experience, hit points, spirit points, damage, armour, to hit, dodge and shield block, the five abilities and points to spend, the hero's portrait, and the counters at the bottom right. It's opened on the hidden copy at every refresh (START, then L), so it stays up to date without the player opening it.

**LOTR-2. The backpack, by hand (optional).** With the contextual toggle on (GEN-14), in a level, a press turns the second screen to the Backpack page, as the game draws it: the hero's equipment on the left and the items carried in their slots (without the chosen item's name and lines: LOTR-9). Another press brings the stats back. Both are taken in the same capture, so a press shows the other at once (`HELD`). The stats are what shows by default; with the toggle off, the backpack shows only under LOTR-3.

**LOTR-3. START's menu open: the page it isn't showing.** While the player has START's menu open on the game screen, the second screen shows the page that isn't up there, so the same page is never on both screens: the **backpack** while the game shows the **stats**, and the **stats** while it shows the **backpack** or the **skills**. It follows each turn of the menu (taken again once the new page is up, on the hidden copy from the moment as it is). While the menu is open there's one picture, so the toggle's button is inactive. As the menu closes the last picture stays until the next refresh brings the stats back.

**LOTR-4. No prompts.** The pages' header buttons (L and R with their arrows, at the top corners) and the backpack's orange slot cursor are left out of the second screen's pictures: they're for the hidden copy, not the player (Philosophy, "nothing there should make you look twice"). Everything else is as the game draws it.

**LOTR-5. Off-game: the logo.** Outside a level (the language screen, the notice and the studio logos, the title screen and its menus: Load Game, Options, the hero's choice; and the story's pictures before a level), the second screen shows the logo (GEN-1), and no captures are tried there. A picture from before is dropped once the title or a story picture comes up.

**LOTR-6. Toggle.** The Toggle row is `views`, `HELD` (GEN-14): the stats and the backpack, in a level with START's menu closed.

**LOTR-7. Logo.** The logo is the title's lettering (BG1 alone): "THE LORD OF THE RINGS" and "THE RETURN OF THE KING" in English, "ロード・オブ・ザ・リング 王の帰還" in Japan, without the ™ beside it and without the volcano, the clouds or PRESS START. The USA and Europe release is extracted with English chosen on the language screen, so it's the English lettering whatever language a player's save has.

**LOTR-8. Conversations in a level: the last picture.** When a character speaks in a level (a portrait and lines along the bottom, the game held still: Aragorn on the crebain in Isengard), the second screen keeps the picture it had, the stats (or the backpack, turned to by hand), and takes none while the conversation is up; the same in the half second as START's menu closes, on SELECT's Game Paused menu (Save Game, Options, Artifacts, Quit Game) and anything else the game puts up within a level. The stats are taken again once play goes on. *Until Dec 15, 2026's second build: the logo in a conversation (the owner's report from the device).*

**LOTR-9. The backpack without the item's text.** The backpack on the second screen leaves out the chosen item's name and the lines about it (its minimum level, damage, armour and powers: "The Witch King's Daughter" and what follows, under the slots); the page's own grey panel shows there instead, as the game draws it with no item chosen. The header, the equipment and the items in their slots are as the game draws them. (The owner's request, Dec 15, 2026: the text belongs to the cursor, which isn't on the second screen.)

**LOTR-10. Kept up to date.** In a level, the stats and the backpack are both taken again about once a second (the app's map refresh, `map_interval`), whether the contextual toggle is on or off and whichever of them is showing, so a pickup, a level, an item equipped or put away, hit and spirit points show within a second or two, without opening a menu. A try the game doesn't take (START's menu not opening at once) is pressed again and, if it still fails, tried again at the next refresh, never left for longer. (The owner's report, Dec 15, 2026: a pickup didn't always show; not reproduced off the device, so this makes the refresh press and retry rather than back off.)

**LOTR-11. The Rune Forge: the stats.** While the Rune Forge is open (R beside a forge in a level: the smith, the runes and the items carried), the second screen shows the stats, as with the backpack open in START's menu, since the forge already shows the items. They're taken on the hidden copy by leaving the forge (B) and opening START's stats page, and kept up to date as in LOTR-10. (The owner's request, Dec 15, 2026.)

**LOTR-12. No ability cursor on the stats.** When the hero has points to spend, the game's stats page marks the chosen ability (Strength first) by turning its colours through white and greys; the second screen shows it in the same yellow as the other abilities, so nothing on the page reads as selected. The rest of the page, "Points" and its number included, is as the game draws it. *Until Dec 16, 2026's fourth build, a stats page with points to spend never held still long enough to be taken, so the second screen stopped updating after a level-up (the owner's bug report).*

## Addresses

The game keeps its state in two places in IWRAM, the Japanese release 0xA4 / 0xA0 bytes further on:

| | `BLRE` | `BLRJ` | |
|---|---|---|---|
| mode (byte) | `0x03001B5C` | `0x03001C00` | play in a level: 1 in most of it, 12 in other parts (Aragorn with Gandalf at Orthanc's foot), so any value but those that follow; 3 with START's menu open, and on SELECT's menu, the language screen, the hero's choice and for about 30 frames as the menu closes; 9 on the studio logos (and 0 or 9 on the title); 0 in the story's pictures and in a level's conversations |
| menu (word) | `0x0300321C` | `0x030032BC` | START's menu object while it's open, 0 otherwise |
| level (word) | `0x03003234` | `0x030032D4` | the level's object, set from a level's start to its end, through its conversations; 0 on the title, its menus and in the story's pictures before a level |

In a level (level set): 3 with the menu pointer set is START's menu; 0, 3 and 9 with no menu (a conversation, SELECT's menu, START's closing) hold the last picture; any other value is play (1 and 12 seen; *until the fourth build only 1 was, so the parts of Isengard where it reads 12 took no pictures at all: the owner's bug report, Dec 16, 2026*). `romxref.py` maps none of them (the code that reads them differs a little); both were found by RAM differences between play and the menu in each release, and checked in a new game (Aragorn, Isengard: play, the menu, Aragorn's conversation about the crebain) and the owner's save (Eowyn, level 101, Rohan's campsite).

The backpack's BG1 holds only the header's title and the chosen item's name and lines, so the second screen's backpack is the page drawn twice: as it is for the header's 18 rows, and without BG1 below them (LOTR-9).

START's menu keeps its page only on the stack, so which page is up is told by the BG layers it's drawn with (masked BGxCNT bits, the same in both releases): the stats page alone has BG3 in 256 colours (BG3CNT bit 7), the backpack BG1 on character base 2 (BG1CNT bits 2-3 = 2); anything else in the menu is the skills. The Rune Forge is the same menu object (mode 3, the menu pointer set) drawn with the backpack's layers, but without the header's L and R buttons: a page with the backpack's layers and no sprite at row 3 in palette 1 in the top left corner for 20 frames is the forge (START's menu draws its buttons a moment after its layers as it opens). SELECT's Game Paused menu is mode 3 with the menu pointer 0. The header's L and R buttons and arrows are sprites in palette 1 along the top rows (priority 0); the backpack's slot cursor is palette 3, priority 1, over the slots, where the items carried are palettes 8 and up. The menu takes no R for a while after each turn, so the hidden copy presses again until the page changes, and takes a picture once it has held still for 16 frames: the whole page for the backpack, the left column (figures and portrait) for the stats, whose abilities' column has the cursor of LOTR-12 and whose header has a line that shimmers. That cursor is BG palette 0's colours 1-3, turned every 4 frames; the abilities' yellow is colours 4-6. The stats' picture is a frame drawn with 1-3 set to 4-6 (tried until the game doesn't turn them during it), its header rows as drawn.

The cheats file (`.cht`) the owner gave has the hero's stats from `0x03003CC6` (strength) and the equipment slots from `0x03003C5C` (USA and Europe), not used by the profile.

## Not covered yet

- **The story's pictures between two levels**: only those before the first level were seen (the level's object 0 there: the logo). If a level's object stays set through those between levels, they'd hold the last picture instead (LOTR-8), not the logo.
- **Dying and the game's end of a level** (a GAME OVER, the level's results, saving between levels): not reached yet; the mode byte's value there is unknown, so the profile's reading of it (the logo for 0 and 9, the last picture for anything else) is a guess there.
- **The Rune Forge in Japan**: the Japanese fixtures are a new game, with no forge reached; the same code reads it.
- **Multiplayer, GCN Link, Bonus Maps and the credits** (Options > Credits): menus off-game, expected to be the logo (LOTR-5), not shot.
- **Other heroes' pages** in a case of their own: Aragorn (new game) and Eowyn (the owner's save) are covered; Gandalf's, Frodo's and the others' pages are drawn by the same code.
- **The European languages other than English and French** on the stats page: the same pages, other words.
- **The unlicensed USA cartridge** No-Intro lists (4 MB, no game code): not in the fixtures and not handled (no profile for it, so no second screen).

## For the merge

**Changelog line** (New games):

- The Lord of the Rings: The Return of the King (USA and Europe, Japan): in a level, the hero's stats page on the second screen, and the backpack while you look at the stats in START's menu yourself; with the contextual toggle on, a press turns between the stats and the backpack.

**Wiki** (`wiki/Supported-games.md`, table and section):

### The Lord of the Rings: The Return of the King

While you play a level, the second screen shows your hero's stats page from the START menu (level, hit and spirit points, armour and abilities), kept up to date. Open the START menu yourself and the second screen shows the page you're not looking at: the backpack while you read the stats, the stats while you're in the backpack or the skills. With the contextual toggle on, a press turns the second screen between the stats and the backpack. The title, the menus and the story's pictures between levels show the game's logo.

Known limitations: dying, the end of a level and the credits haven't been tested yet.
