#!/bin/bash
# Reproducible cross-build of GBA DS for ROCKNIX (aarch64) on an x86_64 Linux host.
# Produces dist/gba-ds-v<VERSION>-linux-aarch64.zip (ROCKNIX, BananaOS).
#
# Needs: git, cmake, make, zip, an x86_64 host. Everything else is fetched into ./deps.
# Set AARCH64_TOOLCHAIN_BIN to use your own aarch64-linux-gnu-gcc instead.
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"
DEPS="$ROOT/deps"
mkdir -p "$DEPS"
. scripts/mgba-options.sh   # MGBA_OPTS, MGBA_COMMIT, SDL_BRANCH; shared with setup-host.sh


# --- toolchain -------------------------------------------------------------
if [ -z "${AARCH64_TOOLCHAIN_BIN:-}" ]; then
	TC="$DEPS/aarch64-linux-gnu"
	if [ ! -x "$TC/bin/aarch64-linux-gnu-gcc" ]; then
		git clone --depth 1 https://github.com/radcolor/aarch64-linux-gnu "$TC"
		# The prebuilt toolchain's linker scripts hard-code its CI build path.
		for f in "$TC"/aarch64-linux-gnu/lib/*.so; do
			grep -q /home/runner "$f" 2>/dev/null &&
				sed -i "s|/home/runner/work/build-tools-gcc/build-tools-gcc/aarch64-linux-gnu/aarch64-linux-gnu/lib/|$TC/aarch64-linux-gnu/lib/|g" "$f"
		done
		# ...and its limits.h doesn't chain to glibc's (PATH_MAX etc. missing).
		L=$(echo "$TC"/lib/gcc/aarch64-linux-gnu/*/include-fixed/limits.h)
		if ! grep -qE "gbadual|gba-ds" "$L"; then  # already patched (by either name)
			{ printf '/* gba-ds: chain to glibc limits.h */\n#ifndef _GCC_LIMITS_H_\n#define _GCC_LIMITS_H_\n#include_next <limits.h>\n#endif\n'; cat "$L"; } > "$L.tmp" && mv "$L.tmp" "$L"
		fi
	fi
	export AARCH64_TOOLCHAIN_BIN="$TC/bin"
fi
CROSS="$AARCH64_TOOLCHAIN_BIN/aarch64-linux-gnu-"

# --- libmgba ---------------------------------------------------------------
if [ ! -d "$DEPS/mgba" ]; then
	git clone https://github.com/mgba-emu/mgba.git "$DEPS/mgba"
	git -C "$DEPS/mgba" checkout "$MGBA_COMMIT"
fi
mgba_patch "$DEPS/mgba"
# a build dir configured the old way (LIBMGBA_ONLY) is started over
if grep -q "^LIBMGBA_ONLY:UNINITIALIZED=ON" "$DEPS/mgba/build-aarch64/CMakeCache.txt" 2>/dev/null; then
	rm -rf "$DEPS/mgba/build-aarch64"
fi
cmake -S "$DEPS/mgba" -B "$DEPS/mgba/build-aarch64" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/aarch64.cmake" "${MGBA_OPTS[@]}"
make -C "$DEPS/mgba/build-aarch64" -j"$(nproc)" mgba zlibstatic

# --- SDL2 (only to link against; the device's own libSDL2 is used at runtime) ---
if [ ! -d "$DEPS/SDL2" ]; then
	git clone --depth 1 -b "$SDL_BRANCH" https://github.com/libsdl-org/SDL.git "$DEPS/SDL2"
fi
cmake -S "$DEPS/SDL2" -B "$DEPS/SDL2/build-aarch64" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/aarch64.cmake" \
	-DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$DEPS/sdl-aarch64" -DSDL_STATIC=OFF -DSDL_TEST=OFF
make -C "$DEPS/SDL2/build-aarch64" -j"$(nproc)" install

