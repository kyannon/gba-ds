/* Plays a recorded run of a Game Boy or Game Boy Color game on Gambatte as BizHawk has it, the core such runs are made
 * on, and writes down each time the game reads the buttons, as movie_ref.c does on BizHawk's mGBA (its header says what
 * KEYS, OUT and the options are). Built by scripts/build-movie-ref-other.sh gambatte, never part of GBA DS.
 *
 * usage: movie-ref-gambatte BOOT ROM.gb[c] KEYS OUT [--gba] [--dmg] [--boot=N] [--boot-ticks=N] [--reader=ADDR]
 *                           [--wait=ADDR[,ADDR...]] [--shots=N] [ADDR...]
 *   BOOT   the Game Boy Color's (or the Game Boy's) own boot ROM, as the movie was played on; "-" without one: a
 *          stand-in of GBA DS's own, which only waits as long as the real one takes and starts the game as it does
 *   --gba  the movie's own setting (GBACGB in its SyncSettings): a Game Boy Color game on a GBA
 *   --dmg  on a Game Boy
 *   --boot=N        with "-": the movie's frame the game starts in. Not said anywhere in the movie: a run that plays to
 *                   its end has the right one
 *   --boot-ticks=N  with "-": how far into that frame's wait the game starts (default: as on a Game Boy Color)
 *   --wait  the game's waits for its sound (movie_readers.h)
 * It ends with the clock's ticks, which a movie's header may have too (CycleCount): with the real boot ROM they're the
 * same where the core is the movie's. */
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "gambatte.h"
#include "movie_readers.h"

using namespace gambatte;

static GB* gb;
static unsigned held;
static bool booting, waiting;
static unsigned pad() {
	int r[10];
	gb->getRegs(r);
	if (booting) return held;
	readers_read(r[0]);
	if (waits.n && (!readers.nOnly || readers.only[0] == (uint32_t) r[0])) {
		uint16_t stack[12];
		for (int i = 0; i < 12; ++i) stack[i] = (uint16_t) (gb->externalRead((uint16_t) (r[1] + i * 2)) | gb->externalRead((uint16_t) (r[1] + i * 2 + 1)) << 8);
		waiting = waits_in(stack, 12);
	}
	return held;
}

static std::vector<uint8_t> file(const char* path) {
	std::vector<uint8_t> v;
	FILE* f = fopen(path, "rb");
	if (!f) {
		perror(path);
		exit(1);
	}
	uint8_t b[65536];
	for (size_t n; (n = fread(b, 1, sizeof(b), f)) > 0;) v.insert(v.end(), b, b + n);
	fclose(f);
	return v;
}

/* the stand-in: the screen on, a wait, the registers as the real one leaves them, and the game at 0x0100 */
static std::vector<uint8_t> stand_in(bool dmg, bool gba, long ticks) {
	std::vector<uint8_t> v = { 0x31, 0xFE, 0xFF };                    /* ld sp, 0xFFFE */
	auto add = [&](std::initializer_list<int> l) { for (int b : l) v.push_back((uint8_t) b); };
	if (!dmg) add({ 0x3E, 0x80, 0xE0, 0x4C });                        /* a Game Boy Color game */
	add({ 0x3E, 0xFC, 0xE0, 0x47, 0x3E, 0x91, 0xE0, 0x40 });           /* the palette, the screen on */
	/* ld d, x; 1: ld bc, y; 2: dec bc; ld a, b; or c; jr nz 2; dec d; jr nz 1 */
	long turn = 60000, big = turn * 28 - 4 + 12 + 4 + 12, outer = ticks / big, rest = ticks % big;
	if (outer) add({ 0x16, (int) outer, 0x01, (int) (turn & 0xFF), (int) (turn >> 8), 0x0B, 0x78, 0xB1, 0x20, 0xFB, 0x15, 0x20, 0xF5 });
	long inner = rest / 28;
	if (inner) add({ 0x01, (int) (inner & 0xFF), (int) (inner >> 8), 0x0B, 0x78, 0xB1, 0x20, 0xFB });
	for (long i = rest % 28 / 4; i > 0; --i) add({ 0x00 });
	if (dmg) add({ 0x01, 0x13, 0x00, 0x11, 0xD8, 0x00, 0x21, 0x4D, 0x01, 0x3E, 0x01 });
	else add({ 0x01, 0x00, gba ? 1 : 0, 0x11, 0x56, 0xFF, 0x21, 0x0D, 0x00, 0x3E, 0x11 });
	add({ 0xC3, 0xFE, 0x00 });                                        /* jp 0x00FE: ldh (0x50), a, and on into the ROM */
	v.resize(dmg ? 0x100 : 0x900);
	v[0xFE] = 0xE0, v[0xFF] = 0x50;
	return v;
}

