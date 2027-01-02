Every setting in GBA DS is a line in a text file. You never need to touch it: [[Settings]] in the app does the same job. This page is for people who like to tinker, and for the few settings that aren't in the menus.

## Where it is

| On | File |
|---|---|
| Rocknix | `/storage/roms/ports/gba-ds/gba-ds.cfg` |
| BananaOS | `roms/ports/gba-ds/gba-ds.cfg` |
| Android | `GBA DS/gba-ds.cfg` (make it yourself) |
| New 3DS | `sdmc:/3ds/gba-ds/gba-ds.cfg` |

Each line is `name = value`. Lines that start with `#` are ignored. Colors are written like `1A1A1A`.

## Which file wins

GBA DS reads these in order, and later ones win:

1. `gba-ds.cfg`: yours to edit
2. `states/prefs.cfg`: what you've changed in the app, for all games
3. `states/library.cfg` and `states/hotkeys.cfg`: the game list's settings, your game folders, and your hotkeys
4. `states/<game>.cfg`: what you've changed for one game, named after its file
5. Options on the command line, like `--swap`

So if a line in `gba-ds.cfg` seems to do nothing, you've probably changed that setting in the app too. Delete its line from `prefs.cfg`.

## Settings that are also in the menus

A "yes" in the last column means you can set it for one game.

| In the menus | Name | Values | Usually | One game |
|---|---|---|---|---|
| Language | `language` | `auto`, `en`, `es`, `de`, `fr`, `it`, `pt`, `ja`, `ko`, `zh_CN`, `zh_TW` | `auto` |  |
| Games shown | `show_all` | `0`, `1` | `0` |  |
| Game names | `name_tags` | `0`, `1`, `file` | `0` |  |
| Always show all options | `show_all_options` | `0`, `1` | `0` |  |
| Save on quit | `save_on_quit` | `0`, `1` | `1` | yes |
| Auto-load | `auto_load` | `0`, `1` | `1` | yes |
| Custom logos | `custom_logos` | `pixelated`, `full`, `off` | `pixelated` | yes |
| Game screen scale | `scale` | `integer`, `fit`, `zoom`, `stretch`, `edges` | `integer` | yes |
| Second screen scale | `map_scale` | `same`, `integer`, `fit`, `zoom`, `stretch`, `edges` | `same` | yes |
| GB size | `gb_size` | `gba`, `native` | `gba` | yes |
| GB scale | `gb_scale` | `integer`, `fit`, `stretch` | `integer` | yes |
| GB palette | `gb_palette` | `own`, `dmg`, `pocket`, `light`, `gray`, `sgb` | `own` | yes |
| GB color correction | `gb_correction` | `same`, `off`, `gbc`, `gba` | `same` | yes |
| GB ghosting | `gb_ghosting` | `same`, `off`, `light`, `smart`, `strong` | `same` | yes |
| GB shader | `gb_shader` | `same`, `off`, `grid`, `scanlines`, `soft`, `dots` | `same` | yes |
| GB border | `gb_border` | `none`, `sgb` | `none` | yes |
| Dual-mode games | `gb_dual` | `colour`, `mono` | `colour` | yes |
| Shader | `shader` | `off`, `grid`, `scanlines`, `soft`, `subpixels-light`, `subpixels`, `subpixels-strong` | `off` | yes |
| Shader pattern strength | `lcd_strength` | `0` to `100` | `25` | yes |
| Color correction | `color_correction` | `0`, `1` | `0` | yes |
| LCD ghosting | `lcd_ghosting` | `0`, `1` | `0` | yes |
| Scaling filter | `smooth` | `0`, `1`, `scale2x`, `scale4x`, `hq2x`, `mmpx`, `xbr-lv2`, `xbr-lv3`, `omniscale` | `0` | yes |
| Screens used | `one_screen` | `0`, `1` | `0` |  |
| Gameplay screen | `swap` | `0`, `1` | `0` | yes |
| Screen shapes | `screen_match` | `keep`, `aspect`, `size` | `keep` | yes |
| Screen placement | `screen_placement` | `center`, `no_gap` | `center` | yes |
| Layout | `single_layout` | `off`, `auto`, `side`, `stacked` | `off` |  |
| Second screen size | `single_size` | `equal`, `medium`, `small` | `equal` |  |
| Controller over the screen | `pad_cover` | `auto`, `on`, `off` | `auto` |  |
| Bezel | `overlays` | `off`, `generated`, `custom` | `generated` | yes |
| Bezel on | `overlay_screens` | `both`, `top`, `bottom` | `both` | yes |
| Bezel logo | `bezel_logo` | `0`, `1` | `1` | yes |
| Show FPS | `show_fps` | `0`, `1` | `0` | yes |
| Menu look | `theme` | `dark`, `light` | `dark` |  |
| Menu color | `accent` | `purple`, `blue`, `teal`, `green`, `red`, `orange`, `pink` | `purple` |  |
| Match screen brightness | `brightness_match` | `0`, `1` | `1` | yes |
| Top screen brightness | `brightness_top` | `20` to `100` | `100` | yes |
| Bottom screen brightness | `brightness_bottom` | `20` to `100` | `100` | yes |
| Left stick as D-pad | `left_stick_dpad` | `0`, `1` | `1` | yes |
| What opens the menu | `pause_menu` | `tap`, `home` | `tap` | yes |
| SELECT + START opens the menu | `menu_combo` | `none`, `select+start` | `none` |  |
| A and B buttons | `ab_swap` | `0`, `1` | `0` | yes |
| Turbo speed | `turbo_rate` | `10`, `15`, `20` | `15` | yes |
| Rumble strength | `rumble_strength` | `0` to `100` | `50` | yes |
| Game Boy Player | `game_boy_player` | `0`, `1` | `0` | yes |
| Match display rate | `match_display` | `0`, `1` | `0` | yes |
| Frame buffer | `frame_buffer` | `0`, `1` | `0` | yes |
| Rewind | `rewind` | `0`, `1` | `1` | yes |
| Rewind length | `rewind_seconds` | `10`, `15`, `30`, `60`, `120`, `300` | `30` | yes |
| Fast forward | `fast_forward` | `0`, `1` (the speed is `ff_speed`: `2` to `5`, or `max`) | `1` | yes |
| Mute while fast forwarding | `ff_mute` | `0`, `1` | `1` | yes |
| Rewind and fast forward signs | `ff_rewind_signs` | `0`, `1` | `1` | yes |
| Sound delay | `audio_latency` | `32`, `64`, `96`, `128`, `192` | `64` | yes |
| Raise sound delay on dropouts | `audio_auto` | `0`, `1` | `1` |  |
| Performance | `performance` | `system`, `max` | `system` |  |
| Faster CPU | `cpu_boost` | `0`, `1` | `0` | yes |
| Second screen | `map` | `0`, `1` | `1` | yes |
| Logo background | `logo_background` | `grey`, `black` | `grey` | yes |
| Map refresh | `map_interval` | `30`, `60`, `90`, `180` | `60` | yes |
| Turn pages by hand | `toggle` | `0`, `1` | `0` | yes |
| Pages turn on their own | `auto_rotate` | `0`, `1` | `1` | yes |
| Turn button location | `toggle_button` | `left`, `center`, `right`, `off` | `left` | yes |
| Use both screens as one | `pinball_live` | `0`, `1` | `1` | yes |

