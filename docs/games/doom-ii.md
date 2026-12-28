# Doom II

| | |
|---|---|
| Releases | `A9DE` USA · `A9DP` Europe |
| Dumps | `A9DE` cartridge `c885d9e9` (tested) · `A9DP` cartridge `60cd3207` (tested) |
| Mods | `A9DP` DoomII-PC-Conv 1.3.1 `204ddbbc` (tested) · `A9DE` DoomII-PC-Conv 1.3.1 `88053052` (tested) |
| Profile | `src/profiles.c`: the `A9DE` entry (both releases have the same addresses); what it needs is in `src/doom_ii.inc` |
| Tests | `tests/regress/doom-ii.json` (`tools/regress.py doom-ii`) |
| Toggle | `none`: one picture, the map (GEN-14) |
| Status | new, on its branch `game/doom-ii`: tried on the device twice (Dec 28, 2026); the view moved down with rows of its own over it since then, not tried there yet |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list doom-ii`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

As in [Doom](doom.md), the automap is what a player stops for, so it moves to the second screen, whole, with the status bar above it (the owner's choice, Dec 28, 2026). The game is another engine (Torus Games'), so the profile is another too. It writes no level name on its map.

## Rules

**DOOM2-1. Logo.** The logo is the DOOM II over the main menu, without the menu's lines.

**DOOM2-2. In a level: the status bar and the automap.** While you play, the status bar is at the top of the second screen, live, and off the game screen (what is there instead: DOOM2-8). Under the bar is the game's automap, taken again three times every two seconds.

**DOOM2-3. Your own automap open: the logo under the bar.** While the automap is on the game screen, the second screen keeps the status bar and shows the logo in the map's place. When you close it, the map is back within a second.

**DOOM2-4. Paused: the bar and the map stay.** While START's menu is open, the second screen keeps the status bar and the last map. The menu is on the game screen, whole and where the game has it.

**DOOM2-5. Everywhere else: the logo.** The title, the menus, a level's end and the story texts show the logo.

**DOOM2-6. Two-stick controls.** With **FPS** under Controls (GEN-36): the left stick walks and sidesteps; the right stick turns; R1 fires; the bottom and left buttons open doors and press switches; the top button takes the next weapon, L1 and the right button the one before; SELECT is the automap. It reads the game's own list of buttons, so it works with every setup in Options. The game runs by itself (Always Run is on at first; Options has it).

**DOOM2-7. The PC conversion.** The romhack DoomII-PC-Conv 1.3.1, on Europe's ROM (the one it's made for) or the USA's, has the same second screen and the same two-stick controls as the game (DOOM2-1 to DOOM2-6).

**DOOM2-8. The view fills the game screen.** With the status bar gone, the view is at the bottom of the game screen, and 32 more rows of it are over it, so you see more of the ceiling, the walls and the sky than on a GBA. The game itself draws them: a hidden copy of it draws each view again with its horizon lower, and only the rows above the game's own are taken from it. The game you play isn't changed. The game's messages are at the screen's top. While START's menu is open the view stands still behind it. Your own automap is in the middle of the screen, as large as the game draws it. For the first moment of a level, and after a state is loaded or your automap closed, the rows are black until the copy has drawn its first view (about a tenth of a second). With **Use both screens as one** off (`pinball_live = 0`, for slower devices) there is no copy, and the view is in the middle with a black strip above and below. An exception to showing the game as it is (GEN-2), the owner's choice (Dec 28, 2026).

## Addresses

The same in both releases.

- `0x03002694` (32 bits): what draws the screen: `0x03007B8C` in a level, paused and in the automap too; `0x080C0118` in the title and the menus, after End Game too; 0 at power-on. Checked over four ways into a level in each release and in the PC conversion. (`0x03007F54`, tried first, is only what was left on the stack: it changes with how the level was started, so some starts showed the logo.)
- `0x03001140`: 1 while the automap is open.
- `0x030026CC`: the menu that is up (a pointer), 0 in play.
- `0x030010B0`: the buttons for each thing, a halfword each: 2 forward, 3 back, 4 and 5 sidestep, 6 and 7 turn, 8 use, 9 fire, 10 and 11 previous and next weapon, 13 the automap; `0xFFFF` or 0 none.
- `0x02016344`: the weapons held (level 1). `0x03007E80`: the level.

What the copy changes (DOOM2-8): `0x02031F60`, the horizon's row, which the engine keeps in memory: 64, 96 in the copy; and the sky's drawing (`0x03004F8C`, `0x03004FC4`), whose picture ends at the view's top: over it, the same sky upwards again. `0x03000500`: 1 from when a view is finished until the page is turned in vblank; the next view starts right then, so the copy's horizon is lowered there.

## Not covered yet

- **Right up against a wall**, the wall's picture can be a few pixels out where the added rows meet the game's own: the engine rounds it differently there.

- **A level's end and the story texts** follow the same test as the menus, and weren't reached in the emulator.
- **Control setups other than the first.** The automap is opened from START's menu where a setup has no button for it; this was written from the game's list and not played.
- **The PC conversion past level 1**, or from a state of the unchanged game (its colours are then the unchanged game's: a state holds them).
- **Multiplayer.** Not looked at: it needs two consoles.

## For the merge

- **Changelog (New games):** **Doom II**: the status bar and the automap on the second screen while you play. With two analog sticks, pick **FPS** controls: left stick to move, right stick to turn, R1 to fire.
- **Wiki, Supported games:** Doom II (USA, Europe). In a level: the status bar, and under it the game's automap. While your own automap is open: the status bar and the logo. Controls: GBA or FPS (two sticks). Works with the PC conversion romhack (DoomII-PC-Conv 1.3.1).
- **Philosophy, exceptions:** the two-stick controls (GEN-36), in the exceptions list beside the four-button and SNES layouts (written on the shared branch).
