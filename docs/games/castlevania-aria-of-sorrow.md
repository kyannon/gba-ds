# Castlevania: Aria of Sorrow

| | |
|---|---|
| Releases | `A2CE` USA · `A2CP` Europe (language menu first) · `A2CJ` Japan (RAM 0x30 lower) |
| Dumps | `A2CE` cartridge `35536183` (tested), Castlevania Advance Collection `ca9b82dd`, Virtual Console `28baa30e` · `A2CP` cartridge `d0c91f74` (tested), Castlevania Advance Collection `e8156354`, Virtual Console `d97dbfec` · `A2CJ` cartridge `284e3092` (tested), Castlevania Advance Collection `f5c8d8e8`, Virtual Console `93b6599e` |
| Profile | `src/profiles.c`: the `A2CE` entry; variants `A2CP`, `A2CJ` |
| Tests | `tests/regress/castlevania-aria-of-sorrow.json` (`tools/regress.py castlevania-aria-of-sorrow`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list castlevania-aria-of-sorrow`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**CVA-1. Map during play.** While the game is being played, the second screen shows the game's own pause-screen map, captured on the hidden copy, every `map_interval` frames (60: every second) and right after each room transition.

**CVA-2.** *Retired in v1.5's test builds:* the map drawn inside a border built from the game's own menu artwork (the generated map surround). Overlays are now only bezels around the picture, the same for every game; the map is on the screen's background colour like every other game's.

**CVA-3. Last good map stays.** When the map can't be opened (a cutscene, a menu, a fade), the last good map stays up; nothing half-drawn is ever shown.

**CVA-4. Logo before the first map.** Until the first map is captured, and off the game (the start-up logos, the title, the file menus, the naming screen), the second screen shows the game's logo, and the last map is dropped. (Until Dec 28, 2026 the last map stayed there once there had been one.) Its edge is cut and touched up by hand (`tools/logo_art.py`; the owner's notes, Dec 25 and 26, 2026): in the USA and Europe, and in the red recolour, no yellow or pink is left along the white outline or above the subtitle's band, and the band is whole, with a straight bottom edge (GBA DS draws the few pixels of it that the title's bird covers).

**CVA-5. Game screen untouched.** The game screen shows the game exactly as it draws itself; nothing is moved or hidden there.

## Not covered yet

- Each release has one moment of play (an early room), its pause screen and the file menu. Boss fights, the castle's later areas (a map scrolled further), warp rooms, and a scene in mid-play (where CVA-3's last good map should stay) haven't been run.
- The closing scene hasn't been seen: if the game plays it as a room, the last map stays through it (CVC-5 and CVH-4 show the logo there).
- Julius Mode and Boss Rush haven't been tried.
