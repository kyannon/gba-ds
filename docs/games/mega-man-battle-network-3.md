# Mega Man Battle Network 3 (Battle Network Rockman EXE 3 in Japan)

| | |
|---|---|
| Releases | `A3XE` Blue, USA (and the Wii U Virtual Console) · `A6BE` White, USA (and the Wii U Virtual Console) · `A3XP` Blue, Europe (and the Wii U Virtual Console) · `A6BP` White, Europe (and the Wii U Virtual Console) · `A6BJ` Japan (Battle Network Rockman EXE 3) · `A3XJ` Japan (Battle Network Rockman EXE 3 Black) |
| Dumps | `A3XE` cartridge `c0c780f9` (tested), Virtual Console `edd7106e` (tested) · `A6BE` cartridge `0be4410a` (tested), Virtual Console `f1c5ac80` (tested) · `A3XP` cartridge `1f036cba` (tested), Virtual Console `3213fc2d` (tested) · `A6BP` cartridge `23d0a981` (tested), Virtual Console `d9f1440b` (tested) · `A6BJ` cartridge `1c57724e` (tested), Rev 1 `e48e6bc9` (tested), Rev 1, Virtual Console `47ccb9b8` · `A3XJ` Promo `1f13c41f` (tested), Rev 1 `fd57493b` (tested), Rev 1, Virtual Console `93e89735` |
| Profile | `src/profiles.c`: the `A3XE` entry (`mmbn3_compose`; the net's maps shared with Mega Man Battle Network and its sequel, `mmbn_live_view`, addresses in `mmbnNet`); variants `A6BE`, `A6BP` (`mmbn3_white`: their logo), `A3XP`, `A6BJ` (`mmbn3_jpn`), `A3XJ` (`mmbn3_jpn_black`) |
| Tests | `tests/regress/mega-man-battle-network-3.json` (`tools/regress.py mega-man-battle-network-3`) |
| Status | testing (branch `game/mega-man-battle-network-3`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list mega-man-battle-network-3`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

The rules are [Mega Man Battle Network 2](mega-man-battle-network-2.md)'s, the game's PET, battles and net being built the same way. What's different: the PET's MegaMan screen is one window (MEGAMAN at its top, his HP, MegaMan in his style with its name, the MEGA BUSTER box), with a NAVIGATOR box below it that is the screen's own menu (Current status, NaviCust, the styles); and START's menu already has boxes for HP, ZENNY, BUG FRAG (bug frags are a currency new to this game) and PLACE. Blue and White play the same; their PETs differ in colour (Blue's grey, White's blue; Japan's Rockman EXE 3 is White's, its Black Blue's).

How it fits the [philosophy](../../wiki/Philosophy.md): MegaMan's HP, style and buster are shown outside a battle only on the PET's MegaMan screen, and the money and bug frags on START's menu, a few button presses away (principle 2: information the player would otherwise find in a menu); both are the game's own screens, opened on the hidden copy (principles 3 and 4). The screen's NAVIGATOR box is a menu with a cursor, so it's left out (principle 2: nothing to act on), and START's ZENNY and BUG FRAG boxes are laid in the space it leaves on the window's own grid: two of the game's own windows placed together (principle 4, see Exceptions). Battles are left as the game plays them, on the game screen; the HP box the game draws at the top left while walking on the net stays where it is. The same exceptions as the first two games for the net (see Exceptions): a map of the area, which the game doesn't have, with MegaMan's head marking where he is.

## Rules

**MMBN3-1. Logo.** On the title, on the game over screen (from the moment it comes up, MegaMan's status forgotten) and until MegaMan's status is first taken (MMBN3-2), the second screen shows the logo: the title's MEGAMAN BATTLE NETWORK lettering with its emblem, its 3 and BLUE or WHITE with the band behind it, without the streaks behind them (blue on Blue, grey on White), PRESS START or the copyright lines; in Japan the title's バトルネットワーク ロックマン エグゼ 3 with its emblem (and BLACK on the Black release), the code that scrolls behind the title showing through the emblem's swoosh as it does there, without the orange circuit board (olive streaks on Black) behind it, PRESS START or the copyright line.

**MMBN3-2. MegaMan's status, money and bug frags, in the real world.** Walking about with Lan in the real world, and in battles (MMBN3-4; walking about on the net: the area's map, MMBN3-6), the second screen shows the PET's MegaMan screen (START, MegaMan) with the money and bug frags from START's menu:
- the MegaMan screen's window as the game draws it, the whole screen: MEGAMAN at its top (ROCKMAN in Japan), MegaMan's HP as it is now and its maximum, MegaMan in the style he wears with its name (NormStyl before he has one), and the MEGA BUSTER box: Attack, Speed and Charge with their levels, and his charged shot (Pwr). A save edited past the game's limits (999999 zenny, Charge at level 25) is shown as the game draws it;
- left out: the NAVIGATOR box below them (the screen's own menu: Current status, NaviCust and the styles, its cursor and MegaMan's face) and the green arrow beside the MEGA BUSTER box (a button prompt); the window's own grid is there instead, as the game draws it under the box;
- on that grid, START's ZENNY and BUG FRAG boxes (BUG PIECE in Japan) as the game draws them, with their shadows, side by side in the middle of the space the NAVIGATOR box left. START's HP box is left out (the MegaMan screen has his HP), so is its PLACE box (the game screen shows where Lan is);
- in White's colours on White and Japan's Rockman EXE 3, Blue's on Blue and Black, as the PET has them.

They're opened in the background on a silent copy of the game about once a second (bug frags too), and at once when MegaMan's HP or its maximum, the area or the money changes (back from a battle, a recovery, another area, a shop). Your game is never paused.

**MMBN3-3. Elsewhere, the last picture.** In conversations and scenes, in START's menu and the PET's own screens (the MegaMan screen and the NaviCust open in the game too), shops, chip traders and bug frag traders, the second screen keeps the last picture: MegaMan's status (MMBN3-2) in the real world, the area's map (MMBN3-6) on the net. Back from a battle, the status is taken again at once and the map made again.

**MMBN3-4. Battles: on the game screen; MegaMan's status on the second.** A battle plays on the game screen as the game draws it: the field, MegaMan's HP, the custom gauge, the custom screen with its chips and cursor, the enemies' names, and the results. The second screen shows MegaMan's status, money and bug frags (MMBN3-2) as they were when the battle began, on the net too (in place of the map): his HP there is the HP he went in with, his HP in the battle being the game's own, on the game screen; it's taken again as the battle ends. A battle with no status taken before it (a save state loaded in a battle) shows the logo.

**MMBN3-5. One screen.** With one screen, the game plays as it is.

**MMBN3-6. On the net, the area's map.** As the first two games' (MMBN-6, MMBN2-6): walking about on the net, the second screen shows a map of the area MegaMan is in, at a third of its size, centred on MegaMan and following him as he walks, but stopping at the area's edges (an area smaller than the screen sits in its middle): the area's paths and panels as the game draws them, on black, drawn by a silent copy of the game from the layout the game holds for the whole area. Left out: the net's backdrop behind them, Navis, viruses, Mystery Data and other sprites, anything that animates. Where MegaMan is, his head marks the spot, at the game's own size: his standing sprite facing the camera, cut off at his chin, in his style's colours. It never animates or turns, and only moves with him. The map is whole as soon as MegaMan arrives in an area and is made again each time he does: half a second after he arrives, or once he has stepped off the warp pad he arrived on (the logo until then). It stays up in conversations and the PET's menus on the net; in battles, MegaMan's status instead (MMBN3-4), and the map again after. Tried on Yoka 1 and Undernet 7 (each mapped in about a quarter of a second on this machine's one core), in every release. *By hand: how the map looks on the device.*

## Exceptions

- **The ZENNY and BUG FRAG boxes on the MegaMan screen (MMBN3-2).** The game shows MegaMan's status on the MegaMan screen and the money and bug frags on START's menu. On the second screen, START's two boxes are laid on the MegaMan screen's window, on its own grid, where the NAVIGATOR box (a menu, left out) was: two of the game's own windows placed together, as the game draws them. Nothing is drawn for them.
- **MegaMan's head on the net's maps (MMBN3-6).** As in the first two games (approved Nov 10, 2026): a marker, not a second MegaMan to steer, from his standing sprite facing the camera, never animated or turned.
- **The net's maps, drawn from each area's layout (MMBN3-6).** As in the first two games (approved Nov 10, 2026): the game's pictures at a third of their size (principle 1), and a screen the game never draws, put together from the game's memory (principles 3 and 4); it earns its place because the net is a maze of look-alike paths and the game gives you no map of it. Only the game's own tiles and colours, placed by the layout the game itself holds for the area, drawn by the GBA's own graphics hardware on a copy of the player's own game.

## Not covered yet

States from three GameShark saves on GameFAQs (Blue, USA, from the owner; converted with `tools/sharkport.py`): a 2003 save half way through with a full library (Yoka 1, AquaGuts), a 2009 save edited to 999999 zenny, 9999 bug frags and Charge level 25 (Lab Hall, the real world), and a 2017 endgame save (Undernet 7, AquaCust, 1000 HP). The first one, its checksum changed for White (see Facts), also on White and on every other release. New games in every release (the first room where Lan walks about). A random battle on Yoka 1: its custom screen, MegaMan's HP set to 0 (the game over screen) and the viruses' set to 0 (the results). Not tried: the story's boss battles, the NaviCust's own screen, link-cable net battles, the credits, the post-game's secret areas.

## Facts found so far (for sessions)

The engine is the second game's, moved; from this game on, the code finds its structures through a table of RAM pointers it keeps in `r10` (at `0x080004C0` in every release, entry for entry the same in all twelve dumps: so every release has the same RAM addresses).

| What | Where / value (every release) |
|---|---|
| Game state | `gManager` `0x020097F0` (the table's +0x18): its state (+8, `0x020097F8`, byte) 0 title, 4 walking about (START's menu open, scenes and conversations too), 8 battle, 0x18 a PET screen, 0x20 game over; a fade going +3 (`0x020097F3`) |
| `gWorld` | `0x02001880` (the table's +8): its state (+0), area (+4, `0x02001884`, halfword: area, sub-area; 0x80 or more on the net: Yoka 1 0x0092, Undernet 7 0x0694; Lab Hall 0x0407, a new game's first room 0x0202), HP `0x020018A0` current and `0x020018A2` maximum, money `0x020018F4` (word), bug frags `0x020018F8` (halfword), the style worn `0x02001894` |
| START menu | `0x0200DE50` (the table's +0x6C): its state (+0: 0 closed, 8, 0x0C, 0x10 opening, 4 open, 0x0C going into a screen), its cursor (+6: 0 Chip Folder, 1 SubChip, 2 Library, 3 MegaMan, 4 E-mail, 5 Key Item, 6 Comm., 7 Save). Its boxes (BG2 and BG0) drawn about 15 frames after its state is 4: HP rows 20-49, ZENNY rows 52-81, BUG FRAG rows 84-113, x 126-215 (white outline `F7FFFF` x 126-213, its shadow two pixels right and below), PLACE rows 116-147. Blue's PET grey (header `7B7B7B`, inside `ADADAD`), White's blue (`6373C6`, `7B9CDE`) |
| PET screens | `0x020093D0` (the table's +0x74): the screen (+0, 0x0C MegaMan) and its step (+1, 4 open) |
| MegaMan screen | BG1 the window (frame, MEGAMAN bar, grid, all of it to row 159), BG2 the HP box, the MEGA BUSTER box and the style's name, BG3 the NAVIGATOR box (rows 94 on), BG0 its text; sprites MegaMan (left of x 120), his face in the NAVIGATOR box, the cursor and the green arrow at the MEGA BUSTER box's right (x 224, a sprite). `mmbn3_compose` draws BG1 and BG2 alone, then MegaMan from a frame with sprites (rows 0-93, x 0-119) |
| Battle | MegaMan's battle HP `0x02037294`; the viruses' `0x02037368`, 0xD4 apart (as in the Code Breaker list's codes) |
| The net's maps | `gCamera` `0x02008F50` (the table's +0x14; cameraX +4, cameraY +6, the player's position pointer +0x10, bounds +0x14..+0x23, as in the first two games); the layout's width +0 and height +1 in tiles at `0x0200C700` (the table's +0x44; Yoka 1 144 x 116), its pointer +0xC |
| Code Breaker | the attached lists' codes are plain (not encrypted): 3 writes a byte, 8 a halfword, 4 a run (count, step). The same codes for Blue and White but the first (its checksum) |
| Saves | 64 KB SRAM; the save's checksum at `0x1DD8` is the sum of its bytes (`0x0000`-`0x57AF`, the checksum's own four not counted) plus 0x22 on Blue, 0x16 on White: a Blue save works on White with 0x22 - 0x16 taken off it (and on Black and Europe's Blue as it is). GameFAQs' `.sps` files convert with `tools/sharkport.py` (no `--magic`); the harness runs with one through `HARNESS_SAVE`, CONTINUE on the title (START, then A), and the state saved there carries it |
| Title | US / Europe: BG2 the lettering and emblem over nine shades of blue (Blue) or grey (White) streaks, sprites PRESS START and the copyright; up by frame 400. Japan: BG2 the logo over an orange circuit board (olive streaks on Black), with holes in the emblem's swoosh where BG1's scrolling code shows through; sprites PRESS START and the copyright, over the emblem's bottom; up by about frame 600 |

## For the merge

The changelog line (New games):

- **Mega Man Battle Network 3** (Blue and White, USA and Europe, and Battle Network Rockman EXE 3 and its Black in Japan; the Wii U Virtual Console releases too), as Mega Man Battle Network 2: walking about, the second screen shows the PET's MegaMan screen (his HP, his style and his Mega Buster) with the ZENNY and BUG FRAG boxes from the PET's menu, kept up to date; the screen's own menu is left out. Battles play on the game screen, and the second screen keeps MegaMan's status as it was when the battle began. On the net, it shows a map of the area you're in, following MegaMan, with his head marking where he is. Conversations, scenes, the PET's menus and shops keep the last picture; the title and game over show the logo. Not yet tried: boss battles and link-cable net battles.

The wiki's game list (`wiki/Supported-games.md`), its table row:

| Mega Man Battle Network 3 (Blue and White; Battle Network Rockman EXE 3 and its Black in Japan) | `A3XE` `A6BE` `A3XP` `A6BP` `A6BJ` `A3XJ` | MegaMan's status (HP, style, buster) with your money and bug frags, in battles too; on the net, a map of the area | |

and its section:

> ## Mega Man Battle Network 3
>
> Blue and White, the USA and European releases, and Battle Network Rockman EXE 3 and its Black in Japan; the Wii U Virtual Console releases too, as Mega Man Battle Network 2.
>
> Walking about in the real world, the second screen shows the PET's MegaMan screen, kept up to date about once a second (and at once when your HP, money or area changes): MegaMan's HP, MegaMan in the style he wears, and his Mega Buster's Attack, Speed, Charge and charged shot. The screen's own menu (Current status, NaviCust, the styles) is left out, and in its place, on the screen's grid, are the ZENNY and BUG FRAG boxes from the PET's menu. White's PET is blue, Blue's grey, as in the game.
>
> On the net, the second screen shows a map of the area you're in, at a third of the game's size, centred on MegaMan and following him, stopping at the area's edges; his head, facing you, marks where he is. Navis, viruses, Mystery Data and the net's sky aren't on it. Battles play on the game screen as the game draws them; the second screen shows MegaMan's status as it was when the battle began. In conversations, scenes, the PET's menus and shops it keeps the last picture; at the title and on the game over screen, the logo.
>
> Known issues: boss battles and link-cable net battles haven't been tried.

The README's count of supported games goes up by one.
