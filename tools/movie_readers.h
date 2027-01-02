/* The code that reads the buttons (movie_ref.c, movie_ref_vba.cpp, movie_sync.c), told apart by where it is in the
 * ROM. Most games read them once a pass of their main loop, and then a frame with a read is a pass. Some read them
 * elsewhere too (Advance Wars 2: in the loop that waits for the next frame, thousands of times), and a slow pass
 * split over two frames looks like two: --reader=ADDR says whose reads count, one a pass. Each tool lists the
 * readers as it ends: the one to give is read about once a frame, the same on both sides. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct {
	uint32_t only[4]; /* --reader: whose reads count (none given: anyone's) */
	int nOnly;
	int now; /* reads that count, this frame */
	struct {
		uint32_t pc;
		long n;
	} seen[32];
} readers;

static int readers_option(const char* arg) {
	if (strncmp(arg, "--reader=", 9)) return 0;
	for (char* s = (char*) arg + 9; *s && readers.nOnly < 4;) {
		readers.only[readers.nOnly++] = strtoul(s, &s, 0);
		if (*s != ',') break;
		++s;
	}
	return 1;
}

/* A Game Boy game's waits that last as long as the sound does (--wait=ADDR, the return address of the wait's own call of
 * the game's frame): the two emulators give them a frame more or less, which moves every read after them. REF marks a
 * read made in one (1w), and movie-sync gives each side's its own length */
static struct {
	uint16_t at[8];
	int n;
} waits;

static int waits_option(const char* arg) {
	if (strncmp(arg, "--wait=", 7)) return 0;
	for (char* s = (char*) arg + 7; *s && waits.n < 8;) {
		waits.at[waits.n++] = (uint16_t) strtoul(s, &s, 0);
		if (*s != ',') break;
		++s;
	}
	return 1;
}

/* whether a read is in one: its address among the first words of the stack */
static int waits_in(const uint16_t* stack, int n) {
	for (int i = 0; i < n; ++i)
		for (int w = 0; w < waits.n; ++w)
			if (stack[i] == waits.at[w]) return 1;
	return 0;
}

static void readers_read(uint32_t pc) {
	for (int i = 0; i < 32; ++i)
		if (!readers.seen[i].n || readers.seen[i].pc == pc) {
			readers.seen[i].pc = pc;
			++readers.seen[i].n;
			break;
		}
	int counts = !readers.nOnly;
	for (int i = 0; i < readers.nOnly; ++i) counts |= readers.only[i] == pc;
	readers.now += counts;
}

/* a frame's end: how many passes it had (with no --reader, whether anything read the buttons) */
static int readers_frame(void) {
	int n = readers.nOnly ? readers.now : readers.now > 0;
	readers.now = 0;
	return n;
}

static void readers_list(long frames) {
	fprintf(stderr, "the buttons' readers, in %ld frames:", frames);
	for (int i = 0; i < 32 && readers.seen[i].n; ++i) fprintf(stderr, " 0x%08X %ld times,", (unsigned) readers.seen[i].pc, readers.seen[i].n);
	fprintf(stderr, " that's all\n");
}

/* A movie's own states (--states=N, every N frames), for a run this emulator drifts from: OUT.states, one after
 * the other, each this head, the battery save and the state. movie_sync.c loads one where the run has drifted.
 * Taken only while the CPU is outside the BIOS (the reference's isn't the one GBA DS plays with), unless
 * --bios-states says the run will be played on the same BIOS there: some games always end a frame inside it. */
typedef struct {
	char magic[8]; /* MOVIEST1 */
	uint32_t frame; /* the state is the game at the end of this line of OUT */
	uint32_t vba;   /* 0: mGBA's own state; 1: a VbaState */
	uint32_t saveN, stateN;
} StateHead;

typedef struct {
	uint32_t r[16], cpsr, spsr;     /* as they are in the mode the CPU is in; r[15]: the next instruction */
	uint32_t usr[2], irq[3], svc[3]; /* r13, r14 (and the SPSR) of the others */
	uint8_t io[0x400], pal[0x400], oam[0x400], vram[0x18000], iwram[0x8000], ewram[0x40000];
} VbaState;

static struct {
	FILE* f;
	long every, due;
	int bios; /* --bios-states */
} states;

static int states_option(const char* arg) {
	if (!strcmp(arg, "--bios-states")) return states.bios = 1;
	if (strncmp(arg, "--states=", 9)) return 0;
	states.every = states.due = atol(arg + 9);
	return 1;
}

/* whether to take one now (pc: the next instruction's, or near it) */
static int states_due(const char* out, long frame, uint32_t pc) {
	if (!states.every || frame < states.due || (pc < 0x02000000 && !states.bios)) return 0;
	if (!states.f) {
		char path[4096];
		snprintf(path, sizeof(path), "%s.states", out);
		states.f = fopen(path, "wb");
		if (!states.f) return 0;
	}
	states.due = frame + states.every;
	return 1;
}

static void states_write(long frame, int vba, const void* save, size_t saveN, const void* state, size_t stateN) {
	StateHead h = { { 'M', 'O', 'V', 'I', 'E', 'S', 'T', '1' }, (uint32_t) frame, (uint32_t) vba, (uint32_t) saveN, (uint32_t) stateN };
	fwrite(&h, sizeof(h), 1, states.f);
	fwrite(save, 1, saveN, states.f);
	fwrite(state, 1, stateN, states.f);
	fflush(states.f);
}
