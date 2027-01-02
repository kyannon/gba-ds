/* Plays a .vbm movie on the core it was made on, VisualBoyAdvance-rr's, and writes down when the game
 * read the buttons, for tools/movie_sync.c: movie_ref.c's twin. Built by scripts/build-movie-ref-vba.sh
 * against that emulator's own sources, never part of GBA DS.
 *
 * usage: movie-ref-vba BIOS ROM.gba MOVIE.vbm OUT [--after=N] [--shots=N] [--reader=ADDR] [--states=N] [ADDR...]
 *   BIOS     the GBA BIOS, for a movie made with it (others use the emulator's own)
 *   MOVIE    from power-on, with the battery save it carries if it has one (--save-out=FILE writes it out, 32 KB unless --save-size=N, for movie-sync and the app). Its header says how the emulator was set, which changes how long things take
 *   OUT      a line per frame: 1 if the game left the buttons unread, the keys, the byte at each ADDR
 *   --after  frames to play on with nothing held (a movie ends at its last press, before the ending)
 *   --part   of a movie that resets the console: the stretch to write down, from 1 (the ones before it are played first).
 *            --save-out is then the battery save that part starts with
 * Built with VBA_V8 (movie-ref-vba8): the emulator's other GBA core, which has no lag reduction and no save setting. */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <unistd.h>
#include <zlib.h>
#include "movie_readers.h"
#include "Port.h"
#include "common/System.h"
#include "common/SystemGlobals.h"
#include "common/Util.h"
#include "common/movie.h"
#include "common/vbalua.h"
#include "gba/GBA.h"
#include "gba/GBAGlobals.h"
#include "gba/Flash.h"
#include "gba/EEprom.h"
#include "gba/RTC.h"

/* ---- the movie, as the core asks for it ---- */
static uint8* input;
static long nFrames, nAll, at;
static long partAt, part = 1, partNow = 1; /* the frame the part written down starts at (--part) */
static const char* saveOut;
static long saveSize;
static uint32 movieId;

static uint16 keys_at(long i) {
	return i < nFrames ? input[i * 2] | input[i * 2 + 1] << 8 : 0;
}
bool VBAMovieIsActive() { return true; }
bool VBAMovieIsLoading() { return false; }
bool VBAMovieIsPlaying() { return true; }
bool VBAMovieIsRecording() { return false; }
bool VBAMovieIsXorInput() { return false; }
bool VBAMovieIsResetSignaled() { return false; }
bool VBAMovieSwitchToPlaying() { return true; }
uint32 VBAMovieGetId() { return movieId; }
uint32 VBAMovieGetFrameCounter() { return at; }
double VBAMovieGetFrameRate() { return 16777216.0 / 280896.0; }
uint32 VBAMovieGetLastErrorInfo() { return 0; }
void VBAMovieRead(int i, bool) { movieButtons[i] = i ? 0 : keys_at(at) & 0x3FF; }
uint16 VBAMovieGetNextInputOf(int i, bool) { return i ? 0 : keys_at(at); }
void VBAMovieWrite(int, bool) {}
void VBAMovieUpdateState() {}
void VBAUpdateButtonPressDisplay() {}
void VBAUpdateFrameCountDisplay() {}
int VBAMovieFreeze(uint8**, uint32*) { return 0; }
int VBAMovieUnfreeze(const uint8*, uint32) { return 0; }

/* (movies of before 2008 only have the older mark, 0x400 on the frame after: movie.cpp fix_movie_old_reset) */
static bool resets(long i) { return i && ((keys_at(i) & 0x800) || (keys_at(i + 1) & 0x400)); }

static void save_out() {
	if (!saveOut) return;
	FILE* so = fopen(saveOut, "wb");
	if (!so) return;
	/* (a game's EEPROM or its SRAM / flash, whichever it has) */
	if (eepromInUse) fwrite(eepromData, 1, saveSize ? saveSize : eepromSize, so);
	else fwrite(flashSaveMemory, 1, saveSize ? saveSize : 0x8000, so);
	fclose(so);
	fprintf(stderr, "starts from a battery save: written to %s\n", saveOut);
}

