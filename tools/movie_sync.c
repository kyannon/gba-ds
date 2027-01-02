/* Fits a recorded run (a TAS) to GBA DS's emulator. docs/TESTING.md, "Playing a recorded run".
 *
 * usage: movie-sync ROM REF OUT [--drop=N] [--watch=ADDR[,ADDR...]] [--save=FILE] [--reader=ADDR]
 *                             [--states=FILE [--drift=N]]
 *   REF    what tools/movie_ref.c wrote as the run played on the emulator it was made on: a line per
 *          frame, how many passes of the game's main loop read the buttons (0: a lag frame), the keys held as
 *          hex, and the bytes watched
 *   OUT    the keys for this emulator, a hex number per frame (tools/movie.py makes scripts of them)
 *   --drop=N   frames at the start of REF that GBA DS doesn't play (the BIOS's own intro)
 *   --watch    the bytes REF has: the places the run goes through are compared, in order, and written to
 *              OUT.places (the frame here, the bytes): where to look for a moment (tools/harvest.py)
 *   --save=FILE the battery save it starts with, written to as the game saves (give a copy). None: a new
 *              cartridge, all FF. BizHawk before 2.3 had new ones all 00, and a game can tell
 *   --reader=ADDR  the code whose reads count, as movie_ref.c was given (movie_readers.h). For a game that
 *              reads them from more places than its main loop, when the places don't come out the same
 *   --states=FILE  the movie's own states (REF.states, from the reference's --states=N): at each, this run's
 *              memory is compared with it, and where it has drifted the state is loaded and the run goes on
 *              from there. For a game that goes by finer timing than its reads (WarioWare's random numbers,
 *              Advance Wars 2's animations). OUT.loads lists them (the frame here, the state's file in OUT.d/),
 *              and tools/movie.py puts them in the scripts it makes
 *   --wait=ADDR[,ADDR...]  a Game Boy game's waits for its sound, as the reference was given (movie_readers.h)
 *   --trace=FILE   a line per frame here, as REF has them: with both, the first read where a watched byte differs
 *   --drift=N  the bytes of EWRAM that may differ (default 64)
 * HARNESS_BIOS=FILE: with that GBA BIOS, as the harness. Not needed: the built-in one has done as well, and
 * its states load in any case. The exception is a game that needs the movie's own states but always ends a frame
 * inside the BIOS: those (the reference's --bios-states) load only on the same one, here and in the app
 * (GBADS_BIOS).
 *
 * Two emulators (or two versions of one) take a frame more or less over a load, so keys played frame by
 * frame soon come at the wrong moment. The game itself only knows the times it reads the buttons: each
 * read here gets the keys the same read got there. */

#include <mgba/flags.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/core/core.h>
#include <mgba/core/interface.h>
#include <mgba/internal/arm/arm.h>
#include <mgba/internal/sm83/sm83.h>
#include <mgba/internal/gba/serialize.h>

/* (after mGBA's: its GBA_H, the screen's height, is the name of gba.h's guard) */
#include "../src/emu.h"
#include "movie_readers.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_WATCH 16

static Emu emu;

static uint16_t* reads;      /* the keys each of REF's reads got, */
static uint8_t* readsWait;   /* and whether it was in one of the game's waits for its sound (--wait) */
static long nReads, at;      /* (at: the reads made here, as REF counts them) */

/* A Game Boy game's read, before it gets its keys: with --wait, which of REF's it is. A wait that lasts longer here than
 * there gets nothing held until it's over; one that's over sooner leaves the rest of REF's out */
static uint16_t gb_keys;
static bool gb_waiting;
static void gb_read(const struct SM83Core* cpu) {
	if (readers.nOnly && readers.only[0] != cpu->pc) return;
	uint16_t stack[12];
	for (int i = 0; i < 12; ++i) stack[i] = (uint16_t) (emu_read8(&emu, (uint16_t) (cpu->sp + i * 2)) | emu_read8(&emu, (uint16_t) (cpu->sp + i * 2 + 1)) << 8);
	bool wait = waits_in(stack, 12);
	if (!wait)
		while (at < nReads && readsWait[at]) ++at;
	if (at >= nReads || (wait && !readsWait[at])) gb_keys = 0;
	else gb_keys = reads[at++];
	emu.core->setKeys(emu.core, gb_keys);
	gb_waiting = wait;
}

