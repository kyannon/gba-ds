[BananaOS](https://github.com/JorreFog/BananaLinux) is a light system made for the Anbernic RG DS and RG DS Plus. It's what GBA DS is made and tested on, so if you can choose, choose this.

## Install

1. Download `gba-ds-v…-linux-aarch64.zip` from the [latest release](https://github.com/kyannon/gba-ds/releases/latest).
2. Unzip it into `roms/ports` on your card. To do it over Wi-Fi, turn on file sharing in BananaOS (**Settings > Network**).
3. Put your games in `roms/gba`. If you have a second SD card in, its `roms/gba` folder works too.
4. In BananaOS, open **Ports** and start **GBA DS**.

The first time, GBA DS asks you a few questions: see [[First-time setup]].

## Update

In GBA DS's game list, go to **Settings > System > Updates > Check now**. You can also unzip a new release over the old one.

## Start games from BananaOS's own list

1. In GBA DS, go to **Settings > System > More options** and switch on **GBA DS in BananaOS's GBA list**.
2. Restart BananaOS.

Games GBA DS has a second screen for now start in GBA DS. Your other games start in RetroArch, as before.

**One catch:** while this is on, those other games don't get BananaOS's own second screen. If you use that a lot, leave this off and start GBA DS from Ports. Switch it off before you delete GBA DS, too.

## Where things go

| What | Where |
|---|---|
| Games | `roms/gba`, on either card |
| In-game saves | `/data/saves/gba`. BananaOS uses the same files, so you can carry on in either. |
| Save states, settings, and logos | `roms/ports/gba-ds/states` |
| Cheats | `roms/ports/gba-ds/cheats` |
| Patches | `roms/ports/gba-ds/patches`, in a folder for each game |
| Bug reports | `roms/ports/gba-ds/bug-reports` |
| Screenshots | `/data/screenshots` |

If you signed in to RetroAchievements when you set up BananaOS, GBA DS uses that account.

## Under the hood

**The screens.** BananaOS has no window system, so GBA DS draws straight to both screens with the graphics chip. That's why it runs so well here.

**The GBA list switch** makes a copy of BananaOS's list of systems, `banana/systems.conf`, and changes its Game Boy Advance line. While the copy is there, new systems from a BananaOS update won't show up in its menu. Turning the switch off puts the line back.

**If the game stutters,** add `export GBADS_DEBUG=1` near the top of `gba-ds/launch.sh`, play until it happens, and send a [bug report](Bug-reports). Take the line out afterward.

**Moving GBA DS's files** works as it does [on Rocknix](Install-on-ROCKNIX#under-the-hood).
