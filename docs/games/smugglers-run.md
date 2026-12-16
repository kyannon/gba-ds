# Smuggler's Run

| | |
|---|---|
| Releases | `ASGE` USA · `ASGP` Europe |
| Dumps | `ASGE` cartridge `1a6aea5e` (tested) · `ASGP` cartridge `3ae0afc8` (tested) |
| Profile | `src/profiles.c`: the `ASGE` entry (with `ASGP`) |
| Tests | `tests/regress/smugglers-run.json` (`tools/regress.py smugglers-run`) |
| Toggle | none |
| Status | in progress (branch `game/smugglers-run`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list smugglers-run`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The second screen follows the other racing games' ([GT Advance 2: Rally Racing](gt-advance-2-rally-racing.md), [Racing Gears Advance](racing-gears-advance.md)): a mission's HUD moves there, over the mission's own scenery, dimmed. As the owner asked (Dec 16, 2026), the HUD keeps its size and its place, as the game draws it.

## Rules

**SMR-1. Logo.** The logo is the title screen's orange SMUGGLER'S RUN lettering, without the eye, PRESS START or the buggy below it. Both releases' titles are the same.

**SMR-2. HUD moved, not copied.** While a mission is on (Smuggler's Mission, Turf War: from the moment the mission's picture comes up after the briefing to the moment the game takes the HUD down), each frame is drawn twice: the game screen without the HUD and the second screen with only the HUD, so nothing behind it is lost. The HUD is the game's frames along the top and the bottom and the figures, the arrow, the rev needle and the damage bar in them.

**SMR-3. Driving: game screen.** The game screen keeps the game's messages where the game draws them, in the middle of the screen: READY!, GO!, TIME RUNNING OUT, CONTRABAND RECEIVED and the others, and GAME OVER; the vehicles and the scenery too.

**SMR-4. Driving: second screen.** On the second screen, at their own size and where the game draws them: the time in the top-left corner, the navigation arrow in the top middle, the money in the top-right corner, the rev dial and the speed in the bottom-left corner, the contraband count and the damage bar in the bottom-right corner. Behind them is the whole picture as the mission comes up (the sky, the hills and the ground, without the vehicles), dimmed, kept for the whole mission.

**SMR-5. Pause.** START's pause (the pager: RESUME GAME, RESTART MISSION, QUIT GAME) stays on the game screen; the second screen keeps the HUD as it was before the pause, with its figures, and through the blank screen after it.

**SMR-6. Leaving a mission.** When the game takes the HUD down (GAME OVER when the time runs out, a mission's end), the logo comes back on the second screen.

**SMR-7. Logo elsewhere.** Everywhere outside a mission the second screen shows the idle logo: the intro, the title, Europe's language screen, every menu (the main menu, the level, the garage, the options), the briefings and the screens after a mission.

**SMR-8. One screen.** With `layout = single` the HUD stays where the game draws it.

## How it's told apart

Both releases have the same screens and registers. A mission is display mode 0 with every layer on (`DISPCNT 0x1F40`): BG3 the HUD's frames at priority 0 (`BG3CNT 0x1688`: its map in screen block 22, `0x0600B000`), BG1 the sky and the hills, BG0 and BG2 the ground (priority 2-3). BG3's first cell (`0x0600B000`) is the time's frame (`0x0164`: tile `0x164`, palette 0). The HUD's figures, the arrow, the rev needle (tile 126, palette 15, 8x32) and the damage bar are priority-0 sprites in palettes 13 and 15, in rows 0-20 and from row 100; the messages are priority-0 sprites too, in palettes 15 and 1, in the middle rows (rows 35-110 seen). The vehicles and the scenery are priority 1-2 sprites. The briefings and START's pause are the pager: the pause is `DISPCNT 0x1140` with `BG0CNT 0x5F83` (BG1-BG3 keep the mission's registers), the briefing `0x1840` with other registers. After the pause the screen is blank (`DISPCNT 0x0040`) for about 18 frames. GAME OVER turns BG3 off (`0x1740`).

Addresses (from the `.cht` file, for tests): the time left, `0x03003484` (a halfword); the score, `0x0300323C`; the missions open, `0x03003498`.

## Not covered yet

- Link play wasn't tried: it needs a link cable.
- CONTRABAND RECEIVED and a mission's successful end weren't reached in the harness (the missions need driving to their markers); READY!, GO!, TIME RUNNING OUT and GAME OVER were. A message the game drew in the HUD's top or bottom rows would go to the second screen.
- Missions tried: Forest Stage's mission 1, in both releases.

## Exceptions

- The mission's own scenery behind the HUD, dimmed (as the other racing games'): the game's own pixels, only ever behind the HUD.

## For the merge

Changelog (New games): Smuggler's Run (USA, Europe): in a mission, the HUD moves to the second screen as the game draws it, over the mission's own scenery, dimmed; the game's messages and the pause pager stay on the game screen.

Wiki (`wiki/Supported-games.md`):

### Smuggler's Run

- **In a mission**: the HUD is on the second screen at its own size and in its place (the time, the arrow, the money, the rev dial and speed, the contraband and the damage), over the mission's own scenery, dimmed. READY!, CONTRABAND RECEIVED and the game's other messages, and the pause pager, stay on the game screen.
- **Everywhere else** (the title, the menus, the briefings, GAME OVER): the game's logo.
- **Not tried:** link play.