static void keys_read(void* context) {
	(void) context;
	/* (a Game Boy's: where it is in the ROM's two halves, whatever bank) */
	if (emu.platform != mPLATFORM_GBA) {
		readers_read(((struct SM83Core*) emu.core->cpu)->pc);
		if (waits.n) gb_read(emu.core->cpu);
	} else {
		readers_read(((struct ARMCore*) emu.core->cpu)->gprs[15]);
	}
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

/* A frame ends as the game's interrupt handler starts, which goes back through the BIOS: the way back, on the
 * interrupts' stack, is somewhere else in the reference's BIOS. This run's, at the same place */
static void bios_return(uint8_t* theirs, const uint8_t* ours) {
	for (int i = 0x7F00; i < 0x7FA0; i += 4) {
		uint32_t a, b;
		memcpy(&a, theirs + i, 4), memcpy(&b, ours + i, 4);
		if (a >= 0x100 && a < 0x400 && b >= 0x100 && b < 0x400) memcpy(theirs + i, &b, 4);
	}
}

/* VBA's state in one of this emulator's: st is this run's own, taken at the same line of the screen (both end a
 * frame as the vertical blank starts), so what VBA keeps differently (timers, sound, the screen's events) is a
 * moment's of the same game */
static bool from_vba(struct GBASerializedState* st, const VbaState* v) {
	/* (bios_return's, in the register) */
	uint32_t back = st->cpu.bankedRegisters[BANK_IRQ][1];
	if (v->irq[1] < 0x4000 && (back >= 0x4000 || !back)) return false;
	bool thumb = v->cpsr & 0x20;
	/* the game waiting for the next frame in VBA's own BIOS (VBlankIntrWait, the instruction after its halt): each BIOS
	 * keeps its own few words on the game's stack, so the wait is put in this one's (hle-bios.s: the same place) */
	bool wait = v->r[15] == 0x214;
	if (v->r[15] < 0x4000 && !wait) return false;
	memcpy(st->cpu.gprs, v->r, sizeof(v->r));
	st->cpu.gprs[15] = v->r[15] + (thumb ? 2 : 4);
	st->cpu.cpsr.packed = v->cpsr;
	st->cpu.spsr.packed = v->spsr;
	st->cpuPrefetch[0] = st->cpuPrefetch[1] = 0; /* (read again from the PC) */
	if (v->r[15] >> 24 == 2 || v->r[15] >> 24 == 3) { /* (code in work memory, which a load puts back only after it reads those) */
		const uint8_t* ram = v->r[15] >> 24 == 2 ? v->ewram : v->iwram;
		uint32_t mask = v->r[15] >> 24 == 2 ? sizeof(v->ewram) - 1 : sizeof(v->iwram) - 1;
		for (int i = 0; i < 2; ++i) memcpy(&st->cpuPrefetch[i], ram + ((v->r[15] + i * (thumb ? 2 : 4)) & mask), thumb ? 2 : 4);
	}
	/* (each bank: r8 to r12 for FIQ, then r13, r14) */
	st->cpu.bankedRegisters[BANK_NONE][0] = v->usr[0], st->cpu.bankedRegisters[BANK_NONE][1] = v->usr[1];
	st->cpu.bankedRegisters[BANK_IRQ][0] = v->irq[0], st->cpu.bankedRegisters[BANK_IRQ][1] = v->irq[1];
	st->cpu.bankedRegisters[BANK_SUPERVISOR][0] = v->svc[0], st->cpu.bankedRegisters[BANK_SUPERVISOR][1] = v->svc[1];
	if (v->irq[1] < 0x4000) st->cpu.bankedRegisters[BANK_IRQ][1] = back;
	st->cpu.bankedSPSRs[BANK_IRQ] = v->irq[2], st->cpu.bankedSPSRs[BANK_SUPERVISOR] = v->svc[2];
	/* the screen's registers and the interrupts'; the sound's, the DMA's and the timers' stay this run's */
	memcpy(st->io, v->io, 0x56);
	memcpy(&st->io[0x130 >> 1], &v->io[0x130], 4);
	memcpy(&st->io[0x200 >> 1], &v->io[0x200], 2);
	memcpy(&st->io[0x202 >> 1], &v->io[0x202], 2);
	memcpy(&st->io[0x208 >> 1], &v->io[0x208], 2);
	memcpy(st->pram, v->pal, sizeof(v->pal));
	memcpy(st->oam, v->oam, sizeof(v->oam));
	memcpy(st->vram, v->vram, sizeof(v->vram));
	static uint8_t iwram[sizeof(v->iwram)];
	memcpy(iwram, v->iwram, sizeof(iwram));
	bios_return(iwram, st->iwram);
	memcpy(st->iwram, iwram, sizeof(iwram));
	memcpy(st->wram, v->ewram, sizeof(v->ewram));
	if (wait) {
		enum { AFTER_HALT = 0x1F4, SWI_RETURN = 0xA4 };
		uint32_t sp = v->r[13], frame[3] = { 0, 0, SWI_RETURN };
		if (sp >> 24 != 3 || (sp & 0x7FFF) < 4 || (sp & 0x7FFF) > 0x7F00) return false;
		uint32_t at = sp & 0x7FFF;
		memcpy(&st->cpu.gprs[4], v->iwram + at, 4); /* (its frame: the game's r4 and the way back, then {r2, lr}) */
		memcpy(&frame[0], v->iwram + at + 8, 4);
		memcpy(st->iwram + at - 4, frame, sizeof(frame)); /* (this one's: r2, r3 and the way back) */
		st->cpu.gprs[13] = st->cpu.bankedRegisters[BANK_NONE][0] = sp - 4;
		st->cpu.gprs[0] = 0, st->cpu.gprs[2] = 1, st->cpu.gprs[3] = 0;
		st->cpu.gprs[15] = AFTER_HALT + 4;
	}
	return true;
}

int main(int argc, char** argv) {
	const char *arg[3] = { NULL }, *save = NULL;
	int nArg = 0, nWatch = 0;
	uint32_t watch[MAX_WATCH];
	long drop = 0, drift = 64;
	const char *statesPath = NULL, *tracePath = NULL;
	for (int i = 1; i < argc; ++i) {
		if (!strncmp(argv[i], "--drop=", 7)) drop = atol(argv[i] + 7);
		else if (readers_option(argv[i]) || waits_option(argv[i])) continue;
		else if (!strncmp(argv[i], "--states=", 9)) statesPath = argv[i] + 9;
		else if (!strncmp(argv[i], "--trace=", 8)) tracePath = argv[i] + 8;
		else if (!strncmp(argv[i], "--drift=", 8)) drift = atol(argv[i] + 8);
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
		fprintf(stderr, "usage: %s ROM REF OUT [--drop=N] [--watch=ADDR[,ADDR...]] [--save=FILE] [--reader=ADDR] [--states=FILE [--drift=N]]\n", argv[0]);
		return 1;
	}
	FILE* f = fopen(arg[1], "r");
	if (!f) {
		perror(arg[1]);
		return 1;
	}
	long cap = 0, frame = 0;
	long* readsAt = NULL; /* the reads up to the end of each line of REF */
	long readsCap = 0;
	Places there = { 0 }, here = { 0 };
	char line[256];
	while (fgets(line, sizeof(line), f)) {
		char* s = line;
		long passes = strtol(s, &s, 10);
		bool wait = *s == 'w';
		s += wait;
		uint16_t keys = (uint16_t) strtoul(s, &s, 16);
		uint8_t v[MAX_WATCH] = { 0 };
		for (int i = 0; i < nWatch; ++i) v[i] = (uint8_t) strtoul(s, &s, 16);
		if (frame == readsCap) {
			readsCap = readsCap ? readsCap * 2 : 1 << 16;
			readsAt = realloc(readsAt, readsCap * sizeof(*readsAt));
			if (!readsAt) return 1;
		}
		readsAt[frame] = nReads;
		if (frame++ < drop) continue;
		place(&there, frame, v, nWatch);
		while (passes-- > 0) {
			if (nReads == cap) {
				cap = cap ? cap * 2 : 1 << 16;
				reads = realloc(reads, cap * sizeof(*reads));
				readsWait = realloc(readsWait, cap);
				if (!reads || !readsWait) return 1;
			}
			readsWait[nReads] = wait;
			reads[nReads++] = keys;
		}
		readsAt[frame - 1] = nReads;
	}
	fclose(f);

	if (getenv("HARNESS_BIOS")) snprintf(emu_bios_path, sizeof(emu_bios_path), "%s", getenv("HARNESS_BIOS"));
	setenv("GBADS_OPPOSITES", "1", 1); /* (a Game Boy movie may press LEFT with RIGHT; emu.c) */
	if (!emu_open(&emu, arg[0], save, false)) return 1;
	if (statesPath && emu.platform != mPLATFORM_GBA) {
		fprintf(stderr, "--states is for GBA games: a Game Boy movie's reference writes none\n");
		return 1;
	}
	struct mCoreCallbacks cb = { .keysRead = keys_read };
	emu.core->addCoreCallbacks(emu.core, &cb);
	f = fopen(arg[2], "w");
	if (!f) {
		perror(arg[2]);
		return 1;
	}
	/* the movie's own states */
	FILE *sf = statesPath ? fopen(statesPath, "rb") : NULL, *lf = NULL;
	StateHead h = { 0 };
	bool have = false;
	uint8_t *sSave = NULL, *sState = NULL;
	long nStates = 0, nLoads = 0;
	struct GBASerializedState* mine = NULL;
	char dir[4000];
	if (statesPath) {
		char path[4096];
		snprintf(dir, sizeof(dir), "%s.d", arg[2]);
		snprintf(path, sizeof(path), "%s.loads", arg[2]);
		mkdir(dir, 0755);
		mine = malloc(emu_state_size(&emu));
		if (!sf || !mine || !(lf = fopen(path, "w"))) {
			perror(statesPath);
			return 1;
		}
	}
	readers_frame();
	FILE* tf = tracePath ? fopen(tracePath, "w") : NULL;
	long n = 0, limit = frame + frame / 10 + 3600;
	while (at < nReads && n < limit) {
		bool byRead = waits.n && emu.platform != mPLATFORM_GBA; /* (gb_read has given the keys) */
		unsigned keys = byRead ? gb_keys : reads[at];
		emu_frame_blind(&emu, keys);
		if (byRead) keys = gb_keys;
		fprintf(f, "%03x\n", keys);
		int passes = readers_frame();
		if (!byRead) at += passes;
		uint8_t v[MAX_WATCH] = { 0 };
		for (int i = 0; i < nWatch; ++i) v[i] = emu_read8(&emu, watch[i]);
		++n;
		if (tf) {
			fprintf(tf, "%d%s %03x", passes, gb_waiting ? "w" : "", keys);
			gb_waiting = false;
			for (int i = 0; i < nWatch; ++i) fprintf(tf, " %02X", v[i]);
			fputc('\n', tf);
		}
		/* the movie's next state, at the same read: the same memory, or loaded */
		while (sf && !have && fread(&h, sizeof(h), 1, sf) == 1) {
			if (memcmp(h.magic, "MOVIEST1", 8)) return 1;
			sSave = realloc(sSave, h.saveN + 1), sState = realloc(sState, h.stateN);
			if (!sSave || !sState || fread(sSave, 1, h.saveN, sf) != h.saveN || fread(sState, 1, h.stateN, sf) != h.stateN) break;
			have = (long) h.frame >= drop && h.frame < frame && readsAt[h.frame] > 0;
		}
		if (have && at >= readsAt[h.frame]) {
			have = false;
			++nStates;
			const uint8_t* theirs = h.vba ? ((VbaState*) sState)->ewram : ((struct GBASerializedState*) sState)->wram;
			const uint8_t* ours = (uint8_t*) ((struct GBA*) emu.core->board)->memory.wram;
			long off = 0;
			for (int i = 0; i < 0x40000; ++i) off += theirs[i] != ours[i];
			if (off > drift) {
				bool ok;
				emu_state_save(&emu, mine);
				if (h.vba) {
					ok = from_vba(mine, (VbaState*) sState) && emu_state_load(&emu, mine);
				} else {
					if (!getenv("HARNESS_BIOS")) bios_return(((struct GBASerializedState*) sState)->iwram, mine->iwram);
					ok = emu_state_load(&emu, sState);
				}
				if (h.saveN) emu.core->savedataRestore(emu.core, sSave, h.saveN, true);
				char path[4096];
				snprintf(path, sizeof(path), "%s/%07ld.ss", dir, n);
				ok = ok && emu_state_save_file(&emu, path);
				fprintf(stderr, "frame %ld (%u there), read %ld: %ld bytes off, %s\n", n, (unsigned) h.frame, at, off, ok ? "the movie's state loaded" : "the state DIDN'T LOAD");
				if (ok) fprintf(lf, "%ld %s\n", n, strrchr(dir, '/') ? path + (strrchr(dir, '/') - dir) + 1 : path), ++nLoads, at = readsAt[h.frame];
				for (int i = 0; i < nWatch; ++i) v[i] = emu_read8(&emu, watch[i]);
			}
		}
		place(&here, n, v, nWatch);
	}
	fclose(f);
	if (tf) fclose(tf);
	if (lf) {
		fclose(lf);
		printf("%ld of the movie's states looked at, %ld loaded\n", nStates, nLoads);
	}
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
	if (at > nReads) at = nReads;
	readers_list(n);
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
