GBA DS is made for the **Anbernic RG DS Plus**, and every build is played on one, with BananaOS, before it's released. It also runs on other systems, on other dual-screen handhelds, and on phones and tablets. This page lists the devices and systems GBA DS does something specific for, what that is, and the last version someone actually tried on each.

What the columns mean:

- **Status**: *Tested on every build* (the developer's own setup: the RG DS Plus with BananaOS); *Tested now and then* (one of the developer's own devices, but not on every build); *Confirmed by a player* (someone ran it and reported back); *Should work* (GBA DS handles the device, but nobody has confirmed it yet); *Known problems* (an open issue, linked).
- **Last tested**: the last version someone ran on that device and reported on. It only changes when someone tries a new version, so an older number doesn't mean the device stopped working.

Your device isn't here, or a newer version works (or doesn't) on it? Please [open an issue](https://github.com/kyannon/gba-ds/issues) with the device, its system, the version, and the log (see [[Troubleshooting]]).

## Dual-screen handhelds

| Device | System | Status | Last tested | What GBA DS does for it |
|---|---|---|---|---|
| Anbernic RG DS Plus | BananaOS | Tested on every build | v1.9.6 | The setup GBA DS is tested on. Each panel driven directly, at full speed. Ships the controls BananaOS lacks, uses BananaOS's own GBA saves (`.srm`), lists games on the second SD card, and can take over BananaOS's GBA list. Rumble uses the built-in motor. See [[Install on BananaOS]]. |
| Anbernic RG DS Plus | Android (GammaOS) | Tested now and then | v1.7.1 | The game on the top screen and the menus on the bottom touchscreen. Reads the face buttons by position although GammaOS reports them by their printed labels. Starts from GammaOS's own launcher with the template on [[Launching from Android frontends]]. Needs GammaOS's Dual-Stack Display switched on for GBA DS, or the second screen shows GammaOS's Control Center. Short spells of slowdown can still happen when GammaOS runs low on memory. |
| Anbernic RG DS Plus | ROCKNIX, ROCKNIXDS | Tested now and then | v1.9.4-dev (a player, ROCKNIX on KWin) | The system GBA DS was first made for. Since ROCKNIX's December 2026 change to KWin, ROCKNIX keeps both panels on and GBA DS puts its second-screen window on the bottom one; on older ROCKNIX it turns on the bottom panel, places the two screens, and maps the touchscreen to both, then puts it all back on exit. Performance can hold the processor at full speed while you play. If you play on ROCKNIX, reports on current versions are welcome. |
| Anbernic RG DS Plus | Stock Linux OS (experimental) | Confirmed by a player | v1.6.4 | Turns the touchscreen on while playing, gives the volume buttons GBA DS's own volume, and ships the controls for this system (the left stick's directions fixed in v1.6.4). Sound is silent on some runs, cause unknown. See [[Install on Stock Linux OS]]. |
| Anbernic RG DS | ROCKNIX, ROCKNIXDS | Confirmed by a player | v1.5.3 | The same screen and touch setup as the RG DS Plus (on KWin too, not yet tried). Buttons keep working when the window doesn't have focus. Menus are laid out for its 640x480 screens. The LCD grid shader looks uneven at Fit to screen there: a 640x480 screen can't show it evenly. |
| Anbernic RG DS | Android (stock, GammaOS Nano) | Known problems ([#70](https://github.com/kyannon/gba-ds/issues/70)) | | Pressing the sticks in works as L3 and R3. On GammaOS Nano the second screen can stay on GammaOS's Control Center. |
| AYN Thor | Android | Confirmed by a player | v1.6.1.1 | The larger screen goes on top, so the game and Pokémon Pinball's table are the right way up. The pad's Back key opens GBA DS's menus while Select stays Select. The second screen goes dark when you leave the app. Logo background: Black suits its OLED screens. |
| AYN Thor | Armada OS (experimental) | Confirmed by a player | v1.6.4 | In Game Mode, the second screen goes on the bottom panel, with its touchscreen, though Game Mode shows only the top one. See [[Install on Armada OS]]. |
| Retroid Pocket Duo Lite | Android (GammaOS Lite 1.5.2) | Tested now and then | v1.9.6 and v2.0 dev builds | The second screen is drawn at the bottom screen's own size and shape (4:3 under a 16:9 top screen). Built to run on its older processor. Needs GammaOS's Dual-Stack Display switched on for GBA DS: see [[Install on GammaOS]]. |
| Retroid Pocket Duo | Android | Should work | | As the Duo Lite: the same screens' resolutions. |
| AYANEO Pocket DS, Anbernic RG DDS | Android | Should work | | GBA DS knows their screens' sizes, so Screen shapes can match the picture's real size on both. Nothing else is specific to them yet. |
| New Nintendo 3DS, New 2DS XL | Custom firmware (Homebrew Launcher, or `.cia`) | Confirmed by a player | 3DS 0.0.7-alpha | A version of its own, on the armGBA emulator, with its own version number. The game on the top screen, its map or logo on the bottom one. Without Game Boy games, rewind, or the pinball games' two-screen tables. See [[Install on Nintendo 3DS]]. |

## Phones, tablets, and one-screen devices

| Device | System | Status | Last tested | What GBA DS does for it |
|---|---|---|---|---|
| Phones and tablets (tried on a Lenovo Legion Y700 Gen 5) | Android | Confirmed by a player | v1.6.5 | One display can show both screens, side by side or stacked; the game list keeps both screens; Rotation holds the app upright or on its side; the FPS counter is sized for large screens. Every scaling filter runs at full speed on the Y700 Gen 5. |
| Microsoft Surface Duo and Duo 2 | Android | Should work | v1.5.3 | Spanned over both screens, the game and the menus go either side of the hinge, with nothing hidden under it. Turns with the device, both ways round, and opens spanned when set to span. |
| 8BitDo FlipPad | Android phones | Should work | | While the FlipPad is plugged in, both screens move up above it (the Controller over the screen setting: Automatic, On, or Off). |

## Second screens plugged into Android devices

| Device | System | Status | Last tested | What GBA DS does for it |
|---|---|---|---|---|
| A USB-C or HDMI display | Android | Should work | | GBA DS puts the second screen on a display plugged in over USB-C or HDMI first, then on one Android offers for presentations, and starts again on the new layout, where you were, when one is plugged in or out while you play. To choose another display, set `second_display` in `gba-ds.cfg` (see [[Settings file]]). On a device with two built-in screens (AYN Thor, Retroid Pocket Duo), a TV plugged in as well gets the second screen unless `second_display` says otherwise. |
| AYN Odin 2 with the Retroid Dual Screen Add-on | Android | Confirmed by a player | 1.7.1-dev test build | The second screen goes on the add-on and the game runs at full speed. The Odin 2 also lists a hidden built-in display, which GBA DS leaves alone. |
| CAT S22 Flip | Android (32-bit) | In progress ([#87](https://github.com/kyannon/gba-ds/issues/87)) | 1.6.6-dev test build | A player has it running at full speed with a test build. The keypad's keys are set already (A 3, B 1, X 2, Y 5, L 4, R 6, L2 7, R2 9, Select 8, Start 0), and Map Buttons can change them. The small cover display is left alone. The game list and menus use the whole screen. A game with something on its second screen gets both screens, one above the other; any other game gets the whole screen (choose Stretch in Game screen scale to fill it). |

## Graphics chips

The heavy scaling filters (MMPX, xBR, and OmniScale) are grayed out on the Mali-G52, the RG DS Plus's graphics chip, where they can't keep full speed. They have been run at full speed on the Adreno 840 (Snapdragon 8 Elite Gen 5, in a Lenovo Legion Y700 Gen 5). There they run without a warning; on other chips they're allowed, with a note that they haven't been tried there. See [Display settings](Display-settings#scaling-filter).
