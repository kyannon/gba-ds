#!/bin/bash
# Builds build/host/movie-ref (tools/movie_ref.c): the mGBA inside a BizHawk release, for playing a
# recorded run as it was made (docs/TESTING.md, "Playing a recorded run"). Host only, never shipped.
#   scripts/build-movie-ref.sh [VERSION]   BizHawk's version, as tools/movie.py info says ("emuVersion";
#                                          default 2.3). Each is kept, as build/host/movie-ref-VERSION
#   BIZ_MGBA=COMMIT                        another commit of github.com/TASEmulators/mgba instead
# For .vbm movies: scripts/build-movie-ref-vba.sh.
set -e
cd "$(dirname "$0")/.."
VER=${1:-2.3}
# (the mGBA each BizHawk release has: its submodule's commit at the release's tag, from 2.3.1 on; before
# that it had mGBA as a built library, and 2.2.2's and 2.3's were found by playing a movie of each.
# 2.2.2's differs from the next commit only in a new cartridge's save, 00 for FF: Zero Mission's run goes
# wrong after 170,000 frames on the other)
case $VER in
1.11.6 | 1.11.7) COMMIT=3343f6c16 ;;
2.1 | 2.1.1) COMMIT=1af4a4539 ;;
2.2 | 2.2.1) COMMIT=c3e9258bc ;;
2.2.2) COMMIT=714e5210 ;;
2.3) COMMIT=c4dfb265 ;;
2.3.1) COMMIT=db0041340ff260424f38772df4f286fc3907c1c8 ;;
2.3.2) COMMIT=5680ababe4f308f2cc6f0f6aa41df230c6989d81 ;;
2.3.3 | 2.4) COMMIT=3c349849e74c85f99b578485d4fbb70aa46e28b9 ;;
2.4.1) COMMIT=4536ce6af06ca80d34fd4c70b54083889b2d74bf ;;
2.4.2) COMMIT=fdfca3c0d3fdf0e8fb7f35f0ffd3a0cf2e86bed6 ;;
2.5 | 2.5.1 | 2.5.2) COMMIT=888473b0038ff999eea52838d35bd0acf8a92fde ;;
2.6) COMMIT=f6f8f550d06e4a75ac82f89994a2795df27f1a27 ;;
2.6.1) COMMIT=a4fd3c9c3bf82857c8f9100ccf081bcbf4349347 ;;
2.6.2) COMMIT=751a87dd3a7b4bdc2b2b00fa89ace69b685529ce ;;
2.6.3 | 2.7) COMMIT=4c313a04bfaf0d50e78377324f5425022668b32e ;;
2.8) COMMIT=7fa585d1f53a12512d086c6e0f8162a25e4ad8e5 ;;
2.9 | 2.9.1) COMMIT=645282a395aac6d7bbd6f80124517bebbe108e57 ;;
2.10) COMMIT=ecfd7c5c110c8eb393570fb2aecea9ae640c9326 ;;
2.11) COMMIT=c2b4af9e63a3aea36b0b9137a201b3cd63af67e7 ;;
2.11.1) COMMIT=94b1578f8545d8ad17bb4036dba908612d5731e2 ;;
*) COMMIT= ;;
esac
COMMIT=${BIZ_MGBA:-$COMMIT}
if [ -z "$COMMIT" ]; then
	echo "BizHawk $VER's mGBA isn't known here: see its mgba submodule at that tag, and give BIZ_MGBA=COMMIT" >&2
	exit 1