# GBADS_SIDE=slug: a side build of a game branch (game/<slug>), to try it
# beside the main install: the folder gba-ds-<slug> and the Ports entry
# "GBA DS <game> testing", its own settings and states, version
# VERSION+<slug>, no updates and no EmulationStation / BananaOS integration
# (the Makefile's SIDE), and a game list of only that game's releases. The
# game's name and codes come from docs/games/<slug>.md (its title and its
# Releases row); GBADS_SIDE_NAME / GBADS_SIDE_CODES ("A2NE A2NP") override.
# A topic branch (an issue's fix, shared code, any branch but dev that is not
# a game's) has no rules file: GBADS_SIDE=<branch name, slashes made dashes>
# builds it the same way, with every game in the list (no codes), the Ports
# entry "GBA DS <slug> testing" (GBADS_SIDE_NAME overrides).
# GBADS_LANG_ASK=1: the build asks the language on a first install (issue #92): the main session's
# final dev build, and issue-92's own side build. Releases (no -dev in VERSION) ask without it;
# other test builds don't. The output directory carries it, so the binary is built again.
SIDE="${GBADS_SIDE:-}"
SIDE_NAME="" SIDE_CODES=""
if [ -n "$SIDE" ]; then
	if ! [[ $SIDE =~ ^[a-z0-9][a-z0-9-]*$ ]]; then
		echo "GBADS_SIDE: lower-case letters, digits and dashes only (not $SIDE)" >&2
		exit 1
	fi
	RULES="docs/games/$SIDE.md"
	if [ ! -f "$RULES" ] && [ -z "${GBADS_SIDE_CODES:-}" ]; then
		# a topic branch, not a game's: every game stays in the list
		SIDE_NAME="${GBADS_SIDE_NAME:-$SIDE}"
		SIDE_CODES=""
	else
	SIDE_NAME="${GBADS_SIDE_NAME:-$(sed -n '1s/^# *//p' "$RULES" 2>/dev/null)}"
	SIDE_CODES="${GBADS_SIDE_CODES:-$(grep -m1 '^| Releases |' "$RULES" 2>/dev/null | grep -o '`\([A-Z0-9]\{4\}\|[gc][0-9a-z]\{3\}\)`' | tr -d '`' | tr '\n' ' ' | sed 's/ *$//')}"
	if [ -z "$SIDE_NAME" ] || [ -z "$SIDE_CODES" ]; then
		echo "GBADS_SIDE: $RULES needs its title (# Name) and a Releases row with the codes (\`A2NE\`), or set GBADS_SIDE_NAME and GBADS_SIDE_CODES" >&2
		exit 1
	fi
	fi
	# (no characters SD cards' file systems refuse: "Game: Subtitle" -> "Game - Subtitle")
	SIDE_NAME="$(printf '%s' "$SIDE_NAME" | sed 's/ *: */ - /g; s#[/\\*?"<>|]##g')"
	echo "side build: $SIDE, \"GBA DS $SIDE_NAME testing\", codes ${SIDE_CODES:-(all games)}"
fi

# --- gba-ds ---------------------------------------------------------------
# the cheat list the app reads (GEN-17, cheats-index/): a release's from main, a -dev
# version's from dev, a side build's from its own branch
CHEATS_REF=main
case "$(cat VERSION)" in *-dev*) CHEATS_REF=dev ;; esac
if [ -n "$SIDE" ]; then
	BR="$(git rev-parse --abbrev-ref HEAD 2>/dev/null || true)"
	[ -n "$BR" ] && [ "$BR" != HEAD ] && CHEATS_REF="$BR"
fi
echo "cheat list from: $CHEATS_REF"
BUILD_OUT=build/aarch64${SIDE:+-$SIDE}${GBADS_LANG_ASK:+-ask$GBADS_LANG_ASK}
make CROSS="$CROSS" MGBA_SRC="$DEPS/mgba" MGBA_BUILD="$DEPS/mgba/build-aarch64" \
	SDL_PREFIX="$DEPS/sdl-aarch64" OUT="$BUILD_OUT" OPTFLAGS="-O2 -mcpu=cortex-a55" SIDE="$SIDE" SIDE_CODES="$SIDE_CODES" LANG_ASK="${GBADS_LANG_ASK:-}" CHEATS_REF="$CHEATS_REF"

