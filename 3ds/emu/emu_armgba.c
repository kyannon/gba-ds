/* GBA DS's emulator (src/emu.h) on armGBA instead of libmgba: the 3DS port's
 * core (third_party/armgba, its ARM recompiler on the console, its x86-64
 * one in the desktop test build). This file stands where src/emu.c does in
 * the other builds; the rest of GBA DS talks to it through emu.h alone.
 *
 * Each Emu is one armGBA machine (struct GBA): the game, the hidden copy the
 * map captures run on, a logo's. A state is armGBA's own (the machine as it
 * lies in memory), so one copy's state loads into another's directly.
 *
 * Not here yet (see 3ds/README.md): the HUD split (a second renderer fed the
 * same writes), rewind on the console, .7z archives. */
#include "gba.h"
#include "cheats.h"
#include "cpu/jit.h"
#include "video/render.h"

#include "emu.h"
#ifdef __3DS__
#include "host.h"
#endif
#include "patch.h"

#include <pthread.h>
#include <stdarg.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <zlib.h>

/* What Emu.core points at (the other builds' struct mCore). */
typedef struct ArmCore {
	struct GBA* gba;
	struct CheatSet cheats;
	bool cheatsOn;
	/* the battery save's file (NULL: none), and how long the game's writes
	 * have been quiet */
	char* savePath;
	int saveQuiet;
	char warmPath[64]; /* (the game itself: its warm list's file) */
	bool late; /* (drawn on a render thread a frame late) */
	bool savePending;
	/* sound not yet read (emu_audio_read): stereo frames in a ring */
	int16_t* ring;
	size_t ringCap, ringHead, ringCount;
	/* the ROM's buffer when another core lent it (shared_rom) */
	struct SharedRom* shared;
	unsigned layers;
	/* what its renderer leaves out (emu_layers, emu_hide_sprites) */
	struct RenderHooks hooks;
	SpriteRule rules[12];
	int nRules;
	bool keepOnly; /* hide every sprite that matches none of the rules instead */
	bool grouped;  /* a matching sprite hidden only as part of a group (emu_hide_grouped) */
	uint16_t exact[128][3];
	int nExact;
	bool exactKeep;
	/* emu_mark_backdrop: the same picture drawn again on a backdrop of
	 * MARK_555, where every pixel no layer or sprite drew stays MARK_555 */
	uint16_t* markFrame;
} ArmCore;

static ArmCore* AC(const Emu* e) {
	return (ArmCore*) e->core;
}

uint32_t doCrc32(const void* buf, size_t size) {
	return (uint32_t) crc32(0, buf, (uInt) size);
}

/* ---------------------------------------------- ROM files */

/* A background thread's reading of a ROM can be given up part-way (a logo
 * being made when a game is started): the flag it set for itself. */
static _Thread_local const volatile bool* readCancel;
void emu_read_cancel(const volatile bool* flag) {
	readCancel = flag;
}

/* Room already set aside for the next file this thread reads whole (emu_open's, for the game's ROM): the file is read
 * into it if it fits, instead of into a new block. Giving the room back and asking for it again didn't work for a
 * 32 MiB cartridge: its room is the cartridge's size exactly, so the first small block made in between (the file's
 * own buffer) took its first bytes and no 32 MiB were left in one piece (MOTHER 3, Kingdom Hearts: Chain of
 * Memories, Yu-Gi-Oh! Ultimate Masters 2006: "no memory for its 32768 KiB (59701 KiB of the heap free)"). */
static _Thread_local void* readRoom;
static _Thread_local size_t readRoomSize;
/* a block of n bytes for a file: the room set aside if it holds it, which is then spoken for */
static uint8_t* read_block(size_t n) {
	if (readRoom && n <= readRoomSize) {
		uint8_t* p = readRoom;
		readRoom = NULL, readRoomSize = 0;
		return p;
	}
	if (readRoom) {
		/* (too small, a .zip's ROM larger than was guessed: given back first, the best there is to do) */
		free(readRoom);
		readRoom = NULL, readRoomSize = 0;
	}
	return malloc(n);
}

static uint8_t* read_file(const char* path, size_t* n) {
	struct stat st;
	*n = 0;
	if (stat(path, &st) || st.st_size <= 0 || st.st_size > 64 * 1024 * 1024) return NULL;
	FILE* f = fopen(path, "rb");
	uint8_t* p = f ? read_block((size_t) st.st_size) : NULL;
#ifdef __3DS__
	if (!f) fprintf(stderr, "%s: can't be opened\n", path);
	else if (!p) fprintf(stderr, "%s: no memory for its %u KiB (%u KiB of the heap free)\n", path, (unsigned) (st.st_size >> 10), (unsigned) (host_heap_free() >> 10));
#endif
#ifdef __3DS__
	/* In pieces: one read of a whole ROM holds the SD card for seconds, and
	 * the game list's own reads (a logo, a thumbnail) wait behind it. */
	size_t got = 0;
	while (p && got < (size_t) st.st_size) {
		size_t want = (size_t) st.st_size - got;
		if (want > 64 * 1024) want = 64 * 1024;
		if (readCancel && *readCancel) break;
		size_t r = fread(p + got, 1, want, f);
		if (!r) {
			fprintf(stderr, "%s: read stopped at %u of %u bytes\n", path, (unsigned) got, (unsigned) st.st_size);
			break;
		}
		got += r;
		host_fs_yield();
	}
	if (p && got == (size_t) st.st_size) *n = got;
#else
	if (p && fread(p, 1, (size_t) st.st_size, f) == (size_t) st.st_size) *n = (size_t) st.st_size;
#endif
	else {
		free(p);
		p = NULL;
	}
	if (f) fclose(f);
	return p;
}

static bool has_ext(const char* name, const char* const* exts) {
	const char* dot = strrchr(name, '.');
	if (!dot) return false;
	for (int i = 0; exts[i]; ++i) {
		if (!strcasecmp(dot, exts[i])) return true;
	}
	return false;
}

/* .7z isn't read here (mGBA's reader did it in the other builds). */
bool emu_is_archive_name(const char* name) {
	static const char* const exts[] = { ".zip", NULL };
	return has_ext(name, exts);
}

bool emu_is_rom_name(const char* name) {
	static const char* const exts[] = { ".gba", ".zip", NULL };
	return has_ext(name, exts);
}

static uint32_t le32(const uint8_t* p) {
	return (uint32_t) p[0] | (uint32_t) p[1] << 8 | (uint32_t) p[2] << 16 | (uint32_t) p[3] << 24;
}
static uint16_t le16(const uint8_t* p) {
	return (uint16_t) (p[0] | p[1] << 8);
}

/* The first .gba in a .zip: up to `want` bytes of it (0: all), malloc'd. sizeOnly: nothing read of it, NULL, its
 * whole size in *size (0: none found). */
static uint8_t* zip_first_rom(const char* path, size_t want, size_t* size, bool sizeOnly) {
	*size = 0;
	FILE* f = fopen(path, "rb");
	if (!f) return NULL;
	uint8_t* out = NULL;
	uint8_t* dir = NULL;
	uint8_t tail[22 + 1024];
	fseek(f, 0, SEEK_END);
	long fileSize = ftell(f);
	long tailN = fileSize < (long) sizeof(tail) ? fileSize : (long) sizeof(tail);
	if (tailN < 22 || fseek(f, fileSize - tailN, SEEK_SET) || fread(tail, 1, (size_t) tailN, f) != (size_t) tailN) goto done;
	long eocd = -1;
	for (long i = tailN - 22; i >= 0; --i) {
		if (le32(tail + i) == 0x06054B50) {
			eocd = i;
			break;
		}
	}
	if (eocd < 0) goto done;
	int entries = le16(tail + eocd + 10);
	uint32_t dirSize = le32(tail + eocd + 12), dirOff = le32(tail + eocd + 16);
	if (dirSize > 16 * 1024 * 1024 || !(dir = malloc(dirSize)) || fseek(f, (long) dirOff, SEEK_SET) ||
	    fread(dir, 1, dirSize, f) != dirSize) {
		goto done;
	}
	uint32_t at = 0;
	for (int i = 0; i < entries && at + 46 <= dirSize && le32(dir + at) == 0x02014B50; ++i) {
		int method = le16(dir + at + 10);
		uint32_t packed = le32(dir + at + 20), full = le32(dir + at + 24), local = le32(dir + at + 42);
		int nameLen = le16(dir + at + 28), extraLen = le16(dir + at + 30), commentLen = le16(dir + at + 32);
		const char* name = (const char*) dir + at + 46;
		at += 46 + (uint32_t) (nameLen + extraLen + commentLen);
		if (at > dirSize || nameLen < 4 || strncasecmp(name + nameLen - 4, ".gba", 4)) continue;
		if ((method != 0 && method != 8) || full == 0 || full > 64 * 1024 * 1024) continue;
		if (sizeOnly) {
			*size = full;
			break;
		}
		uint8_t lh[30];
		if (fseek(f, (long) local, SEEK_SET) || fread(lh, 1, 30, f) != 30 || le32(lh) != 0x04034B50) break;
		if (fseek(f, le16(lh + 26) + le16(lh + 28), SEEK_CUR)) break;
		size_t n = want && want < full ? want : full;
		out = want ? malloc(n) : read_block(n);
		if (!out) break;
		bool ok = false;
		if (method == 0) {
			ok = fread(out, 1, n, f) == n;
		} else {
			z_stream z;
			memset(&z, 0, sizeof(z));
			uint8_t in[16384];
			if (inflateInit2(&z, -MAX_WBITS) == Z_OK) {
				z.next_out = out;
				z.avail_out = (uInt) n;
				uint32_t left = packed;
				int r = Z_OK;
				while (z.avail_out && r == Z_OK) {
					if (!z.avail_in) {
						size_t got = fread(in, 1, left < sizeof(in) ? left : sizeof(in), f);
						if (!got) break;
						left -= (uint32_t) got;
						z.next_in = in;
						z.avail_in = (uInt) got;
					}
					r = inflate(&z, Z_NO_FLUSH);
				}
				ok = !z.avail_out;
				inflateEnd(&z);
			}
		}
		if (ok) *size = n;
		else {
			free(out);
			out = NULL;
		}
		break;
	}
done:
	free(dir);
	fclose(f);
	return out;
}

bool emu_rom_header(const char* path, uint8_t* out, size_t n) {
	if (n > EMU_HEADER_MAX) n = EMU_HEADER_MAX;
	if (emu_is_archive_name(path)) {
		size_t got = 0;
		uint8_t* p = zip_first_rom(path, n, &got, false);
		bool ok = p && got == n;
		if (ok) memcpy(out, p, n);
		free(p);
		return ok;
	}
#ifdef __3DS__
	return host_read_head(path, out, n);
#else
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	bool ok = fread(out, 1, n, f) == n;
	fclose(f);
	return ok;
#endif
}

uint8_t* emu_rom_read_all(const char* path, size_t* size) {
	if (emu_is_archive_name(path)) return zip_first_rom(path, 0, size, false);
	return read_file(path, size);
}

/* ---------------------------------------------- patches (GEN-9)
 * As src/emu.c has them: which patches the game applies (emu_patch_plan),
 * every core that opens that ROM getting them from one cached patched copy. */
#define PLAN_MAX 8
static pthread_mutex_t patchedLock = PTHREAD_MUTEX_INITIALIZER;
static struct {
	char rom[1024];
	char files[PLAN_MAX][1024];
	int n;
} plan;
static struct {
	char key[PLAN_MAX * 1100 + 1100];
	int result;
	char names[256];
	char skipped[256];
	uint32_t fileCrc;
	uint8_t* data;
	size_t size;
} patched;

void emu_patch_plan(const char* rom, char files[][1024], int n) {
	pthread_mutex_lock(&patchedLock);
	snprintf(plan.rom, sizeof(plan.rom), "%s", rom ? rom : "");
	plan.n = 0;
	for (int i = 0; i < n && i < PLAN_MAX; ++i) snprintf(plan.files[plan.n++], sizeof(plan.files[0]), "%s", files[i]);
	pthread_mutex_unlock(&patchedLock);
}

