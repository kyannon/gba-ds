/* Plays a recorded session (.gbrec, src/record.h) again. docs/TESTING.md, "Recording a session".
 *
 * usage: replay info FILE                     the game, the build, the session's states and notes
 *        replay check ROM FILE                plays all of it, held against the checksums of the game's memory
 *        replay state ROM FILE FRAME OUT.ss   the game before that frame, as a state
 *        replay app ROM FILE OUTDIR [--from=FRAME] [--to=FRAME] [--shots=N]
 *                                             what the app needs to play it with both screens: OUTDIR/script.txt for
 *                                             --input-script (a picture every N frames), game.sav, and start.ss unless
 *                                             it starts from power-on
 * HARNESS_BIOS=FILE: with that GBA BIOS (info's "bios: 1" needs it). ROM: the same dump, its patches beside it.
 * --from goes back to the state before that frame; FRAME counts from the session's start, as a bug report's info says. */
#include "../src/emu.h"
#include "../src/record.h"

#include <mgba/flags.h>
#include <mgba/core/core.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <zlib.h>

static Emu emu;

typedef struct { uint64_t frame, clock; uint32_t why, size; const uint8_t* z; size_t zn; } State;
typedef struct { uint64_t frame; uint32_t a, b; } Pair; /* a checksum, a poke */
typedef struct { uint64_t frame; int32_t v[4]; } Motion;
typedef struct { uint64_t frame, t; } Clock;

static struct {
	uint8_t* file;
	size_t n;
	bool ended;
	char* info;
	uint16_t* keys;
	uint64_t frames, cap;
	State* st;
	Pair *check, *poke;
	Motion* mot;
	Clock* clk;
	const uint8_t* sav;
	size_t savN;
	int nSt, nCheck, nPoke, nMot, nClk;
} r;

#define PUSH(list, count, item) do { \
	if (!((count) & ((count) - 1))) (list) = realloc((list), ((count) ? (size_t) (count) * 2 : 1) * sizeof(*(list))); \
	if (!(list)) exit(1); \
	(list)[(count)++] = (item); \
} while (0)

static bool read_recording(const char* path, bool notes) {
	FILE* f = fopen(path, "rb");
	if (!f) {
		perror(path);
		return false;
	}
	fseek(f, 0, SEEK_END);
	r.n = (size_t) ftell(f);
	rewind(f);
	r.file = malloc(r.n + 1);
	bool ok = r.file && fread(r.file, 1, r.n, f) == r.n;
	fclose(f);
	size_t at = strlen(REC_MAGIC);
	if (!ok || r.n < at || memcmp(r.file, REC_MAGIC, at)) {
		fprintf(stderr, "%s: not a recording\n", path);
		return false;
	}
	while (at + 8 <= r.n) {
		const uint8_t *tag = r.file + at, *d = tag + 8;
		uint32_t n;
		memcpy(&n, tag + 4, 4);
		if (n > r.n - at - 8) break; /* (cut short) */
		at += 8 + n;
		uint64_t frame = 0;
		if (n >= 8) memcpy(&frame, d, 8);
		if (!memcmp(tag, "INFO", 4)) {
			r.info = calloc(1, n + 1);
			if (r.info) memcpy(r.info, d, n);
		} else if (!memcmp(tag, "SAVE", 4)) {
			r.sav = d, r.savN = n;
		} else if (!memcmp(tag, "STAT", 4) && n >= 24) {
			State s = { .frame = frame, .z = d + 24, .zn = n - 24 };
			memcpy(&s.clock, d + 8, 8), memcpy(&s.why, d + 16, 4), memcpy(&s.size, d + 20, 4);
			PUSH(r.st, r.nSt, s);
		} else if (!memcmp(tag, "KEYS", 4)) {
			if (frame != r.frames) {
				fprintf(stderr, "the buttons skip from frame %llu to %llu\n", (unsigned long long) r.frames, (unsigned long long) frame);
				return false;
			}
			for (uint32_t i = 8; i + 4 <= n; i += 4) {
				uint16_t k[2];
				memcpy(k, d + i, 4);
				if (r.frames + k[1] > r.cap) {
					r.cap = (r.frames + k[1]) * 2;
					r.keys = realloc(r.keys, r.cap * 2);
					if (!r.keys) exit(1);
				}
				for (int j = 0; j < k[1]; ++j) r.keys[r.frames++] = k[0];
			}
		} else if ((!memcmp(tag, "CHEK", 4) || !memcmp(tag, "POKE", 4)) && n >= 16) {
			Pair p = { .frame = frame };
			memcpy(&p.a, d + 8, 4), memcpy(&p.b, d + 12, 4);
			if (tag[0] == 'C') PUSH(r.check, r.nCheck, p);
			else PUSH(r.poke, r.nPoke, p);
		} else if (!memcmp(tag, "MOTN", 4) && n >= 24) {
			Motion m = { .frame = frame };
			memcpy(m.v, d + 8, 16);
			PUSH(r.mot, r.nMot, m);
		} else if (!memcmp(tag, "CLCK", 4) && n >= 16) {
			Clock c = { .frame = frame };
			memcpy(&c.t, d + 8, 8);
			PUSH(r.clk, r.nClk, c);
		} else if (!memcmp(tag, "NOTE", 4) && n >= 8 && notes) {
			printf("  frame %8llu: %.*s\n", (unsigned long long) frame, (int) (n - 8), d + 8);
		} else if (!memcmp(tag, "ENDS", 4)) {
			r.ended = true;
		}
	}
	if (!r.frames || !r.nSt || r.st[0].frame) {
		fprintf(stderr, "%s: nothing recorded\n", path);
		return false;
	}
	return true;
}

