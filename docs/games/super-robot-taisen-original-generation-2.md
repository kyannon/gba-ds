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

**SRTOG2-1. Outside a battle: the logo.** The title and its menus, the intermission between episodes, story scenes and conversations, the talk on the battle map before a battle starts and after it is won: the logo (GEN-1). Conversations during a battle too, their box at the bottom or the top of the screen. A battle starts when the player first has the cursor free on its map. The logo is the title's lettering, "Super Robot Taisen Original Generation" and the big 2 (the USA's with the planet and lightning behind it), without the ring round it (the owner's wish, Dec 26).

**SRTOG2-2. In a battle, by default: the Mission and Btl Mastery screens.** When none of SRTOG2-4 to SRTOG2-6 applies, the map menu's Mission screen (the winning and losing conditions), then its Btl Mastery screen (what earns the battle's Battle Mastery point, and whether it's earned), in turn, each one's two boxes made as big as the whole second screen (SRTOG2-7), without the menu beside them. With the cursor on an empty square, with the map menu open, on SELECT's minimap, and in the enemy's turn. They are taken in the player's turn and kept for that battle (a state loaded from another battle, or from earlier in it, has them taken again); a state loaded in the enemy's turn shows the logo until the player's next turn.

**SRTOG2-3. Every release.** The USA and Japan keep the same memory for all of this; each release's screens are its own (Japan's in Japanese). There's no European release.

**SRTOG2-4. A unit under the cursor: its window.** With the cursor free on a unit (the player's, an enemy's or another side's), the window B brings up for it, made as big as the whole second screen (SRTOG2-7). It stays while the game screen shows more of that unit (its window, its move range, its status screen).

**SRTOG2-5. The player's unit in its turn: its window, held.** Once the player picks a unit (A, its command menu), its window stays on the second screen for the whole turn: its move, its menus, its weapons, aiming, its battle forecast and its fight, until the turn ends (the fight over, or B back to a free cursor). After a conversation in its turn, the logo until the turn shows it goes on (a forecast, a battle scene).

**SRTOG2-6. An enemy's attack: the unit attacked.** In the enemy's turn, when an enemy attacks one of the player's units, the window of that unit, from the battle forecast (where the game asks how the unit answers) through the battle scene, until the next enemy moves. The window is the one last taken in the player's turn: once a turn, while the cursor rests, the hidden copy takes every one of the player's units' windows (R goes from one to the next), and the cursor's own pictures (SRTOG2-4, SRTOG2-5) add to them; so its HP and EN can be from before the attack. An attack on a unit not known, or a state loaded in the enemy's turn: the Mission screens (SRTOG2-2).

**SRTOG2-7. The unit's window and the Mission screens, as big as the screen.** Each is rebuilt 240 by 160 from the game's own pieces: its frame's lines (dark and light, a bevel along the top and bottom edges) stretched, the knobs where lines meet and the corners as the game draws them, each box's text and gauges as the game draws them with empty space added where the box has it (between a label and its number, so numbers set to the right stay at the right; between the lines), and the background grid drawn again 8 pixels apart. The unit's window keeps its five boxes where the game has them: the portrait's box top left, the portrait at its top with grid below; the pilot's and SP's boxes beside it, the robot's and Beat's below, each 12 columns wider and 32 rows higher. The Mission and Btl Mastery screens: their two boxes, one above the other, across the whole screen, their left side's corners and knob mirrored from their right's. The game keeps these small to leave the map visible; the second screen has no map to keep clear. *Exception* (the owner's, Dec 26; OG1's widened window, SRTOG-7, went part of the way).

**SRTOG2-8. Fades.** The second screen fades to black or to white and back with the game screen, step for step (GEN-30): into and out of battle scenes, conversations and episodes. Its fade into a battle scene changes the game's registers during the frame, so it's read from the game screen itself: its brightest pixel coming down step by step. A flash all at once (a hit in a battle scene) isn't a fade, and isn't followed.

**SRTOG2-9. Game screen untouched.** Nothing leaves the game screen (but the bar of SRTOG2-10): windows, menus, the forecast, conversations and the battle scene stay where the game draws them.

**SRTOG2-10. The cursor's HP and EN bar left off the game screen.** With the cursor resting on a unit, the game shows the unit's HP and EN in a bar at the top left or right; that's what the second screen shows already (SRTOG2-4), so the bar isn't drawn on the game screen. The bar aiming at an enemy shows (two bars, the enemy's and the player's unit's, with the chance to hit: something the second screen doesn't have). *Exception* to GEN-2 (the owner's, Dec 27).

## Exceptions

- SRTOG2-7: the unit's window and the Mission and Btl Mastery screens rebuilt as big as the whole screen, from their own frames, boxes and background.
- SRTOG2-10: the cursor's HP and EN bar left off the game screen.

## Not covered yet

- Played from the owner's five saves (Dec 26): the first battle's suspend (USA), Japan's suspend in scenario 32, the episode 3, 9, 19 and 43 data. Then by a bot (Dec 26, USA only): from the episode 9 intermission, the next scenario set to each of 0x01 to 0x30 (0x31 and up didn't start one), the player's units' HP kept full and the enemies' at 1 (the cheat file's codes), every phase ended, every attack accepted: conversations in the middle of battles in 20 of them (in the player's turn and in the enemy's: when an enemy attacks a pilot who speaks, when reinforcements come). Not yet: Japan's mid-battle conversations (the bot doesn't get through Japan's story yet), the player's own attacks and combined attacks, map weapons, the Twin Battle System's pairs, the ending.
- The unit attacked's window can have the HP from before the attack (SRTOG2-6). A unit that joins mid-turn is known from the next turn.

