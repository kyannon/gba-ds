# Doom

| | |
|---|---|
| Releases | `ADME` USA and Europe (one cartridge for both) · `GBDM` the PC conversion romhack, GBADoom-PC 1.7 (no code in its header: known by its CRC32) |
| Dumps | `ADME` cartridge `58c641b3` (tested) · `GBDM` GBADoom-PC 1.7 `1f9f7248` (tested) |
| Profile | `src/profiles.c`: the `ADME` entry; what it needs is in `src/doom.inc` |
| Tests | `tests/regress/doom.json` (`tools/regress.py doom`) |
| Toggle | `none`: one picture, the map (GEN-14) |
| Status | new, on its branch `game/doom`: tried on the device twice (Dec 28, 2026); the view moved down with rows of its own over it since then, not tried there yet |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list doom`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Doom's own automap is what a player stops for most often: SELECT swaps the view for it, and you can't see what's coming meanwhile. On the second screen it's there all the time.

- **The game's own automap, whole (Philosophy 1, 2 and 4).** Nothing is redrawn: it's the screen SELECT opens, with the level's name.
- **The status bar above it (the owner's choice, Dec 28, 2026; Philosophy 2).** The bar moves to the top of the second screen, and the map is lower by the bar's height. The map keeps the bar's place empty at its bottom, so nothing of it is lost. Health, ammunition and the map are then in one place, and the game screen has only the view.
- **The logo in the map's place while the player's own automap is open (Philosophy 2).** Otherwise both screens would show the same map. The status bar stays, as it's nowhere else.

## Rules

**DOOM-1. Logo.** The logo is the DOOM at the top of the main menu, without the grey picture behind it. The title screen has more painted over its lettering, so the menu's is used.

**DOOM-2. In a level: the status bar and the automap.** While you play, the status bar is at the top of the second screen, live, and off the game screen (what is there instead: DOOM-8). Under the bar is the game's automap: the part of the level you have seen, you as the arrow, and the level's name. The map follows you, taken again three times every two seconds. It follows you even if you turned that off with L in your own automap. A message ("You picked up a health bonus.") is on the game screen only: the game writes it over its map too, so it's left out there.

**DOOM-3. Your own automap open: the logo under the bar.** While SELECT's automap is on the game screen, the second screen keeps the status bar and shows the logo in the map's place. When you close it, the map is back within a second.

**DOOM-4. Paused: the bar and the map stay.** While START's menu is open, the second screen keeps the status bar and the last map. The menu is on the game screen, whole.

**DOOM-5. Everywhere else: the logo.** The title, the demos' menus, LOADING, a level's end with its tally, and the story texts show the logo.

**DOOM-6. Two-stick controls.** With **FPS** under Controls (GEN-36): the left stick walks and sidesteps, and runs when pushed all the way; the right stick turns; R1 fires; the bottom and left buttons open doors and press switches; the top button takes the next weapon, L1 and the right button the one before; SELECT is the automap. It works with each of the game's six control sets (Set Control, A to F). In sets C, D and E the game sidesteps with a button and the D-pad's left and right, so there the right stick's turn comes before a sidestep. In sets D and E the game has one weapon button, which goes one way. Moving never changes the weapon: where a step and the run or door button together are a weapon's buttons (sets B and F), the run is let go, or the step while the door button is down. While your own automap is open, the left stick only walks, and the weapon buttons do nothing (L is the automap's own button there).

**DOOM-7. The PC conversion.** The romhack GBADoom-PC 1.7 puts another engine in the cartridge, with the PC game's sounds, levels and menus. It has the same second screen as the game (DOOM-1 to DOOM-5), with its own logo, status bar and map, and the logo while a recorded demo plays. A message the game writes over its map stays on the game screen only. As a level starts, the logo stays until the old picture has melted away. With **FPS** (DOOM-6): the left stick walks and sidesteps, and runs when pushed all the way; the right stick turns; R1 fires; the bottom and left buttons open doors and press switches; the top button takes the next weapon, L1 and the right button the one before; SELECT is the automap. In this engine one button (A) runs and opens doors, and with L or R it changes weapon instead of sidestepping. So a sidestep, straight or slanting, is at walking speed, and holding the door button stops it. With the game's own **Always Run** on (Options), every step runs, sideways too.

**DOOM-8. The view fills the game screen.** With the status bar gone, the view is at the bottom of the game screen, and 32 more rows of it are over it, so you see more of the ceiling, the walls and the sky than on a GBA. The game itself draws them: a hidden copy of it draws each view again with its horizon lower, and only the rows above the game's own are taken from it. The game you play isn't changed. The game's messages are where it writes them: along the view's bottom in Doom, at the screen's top in the PC conversion. While START's menu is open the view stands still behind it, the menu whole and there once. Your own automap is in the middle of the screen, as large as the game draws it (in the PC conversion, the view with the map drawn over it too). For the first moment of a level, and after a state is loaded or your automap closed, the rows are black until the copy has drawn its first view (about a tenth of a second). With **Use both screens as one** off (`pinball_live = 0`, for slower devices) there is no copy, and the view is in the middle with a black strip above and below. An exception to showing the game as it is (GEN-2), the owner's choice (Dec 28, 2026).

## Addresses

- `0x03007E98` (32 bits): the return address the level's loop leaves on the stack: `0x08002C85` from a level's first frame to its last, paused and in the automap too; `0x08002C79` LOADING, `0x08002D49` a level's end, 0 in the menus. Checked through a recorded run of the whole game (every 150th frame).
- `0x03000558`: the message on the screen (a pointer to its text), 0 for none; set to 0 in the hidden copy before the map is taken (DOOM-2).
- `0x03004F2C`: 1 while START's menu is open in a level.
- `0x030005A8`: the automap's flags: bit 0 open, bit 4 not following (L), bit 7 the menu up.
- `0x030002E0`: the control set, 0 to 5 for A to F. (`0x03006EF4` is only the menu's cursor.)
- The player `0x03000490`: health `0x030004B4`, weapons `0x03000500` to `0x03000518`, ammunition `0x0300051C` to `0x03000528`.

What the copy changes (DOOM-8; `src/doom_above.inc`, made by `tools/doom_above.py`): the 64 and 63 the walls' and floors' rows are counted from (code in IWRAM, `0x03002974` to `0x03003154`), the sprites' 64.0 (`0x08016D00`), the floors' distance for each row (`0x086BEB40`, 135168 / the rows from the horizon), and the sky, whose picture ends at the view's top: over it, the same sky upwards again (`0x03002EC8`). In the PC conversion: `0x0300184C`, `0x0300253C`, `0x0300294C`, `0x03003BD0` to `0x03003C68`, the floors' table `0x08A522E8`, and the sky stretched to join (`0x030045E8`, `0x03004C98`).

The PC conversion's (GBADoom-PC 1.7), all different, checked from power-on, through its demos, two ways into a level and a level's end:

- `0x020000A4` (a byte): 0 a level, 1 a level's tally, 2 a story text, 3 the title. `0x020000A8`: 1 while a demo plays. `0x02000394`: the episode, 0 before the first game.
- `0x02000CF0` (32 bits): the level's clock. It stands at 2 while the old picture melts away.
- `0x0200001C`: the automap: 0 off, 1 the whole view, 7 over the view. `0x0200057E`: 1 while a menu is up. `0x0200055C`: Always Run, 1 on.

## Not covered yet

- **Multiplayer.** Not looked at: it needs two consoles.
- **Other versions of GBADoom.** Its ROM has no game code, so GBA DS knows it by its checksum: only GBADoom-PC 1.7 (`1f9f7248`). Another version would need its addresses found again.
- **The PC conversion as a level ends.** The game melts the old picture away, status bar included, so for less than a second the bar is seen on the game screen as it melts. A saved game loaded in the middle of a level can show the melting picture in the bar's place, as briefly.
- **The map at another zoom.** It's shown at the size the game opens it.

## For the merge

- **Changelog (New games):** **Doom**: the status bar and the automap on the second screen while you play, always up to date. Works with the PC conversion romhack GBADoom-PC 1.7 too. With two analog sticks, pick **FPS** controls: left stick to move, right stick to turn, R1 to fire.
- **Wiki, Supported games:** Doom (USA, Europe). In a level: the status bar, and under it the game's automap with the level's name. While your own automap is open: the status bar and the logo. Controls: GBA or FPS (two sticks). Works with the PC conversion romhack (GBADoom-PC 1.7).
- **Philosophy, exceptions:** the two-stick controls (GEN-36), in the exceptions list beside the four-button and SNES layouts (written on the shared branch).
