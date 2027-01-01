# Duke Nukem Advance

| | |
|---|---|
| Releases | `AD9E` USA · `AD9P` Europe (English, French, German, Italian) |
| Dumps | `AD9E` cartridge `06570282` (tested) · `AD9P` cartridge `dc7dab56` (tested) |
| Profile | `src/profiles.c`: the `AD9E` entry; `AD9P` is a variant of it (`duke_eur`: its logo after the language screen); what it needs is in `src/duke.inc` |
| Tests | `tests/regress/duke-nukem-advance.json` (`tools/regress.py duke-nukem-advance`) |
| Toggle | `none`: one picture, the MAP page (GEN-14) |
| Status | new in v2.0; tried on the device four times (Dec 28, 2026), the two-stick controls on Android; good |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list duke-nukem-advance`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

The game keeps its map and its objective two steps away, in START's menu. That page is what the second screen shows: where you are, and what to do next. The health, the ammunition and the rest of the HUD go there too (the owner's choice, Dec 28, 2026): the page's top corners are empty, so they keep the places and the size they have in the game.

## Rules

**DNA-1. Logo.** The logo is the title's DUKE NUKEM ADVANCE with its two signs, without PRESS START.

**DNA-2. In a level: the MAP page.** While you play, the second screen shows START's MAP page: the walls you have seen, Duke's face where you are, and the objective under it. It's taken again about every two seconds, once it has stood still. It stays through a conversation, as bright as in play: it fades to black and back with the game as the conversation opens and closes, no more (until Jan 1, 2027 it stayed nearly black till the conversation ended).

**DNA-3. Your own MAP open: the logo.** While MAP is on the game screen, the second screen shows the logo.

**DNA-4. Paused: the page stays.** While START's menu is open, the second screen keeps the last page.

**DNA-5. Everywhere else: the logo.** The title, the menus, the story pictures and a level's end show the logo. So does a conversation before the first page has been taken, as a level starts: after a level, or trying one again, too (until Jan 1, 2027 the screen was black there from the second time on).

**DNA-6. Two-stick controls.** With **FPS** under Controls (GEN-38): the left stick walks and sidesteps; the right stick turns; R1 fires; the bottom and left buttons jump; the top and right buttons, L1 and SELECT take the next weapon (the game has one weapon button, which goes one way). It works with each of the game's four control settings.

**DNA-7. The HUD on the page.** The health and shield at the left and the ammunition and items at the right leave the game screen and are in the page's top corners, at the size and place they have in the game. The key cards you hold are lit in their frame there, under the ammunition (until Jan 1, 2027 each one's light stayed on the game screen, and its place in the frame was dark). They stay while the game is paused and through a conversation.

**DNA-8. The view fills the corners.** The game doesn't draw its view under its own HUD, so with the HUD gone old pieces of picture stayed in those corners. GBA DS switches off the routine that marks them as covered (in memory, while the game runs on two screens; never in the ROM file, a save or a state), and the game draws its view there as everywhere else. It draws about 5% fewer pictures a second for it. An exception: GBA DS changes nothing in the game being played otherwise (GEN-2); the owner's choice (Dec 28, 2026).

## Addresses

The same in both releases, but for the menu's.

- The HUD is sprites with their tops in rows -8 to 28, in palettes 11 and 15 (USA) or 5 and 9 (Europe). A key card's light is a 16x16 in a palette of its own, at 191, 207 or 223,28 (red, blue, yellow).

- `0x030000C0` (a byte): what the game shows: 1 play, 2 MAP, 3 a menu, a story picture or the title, 4 a conversation.
- `0x030011C8`: the menu that is up (a pointer), 0 in play; START's is `0x08030724` (USA), `0x080338E0` (Europe).
- `0x0802039C` (USA), `0x08020580` (Europe): the routine that marks the columns under the HUD as drawn down to its edge, in the table at `0x03002730` (120 columns of two pixels), once a picture (DNA-8).
- The game's fades are all BLDY's (`BLDCNT` 0x00FF), 0 to 15. A level opens black, with 8 frames of play (`0x030000C0` at 1) before its conversation, the HUD's sprites not up yet.
- `0x03001344`: the level's data (a pointer), 0 until the first level.
- `0x03000EA5` (a byte): the control setting, 0 Standard to 3.

## Not covered yet

- **Options opened from START's menu** shows the logo, as the main menu's Options does: the two are the same screen to the profile.
- **Europe's later levels**: a recorded run of the USA's release (Jan 1, 2027) plays every level to the credits; Europe's has the same HUD in other palettes, and was played in level 1.
- **Speed on the device.** Each picture takes about 60 frames of a second copy of the game, which draws its 3D view for some of them. If play slows down, the time between pictures (`interval`) is what to change.