int main(int argc, char** argv) {
	const char* arg[4] = { nullptr };
	int nArg = 0, nWatch = 0, shots = 0;
	uint16_t watch[16];
	bool gba = false, dmg = false;
	long boot = 0, ticks = -1;
	for (int i = 1; i < argc; ++i) {
		if (!strcmp(argv[i], "--gba")) gba = true;
		else if (!strcmp(argv[i], "--dmg")) dmg = true;
		else if (!strncmp(argv[i], "--boot=", 7)) boot = atol(argv[i] + 7);
		else if (!strncmp(argv[i], "--boot-ticks=", 13)) ticks = atol(argv[i] + 13);
		else if (!strncmp(argv[i], "--shots=", 8)) shots = atoi(argv[i] + 8);
		else if (readers_option(argv[i]) || waits_option(argv[i])) continue;
		else if (nArg < 4) arg[nArg++] = argv[i];
		else if (nWatch < 16) watch[nWatch++] = (uint16_t) strtoul(argv[i], nullptr, 0);
	}
	bool mine = nArg && !strcmp(arg[0], "-");
	if (nArg < 4 || (mine && !boot)) {
		fprintf(stderr, "usage: %s BOOT|- ROM KEYS OUT [--gba] [--dmg] [--boot=N] [--boot-ticks=N] [--reader=ADDR] [--shots=N] [ADDR...]\n", argv[0]);
		return 1;
	}
	std::vector<uint8_t> rom = file(arg[1]), bios;
	std::vector<unsigned> keys;
	FILE* f = fopen(arg[2], "r");
	if (!f) {
		perror(arg[2]);
		return 1;
	}
	char line[64];
	while (fgets(line, sizeof(line), f)) keys.push_back((unsigned) strtoul(line, nullptr, 16));
	fclose(f);
	/* (a Game Boy Color hands over in the vertical blank, 164 ticks into it) */
	if (mine) bios = stand_in(dmg, gba, ticks >= 0 ? ticks : 70224 * 2 - 200);
	else bios = file(arg[0]);
	gb = new GB();
	/* (the stand-in puts the GBA's own number in b itself: with the flag, the core changes the real boot ROM's bytes) */
	if (gb->load((const char*) rom.data(), (unsigned) rom.size(), (dmg ? GB::FORCE_DMG : 0) | (gba && !mine ? GB::GBA_CGB : 0))) {
		fprintf(stderr, "the ROM didn't load\n");
		return 1;
	}
	gb->loadBios((const char*) bios.data(), bios.size());
	static unsigned colours[0x8000]; /* (for --shots) */
	for (unsigned c = 0; c < 0x8000; ++c) colours[c] = (c & 31) << 19 | (c >> 5 & 31) << 11 | (c >> 10 & 31) << 3;
	gb->setCgbPalette(colours);
	gb->setInputGetter(pad);
	f = fopen(arg[3], "w");
	if (!f) {
		perror(arg[3]);
		return 1;
	}
	static uint_least32_t sound[35112 + 2064], picture[160 * 144];
	unsigned long long total = 0;
	size_t at = 0;
	auto frame = [&](unsigned k) {
		/* (as Gambatte.IEmulator.cs with EqualLengthFrames off: to the next picture, or a picture's length with none) */
		held = k;
		size_t n = 35112;
		if (gb->runFor(sound, n) >= 0) gb->blitTo(picture, 160);
		total += n;
	};
	if (mine) {
		/* the frames of the boot ROM's own, which nothing is known of: the last of them has the game's start */
		booting = true;
		for (; at + 1 < (size_t) boot && at < keys.size(); ++at) {
			fputs("0 000", f);
			for (int i = 0; i < nWatch; ++i) fputs(" 00", f);
			fputc('\n', f);
		}
		for (;;) {
			frame(0);
			int r[10];
			gb->getRegs(r);
			if (r[0] >= 0x100 && r[0] != 0xFE && !(r[0] >= 0x200 && r[0] < 0x900 && total < 35112)) break;
		}
		booting = false;
		readers_frame();
		++at;
		fputs("0 000", f);
		for (int i = 0; i < nWatch; ++i) fputs(" 00", f);
		fputc('\n', f);
		total = 0;
	}
	for (; at < keys.size(); ++at) {
		frame(keys[at]);
		fprintf(f, "%d%s %03x", readers_frame(), waiting ? "w" : "", keys[at]);
		waiting = false;
		for (int i = 0; i < nWatch; ++i) fprintf(f, " %02X", gb->externalRead(watch[i]));
		fputc('\n', f);
		if (shots && at % shots == 0) {
			char path[4096];
			snprintf(path, sizeof(path), "%s.%07zu.ppm", arg[3], at);
			FILE* p = fopen(path, "wb");
			if (!p) return 1;
			fprintf(p, "P6 160 144 255\n");
			for (uint_least32_t c : picture) fputc(c >> 16 & 255, p), fputc(c >> 8 & 255, p), fputc(c & 255, p);
			fclose(p);
		}
	}
	fclose(f);
	readers_list((long) keys.size());
	printf("%zu frames, %llu ticks%s\n", keys.size(), total, mine ? " from the game's start" : "");
	return 0;
}
