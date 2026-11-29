# Car Battler Joe (Gekitou! Car Battler Go!! in Japan)

| | |
|---|---|
| Releases | `ACBE` USA · `ACBJ` Japan |
| Dumps | `ACBE` cartridge `ea0a1b94` (tested) · `ACBJ` cartridge `321b19b6` (tested) |
| Profile | `src/profiles.c`: the `ACBE` entry (`cbj_pages`, `cbj_virt`); `ACBJ` is a variant of it (its logo mask: `cbj_jpn_logo`), the same code |
| Tests | `tests/regress/car-battler-joe.json` (`tools/regress.py car-battler-joe`) |
| Toggle | `pages`: the Machine and Player status windows, in turn (CBJ-3) · GEN-14 |
| Status | in testing on the branch `game/car-battler-joe` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list car-battler-joe`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Asked what the game would have put on a second GBA screen: Car Battler Joe is half an RPG, played on foot in towns, and half car combat, played in a top-down arena. On foot, what the player keeps opening START for is **Status**: the **Machine** window (the car's name, its chassis, engine and body, its three weapon slots and its MaxHP) and the **Player** window (Joe's licence rank, gems, level, EXP and EXP to the next level), with the money box the menu shows beside them. In a battle, the game draws its own **radar** (where the enemies are), **HP** and **SP** meters in the bottom corner of the arena, over the place where enemies come from.

- **On foot: the two Status windows, in turn (Philosophy, 2 and 3).** Both are the game's own windows, opened on the hidden copy (START, Status, Player or Machine) and taken as they are. Neither fits on one screen with the other (they are 104 and 88 rows high), so they take turns, five seconds each, as Fire Emblem's status pages do. The money box goes with the Player window, above it (the owner's choice, Nov 29, 2026).
- **In a battle: the radar and meters move over (Philosophy, 1 and 2), the radar twice as big (an exception, 6).** The radar is a map of the arena: information, read at a glance, which the second screen has room for. Moved there, it no longer covers the arena's corner. The meters go with it, as Mario & Luigi's do, to the top; the radar is drawn twice its size in the middle below them, with no logo (the owner's choice, Nov 29, 2026), as Final Fantasy VI Advance's minimap and Mario Kart's course map are. The dots on the radar for enemies in its range are part of it; the green arrows at the game screen's edge that point at enemies off screen (they pass the radar's corner too), the white arrows that point the way on a course, the flag boxes, the cars and the shots stay on the game screen.
- **Nothing to act on (Philosophy, 2).** The START menu's list, its cursor and G-COM's box and message under it are left out: only the windows and the money box are taken. If the game itself has a Status window open, the second screen shows the other one.
- **The money box on both screens (an exception to "nothing twice", 6).** The owner asked for the money box to stay above the Player window whether or not the START menu, which shows it too, is open (Nov 29, 2026): it is the one figure the player looks up most, and a second screen that changed with the menu read as flickering.
- **The game's own windows only (Philosophy, 4).** Each window is taken alone, on black, without the town behind it: its own rounded corners show as black, as the windows of other games on the second screen do. Placing the money box above the Player window is "placing two of the game's own windows together", not a rearrangement.

Left for later: the destination map between towns (a screen of its own, where the second screen keeps the last Status windows: CBJ-6) and the driving stages between towns (battles' engine: CBJ-5 should hold there too) haven't been reached in testing yet; see "Not covered yet".

## Rules

**CBJ-1. Logo.** The logo is the title's lettering, cut from the title picture it's painted into: CAR BATTLER JOE with its badge (USA), and 激闘! カーバトラー GO!! with its badge (Japan), without Joe, his fist where it reaches the lettering's top right corner, the stars, the burst behind, PRESS START (USA) or スタートボタンをおしてね! (Japan) and the copyright lines.

**CBJ-2. Title and naming: the logo.** From power-on through the company logos, the title, the START menu (Begin New Game, Battle League, Settings), the opening movie and the naming screens (Joe's, G-COM's), the second screen shows the logo and drops any picture from a game played before. No captures are tried. Told by the game's screen number (the byte at 0x03001AC4, the one TCRF's debug-menu code sets).

**CBJ-3. On foot: Machine and Player, in turn.** Walking about in a town or a building, the second screen shows the game's Machine window, then its Player window, five seconds each (Machine first), each in the middle of the screen; the Player window has the money box above its right end (the box's right edge at the window's), the Machine window none. Both are opened on the hidden copy at every refresh (START, Status, then Player, B, then Machine) and taken once they've held still, so a new part, a level-up or money spent shows at the next refresh; a battle's end, a conversation or shop closing and a menu opened or closed in the game take them again at once (GEN-6). The contextual toggle (GEN-14) turns between the two by hand.

**CBJ-4. No prompts.** The START menu's list and cursor, the Player / Machine choice and G-COM's portrait and message box are left out: each window is taken alone, drawn without the town and sprites behind it, on black.

**CBJ-5. Battles: the radar and meters on the second screen.** While a battle's (or a practice's) radar, HP and SP are drawn, they leave the game screen. On the second screen, on black with no logo, HP and SP are at the top, centred, at their own size, and the radar is twice its size in the middle below them (its bottom at row 134), clear of the meters. The dots on the radar for enemies in its range go with it, drawn over it as the game draws them. The green arrows pointing at enemies off the game screen always stay on the game screen, also when one is at the radar's corner (the owner's report, Nov 29, 2026: they showed on the radar); so do the flag boxes on a practice course and everything else in the arena, where the radar no longer covers them. *An exception (Philosophy, 6): the radar drawn twice as big.* While the battle shows a message (the game takes the radar and meters off for it) and through the battle's end, the last picture of them stays; before the first in a battle loaded from a state with a message up, the last Status windows (or the logo).

**CBJ-6. Conversations, shops, scenes and the map between towns: the last pages stay.** Wherever START opens nothing (a conversation, a shop, a scene, the map where the next destination is chosen, the fades between places), the last Machine and Player windows stay and keep turning; before the first, the logo. *By hand: the destination map hasn't been reached in testing.*

**CBJ-7. A Status window or the START menu open in the game.** With the START menu (or one of its pages: Item, LRG cargo, Overdrive, Switch WPN, Settings) open on the game screen, the second screen shows both windows as in CBJ-3, the money box above the Player window too, though the menu shows it (*an exception, Philosophy 6, the owner's choice*). With the Player window open there, the second screen shows the Machine window alone; with the Machine window open, the Player window alone, with the money box. The hidden copy closes the game's menu with B before opening its own. Closing it takes both windows again at once (CBJ-3).

**CBJ-8. The game screen.** Outside battles the game screen is as the game draws it. In battles, only the radar, its markers and the meters leave it (CBJ-5).

## Addresses

Both releases: the screen number is the byte at 0x03001AC4 (TCRF's debug menu code writes it). USA: 0x00 power-on, 0x08 Natsume, 0x09 JVC, 0x0A Ancient, 0x04 the title, 0x05 its menu, 0x0B the opening movie, 0x25 naming, 0x10 on foot, 0x0F a battle. Japan: 0x08 and 0x09 its two company logos (no Natsume screen), 0x04 and 0x05 as in the USA, 0x0A the movie, 0x24 naming, 0x0F on foot, 0x0E a battle. The windows are on BG1 (map at 0x0600E800): a window's top row has its top-left corner tile 0x110 at column 1 and its top-right corner 0x111 at column 26 (Machine), 20 (USA's Player; Japan's 17), 13 (USA's menu; Japan's 11). On foot with nothing open, BG1's map is empty. In a battle, the HP label is tile 0x129 at row 18, column 8; a message box replaces it. The radar's dots for enemies in its range are sprites with tile 575 (8x8), palette 2, priority 1. The green arrows at the screen's edge pointing at enemies off screen have the same palette and priority but tile 558 (16x16), and stay on the game screen.

## Not covered yet

- **The destination map and the driving stages between towns** come after the first driving practices, which these tests haven't got past; the rules above (CBJ-5, CBJ-6) are what should happen there, to be checked on the device.
- **Battles with weapons, later towns and later windows** (more parts, gems, a licence rank) are the same windows with other text; they haven't been tried.
- **A conversation's own menus** (yes / no, a shop's list) keep the last pages (CBJ-6); none has been tried yet.
- **The battle's results and a game over** have no case.

## For the merge

- Changelog (New games): Car Battler Joe (USA; Gekitou! Car Battler Go!! in Japan): on foot, the second screen shows the car's Machine status and Joe's Player status (with the money box) from the START menu's Status, in turn; in a battle, the HP and SP meters move there from the arena's corner, with the radar twice as big below them; the title shows the game's logo. Not tried yet: the map between towns and the driving stages.
- Philosophy page, "Current exceptions include" (wiki/Philosophy.md): `  - Car Battler Joe's battle radar, the game's own corner radar taken off the game screen and drawn twice as big on the second, under its HP and SP meters;` and `  - Car Battler Joe's money box kept above the Player status window on the second screen even while the START menu shows it on the game screen;`
- Supported games table: `| Car Battler Joe | `ACBE` USA, `ACBJ` Japan | the Machine and Player status windows on foot (money above the Player one), the meters and the radar at 2x in battles | |`
- Supported games section: the USA and Japanese releases, tried from the start of the game through the first battle and the first driving practice in Joe's home town.