static bool load_state(const State* s) {
	uint8_t* b = malloc(s->size);
	uLongf n = s->size;
	/* (with its battery save, unlike a player's load) */
	bool ok = b && uncompress(b, &n, s->z, (uLong) s->zn) == Z_OK && emu_state_load_mem_through(&emu, b, n);
	free(b);
	if (!ok) fprintf(stderr, "frame %llu: its state can't be loaded%s\n", (unsigned long long) s->frame,
	                 getenv("HARNESS_BIOS") ? "" : " (made with a GBA BIOS? HARNESS_BIOS=FILE)");
	return ok;
}

static const char* const whys[] = { "start", "jump (a state loaded, a rewind or a restart)", "every 5 minutes" };

/* the last state at or before a frame */
static int state_before(uint64_t frame) {
	int i = r.nSt - 1;
	while (i > 0 && r.st[i].frame > frame) --i;
	return i;
}

/* Plays frames first..to (first: a state's), loading the state at each jump. Returns how many checksums were wrong. */
static int play(int si, uint64_t to, bool check) {
	int ci = 0, pi = 0, mi = 0, ti = 0, bad = 0, good = 0;
	bool lost = false;
	for (uint64_t f = r.st[si].frame; f < to; ++f) {
		if (si < r.nSt && r.st[si].frame == f) {
			/* (a state made in passing is only loaded to go on from after a difference) */
			if (f == r.st[si].frame && (r.st[si].why != REC_TIMED || lost || !good)) {
				if (!load_state(&r.st[si])) return -1;
				lost = false;
			}
			++si;
		}
		while (mi < r.nMot && r.mot[mi].frame <= f) {
			emu_motion_set(&emu, r.mot[mi].v);
			emu_solar_level = r.mot[mi++].v[3];
		}
		while (ti < r.nClk && r.clk[ti].frame <= f) ++ti;
		if (ti) {
			emu.core->rtc.override = RTC_FIXED;
			emu.core->rtc.value = (int64_t) r.clk[ti - 1].t * 1000;
		}
		while (ci < r.nCheck && r.check[ci].frame < f) ++ci;
		if (ci < r.nCheck && r.check[ci].frame == f && check) {
			if (emu_ram_crc(&emu) == r.check[ci].a) ++good;
			else if (!lost) {
				printf("different by frame %llu (%.1f s): the last checksum that agreed was %d frames before\n", (unsigned long long) f, (double) f / 59.7275, REC_CHECK_EVERY);
				lost = true, ++bad;
			}
		}
		while (pi < r.nPoke && r.poke[pi].frame < f) ++pi;
		while (pi < r.nPoke && r.poke[pi].frame == f) emu_write8(&emu, r.poke[pi].a, (uint8_t) r.poke[pi].b), ++pi;
		emu_frame_blind(&emu, r.keys[f]);
	}
	int all = 0;
	while (all < r.nCheck && r.check[all].frame < to) ++all;
	if (check) printf("%d of %d checksums the same\n", good, all);
	return bad;
}

