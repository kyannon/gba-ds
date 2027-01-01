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
static bool aside;      /* run on to the next instruction for a state: nothing counts */
static uint32_t nextAt; /* where that instruction is */
void gbaKeyRead() {
	if (!aside) readers_read(g->GBA.cpu_Regs[15]);
}
/* (called by GBA_System.h as it takes an instruction up, all of the one before done: build-movie-ref-other.sh) */
void gbaNext() {
	nextAt = g->GBA.cpu_Regs[15] - (g->GBA.cpu_Thumb_Mode ? 4 : 8);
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
/* Its frames end in the middle of an instruction: a copy of it is run on to the next one, which the state is of, and then
 * the core is put back as it was. */
static bool state(VbaState* s) {
	static uint8_t kept[0x200000];
	auto& e = g->GBA;
	if (e.stopped) return false;
	g->SaveState(kept);
	aside = true, nextAt = 0;
	for (int i = 0; i < 2000 && !nextAt; ++i) e.Single_Step();
	/* (not in the middle of an interrupt, which a game's handler may take in its own mode: then its stack isn't empty. Put
	 * back there, the game doesn't come back from it) */
	const bool ok = nextAt >= 0x02000000 && (e.cpu_Regs[16] & 0x1F) != 0x12 && e.cpu_intr_R13 == 0x03007FA0;
	if (ok) {
		memset(s, 0, sizeof(*s));
		memcpy(s->r, e.cpu_Regs, 15 * 4);
		s->r[15] = nextAt;
		s->cpsr = (e.cpu_Regs[16] & 0xF00000DF) | (e.cpu_Thumb_Mode ? 0x20 : 0);
		s->spsr = e.cpu_Regs[17];
		const int mode = s->cpsr & 0x1F;
		const bool usr = mode == 0x10 || mode == 0x1F;
		s->usr[0] = usr ? e.cpu_Regs[13] : e.cpu_user_R13, s->usr[1] = usr ? e.cpu_Regs[14] : e.cpu_user_R14;
		s->irq[0] = mode == 0x12 ? e.cpu_Regs[13] : e.cpu_intr_R13, s->irq[1] = mode == 0x12 ? e.cpu_Regs[14] : e.cpu_intr_R14;
		s->irq[2] = mode == 0x12 ? e.cpu_Regs[17] : e.cpu_intr_S;
		s->svc[0] = mode == 0x13 ? e.cpu_Regs[13] : e.cpu_spr_R13, s->svc[1] = mode == 0x13 ? e.cpu_Regs[14] : e.cpu_spr_R14;
		s->svc[2] = mode == 0x13 ? e.cpu_Regs[17] : e.cpu_spr_S;
		/* the registers movie_sync.c takes: the screen's, the buttons' and the interrupts' */
		auto put = [s](int at, uint32_t v) { s->io[at] = (uint8_t) v, s->io[at + 1] = (uint8_t) (v >> 8); };
		put(0x00, e.ppu_CTRL), put(0x04, e.ppu_STAT | e.ppu_LYC << 8), put(0x06, e.ppu_LY);
		for (int b = 0; b < 4; ++b) put(0x08 + b * 2, e.ppu_BG_CTRL[b]);
		for (int b = 0; b < 4; ++b) put(0x10 + b * 4, e.ppu_BG_X[b]), put(0x12 + b * 4, e.ppu_BG_Y[b]);
		for (int b = 2; b < 4; ++b) {
			const int at = 0x20 + (b - 2) * 16;
			put(at, e.ppu_BG_Rot_A[b]), put(at + 2, e.ppu_BG_Rot_B[b]), put(at + 4, e.ppu_BG_Rot_C[b]), put(at + 6, e.ppu_BG_Rot_D[b]);
			put(at + 8, e.ppu_BG_Ref_X[b]), put(at + 10, e.ppu_BG_Ref_X[b] >> 16);
			put(at + 12, e.ppu_BG_Ref_Y[b]), put(at + 14, e.ppu_BG_Ref_Y[b] >> 16);
		}
		put(0x40, e.ppu_WIN_Hor_0), put(0x42, e.ppu_WIN_Hor_1), put(0x44, e.ppu_WIN_Vert_0), put(0x46, e.ppu_WIN_Vert_1);
		put(0x48, e.ppu_WIN_In), put(0x4A, e.ppu_WIN_Out), put(0x4C, e.ppu_Mosaic);
		put(0x50, e.ppu_Special_FX), put(0x52, e.ppu_Alpha), put(0x54, e.ppu_Bright);
		put(0x130, e.controller_state), put(0x132, e.key_CTRL);
		put(0x200, e.INT_EN), put(0x202, e.INT_Flags), put(0x208, e.INT_Master_On);
		memcpy(s->pal, e.PALRAM, sizeof(s->pal));
		memcpy(s->oam, e.OAM, sizeof(s->oam));
		memcpy(s->vram, e.VRAM, sizeof(s->vram));
		memcpy(s->iwram, e.IWRAM, sizeof(s->iwram));
		memcpy(s->ewram, e.WRAM, sizeof(s->ewram));
	}
	g->LoadState(kept);
	aside = false;
	return ok;
}
static int save_take(uint8_t* to, int most) {
	const int n = (int) g->GBA.Cart_RAM_Length;
	if (!g->GBA.Cart_RAM_Present || n > most) return 0;
	memcpy(to, g->GBA.Cart_RAM, n);
	return n;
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
