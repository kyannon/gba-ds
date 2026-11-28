/* The second-screen module's reference driver (discussion #75): a game run
 * through the module alone, with no SDL and none of the app, the way a
 * libretro core will run it. It replays a trace of the app's calls into the
 * module (GBADS_MODULE_TRACE: second.c's second_trace_begin) and writes what
 * the screens show at each of its screenshots, through the same trace code:
 *
 *   second-driver ROM TRACE_DIR OUT_DIR [SAVE]
 *
 * The game is opened as the app opens it: with a battery save (OUT_DIR/game.sav,
 * a copy of SAVE when given: the one the app started with) and
 * profile_set_rom (a known colour patch's colours).
 * OUT_DIR gets its own trace.txt and NAME.second / NAME.game files;
 * tools/regress.py's "driver" cases check that they're byte for byte the
 * app's. A core's frame is this file's loop: second_frame_start, the game's
 * frame through second_run_frame, second_step, and the picture second_shown
 * names; at a state load second_jump, second_state_loaded, second_new_subject.
 *
 * Its hooks: present / presentGba / presentHud / presentCombat do nothing
 * (the trace keeps the pictures; a core would put them in its frame), the
 * logo is the one logo.c extracts from the ROM (the app's own, scraped or
 * extracted logo as its logos folder has it; with none of the player's own,
 * the same picture), hasCombat says whether the profile has a fights'
 * picture (the app makes a place for it then).
 *
 * GBADS_DRIVER_SERIALIZE=1 also saves the game's state and loads it back in
 * memory after every frame (emu_state_save_mem / emu_state_load_mem, a
 * core's retro_serialize / retro_unserialize): the pictures must still be the
 * app's. =2 also checks its size and loads it again from a buffer of the
 * largest size, zeros after the state (emu_state_max_size,
 * second_state_max_size: a frontend that sizes its buffer once), and at the
 * close checks that states without metadata made a second apart are the same
 * bytes (emu_state_save_mem_no_metadata).
 * GBADS_DRIVER_SAVE_MEM=1 gives the game its battery save in memory
 * (emu_save_memory, a core's RETRO_MEMORY_SAVE_RAM) instead of a file.
 * GBADS_DRIVER_LOAD_MEM=1 loads the trace's states in mGBA's format from their
 * bytes (emu_state_load_mem, a core's retro_unserialize) and traces them with
 * second_trace_state_mem; RetroArch's files are loaded from the file still.
 * GBADS_DRIVER_PENDING_CHECK=1 saves the block right after each load, before
 * the next second_frame_start puts it back (RetroArch's run-ahead and rewind
 * save after every frame): it must be the loaded block, as it is. */
#include "../src/second.h"
#include "../src/hud.h"
#include "../src/logo.h"
#include "../src/toggle.h"
#include <mgba/flags.h>
#include <mgba/core/core.h>
#include <mgba/core/serialize.h>
#include <mgba-util/vfs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "../src/stb_image.h"
#pragma GCC diagnostic pop

static Emu emu;
static Config cfg;
static const char* romPath;
static const char* outDir;
static unsigned char* logoPx;
static int logoW, logoH;
static bool logoTried;

static void d_present(const uint32_t* px) { (void) px; }
static void d_present_gba(const uint32_t* px) { (void) px; }
static void d_present_hud(const uint32_t* px) { (void) px; }
static void d_present_combat(const uint32_t* px) { (void) px; }
static bool d_has_combat(void) { return hud.combatProf != NULL; }
static void d_save_bmp(const uint32_t* px, int w, int h, const char* path) { (void) px, (void) w, (void) h, (void) path; }

static bool d_logo_load(LogoPic* p, int* sub) {
	*sub = 1;
	if (!logoTried) {
		logoTried = true;
		char png[800];
		snprintf(png, sizeof(png), "%s/logo.png", outDir);
		int n;
		if (logo_extract(romPath, emu.gameCode, png)) logoPx = stbi_load(png, &logoW, &logoH, &n, 4);
	}
	if (!logoPx) return false;
	p->px = logoPx, p->w = logoW, p->h = logoH, p->pitch = logoW * 4, p->own = NULL;
	return true;
}
static void d_logo_free(LogoPic* p) { (void) p; }

