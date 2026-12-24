/* Fits a recorded run (a TAS) to GBA DS's emulator. docs/TESTING.md, "Playing a recorded run".
 *
 * usage: movie-sync ROM REF OUT [--drop=N] [--watch=ADDR[,ADDR...]] [--save=FILE]
 *   REF    what tools/movie_ref.c wrote as the run played on the emulator it was made on: a line per
 *          frame, whether the game left the buttons unread (1: a lag frame), the keys held as hex, and the
 *          bytes watched
 *   OUT    the keys for this emulator, a hex number per frame (tools/movie.py makes scripts of them)
 *   --drop=N   frames at the start of REF that GBA DS doesn't play (the BIOS's own intro)
 *   --watch    the bytes REF has: the places the run goes through are compared, in order, and written to
 *              OUT.places (the frame here, the bytes): where to look for a moment (tools/harvest.py)
 *   --save=FILE the battery save it starts with, written to as the game saves (give a copy). None: a new
 *              cartridge, all FF. BizHawk before 2.3 had new ones all 00, and a game can tell
 * HARNESS_BIOS=FILE: with that GBA BIOS, as the harness. Not needed: the built-in one has done as well, and
 * its states load in any case.
 *
 * Two emulators (or two versions of one) take a frame more or less over a load, so keys played frame by
 * frame soon come at the wrong moment. The game itself only knows the times it reads the buttons: each
 * read here gets the keys the same read got there. */
#include "../src/emu.h"

#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/core/interface.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_WATCH 16

static Emu emu;
static bool wasRead;

static void keys_read(void* context) {
	(void) context;
	wasRead = true;
}

typedef struct {
	long frame;
	uint8_t v[MAX_WATCH];
} Place;

typedef struct {
	Place* p;
	int n, cap;
} Places;

/* (a value counts once it has held 20 frames: a load goes through others) */
static void place(Places* l, long frame, const uint8_t* v, int n) {
	static const int HOLD = 20;
	Place* at = l->n ? &l->p[l->n - 1] : NULL;
	if (at && !memcmp(at->v, v, n)) return;
	if (at && frame - at->frame < HOLD) {
		at->frame = frame;
		memcpy(at->v, v, n);
		if (l->n > 1 && !memcmp(l->p[l->n - 2].v, v, n)) --l->n;
		return;
	}
	if (l->n == l->cap) {
		l->cap = l->cap ? l->cap * 2 : 256;
		l->p = realloc(l->p, l->cap * sizeof(*l->p));
		if (!l->p) exit(1);
	}
	l->p[l->n].frame = frame;
	memcpy(l->p[l->n++].v, v, n);
}

static bool is_brief(const Places* l, int i) {
	return i + 1 < l->n && l->p[i + 1].frame - l->p[i].frame < 40;
}

int main(int argc, char** argv) {
	const char *arg[3] = { NULL }, *save = NULL;
	int nArg = 0, nWatch = 0;
	uint32_t watch[MAX_WATCH];
	long drop = 0;
	for (int i = 1; i < argc; ++i) {
		if (!strncmp(argv[i], "--drop=", 7)) drop = atol(argv[i] + 7);
		else if (!strncmp(argv[i], "--save=", 7)) save = argv[i] + 7;
		else if (!strncmp(argv[i], "--watch=", 8)) {
			for (char* s = argv[i] + 8; *s && nWatch < MAX_WATCH;) {
				watch[nWatch++] = strtoul(s, &s, 0);
				if (*s != ',') break;
				++s;
			}
		} else if (nArg < 3) arg[nArg++] = argv[i];
	}
	if (nArg < 3) {
		fprintf(stderr, "usage: %s ROM REF OUT [--drop=N] [--watch=ADDR[,ADDR...]] [--save=FILE]\n", argv[0]);
		return 1;
	}
	FILE* f = fopen(arg[1], "r");
	if (!f) {
		perror(arg[1]);
		return 1;
	}
	uint16_t* reads = NULL;
	long nReads = 0, cap = 0, frame = 0;
	Places there = { 0 }, here = { 0 };
	char line[256];
	while (fgets(line, sizeof(line), f)) {
		char* s = line;
		long lag = strtol(s, &s, 10);
		uint16_t keys = (uint16_t) strtoul(s, &s, 16);
		uint8_t v[MAX_WATCH] = { 0 };
		for (int i = 0; i < nWatch; ++i) v[i] = (uint8_t) strtoul(s, &s, 16);
		if (frame++ < drop) continue;
		place(&there, frame, v, nWatch);
		if (lag) continue;
		if (nReads == cap) {
			cap = cap ? cap * 2 : 1 << 16;
			reads = realloc(reads, cap * sizeof(*reads));
			if (!reads) return 1;
		}
		reads[nReads++] = keys;
	}
	fclose(f);

	if (getenv("HARNESS_BIOS")) snprintf(emu_bios_path, sizeof(emu_bios_path), "%s", getenv("HARNESS_BIOS"));
	if (!emu_open(&emu, arg[0], save, false)) return 1;
	struct mCoreCallbacks cb = { .keysRead = keys_read };
	emu.core->addCoreCallbacks(emu.core, &cb);
	f = fopen(arg[2], "w");
	if (!f) {
		perror(arg[2]);
		return 1;
	}
	long at = 0, n = 0, limit = frame + frame / 10 + 3600;
	while (at < nReads && n < limit) {
		wasRead = false;
		emu_frame_blind(&emu, reads[at]);
		fprintf(f, "%03x\n", reads[at]);
		if (wasRead) ++at;
		uint8_t v[MAX_WATCH] = { 0 };
		for (int i = 0; i < nWatch; ++i) v[i] = emu_read8(&emu, watch[i]);
		place(&here, ++n, v, nWatch);
	}
	fclose(f);
	if (nWatch) {
		char path[4096];
		snprintf(path, sizeof(path), "%s.places", arg[2]);
		f = fopen(path, "w");
		for (int i = 0; f && i < here.n; ++i) {
			fprintf(f, "%ld", here.p[i].frame);
			for (int b = 0; b < nWatch; ++b) fprintf(f, " %02X", here.p[i].v[b]);
			fputc('\n', f);
		}
		if (f) fclose(f);
	}
	printf("%ld of %ld button reads, %ld frames here, %ld there\n", at, nReads, n, frame - drop);
	if (!nWatch) return at < nReads;
	/* (a place that held for hardly longer than HOLD can count on one side alone: left out) */
	int same = 0, brief = 0, i = 0, j = 0;
	while (i < there.n && j < here.n) {
		if (!memcmp(there.p[i].v, here.p[j].v, nWatch)) ++same, ++i, ++j;
		else if (is_brief(&there, i)) ++brief, ++i;
		else if (is_brief(&here, j)) ++brief, ++j;
		else break;
	}
	printf("%d of %d places the same", same, there.n);
	if (brief) printf(" (%d brief ones on one side left out)", brief);
	printf(i == there.n ? "\n" : ", then:\n");
	for (int w = 0; w < 2 && i < there.n; ++w) {
		const Places* l = w ? &here : &there;
		int k = w ? j : i;
		if (k >= l->n) continue;
		printf(w ? "  here  frame %ld:" : "  there frame %ld:", l->p[k].frame);
		for (int b = 0; b < nWatch; ++b) printf(" %02X", l->p[k].v[b]);
		printf("\n");
	}
	return i < there.n;
}
