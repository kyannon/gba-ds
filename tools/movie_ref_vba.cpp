/* Plays a .vbm movie on the core it was made on, VisualBoyAdvance-rr's, and writes down when the game
 * read the buttons, for tools/movie_sync.c: movie_ref.c's twin. Built by scripts/build-movie-ref-vba.sh
 * against that emulator's own sources, never part of GBA DS.
 *
 * usage: movie-ref-vba BIOS ROM.gba MOVIE.vbm OUT [--after=N] [ADDR...]
 *   BIOS     the GBA BIOS, for a movie made with it (others use the emulator's own)
 *   MOVIE    from power-on. Its header says how the emulator was set, which changes how long things take
 *   OUT      a line per frame: 1 if the game left the buttons unread, the keys, the byte at each ADDR
 *   --after  frames to play on with nothing held (a movie ends at its last press, before the ending) */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include "Port.h"
#include "common/System.h"
#include "common/SystemGlobals.h"
#include "common/Util.h"
#include "common/movie.h"
#include "common/vbalua.h"
#include "gba/GBA.h"
#include "gba/GBAGlobals.h"
#include "gba/Flash.h"
#include "gba/RTC.h"

/* ---- the movie, as the core asks for it ---- */
static uint8* input;
static long nFrames, nAll, at;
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
void VBAMovieResetIfRequested() {}
void VBAMovieUpdateState() {}
void VBAUpdateButtonPressDisplay() {}
void VBAUpdateFrameCountDisplay() {}
int VBAMovieFreeze(uint8**, uint32*) { return 0; }
int VBAMovieUnfreeze(const uint8*, uint32) { return 0; }

/* ---- the frame's end: whether it was a lag frame, and the bytes watched ---- */
static FILE* out;
static uint32 watch[32];
static int nWatch;

void VBAMovieAfterEmulation() {
	fprintf(out, "%d %03x", systemCounters.laggedLast ? 1 : 0, keys_at(at) & 0x3FF);
	for (int i = 0; i < nWatch; ++i) fprintf(out, " %02X", CPUReadByte(watch[i]));
	fputc('\n', out);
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
		else if (nArg < 4) arg[nArg++] = argv[i];
		else if (nWatch < 32) watch[nWatch++] = strtoul(argv[i], NULL, 0);
	}
	if (nArg < 4) {
		fprintf(stderr, "usage: %s BIOS ROM.gba MOVIE.vbm OUT [--after=N] [ADDR...]\n", argv[0]);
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
	if ((d[0x14] & 3) || !(d[0x16] & 1) || d[0x15] != 1 || start > (uint32) n) {
		fprintf(stderr, "%s: only a one-player GBA movie from power-on can be played\n", arg[2]);
		return 1;
	}
	movieId = le32(d + 8);
	input = d + start;
	nFrames = le32(d + 0x0C);
	if (nFrames > (n - (long) start) / 2) nFrames = (n - (long) start) / 2;
	nAll = nFrames + after;

	/* as movie.cpp SetPlayEmuSettings and the Windows program's winFileRun set it up */
	uint8 opt = d[0x17];
	useBios = opt & 1;
	skipBios = (opt & 2) != 0;
	memLagTempEnabled = !(opt & 0x10);
	sramInitFix = (opt & 0x80) != 0;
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
	systemCounters.lagged = systemCounters.laggedLast = true;
	fprintf(stderr, "BIOS file %d, its intro skipped %d, lag reduction %d, new save %s, clock %d, save type %d, flash %X, %ld frames\n",
	        wantBios, skipBios, !memLagTempEnabled, sramInitFix ? "FF" : "00", (opt & 4) != 0, (int) cpuSaveType, (int) flashSize, nFrames);
	out = fopen(arg[3], "w");
	if (!out) {
		perror(arg[3]);
		return 1;
	}
	while (at < nAll) theEmulator.emuCount = 250000, CPULoop(250000);
	fclose(out);
	return 0;
}
