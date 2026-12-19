# Super Robot Taisen: Original Generation

| | |
|---|---|
| Releases | `AOGE` USA · `AOGP` Europe · `AOGJ` Japan (Super Robot Taisen Original Generation) |
| Profile | `src/profiles.c`: the `AOGE` entry (srtog_compose); variants `AOGP`, `AOGJ` |
| Tests | `tests/regress/super-robot-taisen-original-generation.json` (`tools/regress.py super-robot-taisen-original-generation`) |
| Toggle | `pages`: a unit's status pages, the Mission screen's two (SRTOG-2, SRTOG-3) · GEN-14 |
| Status | in testing (branch `game/super-robot-taisen-original-generation`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list super-robot-taisen-original-generation`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**SRTOG-1. Logo.** Whenever there's nothing for the second screen (SRTOG-2 to SRTOG-4, SRTOG-6), it shows the logo (GEN-1): on the title and the menus between battles, in story scenes and conversations, on the enemy's turn, in the map menu and its screens, and while the enemy's battle forecast is on the game screen. (Until side build 5, Dec 19, also through a unit's turn, now SRTOG-8, and while aiming, now SRTOG-9.) The logo is the title's lettering: in the USA and Europe, Super Robot Taisen and Original Generation as painted into the title picture (with the bits of the ring that touch it), without the sky and planet behind it or the copyright line; in Japan, the lettering and its ring, without the menu and copyright line below.

**SRTOG-2. The player's unit under the cursor: its status.** On the battle map in the player's turn, with the cursor free (no window, menu or conversation up) on one of the player's units, the second screen is that unit's status screen, the one its command menu's last item (Status) opens, as the game draws it, filling the screen, its pages in turn, 5 seconds each: the unit's two pages (its picture, move, mobility, armour and abilities; then its size, cost, terrain ranks and parts), the pilot's two (stats and spirit commands; then skills and terrain ranks), and the weapons' list (two pages when it has two). Taken again only when the cursor or a unit changes; the cursor gliding onto a square counts once it's there (device, Dec 19: moving off a unit and back showed the logo). (The weapons' list shows the game's own highlight on its first weapon.)

**SRTOG-3. An empty square: the Mission screen.** With the cursor free on a square with no unit, the map menu's Mission screen, its two pages in turn (the winning and losing conditions; the Battle Mastery requirement), without the arrows at the ends of their title bars.

**SRTOG-4. Another unit under the cursor: its window.** With the cursor free on an enemy's (or another side's) unit, the window B brings up for it (its pilot and unit, their HP, EN, level, Will, SP and skills, as far as the game tells them: an enemy not yet met shows question marks), across the whole screen (since side build 4, Dec 19; until then as the game draws it, 184 pixels wide, in the middle of black): each of its boxes made wider from its own frame and blue, the text, gauges and portrait as the game draws them. The portrait's box is 16 pixels wider, its blue 8 pixels either side of the portrait; the name and HP box 40 wider, in its right margin (the name, numbers and gauges stay at the left); the pilot's box, SC and Imp 56 wider, the pilot's in the gap between its two columns (LVL, Need, PP and Sup move to the right edge). The game keeps the window narrow to leave the map visible; the second screen has no map to keep clear (as Advance Wars' unit intel, AW-1). *Exception* (the owner's, Dec 19): a window made wider than the game draws it. The game shows no status screen for those. With that window up on the game screen (the player pressed B), the logo: it isn't shown on both screens.

**SRTOG-5. Game screen untouched.** Nothing leaves the game screen: windows, menus, the forecast, conversations and the battle scene stay where the game draws them.

**SRTOG-6. A fight: the forecast, kept.** The battle forecast (both units, their weapons, HP, EN, level, Will and hit chances), taken as the game draws it before a fight, the player's or the enemy's, is shown through the fight's battle scene, without its middle window's choices (Start, Action, AnimWatch). While the forecast is on the game screen: in the player's turn, the unit held (SRTOG-8); in the enemy's, the logo (SRTOG-1). With battle animations off there's no battle scene: the logo. A state loaded in a battle scene has no forecast to show: the logo until the next.

**SRTOG-8. A unit's turn: its status, held.** Once the player picks a unit (A), its status pages (SRTOG-2, the last of the player's units shown) stay on the second screen through its whole turn: its command menu, its move and move range, the menu after it (Attack, Standby), its weapons' list, its spirit commands, and its battle forecast on the game screen, until the turn ends (Standby, a fight, or B back to a free cursor, where SRTOG-2 to SRTOG-4 take over again). The owner's bug report, Dec 19 (the logo in those menus). *By hand* for the spirit commands, which the reports don't reach.

**SRTOG-9. Aiming: the forecast A would show.** While the player aims at a target (after picking a weapon), the second screen is the battle forecast for the target under the cursor, as A would bring it up on the game screen, without its middle window's choices; it changes as the cursor moves to another target. (The owner's request, Dec 19.) As aiming begins, the unit stays held (SRTOG-8) until the first target's forecast is ready, a moment later.

**SRTOG-7. Every release.** The USA, Europe and Japan keep the same memory for all of this; each release's screens are its own (Japan's in Japanese).

## Exceptions

- SRTOG-4: another unit's window made wider than the game draws it, to the whole screen, from its own boxes' frames and blue.

## Not covered yet

- Only the first chapter has been played in the harness (one player's unit, a handful of enemies): later chapters, units with several weapon pages, ships, combined attacks, map weapons, supports, the intermissions and the ending are untested.
- Japan and Europe: checked on the status, the Mission screen and the logo; their fights and enemies' windows are untested.
- Changing the response on the enemy's forecast (counter, defend, evade): the second screen keeps the forecast as it first came up.
- The Easier patch (Japan only, and ports of it to the USA and Europe): untested in GBA DS.

## Facts found so far (for sessions)

- The same RAM in every release (checked at the first map in each). The cursor: x at 0x02019B9E, y at 0x02019BA0 (16 bits each). The units: 80 slots of 0x2C bytes from 0x020234F0, side byte first (0 the player's, 1 the enemy's, 2 others, 0xFF none), then x and y.
- 0x0200194A: 0 the title and menus, 1 the battle map (its story scenes too), 2 a fight's battle scene.
- 0x02023492: 0xFE also with the cursor free after a chapter's opening conversation, until the player first presses B (the owner's bug report, Dec 19: the logo until then); the cursor free is told by BG0 alone. The unit's turn: 0xA6, 0xB2, 0xDA... in its menus, 0xC2 also while it moves (the move range's green tells it from a free cursor), 0 in its weapon list (told by the list's frame: srtog_weapons) and while aiming (told by A bringing up the forecast on the copy). 0xFF or 0xC2 in the player's turn (0xC2 also with a command menu or the move range up; 0xFF also with B's window), 0xFE a status screen or a conversation, 2 the forecast (it turns 2 a moment before the forecast is drawn), 0 otherwise (the map menu, the enemy's turn). The cursor free is told by BG0 drawing nothing: every window's text is there; their frames, and the move range a unit shows under a resting cursor, are BG1.
- The status screen: A on the unit, UP to the menu's last item, A (the command menu's state byte varies: 0xC2 or 0xB2, so only the status screen itself is checked: 0xFE and its headings' frame); then A on a heading opens its pages (RIGHT the next), B back to the headings, RIGHT the next heading. B on a unit with the cursor free toggles its window; A then shows its skills and the arrows don't move the cursor.
- The title: the USA's and Europe's are one 256-colour BG2 picture, the lettering painted in (tools/make_logo_masks.py srtog); Japan's lettering and ring are sprites.

## For the merge

- Changelog (New games): **Super Robot Taisen: Original Generation** (USA, Europe, Japan): on the battle map, the status screen of your unit under the cursor, its pages turning; an enemy's window; the Mission screen on an empty square; and in a fight, the battle forecast from before it.
- Wiki section: as the changelog line, with the known issues above in plain words.
