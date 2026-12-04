#!/bin/bash
# Builds the Android APK (arm64-v8a and armeabi-v7a): dist/gba-ds-vX.Y.Z-android.apk.
# GBADS_ANDROID_ABIS="arm64-v8a" builds only those (quicker, for trying a change).
#
# Needs: the Android SDK (ANDROID_HOME or ANDROID_SDK_ROOT) with an NDK
# (ANDROID_NDK_HOME, or ANDROID_NDK_LATEST_HOME as on GitHub's runners),
# Gradle 8.7+ and JDK 17, git, cmake. mGBA and SDL2 are fetched into ./deps
# (the same versions as the ROCKNIX build). The Claude workspace can't
# download the SDK, so this runs on GitHub Actions (.github/workflows/android.yml).
#
# Release signing: set GBADS_KEYSTORE (path), GBADS_KEYSTORE_PASSWORD,
# GBADS_KEY_ALIAS, GBADS_KEY_PASSWORD; without them the APK is debug-signed.
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"
DEPS="$ROOT/deps"
mkdir -p "$DEPS"
. scripts/mgba-options.sh   # MGBA_OPTS, MGBA_COMMIT, SDL_BRANCH

NDK="${ANDROID_NDK_HOME:-${ANDROID_NDK_LATEST_HOME:-}}"
if [ -z "$NDK" ] || [ ! -f "$NDK/build/cmake/android.toolchain.cmake" ]; then
	echo "set ANDROID_NDK_HOME to an Android NDK" >&2
	exit 1
fi
export ANDROID_NDK_HOME="$NDK"
ABIS="${GBADS_ANDROID_ABIS:-arm64-v8a armeabi-v7a}"
API=26
# The CPU flags for each ABI. arm64: any ARMv8.0, tuned for the RG DS's
# Cortex-A55 cores. Not -mcpu=cortex-a55: that allows ARMv8.2 instructions,
# and the app died at once on ARMv8.0 chips (Cortex-A73 / A53: Retroid
# Pocket Duo Lite, issue #4). armeabi-v7a (issue #87: phones with 32-bit
# Android only, such as the CAT S22 Flip, Android 11 on a Snapdragon 215's
# Cortex-A53): ARMv7-A with NEON, as the NDK builds it, tuned for the A53.
# android/app/src/main/cpp/CMakeLists.txt has the same for the app and SDL.
cpu_flags() {
	case "$1" in
	arm64-v8a) echo "-march=armv8-a -mtune=cortex-a55" ;;
	armeabi-v7a) echo "-march=armv7-a -mfpu=neon -mfloat-abi=softfp -mtune=cortex-a53" ;;
	*) echo "unknown ABI $1" >&2; exit 1 ;;
	esac
}

# --- sources ---------------------------------------------------------------
if [ ! -d "$DEPS/mgba" ]; then
	git clone https://github.com/mgba-emu/mgba.git "$DEPS/mgba"
	git -C "$DEPS/mgba" checkout "$MGBA_COMMIT"
fi
mgba_patch "$DEPS/mgba"
if [ ! -d "$DEPS/SDL2" ]; then
	git clone --depth 1 -b "$SDL_BRANCH" https://github.com/libsdl-org/SDL.git "$DEPS/SDL2"
fi

# --- libmgba for Android, for each ABI (build-android-<ABI>) ----------------
for ABI in $ABIS; do
	MGBA_BUILD="$DEPS/mgba/build-android-$ABI"
	cmake -S "$DEPS/mgba" -B "$MGBA_BUILD" -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
		-DANDROID_ABI=$ABI -DANDROID_PLATFORM=android-$API "${MGBA_OPTS[@]}" \
		-DCMAKE_C_FLAGS="$(cpu_flags $ABI)"
	cmake --build "$MGBA_BUILD" -j"$(nproc)" --target mgba zlibstatic
done

# --- APK ---------------------------------------------------------------------
# licences, inside the APK (assets/licenses): mGBA is statically linked (MPL-2.0), SDL2 is zlib-licensed
VERSION=$(cat VERSION)
LIC=android/app/src/main/assets/licenses
rm -rf "$LIC" && mkdir -p "$LIC"
cp LICENSE "$LIC/GBA-DS-LICENSE.txt"
cp "$DEPS/mgba/LICENSE" "$LIC/mGBA-LICENSE.txt"
cp "$DEPS/SDL2/LICENSE.txt" "$LIC/SDL2-LICENSE.txt"
cp assets/fonts/Jost-OFL.txt "$LIC/Jost-OFL.txt"
cp third_party/rcheevos/LICENSE "$LIC/rcheevos-LICENSE.txt"
cp third_party/mgba-shaders/UPSCALERS-LICENSE.txt "$LIC/UPSCALERS-LICENSE.txt"
cp third_party/libwebp/COPYING "$LIC/libwebp-COPYING.txt"
cp third_party/libwebp/PATENTS "$LIC/libwebp-PATENTS.txt"
cp third_party/rzstd/LICENSE.txt "$LIC/rzstd-LICENSE.txt"
printf "GBA DS %s is free software under the GNU General Public License, version 3 only (GBA-DS-LICENSE.txt).\nIt statically links libmgba (c) Jeffrey Pfau, MPL-2.0.\nmGBA source: https://github.com/mgba-emu/mgba (commit %s)\nSDL2 (c) Sam Lantinga, zlib licence: https://github.com/libsdl-org/SDL (%s)\nIts text is set in Jost (c) The Jost Project Authors, SIL Open Font License 1.1 (Jost-OFL.txt).\nRetroAchievements support: rcheevos (c) RetroAchievements, MIT (rcheevos-LICENSE.txt), %s.\nWebP images: libwebp (c) Google Inc., BSD 3-clause (libwebp-COPYING.txt, libwebp-PATENTS.txt), v1.6.0.\nRetroArch save states (zstd): the rzstd decoder from libretro-common (c) The RetroArch team, MIT (rzstd-LICENSE.txt).\nUpscaling filters (hq2x, MMPX, xBR-lv2, xBR-lv3, OmniScale): mGBA's shaders by Hyllian, Lior Halphon, and Morgan McGuire & Mara Gagiu, MIT (UPSCALERS-LICENSE.txt).\nGBA DS source: https://github.com/kyannon/gba-ds\n" \
	"$VERSION" "$(git -C "$DEPS/mgba" rev-parse --short HEAD)" "$SDL_BRANCH" "$(tail -1 third_party/rcheevos/VERSION)" > "$LIC/README.txt"

# (no longer packed: the default overlays the APK carried before the bezel was drawn by the app)
rm -rf android/app/src/main/assets/overlays

gradle -p android --no-daemon assembleRelease \
	-PsdlDir="$DEPS/SDL2" -PmgbaSrc="$DEPS/mgba" -PmgbaBuildRoot="$DEPS/mgba" -Pabis="$(echo $ABIS | tr ' ' ',')"

APK="dist/gba-ds-v$VERSION-android.apk"
rm -f dist/gba-ds-*-android.apk
cp android/app/build/outputs/apk/release/app-release.apk "$APK"
echo "built $APK"