/* (called as frame `at` begins, its buttons read, as the emulator's own does) */
void VBAMovieResetIfRequested() {
	if (!resets(at)) return;
	if (++partNow == part) partAt = at, save_out();
	CPUReset();
}

/* ---- the frame's end: the passes that read the buttons (movie_readers.h), and the bytes watched ---- */
void gbaKeyRead() { readers_read(reg[15].I); } /* (called by GBAMemory.cpp: build-movie-ref-vba.sh) */

static FILE* out;
static uint32 watch[32];
static int nWatch;
static long shots; /* a picture every so many frames (--shots), to see what the movie does there */
static const char* outPath;
extern u8* pix;
extern int systemRedShift, systemGreenShift, systemBlueShift;

static void shot() {
	char path[4096];
	snprintf(path, sizeof(path), "%s.%07u.ppm", outPath, (unsigned) (at - partAt));
	FILE* f = fopen(path, "wb");
	if (!f) return;
	fprintf(f, "P6\n240 160\n255\n");
	for (int y = 0; y < 160; ++y)
		for (int x = 0; x < 240; ++x) {
			uint32 c = ((uint32*) pix)[(y + 1) * 241 + x];
			uint8 p[3] = { (uint8) (c >> systemRedShift << 3), (uint8) (c >> systemGreenShift << 3), (uint8) (c >> systemBlueShift << 3) };
			fwrite(p, 1, 3, f);
		}
	fclose(f);
}

/* the game's state, as far as another emulator needs it (movie_sync.c puts it in one of its own) */
static void state() {
	static VbaState s;
	for (int i = 0; i < 15; ++i) s.r[i] = reg[i].I;
	s.r[15] = armNextPC;
	s.cpsr = (reg[16].I & 0x40) | N_FLAG << 31 | Z_FLAG << 30 | C_FLAG << 29 | V_FLAG << 28 | (armIrqEnable ? 0 : 0x80) | (armState ? 0 : 0x20) | (armMode & 0x1F);
	s.spsr = reg[17].I;
	/* (the mode the CPU is in has its r13 and r14 in reg[13] and [14], not in its own place) */
	int mode = armMode & 0x1F;
	bool usr = mode == 0x10 || mode == 0x1F;
	s.usr[0] = reg[usr ? 13 : R13_USR].I, s.usr[1] = reg[usr ? 14 : R14_USR].I;
	s.irq[0] = reg[mode == 0x12 ? 13 : R13_IRQ].I, s.irq[1] = reg[mode == 0x12 ? 14 : R14_IRQ].I, s.irq[2] = reg[mode == 0x12 ? 17 : SPSR_IRQ].I;
	s.svc[0] = reg[mode == 0x13 ? 13 : R13_SVC].I, s.svc[1] = reg[mode == 0x13 ? 14 : R14_SVC].I, s.svc[2] = reg[mode == 0x13 ? 17 : SPSR_SVC].I;
	memcpy(s.io, ioMem, sizeof(s.io));
	memcpy(s.pal, paletteRAM, sizeof(s.pal));
	memcpy(s.oam, oam, sizeof(s.oam));
	memcpy(s.vram, vram, sizeof(s.vram));
	memcpy(s.iwram, internalRAM, sizeof(s.iwram));
	memcpy(s.ewram, workRAM, sizeof(s.ewram));
	states_write(at - partAt, 1, flashSaveMemory, flashSize, &s, sizeof(s));
}