static void* read_file(const char* dir, const char* name, size_t* n) {
	char path[900];
	snprintf(path, sizeof(path), "%s%s%s", dir ? dir : "", dir ? "/" : "", name); /* (dir NULL: name as it is) */
	FILE* f = fopen(path, "rb");
	if (!f) return NULL;
	fseek(f, 0, SEEK_END);
	long len = ftell(f);
	fseek(f, 0, SEEK_SET);
	void* b = len > 0 ? malloc((size_t) len) : NULL;
	if (b && fread(b, 1, (size_t) len, f) != (size_t) len) free(b), b = NULL;
	fclose(f);
	if (n) *n = b ? (size_t) len : 0;
	return b;
}

/* GBADS_DRIVER_SERIALIZE: the game's state saved and loaded back in memory, with the
 * second screen's block inside as a core's retro_serialize keeps it (it must come out
 * of the bytes as it went in); padded (=2): the block within second_state_max_size,
 * the state within emu_state_max_size for that block's size (so within it for the
 * largest block too), then loaded again from a zeroed buffer of the largest size, as
 * a frontend that sizes its buffer once passes it */
static bool state_through_memory(int lineNo, bool padded) {
	size_t sn, bn = 0, en = 0;
	void* block = second_state_save(&bn);
	uint8_t* st = emu_state_save_mem(&emu, block, bn, &sn);
	void* back = st ? emu_state_mem_get_extra(&emu, st, sn, &en) : NULL;
	bool ok = st && (!block || (en == bn && !memcmp(back, block, bn))) && emu_state_load_mem(&emu, st, sn);
	free(back);
	if (ok && padded) {
		size_t blockMax = second_state_max_size(), max = emu_state_max_size(&emu, blockMax), most = emu_state_max_size(&emu, bn);
		uint8_t* pad = bn <= blockMax && sn <= most ? calloc(1, max) : NULL;
		if (bn > blockMax || sn > most)
			fprintf(stderr, "second-driver: line %d: a state of %zu bytes with a block of %zu, the largest %zu and %zu\n", lineNo, sn, bn, most, blockMax);
		back = pad ? emu_state_mem_get_extra(&emu, memcpy(pad, st, sn), max, &en) : NULL;
		ok = pad && (!block || (en == bn && !memcmp(back, block, bn))) && emu_state_load_mem(&emu, pad, max);
		free(pad), free(back);
	}
	free(st), free(block);
	return ok;
}

/* the size of a state's item of mGBA's extra data (0: none), its first 8 bytes in *v */
static int32_t state_item(const uint8_t* st, size_t n, enum mStateExtdataTag tag, uint64_t* v) {
	struct VFile* vf = VFileFromConstMemory(st, n);
	struct mStateExtdata ext;
	struct mStateExtdataItem item = { 0 };
	mStateExtdataInit(&ext);
	if (vf && mCoreExtractExtdata(emu.core, vf, &ext)) mStateExtdataGet(&ext, tag, &item);
	int32_t size = item.data ? item.size : 0;
	*v = 0;
	if (size >= 8) memcpy(v, item.data, 8);
	mStateExtdataDeinit(&ext);
	if (vf) vf->close(vf);
	return size;
}

/* GBADS_DRIVER_SERIALIZE=2, once: at one moment, two states without metadata made a
 * second apart are the same bytes (a core's run-ahead and netplay states: RetroArch
 * compares their CRCs between players) and have neither item; emu_state_save_mem's
 * carry when each was made; all fit emu_state_max_size; one without metadata gives
 * its block back and loads */
static bool states_without_metadata(int lineNo) {
	size_t bn = 0, en = 0, n[4] = { 0 };
	void* block = second_state_save(&bn);
	uint8_t* st[4];
	st[0] = emu_state_save_mem(&emu, block, bn, &n[0]);
	st[1] = emu_state_save_mem_no_metadata(&emu, block, bn, &n[1]);
	sleep(1);
	st[2] = emu_state_save_mem(&emu, block, bn, &n[2]);
	st[3] = emu_state_save_mem_no_metadata(&emu, block, bn, &n[3]);
	size_t max = emu_state_max_size(&emu, bn);
	uint64_t t0, t2, v;
	void* back = NULL;
	const char* why = NULL;
	if (!st[0] || !st[1] || !st[2] || !st[3]) why = "a state wasn't made";
	else if (n[0] > max || n[1] > max || n[2] > max || n[3] > max) why = "a state is larger than emu_state_max_size";
	else if (n[1] != n[3] || memcmp(st[1], st[3], n[1])) why = "two states without metadata a second apart differ";
	else if (state_item(st[1], n[1], EXTDATA_META_TIME, &v) || state_item(st[1], n[1], EXTDATA_META_CREATOR, &v)) why = "a state without metadata has some";
	else if (state_item(st[0], n[0], EXTDATA_META_TIME, &t0) != 8 || state_item(st[2], n[2], EXTDATA_META_TIME, &t2) != 8 || t2 < t0 + 1000000)
		why = "emu_state_save_mem's states don't carry when they were made";
	else if (!(back = emu_state_mem_get_extra(&emu, st[1], n[1], &en)) || en != bn || memcmp(back, block, bn) || !emu_state_load_mem(&emu, st[1], n[1]))
		why = "a state without metadata didn't go through memory";
	if (why) fprintf(stderr, "second-driver: line %d: %s\n", lineNo, why);
	for (int i = 0; i < 4; ++i) free(st[i]);
	free(block), free(back);
	return !why;
}

