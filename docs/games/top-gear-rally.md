# Top Gear Rally

| | |
|---|---|
| Releases | `BTGE` USA · `BTGX` Europe (Top Gear Rally) · `BTGP` Europe (TG Rally) · `AYEJ` Japan |
| Dumps | `BTGE` cartridge `4dd90762` (tested) · `BTGX` cartridge `86ad4007` (tested) · `BTGP` cartridge `be67d878` (tested) · `AYEJ` cartridge `c457c5db` (tested) |
| Titles | `BTGP` TG Rally |
| Profile | `src/profiles.c`: the `BTGE` entry (`BTGX`, `BTGP`, `AYEJ` variants: `tgr_eur`, none, `tgr_jpn`) |
| Tests | `tests/regress/top-gear-rally.json` (`tools/regress.py top-gear-rally`) |
| Toggle | none |
| Status | supported since v1.9.4 (merged Dec 17, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list top-gear-rally`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

Japan's release has its own code (`AYEJ`); the USA's and Europe's are `BTG`. Europe has two: Top Gear Rally (`BTGX`, 8 MB, with a language list first) and the later TG Rally (`BTGP`, 4 MB). All four have the same races, registers and HUD. The second screen follows the other racing games' ([GT Advance 2: Rally Racing](gt-advance-2-rally-racing.md), [Racing Gears Advance](racing-gears-advance.md)): the race's HUD moves there, over the stage's own sky and hills, dimmed. As the owner asked (Dec 16, 2026), the position, the map and the speedometer keep their places, the map twice as big, and the clock moves to the top-right corner.

## Rules

**TGR-1. Logo.** The logo is the title screen's TOP GEAR rally lettering (TG rally in TG Rally), without the car's picture, the red glow behind the lettering, press START or the copyright. The USA's, Europe's and Japan's are the same; Europe's Top Gear Rally's title comes after its language list. Round the lettering the logo is clear, with no colour of its own: no purple fringe where it's drawn smoothly scaled (the owner's report from the device, Dec 16, 2026). In every release a one-pixel grey outline (A5A5A5) goes round it, since its black TOP GEAR is hard to see on the idle screen's grey and mostly gone on black (an exception to "only the game's own graphics": the owner's choice, Dec 25, 2026).

**TGR-2. HUD moved, not copied.** From the first frame of a race (the start lights) to the moment the game takes the HUD down, in every mode (Championship, Arcade, Time Trial) and on every track (Paradise City and Great Heights kept the logo until issue #173), each frame is drawn twice: the game screen without the HUD and the second screen with only the HUD, so nothing behind it is lost. The HUD is the game's pieces in its corners and the clock. The cars, the start lights, the rain, the roadside things and the turn signs stay on the game screen.

**TGR-3. Racing: game screen.** The game screen keeps the start lights (the squares in the middle), the rain's drops and the turn signs where the game draws them.

**TGR-4. Racing: second screen.** On the second screen: pos and your whole place (1st to 8th; 2nd's "nd" stayed on the game screen until issue #173) in the top-left corner and the rev dial with the gear and the speed in the bottom-right corner, where the game draws them; the clock in the top-right corner (in Arcade, the time left with its "timer" label, and the checkpoint flag with its count, 0/8, under it against the right edge); the map dial in the bottom-left corner, twice as big. Behind them is the stage's whole picture (the sky, the hills, the roadside and the road, without the cars or the HUD; the sky's plain colour where no picture is drawn, as on Great Heights), taken once the race has faded in (Arcade's starts fade in from a black "race to each checkpoint" screen with the HUD already up), smoothed to fill the screen and dimmed; until then the HUD is over black. (Arcade's label and flag, and the scenery taken black there, were the owner's report from the device, Dec 16, 2026.)

**TGR-5. Pause.** The pause box (paused, resume, restart, exit; PAUSE, CONTINUE, RESTART, RETIRE in Japan's) stays on the game screen; the second screen keeps the HUD as it was before the pause (the game takes it down while paused), and the HUD is back as the race goes on.

**TGR-6. Leaving a race.** When the game takes the HUD down for good (the race's end, exit), the logo comes back on the second screen.

**TGR-7. Logo elsewhere.** Everywhere outside a race the second screen shows the idle logo: the intro, Europe's language list, the title, the attract mode's DEMO race, the file select and name entry, every menu (the modes, the league, the track, the garage, the setup), the "please wait" and points screens before a race, and the results.

**TGR-8. One screen.** With `layout = single` the HUD stays where the game draws it.

## How it's told apart

A race is display mode 2 (`DISPCNT 0x9C42`; the sky and the hills above the road are drawn with a mode change part way down the screen), BG2 the roadside, BG3 the road (`BG2CNT 0x5089`, `BG3CNT 0xFC82`, or `0xDC82`, without the wraparound bit, on all three stages of Paradise City and Great Heights: the profile leaves that bit out). The HUD is priority-0 sprites: pos (32x8 at 5,6) and your place at the top left (row 15: a 16x16 figure and its ending, 16x16 for st, rd and th, 32x16 for nd), the clock (x 91-155, rows 5-20; 16x16 and 8x16 figures and two 8x8 marks at 101,8 and 126,12) at the top middle (in Arcade, the time left under a 32x16 "timer" label, x 105-136; and the checkpoint flag, 32x32 at 212,-6, with its count from row 15, at the top right), with the turn signs (32x32, from row 29) under it, the map dial (32x32 at 8,121) at the bottom left, the rev dial with the gear and the speed (x 181-239, from row 93) at the bottom right. The rain's drops are priority-0 8x8 sprites in the HUD's palette, all over the screen, and the start lights are priority-0 16x16 sprites in row 40; the cars and the roadside things are priority 1-2. So the HUD's sprites are told apart by their places and shapes: after a pause the game loads them again in other tiles and another palette (15, then 13). The attract mode's DEMO race has the same registers and no pos sprite: the split needs pos to come on. While paused the game takes the HUD's sprites down and darkens the screen (`BLDY` 8); its fades in and out are `BLDY` too (16 black), so the scenery is taken with `BLDY` 0.

## Not covered yet

- Link play wasn't tried: it needs a link cable.
- A race's end wasn't reached in the harness (the stages are long and the harness can't drive them); the HUD goes when the game takes it down, as it does for the pause.
- Stages tried: Overland Valley's first stage (Championship, Amateur League), in every release; Arcade's first stage in the USA release (the owner's bug report); all three stages of all ten tracks in the USA release, their starts only (issue #173: the track is a byte at 0x02000BD6 and the stage 0x02000BD7, set just after "start race"; 0x03005C20 is the number of rivals, 7, not your place: setting it leaves the other cars stuck on the screen, as in the first 2nd-place state; the rivals are 0x88 bytes each from 0x03005C5C, the leader first, their distance along the track at +0x14. The 2nd-place states were driven there, six rivals held on the grid until passed).

## Exceptions

- TGR-4's map dial drawn twice as big (as the racing games' course maps are): a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution.
- TGR-4's clock moved from the top middle to the top-right corner (the owner's choice, Dec 16, 2026).
- The stage's own picture behind the HUD, dimmed (as the other racing games' scenery): the game's own pixels, only ever behind the HUD.

## For the merge

- Changelog (Fixes): **Top Gear Rally:** the position, time, map and speed are on the second screen on Paradise City and Great Heights too, where it showed only the logo, and in 2nd place the "nd" no longer stays on the game screen ([#173](https://github.com/kyannon/gba-ds/issues/173)).