# --- package ---------------------------------------------------------------
VERSION=$(cat VERSION)
APP=gba-ds${SIDE:+-$SIDE}            # the install folder
ENTRY="GBA DS${SIDE:+ $SIDE_NAME testing}"   # the Ports entry
ZIP="gba-ds-v$VERSION${SIDE:+-$SIDE}-linux-aarch64.zip"
PKG="$ROOT/build/pkg/$APP"
rm -rf "$ROOT/build/pkg"
mkdir -p "$PKG"
"${CROSS}strip" -o "$PKG/gba-ds" "$BUILD_OUT/gba-ds"
cp dist/launch.sh dist/es-play.sh dist/screens.sh dist/gba-ds.cfg dist/gamecontrollerdb.txt dist/banana-play.sh "$PKG/"
mkdir -p "$PKG/logos"
printf "Optional: your own logo images (<CODE>.png or .bmp) override the ones extracted from the games.\n" > "$PKG/logos/README.txt"
mkdir -p "$PKG/cheats"
printf "RetroArch cheat files (.cht) for GBA DS, in this folder or subfolders: picked by name, as RetroArch does (Game (USA).gba -> Game (USA) (Code Breaker).cht).\nRetroArch's own cheat folders are searched too (cheat_dir in gba-ds.cfg).\nSwitch cheats on in the pause menu: Extras > Cheats. More in the wiki: https://github.com/kyannon/gba-ds/wiki/Playing#cheats\n" > "$PKG/cheats/README.txt"
mkdir -p "$PKG/overlays"
cp dist/overlays-README.txt "$PKG/overlays/README.txt"
mkdir -p "$PKG/patches"
printf "Patches for GBA DS (.ips, .ups, .bps: romhacks, colour patches, translations), in a folder for each game,\nnamed after the game and its region (for example \"Mario & Luigi - Superstar Saga (USA)\"). GBA DS makes a game's folder\nthe first time you play it; your ROM itself is never changed.\nSwitch patches on in the pause menu: Extras > Patches. More in the wiki: https://github.com/kyannon/gba-ds/wiki/Playing#patches\n" > "$PKG/patches/README.txt"
cp README.md "$PKG/README.md"
# mGBA is statically linked (MPL-2.0): ship its licence and where to get its source
mkdir -p "$PKG/licenses"
cp LICENSE "$PKG/licenses/GBA-DS-LICENSE.txt"
cp "$DEPS/mgba/LICENSE" "$PKG/licenses/mGBA-LICENSE.txt"
cp assets/fonts/Jost-OFL.txt "$PKG/licenses/Jost-OFL.txt"
cp third_party/rcheevos/LICENSE "$PKG/licenses/rcheevos-LICENSE.txt"
cp third_party/mgba-shaders/UPSCALERS-LICENSE.txt "$PKG/licenses/UPSCALERS-LICENSE.txt"
cp third_party/libwebp/COPYING "$PKG/licenses/libwebp-COPYING.txt"
cp third_party/libwebp/PATENTS "$PKG/licenses/libwebp-PATENTS.txt"
cp third_party/rzstd/LICENSE.txt "$PKG/licenses/rzstd-LICENSE.txt"
cp third_party/wayland/COPYING-wayland "$PKG/licenses/wayland-COPYING.txt"
cp third_party/wayland/COPYING-wayland-protocols "$PKG/licenses/wayland-protocols-COPYING.txt"
printf "GBA DS %s is free software under the GNU General Public License, version 3 only (GBA-DS-LICENSE.txt).\nIt statically links libmgba (c) Jeffrey Pfau, MPL-2.0.\nmGBA source: https://github.com/mgba-emu/mgba (commit %s), with GBA DS's speed patches (MPL-2.0, by cmyksoda) in third_party/mgba-patches of GBA DS's source.\nIts text is set in Jost (c) The Jost Project Authors, SIL Open Font License 1.1 (Jost-OFL.txt).\nRetroAchievements support: rcheevos (c) RetroAchievements, MIT (rcheevos-LICENSE.txt), %s.\nWebP images: libwebp (c) Google Inc., BSD 3-clause (libwebp-COPYING.txt, libwebp-PATENTS.txt), v1.6.0.\nRetroArch save states (zstd): the rzstd decoder from libretro-common (c) The RetroArch team, MIT (rzstd-LICENSE.txt).\nUpscaling filters (hq2x, MMPX, xBR-lv2, xBR-lv3, OmniScale): mGBA's shaders by Hyllian, Lior Halphon, and Morgan McGuire & Mara Gagiu, MIT (UPSCALERS-LICENSE.txt).\nThe second screen on a leased panel (Armada's Game Mode): Wayland's client headers and the drm-lease protocol, MIT (wayland-COPYING.txt, wayland-protocols-COPYING.txt), and a port of Azahar-Enhanced's DRM lease client, GPLv2 or later (https://github.com/virtudude/azahar).\nGBA DS source: https://github.com/kyannon/gba-ds\n" "$VERSION" "$MGBA_COMMIT" "$(tail -1 third_party/rcheevos/VERSION)" > "$PKG/licenses/README.txt"
sed "s#/gba-ds/#/$APP/#g; s#gba-ds-error.log#$APP-error.log#" "dist/GBA DS.sh" > "$ROOT/build/pkg/$ENTRY.sh"
# EmulationStation artwork for the Ports entry
mkdir -p "$ROOT/build/pkg/images"
cp assets/brand/gba-ds-icon.png "$ROOT/build/pkg/images/$ENTRY.png"
# and inside the app's folder, for menus that install the folder alone (BananaOS's
# Store: its catalog entry's "menu" > "media" > "image" names images/icon.png)
mkdir -p "$PKG/images"
cp assets/brand/gba-ds-icon-transparent.png "$PKG/images/icon.png"
# Dev builds carry the web build for State Saver's GBA DS tab (drop the zip
# there to run this build in a browser). GBADS_WEB_WORK: build-web.sh's WORKDIR.
if [[ $VERSION == *-dev ]]; then
	if "$ROOT/scripts/build-web.sh" ${GBADS_WEB_WORK:+"$GBADS_WEB_WORK"} > "$ROOT/build/web.log" 2>&1; then
		mkdir -p "$PKG/web"
		cp "$ROOT/build/web/gba-ds.wasm" "$PKG/web/"
		echo "$VERSION" > "$PKG/web/VERSION"
	else
		echo "web build failed (build/web.log): the zip has no web/gba-ds.wasm"
	fi
