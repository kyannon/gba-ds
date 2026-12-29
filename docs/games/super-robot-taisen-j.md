# Super Robot Taisen J

| | |
|---|---|
| Releases | `B6JJ` Japan (Japan only) |
| Dumps | `B6JJ` cartridge `c956fd37` (tested) |
| Mods | `B6JJ` English translation 1.0 by the Romhacking Aerie `3b3cd715` (tested), English translation 1.13 by GameTranslate `7bbf87c3` (tested), English translation 1.14 by GameTranslate `0f0eec5c` (tested) |
| Profile | `src/profiles.c`: the `B6JJ` entry (srj_compose) |
| Tests | `tests/regress/super-robot-taisen-j.json` (`tools/regress.py super-robot-taisen-j`) |
| Toggle | `none`: one picture at a time (GEN-14) |
| Status | in progress (branch `game/super-robot-taisen-j`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list super-robot-taisen-j`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

A first version (Dec 27, 2026), written to match Super Robot Taisen: Original Generation 2's rules (SRTOG2-1 to SRTOG2-10) as closely as J's screens allow, from the owner's three saves.

**SRTJ-1. Outside a battle: the logo.** The title and its menus, the load list, the intermission between scenarios, story scenes, the choice of units before a battle, and the talk on the battle map before a battle starts and after it is won: the logo (GEN-1). Conversations during a battle too. The logo is the title's lettering ("スーパーロボット大戦J" and the big red J; the Romhacking Aerie's translation has "Super Robot Wars" in its place), without the moon and clouds behind it.

**SRTJ-2. In a battle, by default: the Mission screen.** When none of SRTJ-4 to SRTJ-6 applies, the map menu's Mission screen (作戦目的: the winning and losing conditions), as the game draws it: it fills the whole screen. With the cursor on an empty square, with the map menu open, on SELECT's minimap, and in the enemy's turn. It's taken in the player's turn and kept for that battle (a state loaded from another battle, or from earlier in it, has it taken again); a state loaded in the enemy's turn shows the logo until the player's next turn.

**SRTJ-3. Every version.** Japan's is the only release. The two English translations follow every rule here: the Romhacking Aerie's (1.0) keeps the same memory and the same screens, with its own text; GameTranslate's (1.13 and 1.14, Dec 28) keeps the same memory but redraws the windows and menus (the unit's window has its own layout, its bar is 6 rows high), and the second screen shows its windows as it draws them.

**SRTJ-4. A unit under the cursor: its window.** With the cursor free on a unit (the player's, an enemy's or another side's), the status window B brings up for it (the pilot, the robot, their numbers), as the game draws it: it fills the whole screen. It stays while the game screen shows more of that unit (its window, its move range).

**SRTJ-5. The player's unit in its turn: its window, held.** Once the player picks a unit (A, its command menu), its window stays on the second screen for the whole turn: its move, its menus, its weapons, aiming, its battle forecast and its fight, until the turn ends (the fight over, or B back to a free cursor). After a conversation in its turn, the logo until the turn shows it goes on.

**SRTJ-6. An enemy's attack: the unit attacked.** In the enemy's turn, when an enemy attacks one of the player's units, the window of that unit, from the battle forecast (where the game asks how the unit answers) through the battle scene, until the next enemy moves. The window is the one last taken in the player's turn: once a turn, while the cursor rests, the hidden copy takes every one of the player's units' windows (R goes from one to the next), and the cursor's own pictures (SRTJ-4, SRTJ-5) add to them; so its HP and EN can be from before the attack. An attack on a unit not known, or a state loaded in the enemy's turn: the Mission screen (SRTJ-2).

**SRTJ-7. Full-screen pictures.** The unit's window and the Mission screen are the game's own, taken whole: J already draws both across the whole screen, with its blue hexagon background where OG2 leaves the map showing. Nothing is rebuilt (the owner's yes to OG2's rebuilt panels, Dec 27, needs nothing here).

**SRTJ-8. Fades.** The second screen fades to black or to white and back with the game screen, step for step (GEN-30): into and out of battle scenes, conversations and scenarios. A flash all at once (a hit in a battle scene) isn't a fade, and isn't followed.

**SRTJ-9. Game screen untouched.** Nothing leaves the game screen (but the bar of SRTJ-10): windows, menus, the forecast, conversations and the battle scene stay where the game draws them.

**SRTJ-10. The cursor's unit bar left off the game screen.** With the cursor resting on a unit (or R and L going from unit to unit), the game shows the unit's name, pilot, level, HP and EN in a bar along the bottom of the screen; that's what the second screen shows already (SRTJ-4), so the bar isn't drawn on the game screen. J shows no bar while aiming. *Exception* to GEN-2 (the owner's, Dec 27, as OG2's SRTOG2-10).

## Exceptions

- SRTJ-10: the cursor's unit bar left off the game screen.

## Not covered yet

- Played from the owner's three saves (Dec 27): the load list's four data (scenarios 29, 30 and 31 cleared, and a cleared game), a battle's suspend (CONTINUE), and a story scene's suspend. Not yet: conversations in the middle of battles, the player's combined attacks, map weapons, the ending.
- The unit attacked's window can have the HP from before the attack (SRTJ-6). A unit that joins mid-turn is known from the next turn.

## Facts found so far (for sessions)

- 0x02003694: 1 on the battle map with the cursor free and in its menus, windows and the minimap; 0 in a battle scene; 17 elsewhere (the title, the load list, the intermission, story scenes, the choice of units, the talk on the map).
- 0x020341F5: the side whose turn it is (1 the player's, 2 the enemy's; 255 before the battle starts). 0x020341D4: the cursor's x in pixels times 256 (32 bits), its y at 0x020341D8 (a copy at 0x0203611C).
- 0x02029760: the battle's turns so far (16 bits); 0x02029762 every battle's (the load list's 総ターン).
- 0x0202ECF7: what the map shows over the cursor: 0 nothing (the cursor free, the bar, the minimap), 2 the weapons, 4 B's window, 6 the Mission screen, 8 a unit's command menu, 9 the battle forecast, 12 the map menu, 13 a conversation.
- The layers: the map 0x1F00, with the move range or the bar 0x3F00 (window 0); the title 0x1F00 (BG0 the lettering alone, BG3 the moon); battle scenes 0x3F00.
- The bar: BG0 rows 17-19 (BG0's map at 0x06000000, its blank tile 0x03FF), drawn about 6 frames after the cursor stops (0x02034B88 counts the frames it has rested). The map menu's "end the phase?" question starts at row 16.
- B's window comes in 20 frames (0x0202ECF7 is 4 from the 8th); its unit's name at x 2-134, y 104-118. The battle forecast: the player's unit always on the right, its unit's name at x 122-236, y 24-38 (the same pixels as in its window); the enemy's on the left.
- The map menu: A on an empty square (End Phase, Units, Mission, BGM, Search, System, Save); Mission is the third. START on the map asks "Save?"; it doesn't skip story scenes.
- GameTranslate's 1.13 and 1.14 (a 21.9 MB ROM: 0x09000000 holds 0x0000012C, past a 16 MB ROM's end): the screen byte's values for B's window are 2 (the weapons too) and for the Mission screen 8 (a unit's commands too: those come only on a unit, the Mission screen only from an empty square); the map menu 12 and the forecast 9 as Japan's. Its bar: BG0 rows 14-19. Its window's unit name at x 2-160, y 104-118; the forecast's as Japan's. The Aerie's: everything as Japan's.
- The title's lettering is on BG0 alone from frame 1400 (Japan), 2000 (the Aerie's) and 2100 (GameTranslate's, after its own credits screen), and stays.

## For the merge

- Changelog (New games): Super Robot Taisen J (Japan): the Mission screen in a battle, the window of the unit under the cursor, your picked unit's window through its turn and the window of the unit an enemy attacks; the unit bar along the bottom of the game screen is left off. Both English translations (the Romhacking Aerie's 1.0 and GameTranslate's 1.13 and 1.14) work the same.
- Wiki (Supported games): Super Robot Taisen J (Japan; the Romhacking Aerie's and GameTranslate's English translations). In a battle, the second screen shows the Mission screen (the winning and losing conditions), and switches to the status window of the unit under the cursor; once you pick a unit, its window stays for its turn, and in the enemy's turn it shows the window of the unit being attacked. The unit bar along the bottom of the game screen is hidden, since the second screen shows the same unit. Outside battles and during conversations: the logo.
- docs/games/README.md: Super Robot Taisen J, SRTJ, `B6JJ`.