static void keys_text(char* out, uint16_t k) {
	static const char* const n[] = { "A", "B", "SELECT", "START", "RIGHT", "LEFT", "UP", "DOWN", "R", "L" };
	strcpy(out, k ? "" : "-");
	for (int b = 0; b < 10; ++b) {
		if (!(k & 1u << b)) continue;
		if (out[0]) strcat(out, "+");
		strcat(out, n[b]);
	}
}

/* the battery save as it is now, or as the session found it if the game hasn't touched it yet */
static bool save_battery(const char* path) {
	void* sram = NULL;
	size_t n = emu.core->savedataClone(emu.core, &sram);
	bool ok = true;
	remove(path);
	if (n || r.savN) {
		FILE* f = fopen(path, "wb");
		ok = f && fwrite(n ? sram : r.sav, 1, n ? n : r.savN, f) == (n ? n : r.savN);
		if (f) fclose(f);
	}
	free(sram);
	return ok;
}

static int make_app(const char* dir, uint64_t from, uint64_t to, uint64_t shots, bool powerOn) {
	char p[1200], k[64];
	mkdir(dir, 0755);
	int si = state_before(from);
	from = r.st[si].frame;
	if (!load_state(&r.st[si])) return 1;
	snprintf(p, sizeof(p), "%s/game.sav", dir);
	if (!save_battery(p)) return 1;
	bool start = from || !powerOn;
	snprintf(p, sizeof(p), "%s/start.ss", dir);
	if (start && !emu_state_save_file(&emu, p)) return 1;
	if (!start) remove(p);
	snprintf(p, sizeof(p), "%s/script.txt", dir);
	FILE* f = fopen(p, "w");
	if (!f) {
		perror(p);
		return 1;
	}
	fprintf(f, "# frames %llu to %llu of the session; a line here is one frame later than there\n", (unsigned long long) from, (unsigned long long) to);
	int last = -1, jumps = 0;
	for (uint64_t i = from; i < to; ++i) {
		unsigned long long t = i - from + 1;
		if (si + 1 < r.nSt && r.st[si + 1].frame == i) {
			++si;
			if (r.st[si].why == REC_JUMP) {
				char s[1200];
				snprintf(s, sizeof(s), "%s/jump%d.ss", dir, ++jumps);
				if (!load_state(&r.st[si]) || !emu_state_save_file(&emu, s)) return 1;
				char full[4200];
				fprintf(f, "%llu LOAD:%s\n", t, realpath(s, full) ? full : s);
			}
		}
		if (shots && i > from && (i - from) % shots == 0) fprintf(f, "%llu SHOT:s%07llu.bmp\n", t, (unsigned long long) i);
		if (r.keys[i] != last) {
			keys_text(k, r.keys[i]);
			fprintf(f, "%llu %s\n", t, k);
			last = r.keys[i];
		}
	}
	fprintf(f, "%llu QUIT\n", (unsigned long long) (to - from + 1));
	fclose(f);
	printf("%s: frames %llu to %llu, %s, %d jump(s)%s\n", dir, (unsigned long long) from, (unsigned long long) to,
	       start ? "from start.ss" : "from power-on", jumps, r.nPoke ? "; the SNES layout's camera pans are left out" : "");
	if (r.nMot) printf("the cartridge's sensors can't be given to the app: replay check and state have them\n");
	if (r.nClk) printf("the cartridge has a clock: run the app with GBADS_RTC_FIXED=%llu (it stands still there)\n", (unsigned long long) r.clk[0].t);
	return 0;
}

