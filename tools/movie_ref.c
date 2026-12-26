/* Plays a recorded run (a TAS) on the emulator core it was made on, and writes down when the game read
 * the buttons, for tools/movie_sync.c. Built by scripts/build-movie-ref.sh, against BizHawk's own mGBA
 * and its interface (bizinterface.c, included as it is), never part of GBA DS.
 *
 * usage: movie-ref BIOS ROM.gba KEYS OUT [--reader=ADDR] [--states=N [--bios-states]] [ADDR...]
 *   KEYS  every frame of the movie (tools/movie.py keys, with no --drop)
 *   OUT   a line per frame: how many passes of the game's main loop read the buttons (0: none; movie_readers.h),
 *         the keys, the byte at each ADDR
 *   --states=N  the game's state every N frames, in OUT.states */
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
		if (readers_option(argv[i]) || states_option(argv[i])) memmove(&argv[i], &argv[i + 1], (argc-- - i) * sizeof(*argv)), --i;
	if (argc < 5) {
		fprintf(stderr, "usage: %s BIOS ROM.gba KEYS OUT [--reader=ADDR] [--states=N [--bios-states]] [ADDR...]\n", argv[0]);
		return 1;
	}
	long nBios, nRom, frame = 0;
	void* bios = read_file(argv[1], &nBios);
	void* rom = read_file(argv[2], &nRom);
	/* (the BIOS's intro is played whatever the movie says: BizHawk's recordings are deterministic ones) */
#ifdef HAS_OVERRIDES /* (from BizHawk 2.6.3 on it reads them: its own defaults, all of them mGBA's choice) */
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
	FILE* in = fopen(argv[3], "r");
	FILE* out = fopen(argv[4], "w");
	if (nBios != 16384 || !ctx || !in || !out) {
		fprintf(stderr, "can't start\n");
		return 1;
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
		struct mCore* core = ctx->core;
		if (states_due(argv[4], frame, ((struct ARMCore*) core->cpu)->gprs[15])) {
			size_t n = core->stateSize(core);
			void *st = calloc(1, n), *save = NULL;
			size_t saveN = core->savedataClone(core, &save);
			if (st && core->saveState(core, st)) states_write(frame, 0, save, save ? saveN : 0, st, n);
			free(st);
			free(save);
		}
		++frame;
	}
	fclose(out);
	readers_list(frame);
	return 0;
}