On the New 3DS, `map_interval` starts at `180`, and `overlays` at `off`. On Android, `menu_combo` starts at `select+start`.

**Turning second screen pages** sets two at once. "Turn on their own" is `toggle = 0` and `auto_rotate = 1`. "Let me turn them" is `toggle = 1` and `auto_rotate = 0`.

**Buttons** are `button_right`, `button_bottom`, `button_top`, `button_left`, `button_l`, `button_r`, `button_dpad_up`, `button_dpad_down`, `button_dpad_left`, `button_dpad_right`, `button_start`, and `button_select`. Each can be `a`, `b`, `l`, `r`, `up`, `down`, `left`, `right`, `start`, `select`, `turbo_a`, `turbo_b`, or `none`. They can all be set for one game.

**Hotkeys** are `hotkey_quit`, `hotkey_close_game`, `hotkey_save_state`, `hotkey_load_state`, `hotkey_quick_menu`, `hotkey_swap_screens`, `hotkey_shader`, `hotkey_toggle`, `hotkey_rewind_toggle`, and `hotkey_fast_forward_toggle`. Each is a button's name or `none`.

## Settings that are only in the file, or have a page of their own

| Name | Usually | What it does |
|---|---|---|
| `rom_dir` | `/storage/roms/gba` (not used on Android) | Your GBA folders. Separate several with `:`. |
| `gba_dir` | empty | The GBA folder you chose in the app. It's used instead of `rom_dir`. |
| `scan_gb` | `0` | `1` lists your Game Boy games. |
| `gb_dir` | empty | Your Game Boy folder. Empty means the `gb` folder next to your GBA one, or none on Android. |
| `scan_gbc` | `0` | `1` lists your Game Boy Color games. |
| `gbc_dir` | empty | Your Game Boy Color folder. Empty means the `gbc` folder next to your GBA one, or none on Android. |
| `layout` | `auto` | How GBA DS uses your screens. `auto` works it out. `dual`: a window on each. `span-h` or `span-v`: one window over both, side by side or stacked. `single`: one screen. |
| `touch_screen` | `second` | Which screen is the touchscreen: `first` or `second`. |
| `pad_cover_mm` | `64` | How much of the screen a clip-on controller covers, in millimeters. |
| `screen_ppi` | (unset) | How many pixels per inch your screens have, top then bottom, like `367,419`. For **Match sizes and shapes**, if the size comes out wrong. |
| `top_screen` | `auto` | Which display is the top one: `auto`, `app` (the one GBA DS opens on), or `second`. Try it if your screens are the wrong way round. |
| `second_display` | `auto` | Android: which display gets the second screen, by number or part of its name. They're listed in `GBA DS/launch.log`. |
| `sway` | `1` | Older versions of Rocknix: asks for a window over both screens. |
| `touch_map` | `window` | Try `screen` if your taps land in the wrong place. |
| `touch_device` | empty | Linux: reads the touchscreen straight from its device file. GBA DS sets this itself where it's needed. |
| `touch_rotate` | `-1` | Turns what `touch_device` reads: `0`, `90`, `180`, or `270`. `-1` works it out. |
| `vsync` | `0` | Waits for the screen before showing each frame. Off is smoother on most devices. |
| `border_color` | `000000` | **Second screen background**, as a hex color. |
| `bezel_inner` | `1A1A1A` | **Inner bezel color**, as a hex color. |
| `bezel_outer` | `102060` | **Outer bezel color**, as a hex color. |
| `logo_folder` | empty | **Scraped logos folder**. |
| `quick_bar_pinned` | `0` | Keeps the quick bar up, like its pin. |
| `gba_bios` | `0` | **GBA BIOS**: `1` uses your own. |
| `show_rom_path` | `0` | **Show ROM path**: `0` is off, and `1` to `4` are text sizes. |
| `update_check` | `1` | Looks for a new version once a day, and for [patches to download](Patches#download-a-patch). |
| `library_view` | `list` | `list`, `grid` (two columns), or `grid3` (three). |
| `library_sort` | `alpha` | `alpha` (A to Z) or `recent`. |
| `hotkey` | `home` | The hotkey button: `home`, `select`, `start`, `l3`, or `r3`. |
| `home_button` | `-1` | If HOME does nothing, the number of the button that should. A [detailed log](Troubleshooting#for-a-detailed-log) shows it as "raw joystick … button". |
| `rewind_button` | `l2` | The button you hold to rewind. |
| `fast_forward_button` | `r2` | The button you hold to fast forward. |
| `ff_speed` | `3` | How fast fast forward goes: a number, or `max`. |
| `save_dir` | empty | A folder for in-game saves. Empty keeps them next to your games. |
| `save_ext` | `sav` | `sav`, or `srm` to share saves with RetroArch. |
| `save_from` | empty | A folder with older saves to bring over. |
| `data_dir` | empty | A folder for all of GBA DS's own files. Put this one in `data-folder.cfg` instead: see [Rocknix](Install-on-ROCKNIX#under-the-hood). |
| `state_dir` | empty | A folder for save states and settings. |
| `state_folder` | `gbads` | **Save states**: `gbads`, or `retroarch` to share them. |
| `retroarch_state_dir` | empty | **RetroArch's State Folder**. |
| `retroarch_cfg` | empty | Where RetroArch's settings file is, if GBA DS can't find it. |
| `screenshot_dir` | `/storage/roms/screenshots` | A folder for screenshots. |
| `cheat_dir` | RetroArch's cheat folders | RetroArch's cheat folders. Separate several with `:`. |
| `asset_dir` | empty | The folder that holds `logos`, `overlays`, and `patches`. |
| `patch_dir` | empty | A folder for patches. |
| `es_config_dir` | `/storage/.config/emulationstation` | Rocknix: where EmulationStation keeps its settings. |
| `retroachievements` | `auto` | `1` is on and `0` is off. `auto` follows your system. |
| `ra_username`, `ra_password` | empty | Your RetroAchievements account. After you've signed in once, GBA DS uses a token, so you can delete the password. |
| `ra_host` | empty | Sends achievements through another server, such as a proxy on your device. |
| `keep_sound` | `1` | Keeps the game and its sound going if the system holds up the screen for a moment. |
| `watch_system` | `1` | Rocknix: adds system messages to the log, to help track down stutters. |
| `pause_services` | `1` | Rocknix: stops add-ons that are known to get in the way while GBA DS runs. |
| `pin_cores` | `0` | Android: gives the game a processor core of its own. For testing. |
