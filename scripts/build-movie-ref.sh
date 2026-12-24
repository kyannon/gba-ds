#!/bin/bash
# Builds build/host/movie-ref (tools/movie_ref.c): the mGBA inside a BizHawk release, for playing a
# recorded run as it was made (docs/TESTING.md, "Playing a recorded run"). Host only, never shipped.
#   BIZ_MGBA=COMMIT  of github.com/TASEmulators/mgba; default: BizHawk 2.3's (June 2018)
set -e
cd "$(dirname "$0")/.."
COMMIT=${BIZ_MGBA:-c4dfb265}
DIR=deps/bizhawk-mgba
[ -d "$DIR" ] || git clone -q --filter=blob:none --no-checkout https://github.com/TASEmulators/mgba "$DIR"
git -C "$DIR" checkout -q "$COMMIT"
FLAGS="-std=gnu99 -w -fcommon"
cmake -S "$DIR" -B "$DIR/build" -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_C_FLAGS="$FLAGS" -DLIBMGBA_ONLY=ON -DM_CORE_GB=OFF -DUSE_DEBUGGERS=OFF -DBUILD_LTO=OFF \
	-DBUILD_STATIC=ON -DBUILD_SHARED=OFF -DUSE_EPOXY=OFF >/dev/null 2>&1 || true # (its last step fails on a new CMake, the Makefiles are there)
make -C "$DIR/build" -j"$(nproc)" >/dev/null
DEFS=$(grep -rho -- '-D[A-Za-z_0-9="\\.]*' "$DIR/build/CMakeFiles/mgba.dir/flags.make" | sort -u | tr '\n' ' ')
mkdir -p build/host
# (blit: its 16-bit colour table, not wanted here and wrong for this build's 32-bit pixels)
sed 's/^\tblit(vbuff.*/\t(void) vbuff;/' "$DIR/src/platform/bizhawk/bizinterface.c" > "$DIR/build/bizinterface.c"
# shellcheck disable=SC2086
gcc -O2 $FLAGS $DEFS -DBIZINTERFACE="\"$PWD/$DIR/build/bizinterface.c\"" -I"$DIR/include" -I"$DIR/src" -I"$DIR/build/include" \
	-o build/host/movie-ref tools/movie_ref.c "$DIR/build/libmgba.a" -lpng -lsqlite3 -lm -lz -lpthread
echo "built build/host/movie-ref (BizHawk's mGBA $COMMIT)"
