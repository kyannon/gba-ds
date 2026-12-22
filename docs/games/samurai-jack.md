# Samurai Jack: The Amulet of Time

| | |
|---|---|
| Releases | `AJTE` USA and Europe (one release, in English) |
| Dumps | `AJTE` cartridge `b250366c` (tested) |
| Profile | `src/profiles.c`: the `AJTE` entry |
| Tests | `tests/regress/samurai-jack.json` (`tools/regress.py samurai-jack`) |
| Toggle | `views`, `HELD`: the map and the status figures (SJ-2, SJ-5), both taken together · GEN-14 |
| Status | in testing (branch `game/samurai-jack`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list samurai-jack`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

Jack explores one large connected world, room by room, fighting on the way. SELECT stops the game and shows a map of the rooms he has been in, on a screen of its own, and SELECT again puts it away. A two-screen GBA would have kept that map up while he explores, so that is what the second screen does (Philosophy 1 and 2), as in the Castlevania games, taken as the game draws it (Philosophy 3 and 4). While he has that map open himself, the second screen has the START menu's figures, which he would otherwise have to open another screen for. Nothing is an exception to the Philosophy: taking out the choices and the button names is its rule 2. The owner asked for the map during gameplay and the logo otherwise, then for the figures beside the open map (Dec 21, 2026).

## Rules

**SJ-1. Logo.** The logo is the title screen's sign, SAMURAI JACK in white on its red board with the ™, without the forest behind it, Jack running under it or PRESS START.

**SJ-2. Map during play.** While Jack is exploring or fighting (the bosses too), the second screen shows the game's own map, the one SELECT opens, whole and as the game draws it: the outlines of the rooms he has been in, in each area's colour, the amulet signs, and the room he is in now lit white, at or near the middle. It follows him into the next room at once, and is kept up to date about once a second.

**SJ-3. The logo outside a game.** From power-on through the title, its menus and the save slots, through a new game's opening (the castle, then Jack and the monk talking and walking, until the player has control), from Jack's death through "Do you want to continue?", from QUIT GAME on, and through the ending and its credits, the second screen shows the logo, idle. The map of the game before never stays there.

**SJ-4. The last map stays through what interrupts play.** While someone is talking (their words in the box at the bottom, where SELECT does nothing), in the START menu and its pages, while the game shows an item Jack has been given, and while it asks whether to save, the second screen keeps the map from just before.

**SJ-5. The game's own map: the status figures.** While the player has the map open on the game screen (with SELECT, or MAP in the START menu), the second screen shows the START menu's first screen instead, so the same map is never on both: the time, how much of the game is complete, health and special, and attack and defence for each element, on the game's own plates and red background. Its list of choices (COLLECTED to QUIT GAME, with the blue bar on the one chosen) and the buttons named along the bottom are left out, their plates empty. It's there as soon as the map opens, and the map is back on the second screen as soon as it closes. The game's own map is untouched, and scrolls as ever. (The owner's request, Dec 21, 2026; in the first test build it was the logo.)

**SJ-6. Story pictures: the logo.** While the game shows one of its full-screen story pictures during play, the second screen shows the logo, from the moment the game starts it. As play goes on, the last map is back at once.

**SJ-7. Game screen untouched.** The game screen is the game as it draws itself.

## Addresses

Found from the game's code (the map screen `0x0801FE14`, the loop a room is played in `0x080049C0`, the loop over the whole game that calls it `0x08018AB8`) and by watching them frame by frame through everything the rules name.

- **In a game: `0x03007DD8` = `0x0801902B`** (32-bit). The return address of the loop a room is played in, at its fixed place on the stack: there from the first frame of play to the last, through the rooms' changes, the START menu, the map, an item's message, the save question and the story pictures. Anything else there is another part of the game: `0x08018FE9` a new game's opening, `0x080190DF` on a death and Continue, `0x08018ADB` the title. The byte that looks like it, `0x0200C54C` (1 while a room is played), also goes to 0 for 2 to 4 frames at each change of room, and is 1 in the opening, the ending and the credits. It is read as well, for when to try SELECT; after a continue it comes on while the room still fades in (32 frames), when no press counts, so SELECT is tried up to three times.
- **BG0's layer (a structure of 56 bytes): `0x02001148`** the kind of picture on it: 5 a room, 9 the map, 0 text and the menus, 2 a story picture. Checked in 189 rooms: always 5. Of all the calls that set a layer up (`0x08000EBC`), the map screen's is the only one with 9.
- `0x0200C1D8` the game's save data in RAM ("SJAC"): +0x08 (`0x0200C1E0`) the room, 0 to 190; +0x4C (`0x0200C224`) a bit for each room Jack has been in (what the map draws); +0xAC the door he came in by; +0xB4 (`0x0200C28C`) why the last room ended (1 the ending, 2 Jack died, 3 quit, 5 a room picker left in by the developers, which nothing in the game reaches).
- **`0x0200C2E8`** the story picture to show, not 0 until it has been shown; **`0x0200C2F0`** the item message, the same way.
- The map's own scroll: the room's place from the table at `0x086FA34E` (x, y, halfwords), less 120 and 80, so the room is in the middle. SELECT, START, A or B closes it; SELECT and START go straight back to play, also from the map opened in the START menu.
- The START menu's first screen: BG0 the words and figures, BG1 the plates, BG3 the red background with the plates' shadows drawn in it (so the plates stay, emptied), the blue bar on the choice sprites. It's whole about 20 frames after START, and still from then on.
- The doors: `0x086F9754`, 16 bytes a room, 2 a door (the room it leads to, the door there). With a room and door written at +0x08 and +0xAC, and 0 at `0x0200C54C`, the game walks through that door itself: how the states in rooms far into the game were made from the owner's 100% save.
- `0x0200C548` a pointer to Jack; bit 0 of the halfword at +0x0C, set, kills him.

## Not covered yet

- **Real play far into the game:** the states in later areas were made by sending the 100% save through the game's own doors. How they look was checked, but nobody walked there.
- **A boss fight**, and the conversations around it: the room of the last one was reached, not the fight. A fight with a big enemy in the mines was (its map stays up throughout).
- **The game saving:** the question was reached (SJ-4), not the writing of the save after it.
- **The ending** was reached by telling the game the last fight was over, not by winning it.

## For the merge

Changelog line (New games): "**Samurai Jack: The Amulet of Time:** the game's map on the second screen while you play."

`wiki/Supported-games.md`, the table: `| Samurai Jack: The Amulet of Time | `AJTE` | map | |`

Its section:

### Samurai Jack: The Amulet of Time

While you play, the second screen shows the map SELECT opens, with the room you're in lit up in the middle. It follows you from room to room. During conversations, in the START menu and when the game asks about saving, the map from just before stays up. The logo shows at the title and through the story scenes. While you have the game's own map open, the second screen shows the START menu's figures instead: time, completion, health, special and status.

`docs/games/README.md`, the table: `| [Samurai Jack: The Amulet of Time](samurai-jack.md) | SJ | `AJTE` |`
