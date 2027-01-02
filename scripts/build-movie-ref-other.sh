#!/bin/bash
# Builds build/host/movie-ref-vbanext, movie-ref-gbahawk (tools/movie_ref_other.cpp) or movie-ref-gambatte
# (tools/movie_ref_gambatte.cpp): more of the emulator cores
# recorded runs are made on (docs/TESTING.md, "Playing a recorded run"). Host only, never shipped. Needs clang.
#   scripts/build-movie-ref-other.sh vbanext   BizHawk's VBA-Next (its core was built once, in Nov 2014, for 1.9 to 1.11)
#   scripts/build-movie-ref-other.sh vbanext2  the same as BizHawk 2 has it: built again for 64 bits in June 2017, with GCC
#   scripts/build-movie-ref-other.sh gbahawk   GBAHawk 2.1.0 (.gbmv)
#   scripts/build-movie-ref-other.sh gambatte  BizHawk's Gambatte, for Game Boy and Game Boy Color runs, as 2.4.1 has it
#                                              (GAMBATTE=2.4: another release's)
set -e
cd "$(dirname "$0")/.."
WHAT=${1:?vbanext, vbanext2, gbahawk or gambatte}
mkdir -p build/host
get() { # DIR URL TAG PATHS...: those folders alone
	[ -d "$1" ] || git clone -q --filter=blob:none --no-checkout --depth 1 -b "$3" "$2" "$1"
	git -C "$1" sparse-checkout set --no-cone "${@:4}"
	git -C "$1" checkout -q "$3"
}
case $WHAT in
vbanext | vbanext2)
	V=1.9.1 CC=clang++
	[ "$WHAT" = vbanext2 ] && V=2.2.2 CC=g++
	DIR=deps/bizhawk-$V
	[ "$WHAT" = vbanext2 ] && DIR=deps/bizhawk-vbanext-$V
	get "$DIR" https://github.com/TASEmulators/BizHawk "$V" '/vbanext/*'
	rm -rf "$DIR/build"
	mkdir -p "$DIR/build"
	# (BizHawk's was built with Microsoft's compiler, which works out a jump's timing right to left: the access out of
	# sequence, then the two in sequence, each changing what the next one costs. C++ leaves that open and others go left
	# to right: the game then runs slower, and no run made on it plays. So the order is written out. Version 2's was built
	# with GCC, left to right, and runs made on that one need it so)
	python3 - "$DIR/vbanext/instance.cpp" "$DIR/build/instance.cpp" "$WHAT" <<'PY'
import re, sys
t = open(sys.argv[1], encoding="utf-8").read().replace("__declspec(dllexport)", "")
n = 0
def turn(m):
    global n
    if m[0].count("(") != m[0].count(")") or m[0].startswith("codeTicks"): return m[0]
    n += 1
    return "jumpTicks%s(%s)" % (m[1], m[2])
t = re.sub(r"\(?\(?codeTicksAccessSeq(16|32)\((bus\.armNextPC|address)\)\)?\s*<<\s*1\)?\s*\\?\n?\s*\+\s*codeTicksAccess\((?:bus\.armNextPC|address), BITS_\d\d\)", turn, t)
assert n == 21, n
at = t.index("\n}\n", t.index("INLINE int codeTicksAccessSeq32(u32 address)")) + 3
t = t[:at] + "".join("INLINE int jumpTicks%s(u32 a) { int %s; return x + y; }\n" % ((b,) + (("x = codeTicksAccessSeq%s(a) << 1, y = codeTicksAccess(a, BITS_%s)" if sys.argv[3] == "vbanext2" else "y = codeTicksAccess(a, BITS_%s), x = codeTicksAccessSeq%s(a) << 1") % (b, b),)) for b in ("16", "32")) + t[at:]
# the game's state, as movie_readers.h's VbaState has it
at = t.rindex("EXPORT u32 *GetRegisters(Gigazoid *g)")
t = t[:at] + """struct RefState {
	u32 r[16], cpsr, spsr, usr[2], irq[3], svc[3];
	u8 io[0x400], pal[0x400], oam[0x400], vram[0x18000], iwram[0x8000], ewram[0x40000];
};
EXPORT void ref_state(Gigazoid* g, RefState* s)
{
	reg_pair* reg = g->bus.reg;
	for (int i = 0; i < 15; ++i) s->r[i] = reg[i].I;
	s->r[15] = g->bus.armNextPC;
	s->cpsr = (reg[16].I & 0x40) | (g->N_FLAG ? 1u << 31 : 0) | (g->Z_FLAG ? 1u << 30 : 0) | (g->C_FLAG ? 1u << 29 : 0) | (g->V_FLAG ? 1u << 28 : 0)
	          | (g->armIrqEnable ? 0 : 0x80) | (g->armState ? 0 : 0x20) | (g->armMode & 0x1F);
	s->spsr = reg[17].I;
	int mode = g->armMode & 0x1F;
	bool usr = mode == 0x10 || mode == 0x1F;
	s->usr[0] = reg[usr ? 13 : R13_USR].I, s->usr[1] = reg[usr ? 14 : R14_USR].I;
	s->irq[0] = reg[mode == 0x12 ? 13 : R13_IRQ].I, s->irq[1] = reg[mode == 0x12 ? 14 : R14_IRQ].I, s->irq[2] = reg[mode == 0x12 ? 17 : SPSR_IRQ].I;
	s->svc[0] = reg[mode == 0x13 ? 13 : R13_SVC].I, s->svc[1] = reg[mode == 0x13 ? 14 : R14_SVC].I, s->svc[2] = reg[mode == 0x13 ? 17 : SPSR_SVC].I;
	memcpy(s->io, g->ioMem, sizeof(s->io));
	memcpy(s->pal, g->graphics.paletteRAM, sizeof(s->pal));
	memcpy(s->oam, g->oam, sizeof(s->oam));
	memcpy(s->vram, g->vram, sizeof(s->vram));
	memcpy(s->iwram, g->internalRAM, sizeof(s->iwram));
	memcpy(s->ewram, g->workRAM, sizeof(s->ewram));
}
""" + t[at:]
open(sys.argv[2], "w", encoding="utf-8").write(t)
PY
	F="-O2 -w -std=gnu++11 -fpermissive -fwrapv -fno-strict-aliasing -fms-extensions -fno-access-control -I$DIR/vbanext -Itools"
	# shellcheck disable=SC2086
	$CC $F -DVBANEXT tools/movie_ref_other.cpp "$DIR/build/instance.cpp" "$DIR/vbanext/newstate.cpp" -o "build/host/movie-ref-$WHAT"
	;;