int main(int argc, char** argv) {
	const char* a[5] = { 0 };
	int n = 0;
	uint64_t from = 0, to = 0, shots = 0;
	for (int i = 1; i < argc; ++i) {
		if (!strncmp(argv[i], "--from=", 7)) from = strtoull(argv[i] + 7, NULL, 0);
		else if (!strncmp(argv[i], "--to=", 5)) to = strtoull(argv[i] + 5, NULL, 0);
		else if (!strncmp(argv[i], "--shots=", 8)) shots = strtoull(argv[i] + 8, NULL, 0);
		else if (n < 5) a[n++] = argv[i];
	}
	const char* what = n ? a[0] : "";
	bool info = !strcmp(what, "info") && n == 2, check = !strcmp(what, "check") && n == 3;
	bool state = !strcmp(what, "state") && n == 5, app = !strcmp(what, "app") && n == 4;
	if (!info && !check && !state && !app) {
		fprintf(stderr, "usage: %s info FILE | check ROM FILE | state ROM FILE FRAME OUT.ss | app ROM FILE OUTDIR [--from=N] [--to=N] [--shots=N]\n", argv[0]);
		return 1;
	}
	if (!read_recording(a[info ? 1 : 2], info)) return 1;
	if (!to || to > r.frames) to = r.frames;
	if (info) {
		printf("%s%llu frames (%.1f minutes)%s\n", r.info ? r.info : "", (unsigned long long) r.frames, (double) r.frames / 59.7275 / 60,
		       r.ended ? "" : ", cut short (the session didn't end by itself)");
		for (int i = 0; i < r.nSt; ++i) {
			time_t t = (time_t) r.st[i].clock;
			char when[40];
			strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S UTC", gmtime(&t));
			printf("  state at frame %8llu, %s: %s\n", (unsigned long long) r.st[i].frame, when, whys[r.st[i].why > 2 ? 0 : r.st[i].why]);
		}
		return 0;
	}
	if (getenv("HARNESS_BIOS")) snprintf(emu_bios_path, sizeof(emu_bios_path), "%s", getenv("HARNESS_BIOS"));
	/* (a cartridge's clock shows local time: the session's) */
	const char* zone = r.info ? strstr(r.info, "\ntime zone: ") : NULL;
	if (zone && strlen(zone) >= 17) {
		char tz[24]; /* (POSIX's way round: "REC+5" is five hours behind) */
		snprintf(tz, sizeof(tz), "REC%c%.2s:%.2s", zone[12] == '-' ? '+' : '-', zone + 13, zone + 15);
		setenv("TZ", tz, 1);
		tzset();
	}
	const char* gbp = r.info ? strstr(r.info, "game boy player: ") : NULL;
	emu_gbp = gbp && gbp[17] == '1';
	/* (the battery save in a file, opened as the app opens it: how big it is tells mGBA its kind) */
	char sav[] = "/tmp/replay-XXXXXX";
	int fd = mkstemp(sav);
	bool opened = fd >= 0 && (!r.savN || write(fd, r.sav, r.savN) == (ssize_t) r.savN);
	if (fd >= 0) close(fd);
	if (fd >= 0 && !r.savN) unlink(sav);
	opened = opened && emu_open(&emu, a[1], sav, false);
	unlink(sav);
	if (!opened) {
		fprintf(stderr, "can't open %s\n", a[1]);
		return 1;
	}
	if (!getenv("GAME_PATCH") || atoi(getenv("GAME_PATCH"))) profile_game_patch(&emu); /* (as the app with two screens; GAME_PATCH=0: with one) */
	const char* crc = r.info ? strstr(r.info, "\nrom crc32: ") : NULL;
	if (crc && strtoul(crc + 12, NULL, 16) != emu.romCrc)
		fprintf(stderr, "not the ROM the session was played on (CRC32 %08x, %.8s then): a patch missing beside it?\n", emu.romCrc, crc + 12);
	if (check) {
		int bad = play(0, to, true);
		return bad != 0;
	}
	if (state) {
		uint64_t f = strtoull(a[3], NULL, 0);
		if (f > r.frames) f = r.frames;
		return play(state_before(f), f, false) != 0 || !emu_state_save_file(&emu, a[4]);
	}
	/* from power-on if no state was loaded before the first frame */
	bool powerOn = true;
	for (size_t at = strlen(REC_MAGIC); at + 16 <= r.n;) {
		uint32_t len;
		uint64_t f;
		memcpy(&len, r.file + at + 4, 4), memcpy(&f, r.file + at + 8, 8);
		if (!memcmp(r.file + at, "KEYS", 4)) break;
		if (!memcmp(r.file + at, "NOTE", 4) && !f && len == 8 + 12 && !memcmp(r.file + at + 16, "state loaded", 12)) powerOn = false;
		at += 8 + (size_t) len;
	}
	return make_app(a[3], from, to, shots, powerOn);
}