static uint8_t* patched_with(const char* romPath, char files[][1024], int n, size_t* size, int* result, char* patchName,
                             uint32_t* fileCrc, char* skipped) {
	*result = PATCH_NONE;
	if (n > PLAN_MAX) n = PLAN_MAX;
	if (!n) return NULL;
	static char key[sizeof(patched.key)];
	struct stat st;
	pthread_mutex_lock(&patchedLock);
	int k = snprintf(key, sizeof(key), "%s|%lld|%lld", romPath, stat(romPath, &st) ? -1LL : (long long) st.st_size,
	                 stat(romPath, &st) ? -1LL : (long long) st.st_mtime);
	for (int i = 0; i < n && k < (int) sizeof(key); ++i) {
		bool ok = stat(files[i], &st) == 0;
		k += snprintf(key + k, sizeof(key) - (size_t) k, "|%s|%lld|%lld", files[i], ok ? (long long) st.st_size : -1LL,
		              ok ? (long long) st.st_mtime : -1LL);
	}
	if (strcmp(patched.key, key)) {
		free(patched.data);
		memset(&patched, 0, sizeof(patched));
		snprintf(patched.key, sizeof(patched.key), "%s", key);
		patched.result = PATCH_UNREADABLE;
		size_t romN = 0;
		uint8_t* rom = emu_rom_read_all(romPath, &romN);
		int applied = 0, failed = PATCH_NONE;
		if (rom) {
			patched.fileCrc = doCrc32(rom, romN);
			for (int i = 0; i < n; ++i) {
				size_t pn = 0;
				uint8_t* p = read_file(files[i], &pn);
				uint8_t* out = NULL;
				size_t outN = 0;
				int r = p ? patch_apply(p, pn, rom, romN, &out, &outN) : PATCH_UNREADABLE;
				free(p);
				fprintf(stderr, "patch %s: %s\n", patch_name(files[i]),
				        r == PATCH_APPLIED     ? "applied"
				        : r == PATCH_WRONG_ROM ? "made for another ROM, not applied"
				                               : "can't be read, not applied");
				if (r == PATCH_APPLIED) {
					free(rom);
					rom = out;
					romN = outN;
					size_t l = strlen(patched.names);
					snprintf(patched.names + l, sizeof(patched.names) - l, "%s%s", l ? " + " : "", patch_name(files[i]));
					++applied;
				} else {
					if (failed == PATCH_NONE) failed = r;
					size_t l = strlen(patched.skipped);
					snprintf(patched.skipped + l, sizeof(patched.skipped) - l, "%s%s", l ? " + " : "", patch_name(files[i]));
				}
			}
			patched.result = failed == PATCH_NONE ? PATCH_APPLIED : applied ? PATCH_PARTIAL : failed;
			if (!applied) snprintf(patched.names, sizeof(patched.names), "%s", patched.skipped);
			if (applied) {
				patched.data = rom;
				patched.size = romN;
				rom = NULL;
			}
		}
		free(rom);
	}
	*result = patched.result;
	if (fileCrc) *fileCrc = patched.fileCrc;
	if (patchName) snprintf(patchName, 256, "%s", patched.names);
	if (skipped) snprintf(skipped, 256, "%s", patched.skipped);
	uint8_t* copy = NULL;
	if (patched.data && (copy = malloc(patched.size))) {
		memcpy(copy, patched.data, patched.size);
		*size = patched.size;
	}
	pthread_mutex_unlock(&patchedLock);
	return copy;
}

static __thread bool openUnpatched;
void emu_open_unpatched(bool on) {
	openUnpatched = on;
}
static uint8_t* patched_rom(const char* romPath, size_t* size, int* result, char* patchName, uint32_t* fileCrc,
                            char* skipped) {
	if (openUnpatched) {
		*result = PATCH_NONE;
		return NULL;
	}
	static char files[PLAN_MAX][1024];
	static pthread_mutex_t filesLock = PTHREAD_MUTEX_INITIALIZER;
	int n = 0;
	bool planned = false;
	pthread_mutex_lock(&filesLock);
	pthread_mutex_lock(&patchedLock);
	if (plan.rom[0] && !strcmp(plan.rom, romPath)) {
		planned = true;
		for (int i = 0; i < plan.n; ++i) memcpy(files[n++], plan.files[i], sizeof(files[0]));
	}
	pthread_mutex_unlock(&patchedLock);
	if (!planned && patch_find(romPath, files[0], sizeof(files[0]))) n = 1;
	uint8_t* p = patched_with(romPath, files, n, size, result, patchName, fileCrc, skipped);
	pthread_mutex_unlock(&filesLock);
	return p;
}

uint8_t* emu_rom_read_patched(const char* path, char files[][1024], int n, size_t* size, int* patch, char* patchName) {
	int r;
	uint8_t* p = patched_with(path, files, n, size, &r, patchName, NULL, NULL);
	if (patch) *patch = r;
	return p ? p : emu_rom_read_all(path, size);
}

uint8_t* emu_rom_read_played(const char* path, size_t* size, int* patch, char* patchName, uint32_t* fileCrc) {
	int r;
	uint8_t* p = patched_rom(path, size, &r, patchName, fileCrc, NULL);
	if (patch) *patch = r;
	if (p) return p;
	uint8_t* rom = emu_rom_read_all(path, size);
	if (rom && fileCrc) *fileCrc = doCrc32(rom, *size);
	return rom;
}

/* ---------------------------------------------- one ROM, several cores
 * The game, its hidden copy and its logo's core run the same cartridge. On
 * the console its 32 MiB can't be had twice, so the cores opened on a ROM
 * that another has open (same file, same patches) read that one's buffer;
 * the buffer goes when the last of them closes. */
typedef struct SharedRom {
	char key[1100];
	uint8_t* rom;
	uint32_t romSize, romMask;
	uint32_t crc;
	int users;
	/* what emu_open tells of the ROM, for the cores that borrow it unread
	 * (the console: no second reading of the file) */
	char path[1024];
	int patch;
	char patchName[sizeof(((Emu*) 0)->patchName)];
	uint32_t fileCrc;
} SharedRom;
#define SHARED_MAX 4
static SharedRom sharedRoms[SHARED_MAX];
static pthread_mutex_t sharedLock = PTHREAD_MUTEX_INITIALIZER;

static void shared_key(const char* romPath, const char* patchName, char* key, size_t n) {
	struct stat st;
	bool ok = stat(romPath, &st) == 0;
	snprintf(key, n, "%s|%lld|%lld|%s", romPath, ok ? (long long) st.st_size : -1LL, ok ? (long long) st.st_mtime : -1LL,
	         patchName ? patchName : "");
}

static void split_release(ArmCore* c);
static void split_frame(ArmCore* c);
static bool hudFresh; /* (a new HUD picture since emu_hud_fresh last asked) */

/* ---------------------------------------------- battery save */

static size_t save_size(struct GBA* gba) {
	return gba->savedata.type == SAVEDATA_AUTODETECT ? 0 : savedataSize(gba);
}

static void save_read(ArmCore* c) {
	size_t n = 0;
	uint8_t* file = read_file(c->savePath, &n);
	if (!file) return;
	if (n > sizeof(c->gba->savedata.storage)) n = sizeof(c->gba->savedata.storage);
	memcpy(c->gba->savedata.storage, file, n);
	free(file);
}

/* Written to a new file, then put in the old one's place. */
static bool save_file(const char* path, const void* data, size_t n) {
	size_t len = strlen(path) + 8;
	char* tmp = malloc(len);
	if (!tmp) return false;
	snprintf(tmp, len, "%s.new", path);
	FILE* f = fopen(tmp, "wb");
	bool ok = f && fwrite(data, 1, n, f) == n;
	if (f) ok = fclose(f) == 0 && ok;
	if (ok) {
		remove(path); /* (FAT: rename doesn't replace) */
		ok = rename(tmp, path) == 0;
	}
	if (!ok) {
		fprintf(stderr, "save: couldn't write %s\n", path);
		remove(tmp);
	}
	free(tmp);
	return ok;
}

/* Writes made while playing go to a thread of their own: on the 3DS a save
 * written to the SD card took the game about 150 ms (Mario Kart writes its
 * save in races: a hitch each time). The newest copy waiting replaces an
 * older one not started yet. */
static struct {
	pthread_mutex_t lock;
	pthread_cond_t wake, idle;
	bool started, busy;
	char* path; /* (waiting: the file and a copy of the save) */
	void* data;
	size_t n;
} saver = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, PTHREAD_COND_INITIALIZER, false, false, NULL, NULL, 0 };

static void* saver_main(void* arg) {
	(void) arg;
	pthread_mutex_lock(&saver.lock);
	for (;;) {
		while (!saver.path) pthread_cond_wait(&saver.wake, &saver.lock);
		char* path = saver.path;
		void* data = saver.data;
		size_t n = saver.n;
		saver.path = NULL, saver.data = NULL;
		saver.busy = true;
		pthread_mutex_unlock(&saver.lock);
		save_file(path, data, n);
		free(path);
		free(data);
		pthread_mutex_lock(&saver.lock);
		saver.busy = false;
		pthread_cond_broadcast(&saver.idle);
	}
	return NULL;
}

/* Until every write handed over is on the card. */
static void saver_wait(void) {
	pthread_mutex_lock(&saver.lock);
	while (saver.path || saver.busy) pthread_cond_wait(&saver.idle, &saver.lock);
	pthread_mutex_unlock(&saver.lock);
}

static bool save_write(ArmCore* c) {
	size_t n = save_size(c->gba);
	if (!c->savePath || !n) return false;
	saver_wait();
	return save_file(c->savePath, c->gba->savedata.storage, n);
}

static void save_write_later(ArmCore* c) {
	size_t n = save_size(c->gba);
	if (!c->savePath || !n) return;
	char* path = strdup(c->savePath);
	void* data = malloc(n);
	pthread_mutex_lock(&saver.lock);
	if (!saver.started && path && data) {
		pthread_t th;
		saver.started = pthread_create(&th, NULL, saver_main, NULL) == 0;
		if (saver.started) pthread_detach(th);
	}
	if (!saver.started || !path || !data) {
		pthread_mutex_unlock(&saver.lock);
		free(path);
		free(data);
		save_write(c);
		return;
	}
	memcpy(data, c->gba->savedata.storage, n);
	free(saver.path);
	free(saver.data);
	saver.path = path, saver.data = data, saver.n = n;
	pthread_cond_signal(&saver.wake);
	pthread_mutex_unlock(&saver.lock);
}

/* The game's writes to its save go to the file once they've stopped for a
 * quarter of a second (and as the game is closed). */
static void save_tick(ArmCore* c) {
	if (!c->savePath) return;
	if (c->gba->savedata.dirty) {
		c->gba->savedata.dirty = false;
		c->savePending = true;
		c->saveQuiet = 0;
	} else if (c->savePending && ++c->saveQuiet >= 15) {
		c->savePending = false;
		save_write_later(c);
	}
}

/* ---------------------------------------------- the warm list */

/* armGBA's list of the cartridge code the game ran compiled, kept between
 * runs (as armGBA-3DS keeps it): the next run compiles it in the frames'
 * spare time before the game gets there, not in a burst when it does (a race
 * in Mario Kart reached new code for minutes: 50-150 ms frames). */
#ifdef __3DS__
#define WARM_DIR "/3ds/gba-ds/warm"
#define WARM_MAGIC 0x4D524157u /* "WARM" */
#define WARM_MOST (1 << 16)

static void warm_load(ArmCore* c, uint32_t romCrc) {
	snprintf(c->warmPath, sizeof(c->warmPath), WARM_DIR "/%08lX.warm", (unsigned long) romCrc);
	FILE* f = fopen(c->warmPath, "rb");
	if (!f) return;
	uint32_t head[2];
	uint32_t* pairs = NULL;
	if (fread(head, 4, 2, f) == 2 && head[0] == WARM_MAGIC && head[1] <= WARM_MOST) {
		pairs = malloc((size_t) head[1] * 8 + 8);
		if (pairs && fread(pairs, 8, head[1], f) == head[1]) {
			jitWarmGive(c->gba, pairs, head[1]);
			fprintf(stderr, "warm list: %lu blocks from %s\n", (unsigned long) head[1], c->warmPath);
		}
	}
	free(pairs);
	fclose(f);
}

