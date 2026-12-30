How to build GBA DS yourself. This page is for developers; to play, you only need a [release](https://github.com/kyannon/gba-ds/releases/latest).

On an x86_64 Linux host with git, cmake, make, and zip, run:

```sh
scripts/build-rocknix.sh            # -> dist/gba-ds-v<VERSION>-linux-aarch64.zip
```

The script fetches a GCC aarch64 toolchain, mGBA (pinned commit), and SDL2 into `deps/`.

Dev builds (a `-dev` VERSION) also carry `gba-ds/web/gba-ds.wasm`, GBA DS compiled to WebAssembly by `scripts/build-web.sh` (needs clang, wasm-ld, llvm-ar, cmake, and git, and the mGBA and SDL2 sources in `deps/` from `scripts/setup-host.sh` or `scripts/build-rocknix.sh`; it builds binaryen's `wasm-opt` the first time). Dropping such a zip on the GBA DS tab of the State Saver tool (`tools/statesaver/`) runs that build in a browser, both screens at default settings, for testing before it goes on a device.

To build for the host so you can develop and test (needs libpng-dev too):

```sh
scripts/setup-host.sh   # first time: mGBA and SDL2 into deps/, then builds
make && make tools      # afterward: build/host/gba-ds, build/host/harness
```

The Android app, `scripts/build-android.sh` (-> `dist/gba-ds-v<VERSION>-android.apk`), needs the Android SDK and NDK, so it runs on GitHub Actions (`.github/workflows/android.yml`; the APK is in the run's artifacts). The web player, `scripts/build-web-player.sh` (-> `build/web-player/`), puts the web build in a page you can open in a browser; GitHub Pages publishes it from `main`.

Run it headless and drive it from a script (button combos, `HOME`, `TAP:x,y`, `SHOT:file.bmp`, `QUIT`; see `--help`):

```sh
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy GBADS_WINDOW=640x960 \
  build/host/gba-ds --rom-dir=roms --state-dir=/tmp/st --input-script=test.txt
```

The libretro core, `gba_ds_libretro.so` (discussion #75), plays a game with its second screen in RetroArch: in RetroArch's views where it has them (stacked, side by side, a window, or a display each), else under the game in one frame. It builds with an mGBA of its own (on Android, the APK's), for the desktop (`build/host/`, with its test host; `make core-check` tests it), ROCKNIX (`build/aarch64-linux-gnu/`, with the toolchain `scripts/build-rocknix.sh` fetches) or Android (`build/android-arm64-v8a/`, with an NDK in `ANDROID_NDK_HOME`); [docs/LIBRETRO.md](https://github.com/kyannon/gba-ds/blob/main/docs/LIBRETRO.md#building-the-core) has the rest. Releases carry it ready-built for each platform (`scripts/package-libretro.sh`; players' guide: [RetroArch core](https://github.com/kyannon/gba-ds/wiki/RetroArch-core)).

```sh
scripts/build-libretro.sh host|aarch64|android
```

To add second-screen support for another game, see [Adding second-screen compatibility for a game](https://github.com/kyannon/gba-ds/wiki/Adding-second-screen-compatibility-for-a-game), and [Philosophy](https://github.com/kyannon/gba-ds/wiki/Philosophy) for what should go on the second screen.
