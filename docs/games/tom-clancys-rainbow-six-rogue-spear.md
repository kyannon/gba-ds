# Tom Clancy's Rainbow Six: Rogue Spear

| | |
|---|---|
| Releases | `AR6E` USA · `AR6P` Europe (both in English, French, German, Spanish and Italian) |
| Dumps | `AR6E` cartridge `23575bf2` (tested) · `AR6P` cartridge `6863ce1a` (tested) |
| Profile | `src/profiles.c`: the `AR6E` entry (`r6s_compose`, `r6s_virt`); `AR6P` is a variant of it, the same code with its addresses 0x10 higher (`R6S_EU`, `r6s_pause`) |
| Tests | `tests/regress/tom-clancys-rainbow-six-rogue-spear.json` (`tools/regress.py tom-clancys-rainbow-six-rogue-spear`) |
| Toggle | `views`, `ONPRESS`: the mission map (RSP-3) and the objectives (RSP-4), in play · GEN-14 |
| Status | in testing on its branch (`game/tom-clancys-rainbow-six-rogue-spear`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list tom-clancys-rainbow-six-rogue-spear`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Rogue Spear is a squad shooter seen from above. In a mission the player looks things up in two places: SELECT's **mission map** (the building's plan, the team as green dots, the red box of the part on screen, yellow dots) and START's pause screen, whose right half lists the mission's **objectives** ("Rescue hostages / Not achieved"). The game stands still while either is open. As the game would have done on a two-screen GBA, the map is always up on the second screen while the team moves (principle 2: information otherwise found in a menu), taken from the game's own map on the hidden copy (principles 3 and 4). When the player opens the map on the game screen, the second screen has the objectives instead, so the same map is never on both screens (principle 2). The pause screen's Pause, Resume and Quit are the menu you act on, so they're left off (principle 2: no cursor or prompt), and only the objectives' column is kept, where the game draws it, on the screen's own blue. Outside a mission (menus, briefings, the team, Mission Complete, the debriefing) the second screen is idle.

## Rules

**RSP-1. Logo.** The logo is the title screen's lettering, painted into the title picture with the soldier and the sky: the red crosshair, Tom Clancy's, RAINBOW SIX and ROGUE SPEAR in white with their black and red outlines, cut out by their shape; never the soldier, his gun or the sky. Taken at frame 500 from power-on, when the title is at full brightness (it fades out from frame 545). The same picture in both releases.

**RSP-2. Outside a mission: the logo.** From power-on through the Ubi Soft and Red Storm screens, the title, the language, the main menu (Single Player, Multiplayer, Options, Credits), a slot, the difficulty, the mode (Campaign, Lone Wolf), Choose Mission, the briefing's pages, the team and kit screen, Mission Complete and the debriefing, the second screen shows the logo at half strength, on dark grey (GEN-1), and what it showed in the last mission is forgotten.

**RSP-3. In a mission: the mission map.** While a mission is played, the second screen shows the game's own mission map as SELECT draws it over the whole screen: the plan of the place, the team's green dots, the red box of the part on the game screen and the yellow dots, on black. It is taken from the hidden copy as soon as the mission starts and again about every two seconds, so the dots follow the team. Some maps are bigger than the screen: the part the game shows is the part the second screen shows. The game screen is untouched.

**RSP-4. The map open: the objectives.** With the map open on the game screen (SELECT), the second screen shows the mission's objectives instead, at once: the right-hand column of START's pause screen ("Rescue hostages", "Not achieved" or "Achieved", one under the other), where the game draws it, on the pause screen's own dark blue, with its left-hand column (Pause, Resume, Quit) cleared to the same blue. With the map closed again, the map is back on the second screen.

**RSP-5. The toggle (GEN-14).** With Settings > Second screen > Contextual toggle on, in play, the button and HOME + A turn the second screen from the map to the objectives (RSP-4's picture) and back, the hidden copy opening the other on the press (`ONPRESS`: the picture fades to black until it's taken). With the map open on the game screen or the game paused there's nothing to turn to (the button is inactive). Opening the map, pausing or coming back to play brings the second screen back to its own picture for that moment (RSP-3, RSP-4, RSP-6).

**RSP-6. Paused.** With START's pause screen up on the game screen (the objectives there), the second screen keeps the mission map, with Resume, Quit and Quit's No / Yes question too. A state loaded on the pause screen shows the map, taken from the hidden copy back in play.

## Addresses

USA first; Europe's are 0x10 higher (`R6S_EU`), found by `tools/romxref.py` and RAM diffs.

- **The mission's routine** (`0x02004610` / `0x02004620`, word): a pointer into the ROM (`0x08017A79` / `0x08017AA5`) from the frame a mission starts until it ends; zero in every menu, briefing, the team screen, Mission Complete and the debriefing. Checked in twelve missions.
- **The screen mark** (`0x02004B84` / `0x02004B94`, word): a word the game sets as each screen is set up, the same in every mission: `0x020025B0` play, `0x02002618` the map, `0x02002910` / `0x02002918` the pause screen (its Quit question too), `0x02010DF4` the menus. Checked in twelve missions and every 10 frames through play, moving and shooting; it reaches play's value a few frames before the routine is set as a mission starts.
- **The map** is BG3 from screen block 0x1B (`BG3CNT` 0x1B00); the pause screen's text BG3 from 0x1A, over the backdrop's dark blue (0x00005A); in play BG3 is off (`DISPCNT` 0x1740). Both are drawn over 3 or 4 frames after the button and then stand still: the hidden copy takes them once two frames in a row are the same and the screen mark and the layer say so (GEN-3).
- **The level skip** (both releases): START, then L, R, Down, Down: Mission Complete at once. With it every mission can be reached from a new game (Choose Mission: A, START skips the briefing, START on the team screen).
- From the attached `.cht` (USA): the ammo, clips and health cheats are per mission and per soldier (IWRAM, 0x03001xxx to 0x03006xxx); not read by the profile.

## Not covered yet

- **Mission Failed** (the team lost) and the game's end and credits: not reached; expected to be outside a mission (the logo), as Mission Complete is.
- **Multiplayer** (link cable): not reachable headless; expected to be the same in a mission.
- **Lone Wolf**: the same missions with one soldier; not played.
- **Missions 3 to 16**: reached with the level skip and their maps and pause screens taken in the harness (the same screen marks and layers), but only missions 1 and 2 have cases.

## For the merge

Changelog line (New games): **Tom Clancy's Rainbow Six: Rogue Spear** (USA, Europe): in a mission, the game's own mission map on the second screen, kept up to date as the team moves; with the map open on the game screen, the mission's objectives instead. The contextual toggle turns between the two. The logo everywhere else.

Wiki (`wiki/Supported-games.md`), table row: Tom Clancy's Rainbow Six: Rogue Spear | USA, Europe | the mission map in a mission, the objectives while the map is open; the logo elsewhere.

Wiki section:

### Tom Clancy's Rainbow Six: Rogue Spear

In a mission, the second screen shows the mission map (the one SELECT opens), updated every couple of seconds so your team's dots follow you. Open the map on the game screen and the second screen shows the mission's objectives instead, as the pause screen lists them. With the contextual toggle on, its button (or HOME + A) switches between the map and the objectives. Paused, the map stays. Menus, briefings, the team screen and the mission's results show the logo.