static void warm_save(ArmCore* c) {
	if (!c->warmPath[0] || !c->gba->jit) return;
	uint32_t* data = malloc(8 + (size_t) WARM_MOST * 8);
	if (!data) return;
	size_t n = jitWarmTake(c->gba, data + 2, WARM_MOST);
	data[0] = WARM_MAGIC;
	data[1] = (uint32_t) n;
	if (n) {
		mkdir(WARM_DIR, 0777);
		char tmp[80];
		snprintf(tmp, sizeof(tmp), "%s.new", c->warmPath);
		FILE* f = fopen(tmp, "wb");
		bool ok = f && fwrite(data, 1, 8 + n * 8, f) == 8 + n * 8;
		if (f) ok = fclose(f) == 0 && ok;
		if (ok) {
			remove(c->warmPath);
			ok = rename(tmp, c->warmPath) == 0;
		}
		if (!ok) remove(tmp);
		fprintf(stderr, "warm list: %lu blocks to %s%s\n", (unsigned long) n, c->warmPath, ok ? "" : " (couldn't write it)");
	}
	free(data);
}
#else
static void warm_save(ArmCore* c) { (void) c; }
#endif

/* ---------------------------------------------- open, close, frames */

static void close_core(ArmCore* c) {
	if (!c) return;
	if (c->gba) {
		warm_save(c);
		if (c->savePath && (c->savePending || c->gba->savedata.dirty)) save_write(c);
		else if (c->savePath) saver_wait(); /* (the last one handed over, on the card before the app can end) */
		if (c->cheatsOn) cheatsClear(&c->cheats, c->gba);
		if (c->shared) {
			pthread_mutex_lock(&sharedLock);
			c->gba->rom = NULL; /* gbaDestroy frees what's there */
			if (--c->shared->users == 0) {
				free(c->shared->rom);
				memset(c->shared, 0, sizeof(*c->shared));
			}
			pthread_mutex_unlock(&sharedLock);
		}
		/* (its render thread first: it draws with the hooks) */
		renderThreadStop(c->gba);
		split_release(c);
		renderSetHooks(c->gba, NULL);
		gbaDestroy(c->gba);
	}
	free(c->markFrame);
	free(c->savePath);
	free(c->ring);
	free(c);
}

int emuRenderWorkers = 1;
bool emuHiddenCopy;

/* ---- what dev's emu.h has that armGBA doesn't do yet. Each says "not here", and the app goes on as without it. */

/* (issue #85, the Game Boy Player's rumble: armGBA doesn't play the part of one, so no game finds it) */
bool emu_gbp;
bool emu_gbp_found(const Emu* e) {
	(void) e;
	return false;
}

/* (hud.bgLive, the level's own scenery laid still behind the HUD (Kurukuru Kururin): it takes a third renderer,
 * which armGBA's HUD split doesn't have. Nothing is ever drawn or picked, so hud.c keeps the HUD's plain backdrop) */
void emu_hud_bg(Emu* e, unsigned layers, uint32_t* buf) {
	(void) e, (void) layers, (void) buf;
}
bool emu_hud_bg_drawn(void) {
	return false;
}
int emu_hud_bg_still(void) {
	return -1;
}
void emu_hud_bg_still_hold(bool hold) {
	(void) hold;
}
void emu_hud_bg_still_pick(const StillPick* pick) {
	(void) pick;
}
uint32_t emu_backdrop(void) {
	return 0; /* (asked only for that picture) */
}

/* (a libretro frontend's speculative frame: the app never asks for one) */
void emu_frame_aside(Emu* e, uint32_t keys) {
	emu_frame(e, keys);
}

/* What src/emu.c has for libmgba's Game Boy core, the cartridge's motor and the BIOS's states (GBA DS 1.6): armGBA
 * here runs GBA games only (emu_is_rom_name takes no .gb), drives no motor, and its states don't depend on which
 * BIOS made them. */
bool emu_is_gb(const Emu* e) {
	(void) e;
	return false;
}
int emu_gb_kind(const Emu* e) {
	(void) e;
	return 0;
}
bool emu_gb_sgb(const Emu* e) {
	(void) e;
	return false;
}
bool emu_gb_sgb_header(const Emu* e) {
	(void) e;
	return false;
}
void emu_gb_border_wanted(bool on) {
	(void) on;
}
bool emu_gb_border(const Emu* e) {
	(void) e;
	return false;
}
const uint32_t* emu_gb_border_px(const Emu* e) {
	(void) e;
	return NULL;
}

/* What GBA DS 1.7 added to src/emu.c, as far as armGBA here goes. */

/* Background work on the caller's thread (exact runs: tests), as src/emu.c has it. */
static int syncWork = -1;
void emu_set_sync_work(bool on) {
	syncWork = on;
}
bool emu_sync_work(void) {
	if (syncWork < 0) {
		const char* e = getenv("GBADS_SYNC");
		syncWork = e && atoi(e);
	}
	return syncWork;
}

/* Widescreen patches (docs/WIDESCREEN.md): the marker is read as src/emu.c reads it, but armGBA draws 240 x 160
 * only, so the wider picture is never on: a patched game plays in its 240 columns. */
#define WIDE_MAGIC "GBADS-WIDESCREEN"
bool emu_wide_parse(const uint8_t* rom, size_t size, EmuWide* out) {
	memset(out, 0, sizeof(*out));
	if (!rom || size < 32) return false;
	for (size_t at = 0; at + 32 <= size; at += 16) {
		const uint8_t* p = rom + at;
		if (p[0] != 'G' || memcmp(p, WIDE_MAGIC, 16)) continue;
		int ver = p[16], num = p[17], den = p[18];
		int w = p[20] | p[21] << 8, h = p[22] | p[23] << 8;
		if (ver != 1 || !num || !den) continue;
		if (w < GBA_W || h < GBA_H || (w - GBA_W) % 2 || (h - GBA_H) % 2) continue;
		if (w > GBA_W + 2 * WIDE_MARGIN_MAX || h > GBA_H + 2 * WIDE_MARGIN_MAX) continue;
		if (w > GBA_W && h > GBA_H) continue; /* (one axis at a time) */
		out->found = true;
		out->num = num, out->den = den, out->w = w, out->h = h;
		out->offset = (uint32_t) at;
		return true;
	}
	return false;
}
bool emu_wide_ratio(int num, int den, EmuWide* out) {
	memset(out, 0, sizeof(*out));
	if (num <= 0 || den <= 0 || num > 255 || den > 255) return false;
	int w = GBA_W, h = GBA_H;
	if (num * GBA_H >= den * GBA_W) {
		w = (GBA_H * num * 2 + den) / (2 * den); /* (rounded) */
		w -= (w - GBA_W) % 2;
	} else {
		h = (GBA_W * den * 2 + num) / (2 * num);
		h -= (h - GBA_H) % 2;
	}
	if (w > GBA_W + 2 * WIDE_MARGIN_MAX || h > GBA_H + 2 * WIDE_MARGIN_MAX) return false;
	*out = (EmuWide) { .found = true, .num = num, .den = den, .w = w, .h = h };
	return true;
}
bool emu_wide_find(const Emu* e, EmuWide* out) {
	(void) e;
	memset(out, 0, sizeof(*out));
	return false;
}
bool emu_wide_on(Emu* e, const EmuWide* w) {
	(void) e, (void) w;
	return false;
}
bool emu_wide_set(Emu* e, const EmuWide* w) {
	(void) e, (void) w;
	return false;
}
bool emu_wide_active(void) {
	return false;
}
int emu_wide_w(void) {
	return GBA_W;
}
int emu_wide_h(void) {
	return GBA_H;
}
const uint32_t* emu_wide_compose(const uint32_t* centre) {
	return centre;
}

/* The HUD's sprites moved or given other tiles in its picture only (Mario Pinball Land's counters, MPL-3; hud.retile):
 * armGBA's second picture is drawn from the game's own sprite table, so these are left as the game has them. */
void emu_hud_place(const uint8_t how[128], const uint16_t ab[128][2]) {
	(void) how, (void) ab;
}
void emu_hud_retile(const int* oamIndex, const uint16_t* tile, int n) {
	(void) oamIndex, (void) tile, (void) n;
}

/* A word of a saved state's RAM changed (the climbing copy, src/climb.c, which the 3DS never opens: second.c). */
bool emu_state_patch32(Emu* e, void* state, uint32_t addr, uint32_t orig, uint32_t word) {
	(void) e, (void) state, (void) addr, (void) orig, (void) word;
	return false;
}
void emu_gb_colours(int colors, const uint32_t* rgb, bool mono) {
	(void) colors, (void) rgb, (void) mono;
}
float emu_rumble_level(const Emu* e) {
	(void) e;
	return 0.0f;
}
BiosRefusal emu_state_file_bios_refusal(Emu* e, const char* path) {
	(void) e, (void) path;
	return BIOS_REFUSAL_NONE;
}

/* (a GBA header with no code keeps none here: src/emu.c looks its whole file's CRC32 up, a read of the whole game off
 * the SD card for each such file in the list) */
bool emu_rom_file_code(const char* path, char code[5]) {
	uint8_t h[EMU_HEADER_MAX];
	return emu_rom_header(path, h, sizeof(h)) && emu_rom_code(h, sizeof(h), code);
}

/* The game's code and title from its header, as src/emu.c has them for a GBA game. */
bool emu_rom_code(const uint8_t* h, size_t n, char code[5]) {
	if (n < 0xB0) return false;
	memcpy(code, h + 0xAC, 4);
	code[4] = 0;
	return true;
}
void emu_rom_title(const uint8_t* h, size_t n, char title[17]) {
	title[0] = 0;
	if (n < 0xA0 + 12) return;
	memcpy(title, h + 0xA0, 12);
	title[12] = 0;
	for (int i = 0; i < 12; ++i) {
		if (title[i] && (title[i] < 0x20 || title[i] > 0x7E)) title[i] = '_';
	}
}

/* The sun sensor's reading (Boktai), as src/emu.c gives mGBA: the setting's level (0-10) in mGBA's own steps,
 * lower the brighter. Set before each frame. */
int emu_solar_level = 6;
static uint8_t solar_reading(void) {
	static const uint8_t levels[10] = { 5, 11, 18, 27, 42, 62, 84, 109, 139, 183 };
	int level = emu_solar_level < 0 ? 0 : emu_solar_level > 10 ? 10 : emu_solar_level;
	return (uint8_t) (0xFF - (0x16 + (level > 0 ? levels[level - 1] : 0)));
}

/* The player's own GBA BIOS (Settings > System): its 16 KiB, read once and kept (each machine maps it). */
char emu_bios_path[512];
BiosFile emu_bios_check(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return BIOS_FILE_MISSING;
	static uint8_t probe[SIZE_BIOS + 1];
	size_t n = fread(probe, 1, sizeof(probe), f);
	fclose(f);
	if (n != SIZE_BIOS) return BIOS_FILE_SIZE;
	/* (its reset vector: a branch, as every GBA BIOS starts) */
	return probe[3] == 0xEA ? BIOS_FILE_OK : BIOS_FILE_NOT_BIOS;
}
static const uint8_t* own_bios(void) {
	static uint8_t file[SIZE_BIOS];
	static char loaded[512];
	if (!emu_bios_path[0]) return NULL;
	if (!strcmp(loaded, emu_bios_path)) return file;
	if (emu_bios_check(emu_bios_path) != BIOS_FILE_OK) return NULL;
	FILE* f = fopen(emu_bios_path, "rb");
	bool ok = f && fread(file, 1, sizeof(file), f) == sizeof(file);
	if (f) fclose(f);
	loaded[0] = 0;
	if (!ok) return NULL;
	snprintf(loaded, sizeof(loaded), "%s", emu_bios_path);
	return file;
}