/* GBADS_DRIVER_PENDING_CHECK: the block second_state_save gives right after a load is
 * the loaded one (loaded, n bytes; NULL: none) */
static bool pending_block_saved(const void* loaded, size_t n) {
	size_t m = 0;
	void* got = second_state_save(&m);
	bool ok = m == n && (loaded ? got && !memcmp(got, loaded, n) : !got);
	free(got);
	return ok;
}

int main(int argc, char** argv) {
	if (argc != 4 && argc != 5) {
		fprintf(stderr, "usage: %s ROM TRACE_DIR OUT_DIR [SAVE]\n", argv[0]);
		return 2;
	}
	romPath = argv[1], outDir = argv[3];
	const char* traceDir = argv[2];
	mkdir(outDir, 0755);
	char path[900];
	snprintf(path, sizeof(path), "%s/trace.txt", traceDir);
	FILE* t = fopen(path, "r");
	if (!t) {
		fprintf(stderr, "second-driver: no trace %s\n", path);
		return 2;
	}
	char save[900];
	snprintf(save, sizeof(save), "%s/game.sav", outDir);
	remove(save);
	if (argc == 5) {
		size_t n;
		void* b = read_file(NULL, argv[4], &n);
		FILE* f = b ? fopen(save, "wb") : NULL;
		if (f) fwrite(b, 1, n, f), fclose(f);
		free(b);
	}
	/* GBADS_DRIVER_SAVE_MEM=1: the battery save in memory instead (emu_save_memory, a
	 * core's RETRO_MEMORY_SAVE_RAM), loaded from SAVE */
	static uint8_t saveMem[0x20000]; /* (GBA_SIZE_FLASH1M: 128 KB) */
	bool inMemory = getenv("GBADS_DRIVER_SAVE_MEM") && atoi(getenv("GBADS_DRIVER_SAVE_MEM"));
	if (inMemory) {
		memset(saveMem, 0xFF, sizeof(saveMem));
		size_t n = 0;
		void* b = argc == 5 ? read_file(NULL, argv[4], &n) : NULL;
		if (b) memcpy(saveMem, b, n < sizeof(saveMem) ? n : sizeof(saveMem));
		free(b);
	}
	profile_set_rom(NULL, 0);
	if (!emu_open(&emu, romPath, inMemory ? NULL : save, false) || (inMemory && !emu_save_memory(&emu, saveMem, sizeof(saveMem)))) {
		fprintf(stderr, "second-driver: can't open %s\n", romPath);
		return 2;
	}
	profile_set_rom(emu.gameCode, emu.romCrc);
	/* exact runs: the captures, logo extraction and the profiles' workers on
	 * this thread (a trace is only replayed exactly so; emu_sync_work) */
	emu_set_sync_work(true);
	/* what the module reads from the host, set once per game */
	sec.emu = &emu, sec.cfg = &cfg, sec.debug = getenv("GBADS_DEBUG") != NULL, sec.romPath = romPath;
	sec.hooks = (SecondHooks) { d_present, d_present_gba, d_logo_load, d_logo_free };
	hud.hooks = (HudHooks) { d_present_hud, d_present_combat, d_has_combat, d_save_bmp };
	if (!second_trace_begin(outDir)) {
		fprintf(stderr, "second-driver: can't write into %s\n", outDir);
		return 2;
	}
	char line[1024];
	int lineNo = 0, bad = 0;
	int serialize = getenv("GBADS_DRIVER_SERIALIZE") ? atoi(getenv("GBADS_DRIVER_SERIALIZE")) : 0;
	bool metadataChecked = false;
	bool loadMem = getenv("GBADS_DRIVER_LOAD_MEM") && atoi(getenv("GBADS_DRIVER_LOAD_MEM"));
	bool pendingCheck = getenv("GBADS_DRIVER_PENDING_CHECK") && atoi(getenv("GBADS_DRIVER_PENDING_CHECK"));
	while (fgets(line, sizeof(line), t)) {
		++lineNo;
		line[strcspn(line, "\n")] = 0;
		char a[260], b[260];
		unsigned x;
		int s;
		unsigned long long fr;
		size_t n;
		if (!strcmp(line, "frame_start")) second_frame_start();
		else if (sscanf(line, "run %x", &x) == 1) {
			second_run_frame(x);
			if (serialize && !state_through_memory(lineNo, serialize >= 2)) {
				fprintf(stderr, "second-driver: line %d: the state didn't go through memory\n", lineNo);
				++bad;
			}
		}
		else if (sscanf(line, "step %d %llu", &s, &fr) == 2) sec.frame = fr, second_step(s); /* (the frame count is the host's) */
		else if (!strcmp(line, "new_subject")) second_new_subject();
		else if (!strcmp(line, "jump")) second_jump();
		else if (sscanf(line, "loaded %259s %259s %zu", a, b, &n) == 3) {
			/* (the file the app loaded, loaded the same way; else the snapshot) */
			bool ok;
			void* mem = NULL;
			size_t mn = 0;
			if (strstr(a, ".ss")) {
				snprintf(path, sizeof(path), "%s/%s", traceDir, a);
				if (loadMem && emu_state_file_kind(&emu, path, NULL) == STATE_FILE_MGBA) mem = read_file(NULL, path, &mn);
				ok = mem ? emu_state_load_mem(&emu, mem, mn) : emu_state_load_file(&emu, path);
			} else {
				size_t sn;
				void* st = read_file(traceDir, a, &sn);
				ok = st && sn == emu_state_size(&emu) && emu_state_load(&emu, st);
				free(st);
			}
			if (!ok) {
				fprintf(stderr, "second-driver: line %d: the state %s didn't load\n", lineNo, a);
				++bad;
			}
			if (ok && mem) second_trace_state_mem(mem, mn); /* (as a core's retro_unserialize will) */
			else if (ok && strstr(a, ".ss")) second_trace_state_file(path); /* (as the app's state_load does) */
			free(mem);
			uint8_t* block = strcmp(b, "-") ? read_file(traceDir, b, NULL) : NULL;
			size_t bn = block ? n : 0;
			void* kept = pendingCheck && block ? malloc(bn) : NULL;
			if (kept) memcpy(kept, block, bn);
			second_state_loaded(block, bn); /* (taken over) */
			if (pendingCheck && !pending_block_saved(kept, bn)) {
				fprintf(stderr, "second-driver: line %d: a state saved before the next frame doesn't hold the loaded block\n", lineNo);
				++bad;
			}
			free(kept);
		} else if (sscanf(line, "open %4s %d %259s %zu", a, &s, b, &n) == 4) {
			if (!strcmp(a, "-")) a[0] = 0; /* (a Game Boy game: no code) */
			size_t cn;
			void* c = read_file(traceDir, b, &cn);
			if (!c || cn != sizeof(cfg) || n != sizeof(cfg)) {
				fprintf(stderr, "second-driver: line %d: settings %s are %zu bytes, this build's are %zu\n", lineNo, b, cn, sizeof(cfg));
				return 1;
			}
			memcpy(&cfg, c, sizeof(cfg));
			free(c);
			second_open(romPath, a, s);
		} else if (!strcmp(line, "drop")) second_drop();
		else if (!strcmp(line, "close")) {
			if (serialize >= 2 && !metadataChecked) metadataChecked = true, bad += !states_without_metadata(lineNo);
			second_close();
		}
		else if (!strcmp(line, "game_start")) second_game_start();
		else if (!strcmp(line, "toggle_press")) toggle_press();
		else if (!strcmp(line, "restarted")) emu_reset(&emu), second_restarted(); /* (the app reset the game, then second_jump: traced before this) */
		else if (!strcmp(line, "logo_changed")) second_logo_changed();
		else if (!strcmp(line, "loop_start")) second_loop_start();
		else if (sscanf(line, "shot %259s", a) == 1) second_trace_shot(a);
		else {
			fprintf(stderr, "second-driver: line %d not understood: %s\n", lineNo, line);
			++bad;
		}
	}
	fclose(t);
	if (serialize >= 2 && !metadataChecked) bad += !states_without_metadata(lineNo); /* (a trace with no close) */
	emu_close(&emu);
	free(logoPx);
	printf("second-driver: %d lines replayed%s\n", lineNo, bad ? " (with errors)" : "");
	return bad ? 1 : 0;
}
