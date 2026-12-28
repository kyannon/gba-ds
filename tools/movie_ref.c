/* Plays a recorded run (a TAS) on the emulator core it was made on, and writes down when the game read
 * the buttons, for tools/movie_sync.c. Built by scripts/build-movie-ref.sh, against BizHawk's own mGBA
 * and its interface (bizinterface.c, included as it is), never part of GBA DS.
 *
 * usage: movie-ref BIOS ROM.gba KEYS OUT [--reader=ADDR] [--shots=N] [--states=N [--bios-states]] [--save=FILE] [ADDR...]
 *   KEYS  every frame of the movie (tools/movie.py keys, with no --drop)
 *   OUT   a line per frame: how many passes of the game's main loop read the buttons (0: none; movie_readers.h),
 *         the keys, the byte at each ADDR
 *   --shots=N   a picture every N frames, OUT.FRAME.ppm: whether the movie plays as its author saw it
 *               (black on 2.2.2 and 2.3)
 *   --states=N  the game's state every N frames, in OUT.states
 *   --save=FILE the battery save it starts with, if the file is there, and as the run leaves it: for a movie that
 *               switches the console off and on, played in parts (movie.py keys --part=N) */
#include "movie_readers.h"
#include <stdio.h>
#include <stdlib.h>
#define __declspec(x)
#define TRUE 1
#define FALSE 0
#ifdef OWN_DEBUGGER /* (the oldest ones: this mGBA is built with its own) */
#define mDebuggerEnter ref_debugger_enter
#define VFileOpenFD ref_vfile_open_fd
#endif
static void key_read(void* cpu);
#include BIZINTERFACE
#ifdef OLD_API /* (BizHawk 1.11: mGBA 0.4, the cartridge loaded on its own, its context the emulator's parts themselves) */
#define CONTEXT_CPU(CTX) (&(CTX)->cpu)
static int BizReadBus(bizctx* ctx, uint32_t at) {
	return ctx->cpu.memory.load8(&ctx->cpu, at, NULL);
}
/* (its states aren't today's: written down as VisualBoyAdvance's are, for movie_sync.c to put in one of its own) */
static void old_state(bizctx* ctx, long frame) {
	static VbaState s;
	const struct ARMCore* cpu = &ctx->cpu;
	int mode = cpu->cpsr.packed & 0x1F;
	memcpy(s.r, cpu->gprs, sizeof(s.r));
	s.r[15] -= cpu->cpsr.packed & 0x20 ? 2 : 4;
	s.cpsr = cpu->cpsr.packed, s.spsr = cpu->spsr.packed;
	/* (the mode the CPU is in has its r13, r14 and SPSR in use, not in its bank) */
	bool usr = mode == MODE_USER || mode == MODE_SYSTEM, irq = mode == MODE_IRQ, svc = mode == MODE_SUPERVISOR;
	for (int i = 0; i < 2; ++i) {
		s.usr[i] = usr ? cpu->gprs[13 + i] : cpu->bankedRegisters[BANK_NONE][i];
		s.irq[i] = irq ? cpu->gprs[13 + i] : cpu->bankedRegisters[BANK_IRQ][i];
		s.svc[i] = svc ? cpu->gprs[13 + i] : cpu->bankedRegisters[BANK_SUPERVISOR][i];
	}
	s.irq[2] = irq ? s.spsr : cpu->bankedSPSRs[BANK_IRQ], s.svc[2] = svc ? s.spsr : cpu->bankedSPSRs[BANK_SUPERVISOR];
	memcpy(s.io, ctx->gba.memory.io, sizeof(s.io));
	memcpy(s.pal, ctx->gba.video.palette, sizeof(s.pal));
	memcpy(s.oam, ctx->gba.video.oam.raw, sizeof(s.oam));
	memcpy(s.vram, ctx->gba.video.renderer->vram, sizeof(s.vram));
	memcpy(s.iwram, ctx->gba.memory.iwram, sizeof(s.iwram));
	memcpy(s.ewram, ctx->gba.memory.wram, sizeof(s.ewram));
	states_write(frame, 1, ctx->savedata, BizGetSaveRamSize(ctx), &s, sizeof(s));
}
#else
#define CONTEXT_CPU(CTX) ((struct ARMCore*) (CTX)->core->cpu)
#endif
static void key_read(void* cpu) {
	readers_read(((struct ARMCore*) cpu)->gprs[15]);
}
#ifdef HAS_CYCLES /* (2.11.1) */
static uint32_t cycles;
#define CYCLES , &cycles
#else
#define CYCLES
#endif

#ifdef HAS_INPUT_CALLBACK
static void nothing(void) {}
#endif
#ifdef HAS_RUMBLE_CALLBACK
static void no_rumble(int value) {}
#endif

static long shots; /* --shots */
static void shot(const char* out, long frame, const uint32_t* picture) {
	char path[4096];
	snprintf(path, sizeof(path), "%s.%07ld.ppm", out, frame);
	FILE* f = fopen(path, "wb");
	if (!f) return;
	fprintf(f, "P6\n240 160\n255\n");
	for (int i = 0; i < 240 * 160; ++i) {
		uint8_t p[3] = { (uint8_t) (picture[i] >> 16), (uint8_t) (picture[i] >> 8), (uint8_t) picture[i] };
		fwrite(p, 1, 3, f);
	}
	fclose(f);
}
static int shots_option(const char* arg) {
	return !strncmp(arg, "--shots=", 8) && (shots = atol(arg + 8)) > 0;
}