bool emu_open(Emu* e, const char* romPath, const char* savePath, bool audio) {
	memset(e, 0, sizeof(*e));
	ArmCore* c = calloc(1, sizeof(*c));
	if (!c) return false;
	e->core = (struct mCore*) c;
	c->layers = 0x1F;
#ifdef __3DS__
	/* (the game's own core is the one with sound: the large share of the
	 * recompiler's memory, and the console's other cores to draw and mix on) */
	pthread_mutex_lock(&sharedLock);
	/* (the ROM's buffer, set aside before the recompiler's code memory and
	 * the machine are made, and given back just before the ROM is read into
	 * it: after a while in the game list (the logos' copies coming and going)
	 * the heap had 30 MiB free but not 8 in one piece once the game's code
	 * memory was placed, and Pokémon Pinball didn't start) */
	void* romRoom = NULL;
	size_t romRoomSize = 0;
	{
		/* (the ROM is read after the machine is made: its size, so that the
		 * recompiler leaves it room; a .zip's from its directory, 16 MiB if
		 * that can't be read) */
		size_t toLoad = 0;
		bool held = false;
		for (int i = 0; i < SHARED_MAX; ++i) held |= sharedRoms[i].users && !strcmp(sharedRoms[i].path, romPath);
		struct stat rst;
		if (!held && emu_is_archive_name(romPath)) {
			zip_first_rom(romPath, 0, &toLoad, true);
			if (!toLoad) toLoad = 16u << 20;
		} else if (!held) {
			toLoad = stat(romPath, &rst) ? 16u << 20 : (size_t) rst.st_size;
		}
		if (toLoad) romRoom = malloc(romRoomSize = gbaRomBufferSize(toLoad));
		/* (set aside already: the heap free doesn't count it, so nothing more
		 * is kept for it) */
		host_jit_main(audio, romRoom ? 0 : toLoad, emuHiddenCopy);
	}
	c->gba = gbaCreate();
	pthread_mutex_unlock(&sharedLock);
#else
	c->gba = gbaCreate();
#endif
	if (!c->gba) {
		fprintf(stderr, "armGBA: no memory for a core\n");
		goto fail;
	}
	struct GBA* gba = c->gba;
	c->hooks.context = c;
	renderSetHooks(gba, &c->hooks);
	gbaLoadBios(gba, armgbaBios, SIZE_BIOS);
	if (own_bios()) gbaLoadBios(gba, own_bios(), SIZE_BIOS);
#ifndef __3DS__
	{
		/* GBADS_BIOS=<a GBA BIOS> (tests: the same BIOS on libmgba and armGBA, 3ds/test/dualrun.py) */
		static uint8_t file[SIZE_BIOS];
		FILE* bf = getenv("GBADS_BIOS") ? fopen(getenv("GBADS_BIOS"), "rb") : NULL;
		if (bf && fread(file, 1, sizeof(file), bf) == sizeof(file)) gbaLoadBios(gba, file, SIZE_BIOS);
		else if (getenv("GBADS_BIOS")) fprintf(stderr, "GBADS_BIOS: can't load %s\n", getenv("GBADS_BIOS"));
		if (bf) fclose(bf);
	}
#endif

	size_t size = 0;
	uint8_t* rom = NULL;
	bool ok = false;
	SharedRom* s = NULL;
	SharedRom* spare = NULL;
#ifdef __3DS__
	/* A core opened on the file another has open takes that one's cartridge
	 * as it is: neither the file read again nor 32 MiB more, which aren't
	 * there to be had. */
	pthread_mutex_lock(&sharedLock);
	for (int i = 0; i < SHARED_MAX; ++i) {
		if (sharedRoms[i].users && !strcmp(sharedRoms[i].path, romPath)) s = &sharedRoms[i];
	}
	if (s) {
		gbaOfferRom(s->rom);
		ok = gbaLoadRom(gba, s->rom, s->romSize);
		if (gbaOfferedRom()) {
			gbaOfferRom(NULL);
			ok = false;
		}
		if (ok) {
			++s->users;
			c->shared = s;
			e->patch = s->patch;
			memcpy(e->patchName, s->patchName, sizeof(e->patchName));
			e->fileCrc = s->fileCrc;
			e->romCrc = s->crc;
			memcpy(e->gameCode, s->romSize >= 0xB0 ? (const char*) s->rom + 0xAC : "\0\0\0\0", 4);
			e->gameCode[4] = 0;
		}
	}
	pthread_mutex_unlock(&sharedLock);
	if (s && !ok) {
		fprintf(stderr, "could not borrow the ROM of %s\n", romPath);
		goto fail;
	}
#endif
	if (!s) {
#ifdef __3DS__
		/* (the ROM is read into the room set aside for it: read_block) */
		readRoom = romRoom, readRoomSize = romRoom ? romRoomSize : 0;
		romRoom = NULL;
#endif
		rom = emu_rom_read_played(romPath, &size, &e->patch, e->patchName, &e->fileCrc);
#ifdef __3DS__
		/* (not used: the ROM came from the patched copy, or wasn't read) */
		free(readRoom);
		readRoom = NULL, readRoomSize = 0;
#endif
		{
			/* (the names of the ones left out, as src/emu.c reports them) */
			int r;
			size_t n2 = 0;
			char names[256];
			uint8_t* again = e->patch == PATCH_PARTIAL ? patched_rom(romPath, &n2, &r, names, NULL, e->patchSkipped) : NULL;
			free(again);
		}
		if (!rom) {
			fprintf(stderr, "could not load ROM %s\n", romPath);
			goto fail;
		}
		e->romCrc = doCrc32(rom, size);
		if (e->patch != PATCH_APPLIED && e->patch != PATCH_PARTIAL) e->fileCrc = e->romCrc;
		memcpy(e->gameCode, size >= 0xB0 ? (const char*) rom + 0xAC : "\0\0\0\0", 4);
		e->gameCode[4] = 0;

		/* The first core on this ROM loads it; the others read its buffer. */
		char key[1100];
		shared_key(romPath, e->patchName, key, sizeof(key));
		pthread_mutex_lock(&sharedLock);
		for (int i = 0; i < SHARED_MAX; ++i) {
			if (sharedRoms[i].users && !strcmp(sharedRoms[i].key, key) && sharedRoms[i].crc == e->romCrc) s = &sharedRoms[i];
			else if (!sharedRoms[i].users && !spare) spare = &sharedRoms[i];
		}
		if (s) {
			/* (what gbaLoadRom works out from the cartridge besides copying it) */
			ok = gbaLoadRom(gba, rom, size);
			if (ok) {
				free(gba->rom);
				gba->rom = s->rom;
				gba->romSize = s->romSize;
				gba->romMask = s->romMask;
				++s->users;
				c->shared = s;
			}
		} else {
#ifdef __3DS__
			/* the buffer the file was read into becomes the cartridge */
			size_t whole = gbaRomBufferSize(size);
			uint8_t* grown = whole > size ? realloc(rom, whole) : rom;
			if (grown) {
				rom = grown;
				if (whole > size) memset(rom + size, 0, whole - size);
				gbaOfferRom(rom);
			}
#endif
			ok = gbaLoadRom(gba, rom, size);
#ifdef __3DS__
			if (gbaOfferedRom()) gbaOfferRom(NULL);
			else if (ok) rom = NULL; /* taken */
#endif
			if (ok && spare && gba->rom) {
				snprintf(spare->key, sizeof(spare->key), "%s", key);
				spare->rom = gba->rom;
				spare->romSize = gba->romSize;
				spare->romMask = gba->romMask;
				spare->crc = e->romCrc;
				spare->users = 1;
				snprintf(spare->path, sizeof(spare->path), "%s", romPath);
				spare->patch = e->patch;
				memcpy(spare->patchName, e->patchName, sizeof(spare->patchName));
				spare->fileCrc = e->fileCrc;
				c->shared = spare;
			}
		}
		pthread_mutex_unlock(&sharedLock);
		free(rom);
		if (!ok) {
			fprintf(stderr, "could not load ROM %s\n", romPath);
			goto fail;
		}
	}

#ifdef __3DS__
	free(romRoom), romRoom = NULL; /* (a cartridge borrowed from another core: not needed) */
#endif
	gba->savedata.backed = true;
	if (savePath) {
		c->savePath = strdup(savePath);
		if (c->savePath) save_read(c);
	}
	gbaReset(gba, true);
	gba->savedata.dirty = false;
#ifdef __3DS__
	if (audio) {
		/* (render_workers = 2: a second thread draws every other line, on the
		 * fourth core beside the hidden copy. Late: each frame is shown one
		 * frame after it's made, so the game never waits for the drawing; the
		 * HUD picture, drawn one frame in hooks.secondEvery (6), with it) */
		if (renderThreadStart(gba, true, emuRenderWorkers == 2, false)) renderSetHooks(gba, &c->hooks), c->late = true;
		audioThreadStart(gba);
		warm_load(c, e->romCrc);
	}
#else
	/* (GBADS_RENDER_THREAD=1, tests: drawn on a thread as the console's game is;
	 * 2: on two, each drawing every other line) */
	/* (GBADS_RENDER_LATE=1: the game itself a frame late, as on the 3DS; its
	 * hidden copies aren't) */
	if (getenv("GBADS_RENDER_THREAD") && renderThreadStart(gba, audio && getenv("GBADS_RENDER_LATE") != NULL, atoi(getenv("GBADS_RENDER_THREAD")) == 2, false))
		renderSetHooks(gba, &c->hooks), c->late = audio && getenv("GBADS_RENDER_LATE") != NULL;
#endif

	e->fb = calloc(GBA_W * GBA_H, sizeof(uint32_t));
	e->audio = audio;
	if (audio) {
		c->ringCap = 8192;
		c->ring = calloc(c->ringCap, 2 * sizeof(int16_t));
	}
	cheatsInit(&c->cheats);
	if (!e->fb || (audio && !c->ring)) goto fail;
#ifdef __3DS__
	host_mem_note(audio ? "the game opened" : "a copy opened");
#endif
	return true;
fail:
#ifdef __3DS__
	free(romRoom);
#endif
	close_core(c);
	e->core = NULL;
	free(e->fb);
	e->fb = NULL;
	return false;
}

static Emu* rewindOwner;
void emu_close(Emu* e) {
	if (e->core) {
		if (rewindOwner == e) emu_rewind_deinit();
		close_core(AC(e));
		e->core = NULL;
	}
	free(e->fb);
	e->fb = NULL;
}

bool emu_cancelled(const Emu* e) {
	return e->cancel && *e->cancel;
}

/* armGBA's picture is the GBA's own 15-bit colours; GBA DS wants mGBA's
 * 32-bit ones (bytes R, G, B, X), widened the way mGBA widens them. */
#define MARK_555 0x7C1F
static void take_picture(Emu* e) {
	const uint16_t* src = (const uint16_t*) AC(e)->gba->renderer.frame;
	const uint16_t* mark = AC(e)->markFrame;
	uint32_t* dst = e->fb;
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		uint32_t v = src[i];
		uint32_t c = ((v << 3) & 0xF8) | ((v << 6) & 0xF800) | ((v << 9) & 0xF80000);
		/* (emu_mark_backdrop: the backdrop's pixels told apart by their
		 * fourth byte, as mGBA's flags there tell them apart) */
		dst[i] = c | ((c >> 5) & 0x070707) | (mark && mark[i] == MARK_555 ? 0xFC000000u : 0xFF000000u);
	}
}

static void run_frame(Emu* e, uint32_t keys, bool draw) {
	if (emu_cancelled(e)) return;
	ArmCore* c = AC(e);
	struct GBA* gba = c->gba;
	++e->frames;
	gbaSetKeys(gba, (uint16_t) keys);
	gba->gpio.luminance = solar_reading();
	videoSetDrawSkipped(!draw);
	uint32_t const frame = gba->video.frameCounter;
#ifdef __3DS__
	if (c->ring) {
		/* (the game: past 1.5 ms of compiling in a frame, code met for the
		 * first times is stepped through a few times more before it's
		 * compiled, and compiled in a later frame if it doesn't come round
		 * again; a Mario Kart race frame has about that much to spare: 4 ms
		 * made 18-22 ms frames) */
		extern uint64_t jitCompileTicks, jitCompileBudget, jitCompileFrameStart;
		jitCompileFrameStart = jitCompileTicks;
		jitCompileBudget = 268111 * 3 / 2;
	}
#endif
	do {
		gbaRunPart(gba);
	} while (gba->video.frameCounter == frame);
	videoSetDrawSkipped(false);
	audioThreadKick(gba);
	if (c->cheatsOn) cheatsApply(&c->cheats, gba);
	if (draw) take_picture(e);
	if (draw) split_frame(c);
	audioThreadTake(gba);
	if (c->ring) {
		const int16_t* in = (const int16_t*) gba->audio.out;
		for (uint32_t i = 0; i < gba->audio.outCount; ++i) {
			if (c->ringCount == c->ringCap) { /* nobody's reading: the oldest goes */
				c->ringHead = (c->ringHead + 1) % c->ringCap;
				--c->ringCount;
			}
			size_t at = (c->ringHead + c->ringCount) % c->ringCap;
			c->ring[at * 2] = in[i * 2];
			c->ring[at * 2 + 1] = in[i * 2 + 1];
			++c->ringCount;
		}
	}
	gba->audio.outCount = 0;
	save_tick(c);
}

