/* Plays a recorded run on two more of the emulator cores runs are made on, as movie_ref.c does on BizHawk's
 * mGBA (its header says what KEYS, OUT and the options are). Built by scripts/build-movie-ref-other.sh, with one
 * core at a time, never part of GBA DS:
 *   VBANEXT  BizHawk's VBA-Next (its GBA core up to 1.11, and a choice until 2.x)
 *   GBAHAWK  GBAHawk's own (.gbmv)
 *
 * usage: movie-ref-CORE BIOS ROM.gba KEYS OUT [--skip-bios] [--reader=ADDR] [--shots=N] [--states=N [--bios-states]] [ADDR...]
 *   --states     VBA-Next only
 *   --skip-bios  VBA-Next: the movie's own setting (tools/movie.py info: SkipBios) */
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "movie_readers.h"

static uint8_t* rom;
static long nRom;
static uint8_t* bios;
static uint32_t picture[240 * 160];

#ifdef VBANEXT
#include "instance.h"
class Gigazoid;
extern "C" {
Gigazoid* Create();
int LoadRom(Gigazoid*, const uint8_t*, uint32_t, const uint8_t*, uint32_t, const FrontEndSettings*);
int FrameAdvance(Gigazoid*, int, uint32_t*, int16_t*, int*, uint32_t*);
int SaveRamSize(Gigazoid*);
int SaveRamSave(Gigazoid*, char*, int);
void GetMemoryAreas(Gigazoid*, MemoryAreas*);
uint8_t SystemBusRead(Gigazoid*, uint32_t);
uint32_t* GetRegisters(Gigazoid*);
void SetPadCallback(Gigazoid*, void (*)());
void ref_state(Gigazoid*, VbaState*);
}
static Gigazoid* g;
static uint32_t colours[0x10000];
static void pad_read() {
	readers_read(GetRegisters(g)[15]);
}
static bool start(bool skipBios) {
	/* (as VBANext.cs: the game database has nothing on most games, and the clock doesn't run by itself) */
	static FrontEndSettings s = {};
	s.flashSize = 0x10000, s.skipBios = skipBios;
	s.RTCyear = 10, s.RTCmonth = 0, s.RTCmday = 1, s.RTCwday = 5;
	for (uint32_t c = 0; c < 0x10000; ++c) colours[c] = (c & 0x1F) << 3 | (c >> 5 & 0x1F) << 11 | (c >> 10 & 0x1F) << 19;
	g = Create();
	if (!g || !LoadRom(g, rom, (uint32_t) nRom, bios, 0x4000, &s)) return false;
	SetPadCallback(g, pad_read);
	return true;
}
static void frame_run(int keys) {
	static int16_t sound[65536];
	int samples;
	FrameAdvance(g, keys & 0x3FF, picture, sound, &samples, colours);
}
static uint8_t read_byte(uint32_t at) {
	return SystemBusRead(g, at);
}
static bool state(VbaState* s) {
	ref_state(g, s);
	return true;
}
static int save_take(uint8_t* to, int most) {
	const int n = SaveRamSize(g);
	return n <= most && SaveRamSave(g, (char*) to, n) ? n : 0;
}
#endif