fi
DIR=deps/bizhawk-mgba
[ -d "$DIR" ] || git clone -q --filter=blob:none --no-checkout https://github.com/TASEmulators/mgba "$DIR"
git -C "$DIR" cat-file -e "$COMMIT" 2>/dev/null || git -C "$DIR" fetch -q origin "$COMMIT"
git -C "$DIR" checkout -q "$COMMIT"
rm -rf "$DIR/build"
mkdir -p build/host "$DIR/build"
BIZ="$DIR/src/platform/bizhawk"
# (its sources and settings as BizHawk's own makefile has them; a commit before that one had both: CMake)
MAK=$BIZ/base.mak
[ -f "$MAK" ] || MAK=$BIZ/mingw/Makefile
if [ "${VER%.*}" = 1.11 ]; then # (mGBA 0.4: its own layout, as its mingw/Makefile lists it)
	FLAGS="-std=gnu99 -fgnu89-inline -w -fcommon -DRESAMPLE_LIBRARY=RESAMPLE_BLIP_BUF -DHAVE_LOCALTIME_R -DMINIMAL_CORE=2 -DDISABLE_THREADING -DHAVE_LOCALE -DOLD_API"
	SRCS="$(grep -oh -- '\.\./\.\./\.\./[^ ]*\.c' "$MAK" | sed "s#\.\./\.\./\.\.#$DIR/src#" | sort -u) $DIR/src/platform/posix/memory.c"
	sed 's/^\(\s*\)ctx->lagged = FALSE;/&\n\1key_read(\&ctx->cpu);/;/^static void RotationCB/,/^}/s/^.*key_read.*$//;/^static void LightCB/,/^}/s/^.*key_read.*$//' "$BIZ/bizinterface.c" > "$DIR/build/bizinterface.c"
	[ "$(grep -c 'key_read(&ctx' "$DIR/build/bizinterface.c")" = 1 ]
	mkdir -p "$DIR/build/o"
	# shellcheck disable=SC2086
	printf '%s\n' $SRCS | sort -u | xargs -P "$(nproc)" -I{} sh -c 'gcc -O2 $1 -I"$2/src" -I"$2/src/arm" -c "$3" -o "$2/build/o/$(echo "$3" | tr / _).o"' _ "$FLAGS" "$DIR" {}
	# shellcheck disable=SC2086
	gcc -O2 $FLAGS -DBIZINTERFACE="\"$PWD/$DIR/build/bizinterface.c\"" -I"$DIR/src" -I"$DIR/src/arm" \
		-o "build/host/movie-ref-$VER" tools/movie_ref.c "$DIR"/build/o/*.o -lm
elif [ "$VER" != 2.3 ] && [ "${VER#2.1}" = "$VER" -o "${VER#2.1?}" != "$VER" ] && [ "${VER%.*}" != 2.2 ] && [ "$VER" != 2.2 ] && grep -q '^SRCS' "$MAK" 2>/dev/null; then
	FLAGS="-std=gnu99 -w -fcommon -DHAVE_LOCALE -fvisibility=hidden $(grep -oh -- '-D[A-Za-z_0-9=]*' "$MAK" | sort -u | tr '\n' ' ')"
	[ -f "$DIR/src/util/audio-resampler.c" ] || FLAGS="$FLAGS -DRESAMPLE_LIBRARY=RESAMPLE_BLIP_BUF"
	SRCS="$(grep -oh -- '$(ROOT_DIR)/[^ %]*\.c' "$MAK" | sed "s#\$(ROOT_DIR)#$DIR/src#" | grep -v 'platform/\(bizhawk\|windows\)' | sort -u) $DIR/src/platform/posix/memory.c"
	cp "$BIZ/bizinterface.c" "$DIR/build/bizinterface.c"
	# (each read of the buttons said, with where it's from: movie_readers.h)
	sed -i '/^static uint16_t GetKeys/,/^}/s/^\(\s*\)ctx->lagged = \(FALSE\|false\);/&\n\1key_read(ctx->core->cpu);/' "$DIR/build/bizinterface.c"
	grep -q 'key_read(ctx' "$DIR/build/bizinterface.c"
	mkdir -p "$DIR/build/mgba-util" # (a header CMake makes, that one release's checkout lacks)
	[ -f "$DIR/include/mgba-util/dllexports.h" ] || printf '#pragma once\n#define MGBA_EXPORT\n#define MGBA_NO_EXPORT\n' > "$DIR/build/mgba-util/dllexports.h"
	FLAGS="$FLAGS -I$DIR/build"
	# shellcheck disable=SC2086
	printf '%s\n' $SRCS | sort -u | xargs -P "$(nproc)" -I{} sh -c 'gcc -O2 $1 -I"$2/include" -I"$2/src" -c "$3" -o "$2/build/$(echo "$3" | tr / _).o"' _ "$FLAGS" "$DIR" {}
	! grep -q 'overrides->savetype\|dbinfo->savetype' "$BIZ/bizinterface.c" || grep -q 'if (dbinfo)' "$BIZ/bizinterface.c" || FLAGS="$FLAGS -DHAS_OVERRIDES"
	! grep -q BizSetRumbleCallback "$BIZ/bizinterface.c" || FLAGS="$FLAGS -DHAS_RUMBLE_CALLBACK"
	! grep -q BizSetInputCallback "$BIZ/bizinterface.c" || FLAGS="$FLAGS -DHAS_INPUT_CALLBACK"
	! grep -q 'uint32_t\* cycles)' "$BIZ/bizinterface.c" || FLAGS="$FLAGS -DHAS_CYCLES"
	# shellcheck disable=SC2086
	gcc -O2 $FLAGS -DBIZINTERFACE="\"$PWD/$DIR/build/bizinterface.c\"" -I"$DIR/include" -I"$DIR/src" \
		-o "build/host/movie-ref-$VER" tools/movie_ref.c "$DIR"/build/*.o -lm -lpthread
else
	FLAGS="-std=gnu99 -w -fcommon"
	cmake -S "$DIR" -B "$DIR/build" -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_C_FLAGS="$FLAGS" -DLIBMGBA_ONLY=ON -DM_CORE_GB=OFF -DUSE_DEBUGGERS=OFF -DBUILD_LTO=OFF \
		-DBUILD_STATIC=ON -DBUILD_SHARED=OFF -DUSE_EPOXY=OFF >/dev/null 2>&1 || true # (its last step fails on a new CMake, the Makefiles are there)
	make -C "$DIR/build" -j"$(nproc)" >/dev/null
	DEFS=$(grep -rho -- '-D[A-Za-z_0-9="\\.]*' "$DIR/build/CMakeFiles/mgba.dir/flags.make" | sort -u | tr '\n' ' ')
	# (blit: its 16-bit colour table, not wanted here and wrong for this build's 32-bit pixels)
	sed 's/^\tblit(vbuff.*/\t(void) vbuff;/' "$BIZ/bizinterface.c" > "$DIR/build/bizinterface.c"
	# (each read of the buttons said, with where it's from: movie_readers.h)
	sed -i '/^static uint16_t GetKeys/,/^}/s/^\(\s*\)ctx->lagged = \(FALSE\|false\);/&\n\1key_read(ctx->core->cpu);/' "$DIR/build/bizinterface.c"
	grep -q 'key_read(ctx' "$DIR/build/bizinterface.c"
	# shellcheck disable=SC2086
	gcc -O2 $FLAGS $DEFS -DBIZINTERFACE="\"$PWD/$DIR/build/bizinterface.c\"" -DOWN_DEBUGGER -I"$DIR/include" -I"$DIR/src" -I"$DIR/build/include" \
		-o "build/host/movie-ref-$VER" tools/movie_ref.c "$DIR/build/libmgba.a" -lpng -lsqlite3 -lm -lz -lpthread
fi
ln -sf "movie-ref-$VER" build/host/movie-ref
echo "built build/host/movie-ref-$VER (mGBA ${COMMIT:0:8}), build/host/movie-ref now points to it"