void emu_tidy(Emu* e) {
	ArmCore* c = AC(e);
	size_t size = 0;
	size_t used = c && c->gba ? jitCodeUsed(c->gba, &size) : 0;
	/* (three quarters: since armGBA reuses a full stretch part's room and caps careful
	 * copies, Mario Kart's code levels off at about 60% of its 13 MiB, and emptying it at
	 * 40% only cost a 120 ms frame between races, 2026-11-16) */
	if (size && (used > size / 4 * 3 || getenv("GBADS_TIDY_ALWAYS"))) { /* (GBADS_TIDY_ALWAYS: tests) */
		/* (what it had compiled goes back on the warm list, for the frames'
		 * spare time to compile again before the race) */
		enum { MOST = 1 << 16 };
		uint32_t* list = malloc((size_t) MOST * 8);
		size_t n = list ? jitWarmTake(c->gba, list, MOST) : 0;
		jitFlush(c->gba);
		if (n) jitWarmGive(c->gba, list, n);
		free(list);
		fprintf(stderr, "code memory emptied off the race: %lu of %lu KiB used, %lu blocks to compile again\n", (unsigned long) (used >> 10),
		        (unsigned long) (size >> 10), (unsigned long) n);
	}
}

bool emu_idle_step(Emu* e) {
#ifdef __3DS__
	ArmCore* c = AC(e);
	size_t size = 0;
	/* (the list into at most 20% of the code memory: the rest for what the
	 * game compiles as it goes, 7-9 MiB in a race of Mario Kart's; armGBA's
	 * own limit is half) */
	if (c && c->gba && c->ring && jitCodeUsed(c->gba, &size) > size / 10 * 2) return false;
	return c && c->gba && c->ring && jitWarmStep(c->gba);
#else
	(void) e;
	return false;
#endif
}

void emu_frame(Emu* e, uint32_t keys) {
	run_frame(e, keys, true);
}

void emu_frame_blind(Emu* e, uint32_t keys) {
	run_frame(e, keys, false);
}

void emu_reset(Emu* e) {
	gbaReset(AC(e)->gba, true);
}

size_t emu_audio_read(Emu* e, int16_t* out, size_t maxFrames) {
	ArmCore* c = AC(e);
	if (!c->ring) return 0;
	size_t n = c->ringCount < maxFrames ? c->ringCount : maxFrames;
	for (size_t i = 0; i < n; ++i) {
		size_t at = (c->ringHead + i) % c->ringCap;
		out[i * 2] = c->ring[at * 2];
		out[i * 2 + 1] = c->ring[at * 2 + 1];
	}
	c->ringHead = (c->ringHead + n) % c->ringCap;
	c->ringCount -= n;
	return n;
}

unsigned emu_audio_rate(Emu* e) {
	(void) e;
	return 32768;
}

/* ---------------------------------------------- states */

size_t emu_state_size(Emu* e) {
	(void) e;
	return gbaStateSize();
}

bool emu_state_save(Emu* e, void* buf) {
	gbaSaveState(AC(e)->gba, buf);
	return true;
}

/* The core's layer switches aren't the machine's: a state leaves them. */
static void layers_apply(ArmCore* c);

bool emu_state_load(Emu* e, const void* buf) {
	ArmCore* c = AC(e);
	/* (the borrowed cartridge is this core's own business, not the state's) */
	bool ok = gbaLoadState(c->gba, buf, gbaStateSize());
	layers_apply(c);
	return ok;
}

/* A state file: a header, armGBA's state (which holds the battery save as it
 * was), then GBA DS's own data (emu_state_save_file_as's extra). Not mGBA's
 * format: the other builds' states don't load here, nor these there. */
#define STATE_FILE_MAGIC 0x33534447u /* "GDS3" */
typedef struct {
	uint32_t magic;
	uint32_t romCrc;
	uint32_t stateSize;
	uint32_t extraSize;
} StateFileHeader;

/* (fmt: only armGBA's own here; a RetroArch state would hold an mGBA core's
 * state, which this isn't) */
bool emu_state_save_file_as(Emu* e, const char* path, const void* extra, size_t extraN, StateFormat fmt) {
	if (fmt != STATE_FORMAT_MGBA) {
		fprintf(stderr, "state %s: RetroArch's format isn't made on the 3DS (armGBA's states aren't mGBA's)\n", path);
		return false;
	}
	size_t n = gbaStateSize();
	void* buf = malloc(n);
	if (!buf) return false;
	gbaSaveState(AC(e)->gba, buf);
	StateFileHeader h = { STATE_FILE_MAGIC, e->romCrc, (uint32_t) n, extra ? (uint32_t) extraN : 0 };
	FILE* f = fopen(path, "wb");
	bool ok = f && fwrite(&h, sizeof(h), 1, f) == 1 && fwrite(buf, 1, n, f) == n && (!extra || !extraN || fwrite(extra, 1, extraN, f) == extraN);
	if (f) ok = fclose(f) == 0 && ok;
	free(buf);
	return ok;
}

bool emu_state_save_file(Emu* e, const char* path) {
	return emu_state_save_file_as(e, path, NULL, 0, STATE_FORMAT_MGBA);
}

/* armGBA's own states (GBA DS 3DS's) load; any other file is another
 * emulator's to this build */
StateFileKind emu_state_file_kind(Emu* e, const char* path, bool* fromGbads) {
	(void) e;
	if (fromGbads) *fromGbads = false;
	FILE* f = fopen(path, "rb");
	if (!f) return STATE_FILE_NONE;
	StateFileHeader h;
	bool ours = fread(&h, sizeof(h), 1, f) == 1 && h.magic == STATE_FILE_MAGIC;
	fclose(f);
	if (!ours) return STATE_FILE_OTHER_CORE;
	if (fromGbads) *fromGbads = h.extraSize > 0;
	return h.stateSize == gbaStateSize() ? STATE_FILE_MGBA : STATE_FILE_UNREADABLE;
}

bool emu_state_load_file(Emu* e, const char* path) {
	ArmCore* c = AC(e);
	StateFileHeader h;
	FILE* f = fopen(path, "rb");
	if (!f) {
		fprintf(stderr, "state %s: can't be opened\n", path);
		return false;
	}
	void* buf = NULL;
	bool ok = fread(&h, sizeof(h), 1, f) == 1 && h.magic == STATE_FILE_MAGIC && h.stateSize == gbaStateSize() &&
	          (buf = malloc(h.stateSize)) && fread(buf, 1, h.stateSize, f) == h.stateSize;
	fclose(f);
	if (!ok)
		fprintf(stderr, "state %s: not loaded (%s)\n", path,
		        h.magic != STATE_FILE_MAGIC ? "not a GBA DS 3DS state" : h.stateSize != gbaStateSize() ? "made by another version" : !buf ? "no memory" : "cut short");
	if (ok) {
		/* The battery save stays as it is now: a state never puts an old
		 * save back (mGBA's load left it alone too). */
		size_t keep = sizeof(c->gba->savedata.storage);
		uint8_t* save = c->savePath ? malloc(keep) : NULL;
		if (save) memcpy(save, c->gba->savedata.storage, keep);
		ok = gbaLoadState(c->gba, buf, h.stateSize);
		if (save) {
			memcpy(c->gba->savedata.storage, save, keep);
			free(save);
		}
		layers_apply(c);
		if (!ok) fprintf(stderr, "state %s: the core refused it\n", path);
	}
	free(buf);
	return ok;
}

bool emu_state_file_rom_crc(const char* path, uint32_t* crc) {
	StateFileHeader h;
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	bool ok = fread(&h, sizeof(h), 1, f) == 1 && h.magic == STATE_FILE_MAGIC;
	fclose(f);
	if (ok) *crc = h.romCrc;
	return ok;
}

void* emu_state_file_get_extra(Emu* e, const char* path, size_t* n) {
	(void) e;
	*n = 0;
	StateFileHeader h;
	FILE* f = fopen(path, "rb");
	if (!f) return NULL;
	void* out = NULL;
	if (fread(&h, sizeof(h), 1, f) == 1 && h.magic == STATE_FILE_MAGIC && h.extraSize && h.extraSize < 16 * 1024 * 1024 &&
	    fseek(f, (long) (sizeof(h) + h.stateSize), SEEK_SET) == 0 && (out = malloc(h.extraSize))) {
		if (fread(out, 1, h.extraSize, f) == h.extraSize) *n = h.extraSize;
		else {
			free(out);
			out = NULL;
		}
	}
	fclose(f);
	return out;
}

/* ---------------------------------------------- rewind
 * Whole states in a ring (armGBA has no rewind of its own). A state is
 * 0.8 MB, so the ring is kept short; on the console there's none
 * (EMU_REWIND_MAX 0: the memory is the game's and the recompiler's). */
#ifndef EMU_REWIND_MAX
#ifdef __3DS__
#define EMU_REWIND_MAX 0
#else
#define EMU_REWIND_MAX 64
#endif
#endif
static struct {
	uint8_t** states;
	size_t cap, head, count;
} rw;

void emu_rewind_deinit(void) {
	if (!rewindOwner) return;
	for (size_t i = 0; i < rw.cap; ++i) free(rw.states[i]);
	free(rw.states);
	memset(&rw, 0, sizeof(rw));
	rewindOwner = NULL;
}

void emu_rewind_init(Emu* e, size_t entries) {
	emu_rewind_deinit();
	if (entries > EMU_REWIND_MAX) entries = EMU_REWIND_MAX;
	if (!entries) return;
	rw.states = calloc(entries, sizeof(*rw.states));
	if (!rw.states) return;
	rw.cap = entries;
	rewindOwner = e;
}

void emu_rewind_append(Emu* e) {
	if (rewindOwner != e) return;
	size_t at = (rw.head + rw.count) % rw.cap;
	if (rw.count == rw.cap) {
		at = rw.head;
		rw.head = (rw.head + 1) % rw.cap;
		--rw.count;
	}
	if (!rw.states[at] && !(rw.states[at] = malloc(gbaStateSize()))) return;
	gbaSaveState(AC(e)->gba, rw.states[at]);
	++rw.count;
}

bool emu_rewind_step(Emu* e) {
	if (rewindOwner != e || !rw.count) return false;
	size_t at = (rw.head + rw.count - 1) % rw.cap;
	--rw.count;
	return emu_state_load(e, rw.states[at]);
}

size_t emu_rewind_count(void) {
	return rewindOwner ? rw.count : 0;
}

/* ---------------------------------------------- the game's memory */

uint8_t* emu_memory(Emu* e, int region, size_t* size) {
	struct GBA* gba = e->core ? AC(e)->gba : NULL;
	*size = 0;
	if (!gba) return NULL;
	switch (region) {
	case 2:
		*size = SIZE_EWRAM;
		return gba->ewram;
	case 3:
		*size = SIZE_IWRAM;
		return gba->iwram;
	case 0xE:
		*size = save_size(gba);
		return *size ? gba->savedata.storage : NULL;
	}
	return NULL;
}

/* Reads see memory as it is, with no side effects (the save memory's chips
 * aren't driven: its bytes are read where they lie). */
/* The write-only I/O registers (the backgrounds' offsets and affine
 * parameters, the windows, mosaic, the blend's fade, the DMA addresses),
 * which a read on the bus gives the open bus for. */
static bool io_write_only(uint32_t off) {
	return (off >= 0x010 && off <= 0x046) || off == 0x04C || off == 0x054 || (off >= 0x0A0 && off <= 0x0A7) ||
	       (off >= 0x0B0 && off <= 0x0B7) || (off >= 0x0BC && off <= 0x0C3) || (off >= 0x0C8 && off <= 0x0CF) ||
	       (off >= 0x0D4 && off <= 0x0DB);
}

