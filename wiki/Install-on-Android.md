GBA DS runs on Android handhelds with two screens, like the AYN Thor and Retroid Pocket Duo, and on ordinary phones and tablets too. On **GammaOS**, follow [[Install on GammaOS]] instead. [[Supported hardware]] lists the devices people have tried.

## Install

1. Download `gba-ds-v…-android.apk` from the [latest release](https://github.com/kyannon/gba-ds/releases/latest).
2. Open it on your device to install it. Android may ask you to allow installs from your browser or file manager.
3. Open **GBA DS**. It asks for **All files access**, so it can read your games and keep its files somewhere you can get at them. If you choose **Not now**, you can turn it on later in Android's settings.
4. Put your games in `ROMs/gba` on the internal storage. They can be `.gba`, `.zip`, or `.7z` files.

The first time, GBA DS asks you a few questions: see [[First-time setup]].

## Update

In GBA DS's game list, go to **Settings > System > Updates > Check now**, then **Update now**. Android asks you to confirm. You can also install a new APK over the old one. Everything is kept either way.

## If you have one screen

Go to **Settings > Layout > Layout** and choose how to fit both screens on it:

- **Game only**: one screen at a time. Swap between them from the pause menu.
- **Side by side** or **Stacked**: both at once.
- **Both, automatic**: side by side when the display is wide, stacked when it's tall.

[Layout settings](Layout-settings) has the rest, including a setting for controllers that cover part of a phone's screen.

## Buttons

Android keeps the HOME button for itself, so open the pause menu with **BACK**, with **SELECT** and **START** together, or by tapping the touchscreen. If a button does the wrong thing, go to **Settings > Controls > More options > Map buttons**.

## Your files

Almost everything is in a folder called **`GBA DS`** on your internal storage: `states`, `cheats`, `patches`, `overlays`, `logos`, `screenshots`, and `bug-reports`. In-game saves are next to your games.

You can change all of this in **Settings > System > More options > Saves and folders > Folders**:

- **Choose ROM folder**: where your games are.
- **Choose save folder**: keep in-game saves in a folder of their own.
- **Save files**: `.sav`, or `.srm` to share them with RetroArch.
- **Choose GBA DS folder**: move the `GBA DS` folder somewhere else.

## Achievements

Go to **Settings > System > More options > RetroAchievements** and sign in. See [[Achievements]].

## Start games from another app

GBA DS works with Daijisho, ES-DE, and other launchers: see [[Launching from Android frontends]]. For ES-DE, there's a switch for it in **Settings > System > More options**.

## Good to know

- **If the two screens are the wrong way round,** see [Troubleshooting](Troubleshooting#android).
- **Without All files access,** GBA DS keeps its files in `Android/data/io.github.kyannon.gbads/files`, which most file managers can't open.
- **Coming back from the home screen** is experimental. GBA DS saves your place when you leave, just in case.
