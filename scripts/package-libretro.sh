#!/bin/bash
# The libretro core's release zips (CLAUDE.md, Release), in dist/:
#
#   scripts/package-libretro.sh linux-aarch64        build (scripts/build-libretro.sh aarch64) and zip
#   scripts/package-libretro.sh linux-x86_64         build (scripts/build-libretro.sh host) and zip
#   scripts/package-libretro.sh android-arm64 SO     zip SO: the Android workflow's
#                                                   gba_ds_libretro_android.so (the run's artifact)
#
# -> dist/gba_ds_libretro-v<VERSION>-<platform>.zip, holding the core (named as
# RetroArch on that platform expects), dist/libretro/README.txt and, for
# linux-aarch64 (ROCKNIX), dist/libretro/add-gba-ds-core.sh. Prints the core's
# SHA-256 and the zip's, for the release notes.
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"
VERSION=$(cat VERSION)
PLATFORM="${1:-}"
case "$PLATFORM" in
linux-aarch64)
	scripts/build-libretro.sh aarch64
	SO=build/aarch64-linux-gnu/gba_ds_libretro.so
	;;
linux-x86_64)
	scripts/build-libretro.sh host
	SO=build/host/gba_ds_libretro.so
	;;
android-arm64)
	SO="${2:-}"
	if [ -z "$SO" ] || [ ! -f "$SO" ]; then
		echo "usage: scripts/package-libretro.sh android-arm64 PATH/gba_ds_libretro_android.so" >&2
		exit 1
	fi
	;;
*)
	echo "usage: scripts/package-libretro.sh linux-aarch64|linux-x86_64|android-arm64 [SO]" >&2
	exit 1
	;;
esac

WORK="$ROOT/build/libretro-pkg/$PLATFORM"
rm -rf "${WORK:?}"
mkdir -p "$WORK"
NAME=$(basename "$SO")
cp "$SO" "$WORK/$NAME"
# the host build keeps its symbols for the tests; a release's core doesn't
[ "$PLATFORM" = linux-x86_64 ] && strip "$WORK/$NAME"
cp dist/libretro/README.txt "$WORK/"
[ "$PLATFORM" = linux-aarch64 ] && cp dist/libretro/add-gba-ds-core.sh "$WORK/"
ZIP="gba_ds_libretro-v$VERSION-$PLATFORM.zip"
rm -f "dist/$ZIP"
(cd "$WORK" && zip -q "$ROOT/dist/$ZIP" ./*)
echo "built dist/$ZIP"
(cd "$WORK" && sha256sum "$NAME")
(cd dist && sha256sum "$ZIP")
