# Ninja Five-O (Ninja Cop in Europe)

| | |
|---|---|
| Releases | `ANXE` USA (Ninja Five-O) · `ANXP` Europe (Ninja Cop; in English) |
| Dumps | `ANXE` cartridge `eb3954c6` (tested) · `ANXP` cartridge `c14295b1` (tested) |
| Profile | `src/profiles.c`: the `ANXE` entry; variant `ANXP` |
| Tests | `tests/regress/ninja-five-o.json` (`tools/regress.py ninja-five-o`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list ninja-five-o`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

The game has no status screen of its own: START brings up a three-line menu (Quit Mission, Quit Stage, Resume) over the stage, and the mission select only shows a mission's best score. Everything the player needs to know while playing is the HUD the game draws over the stage: the health and ninpo (special) bars, the score (the time in Time Trial), the boss's bar in a boss fight and the Launch Site's countdown along the top, and the shuriken's level, the keys found and the hostages still to rescue (RESCUE) along the bottom. So, as the game would have done on a two-screen GBA, the HUD goes to the second screen, and the game screen shows the stage alone: no bars over Kabuki on his platform at the top of the screen, no RESCUE row over the floor. That's a part of the live screen moved over, the second of the simple approaches; nothing is opened on a hidden copy, so nothing on the second screen is ever behind the game.

## Rules

**NFO-1. Logo.** The logo is the title's lettering alone. In the USA: NINJA (green fading to blue) and FIVE-O, without the black brush-stroke kanji behind them, NINJA's white outline, the white title screen or the ™; the pale pixels where the letters' edges blend into the white, and the dull grey-green ones where FIVE-O's letters met the kanji (between the I and V, under the I and the dash), are left out too, so no specks are left round them. In Europe: NINJA COP to the outside of its white outline, without the ragged black and purple rim round it, the blue title screen or the ™. Never PRESS START or the copyright line. The USA's is 99 rows tall, Europe's 33, so either fits under the HUD (NFO-2) with room to spare.

**NFO-2. In a stage: the HUD on the second screen.** While a stage is being played (any of the six missions' stages, the boss fights, the Launch Site; Easy, Normal, Hard and Time Trial alike), the HUD leaves the game screen and is laid out on the second screen at twice its size, centred, as one design (GEN-29): the health bar and the ninpo bar at the top, with the shuriken and its level (and the keys found, beside it) under them, all from column 34 as they line up in the game; the score, or Time Trial's time, from row 110; and RESCUE with a figure for each hostage still to rescue along the bottom, from row 138, the red X that blinks over a figure's place for a second when that hostage is killed with it (the row stays still while it blinks). In a boss fight the boss's bar is between the shuriken's level and the score, from row 76. The Launch Site's countdown (its big red figures) is under the two bars, from row 46. The Launch Site has no bottom row: there the layer that holds it elsewhere is the red that fades in over the stage when the ninja dies, so only the sprites (the bars, score and countdown) move, and that layer stays on the game screen (NFO-3). Behind the HUD is the stage's own far scenery alone (the night skyline at the airport), at 60% of its brightness, held still, taken as GEN-29 says, for each stage and room. A room with no far scenery keeps the last one's; with none yet (a state loaded in such a room), the room itself, without the ninja, enemies or anything else that moves, dimmed the same way, until a room that has some (the owner's request, Dec 25, 2026; until v1.9.6 black). No logo. Each piece is drawn as the game draws it from frame to frame: through a doorway, as the circle closes on one room and opens on the next, the game takes its HUD away and draws it back, and the second screen follows it (the backdrop alone while the HUD is gone), never going to the idle logo in between. Through a ninpo (the special attack: the kanji over the whole screen, about two seconds), the bars, the score and a boss's bar stay on the second screen, live, and off the game screen; the shuriken's level, the keys and RESCUE go meanwhile, as the game takes them away (their layer draws the kanji), and come back with it (until Dec 24, 2026 the bars came back onto the game screen for it, and the second screen went to the idle logo). (Until Dec 22, 2026: at their own size along the top, over the logo on black.)

**NFO-3. What stays on the game screen.** Everything that isn't the HUD stays where the game draws it: the stage, the ninja, enemies, hostages and items, the STAGE card as a stage starts, the boss's name and picture before a fight, the dying ninja and the circle that closes on him, the Launch Site's red fade as he dies there, and the game's own pause menu (NFO-5). The stage's own signs (a door's arrow, an airport's board) are part of the stage, even at the top of the screen, and so is anything thrown or blown up there (until Dec 24, 2026 a stick of dynamite showed among the bars on the second screen).

**NFO-4. Logo elsewhere.** The second screen shows the logo at half strength on dark grey (GEN-1) whenever no stage is being played: the Konami and Nintendo screens, the opening (the city and EMERGENCY!), the demo (a stage played with no HUD; the game's own demo flag, 0x03003D52, tells it from a stage), the title, Select Mode, Difficulty, Select Mission, Time Trial's Select Stage, a mission's briefing (its pictures and text), and MISSION FAILED with its score after the ninja dies (from the moment the game takes the stage away, as the closing circle ends).

**NFO-5. The game's pause menu.** START's menu (PAUSE: Quit Mission, Quit Stage, Resume) stays on the game screen, over the stage; the HUD stays on the second screen meanwhile.

**NFO-6. Both releases.** Ninja Cop in Europe draws the same HUD in the same places; the second screen is the same as in the USA but for its logo (NFO-1).

**NFO-7. One screen.** With `layout = single` the game is as it is: the HUD stays where the game draws it. *By hand: no state needed; check on the device that with one screen the bars and RESCUE are back on the game screen. (checked on the device for v1.5.1)*

## How it was checked

A new game was started on Normal and each stage reached by setting the mission and stage bytes (0x03003D41 and 0x03003D42) as the mission's briefing starts, then played for about a minute with random input, the ninja's health (0x03001F10, as in the CodeBreaker codes on almarsguides.com) held full: in all 20 stages the HUD's sprites are priority 1 in the top 24 rows (the Launch Site's countdown too, at row 12), the stage's own sprites priority 2, the STAGE card and pause menu 0; BG0 holds nothing but the bottom row, with the same settings (screen 31, tiles 3) in every stage (priority 0, 1 in the Launch Site). Those settings with BG0 on are what turns the HUD on: the menus, briefings, MISSION FAILED and the title use BG0 otherwise or not at all. The ninja's health set to 0 gives the death, its closing circle and MISSION FAILED. Time Trial (from a GameShark save with every stage open, `tools/sharkport.py`: the save's EEPROM data as stored) has the same HUD with the time in place of the score.

A whole game (Memory's TAS, 16 minutes, `movies/ninja-five-o/` in the fixtures) was played in the app on Dec 24, 2026 and looked through, a picture every five seconds: every stage's end (GOOD JOB! and its bonuses over the stage), the keys, RESCUE's DONE, every boss, the Launch Site, the ending and the credits are as the rules say. The HUD's sprites are 8x8 at rows 4 and 14 in palettes 2 to 6 (palette 6: a second boss's bar), and the countdown's figures 16x32 at row 12 in palette 3; what a stage throws at the top of the screen at the same priority is in palettes 0 and 8 to 11, or other shapes. A ninpo: BG0CNT 0x1A08 (screen 26), BG0 flickering in some.

## Not covered yet

- **"???" difficulty.** Unlocked by finishing the game; not seen.

## For the merge

- Changelog (Changes): "Ninja Five-O: after loading a state in a room with no view outside, the second screen shows the room, dimmed, behind the HUD, instead of black."
- Cases: shared code changed: `hud.still.orLayers` (profiles.h, hud.c): the same change as `game/super-mario-advance-2`'s with `still_off` / `still_moved` added, so merge that one first and keep this branch's side of any conflict. Cases to run at the merge: this game's and super-mario-advance-2's. Fixtures: branch `game/ninja-five-o`.
