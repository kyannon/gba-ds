# Road Trip: Shifting Gears (Gadget Racers in Europe, Choro Q Advance 2 in Japan)

| | |
|---|---|
| Releases | `A6RE` USA · `AQ2P` Europe (Gadget Racers) · `AQ2J` Japan (Choro Q Advance 2) |
| Dumps | `A6RE` cartridge `549bf1c5` (tested) · `AQ2P` cartridge `d2bc5027` (tested) · `AQ2J` cartridge `f5ed5f14` (tested) |
| Titles | `A6RE` Road Trip: Shifting Gears · `AQ2P` Gadget Racers · `AQ2J` Choro Q Advance 2 |
| Profile | `src/profiles.c`: the `A6RE` entry (`AQ2P`, `AQ2J` variants: `rts_eur`, `rts_jpn`) |
| Tests | `tests/regress/road-trip-shifting-gears.json` (`tools/regress.py road-trip-shifting-gears`) |
| Toggle | none |
| Status | in testing (branch `game/road-trip-shifting-gears`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list road-trip-shifting-gears`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

As the owner asked (Dec 27, 2026), the course map goes to the second screen at twice its size with every car's dot, with the times, the ranking and the laps; the speed, the rev dial and the gear stay. There is no town to drive about: between races the game is menus (the factory, the shop, the courses), so they keep the logo. The three releases have the same races, screens and addresses.

## Rules

**RTS-1. Logo.** The logo is the title screen's own: the ROAD TRIP number plate (USA), GADGET racers (Europe), チョロQアドバンス2 (Japan); without the cars, Press START or the copyright.

**RTS-2. Moved, not copied.** In a race of any kind (Sprint Race, Battle Race, Road Trip's sports), from its fade in and the camera's run over the course through the start lights to its end, each frame is drawn twice: the game screen without the pieces that move and the second screen with only those.

**RTS-3. Racing: game screen.** The game screen keeps the speed, the rev dial with its needle and the gear, the start lights, the turn signs, the game's messages, and a Battle Race's weapon box, where the game draws them.

**RTS-4. Racing: second screen.** The course map with every car's dot is at the left, twice as big; the total time and every lap's time at the top right and the ranking and laps under them, one and a half times their size. A sport's straight course and single time go to the same places. Behind them is the course's own sky and buildings, taken as the race comes up (GEN-29), at half brightness.

**RTS-5. Pause.** START's menu (Continue, Restart, Retire) stays on the game screen; the second screen keeps the map and the figures.

**RTS-6. Leaving a race.** When the game leaves the race (Retire) or shows its results (Time), the results are whole on the game screen and the logo comes back.

**RTS-7. Logo elsewhere.** The notes and languages, the title and the demo race it plays after a while, the factory and every other menu show the idle logo.

**RTS-8. One screen.** With `layout = single` everything stays where the game draws it.

**RTS-9. Fades.** The game's fades of its whole screen, to white and to black, are on the second screen too, step for step: its opening's, and the race's.

## How it's told apart

A race is display mode 1 with the HUD on BG0 at priority 0 (`BG0CNT 0x0808`), the road on BG2, the buildings on BG1 and the sky on BG3 above the horizon. The title's demo race has a race's registers too, and is told by `0x03001334`, 0 there in all three releases; in the player's own races it is 2, and 3 while the start lights are up (and 1 or 3 in the menus, whose registers differ). The course map is one 64x64 sprite (palette 15) at 0,0, the cars' dots 8x8 sprites in the same palette, and the needle a rotated 64x64 sprite (palette 14); all priority 0. The results are the same registers with a window on (`DISPCNT` 0x2000). The needle goes with BG0 and back with it, over its dial, which would cover it otherwise.

## Not covered yet

- The results of the sports and of a Battle Race (a Sprint Race's were seen, from the owner's recording).
- A race of more than four laps: its lap times would reach the ranking.
- The sports past the first (SpdChamp1), and what they draw: a piece in the middle or at the bottom right stays on the game screen.
- Quick Play, and link play.
- The Battle Race in Europe and Japan: only the USA's was tried.

## Exceptions

- RTS-4's course map at twice its size, as the other racing games' (GEN-29).

## For the merge

Changelog line (New games): "**Road Trip: Shifting Gears** (USA), **Gadget Racers** (Europe) and **Choro Q Advance 2** (Japan): in a race, the course map with every car's dot moves to the second screen at twice its size, with the times, the ranking and the laps, over the course's own sky and buildings, dimmed. The speed, the rev dial and the gear stay on the game screen. Not yet tried: link play."

`wiki/Supported-games.md`, the table: `| Road Trip: Shifting Gears | `A6RE` `AQ2P` `AQ2J` | in a race: the course map, twice as big, with the times, ranking and laps | |`

Its section:

### Road Trip: Shifting Gears

In a race, the course map with every car's dot is on the second screen, twice as big, with the total time, the lap time, the ranking and the laps, over the course's own sky and buildings.

The speed, the rev dial, the gear, the turn signs and a Battle Race's weapon stay on the game screen. While the game is paused, the second screen keeps the map. The logo shows everywhere else.

`docs/games/README.md`, the table: `| [Road Trip: Shifting Gears (Gadget Racers in Europe, Choro Q Advance 2 in Japan)](road-trip-shifting-gears.md) | RTS | `A6RE` + 2 |`
