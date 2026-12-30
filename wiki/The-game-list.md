This is where GBA DS opens. The touchscreen has your games, and the other screen shows the one you've selected: where you left off, when that was, and anything you've changed for that game.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/game-list.png" width="360" alt="The game list, with Metroid: Zero Mission selected">

## Getting around

| Button | What it does |
|---|---|
| D-pad, or drag | Move through the list |
| L1 / R1 | Jump a page |
| **A**, or tap a game | Play |
| **Y**, or hold a game | Game options |
| **X** | Change the view |
| **SELECT** | Settings |
| **B** or HOME | Quit |

You can also tap the buttons at the top: **View**, **Dark** or **Light**, and **Settings**.

## Three views

Press **X** to go from a list, to two columns of logos, to three. The New 3DS has the first two.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/game-list-views.png" width="570" alt="The list, two columns, and three columns">

## Sorting and favorites

- Choose **Recently played** or **A to Z** at the top of the list. With buttons, press **Up** from the first game to get there. **Recently played** goes by the "Last played" date under each name, wherever you started the game from.
- Tap the **star** on a game to make it a favorite. Favorites always come first.

## Which games show up

At first you only see [compatible games](Compatible-games). To see the rest of your GBA games, set **Games shown** to **All games** in **Settings > System**. Games without a second screen are marked **One screen only**.

Game Boy and Game Boy Color games are off until you turn them on. That's in **Settings > System** too, along with your folders: see [ROM folders](System-settings#rom-folders).

If you have the same game from two regions, a flag tells them apart.

If a ROM isn't the original game, its name has a note under it: the name of the romhack, or **Modified ROM**.

## Game options

Press **Y** on a game, or hold your finger on it.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/game-options.png" width="480" alt="Game options">

| Option | What it does |
|---|---|
| **Resume** | Starts the game from your newest save state, and tells you which one that is. |
| **Load from save state** | Shows all of your save states, with pictures, so you can pick one. |
| **Restart** | Starts the game from the beginning. |
| **Per-game settings** | Changes settings for this game only. See [[Settings]]. |
| **Patches** | Switches [patches](Patches) on and off. If it says **Patch available!**, there's one you can download. |
| **Cheats** | Switches [cheats](Cheats) on and off. |
| **Favorite** | Puts the game at the top of your list. |
| **Reset per-game settings** | Puts this game back to your usual settings. |

## Your own logos

GBA DS takes each game's logo from the game itself. To use your own, there are two ways:

- **One game at a time:** name a picture after the game's four-letter code, like `AMTE.png`, and put it in the `logos` folder. The codes are on each game's page: see [[Compatible games]].
- **A folder from a scraper:** choose it in **Settings > Layout > More options > Scraped logos folder**. GBA DS matches the pictures to your games by name.

PNG, JPG, and WebP all work. PNG looks best, as it can be see-through.
