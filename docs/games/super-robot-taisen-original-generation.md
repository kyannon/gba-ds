# Super Robot Taisen: Original Generation

| | |
|---|---|
| Releases | `AOGE` USA · `AOGP` Europe · `AOGJ` Japan (Super Robot Taisen Original Generation) |
| Dumps | `AOGE` cartridge `58e86266` (tested) · `AOGP` cartridge `bdb86caa` (tested) · `AOGJ` cartridge `75127ec4` (tested) |
| Profile | `src/profiles.c`: the `AOGE` entry (srtog_compose); variants `AOGP`, `AOGJ` |
| Tests | `tests/regress/super-robot-taisen-original-generation.json` (`tools/regress.py super-robot-taisen-original-generation`) |
| Toggle | `pages`: the Mission screen's two (SRTOG-3, SRTOG-10) · GEN-14 |
| Status | in testing (branch `game/super-robot-taisen-original-generation`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list super-robot-taisen-original-generation`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**SRTOG-1. Logo.** Whenever there's nothing for the second screen (SRTOG-2 to SRTOG-4, SRTOG-6, SRTOG-8 to SRTOG-12), it shows the logo (GEN-1): on the title and the menus between battles, in story scenes and conversations, whatever was held before them (a mission's last attack: the owner's bug reports, Dec 19) (and through the fade to an episode's title and the title itself: the owner's bug report, Dec 19, showed a black picture there), and through the enemy's turn (SRTOG-11). (Until side build 5, Dec 19, also through a unit's turn, now SRTOG-8, and while aiming, now SRTOG-9.) The logo is the title's lettering: in the USA and Europe, Super Robot Taisen and Original Generation as painted into the title picture (with the bits of the ring that touch it), without the sky and planet behind it or the copyright line; in Japan, the lettering and its ring, without the menu and copyright line below.

**SRTOG-2. The player's unit under the cursor: its window.** On the battle map in the player's turn, with the cursor free (no window, menu or conversation up) on one of the player's units, the second screen is the window B brings up for it, across the whole screen, as for any other unit (SRTOG-4). (The owner's rule, Dec 19, side build 7: until then the unit's status screen, its five pages turning, which came up unreliably and stuck on the active unit as the cursor moved on.) Taken again only when the cursor or a unit changes; the cursor gliding onto a square counts once it's there (device, Dec 19: moving off a unit and back showed the logo).

**SRTOG-3. An empty square: the Mission screen.** With the cursor free on a square with no unit, the map menu's Mission screen, its two pages in turn (the winning and losing conditions; the Battle Mastery requirement), without the arrows at the ends of their title bars.

**SRTOG-4. Any unit under the cursor: its window.** With the cursor free on a unit, the player's (SRTOG-2), an enemy's or another side's, the window B brings up for it (its pilot and unit, their HP, EN, level, Will, SP and skills, as far as the game tells them: an enemy not yet met shows question marks), across the whole screen (since side build 4, Dec 19; until then as the game draws it, 184 pixels wide, in the middle of black): each of its boxes made wider from its own frame and blue, the text, gauges and portrait as the game draws them. The portrait's box is 16 pixels wider, its blue 8 pixels either side of the portrait; the name and HP box 40 wider, in its right margin (the name, numbers and gauges stay at the left); the pilot's box, SC and Imp 56 wider, the pilot's in the gap between its two columns (LVL, Need, PP and Sup move to the right edge). The game keeps the window narrow to leave the map visible; the second screen has no map to keep clear (as Advance Wars' unit intel, AW-1). *Exception* (the owner's, Dec 19): a window made wider than the game draws it. With that window up on the game screen (the player pressed B), the Mission screen's pages (SRTOG-3), not the window on both screens (the owner's bug report, Dec 19, side build 8: until then the logo).

**SRTOG-5. Game screen untouched.** Nothing leaves the game screen: windows, menus, the forecast, conversations and the battle scene stay where the game draws them.

**SRTOG-6. A fight.** The player's attack: the attacking unit's window (SRTOG-8) while its forecast is on the game screen, through the battle scene, its first moments (the map fading out, the scene's first frames) included (the owner's report, Dec 21: a flicker of the logo there) (or the fight played on the map, with battle animations off) and its results, until the cursor is free again (the owner's bug report, Dec 19, side build 9: until then the forecast). The enemy's attacks come in its turn: the logo (SRTOG-11; until side build 10, Dec 19, its forecast through the battle scene). A state loaded in a fight has nothing to show: the logo.

**SRTOG-8. A unit's turn: its window, held.** Once the player picks a unit (A), its window (SRTOG-2, as last taken with the cursor free on it) stays on the second screen through its whole turn, whatever was shown in between (a forecast previewed while aiming, SRTOG-9), wherever the cursor goes (over enemies, other units, empty squares, its own square: nothing else is shown until the turn is over; the owner's rule, Dec 21): its command menu, its move and move range, the menu after it (Attack, Standby), its weapons' list, its spirit commands, aiming with the cursor on the unit itself or an empty square, its battle forecast on the game screen and its fight (SRTOG-6) (and the moments the move range's pulsing green fades to nothing: the owner's bug report, Dec 19), until the turn ends (Standby, a fight, or B back to a free cursor (B on the copy brings up a unit's or the terrain window only then), where SRTOG-2 to SRTOG-4 take over again). Likewise with the map menu, B's terrain window on an empty square, or a conversation on the map: the second screen as it was. The owner's bug report, Dec 19 (the logo in those menus). A state loaded in a unit's turn has nothing yet to hold: the logo until the cursor is free again on the unit. *By hand* for the spirit commands, which the reports don't reach.

**SRTOG-9. Aiming: the forecast A would show.** While the player aims at a target (after picking a weapon), with the cursor on an enemy, the second screen is the battle forecast for it, as A would bring it up on the game screen, without its middle window's choices; it changes as the cursor moves to another target. On the attacking unit or an empty square, the unit's window (SRTOG-8). (The owner's request, Dec 19.) As aiming begins, the unit stays held (SRTOG-8) until the first target's forecast is ready, a moment later.

**SRTOG-10. SELECT's minimap: the Mission screen.** With the whole map shown small (SELECT), the Mission screen's two pages (SRTOG-3). (The owner's bug report, Dec 19: the logo.) It comes up about a second after the minimap does, once its fade-in is over.

**SRTOG-11. The enemy's turn: the logo.** From the moment the player ends the turn (End Phase, or the last unit done) the second screen shows the logo, through the enemy's moves, its attacks (their forecasts, where the player picks a response, and battle scenes) and the change back, until the player has a free cursor on the map again; then SRTOG-2 to SRTOG-4. (The owner's rule, Dec 19.)

**SRTOG-12. An enemy's range and status screen.** A on an enemy shows its move range on the game screen: the second screen is that unit's window (SRTOG-4), wherever the cursor wanders over the range, until it's closed (the owner's bug report, Dec 20: the player's unit was shown). A again brings up the enemy's status screen (its Unit Info / Pilot Info / Weapon Info tabs) on the game screen: the second screen is the Mission screen (SRTOG-3; it was the logo). The same with a unit's own status screen.

**SRTOG-7. Every release.** The USA, Europe and Japan keep the same memory for all of this; each release's screens are its own (Japan's in Japanese).

## Exceptions

- SRTOG-4: another unit's window made wider than the game draws it, to the whole screen, from its own boxes' frames and blue.

## Not covered yet

- Only the first chapter has been played in the harness (one player's unit, a handful of enemies): later chapters, units with several weapon pages, ships, combined attacks, map weapons, supports, the intermissions and the ending are untested.
- Japan and Europe: checked on the unit's window, the Mission screen and the logo; their fights and enemies' windows are untested.
- Changing the response on the enemy's forecast (counter, defend, evade): the second screen keeps the forecast as it first came up.
- The Easier patch (Japan only, and ports of it to the USA and Europe): untested in GBA DS.

## Facts found so far (for sessions)

- The same RAM in every release (checked at the first map in each). The cursor: x at 0x02019B9E, y at 0x02019BA0 (16 bits each). The units: 80 slots of 0x2C bytes from 0x020234F0, side byte first (0 the player's, 1 the enemy's, 2 others, 0xFF none), then x and y.
- The turn's end: B on the copy brings up a unit's window or the terrain window (srtog_terrain: its frame at x 124/127 and 232/235) only with the cursor free; in a move it takes the cursor back or opens the unit's menu again, aiming the weapon list. No mode value in RAM: the game's map mode lives on its stack (0x03007D80: free 0x02000780/0x020007D0, the unit's menu 3/1, a move or enemy range 0x020043A0/2, aiming 0x1C/7 in USA and Europe), at another depth in Japan, so it isn't used.
- The battle scene's first frames: scene 2 with sprites alone (DISPCNT 0x1000), after the map's fade (scene 1, BG0/1 off).
- A status screen: its tabs' frame along rows 1 and 6 (srtog_status). An enemy's range: the move range's green with no unit's turn under way; on the copy B closes it and takes the cursor back to that enemy (the player's own move: back to the player's unit), B again its window. The cursor can wander over an enemy's range, and its green pulses away, so a free-looking frame after an enemy's range is checked again on the copy (srtogRange), not taken from the cache.
- A conversation on the map: its box's frame (srtog_talk); it ends any hold. Scene 2 is also a chapter's prologue text (DISPCNT 0x1D00, BG1 off): a fight's scene has all four layers (0x1F00).
- 0x02019B71: 1 in the enemy's turn, 0 in the player's (checked through every report on both maps, the enemy forecast fixture, Europe's and Japan's first map: Dec 19). The only RAM the profile reads for the turn.
- 0x0200194A: 0 the title and menus, 1 the battle map (its story scenes too), 2 a fight's battle scene or SELECT's minimap (DISPCNT mode 2, 0x1402; a fight is mode 0). B closes the minimap, the cursor where it was.
- Nothing in RAM found says the map's mode the same way on every map (side build 7): the profile goes by the picture. The cursor free: BG0 empty. Aiming: A on the copy brings up the forecast. A unit's move or aim with nothing on BG0 (the range's green pulses away): B on the copy takes the cursor back, puts the unit back (after its move) or brings back the weapon list (aiming at itself). The turn's state (srtogTurn, srtogFight) lives in the composer between captures: a fight (scene 2) ends the turn, the attacker held until the next free cursor's picture. A unit's turn: anything on BG0 (the move range's green and the weapon list's frame are told apart too). The Mission screen: its frame's probes (srtog_mission_up). B's window: its 184-pixel frame (srtog_window).
- 0x02023492 (a refresh's trigger only): on the second chapter's map the cursor free reads 0x0E or 0, and 0x02023493 0 in the player's turn too (report 3, Dec 19). On the first map: 0xFE also with the cursor free after a chapter's opening conversation, until the player first presses B (the owner's bug report, Dec 19: the logo until then); the cursor free is told by BG0 alone. The unit's turn: 0xA6, 0xB2, 0xDA... in its menus, 0xC2 also while it moves (the move range's green tells it from a free cursor), 0 in its weapon list (told by the list's frame: srtog_weapons) and while aiming (told by A bringing up the forecast on the copy). 0xFF or 0xC2 in the player's turn (0xC2 also with a command menu or the move range up; 0xFF also with B's window), 0xFE a status screen or a conversation, 2 the forecast (it turns 2 a moment before the forecast is drawn), 0 otherwise (the map menu, the enemy's turn). The cursor free is told by BG0 drawing nothing: every window's text is there; their frames, and the move range a unit shows under a resting cursor, are BG1.
- The status screen (shown until side build 7): A on the unit, UP to the menu's last item, A; then A on a heading opens its pages (RIGHT the next), B back to the headings, RIGHT the next heading. B on a unit with the cursor free toggles its window; A then shows its skills and the arrows don't move the cursor.
- The title: the USA's and Europe's are one 256-colour BG2 picture, the lettering painted in (tools/make_logo_masks.py srtog); Japan's lettering and ring are sprites.

## For the merge

- Changelog (New games): **Super Robot Taisen: Original Generation** (USA, Europe, Japan): on the battle map, the window of the unit under the cursor (yours, held through its turn, or an enemy's), made as wide as the screen; the Mission screen on an empty square, on the minimap and while a unit's window is up on the game screen; while aiming, the forecast of the target; your unit's window through your attack; and the logo through the enemy's turn.
- Wiki section: as the changelog line, with the known issues above in plain words.
