# libmgba build options, sourced by build-rocknix.sh (device) and
# setup-host.sh (desktop), so both builds have the same defines.
#
# Not LIBMGBA_ONLY: that switches every dependency off, and .zip ROMs need
# zlib. Frontends and optional libraries are off one by one instead; zlib
# (with minizip) and LZMA (.7z) come from mGBA's bundled copies, so the
# binary needs nothing new on the device. LTO off: the cross toolchain's
# archiver can't index LTO objects.
MGBA_OPTS=(-DLIBMGBA_ONLY=OFF -DBUILD_STATIC=ON -DBUILD_SHARED=OFF -DCMAKE_BUILD_TYPE=Release -DBUILD_LTO=OFF
	-DBUILD_SDL=OFF -DBUILD_QT=OFF -DBUILD_LIBRETRO=OFF -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF
	-DBUILD_PERF=OFF -DBUILD_TEST=OFF -DBUILD_SUITE=OFF -DBUILD_CINEMA=OFF -DBUILD_ROM_TEST=OFF
	-DBUILD_UPDATER=OFF -DBUILD_HEADLESS=OFF -DBUILD_PYTHON=OFF -DUSE_EPOXY=OFF
	-DENABLE_DEBUGGERS=OFF -DENABLE_GDB_STUB=OFF -DUSE_EDITLINE=OFF -DUSE_SQLITE3=OFF -DUSE_ELF=OFF
	-DUSE_LZMA=ON -DUSE_ZLIB=ON -DUSE_PNG=OFF -DUSE_LIBZIP=OFF -DUSE_MINIZIP=OFF -DUSE_FFMPEG=OFF
	-DUSE_LUA=OFF -DUSE_JSON_C=OFF -DUSE_DISCORD_RPC=OFF -DUSE_FREETYPE=OFF -DM_CORE_GB=ON
	-DENABLE_SCRIPTING=OFF -DDISABLE_DEPS=OFF
	-DCMAKE_DISABLE_FIND_PACKAGE_ZLIB=ON -DCMAKE_DISABLE_FIND_PACKAGE_PkgConfig=ON)
MGBA_COMMIT=143adf5   # mGBA master, Oct 2026 (libmgba API with mAudioBuffer)
SDL_BRANCH=release-2.30.x

# Speed patches on mGBA's own sources (third_party/mgba-patches, its README says what each does:
# the same results with fewer instructions), applied in `series` order by mgba_patch after the
# clone. MGBA_PATCHES=0 builds stock mGBA (the patched files go back to MGBA_COMMIT's).
MGBA_PATCHES=${MGBA_PATCHES:-1}

# (macOS has shasum, not sha256sum: Makefile.libretro's macOS build)
mgba_sha256() {
	if command -v sha256sum > /dev/null; then sha256sum; else shasum -a 256; fi
}

# mgba_patch DIR: DIR's mGBA sources as MGBA_PATCHES says. A stamp, DIR/gbads-patches.txt, says which set
# is applied, so a run with the same set does nothing and a changed set starts again from
# MGBA_COMMIT's files (their times change, so make rebuilds what they touch).
mgba_patch() {
	local dir="$1" pdir want have p
	pdir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../third_party/mgba-patches" && pwd)"
	if [ "$MGBA_PATCHES" = 1 ]; then
		want="$(cd "$pdir" && cat series $(cat series) | mgba_sha256 | cut -c1-16)"
	else
		want=none
	fi
	have="$(cat "$dir/gbads-patches.txt" 2>/dev/null || echo none)"
	[ "$want" = "$have" ] && return 0
	if [ "$have" != none ]; then
		git -C "$dir" checkout -q "$MGBA_COMMIT" -- include src
	fi
	if [ "$want" != none ]; then
		for p in $(cat "$pdir/series"); do
			git -C "$dir" apply "$pdir/$p" || { echo "mgba_patch: $p doesn't apply to mGBA $MGBA_COMMIT" >&2; return 1; }
		done
	fi
	echo "$want" > "$dir/gbads-patches.txt"
	echo "mGBA: $( [ "$want" = none ] && echo stock || echo "$(wc -l < "$pdir/series") speed patches") ($MGBA_COMMIT)"
}
