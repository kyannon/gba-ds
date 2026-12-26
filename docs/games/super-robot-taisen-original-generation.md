# Super Robot Taisen: Original Generation

| | |
|---|---|
| Releases | `AOGE` USA · `AOGP` Europe · `AOGJ` Japan (Super Robot Taisen Original Generation) |
| Dumps | `AOGE` cartridge `58e86266` (tested) · `AOGP` cartridge `bdb86caa` (tested) · `AOGJ` cartridge `75127ec4` (tested) |
| Profile | `src/profiles.c`: the `AOGE` entry (srtog_compose); variants `AOGP`, `AOGJ` |
| Tests | `tests/regress/super-robot-taisen-original-generation.json` (`tools/regress.py super-robot-taisen-original-generation`) |
| Toggle | `pages`: the Mission screen's two (SRTOG-3) · GEN-14 |
| Status | in testing (branch `game/super-robot-taisen-original-generation`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list super-robot-taisen-original-generation`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

These rules were written again from the start on Dec 25, 2026, from the owner's play through the first four episodes (a recording of every button pressed). The rules before them are gone; a number in an older commit or bug report means an older rule.

**SRTOG-1. Outside a battle: the logo.** The title and its menus, the intermission between episodes, a chapter's prologue text, story scenes and conversations, the talk on the battle map before a battle starts and after it is won, the items got at its end: the logo (GEN-1). Conversations during a battle too, their box at the bottom or the top of the screen. A battle starts when the player first has the cursor free on its map, whatever the game's settings (the map grid on or off). The logo is the title's lettering and the ring round it, whole from top to bottom, in every release: in the USA and Europe as painted into the title picture, without the sky and planet behind it or the copyright line; in Japan, without the menu and copyright line below, and without the blue line round the ring and the lettering's plates (the USA's ring has none).

**SRTOG-2. In a battle, by default: the Mission screen.** When none of SRTOG-4 to SRTOG-6 applies, the map menu's Mission screen, its two pages in turn (the winning and losing conditions; the Battle Mastery requirement), without the arrows at the ends of their title bars: with the cursor on an empty square, with the map menu open, on SELECT's minimap, and in the enemy's turn. The Mission screen is taken in the player's turn and kept for that battle (a state loaded from another battle, or from earlier in it, has it taken again); a state loaded in the enemy's turn shows the logo until the player's next turn.

**SRTOG-3. Every release.** The USA, Europe and Japan keep the same memory for all of this; each release's screens are its own (Japan's in Japanese).

**SRTOG-4. A unit under the cursor: its window.** With the cursor free on a unit (the player's, an enemy's or another side's), the window B brings up for it, made as wide as the screen (SRTOG-7). It stays while the game screen shows more of that unit (its window, its move range, its status screen).

**SRTOG-5. The player's unit in its turn: its window, held.** Once the player picks a unit (A, its command menu), its window stays on the second screen for the whole turn: its move, its menus, its weapons, aiming wherever the cursor goes, its battle forecast and its fight, until the turn ends (Standby, the fight over, or B back to a free cursor). After a conversation in its turn, the logo until the turn shows it goes on (its weapons, a forecast, a battle scene): a fight that wins the battle goes on into its story.

**SRTOG-6. An enemy's attack: the unit attacked.** In the enemy's turn, when an enemy attacks one of the player's units, the window of that unit, from the battle forecast through the battle scene, until the next enemy moves (a conversation before the battle scene: the logo, then the window again for the battle scene). The window is the one last taken in the player's turn: once a turn, while the cursor rests, the hidden copy takes every one of the player's units' windows (R goes from one to the next), and the cursor's own pictures (SRTOG-4, SRTOG-5) add to them; so its HP and EN can be from before the attack. An attack on another side's unit, or a state loaded in the enemy's turn: the Mission screen (SRTOG-2).

**SRTOG-7. The unit's window, as wide as the screen.** The window, 184 pixels wide in the game, is made 240 wide: each of its boxes wider from its own frame and blue, the text, gauges and portrait as the game draws them. The portrait's box is 16 pixels wider, its blue 8 pixels either side of the portrait; the name and HP box 40 wider, in its right margin; the pilot's box, SC and Imp 56 wider, the pilot's in the gap between its two columns. The game keeps the window narrow to leave the map visible; the second screen has no map to keep clear (as Advance Wars' unit intel, AW-1). *Exception* (the owner's, Dec 19).

**SRTOG-8. Fades.** The second screen fades to black and back with the game screen (GEN-30): into and out of battle scenes, conversations and episodes.

**SRTOG-9. Game screen untouched.** Nothing leaves the game screen: windows, menus, the forecast, conversations and the battle scene stay where the game draws them.

## Exceptions

- SRTOG-7: the unit's window made wider than the game draws it, to the whole screen, from its own boxes' frames and blue.

## Not covered yet

- Played through the first four episodes (the owner's recording, Dec 25). From the owner's endgame save (Dec 25), 66 of the 75 scenarios started from the intermission and played two turns by a script (the stress test: the story, Team Select, the cursor over units, a minimap, the enemy's range and status screen, attacks, End Phase, the enemy's turn); the nine others (scenario numbers 0x08, 0x09, 0x12, 0x38, 0x39, 0x3C, 0x41, 0x4A, 0x4F) start in a way the script couldn't get past (a ship's launch, units placed by hand). Not played: combined attacks, map weapons, transforming, SRX forming, the ending.
- Europe and Japan: your endgame save loads in both (the same save format), so the same scenarios were played there by the script (Dec 26): the unit's window, the Mission screen, the minimap, the player's attack and an enemy's, conversations (the box at the top too), the grid off, another battle's state loaded, the title and the intermission all have cases in both.
- The unit attacked's window can have the HP from before the attack (SRTOG-6). A unit that joins mid-turn is known from the next turn.
- The Easier patch (Japan only, and ports of it to the USA and Europe): untested in GBA DS.

## Facts found so far (for sessions)

- The same RAM in every release (checked at the first map in each). The cursor: x at 0x02019B9E, y at 0x02019BA0 (16 bits each): read them as two 16-bit values (srtog_at), as a 32-bit read there gets the aligned word below and leaves y out (the owner's report, Dec 25: the window stayed as the cursor went up or down). The unit table at 0x020234F0 (0x2C bytes each, side byte first) can't be relied on: in episode 4 it no longer lists the units on the map. The profile doesn't read it.
- 0x02019B71: the side whose turn it is: 0 the player's, 1 the enemy's, 2 a third side's (the enemy's turn goes 1, 2, 0 where there is one).
- 0x0200194A: 0 the title and menus, 1 the battle map (story scenes on maps too), 2 a battle scene, SELECT's minimap (DISPCNT mode 2), a chapter's prologue or the intermission.
- BG2 is the map's grid, an option the player can turn off (the endgame save has it off: its battle maps are DISPCNT 0x1800, 0x1B00): it doesn't tell a battle. Out of a battle: scene 0, scene 2 with BG1 off (a prologue, 0x1D00) or BG2 and BG3 off (the intermission, 0x1300). A battle starts at the first free cursor (srtogBattle); story scenes on maps before it are the logo. Between scenes the layers are off for a few frames (DISPCNT 0x0000, or 0x1000 at a battle scene's start): the second screen keeps what it had. A battle scene is scene 2 (BG2CNT 0x5A02, 0x5A42, 0xDA02); the minimap scene 2 in mode 2.
- The cursor free: BG0 draws nothing (every window's, menu's, conversation's and status screen's text is there) and B on the copy, once its cursor has come to rest, brings up a unit's window (srtog_window) or the terrain window with the cursor where it was. The terrain window sits in a corner away from the cursor (top or bottom, left or right: srtog_terrain), and any other window B brings up outside a unit's turn counts as it. A state taken with a direction still held moves the copy's cursor on: then nothing is decided, and the next capture (the cursor's next square, or the refresh a second later) decides. With GBADS_DEBUG the log has a line per capture (`srtog: ...`) saying what was shown and why the old picture was kept. In a unit's move B takes the cursor back; aiming, it brings back the weapon list.
- A unit picked: its command menu (BG0 not empty) right after the cursor was free on the player's unit. A on an enemy shows its range (B closes it), A again its status screen. R and L jump the cursor from one of the player's units to the next (not other sides'; the first R can stay put): srtog_sweep. Battleships' windows are the same shape as other units'.
- A conversation's box (srtog_talk) is 48 rows high across the screen, at the bottom or (story scenes with a place's name) the top, with a portrait box at one end. Team Select (the map menu can open it in a battle) has the Mission screen's frame probes too: its title bar is in three boxes (x 40 and 200).
- The battle forecast: srtog_forecast. The player's unit is always on its right; in the enemy's turn that is the unit attacked. Its pilot's name (right panel, x 154 to 236, y 100 to 113) is drawn in the same font as in the unit's window (x 4 to 100, y 54 to 67; row 68 is the next line's top in Japanese): the profile matches the two by the name's pixels (srtog_name) to find the unit's window.
- The fades: the whole screen, by BLDCNT darken (0x00FF) and BLDY (hud.fadeWhole).
- The Mission screen: A on an empty square (the map menu), DOWN twice (or three times, where a battle adds an item), A; RIGHT the second page (srtog_mission; srtog_mission_up tells it's up). Taken again after a conversation (its conditions can change); if that fails, the one kept stays.
- 0x02019B61: the battle's scenario number (the intermission's next is at + 1, 0x02019B62); 0x02019BAC: turns so far. Another scenario, or turns gone back, means a state from another moment was loaded: the Mission screen and the units' windows kept are dropped (the owner's report, Dec 26: slot 7's Mission screen stayed with slot 8 loaded).
- The title: the USA's and Europe's are one 256-colour BG2 picture, the lettering and ring painted in (tools/make_logo_masks.py srtog: rows 3 to 118, the ring's silver kept and its sky-blue edge left out); Japan's lettering and ring are sprites, rows 1 to 120 (maxY 121), with a two-shade blue line round them (0x00528C outside, 0x1884CE inside) that edgeClear takes off.

## For the merge

- Changelog (New games): **Super Robot Taisen: Original Generation** (USA, Europe, Japan): in battle, the window of the unit under the cursor, made as wide as the screen; your unit's window through its whole turn; the unit an enemy attacks; otherwise the Mission screen. The logo outside battle and in conversations. The second screen fades with the game.
- Wiki section: as the changelog line, with the known issues above in plain words.
