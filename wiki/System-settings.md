GBA DS itself: its language, its look, and its files. From the game list, open **Settings** and choose **System**. These count for every game.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/settings-system.png" width="480" alt="The System tab">

The usual choice is in **bold**.

| Setting | What it does | Choices |
|---|---|---|
| **Language** | The language of GBA DS's menus. See [[Languages]]. | **Automatic**, or one of ten |
| **Menu look** | Dark or light menus. | **Dark**, Light |
| **Menu color** | The color of whatever's selected. | **Purple**, Blue, Teal, Green, Red, Orange, Pink |
| **Games shown** | Lists only games with a second screen, or everything. | **Supported games only**, All games |
| **Game names** | How games are named in the list. If you have several romhacks of one game and they all show the same name, pick Full filename. It shows each ROM's exact filename, without the extension. With tags shows the game's name and the tags from the filename, like (USA) or [v1.2]. | **Plain**, With tags, Full filename |
| **Updates** | Checks for a new version. [See below](#updates). | |

## ROM folders

These are further down the same tab. They tell GBA DS where your games are.

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/settings-rom-folders.png" width="480" alt="ROM folders in the System tab">

| Setting | What it does | Choices |
|---|---|---|
| **GBA folder** | Where your GBA games are. | Any folder |
| **Game Boy games** | Lists your Game Boy games. | On, **Off** |
| **Game Boy folder** | Where they are. | Any folder |
| **Game Boy Color games** | Lists your Game Boy Color games. | On, **Off** |
| **Game Boy Color folder** | Where they are. | Any folder |

- Folders inside these are read too.
- **On Linux systems** like Rocknix and BananaOS, GBA DS already knows your system's GBA folder. It uses the `gb` and `gbc` folders next to it for the other two. If you've chosen another folder, **Automatic** in the folder picker goes back.
- **On Android,** GBA DS reads nothing until you choose a folder.
- The New 3DS and the web player don't have these.

## Light menus

<img src="https://raw.githubusercontent.com/kyannon/gba-ds/main/docs/images/ui/game-list-light.png" width="300" alt="The game list with light menus">

## More options

| Setting | What it does |
|---|---|
| **GBA BIOS** | Uses your own GBA BIOS file in place of the built-in one. You'll only need it to load save states that were made with one. Put it in the `bios` folder as `gba_bios.bin`. |
| **Show ROM path** | Shows where the selected game's file is. Handy for tidying up. |
| **Saves and folders** | Where save states go, and whether RetroArch shares them: see [[Save states]]. On Android, your folders are here too. |
| **Always show all options** | Opens every tab with More options already showing. |
| **Run setup again** | Goes back through [[First-time setup]]. |
| **Reset settings to defaults** | Puts every all-games setting back. It asks first. |
| **Delete per-game settings** | Clears what you've set for single games. It asks first. |

### Only on some devices

| Setting | Where | What it does |
|---|---|---|
| **GBA DS in EmulationStation** | Rocknix | Adds GBA DS to your system's emulators: see [the Rocknix guide](Install-on-ROCKNIX#start-games-from-emulationstations-own-list). |
| **GBA DS in BananaOS's GBA list** | BananaOS | Starts compatible games in GBA DS: see [the BananaOS guide](Install-on-BananaOS#start-games-from-bananaoss-own-list). |
| **GBA DS in ES-DE** | Android, with ES-DE installed | Makes GBA DS the emulator for your GBA games there. |
| **RetroAchievements** | Android | Signs you in: see [[Achievements]]. |
| **RAOfflineProxy** | Android, with that app installed | Lets it handle your achievements while you're offline. Only allow it if you trust the apps on your device. |
| **Rotation** | Android with one screen | Holds GBA DS upright or on its side. |

## Updates

GBA DS looks for a new version once a day and asks before it downloads anything. You can choose **Update now**, **Later**, or **Skip this version**. Your settings, saves, and states are kept.

To check yourself, choose **Updates > Check now**. You can turn off the daily check there too.

The New 3DS version and the web player don't have this. For the 3DS, install the new version by hand. The web player is always up to date.