static const char* save; /* --save */
static int save_option(const char* arg) {
	return !strncmp(arg, "--save=", 7) && (save = arg + 7);
}

static void* read_file(const char* path, long* n) {
	FILE* f = fopen(path, "rb");
	if (!f) {
		perror(path);
		exit(1);
	}
	fseek(f, 0, SEEK_END);
	*n = ftell(f);
	rewind(f);
	void* b = malloc(*n);
	if (!b || fread(b, 1, *n, f) != (size_t) *n) exit(1);
	fclose(f);
	return b;
}

int main(int argc, char** argv) {
	for (int i = 1; i < argc; ++i)
		if (readers_option(argv[i]) || states_option(argv[i]) || shots_option(argv[i]) || save_option(argv[i])) memmove(&argv[i], &argv[i + 1], (argc-- - i) * sizeof(*argv)), --i;
	if (argc < 5) {
		fprintf(stderr, "usage: %s BIOS ROM.gba KEYS OUT [--reader=ADDR] [--shots=N] [--states=N [--bios-states]] [ADDR...]\n", argv[0]);
		return 1;
	}
	long nBios, nRom, frame = 0;
	void* bios = read_file(argv[1], &nBios);
	void* rom = read_file(argv[2], &nRom);
	/* (the BIOS's intro is played whatever the movie says: BizHawk's recordings are deterministic ones) */
#ifdef OLD_API
	bizctx* ctx = BizCreate(bios);
	if (ctx && !BizLoad(ctx, rom, (int) nRom)) ctx = NULL;
#elif defined(HAS_OVERRIDES) /* (from BizHawk 2.6.3 on it reads them: its own defaults, all of them mGBA's choice) */
	static overrideinfo auto_ = { .savetype = -1, .hardware = 0x1F * 128, .idleLoop = 0xFFFFFFFF };
	bizctx* ctx = BizCreate(bios, rom, (int) nRom, &auto_, 0);
#else
	bizctx* ctx = BizCreate(bios, rom, (int) nRom, NULL, 0);
#endif
#ifdef HAS_INPUT_CALLBACK /* (from 2.7 on, called without asking whether there's one) */
	if (ctx) BizSetInputCallback(ctx, nothing);
#endif
#ifdef HAS_RUMBLE_CALLBACK /* (from 2.10 on, the same) */
	if (ctx) BizSetRumbleCallback(ctx, no_rumble);
#endif
#ifdef COLOR_16_BIT /* (its picture's colours, by a table) */
	static uint32_t colours[0x10000];
	for (uint32_t c = 0; c < 0x10000; ++c)
#ifdef COLOR_5_6_5
		colours[c] = (c & 0xF800) << 8 | (c & 0x07E0) << 5 | (c & 0x001F) << 3;
#else
		colours[c] = (c & 0x001F) << 19 | (c & 0x03E0) << 6 | (c & 0x7C00) >> 7;
#endif
	if (ctx) BizSetPalette(ctx, colours);
#endif
	FILE* in = fopen(argv[3], "r");
	FILE* out = fopen(argv[4], "w");
	if (nBios != 16384 || !ctx || !in || !out) {
		fprintf(stderr, "can't start\n");
		return 1;
	}
	FILE* had = save ? fopen(save, "rb") : NULL;
	if (had) {
		fclose(had);
		long n;
		void* b = read_file(save, &n);
		BizPutSaveRam(ctx, b, (int) n);
		free(b);
	}
	static uint32_t picture[240 * 160];
	static int16_t sound[2048 * 2];
	char line[64];
	while (fgets(line, sizeof(line), in)) {
		uint32_t samples;
		int keys = (int) strtol(line, NULL, 16);
		/* (its clock: from Jan 1, 2010, as the movies' settings have it) */
		BizAdvance(ctx, (uint16_t) keys, picture, (void*) &samples, sound, 1262304000 + (frame * 4389 >> 18), 0, 0, 0, 155 CYCLES);
		fprintf(out, "%d %03x", readers_frame(), keys);
		for (int i = 5; i < argc; ++i) fprintf(out, " %02X", BizReadBus(ctx, strtoul(argv[i], NULL, 0)));
		fputc('\n', out);
		if (shots && frame % shots == 0) shot(argv[4], frame, picture);
		if (states_due(argv[4], frame, CONTEXT_CPU(ctx)->gprs[15])) {
#ifdef OLD_API
			old_state(ctx, frame);
#else
			struct mCore* core = ctx->core;
			size_t n = core->stateSize(core);
			void *st = calloc(1, n), *save = NULL;
			size_t saveN = core->savedataClone(core, &save);
			if (st && core->saveState(core, st)) states_write(frame, 0, save, save ? saveN : 0, st, n);
			free(st);
			free(save);
#endif
		}
		++frame;
	}
	fclose(out);
	if (save) {
		int n = 0x20000; /* (all the room there is: not every version says how much of it is used) */
		void* b = calloc(1, n);
		FILE* f = fopen(save, "wb");
		if (b && f) BizGetSaveRam(ctx, b, n), fwrite(b, 1, n, f);
		if (f) fclose(f);
		free(b);
	}
	readers_list(frame);
	return 0;
}