gbahawk)
	DIR=deps/gbahawk-2.1.0
	get "$DIR" https://github.com/alyosha-tas/GBAHawk v2.1.0 '/libHawk/GBAHawk/*'
	rm -rf "$DIR/build"
	mkdir -p "$DIR/build"
	cp "$DIR"/libHawk/GBAHawk/*.h "$DIR"/libHawk/GBAHawk/*.cpp "$DIR/build/"
	echo '#include <cstring>' > "$DIR/build/Memory.h" # (Windows' own)
	sed -i 's/sizeof int32_t \*/sizeof(int32_t) */' "$DIR"/build/*Core.h
	# (each read of the buttons said, with where it's from: movie_readers.h)
	sed -i 's/Is_Lag = false; break;/Is_Lag = false; gbaKeyRead(); break;/; 0,/^#include/s/^#include/void gbaKeyRead();\n#include/' "$DIR/build/GBA_System.h"
	# (and each instruction as it's taken up, and the clock's step, for its states)
	sed -i 's/inline void Single_Step/void Single_Step/; /^\t*void cpu_Decode_\(ARM\|TMB\)()/{n;s/{/{ gbaNext();/}; 0,/^#include/s/^#include/void gbaNext();\n#include/' "$DIR/build/GBA_System.h"
	sed -i 's/inline void GBA_System::Single_Step/void GBA_System::Single_Step/' "$DIR/build/GBA_System.cpp"
	F="-O2 -w -fpermissive -std=gnu++17 -Dprintf_s=snprintf -I$DIR/build -Itools"
	# shellcheck disable=SC2086
	g++ $F -DGBAHAWK tools/movie_ref_other.cpp "$DIR/build/GBA_System.cpp" -o build/host/movie-ref-gbahawk
	;;
gambatte)
	V=${GAMBATTE:-2.4.1}
	DIR=deps/bizhawk-gambatte-$V
	get "$DIR" https://github.com/TASEmulators/BizHawk "$V" '/libgambatte/*'
	rm -rf "$DIR/build"
	cp -r "$DIR/libgambatte" "$DIR/build"
	# (a sizeof only Microsoft's and older compilers take without its brackets)
	sed -i 's/sizeof gambatte::uint_least32_t/sizeof(gambatte::uint_least32_t)/; s/sizeof uint_least32_t/sizeof(uint_least32_t)/' "$DIR/build/src/gambatte.cpp"
	# (and a class used above where it's written)
	python3 - "$DIR/build/src/array.h" <<'PY'
import re, sys
t = open(sys.argv[1], encoding="latin-1").read()
c = re.search(r"class Uncopyable \{.*?\n\};\n", t, re.S)
if c and c.start() > t.index("class SimpleArray"):
    t = t.replace(c[0], "").replace("#include <cstddef>\n", "#include <cstddef>\n" + c[0], 1)
open(sys.argv[1], "w", encoding="latin-1").write(t)
PY
	# shellcheck disable=SC2046
	g++ -O2 -w -fpermissive -std=gnu++11 -fno-exceptions -I"$DIR/build/include" -I"$DIR/build/src" -Itools \
		tools/movie_ref_gambatte.cpp $(find "$DIR/build/src" -name '*.cpp' ! -name cinterface.cpp) -o build/host/movie-ref-gambatte
	;;
*)
	echo "vbanext, vbanext2, gbahawk or gambatte, not $WHAT" >&2
	exit 1
	;;
esac
echo "built build/host/movie-ref-$WHAT"
