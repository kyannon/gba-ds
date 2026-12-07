# Metroid: Zero Mission

| | |
|---|---|
| Releases | `BMXE` USA · `BMXP` Europe (language menu first) · `BMXJ` Japan |
| Dumps | `BMXE` cartridge `5c61a844` (tested), Virtual Console `8825294a` · `BMXP` cartridge `f1d92e63` (tested), Virtual Console `3ab66d36` · `BMXJ` cartridge `44b79e2b` (tested), Virtual Console `220b68f5` |
| Profile | `src/profiles.c`: the `BMXE` entry; variants `BMXP`, `BMXJ` |
| Toggle | `views`, `ONPRESS`: the map (MZM-1) and the Status (MZM-7), in play; paused, the second screen already shows the page the game doesn't (MZM-6) · GEN-14 |
| Tests | `tests/regress/metroid-zero-mission.json` (`tools/regress.py metroid-zero-mission`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list metroid-zero-mission`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-6).

## Rules

**MZM-1. Map during play.** While the game is being played, the second screen shows the pause screen's map in its frame, captured on the hidden copy every `map_interval` frames (60: every second) and after each room transition.

**MZM-2. Tidied map.** The button labels and area name are erased, the scroll arrows and play-time clock left out, the corner minimap gives way to the map underneath with its SELECT / CHANGE AREAS prompt covered by bezel, and the coloured plates are recoloured to the frame's greys; the two arrow-shaped pieces beside the side plates, light grey above and dark below in the game, are dark grey all over, so the whole top bar is dark (the owner's choice, Dec 7, 2026; the Status's too, MZM-6).

**MZM-3. No mini-map on the game screen.** While the map is shown, the game's 3x3 mini-map in the game screen's top-right corner is hidden (left out of the drawing, the game itself unchanged).

**MZM-4. Last good map stays.** When the map can't be opened, the last good map stays up (or the last picture: paused in Easy Sleep, the Status or map from MZM-6).

**MZM-5. Logo before the first map.** Until the first map is captured, and at the title and file menus, the second screen shows the logo.

**MZM-6. The other page while the game is paused.** The game's own pause screen has two pages, the map and the Status (Samus's suit, energy and equipment). While the game shows one of them, the second screen shows the other: the Status while the game shows the map, the map while it shows the Status. The map is tidied as in MZM-2; the Status has the same lettering and plates tidied (the key letters, STATUS and the area name erased, the plates and keys in the frame's greys), the map's own corner minimap and SELECT cover left out. The Status's top bar matches the map's: its left plate (where the map has L and SLEEP) and its R key (pressed in on the Status) are the map's own, taken from the last map captured. An item's help text, which the game types out along the bottom when an item is listed (the Morph Ball's "Double-tap ... to take ball form"), and its "more" arrow are left out: the bottom bar stays empty (BG0 and sprite tile 548 on the Status). The Status is a still picture: it's taken once the page has finished drawing in (30 frames after it's up), so the ends of the lines on Samus's suit, which blink as the page opens, are always there and don't flicker; and the pulsing cursor on the chosen item (a prompt, tiles 697-701 and 1023) is left out, the item shown as it is in the list. Turning the game's page turns the second screen's; leaving the pause (or Easy Sleep, which is neither page) goes back to MZM-1's map as soon as it is captured, the last picture staying until then. The hidden copy presses R (to the Status) or L (back to the map) from the game's own pause state; the page is read from RAM (`0x030016C8`: 0 the map, 1 the Status, 0x0A Easy Sleep, 0x0B / 0x0C turning; with `0x03000C70` 5, paused). *By hand: the Status's tidy-up and how quickly the pages follow each other, on the device.*

**MZM-7. The Status by hand during play (optional).** With the contextual toggle on (GEN-14), while the game is being played (not paused), a press turns the second screen from the map to the Status, tidied as in MZM-6; the picture fades to black while the hidden copy opens the pause and turns to it (R), then shows it. Another press brings the map back. The map is what shows by default. With **Auto-rotate off** the choice made by hand stays: through rooms, doors and every new capture, until another press; while the game is paused MZM-6 decides what shows, and after the pause the choice comes back; a loaded state or a new game starts again with the map. With Auto-rotate on, the map comes back by itself at each room transition. With the toggle off nothing changes. While the game is paused the toggle's button is inactive: the second screen already shows the page the game doesn't. *By hand: the press, the fade and how long the Status takes to come, on the device.*

## Not covered yet

- Each release has one moment of play, its pause screen and the file menu. The Status with an item (MZM-6's help text) is run with the Morph Ball given in RAM (`us-play-morph-ball.ss`: 0x0300153E / 0x0300153F set to 0x40), not a real run's. Boss fights (Kraid, Ridley, Mother Brain), Chozodia's stretch without the Power Suit and the ending haven't been run.
- The original Metroid (unlocked by finishing the game, played inside it from the gallery) hasn't been tried: what the second screen shows there isn't known.

## For the merge

The branch `metroid-status-pages` (both Metroid games: MF-7, MZM-6, MZM-7; shared code in `mapcap.c` and `toggle.c`).

- **Changelog (What's new):** Metroid: Zero Mission and Metroid Fusion: with the contextual toggle on, HOME + A (or its button) turns the second screen from the map to the pause screen's Status and back while you play; with Auto-rotate off, your choice stays until you press again (pausing shows the other page meanwhile). Fusion's map always shows the TARGET plate after a briefing (it sometimes went missing). Zero Mission, paused, now shows the pause screen's other page as Fusion does: the Status while the game shows the map, the map while it shows the Status.
- **Wiki, Supported-games.md:** the table's Zero Mission row: "map; paused, the pause screen's other page (the Status or the map)". In "Metroid: Zero Mission and Metroid Fusion", the "Fusion, paused" bullet becomes:
  - **Paused:** the second screen shows the pause screen's other page: the Status while the game shows the map, the map while it shows the Status (with its lettering and plates tidied as on the map). In Fusion, a Navigation Room's briefing shows the Status.
  - **The Status by hand:** with the contextual toggle on, HOME + A (or its button) turns the second screen from the map to the Status while you play: the picture fades to black while the game opens it, then shows it. Another press brings the map back. With Auto-rotate off your choice stays through rooms until you press again (paused, the other page shows; after the pause, your choice again); a loaded state starts again with the map.
  - **Fusion's TARGET:** after a Navigation Room's briefing, the map always shows the TARGET plate, its letters turning yellow and purple.
- Cases to run at the merge: `tools/regress.py metroid-fusion metroid-zero-mission '*toggle*'` and the other ONPRESS games (Harvest Moon, Mario & Luigi, MOTHER 1+2, MOTHER 3, The Minish Cap): `toggle.c`'s gate now asks `mapcap_alt_here`, which calls their `altHere` as before.
