# Super Street Fighter II Turbo: Revival (Super Street Fighter II X: Revival in Japan)

| | |
|---|---|
| Releases | `AXRE` USA · `AXRP` Europe (first ROM and Rev 1) · `AXRJ` Japan (Super Street Fighter II X: Revival) |
| Dumps | `AXRE` cartridge `063045aa` (tested), Virtual Console `17d7636a` · `AXRP` cartridge `461b4590` (tested), Rev 1 `459600a9` (tested), Rev 1, Virtual Console `8d423e8d` · `AXRJ` cartridge `7a2c0d61` (tested), Virtual Console `660c5754` |
| Profile | `src/profiles.c`: the `AXRE` entry and `ssf_screen`; `AXRP` (`ssf_eur`: its title comes later) and `AXRJ` (`ssf_jpn`: its own title) are variants of it |
| Tests | `tests/regress/super-street-fighter-ii-turbo-revival.json` (`tools/regress.py super-street-fighter-ii-turbo-revival`) |
| Toggle | `none`: one picture, nothing to turn (SSF-3) · GEN-14 |
| Status | on the branch `game/super-street-fighter-ii-turbo-revival` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list super-street-fighter-ii-turbo-revival`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

This is a one-on-one fighting game, like Street Fighter Alpha 3, and its second screen follows that game's (SFA-1 to SFA-7).

- **In a fight, the HUD moves over (Philosophy, 1 and 2).** The health bars, portraits, names, time, rounds won and super gauges are read at a glance. On the second screen they no longer cover the top and bottom of the stage. The game has no move list, map or status screen to show instead.
- **What's said to the player stays (Philosophy, 2).** ROUND, FIGHT, the hit counts, K.O. and the pause menu are in the middle of the screen, where the player is looking.
- **Behind the HUD, the stage and the two portraits (an exception, the owner's choice, Dec 27, 2026).** The stage without the fighters, still and dimmed (GEN-29), with the two portraits of the VS screen over it (SSF-7), as in Street Fighter Alpha 3 (SFA-6).
- **Everywhere else, the logo (Philosophy, 2).** The menus, the VS screen, the win quotes and the bonus stages have nothing to move. The bonus stages have a score and a time of their own, not the fight's HUD, so they stay as the game draws them.

## Rules

**SSF-1. Logo.** The logo is the title's lettering: SUPER, STREET FIGHTER II, TURBO (in Japan, the X) and the REVIVAL plaque. The title's light still shows between the letters. PRESS START, the burst of light round the lettering and Japan's (R) are left out.

**SSF-2. Outside fights: the logo.** The second screen shows the logo, idle (GEN-1), from power-on through the company screens, the opening, the title, the demo fights, the Mode menu, the options, the player and speed select, the world map, the VS screen, the win quotes, the continue count, and the two bonus stages (the car and the barrels).

**SSF-3. Fights: the HUD on the second screen.** From a fight's first frame to the end of its last round, the fight's HUD is on the second screen and not on the game screen. Each piece is at its own size, where the game puts it. At the top: both portraits, health bars and names, the time, and the rounds won (V). At the bottom: both super gauges, with SUPER on a full one. Nothing of the fighters goes with them. Behind them is the stage being fought on, without the fighters, held still and dimmed (GEN-29), with the two portraits over it (SSF-7). It doesn't darken with the band the game draws behind ROUND, FIGHT and K.O. The Training mode is a fight too.

**SSF-4. The game screen in a fight.** The game screen shows the stage, the fighters and everything they throw, without the HUD. What the game writes in the middle of the screen (ROUND, FIGHT, FIRST ATTACK, COUNTER ATTACK, the hit counts, K.O.) stays there.

**SSF-5. Paused.** START in a fight shows PAUSE (Continue, Button, Exit) on the game screen, without the game's HUD. The second screen stays as it was. Exit goes to the Mode menu, and the logo. *Known issue:* a state saved while paused shows the logo until the pause ends, unless GBA DS saved it: there's no HUD to take a picture of.

**SSF-6. Super moves.** The game takes its own HUD away while a super move starts, and on the yellow burst when a super move wins the round. The second screen keeps the HUD as it was until the game brings it back. *Known issue:* a state loaded in one of those moments shows the logo until then.

**SSF-7. The two portraits behind the HUD (an exception, see "Why these screens").** When the game shows its VS screen, the second screen keeps the two portraits. In the fight they fill each side of the second screen, at their own size and full brightness, over the dimmed stage and under the HUD. Nothing else of the VS screen is kept: not its white background, the VS or the lettering. They stay until the next VS screen or the Mode menu, and are kept in GBA DS's states. A fight with no VS screen before it has the stage alone: Training, which never shows one, and a fight loaded from a state without the portraits.

**SSF-8. Every release.** Europe's two ROMs and Japan's follow the same rules as the USA's.

## Addresses

All four ROMs: the same registers and video memory. No work RAM is read.

- **The HUD** is BG3, which holds nothing else: BG3CNT `0x1F0C` or `0x1F0D` by stage (its map at `0x0600F800`). The map starts with the first portrait's frame, `0xF062 0xF001`, while the HUD is drawn, and with blank tiles, `0xF000 0xF000`, while the pause menu is.
- **The stage** is BG0 to BG2 (Vega's has no BG2). Its layers' order and priorities change by stage.
- **The HUD's sprites**, always in the same places: the first portrait at (2, 0), tiles 280-283 and 344-347, palette 6; the second at (214, 0), tiles 284-287 and 348-351, palette 7; the time's digits at (112, 7) and (120, 7), tiles 264-273, palette 10; SUPER at (16, 152) and (192, 152), tiles 256-263, palette 10. In all of Guile's Arcade run no other sprite used tiles 256-351.
- **A super move's start:** BG3 off, its map as it was, the stage and both fighters on. **A super finish:** BG0 alone with BG0CNT `0x1C00`, BG1CNT still a stage's (`0x5xxx`). **A fight's first frames:** BG3 off, its map drawn, no sprites on.
- **ROUND, FIGHT and K.O.** come with a band across the stage, darkened by BLDCNT `0x00EF` inside window 0.
- **The VS screen:** BG0CNT `0x1F80` (both portraits, clear where the white shows), BG1CNT `0x1E8D` (the white). Its VS is `0xFF7B00` at full brightness. The win quotes use other values. The Mode menu has BG1CNT `0x0A00`.
- **The title** is up about frames 1040-1400 (USA, Japan) and 1440-1840 (Europe) from power-on.

## Not covered yet

- **V.S. mode** (two players, link): can't be played without a second GBA. Its fights should follow SSF-3 to SSF-7.
- **Survival and Time Attack** (unlocked with VS points), and Akuma as a playable fighter: not reached. The same HUD is expected.
- **The ending and credits:** not reached. The recorded run ends at Shin Akuma's fight. The logo is expected (SSF-2).

## For the merge

**Changelog:** **Super Street Fighter II Turbo: Revival** (USA, Europe and Japan's Super Street Fighter II X: Revival): in a fight, the health bars, portraits, time, rounds and super gauges move to the second screen, over the stage and the two fighters' portraits from the VS screen. ROUND, FIGHT, the hit counts, K.O. and the pause menu stay on the game screen. Everywhere else, the bonus stages included, the logo. Known issue: a state from another emulator saved while paused shows the logo until the pause ends.

**Wiki, table:** Super Street Fighter II Turbo: Revival · `AXRE` `AXRP` `AXRJ` (Japan: Super Street Fighter II X: Revival) · in a fight: the health bars, time and super gauges, over the two portraits and the stage.

**Wiki, section:** The USA and European releases, and the Japanese one (Super Street Fighter II X: Revival). In a fight, everything the game draws round the edge of the screen is on the second screen instead: the health bars, portraits, names, time and rounds at the top, the super gauges at the bottom. Behind them are the stage and the two large portraits from the VS screen. The game screen is left clear for the fight, with ROUND, FIGHT, the hit counts and K.O. where they were. Pausing keeps the second screen as it was. The menus, the win quotes and the two bonus stages show the logo.
