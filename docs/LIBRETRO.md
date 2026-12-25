# The second-screen module in a libretro core

GBA DS's second screen (the game's map, a HUD, the logo, the two-screen views)
comes from a module that builds without SDL, so a libretro core can run it as the
app does (discussion #75). This page is for whoever works on that core,
`src/libretro.c` ([Building the core](#building-the-core)), or writes another:
what to compile, what to call and when, what comes out, and what's left to the
core. `tools/second_driver.c` (about 300 lines) makes every call a core makes,
in order, with no libretro glue: read it beside this page.

The first version's scope, as settled in the discussion: ROM loading, audio,
battery saves, states, the map capture, the logo and the HUD split. The Pinball
two-screen view, the contextual toggle and anything like GBA DS's quick bar can
come later; the module already does the first two, so they cost the core little
(a setting, a button).

## Building

Compile, with the same flags:

- **The module:** the Makefile's `MODULE_SRC`: `src/workers.c`, `twins.c`,
  `toggle.c`, `second.c`, `hud.c`, `rgba.c`.
- **The core it runs on:** `CORE_SRC`: `src/emu.c`, `patch.c`, `mapcap.c`,
  `profiles.c`, `logo_masks.c`, `climb.c`; and `src/logo.c`.
- **Libraries:** the vendored zstd decoder `third_party/rzstd/src/*.c` (RetroArch's
  compressed states), `libmgba.a` built with `scripts/mgba-options.sh` (its
  `MGBA_OPTS` at `MGBA_COMMIT`), its zlib, `-lpthread -lm`.
- **Flags:** `-std=gnu11`, mGBA's own defines (the Makefile reads them from
  mGBA's build, `CMakeFiles/mgba.dir/flags.make`'s `C_DEFINES`: `-DM_CORE_GBA
  -DM_CORE_GB -DUSE_ZLIB -DUSE_PTHREADS ...`), `-DGBADS_VERSION='"x.y.z"'`
  (logo.c tries again a logo an older version couldn't find), `-DGBADS_LIBRETRO`
  (on Android it leaves out the app's glue: `android.h`, which needs SDL, and
  `android_pin_worker_thread`), the include paths `deps/mgba/include`, mGBA's
  build `include`, `third_party/rzstd/include`, and `-fPIC` for a shared
  library.

`make module-check` builds the same files (plus `tools/module_check.c`) with the
app's flags, so without `-DGBADS_LIBRETRO` (which changes only the Android
build) and `-fPIC`, and links them with the app's mGBA build and no SDL; CI runs
it on every push. None of the app's files (`game.c`, `ui.c`, `config.c`,
`paths.c`, `cheats.c`...) are needed. `src/stb_image.h` (in the repo) decodes
the logo's PNG, as the driver does.

## Building the core

`scripts/build-libretro.sh` builds `src/libretro.c` with an mGBA of its own,
built position-independent (the app's mGBA builds stay as they are), except on
Android, where it uses the APK's (`deps/mgba/build-android-arm64-v8a`, with
`scripts/build-android.sh`'s flags):

```sh
scripts/build-libretro.sh host      # build/host/gba_ds_libretro.so, and build/host/libretro-host
scripts/build-libretro.sh aarch64   # build/aarch64-linux-gnu/gba_ds_libretro.so (ROCKNIX)
scripts/build-libretro.sh android   # build/android-arm64-v8a/gba_ds_libretro_android.so
```

It needs git, cmake and make, and for `host` gcc and libpng-dev (for the test
host); for `aarch64` the toolchain `scripts/build-rocknix.sh` fetches into
`deps/aarch64-linux-gnu` (or `AARCH64_TOOLCHAIN_BIN`); for `android` an NDK
(`ANDROID_NDK_HOME`, as `scripts/build-android.sh`). The arm64 cores run on any
ARMv8.0 chip, tuned for the RG DS's Cortex-A55, and are stripped (the host core
keeps its debug information). RetroArch for Android names its
cores `*_libretro_android.so`.

The script builds that mGBA (`deps/mgba/build-host-pic`, `build-aarch64-pic`;
the NDK's code is position-independent already) and runs `make core`: the files
above and `src/libretro.c`, with the flags above, in one shared library that
exports only `retro_*` (`src/libretro.T`). Once the host's PIC build is there,
`make core` alone builds it again. The libretro header is RetroArch master's
(`third_party/libretro/`, its commit in `VERSION` there): the views and the
execution phase are in no release yet.

The core's options are Second Screen (`map`), Map Refresh (`mapInterval`),
Screens (`swap`), Separate Screens (off: no views, the packed frame only; see
below), Use BIOS File (the system folder's `gba_bios.bin`), Solar
Sensor Level and Background Captures (off: `emu_set_sync_work(true)`); the
two-screen views and the toggle stay off (`tallLive` 0, `toggle` 0). The
module's folder (`stateDir`: the extracted logos, in its `logos/`) is the save
folder's `gba-ds`, else the system folder's.

`build/host/libretro-host` (`tools/libretro_host.c`; `make host`, and `make
tools` once the PIC build is there) is a headless libretro frontend for testing
a core. It loads one as RetroArch does and plays an app trace (see
[Checking a core against the app](#checking-a-core-against-the-app)) or an input
script through it the ways RetroArch would (`--mode serialize`, `runahead=N`,
`preemptive=N`, `netplay=N`, `second=N` for the second instance, `rewind=K`;
`--views off`, `--no-phase`, `--no-context`, `--no-swfb` for an older
frontend), and checks the frame the core sends against the pictures it traced,
the views, the sound and the state size; `--compare DIR` checks a run against
another's. Its first comment lists every option.

`make core-check` (CI runs it after `make module-check`) checks that the core
exports only `retro_*`, then has the host play `tests/libretro/gb-test-rom.txt`
on `tools/make_gb_test_rom.py`'s Game Boy ROMs, which need no fixtures: plain;
serialize, run-ahead and netplay, each compared with plain; preemptive frames;
the second instance, also dropped and made again every 89 frames; rewind; no
views and no lent frame buffer; the `.gbc` ROM; and the clock ROM, whose
cartridge clock (`--rtc`) must reach the game and come back. The runs' folders
are in `build/host/core-check/`.

Releases carry the core for each platform (from v1.7.1): `scripts/package-libretro.sh
linux-aarch64|linux-x86_64` builds and zips it, `android-arm64 SO` zips the Android
workflow's build (that workflow builds it after the APK and attaches the zip as its own
artifact), each as `dist/gba_ds_libretro-vVERSION-PLATFORM.zip` with
`dist/libretro/README.txt` (and, for ROCKNIX, `dist/libretro/add-gba-ds-core.sh`, which
adds `gba_ds` to EmulationStation's GBA RetroArch cores). Players' guide:
`wiki/RetroArch-core.md`.

## The libretro buildbot

libretro's buildbot builds a core from a mirror of its repository on
git.libretro.com, running the repository's `.gitlab-ci.yml`: each job extends a
template from `libretro-infrastructure/ci-templates`, which sets the compiler
and runs `make -f Makefile.libretro` with the platform, in libretro's own build
images. `Makefile.libretro` builds what `scripts/build-libretro.sh` does, the
same way on every platform: it clones mGBA at `MGBA_COMMIT` into `deps/mgba`
(unless it's there), applies the speed patches (`mgba_patch`), builds it
position-independent with cmake and `MGBA_OPTS` for the platform
(`deps/mgba/build-libretro-PLATFORM`), and runs `make core` with it; the core
lands in the top folder, named as RetroArch expects:

```sh
make -f Makefile.libretro                                            # gba_ds_libretro.so (Linux: CC's architecture)
make -f Makefile.libretro platform=win64 CC=x86_64-w64-mingw32-gcc   # gba_ds_libretro.dll (Debian, Ubuntu: -gcc-posix)
make -f Makefile.libretro platform=osx arch=arm CC=clang             # gba_ds_libretro.dylib (arm64)
make -f Makefile.libretro platform=android-arm64 NDK_ROOT=...        # gba_ds_libretro_android.so
```

It needs git (and the network, for the clone), cmake (3.13 or later; 4.x is
told `CMAKE_POLICY_VERSION_MINIMUM=3.5` for mGBA's bundled zlib), make and bash.
The jobs, and what each platform needs:

| Job | Template's image | Notes |
|---|---|---|
| Linux x86_64 | Ubuntu 16.04, gcc 9 | the core needs glibc 2.17 |
| Linux aarch64 | Ubuntu 24.04 | |
| Windows x86_64 | MXE, `x86_64-w64-mingw32.static-gcc` | MXE's cmake wrapper; mGBA's CMakeLists asks Windows for libepoxy (its GL frontends), so `Makefile.libretro` lets the library build without it (`GBADS_LIBRARY`); exports from `RETRO_API`'s `dllexport`; ws2_32, shlwapi, shell32, ole32, uuid |
| macOS arm64 | a Mac runner, clang | macOS 10.15 or later (`APPLE_MIN`); exports `_retro_*`; CoreFoundation (mGBA's `config.c`), and the system's zlib, which mGBA's cmake finds there instead of building its own |
| Android arm64-v8a | NDK r29 | API level 24 (`API_LEVEL`): mGBA's minizip needs `fopen64` |

On Windows and macOS the background threads (map captures, logo extraction)
keep the system's default priority: lowering a thread's own is Linux's
(`setpriority` on its thread id). Windows has no `fsync`, so the app's
battery-save flush on its own thread (emu.c) isn't built there; the core keeps
the save in memory (`RETRO_MEMORY_SAVE_RAM`) and doesn't use it.

`.github/workflows/libretro-buildbot.yml` runs the same builds on GitHub's
runners (Linux x86_64 and arm64, Windows with Ubuntu's MinGW-w64, macOS arm64,
Android with the runner's NDK) whenever the core's files change, so a change that
breaks a platform shows there before the buildbot fails. The core's information
file, which RetroArch's core list reads, goes to libretro-super's `dist/info/`
as `gba_ds_libretro.info`, in a pull request of its own there.

## The calls

Everything the module keeps is in two structs, `SecondState sec` (second.h) and
`HudState hud` (hud.h); a core holds one game at a time, as the app does. The
calls are second.h's first section. On the thread that makes them, in this order:

**Loading a game** (`retro_load_game`):

1. The values emu.c reads (see [Settings](#settings)): `emu_bios_path`,
   `emu_solar_level`; `emu_set_sync_work()` if wanted (see [Threads](#threads)).
2. `profile_set_rom(NULL, 0)`, `emu_open(&emu, path, NULL, true)` (the game's
   own copy: `true` gives it sound; the save is given next), then
   `profile_set_rom(emu.gameCode, emu.romCrc)` (a known colour patch's colours).
   A patch file beside the ROM (`.ips`, `.ups`, `.bps`, named as RetroArch names
   them) is applied by `emu_open` to every copy of the game. RetroArch extracts
   a `.zip` or `.7z` to a temporary file first, so only a patch beside a bare
   ROM is found.
3. The battery save: `emu_save_memory(&emu, buf, 128 KB)` (see
   [Battery saves](#battery-saves)).
4. What the module reads, set once per game: `sec.emu = &emu`, `sec.cfg =
   &cfg`, `sec.debug`, `sec.romPath = path` (the module opens its own copies of
   the game from that path, so the core needs `need_fullpath`), `sec.hooks` and
   `hud.hooks` (see [The pictures](#the-pictures)).
5. `second_game_start()`; `second_open(path, emu.gameCode, 2)` (2: two screens,
   which the two-screen views need; `emu.gameCode` is as `emu_open` set it, empty
   for a game with no code unless a profile knows it by its CRC); then
   `second_idle_picture()` for the logo (below).

**Each frame** (`retro_run`), in the app's order:

1. The first frame only: `second_loop_start()` (the map refresh set up for this
   game). It comes after a state the frontend loads at the start (see "Loading
   a state"), as the app calls it after loading its own.
2. `second_frame_start()` (puts back a loaded state's second screen, below).
3. The logo check, while the game has no logo: if `logo_generation()` has
   changed since it was last read (read before asking for the logo) and
   the logo now loads, do as "The logo changed" says below.
4. A player's state load since the last frame: its module calls (see "Loading
   a state").
5. `second_run_frame(keys)` instead of `emu_frame`: the game's frame, with the
   Pinball and climb copies run around it. `keys` is the GBA's key bits (mGBA's
   `GBAKey`: A 0, B 1, Select 2, Start 3, Right 4, Left 5, Up 6, Down 7, R 8, L 9).
6. `++sec.frame` (the frame count is the core's: the app counts once a frame,
   after the game's frame).
7. A compilation (Game Boy Wars Advance 1+2): every 15 frames, if
   `profile_find(emu.gameCode)` has `pick`, `pick(&emu)` names the game running
   in it (NULL: the compilation's own code); when that differs from
   `sec.subCode`, `second_switch(path, code, 2)` and the idle picture again.
   A pending state block for the destination is put back on the next frame.
8. `second_step(2)`: captures picked up, the refresh, the HUD, the views.
9. `second_shown(&dim)` says which picture the second screen shows now; draw
   both screens (see [The pictures](#the-pictures)), then the sound (see
   [Audio](#audio)).

**Loading a state** (`retro_unserialize`, a normal load): `emu_state_load_mem`
at once; the module's calls are `second_jump()` (the copies start again from the
new moment), then `second_state_loaded(block, n)` (GBA DS's own block from the
state, or NULL: it takes the malloc'd block over and puts it back at the next
`second_frame_start()`). A `second_jump()` with no `second_state_loaded()` after
it before the next `second_step()` is taken as the app's own rewind; a frontend's
rewind goes through `retro_unserialize`, so it counts as a load. When they come
depends on the load:

- Before the first `retro_run` (a state the frontend loads at the start): at
  once, with no `second_new_subject()`: the app's startup state isn't a new
  subject.
- After it (the player's load): in the next `retro_run`, at step 4 above, where
  the app's quick load makes them, then `second_new_subject()` (the map captured
  again as soon as it can be).

Until the next `second_frame_start()` puts the block back, a `retro_serialize`
(RetroArch's run-ahead and rewind serialize after every frame) saves the loaded
block as it is, not what the second screen shows: for a player's load, a copy
of the block the core holds until step 4; once `second_state_loaded` has it,
`second_state_save` gives it. A later load before then replaces the waiting
one, whose block is freed: a second `retro_unserialize` before the next
`retro_run` replaces the core's, a second `second_state_loaded` before
`second_frame_start()` (two loads at the start) the module's.

See [States](#states) for the bytes, and for run-ahead's loads.

**Saving a state** (`retro_serialize`): `second_state_save(&n)` gives the block
(malloc'd; after a load, the loaded one until it is put back: above), kept
inside the state; see [States](#states).

**Reset** (`retro_reset`): `emu_reset(&emu)`, `second_jump()`,
`second_restarted()`.

**The logo changed** (it finished extracting, or the core switched it):
`second_logo_changed()`, then the idle picture again.

**The toggle's button** (with `toggle` on): `toggle_press()` when it's pressed.
It does nothing while the toggle is off or a turn is under way.

**Unloading** (`retro_unload_game`): `second_close()` (the capture, the copies,
the profiles' workers, the pictures, a loaded block not put back yet), then
`emu_close(&emu)`.

**Closing the core** (`retro_deinit`): `logo_shutdown()` (the logo's thread
stopped and joined; a later `retro_init` can ask again) and `profiles_shutdown()`
(the profiles' workers and their copies: `second_close()` already stops them,
and it can be called again at any time).

## The pictures

The module hands its pictures to the core through hooks, called during its calls
on the same thread; each fills a buffer the core keeps, and the core picks one
to show each frame from `second_shown()`. Every picture is 32-bit pixels in
mGBA's order, `XBGR8888` (bytes R, G, B, X), as the game's own picture
(`emu.fb`, 240 x 160) is. libretro's `RETRO_PIXEL_FORMAT_XRGB8888` has R and B
the other way round, so the core swaps them as it copies.

`sec.hooks` (`SecondHooks`):

- `present(px)`: the map picture, `sec.mapW` x `sec.mapH` (the capture's size;
  at most 240 x 160 in every profile today, smaller when a profile crops it).
- `presentGba(px)`: a picture of the game's own size, 240 x 160 (the screen copy
  of a logo-only game, the two-screen views' second half). It goes in the same
  buffer as `present`'s: `sec.mapW` x `sec.mapH` is 240 x 160 for those games.
- `logoLoad(&pic, &sub)`: the game's logo, as RGBA bytes (R, G, B, A; `pic.px`,
  `w`, `h`, `pitch`, and `own` for the core's own use), `*sub = 1`; false if
  there's none (yet). `logoFree(&pic)` releases it. The app's comes from its
  logos folder; a core's can be the one `logo.c` makes from the ROM:
  `logo_extract(path, emu.gameCode, png)` writes it as a PNG (it runs the game to
  its title screen, so keep the file, in the save or system folder), decoded with stb_image as
  the driver does. `logo_request(path, emu.gameCode, logo_mod_crc(emu.gameCode,
  emu.romCrc), png)` does the same on a thread of its own; `logo_generation()`
  changes when it's done (then `second_logo_changed()`). `logo_cache_path(dir,
  emu.gameCode, emu.romCrc, emu.fileCrc, png, n)` names the file as the app
  names its own, in `dir/logos/` (make that folder first): a known mod's has its
  own, and so does each ROM file of a game whose romhacks share its code.

`hud.hooks` (`HudHooks`):

- `presentHud(canvas)`: the HUD picture, 480 x 320 (`HUD_CW` x `HUD_CH`: two
  pixels to a GBA pixel), shown at the size of a 240 x 160 picture.
- `presentCombat(px)`: the fights' picture, `sec.mapW` x `sec.mapH`.
- `hasCombat()`: whether the core has a place for the fights' picture (true, if
  it keeps a buffer for it).
- `saveBmp(px, w, h, path)`: only with `sec.debug` on (a debug picture); may do
  nothing.

`second_fade_black(shown)`, handed what `second_shown` returned, says how much
black goes over that picture this frame (0 to 255): the logo, or a HUD's picture
held as the game left it, fading out and in with the game screen (GEN-30).
Compose it as `sec.blackLevel` (black at that alpha), over the picture only.
`second_fade_white(shown)` is the same with white (Densetsu no Stafy's logo).
`second_stripes()` is a wipe some games paint themselves (Cruis'n Velocity's):
over 0, black bars that many of the picture's 240 pixels wide, `STRIPE_ROWS`
rows high, from the left and the right by turns.

What `second_shown(&dim)` returns, and what to show:

| Returned | The second screen shows |
|---|---|
| `SHOWN_OFF` | Nothing: the `map` setting is off, or the game has no second screen. Black; a Game Boy game's, with `map` off too, the idle picture (plain grey, GB-3). |
| `SHOWN_COMBAT` | The fights' picture (`presentCombat`'s). |
| `SHOWN_HUD` | The HUD picture (`presentHud`'s). |
| `SHOWN_MAP` | The map picture (`present` / `presentGba`'s). |
| `SHOWN_LOGO` | The idle picture: the logo at half strength on grey (black with `logoBlack`). |

`dim` true: darken the whole screen, as the app does with black at alpha 120 of
255 over it (the last map kept while the game has none, A Link to the Past
indoors). A picture smaller than 240 x 160 is centred, on black.

The game screen is the game's picture (`emu_fb`), but while `hud.gameShown`
isn't NULL (set by the last `second_step`) it is that picture instead, 240 x 160:
a stage's arrival in WarioWare, Inc. moving across the seam (`hud.slide`).

The idle picture comes from `second_idle_picture(&px, &w, &h, &sub)` (malloc'd,
the core's to free), asked for after `second_open` and after each
`second_logo_changed`: `IDLE_PIC` gives it (240 x 160 with `sub` 1: the logo
drawn at half strength on grey, `0x303030`, or on black with `logoBlack`; a Game Boy game's plain grey, or black);
`IDLE_PIC_2X` the same at 480 x 320 with `sub` 2, for a game whose logo is drawn
smaller under its HUD (the profile's `hud.logoScale`, unless `hud.logoScaleHud` keeps that to the HUD), to be shown at 1 to 1 as
the HUD's picture is; `IDLE_NOPIC` a logo too big to draw on it; `IDLE_NONE` no
logo yet (grey).

## Settings

The module reads its settings from a `Config` (config.h), through the pointer
`sec.cfg` the core sets before `second_game_start()`. Of its fields the module
and the core files it runs on read only the ones below; the rest are the app's
(its menus, screens, buttons and folders). A core can start from a zeroed
`Config` and set these, as the reference driver does (config.c, which has
`config_defaults()`, builds without SDL too, but the module doesn't need it).
These are the candidates for core options. A field read "at open" takes effect
at the next `second_open()` (the next game, or the game started again); one
read "each frame" takes effect at once.

<!-- module-settings -->
| Field | gba-ds.cfg key | Default | Choices | Read | What it changes | As a core option |
|---|---|---|---|---|---|---|
| `map` | `map` | 1 (on) | 0 off, 1 on | at open and each frame | Off: no second screen at all. No captures start and `second_shown()` says `SHOWN_OFF`; the game plays like an ordinary GBA game. | Yes ("Second screen") |
| `logoBlack` | `logo_background` | 0 (`grey`) | 0 `grey`, 1 `black` | when the idle picture is made | What's behind the logo on the idle second screen (`SHOWN_LOGO`, `second_idle_picture`, a fight's picture, the pinball view's top): dark grey `0x303030`, or black for OLED screens. The logo stays at half strength. After changing it, call `second_logo_changed()` and make the idle picture again. | Yes ("Logo background") |
| `mapInterval` | `map_interval` | 60 | 30, 60, 90, 180 (frames: every 0.5, 1, 1.5, 3 s) | each frame | How often a captured screen is taken again. A profile's own shorter interval wins (Swordcraft Story); after failed captures it backs off up to 8 times longer. Shorter can make the sound crackle on a slow device. | Yes ("Map refresh") |
| `captureThrottle` | `capture_throttle` | 0 (off) | 0, or the most times `map_interval` | each frame | While the app's frames run over their time, periodic captures come further apart: `map_interval` times the lateness squared, up to this many times (the 3DS port's speed work). It reads `sec.lateness`, which the app keeps (1: on time; anything under 1, as when a frontend never sets it, counts as on time). | No: off unless set in gba-ds.cfg |
| `captureDuty` | `capture_duty` | 0 (off) | 0, or N | each frame | A periodic capture waits N times as long as the last one took, so one runs at most 1/N of the time (a room change still asks at once). The 3DS port's speed work. | No: off unless set in gba-ds.cfg |
| `swap` | `swap` | 0 | 0 game on top, 1 game below | each frame | In the two-screen pinball view, which half of the table goes on the second screen. Where the screens go is the core's own layout; this only has to agree with it. | Yes, as the core's screen order ("Screens") |
| `tallLive` | `pinball_live` | 1 (on) | 0 off, 1 on | at open | The live two-screen views: Pokémon Pinball's and Sonic Pinball Party's table over both screens, DK: King of Swing's level above the game. Off: those games play on one screen with the logo on the other (for slower devices: the views run extra copies of the game). While a view is up (twins.h's `tallLive`, not this field), the game's half shows `tallTop` (`swap` 0) or `tallBot` (`swap` 1), not `emu.fb`: the module sends only the other half (`presentGba`), so a core shows the views only by drawing those. | Yes ("Pinball two-screen view"), applied at the next game start; 0 in a core that draws only `emu.fb` in the game's half |
| `gbSize` | `gb_size` | `gba` | `gba` the GBA's frame, `native` the Game Boy's screen | at open | A Game Boy game's other screen from a copy (GB-18, profile `gbTwin`) runs only with `gba`: both screens then show the GBA frame. With `native` (or the Super Game Boy border) the game plays on one screen. | No: leave it at `gba` (a core draws the GBA frame) |
| `cpuBoost` | `cpu_boost` | 0 (off) | 0 off, 1 on | at open, and again when `second_cpu_speed_apply()` is called | A faster CPU for the games whose profile has one (`cpuSpeed`: Grand Theft Auto Advance, 150%), so a game that ran slowly on a GBA runs as written. Needs mGBA with `third_party/mgba-patches/cpu-speed.patch`; without it nothing changes. After changing it while a game runs, call `second_cpu_speed_apply()`. | Yes ("Faster CPU", per game, greyed out in other games), at once |
| `toggle` | `toggle` | 0 (off) | 0 off, 1 on | each frame | The contextual toggle: the player turns the second screen's pages or view by hand. The core calls `toggle_press()` for its button (the app's is HOME + A, or a button on the screen). | Yes ("Contextual toggle"), with a button for `toggle_press()` |
| `autoRotate` | `auto_rotate` | 1 (on) | 0 off, 1 on | each frame | With the toggle on: timed pages keep turning by themselves. Off: a page stays until the player presses. | Yes ("Auto-rotate"), only meaningful with the toggle on |
| `stateDir` | `state_dir` | the data folder's `states/` | a folder | when debugging | Only with `sec.debug` on: where the HUD backdrop is written as `hud-backdrop.bmp`. | No: point it at any folder the core may write to (its save folder) |
<!-- /module-settings -->

Three values outside `Config` are read by emu.c when it opens a copy of the game: the
first two for every copy (the game, the hidden copy that captures, the logo's and the
two-screen views' copies), `emu_gbp` for the game's own copy only. The core sets them
before `emu_open()`:

<!-- module-globals -->
| Variable | gba-ds.cfg key | Default | Choices | What it changes | As a core option |
|---|---|---|---|---|---|
| `emu_bios_path` | `gba_bios` (on: the data folder's `bios/gba_bios.bin`) | empty: mGBA's built-in BIOS | a GBA BIOS file's path, or empty | The player's own BIOS, for save states made with one (RetroArch's mGBA core with a BIOS file). | Yes: the frontend's system folder's `gba_bios.bin`, as mGBA's libretro core offers it |
| `emu_solar_level` | `solar_level` | 6 | 0 (dark) to 10 (full sun) | The sun sensor's reading in Boktai, for every copy alike. | Yes, or the frontend's sensor interface feeding it |
| `emuRenderWorkers` | `render_workers` | 1 (2 on the 3DS) | 1, 2 | The 3DS port (armGBA, `3ds/emu/emu_armgba.c`): how many threads draw the game opened next. libmgba leaves it be. | No: the 3DS port's own |
| `emuHiddenCopy` | none | off | on, off | The 3DS port: the game opened next will have a hidden copy, so its recompiler leaves the heap more room. Set by the app before `emu_open()`. | No: the 3DS port's own |
| `emuLiveRoom` | none | 0 | bytes | The 3DS port: the heap the game's live picture wants (`MapProfile.liveRoom`), left by its recompiler too. Set with `emuHiddenCopy`. | No: the 3DS port's own |
| `emu_gbp` | `game_boy_player` | false | false, true | The game being played (only the copy opened with sound) runs as on a Game Boy Player, found by the game at its boot: Mario & Luigi, Pokémon Pinball: Ruby & Sapphire and Super Mario Advance 4 then rumble through it (`emu_rumble_level`), and Mario & Luigi and Super Mario Advance 4 take their darker Game Boy Player colours. Read by `emu_open` and `emu_reset` (issue #85). | Yes ("Game Boy Player"), applied at the next reset |
<!-- /module-globals -->

Not settings, but the core gives them too: the number of screens it shows
(`second_open()` and `second_step()`'s `screens`: the two-screen views need 2),
`sec.debug` (the app's `GBADS_DEBUG=1`: log lines on stderr) and
`emu_set_sync_work()` (whether captures and logo extraction run on threads of
their own or inline). The patches a player has switched on go to
`emu_patch_plan()` before `emu_open()`.

`tools/module_settings.py` checks these two tables against the code (CI runs it
with `make module-check`): a module or core file that starts reading another
`Config` field, or another `extern` in emu.h, fails it until the field is listed
here.

## Threads

By default the module and the core it runs on use threads of their own:

- each map capture, on a hidden copy of the game (`mapcap.c`);
- logo extraction (`logo.c`, when asked with `logo_request`);
- three profiles' own workers (`profiles.c`: Mega Man Battle Network's map,
  Baldur's Gate's, Mario Pinball Land's counters);
- the climb copy (`climb.c`, DK: King of Swing);
- the Pinball copies' workers (`workers.c`), waited for every frame;
- the battery save's writer, with a save file (`emu.c`; none with
  `emu_save_memory`).

`emu_set_sync_work(true)` runs the first four on the caller's thread instead:
every capture, extraction and worker runs inside the call that starts it, and
the climb copy's pictures are waited for. Runs are then exact and repeatable
(the same pictures at the same frames: the regression tests run so), at the cost
of frames that take longer when a capture runs (a capture runs many of the
game's frames on its hidden copy at once). Off, captures come in a few frames later, as in the app.
A core for slow devices leaves it off; a frontend that wants no threads, or a
test, sets it on. The Pinball copies' workers and the save writer run either way.

## Frame layout and `SET_VIDEO_VIEWS`

A suggested layout: one frame of 480 x 640, two pixels to a GBA pixel, the two
screens stacked (as the app's default puts them), each half 480 x 320:

- the game in one half (240 x 160 at two pixels to one; `tallTop` or `tallBot`
  in a two-screen view, see `tallLive` in [Settings](#settings)), the second
  screen in the other: the HUD picture as it is (it's already 480 x 320), every
  other picture at two pixels to one, centred, the rest black;
- `swap` 0: the game in the top half; 1: in the bottom half.

`retro_get_system_av_info`: base and max 480 x 640, aspect 0.75, 59.7275 frames a
second (16777216 / 280896, a Game Boy game's too), the sample rate from
`emu_audio_rate(&emu)`.

With views (RetroArch's `RETRO_ENVIRONMENT_SET_VIDEO_VIEWS`, in libretro.h): ask
`RETRO_ENVIRONMENT_GET_VIDEO_VIEWS_STATUS` each `retro_run`, and while it has
`RETRO_VIDEO_VIEWS_STATUS_PRESENTS`, send two views before the frame, every
frame (the header asks for that: it covers state loads and run-ahead):

| View | x, y | width x height | screen | eye | aspect_ratio |
|---|---|---|---|---|---|
| top half | 0, 0 | 480 x 320 | 0 | `RETRO_VIDEO_VIEW_EYE_NONE` | 0 (1.5) |
| bottom half | 0, 320 | 480 x 320 | 1 | `RETRO_VIDEO_VIEW_EYE_NONE` | 0 (1.5) |

Screen 0 is the frontend's primary screen, so it's the top half, the game's by
default; `swap` moves the game to screen 1 the same way it moves it in the
packed frame, and a frontend without views shows the packed frame as it is.
Without `PRESENTS`, or with the Separate Screens option off, send a map with no
views once, to clear it. (The option is there for a frontend whose views don't
work: RetroArch 1.22.2 on ROCKNIX nightly, Dec 1, 2026, started from its own
menu, was closed by sway with an xdg_surface protocol error as it put the views
up on the RG DS Plus; see Open questions.) Touch isn't
needed: GBA games aren't played by touch, and the toggle is a button.

## What's left to `libretro.c`

### Environment and options

`RETRO_ENVIRONMENT_SET_PIXEL_FORMAT` (`XRGB8888`); `need_fullpath = true` in
`retro_get_system_info` (the module opens the game by its path; extensions
`gba|gb|gbc|sgb|dmg|cgb|zip|7z`, as `emu_open` takes); `GET_SAVE_DIRECTORY` /
`GET_SYSTEM_DIRECTORY` (the logo's PNG, the BIOS); input descriptors; the core
options from [Settings](#settings) (`SET_CORE_OPTIONS_V2`, read with
`GET_VARIABLE` / `GET_VARIABLE_UPDATE`); the views above; optionally
`SET_MEMORY_MAPS` for achievements (mGBA's libretro core has them, and
`emu_memory()` gives the regions).

### Input

The RetroPad's A, B, Select, Start, the d-pad, L and R to the GBA's key bits
above (the GBA's A is the RetroPad's A, as in mGBA's libretro core). The toggle:
a free RetroPad button (X, say) calling `toggle_press()` on its press, while the
`toggle` option is on; the app's HOME + A has no RetroPad equivalent.

### Audio

After each frame, `emu_audio_read(&emu, buf, frames)` until it returns 0 (16-bit
stereo, interleaved; it returns frames read) and hand each piece to
`audio_batch_cb`. Only the game's own copy (opened with `true`) has sound; the
hidden copies are silent.

### Battery saves

As mGBA's libretro core: keep a 128 KB buffer (`GBA_SIZE_FLASH1M`) set to 0xFF;
`retro_get_memory_data(RETRO_MEMORY_SAVE_RAM)` returns it and
`retro_get_memory_size` returns `emu_save_memory_size(&emu)` (128 KB until the
game's save type is known, then its size; a Game Boy game's cartridge RAM). The
frontend fills the buffer after `retro_load_game`, so give it to the game with
`emu_save_memory(&emu, buf, size)` before its first frame (mGBA's core does it
at the first `retro_run`, for the same reason); the game then reads and writes
it in place, and the frontend saves it as its `.srm`. A Game Boy cartridge's
clock (MBC3's) is right after the save, as mGBA keeps it:
`retro_get_memory_data(RETRO_MEMORY_RTC)` returns the buffer there and
`retro_get_memory_size` `emu_save_clock_size(&emu)` (0 for other games), and
the frontend fills it with the save and saves it as its `.rtc`. The files are
mGBA's core's, so they're shared with it. The hidden copies never get a save (they
start from the game's state). (`emu_open` with a path instead keeps the save in
a file the core manages, as the app does.)

### States

The bytes are a GBA DS state file's, in memory: mGBA's own format (as
RetroArch's mGBA core writes, so states go both ways between the two cores),
with GBA DS's block (the second screen as it was: the map's pictures, the screen
copy, the HUD's held pieces, the HUD picture of a pause) inside it as mGBA's
extra data, which other emulators skip.

- `retro_serialize_size`: one size for the whole game,
  `emu_state_max_size(&emu, second_state_max_size())` (the most a state can take
  with the largest block: the block holds the map's pictures, up to 16 frames,
  and the HUD picture of a pause, section `HUDP`, 153,608 bytes: `hud.statePic`,
  Nicktoons Racing; it is in every game's size, and older builds skip it).
  Run-ahead and netplay measure it once and pass that length to every later
  `retro_serialize` and `retro_unserialize`, so it must not change.
- `retro_serialize`: `second_state_save(&n)` (or a copy of a load's block the
  core still holds: "Loading a state" above) then `emu_state_save_mem(&emu,
  block, n, &size)`, copied in with zeros after it to the end; false if it
  doesn't fit.
- `retro_unserialize`: `block = emu_state_mem_get_extra(&emu, data, size, &n)`,
  `emu_state_load_mem(&emu, data, size)` (both ignore the zeros after a state's
  bytes), then the calls under "Loading a state" above.

Not `emu_state_save` / `emu_state_load`: those are the raw states the module
uses for its own copies, and an older mGBA's state doesn't go through them byte
for byte (step 28 of the extraction log).

`RETRO_ENVIRONMENT_GET_SAVESTATE_CONTEXT` says why the frontend asks:
`RETRO_SAVESTATE_CONTEXT_NORMAL` is the player's state, which needs all of the
above. The other contexts' states (run-ahead's, `ROLLBACK_NETPLAY`'s) are made
with `emu_state_save_mem_no_metadata` instead, as mGBA's libretro core makes all
of its states: without when the state was made and what made it, the same
moment gives the same bytes (netplay compares states' CRCs between players).
They are loaded with `emu_state_load_mem_through`, which writes the state's
battery save through where a player's load masks it: loaded every frame, the
save chip and the battery save follow the state.
Run-ahead's contexts are below.

### Run-ahead, netplay and rewind

RetroArch asks for states for more than the player's saves. Run-ahead saves one
every frame, runs frames ahead and loads it back; preemptive frames load an
older one and run the frames since again when the input changes; netplay saves
every frame and loads one to roll back; rewind saves every frame and loads one
for each frame rewound. A software core can't refuse them, and taken as the
player's loads they would start the copies again and ask for a capture every
frame: the map would never come. So the core asks `GET_SAVESTATE_CONTEXT` in
each `retro_serialize` and `retro_unserialize`, and `GET_EXECUTION_PHASE` in
each `retro_run`:

| | `retro_serialize` | `retro_unserialize` | `retro_run` |
|---|---|---|---|
| `NORMAL` (the player's states, rewind; or the frontend can't say) | the game and the block | a player's load ("Loading a state") | a full frame |
| `RUNAHEAD_SAME_INSTANCE`, `SAME_INSTANCE_MANAGED`, `ROLLBACK_NETPLAY` | the game alone | the game alone, no module call (a player's load still to be told of stays) | by the phase |
| `RUNAHEAD_SAME_BINARY` | the first instance: the game alone, behind a header (below) | the copy: the game alone; the first instance's loads and resets in its next `retro_run` | the first instance: by the phase; the copy: always a full frame |
| Phase `RETAINED` (or the frontend can't say) | | | a full frame ("Each frame") |
| Phase `SPECULATIVE`, `REPLAY` | | | a light frame (below) |

The game alone is a state made without metadata and loaded with its battery
save written through (above). So in run-ahead in one instance, in preemptive
frames and in netplay, the module sees only the kept frames, in order; under
run-ahead the second screen lags the game by the run-ahead's frames, which for a
map is fine. A player joining a netplay game gets the host's state, and the
other players get a player's load, as `ROLLBACK_NETPLAY` states, so their
module isn't told the game jumped: their second screen keeps what it showed (a
joining player's, the title screen's) and the copies keep their old place until
the module sees the change itself, as in play (a new room's map).

A light frame runs the game's frame with `emu_frame_aside(&emu, keys)`, then
`second_game_pieces()`, and shows the second screen as the last full frame's
`second_shown()` left it: no other module call, no `++sec.frame`, no logo
check. `emu_frame_aside` is `emu_frame` leaving what the next frame reads as it
was: `Emu.frames` (profiles read it) and the HUD split's state between frames (a
grab asked for the next frame, the band's last rows). `second_game_pieces()`
draws onto the game's picture what the last `second_step` put there (the HUD's
pieces moved onto the game screen, a sign), changing and tracing nothing. Its
sound goes out as a full frame's does; a new sample rate is told from full
frames only. The HUD split's choices for the game screen lag as the second
screen does: where the split comes on or goes off, the game screen changes up to
the run-ahead's frames late. Sonic Advance 3's title card shows it: the app draws
the frame the card comes up on again without the HUD (SA3-3; hud.c,
`card.hideTillTake`), which a light frame doesn't, so under run-ahead the HUD is
on the game screen over the card as it comes up, for the run-ahead's frames.

**The second instance** (`RUNAHEAD_SAME_BINARY`): RetroArch loads a copy of the
core's library and runs the frames ahead in it. Each instance has its own
statics, so its own module, and they share the files (`logo.c` names its
temporary file per instance). The copy's frames are the ones shown, so it runs
a second screen of its own: every `retro_run` of the copy is a full frame,
whatever the phase. RetroArch loads the first instance's state into the copy
when the input changes, and sends the player's loads and resets to the first
instance only, so its states for the copy carry them: a 20-byte header (`GDSR`,
a version, a count of the player's loads and resets, the last one's kind, the
block's size), the block when one came since the last such state, then the game
alone. The first such state since the game began, or since run-ahead last ran in
one instance (as RetroArch runs it while it makes a copy, which may be new),
carries the block too. The copy loads the game at once. Before its first frame
it takes the block as a startup load. After it, the calls wait for its next
`retro_run`: when the count moved, a load's as a player's, with the header's
block, and a reset's `second_jump()` and `second_restarted()`; a block with the
count unmoved (the first such state since run-ahead ran in one instance) as a
startup load, `second_jump()` and `second_state_loaded()` with no
`second_new_subject()`. A copy that ran from its own boot before its first such
state (RetroArch master can leave a new copy running on its own until the input
changes) takes that state as a player's load: the game jumped there. An instance
is the copy once it has loaded such a state before making one. The header never
leaves the process: RetroArch neither writes these states to a file nor sends
them.

**The size** is the one fixed size (States, above), so that all of these can
pass it: `emu_state_max_size(&emu, second_state_max_size())` and the header's
20 bytes, measured once the game has its battery save (a state holds it), and
the same until the game is unloaded: about 3.6 MB for a GBA game, most of it
room for the map's frames (the map and a still never come together: the larger
counts), and netplay keeps a buffer of it for every frame it can roll back. A
state the core makes is padded with zeros to it (the game alone is far
shorter), which loading ignores; a shorter one (from mGBA's core, an older GBA
DS) loads as it is. One that doesn't fit isn't made (false, and a log line).

**An older frontend:** without `GET_SAVESTATE_CONTEXT`, the core reads
`GET_AUDIO_VIDEO_ENABLE`'s `RETRO_AV_ENABLE_FAST_SAVESTATES`, which RetroArch
has set around the same states since long before it had the context: set, a
state is `RUNAHEAD_SAME_INSTANCE`'s, else `NORMAL` (a frontend that set it for a
player's state would make that load the game alone). The second instance's
states then read as one instance's: no header, and the copy, whose second screen
is the one shown, is never told of the player's loads and resets. Without
`GET_EXECUTION_PHASE` (in no RetroArch release yet), every frame is a full one:
the second screen still works, but the module steps on run-ahead's speculative
frames in one instance and on preemptive frames' and netplay's replays too, so
its copies can drift from the game. The second instance needs no phase: the
first instance runs only the frames it keeps, and every frame of the copy is a
full one anyway. So with RetroArch's releases, which have the context but not
the phase, run-ahead works fully in its Second Instance Mode, the one to
recommend to their users.

**Rewind** saves and loads in `NORMAL` (RetroArch gives it no context of its
own), so each frame rewound is a player's load: the second screen goes back
with the states' blocks, the copies start again and a capture is asked for at
every frame rewound.

`libretro-host`'s modes run each of these as RetroArch's code does
([Building the core](#building-the-core)).

### Cheats

`retro_cheat_reset` / `retro_cheat_set`: `emu_cheats_clear` / `emu_cheats_add`
(GameShark, Action Replay, CodeBreaker, as RetroArch's `.cht` files hold them).
Only the game's copy gets them.

## Checking a core against the app

The app writes every call it makes into the module when it runs with
`GBADS_MODULE_TRACE=DIR` (`trace.txt`, the states it loaded, and at each
screenshot what both screens show); `build/host/second-driver ROM DIR OUT
[SAVE]` replays that with the module alone and writes the same; regress.py's
`"driver": true` cases (16) check the two are byte for byte the same
(docs/TESTING.md). A core can be checked the same way: put the same trace calls
in it (`second_trace_begin(dir)` once the hooks are set;
`second_trace_state_mem(data, size)` at a load, before its `second_state_loaded`,
as the app's `second_trace_state_file`; `second_trace_shot(name)` at a picture),
play the same input, and compare with the app's files. These settings make the
driver work as a core would, and still match the app: `GBADS_DRIVER_SAVE_MEM=1`
(the battery save through `emu_save_memory`), `GBADS_DRIVER_SERIALIZE=1` (the
game's state through `emu_state_save_mem` / `emu_state_load_mem` after every frame),
`GBADS_DRIVER_SERIALIZE=2` (as 1, and the state loaded again padded with zeros
to `emu_state_max_size(&emu, second_state_max_size())`; at the close, two
states made a second apart with `emu_state_save_mem_no_metadata` must be the
same bytes), `GBADS_DRIVER_LOAD_MEM=1` (the trace's states in mGBA's format
loaded from their bytes with `emu_state_load_mem` and traced with
`second_trace_state_mem`; RetroArch's are loaded from the file still) and
`GBADS_DRIVER_PENDING_CHECK=1` (a block saved right after each load, before the
next frame puts it back, as RetroArch's run-ahead and rewind can: it must be the
loaded one).

`src/libretro.c` makes those three calls, `second_trace_begin`,
`second_trace_state_mem` and `second_trace_shot`; its test hooks
(`retro_gbads_test_*`, which `libretro-host` calls) give it the trace folder and
ask for the pictures: `libretro-host CORE.so ROM TRACE_DIR OUT_DIR [SAVE]` plays
an app trace through the core with the trace's settings, and regress.py's CORE
check runs it on the driver cases (docs/TESTING.md).

## Open questions

- **What the app does that a core leaves out**, by design or for later: the
  player's own and scraped logos (GEN-11), the bezels and overlays, the SNES
  layout's camera pan in Super Mario Advance 2 (the app writes into the game's
  memory for it), WarioWare: Twisted!'s sensor screens, rumble
  (`emu_rumble_level`, which a core could hand to the rumble interface), the
  Super Game Boy border, Game Boy palettes (`emu_gb_colours`, GB-6 and GB-7), and
  GBA DS's own run-ahead-like frame worker.
- **The RG DS Plus on GammaOS** (tried Dec 1, 2026, the Android core from the
  Android workflow): the core runs. With GammaOS's Dual-Stack Display RetroArch
  spans both panels, but stretches the stacked screens over them as one tall
  picture, so part of the second screen lands on the top panel: the split
  doesn't fall at the hinge. Good enough for now (the owner, Dec 1); a fix would
  be RetroArch putting each view on its own display ("Game Screens on Other
  Displays", on in Android builds) where GammaOS offers the two panels apart.
- **The RG DS Plus on ROCKNIX** (tried Dec 1, 2026, ROCKNIX nightly): the core
  runs, started the way EmulationStation starts a game (`runemu.sh ...
  --core=gba_ds`; picking a game from RetroArch's own Load Content menu crashed
  RetroArch with mGBA's core too). Both screens stay in RetroArch's one window
  on the top panel: ROCKNIX's RetroArch (pinned at f726f0955a, Nov 6, 2026) is
  built without `HAVE_VIDEO_WINDOWS` (off by default outside Android then), so
  it has no setting to put a screen on another display. (ROCKNIX nightly
  keeps the bottom panel on during play, with its own touch menu there.) With
  views the two screens are laid out by its Settings > Video > Stereo 3D &
  Screens > Screen Layout; with Separate Screens off, the packed frame. Both
  screens on their own panels needs a RetroArch built with screen windows.
- **RetroAchievements:** hardcore with a new core needs their approval, as the
  app's does (GEN-16).
- **Licence and the buildbot:** the repository is GPLv3, libmgba MPL-2.0, as
  other cores on the buildbot are (GPLv3 cores are built there, and mGBA's own
  core is MPL-2.0). [The libretro buildbot](#the-libretro-buildbot) has the build;
  the buildbot's mirror of the repository is libretro's to set up.
