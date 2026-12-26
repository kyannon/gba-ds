# Super Robot Taisen: Original Generation 2

| | |
|---|---|
| Releases | `B2RE` USA · `B2RJ` Japan (Super Robot Taisen Original Generation 2) |
| Dumps | `B2RE` cartridge `2aee0380` (tested) · `B2RJ` cartridge `a608800f` (tested) |
| Profile | `src/profiles.c`: the `B2RE` entry (srog2_compose); variant `B2RJ` |
| Tests | `tests/regress/super-robot-taisen-original-generation-2.json` (`tools/regress.py super-robot-taisen-original-generation-2`) |
| Toggle | `pages`: the Mission and Btl Mastery screens (SRTOG2-2) · GEN-14 |
| Status | in testing (branch `game/super-robot-taisen-original-generation-2`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list super-robot-taisen-original-generation-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

A first version (Dec 26, 2026), written to match Super Robot Taisen: Original Generation's rules (SRTOG-1 to SRTOG-9) as closely as OG2's screens allow, from the owner's five saves (the USA's and Japan's: their battery saves load in either release) and the cheat file.

**SRTOG2-1. Outside a battle: the logo.** The title and its menus, the intermission between episodes, story scenes and conversations, the talk on the battle map before a battle starts and after it is won: the logo (GEN-1). Conversations during a battle too, their box at the bottom or the top of the screen. A battle starts when the player first has the cursor free on its map. The logo is the title's lettering, "Super Robot Taisen Original Generation" and the big 2, with the ring round it.

**SRTOG2-2. In a battle, by default: the Mission and Btl Mastery screens.** When none of SRTOG2-4 to SRTOG2-6 applies, the map menu's Mission screen (the winning and losing conditions), then its Btl Mastery screen (what earns the battle's Battle Mastery point, and whether it's earned), in turn: their boxes as the game draws them, without the menu beside them, in the middle of the second screen on black. With the cursor on an empty square, with the map menu open, on SELECT's minimap, and in the enemy's turn. They are taken in the player's turn and kept for that battle (a state loaded from another battle, or from earlier in it, has them taken again); a state loaded in the enemy's turn shows the logo until the player's next turn.

**SRTOG2-3. Every release.** The USA and Japan keep the same memory for all of this; each release's screens are its own (Japan's in Japanese). There's no European release.

**SRTOG2-4. A unit under the cursor: its window.** With the cursor free on a unit (the player's, an enemy's or another side's), the window B brings up for it, made as wide as the screen (SRTOG2-7), in the middle of the second screen's height on black. It stays while the game screen shows more of that unit (its window, its move range, its status screen).

**SRTOG2-5. The player's unit in its turn: its window, held.** Once the player picks a unit (A, its command menu), its window stays on the second screen for the whole turn: its move, its menus, its weapons, aiming, its battle forecast and its fight, until the turn ends (the fight over, or B back to a free cursor). After a conversation in its turn, the logo until the turn shows it goes on (a forecast, a battle scene).

**SRTOG2-6. An enemy's attack: the unit attacked.** In the enemy's turn, when an enemy attacks one of the player's units, the window of that unit, from the battle forecast (where the game asks how the unit answers) through the battle scene, until the next enemy moves. The window is the one last taken in the player's turn: once a turn, while the cursor rests, the hidden copy takes every one of the player's units' windows (R goes from one to the next), and the cursor's own pictures (SRTOG2-4, SRTOG2-5) add to them; so its HP and EN can be from before the attack. An attack on a unit not known, or a state loaded in the enemy's turn: the Mission screens (SRTOG2-2).

**SRTOG2-7. The unit's window, as wide as the screen.** The window, 216 pixels wide in the game, is made 240 wide: each of its two rows of boxes 24 wider by a strip of its own background (8 columns, the background grid's spacing) repeated, where the row has the most empty space, its text, gauges and portrait as the game draws them. The game keeps the window narrow to leave the map visible; the second screen has no map to keep clear (as OG1's, SRTOG-7). *Exception* (as OG1's, the owner's, Dec 19).

**SRTOG2-8. Fades.** The second screen fades to black and back with the game screen (GEN-30): into and out of battle scenes, conversations and episodes.

**SRTOG2-9. Game screen untouched.** Nothing leaves the game screen: windows, menus, the forecast, conversations and the battle scene stay where the game draws them.

## Exceptions

- SRTOG2-7: the unit's window made wider than the game draws it, to the whole screen, from its own boxes' background.

## Not covered yet

- Played from the owner's five saves (Dec 26): the first battle's suspend (USA), Japan's suspend in scenario 32, the episode 3, 9, 19 and 43 data. Not yet: every scenario, combined attacks, map weapons, the Twin Battle System's pairs, the ending.
- The unit attacked's window can have the HP from before the attack (SRTOG2-6). A unit that joins mid-turn is known from the next turn.

## Facts found so far (for sessions)

- The same RAM in the USA and Japan. The cursor: x at 0x0201A8F0, y at 0x0201A8F2 (16 bits each; OG1's at 0x02019B9E). 0x0201A8C1: the side whose turn it is (0 the player's, 1 the enemy's). 0x0201A8B1: the scenario's number in a battle, 0x0201A8B2 the next one's at the intermission (OG1's at 0x02019B61 and 0x02019B62). 0x0201A8F4: the battle's turns so far (the cheat file's "One Turn Taken"); 0x0201A8F6 every battle's. 0x02001B4A: 0 the title and menus, 1 the battle map (story scenes on maps too), 2 a battle scene, SELECT's minimap, the intermission (OG1's at 0x0200194A).
- The layers: the battle map 0x1F00 (BG2 the grid), story scenes 0x1B00, the intermission 0x1300, SELECT's minimap 0x0800 (BG3 alone, mode 0: OG1's was mode 2), battle scenes 0xBB00 / 0xBF00 (BG2CNT 0xC809), the title 0x1E00.
- The windows' frames: a dark edge 0x181818 and a light one 0xEFF7EF round a dark green 0x182918, with a grid line 0x184A00 every 8 pixels (x and y = 7 mod 8 from a window's edge). B's unit window: 216 by 96 at x 0 or 24, two rows of boxes (portrait, pilot, SP and PP above; robot, HP and EN, Beat and supports below); the pilot's name at x 48-117, y 2-15. The terrain window: 120 by 88 at x 4 or 116, y 4 or 68. The map menu: x 0-71 (End Phase, Units, Mission, Btl Mastery, Search, System, Save); Mission's boxes x 72-239, y 24-159, split at row 91, Btl Mastery's split at row 119. The battle forecast: rows 0-23 the gauges, two boxes to row 95, three below (x 88 and 152 their frames), the unit attacked's pilot at x 152-236, y 98-111 (its name the same pixels as in its window). Conversations: a box 48 rows high at the top (portrait at x 0-47) or the bottom (portrait at x 192-239).
- The cursor on a unit brings up its HP and EN in a bar at the top right (its text on BG0, as every window's): the free cursor's test leaves out the top and bottom 16 rows' corner bar.

## For the merge

- Changelog (New games): **Super Robot Taisen: Original Generation 2** (USA, Japan): as in the first game, in battle the window of the unit under the cursor, made as wide as the screen; your unit's window through its whole turn; the unit an enemy attacks; otherwise the Mission and Btl Mastery screens. The logo outside battle and in conversations. The second screen fades with the game.
- Wiki section: as the changelog line, with the known issues above in plain words.
