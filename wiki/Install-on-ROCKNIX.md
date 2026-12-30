This guide is for [Rocknix](https://rocknix.org) on the Anbernic RG DS Plus and RG DS. ROCKNIXDS works the same way.

## Install

1. Download `gba-ds-v…-linux-aarch64.zip` from the [latest release](https://github.com/kyannon/gba-ds/releases/latest).
2. Unzip it into `/storage/roms/ports/`. You can do that over your network share or with a file manager.
3. Put your games in `/storage/roms/gba/`. They can be `.gba`, `.zip`, or `.7z` files, and folders inside are fine.
4. In EmulationStation, go to **Start > Game settings > Update gamelists**.
5. Open **Ports** and start **GBA DS**.

The first time, GBA DS asks you a few questions: see [[First-time setup]]. Then your games appear. Their logos show up over the next minute or so, as GBA DS makes each one from the game itself.

## Update

In GBA DS's game list, go to **Settings > System > Updates > Check now**. GBA DS also looks once a day and asks before it downloads anything.

You can also unzip a new release over the old one. Your saves, states, cheats, and patches stay. The one file that gets replaced is `gba-ds.cfg`, so keep a copy of it first if you've edited it by hand.

## Start games from EmulationStation's own list

You don't have to open GBA DS first. You can make it one of the emulators for your Game Boy Advance games:

1. In GBA DS, go to **Settings > System > More options** and switch on **GBA DS in EmulationStation**.
2. Restart EmulationStation.
3. Pick **GBADS** as the emulator. For one game, that's in its **Advanced game options**. For all of them, it's in the Game Boy Advance system's advanced settings.

Your other emulators still work. Switch it off again before you delete GBA DS.

## Give it an icon in Ports

The icon comes in the ZIP, but EmulationStation needs to be told about it. Select **GBA DS** in Ports, open its options (usually **SELECT**), choose **Edit this game's metadata**, and set **Image** to `/storage/roms/ports/images/GBA DS.png`.

## Uninstall

1. Switch off **GBA DS in EmulationStation**, if you turned it on.
2. Delete `gba-ds/`, `GBA DS.sh`, and `images/GBA DS.png` from `/storage/roms/ports/`.

Your in-game saves are next to your games, so they stay.

## Under the hood

**The two screens.** Newer versions of Rocknix (from December 2026) keep both screens on, and GBA DS puts a window on each. Older versions leave the bottom screen off, so GBA DS switches it on while it runs and puts everything back when it closes.

**The EmulationStation switch** writes two files into `/storage/.config/emulationstation/`: `es_systems_gbads.cfg`, a copy of the Game Boy Advance system's emulator list with GBA DS added, and `gbads-launch.sh`, which starts it. Turning the switch off deletes both.

**Keeping GBA DS's files somewhere else.** Save states, cheats, patches, and so on live in the `gba-ds` folder. To move them, make a file called `data-folder.cfg` in that folder with one line in it, like this:

```
data_dir = /storage/roms/ports-data/gba-ds
```

GBA DS moves its files the next time it starts. Take the line out to move them back.