void VBAMovieAfterEmulation() {
	if (partNow != part) {
		readers_frame();
		++at;
		return;
	}
	if (shots && (at - partAt) % shots == 0) shot();
	fprintf(out, "%d %03x", readers_frame(), keys_at(at) & 0x3FF);
	for (int i = 0; i < nWatch; ++i) fprintf(out, " %02X", CPUReadByte(watch[i]));
	fputc('\n', out);
	/* (not in the middle of a BIOS call, what the interrupt goes back to, unless --bios-states: movie_sync.c puts the
	 * game back in its own BIOS's wait) */
	uint32 to = READ32LE(((u32*) &internalRAM[0x7F9C]));
	if ((to >= 0x02000000 || states.bios) && states_due(outPath, at - partAt, armNextPC)) state();
	++at;
}

/* ---- the rest of the emulator: no Lua, picture or sound ---- */
void CallRegisteredLuaFunctions(LuaCallID) {}
void CallRegisteredLuaMemHook(unsigned int, int, unsigned int, LuaMemHookType) {}
void VBALuaFrameBoundary() {}
int VBALuaRunning() { return 0; }
int VBALuaUsingJoypad(int) { return 0; }
int VBALuaReadJoypad(int) { return 0; }

int systemSpeed, systemRedShift = 19, systemGreenShift = 11, systemBlueShift = 3, systemColorDepth = 32;
int systemDebug, systemVerbose, systemFrameSkip, systemSaveUpdateCounter, systemCartridgeType = IMAGE_GBA;
bool systemSoundOn;
void (*dbgOutput)(const char*, u32);
u16 systemColorMap16[0x10000], systemGbPalette[24];
u32 systemColorMap32[0x10000];
int gbBorderOn;
extern const int32 gbPixBufferSize = 0;

void log(const char*, ...) {}
void systemMessage(int, const char* f, ...) {
	va_list a;
	va_start(a, f);
	vfprintf(stderr, f, a);
	va_end(a);
	fputc('\n', stderr);
}
void systemScreenMessage(const char*, int, int, const char*) {}
void systemRefreshScreen() {}
void systemRenderFrame() {}
int systemScreenCapture(int n) { return n; }
int systemGetDefaultJoypad() { return 0; }
bool systemReadJoypads() { return true; }
u32 systemGetOriginalJoypad(int, bool) { return 0; }
bool systemSoundInit() { return true; }
void systemSoundShutdown() {}
void systemSoundPause() {}
void systemSoundResume() {}
void systemSoundWriteToBuffer() {}
bool systemSoundAppliesDSP() { return false; }
u32 systemGetClock() { return 0; }
void systemShowSpeed(int) {}
void systemFrame() {}
int systemFramesToSkip() { return 0; }
bool systemIsRunningGBA() { return true; }
bool systemIsPaused() { return false; }
void systemSetPause(bool) {}
bool systemPausesNextFrame() { return false; }

static uint32 le32(const uint8* p) {
	return p[0] | p[1] << 8 | p[2] << 16 | (uint32) p[3] << 24;
}

