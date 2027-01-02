#!/bin/bash
# Builds build/host/movie-ref-vba (tools/movie_ref_vba.cpp): the GBA core of VisualBoyAdvance-rr, for
# playing a .vbm movie as it was made (docs/TESTING.md, "Playing a recorded run"). Host only, never shipped.
#   scripts/build-movie-ref-vba.sh 8   build/host/movie-ref-vba8: its other GBA core, which some movies were made on
#                  (tools/movie.py info says when a movie's settings look like it)
#   VBA_RR=COMMIT  of github.com/TASEmulators/vba-rerecording; default: its last (svn480 and later)
set -e
cd "$(dirname "$0")/.."
COMMIT=${VBA_RR:-4526341}
DIR=deps/vba-rerecording
[ -d "$DIR" ] || git clone -q --filter=blob:none --no-checkout https://github.com/TASEmulators/vba-rerecording "$DIR"
git -C "$DIR" checkout -qf "$COMMIT"
CORE=${1:-7} OUT=movie-ref-vba MORE="-DUSE_GBA_CORE_V7"
[ "$CORE" = 8 ] && OUT=movie-ref-vba8 MORE="-DVBA_V8 -I$DIR/src/gba"
rm -rf "$DIR/build"
mkdir -p "$DIR/build" build/host
# (USE_GBA_CORE_V7: what most of its Windows releases, the ones movies were made on, are built with. Wrapping and
# aliasing are asked for: the core is from 2004 and leans on both)
FLAGS="-O2 -w -fpermissive -std=gnu++11 -include cstring -include cstdlib -fwrapv -fno-strict-aliasing $MORE -DUSE_GB_CORE_V7 -DHAVE_STDINT_H -DFINAL_VERSION -DC_CORE -DSDL"
SRCS="$(cd "$DIR/src" && ls gba/*.cpp | grep -v remote) common/System.cpp common/SystemGlobals.cpp common/Util.cpp common/unzip.cpp"
export FLAGS DIR
# (two jumps past a variable's start, which today's compilers refuse)
sed -i 's/^\(\s*\)bool8 ub = /\1bool8 ub; ub = /; s/^\(\s*\)bool wasPlayingMovie = /\1bool wasPlayingMovie; wasPlayingMovie = /' "$DIR/src/gba/V7/GBA.cpp" "$DIR/src/gba/V8/GBA.cpp"
# (each read of the buttons said, with where it's from: movie_readers.h)
sed -s -i 's/systemCounters\.lagged = false;/systemCounters.lagged = false, gbaKeyRead();/; 1s/^/void gbaKeyRead();\n/' "$DIR/src/gba/V7/GBAMemory.cpp" "$DIR/src/gba/V8/GBAMemory.cpp"
# shellcheck disable=SC2086
printf '%s\n' $SRCS | xargs -P "$(nproc)" -I{} sh -c 'g++ $FLAGS -c "$DIR/src/$1" -o "$DIR/build/$(echo "$1" | tr / _).o"' _ {}
gcc -O2 -w -c "$DIR/src/common/memgzio.c" -o "$DIR/build/memgzio.o"
# shellcheck disable=SC2086
g++ $FLAGS -I"$DIR/src" -o "build/host/$OUT" tools/movie_ref_vba.cpp "$DIR"/build/*.o -lpng -lz
echo "built build/host/$OUT (vba-rerecording $COMMIT)"
