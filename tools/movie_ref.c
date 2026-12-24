/* Plays a recorded run (a TAS) on the emulator core it was made on, and writes down when the game read
 * the buttons, for tools/movie_sync.c. Built by scripts/build-movie-ref.sh, against BizHawk's own mGBA
 * and its interface (bizinterface.c, included as it is), never part of GBA DS.
 *
 * usage: movie-ref BIOS ROM.gba KEYS OUT [ADDR...]
 *   KEYS  every frame of the movie (tools/movie.py keys, with no --drop)
 *   OUT   a line per frame: 1 if the game left the buttons unread, the keys, the byte at each ADDR */
#include <stdio.h>
#include <stdlib.h>
#define __declspec(x)
#define TRUE 1
#define FALSE 0
#define mDebuggerEnter ref_debugger_enter /* (this mGBA is built with its own) */
#define VFileOpenFD ref_vfile_open_fd
#include BIZINTERFACE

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
	if (argc < 5) {
		fprintf(stderr, "usage: %s BIOS ROM.gba KEYS OUT [ADDR...]\n", argv[0]);
		return 1;
	}
	long nBios, nRom, frame = 0;
	void* bios = read_file(argv[1], &nBios);
	void* rom = read_file(argv[2], &nRom);
	/* (the BIOS's intro is played whatever the movie says: BizHawk's recordings are deterministic ones) */
	bizctx* ctx = BizCreate(bios, rom, (int) nRom, NULL, 0);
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
		int samples, keys = (int) strtol(line, NULL, 16);
		/* (its clock: from Jan 1, 2010, as the movies' settings have it) */
		int lag = BizAdvance(ctx, (uint16_t) keys, picture, &samples, sound, 1262304000 + (frame * 4389 >> 18), 0, 0, 0, 155);
		fprintf(out, "%d %03x", lag, keys);
		for (int i = 5; i < argc; ++i) fprintf(out, " %02X", BizReadBus(ctx, strtoul(argv[i], NULL, 0)));
		fputc('\n', out);
		++frame;
	}
	fclose(out);
	return 0;
}
