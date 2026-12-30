/* mGBA's gba.h uses GBA_H as its include guard, which emu.h defines as the
 * screen height: include it first, then let emu.h take the name over. */
#include <mgba/flags.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gb/gb.h>
#include <mgba/internal/gb/mbc.h>
#include <mgba/internal/gb/serialize.h>
#include <mgba/internal/gb/io.h>
#include <mgba/internal/gb/renderers/software.h>
#include <mgba/internal/sm83/sm83.h>
#include <mgba/internal/gba/renderers/video-software.h>
#include <mgba/internal/gba/cheats.h>
#include <mgba/internal/gba/bios.h>
#include <mgba/internal/gba/serialize.h>
#include <mgba/internal/gba/cart/gpio.h>
#include <mgba/internal/gba/io.h>
#undef GBA_H
#include "emu.h"
#include "cheatcode.h"

#include <mgba/core/core.h>
#include <mgba/core/cheats.h>
#include <mgba/core/serialize.h>
#include <mgba/core/rewind.h>
#include <mgba/core/config.h>
#include <mgba-util/audio-buffer.h>
#include <mgba-util/vfs.h>
#include <mgba-util/math.h>
#include <mgba/core/log.h>
#include "patch.h"
#include "trace.h"
#include "profiles.h"
#include <stdarg.h>
#include <stddef.h>
#include <sys/stat.h>
#include <pthread.h>
#include <ctype.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <fcntl.h>

static void quiet_log(struct mLogger* l, int cat, enum mLogLevel level, const char* fmt, va_list args) {
	(void) l;
	(void) cat;
	if (level & (mLOG_FATAL | mLOG_ERROR)) {
		vfprintf(stderr, fmt, args);
		fputc('\n', stderr);
	}
}
static struct mLogger quietLogger = { .log = quiet_log };

#if !defined(__wasi__) && !defined(_WIN32) /* (the web build has no threads; Windows, only the libretro core, has no fsync) */
/* ------------------------------------------------- battery saves, async
 * When a game writes its save, mGBA flushes it from the emulation thread a
 * few frames later: futimens + msync + fsync. On Android's shared storage
 * the fsync took ~200 ms, a visible freeze at every save point. The save
 * stays a mapped file as before (so what the game writes is in the file
 * right away); only the flush to the card moves to a worker thread.
 * Linux too since v1.5.3 (issue #50): on ROCKNIX an SD card, or the merged
 * /storage/roms folder, can hold an fsync just as long. */
#include <unistd.h>
#if defined(__ANDROID__) && !defined(GBADS_LIBRETRO)
#include "android.h"
#endif

typedef struct {
	struct VFile d;
	struct VFile* inner;
	char path[1024];
	pthread_t thread;
	pthread_mutex_t lock;
	pthread_cond_t cond;
	bool started, pending, quit;
} AsyncSave;

static void* async_save_worker(void* arg) {
	AsyncSave* a = arg;
	trace_thread("gbads-save");
#if defined(__ANDROID__) && !defined(GBADS_LIBRETRO)
	android_pin_worker_thread("save writer"); /* threads start on their creator's cores: not the game's */
#endif
	pthread_mutex_lock(&a->lock);
	for (;;) {
		while (!a->pending && !a->quit) pthread_cond_wait(&a->cond, &a->lock);
		if (!a->pending) break; /* quit, nothing left to flush */
		a->pending = false;
		pthread_mutex_unlock(&a->lock);
		int fd = open(a->path, O_RDWR); /* fsync flushes the file, whichever descriptor */
		if (fd >= 0) {
			double tSync = trace_ms();
			futimens(fd, NULL);
			int syncRes = fsync(fd);
			if (traceOn && trace_ms() - tSync > 30) trace("save: flushing %s to storage took %.0f ms (on its own thread)", a->path, trace_ms() - tSync);
			if (syncRes != 0) fprintf(stderr, "save: couldn't flush %s\n", a->path);
			else if (getenv("GBADS_DEBUG")) fprintf(stderr, "save: flushed %s\n", a->path);
			close(fd);
		}
		pthread_mutex_lock(&a->lock);
	}
	pthread_mutex_unlock(&a->lock);
	return NULL;
}

static bool as_sync(struct VFile* vf, void* buffer, size_t size) {
	(void) buffer;
	(void) size;
	AsyncSave* a = (AsyncSave*) vf;
	pthread_mutex_lock(&a->lock);
	if (!a->started) a->started = pthread_create(&a->thread, NULL, async_save_worker, a) == 0;
	bool ok = a->started;
	if (ok) {
		a->pending = true;
		pthread_cond_signal(&a->cond);
	}
	pthread_mutex_unlock(&a->lock);
	if (!ok) return a->inner->sync(a->inner, buffer, size);
	return true;
}

static bool as_close(struct VFile* vf) {
	AsyncSave* a = (AsyncSave*) vf;
	if (a->started) {
		pthread_mutex_lock(&a->lock);
		a->quit = true;
		pthread_cond_signal(&a->cond);
		pthread_mutex_unlock(&a->lock);
		pthread_join(a->thread, NULL); /* any flush asked for is done first */
	}
	bool ok = a->inner->close(a->inner);
	pthread_mutex_destroy(&a->lock);
	pthread_cond_destroy(&a->cond);
	free(a);
	return ok;
}

static off_t as_seek(struct VFile* vf, off_t o, int w) { return ((AsyncSave*) vf)->inner->seek(((AsyncSave*) vf)->inner, o, w); }
static ssize_t as_read(struct VFile* vf, void* b, size_t n) { return ((AsyncSave*) vf)->inner->read(((AsyncSave*) vf)->inner, b, n); }
static ssize_t as_readline(struct VFile* vf, char* b, size_t n) { return ((AsyncSave*) vf)->inner->readline(((AsyncSave*) vf)->inner, b, n); }
static ssize_t as_write(struct VFile* vf, const void* b, size_t n) { return ((AsyncSave*) vf)->inner->write(((AsyncSave*) vf)->inner, b, n); }
static void* as_map(struct VFile* vf, size_t n, int f) { return ((AsyncSave*) vf)->inner->map(((AsyncSave*) vf)->inner, n, f); }
static void as_unmap(struct VFile* vf, void* m, size_t n) { ((AsyncSave*) vf)->inner->unmap(((AsyncSave*) vf)->inner, m, n); }
static void as_truncate(struct VFile* vf, size_t n) { ((AsyncSave*) vf)->inner->truncate(((AsyncSave*) vf)->inner, n); }
static ssize_t as_size(struct VFile* vf) { return ((AsyncSave*) vf)->inner->size(((AsyncSave*) vf)->inner); }

static struct VFile* async_save_open(const char* path) {
	struct VFile* inner = VFileOpen(path, O_CREAT | O_RDWR);
	if (!inner) return NULL;
	AsyncSave* a = calloc(1, sizeof(*a));
	if (!a) return inner;
	a->inner = inner;
	snprintf(a->path, sizeof(a->path), "%s", path);
	pthread_mutex_init(&a->lock, NULL);
	pthread_cond_init(&a->cond, NULL);
	a->d = (struct VFile) { as_close, as_seek, as_read, as_readline, as_write, as_map, as_unmap, as_truncate, as_size, as_sync };
	return &a->d;
}
#endif

static void split_resync(Emu* e);
static void split_release(Emu* e);
static void bg_sync(struct GBA* gba);
static void bg_still_forget(Emu* e);
static void bg_draw_scanline(int y);
static void wide_resync(Emu* e);
static void wide_release(Emu* e);

/* ---------------------------------------------- patches (GEN-9) */
/* Which patches the game applies (emu_patch_plan): every core that opens
 * that ROM gets them (the game, the hidden copy for map captures, logos,
 * twins). Any other ROM, or none planned: the patch file beside it, if any. */
#define PLAN_MAX 8
uint32_t doCrc32(const void* buf, size_t size); /* (libmgba's: its header wants zlib.h) */
static pthread_mutex_t patchedLock = PTHREAD_MUTEX_INITIALIZER;
static struct {
	char rom[1024];
	char files[PLAN_MAX][1024];
	int n;
} plan;
/* The last patched ROM, so it's patched once: keyed by the ROM's and every
 * patch's paths, sizes and times. */
static struct {
	char key[PLAN_MAX * 1100 + 1100];
	int result;
	char names[256];
	char skipped[256]; /* (PATCH_PARTIAL) the ones left out */
	uint32_t fileCrc;
	uint8_t* data; /* the patched ROM (NULL unless something was applied) */
	size_t size;
} patched;

static struct { int colors; bool usePal; uint32_t rgb[4]; bool mono; bool border; } gbOpt = { 1, false, { 0 }, false, false };
void emu_gb_border_wanted(bool on) {
	gbOpt.border = on;
}
void emu_gb_colours(int colors, const uint32_t* rgb, bool mono) {
	gbOpt.colors = colors;
	gbOpt.usePal = rgb != NULL;
	if (rgb) memcpy(gbOpt.rgb, rgb, sizeof(gbOpt.rgb));
	gbOpt.mono = mono;
}

void emu_patch_plan(const char* rom, char files[][1024], int n) {
	pthread_mutex_lock(&patchedLock);
	snprintf(plan.rom, sizeof(plan.rom), "%s", rom ? rom : "");
	plan.n = 0;
	for (int i = 0; i < n && i < PLAN_MAX; ++i) snprintf(plan.files[plan.n++], sizeof(plan.files[0]), "%s", files[i]);
	pthread_mutex_unlock(&patchedLock);
}

static uint8_t* read_file(const char* path, size_t* n) {
	struct stat st;
	*n = 0;
	if (stat(path, &st) || st.st_size <= 0 || st.st_size > 64 * 1024 * 1024) return NULL;
	FILE* f = fopen(path, "rb");
	uint8_t* p = f ? malloc((size_t) st.st_size) : NULL;
	if (p && fread(p, 1, (size_t) st.st_size, f) == (size_t) st.st_size) *n = (size_t) st.st_size;
	else {
		free(p);
		p = NULL;
	}
	if (f) fclose(f);
	return p;
}

/* The patched ROM for romPath, or NULL: *result says why (PATCH_NONE: no
 * patch for it). Several patches apply in order; one that can't be applied
 * is left out (the result says so) and the rest go on. Returns a copy the
 * caller frees. patchName (256 bytes): the patches' file names, " + "
 * between. */
static uint8_t* patched_with(const char* romPath, char files[][1024], int n, size_t* size, int* result, char* patchName,
                             uint32_t* fileCrc, char* skipped);
#ifdef __wasi__
static bool openUnpatched; /* (no threads there) */
#else
static __thread bool openUnpatched;
#endif
void emu_open_unpatched(bool on) {
	openUnpatched = on;
}
static uint8_t* patched_rom(const char* romPath, size_t* size, int* result, char* patchName, uint32_t* fileCrc,
                            char* skipped) {
	if (openUnpatched) {
		*result = PATCH_NONE;
		return NULL;
	}
	char files[PLAN_MAX][1024];
	int n = 0;
	bool planned = false;
	pthread_mutex_lock(&patchedLock);
	if (plan.rom[0] && !strcmp(plan.rom, romPath)) {
		planned = true;
		for (int i = 0; i < plan.n; ++i) memcpy(files[n++], plan.files[i], sizeof(files[0]));
	}
	pthread_mutex_unlock(&patchedLock);
	if (!planned && patch_find(romPath, files[0], sizeof(files[0]))) n = 1; /* (beside the ROM) */
	return patched_with(romPath, files, n, size, result, patchName, fileCrc, skipped);
}

