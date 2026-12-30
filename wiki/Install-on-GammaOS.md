GammaOS is a version of Android made for handhelds. This guide is for **GammaOS on handhelds with two screens**, like the Anbernic RG DS Plus and Retroid Pocket Duo Lite. For other Android devices, see [[Install on Android]].

## Install

1. Download `gba-ds-v…-android.apk` from the [latest release](https://github.com/kyannon/gba-ds/releases/latest).
2. Open it on your device to install it. Android may ask you to allow installs from your browser or file manager.
3. **Turn on Dual-Stack Display for GBA DS.** Without it, GammaOS keeps its own Control Center on the second screen, and GBA DS can't use it.
   - In GammaOS's **Applications** menu, highlight the GBA DS icon and press **X**.
   - Scroll down the menu that appears to **Dual-Stack Display**, and select it.
   - Select **Enabled**.

   (That's how it works in GammaOS Lite 1.5.2 on a Retroid Pocket Duo Lite. It may look a little different in other versions.)
4. Open **GBA DS**. It asks for **All files access**, so it can read your games and keep its files somewhere you can get at them.
5. Put your games in `ROMs/gba` on the internal storage. To use another folder, go to **Settings > System > More options > Saves and folders > Folders**.

The first time, GBA DS asks you a few questions: see [[First-time setup]].

## Start games from GammaOS's launcher

In the launcher, open **Game Systems > Game Boy Advance** and fill it in like this:

| Field | What to enter |
|---|---|
| Launch Type | **Custom Package** |
| Package | `io.github.kyannon.gbads` |
| Intent Template | `-n io.github.kyannon.gbads/.LauncherActivity -a android.intent.action.VIEW -d {file.uri}` |
| Launch Args | leave it empty |

Copy the template exactly. GammaOS's usual one opens GBA DS without telling it which game to start.

## Good to know

- **To open the pause menu,** tap the touchscreen, press **BACK**, or press **SELECT** and **START** together. Android keeps HOME for itself.
- **Short slowdowns** can still happen when GammaOS runs low on memory.
- **Coming back from the home screen** is experimental. GBA DS saves your place when you leave, just in case.
- Folders, saves, RetroAchievements, and updates work as they do on any Android device: see [[Install on Android]].
- GBA DS on GammaOS is tested now and then, not on every build. If something's off, please [send a bug report](Bug-reports).
