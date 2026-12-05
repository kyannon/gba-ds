#!/bin/bash
# The libretro core (src/libretro.c, discussion #75), linked with an mGBA
# built position-independent for it (the app's own mGBA builds stay as they are):
#
#   scripts/build-libretro.sh host      -> build/host/gba_ds_libretro.so (and its test host, build/host/libretro-host)
#   scripts/build-libretro.sh aarch64   -> build/aarch64-linux-gnu/gba_ds_libretro.so (ROCKNIX)
#   scripts/build-libretro.sh android   -> build/android-arm64-v8a/gba_ds_libretro_android.so
#
# Needs: git, cmake, make; host: gcc (libpng-dev for the test host); aarch64:
# the toolchain scripts/build-rocknix.sh fetches into deps/aarch64-linux-gnu,
# or AARCH64_TOOLCHAIN_BIN; android: an NDK (ANDROID_NDK_HOME, or
# ANDROID_NDK_LATEST_HOME), as scripts/build-android.sh.
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"
DEPS="$ROOT/deps"
mkdir -p "$DEPS"
. scripts/mgba-options.sh   # MGBA_OPTS, MGBA_COMMIT

TARGET="${1:-}"
case "$TARGET" in
host|aarch64|android) ;;
*)
	echo "usage: scripts/build-libretro.sh host|aarch64|android" >&2
	exit 1
	;;
esac

if [ ! -d "$DEPS/mgba" ]; then
	git clone https://github.com/mgba-emu/mgba.git "$DEPS/mgba"
	git -C "$DEPS/mgba" checkout "$MGBA_COMMIT"
fi
mgba_patch "$DEPS/mgba"

# The arm64 cores: any ARMv8.0 chip, tuned for the RG DS's Cortex-A55, as the Android
# app (not cmake/aarch64.cmake's -mcpu=cortex-a55, ARMv8.2: the core runs on any ROCKNIX device)
CPU_FLAGS="-march=armv8-a -mtune=cortex-a55"

# MGBA_BUILD is the PIC build too: the Makefile reads mGBA's defines from it
case "$TARGET" in
host)
	PIC="$DEPS/mgba/build-host-pic"
	cmake -S "$DEPS/mgba" -B "$PIC" "${MGBA_OPTS[@]}" -DCMAKE_POSITION_INDEPENDENT_CODE=ON
	make -C "$PIC" -j"$(nproc)" mgba zlibstatic
	CORE=build/host/gba_ds_libretro.so
	make -j"$(nproc)" core host MGBA_PIC="$PIC" MGBA_BUILD="$PIC"
	;;
aarch64)
	TC="${AARCH64_TOOLCHAIN_BIN:-$DEPS/aarch64-linux-gnu/bin}"
	if [ ! -x "$TC/aarch64-linux-gnu-gcc" ]; then
		echo "run scripts/build-rocknix.sh once (it fetches the toolchain into deps/aarch64-linux-gnu) or set AARCH64_TOOLCHAIN_BIN" >&2
		exit 1
	fi
	export AARCH64_TOOLCHAIN_BIN="$TC"   # (cmake/aarch64.cmake reads it)
	PIC="$DEPS/mgba/build-aarch64-pic"
	cmake -S "$DEPS/mgba" -B "$PIC" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/aarch64.cmake" "${MGBA_OPTS[@]}" \
		-DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_C_FLAGS="$CPU_FLAGS"
	make -C "$PIC" -j"$(nproc)" mgba zlibstatic
	CORE=build/aarch64-linux-gnu/gba_ds_libretro.so
	make -j"$(nproc)" core CROSS="$TC/aarch64-linux-gnu-" OUT="$(dirname "$CORE")" MGBA_PIC="$PIC" MGBA_BUILD="$PIC" \
		CORE_CPU="$CPU_FLAGS"
	"$TC/aarch64-linux-gnu-strip" "$CORE"   # (as build-rocknix.sh strips the app)
	;;
android)
	NDK="${ANDROID_NDK_HOME:-${ANDROID_NDK_LATEST_HOME:-}}"
	if [ -z "$NDK" ] || [ ! -f "$NDK/build/cmake/android.toolchain.cmake" ]; then
		echo "set ANDROID_NDK_HOME to an Android NDK" >&2
		exit 1
	fi
	export ANDROID_NDK_HOME="$NDK"
	ABI=arm64-v8a
	API=26
	# the APK's mGBA build (NDK code is position-independent)
	PIC="$DEPS/mgba/build-android-$ABI"
	cmake -S "$DEPS/mgba" -B "$PIC" -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
		-DANDROID_ABI=$ABI -DANDROID_PLATFORM=android-$API "${MGBA_OPTS[@]}" \
		-DCMAKE_C_FLAGS="$CPU_FLAGS"
	cmake --build "$PIC" -j"$(nproc)" --target mgba zlibstatic
	# (RetroArch for Android names its cores *_libretro_android.so)
	CORE=build/android-$ABI/gba_ds_libretro_android.so
	make -j"$(nproc)" core CC="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android$API-clang" \
		OUT="$(dirname "$CORE")" MGBA_PIC="$PIC" MGBA_BUILD="$PIC" CORE_LIBS=-lm CORE_CPU="$CPU_FLAGS" \
		CORE_NAME="$(basename "$CORE")"
	# (as the Android Gradle plugin strips the APK's libraries)
	"$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" --strip-unneeded "$CORE"
	;;
esac

file "$CORE"
