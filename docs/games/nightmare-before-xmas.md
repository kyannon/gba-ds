# The Nightmare Before Christmas: The Pumpkin King

| | |
|---|---|
| Releases | `BNCE` USA and Europe (one ROM: English, French, German, Spanish, Italian; a language list before the title) · `BNCJ` Japan |
| Dumps | `BNCE` cartridge `3c247c14` (tested) · `BNCJ` cartridge `9f16857d` (tested) |
| Toggle | `none` (one picture in each situation: the map; START's screen only where no map comes up) |
| Profile | `src/profiles.c`: the `BNCE` entry (`nbc_compose`); variant `BNCJ` |
| Tests | `tests/regress/nightmare-before-xmas.json` (`tools/regress.py nightmare-before-xmas`) |
| Status | supported (game branch `game/nightmare-before-xmas`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list nightmare-before-xmas`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Rules

**NBC-1. Logo.** The logo is the title's lettering alone: "Tim Burton's The Nightmare Before Christmas" with, in the USA and European release, its orange "The Pumpkin King" bar, and in the Japanese release its katakana subtitle under the white lettering. The moon to its left, "Press Start", the title's menu and the copyright line are left out.

**NBC-2. The map in play.** While Jack is free to move (in any room of any area), the second screen shows the area's map as the game draws it when SELECT is pressed: the whole screen, the area's name on its banner at the top, the rooms over the area's own backdrop, and Jack's head on the room he's in. It's opened on the hidden copy about once a second, so it follows Jack from room to room without the player opening it. The head grows and shrinks and goes out now and then on the game's map; on the second screen it's always taken at its full size.

**NBC-3. START's screen where there's no map.** If SELECT doesn't bring up a map where START's screen opens, the second screen shows START's screen instead, as the game draws it: Pick-ups and Extras, the Mayor's hint for what to do next and the pick-up count, without the menu's cursor. *By hand: no such place has been found. The game refuses SELECT and START in the same situations (a conversation, a room change, and two of Jack's own states), so the map has come up everywhere START's screen does. If the owner finds a place where only START works, a state of it becomes this rule's case.*

**NBC-4. Last picture stays.** Where neither SELECT nor START does anything in play (a conversation, its text box over the level, and the moments Jack can't be stopped, such as going through a room's edge into the next), the last picture stays. Before the first, the logo.

**NBC-5. The game's own map and START screen.** With the map or START's screen open on the game screen, the second screen shows the logo rather than the same screen twice. As the player closes it, the last picture comes back at once and goes on following Jack.

**NBC-6. The logo off-game.** The second screen shows the logo, and no captures are tried, on the language list, the title and its menus (Start Game, Mini Game, Option), the file screen, the story's pictures, the minigames (their menu and the games themselves), the stages seen from behind Jack as he runs into the screen (the Graveyard's tunnel after the talk at the coffin: neither SELECT nor START does anything there), and from the blow that takes Jack's last health through the Game Over screen; the map is taken again once Continue puts him back in play.

**NBC-7. The game screen.** Nothing leaves the game screen: Jack's head and health bar stay in the bottom right corner.

## How it was checked

Both releases were played from power-on in the harness: the language list (USA and Europe), the title, a new game's file screen and story, then the first rooms of Halloween Town Square, its first conversation, its doorways and room changes, the map and START's screen opened in the game, Jack's death and the Game Over screen (his health set to 1 in memory, then hit in play), and a minigame (Bone Breaker, opened with the cheat file's "Unlock All Minigames", 0x02000137 set to 0xFF). The later areas were reached by memory: the area word of the current location (below) set to 3, 4, 5 or 6 as a room change starts puts Jack in that area's first room, as he'd arrive by its door; from there each was played (random input in the harness) through its rooms, its conversations, the Graveyard's tunnel stage and a death. Dr. Finkelstein's Lab, the Graveyard, the Pumpkin Patch and Oogie's Lair (the Tree House, ツリーハウス, in Japan) were reached that way in both releases. The code that opens the map and START's screen was read in both ROMs (see the table below): the same checks guard both.

## Addresses

The same offsets in both releases; the Japanese release's IWRAM words are 4 lower. EWRAM is the same in both.

| What | `BNCE` | `BNCJ` |
|---|---|---|
| The play scene's object (word; 0 off-game: the title, the file screen, the story's pictures, the minigames) | `0x03006EC8` | `0x03006EC4` |
| The mode (word): 1 in play (also with the map or START's screen up), 5 a conversation, 6 Jack falling apart, 8 a room change or the Game Over screen, 0 between rooms. It's the game's manager object's +0x30B8 (that object at `0x03003E14` in `BNCE`) | `0x03006ECC` | `0x03006EC8` |
| The scene's fade (its byte +0x18): 0 in play, counting up to 0x1F as the game fades out to the map or START's screen | | |
| Jack's object (word, `0x0200062C` in both): his state at +0x58 (0x0E and 0x10: no SELECT or START), his health the byte `0x0200062E` (5 at the start, 0 from his last blow through the Game Over screen) | `0x03007118` | `0x03007114` |
| The set-mode code: mode 3 START's screen, 4 the map, 5 a conversation; 3 and 4 refused alike when the mode is 5 or Jack's state is 0x0E or 0x10 | `0x080B1814` | `0x080B1908` |
| The map's display: mode 0, every BG layer, sprites in 2D mapping (DISPCNT `0x1F00`), some 27 frames after SELECT, then a fade in of 30 more. START's screen: BG0, BG2, BG3 and sprites in 1D mapping (`0x1D40`). Play always has 1D mapping | | |
| The map's marker: Jack's head, one 16x16 sprite in palette 1, cycling its tiles 1 (full size, 18 frames), 3, 5, then hidden for 20 frames, about 66 frames in all | | |
| START's screen's cursor: an 8x8 sprite in palette 1 at x 10, bobbing between y 18 and 19 | | |
| The current location (the level table's indexes): area (word: 1 Halloween Town Square, 2 Jack's House, 3 Dr. Finkelstein's Lab, 4 Graveyard, 5 Pumpkin Patch, 6 Oogie's Lair; 0 a test level with a black map), then the sub-area (byte, always 1) and a room byte at +4 and +5; rewritten after each room change. Set as a room change starts, the area moves Jack to that area; the room byte has no effect | `0x03007D48` | `0x03007D44` |
| The level table (areas, then sub-areas, then rooms: 58, 43, 42, 88, 65, 82) | `0x08134360` | |
| The location saved with the game: Jack's health and other counts, then area and room at +0x0C and +0x0D (`0x02000034`) | `0x02000028` | |
| Visited rooms: a bit each from `0x02000044` (the map reads them) | | |
| The camera's zone in a room (half, `0x020006E8`): changes within rooms too, so not used to follow Jack from room to room | | |

## Not covered yet

- Jack's House: setting the area to 2 leaves the game loading forever (every room), so it hasn't been seen; its map is taken to work as the other five areas' do.
- The bosses, the Pumpkin King's form, saving and the ending's credits haven't been seen. The Graveyard's tunnel stage may be a boss's; it gets the logo either way.
- The tunnel stage was reached in the USA and European release only.
- NBC-3 has no case: no place was found where START works and SELECT doesn't (see the rule).
- Jack's states 0x0E and 0x10 (no SELECT or START) weren't seen in play: what they are isn't known.
- A room change starts no capture of its own (GEN-6): the map follows Jack at the next refresh, about a second later. No byte holding the room was found yet.
- The minigames were opened with the unlock cheat, not earned.

## For the merge

- Shared code: none. Everything is in the game's own profile (`nbc_compose`, `nbc_virt`, the `BNCE` entry and the `BNCJ` variant).
- Changelog (New games): The Nightmare Before Christmas: The Pumpkin King (USA and Europe, Japan): in play the second screen shows the area's map, following Jack from room to room; the logo on the title, the menus, the story, the minigames, the stages seen from behind Jack and the Game Over screen.
- Supported games table: `| The Nightmare Before Christmas: The Pumpkin King | `BNCE` `BNCJ` | in play: the area's map | |`
- Supported games section: the USA and European release (one ROM, five languages) and the Japanese release; five of the six areas' maps (Jack's House not seen), conversations, room changes, the Graveyard's tunnel stage, the Game Over screen and a minigame. Known issue: the map follows Jack about a second after a room change.
- Philosophy: no exceptions.
