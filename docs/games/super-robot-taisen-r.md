# Super Robot Taisen R

| | |
|---|---|
| Releases | `AJ9J` Japan (Japan only) |
| Dumps | `AJ9J` cartridge `df7f91bc` (tested) |
| Mods | `AJ9J` English translation 1.2.12 by GameTranslate `38462a17` (tested), Easier by Gigan `0791d25e` (tested), English translation 1.2.12 by GameTranslate with Easier `e12f59b9` (tested) |
| Profile | `src/profiles.c`: the `AJ9J` entry (srx_compose, shared with the other two of Super Robot Taisen A, R and D) |
| Tests | `tests/regress/super-robot-taisen-r.json` (`tools/regress.py super-robot-taisen-r`) |
| Toggle | `none`: one picture at a time (GEN-14) |
| Status | testing |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list super-robot-taisen-r`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

A first version (Dec 28, 2026), written to match Super Robot Taisen J's rules (SRTJ-1 to SRTJ-9) as closely as this game's screens allow, from the owner's saves. Super Robot Taisen A, R and D share their screens, and their rules are the same.

**SRTR-1. Outside a battle: the logo.** The title and its menus, the load list, the intermission between scenarios, story scenes, the choice of units before a battle, and the map before the battle's first turn, and GAME OVER: the logo (GEN-1). Every conversation, before, during and after a battle, too, but the lines spoken in an attack (SRTR-5, SRTR-6). The logo is the title's lettering ("スーパーロボット大戦") and its red R, without the moon and Earth behind them or the blue outline round the R. The game starting again (GBA DS's Restart game, or the game's own soft reset) is outside a battle too: its boot screens show the logo, not the last unit's window (the owner's bug report, Dec 29).

**SRTR-2. In a battle, by default: the Mission screen.** When none of SRTR-4 to SRTR-6 applies, the map menu's Mission screen (作戦目的: the winning and losing conditions), as the game draws it: it fills the whole screen. With the cursor on an empty square, with the map menu open, and in the enemy's turn. It's taken in the player's turn and kept for that battle (a state loaded from another scenario has it taken again); a state loaded in the enemy's turn shows the logo until the player's next turn. The hidden copy opens it from a square with no unit on it, and keeps it only if it covers the screen in its dark colours (R, Dec 29: A on a unit brought up its commands instead, and their third item, 分離, asked "separate?", which was taken for it).

**SRTR-3. Every version.** Japan's is the only release. GameTranslate's English translation (1.2.12, Dec 29) follows every rule here: it keeps the same memory and the same screens, with its own text. Its Objective screen leaves more of the menu's black in place, so less of the picture changes when it opens. Gigan's Easier patch (Oct 2023, for Japan's game) follows every rule too: it changes only costs, funds and units' numbers. It changes none of the bytes the translation changes, and its changes work in the translated game (SP costs checked, Dec 29). Both patches can be on together, the translation first, then Easier. The other way round, GBA DS doesn't apply the translation (its BPS is made for the unchanged game only) and says so in the Patches menu.

**SRTR-4. A unit under the cursor: its window.** With the cursor resting on a unit (the player's, an enemy's or another side's), the window B brings up for it, made as big as the whole second screen (SRTR-7). It stays while the game screen shows that window itself.

**SRTR-5. The player's unit in its turn: its window, held.** Once the player picks a unit (A, its commands), its window stays on the second screen for the whole turn: its move, its menus, its weapons, aiming, the battle forecast, its fight and the lines spoken before and after it, until the cursor is free again (the owner's wish, Dec 29: not the logo for those lines).

**SRTR-6. An enemy's attack: the unit attacked.** In the enemy's turn, when an enemy attacks one of the player's units, that unit's window, from the battle forecast (where the game asks how the unit answers) through the battle scene and the lines spoken in it, until the next enemy moves. The window is the one last taken in the player's turn: while the cursor rests, the hidden copy takes every one of the player's units' windows (L goes from one to the next), and keeps each by the square the unit stands on; a unit that moves is taken again at the next rest. So its HP and EN can be from before the attack. An attack on a unit not known (one that moved after the last rest, or a state loaded in the enemy's turn): the Mission screen (SRTR-2).

**SRTR-7. The unit's window as big as the screen.** The window B brings up is made as big as the whole second screen from the game's own picture of it: its rows repeated where its boxes are empty (a row the same as the ones above and below it), shared out from top to bottom, so the boxes grow and the map round them goes. R's: the window's rows of boxes, from below its top 24 rows to above the map's last 12, spread over the whole height. The game keeps its windows small to leave the map visible; the second screen has no map to keep clear. *Exception* (the owner's, Dec 29, as OG2's SRTOG2-7).

**SRTR-8. Fades and cuts to black.** The second screen, the logo and the windows alike, fades to black or to white and back with the game screen, step for step, by the game's own fade (its BLDY, its palette, or the picture going dark: the intermission's Next Map darkens only the colours in use, the owner's report, Dec 29): into and out of battle scenes, conversations and scenarios (GEN-30). A cut to black on the game screen is the second screen's too, on the same frames, and back at once unless the game fades in (the owner's, Dec 29). A flash all at once (a hit in a battle scene) isn't a fade, and isn't followed.

**SRTR-9. Game screen untouched.** Nothing leaves the game screen: windows, menus, the forecast, conversations and the battle scene stay where the game draws them (GEN-2).

## Exceptions

- SRTR-7: the unit's window made as big as the whole screen.

## Not covered yet

- Played from the owner's saves and a bot that ran every scenario (Dec 28): the player's units' windows, the map menu, the Mission screen, the enemy's attacks, conversations in the middle of battles. Not yet: the player's combined attacks, map weapons, the ending.
- The unit attacked's window can have the HP from before the attack (SRTR-6).

## Facts found so far (for sessions)

- 0x02014504: the mode. 0 the cursor free; 2 a window, menu or panel over the map (B's window, a unit's commands, the map menu, the Mission screen, the terrain's panel on an empty square, the enemy's battle forecast); 3 a unit's move range; 4 an enemy's range; 10 an enemy aiming; 15 aiming; 16 an enemy moving; 22 the enemy's forecast coming in; 28 a conversation; 29 a battle scene or a scripted event on the map; 1, 17, 25, 26, 27 between those.
- 0x020148EC: the side whose turn it is (1 the player's, 2 the enemy's; 0 in the story before a battle starts, and kept as it was after one).
- 0x03005905: 1 while a scenario's map is loaded (story scenes too); 0 at the intermission and the load list.
- 0x02014AC4: the cursor's x in pixels times 256 (32 bits), its y at 0x02014AC8. At the enemy's forecast, the cursor is on the unit attacked.
- 0x02000C0F: the scenario's number (an internal one).
- A battle scene: BG1CNT's bit 14 (0x4209; 0x0209 on the map).
- The menus' highlight is 009800. B's window changes rows 24-159; A puts it away (B doesn't). The map menu: A on an empty square (Phase end, Units, Mission, Spirit search, Grid, Save); Mission is the third.
- The title's lettering is on BG1, its R on BG2; the blue outline and PUSH START are sprites, the moon and Earth BG3.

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
