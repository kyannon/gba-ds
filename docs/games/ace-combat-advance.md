# Ace Combat Advance

| | |
|---|---|
| Releases | `BAEE` USA and Europe (one release, in English) |
| Dumps | `BAEE` cartridge `43f5e157` (tested) |
| Profile | `src/profiles.c`: the `BAEE` entry |
| Tests | `tests/regress/ace-combat-advance.json` (`tools/regress.py ace-combat-advance`) |
| Toggle | `none`: one picture, the HUD (GEN-14) |
| Status | in testing |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list ace-combat-advance`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

The fight is seen from above, with instruments in all four corners of the screen. The radar alone covers a fifth of the ground, right beside your aircraft. The instruments are there to be glanced at, so on two screens they would be on the other one (Philosophy 1 and 2). Radio messages stay on the game screen: they come and go, and tell you what to do next. The instruments keep their places, but for the radar, the one you look at most: it goes to the middle, half as big again (the owner's request, Dec 28, 2026). Behind them is the ground the mission starts over (GEN-29).

## Rules

**ACA-1. Logo.** The logo is the title screen's white lettering: ACE COMBAT, the line under it and ADVANCE, without the planes behind it, the TM or the lines below. The letters are whole, with their soft grey edges and thin bars, and have a black border, one pixel wide all round, as on the title. GBA DS draws the border: the title's own is a dark grey that would be lost on the second screen (the owner's report, Dec 29, 2026).

**ACA-2. In a mission: the instruments.** From the moment the game brings them up, after MISSION START, the time, the score, the damage, the throttle, the weapon and its ammunition are on the second screen, each where the game puts it and at its own size. They are gone from the game screen. They change color as the game changes them: red when you are hit. They stay there, all of them, for as long as the mission goes on. That includes the weapon and its ammunition during a radio message, when the game takes them off its own screen (ACA-4): GBA DS draws them in the same place from the cartridge's own graphics, in their colors of the moment, with the count going down as you fire.

**ACA-3. The radar.** The radar is in the middle of the second screen, at 1½ times its size, with the marks round its edge (north and the way to the target) and the dots on it. The marks are whole all the way round, also where the game's own screen cuts them off at its edge.

**ACA-4. Radio messages stay on the game screen.** A message, with the speaker's face, is on the game screen, at the bottom left, where the game puts it. It isn't on the second screen, and nothing on the second screen makes way for it (the owner's request, Dec 28, 2026; in the first test build messages moved too).

**ACA-5. The ground behind them.** Behind the instruments is the mission's ground, as it was when they came up. It has no aircraft, shots, buildings that are sprites or other sprites. It is held still, at half its brightness, until the mission ends. Each mission, and each new try at one, has its own.

**ACA-6. Paused: the last picture stays.** While the game is paused, the second screen keeps the instruments as they were just before, though the game takes them off its own screen. The pause menu is on the game screen, with a radio message if one is up. A state saved while paused brings them back when it's loaded. Paused during the take-off, before they are up, the second screen shows the logo.

**ACA-7. The mission's end.** When a mission is lost, the game takes its instruments off the screen and shows MISSION FAILED. They go from the second screen too, and the ground stays there until the game's fade to black. Both screens fade together, as they do when a mission is won.

**ACA-8. The logo elsewhere.** On the makers' screens, the title, the menus, the code screen, the briefing, the choice of aircraft and weapon, the take-off (SCRAMBLE and MISSION START), the pictures after a mission, the results and the credits, the second screen shows the logo.

**ACA-9. What has to be acted on stays.** Your aircraft, everyone else's, shots, explosions and the banners in the middle of the screen (SCRAMBLE, MISSION START, MISSION FAILED) stay on the game screen.

## Addresses

- **`0x030014B0`** the main loop's own routine: `0x0800B839` in a mission, `0x08008FC5` in every menu and picture, 0 while one makes way for the other.
- **`0x030014F2`** (halfword) 2 while paused, else 0.
- **`0x03006079`** the banner on the screen: 3 to 2 SCRAMBLE, 1 MISSION START or MISSION FAILED, 0 none. It goes to 0 two frames before the instruments come up.
- **`0x03007050`** the mission's own clock, in frames: SCRAMBLE to 120, MISSION START from 391, the instruments from 512, the same in all 12 missions. The profile starts at 509, so the ground is there when they come.
- **`0x0300706C`** (halfword) how the mission ended: 0 not yet, 1 out of time, 2 shot down, 7 won. `0x0300705F` is 2 once it has.
- **The instruments** are sprites of priority 0, but for the radar's disc (priority 1, tile 32, palette 1, 64x64 at 174, 94). Tiles 0 to 131 in palette 0: the damage, throttle, time and score. Tiles 96 to 103 in palette 1: the radar's marks. From tile 374 on, at the bottom left: the weapon (palette 0; its icon 32x32 at 4, 124) or a radio message (palettes 6 to 12), never both: the weapon's graphics are gone from memory while a message is up. The banners are also priority 0, in palette 1, tiles 0 and 64. So is the pause menu.
- **The weapon in the cartridge:** its icon at `0x080E6284`, the same for all six weapons, and the digits at `0x080E43A4`, 36 bytes apart. Both are runs of 32-bit rows of 4-bit pixels: a count of rows to copy, a count to skip, then the rows. The count is the ammunition's last two digits (`0x03006B50`).
- **The ground** is BG3, a turning and scaling layer, in display mode 2; BG2 has nothing.
- A game quirk: START pressed twice during the take-off (a pause, and out of it) brings the instruments up at once. The profile also looks for the radar's disc for that. Paused again before 512, the second screen shows the logo until the game goes on.
- From the owner's cheats: `0x03006B68` damage left (100 full), `0x03006B50` ammunition, `0x03007058` seconds left. The code `QF9B9F59` opens every mission.

## Not covered yet

- **A state saved while paused in another emulator** (RetroArch, mGBA) doesn't hold the instruments, since the game has taken them off. Until the game goes on, the second screen is black but for the weapon.
- **The credits** after the last mission: the logo is expected.
- **The Ace difficulty and the other aircraft:** the same screens are expected.

## For the merge

Changelog, New games: **Ace Combat Advance** (USA, Europe): your instruments are on the second screen, over the ground your mission starts from, with the radar in the middle at 1½ times its size.

Wiki, Supported games:

### Ace Combat Advance

In a mission, the second screen has all your instruments: the time and score, your damage and throttle, your weapon and its ammunition. The radar is in the middle, half as big again. Behind them is the ground the mission starts over, darkened. The game screen is left clear for the fight, and radio messages appear there. Everywhere else, the second screen shows the logo.