#ifdef GBAHAWK
#include "GBAHawk.h"
#include "Core.h"
static GBAHawk::GBACore* g;
void gbaKeyRead() {
	readers_read(g->GBA.cpu_Regs[15]);
}
/* the save library named first in the ROM (Super Monkey Ball Jr. has three) */
static const char* save_library() {
	static const char* const names[] = { "SRAM_", "EEPROM", "FLASH1M", "FLASH512", "FLASH_V" };
	for (long i = 0; i + 8 < nRom; i += 4)
		for (const char* n : names)
			if (!memcmp(rom + i, n, strlen(n))) return n;
	return "";
}
static bool start(bool) {
	/* (as GBAHawk.cs: past the ROM, the bus's own values) */
	static uint8_t whole[0x6000000], save[0x20000];
	memcpy(whole, rom, nRom);
	long from = nRom & 0xF000000;
	if (nRom > from) from += 0x1000000;
	for (long i = 0; from + i < 0x6000000; i += 2) whole[from + i] = (uint8_t) ((i & 0xFF) >> 1), whole[from + i + 1] = (uint8_t) ((i >> 8 & 0xFF) >> 1);
	memset(save, 0xFF, sizeof(save));
	/* (its save chips: which one by the library's name in the ROM; a 512-byte EEPROM by the game) */
	int mapper = 0, n = 0;
	const char* lib = save_library();
	if (*lib == 'S') mapper = 2, n = 0x8000;
	else if (*lib == 'E') mapper = 4, n = !memcmp(rom + 0xAC, "ALU", 3) ? 0x200 : 0x2000;
	else if (*lib) mapper = 7, n = lib[5] == '1' ? 0x20000 : 0x10000;
	g = new GBAHawk::GBACore();
	g->Load_BIOS(bios);
	g->Load_ROM(whole, (uint32_t) nRom, mapper, 1ull << 32 | 1ull << 40, true);
	if (n) g->Create_SRAM(save, n);
	return true;
}
static void frame_run(int keys) {
	g->FrameAdvance((uint16_t) (~keys & 0x3FF), 0, 0, 0, true, true);
	g->GetVideo(picture);
}
static uint8_t read_byte(uint32_t at) {
	return g->GetSysBus(at);
}
static bool state(VbaState*) {
	return false; /* (its frames end in the middle of an instruction) */
}
static int save_take(uint8_t*, int) {
	return 0;
}
#endif

static uint8_t* read_file(const char* path, long* n) {
	FILE* f = fopen(path, "rb");
	if (!f) {
		perror(path);
		exit(1);
	}
	fseek(f, 0, SEEK_END);
	*n = ftell(f);
	rewind(f);
	uint8_t* b = (uint8_t*) malloc(*n);
	if (!b || fread(b, 1, *n, f) != (size_t) *n) exit(1);
	fclose(f);
	return b;
}

int main(int argc, char** argv) {
	long shots = 0, nBios, frame = 0;
	bool skip = false;
	for (int i = 1; i < argc; ++i) {
		bool ours = readers_option(argv[i]) || states_option(argv[i]);
		if (!strncmp(argv[i], "--shots=", 8)) shots = atol(argv[i] + 8), ours = true;
		if (!strcmp(argv[i], "--skip-bios")) ours = skip = true;
		if (ours) memmove(&argv[i], &argv[i + 1], (argc-- - i) * sizeof(*argv)), --i;
	}
	if (argc < 5) {
		fprintf(stderr, "usage: %s BIOS ROM.gba KEYS OUT [--skip-bios] [--reader=ADDR] [--shots=N] [ADDR...]\n", argv[0]);
		return 1;
	}
	bios = read_file(argv[1], &nBios);
	rom = read_file(argv[2], &nRom);
	FILE *in = fopen(argv[3], "r"), *out = fopen(argv[4], "w");
	if (nBios != 0x4000 || !in || !out || !start(skip)) {
		fprintf(stderr, "can't start\n");
		return 1;
	}
	char line[64];
	while (fgets(line, sizeof(line), in)) {
		int keys = (int) strtol(line, NULL, 16);
		frame_run(keys);
		fprintf(out, "%d %03x", readers_frame(), keys);
		for (int i = 5; i < argc; ++i) fprintf(out, " %02X", read_byte(strtoul(argv[i], NULL, 0)));
		fputc('\n', out);
		if (shots && frame % shots == 0) {
			char path[4096];
			snprintf(path, sizeof(path), "%s.%07ld.ppm", argv[4], frame);
			if (FILE* f = fopen(path, "wb")) {
				fprintf(f, "P6\n240 160\n255\n");
				for (uint32_t c : picture) {
					uint8_t p[3] = { (uint8_t) (c >> 16), (uint8_t) (c >> 8), (uint8_t) c };
					fwrite(p, 1, 3, f);
				}
				fclose(f);
			}
		}
		static VbaState s;
		static uint8_t save[0x20000];
		if (states.every && frame >= states.due && state(&s) && states_due(argv[4], frame, s.r[15])) states_write(frame, 1, save, save_take(save, sizeof(save)), &s, sizeof(s));
		++frame;
	}
	fclose(out);
	readers_list(frame);
	return 0;
}