/* (the same with the patches given) */
static uint8_t* patched_with(const char* romPath, char files[][1024], int n, size_t* size, int* result, char* patchName,
                             uint32_t* fileCrc, char* skipped) {
	*result = PATCH_NONE;
	if (n > PLAN_MAX) n = PLAN_MAX;
	if (!n) return NULL;
	char key[sizeof(patched.key)];
	struct stat st;
	bool romOk = stat(romPath, &st) == 0;
	int k = snprintf(key, sizeof(key), "%s|%lld|%lld", romPath, romOk ? (long long) st.st_size : -1LL,
	                 romOk ? (long long) st.st_mtime : -1LL);
	for (int i = 0; i < n && k < (int) sizeof(key); ++i) {
		bool ok = stat(files[i], &st) == 0;
		k += snprintf(key + k, sizeof(key) - (size_t) k, "|%s|%lld|%lld", files[i], ok ? (long long) st.st_size : -1LL,
		              ok ? (long long) st.st_mtime : -1LL);
	}
	pthread_mutex_lock(&patchedLock);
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
			/* (none applied: why the first wasn't, under its name) */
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

int emuRenderWorkers = 1;
bool emuHiddenCopy;
size_t emuLiveRoom;
bool emu_heap_spare(size_t bytes) {
	(void) bytes;
	return true;
}
void emu_code_drop(Emu* e) {
	(void) e;
}
/* The game cartridge's sun sensor (Boktai): there's none on the device, so
 * the sunlight the games are given is a setting (solar_level, 0-10, as
 * mGBA's own levels). Every core reads it: the game, the hidden copies, the
 * logo's. */
int emu_solar_level = 6;
static void lux_sample(struct GBALuminanceSource* lux) {
	(void) lux;
}
static uint8_t lux_read(struct GBALuminanceSource* lux) {
	(void) lux;
	int level = emu_solar_level < 0 ? 0 : emu_solar_level > 10 ? 10 : emu_solar_level;
	int value = 0x16 + (level > 0 ? GBA_LUX_LEVELS[level - 1] : 0);
	return (uint8_t) (0xFF - value);
}
/* The GBA core's own state, or NULL when the game is a Game Boy / Game Boy Color one (issue #77):
 * everything below that reaches into mGBA's GBA structures (sprite hiding, the HUD split, I/O
 * registers, VRAM, OAM) does nothing for those, which have no profiles. */
static struct GBA* gba_of(const Emu* e) {
	return e->core && e->platform == mPLATFORM_GBA ? e->core->board : NULL;
}

/* The CPU at percent of a GBA's speed (0 or 100: its own), for the game's whole run: a profile's
 * cpuSpeed. Needs cpu-speed.patch (third_party/mgba-patches); without it (ARM_CYCLE_SCALE
 * undefined: MGBA_PATCHES=0, the 3DS's own mGBA) it does nothing. Not kept in states. */
/* whether this build can run the CPU faster at all (cpu-speed.patch in its mGBA) */
bool emu_cpu_speed_supported(void) {
#ifdef ARM_CYCLE_SCALE
	return true;
#else
	return false;
#endif
}

void emu_set_cpu_speed(Emu* e, int percent) {
	struct GBA* gba = gba_of(e);
	if (!gba) return;
#ifdef ARM_CYCLE_SCALE
	uint32_t scale = percent > 0 && percent != 100 ? (uint32_t) ((25600 + percent / 2) / percent) : 0;
	if (gba->cpu->cycleScale != scale) fprintf(stderr, "cpu speed: %d%%\n", scale ? percent : 100);
	gba->cpu->cycleScale = scale;
	gba->cpu->cycleFrac = 0;
#else
	if (percent > 0 && percent != 100) fprintf(stderr, "cpu speed: %d%% asked, but this mGBA has no cpu-speed.patch\n", percent);
#endif
}

/* (testing: GBADS_RTC_FIXED=<unix seconds> holds the cartridge clock still, for games
 * that look at the time of day: Boktai's areas change with it. A state carries its
 * clock's setting, so this is applied again after each load.) */
static void rtc_pin(Emu* e) {
	const char* t = getenv("GBADS_RTC_FIXED");
	if (!t) return;
	e->core->rtc.override = RTC_FIXED;
	e->core->rtc.value = atoll(t) * 1000;
}

/* Background work done on the caller's thread, with no thread of its own:
 * map captures (mapcap.c, run in mapcap_request), logo extraction (logo.c),
 * the profiles' own workers (profiles.c: Mega Man Battle Network's map,
 * Baldur's Gate's, Mario Pinball Land's counters) and the climb copy's
 * pictures, each waited for (climb.c). Exact and repeatable (the same
 * pictures at the same frames), at the cost of frames that take longer:
 * the regression tests run so, and a libretro core can choose it (run-ahead,
 * or a frontend that wants no threads). Off unless set; GBADS_SYNC=1 sets it
 * at the start (as the tests do). (The battery save's writer, emu.c, and the
 * Pinball copies' workers, workers.c, run as they always do: the copies'
 * frames are waited for each frame either way.) */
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

/* Does the cartridge have a sun sensor (Boktai 1, 2 and 3)? mGBA sets the flag from its
 * game database (or the header's GPIO probe) when the ROM loads. */
bool emu_has_solar(Emu* e) {
	struct GBA* gba = gba_of(e);
	return gba && (gba->memory.hw.devices & HW_LIGHT_SENSOR) != 0;
}

char emu_bios_path[512];

/* The BIOS file read once (16 KB) and kept for the run: each core maps it, so it must stay. */
static uint8_t* biosData;
static char biosDataPath[512];
static pthread_mutex_t biosLock = PTHREAD_MUTEX_INITIALIZER;

static uint8_t* bios_read(const char* path, BiosFile* why) {
	*why = BIOS_FILE_MISSING;
	FILE* f = fopen(path, "rb");
	if (!f) return NULL;
	uint8_t* buf = malloc(GBA_SIZE_BIOS + 1);
	size_t n = buf ? fread(buf, 1, GBA_SIZE_BIOS + 1, f) : 0;
	fclose(f);
	if (n != GBA_SIZE_BIOS) {
		free(buf);
		*why = BIOS_FILE_SIZE;
		return NULL;
	}
	struct VFile* vf = VFileFromConstMemory(buf, GBA_SIZE_BIOS);
	bool ok = vf && GBAIsBIOS(vf);
	if (vf) vf->close(vf);
	if (!ok) {
		free(buf);
		*why = BIOS_FILE_NOT_BIOS;
		return NULL;
	}
	if (GBAChecksum((uint32_t*) buf, GBA_SIZE_BIOS) == GBA_DEBUG_BIOS_CHECKSUM) { /* (mGBA refuses it) */
		free(buf);
		*why = BIOS_FILE_BROKEN;
		return NULL;
	}
	*why = BIOS_FILE_OK;
	return buf;
}

BiosFile emu_bios_check(const char* path) {
	BiosFile why;
	free(bios_read(path, &why));
	return why;
}

/* Rumble (issue #83): mGBA's integrator turns the game's on/off pin writes into a 0..1 share
 * of each frame; we keep the last one for the app to hand to the motor. */
typedef struct {
	struct mRumbleIntegrator integrator;
	volatile float level;
	/* (issue #85) the Game Boy Player's motor, apart from the cartridge's: the last command the game
	 * sent it over the link port, and the frames since */
	volatile bool gbpOn;
	volatile unsigned gbpAge;
} EmuRumble;

static void emu_rumble_set(struct mRumbleIntegrator* i, float v) {
	((EmuRumble*) i)->level = v;
}

/* (issue #85) A game that sends the Game Boy Player nothing for half a second has stopped
 * rumbling, whatever its last command was (paused, a state loaded, a reset). */
#define GBP_RUMBLE_FRAMES 30

float emu_rumble_level(const Emu* e) {
	if (!e->rumble) return 0.0f;
	const EmuRumble* r = (const EmuRumble*) e->rumble;
	float gbp = r->gbpOn && r->gbpAge < GBP_RUMBLE_FRAMES ? 1.0f : 0.0f;
	return r->level > gbp ? r->level : gbp;
}

bool emu_gbp;

bool emu_gbp_found(const Emu* e) {
	return e->core && e->platform == mPLATFORM_GBA && (((struct GBA*) e->core->board)->memory.hw.devices & HW_GB_PLAYER);
}

/* The Game Boy Player's rumble (issue #85). mGBA's emulated Game Boy Player (gba.forceGbp, given
 * to the game being played only: emu_open, emu_reset) answers the game's check at its boot and
 * then the link port's transfers, and passes their motor commands to the same integrator as the
 * cartridge's motor pin. Two games that do both (a cartridge rumble patch on a game found on a Game
 * Boy Player: Pokemon Pinball's leaves the pins alone then, others may not) would have each route
 * turn the other's motor off. So the live game's transfers are read here instead, as mGBA reads
 * them (gbp.c _gbpSioStart: after the 12 words of the handshake, 0x22 start, 0x00 stop, 0x11 hard
 * stop), into a motor of their own; emu_rumble_level takes the stronger of the two. The hidden
 * copies keep mGBA's own (they have no integrator, so it does nothing). */
static bool gbp_sio_start(struct GBASIODriver* driver) {
	struct GBASIOPlayer* gbp = (struct GBASIOPlayer*) driver;
	struct GBA* gba = gbp->p;
	if (gbp->txPosition >= 12 && gba->rumble) {
		uint32_t rx = gba->memory.io[GBA_REG(SIODATA32_LO)] | (gba->memory.io[GBA_REG(SIODATA32_HI)] << 16);
		EmuRumble* r = (EmuRumble*) gba->rumble; /* (the integrator's mRumble is EmuRumble's first member) */
		r->gbpOn = (rx & 0x33) == 0x22;
		r->gbpAge = 0;
	}
	return true;
}

/* Cartridge rumble for games mGBA doesn't know (issue #83). A romhack's rumble patch drives the
 * cartridge's motor pin (GPIO pin 3) as Drill Dozer does, but mGBA
 * - only listens to that pin for the game codes in its database (Pokemon Pinball's
 *   "CartRumble" patch keeps BPPE), and keeps that device list in states;
 * - drops 8-bit stores to the cartridge ("Unimplemented memory Store8"), where a real cartridge
 *   bus takes a byte as a 16-bit write of it twice; that patch writes the pins with strb.
 * - keeps a pin's last output level after the game makes it an input, where the cartridge's motor
 *   has nothing driving it and stops (Superstar Saga's rumble patch stops by writing 0 to the
 *   direction register and leaves the data register at 8, Nov 24, 2026: "never stopped rumbling").
 * So the game being played (and only it) has its stores to the three GPIO registers looked at:
 * the first one switches the motor pin on (unless the cartridge has a sensor on that port), an
 * 8-bit one is passed on as that 16-bit write, and after each the motor is off while pin 3 is not
 * an output. A game that never writes there is untouched: no device added, the ROM not copied. */
static void (*mgbaStore8)(struct ARMCore*, uint32_t, int8_t, int*);
static void (*mgbaStore16)(struct ARMCore*, uint32_t, int16_t, int*);

static bool gpio_listen(struct ARMCore* cpu, uint32_t address) {
	if ((address >> 24) != 0x08 || !IS_GPIO_REGISTER(address & 0xFFFFFE)) return false;
	struct GBACartridgeHardware* hw = &((struct GBA*) cpu->master)->memory.hw;
	if (!(hw->devices & (HW_RUMBLE | HW_LIGHT_SENSOR | HW_GYRO | HW_TILT))) GBAHardwareInitRumble(hw);
	return (hw->devices & HW_GPIO) != 0;
}

/* The motor pin as hardware has it: a pin the game has made an input drives nothing, so the motor
 * is off whatever the data register last held (mGBA keeps that bit as the output level). */
static void gpio_settle(struct ARMCore* cpu) {
	struct GBA* gba = (struct GBA*) cpu->master;
	struct GBACartridgeHardware* hw = &gba->memory.hw;
	if (!(hw->devices & HW_RUMBLE) || (hw->direction & 8) || !(hw->pinState & 8)) return;
	hw->pinState &= ~8;
	if (hw->gpioBase && hw->readWrite) ((uint16_t*) hw->gpioBase)[0] = hw->pinState; /* (the ROM's readable copy; little-endian hosts only, as mGBA's own) */
	if (gba->rumble) {
		int32_t now = mTimingCurrentTime(&gba->timing);
		gba->rumble->setRumble(gba->rumble, false, now - gba->lastRumble);
		gba->lastRumble = now;
	}
}

static void gpio_store8(struct ARMCore* cpu, uint32_t address, int8_t value, int* cycleCounter) {
	bool gpio = gpio_listen(cpu, address);
	if (gpio) {
		uint8_t b = (uint8_t) value;
		GBAHardwareGPIOWrite(&((struct GBA*) cpu->master)->memory.hw, address & 0xFFFFFE, (uint16_t) (b | b << 8));
		gpio_settle(cpu);
	}
	mgbaStore8(cpu, address, value, cycleCounter); /* (its wait states; it stores nothing there) */
}

static void gpio_store16(struct ARMCore* cpu, uint32_t address, int16_t value, int* cycleCounter) {
	bool gpio = gpio_listen(cpu, address);
	mgbaStore16(cpu, address, value, cycleCounter);
	if (gpio) gpio_settle(cpu);
}

static struct GBALuminanceSource luxSource ={ .sample = lux_sample, .readLuminance = lux_read };

/* The cartridge's gyro (WarioWare: Twisted!; mGBA knows it by game code). Every GBA core has a
 * source that reads what emu_set_gyro last gave it, 0 (the sensor's resting value) until then, so
 * the hidden copies' games sit still. The value is mGBA's own: the cartridge reads its top
 * bits (a 12-bit sample, 0x700 at rest, 2^21 to a count). Only the game being played is given
 * anything (src/ww_twisted.inc). */
typedef struct { struct mRotationSource d; int32_t value, tiltX, tiltY; } EmuGyro;
static int32_t gyro_read_z(struct mRotationSource* s) {
	return ((EmuGyro*) s)->value;
}
void emu_set_gyro(Emu* e, int32_t value) {
	if (e->gyro) ((EmuGyro*) e->gyro)->value = value;
}
/* (GB-17) A Game Boy cartridge's tilt sensor (MBC7: Kirby Tilt 'n' Tumble): every Game Boy core has a
 * source that reads what emu_set_tilt last gave it, level (0) until then, so the hidden copies' games
 * sit level. The values are counts of the cartridge's sample (0x81D0 level, about 0x70 to the earth's
 * pull): x the right edge down, y the top edge down (away from the player). */
static int32_t tilt_read_x(struct mRotationSource* s) {
	return ((EmuGyro*) s)->tiltX;
}
static int32_t tilt_read_y(struct mRotationSource* s) {
	return ((EmuGyro*) s)->tiltY;
}
void emu_set_tilt(Emu* e, int x, int y) {
	if (!e->gyro) return;
	if (e->platform == mPLATFORM_GBA) {
		/* (a GBA tilt cartridge: Yoshi Topsy-Turvy, YTT-5. mGBA reads 0x3A0 - (value >> 22) for each axis, so the
		 * game reads 0x3A0 + x and 0x3A0 + y: counts of its sensor's sample, level at 0x3A0) */
		((EmuGyro*) e->gyro)->tiltX = -(int32_t) ((uint32_t) x << 22);
		((EmuGyro*) e->gyro)->tiltY = -(int32_t) ((uint32_t) y << 22);
		return;
	}
	if (e->platform != mPLATFORM_GB) return;
	/* (mGBA's MBC7 reads 0x81D0 minus (value >> 21); Kirby Tilt 'n' Tumble rolls right as X reads
	 * less and up the screen as Y reads more) */
	((EmuGyro*) e->gyro)->tiltX = (int32_t) ((uint32_t) x << 21);
	((EmuGyro*) e->gyro)->tiltY = -(int32_t) ((uint32_t) y << 21);
}
void emu_motion(const Emu* e, int32_t v[3]) {
	const EmuGyro* g = e->gyro;
	v[0] = g ? g->value : 0, v[1] = g ? g->tiltX : 0, v[2] = g ? g->tiltY : 0;
}
void emu_motion_set(Emu* e, const int32_t v[3]) {
	EmuGyro* g = e->gyro;
	if (g) g->value = v[0], g->tiltX = v[1], g->tiltY = v[2];
}
bool emu_gb_tilt(const Emu* e) {
	return e && e->platform == mPLATFORM_GB && e->gbTilt;
}

static void gb_border_snapshot(Emu* e);

static void rom_small_gpio(Emu* e); /* (issue #36: below) */
bool emu_open(Emu* e, const char* romPath, const char* savePath, bool audio) {
	double tOpen = trace_ms();
	memset(e, 0, sizeof(*e));
	mLogSetDefaultLogger(&quietLogger);
	e->core = mCoreFind(romPath);
	if (!e->core) {
		fprintf(stderr, "mCoreFind failed for %s\n", romPath);
		return false;
	}
	if (!e->core->init(e->core)) {
		fprintf(stderr, "core init failed\n");
		return false;
	}
	e->platform = (int) e->core->platform(e->core);
	e->gbKind = 0;
	bool sgbHeader = false; /* the cartridge says it supports the Super Game Boy (0x146 = 3) */
	char gbCode[5] = ""; /* a Game Boy game's code: the game list's (D12) */
	if (e->platform == mPLATFORM_GB) {
		uint8_t h[EMU_HEADER_MAX];
		if (emu_rom_header(romPath, h, sizeof(h))) {
			emu_rom_code(h, sizeof(h), gbCode);
			e->gbKind = h[0x143] == 0xC0 ? 2 : h[0x143] == 0x80 ? 1 : 0;
			sgbHeader = h[0x146] == 0x03 && h[0x143] != 0xC0;
			e->gbSgbHeader = sgbHeader;
			e->gbTilt = h[0x147] == 0x22; /* (GB-17: MBC7, the cartridge with a tilt sensor) */
		}
	}
	mCoreInitConfig(e->core, NULL);
	/* GBADS_BIOS=<a GBA BIOS> (tests: the same BIOS on libmgba and armGBA, 3ds/test/dualrun.py) */
	const char* biosFile = getenv("GBADS_BIOS");
	/* (skipBios only with GBADS_BIOS: without a BIOS file, mGBA's own stand-in
	 * starts the game, as it always did for players) */
	struct mCoreOptions opts = { .useBios = biosFile != NULL, .skipBios = biosFile != NULL, .volume = 0x100, .audioBuffers = 1024 };
	mCoreConfigLoadDefaults(&e->core->config, &opts);
	if (e->platform == mPLATFORM_GB) {
		/* A Game Boy or Game Boy Color game as the GBA itself played it (issue #77): on the GBA's
		 * Game Boy Color hardware (AGB), whatever the cartridge (not as a plain DMG, and not as a
		 * Super Game Boy with its border), and a DMG-only game in the colours a Game Boy Color
		 * gave it (mGBA's table of the colour boot ROM's palettes, no boot ROM needed). Settings
		 * for the other models and colours come later (they are these same mGBA options). */
		mCoreConfigSetDefaultValue(&e->core->config, "gb.model", "AGB");
		/* (GB-11) a game that supports the Super Game Boy (header 0x146 = 3) runs as on one, without its
		 * border (sgb.borders below), so it sends its own colours to it: by default (Game's own) and with
		 * the Super Game Boy palette (GB-6); a dual-mode one only while it is kept in monochrome (GB-7).
		 * Another palette (DMG, Pocket, Light, Grayscale) is the Game Boy Color hardware with those shades.
		 * Otherwise the Game Boy Color hardware (GB-1). */
		bool sgbOk = sgbHeader && (e->gbKind == 0 || (e->gbKind == 1 && gbOpt.mono));
		/* (GB-12) with the border it is a Super Game Boy whatever the palette says (the colours are its) */
		bool border = gbOpt.border && sgbOk;
		bool asSgb = sgbOk && (border || gbOpt.colors == 1 || gbOpt.colors == 3);
		e->gbSgb = asSgb;
		e->gbBorder = border;
		mCoreConfigSetDefaultValue(&e->core->config, "sgb.model", asSgb ? "SGB" : "AGB");
		mCoreConfigSetDefaultValue(&e->core->config, "cgb.model", "AGB");
		mCoreConfigSetDefaultValue(&e->core->config, "cgb.hybridModel", gbOpt.mono ? "DMG" : "AGB"); /* (GB-7) */
		mCoreConfigSetDefaultValue(&e->core->config, "cgb.sgbModel", asSgb && gbOpt.mono ? "SGB" : "AGB");
		mCoreConfigSetDefaultIntValue(&e->core->config, "gb.colors", asSgb ? 0 : gbOpt.colors); /* (GB-6: 1 is GB_COLORS_CGB; none for a game running as an SGB: its own packets colour it, a table would override them) */
		if (gbOpt.usePal) {
			for (int i = 0; i < 12; ++i) {
				char key[16];
				snprintf(key, sizeof(key), "gb.pal[%d]", i);
				mCoreConfigSetDefaultIntValue(&e->core->config, key, (int) gbOpt.rgb[i & 3]); /* background, then the two sprite palettes */
			}
		}
		mCoreConfigSetDefaultIntValue(&e->core->config, "sgb.borders", e->gbBorder ? 1 : 0);
	}
	if (e->platform == mPLATFORM_GBA) mCoreConfigSetDefaultIntValue(&e->core->config, "gba.forceGbp", emu_gbp && (audio || getenv("GBADS_HARNESS_RUMBLE")) ? 1 : 0); /* (issue #85: the game being played only, see emu_gbp) */
	mCoreLoadConfig(e->core);
	if (biosFile) {
		struct VFile* bf = VFileOpen(biosFile, O_RDONLY);
		if (!bf || !e->core->loadBIOS(e->core, bf, 0)) fprintf(stderr, "GBADS_BIOS: can't load %s\n", biosFile);
	}

	e->fbRaw = calloc(GBA_W * GBA_H, sizeof(uint32_t));
	if (!e->fbRaw) {
		emu_close(e);
		return false;
	}
	e->picX = e->picY = 0, e->picW = GBA_W, e->picH = GBA_H;
	if (e->platform == mPLATFORM_GB) { /* (160x144: not baseVideoSize, which is the Super Game Boy border's 256x224; borders are off) */
		e->picW = 160, e->picH = 144;
		e->picX = (GBA_W - e->picW) / 2, e->picY = (GBA_H - e->picH) / 2;
	}
	if (e->gbBorder) { /* (GB-12) the core draws the border and the window in a 256x224 picture of its own */
		e->sgbFb = calloc(SGB_W * SGB_H, sizeof(uint32_t));
		if (!e->sgbFb) {
			emu_close(e);
			return false;
		}
		e->core->setVideoBuffer(e->core, (mColor*) e->sgbFb, SGB_W);
	} else {
		e->core->setVideoBuffer(e->core, (mColor*) (e->fbRaw + e->picY * GBA_W + e->picX), GBA_W);
	}
	if (e->platform == mPLATFORM_GBA) e->core->setPeripheral(e->core, mPERIPH_GBA_LUMINANCE, &luxSource);
	if (e->platform == mPLATFORM_GBA) {
		EmuGyro* g = calloc(1, sizeof(*g));
		if (g) {
			g->d.readGyroZ = gyro_read_z;
			/* (a GBA tilt cartridge reads what emu_set_tilt gave it, level until then: YTT-5) */
			g->d.readTiltX = tilt_read_x, g->d.readTiltY = tilt_read_y;
			e->gyro = g;
			e->core->setPeripheral(e->core, mPERIPH_ROTATION, &g->d);
		}
	} else if (e->platform == mPLATFORM_GB) {
		EmuGyro* g = calloc(1, sizeof(*g)); /* (GB-17: the tilt sensor, level until emu_set_tilt) */
		if (g) {
			g->d.readGyroZ = gyro_read_z;
			g->d.readTiltX = tilt_read_x, g->d.readTiltY = tilt_read_y;
			e->gyro = g;
			e->core->setPeripheral(e->core, mPERIPH_ROTATION, &g->d);
		}
	}
	if (audio || getenv("GBADS_HARNESS_RUMBLE")) { /* only the game being played has a motor; the hidden copies stay quiet (the harness asks for one with GBADS_HARNESS_RUMBLE: its `rumble` command) */
		EmuRumble* r = calloc(1, sizeof(*r));
		if (r) {
			mRumbleIntegratorInit(&r->integrator);
			r->integrator.setRumble = emu_rumble_set;
			e->rumble = r;
			e->core->setPeripheral(e->core, mPERIPH_RUMBLE, &r->integrator.d);
			/* (the cartridge's GPIO pins: a GBA cartridge's only. A Game Boy core's board is a struct GB,
			 * whose CPU is mGBA's 200-byte SM83Core: an ARMCore's store hooks are past its end) */
			if (e->platform == mPLATFORM_GBA) {
				struct ARMCore* cpu = ((struct GBA*) e->core->board)->cpu;
				if (!mgbaStore8) mgbaStore8 = cpu->memory.store8, mgbaStore16 = cpu->memory.store16;
				cpu->memory.store8 = gpio_store8;
				cpu->memory.store16 = gpio_store16;
				((struct GBA*) e->core->board)->sio.gbp.d.start = gbp_sio_start; /* (issue #85; set once at the core's creation, kept through resets) */
			}
		}
	}
	rtc_pin(e);
	e->audio = audio;
	if (audio) {
		e->core->setAudioBufferSize(e->core, 2048);
	}

	size_t patchedSize = 0;
	uint8_t* patchedRom = patched_rom(romPath, &patchedSize, &e->patch, e->patchName, &e->fileCrc, e->patchSkipped);
	if (patchedRom) { /* a patch file beside the ROM, applied (GEN-9) */
		struct VFile* vf = VFileMemChunk(patchedRom, patchedSize);
		free(patchedRom);
		if (!vf || !e->core->loadROM(e->core, vf)) {
			if (vf) vf->close(vf);
			fprintf(stderr, "could not load the patched ROM %s\n", romPath);
			emu_close(e); /* (callers don't: a game that failed went back to the list with its core open) */
			return false;
		}
	} else if (!mCoreLoadFile(e->core, romPath)) {
		fprintf(stderr, "could not load ROM %s\n", romPath);
		emu_close(e);
		return false;
	}
	if (savePath) {
#if !defined(__wasi__) && !defined(_WIN32)
		struct VFile* vf = async_save_open(savePath);
#else
		struct VFile* vf = VFileOpen(savePath, O_CREAT | O_RDWR);
#endif
		if (vf) {
			e->core->loadSave(e->core, vf);
		} else {
			fprintf(stderr, "warning: cannot open save file %s\n", savePath);
		}
	}
	if (emu_bios_path[0] && e->platform == mPLATFORM_GBA) { /* the player's own BIOS (issue #78), started past its logo as the built-in one is */
		pthread_mutex_lock(&biosLock);
		if (!biosData || strcmp(biosDataPath, emu_bios_path)) {
			BiosFile why;
			uint8_t* b = bios_read(emu_bios_path, &why);
			if (b) { /* (an earlier one stays mapped by cores still open: kept, not freed) */
				biosData = b;
				snprintf(biosDataPath, sizeof(biosDataPath), "%s", emu_bios_path);
			} else {
				fprintf(stderr, "GBA BIOS %s: not used (%d)\n", emu_bios_path, (int) why);
			}
		}
		struct VFile* bvf = biosData && !strcmp(biosDataPath, emu_bios_path) ? VFileFromConstMemory(biosData, GBA_SIZE_BIOS) : NULL;
		pthread_mutex_unlock(&biosLock);
		if (bvf) {
			e->core->opts.skipBios = true;
			e->core->loadBIOS(e->core, bvf, 0);
		}
	}
	rom_small_gpio(e); /* (issue #36) */
	e->core->reset(e->core);
	if (e->gbBorder) gb_border_snapshot(e);

	struct mGameInfo info;
	memset(&info, 0, sizeof(info));
	e->core->getGameInfo(e->core, &info);
	memcpy(e->gameCode, info.code, 4);
	e->gameCode[4] = 0;
	e->core->checksum(e->core, &e->romCrc, mCHECKSUM_CRC32); /* (worked out by mGBA as it loaded the ROM) */
	if (e->patch != PATCH_APPLIED && e->patch != PATCH_PARTIAL) e->fileCrc = e->romCrc;
	if (audio) trace("emu_open: %s opened in %.0f ms (%s)", e->gameCode, trace_ms() - tOpen, savePath ? "with a battery save" : "no save");
	const char* codeless = memcmp(info.code, "\0\0\0\0", 4) ? NULL : profile_codeless(e->fileCrc);
	if (codeless) memcpy(e->gameCode, codeless, 5);
	/* (D12) A Game Boy game is known by the code the game list gives it (emu_rom_code: "g" or "c" and a hash of
	 * its header), not mGBA's (empty for most cartridges, a maker's code for some): the dump check (GB-14), the
	 * player's logo (GEN-11), overlays and cheats are all named by it. From the ROM file as it is, as the list
	 * reads it: a patch that fixes the header's checksums would otherwise change it. */
	if (profile_code_is_gb(gbCode)) memcpy(e->gameCode, gbCode, 5); /* (a file without the Game Boy's header keeps mGBA's) */
	return true;
}

static void hide_release(Emu* e);

static struct mCoreRewindContext rewindCtx;
static Emu* rewindOwner;

/* ---------------------------------------------------------------- a small ROM copy (issue #36)
 * The first write to a GBA core's ROM (a copy's camera code NOPed, a logo's or
 * profile's patch) or a cartridge with GPIO (rumble, RTC, sensors) at reset
 * makes mGBA copy the ROM into a 32 MB buffer and fill all of it past the ROM
 * with 0xFF (memory.c _pristineCow): every page touched, 24 MB of padding for
 * an 8 MB game, per copy. On GammaOS (160 MB per app before the system takes
 * memory back) Pokemon Pinball's two live-view copies alone were 64 MB, most
 * of it swapped out and read back from storage mid-game.
 * rom_small does the copy first, as mGBA would but touching only the ROM's
 * power-of-two size: the buffer is still 32 MB of address space (mGBA frees it
 * as that) but the rest is never written, so it costs no memory. Reads past the
 * ROM's size are open bus in mGBA (the size is checked first), and the 0xFF up
 * to the power of two keeps what code fetched there sees; only a write beyond
 * that, growing the ROM, would read zeros between where mGBA had 0xFF (nothing
 * in GBA DS writes there). Linux and Android only (mGBA's anonymous maps are
 * mmap there; elsewhere they're calloc, which this would not match). */
#if defined(__linux__) && !defined(__wasi__) && !defined(__SANITIZE_ADDRESS__)
#include <sys/mman.h>
static void rom_small(Emu* e) { /* HW-5 (and every system) */
	struct GBA* gba = gba_of(e);
	if (!gba || !gba->isPristine || !gba->memory.rom || !gba->memory.romSize || gba->memory.romSize > GBA_SIZE_ROM0) return;
	size_t size = toPow2(gba->memory.romSize);
	if (size > GBA_SIZE_ROM0) size = GBA_SIZE_ROM0;
	void* rom = mmap(NULL, GBA_SIZE_ROM0, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	if (rom == MAP_FAILED) return; /* (mGBA makes its own) */
	memcpy(rom, gba->memory.rom, gba->memory.romSize);
	memset((uint8_t*) rom + gba->memory.romSize, 0xFF, size - gba->memory.romSize);
	if (gba->cpu->memory.activeRegion == gba->memory.rom) gba->cpu->memory.activeRegion = rom;
	if (gba->romVf) gba->romVf->unmap(gba->romVf, gba->memory.rom, gba->memory.romSize);
	gba->memory.rom = rom;
	gba->memory.hw.gpioBase = &((uint16_t*) rom)[GPIO_REG_DATA >> 1];
	gba->isPristine = false;
	trace("rom: %.4s's ROM copied for writing: %zu KB instead of %d KB", (const char*) rom + 0xAC, size / 1024, GBA_SIZE_ROM0 / 1024);
}
/* before a reset: mGBA's own table says the cartridge has GPIO (_pristineCow at
 * GBAMemoryReset). Games it finds GPIO in another way still get mGBA's copy. */
static void rom_small_gpio(Emu* e) {
	struct GBA* gba = gba_of(e);
	if (!gba || !gba->isPristine || !gba->memory.rom) return;
	struct GBACartridgeOverride o = { .idleLoop = GBA_IDLE_LOOP_NONE };
	memcpy(o.id, &((const struct GBACartridge*) gba->memory.rom)->id, sizeof(o.id));
	if (GBAOverrideFind(NULL, &o) && o.hardware != HW_NO_OVERRIDE && (o.hardware & HW_GPIO)) rom_small(e);
}
#else
static void rom_small(Emu* e) {
	(void) e;
}
static void rom_small_gpio(Emu* e) {
	(void) e;
}
#endif
static inline void rom_write_check(Emu* e, uint32_t a) {
	if (a >= 0x08000000 && a < 0x0E000000 && e->platform == mPLATFORM_GBA) rom_small(e);
}

void emu_close(Emu* e) {
	if (e->core) {
		if (rewindOwner == e) emu_rewind_deinit();
		split_release(e);
		wide_release(e);
		hide_release(e);
		mCoreConfigDeinit(&e->core->config);
		e->core->deinit(e->core);
		e->core = NULL;
	}
	free(e->fbRaw);
	e->fbRaw = NULL;
	free(e->sgbFb);
	free(e->gbBorderDefault);
	e->gbBorderDefault = NULL;
	e->sgbFb = NULL;
	free(e->rumble);
	e->rumble = NULL;
	free(e->gyro);
	e->gyro = NULL;
}

bool emu_cancelled(const Emu* e) {
	return e->cancel && *e->cancel;
}

/* (GB-12) mGBA starts a Super Game Boy with a frame of its own (it says "mGBA"), until the game sends its own.
 * The border's two memories are kept as they start; the border stays black while they still are. */
static void gb_border_mem(Emu* e, uint8_t** ch, uint8_t** mp) {
	struct GB* gb = e->core->board;
	*ch = gb->video.renderer ? gb->video.renderer->sgbCharRam : NULL;
	*mp = gb->video.renderer ? gb->video.renderer->sgbMapRam : NULL;
}

static void gb_border_snapshot(Emu* e) {
	uint8_t *ch, *mp;
	gb_border_mem(e, &ch, &mp);
	if (!ch || !mp) { e->gbBorderOwn = true; return; } /* nothing to compare: show whatever the core draws */
	free(e->gbBorderDefault);
	e->gbBorderDefault = malloc(SGB_SIZE_CHAR_RAM + SGB_SIZE_MAP_RAM);
	if (!e->gbBorderDefault) { e->gbBorderOwn = true; return; } /* (as with nothing to compare) */
	memcpy(e->gbBorderDefault, ch, SGB_SIZE_CHAR_RAM);
	memcpy(e->gbBorderDefault + SGB_SIZE_CHAR_RAM, mp, SGB_SIZE_MAP_RAM);
	e->gbBorderOwn = false;
}

static void gb_border_hide_default(Emu* e) {
	if (e->gbBorderOwn) return;
	uint8_t *ch, *mp;
	gb_border_mem(e, &ch, &mp);
	if (ch && mp && memcmp(ch, e->gbBorderDefault, SGB_SIZE_CHAR_RAM) == 0 && memcmp(mp, e->gbBorderDefault + SGB_SIZE_CHAR_RAM, SGB_SIZE_MAP_RAM) == 0) {
		for (int y = 0; y < SGB_H; ++y) {
			uint32_t* row = e->sgbFb + (size_t) y * SGB_W;
			bool inY = y >= SGB_WIN_Y && y < SGB_WIN_Y + 144;
			for (int x = 0; x < SGB_W; ++x) {
				if (inY && x >= SGB_WIN_X && x < SGB_WIN_X + 160) { x = SGB_WIN_X + 159; continue; }
				row[x] = 0xFF000000u;
			}
		}
		return;
	}
	e->gbBorderOwn = true; /* the game's own: from now on as the core draws it */
}

/* ---------------------------------------------------------------- a Game Boy routine with no time passing (GB-18) */

EmuGbMem emu_gb_mem(Emu* e) {
	EmuGbMem m = { 0 };
	if (!e->core || e->platform != mPLATFORM_GB) return m;
	struct GB* gb = e->core->board;
	m.wram = gb->memory.wram, m.hram = gb->memory.hram, m.vram = gb->video.vram, m.oam = gb->video.oam.raw, m.io = gb->memory.io;
	m.pal = gb->video.palette;
	return m;
}

static bool gb_is_at(const struct GB* gb, const EmuGbAt* at) {
	return gb->cpu->pc == at->pc && (at->pc < 0x4000 || gb->memory.currentBank == at->bank);
}

/* one instruction */
static void gb_instruction(struct SM83Core* cpu) {
	do SM83Tick(cpu);
	while (cpu->executionState != SM83_CORE_FETCH);
}

/* The program run until it has returned past `sp`, at most `ticks` machine cycles, the clock standing: no event comes
 * due, no interrupt is taken, the screen reads as off (LCDC bit 7) and its memory is open. */
static bool gb_run_still(struct GB* gb, const EmuGbAt* skip, int nskip, uint16_t sp, long ticks) {
	struct SM83Core* cpu = gb->cpu;
	int32_t cycles = cpu->cycles, next = cpu->nextEvent;
	bool ime = gb->memory.ime, done = false;
	int mode = gb->video.mode;
	uint8_t lcdc = gb->memory.io[GB_REG_LCDC];
	gb->memory.ime = false;
	cpu->irqPending = false, cpu->halted = false;
	gb->video.mode = 0;
	gb->memory.io[GB_REG_LCDC] = lcdc & 0x7F;
	int t = cpu->tMultiplier * 4;
	for (long left = ticks * t; left > 0;) {
		if (cpu->sp == (uint16_t) (sp + 2)) {
			done = true;
			break;
		}
		int k = 0;
		while (k < nskip && !gb_is_at(gb, &skip[k])) ++k;
		if (k < nskip) {
			cpu->pc = cpu->memory.load8(cpu, cpu->sp) | cpu->memory.load8(cpu, cpu->sp + 1) << 8;
			cpu->sp += 2;
			cpu->memory.setActiveRegion(cpu, cpu->pc);
			continue;
		}
		cpu->cycles = cycles, cpu->nextEvent = INT32_MAX;
		gb_instruction(cpu);
		left -= cpu->cycles - cycles;
	}
	cpu->cycles = cycles, cpu->nextEvent = next;
	gb->video.mode = mode;
	gb->memory.io[GB_REG_LCDC] = lcdc;
	gb->memory.ime = ime;
	GBUpdateIRQs(gb);
	return done;
}

/* a frame of a game with a hook, looked for: as mGBA's own runFrame, an instruction at a time */
static void gb_hook_frame(Emu* e) {
	struct GB* gb = e->core->board;
	uint32_t frame = gb->video.frameCounter;
	while (gb->video.frameCounter == frame) {
		if (gb_is_at(gb, &e->gbHook->at)) {
			if (e->gbHook->before) e->gbHook->before(e);
			/* (its budget: 60 of the Game Boy's frames; it is never near it) */
			if (!gb_run_still(gb, e->gbHook->skip, e->gbHook->nskip, gb->cpu->sp, 60L * 17556)) fprintf(stderr, "gb hook: the routine at %04x didn't return\n", e->gbHook->at.pc);
			if (e->gbHook->after) e->gbHook->after(e);
			continue;
		}
		gb_instruction(gb->cpu);
	}
}

static uint8_t* gbReads; /* (emu_gb_watch_reads) */
static uint8_t gbWrote[0x2000];
static uint8_t (*gbLoad8)(struct SM83Core*, uint16_t);
static void (*gbStore8)(struct SM83Core*, uint16_t, int8_t);
static uint8_t gb_load8_seen(struct SM83Core* cpu, uint16_t a) {
	if (a >= 0xC000 && a < 0xE000 && !gbWrote[a - 0xC000]) gbReads[a - 0xC000] = 1;
	return gbLoad8(cpu, a);
}
static void gb_store8_seen(struct SM83Core* cpu, uint16_t a, int8_t v) {
	if (a >= 0xC000 && a < 0xE000) gbWrote[a - 0xC000] = 1;
	gbStore8(cpu, a, v);
}
void emu_gb_watch_reads(uint8_t* map, bool fresh) {
	gbReads = map;
	if (map && fresh) memset(gbWrote, 0, sizeof(gbWrote));
}

bool emu_gb_call(Emu* e, EmuGbAt at, const EmuGbAt* skip, int nskip, long ticks, bool* busy) {
	struct GB* gb = e->core->board;
	struct SM83Core* cpu = gb->cpu;
	const uint16_t sp = 0xDFF0; /* (the copy's stack: its own, nothing below matters between calls) */
	if (!*busy) {
		cpu->sp = sp;
		GBMBCSwitchBank(gb, at.bank ? at.bank : 1);
		cpu->memory.store8(cpu, sp, 0), cpu->memory.store8(cpu, sp + 1, 1);
		cpu->pc = at.pc;
		cpu->executionState = SM83_CORE_FETCH;
		cpu->memory.setActiveRegion(cpu, cpu->pc);
	}
	if (gbReads) gbLoad8 = cpu->memory.load8, gbStore8 = cpu->memory.store8, cpu->memory.load8 = gb_load8_seen, cpu->memory.store8 = gb_store8_seen;
	bool done = gb_run_still(gb, skip, nskip, sp, ticks);
	if (gbReads) cpu->memory.load8 = gbLoad8, cpu->memory.store8 = gbStore8;
	*busy = !done;
	return done;
}

void emu_gb_draw(Emu* e, const EmuGbScene* s, int y0, int y1, uint32_t* frame) {
	struct GB* gb = e->core->board;
	struct GBVideoSoftwareRenderer* r = (struct GBVideoSoftwareRenderer*) gb->video.renderer;
	uint8_t* vram = r->d.vram;
	union GBOAM* oam = r->d.oam;
	mColor* out = r->outputBuffer;
	int stride = r->outputBufferStride;
	r->d.vram = (uint8_t*) s->vram, r->d.oam = (union GBOAM*) s->oam;
	r->outputBuffer = (mColor*) (frame + e->picY * GBA_W + e->picX), r->outputBufferStride = GBA_W;
	for (int i = 0; i < 64; ++i) r->d.writePalette(&r->d, i, s->pal[i]);
	r->lcdc = s->lcdc, r->scx = s->scx, r->scy = s->scy, r->wx = s->wx, r->wy = s->wy;
	r->currentWx = r->currentWy = 0, r->hasWindow = false;
	for (int y = y0; y < y1; ++y) {
		r->d.drawRange(&r->d, 0, GB_VIDEO_HORIZONTAL_PIXELS, y);
		r->d.finishScanline(&r->d, y);
	}
	r->hasWindow = false, r->lastY = GB_VIDEO_VERTICAL_PIXELS, r->lastX = 0;
	r->d.vram = vram, r->d.oam = oam, r->outputBuffer = out, r->outputBufferStride = stride;
}

void emu_frame(Emu* e, uint32_t keys) {
	if (emu_cancelled(e)) return;
	++e->frames;
	e->core->setKeys(e->core, keys);
	if (e->gbHook && e->gbHook->armed(e)) gb_hook_frame(e);
	else e->core->runFrame(e->core);
	if (e->rumble) {
		EmuRumble* r = (EmuRumble*) e->rumble;
		if (r->gbpAge < GBP_RUMBLE_FRAMES) ++r->gbpAge;
	}
	if (e->sgbFb) gb_border_hide_default(e);
	if (e->sgbFb && e->fbRaw) { /* (GB-12) the game's window into the frame, where it is without a border: everything else works on that */
		for (int y = 0; y < e->picH; ++y) {
			memcpy(e->fbRaw + (size_t) (e->picY + y) * GBA_W + e->picX, e->sgbFb + (size_t) (SGB_WIN_Y + y) * SGB_W + SGB_WIN_X, (size_t) e->picW * sizeof(uint32_t));
		}
	}
	if (!e->audio) {
		struct mAudioBuffer* ab = e->core->getAudioBuffer(e->core);
		if (ab) {
			mAudioBufferClear(ab);
		}
	}
}

/* A frame run without drawing it (the renderer still gets every write to
 * VRAM, the palettes, OAM and the registers): for the hidden copies'
 * waits, whose pictures nobody looks at; about half a frame's work saved.
 * e->fbRaw keeps the last picture drawn. */
void emu_frame_blind(Emu* e, uint32_t keys) {
	struct GBA* gba = gba_of(e);
	if (!gba) {
		emu_frame(e, keys);
		return;
	}
	gba->video.frameskipCounter = 1;
	emu_frame(e, keys);
	gba->video.frameskipCounter = 0;
}

void emu_reset(Emu* e) {
	if (e->rumble && e->platform == mPLATFORM_GBA) mCoreConfigSetDefaultIntValue(&e->core->config, "gba.forceGbp", emu_gbp ? 1 : 0); /* (issue #85: read by the core's reset) */
	e->core->reset(e->core);
	if (e->gbBorder) gb_border_snapshot(e);
	split_resync(e);
	wide_resync(e);
}

size_t emu_state_size(Emu* e) {
	return e->core->stateSize(e->core);
}

bool emu_state_patch32(Emu* e, void* state, uint32_t addr, uint32_t orig, uint32_t word) {
	(void) e;
	struct GBASerializedState* st = state;
	uint8_t* p = addr >= 0x03000000 && addr < 0x03008000 ? st->iwram + (addr & 0x7FFC) : addr >= 0x02000000 && addr < 0x02040000 ? st->wram + (addr & 0x3FFFC) : NULL;
	uint32_t was;
	if (!p) return false;
	memcpy(&was, p, 4);
	if (was != orig) return false;
	memcpy(p, &word, 4);
	return true;
}

/* (GB-18) A Game Boy game's state with parts of another state of the same game: `into` takes from `from`
 * its VRAM (both banks) and colour palettes when vram is set, and the RAM ranges (work RAM, a bank of it
 * given as GB_BANK, or HRAM). False for anything but a Game Boy core, or a range outside that RAM. */
bool emu_gb_state_keep(Emu* e, void* into, const void* from, bool vram, const EmuGbRange* ram, int n) {
	if (!e || e->platform != mPLATFORM_GB) return false;
	struct GBSerializedState* to = into;
	const struct GBSerializedState* fr = from;
	if (vram) {
		memcpy(to->vram, fr->vram, sizeof(to->vram));
		memcpy(to->video.palette, fr->video.palette, sizeof(to->video.palette));
	}
	for (int i = 0; i < n; ++i) {
		uint32_t a = ram[i].addr & 0xFFFF, len = ram[i].len;
		int bank = ram[i].addr > 0xFFFF ? (int) ((ram[i].addr >> 16) & 0xFF) - 1 : -1;
		size_t off;
		uint8_t* d;
		const uint8_t* sp;
		if (a >= 0xC000 && a + len <= 0xD000) {
			off = a - 0xC000, d = to->wram, sp = fr->wram;
		} else if (a >= 0xD000 && a + len <= 0xE000) {
			if (bank < 0) bank = to->memory.wramCurrentBank;
			if (bank < 1) bank = 1;
			off = (size_t) bank * 0x1000 + (a - 0xD000), d = to->wram, sp = fr->wram;
			if (off + len > sizeof(to->wram)) return false;
		} else if (a >= 0xFF80 && a + len <= 0xFFFF) {
			off = a - 0xFF80, d = to->hram, sp = fr->hram;
		} else {
			return false;
		}
		memcpy(d + off, sp + off, len);
	}
	return true;
}

bool emu_state_save(Emu* e, void* buf) {
	return e->core->saveState(e->core, buf);
}

bool emu_state_load(Emu* e, const void* buf) {
	bool ok = e->core->loadState(e->core, buf);
	bg_still_forget(e);
	rtc_pin(e);
	split_resync(e);
	wide_resync(e);
	return ok;
}

/* ------------------------------------------------------------ rewind */

/* mGBA's rewind: a state saved every so often, kept as the difference from
 * the next one (worked out on mGBA's own thread). One buffer, for the game
 * being played. */
void emu_rewind_init(Emu* e, size_t entries) {
	emu_rewind_deinit();
	memset(&rewindCtx, 0, sizeof(rewindCtx));
	mCoreRewindContextInit(&rewindCtx, entries, true);
	rewindOwner = e;
}

void emu_rewind_deinit(void) {
	if (!rewindOwner) return;
	mCoreRewindContextDeinit(&rewindCtx);
	rewindOwner = NULL;
}

void emu_rewind_append(Emu* e) {
	if (rewindOwner == e) mCoreRewindAppend(&rewindCtx, e->core);
}

bool emu_rewind_step(Emu* e) {
	if (rewindOwner != e || !mCoreRewindRestore(&rewindCtx, e->core, 1)) return false;
	split_resync(e);
	wide_resync(e);
	return true;
}

size_t emu_rewind_count(void) {
	return rewindOwner ? rewindCtx.size : 0;
}

/* ---------------------------------------------------------------- state files
 *
 * GBA DS's state files are mGBA's own: the state, then mGBA's extra data
 * (the battery save, the clock, when it was saved, and GBA DS's second
 * screen, EXTDATA_GBADS below).
 *
 * RetroArch's (and BananaFront's: the same files) wrap a core's state
 * (issue #39): "RASTATE" and version 1, then blocks (a 4-character tag, a
 * u32 size, the data, zeros to a multiple of 8) up to "END ": MEM the
 * core's own bytes (for its mGBA core, the same as GBA DS's states:
 * checked byte for byte), ACHV RetroAchievements progress, RPLY a replay.
 * Usually compressed (savestate_file_compression, on by default):
 * "#RZIPv" 1 "#", u32 chunk size, u64 size, then each chunk as a u32 size
 * and zlib's data; version 2 (RetroArch 1.21 on, when its Save State
 * Compression is set to zstd; issue #78) the same with a zstd frame for each
 * chunk. Loading takes any of these; saving writes the format asked for
 * (zlib's version 1, which every RetroArch reads). All numbers little-endian. */

/* (in mGBA's subsystem range, which it doesn't use for the GBA) */
#define EXTDATA_GBADS ((enum mStateExtdataTag) (EXTDATA_SUBSYSTEM_START + 0x3D))

#include <encodings/rzstd.h> /* (RZIP version 2's zstd: third_party/rzstd) */

#ifdef USE_ZLIB
/* (zlib's, linked with libmgba; its header isn't on every build's include path) */
int compress2(unsigned char* dest, unsigned long* destLen, const unsigned char* source, unsigned long sourceLen, int level);
int uncompress(unsigned char* dest, unsigned long* destLen, const unsigned char* source, unsigned long sourceLen);
unsigned long compressBound(unsigned long sourceLen);
#endif

static const uint8_t RZIP_MAGIC[8] = { '#', 'R', 'Z', 'I', 'P', 'v', 1, '#' };
#define RZIP_CHUNK (128 * 1024) /* (RetroArch's) */
#define STATE_FILE_MAX (64 * 1024 * 1024)

static uint32_t le32(const uint8_t* p) {
	return (uint32_t) p[0] | (uint32_t) p[1] << 8 | (uint32_t) p[2] << 16 | (uint32_t) p[3] << 24;
}
static void put_le32(uint8_t* p, uint32_t v) {
	for (int i = 0; i < 4; ++i) p[i] = (uint8_t) (v >> (8 * i));
}

/* mGBA's state for the GBA: versionMagic 0x01000000 + version */
static bool is_gba_state(const uint8_t* b, size_t n) {
	return n >= 12 && b[1] == 0 && b[2] == 0 && b[3] == 0x01;
}

/* mGBA's state for a Game Boy / Game Boy Color game (issue #77): versionMagic 0x00400000 + version */
static bool is_gb_state(const uint8_t* b, size_t n) {
	return n >= 12 && b[1] == 0 && b[2] == 0x40 && b[3] == 0;
}

static bool is_mgba_state(const uint8_t* b, size_t n) {
	return is_gba_state(b, n) || is_gb_state(b, n);
}

/* A state file read whole with RetroArch's wrapping taken off: the core's
 * bytes (malloc'd, *n) and what the file was. NULL when there's nothing
 * to load (*kind says why). */
static uint8_t* state_file_read(const char* path, size_t* n, StateFileKind* kind) {
	*n = 0;
	*kind = STATE_FILE_NONE;
	FILE* f = fopen(path, "rb");
	if (!f) return NULL;
	*kind = STATE_FILE_UNREADABLE;
	fseek(f, 0, SEEK_END);
	long len = ftell(f);
	fseek(f, 0, SEEK_SET);
	uint8_t* b = len > 0 && len <= STATE_FILE_MAX ? malloc((size_t) len) : NULL;
	bool ok = b && fread(b, 1, (size_t) len, f) == (size_t) len;
	fclose(f);
	if (!ok) {
		free(b);
		return NULL;
	}
	size_t bn = (size_t) len;
	bool wrapped = false;
	if (bn >= 20 && !memcmp(b, RZIP_MAGIC, 6) && b[7] == '#') {
		uint8_t* out = NULL;
		size_t got = 0;
		uint32_t chunk = le32(b + 8);
		uint64_t total = (uint64_t) le32(b + 12) | (uint64_t) le32(b + 16) << 32;
		uint8_t version = b[6];
#ifndef USE_ZLIB
		if (version == 1) total = 0; /* (no zlib in this build) */
#endif
		if ((version == 1 || version == 2) && chunk && total && total <= STATE_FILE_MAX) out = malloc((size_t) total);
		size_t at = 20;
		while (out && got < total) {
			size_t dl = (size_t) (total - got < chunk ? total - got : chunk), made = 0;
			uint32_t zn = at + 4 <= bn ? le32(b + at) : 0;
			bool ok = zn && zn <= bn - at - 4;
			if (ok && version == 2) {
				/* (one zstd frame a chunk, the chunk's size known: rzstd_decode fails rather than write past it) */
				ok = rzstd_decode(out + got, dl, b + at + 4, zn, &made) == RZSTD_PROCESS_END;
			}
#ifdef USE_ZLIB
			else if (ok) {
				unsigned long ul = (unsigned long) dl;
				ok = uncompress(out + got, &ul, b + at + 4, zn) == 0;
				made = ul;
			}
#endif
			if (!ok || !made) {
				free(out);
				out = NULL;
				break;
			}
			got += made, at += 4 + zn;
		}
		free(b);
		if (!out) return NULL; /* (damaged, or an RZIP version GBA DS doesn't know) */
		b = out;
		bn = got;
		wrapped = true;
	}
	if (bn >= 8 && !memcmp(b, "RASTATE", 7)) {
		size_t at = 8, memAt = 0, memN = 0;
		bool have = false;
		while (b[7] == 1 && at + 8 <= bn) {
			uint32_t sz = le32(b + at + 4);
			if (!memcmp(b + at, "END ", 4) || sz > bn - at - 8) break;
			if (!memcmp(b + at, "MEM ", 4)) memAt = at + 8, memN = sz, have = true;
			size_t adv = 8 + (((size_t) sz + 7) & ~(size_t) 7);
			if (adv > bn - at) break;
			at += adv;
		}
		if (!have || !memN) {
			free(b);
			return NULL;
		}
		memmove(b, b + memAt, memN);
		bn = memN;
		wrapped = true;
	}
	/* (compressed with no RASTATE inside: RetroArch's older files, the core's bytes alone) */
	bool mgba = is_mgba_state(b, bn);
	*kind = !mgba ? STATE_FILE_OTHER_CORE : wrapped ? STATE_FILE_RETROARCH : STATE_FILE_MGBA;
	*n = bn;
	return b;
}

/* written beside, then put in its place: a state is never half written */
static bool write_whole(const char* path, const void* data, size_t n) {
	char tmp[1100];
	snprintf(tmp, sizeof(tmp), "%s.tmp", path);
	FILE* f = fopen(tmp, "wb");
	if (!f) return false;
	bool ok = fwrite(data, 1, n, f) == n;
	ok = fclose(f) == 0 && ok;
	if (ok) ok = rename(tmp, path) == 0;
	if (!ok) remove(tmp);
	return ok;
}

/* the core's bytes in RetroArch's file: malloc'd, *outN */
static uint8_t* retroarch_wrap(const uint8_t* core, size_t n, bool compress, size_t* outN) {
	size_t pad = (n + 7) & ~(size_t) 7, pn = 8 + 8 + pad + 8;
	uint8_t* p = calloc(1, pn);
	if (!p) return NULL;
	memcpy(p, "RASTATE", 7), p[7] = 1;
	memcpy(p + 8, "MEM ", 4), put_le32(p + 12, (uint32_t) n), memcpy(p + 16, core, n);
	memcpy(p + 16 + pad, "END ", 4); /* (size 0) */
	*outN = pn;
#ifdef USE_ZLIB
	if (!compress) return p;
	size_t chunks = (pn + RZIP_CHUNK - 1) / RZIP_CHUNK, bound = compressBound(RZIP_CHUNK);
	uint8_t* z = malloc(20 + chunks * (4 + bound));
	if (!z) {
		free(p);
		return NULL;
	}
	memcpy(z, RZIP_MAGIC, 8);
	put_le32(z + 8, RZIP_CHUNK), put_le32(z + 12, (uint32_t) pn), put_le32(z + 16, 0);
	size_t at = 20;
	for (size_t off = 0; off < pn; off += RZIP_CHUNK) {
		unsigned long zn = bound;
		size_t sn = pn - off < RZIP_CHUNK ? pn - off : RZIP_CHUNK;
		if (compress2(z + at + 4, &zn, p + off, sn, 6) != 0) {
			free(p), free(z);
			return NULL;
		}
		put_le32(z + at, (uint32_t) zn);
		at += 4 + zn;
	}
	free(p);
	*outN = at;
	return z;
#else
	(void) compress; /* (no zlib here: uncompressed, which RetroArch reads too) */
	return p;
#endif
}

static uint8_t* state_save_mem(Emu* e, const void* extra, size_t extraN, bool metadata, size_t* outN) {
	*outN = 0;
	struct VFile* vf = VFileMemChunk(NULL, 0);
	if (!vf) return NULL;
	bool ok = mCoreSaveStateNamed(e->core, vf, SAVESTATE_SAVEDATA | SAVESTATE_RTC | (metadata ? SAVESTATE_METADATA : 0));
	if (ok && extra) {
		/* GBA DS's own data, put in with mGBA's (other emulators skip it) */
		struct mStateExtdata ext;
		mStateExtdataInit(&ext);
		mCoreExtractExtdata(e->core, vf, &ext);
		void* copy = malloc(extraN ? extraN : 1);
		if (copy) {
			memcpy(copy, extra, extraN);
			struct mStateExtdataItem item = { .size = (int32_t) extraN, .data = copy, .clean = free };
			mStateExtdataPut(&ext, EXTDATA_GBADS, &item);
			size_t sz = e->core->stateSize(e->core);
			vf->truncate(vf, sz);
			vf->seek(vf, sz, SEEK_SET);
			if (!mStateExtdataSerialize(&ext, vf)) fprintf(stderr, "save state: GBA DS's own data not kept with it\n");
		}
		mStateExtdataDeinit(&ext);
	}
	size_t n = ok ? (size_t) vf->size(vf) : 0;
	uint8_t* core = n ? malloc(n) : NULL;
	ok = core && vf->seek(vf, 0, SEEK_SET) == 0 && vf->read(vf, core, n) == (ssize_t) n;
	vf->close(vf);
	if (!ok) {
		free(core);
		return NULL;
	}
	*outN = n;
	return core;
}

uint8_t* emu_state_save_mem(Emu* e, const void* extra, size_t extraN, size_t* outN) {
	return state_save_mem(e, extra, extraN, true, outN);
}

uint8_t* emu_state_save_mem_no_metadata(Emu* e, const void* extra, size_t extraN, size_t* outN) {
	return state_save_mem(e, extra, extraN, false, outN);
}

/* What mCoreSaveStateNamed puts in (mGBA src/core/serialize.c): the state,
 * a 16-byte header for each extra data tag (and one to end them), the
 * battery save, the clock, when it was made and what made it (at most 256
 * bytes); then GBA DS's own item. (Nothing of the renderer's: mGBA's
 * software renderer keeps none; nor a link cable's: there is none.) */
size_t emu_state_max_size(Emu* e, size_t extraMax) {
	void* sram = NULL;
	size_t save = e->core->savedataClone(e->core, &sram);
	free(sram);
	/* (what it can grow to: a GBA game's save type is found as the game uses
	 * it, Flash 1M the largest; a Game Boy game's clock goes after its RAM) */
	size_t most = gba_of(e) ? GBA_SIZE_FLASH1M : e->platform == mPLATFORM_GB ? ((struct GB*) e->core->board)->sramSize + 0x100 : 0;
	if (save < most) save = most;
	return e->core->stateSize(e->core) + (size_t) EXTDATA_MAX * 16 + save + sizeof(struct mRTCGenericState) + sizeof(uint64_t) + 256 + extraMax;
}

bool emu_state_save_file_as(Emu* e, const char* path, const void* extra, size_t extraN, StateFormat fmt) {
	size_t n;
	uint8_t* core = emu_state_save_mem(e, extra, extraN, &n);
	bool ok = core != NULL;
	uint8_t* out = core;
	size_t outN = n;
	if (ok && fmt != STATE_FORMAT_MGBA) ok = (out = retroarch_wrap(core, n, fmt == STATE_FORMAT_RETROARCH_RZIP, &outN)) != NULL;
	if (ok) ok = write_whole(path, out, outN);
	if (out != core) free(out);
	free(core);
	return ok;
}

bool emu_state_save_file(Emu* e, const char* path) {
	return emu_state_save_file_as(e, path, NULL, 0, STATE_FORMAT_MGBA);
}

static bool state_load_mem(Emu* e, const void* b, size_t n, int flags) {
	bool ok = false;
	struct VFile* vf = VFileFromConstMemory(b, n);
	if (vf) {
		ok = mCoreLoadStateNamed(e->core, vf, flags);
		rtc_pin(e);
		vf->close(vf);
	}
	bg_still_forget(e);
	split_resync(e);
	wide_resync(e);
	return ok;
}

bool emu_state_load_mem(Emu* e, const void* b, size_t n) {
	return state_load_mem(e, b, n, SAVESTATE_RTC);
}

bool emu_state_load_mem_through(Emu* e, const void* b, size_t n) {
	return state_load_mem(e, b, n, SAVESTATE_RTC | SAVESTATE_SAVEDATA);
}

bool emu_state_load_file(Emu* e, const char* path) {
	size_t n;
	StateFileKind kind;
	uint8_t* b = state_file_read(path, &n, &kind);
	if (!b) return false;
	bool ok = (kind == STATE_FILE_MGBA || kind == STATE_FILE_RETROARCH) && emu_state_load_mem(e, b, n);
	free(b);
	return ok;
}

StateFileKind emu_state_file_kind(Emu* e, const char* path, bool* fromGbads) {
	if (fromGbads) *fromGbads = false;
	size_t n;
	StateFileKind kind;
	uint8_t* b = state_file_read(path, &n, &kind);
	if (b && fromGbads && e && (kind == STATE_FILE_MGBA || kind == STATE_FILE_RETROARCH)) {
		struct VFile* vf = VFileFromConstMemory(b, n);
		struct mStateExtdata ext;
		mStateExtdataInit(&ext);
		struct mStateExtdataItem item;
		/* (Get says yes for a tag that isn't there too: its size says) */
		if (vf && mCoreExtractExtdata(e->core, vf, &ext) && mStateExtdataGet(&ext, EXTDATA_GBADS, &item) && item.size > 0 && item.data)
			*fromGbads = true;
		mStateExtdataDeinit(&ext);
		if (vf) vf->close(vf);
	}
	free(b);
	return kind;
}

/* mGBA's own rule (GBADeserialize, src/gba/serialize.c): a different BIOS checksum is
 * only a warning, unless one side is the official BIOS and the saved program counter
 * is inside the BIOS (from 0x20: past the reset vector): then the state is refused.
 * (GBA DS's own states are made with mGBA's built-in BIOS, so those from RetroArch's
 * core with a BIOS file are the ones that meet this.) */
BiosRefusal emu_state_file_bios_refusal(Emu* e, const char* path) {
	size_t n;
	StateFileKind kind;
	uint8_t* b = state_file_read(path, &n, &kind);
	BiosRefusal r = BIOS_REFUSAL_NONE;
	const size_t pcAt = offsetof(struct GBASerializedState, cpu.gprs) + ARM_PC * sizeof(int32_t);
	if (b && (kind == STATE_FILE_MGBA || kind == STATE_FILE_RETROARCH) && n >= pcAt + 4 && e && gba_of(e)) {
		uint32_t saved = le32(b + offsetof(struct GBASerializedState, biosChecksum)), pc = le32(b + pcAt);
		uint32_t mine = gba_of(e)->biosChecksum;
		if (saved != mine && pc < GBA_SIZE_BIOS && pc >= 0x20) {
			if (saved == GBA_BIOS_CHECKSUM) r = BIOS_REFUSAL_STATE_HAS_BIOS;
			else if (mine == GBA_BIOS_CHECKSUM) r = BIOS_REFUSAL_CORE_HAS_BIOS;
		}
	}
	free(b);
	return r;
}

bool emu_state_file_rom_crc(const char* path, uint32_t* crc) {
	size_t n;
	StateFileKind kind;
	uint8_t* h = state_file_read(path, &n, &kind);
	/* GBASerializedState: versionMagic (0x01000000 + version), biosChecksum, romCrc32;
	 * GBSerializedState: versionMagic (0x00400000 + version), romCrc32 */
	bool ok = h && is_mgba_state(h, n);
	if (ok) *crc = le32(h + (is_gb_state(h, n) ? 4 : 8));
	free(h);
	return ok;
}

bool emu_state_file_frames(const char* path, uint32_t* frames) {
	size_t n;
	StateFileKind kind;
	uint8_t* h = state_file_read(path, &n, &kind);
	bool ok = h && is_mgba_state(h, n);
	if (ok) {
		size_t at = is_gb_state(h, n) ? offsetof(struct GBSerializedState, video.frameCounter) : offsetof(struct GBASerializedState, video.frameCounter);
		ok = n >= at + 4;
		if (ok) *frames = le32(h + at);
	}
	free(h);
	return ok;
}

void* emu_state_mem_get_extra(Emu* e, const void* b, size_t bn, size_t* n) {
	*n = 0;
	struct VFile* vf = b ? VFileFromConstMemory(b, bn) : NULL;
	if (!vf) return NULL;
	struct mStateExtdata ext;
	mStateExtdataInit(&ext);
	void* out = NULL;
	struct mStateExtdataItem item;
	if (mCoreExtractExtdata(e->core, vf, &ext) && mStateExtdataGet(&ext, EXTDATA_GBADS, &item) && item.size > 0 && item.data) {
		out = malloc((size_t) item.size);
		if (out) memcpy(out, item.data, (size_t) item.size), *n = (size_t) item.size;
	}
	mStateExtdataDeinit(&ext);
	vf->close(vf);
	return out;
}

void* emu_state_file_get_extra(Emu* e, const char* path, size_t* n) {
	*n = 0;
	size_t bn;
	StateFileKind kind;
	uint8_t* b = state_file_read(path, &bn, &kind);
	void* out = emu_state_mem_get_extra(e, b, bn, n);
	free(b);
	return out;
}

/* (GB-16) A Game Boy game's address is its own 16-bit one; above 0xFFFF it names a bank too
 * (GB_BANK in emu.h: the bank + 1 in bits 16 to 23), the same address in that bank whichever
 * the game has switched in (mGBA's segment). A GBA address is as it is. */
static inline int mem_seg(const Emu* e, uint32_t* a) {
	if (e->platform != mPLATFORM_GB || *a <= 0xFFFF) return -1;
	int seg = (int) ((*a >> 16) & 0xFF) - 1;
	*a &= 0xFFFF;
	return seg;
}
uint8_t emu_read8(Emu* e, uint32_t a) {
	int seg = mem_seg(e, &a);
	return e->core->rawRead8(e->core, a, seg);
}
void emu_write8(Emu* e, uint32_t a, uint8_t v) {
	rom_write_check(e, a);
	int seg = mem_seg(e, &a);
	e->core->rawWrite8(e->core, a, seg, v);
}
void emu_write16(Emu* e, uint32_t a, uint16_t v) {
	rom_write_check(e, a);
	int seg = mem_seg(e, &a);
	e->core->rawWrite16(e->core, a, seg, v);
}
void emu_write32(Emu* e, uint32_t a, uint32_t v) {
	rom_write_check(e, a);
	int seg = mem_seg(e, &a);
	e->core->rawWrite32(e->core, a, seg, v);
}
uint32_t emu_pc(Emu* e) {
	struct GBA* gba = gba_of(e);
	return gba ? (uint32_t) gba->cpu->gprs[ARM_PC] : 0;
}

uint16_t emu_read16(Emu* e, uint32_t a) {
	int seg = mem_seg(e, &a);
	return e->core->rawRead16(e->core, a, seg);
}
uint32_t emu_read32(Emu* e, uint32_t a) {
	int seg = mem_seg(e, &a);
	return e->core->rawRead32(e->core, a, seg);
}

static bool has_ext(const char* name, const char* const* exts) {
	const char* dot = strrchr(name, '.');
	if (!dot) return false;
	for (int i = 0; exts[i]; ++i) {
		if (!strcasecmp(dot, exts[i])) return true;
	}
	return false;
}

bool emu_is_archive_name(const char* name) {
	static const char* const exts[] = { ".zip", ".7z", NULL };
	return has_ext(name, exts);
}

bool emu_is_rom_name(const char* name) {
	static const char* const exts[] = { ".gba", ".gb", ".gbc", ".sgb", ".dmg", ".cgb", ".zip", ".7z", NULL };
	return has_ext(name, exts);
}

/* A ROM inside an archive: a GBA one, or a Game Boy / Game Boy Color one (issue #77) */
static bool any_rom(struct VFile* vf) {
	return GBAIsROM(vf) || GBIsROM(vf);
}

/* The first ROM in an archive (NULL: none), looking only into files whose name could be one's. Asking
 * any_rom about a file that isn't a ROM unpacks all of it, and in a .7z each file asked about unpacks
 * the whole block it's in again: one arcade set or disc image among the ROM folders held the game
 * list's scan for minutes to hours (issue #171). A ROM's own endings, and up to ARCHIVE_OTHERS files
 * with a general one or none. (Files too large to be a ROM aren't opened: mGBA's
 * archive-size-limit.patch.) */
#define ARCHIVE_OTHERS 8
static struct VFile* archive_rom(struct VDir* dir) {
	static const char* const roms[] = { ".gba", ".gb", ".gbc", ".sgb", ".dmg", ".cgb", ".agb", NULL };
	static const char* const general[] = { ".bin", ".rom", NULL };
	int others = 0;
	dir->rewind(dir);
	for (struct VDirEntry* de; (de = dir->listNext(dir));) {
		const char* name = de->name(de);
		if (!name || de->type(de) == VFS_DIRECTORY) continue;
		if (!has_ext(name, roms)) {
			const char* slash = strrchr(name, '/');
			bool bare = !strchr(slash ? slash + 1 : name, '.');
			if ((!bare && !has_ext(name, general)) || others++ >= ARCHIVE_OTHERS) continue;
		}
		struct VFile* vf = dir->openFile(dir, name, O_RDONLY);
		if (!vf) continue;
		if (any_rom(vf)) return vf;
		vf->close(vf);
	}
	return NULL;
}

bool emu_rom_header(const char* path, uint8_t* out, size_t n) {
	if (n > EMU_HEADER_MAX) n = EMU_HEADER_MAX;
	struct VDir* archive = emu_is_archive_name(path) ? VDirOpenArchive(path) : NULL;
	struct VFile* vf = archive ? archive_rom(archive) : VFileOpen(path, O_RDONLY);
	bool ok = false;
	if (vf) {
		ok = vf->seek(vf, 0, SEEK_SET) == 0 && vf->read(vf, out, n) == (ssize_t) n;
		vf->close(vf);
	}
	if (archive) archive->close(archive);
	return ok;
}

bool emu_gb_sgb_header(const Emu* e) {
	return e && e->gbSgbHeader;
}
bool emu_gb_border(const Emu* e) {
	return e && e->gbBorder;
}
const uint32_t* emu_gb_border_px(const Emu* e) {
	return e ? e->sgbFb : NULL;
}
bool emu_gb_sgb(const Emu* e) {
	return e && e->gbSgb;
}
int emu_gb_kind(const Emu* e) {
	return e ? e->gbKind : 0;
}

bool emu_is_gb(const Emu* e) {
	return e && e->core && e->platform == mPLATFORM_GB;
}

/* Game Boy / Game Boy Color header (0x100..): the Nintendo logo's first bytes at 0x104 */
static bool header_is_gb(const uint8_t* h, size_t n) {
	if (n >= 0xB3 && h[0xB2] == 0x96) return false; /* (a GBA header's fixed byte) */
	return n >= 0x108 && h[0x104] == 0xCE && h[0x105] == 0xED && h[0x106] == 0x66 && h[0x107] == 0x66;
}

bool emu_rom_code(const uint8_t* h, size_t n, char code[5]) {
	if (!header_is_gb(h, n) || n < 0x150) {
		if (n < 0xB0) return false;
		memcpy(code, h + 0xAC, 4); /* the GBA's game code */
		code[4] = 0;
		return true;
	}
	/* A Game Boy game has no 4-letter code the GBA way (many have none), so it gets one of its own:
	 * "g" (plain Game Boy) or "c" (works on the Game Boy Color), then 3 base-36 digits of a hash of
	 * the header from the title to the checksums (its id, tools/gb_code.py). Lower case, so it never
	 * equals a GBA game's code (those are capitals and digits). (GB-15) A Game Boy game with a profile
	 * claims its code with its id (profile_gb_claim): another header that comes to the same code is
	 * hashed again until its code is no profile's, so it never picks up another game's profile. */
	uint32_t id = 2166136261u;
	for (size_t i = 0x134; i < 0x150; ++i) id = (id ^ h[i]) * 16777619u;
	static const char d[] = "0123456789abcdefghijklmnopqrstuvwxyz";
	uint32_t x = id;
	for (int round = 0; round < 16; ++round) {
		uint32_t v = x % 46656u;
		code[0] = h[0x143] & 0x80 ? 'c' : 'g';
		code[1] = d[v / 1296], code[2] = d[v / 36 % 36], code[3] = d[v % 36], code[4] = 0;
		if (profile_gb_claim(code, id) >= 0) break; /* (free, or this game's own) */
		x = (x ^ (uint32_t) round ^ 0x9E3779B9u) * 16777619u; /* (claimed by another game: hashed again) */
	}
	return true;
}

bool emu_rom_file_code(const char* path, char code[5]) {
	uint8_t h[EMU_HEADER_MAX];
	if (!emu_rom_header(path, h, sizeof(h)) || !emu_rom_code(h, sizeof(h), code)) return false;
	if (memcmp(code, "\0\0\0\0", 4)) return true;
	struct VDir* archive = emu_is_archive_name(path) ? VDirOpenArchive(path) : NULL;
	struct VFile* vf = archive ? archive_rom(archive) : VFileOpen(path, O_RDONLY);
	if (vf) {
		/* (only a file the size of a known one is read whole) */
		ssize_t n = vf->size(vf);
		uint8_t* rom = n > 0 && profile_codeless_size(n) ? malloc((size_t) n) : NULL;
		if (rom && vf->seek(vf, 0, SEEK_SET) == 0 && vf->read(vf, rom, (size_t) n) == n) {
			const char* c = profile_codeless(doCrc32(rom, (size_t) n));
			if (c) memcpy(code, c, 5);
		}
		free(rom);
		vf->close(vf);
	}
	if (archive) archive->close(archive);
	return true;
}

void emu_rom_title(const uint8_t* h, size_t n, char title[17]) {
	title[0] = 0;
	size_t at = 0xA0, len = 12;
	if (header_is_gb(h, n) && n >= 0x150) at = 0x134, len = h[0x143] & 0x80 ? 11 : 15;
	if (n < at + len) return;
	memcpy(title, h + at, len);
	title[len] = 0;
	for (size_t i = 0; i < len; ++i) {
		if (title[i] && !isprint((unsigned char) title[i])) title[i] = '_';
	}
}

uint8_t* emu_rom_read_all(const char* path, size_t* size) {
	struct VDir* archive = emu_is_archive_name(path) ? VDirOpenArchive(path) : NULL;
	struct VFile* vf = archive ? archive_rom(archive) : VFileOpen(path, O_RDONLY);
	uint8_t* buf = NULL;
	if (vf) {
		ssize_t n = vf->size(vf);
		if (n > 0 && n <= 64 * 1024 * 1024 && (buf = malloc((size_t) n))) {
			if (vf->seek(vf, 0, SEEK_SET) != 0 || vf->read(vf, buf, (size_t) n) != n) {
				free(buf);
				buf = NULL;
			} else {
				*size = (size_t) n;
			}
		}
		vf->close(vf);
	}
	if (archive) archive->close(archive);
	return buf;
}

bool emu_save_memory(Emu* e, void* buf, size_t size) {
	struct VFile* vf = buf && size ? VFileFromMemory(buf, size) : NULL;
	if (!vf) return false;
	if (!e->core->loadSave(e->core, vf)) {
		vf->close(vf);
		return false;
	}
	return true;
}

size_t emu_save_memory_size(Emu* e) {
	struct GBA* gba = gba_of(e);
	if (gba) return gba->memory.savedata.type == GBA_SAVEDATA_AUTODETECT ? GBA_SIZE_FLASH1M : GBASavedataSize(&gba->memory.savedata);
	if (e->core && e->platform == mPLATFORM_GB) return ((struct GB*) e->core->board)->sramSize;
	return 0;
}

size_t emu_save_clock_size(Emu* e) {
	return e->core && e->platform == mPLATFORM_GB && ((struct GB*) e->core->board)->memory.mbcType == GB_MBC3_RTC ? sizeof(struct GBMBCRTCSaveBuffer) : 0;
}

bool emu_has_clock(Emu* e) {
	struct GBA* gba = gba_of(e);
	if (gba) return (gba->memory.hw.devices & HW_RTC) != 0;
	return emu_save_clock_size(e) != 0;
}

uint32_t emu_ram_crc(Emu* e) {
	/* (mGBA's numbers for the blocks: a GBA game's two work RAMs, a Game Boy game's one) */
	const int gba[2] = { 2, 3 }, gb[1] = { 0xC };
	const bool isGba = gba_of(e) != NULL;
	uint32_t crc = 0;
	for (int i = 0; i < (isGba ? 2 : 1); ++i) {
		size_t n = 0;
		uint8_t* p = emu_memory(e, isGba ? gba[i] : gb[i], &n);
		if (p) crc = crc * 31 + doCrc32(p, n);
	}
	return crc;
}

uint8_t* emu_memory(Emu* e, int region, size_t* size) {
	size_t n = 0;
	uint8_t* p = e->core ? e->core->getMemoryBlock(e->core, (size_t) region, &n) : NULL;
	*size = p ? n : 0;
	return p;
}

size_t emu_audio_read(Emu* e, int16_t* out, size_t maxFrames) {
	struct mAudioBuffer* ab = e->core->getAudioBuffer(e->core);
	if (!ab) {
		return 0;
	}
	return mAudioBufferRead(ab, out, maxFrames);
}

unsigned emu_audio_rate(Emu* e) {
	return e->core->audioSampleRate(e->core);
}

/* ------------------------------------------------------------ sprite hiding */

/* Rules per renderer: the game core hides the Metroid HUD mini-map, the map
 * capture core (another thread) hides prompts drawn over the map. */
typedef struct {
	struct GBAVideoRenderer* renderer;
	void (*orig)(struct GBAVideoRenderer* renderer, int y);
	SpriteRule rules[12];
	int n;
	bool keepOnly; /* hide every sprite that matches none of the rules instead */
	uint16_t exact[128][3]; /* and sprites exactly like these (emu_hide_exact) */
	int nExact;
	bool exactKeep; /* the exact ones are kept instead (emu_hud_keep_exact) */
	bool grouped; /* a matching sprite is hidden only as part of a group
	               * (emu_hide_grouped) */
	int nRetile; /* the HUD's sprites drawn with other tiles (emu_hud_retile) */
	int8_t retileIdx[8];
	uint16_t retileTile[8];
} HideSlot;
static HideSlot hideSlots[8];
static pthread_mutex_t hideLock = PTHREAD_MUTEX_INITIALIZER;

static HideSlot* slot_for(struct GBAVideoRenderer* r) {
	for (int i = 0; i < 8; ++i) {
		if (hideSlots[i].renderer == r) return &hideSlots[i];
	}
	return NULL;
}

static bool hidden(const HideSlot* s, const struct GBAObj* obj) {
	int x = (int) ((uint32_t) GBAObjAttributesBGetX(obj->b) << 23) >> 23;
	int y = GBAObjAttributesAGetY(obj->a);
	if (y >= 160) y -= 256;
	int tile = GBAObjAttributesCGetTile(obj->c);
	int prio = GBAObjAttributesCGetPriority(obj->c);
	int pal = GBAObjAttributesCGetPalette(obj->c);
	for (int i = 0; i < s->nExact; ++i) {
		if (s->exact[i][0] == obj->a && s->exact[i][1] == obj->b && s->exact[i][2] == obj->c) return !s->exactKeep;
	}
	for (int i = 0; i < s->n; ++i) {
		const SpriteRule* r = &s->rules[i];
		if (x >= r->x0 && x <= r->x1 && y >= r->y0 && y <= r->y1 && tile >= r->tileMin && tile <= r->tileMax &&
		    (r->prio < 0 || prio == r->prio) && (!r->palMask || (r->palMask >> pal & 1)) &&
		    (!r->tagged || (!GBAObjAttributesAIsTransformed(obj->a) && (obj->b & r->tagged))) &&
		    (!r->shapes || (r->shapes >> (GBAObjAttributesAGetShape(obj->a) * 4 + GBAObjAttributesBGetSize(obj->b)) & 1)) &&
		    (!r->modes || (r->modes >> GBAObjAttributesAGetMode(obj->a) & 1)) &&
		    (!r->plain || !GBAObjAttributesAIsTransformed(obj->a))) {
			return !s->keepOnly;
		}
	}
	return s->keepOnly;
}

/* emu_hide_grouped: of the sprites that match the rules, only those that are
 * part of the run of matching sprites at the start of the sprite table, or
 * whose run of sprites in one palette (one after another in the table)
 * matches the rules throughout, are hidden. Sprites wholly off the screen's
 * sides are passed over (they draw nothing). Lady Sia: the game puts its
 * HUD first (level 2 puts Sia among it, in her own palette), and a level's
 * thing is several sprites in one palette, some of which pass a HUD
 * piece's place with its shape (the first village's well). */
static bool groupHide[128];
static void hide_grouped(const HideSlot* s, const struct GBAVideoRendererSprite* sp, int n) {
	bool match[128], shown[128];
	if (n > 128) n = 128;
	for (int i = 0; i < n; ++i) {
		const struct GBAObj* o = &sp[i].obj;
		int x = (int) ((uint32_t) GBAObjAttributesBGetX(o->b) << 23) >> 23;
		int w = GBAVideoObjSizes[GBAObjAttributesAGetShape(o->a) * 4 + GBAObjAttributesBGetSize(o->b)][0];
		if (GBAObjAttributesAIsTransformed(o->a)) w <<= GBAObjAttributesAGetDoubleSize(o->a);
		shown[i] = x < GBA_W && x + w > 0;
		match[i] = hidden(s, o);
		groupHide[i] = false;
	}
	/* the run at the start */
	for (int i = 0; i < n; ++i) {
		if (!shown[i]) continue;
		if (!match[i]) break;
		groupHide[i] = true;
	}
	/* runs in one palette */
	for (int i = 0; i < n;) {
		if (!shown[i]) {
			++i;
			continue;
		}
		int pal = GBAObjAttributesCGetPalette(sp[i].obj.c), j = i, end = i;
		bool all = true;
		for (; j < n; ++j) {
			if (!shown[j]) continue;
			if (GBAObjAttributesCGetPalette(sp[j].obj.c) != pal) break;
			all = all && match[j];
			end = j;
		}
		for (int k = i; k <= end; ++k) {
			if (shown[k] && all) groupHide[k] = true;
		}
		i = j;
	}
}

/* emu_hud_place: the HUD renderer's sprites, by their number in the sprite
 * table: 0 as the game has them, 1 at placeAB's place (its attributes 0 and
 * 1: place, shape and size; the picture and palette the game's), 2 left out.
 * Only that renderer's copy of the table: the game and its own picture keep
 * theirs. */
static const struct GBAVideoRenderer* placeRenderer;
static uint8_t placeHow[128];
static uint16_t placeAB[128][2];

/* emu_hud_slide: while the anchor sprite (its rule's box) is left of x, the HUD renderer draws the group's sprites
 * that much further right, so a map the game slides in from off the screen's left edge is drawn whole */
static struct {
	bool on, found;
	const struct GBAVideoRenderer* renderer; /* the HUD's */
	SpriteRule anchor, group;
	int x, dx, w;
} slide;
static bool obj_in_rule(const SpriteRule* r, const struct GBAObj* obj) {
	int x = (int) ((uint32_t) GBAObjAttributesBGetX(obj->b) << 23) >> 23, y = GBAObjAttributesAGetY(obj->a);
	if (y >= 160) y -= 256;
	int tile = GBAObjAttributesCGetTile(obj->c), prio = GBAObjAttributesCGetPriority(obj->c),
	    pal = GBAObjAttributesCGetPalette(obj->c);
	return x >= r->x0 && x <= r->x1 && y >= r->y0 && y <= r->y1 && tile >= r->tileMin && tile <= r->tileMax &&
	       (r->prio < 0 || prio == r->prio) && (!r->palMask || (r->palMask >> pal & 1)) &&
	       (!r->shapes || (r->shapes >> (GBAObjAttributesAGetShape(obj->a) * 4 + GBAObjAttributesBGetSize(obj->b)) & 1)) &&
	       (!r->modes || (r->modes >> GBAObjAttributesAGetMode(obj->a) & 1)) &&
	       (!r->plain || !GBAObjAttributesAIsTransformed(obj->a));
}
static void slide_table(const struct GBAObj* table, struct GBAObj* out) {
	slide.found = false, slide.dx = 0;
	for (int i = 0; i < 128 && !slide.found; ++i) {
		if (GBAObjAttributesAIsDisable(table[i].a) && !GBAObjAttributesAIsTransformed(table[i].a)) continue;
		if (!obj_in_rule(&slide.anchor, &table[i])) continue;
		int x = (int) ((uint32_t) GBAObjAttributesBGetX(table[i].b) << 23) >> 23;
		slide.found = true, slide.dx = x < slide.x ? slide.x - x : 0;
		slide.w = GBAVideoObjSizes[GBAObjAttributesAGetShape(table[i].a) * 4 + GBAObjAttributesBGetSize(table[i].b)][0];
	}
	for (int i = 0; i < 128 && slide.dx; ++i) {
		if (!obj_in_rule(&slide.group, &table[i])) continue;
		int x = (int) ((uint32_t) GBAObjAttributesBGetX(out[i].b) << 23) >> 23;
		out[i].b = (uint16_t) ((out[i].b & ~0x1FF) | ((x + slide.dx) & 0x1FF));
	}
}

/* emu_hud_shift */
static HudShiftFn shiftFn;
static const struct GBAVideoRenderer* shiftRenderer; /* the HUD's */

/* Runs before the software renderer's own scanline code: when the sprite table
 * has changed, build the renderer's sprite list the way it would, minus the
 * hidden sprites, and mark it clean so the renderer uses ours. */
static void filtered_draw_scanline(struct GBAVideoRenderer* renderer, int y) {
	struct GBAVideoSoftwareRenderer* sw = (struct GBAVideoSoftwareRenderer*) renderer;
	HideSlot* s = slot_for(renderer);
	if (!s) return;
	if ((s->n || s->keepOnly || s->nExact || s->nRetile || (slide.on && renderer == slide.renderer) || (shiftFn && renderer == shiftRenderer)) && sw->oamDirty) {
		struct GBAObj* table = sw->d.oam->obj;
		static struct GBAObj placed[128];
		if (renderer == placeRenderer) {
			memcpy(placed, table, sizeof(placed));
			for (int i = 0; i < 128; ++i) {
				if (placeHow[i] == 1) placed[i].a = placeAB[i][0], placed[i].b = placeAB[i][1];
				else if (placeHow[i] == 2) placed[i].a = (uint16_t) ((placed[i].a & ~0x0300) | 0x0200);
			}
			table = placed;
		}
		if (slide.on && renderer == slide.renderer) {
			if (table != placed) memcpy(placed, table, sizeof(placed));
			slide_table(sw->d.oam->obj, placed);
			table = placed;
		}
		const bool shifted = shiftFn && renderer == shiftRenderer;
		if (shifted) {
			/* (the hidden ones out first, by the game's own places) */
			static struct GBAObj from[128];
			memcpy(from, table, sizeof(from));
			for (int i = 0; i < 128; ++i) {
				if (hidden(s, &from[i])) from[i].a = (uint16_t) ((from[i].a & ~0x0300) | 0x0200);
			}
			memcpy(placed, from, sizeof(placed));
			shiftFn((const uint16_t (*)[4]) from, (uint16_t (*)[4]) placed);
			table = placed;
		}
		int n = GBAVideoRendererCleanOAM(table, sw->sprites, sw->objOffsetY);
		int kept = 0;
		if (shifted) kept = n;
		else if (s->grouped && !s->keepOnly) {
			hide_grouped(s, sw->sprites, n);
			for (int i = 0; i < n; ++i) {
				if (!groupHide[i]) sw->sprites[kept++] = sw->sprites[i];
			}
		} else {
			for (int i = 0; i < n; ++i) {
				if (!hidden(s, &sw->sprites[i].obj)) sw->sprites[kept++] = sw->sprites[i];
			}
		}
		/* emu_hud_retile: this renderer's copy of the sprite list only (OAM itself is the game's) */
		for (int i = 0; i < kept && s->nRetile; ++i) {
			for (int k = 0; k < s->nRetile; ++k) {
				if (sw->sprites[i].index == s->retileIdx[k]) sw->sprites[i].obj.c = (sw->sprites[i].obj.c & ~0x3FF) | s->retileTile[k];
			}
		}
		sw->oamMax = kept;
		sw->oamDirty = false;
	}
	s->orig(renderer, y);
}

/* (a list changed: its lines drawn again too. The renderer keeps a line until
 * something it reads is written, so a paused game's screen kept the old list) */
static bool splitRedraw; /* emu_hud_redraw */

static void sw_redraw(struct GBAVideoRenderer* r) {
	struct GBAVideoSoftwareRenderer* sw = (struct GBAVideoSoftwareRenderer*) r;
	sw->oamDirty = true;
	memset(sw->scanlineDirty, 0xFF, sizeof(sw->scanlineDirty));
}

void emu_hide_exact(Emu* e, const uint16_t (*attrs)[3], int n) {
	struct GBA* gba = gba_of(e);
	struct GBAVideoRenderer* r = gba ? gba->video.renderer : NULL;
	if (!r) return;
	pthread_mutex_lock(&hideLock);
	HideSlot* s = slot_for(r);
	if (!s && (s = slot_for(NULL))) {
		s->n = 0, s->keepOnly = false;
		s->orig = r->drawScanline;
		s->renderer = r;
		r->drawScanline = filtered_draw_scanline;
	}
	bool changed = false;
	if (s) {
		int m = n > 128 ? 128 : n;
		changed = m != s->nExact || s->exactKeep || (m && memcmp(s->exact, attrs, sizeof(*attrs) * m));
		s->nExact = m;
		s->exactKeep = false;
		if (s->nExact) memcpy(s->exact, attrs, sizeof(*attrs) * s->nExact);
	}
	pthread_mutex_unlock(&hideLock);
	if (changed) sw_redraw(r);
	else ((struct GBAVideoSoftwareRenderer*) r)->oamDirty = true;
}

void emu_hide_sprites(Emu* e, const SpriteRule* rules, int n) {
	struct GBA* gba = gba_of(e);
	struct GBAVideoRenderer* r = gba ? gba->video.renderer : NULL;
	if (!r) return;
	pthread_mutex_lock(&hideLock);
	HideSlot* s = slot_for(r);
	if (!s) s = slot_for(NULL);
	bool changed = false;
	if (s) {
		int m = n > 12 ? 12 : n;
		changed = m != s->n || s->renderer != r || (m && memcmp(s->rules, rules, sizeof(*rules) * m));
		s->n = m;
		if (s->n) memcpy(s->rules, rules, sizeof(*rules) * s->n);
		if (s->renderer != r) {
			s->orig = r->drawScanline;
			s->renderer = r;
			r->drawScanline = filtered_draw_scanline;
		}
	}
	pthread_mutex_unlock(&hideLock);
	/* the rules changed: every line drawn again, as emu_hide_exact does. The
	 * renderer keeps a line nothing has written to since it drew it, so on a
	 * screen that stands still (Duel Masters: Shadow of the Code's Card
	 * Details) the sprites stayed until the game wrote something */
	if (changed) sw_redraw(r);
	else ((struct GBAVideoSoftwareRenderer*) r)->oamDirty = true;
}

/* The sprites the rules match are hidden only in groups (hide_grouped).
 * Kept until the game closes. */
void emu_hide_grouped(Emu* e, bool on) {
	struct GBA* gba = gba_of(e);
	struct GBAVideoRenderer* r = gba ? gba->video.renderer : NULL;
	if (!r) return;
	pthread_mutex_lock(&hideLock);
	HideSlot* s = slot_for(r);
	if (s) s->grouped = on;
	pthread_mutex_unlock(&hideLock);
	((struct GBAVideoSoftwareRenderer*) r)->oamDirty = true;
}

/* The opposite of emu_hide_sprites: only the sprites that match one of the
 * rules are drawn (Lady Sia's pause screen, captured without what the
 * level left in the sprite table). */
void emu_keep_sprites(Emu* e, const SpriteRule* rules, int n) {
	emu_hide_sprites(e, rules, n);
	struct GBA* gba = gba_of(e);
	struct GBAVideoRenderer* r = gba ? gba->video.renderer : NULL;
	if (!r) return;
	pthread_mutex_lock(&hideLock);
	HideSlot* s = slot_for(r);
	if (s) s->keepOnly = n > 0;
	pthread_mutex_unlock(&hideLock);
	((struct GBAVideoSoftwareRenderer*) r)->oamDirty = true;
}

void emu_layers(Emu* e, unsigned mask) {
	for (int i = 0; i < 5; ++i) e->core->enableVideoLayer(e->core, i, (mask >> i) & 1);
}

/* The game's windows (WIN0, WIN1, the sprite window) drawn or not: off, every layer shows everywhere (Super Robot
 * Taisen J's bar, SRTJ-10: its rows only BG0, through WIN0) */
void emu_windows(Emu* e, bool on) {
	for (int i = GBA_LAYER_WIN0; i <= GBA_LAYER_OBJWIN; ++i) e->core->enableVideoLayer(e->core, i, on);
}

static void hide_release(Emu* e) {
	struct GBA* gba = gba_of(e);
	if (!gba) return;
	pthread_mutex_lock(&hideLock);
	HideSlot* s = slot_for(gba->video.renderer);
	if (s) memset(s, 0, sizeof(*s));
	pthread_mutex_unlock(&hideLock);
}

/* ---------------------------------------------------------------- HUD split
 *
 * A second software renderer that gets every register, palette and sprite
 * write the game's own renderer gets, and draws only the HUD (some BG
 * layers and sprites of one priority) into its own buffer, on black. While
 * it's on, the game's renderer leaves those out. Each renderer keeps its
 * own per-line state (affine counters, sprite lists), so the track's
 * per-line effects are unaffected. */
/* The 'no HUD pixel' colour: nearly black (red 1, blue 1 of 31), which
 * games don't use, so a HUD layer blended with it (a half-transparent
 * panel, a banner fading in) comes out as if over black, and one blended
 * away entirely (alpha 0) comes out as this colour, nothing. */
#define HUD_CLEAR_555 0x0401

enum { STILL_NONE, STILL_BLOCK, STILL_FLAT }; /* emu_hud_bg's still picture */

typedef struct {
	struct GBAVideoSoftwareRenderer hud;
	struct GBAVideoRenderer* main;
	bool installed, active;
	unsigned bgMask;
	SpriteRule objs[12];
	int nObjs;
	int nKeep; /* sprites the HUD also draws by their exact attributes (emu_hud_keep_exact) */
	/* one frame of other layers instead (emu_hud_grab) */
	uint32_t* grabBuf;
	unsigned grabMask;
	uint16_t grabCnt; /* instead of grabMask: the BG with this BGxCNT then */
	bool grabSky; /* emu_hud_grab_sky: that grab keeps the game's palette 0 */
	bool grabWhole; /* emu_hud_grab_whole: that grab draws every line */
	bool grabPlain; /* emu_hud_grab_plain: and without the game's blending */
	/* the HUD's layers by priority, taken as each frame starts (0: bgMask) */
	int prioBelow;
	unsigned keepBgs; /* never in the HUD (emu_hud_keep_bgs) */
	/* emu_hud_mem_layers: memory checked as each frame starts drawing */
	unsigned baseMask, memLayers;
	uint32_t memAddr[2], memMask[2], memVal[2];
	int memSize[2], memN;
	int memLine; /* the last line it's checked at */
	bool memAny; /* any one of them holds, instead of every one */
	int memGamePal; /* palette + 1: their lines with a tile of it stay on the game (0: none) */
	unsigned memLineOff; /* memLayers left out of the HUD on this line, for that */
	/* emu_hud_band: lines where a BG has one of these BGxCNT values */
	unsigned lineHud, lineGame; /* this line's HUD layers / layers left out of the game */
	int bandY0, bandY1;         /* this frame's band lines so far (y1 < y0: none) */
	struct GBA* gba;
	uint16_t vofs0[4]; /* the BGs' VOFS as the game's last frame drew its first line */
	uint16_t map0[4]; /* and the tile map entry each text BG showed at its top left then */
	bool vofs0Have;
	bool grabbing, grabbed;
	/* emu_hud_wipe: the game screen's pixels no layer reaches, or darkened or brightened all the way, by its windows,
	 * as last drawn (a bit each), how many on each line, and the colour one of them shows */
	uint8_t wipe[GBA_H][GBA_W / 8];
	uint8_t wipeN[GBA_H];
	uint32_t wipeColour;
	int wipeSprites; /* of them, those with only sprites left on them; */
	bool wipeShape; /* and that they've been a part of the screen since there were any */
	bool wipeOn, wipeSet; /* emu_hud_no_windows: asked for, and as the HUD's renderer has it */
	bool gameBackOn; /* emu_hud_game_backdrop */
	uint32_t* hudBuf;
	/* emu_hud_key: a renderer drawing layer keyBg alone on the key's rows, its palette entries keyLo..keyHi in their
	 * colours and every other BG entry the 'nothing here' colour (keyBuf); and, keyToHud, another drawing the game's
	 * other layers on those rows, and its sprites where none are the HUD's (underBuf): what's behind a pixel taken off the game */
	struct GBAVideoSoftwareRenderer key, under;
	bool keyOn, keyToHud;
	int keyBg, keyLo, keyHi, keyX0, keyY0, keyX1, keyY1;
	uint32_t *keyBuf, *underBuf;
	/* emu_hud_bg: a third renderer with nothing taken off the game, drawing one BG layer alone from its own copy of VRAM */
	struct GBAVideoSoftwareRenderer bg;
	bool bgOn, bgAny; /* bgAny: it has drawn a frame since it was turned on */
	/* what it drew last frame: the held choice's key (0: none held), its layer, the mode and the layer's BGxCNT;
	 * bgSkip: this frame's is the same picture, so it keeps it rather than drawing it again */
	uint32_t bgDrawn[4];
	bool bgSkip;
	unsigned bgCand; /* the layers the scenery may be on */
	uint16_t* bgVram; /* the bg renderer's VRAM: its tile map one block repeated */
	int stillState, stillBg, stillW, stillH; /* the held choice (STILL_*), its layer, its block's size in tiles */
	int stillGone; /* frames none of its tiles has been on the layer's screen */
	bool stillHold; /* emu_hud_bg_still_hold */
	bool stillLoaded; /* a state was loaded since the last frame (bg_still_forget) */
	uint16_t stillBlk[256]; /* its tile entries, row by row */
	StillPick stillPick; /* emu_hud_bg_still_pick (blk NULL: none) */
	uint16_t* stillVram; /* the VRAM, BG palette and backdrop the held picture is drawn from (still_take) */
	uint16_t stillPal[256];
	uint32_t stillBack;
	uint32_t stillKey; /* the choice they were taken for (0: none) */
	uint16_t (*writeVideoRegister)(struct GBAVideoRenderer*, uint32_t, uint16_t);
	void (*writeVRAM)(struct GBAVideoRenderer*, uint32_t);
	void (*writePalette)(struct GBAVideoRenderer*, uint32_t, uint16_t);
	void (*writeOAM)(struct GBAVideoRenderer*, uint32_t);
	void (*drawScanline)(struct GBAVideoRenderer*, int);
	void (*finishFrame)(struct GBAVideoRenderer*);
	void (*reset)(struct GBAVideoRenderer*);
} Split;
static Split split;
/* emu_hud_game_reg (kept across installs) */
static uint32_t gameRegAddr;
static uint16_t gameRegBits;
/* emu_hud_band (kept across installs) */
static bool bandOn, bandCopy, bandWatch;
static int lastBandY0, lastBandY1 = -1;
static uint16_t bandNormal[4]; /* each BG's BGxCNT on the lines outside the band (0: not seen yet) */

static void filtered_draw_scanline(struct GBAVideoRenderer* renderer, int y);

/* The HUD renderer's backdrop must stay exactly the 'nothing here' colour:
 * no brightening or darkening of it (BLDCNT's backdrop first target; Super
 * Mario Advance 2 darkens the bottom rows a little more each line). */
static uint16_t hud_reg(uint32_t a, uint16_t v) {
	if (split.wipeSet) {
		/* (emu_hud_no_windows: the wipe is laid on the finished picture; its darkening isn't the HUD's own) */
		if (a == 0x00) return v & ~0xE000;
		if (a == 0x50 && ((v >> 6) & 3) >= 2 && (split.gba->memory.io[0] & 0xE000)) return v & ~0x00E0;
	}
	if (a == 0x4C) return 0; /* (no mosaic: a blocky fade is the game screen's; the HUD's pieces stay whole, GEN-30) */
	return a == 0x50 ? v & ~0x0020 : v;
}
/* emu_hud_wipe: line y as the game's renderer has just drawn it. A pixel is wiped where its window leaves out every layer
 * that's on, or fades every one of them all the way to black or white */
static void wipe_line(const struct GBAVideoSoftwareRenderer* g, int y) {
	/* (the HUD's own layers aren't drawn here: an iris that leaves them out of it closes on all there is: Super Mario
	 * Advance 4's world map, whose status bar stays while the map goes) */
	const unsigned on = (g->dispcnt >> 8) & 0x1F & ~split.bgMask;
	unsigned faded = 0; /* the layers BLDCNT fades all the way */
	if (g->blendEffect >= BLEND_BRIGHTEN && g->bldy >= 16) {
		for (int i = 0; i < 4; ++i) faded |= (unsigned) (g->bg[i].target1 != 0) << i;
		faded |= (unsigned) g->target1Obj << 4;
		if (!g->target1Bd) faded = 0;
	}
	/* (only sprites left, over a backdrop that's black there: a shape in black with the hero still in it, Super Mario
	 * Advance 2's keyhole) */
	const bool dark = g->blendEffect == BLEND_DARKEN && g->bldy >= 16 && g->target1Bd;
#define SPRITES(c) (dark && ((c) & 0x20) && ((c) & on) == 0x10)
#define WIPED(c) (!((c) & on) || (((c) & 0x20) && ((c) & on & ~faded) == 0))
	memset(split.wipe[y], 0, sizeof(split.wipe[y]));
	split.wipeN[y] = 0;
	if (!y) split.wipeSprites = 0;
	if (!(g->dispcnt & 0xE000) || (g->dispcnt & 0x80) || !on) return;
	const bool objwin = (g->dispcnt & 0x8000) != 0;
	const bool ow = objwin && WIPED(g->objwin.packed);
	int x = 0, n = 0;
	for (int w = 0; w < g->nWindows; ++w) {
		const int end = g->windows[w].endX > GBA_W ? GBA_W : g->windows[w].endX;
		const bool here = WIPED(g->windows[w].control.packed);
		if (SPRITES(g->windows[w].control.packed)) {
			for (; x < end; ++x) {
				if (objwin && (g->row[x] & FLAG_OBJWIN)) continue;
				split.wipe[y][x >> 3] |= (uint8_t) (1u << (x & 7));
				++n, ++split.wipeSprites;
			}
			split.wipeColour = 0;
			continue;
		}
		if (!here && !ow) {
			x = end;
			continue;
		}
		for (; x < end; ++x) {
			if (!(objwin && (g->row[x] & FLAG_OBJWIN) ? ow : here)) continue;
			/* (faded, but for a sprite the fade leaves out: a title card's) */
			if (faded && (g->row[x] & 0xF8F8F8) != 0 && (g->row[x] & 0xF8F8F8) != 0xF8F8F8) continue;
			split.wipe[y][x >> 3] |= (uint8_t) (1u << (x & 7));
			split.wipeColour = g->row[x];
			++n;
		}
	}
#undef WIPED
#undef SPRITES
	split.wipeN[y] = (uint8_t) n;
}

/* emu_hud_bg's renderer: the scenery laid still has no scroll, and none of
 * the game's windows (an iris), blends, mosaic or layers switched off */
static uint16_t bg_reg(uint32_t a, uint16_t v) {
	if (a == 0x00) return (v & 7) | 0x0F00;
	return (a >= 0x10 && a < 0x20) || a == 0x4C || a == 0x50 ? 0 : v;
}
/* emu_hud_key's renderer: no blending (its pixels are compared with the 'nothing here' colour) */
static uint16_t key_reg(uint32_t a, uint16_t v) {
	return a == 0x50 ? 0 : v;
}
/* its palette: the key's entries only (the backdrop and every other BG entry 'nothing here') */
static uint16_t key_pal(uint32_t a, uint16_t v) {
	int i = (int) (a >> 1);
	return a < 0x200 && (i < split.keyLo || i > split.keyHi || !(i & 15)) ? HUD_CLEAR_555 : v;
}
static bool full_hud(void); /* (below: a full screen patch's HUD, which has registers of its own) */
static uint16_t split_reg(struct GBAVideoRenderer* r, uint32_t a, uint16_t v) {
	uint16_t out, hv = v;
	if (split.active && gameRegBits && a == gameRegAddr) {
		/* both renderers without those bits; the register keeps them */
		out = split.writeVideoRegister(r, a, v & ~gameRegBits) | (v & gameRegBits);
		hv = v & ~gameRegBits;
	} else if (split.gameBackOn && a == 0x50) {
		/* (the backdrop kept exact, still a second target: semi-transparent sprites blend over it as over the layers
		 * they left) */
		out = split.writeVideoRegister(r, a, v & ~0x0020) | (v & 0x0020);
	} else {
		out = split.writeVideoRegister(r, a, v);
	}
	/* (emu_hud_grab_whole: no windows, an iris closing on the scene) */
	if (!full_hud()) split.hud.d.writeVideoRegister(&split.hud.d, a, a == 0 && split.grabbing && split.grabWhole ? hv & ~0xE000 : a == 0x50 && split.grabbing && split.grabPlain ? 0 : hud_reg(a, hv));
	if (split.bgOn) split.bg.d.writeVideoRegister(&split.bg.d, a, bg_reg(a, hv));
	if (split.keyOn) {
		split.key.d.writeVideoRegister(&split.key.d, a, key_reg(a, hv));
		if (split.keyToHud) split.under.d.writeVideoRegister(&split.under.d, a, hv);
	}
	return out;
}
static void split_vram(struct GBAVideoRenderer* r, uint32_t a) {
	split.writeVRAM(r, a);
	split.hud.d.writeVRAM(&split.hud.d, a);
	if (split.bgOn) split.bg.d.writeVRAM(&split.bg.d, a);
	if (split.keyOn) {
		split.key.d.writeVRAM(&split.key.d, a);
		if (split.keyToHud) split.under.d.writeVRAM(&split.under.d, a);
	}
}
static void split_palette(struct GBAVideoRenderer* r, uint32_t a, uint16_t v) {
	split.writePalette(r, a, split.gameBackOn && a == 0 ? HUD_CLEAR_555 : v);
	split.hud.d.writePalette(&split.hud.d, a, a == 0 ? HUD_CLEAR_555 : v); /* backdrop: the 'nothing here' colour */
	/* (emu_hud_grab_sky: the game's own in that grab, a sky painted line by line) */
	if (a == 0 && split.grabSky && split.grabbing) split.hud.d.writePalette(&split.hud.d, 0, v);
	/* (the held picture's BG palette is its own: still_take) */
	if (split.bgOn && !(split.stillKey && a < 0x200)) split.bg.d.writePalette(&split.bg.d, a, a == 0 ? HUD_CLEAR_555 : v);
	if (split.keyOn) {
		split.key.d.writePalette(&split.key.d, a, key_pal(a, v));
		if (split.keyToHud) split.under.d.writePalette(&split.under.d, a, split.gameBackOn && a == 0 ? HUD_CLEAR_555 : v);
	}
}
static void split_oam(struct GBAVideoRenderer* r, uint32_t i) {
	split.writeOAM(r, i);
	if (!full_hud()) split.hud.d.writeOAM(&split.hud.d, i);
	if (split.keyOn && split.keyToHud) split.under.d.writeOAM(&split.under.d, i);
}
static void split_layers(unsigned bgMask, bool obj) {
	for (int i = 0; i < 4; ++i) split.hud.d.disableBG[i] = !((bgMask >> i) & 1);
	split.hud.d.disableOBJ = !obj;
}
/* The BG layers with this BGxCNT value / at a priority below p, as the
 * registers are now. */
static unsigned bgs_with_cnt(uint16_t cnt) {
	unsigned m = 0;
	for (int i = 0; i < 4; ++i) m |= (unsigned) (split.gba->memory.io[(0x08 >> 1) + i] == cnt) << i;
	return m;
}
static unsigned bgs_below(int p) {
	unsigned m = 0;
	for (int i = 0; i < 4; ++i) m |= (unsigned) ((split.gba->memory.io[(0x08 >> 1) + i] & 3) < p) << i;
	return m;
}

/* A text BG's 32 x 32 tile map in the copy of VRAM: its entries, as halfwords */
static uint16_t* bg_map(int bg) {
	uint16_t cnt = split.gba->memory.io[(0x08 >> 1) + bg];
	if (cnt >> 14) return NULL; /* (other sizes: not laid still) */
	return split.bgVram + ((cnt >> 8) & 0x1F) * 0x400;
}

/* The picture a tile entry draws, as a number: its pixels, flips and palette; 0 for a tile with no pixel at all */
static uint32_t bg_tile_id(int bg, uint16_t e) {
	uint16_t cnt = split.gba->memory.io[(0x08 >> 1) + bg];
	bool c8 = cnt & 0x80;
	size_t size = c8 ? 64 : 32, at = (size_t) ((cnt >> 2) & 3) * 0x4000 + (size_t) (e & 0x3FF) * size;
	if (at + size > 0x10000) return 0;
	const uint8_t* t = (const uint8_t*) split.bgVram + at;
	uint32_t h = 2166136261u, any = 0;
	for (size_t i = 0; i < size; ++i) h = (h ^ t[i]) * 16777619u, any |= t[i];
	if (!any) return 0;
	h = (h ^ ((e >> 10) & 3)) * 16777619u;
	if (!c8) h = (h ^ (e >> 12)) * 16777619u;
	return h | 1;
}

#define STILL_W (GBA_W / 8 + 1)
#define STILL_H (GBA_H / 8 + 1)

/* The layer's visible cells: how many draw anything (-1: not a 32 x 32 map) */
static int still_cells(int bg, uint16_t* ent, uint32_t* id) {
	const uint16_t* map = bg_map(bg);
	if (!map) return -1;
	const uint16_t* io = split.gba->memory.io;
	int hofs = io[(0x10 >> 1) + bg * 2] & 0x1FF, vofs = io[(0x12 >> 1) + bg * 2] & 0x1FF;
	int drawn = 0;
	for (int r = 0; r < STILL_H; ++r) {
		for (int c = 0; c < STILL_W; ++c) {
			int i = r * STILL_W + c;
			ent[i] = map[(((vofs >> 3) + r) & 31) * 32 + (((hofs >> 3) + c) & 31)];
			id[i] = bg_tile_id(bg, ent[i]);
			drawn += id[i] != 0;
		}
	}
	return drawn;
}

#define STILL_P 16

/* The scenery's whole 16 x 16 square, where every cell on screen (all drawn) is the cell 16 across and down from it
 * (Challenge's scenery: 256 different tiles; a pattern with a period that divides 16 is laid the same) */
static bool still_period(const uint16_t* ent, uint16_t* blk) {
	for (int r = 0; r < STILL_H; ++r) {
		for (int c = 0; c < STILL_W; ++c) {
			int i = r * STILL_W + c;
			if (c + STILL_P < STILL_W && ent[i] != ent[i + STILL_P]) return false;
			if (r + STILL_P < STILL_H && ent[i] != ent[i + STILL_P * STILL_W]) return false;
		}
	}
	/* (begun at its smallest entry, the sheet's first tile, so the same block comes wherever the camera is) */
	int at = 0;
	for (int i = 1; i < STILL_P * STILL_P; ++i) {
		if (ent[(i / STILL_P) * STILL_W + i % STILL_P] < ent[(at / STILL_P) * STILL_W + at % STILL_P]) at = i;
	}
	for (int j = 0; j < STILL_P; ++j) {
		for (int i = 0; i < STILL_P; ++i) blk[j * STILL_P + i] = ent[((at / STILL_P + j) % STILL_P) * STILL_W + (at % STILL_P + i) % STILL_P];
	}
	return true;
}

/* The area's block as given, wherever the camera is: every one of its tiles must draw (the level's, loaded) */
static bool still_given(int bg, const StillPick* pk) {
	if (pk->w * pk->h > 256) return false;
	for (int k = 0; k < pk->w * pk->h; ++k) {
		if (!bg_tile_id(bg, pk->blk[k])) return false;
	}
	memcpy(split.stillBlk, pk->blk, pk->w * pk->h * sizeof(uint16_t));
	return true;
}

#define STILL_LOST 60 /* frames without the block's tiles before it is picked again */

/* Front to back, as the front layer is the one the player sees; held once the level has faded in, so the course
 * moving never changes it. Returns the layer to draw (-1: none). */
static int bg_still(void) {
	static uint16_t ent[STILL_W * STILL_H];
	static uint32_t id[STILL_W * STILL_H];
	const StillPick* pk = &split.stillPick;
	unsigned cand = pk->layers ? pk->layers : split.bgCand;
	int order[4], n = 0;
	for (int p = 0; p < 4; ++p) {
		for (int i = 0; i < 4; ++i) {
			if (((cand >> i) & 1) && (split.gba->memory.io[(0x08 >> 1) + i] & 3) == p) order[n++] = i;
		}
	}
	if (split.stillLoaded) split.stillState = STILL_NONE, split.stillKey = 0, split.stillLoaded = false;
	if (!split.stillHold) split.stillState = STILL_NONE;
	if (split.stillState == STILL_BLOCK) {
		/* (by entry, not picture: tiles the game animates stay the block's; an area's own block, often the floor's
		 * pattern, which is only where the course is, stays from its held tiles) */
		bool there = pk->blk != NULL;
		if (!there && still_cells(split.stillBg, ent, id) > 0) {
			for (int i = 0; i < STILL_W * STILL_H && !there; ++i) {
				for (int k = 0; k < split.stillW * split.stillH && !there; ++k) there = id[i] && ent[i] == split.stillBlk[k];
			}
		}
		split.stillGone = there ? 0 : split.stillGone + 1;
		if (split.stillGone > STILL_LOST) split.stillState = STILL_NONE;
	}
	for (int k = 0; k < n && split.stillState == STILL_NONE && pk->blk; ++k) {
		if (!still_given(order[k], pk)) continue;
		split.stillState = STILL_BLOCK, split.stillBg = order[k], split.stillW = pk->w, split.stillH = pk->h, split.stillGone = 0;
	}
	int some = -1; /* (the frontmost layer with any scenery: the backdrop if none repeats so) */
	for (int k = 0; k < n && split.stillState == STILL_NONE && !pk->blk; ++k) {
		int drawn = still_cells(order[k], ent, id);
		if (drawn > 0 && some < 0) some = order[k];
		if (drawn == STILL_W * STILL_H && still_period(ent, split.stillBlk))
			split.stillState = STILL_BLOCK, split.stillBg = order[k], split.stillW = split.stillH = STILL_P, split.stillGone = 0;
	}
	if (split.stillState == STILL_NONE && some >= 0) split.stillState = STILL_FLAT, split.stillBg = some;
	/* (a given block whose tiles aren't loaded: the backdrop, as no picture at all keeps the HUD off both screens) */
	if (split.stillState == STILL_NONE && pk->blk) split.stillState = STILL_FLAT, split.stillBg = 0;
	return split.stillState != STILL_BLOCK || split.stillGone ? -1 : split.stillBg;
}

static uint32_t still_key(void) {
	uint32_t h = 2166136261u;
	int n = split.stillState == STILL_BLOCK ? split.stillW * split.stillH : 0;
	int head[4] = { split.stillState, split.stillBg, split.stillW, split.stillH };
	for (int i = 0; i < 4; ++i) h = (h ^ (uint32_t) head[i]) * 16777619u;
	for (int i = 0; i < n; ++i) h = (h ^ split.stillBlk[i]) * 16777619u;
	return h | 1;
}

/* Everything still, the game's animation too: the tiles, palette and backdrop of the moment a choice is made are kept
 * for as long as it is held (taken afresh each frame until then, so the fade in starts from the level as it is) */
static void still_take(int bg) {
	if (split.stillState == STILL_NONE) {
		split.stillKey = 0;
		return;
	}
	uint32_t key = still_key();
	if (!split.stillHold || key != split.stillKey) {
		split.stillKey = key;
		memcpy(split.stillVram, split.gba->video.vram, 0x10000);
		memcpy(split.stillPal, split.gba->video.palette, sizeof(split.stillPal));
		split.stillBack = ((struct GBAVideoSoftwareRenderer*) split.main)->normalPalette[0];
		if (split.stillPick.colours) memcpy(split.stillPal + split.stillPick.colourBank * 16, split.stillPick.colours, 16 * sizeof(uint16_t));
	}
	memcpy(split.bgVram, split.stillVram, 0x10000);
	struct GBAVideoRenderer* h = &split.bg.d;
	for (int i = 0; i < 256; ++i) h->writePalette(h, i * 2, i == 0 ? HUD_CLEAR_555 : split.stillPal[i]);
	uint16_t* map = bg >= 0 ? bg_map(bg) : NULL;
	if (!map) return;
	for (int y = 0; y < 32; ++y) {
		for (int x = 0; x < 32; ++x) map[y * 32 + x] = split.stillBlk[(y % split.stillH) * split.stillW + x % split.stillW];
	}
}

/* emu_hud_bg's renderer takes on the video state as it is now */
static void bg_sync(struct GBA* gba) {
	split.bgDrawn[0] = 0;
	if (!split.bgOn) return;
	struct GBAVideoRenderer* h = &split.bg.d;
	h->reset(h);
	for (uint32_t a = 0; a <= 0x56; a += 2) h->writeVideoRegister(h, a, bg_reg(a, gba->memory.io[a >> 1]));
	for (uint32_t a = 0; a < 0x400; a += 2) h->writePalette(h, a, a == 0 ? HUD_CLEAR_555 : gba->video.palette[a >> 1]);
}

/* One line of emu_hud_bg's layer (its block picked and laid as each frame starts), nothing else */
static void bg_draw_scanline(int y) {
	if (y == 0) {
		memcpy(split.bgVram, split.gba->video.vram, 0x18000);
		int best = bg_still();
		still_take(best);
		/* (a held picture comes out the same as last frame's: the renderer keeps it rather than drawing it again) */
		uint32_t drawn[4] = { split.stillHold ? split.stillKey : 0, (uint32_t) best, split.gba->memory.io[0] & 7u,
			                  best >= 0 ? split.gba->memory.io[(0x08 >> 1) + best] : 0 };
		split.bgSkip = drawn[0] && !memcmp(drawn, split.bgDrawn, sizeof(drawn));
		memcpy(split.bgDrawn, drawn, sizeof(drawn));
		split.bgAny = true;
		memset(split.bg.scanlineDirty, 0xFF, sizeof(split.bg.scanlineDirty)); /* (its picture may differ from last frame's with nothing written) */
		for (int i = 0; i < 4; ++i) split.bg.d.disableBG[i] = i != best;
		split.bg.d.disableOBJ = true;
	}
	if (!split.bgSkip) split.bg.d.drawScanline(&split.bg.d, y);
}

/* a byte, halfword or word of EWRAM, IWRAM or the I/O registers, as the
 * game has it now (0 elsewhere) */
static uint32_t split_read(uint32_t a, int size) {
	const struct GBA* g = split.gba;
	const uint8_t* p;
	switch (a >> 24) {
	case 2: p = (const uint8_t*) g->memory.wram + (a & 0x3FFFF); break;
	case 3: p = (const uint8_t*) g->memory.iwram + (a & 0x7FFF); break;
	case 4: p = (const uint8_t*) g->memory.io + (a & 0x3FF); break;
	case 6: p = (const uint8_t*) g->video.vram + ((a & 0x1FFFF) < 0x18000 ? a & 0x1FFFF : (a & 0x1FFFF) - 0x8000); break; /* (the tile maps: Mario & Luigi's boxes) */
	default: return 0;
	}
	uint32_t v = 0;
	memcpy(&v, p, size == 1 || size == 2 ? size : 4);
	return v;
}

/* Whether text BG `bg`'s map, as the registers are now, has a tile in
 * palette `pal` on screen line `y` (any column on screen; mode 0, or BG0-1
 * in mode 1) */
static bool bg_line_has_pal(int bg, int y, int pal) {
	const uint16_t* io = split.gba->memory.io;
	int mode = io[0] & 7;
	if (mode > 1 || (mode == 1 && bg > 1)) return false;
	uint16_t cnt = io[(0x08 >> 1) + bg];
	int hofs = io[(0x10 >> 1) + bg * 2] & 0x1FF, vofs = io[(0x12 >> 1) + bg * 2] & 0x1FF;
	int size = cnt >> 14, sb = (cnt >> 8) & 0x1F;
	int wide = size & 1, tall = size >> 1;
	int ty = ((y + vofs) >> 3) & (tall ? 63 : 31);
	const uint16_t* vram = split.gba->video.vram;
	for (int c = 0; c < GBA_W / 8 + 1; ++c) {
		int tx = ((hofs >> 3) + c) & (wide ? 63 : 31);
		int block = sb + (tx >> 5) + ((ty >> 5) << wide);
		uint16_t e = vram[block * 0x400 + (ty & 31) * 32 + (tx & 31)];
		if ((e & 0x3FF) && (e >> 12) == pal) return true;
	}
	return false;
}

static int copyAbove; /* emu_hud_copy_above */
static int splitRows; /* emu_hud_rows */
static bool splitLastRow; /* emu_hud_last_row */
static int splitRowsBlack; /* emu_hud_rows_black: how many rows */
static int splitRowsUnder; /* emu_hud_rows_under: how many rows */
/* emu_hud_rows_fill: from row fillFrom down, the layers fillOff off on the game and the line covered by an 8x8 tile */
static int fillFrom, fillSx, fillSy;
static unsigned fillOff;
static bool fillHave;
static uint32_t fillTile[64];
/* emu_hud_rows_pic: a picture for those rows instead of the tile, over what the game drew (a line's per-pixel flags are
 * gone where it blends), pixels with no top byte left */
static bool fillPicOn;
static uint32_t fillPic[GBA_W * GBA_H];
static bool splitCopying; /* emu_hud_copy: the HUD's layers left on the game too */
static EmuFull splitFull; /* emu_hud_full: a full screen patch's HUD, from memory */
static union GBAOAM fullOam; /* (its sprites, for the HUD's renderer) */
#define FULL_HUD (splitFull.found && splitFull.cnt)
/* the game screen's own layers and rows left as the game draws them */
#define GAME_WHOLE (splitCopying || splitFull.found)

/* the HUD's renderer set as the game sets the screen for its HUD: BG0 and sprites, nothing else, no scroll or blend */
static void full_regs(void) {
	struct GBAVideoRenderer* h = &split.hud.d;
	h->writeVideoRegister(h, 0x00, 0x1140);
	h->writeVideoRegister(h, 0x08, (uint16_t) split_read(splitFull.cnt, 2));
	h->writeVideoRegister(h, 0x10, 0);
	h->writeVideoRegister(h, 0x12, 0);
	h->writeVideoRegister(h, 0x50, 0);
}
/* and its sprites, as a frame starts drawing (after the game's vblank code) */
static void full_sprites(void) {
	const uint32_t at = splitFull.oam + (split_read(splitFull.set, 2) & 1) * (uint32_t) splitFull.stride;
	union GBAOAM now;
	for (uint32_t i = 0; i < sizeof(now); i += 4) {
		const uint32_t v = split_read(at + i, 4);
		memcpy((uint8_t*) &now + i, &v, 4);
	}
	if (!memcmp(&now, &fullOam, sizeof(now))) return;
	fullOam = now;
	split.hud.d.writeOAM(&split.hud.d, 0);
}

/* the VOFS of BG bg as the game's last frame drew its first line, while the HUD split is on its renderer: a game
 * that writes its scroll after the frame's lines, for the next, has the register a step on from its picture */
bool emu_hud_vofs_drawn(Emu* e, int bg, uint16_t* out) {
	if (!split.vofs0Have || !split.gba || split.gba != gba_of(e) || bg < 0 || bg > 3) return false;
	*out = split.vofs0[bg];
	return true;
}
/* the tile map entry BG bg showed at its top left as the game's last frame drew its first line (256-pixel maps) */
bool emu_hud_map_drawn(Emu* e, int bg, uint16_t* out) {
	if (!split.vofs0Have || !split.gba || split.gba != gba_of(e) || bg < 0 || bg > 3) return false;
	*out = split.map0[bg];
	return true;
}

/* emu_hud_key: the key's line (and the under renderer's), drawn every frame on the key's rows, nothing elsewhere; the
 * game's line drawn afresh there too, as key_apply changed it last frame */
static void key_draw_scanline(struct GBAVideoRenderer* r, int y, bool row) {
	struct GBAVideoSoftwareRenderer* k = &split.key;
	for (int i = 0; i < 4; ++i) k->d.disableBG[i] = !row || i != split.keyBg;
	k->d.disableOBJ = true;
	k->scanlineDirty[y >> 5] |= 1u << (y & 31);
	k->d.drawScanline(&k->d, y);
	if (split.keyToHud) {
		struct GBAVideoSoftwareRenderer* u = &split.under;
		for (int i = 0; i < 4; ++i) u->d.disableBG[i] = !row || i == split.keyBg || r->disableBG[i];
		/* (the sprites too, where none of them are the HUD's: they pass behind what's taken off. Mega Man Zero: MMZ-7) */
		u->d.disableOBJ = !row || split.nObjs > 0 || split.nKeep > 0 || r->disableOBJ;
		u->scanlineDirty[y >> 5] |= 1u << (y & 31);
		u->d.drawScanline(&u->d, y);
	}
	if (row) ((struct GBAVideoSoftwareRenderer*) r)->scanlineDirty[y >> 5] |= 1u << (y & 31);
}
/* emu_hud_key, once the game's line is drawn: the key's pixels inside the box go to the HUD (taken off the game where
 * they show there: what's behind them instead) or onto the game (taken out of the HUD where they show there) */
static void key_apply(struct GBAVideoRenderer* r, int y) {
	struct GBAVideoSoftwareRenderer* g = (struct GBAVideoSoftwareRenderer*) r;
	uint32_t* game = (uint32_t*) &g->outputBuffer[g->outputBufferStride * y];
	const uint32_t* key = &split.keyBuf[y * GBA_W];
	uint32_t* hud = &split.hudBuf[y * GBA_W];
	uint32_t none = (uint32_t) split.key.normalPalette[0] & 0xFFFFFF, hudNone = (uint32_t) split.hud.normalPalette[0];
	int x0 = split.keyX0 < 0 ? 0 : split.keyX0, x1 = split.keyX1 > GBA_W - 1 ? GBA_W - 1 : split.keyX1;
	for (int x = x0; x <= x1; ++x) {
		uint32_t k = key[x];
		if ((k & 0xFFFFFF) == none) continue;
		if (split.keyToHud) {
			if ((game[x] & 0xFFFFFF) == (k & 0xFFFFFF)) game[x] = split.underBuf[y * GBA_W + x];
			hud[x] = k;
		} else {
			if ((hud[x] & 0xFFFFFF) == (k & 0xFFFFFF)) hud[x] = hudNone;
			game[x] = k;
		}
	}
}
static bool full_hud(void) { return FULL_HUD; }
static void split_draw(struct GBAVideoRenderer* r, int y) {
	if (y == 0 && split.gba) {
		for (int i = 0; i < 4; ++i) {
			uint16_t cnt = split.gba->memory.io[(0x08 >> 1) + i], hofs = split.gba->memory.io[(0x10 + 4 * i) >> 1];
			split.vofs0[i] = split.gba->memory.io[(0x12 + 4 * i) >> 1];
			uint32_t at = ((cnt >> 8) & 0x1F) * 0x800u + ((split.vofs0[i] >> 3) & 31) * 64u + ((hofs >> 3) & 31) * 2u;
			split.map0[i] = (uint16_t) (split.gba->video.vram[at >> 1]);
		}
		split.vofs0Have = true;
	}
	if (split.active && copyAbove) {
		bool off = y >= copyAbove;
		for (int i = 0; i < 4; ++i) {
			if ((split.bgMask >> i) & 1) r->disableBG[i] = off;
		}
	}
	if (split.active && splitRows && !GAME_WHOLE) {
		/* the HUD's layers leave the game only on its rows; below, the
		 * game draws them as it does, behind or in front of the rest */
		const int block = ((split.gba->memory.io[0x4C >> 1] >> 4) & 15) + 1;
		for (int i = 0; i < 4; ++i) {
			if (!((split.bgMask >> i) & 1)) continue;
			/* (a mosaic draws a whole block from its first row: one that begins in the HUD's rows ends below them) */
			const bool mosaic = (split.gba->memory.io[(0x08 >> 1) + i] & 0x40) != 0;
			r->disableBG[i] = (mosaic ? y - y % block : y) < splitRows;
		}
	}
	if (y == 0 && split.wipeOn != split.wipeSet) {
		split.wipeSet = split.wipeOn;
		const uint16_t* io = split.gba->memory.io;
		for (uint32_t a = 0; a <= 0x50; a += 0x50) split.hud.d.writeVideoRegister(&split.hud.d, a, hud_reg(a, io[a >> 1]));
		memset(split.hud.scanlineDirty, 0xFF, sizeof(split.hud.scanlineDirty));
	}
	if (split.active && FULL_HUD && y == 0) full_regs(), full_sprites();
	if (split.active) {
		if (split.prioBelow) {
			/* the game moves its map and menus between layers (between
			 * frames and, as a panel slides, between lines): pick them for
			 * each line as it's drawn */
			unsigned m = bgs_below(split.prioBelow) & ~split.keepBgs;
			if (split.baseMask) m &= split.baseMask;
			if (m != split.bgMask) {
				split.bgMask = m;
				for (int i = 0; i < 4; ++i) r->disableBG[i] = (m >> i) & 1;
				if (!split.grabbing) split_layers(m, split.nObjs > 0 || split.nKeep > 0);
			}
		}
		if (y <= split.memLine && split.memN) {
			/* emu_hud_mem_layers: decided as the frame starts drawing (and again to a line given), after
			 * the game's vblank code has run (it sets the flag and draws what
			 * goes with it in the same vblank) */
			bool match = !split.memAny;
			for (int i = 0; i < split.memN && match != split.memAny; ++i) match = (split_read(split.memAddr[i], split.memSize[i]) & split.memMask[i]) == split.memVal[i];
			unsigned m = split.baseMask | (match ? split.memLayers : 0);
			if (m != split.bgMask) {
				split.bgMask = split.lineHud = split.lineGame = m;
				for (int i = 0; i < 4; ++i) r->disableBG[i] = (m >> i) & 1;
				if (!split.grabbing) split_layers(m, split.nObjs > 0 || split.nKeep > 0);
			}
		}
		if (split.memGamePal) {
			/* emu_hud_mem_layers' gamePal: on a line where one of those
			 * layers has a tile in that palette (Mario & Luigi's speech
			 * balloons, beside the boxes' text in another), the layer stays
			 * on the game there and is left out of the HUD (ML-5) */
			unsigned off = 0;
			for (int i = 0; i < 4; ++i) {
				if (((split.memLayers & split.bgMask) >> i) & 1 && bg_line_has_pal(i, y, split.memGamePal - 1)) off |= 1u << i;
			}
			if (y == 0 || off != split.memLineOff) {
				for (int i = 0; i < 4; ++i) {
					if ((split.memLayers >> i) & 1) r->disableBG[i] = ((split.bgMask & ~off) >> i) & 1;
				}
				if (!split.grabbing) split_layers(split.bgMask & ~off, split.nObjs > 0 || split.nKeep > 0);
				split.memLineOff = off;
			}
		}
		if (y == 0 && split.grabBuf) {
			if (split.grabCnt) split.grabMask = bgs_with_cnt(split.grabCnt);
			/* this frame: the grab layers into grabBuf, no sprites */
			split.grabbing = true;
			split.hud.outputBuffer = (mColor*) split.grabBuf;
			/* (hud.redraw: every line; the renderer skips one unchanged since last frame, which left the grab black there) */
			if (splitRedraw || split.grabWhole) memset(split.hud.scanlineDirty, 0xFF, sizeof(split.hud.scanlineDirty));
			if (split.grabWhole) split.hud.d.writeVideoRegister(&split.hud.d, 0, split.gba->memory.io[0] & ~0xE000);
			if (split.grabPlain) split.hud.d.writeVideoRegister(&split.hud.d, 0x50, 0);
			split_layers(split.grabMask, false);
			/* (line 0's, set before the grab) */
			if (split.grabSky) split.hud.d.writePalette(&split.hud.d, 0, split.gba->video.palette[0]);
		}
		if (bandOn && !split.prioBelow) {
			/* the band: lines with sprites off (the rest of the screen has
			 * them on) where layers are set up differently from elsewhere:
			 * those layers go into the HUD, and out of the game unless
			 * they're copied. Not when last frame's band was most of the
			 * screen (a full-screen scene, not a box). */
			const uint16_t* io = split.gba->memory.io;
			unsigned band = 0;
			static bool inBand;
			static int tail; /* lines of the box with the sprites back on */
			if (y == 0) split.bandY0 = GBA_H, split.bandY1 = -1, inBand = false;
			unsigned differs = 0;
			for (int i = 0; i < 4; ++i) {
				if (((io[0] >> (8 + i)) & 1) && bandNormal[i] && io[(0x08 >> 1) + i] != bandNormal[i]) differs |= 1u << i;
			}
			/* (the box's last few lines can have the sprites back on already) */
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
				for (int i = 0; i < 4; ++i) r->disableBG[i] = (game >> i) & 1;
			}
			if (hud != split.lineHud) {
				split.lineHud = hud;
				if (!split.grabbing) split_layers(hud, split.nObjs > 0 || split.nKeep > 0);
			}
		}
		bool keyRow = split.keyOn && y >= split.keyY0 && y <= split.keyY1;
		/* (emu_hud_key: the HUD's line drawn afresh, as what the key put in it last frame may have moved) */
		if (keyRow) split.hud.scanlineDirty[y >> 5] |= 1u << (y & 31);
		filtered_draw_scanline(&split.hud.d, y);
		if (split.bgOn) bg_draw_scanline(y);
		if (split.keyOn) key_draw_scanline(r, y, keyRow);
	}
	if (split.active && fillFrom) {
		for (int i = 0; i < 4; ++i)
			if ((fillOff >> i) & 1) r->disableBG[i] = y >= fillFrom;
	}
	if (split.active && splitRowsUnder && y == splitRowsUnder && !splitCopying) {
		/* emu_hud_rows_under: the HUD's rows drawn again as the game has its layers from here on: what it draws behind the
		 * HUD, and a layer it lends the HUD for those rows alone as it is below them. Line by line, on this frame's own
		 * registers, so they scroll with the rest (Sigma Star Saga: SSS-9) */
		struct GBAVideoSoftwareRenderer* g = (struct GBAVideoSoftwareRenderer*) r;
		for (int i = 0; i < 4; ++i)
			if ((split.bgMask >> i) & 1) r->disableBG[i] = false;
		for (int row = 0; row < splitRowsUnder; ++row) {
			g->scanlineDirty[row >> 5] |= 1u << (row & 31);
			split.drawScanline(r, row);
			/* (and next frame again: its registers differ on that line) */
			g->scanlineDirty[row >> 5] |= 1u << (row & 31);
		}
	}
	{
		/* (a line nothing has changed on isn't drawn again: its wipe is as it was) */
		struct GBAVideoSoftwareRenderer* g = (struct GBAVideoSoftwareRenderer*) r;
		g->nWindows = 0;
		split.drawScanline(r, y);
		if (g->nWindows) wipe_line(g, y);
	}
	if (split.active && fillFrom && (fillHave || fillPicOn) && y >= fillFrom) {
		/* emu_hud_rows_fill: the tile, lined up with the layer's scroll, over the line */
		struct GBAVideoSoftwareRenderer* g = (struct GBAVideoSoftwareRenderer*) r;
		uint32_t* row = (uint32_t*) &g->outputBuffer[g->outputBufferStride * y];
		const uint32_t* t = &fillTile[((y + fillSy) & 7) * 8];
		const uint32_t* pic = &fillPic[(y - fillFrom) * GBA_W];
		/* (only where the covered layer would have shown: over the layers behind it and the backdrop, by the line's own
		 * per-pixel flags; sprites and the layers in front stay, and so does whatever the line's windows keep the layer
		 * from. Yoshi Topsy-Turvy's page turn between a level's stages, drawn by the game into its layers with a sprite
		 * curl, was painted over at the bottom: the owner's notes of Dec 23) */
		int fl = 0;
		while (fl < 4 && !((fillOff >> fl) & 1)) ++fl;
		unsigned fp = fl < 4 ? g->bg[fl].priority : 3;
		for (int x = 0; x < GBA_W; ++x) {
			uint32_t f = g->row[x];
			bool under = (f & FLAG_UNWRITTEN) == FLAG_UNWRITTEN;
			if (!under && (f & FLAG_IS_BACKGROUND)) {
				unsigned pr = f >> OFFSET_PRIORITY, ix = (f & FLAG_INDEX) >> OFFSET_INDEX;
				under = pr > fp || (pr == fp && (int) ix > fl);
			}
			if (fillPicOn) {
				if (pic[x] >> 24) row[x] = (row[x] & 0xFF000000u) | (pic[x] & 0xFFFFFF);
			} else if (under && (row[x] & 0xFFFFFF)) /* (pure black stays: the turn's page drawn away, the backdrop black there) */
				row[x] = (row[x] & 0xFF000000u) | (t[(x + fillSx) & 7] & 0xFFFFFF);
		}
	}
	if (split.active && splitRowsBlack && y < splitRowsBlack && !GAME_WHOLE) {
		/* emu_hud_rows_black: the HUD's rows on the game screen black, over everything the game draws there (the rows
		 * the HUD covered on the GBA hold what the game fills as its camera goes: Gunstar Super Heroes' garbage) */
		struct GBAVideoSoftwareRenderer* g = (struct GBAVideoSoftwareRenderer*) r;
		uint32_t* row = (uint32_t*) &g->outputBuffer[g->outputBufferStride * y];
		for (int x = 0; x < GBA_W; ++x) row[x] &= 0xFF000000u;
	}
	if (split.active && splitLastRow && y == GBA_H - 1 && !splitCopying) {
		struct GBAVideoSoftwareRenderer* g = (struct GBAVideoSoftwareRenderer*) r;
		memcpy(&g->outputBuffer[g->outputBufferStride * y], &g->outputBuffer[g->outputBufferStride * (y - 1)], GBA_W * sizeof(mColor));
	}
	if (split.active && split.keyOn && y >= split.keyY0 && y <= split.keyY1) key_apply(r, y);
}
static void split_finish(struct GBAVideoRenderer* r) {
	if (split.active && bandOn) lastBandY0 = split.bandY0, lastBandY1 = split.bandY1;
	split.finishFrame(r);
	split.hud.d.finishFrame(&split.hud.d);
	if (split.bgOn) split.bg.d.finishFrame(&split.bg.d);
	if (split.keyOn) {
		split.key.d.finishFrame(&split.key.d);
		if (split.keyToHud) split.under.d.finishFrame(&split.under.d);
	}
	if (split.grabbing) {
		split.grabbing = false;
		split.grabBuf = NULL;
		split.grabbed = true;
		split.hud.outputBuffer = (mColor*) split.hudBuf;
		memset(split.hud.scanlineDirty, 0xFF, sizeof(split.hud.scanlineDirty)); /* (and the HUD's again next frame) */
		if (split.grabWhole) split.hud.d.writeVideoRegister(&split.hud.d, 0, split.gba->memory.io[0]);
		if (split.grabPlain) split.hud.d.writeVideoRegister(&split.hud.d, 0x50, hud_reg(0x50, split.gba->memory.io[0x50 >> 1]));
		split.grabWhole = split.grabPlain = false;
		split_layers(split.bgMask, split.nObjs > 0 || split.nKeep > 0);
		if (split.grabSky) split.hud.d.writePalette(&split.hud.d, 0, HUD_CLEAR_555), split.grabSky = false;
	}
}
static void split_reset(struct GBAVideoRenderer* r) {
	split.reset(r);
	split.hud.d.reset(&split.hud.d);
	if (split.bgOn) split.bg.d.reset(&split.bg.d);
	if (split.keyOn) {
		split.key.d.reset(&split.key.d);
		if (split.keyToHud) split.under.d.reset(&split.under.d);
	}
}

/* emu_hud_key's renderers take on the video state as it is now */
static void key_sync(struct GBA* gba) {
	if (!split.keyOn) return;
	for (int n = 0; n < (split.keyToHud ? 2 : 1); ++n) {
		struct GBAVideoRenderer* h = n ? &split.under.d : &split.key.d;
		h->reset(h);
		for (uint32_t a = 0; a <= 0x56; a += 2) h->writeVideoRegister(h, a, n ? gba->memory.io[a >> 1] : key_reg(a, gba->memory.io[a >> 1]));
		for (uint32_t a = 0; a < 0x400; a += 2) {
			uint16_t v = gba->video.palette[a >> 1];
			h->writePalette(h, a, n ? (split.gameBackOn && a == 0 ? HUD_CLEAR_555 : v) : key_pal(a, v));
		}
		for (uint32_t i = 0; n && i < 512; ++i) h->writeOAM(h, i);
	}
}
static void key_close(void) {
	if (!split.keyOn) return;
	split.key.d.deinit(&split.key.d);
	if (split.keyToHud) split.under.d.deinit(&split.under.d);
	split.keyOn = false;
}

/* the HUD renderer takes on the video state as it is now */
static void split_resync(Emu* e) {
	struct GBA* gba = gba_of(e);
	if (!gba || !split.installed || gba->video.renderer != split.main) return; /* another core (logo, map capture) */
	struct GBAVideoRenderer* h = &split.hud.d;
	h->reset(h);
	for (uint32_t a = 0; a <= 0x56; a += 2) h->writeVideoRegister(h, a, hud_reg(a, gba->memory.io[a >> 1]));
	for (uint32_t a = 0; a < 0x400; a += 2) h->writePalette(h, a, a == 0 ? HUD_CLEAR_555 : gba->video.palette[a >> 1]);
	h->oam = FULL_HUD ? &fullOam : &gba->video.oam;
	if (FULL_HUD) full_regs(), full_sprites();
	for (uint32_t i = 0; i < 512; ++i) h->writeOAM(h, i);
	split.hud.oamDirty = true;
	bg_sync(gba);
	key_sync(gba);
}

static void split_release(Emu* e) {
	struct GBA* gba = gba_of(e);
	if (!gba || !split.installed || gba->video.renderer != split.main) return; /* another core (logo, map capture) */
	pthread_mutex_lock(&hideLock);
	HideSlot* s = slot_for(&split.hud.d);
	if (s) memset(s, 0, sizeof(*s));
	pthread_mutex_unlock(&hideLock);
	split.hud.d.deinit(&split.hud.d);
	if (split.bgOn) split.bg.d.deinit(&split.bg.d);
	key_close();
	free(split.keyBuf);
	free(split.underBuf);
	free(split.bgVram);
	free(split.stillVram);
	memset(&split, 0, sizeof(split));
	/* (and what the last game set beside it: Pokemon Pinball's tall view leaves the HUD's
	 * layers on the game (emu_hud_copy, emu_hud_copy_above), and a game started after it in
	 * the same run kept its HUD on both screens) */
	splitCopying = false;
	copyAbove = 0;
	fillFrom = 0, fillOff = 0, fillHave = false, fillPicOn = false;
}

bool emu_hud_split(Emu* e, bool on, unsigned bgMask, const SpriteRule* objs, int nObjs, uint32_t* hud) {
	struct GBA* gba = gba_of(e);
	struct GBAVideoRenderer* r = gba ? gba->video.renderer : NULL;
	if (!r) return false;
	if (!split.installed) {
		if (!on) return true;
		memset(&split, 0, sizeof(split));
		splitCopying = false; /* (emu_hud_copy needs the split installed: nothing to keep) */
		GBAVideoSoftwareRendererCreate(&split.hud);
		split.hud.outputBuffer = (mColor*) hud;
		split.hudBuf = hud;
		split.hud.outputBufferStride = GBA_W;
		struct GBAVideoRenderer* h = &split.hud.d;
		h->palette = gba->video.palette;
		h->vram = gba->video.vram;
		h->oam = FULL_HUD ? &fullOam : &gba->video.oam;
		h->cache = NULL;
		h->init(h);
		split.main = r;
		split.gba = gba;
		split.writeVideoRegister = r->writeVideoRegister, r->writeVideoRegister = split_reg;
		split.writeVRAM = r->writeVRAM, r->writeVRAM = split_vram;
		split.writePalette = r->writePalette, r->writePalette = split_palette;
		split.writeOAM = r->writeOAM, r->writeOAM = split_oam;
		split.drawScanline = r->drawScanline, r->drawScanline = split_draw;
		split.finishFrame = r->finishFrame, r->finishFrame = split_finish;
		split.reset = r->reset, r->reset = split_reset;
		/* the HUD renderer's own sprite filter: only the HUD's sprites */
		pthread_mutex_lock(&hideLock);
		HideSlot* s = slot_for(NULL);
		if (s) {
			s->renderer = h;
			s->orig = h->drawScanline;
			s->n = 0, s->nRetile = 0;
		}
		slide.on = false; /* (not the last game's) */
		pthread_mutex_unlock(&hideLock);
		split.installed = true;
		split_resync(e);
	}
	if (!on) emu_hud_game_backdrop(e, false);
	split.bgMask = split.baseMask = bgMask;
	split.lineHud = split.lineGame = bgMask;
	if (!on) lastBandY0 = 0, lastBandY1 = -1;
	split.nObjs = nObjs < 12 ? nObjs : 12;
	if (split.nObjs) memcpy(split.objs, objs, sizeof(*objs) * split.nObjs);
	/* the HUD: those layers and sprites only */
	struct GBAVideoRenderer* h = &split.hud.d;
	if (!split.grabbing) split_layers(bgMask, split.nObjs > 0 || split.nKeep > 0);
	pthread_mutex_lock(&hideLock);
	HideSlot* hs = slot_for(h);
	if (hs) {
		hs->n = split.nObjs;
		memcpy(hs->rules, split.objs, sizeof(split.objs));
		hs->keepOnly = true;
	}
	pthread_mutex_unlock(&hideLock);
	split.hud.oamDirty = true;
	/* the game: without them (the rules can change while on: another scene) */
	bool layers = false;
	for (int i = 0; i < 4; ++i) {
		bool off = on && !splitFull.found && ((bgMask >> i) & 1);
		layers |= r->disableBG[i] != off;
		r->disableBG[i] = off;
	}
	if (layers && splitRedraw) sw_redraw(r); /* (hud.redraw: a paused game writes nothing, so its lines would keep the old layers) */
	/* (its rows black on a still screen, a title from a state say, would stay so: drawn again) */
	else if (!on && split.active && (splitRowsBlack || splitRowsUnder)) sw_redraw(r);
	const bool hide = on && !splitFull.found; /* (a full screen patch has taken them off itself) */
	emu_hide_sprites(e, hide ? split.objs : NULL, hide ? split.nObjs : 0);
	split.active = on;
	if (gameRegBits) {
		/* the register as it is now, with or without those bits */
		uint16_t v = gba->memory.io[gameRegAddr >> 1];
		split.writeVideoRegister(r, gameRegAddr, on ? v & ~gameRegBits : v);
		split.hud.d.writeVideoRegister(&split.hud.d, gameRegAddr, hud_reg(gameRegAddr, on ? v & ~gameRegBits : v));
	}
	return true;
}

void emu_hud_copy(Emu* e, bool copy) {
	struct GBA* gba = gba_of(e);
	struct GBAVideoRenderer* r = gba ? gba->video.renderer : NULL;
	if (!r || !split.installed || !split.active) return;
	splitCopying = copy;
	bool layers = false;
	for (int i = 0; i < 4; ++i) {
		bool off = !GAME_WHOLE && ((split.bgMask >> i) & 1);
		layers |= r->disableBG[i] != off;
		r->disableBG[i] = off;
	}
	if (layers && splitRedraw) sw_redraw(r);
	emu_hide_sprites(e, GAME_WHOLE ? NULL : split.objs, GAME_WHOLE ? 0 : split.nObjs);
}

void emu_hud_bg(Emu* e, unsigned layers, uint32_t* buf) {
	struct GBA* gba = gba_of(e);
	if (!gba || !split.installed || gba->video.renderer != split.main) return; /* another core, or no split yet */
	split.bgCand = layers;
	bool on = layers != 0;
	if (on == split.bgOn && (!on || split.bg.outputBuffer == (mColor*) buf)) return;
	if (split.bgOn) split.bg.d.deinit(&split.bg.d);
	split.bgOn = false;
	if (on && !split.bgVram) split.bgVram = malloc(0x18000), split.stillVram = malloc(0x10000);
	if (on && split.bgVram && split.stillVram) {
		GBAVideoSoftwareRendererCreate(&split.bg);
		split.bg.outputBuffer = (mColor*) buf;
		split.bg.outputBufferStride = GBA_W;
		struct GBAVideoRenderer* h = &split.bg.d;
		h->palette = gba->video.palette;
		h->vram = split.bgVram;
		memcpy(split.bgVram, gba->video.vram, 0x18000);
		h->oam = &gba->video.oam;
		h->cache = NULL;
		h->init(h);
		split.bgOn = true;
	}
	split.bgAny = false;
	bg_sync(gba);
}

void emu_hud_key(Emu* e, int bg, int lo, int hi, int x0, int y0, int x1, int y1, bool toHud) {
	struct GBA* gba = gba_of(e);
	if (!gba || !split.installed || gba->video.renderer != split.main) return; /* another core, or no split yet */
	bool on = bg >= 0 && bg < 4;
	if (on == split.keyOn && (!on || (bg == split.keyBg && lo == split.keyLo && hi == split.keyHi && x0 == split.keyX0 &&
	                                  y0 == split.keyY0 && x1 == split.keyX1 && y1 == split.keyY1 && toHud == split.keyToHud)))
		return;
	key_close();
	if (!on) return;
	if (!split.keyBuf) split.keyBuf = malloc(GBA_W * GBA_H * sizeof(uint32_t));
	if (!split.underBuf) split.underBuf = malloc(GBA_W * GBA_H * sizeof(uint32_t));
	if (!split.keyBuf || !split.underBuf) return;
	split.keyBg = bg, split.keyLo = lo, split.keyHi = hi, split.keyToHud = toHud;
	split.keyX0 = x0, split.keyY0 = y0 < 0 ? 0 : y0, split.keyX1 = x1, split.keyY1 = y1 > GBA_H - 1 ? GBA_H - 1 : y1;
	for (int n = 0; n < (toHud ? 2 : 1); ++n) {
		struct GBAVideoSoftwareRenderer* sw = n ? &split.under : &split.key;
		GBAVideoSoftwareRendererCreate(sw);
		sw->outputBuffer = (mColor*) (n ? split.underBuf : split.keyBuf);
		sw->outputBufferStride = GBA_W;
		struct GBAVideoRenderer* h = &sw->d;
		h->palette = gba->video.palette;
		h->vram = gba->video.vram;
		h->oam = &gba->video.oam;
		h->cache = NULL;
		h->init(h);
	}
	split.keyOn = true;
	key_sync(gba);
}

bool emu_hud_bg_drawn(void) {
	return split.bgOn && split.bgAny;
}

/* a state loaded into the game: its level's scenery is picked afresh as the next frame starts (until then the
 * picture is the one the last frame drew) */
static void bg_still_forget(Emu* e) {
	struct GBA* gba = gba_of(e);
	if (!gba || !split.installed || gba->video.renderer != split.main) return; /* another core (logo, map capture) */
	split.stillLoaded = true;
	split.bgDrawn[0] = 0;
}

int emu_hud_bg_still(void) {
	return split.stillState == STILL_BLOCK && !split.stillGone ? 1 : split.stillState == STILL_FLAT ? 0 : -1;
}

void emu_hud_bg_still_hold(bool hold) {
	split.stillHold = hold;
}

void emu_hud_bg_still_pick(const StillPick* pick) {
	static const StillPick none;
	const StillPick *a = pick ? pick : &none, *b = &split.stillPick;
	/* (another area's block, as when a state from another level is loaded: not the old area's picture held) */
	if (a->layers != b->layers || a->w != b->w || a->h != b->h || a->blk != b->blk || a->colourBank != b->colourBank ||
	    a->colours != b->colours) {
		split.stillState = STILL_NONE;
	}
	split.stillPick = *a;
}

uint32_t emu_backdrop(void) {
	if (!split.installed) return 0;
	if (split.bgOn && split.stillKey) return split.stillBack & 0xFFFFFF;
	return (uint32_t) ((struct GBAVideoSoftwareRenderer*) split.main)->normalPalette[0] & 0xFFFFFF;
}

void emu_hud_keep_exact(const uint16_t (*attrs)[3], int n) {
	if (!split.installed) return;
	struct GBAVideoRenderer* h = &split.hud.d;
	n = n > 128 ? 128 : n;
	pthread_mutex_lock(&hideLock);
	HideSlot* hs = slot_for(h);
	bool changed = false;
	if (hs) {
		changed = n != hs->nExact || !hs->exactKeep || (n && memcmp(hs->exact, attrs, sizeof(*attrs) * n));
		hs->nExact = n, hs->exactKeep = true;
		if (n) memcpy(hs->exact, attrs, sizeof(*attrs) * n);
	}
	pthread_mutex_unlock(&hideLock);
	split.nKeep = hs ? n : 0;
	if (!split.grabbing) split_layers(split.bgMask, split.nObjs > 0 || split.nKeep > 0);
	if (changed) sw_redraw(h);
	else split.hud.oamDirty = true;
}

void emu_hud_place(const uint8_t how[128], const uint16_t ab[128][2]) {
	if (!split.installed) return;
	pthread_mutex_lock(&hideLock);
	bool changed;
	if (how) {
		changed = placeRenderer != &split.hud.d || memcmp(placeHow, how, sizeof(placeHow)) || memcmp(placeAB, ab, sizeof(placeAB));
		memcpy(placeHow, how, sizeof(placeHow));
		memcpy(placeAB, ab, sizeof(placeAB));
		placeRenderer = &split.hud.d;
	} else {
		changed = placeRenderer != NULL;
		placeRenderer = NULL;
	}
	pthread_mutex_unlock(&hideLock);
	if (changed) split.hud.oamDirty = true;
}

void emu_hud_slide(const SpriteRule* anchor, int x, const SpriteRule* group) {
	if (!split.installed) return;
	pthread_mutex_lock(&hideLock);
	bool on = anchor && group;
	bool changed = on != slide.on || (on && (memcmp(&slide.anchor, anchor, sizeof(*anchor)) ||
	                                         memcmp(&slide.group, group, sizeof(*group)) || slide.x != x));
	if (changed) slide.on = on, slide.found = false, slide.dx = 0, slide.renderer = &split.hud.d;
	if (changed && on) slide.anchor = *anchor, slide.group = *group, slide.x = x;
	pthread_mutex_unlock(&hideLock);
	if (changed) split.hud.oamDirty = true;
}

void emu_hud_shift(HudShiftFn fn) {
	if (!split.installed) return;
	pthread_mutex_lock(&hideLock);
	const bool changed = fn != shiftFn || shiftRenderer != &split.hud.d;
	shiftFn = fn, shiftRenderer = &split.hud.d;
	pthread_mutex_unlock(&hideLock);
	if (changed) split.hud.oamDirty = true;
}

bool emu_hud_slid(int* dx, int* w) {
	*dx = slide.on && slide.found ? slide.dx : 0;
	*w = slide.w > 0 ? slide.w : 1;
	return slide.on && slide.found;
}

void emu_hud_retile(const int* oamIndex, const uint16_t* tile, int n) {
	if (!split.installed) return;
	n = n > 8 ? 8 : n;
	pthread_mutex_lock(&hideLock);
	HideSlot* hs = slot_for(&split.hud.d);
	bool changed = false;
	if (hs) {
		changed = hs->nRetile != n;
		for (int i = 0; i < n; ++i) changed = changed || hs->retileIdx[i] != oamIndex[i] || hs->retileTile[i] != tile[i];
		hs->nRetile = n;
		for (int i = 0; i < n; ++i) hs->retileIdx[i] = (int8_t) oamIndex[i], hs->retileTile[i] = tile[i];
	}
	pthread_mutex_unlock(&hideLock);
	if (changed) split.hud.oamDirty = true;
}

void emu_hud_copy_above(int row) {
	copyAbove = row;
}

void emu_hud_rows(int rows) {
	splitRows = rows;
}

void emu_hud_rows_fill(Emu* e, int from, unsigned layersOff, const uint32_t* tile, int sx, int sy) {
	struct GBA* gba = gba_of(e);
	if (fillFrom && !from && gba && gba->video.renderer && split.installed && gba->video.renderer == split.main) {
		for (int i = 0; i < 4; ++i)
			if ((fillOff >> i) & 1) gba->video.renderer->disableBG[i] = false; /* (the layers back on every line) */
	}
	fillFrom = from, fillOff = from ? layersOff : 0, fillSx = sx, fillSy = sy;
	fillHave = from && tile;
	fillPicOn = false;
	if (fillHave) memcpy(fillTile, tile, sizeof(fillTile));
}

void emu_hud_rows_pic(Emu* e, int from, unsigned layersOff, const uint32_t* pic) {
	emu_hud_rows_fill(e, from, layersOff, NULL, 0, 0);
	if (!from || !pic || from >= GBA_H) return;
	memcpy(fillPic, pic, sizeof(uint32_t) * GBA_W * (GBA_H - from));
	fillPicOn = true;
}

void emu_hud_last_row(bool on) {
	splitLastRow = on;
}

void emu_hud_rows_black(int rows) {
	splitRowsBlack = rows;
}

void emu_hud_full(const EmuFull* f) {
	splitFull = f && f->found ? *f : (EmuFull) { .found = false };
	memset(&fullOam, 0, sizeof(fullOam));
}

void emu_hud_rows_under(int rows) {
	splitRowsUnder = rows;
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

bool emu_hud_game_backdrop(Emu* e, bool on) {
	struct GBA* gba = gba_of(e);
	if (!gba) return false;
	if (!split.installed || on == split.gameBackOn) return true;
	split.gameBackOn = on;
	split.writePalette(split.main, 0, on ? HUD_CLEAR_555 : gba->video.palette[0]);
	uint16_t bld = gba->memory.io[0x50 >> 1];
	split.writeVideoRegister(split.main, 0x50, on ? bld & ~0x0020 : bld);
	return true;
}

uint32_t emu_hud_clear(void) {
	/* exactly what the HUD renderer writes for its backdrop */
	return split.installed ? (uint32_t) split.hud.normalPalette[0] & 0xFFFFFF : 0xFF00FF;
}

void emu_hud_by_priority(int prioBelow) {
	split.prioBelow = prioBelow;
}

void emu_hud_keep_bgs(unsigned mask) {
	split.keepBgs = mask;
}

void emu_hud_mem_layers(const uint32_t addr[2], const uint32_t mask[2], const uint32_t value[2], const int size[2], int n, bool any, unsigned layers, int gamePal, int line) {
	split.memLine = line;
	split.memN = n < 0 ? 0 : n > 2 ? 2 : n;
	split.memGamePal = split.memN ? gamePal : 0;
	split.memLineOff = 0;
	split.memAny = any;
	for (int i = 0; i < split.memN; ++i) split.memAddr[i] = addr[i], split.memMask[i] = mask[i], split.memVal[i] = value[i], split.memSize[i] = size[i];
	split.memLayers = layers;
}

/* emu_page_hook */
static struct {
	struct GBAVideoRenderer* r;
	struct GBA* gba;
	uint16_t (*reg)(struct GBAVideoRenderer*, uint32_t, uint16_t);
	void (*store8)(struct ARMCore*, uint32_t, int8_t, int*);
	uint32_t flag;
	void (*fn)(bool);
} pageHook;

static void page_store8(struct ARMCore* cpu, uint32_t a, int8_t v, int* cycles) {
	pageHook.store8(cpu, a, v, cycles);
	if (a == pageHook.flag && v) pageHook.fn(false);
}

static uint16_t page_reg(struct GBAVideoRenderer* r, uint32_t a, uint16_t v) {
	const bool turn = a == 0 && ((v ^ pageHook.gba->memory.io[0]) & 0x10);
	v = pageHook.reg(r, a, v);
	if (turn) pageHook.fn(true);
	return v;
}

bool emu_page_hook(Emu* e, uint32_t flag, void (*fn)(bool turned)) {
	struct GBA* gba = gba_of(e);
	if (!gba || !gba->video.renderer) return false;
	if (pageHook.r) {
		pageHook.r->writeVideoRegister = pageHook.reg;
		if (pageHook.flag) pageHook.gba->cpu->memory.store8 = pageHook.store8;
		pageHook.r = NULL;
	}
	if (!fn) return true;
	pageHook.r = gba->video.renderer, pageHook.gba = gba, pageHook.reg = pageHook.r->writeVideoRegister, pageHook.fn = fn;
	pageHook.r->writeVideoRegister = page_reg;
	if ((pageHook.flag = flag)) pageHook.store8 = gba->cpu->memory.store8, gba->cpu->memory.store8 = page_store8;
	return true;
}

uint16_t emu_io16(Emu* e, uint32_t offset) {
	struct GBA* gba = gba_of(e);
	return gba ? gba->memory.io[(offset & 0x3FE) >> 1] : 0;
}

void emu_io_write16(Emu* e, uint32_t offset, uint16_t value) {
	struct GBA* gba = gba_of(e);
	if (gba) GBAIOWrite(gba, offset & 0x3FE, value);
}

void emu_vram_write(Emu* e, uint32_t off, const void* src, size_t n) {
	struct GBA* gba = gba_of(e);
	if (!gba || off >= 0x18000 || n > 0x18000 - off) return;
	memcpy((uint8_t*) gba->video.vram + off, src, n);
	/* (the software renderer's hook only drops its caches, whatever the address) */
	gba->video.renderer->writeVRAM(gba->video.renderer, off);
}

void emu_oam_read(Emu* e, uint16_t* out) {
	struct GBA* gba = gba_of(e);
	if (!gba) {
		memset(out, 0, 512 * sizeof(uint16_t));
		return;
	}
	memcpy(out, gba->video.oam.raw, sizeof(gba->video.oam.raw));
}
void emu_oam_write(Emu* e, const uint16_t* src) {
	struct GBA* gba = gba_of(e);
	if (!gba) return;
	for (int i = 0; i < 512; ++i) {
		if (gba->video.oam.raw[i] == src[i]) continue;
		gba->video.oam.raw[i] = src[i];
		gba->video.renderer->writeOAM(gba->video.renderer, (uint32_t) i);
	}
}

const uint16_t* emu_vram(Emu* e) {
	struct GBA* gba = gba_of(e);
	return gba ? gba->video.vram : NULL;
}

void emu_hud_grab(Emu* e, unsigned bgMask, uint32_t* buf) {
	(void) e;
	if (!split.installed || !split.active) return;
	split.grabMask = bgMask;
	split.grabCnt = 0;
	split.grabBuf = buf;
	split.grabbed = false;
	split.grabSky = split.grabWhole = split.grabPlain = false;
}

void emu_hud_grab_cnt(Emu* e, uint16_t cnt, uint32_t* buf) {
	emu_hud_grab(e, 0, buf);
	split.grabCnt = cnt;
}

/* hud.redraw: lines drawn again for the backdrop's take and when the split turns a layer on or off */
void emu_hud_redraw(bool on) {
	splitRedraw = on;
}

void emu_hud_grab_sky(Emu* e) {
	(void) e;
	if (split.grabBuf) split.grabSky = true;
}

bool emu_hud_grab_plain(Emu* e) {
	(void) e;
	if (split.grabBuf) split.grabPlain = true;
	return true;
}

bool emu_hud_wipe_sprites(void) {
	return split.wipeShape;
}

int emu_hud_wipe(Emu* e, const uint8_t** bits, uint32_t* colour, bool* ragged) {
	struct GBA* gba = gba_of(e);
	*bits = NULL, *ragged = false;
	if (!gba || !split.installed || gba->video.renderer != split.main) return 0;
	if (split.gameBackOn) return 0; /* (its backdrop is emu_hud_clear's colour, for what's laid there) */
	/* (a game that sets its shape line by line can be a moment late for the first: Super Mario Advance 2's circle) */
	memcpy(split.wipe[0], split.wipe[1], sizeof(split.wipe[0]));
	split.wipeN[0] = split.wipeN[1];
	/* (sprites alone on a black screen, all of it at once, aren't a shape closing) */
	if (!split.wipeSprites) split.wipeShape = false;
	else if (split.wipeSprites < GBA_W * GBA_H * 9 / 10) split.wipeShape = true;
	else if (!split.wipeShape) return 0;
	int n = 0;
	for (int y = 0; y < GBA_H; ++y) n += split.wipeN[y], *ragged |= split.wipeN[y] && split.wipeN[y] < GBA_W;
	*bits = split.wipe[0];
	*colour = split.wipeColour & 0xFFFFFF;
	return n;
}

void emu_hud_no_windows(bool on) {
	split.wipeOn = on;
}

void emu_hud_grab_whole(Emu* e) {
	(void) e;
	split.grabWhole = true;
}

bool emu_hud_grabbed(void) {
	bool g = split.grabbed;
	split.grabbed = false;
	return g;
}

void emu_tidy(Emu* e) {
	(void) e;
}

bool emu_idle_step(Emu* e) {
	(void) e;
	return false;
}

int emu_frame_lag(Emu* e) {
	(void) e;
	return 0;
}

int emu_hud_every(void) {
	return 1;
}

bool emu_hud_fresh(void) {
	return true; /* (libmgba draws the HUD picture every frame) */
}

void emu_frame_aside(Emu* e, uint32_t keys) {
	static uint32_t asideGrab[GBA_W * GBA_H];
	unsigned long frames = e->frames;
	uint32_t* grabBuf = split.grabBuf;
	unsigned grabMask = split.grabMask;
	uint16_t grabCnt = split.grabCnt;
	bool grabbed = split.grabbed, grabSky = split.grabSky, grabWhole = split.grabWhole, grabPlain = split.grabPlain;
	const typeof(slide) slideBefore = slide;
	int bandY0 = lastBandY0, bandY1 = lastBandY1;
	uint16_t normal[4];
	memcpy(normal, bandNormal, sizeof(normal));
	/* (emu_hud_bg's still choice, and the picture it holds) */
	static uint16_t asideVram[0x8000];
	static uint16_t asideBlk[256], asidePal[256];
	int still[5] = { split.stillState, split.stillBg, split.stillW, split.stillH, split.stillGone };
	uint32_t stillBack = split.stillBack, stillKey = split.stillKey;
	bool bgAny = split.bgAny, stillLoaded = split.stillLoaded, held = split.bgOn && split.stillHold && split.stillKey;
	memcpy(asideBlk, split.stillBlk, sizeof(asideBlk));
	memcpy(asidePal, split.stillPal, sizeof(asidePal));
	if (held) memcpy(asideVram, split.stillVram, sizeof(asideVram));
	if (grabBuf) split.grabBuf = asideGrab; /* (done here as the next frame will do it, into a buffer of its own) */
	emu_frame(e, keys);
	e->frames = frames;
	/* (the HUD renderer draws only the lines that changed: those it drew
	 * into that buffer are drawn again into the real one) */
	if (grabBuf) memset(split.hud.scanlineDirty, 0xFF, sizeof(split.hud.scanlineDirty));
	split.grabBuf = grabBuf, split.grabMask = grabMask, split.grabCnt = grabCnt, split.grabbed = grabbed, split.grabSky = grabSky, split.grabWhole = grabWhole, split.grabPlain = grabPlain;
	lastBandY0 = bandY0, lastBandY1 = bandY1;
	memcpy(bandNormal, normal, sizeof(normal));
	if (held && split.stillKey != stillKey) memcpy(split.stillVram, asideVram, sizeof(asideVram));
	split.stillState = still[0], split.stillBg = still[1], split.stillW = still[2], split.stillH = still[3], split.stillGone = still[4];
	split.stillBack = stillBack, split.stillKey = stillKey, split.bgAny = bgAny, split.stillLoaded = stillLoaded;
	memcpy(split.stillBlk, asideBlk, sizeof(asideBlk));
	memcpy(split.stillPal, asidePal, sizeof(asidePal));
	slide = slideBefore; /* (this frame's sprites measured their own slide, not the real frame's) */
	split.bgDrawn[0] = 0; /* (its picture drawn again into the real one) */
}

/* ---------------------------------------------------------------- cheats */

void emu_cheats_clear(Emu* e) {
	struct mCheatDevice* device = e->core->cheatDevice(e->core);
	if (!device) return;
	/* mCheatDeviceClear only frees the sets: their ROM patches would stay.
	 * Switch each set off (restores ROM patches) and remove it first. (A
	 * hook, the "Enable Code", would also stay patched into the ROM, but
	 * emu_cheats_add leaves hooks out since issue #168.) */
	while (mCheatSetsSize(&device->cheats)) {
		struct mCheatSet* set = *mCheatSetsGetPointer(&device->cheats, mCheatSetsSize(&device->cheats) - 1);
		set->enabled = false;
		mCheatRefresh(device, set);
		mCheatRemoveSet(device, set);
		mCheatSetDeinit(set);
	}
}

/* The next word of a cheat's code (between '+' and spaces) in word, and where
 * to go on from; NULL when there are no more. One too long to be a code is
 * left out. */
static const char* cheat_word(const char* p, char word[20]) {
	for (;;) {
		while (*p == '+' || isspace((unsigned char) *p)) ++p;
		if (!*p) return NULL;
		const char* q = p;
		while (*q && *q != '+' && !isspace((unsigned char) *q)) ++q;
		size_t len = (size_t) (q - p);
		if (len < 20) {
			memcpy(word, p, len);
			word[len] = 0;
			return q;
		}
		p = q;
	}
}

int emu_cheats_add(Emu* e, const char* name, const char* const* codes, int n, int type) {
	struct mCheatDevice* device = e->core->cheatDevice(e->core);
	if (!device) return 0;
	int mtype = type == EMU_CHEAT_CODEBREAKER ? GBA_CHEAT_CODEBREAKER :
	            type == EMU_CHEAT_GAMESHARK ? GBA_CHEAT_GAMESHARK :
	            type == EMU_CHEAT_ACTION_REPLAY ? GBA_CHEAT_PRO_ACTION_REPLAY : GBA_CHEAT_AUTODETECT;
	struct mCheatSet* set = device->createSet(device, name);
	int added = 0;
	for (int c = 0; c < n; ++c) {
		/* hex words between '+' and spaces: "ADDRESS:VALUE" is a line of its
		 * own (mGBA's and VisualBoyAdvance's format: issue #175), the others
		 * go in pairs: 8 + 4 digits is a Code Breaker line, 8 + 8 a
		 * GameShark / AR one */
		if (!cheat_raw_fit(codes[c])) {
			fprintf(stderr, "cheat %s: left out whole, a code in it can't be read: \"%.60s\"\n", name ? name : "", codes[c]);
			continue;
		}
		char first[20] = "", word[20];
		for (const char* p = codes[c]; (p = cheat_word(p, word));) {
			if (strchr(word, ':')) {
				/* (an address outside the GBA's memory is a Code Breaker code
				 * written with a colon, as armGBA takes it: Summon Night -
				 * Swordcraft Story 2's "820001A8:FFFF") */
				unsigned long area = strtoul(word, NULL, 16) >> 24;
				bool cb = (area < 0x2 || area > 0xD) && strlen(word) == 13;
				if (cb) word[8] = ' ';
				if (mCheatAddLine(set, word, cb ? GBA_CHEAT_CODEBREAKER : GBA_CHEAT_VBA)) ++added;
				else fprintf(stderr, "cheat %s: mGBA rejected \"%s\"\n", name ? name : "", word);
				continue;
			}
			if (!first[0]) {
				memcpy(first, word, sizeof(first));
				continue;
			}
			size_t l1 = strlen(first), l2 = strlen(word);
			if (l1 != 8 || (l2 != 4 && l2 != 8) || !cheat_is_hex(first, l1) || !cheat_is_hex(word, l2)) {
				fprintf(stderr, "cheat %s: skipping \"%s %s\"\n", name ? name : "", first, word);
				first[0] = 0;
				continue;
			}
			char line[20];
			snprintf(line, sizeof(line), "%.8s %.8s", first, word);
			first[0] = 0;
			int t = l2 == 4 ? GBA_CHEAT_CODEBREAKER : mtype == GBA_CHEAT_CODEBREAKER ? GBA_CHEAT_AUTODETECT : mtype;
			if (mCheatAddLine(set, line, t)) ++added;
			else fprintf(stderr, "cheat %s: mGBA rejected \"%s\"\n", name ? name : "", line);
		}
	}
	/* Issue #168, GEN-17: an enable or master code ("Enable Code (Must Be On)",
	 * Code Breaker's 1XXXXXXX line, GameShark's and Action Replay's hook
	 * codes) gives the set a hook: mGBA then runs all of the set's codes only
	 * when the game reaches that address, never at the frame's end. A hook
	 * that doesn't fit the ROM (another release's, or a moment the game only
	 * passes once) left every cheat of the file doing nothing. Without it the
	 * codes run at the end of every frame, as they do with the enable code
	 * off; the rest of the enable code (Code Breaker's encryption) still
	 * counts. Measured on 1049 cheats of the suite's games: none worked only
	 * with the hook. */
	if (e->platform == mPLATFORM_GBA) {
		struct GBACheatSet* gset = (struct GBACheatSet*) set;
		if (gset->hook) {
			fprintf(stderr, "cheats (%s): enable code's hook at %08X left out, so they run every frame\n",
			        name ? name : "", (unsigned) gset->hook->address);
			if (--gset->hook->refs == 0) free(gset->hook);
			gset->hook = NULL;
		}
	}
	set->enabled = true;
	mCheatAddSet(device, set);
	/* Codes that change the ROM go in now, not at the end of the next frame:
	 * switching any cheat takes them all out and puts them back, and a game
	 * in the middle of code a cheat added would run that frame without it. */
	if (mCheatPatchListSize(&set->romPatches)) mCheatRefresh(device, set);
	return added;
}

/* ------------------------------------------------------------ widescreen (docs/WIDESCREEN.md)
 *
 * A GBA DS widescreen patch (docs/WIDESCREEN.md) puts a 32-byte marker in the
 * ROM: "GBADS-WIDESCREEN", a version, the aspect ratio's two numbers and the
 * picture's size (284 x 160 for 16:9, 256 x 160 for 16:10, 240 x 180 for 4:3).
 * The game's own picture stays mGBA's 240 x 160; the margins around it come
 * from two more software renderers fed the same writes as the game's, each
 * looking a margin's width to one side: text backgrounds through mGBA's own
 * layer offsets, sprites through their own copy of OAM with the positions
 * moved, affine backgrounds through their reference points moved, windows
 * through their edges moved (a window to the screen's edge reaches the
 * margin's). What the margins show is the game's own drawing past the edge;
 * the patch makes the game draw it properly (scenery loaded that far,
 * sprites not culled at 240). One axis at a time: a wider or a taller
 * picture. Only the game's own core (emu_wide_on); the hidden copies, logos
 * and captures stay 240 x 160. */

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

/* A full screen patch's marker (docs/FULLSCREEN.md), on a 16-byte boundary: "GBADS-FULLSCREEN", then as little-endian
 * words the HUD's BG0CNT, its sprite list, which of its two lists is on; the lists' distance (2 bytes), a version (1), 0 */
bool emu_full_parse(const uint8_t* rom, size_t size, EmuFull* out) {
	memset(out, 0, sizeof(*out));
	for (size_t at = 0; rom && at + 32 <= size; at += 16) {
		const uint8_t* p = rom + at;
		if (p[0] != 'G' || memcmp(p, "GBADS-FULLSCREEN", 16) || p[30] != 1) continue;
		uint32_t w[3];
		for (int i = 0; i < 3; ++i) w[i] = p[16 + i * 4] | p[17 + i * 4] << 8 | p[18 + i * 4] << 16 | (uint32_t) p[19 + i * 4] << 24;
		*out = (EmuFull) { .found = true, .cnt = w[0], .oam = w[1], .set = w[2], .stride = p[28] | p[29] << 8 };
		return true;
	}
	return false;
}

bool emu_full_find(const Emu* e, EmuFull* out) {
	struct GBA* gba = gba_of(e);
	return emu_full_parse(gba ? (const uint8_t*) gba->memory.rom : NULL, gba ? gba->memory.romSize : 0, out);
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
	struct GBA* gba = gba_of(e);
	memset(out, 0, sizeof(*out));
	if (!gba || !gba->memory.rom) return false;
	return emu_wide_parse((const uint8_t*) gba->memory.rom, gba->memory.romSize, out);
}

typedef struct {
	bool installed;
	bool on; /* drawing the margins (installed stays: emu_wide_set off keeps the hooks, idle) */
	struct GBA* gba;
	struct GBAVideoRenderer* main;
	int w, h, mx, my;
	bool vert;                            /* a taller picture, instead of a wider one */
	int d[2];                             /* [0] left / top, [1] right / bottom: what the game has at a column (row) of that renderer, less the column (row) */
	struct GBAVideoSoftwareRenderer ext[2];
	union GBAOAM oam[2];
	uint32_t* buf[2];                     /* their pictures, GBA_W x GBA_H */
	uint32_t* out;                        /* the whole picture, w x h */
	int32_t ref[2][2];                    /* BG2, BG3: X, Y as the game wrote them */
	int16_t pa[2], pb[2], pc[2], pd[2];
	uint16_t (*writeVideoRegister)(struct GBAVideoRenderer*, uint32_t, uint16_t);
	void (*writeVRAM)(struct GBAVideoRenderer*, uint32_t);
	void (*writePalette)(struct GBAVideoRenderer*, uint32_t, uint16_t);
	void (*writeOAM)(struct GBAVideoRenderer*, uint32_t);
	void (*drawScanline)(struct GBAVideoRenderer*, int);
	void (*finishFrame)(struct GBAVideoRenderer*);
	void (*reset)(struct GBAVideoRenderer*);
} Wide;
static Wide wide;

/* a window's edges (start << 8 | end, as WINxH / WINxV) moved by d: an edge at
 * the screen's own edge stays there, so a window across the screen covers the
 * margins too */
static int wide_clamp(int v, int lo, int hi) {
	return v < lo ? lo : v > hi ? hi : v;
}
static uint16_t wide_win(uint16_t v, int d, int lim) {
	int s = v >> 8, e = v & 0xFF;
	if (e > lim) e = lim;
	if (s > e) return v; /* (wrapping round: left as it is) */
	int s2 = s == 0 ? 0 : wide_clamp(s - d, 0, lim);
	int e2 = e >= lim ? lim : wide_clamp(e - d, 0, lim);
	if (s2 >= e2) s2 = e2 = lim; /* (nothing of it in this renderer's view) */
	return (uint16_t) (s2 << 8 | e2);
}

static void wide_ref_write(int k, int bg, int axis) {
	struct GBAVideoRenderer* x = &wide.ext[k].d;
	int i = bg - 2, d = wide.d[k];
	int32_t v = wide.ref[i][axis];
	if (!wide.vert) v += d * (axis ? wide.pc[i] : wide.pa[i]);
	else v += d * (axis ? wide.pd[i] : wide.pb[i]);
	uint32_t a = 0x28 + (uint32_t) i * 0x10 + (uint32_t) axis * 4;
	x->writeVideoRegister(x, a, (uint16_t) (v & 0xFFFF));
	x->writeVideoRegister(x, a + 2, (uint16_t) ((v >> 16) & 0x0FFF));
}

static void wide_ext_reg(int k, uint32_t a, uint16_t v) {
	struct GBAVideoRenderer* x = &wide.ext[k].d;
	if (a >= 0x20 && a < 0x40) {
		int i = (int) (a - 0x20) / 0x10, r = (int) (a & 0xF);
		switch (r) {
		case 0x0: wide.pa[i] = (int16_t) v; break;
		case 0x2: wide.pb[i] = (int16_t) v; break;
		case 0x4: wide.pc[i] = (int16_t) v; break;
		case 0x6: wide.pd[i] = (int16_t) v; break;
		default: {
			int axis = r >= 0xC;
			uint32_t u = (uint32_t) wide.ref[i][axis];
			u = (r & 2) ? (u & 0xFFFF) | ((uint32_t) v << 16) : (u & 0xFFFF0000u) | v;
			wide.ref[i][axis] = (int32_t) (u << 4) >> 4;
			wide_ref_write(k, i + 2, axis);
			return;
		}
		}
		x->writeVideoRegister(x, a, v);
		return;
	}
	if (!wide.vert && (a == 0x40 || a == 0x42)) v = wide_win(v, wide.d[k], GBA_W);
	if (wide.vert && (a == 0x44 || a == 0x46)) v = wide_win(v, wide.d[k], GBA_H);
	x->writeVideoRegister(x, a, v);
}

static void wide_oam_copy(int k, uint32_t i) {
	uint16_t v = wide.gba->video.oam.raw[i];
	if (!wide.vert && (i & 3) == 1) v = (uint16_t) ((v & ~0x1FF) | ((v - wide.d[k]) & 0x1FF));
	if (wide.vert && (i & 3) == 0) v = (uint16_t) ((v & ~0xFF) | ((v - wide.d[k]) & 0xFF));
	wide.oam[k].raw[i] = v;
}

static uint16_t wide_reg(struct GBAVideoRenderer* r, uint32_t a, uint16_t v) {
	uint16_t out = wide.writeVideoRegister(r, a, v);
	/* (the affine copies are the game's; written once, then moved for each) */
	for (int k = 0; k < 2; ++k) {
		if (k && a >= 0x20 && a < 0x40) {
			int i = (int) (a - 0x20) / 0x10, rr = (int) (a & 0xF);
			if (rr >= 0x8) wide_ref_write(1, i + 2, rr >= 0xC);
			else wide.ext[1].d.writeVideoRegister(&wide.ext[1].d, a, v);
			continue;
		}
		wide_ext_reg(k, a, v);
	}
	return out;
}
static void wide_vram(struct GBAVideoRenderer* r, uint32_t a) {
	wide.writeVRAM(r, a);
	for (int k = 0; k < 2; ++k) wide.ext[k].d.writeVRAM(&wide.ext[k].d, a);
}
static void wide_palette(struct GBAVideoRenderer* r, uint32_t a, uint16_t v) {
	wide.writePalette(r, a, v);
	for (int k = 0; k < 2; ++k) wide.ext[k].d.writePalette(&wide.ext[k].d, a, v);
}
static void wide_oam(struct GBAVideoRenderer* r, uint32_t i) {
	wide.writeOAM(r, i);
	for (int k = 0; k < 2; ++k) {
		wide_oam_copy(k, i & 511);
		wide.ext[k].d.writeOAM(&wide.ext[k].d, i);
	}
}
static void wide_draw(struct GBAVideoRenderer* r, int y) {
	wide.drawScanline(r, y);
	for (int k = 0; wide.on && k < 2; ++k) {
		/* the top margin's renderer is needed only for its rows; each
		 * frame starts it again (finishFrame) */
		if (wide.vert && k == 0 && y >= wide.my) continue;
		struct GBAVideoRenderer* x = &wide.ext[k].d;
		for (int i = 0; i < 4; ++i) x->disableBG[i] = r->disableBG[i]; /* (a HUD moved off the game: off the margins too) */
		x->disableOBJ = r->disableOBJ;
		x->drawScanline(x, y);
	}
}
static void wide_finish(struct GBAVideoRenderer* r) {
	wide.finishFrame(r);
	for (int k = 0; k < 2; ++k) wide.ext[k].d.finishFrame(&wide.ext[k].d);
}

/* mGBA's layer offsets for text backgrounds (reset clears them) */
static void wide_offsets(void) {
	for (int k = 0; k < 2; ++k) {
		for (int i = 0; i < 4; ++i) {
			wide.ext[k].bg[i].offsetX = wide.vert ? 0 : (int16_t) -wide.d[k];
			wide.ext[k].bg[i].offsetY = wide.vert ? (int16_t) -wide.d[k] : 0;
		}
	}
}

/* the margins' renderers take on the video state as it is now */
static void wide_resync(Emu* e) {
	struct GBA* gba = gba_of(e);
	if (!gba || !wide.installed || gba != wide.gba) return;
	for (int k = 0; k < 2; ++k) {
		struct GBAVideoRenderer* x = &wide.ext[k].d;
		x->reset(x);
	}
	wide_offsets();
	for (uint32_t a = 0; a <= 0x56; a += 2) {
		uint16_t v = gba->memory.io[a >> 1];
		for (int k = 0; k < 2; ++k) {
			if (k && a >= 0x20 && a < 0x40) {
				int i = (int) (a - 0x20) / 0x10, rr = (int) (a & 0xF);
				if (rr >= 0x8) wide_ref_write(1, i + 2, rr >= 0xC);
				else wide.ext[1].d.writeVideoRegister(&wide.ext[1].d, a, v);
				continue;
			}
			wide_ext_reg(k, a, v);
		}
	}
	for (int k = 0; k < 2; ++k) {
		struct GBAVideoRenderer* x = &wide.ext[k].d;
		for (uint32_t a = 0; a < 0x400; a += 2) x->writePalette(x, a, gba->video.palette[a >> 1]);
		for (uint32_t i = 0; i < 512; ++i) wide_oam_copy(k, i), x->writeOAM(x, i);
		wide.ext[k].oamDirty = true;
	}
}
static void wide_reset(struct GBAVideoRenderer* r) {
	wide.reset(r);
	for (int k = 0; k < 2; ++k) wide.ext[k].d.reset(&wide.ext[k].d);
	wide_offsets();
}

/* the picture's size and the margins' looks (the hooks as they are) */
static bool wide_size(const EmuWide* w) {
	uint32_t* out = calloc((size_t) w->w * (size_t) w->h, sizeof(uint32_t));
	if (!out) return false;
	free(wide.out);
	wide.out = out;
	wide.w = w->w, wide.h = w->h;
	wide.mx = (w->w - GBA_W) / 2, wide.my = (w->h - GBA_H) / 2;
	wide.vert = wide.my > 0;
	int m = wide.vert ? wide.my : wide.mx;
	wide.d[0] = -m, wide.d[1] = m;
	return true;
}

bool emu_wide_on(Emu* e, const EmuWide* w) {
	struct GBA* gba = gba_of(e);
	struct GBAVideoRenderer* r = gba ? gba->video.renderer : NULL;
	if (!r || wide.installed || !w || !w->found || e->gbBorder) return false;
	memset(&wide, 0, sizeof(wide));
	for (int k = 0; k < 2; ++k) wide.buf[k] = calloc(GBA_W * GBA_H, sizeof(uint32_t));
	if (!wide.buf[0] || !wide.buf[1] || !wide_size(w)) {
		free(wide.out), free(wide.buf[0]), free(wide.buf[1]);
		memset(&wide, 0, sizeof(wide));
		return false;
	}
	int m = wide.vert ? wide.my : wide.mx;
	for (int k = 0; k < 2; ++k) {
		GBAVideoSoftwareRendererCreate(&wide.ext[k]);
		wide.ext[k].outputBuffer = (mColor*) wide.buf[k];
		wide.ext[k].outputBufferStride = GBA_W;
		struct GBAVideoRenderer* x = &wide.ext[k].d;
		x->palette = gba->video.palette;
		x->vram = gba->video.vram;
		x->oam = &wide.oam[k];
		x->cache = NULL;
		x->init(x);
	}
	wide.gba = gba;
	wide.main = r;
	wide.writeVideoRegister = r->writeVideoRegister, r->writeVideoRegister = wide_reg;
	wide.writeVRAM = r->writeVRAM, r->writeVRAM = wide_vram;
	wide.writePalette = r->writePalette, r->writePalette = wide_palette;
	wide.writeOAM = r->writeOAM, r->writeOAM = wide_oam;
	wide.drawScanline = r->drawScanline, r->drawScanline = wide_draw;
	wide.finishFrame = r->finishFrame, r->finishFrame = wide_finish;
	wide.reset = r->reset, r->reset = wide_reset;
	wide.installed = wide.on = true;
	wide_resync(e);
	fprintf(stderr, "widescreen: %d:%d, %d x %d (margins %d)\n", w->num, w->den, w->w, w->h, m);
	return true;
}

bool emu_wide_set(Emu* e, const EmuWide* w) {
	bool want = w && w->found;
	if (!wide.installed) return want ? emu_wide_on(e, w) : true;
	struct GBA* gba = gba_of(e);
	if (!gba || gba != wide.gba) return false;
	if (!want) {
		wide.on = false;
		fprintf(stderr, "widescreen: off\n");
		return true;
	}
	if (!wide_size(w)) return false;
	wide.on = true;
	wide_resync(e); /* (the margins' renderers looking their new width from here) */
	fprintf(stderr, "widescreen: %d:%d, %d x %d (margins %d)\n", w->num, w->den, w->w, w->h, wide.vert ? wide.my : wide.mx);
	return true;
}

bool emu_wide_active(void) {
	return wide.installed && wide.on;
}
int emu_wide_w(void) {
	return emu_wide_active() ? wide.w : GBA_W;
}
int emu_wide_h(void) {
	return emu_wide_active() ? wide.h : GBA_H;
}

const uint32_t* emu_wide_compose(const uint32_t* centre) {
	if (!emu_wide_active()) return centre;
	int W = wide.w;
	if (!wide.vert) {
		int m = wide.mx;
		for (int y = 0; y < GBA_H; ++y) {
			uint32_t* o = wide.out + (size_t) y * (size_t) W;
			memcpy(o, wide.buf[0] + y * GBA_W, (size_t) m * 4);
			memcpy(o + m, centre + y * GBA_W, GBA_W * 4);
			memcpy(o + m + GBA_W, wide.buf[1] + y * GBA_W + GBA_W - m, (size_t) m * 4);
		}
	} else {
		int m = wide.my;
		memcpy(wide.out, wide.buf[0], (size_t) m * GBA_W * 4);
		memcpy(wide.out + (size_t) m * GBA_W, centre, GBA_W * GBA_H * 4);
		memcpy(wide.out + (size_t) (m + GBA_H) * GBA_W, wide.buf[1] + (GBA_H - m) * GBA_W, (size_t) m * GBA_W * 4);
	}
	return wide.out;
}

static void wide_release(Emu* e) {
	struct GBA* gba = gba_of(e);
	if (!gba || !wide.installed || gba != wide.gba) return;
	for (int k = 0; k < 2; ++k) wide.ext[k].d.deinit(&wide.ext[k].d);
	free(wide.out), free(wide.buf[0]), free(wide.buf[1]);
	memset(&wide, 0, sizeof(wide));
}