int main(int argc, char** argv) {
	const char* arg[4] = { 0 };
	int nArg = 0;
	long after = 0;
	for (int i = 1; i < argc; ++i) {
		if (!strncmp(argv[i], "--after=", 8)) after = atol(argv[i] + 8);
		else if (readers_option(argv[i]) || states_option(argv[i])) continue;
		else if (!strncmp(argv[i], "--save-out=", 11)) saveOut = argv[i] + 11;
		else if (!strncmp(argv[i], "--save-size=", 12)) saveSize = atol(argv[i] + 12);
		else if (!strncmp(argv[i], "--part=", 7)) part = atol(argv[i] + 7);
		else if (!strncmp(argv[i], "--shots=", 8)) shots = atol(argv[i] + 8);
		else if (nArg < 4) arg[nArg++] = argv[i];
		else if (nWatch < 32) watch[nWatch++] = strtoul(argv[i], NULL, 0);
	}
	if (nArg < 4) {
		fprintf(stderr, "usage: %s BIOS ROM.gba MOVIE.vbm OUT [--after=N] [--part=N] [--shots=N] [--reader=ADDR] [ADDR...]\n", argv[0]);
		return 1;
	}
	FILE* f = fopen(arg[2], "rb");
	if (!f) {
		perror(arg[2]);
		return 1;
	}
	fseek(f, 0, SEEK_END);
	long n = ftell(f);
	rewind(f);
	uint8* d = (uint8*) malloc(n);
	if (n < 0x40 || !d || fread(d, 1, n, f) != (size_t) n || memcmp(d, "VBM\x1a", 4)) {
		fprintf(stderr, "%s: not a .vbm movie\n", arg[2]);
		return 1;
	}
	fclose(f);
	uint32 start = le32(d + 0x3C);
	if ((d[0x14] & 1) || !(d[0x16] & 1) || d[0x15] != 1 || start > (uint32) n) {
		fprintf(stderr, "%s: only a one-player GBA movie from power-on or a battery save can be played\n", arg[2]);
		return 1;
	}
	movieId = le32(d + 8);
	input = d + start;
	nFrames = le32(d + 0x0C);
	if (nFrames > (n - (long) start) / 2) nFrames = (n - (long) start) / 2;
	nAll = nFrames + after;
	long p = 1;
	for (long i = 1; i < nFrames; ++i)
		if (resets(i) && p++ == part) {
			nAll = i;
			break;
		}
	if (p < part) {
		fprintf(stderr, "%s: it has %ld part%s\n", arg[2], p, p > 1 ? "s" : "");
		return 1;
	}

	/* as movie.cpp SetPlayEmuSettings and the Windows program's winFileRun set it up */
	uint8 opt = d[0x17];
	useBios = opt & 1;
	skipBios = (opt & 2) != 0;
#ifndef VBA_V8
	memLagTempEnabled = !(opt & 0x10);
	sramInitFix = (opt & 0x80) != 0;
#endif
	soundQuality = 1;
	useOldFrameTiming = false;
	if (!CPULoadRom(arg[1])) return 1;
	flashSetSize(le32(d + 0x1C) == 0x20000 ? 0x20000 : 0x10000);
	rtcEnable((opt & 4) != 0);
	cpuSaveType = le32(d + 0x18);
	CPUInit();
	bool wantBios = useBios;
	if (systemLoadBIOS(arg[0], wantBios) != wantBios) {
		fprintf(stderr, "%s: the movie needs the GBA BIOS\n", arg[0]);
		return 1;
	}
	CPUReset();
	/* (a movie "from SRAM": as movie.cpp, a reset and then the battery save it has, gzipped, in the emulator's own form) */
	if (d[0x14] & 2) {
		FILE* sf = fopen(arg[2], "rb");
		uint32 from = le32(d + 0x38);
		if (!sf || fseek(sf, from, SEEK_SET) || lseek(fileno(sf), from, SEEK_SET) < 0) return 1;
		gzFile gz = utilGzReopen(dup(fileno(sf)), "rb");
		if (!gz || !CPUReadBatteryFromStream(gz)) {
			fprintf(stderr, "%s: its battery save can't be read\n", arg[2]);
			return 1;
		}
		utilGzClose(gz);
		fclose(sf);
		if (part == 1) save_out();
	}
	systemCounters.lagged = systemCounters.laggedLast = true;
	fprintf(stderr, "BIOS file %d, its intro skipped %d, lag reduction %d, new save %s, clock %d, save type %d, flash %X, %ld frames\n",
	        wantBios, skipBios, (opt & 0x10) != 0, opt & 0x80 ? "FF" : "00", (opt & 4) != 0, (int) cpuSaveType, (int) flashSize, nFrames);
	outPath = arg[3];
	for (int i = 0; i < 0x10000; ++i)
		systemColorMap32[i] = (i & 31) << systemRedShift | (i >> 5 & 31) << systemGreenShift | (i >> 10 & 31) << systemBlueShift;
	out = fopen(arg[3], "w");
	if (!out) {
		perror(arg[3]);
		return 1;
	}
	while (at < nAll) theEmulator.emuCount = 250000, CPULoop(250000);
	fclose(out);
	readers_list(at - partAt);
	return 0;
}
