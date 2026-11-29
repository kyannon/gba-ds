# Mega Man Battle Network 4: Red Sun and Blue Moon (Rockman EXE 4: Tournament Red Sun and Blue Moon in Japan)

| | |
|---|---|
| Releases | `B4WE` Red Sun, USA (and the Wii U Virtual Console) · `B4BE` Blue Moon, USA (and the Wii U Virtual Console) · `B4WP` Red Sun, Europe · `B4BP` Blue Moon, Europe · `B4WJ` Tournament Red Sun, Japan · `B4BJ` Tournament Blue Moon, Japan |
| Dumps | `B4WE` cartridge `2120695c` (tested), Virtual Console `12e7ab52` (tested) · `B4BE` cartridge `758a46e9` (tested), Virtual Console `739b7ec4` (tested) · `B4WP` cartridge `0cb136c2` (tested), Virtual Console `cb3bbf74` (tested) · `B4BP` cartridge `48758316` (tested), Virtual Console `ad89f27d` (tested) · `B4WJ` cartridge `6a51907d` (tested), Rev 1 `cf0e8b05` (tested), Rev 1, Virtual Console `bfe9ac96` · `B4BJ` cartridge `ed7c5b50` (tested), Rev 1 `709bbf07` |
| Profile | `src/profiles.c`: the `B4WE` entry (`mmbn4_compose`, `mmbn4_virt`); variants `B4BE`, `B4WP`, `B4BP`, `B4WJ`, `B4BJ` (their logos) |
| Tests | `tests/regress/mega-man-battle-network-4.json` (`tools/regress.py mega-man-battle-network-4`) |
| Toggle | `none` |
| Status | being added (branch `game/mega-man-battle-network-4`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list mega-man-battle-network-4`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

The rules follow [Mega Man Battle Network](mega-man-battle-network.md)'s and [its sequel's](mega-man-battle-network-2.md): the PET, battles and the net are built the same way. What's different: this game's START menu already has MegaMan's HP, the money and the bug frags in boxes of their own, and its MegaMan screen has the souls MegaMan has won around his figure. Red Sun's PET is red and Blue Moon's purple; everything below is the same in both.

How it fits the [philosophy](../../wiki/Philosophy.md): MegaMan's HP, souls and buster, the money and the bug frags are shown outside a battle only on the PET's screens, a few button presses away (principle 2: information the player would otherwise find in a menu). They're the game's own screens, opened on the hidden copy (principles 3 and 4). Two of START's boxes are put on the MegaMan screen where its message box was, on the screen's own grid: two of the game's own windows put together (principle 4's allowed changes), with nothing drawn for them. The MegaMan screen's arrow to its next page (a prompt) is left out (principle 2). Battles are left as the game plays them, on the game screen. One exception (see Exceptions), as in the first two games: on the net, a map of the area, which the game doesn't have, with MegaMan's head marking where he is.

## Rules

**MMBN4-1. Logo.** On the title and its file menu, on the game over screen (from the moment it comes up, MegaMan's status forgotten) and until MegaMan's status is first taken (MMBN4-2), the second screen shows the logo: the title's lettering (MEGAMAN BATTLE NETWORK 4 with RED SUN or BLUE MOON; in Japan ロックマン エグゼ 4 with トーナメント レッドサン or ブルームーン and the emblem behind them), cut out of the title's backdrop along its outline, without PRESS START or the copyright lines.

**MMBN4-2. MegaMan's status, money and bug frags.** Walking about with Lan in the real world, and in battles (MMBN4-4; walking about on the net: the area's map, MMBN4-6), the second screen shows the PET's MegaMan screen (START, MegaMan) with two boxes from START's menu:
- at the top, the MegaMan screen as the game draws it: its title bar (MEGAMAN, ROCKMAN in Japan), MegaMan's HP as it is now, his figure with the souls he has won around it, and his Mega Buster's Attack, Speed and Charge and its charged shot. The green arrow at its right edge (the way to the screen's next page) is left out, the screen's own grid there;
- below them, where the game has its message box (NAVIGATOR, MegaMan's face and his question to the player), the screen's grid as the game draws it under that box, with the ZENNY box and the BUG FRAG box (BUG PIECE in Japan) from START's menu side by side on it, as the game draws them there (their white outline and shadow): the money at the left, under the HP, the bug frags at the right, under the buster's box.

They're opened in the background on a silent copy of the game about once a second, and at once when MegaMan's HP or its maximum, the area or the money changes (back from a battle, a recovery, another area, a shop). Your game is never paused.

**MMBN4-3. Elsewhere, the last picture.** In conversations and scenes, in the PET's own menus (the MegaMan screen open in the game too), shops, chip traders and the tournament's brackets, the second screen keeps the last picture: MegaMan's status (MMBN4-2) in the real world, the area's map (MMBN4-6) on the net. Back from a battle, the status is taken again at once and the map made again.

**MMBN4-4. Battles: on the game screen; MegaMan's status on the second.** A battle plays on the game screen as the game draws it: the field, MegaMan's HP, his emotion window, the custom gauge, the custom screen with its chips and cursor, the enemies' names, and the results. The second screen shows MegaMan's status (MMBN4-2) as it was when the battle began, on the net too (in place of the map): his HP there is the HP he went in with, his HP in the battle being the game's own, on the game screen; it's taken again as the battle ends. A battle with no status taken before it (a save state loaded in a battle) shows the logo.

**MMBN4-5. One screen.** With one screen, the game plays as it is.

**MMBN4-6. On the net, the area's map.** As the first two games' (MMBN-6, MMBN2-6): walking about on the net, the second screen shows a map of the area MegaMan is in, at a third of its size, centred on MegaMan and following him as he walks, but stopping at the area's edges (an area smaller than the screen sits in its middle): the area's paths and panels as the game draws them, on black, drawn by a silent copy of the game, which the game redraws a whole screen at a time wherever its camera is put. Left out: the net's backdrop behind them (a homepage's patterned floor is its own panel and stays; the backdrop's pattern beyond it goes), Navis, viruses, Mystery Data, a homepage's link mats and other sprites, anything that animates. Where MegaMan is, his head marks the spot, at the game's own size: his standing sprite facing the camera, cut off at his chin, in his current colours. It never animates or turns, and only moves with him. The map is whole as soon as MegaMan arrives in an area and is made again each time he does: half a second after he arrives, or once he has stepped off the warp pad he arrived on (MegaMan's status until then). It stays up in conversations and the PET's menus on the net; in battles, MegaMan's status instead (MMBN4-4), and the map again after. The game screen keeps the HP box the game draws at its top left there. (In the first test build: MegaMan's status on the net, as in the real world. In the second, a game played after another release in the same run, Red Sun then Blue Moon from the game list, showed no map: the copy that draws it kept the first game's ROM.) Tried on Lan's PC, its homepage links, ACDC Area and the area beyond it (in Red Sun, USA and Europe; Lan's PC in Blue Moon, USA, from the owner's state), each mapped in about a quarter of a second on this machine's one core. *By hand: how the map looks on the device.*

## Exceptions

- **MegaMan's head on the net's maps (MMBN4-6).** As in the first two games (approved for them Nov 10, 2026; for this game Nov 29, 2026): a marker, not a second MegaMan to steer, from his standing sprite facing the camera, never animated or turned.
- **The net's maps, drawn by the game wherever its camera is put (MMBN4-6).** As in the first two games (approved for this game Nov 29, 2026): the game's pictures at a third of their size (principle 1), and a screen the game never draws, put together from what the game draws wherever its camera is put (principles 3 and 4); it earns its place because the net is a maze of look-alike paths and the game gives you no map of it. Only the game's own tiles and colours, drawn by the GBA's own graphics hardware on a copy of the player's own game.

## Not covered yet

From three GameShark saves (Red Sun, USA, from the owner; Europe's Red Sun takes them too): Lan's room, the NetBattle Tournament's dome (endgame, all five stars), a shop's chip trader. From new games (Blue Moon, USA and Europe; both Japanese releases): Lan's room once he has his PET. States made from those by play and by memory (see "Facts" below): the net (Lan's PC, a friend's homepage, ACDC Area and the area beyond it, in Red Sun, USA and Europe), a random battle there (its custom screen), MegaMan deleted and the game over. Blue Moon's map is tried on Lan's PC (the owner's state, USA); Japan's and Europe's Blue Moon aren't: their new games can't jack in yet (the story holds it back), so they're expected to work as the others' (the same addresses) but untested. Japan's Tournament Blue Moon Rev 1 (Virtual Console, `0a27789e`) is in No-Intro's list without its game code, so `tools/make_dumps.py` doesn't list it yet and GBA DS calls it a modified ROM (GEN-8); its second screen is expected to work as the others' (a known issue until the tool matches such entries by name: shared tooling, for `dev`). Not tried: boss and tournament battles, Soul Unison and Dark Chips in a battle, the credits, link battles.

## Facts found so far (for sessions)

The engine is the first two games', grown: BN6's (dism-exe/bn6f, a disassembly of Mega Man Battle Network 6) names most of it. Every release has the same RAM addresses (checked: the toolkit, the camera, START's menu, the mode byte).

| What | Where / value (every release) |
|---|---|
| Toolkit | `0x02009E70`: a table of RAM pointers, as BN6's (the code keeps it in r10). +0 the mode byte's address, +0x0C the camera's, +0x18 the battle's, +0x34 the PET's menus', +0x40 the world's (below) |
| Mode | `0x0200A7E0` (byte): 0 the title and file menu, 0x14 the Capcom logo, 4 walking about (scenes, conversations and START's menu too), 8 a battle (MegaMan deleted too), 0x18 game over, 0x1C a PET screen (MegaMan, Folder...), 0x24 the tournament's bracket |
| The world | its address is at `0x02009EB0` (toolkit +0x40); the block moves in RAM each time a save loads and at map changes (an anti-cheat shift), so it's always read through that pointer. +0 its state, +4 the area (byte; 0x80 or more on the net: Lan's PC 0x88, ACDC Area 0x90; Lan's room 0x00), +5 the sub-area (Lan's room 2, his homepage on the net 6), +0x20 HP, +0x22 its maximum (halfwords, what the MegaMan screen prints), +0x74 the money (word), +0xAA the steps toward a random battle (halfword: the GameShark list's "No Random Battles" sets it to 0; 0x1000 starts a battle within a few steps) |
| START's menu | `0x0200F770`: its state (+0: 4 open), its cursor (+4: 0 Chipfldr, 1 SubChip, 2 Library, 3 MegaMan, 4 E-mail, 5 KeyItem, 6 Comm., 7 Save). Its right-hand boxes are sprites over the menu (BG0): NAME, HP (x 133-220, rows 32-59), ZENNY (rows 61-88), BUG FRAG (rows 90-117), PLACE (x 106-220, rows 119-146); each with a white (`F7FFF7`) outline, a dark heading strip, a 2-pixel shadow (`BD3139` on Red Sun) at its right from its third row and one row below it |
| PET screens | `0x0200A450`: which (+0, 0x0C MegaMan), its step (+1, 4 open) |
| MegaMan screen | BG1 the title bar, the grid and the screen's edge (`292929` outermost); BG2 the HP box (`4A637B`, x 20-99, rows 17-30) and the Mega Buster box (white outline from x 120, rows 16-91); sprites the souls' emblems and MegaMan (x 21-100, rows 35-85), the arrow to the next page (x 225-230, rows 52-59) and the message box's face and text; BG3 the message box (rows 94-153). The grid runs on under the message box to row 153. RIGHT turns to its second page (Reg.Mem, MegaChip and GigaChip, and the NaviCust's programs) |
| Camera | `0x0200A380`, the first games' gCamera: cameraX (+4), cameraY (+6), the player's position pointer (+0x10: `0x0200A634`, x, y, z as 16.16, then a second copy at +0x0C; set both to move him), bounds (+0x14..+0x23). The same projection: camera = (x + y, (y - x) / 2) |
| The net's maps | the paths are BG1, raised floors and a homepage's side BG2, the backdrop BG3 (left out by number: it has gaps). Set down far away with the camera's bounds opened, MegaMan's whole screen is drawn by the second frame. The area's extent is the camera's bounds (+0x14 x lower, +0x18 x upper, +0x1C y upper, +0x20 y lower, 16.16; ACDC Area x ±456, y ±288) and half a screen round them. The palette is copied every frame from two buffers in IWRAM, `0x03002A50` and `0x03002C50` (every release), so the copy's backdrop is made magenta in them too (Lan's homepage animates it); a homepage's link mats are sprites |
| Battle | `0x02035810` (toolkit +0x18). MegaMan's battle HP `0x02035844` and `0x0203B1A4` (as the GameShark list's Infinite HP) |
| Saves | GameFAQs' `.sps` files convert with `tools/sharkport.py` (SRAM, 64 KB; the save is XOR-masked, so it reads as runs of one letter). All three are Red Sun's (`B4WE`); Europe's Red Sun loads them, Blue Moon and Japan's releases don't |
| New games | from the title: START, A (NEW GAME), then A about every 8 frames for 7,000 frames: Lan in his room with his PET on the desk. Set down at (-3, 37), UP+RIGHT for 10 frames and A: he takes it, and START's menu opens. R in front of his desk (the same spot) jacks in |
| Title | BG1 the lettering on its backdrop (the backdrop streaked in the version's colours, Japan's a gradient with the emblem's ring), BG0 the copyright, sprites PRESS START; a shine runs over the lettering. Up by frame 400 |

## For the merge

Changelog line (New games):

- Mega Man Battle Network 4: Red Sun and Blue Moon (USA, Europe and Japan): MegaMan's status from the PET, with the money and bug frags from START's menu, on the second screen in the real world and through battles; on the net, a map of the area with MegaMan's head marking where he is, as in the first two games.

Wiki section (`wiki/Supported-games.md`):

> **Mega Man Battle Network 4: Red Sun and Blue Moon** (USA, Europe; Rockman EXE 4: Tournament Red Sun and Blue Moon, Japan). Walking about in the real world, the second screen shows the PET's MegaMan screen (his HP, the souls he has won and his buster) with the ZENNY and BUG FRAG boxes from START's menu below it. On the net, it shows a map of the area MegaMan is in, which the game itself doesn't have, made from the game's own paths, with his head marking where he is. Through a battle it keeps the status from before the battle; the battle itself, custom screen and all, stays on the game screen. The title's lettering shows on the title, the game over screen and until the status is first taken.

Philosophy (`wiki/Philosophy.md`, its list of exceptions, after Mega Man Battle Network 2's line):

>   - Mega Man Battle Network 4's maps of the net, as the first two games', with MegaMan's head marking where he is;

Device test states (`tools/device-states.json`, for the final dev build; the side builds were made with this as `--manifest`):

```json
{
 "mega-man-battle-network-4": {
  "Mega Man - Battle Network 4 - Red Sun (USA)": {
   "1": [
    "us-room.ss",
    "MMBN4-2: Lan's room (your GameShark save 22565). Second screen: the MegaMan screen (1250/1250, buster LV 1) with ZENNY 158070z and BUG FRAG 3 below it, no green arrow at its right edge."
   ],
   "2": [
    "us-endgame-dome.ss",
    "MMBN4-2: the endgame save (4752) in the tournament's dome. 780/780, buster LV 5, the six soul emblems round MegaMan, 82320z, 12 bug frags."
   ],
   "3": [
    "us-shop.ss",
    "MMBN4-2, MMBN4-3: a shop (save 4429): the status (180/180, 12900z). Talk to the chip trader or the shopkeeper: the picture stays as it is."
   ],
   "4": [
    "us-net.ss",
    "MMBN4-6: MegaMan jacked in to Lan's PC: the second screen shows the map of Lan's homepage, his head on the entrance pad; walk about: the map follows him, stopping at the edges. The game screen keeps its own HP box at the top left."
   ],
   "5": [
    "us-acdc-primed.ss",
    "MMBN4-6, MMBN4-4: ACDC Area, primed for a random battle. Half a second in, its map (the paths on black, his head). Walk LEFT and RIGHT a few times: a battle starts; the second screen shows the status from before it. After the battle, the map again."
   ],
   "6": [
    "us-battle-custom.ss",
    "MMBN4-4: a battle's custom screen, loaded cold: no status taken before it, so the logo (half strength on grey)."
   ],
   "7": [
    "us-dying.ss",
    "MMBN4-1, MMBN4-4: load slot 1 first (status up), then this: a battle with MegaMan nearly deleted. The status stays through the battle; when GAME OVER comes up, the logo at once."
   ],
   "8": [
    "us-endgame-scene.ss",
    "MMBN4-3: load slot 1 first, then this (the tournament's opening conversation): the last picture (slot 1's status) stays through the scene."
   ],
   "9": [
    "us-title.ss",
    "MMBN4-1: the title: the logo (MEGAMAN BATTLE NETWORK 4 RED SUN cut out of the pink backdrop, no PRESS START or copyright)."
   ]
  },
  "Mega Man - Battle Network 4 - Red Sun (USA) (Virtual Console)": {
   "1": [
    "us-room.ss",
    "MMBN4-2: the Virtual Console dump with slot 1's state (a note says it was saved with another dump): the same status."
   ],
   "2": [
    "us-net-acdc2.ss",
    "MMBN4-6: the area beyond ACDC Area: its maze of paths as the map, following MegaMan as he walks."
   ],
   "3": [
    "us-net-homepage.ss",
    "MMBN4-6: a friend's homepage (the shogi one): its floor and maze as the map, the patterned backdrop left out."
   ]
  },
  "Mega Man - Battle Network 4 - Blue Moon (USA)": {
   "1": [
    "us-blue-room.ss",
    "MMBN4-2: a new game, Lan in his room with his PET: the purple MegaMan screen (100/100), ZENNY 0z and BUG FRAG 0. Title (no state): the BLUE MOON logo."
   ],
   "2": [
    "us-blue-net.ss",
    "MMBN4-6: your state on Lan's PC: the homepage's map, with MegaMan's head on the entrance pad."
   ]
  },
  "Mega Man - Battle Network 4 - Blue Moon (USA) (Virtual Console)": {
   "1": [
    "us-blue-room.ss",
    "MMBN4-2: as the cartridge's slot 1."
   ]
  },
  "Megaman - Battle Network 4 - Red Sun (Europe)": {
   "1": [
    "eu-room.ss",
    "MMBN4-2: your Red Sun save in Europe's release: as the USA's slot 1. Title: Europe's own lettering."
   ],
   "2": [
    "eu-net.ss",
    "MMBN4-6: Lan's PC on the net: the map, as the USA's."
   ]
  },
  "Megaman - Battle Network 4 - Red Sun (Europe) (Virtual Console)": {
   "1": [
    "eu-room.ss",
    "MMBN4-2: as the cartridge's slot 1."
   ]
  },
  "Megaman - Battle Network 4 - Blue Moon (Europe)": {
   "1": [
    "eu-blue-room.ss",
    "MMBN4-2: a new game: the purple status. Title: Europe's Blue Moon lettering."
   ]
  },
  "Megaman - Battle Network 4 - Blue Moon (Europe) (Virtual Console)": {
   "1": [
    "eu-blue-room.ss",
    "MMBN4-2: as the cartridge's slot 1."
   ]
  },
  "Rockman EXE 4 - Tournament Red Sun (Japan)": {
   "1": [
    "jp-room.ss",
    "MMBN4-2: a new game: ROCKMAN's screen with ZENNY and BUG PIECE. Title: the Japanese logo with its emblem ring."
   ]
  },
  "Rockman EXE 4 - Tournament Red Sun (Japan) (Rev 1)": {
   "1": [
    "jp-rev1-room.ss",
    "MMBN4-2: Rev 1, a new game: as above."
   ]
  },
  "Rockman EXE 4 - Tournament Blue Moon (Japan)": {
   "1": [
    "jp-blue-room.ss",
    "MMBN4-2: a new game: the purple ROCKMAN screen. Title: the Blue Moon Japanese logo."
   ]
  }
 }
}
```
