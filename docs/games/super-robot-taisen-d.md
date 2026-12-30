# Super Robot Taisen D

| | |
|---|---|
| Releases | `A6SJ` Japan (Japan only) |
| Dumps | `A6SJ` cartridge `efb45117` (tested) |
| Mods | `A6SJ` English translation 1.3.6 by GameTranslate `89f98f8f` (tested), Easier by Gigan `7b02c47d` (tested), English translation 1.3.6 by GameTranslate with Easier `fa21afe6` (tested) |
| Profile | `src/profiles.c`: the `A6SJ` entry (srx_compose, shared with the other two of Super Robot Taisen A, R and D) |
| Tests | `tests/regress/super-robot-taisen-d.json` (`tools/regress.py super-robot-taisen-d`) |
| Toggle | `none`: one picture at a time (GEN-14) |
| Status | testing |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list super-robot-taisen-d`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

A first version (Dec 28, 2026), written to match Super Robot Taisen J's rules (SRTJ-1 to SRTJ-9) as closely as this game's screens allow, from the owner's saves. Super Robot Taisen A, R and D share their screens, and their rules are the same.

**SRTD-1. Outside a battle: the logo.** The title and its menus, the load list, the intermission between scenarios, story scenes, the choice of units before a battle, and the map before the battle's first turn, and GAME OVER: the logo (GEN-1). Every conversation, before, during and after a battle, too, but the lines spoken in an attack (SRTD-5, SRTD-6). The logo is the title's lettering ("スーパーロボット大戦") and its D alone, cut close: without the fireball round them, the Earth behind them or PUSH START (the owner's wish, Dec 29: the fireball's edges were rough; it crosses the lettering only on parts of the D). The game starting again (GBA DS's Restart game, or the game's own soft reset) is outside a battle too: its boot screens show the logo, not the last unit's window (the owner's bug report, Dec 29).

**SRTD-2. In a battle, by default: the Mission screen.** When none of SRTD-4 to SRTD-6 applies, the map menu's Mission screen (作戦目的: the winning and losing conditions), as the game draws it: it fills the whole screen. With the cursor on an empty square, with the map menu open, and in the enemy's turn. It's taken in the player's turn and kept for that battle (a state loaded from another scenario has it taken again); a state loaded in the enemy's turn shows the logo until the player's next turn. The hidden copy opens it from a square with no unit on it, and keeps it only if it covers the screen in its dark colours (R, Dec 29: A on a unit brought up its commands instead, and their third item, 分離, asked "separate?", which was taken for it).

**SRTD-3. Every version.** Japan's is the only release. GameTranslate's English translation (1.3.6, Dec 29) follows every rule here: it keeps the same memory and the same screens, with its own text. An enemy's window shows no question marks for its unknown HP and EN, as in the game itself. Gigan's Easier patch (Oct 2023, for Japan's game) follows every rule too: it changes only costs, funds and units' numbers. It changes none of the bytes the translation changes, and its changes work in the translated game (SP costs checked, Dec 29). Both patches can be on together, in either order (both are IPS files, and they change different bytes).

**SRTD-4. A unit under the cursor: its window.** With the cursor resting on a unit (the player's, an enemy's or another side's), the window B brings up for it, made as big as the whole second screen (SRTD-7). It stays while the game screen shows that window itself.

**SRTD-5. The player's unit in its turn: its window, held.** Once the player picks a unit (A, its commands), its window stays on the second screen for the whole turn: its move, its menus, its weapons, aiming, the battle forecast, its fight and the lines spoken before and after it, until the cursor is free again (the owner's wish, Dec 29: not the logo for those lines).

**SRTD-6. An enemy's attack: the unit attacked.** In the enemy's turn, when an enemy attacks one of the player's units, that unit's window, from the battle forecast (where the game asks how the unit answers) through the battle scene and the lines spoken in it, until the next enemy moves. The window is the one last taken in the player's turn: while the cursor rests, the hidden copy takes every one of the player's units' windows (L goes from one to the next), and keeps each by the square the unit stands on; a unit that moves is taken again at the next rest. So its HP and EN can be from before the attack. An attack on a unit not known (one that moved after the last rest, or a state loaded in the enemy's turn): the Mission screen (SRTD-2).

**SRTD-7. The unit's window as big as the screen.** The window B brings up is made as big as the whole second screen from the game's own picture of it: its rows repeated where its boxes are empty (a row the same as the ones above and below it), shared out from top to bottom, so the boxes grow and the map round them goes. D's: its rows of boxes spread over the whole height, its grid drawn again 8 pixels apart, behind the boxes only: a portrait's own black stays black (the owner's bug report, Dec 29); where no row is empty right across (an enemy's window, with its skills down its right side), rows of space are added between the rows that differ least, the frames' lines carried on through them. The game's grid pulses from black to blue and back; the second screen draws it at its bluest, on the window and on the Mission screen (the owner's, Dec 29). The game keeps its windows small to leave the map visible; the second screen has no map to keep clear. *Exception* (the owner's, Dec 29, as OG2's SRTOG2-7).

**SRTD-8. Fades and cuts to black.** The second screen, the logo and the windows alike, fades to black or to white and back with the game screen, step for step, by the game's own fade (its BLDY, its palette, or the picture going dark: the intermission's Next Map darkens only the colours in use, the owner's report, Dec 29): into and out of battle scenes, conversations and scenarios (GEN-30). A cut to black on the game screen is the second screen's too, on the same frames, and back at once unless the game fades in (the owner's, Dec 29). A flash all at once (a hit in a battle scene) isn't a fade, and isn't followed.

**SRTD-9. Game screen untouched.** Nothing leaves the game screen: windows, menus, the forecast, conversations and the battle scene stay where the game draws them (GEN-2).

## Exceptions

- SRTD-7: the unit's window made as big as the whole screen.

## Not covered yet

- Played from the owner's saves and a bot that ran every scenario (Dec 28): the player's units' windows, the map menu, the Mission screen, the enemy's attacks, conversations in the middle of battles. Not yet: the player's combined attacks, map weapons, the ending.
- The unit attacked's window can have the HP from before the attack (SRTD-6).

## Facts found so far (for sessions)

- 0x02016D94: the mode, as R's: 0 the cursor free; 2 a window, menu or panel over the map (the enemy's battle forecast too); 3 a move range; 4 an enemy's range; 10 an enemy aiming; 18 an enemy moving; 20 a battle scene; 22 the enemy's forecast coming in; 29 a conversation; 27, 30 between those.
- 0x02017094: the side whose turn it is (1 the player's, 2 the enemy's; 0 before a battle starts).
- 0x020156F3: 1 while a scenario's map is loaded; 0 at the intermission and the load list.
- 0x020171F4: the cursor's x in pixels times 256 (32 bits), its y at 0x020171F8. At the enemy's forecast, the cursor is on the unit attacked.
- 0x020010E0: the scenario's number (an internal one; 0x020010E8 is the number shown).
- A battle scene: BG1CNT's bit 14, as R's.
- The menus' highlight is 009800 (a unit's commands about 140 pixels of it). B's window changes rows 8-151 and leaves rows 0-5 and 154-159 as they were; B puts it away (A opens the unit's full status). The cursor resting on a unit shows a small HP and EN gauge beside it. L and R go from one of the player's units to the next.
- The title's lettering is on BG1, its D on BG2, the flames and PUSH START sprites (PUSH START below row 124), the Earth BG3. The logo is BG1 and BG2.
- 0x020156F3 is 0 from the end of a battle scene until the cursor is free again: a battle known is kept through that, and forgotten when the scenario's number changes. The mode 29 also runs D's other scripted moments (a pause after a battle): a conversation is told by its box too, dark blue in rows 4-8 (the top box) or 124-128 (the bottom one).

## For the merge

Changelog (New games; one line for the three):

- **Super Robot Taisen A, R and D** (Japan, GameTranslate's English translations: A 1.1.6, R 1.2.12, D 1.3.6, and Gigan's Easier patches, alone or with a translation): in battle, the Mission screen; the window of the unit under the cursor; your unit's window through its whole turn; and the unit an enemy attacks. The unit windows (and A's Mission screen) are made as big as the whole screen. Outside battle and in conversations, the logo. Known issues: a unit that moved after the cursor last rested is known for the enemy's attacks only from the next rest; combined attacks and map weapons haven't been tried yet.

Wiki (Supported games, one section for the three):

## Super Robot Taisen A, R and D

The Japanese releases, and GameTranslate's English translations (A 1.1.6, R 1.2.12 and D 1.3.6), patched beforehand or through Extras > Patches.

- **In battle,** the second screen shows the Mission screen (the winning and losing conditions) while the cursor is on an empty square, in the map menu and in the enemy's turn.
- **With the cursor on a unit,** its status window (pilot, robot, HP and EN), made as big as the whole screen. Once you pick one of your units, its window stays up through its whole turn: moving, choosing a weapon and the battle.
- **When an enemy attacks,** the window of the unit it attacks.
- **Outside battle** (the title, the intermission, story scenes, the choice of units) and **in conversations,** the logo. The second screen fades to black or white with the game.