## Facts found so far (for sessions)

- The same RAM in the USA and Japan. The cursor: x at 0x0201A8F0, y at 0x0201A8F2 (16 bits each; OG1's at 0x02019B9E). 0x0201A8C1: the side whose turn it is (0 the player's, 1 the enemy's). 0x0201A8B1: the scenario's number in a battle, 0x0201A8B2 the next one's at the intermission (OG1's at 0x02019B61 and 0x02019B62). 0x0201A8F4: the battle's turns so far (the cheat file's "One Turn Taken"); 0x0201A8F6 every battle's. 0x02001B4A: 0 the title and menus, 1 the battle map (story scenes on maps too), 2 a battle scene, SELECT's minimap, the intermission (OG1's at 0x0200194A).
- The layers: the battle map 0x1F00 (BG2 the grid), story scenes 0x1B00, the intermission 0x1300, SELECT's minimap 0x0800 (BG3 alone, mode 0: OG1's was mode 2), battle scenes 0xBB00 / 0xBF00 (BG2CNT 0xC809), the title 0x1E00.
- The windows' frames: a dark edge 0x181818 and a light one 0xEFF7EF round a dark green 0x182918, with a grid line 0x184A00 every 8 pixels (x and y = 7 mod 8 from a window's edge). B's unit window: 216 by 96 at x 0 or 24, two rows of boxes (portrait, pilot, SP and PP above; robot, HP and EN, Beat and supports below); the pilot's name at x 48-117, y 2-15. The terrain window: 120 by 88 at x 4 or 116, y 4 or 68. The map menu: x 0-71 (End Phase, Units, Mission, Btl Mastery, Search, System, Save); Mission's boxes x 72-239, y 24-159, split at row 91, Btl Mastery's split at row 119. The battle forecast: rows 0-23 the gauges, two boxes to row 95, three below (x 88 and 152 their frames), the unit attacked's pilot at x 152-236, y 98-111 (its name the same pixels as in its window). Conversations: a box 48 rows high at the top (portrait at x 0-47) or the bottom (portrait at x 192-239).
- The logo's sprites: the ring round it is the USA's palette 1 (but the planet's sprite, tile 130, which has a short piece of the lightning) and Japan's palettes 2 and 3; left out by `logo.hide`.
- The window's frame lines: down, 3 columns (dark, light, dark) at the edges and 6 between boxes (two of those); across, 2 rows at the top (dark, light), 2 at the bottom (0xC6CEC6, dark) and 4 between rows of boxes (0xC6CEC6, dark, dark, light). Knobs (greys) where they meet: 16 columns over the line across, a row above and below a column wider than the line down. The window's lines: x 0, 45 (the top row only), 117 and 213; y 0, 46 and 94.
- The battle scenes' fade to black: the screen darkens while the blend registers at the frame's end and the palette don't change (written during the frame); read from the screen (`hud.fadeFrame`). The fade back up is by BLDY (mode 3).
- The bot's tools (session scratch, not in the repo): the harness driven from Python, START skipping a story scene to its "Save?" question (A: No), AnimSkip on the attack screen's menu (DOWN, DOWN, A) for battles on the map without their scenes.
- The bar's layers: its text on BG0 (text drawn into tiles of their own: BG0's map is full whatever it shows), its box on BG1 (map at screen block BG1CNT >> 8, 32x32, tiles only where something is drawn: the bar's 2 rows at the top, 14 tiles at one side, the battleship's too; windows, menus and conversations fill much more; aiming shows a bar at each side). The game's copy of BG1's map is at 0x02004B90 (the test reads it). The bar is drawn the frame its tiles reach the copy, too late for a test after the frame, so the test also hides the empty layers just before: 0x02001B86 counts the frames the cursor has rested (back to 0 as it moves; on an empty square it stops at 25), and the bar comes at 32 on a unit; from 30 to 40 with BG1 still empty, BG0 and BG1 are already hidden (the owner saw the bar for a frame, Dec 27). 0x02000850 isn't a test for aiming: 0xFF mostly, 7 when aiming but also with the cursor on the battleship (its weapons' range shown), 1 in the map menu. SRTOG2-10's test: srog2_virt SROG2_V_BAR.
- The cursor on a unit brings up its HP and EN in a bar at the top right (its text on BG0, as every window's): the free cursor's test leaves out the top and bottom 16 rows' corner bar.

## For the merge

- Changelog (New games): **Super Robot Taisen: Original Generation 2** (USA, Japan): as in the first game, in battle the window of the unit under the cursor, made as wide as the screen; your unit's window through its whole turn; the unit an enemy attacks; otherwise the Mission and Btl Mastery screens. The logo outside battle and in conversations. The second screen fades with the game.
- Wiki section: as the changelog line, with the known issues above in plain words.
