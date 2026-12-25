# Metroid Fusion

| | |
|---|---|
| Releases | `AMTE` USA · `AMTP` Europe (language menu first) · `AMTJ` Japan (RAM 0x34 higher) |
| Dumps | `AMTE` cartridge `6c75479c` (tested), Virtual Console `162a46b8` · `AMTP` cartridge `974e46ab` (tested), Virtual Console `eee01b78` · `AMTJ` cartridge `817a7e9e` (tested), Virtual Console `6e06bed9` |
| Profile | `src/profiles.c`: the `AMTE` entry; variants `AMTP`, `AMTJ` |
| Toggle | `views`, `ONPRESS`: the map (MF-1) and the Status (MF-7), in play; paused, the second screen already shows the page the game doesn't (MF-6) · GEN-14 |
| Tests | `tests/regress/metroid-fusion.json` (`tools/regress.py metroid-fusion`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list metroid-fusion`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**MF-1. Map during play.** While the game is being played, the second screen shows the pause screen's map in its frame, captured on the hidden copy every `map_interval` frames (60: every second) and after each room transition.

**MF-2. Tidied map.** The button labels and area name are erased, the scroll arrows and clock left out, the A OBJECTIVE prompt and its row of item icons left out with the grid rebuilt behind them, and the coloured plates recoloured to the frame's greys.

**MF-3. No mini-map on the game screen.** While the map is shown, the game's mini-map in the game screen's top-right corner is hidden.

**MF-4. Last good map stays.** When the map can't be opened (the intro, a briefing the Status can't be had for: MF-6), the last good map stays up, or the logo if there's none yet.

**MF-5. Logo off the game.** Until the first map is captured, and on the GAME OVER screen, at the title and in the file menu, the second screen shows the logo (the black lines in its lettering and emblem black, not see-through). A map from the game that just ended doesn't stay up: once GAME OVER appears the logo is back within half a second, whichever answer is chosen there, and it stays (through a briefing, too) until a new map is captured in play. Through the ending too (the closing story, the credits and the result, or the station's end if the escape fails): the logo, from as Samus's ship leaves. (Until Dec 24, 2026 the old map stayed up through all of these.)

**MF-6. The other page while the game is paused.** The game's own pause screen has two pages, the map and the Status (the suit screen). While the game shows one of them, the second screen shows the other: the Status while the game shows the map, the map while it shows the Status, tidied as in MF-2 (the key and title plates left out). Turning the game's page turns the second screen's; leaving the pause (or a page the game shows that is neither, such as Sleep) goes back to MF-1's map as soon as it is captured, the last picture staying until then. The hidden copy presses R (to the Status) or L (back to the map) from the game's own pause state; the page is read from RAM (`0x030000CF`, Japan `0x030000D3`: 1 the map, 2 the Status, 0 in play). A Navigation Room's briefing, which shows the map but takes no R, gets the Status too, taken from the last moment of play whose pause the game would open (walking onto the console, it takes no START; until Dec 24, 2026 two tries on the way there could leave the map on both screens). *By hand:* the Status page's tidy-up and how quickly the pages follow each other, on the device (checked on the RG DS Plus, USA, Nov 29, 2026).

**MF-7. The Status by hand during play (optional).** With the contextual toggle on (GEN-14), while the game is being played (not paused), a press turns the second screen from the map to the Status, the pause screen's other page, tidied as in MF-6; the picture fades to black while the hidden copy opens the pause and turns to it (R), then shows it. Another press brings the map back. The map is what shows by default. With **Auto-rotate off** the choice made by hand stays: through rooms, doors and every new capture, until another press; while the game is paused MF-6 decides what shows, and after the pause the choice comes back; a loaded state or a new game starts again with the map. With Auto-rotate on, the map comes back by itself at each room transition. With the toggle off nothing changes. While the game is paused the toggle's button is inactive: the second screen already shows the page the game doesn't. *By hand: the press, the fade and how long the Status takes to come, on the device.*

**MF-8. The TARGET on the map.** After a Navigation Room's briefing, the game's map marks the next objective with a TARGET plate whose letters turn yellow and purple; the game draws the plate every other frame (it looks steady on a GBA). The second screen always has it, its letters turning yellow and purple as in the game, never missing: the capture's pictures are taken on the frames it's drawn (the frame with more sprites up, `flicker`). (Until Dec 7, 2026 a capture taken on the other beat left it out.)

## Not covered yet

- A game over (MF-5) is reached in play in the USA release (`us-low-energy.ss`, from a TAS replayed from power-on); in Europe and Japan by setting the energy to 0 (`eu-dying.ss`, `jp-dying.ss`).
- The toggle's Status (MF-7) is run in each release's moment of play, not in a Navigation Room's briefing (where the game takes no R: the old picture would come back after the wait, GEN-14).
- Each release has one moment of play, its pause screen (both pages, MF-6) and the file menu; the USA release also a Navigation Room's briefing (MF-6). The whole USA game was played through once from a TAS, both screens looked at every 5 seconds (Dec 24, 2026; docs/TESTING.md, "Playing a recorded run"): every boss, sector and briefing as the rules say. Europe's and Japan's briefings, bosses and endings haven't been run.
