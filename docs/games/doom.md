# Doom

| | |
|---|---|
| Releases | `ADME` USA and Europe (one cartridge for both) |
| Dumps | `ADME` cartridge `58c641b3` (tested) |
| Profile | `src/profiles.c`: the `ADME` entry; what it needs is in `src/doom.inc` |
| Tests | `tests/regress/doom.json` (`tools/regress.py doom`) |
| Toggle | `none`: one picture, the map (GEN-14) |
| Status | new, on its branch `game/doom`: checked in the emulator only, not on the device yet (Dec 27, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list doom`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Doom's own automap is what a player stops for most often: SELECT swaps the view for it, and you can't see what's coming meanwhile. On the second screen it's there all the time.

- **The game's own automap, whole (Philosophy 1, 2 and 4).** Nothing is redrawn: it's the screen SELECT opens, with the level's name.
- **No status bar on it (Philosophy 2).** The bar stays on the game screen, where it always is, so its place on the second screen is black: nothing shows on both.
- **The logo while the player's own automap is open (Philosophy 2).** Otherwise both screens would show the same map.

## Rules

**DOOM-1. Logo.** The logo is the DOOM at the top of the main menu, without the grey picture behind it. The title screen has more painted over its lettering, so the menu's is used.

**DOOM-2. In a level: the automap.** While you play, the second screen shows the game's automap: the part of the level you have seen, you as the arrow in the middle, and the level's name at the top left. It follows you, taken again three times every two seconds. The status bar's rows at the bottom are black. It follows you even if you turned that off with L in your own automap.

**DOOM-3. Your own automap open: the logo.** While SELECT's automap is on the game screen, the second screen shows the logo. When you close it, the map is back within a second.

**DOOM-4. Paused: the map stays.** While START's menu is open, the second screen keeps the last map.

**DOOM-5. Everywhere else: the logo.** The title, the demos' menus, LOADING, a level's end with its tally, and the story texts show the logo.

**DOOM-6. Two-stick controls.** With **FPS** under Controls (GEN-36): the left stick walks and sidesteps, and runs when pushed all the way; the right stick turns; R1 fires; the bottom and left buttons open doors and press switches; the top button takes the next weapon, L1 and the right button the one before; SELECT is the automap. It works with each of the game's six control sets (Set Control, A to F). In sets C, D and E the game sidesteps with a button and the D-pad's left and right, so there the right stick's turn comes before a sidestep. In sets D and E the game has one weapon button, which goes one way. While your own automap is open, the left stick only walks, and the weapon buttons do nothing (L is the automap's own button there).

## Addresses

- `0x03007E98` (32 bits): the return address the level's loop leaves on the stack: `0x08002C85` from a level's first frame to its last, paused and in the automap too; `0x08002C79` LOADING, `0x08002D49` a level's end, 0 in the menus. Checked through a recorded run of the whole game (every 150th frame).
- `0x03004F2C`: 1 while START's menu is open in a level.
- `0x030005A8`: the automap's flags: bit 0 open, bit 4 not following (L), bit 7 the menu up.
- `0x030002E0`: the control set, 0 to 5 for A to F. (`0x03006EF4` is only the menu's cursor.)
- The player `0x03000490`: health `0x030004B4`, weapons `0x03000500` to `0x03000518`, ammunition `0x0300051C` to `0x03000528`.

## Not covered yet

- **Multiplayer.** Not looked at: it needs two consoles.
- **The PC-conversion romhack.** It replaces the game's whole program with another engine and leaves the game code blank, so nothing in this profile applies to it. It would need: a way to know the ROM by its checksum, a profile of its own (every address found again), its own logo and its own controls. Not started: the owner's decision.
- **The map at another zoom.** It's shown at the size the game opens it.

## For the merge

- **Changelog (New games):** **Doom**: the automap on the second screen while you play, always up to date. With two analog sticks, pick **FPS** controls: left stick to move, right stick to turn, R1 to fire.
- **Wiki, Supported games:** Doom (USA, Europe). In a level: the game's automap, with the level's name. While your own automap is open: the logo. Controls: GBA or FPS (two sticks).
- **Philosophy, exceptions:** the two-stick controls (GEN-36), in the exceptions list beside the four-button and SNES layouts (written on the shared branch).
