# Mega Man Battle Network 6 (Cybeast Gregar and Cybeast Falzar; Rockman EXE 6: Dennoujuu Gregar and Dennoujuu Falzar in Japan)

| | |
|---|---|
| Releases | `BR5E` Cybeast Gregar, USA · `BR6E` Cybeast Falzar, USA · `BR5P` Cybeast Gregar, Europe · `BR6P` Cybeast Falzar, Europe · `BR5J` Dennoujuu Gregar, Japan · `BR6J` Dennoujuu Falzar, Japan |
| Dumps | `BR5E` cartridge `79452182` (tested), Virtual Console `e7e546fe` · `BR6E` cartridge `dee6f2a9` (tested), Virtual Console `c2a21be3` · `BR5P` cartridge `25c29efb` (tested), Virtual Console `bb62f987` · `BR6P` cartridge `13183967` (tested), Virtual Console `8104e85a` · `BR5J` cartridge `6285918a` (tested), Virtual Console `d0fdbefb` · `BR6J` cartridge `2dfb603e` (tested), Virtual Console `36c9dd6f` |
| Profile | `src/profiles.c`: the `BR5E` entry (`mmbn6_compose`, `mmbn6_virt`, `mmbn6_live_view`); variants `BR6E`, `BR5P`, `BR6P`, `BR5J`, `BR6J` (their logos; Japan's own blocks: `mmbn6_jpn`) |
| Tests | `tests/regress/mmbn6.json` (`tools/regress.py mmbn6`) |
| Toggle | `none` |
| Status | in progress on `game/mmbn6` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list mmbn6`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

The rules follow [Mega Man Battle Network 4](mega-man-battle-network-4.md)'s: the PET, battles and the net are built the same way (the same engine). What's different: the PET's MegaMan screen is called STATUS, and START's menu has one box holding HP, ZENNY and BUGFRAGS where the fourth game has a box for each. Gregar and Falzar play the same; their titles differ (Gregar's blue, Falzar's red).

How it fits the [philosophy](../../wiki/Philosophy.md): MegaMan's HP, his look and his buster are shown outside a battle only on the PET's STATUS screen, and the money and bug frags on START's menu, a few button presses away (principle 2: information the player would otherwise find in a menu). Both are the game's own screens, opened on the hidden copy (principles 3 and 4). The STATUS screen's NAVIGATOR box is a menu with a cursor and MegaMan's face, so it's left out (principle 2: nothing to act on), as is its arrow to the next page (a prompt). Battles are left as the game plays them, on the game screen. Exceptions (see Exceptions): as in the earlier games, on the net, a map of the area, which the game doesn't have, with MegaMan's head marking where he is; and START's one box split in two, its HP part left out, so its ZENNY and BUGFRAGS parts fit side by side under the STATUS screen.

## Rules

**MMBN6-1. Logo.** On the title and its file menu, on the game over screen (from the moment it comes up, MegaMan's status forgotten) and until MegaMan's status is first taken (MMBN6-2), the second screen shows the logo: the title's lettering (MEGAMAN 6 BATTLE NETWORK with CYBEAST GREGAR or CYBEAST FALZAR, the emblem at its left; in Japan ROCKMAN EXE, ロックマン エグゼ 6 with 電脳獣 グレイガ or ファルザー), cut out of the title's backdrop (its gradient and the cybeast behind the lettering) along its outline, without PRESS START or the copyright line.

**MMBN6-2. MegaMan's status, money and bug frags.** Walking about with Lan in the real world, and in battles (MMBN6-4; walking about on the net: the area's map, MMBN6-6), the second screen shows the PET's STATUS screen (START, MegaMan) with the money and bug frags from START's menu:
- at the top, the STATUS screen as the game draws it: its title bar (STATUS), MegaMan's HP as it is now and its maximum, MegaMan as he looks now in his box, and the BUSTER box (Attack, Speed and Charge with their levels, and his charged shot). The green arrow at its right edge (the way to the screen's next page) is left out, the screen's own green there;
- below them, where the game has its NAVIGATOR box (MegaMan's face and his menu: NaviCust, Records), the screen's own green as the game draws it under that box, and on it two pieces of START's box, as the game draws it there (its light outline, rounded corners and shadow): its ZENNY part at the left, under MegaMan's box, and its BUGFRAGS part at the right, under the BUSTER box, each closed above and below with the box's own top and bottom edges. The box's HP part is left out (the STATUS screen has his HP).

They're opened in the background on a silent copy of the game about once a second, and at once when MegaMan's HP or its maximum, the area or the money changes (back from a battle, a recovery, another area, a shop). Your game is never paused.

**MMBN6-3. Elsewhere, the last picture.** In conversations and scenes, in START's menu and the PET's own screens (the STATUS screen open in the game too), shops, chip traders, e-mail and the Comm menu, saving, and while jacking in or out and warping, the second screen keeps the last picture: MegaMan's status (MMBN6-2) in the real world, the area's map (MMBN6-6) on the net. Back from a battle, the status is taken again at once and the map made again.

**MMBN6-4. Battles: on the game screen; MegaMan's status on the second.** A battle plays on the game screen as the game draws it: the field, MegaMan's HP, his emotion window, the custom gauge, the custom screen with its chips and cursor, the enemies' names, and the results. The second screen shows MegaMan's status (MMBN6-2) as it was when the battle began, but for the chip's description while chips are being chosen (MMBN6-7), on the net too (in place of the map): his HP there is the HP he went in with, his HP in the battle being the game's own, on the game screen; it's taken again as the battle ends. A battle with no status taken before it (a save state loaded in a battle) shows the logo.

**MMBN6-5. One screen.** With one screen, the game plays as it is.

**MMBN6-6. On the net, the area's map.** As the earlier games' (MMBN4-6): walking about on the net, the second screen shows a map of the area MegaMan is in, at a third of its size, centred on MegaMan and following him as he walks, but stopping at the area's edges (an area smaller than the screen sits in its middle): the area's paths, panels and raised parts as the game draws them, on black (on a homepage, on its patterned floor, which the game draws on the same layer as the net's backdrop and which fills the map), drawn by a silent copy of the game, which the game redraws a whole screen at a time wherever its camera is put. Left out: the net's backdrop behind them (a layer that fills the whole screen), Navis, viruses, Mystery Data, link mats and other sprites, anything that animates. Where MegaMan is, his head marks the spot, at the game's own size: his standing sprite facing the camera, cut off at his chin, in his current colours. It never animates or turns, and only moves with him. The map is whole as soon as MegaMan arrives in an area and is made again each time he does: half a second after he arrives (MegaMan's status until then). It stays up in conversations and the PET's menus on the net; in battles, MegaMan's status instead (MMBN6-4), and the map again after. The game screen keeps the HP box the game draws at its top left there.

**MMBN6-7. Choosing chips: the chip's description on the second screen.** While the custom screen is up in a battle, from when it has slid in until OK is pressed and it slides out, the second screen shows the description of the chip under the cursor: the box R brings up in the game, on its own, in the middle of the second screen, on black. The box's green arrow (its "press A" mark: every chip's description is one page) is left out. It follows the cursor: on another chip, that chip's description a few frames later (taken from a copy of the game with R pressed; your game is never paused or sent R). With the cursor on OK or ADD (no chip to describe), the last chip's description stays. As the custom screen slides out and the fighting starts, MegaMan's status again (MMBN6-4), and the next custom screen shows the descriptions again. R in the game still shows the box on the game screen too, so while you hold it up it's on both screens. With one screen, nothing changes (MMBN6-5).

## Exceptions

- **MegaMan's head on the net's maps (MMBN6-6).** As in the earlier games (approved for them Nov 10 and Nov 29, 2026): a marker, not a second MegaMan to steer, from his standing sprite facing the camera, never animated or turned.
- **The net's maps, drawn by the game wherever its camera is put (MMBN6-6).** As in the fourth game: the game's pictures at a third of their size (principle 1), and a screen the game never draws, put together from what the game draws wherever its camera is put (principles 3 and 4); it earns its place because the net is a maze of look-alike paths and the game gives you no map of it. Only the game's own tiles and colours, drawn by the GBA's own graphics hardware on a copy of the player's own game.
- **START's box split in two (MMBN6-2).** The game's one box (HP, ZENNY, BUGFRAGS) is 78 rows tall and doesn't fit under the STATUS screen whole; its ZENNY and BUGFRAGS parts, each closed with the box's own top and bottom edges, are put side by side, its HP part left out (the STATUS screen shows it): a game window rearranged from its own pieces (principle 4), as the fourth game's two boxes are placed.

## Not covered yet

The owner's GameShark saves: a finished game in Cybeast Gregar, USA (Lan's room) and in Cybeast Falzar, Europe (Central Hall); the opening scene in Gregar, USA (used as a scene) and in Gregar, Japan. Gregar, Europe doesn't take the USA saves; Falzar, USA and both Japanese releases have no save but new games. New games (from the title, A about every 8 frames for 8,000 frames) reach Lan's room in every release; there the story doesn't let him jack in yet ("let's check out the town first"), so the net states of the new games (and Falzar, Europe's) are reached by poking the game's own warp to Central Area 1 (the one Lan's homepage uses; see Addresses): MegaMan arrives as he does by the link. Random battles are reached by poking the step counter near a check and walking; MegaMan's HP at 1 for the game over is poked too. Each case says so.

Not tried: other areas of the net (Lan's homepage and Central Area 1 only), other homepages, the Undernet, boss battles, Cross Fusion and Beast Out in a battle, the Cybeast's own battles, the custom screen's Cross Select and ADD with the cursor on them, the credits, link battles and the Comm menu, a battle won (the status taken again after it, MMBN6-3/-4). The Virtual Console dumps (Dumps row) aren't in the fixtures; they're expected to play the same.

## Addresses

The engine is the fourth game's; dism-exe/bn6f (a disassembly of Cybeast Falzar, USA) names most of it. The toolkit's blocks are fixed in BN6 (`RandomizeExtraToolkitPointers` zeroes its offset), but everything is still read through the toolkit's pointers. USA and Europe have the same RAM addresses; Japan's are the same but for the cutscene state and the warp (below).

| What | Where / value |
|---|---|
| Toolkit | `0x020093B0` (r10): +0 the main mode's address, +0x0C the camera, +0x10 the cutscene state, +0x14 the warp, +0x18 the battle, +0x34 the PET's screens, +0x3C the game state, +0x40 the step block, +0x74 the Navis' stats |
| Main mode | `0x0200A480` (byte): 0 the title and file menu, 4 the game (walking about, scenes, START's menu, battles: see the game state), 0x14 game over, 0x28 a PET screen (STATUS, Folder...), 0x2C a shop, 0x34 a chip trader, 0x48 e-mail |
| Game state | `0x02001B80` (toolkit +0x3C): +0 its own mode (0 arriving in a map, 4 walking about, 8 a battle starting, 0x0C a battle, 0x10 and 0x14 warping), +4 the area (byte; 0x80 or more on the net: Lan's homepage 0x88, Central Area 0x90), +5 the sub-area |
| Navi stats | `0x020047CC` (toolkit +0x74; 0x64 bytes a Navi, MegaMan first): +0x40 HP, +0x42 its maximum (what STATUS prints) |
| Money | (in the save block: see the profile's `mmbn6_virt`) |
| Step block | `0x02001C04` (toolkit +0x40): +0x12 the steps on the net (a random battle may start at each 0x40), +0x14 the steps at the last check |
| START's menu | `0x0200DF20`: its state (+0: 4 open), its cursor (+4: 0 ChipFolder, 1 SubChip, 2 Library, 3 MegaMan, 4 E-Mail, 5 KeyItem, 6 Comm, 7 Save). Its box on the right (HP, ZENNY, BUGFRAGS) is sprites: x 136-223, rows 24-101 with its shadow; its top edge rows 24-26, HP rows 27-48, ZENNY rows 51-72, BUGFRAGS rows 75-96, its bottom edge rows 97-101 |
| PET screens | `0x02009A30` (toolkit +0x34): which (+0, 0x0C STATUS), its step (+1, 4 open) |
| STATUS screen | BG1 the title bar and the green; BG2 the HP box, MegaMan's box and the BUSTER box's frames; BG3 the BUSTER box's text; sprites MegaMan and the arrow to the next page (x 232-240, rows 52-60) and the NAVIGATOR box's face and text; BG0 the NAVIGATOR box (rows 96-154). Its top (rows 0-93) is everything above that box |
| Camera | `0x02009980`: cameraX (+4), cameraY (+6), the player's position pointer (+0x14: `0x02009F5C` walking about on the net, x, y, z as 16.16), bounds (+0x18 x lower, +0x1C x upper, +0x20 y upper, +0x24 y lower, 16.16). camera = (x + y, (y - x) / 2), as the earlier games' |
| The net's maps | the paths are BG2, raised floors and walls BG1, the backdrop BG3; on a homepage (area 0x88, any sub-area) BG3 is its patterned floor, kept |
| Warp | `0x02011BB0` (Japan `0x02011FB0`): +0x10 a warp asked for, +0x11 its index (from 1), +0x12 its kind, +0x14 the warp table; the game state's mode 0x10 makes it. Lan's homepage's warp to Central Area 1 is `0x0806CEA0` in Gregar (USA, Europe), `0x0806C024` in Falzar, USA, `0x0806E918` in Gregar, Japan |
| Custom screen (MMBN6-7) | `0x020364C0`: +0 4 while it's up, +1 its step (4 the chips, 0x18 R's description, 8 going, 0x14 fighting), +7 the cursor (0-4 the chips, 0x0A OK) |

## For the merge

- Changelog (New games): **Mega Man Battle Network 6** (Cybeast Gregar and Cybeast Falzar, USA and Europe; Rockman EXE 6 in Japan): walking about, MegaMan's status (HP, his look, his buster) with your money and bug frags; on the net, a map of the area with MegaMan's head marking where he is; while you choose chips, the chip's description.
- Wiki, `wiki/Supported-games.md`: a table row (Mega Man Battle Network 6 (Cybeast Gregar and Cybeast Falzar; Rockman EXE 6: Dennoujuu Gregar and Dennoujuu Falzar in Japan) | `BR5E` `BR6E` `BR5P` `BR6P` `BR5J` `BR6J` | MegaMan's status (HP, his look, buster) with your money and bug frags, in battles too; the chip's description while you choose chips; on the net, a map of the area) and the section:

  ### Mega Man Battle Network 6

  Cybeast Gregar and Cybeast Falzar, the USA and European releases, and Rockman EXE 6: Dennoujuu Gregar and Dennoujuu Falzar in Japan.

  Walking about in the real world, the second screen shows the PET's STATUS screen, kept up to date about once a second (and at once when your HP, money or area changes): MegaMan's HP, MegaMan as he looks now, and his buster's Attack, Speed, Charge and charged shot. The screen's own menu (NaviCust, Records) and its arrow to the next page are left out, and in their place, on the screen's green, are the ZENNY and BUGFRAGS parts of START's menu box.

  On the net, the second screen shows a map of the area you're in, at a third of the game's size, centred on MegaMan and following him, stopping at the area's edges; his head, facing you, marks where he is. Navis, viruses, Mystery Data and the net's backdrop aren't on it; a homepage's patterned floor is. Battles play on the game screen as the game draws them; the second screen shows MegaMan's status as it was when the battle began. In conversations, scenes, the PET's menus and shops it keeps the last picture; at the title and on the game over screen, the logo.

  While you choose chips in a battle, the second screen shows the description of the chip under the cursor, in the box R brings up in the game, on its own in the middle of the screen; it follows the cursor, keeps the last chip's description with the cursor on OK, and gives way to MegaMan's status once the fighting starts.

  Known issues: boss battles, Cross Fusion and Beast Out, the Cybeast's battles and link battles haven't been tried; on the net only Lan's homepage and Central Area 1 have been tried.
- `docs/games/README.md`: the table row (Mega Man Battle Network 6 ... | MMBN6 | `BR5E` + 5).
- `wiki/Philosophy.md`: its exception (the maps of the net with MegaMan's head; START's box split in two) was added on the branch; nothing more at the merge.