uint8_t emu_read8(Emu* e, uint32_t a) {
	struct GBA* gba = AC(e)->gba;
	if (a >> 24 == 0xE) return gba->savedata.storage[a & (SIZE_FLASH1M - 1)];
	/* Profiles read registers as mGBA's debug view gives them (src/emu.c's
	 * rawRead): a write-only one as last written, not the open bus. */
	if (a >> 24 == 0x4 && io_write_only(a & 0xFFFFFF)) return (uint8_t) (gba->io[(a & 0x3FE) >> 1] >> ((a & 1) * 8));
	return (uint8_t) (memoryView32(gba, a & ~3u) >> ((a & 3) * 8));
}
uint16_t emu_read16(Emu* e, uint32_t a) {
	return (uint16_t) (emu_read8(e, a) | emu_read8(e, a + 1) << 8);
}
uint32_t emu_read32(Emu* e, uint32_t a) {
	return (uint32_t) emu_read16(e, a) | (uint32_t) emu_read16(e, a + 2) << 16;
}

/* A core that writes to the cartridge (a profile's ROM patch, for that copy
 * only) stops reading the buffer it shares and gets one of its own. */
static bool rom_own(ArmCore* c) {
	if (!c->shared) return true;
	struct GBA* gba = c->gba;
	pthread_mutex_lock(&sharedLock);
	bool ok = true;
	if (c->shared->users > 1) {
#ifdef __3DS__
		size_t n = gbaRomBufferSize(gba->romSize);
#else
		size_t n = SIZE_ROM;
#endif
		uint8_t* own = calloc(1, n);
		ok = own != NULL;
		if (ok) {
			memcpy(own, gba->rom, gba->romSize);
			gba->rom = own;
			--c->shared->users;
			c->shared = NULL;
		}
	} else {
#ifndef __3DS__
		memset(c->shared, 0, sizeof(*c->shared)); /* its only user: the buffer is this core's again */
		c->shared = NULL;
#endif
		/* (the console: still lent, patch and all - a profile's patches are
		 * made by every core on the game, and a second cartridge isn't to
		 * be had) */
	}
	pthread_mutex_unlock(&sharedLock);
	return ok;
}

/* The cartridge is written where it lies; the rest through armGBA's stores,
 * so the renderer and the recompiler hear of it. */
static bool rom_write(ArmCore* c, uint32_t a, uint32_t v, int n) {
	struct GBA* gba = c->gba;
	if (a >> 24 < 8 || a >> 24 > 0xD) return false;
	uint32_t off = a & (SIZE_ROM - 1);
	if (gba->rom && off + (uint32_t) n <= gba->romSize) {
		/* (a patch another core on this cartridge already made: nothing) */
		bool same = true;
		for (int i = 0; i < n; ++i) same = same && gba->rom[off + (uint32_t) i] == (uint8_t) (v >> (8 * i));
		if (same) return true;
		if (!rom_own(c)) return true;
		for (int i = 0; i < n; ++i) gba->rom[off + (uint32_t) i] = (uint8_t) (v >> (8 * i));
		jitInvalidate(gba, a, (uint32_t) n);
	}
	return true;
}
void emu_write8(Emu* e, uint32_t a, uint8_t v) {
	int cycles = 0;
	if (!rom_write(AC(e), a, v, 1)) memoryStore8(AC(e)->gba, a, v, &cycles);
}
void emu_write16(Emu* e, uint32_t a, uint16_t v) {
	int cycles = 0;
	if (!rom_write(AC(e), a, v, 2)) memoryStore16(AC(e)->gba, a, v, &cycles);
}
void emu_write32(Emu* e, uint32_t a, uint32_t v) {
	int cycles = 0;
	if (!rom_write(AC(e), a, v, 4)) memoryStore32(AC(e)->gba, a, v, &cycles);
}

uint16_t emu_io16(Emu* e, uint32_t offset) {
	return AC(e)->gba->io[(offset & 0x3FE) >> 1];
}

/* As mGBA's GBAIOWrite (src/emu.c): through the bus's I/O store, so the
 * register's side effects happen (a background's offset reaches the renderer). */
void emu_io_write16(Emu* e, uint32_t offset, uint16_t value) {
	int cycles = 0;
	memoryStore16(AC(e)->gba, 0x04000000u | (offset & 0x3FE), value, &cycles);
}

const uint16_t* emu_vram(Emu* e) {
	return (const uint16_t*) AC(e)->gba->vram;
}

/* As mGBA's (src/emu.c): the bytes as they are. Through the bus a halfword at
 * a time: a byte stored to background VRAM is written to both halves of its
 * halfword, as on the GBA, which garbled the tiles Sonic Pinball Party's
 * copies carry over (tall.live.carry). An odd byte at either end keeps its
 * neighbour. */
void emu_vram_write(Emu* e, uint32_t off, const void* src, size_t n) {
	struct GBA* gba = AC(e)->gba;
	const uint8_t* p = src;
	int cycles = 0;
	if (off >= SIZE_VRAM) return;
	if (n > SIZE_VRAM - off) n = SIZE_VRAM - off;
	for (size_t i = 0; i < n;) {
		uint32_t const a = off + (uint32_t) i;
		uint16_t half = (uint16_t) (gba->vram[a & ~1u] | gba->vram[(a & ~1u) + 1] << 8);
		if (a & 1) {
			half = (uint16_t) ((half & 0x00FF) | p[i] << 8);
			i += 1;
		} else if (i + 1 < n) {
			half = (uint16_t) (p[i] | p[i + 1] << 8);
			i += 2;
		} else {
			half = (uint16_t) ((half & 0xFF00) | p[i]);
			i += 1;
		}
		memoryStore16(gba, 0x06000000 + (a & ~1u), half, &cycles);
	}
}

void emu_oam_read(Emu* e, uint16_t* out) {
	memcpy(out, AC(e)->gba->oam, SIZE_OAM);
}

void emu_oam_write(Emu* e, const uint16_t* src) {
	int cycles = 0;
	for (uint32_t i = 0; i < SIZE_OAM / 2; ++i) memoryStore16(AC(e)->gba, 0x07000000 + i * 2, src[i], &cycles);
}

/* ---------------------------------------------- what's drawn */

/* armGBA's renderer asks this of each sprite as it lists them (its
 * RenderHooks, third_party/armgba src/video/render.h). */
static bool rules_match(const ArmCore* c, uint16_t a, uint16_t b, uint16_t attrC) {
	int x = (int) ((uint32_t) (b & 0x1FF) << 23) >> 23;
	int y = a & 0xFF;
	if (y >= 160) y -= 256;
	int tile = attrC & 0x3FF;
	int prio = (attrC >> 10) & 3;
	int pal = attrC >> 12;
	bool transformed = (a >> 8) & 1;
	int shape = (a >> 14) & 3, size = (b >> 14) & 3;
	for (int i = 0; i < c->nRules; ++i) {
		const SpriteRule* r = &c->rules[i];
		if (x >= r->x0 && x <= r->x1 && y >= r->y0 && y <= r->y1 && tile >= r->tileMin && tile <= r->tileMax &&
		    (r->prio < 0 || prio == r->prio) && (!r->palMask || (r->palMask >> pal & 1)) &&
		    (!r->tagged || (!transformed && (b & r->tagged))) && (!r->shapes || (r->shapes >> (shape * 4 + size) & 1))) {
			return true;
		}
	}
	return false;
}

/* emu_hide_grouped (src/emu.c's hide_grouped; Lady Sia): of the sprites the
 * rules match, only those in the run of matching sprites at the start of the
 * table, or in a run of sprites in one palette that all match, are hidden.
 * armGBA tells the frontend the table as the game picture's sprites are listed
 * (spriteTable, on the thread that draws), then asks about each listed sprite
 * in order (sprite_hidden): the list and its choices are made here as armGBA
 * will list them, kept per thread. */
static const uint8_t objSizes[16][2] = { { 8, 8 }, { 16, 16 }, { 32, 32 }, { 64, 64 }, { 16, 8 }, { 32, 8 }, { 32, 16 }, { 64, 32 },
	                                     { 8, 16 }, { 8, 32 }, { 16, 32 }, { 32, 64 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } };
static _Thread_local struct {
	const ArmCore* core;
	int n, next;
	uint16_t attr[128][3];
	bool hide[128];
} groups;

static void sprite_table(void* context, const uint8_t* oam) {
	const ArmCore* c = context;
	groups.core = c;
	groups.n = groups.next = 0;
	if (!c->grouped || c->keepOnly || !c->nRules) return;
	bool match[128];
	int pal[128];
	/* the sprites armGBA lists (render.c cleanOam): switched on, and on the
	 * screen's lines and columns */
	for (int i = 0; i < 128; ++i) {
		uint16_t a = (uint16_t) (oam[i * 8] | oam[i * 8 + 1] << 8);
		uint16_t b = (uint16_t) (oam[i * 8 + 2] | oam[i * 8 + 3] << 8);
		uint16_t cc = (uint16_t) (oam[i * 8 + 4] | oam[i * 8 + 5] << 8);
		bool transformed = (a >> 8) & 1;
		if (!transformed && ((a >> 9) & 1)) continue;
		int w = objSizes[((a >> 14) & 3) * 4 + ((b >> 14) & 3)][0];
		int h = objSizes[((a >> 14) & 3) * 4 + ((b >> 14) & 3)][1];
		int x = (int) ((uint32_t) (b & 0x1FF) << 23) >> 23;
		if (transformed) {
			int dbl = (a >> 9) & 1;
			w <<= dbl;
			h <<= dbl;
		} else if (x < 0 && x + w < 0) {
			continue;
		}
		if ((a & 0xFF) >= 160 && (a & 0xFF) + h < 228) continue;
		if ((b & 0x1FF) >= 240 && (b & 0x1FF) + w < 512) continue;
		int k = groups.n++;
		groups.attr[k][0] = a, groups.attr[k][1] = b, groups.attr[k][2] = cc;
		match[k] = rules_match(c, a, b, cc);
		pal[k] = cc >> 12;
		groups.hide[k] = false;
	}
	/* the run at the start */
	for (int k = 0; k < groups.n && match[k]; ++k) groups.hide[k] = true;
	/* runs in one palette */
	for (int k = 0; k < groups.n;) {
		int j = k;
		bool all = true;
		for (; j < groups.n && pal[j] == pal[k]; ++j) all = all && match[j];
		for (int m = k; m < j; ++m) groups.hide[m] = groups.hide[m] || all;
		k = j;
	}
}

/* armGBA's renderer asks this of each sprite as it lists them (its
 * RenderHooks, third_party/armgba src/video/render.h). */
static bool sprite_hidden(void* context, uint16_t a, uint16_t b, uint16_t attrC) {
	const ArmCore* c = context;
	for (int i = 0; i < c->nExact; ++i) {
		if (c->exact[i][0] == a && c->exact[i][1] == b && c->exact[i][2] == attrC) return !c->exactKeep;
	}
	if (!c->nRules && !c->keepOnly) return false;
	if (c->grouped && !c->keepOnly && groups.core == c) {
		/* the next listed sprite: found from where the last one was */
		for (int t = 0; t < groups.n; ++t) {
			int k = (groups.next + t) % groups.n;
			if (groups.attr[k][0] == a && groups.attr[k][1] == b && groups.attr[k][2] == attrC) {
				groups.next = k + 1;
				return groups.hide[k];
			}
		}
	}
	return rules_match(c, a, b, attrC) != c->keepOnly;
}

static void hooks_changed(ArmCore* c) {
	c->hooks.hideSprite = c->nRules || c->keepOnly || c->nExact ? sprite_hidden : NULL;
	if (c->markFrame) {
		c->hooks.secondHideLayers = c->hooks.hideLayers;
		c->hooks.secondHideSprite = c->hooks.hideSprite;
	}
	c->hooks.spriteTable = c->grouped ? sprite_table : NULL;
	c->hooks.context = c;
	++c->hooks.generation;
}

static void layers_apply(ArmCore* c) {
	uint8_t hide = ~c->layers & 0x1F;
	if (hide != c->hooks.hideLayers) {
		c->hooks.hideLayers = hide;
		hooks_changed(c);
	}
}

void emu_layers(Emu* e, unsigned mask) {
	AC(e)->layers = mask;
	layers_apply(AC(e));
}

