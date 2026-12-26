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

**SRTOG-1. Outside a battle: the logo.** The title and its menus, the intermission between episodes, a chapter's prologue text, story scenes and conversations, the talk on the battle map before a battle starts and after it is won: the logo (GEN-1). A battle starts when the player first has the cursor free on its map. The logo is the title's lettering: in the USA and Europe, Super Robot Taisen and Original Generation as painted into the title picture (with the bits of the ring that touch it), without the sky and planet behind it or the copyright line; in Japan, the lettering and its ring, without the menu and copyright line below.

**SRTOG-2. In a battle, by default: the Mission screen.** When none of SRTOG-4 to SRTOG-6 applies, the map menu's Mission screen, its two pages in turn (the winning and losing conditions; the Battle Mastery requirement), without the arrows at the ends of their title bars: with the cursor on an empty square, with the map menu open, on SELECT's minimap, and in the enemy's turn. The Mission screen is taken in the player's turn and kept; a state loaded in the enemy's turn shows the logo until the player's next turn.

**SRTOG-3. Every release.** The USA, Europe and Japan keep the same memory for all of this; each release's screens are its own (Japan's in Japanese).

**SRTOG-4. A unit under the cursor: its window.** With the cursor free on a unit (the player's, an enemy's or another side's), the window B brings up for it, made as wide as the screen (SRTOG-7). It stays while the game screen shows more of that unit (its window, its move range, its status screen).

**SRTOG-5. The player's unit in its turn: its window, held.** Once the player picks a unit (A, its command menu), its window stays on the second screen for the whole turn: its move, its menus, its weapons, aiming wherever the cursor goes, its battle forecast and its fight, until the turn ends (Standby, the fight over, or B back to a free cursor).

**SRTOG-6. An enemy's attack: the unit attacked.** In the enemy's turn, when an enemy attacks one of the player's units, the window of that unit, from the battle forecast through the battle scene, until the next enemy moves. The window is the one last taken in the player's turn (SRTOG-4, SRTOG-5), so its HP and EN can be from before the attack. A unit whose window wasn't taken in this episode (the cursor never stopped on it), and an attack on another side's unit: the Mission screen (SRTOG-2).

**SRTOG-7. The unit's window, as wide as the screen.** The window, 184 pixels wide in the game, is made 240 wide: each of its boxes wider from its own frame and blue, the text, gauges and portrait as the game draws them. The portrait's box is 16 pixels wider, its blue 8 pixels either side of the portrait; the name and HP box 40 wider, in its right margin; the pilot's box, SC and Imp 56 wider, the pilot's in the gap between its two columns. The game keeps the window narrow to leave the map visible; the second screen has no map to keep clear (as Advance Wars' unit intel, AW-1). *Exception* (the owner's, Dec 19).

**SRTOG-8. Fades.** The second screen fades to black and back with the game screen (GEN-30): into and out of battle scenes, conversations and episodes.

**SRTOG-9. Game screen untouched.** Nothing leaves the game screen: windows, menus, the forecast, conversations and the battle scene stay where the game draws them.

## Exceptions

- SRTOG-7: the unit's window made wider than the game draws it, to the whole screen, from its own boxes' frames and blue.

## Not covered yet

- Played through the first four episodes (the owner's recording, Dec 25). Later episodes, combined attacks, map weapons, supports and the ending are untested.
- Europe and Japan: checked on the unit's window, the Mission screen and the logo; their fights are untested.
- An enemy's attack on a unit the cursor never stopped on in that episode shows the Mission screen (SRTOG-6), and the window shown can have the HP from before the attack.
- The Easier patch (Japan only, and ports of it to the USA and Europe): untested in GBA DS.

## Facts found so far (for sessions)

- The same RAM in every release (checked at the first map in each). The cursor: x at 0x02019B9E, y at 0x02019BA0 (16 bits each): read them as two 16-bit values (srtog_at), as a 32-bit read there gets the aligned word below and leaves y out (the owner's report, Dec 25: the window stayed as the cursor went up or down). The unit table at 0x020234F0 (0x2C bytes each, side byte first) can't be relied on: in episode 4 it no longer lists the units on the map. The profile doesn't read it.
- 0x02019B71: the side whose turn it is: 0 the player's, 1 the enemy's, 2 a third side's (the enemy's turn goes 1, 2, 0 where there is one).
- 0x0200194A: 0 the title and menus, 1 the battle map (story scenes on maps too), 2 a battle scene, SELECT's minimap (DISPCNT mode 2), a chapter's prologue or the intermission.
- In a battle, BG2 is on (DISPCNT bit 0x0400): the battle map (0x1C00, 0x1E00, 0x1F00), a battle scene (0x1F00, BG2CNT 0x5Axx) and the minimap (0x1402). Story scenes on maps (0x1B00, 0x1800), the intermission (0x1300) and the title have it off; a prologue (scene 2, 0x1D00) has it on but not BG2CNT 0x5Axx. Between scenes the layers are off for a few frames (DISPCNT 0x0000, or 0x1000 at a battle scene's start): the second screen keeps what it had. The talk before a battle is on the battle map (BG2 on): the battle starts at the first free cursor (srtogBattle).
- The cursor free: BG0 draws nothing (every window's, menu's, conversation's and status screen's text is there) and B on the copy, once its cursor has come to rest, brings up a unit's window (srtog_window) or the terrain window with the cursor where it was. The terrain window sits in a corner away from the cursor (top or bottom, left or right: srtog_terrain), and any other window B brings up outside a unit's turn counts as it. A state taken with a direction still held moves the copy's cursor on: then nothing is decided, and the next capture (the cursor's next square, or the refresh a second later) decides. With GBADS_DEBUG the log has a line per capture (`srtog: ...`) saying what was shown and why the old picture was kept. In a unit's move B takes the cursor back; aiming, it brings back the weapon list.
- A unit picked: its command menu (BG0 not empty) right after the cursor was free on the player's unit. A on an enemy shows its range (B closes it), A again its status screen.
- The battle forecast: srtog_forecast. The player's unit is always on its right; in the enemy's turn that is the unit attacked. Its pilot's name (right panel, from x 154, y 100) is drawn in the same font as in the unit's window (from x 4, y 54): the profile matches the two by the name's pixels (srtog_name) to find the unit's window.
- The fades: the whole screen, by BLDCNT darken (0x00FF) and BLDY (hud.fadeWhole).
- The Mission screen: A on an empty square (the map menu), DOWN twice, A; RIGHT the second page (srtog_mission; srtog_mission_up tells it's up).
- The title: the USA's and Europe's are one 256-colour BG2 picture, the lettering painted in (tools/make_logo_masks.py srtog); Japan's lettering and ring are sprites.

## For the merge

- Changelog (New games): **Super Robot Taisen: Original Generation** (USA, Europe, Japan): in battle, the window of the unit under the cursor, made as wide as the screen; your unit's window through its whole turn; the unit an enemy attacks; otherwise the Mission screen. The logo outside battle. The second screen fades with the game.
- Wiki section: as the changelog line, with the known issues above in plain words.
