Find your problem below. If it isn't here, or the fix doesn't help, [send a bug report](Bug-reports) or ask on [Discord](https://discord.gg/TCVHSkK9wp).

## GBA DS won't open

**It goes straight back to the menu** (Rocknix, BananaOS). The files may have lost their permissions when they were copied from a computer. Copy the ZIP itself to your device and unzip it there.

**There's a `gba-ds-error.log` next to `GBA DS.sh`.** The `gba-ds` folder isn't where it should be. Unzip everything into the Ports folder again.

**It crashed or froze.** Start it again, open any game, and [make a bug report](Bug-reports#if-gba-ds-crashed-or-froze).

## My games aren't there

- **Only compatible games show at first.** Set **Games shown** to **All games** in **Settings > System**.
- **On Android,** choose the folder with your games in **Settings > System > ROM folders**. You need to do this again after you update from a version before 2.0. If GBA DS says it can't read the folder, turn on **All files access** for it in Android's settings.
- **Game Boy games** are off until you turn them on, in the same place. Before 2.0, some showed up by themselves.
- **A romhack isn't recognized?** Keep the original game, and use the romhack as a [patch](Patches) instead.

## The second screen

**It's empty or dark.**

- On **GammaOS**, turn on **Dual-Stack Display** for GBA DS: see [Install on GammaOS](Install-on-GammaOS#install).
- On **Rocknix**, start GBA DS from Ports, not some other way.
- On other **Android** devices, Android has to see your second screen as a second display.

**It shows the game's logo.** That's normal on title screens, in menus, and in some scenes. If it never changes, your game may be a modified copy: the game list says so under its name.

**It's a little behind.** It updates about once a second. To speed that up, change **Map refresh** in **Settings > Layout > More options**.

**It keeps an old map.** GBA DS holds on to the last good one while there's no map to show, such as in a conversation or a house.

## Buttons and touch

**A button does the wrong thing.** Use **Map buttons** in **Settings > Controls > More options**.

**HOME doesn't open the menu.** Tap the touchscreen instead, then set HOME with **Map buttons**, or turn on **SELECT + START opens the menu**.

**Touching the screen keeps pausing my game.** Set **What opens the menu** to **HOME only** in **Settings > Controls**.

**My taps land in the wrong place.** Add `touch_map = screen` to the [settings file](Settings-file).

## Sound crackles

1. Raise **Sound delay** to 96 or 128 ms (**Settings > Play > More options**).
2. Set **Map refresh** to every 3 seconds (**Settings > Layout > More options**).
3. Charge your device. Some slow down when the battery is low.

## The game stutters

- **A tiny hitch every three or four seconds:** turn on **Match display rate**.
- **Hitches now and then:** turn on **Frame buffer**.
- **It's slow all the time:** set **Performance** to **Max**, if you have it. In a pinball game, Doom, or Doom II, turn off **Use both screens as one** and restart GBA DS.

The first three are in **Settings > Play > More options**. The last one is in **Settings > Layout**.

## Saves

**My RetroArch save isn't there.** GBA DS copies it the first time you play a game. After that, the two are separate. To bring over a newer one, close GBA DS and copy the `.srm` file over the `.sav` file with the same name. On BananaOS, they're the same file.

**RetroArch from Steam won't load GBA DS's save states.** See [Save states](Save-states#sharing-with-retroarch).

**A game crashes as soon as it resumes.** Press **Y** on it in the game list and choose **Restart**, or load an older state.

## Android

**The two screens are the wrong way round.** Add `top_screen = second` or `top_screen = app` to `GBA DS/gba-ds.cfg`. Then please [tell us](https://github.com/kyannon/gba-ds/issues) which device you have, so we can fix it for everyone.

**The second screen goes to the wrong display.** Add `second_display = ` and the display's number or name. They're all listed in `GBA DS/launch.log`.

**Another app opens GBA DS, but not the game.** See [[Launching from Android frontends]].

**It says "Can't save files here".** Check that your storage isn't full, and that **All files access** is on.

## Achievements

**I can't sign in.** Check your name and password. If they're right, delete `states/ra/login.cfg` and try again.

**A game has none.** RetroAchievements only knows certain copies of each game. Romhacks and patched games don't count.

**I earned one offline.** It's sent the next time you're online and signed in.

## Logos

**One is wrong or never loads.** Delete it from `states/logos`, and GBA DS makes it again.

## For a detailed log

If we ask you for one, add `export GBADS_DEBUG=1` near the top of `gba-ds/launch.sh`. Play until the problem happens, then send us `gba-ds.log`. Take the line out again afterward, as the log gets big.