void emu_hide_sprites(Emu* e, const SpriteRule* rules, int n) {
	ArmCore* c = AC(e);
	c->nRules = n > 12 ? 12 : n;
	if (c->nRules) memcpy(c->rules, rules, sizeof(*rules) * c->nRules);
	hooks_changed(c);
}

/* The opposite: only the sprites that match one of the rules are drawn (Lady
 * Sia's pause screen, src/emu.c). */
void emu_keep_sprites(Emu* e, const SpriteRule* rules, int n) {
	ArmCore* c = AC(e);
	c->nRules = n > 12 ? 12 : n;
	if (c->nRules) memcpy(c->rules, rules, sizeof(*rules) * c->nRules);
	c->keepOnly = n > 0;
	hooks_changed(c);
}

/* A matching sprite hidden only as part of a group (sprite_table above). */
void emu_hide_grouped(Emu* e, bool on) {
	ArmCore* c = AC(e);
	c->grouped = on;
	hooks_changed(c);
}

void emu_hide_exact(Emu* e, const uint16_t (*attrs)[3], int n) {
	ArmCore* c = AC(e);
	c->nExact = n > 128 ? 128 : n;
	c->exactKeep = false;
	if (c->nExact) memcpy(c->exact, attrs, sizeof(*attrs) * c->nExact);
	hooks_changed(c);
}

/* ---------------------------------------------- the HUD split
 *
 * As src/emu.c's, on armGBA's second picture (RenderHooks.second: a renderer
 * of its own beside the game's, fed the same registers and video memory):
 * it draws only the HUD's layers and sprites, on a backdrop of the 'nothing
 * here' colour, while the game's picture is drawn without them. The layers
 * are decided line by line (split_line, called by whichever thread draws)
 * from the video registers as that line has them. */
#define HUD_CLEAR_555 0x0401
/* (the 3DS draws on threads a frame late: renderThreadStart's late) */
#ifdef __3DS__
#define SPLIT_LATE 1
#else
/* (GBADS_RENDER_LATE=1, tests: drawn a frame late as the console's game is) */
#define SPLIT_LATE (getenv("GBADS_RENDER_LATE") != NULL) /* (the HUD split is the game's own core's) */
#endif

static struct {
	ArmCore* core; /* the core it's on (NULL: not installed) */
	bool active;
	unsigned bgMask;
	unsigned gameHide; /* BGs the game's picture is drawn without now */
	unsigned hudMask;  /* the second picture's BGs, and whether it has sprites */
	bool hudObj;
	SpriteRule objs[12];
	int nObjs;
	uint16_t keep[128][3]; /* sprites the HUD also draws by their exact attributes */
	int nKeep;
	uint32_t* hudBuf;
	uint32_t* grabBuf;
	unsigned grabMask;
	uint16_t grabCnt;
	bool grabbing, grabbed;
	uint32_t grabNeed; /* (hooks.secondCount the grab's picture has) */
	uint32_t hudNeed; /* (and the first HUD picture after the split changed) */
	int prioBelow;
	unsigned keepBgs;
	unsigned baseMask, memLayers;
	uint32_t memAddr[2], memMask[2], memVal[2];
	int memSize[2], memN;
	bool memAny;
	int memGamePal;
	unsigned memLineOff;
	unsigned lineHud, lineGame;
	int bandY0, bandY1;
	uint16_t frame[GBA_W * GBA_H];
} split;

/* Logo extraction (src/logo.c) tells the logo's layer from the backdrop
 * behind it by comparing two pictures' pixels as a whole: on mGBA their
 * fourth byte holds the software renderer's flags (FLAG_UNWRITTEN, 0xFC, on
 * the backdrop; the layer, priority and blend targets where a layer drew),
 * so a layer's pixel the colour of the backdrop (Sonic Advance 3's white
 * glow on a white backdrop) still counts as the logo's. armGBA's picture
 * has no such byte: with this on, each frame is drawn a second time (the
 * renderer's second picture, the same layers and sprites) on a backdrop of
 * MARK_555, never brightened or darkened, and the pixels left that colour
 * there get 0xFC in their fourth byte, the others 0xFF. Not for a core with
 * the HUD split (it has the second picture). On for the few frames a
 * capture compares (src/logo.c, profiles.c's aw_clean...), as it doubles
 * the drawing. */
void emu_mark_backdrop(Emu* e, bool on) {
	ArmCore* c = AC(e);
	if (!c || split.core == c || on == (c->markFrame != NULL)) return;
	if (on) {
		c->markFrame = malloc(GBA_W * GBA_H * sizeof(uint16_t));
		if (!c->markFrame) return;
		for (int i = 0; i < GBA_W * GBA_H; ++i) c->markFrame[i] = MARK_555;
		c->hooks.secondFrame = c->markFrame;
		c->hooks.secondBackdropSet = true;
		c->hooks.secondBackdrop = MARK_555;
		c->hooks.secondEvery = 1;
		c->hooks.second = true;
	} else {
		c->hooks.second = false;
		c->hooks.secondBackdropSet = false;
		c->hooks.secondFrame = NULL;
		c->hooks.secondHideSprite = NULL;
		c->hooks.secondHideLayers = 0;
		free(c->markFrame);
		c->markFrame = NULL;
		/* (the second picture's machine, about 770 KiB, given back: hooks
		 * set again on this core and its render thread's copies) */
		renderSetHooks(c->gba, NULL);
		renderSetHooks(c->gba, &c->hooks);
	}
	hooks_changed(c);
}
static uint32_t gameRegAddr;
static uint16_t gameRegBits;
static bool bandOn, bandCopy, bandWatch;
static int lastBandY0, lastBandY1 = -1;
static uint16_t bandNormal[4];
static int copyAbove;
static int splitRows;
static bool splitCopying;

static uint32_t colour_8888(uint16_t v) {
	uint32_t c = ((v << 3) & 0xF8) | ((v << 6) & 0xF800) | ((v << 9) & 0xF80000);
	return c | ((c >> 5) & 0x070707) | 0xFF000000u;
}

/* the second picture's sprites: the HUD's only */
static bool second_hidden(void* context, uint16_t a, uint16_t b, uint16_t attrC) {
	(void) context;
	for (int i = 0; i < split.nKeep; ++i) {
		if (split.keep[i][0] == a && split.keep[i][1] == b && split.keep[i][2] == attrC) return false;
	}
	int x = (int) ((uint32_t) (b & 0x1FF) << 23) >> 23;
	int y = a & 0xFF;
	if (y >= 160) y -= 256;
	int tile = attrC & 0x3FF;
	int prio = (attrC >> 10) & 3;
	int pal = attrC >> 12;
	bool transformed = (a >> 8) & 1;
	int shape = (a >> 14) & 3, size = (b >> 14) & 3;
	for (int i = 0; i < split.nObjs; ++i) {
		const SpriteRule* r = &split.objs[i];
		if (x >= r->x0 && x <= r->x1 && y >= r->y0 && y <= r->y1 && tile >= r->tileMin && tile <= r->tileMax &&
		    (r->prio < 0 || prio == r->prio) && (!r->palMask || (r->palMask >> pal & 1)) &&
		    (!r->tagged || (!transformed && (b & r->tagged))) && (!r->shapes || (r->shapes >> (shape * 4 + size) & 1))) {
			return false;
		}
	}
	return true;
}

static void split_layers(unsigned bgMask, bool obj) {
	split.hudMask = bgMask & 0xF;
	split.hudObj = obj;
}
static void game_hide(unsigned bits, bool off) {
	split.gameHide = off ? split.gameHide | bits : split.gameHide & ~bits;
}

static unsigned bgs_with_cnt(const uint16_t* io, uint16_t cnt) {
	unsigned m = 0;
	for (int i = 0; i < 4; ++i) m |= (unsigned) (io[(0x08 >> 1) + i] == cnt) << i;
	return m;
}
static unsigned bgs_below(const uint16_t* io, int p) {
	unsigned m = 0;
	for (int i = 0; i < 4; ++i) m |= (unsigned) ((io[(0x08 >> 1) + i] & 3) < p) << i;
	return m;
}

/* a byte, halfword or word of EWRAM, IWRAM, the I/O registers or VRAM, as
 * the game has it now (0 elsewhere) */
static uint32_t split_read(uint32_t a, int size) {
	const struct GBA* g = split.core->gba;
	const uint8_t* p;
	switch (a >> 24) {
	case 2: p = g->ewram + (a & 0x3FFFF); break;
	case 3: p = g->iwram + (a & 0x7FFF); break;
	case 4: p = (const uint8_t*) g->io + (a & 0x3FF); break;
	case 6: p = g->vram + ((a & 0x1FFFF) < 0x18000 ? a & 0x1FFFF : (a & 0x1FFFF) - 0x8000); break;
	default: return 0;
	}
	uint32_t v = 0;
	memcpy(&v, p, size == 1 || size == 2 ? (size_t) size : 4);
	return v;
}

/* Whether text BG `bg`'s map has a tile in palette `pal` on screen line y */
static bool bg_line_has_pal(const uint16_t* io, const uint8_t* vramBytes, int bg, int y, int pal) {
	int mode = io[0] & 7;
	if (mode > 1 || (mode == 1 && bg > 1)) return false;
	uint16_t cnt = io[(0x08 >> 1) + bg];
	int hofs = io[(0x10 >> 1) + bg * 2] & 0x1FF, vofs = io[(0x12 >> 1) + bg * 2] & 0x1FF;
	int size = cnt >> 14, sb = (cnt >> 8) & 0x1F;
	int wide = size & 1, tall = size >> 1;
	int ty = ((y + vofs) >> 3) & (tall ? 63 : 31);
	for (int c = 0; c < GBA_W / 8 + 1; ++c) {
		int tx = ((hofs >> 3) + c) & (wide ? 63 : 31);
		int block = sb + (tx >> 5) + ((ty >> 5) << wide);
		uint32_t at = ((uint32_t) (block * 0x400 + (ty & 31) * 32 + (tx & 31)) * 2) & 0x1FFFE;
		if (at >= 0x18000) continue;
		uint16_t e2;
		memcpy(&e2, vramBytes + at, 2);
		if ((e2 & 0x3FF) && (e2 >> 12) == pal) return true;
	}
	return false;
}

