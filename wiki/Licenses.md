# Licenses

*Last updated December 11, 2026.*

GBA DS is free software under the **[GNU General Public License, version 3](https://github.com/kyannon/gba-ds/blob/main/LICENSE)**. Its source is at [github.com/kyannon/gba-ds](https://github.com/kyannon/gba-ds), and every release's source is the repository at that release's tag. GBA DS is free and has no paid features, in-app purchases or advertising.

What the release zip, the APK, the RetroArch core and the 3DS build are made of, with each part's license and where its source is. Nothing here is a non-commercial license, and none is modified except where the table says so.

## The emulator

| Part | Version | License | Source |
|---|---|---|---|
| **libmgba**, the Game Boy Advance emulator (statically linked, built from the pinned commit in `scripts/mgba-options.sh` with eleven patches applied, `third_party/mgba-patches`: eight for speed, a CPU speed setting, a save state fix and a rewind fix) | master, commit `143adf5` (October 2026) | [MPL-2.0](https://www.mozilla.org/MPL/2.0/) | [mgba-emu/mgba](https://github.com/mgba-emu/mgba) |
| zlib, the LZMA SDK and inih, bundled with mGBA | as in that commit | zlib license; public domain; BSD-3-Clause | inside mGBA's `src/third-party` |
| **SDL2**, windows, input and sound (built from source for each build) | `release-2.30.x` branch | [zlib license](https://www.libsdl.org/license.php) | [libsdl-org/SDL](https://github.com/libsdl-org/SDL) |

mGBA's source for the version GBA DS uses is public at the link above, and the changes GBA DS makes to it are in this repository (`third_party/mgba-patches`, under mGBA's own MPL-2.0; the speed patches written by cmyksoda for the 3DS port); GBA DS's own code is here too, so the MPL's requirement to make the source available is met for all of it.

## RetroAchievements

| Part | Version | License | Source |
|---|---|---|---|
| **rcheevos**, RetroAchievements' client library (`third_party/rcheevos`, trimmed: no hashing beyond MD5, no libretro or RAIntegration code) | v12.5.0 | MIT | [RetroAchievements/rcheevos](https://github.com/RetroAchievements/rcheevos) |
| MD5 (`rhash/md5.c`, inside rcheevos) | | Aladdin Enterprises' permissive license, in the file's header | same |

GBA DS talks to the RetroAchievements service through `curl` (a program already on ROCKNIX, or Banana's libcurl) or, on Android, through the system's own HTTP code. It doesn't ship curl.

## Pictures, text and formats

| Part | Version | License | Source |
|---|---|---|---|
| **libwebp**, decoder only, for the menus' pictures (`third_party/libwebp`) | v1.6.0 | BSD-3-Clause | [webmproject/libwebp](https://github.com/webmproject/libwebp) |
| **Upscaling filters** for Display > Scaling filter: hq2x and OmniScale (Lior Halphon), MMPX (Morgan McGuire & Mara Gagiu), xBR-lv2 and xBR-lv3 (Hyllian), mGBA's shader files (`third_party/mgba-shaders`; two need small number-format fixes to compile on OpenGL ES, listed in `tools/embed_shaders.py`). Scale2x and Scale4x are GBA DS's own | mGBA commit `143adf5` | MIT | [mgba-emu/mgba `res/shaders`](https://github.com/mgba-emu/mgba/tree/master/res/shaders) |
| **rzstd** and xxh64 from libretro-common, to read RetroArch's compressed save states (`third_party/rzstd`) | commit `52781c4` | MIT | [libretro/libretro-common](https://github.com/libretro/libretro-common) |
| **stb_truetype**, **stb_image**, **stb_image_write** (`src/`) | stb_truetype 1.26 | public domain (or MIT, at your choice) | [nothings/stb](https://github.com/nothings/stb) |
| **Jost**, the interface font (`assets/fonts`) | | [SIL Open Font License 1.1](https://github.com/kyannon/gba-ds/blob/main/assets/fonts/Jost-OFL.txt) | [indestructible-type/Jost](https://github.com/indestructible-type/Jost) |
| **Noto Sans JP, KR, SC and TC**, subsets for the Japanese, Korean and Chinese interface (`assets/fonts`) | | SIL Open Font License 1.1 (a copy beside each font) | [notofonts](https://github.com/notofonts) |

The SHA-256 code (`src/sha256.c`) is GBA DS's own.

## Downloaded on request

| Part | License | Source |
|---|---|---|
| **libretro-database's cheat files** (`.cht`), fetched unchanged into `cheats/libretro/` only when you choose **Download cheats from libretro** in a game's Cheats list; GBA DS's list of which file is for which game (`cheats-index/gba.txt`) is made from them and from No-Intro's Game Boy Advance list in the same database. The cheats were gathered by libretro's contributors | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) | [libretro/libretro-database](https://github.com/libretro/libretro-database) (`cht/Nintendo - Game Boy Advance`) |

The list of official dumps on the Supported games page (`dat/gba-ds-supported.dat`), and the one GBA DS checks a ROM against, are No-Intro's data ([datomatic.no-intro.org](https://datomatic.no-intro.org)), taken from [libretro-database](https://github.com/libretro/libretro-database)'s copy (`metadat/no-intro`).

GBA DS's widescreen patches, also downloaded on request, are GBA DS's own. The patches in [its patch collection](https://github.com/kyannon/gba-patches), downloaded on request too, are credited on each patch's page there.

## Linux on the AYN Thor (Armada)

| Part | Version | License | Source |
|---|---|---|---|
| **Wayland**'s client headers and the drm-lease protocol (`third_party/wayland`): only headers and generated protocol code; the Wayland library itself is looked for on the system when the second screen is put on a lent panel, and isn't shipped | wayland 1.26.0, wayland-protocols 1.50 | MIT | [wayland.freedesktop.org](https://wayland.freedesktop.org) |
| The request for the lent panel (`src/drmlease.c`), a C port of **Azahar-Enhanced**'s DrmLeaseClient and of its connector and panel-orientation code | virtudude/azahar `drm-leasing` (commit `d16299140`), cerroverb/azahar `drm-leasing-link-crtc` (commit `71a132b3b`) | GPL v2 or later (so it fits GBA DS's GPL v3) | [virtudude/azahar](https://github.com/virtudude/azahar), [cerroverb/azahar](https://github.com/cerroverb/azahar) |

## The RetroArch core

The libretro core (`gba_ds_libretro`) holds GBA DS's second-screen code and the core it runs on, mGBA as above (built with the same patches), rzstd as above, and **libretro.h**, the libretro API (`third_party/libretro`, from RetroArch's master, MIT, unchanged; [libretro/RetroArch](https://github.com/libretro/RetroArch)).

## New Nintendo 3DS

The 3DS build uses no mGBA: its emulator is **armGBA** by ratherDashing ([ratherDashing/armGBA](https://github.com/ratherDashing/armGBA), a git submodule at `third_party/armgba`), its Game Boy Advance core and recompiler and its 3DS platform code, under the licenses armGBA's own README gives for them (its `src/` under the Mozilla Public License 2.0, with mGBA's notices on the files that follow mGBA's code), with GBA DS's patches in `3ds/emu/armgba-patches`. It is linked with devkitPro's **libctru**, **citro2d** and **citro3d** ([devkitPro](https://github.com/devkitPro), zlib license) and zlib, and uses libwebp, Jost and the Noto Sans subsets as above. SDL2 isn't in it: `3ds/ctr/sdl_ctr.c` is GBA DS's own stand-in for the part of SDL2 the app uses.

## Android

The APK holds GBA DS, mGBA and SDL2 as above (SDL's Java classes are under the same zlib license) and no other libraries.

## The rest of what's on your device

GBA DS never includes game ROMs, BIOS files or anything from a game. The names, logos and pictures shown on the second screen are the games' own and belong to their owners; GBA DS draws them from the ROM you provide.

If you find something missing or wrong on this page, [open an issue](https://github.com/kyannon/gba-ds/issues).