fi
# The final dev build before a release carries test save states for the new
# games (tools/make_device_states.py makes the folder): GBADS_DEVICE_STATES=DIR
# copies its files into states/ (dev versions only; CLAUDE.md, "Final dev build").
if [ -n "${GBADS_DEVICE_STATES:-}" ]; then
	if [[ $VERSION != *-dev ]]; then
		echo "GBADS_DEVICE_STATES: test states go only into -dev builds (VERSION is $VERSION)" >&2
		exit 1
	fi
	if ! ls "$GBADS_DEVICE_STATES"/*.state > /dev/null 2>&1; then
		echo "GBADS_DEVICE_STATES: no .state files in $GBADS_DEVICE_STATES (run tools/make_device_states.py)" >&2
		exit 1
	fi
	mkdir -p "$PKG/states"
	cp "$GBADS_DEVICE_STATES"/*.state "$GBADS_DEVICE_STATES"/TEST-STATES.txt "$PKG/states/"
	# (their pictures, GEN-35; an older one of the same slot goes with it)
	cp "$GBADS_DEVICE_STATES"/*.state.png "$PKG/states/"
	echo "test states: $(ls "$PKG/states"/*.state | wc -l) in states/"
fi
chmod +x "$PKG"/*.sh "$PKG/gba-ds" "$ROOT/build/pkg/$ENTRY.sh"
if [ -n "$SIDE" ]; then
	rm -f "$ROOT"/dist/gba-ds-*-"$SIDE"-linux-aarch64.zip
else
	rm -f "$ROOT"/dist/gba-ds-*rocknix-aarch64.zip "$ROOT"/dist/gba-ds-v*[0-9]-linux-aarch64.zip "$ROOT"/dist/gba-ds-v*-dev-linux-aarch64.zip
fi
(cd "$ROOT/build/pkg" && zip -qr "$ROOT/dist/$ZIP" "$APP" "$ENTRY.sh" images)
echo "built dist/$ZIP"