/* Before each line is drawn: which layers the two pictures have on it. */
static void split_line(void* context, struct RenderLine* l) {
	ArmCore* c = context;
	if (c != split.core || !split.active) return;
	const uint16_t* io = l->io;
	int y = l->y;
	bool objs = split.nObjs > 0 || split.nKeep > 0;
	if (copyAbove) game_hide(split.bgMask, y >= copyAbove);
	if (splitRows && !splitCopying) {
		/* the HUD's layers leave the game only on its rows; below, the
		 * game draws them as it does, behind or in front of the rest */
		game_hide(split.bgMask, y < splitRows);
	}
	if (split.prioBelow) {
		/* the game moves its map and menus between layers (between frames
		 * and, as a panel slides, between lines): picked for each line */
		unsigned m = bgs_below(io, split.prioBelow) & ~split.keepBgs;
		if (m != split.bgMask) {
			split.bgMask = m;
			split.gameHide = m;
			if (!split.grabbing) split_layers(m, objs);
		}
	}
	if (y == 0 && split.memN) {
		/* emu_hud_mem_layers: decided as the frame starts drawing */
		bool match = !split.memAny;
		for (int i = 0; i < split.memN && match != split.memAny; ++i) match = (split_read(split.memAddr[i], split.memSize[i]) & split.memMask[i]) == split.memVal[i];
		unsigned m = split.baseMask | (match ? split.memLayers : 0);
		if (m != split.bgMask) {
			split.bgMask = split.lineHud = split.lineGame = m;
			split.gameHide = m;
			if (!split.grabbing) split_layers(m, objs);
		}
	}
	if (split.memGamePal) {
		/* on a line where one of those layers has a tile in that palette,
		 * the layer stays on the game there and is left out of the HUD */
		unsigned off = 0;
		for (int i = 0; i < 4; ++i) {
			if (((split.memLayers & split.bgMask) >> i) & 1 && bg_line_has_pal(io, l->vram, i, y, split.memGamePal - 1)) off |= 1u << i;
		}
		if (y == 0 || off != split.memLineOff) {
			split.gameHide = (split.gameHide & ~split.memLayers) | ((split.bgMask & ~off) & split.memLayers);
			if (!split.grabbing) split_layers(split.bgMask & ~off, objs);
			split.memLineOff = off;
		}
	}
	if (y == 0 && split.grabBuf) {
		if (split.grabCnt) split.grabMask = bgs_with_cnt(io, split.grabCnt);
		/* this frame: the grab layers into grabBuf, no sprites */
		/* (the first picture drawn wholly from here: drawn late, the one
		 * finished before this frame may not be counted yet; set once, as
		 * this line comes round each frame until the grab has its picture) */
		if (!split.grabbing) split.grabNeed = split.core->hooks.secondCount + (SPLIT_LATE ? 2 : 1);
		split.grabbing = true;
		split_layers(split.grabMask, false);
	}
	if (bandOn && !split.prioBelow) {
		/* the band: lines with sprites off (the rest of the screen has them
		 * on) where layers are set up differently from elsewhere: those
		 * layers go into the HUD, and out of the game unless they're
		 * copied. Not when last frame's band was most of the screen. */
		unsigned band = 0;
		static bool inBand;
		static int tail; /* lines of the box with the sprites back on */
		if (y == 0) split.bandY0 = GBA_H, split.bandY1 = -1, inBand = false;
		unsigned differs = 0;
		for (int i = 0; i < 4; ++i) {
			if (((io[0] >> (8 + i)) & 1) && bandNormal[i] && io[(0x08 >> 1) + i] != bandNormal[i]) differs |= 1u << i;
		}
		if (!(io[0] & 0x1000)) inBand = true, tail = 0;
		else inBand = inBand && differs && ++tail <= 8;
		if (!inBand) {
			for (int i = 0; i < 4; ++i) bandNormal[i] = io[(0x08 >> 1) + i];
		} else {
			if (lastBandY1 - lastBandY0 < 100 && !bandWatch) band = differs;
			split.bandY0 = y < split.bandY0 ? y : split.bandY0, split.bandY1 = y;
		}
		unsigned hud = split.bgMask | band, game = split.bgMask | (bandCopy ? 0 : band);
		if (game != split.lineGame) {
			split.lineGame = game;
			split.gameHide = game;
		}
		if (hud != split.lineHud) {
			split.lineHud = hud;
			if (!split.grabbing) split_layers(hud, objs);
		}
	}
	l->hideLayers |= split.gameHide & 0xF;
	l->secondHideLayers = (uint8_t) ((~split.hudMask & 0xF) | (split.hudObj ? 0 : 0x10));
}

/* After each frame of the core it's on: the second picture into the app's
 * buffer (or, once, the grab's). */
static void split_frame(ArmCore* c) {
	if (c != split.core || !split.active) return;
	/* (only a new picture: armGBA draws it one frame in hooks.secondEvery;
	 * a grab waits for the next one) */
	static uint32_t lastCount;
	if (c->hooks.secondEvery > 1 && c->hooks.secondCount == lastCount) return;
	lastCount = c->hooks.secondCount;
	if (split.grabbing && c->hooks.secondEvery > 1 && (int32_t) (c->hooks.secondCount - split.grabNeed) < 0) return;
	if (!split.grabbing && (int32_t) (c->hooks.secondCount - split.hudNeed) < 0) return;
	if (bandOn) lastBandY0 = split.bandY0, lastBandY1 = split.bandY1;
	uint32_t* dst = split.grabbing ? split.grabBuf : split.hudBuf;
	for (int i = 0; dst && i < GBA_W * GBA_H; ++i) dst[i] = colour_8888(split.frame[i]);
	if (!split.grabbing) hudFresh = true;
	if (split.grabbing) {
		split.grabbing = false;
		split.grabBuf = NULL;
		split.grabbed = true;
		split_layers(split.bgMask, split.nObjs > 0 || split.nKeep > 0);
	}
}

static void split_release(ArmCore* c) {
	if (split.core != c) return;
	c->hooks.second = false;
	c->hooks.line = NULL;
	memset(&split, 0, sizeof(split));
}

/* a video register written again as it stands, so both pictures take it
 * with or without the masked bits */
static void rewrite_register(struct GBA* gba, uint32_t addr) {
	uint16_t v = gba->io[addr >> 1];
	gba->io[addr >> 1] = renderWriteRegister(gba, addr, v);
	if (gba->renderThread) renderThreadRegister(gba, addr, v);
}

bool emu_hud_split(Emu* e, bool on, unsigned bgMask, const SpriteRule* objs, int nObjs, uint32_t* hud) {
	ArmCore* c = AC(e);
	if (!split.core) {
		if (!on) return true;
		memset(&split, 0, sizeof(split));
		split.core = c;
		split.hudBuf = hud;
		for (int i = 0; i < GBA_W * GBA_H; ++i) split.frame[i] = HUD_CLEAR_555;
		c->hooks.secondFrame = split.frame;
		c->hooks.secondHideSprite = second_hidden;
		c->hooks.secondBackdropSet = true;
		c->hooks.secondBackdrop = HUD_CLEAR_555;
		c->hooks.line = split_line;
#ifdef __3DS__
		/* the HUD drawn 12 times a second, not 60: the second screen
		 * doesn't need more, and the game does the time (the HUD's
		 * picture took the drawing thread about 3 ms a frame, and GBA DS
		 * 4.4 ms to make it and 3.2 to upload it each time). One frame in
		 * an odd number: F-Zero draws its map every other frame, and with
		 * 6 every picture fell on the same kind (after a state was loaded,
		 * the frames without it: no map) */
		c->hooks.secondEvery = 5;
#else
		/* (GBADS_SECOND_EVERY=6, tests: as the console draws it) */
		if (getenv("GBADS_SECOND_EVERY")) c->hooks.secondEvery = (uint8_t) atoi(getenv("GBADS_SECOND_EVERY"));
#endif
	}
	if (split.core != c) return false;
	if (on && (!split.active || bgMask != split.bgMask) && (SPLIT_LATE || c->hooks.secondEvery > 1)) {
		/* (switched on, or other layers: a picture drawn before this, or
		 * being drawn, isn't the HUD's; until the first drawn wholly after,
		 * the HUD is clear) */
		split.hudNeed = c->hooks.secondCount + (SPLIT_LATE ? 2 : 1);
		uint32_t clear = colour_8888(HUD_CLEAR_555);
		for (int i = 0; hud && i < GBA_W * GBA_H; ++i) hud[i] = clear;
	}
	split.hudBuf = hud;
	split.bgMask = split.baseMask = bgMask;
	split.lineHud = split.lineGame = bgMask;
	if (!on) lastBandY0 = 0, lastBandY1 = -1;
	split.nObjs = nObjs < 12 ? nObjs : 12;
	if (split.nObjs) memcpy(split.objs, objs, sizeof(*objs) * split.nObjs);
	/* the HUD: those layers and sprites only */
	if (!split.grabbing) split_layers(bgMask, split.nObjs > 0 || split.nKeep > 0);
	/* the game: without them (the rules can change while on: another scene) */
	split.gameHide = on ? bgMask & 0xF : 0;
	split.active = on;
	c->hooks.second = on;
	c->hooks.maskedRegister = (uint16_t) gameRegAddr;
	c->hooks.maskedBits = on ? gameRegBits : 0;
	emu_hide_sprites(e, on ? split.objs : NULL, on ? split.nObjs : 0); /* (and every line drawn again) */
	if (gameRegBits) rewrite_register(c->gba, gameRegAddr);
	return true;
}

void emu_hud_copy(Emu* e, bool copy) {
	if (!split.core || split.core != AC(e) || !split.active) return;
	splitCopying = copy;
	split.gameHide = copy ? 0 : split.bgMask & 0xF;
	emu_hide_sprites(e, copy ? NULL : split.objs, copy ? 0 : split.nObjs);
}

void emu_hud_keep_exact(const uint16_t (*attrs)[3], int n) {
	if (!split.core) return;
	n = n > 128 ? 128 : n;
	if (n) memcpy(split.keep, attrs, sizeof(*attrs) * (size_t) n);
	split.nKeep = n;
	if (!split.grabbing) split_layers(split.bgMask, split.nObjs > 0 || split.nKeep > 0);
	hooks_changed(split.core);
}

void emu_hud_copy_above(int row) {
	copyAbove = row;
}

void emu_hud_rows(int rows) {
	splitRows = rows;
}

void emu_hud_band(bool on, bool copy, bool watch) {
	if (on != bandOn) memset(bandNormal, 0, sizeof(bandNormal)), lastBandY0 = 0, lastBandY1 = -1;
	bandOn = on;
	bandCopy = copy;
	bandWatch = watch;
}

bool emu_hud_band_rows(int* y0, int* y1) {
	*y0 = lastBandY0, *y1 = lastBandY1;
	/* (a band that's most of the screen isn't one) */
	return lastBandY1 >= lastBandY0 && lastBandY1 - lastBandY0 < 100;
}

void emu_hud_game_reg(uint32_t addr, uint16_t bits) {
	gameRegAddr = addr;
	gameRegBits = bits;
}

uint32_t emu_hud_clear(void) {
	/* exactly what the second picture's backdrop comes out as */
	return split.core ? colour_8888(HUD_CLEAR_555) & 0xFFFFFF : 0xFF00FF;
}

void emu_hud_by_priority(int prioBelow) {
	split.prioBelow = prioBelow;
}

void emu_hud_keep_bgs(unsigned mask) {
	split.keepBgs = mask;
}

void emu_hud_mem_layers(const uint32_t addr[2], const uint32_t mask[2], const uint32_t value[2], const int size[2], int n, bool any,
                        unsigned layers, int gamePal) {
	split.memN = n < 0 ? 0 : n > 2 ? 2 : n;
	split.memGamePal = split.memN ? gamePal : 0;
	split.memLineOff = 0;
	split.memAny = any;
	for (int i = 0; i < split.memN; ++i) split.memAddr[i] = addr[i], split.memMask[i] = mask[i], split.memVal[i] = value[i], split.memSize[i] = size[i];
	split.memLayers = layers;
}

void emu_hud_grab(Emu* e, unsigned bgMask, uint32_t* buf) {
	(void) e;
	if (!split.core || !split.active) return;
	split.grabMask = bgMask;
	split.grabCnt = 0;
	split.grabBuf = buf;
	split.grabbed = false;
}

void emu_hud_grab_cnt(Emu* e, uint16_t cnt, uint32_t* buf) {
	emu_hud_grab(e, 0, buf);
	split.grabCnt = cnt;
}

int emu_frame_lag(Emu* e) {
	ArmCore* c = AC(e);
	return c && c->late ? 1 : 0;
}

int emu_hud_every(void) {
	return split.core && split.core->hooks.secondEvery > 1 ? split.core->hooks.secondEvery : 1;
}

bool emu_hud_fresh(void) {
	bool f = hudFresh || !split.core || split.core->hooks.secondEvery <= 1;
	hudFresh = false;
	return f;
}

bool emu_hud_grabbed(void) {
	bool g = split.grabbed;
	split.grabbed = false;
	return g;
}

/* ---------------------------------------------- cheats */

void emu_cheats_clear(Emu* e) {
	ArmCore* c = AC(e);
	cheatsClear(&c->cheats, c->gba);
	c->cheatsOn = false;
}

/* armGBA tells the formats apart by the lines' shape (eight and four hex
 * digits: Code Breaker; eight and eight: GameShark / Action Replay). */
int emu_cheats_add(Emu* e, const char* name, const char* const* codes, int n, int type) {
	(void) name;
	(void) type;
	ArmCore* c = AC(e);
	int taken = 0;
	for (int i = 0; i < n; ++i) {
		if (cheatsAdd(&c->cheats, codes[i])) ++taken;
	}
	if (taken) c->cheatsOn = true;
	return taken;
}

/* The cartridge's gyro (WarioWare: Twisted!), in mGBA's units as armGBA takes them. */
void emu_set_gyro(Emu* e, int32_t value) {
	ArmCore* c = e ? AC(e) : NULL;
	if (c && c->gba) c->gba->gpio.gyroZ = value;
}

bool emu_has_solar(Emu* e) {
	ArmCore* c = e ? AC(e) : NULL;
	return c && c->gba && (c->gba->gpio.devices & HW_LIGHT_SENSOR) != 0;
}
