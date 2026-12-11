/* `make module-check`: the second-screen module (second.c, hud.c, twins.c,
 * toggle.c, workers.c, rgba.c) and the core it runs on (emu.c, mapcap.c,
 * profiles.c, logo.c...) built with no SDL include path and linked with no
 * SDL library, so they stay what a libretro core can compile (discussion
 * #75). This program only has to build: it takes the address of every call a
 * core makes (second.h's first section, emu.c's for its states and battery
 * save in memory, profiles_shutdown and second_trace_state_mem), so none of
 * them can go missing. It also checks the largest block second_state_max_size
 * gives room for, that profiles_shutdown can be called with nothing running,
 * twice, the logo's file name, that the logo queue runs again after
 * logo_shutdown, what second_state_save gives after a load, that a block
 * second_close finds still waiting isn't the next game's, that
 * emu_frame_aside leaves the HUD split's state for the next frame, and that
 * the rewind buffer gives every state back when states come faster than
 * mGBA's rewind thread (third_party/mgba-patches/rewind-pending-diff.patch). */
#include "../src/second.h"
#include "../src/hud.h"
#include "../src/toggle.h"
#include "../src/twins.h"
#include "../src/workers.h"
#include "../src/rgba.h"
#include "../src/clamp.h"
#include "../src/logo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifdef SDL_h_
#error "SDL reached the second-screen module"
#endif

/* A ROM written to TMPDIR and opened (and removed again): it turns the screen
 * on and waits (DISPCNT 0, then b .). */
static bool test_rom_open(Emu* e) {
	static const uint32_t code[] = { 0xE3A00301, 0xE3A01000, 0xE1C010B0, 0xEAFFFFFE }; /* mov r0, #0x4000000; mov r1, #0; strh r1, [r0]; b . */
	uint8_t rom[0x200] = { 0x2E, 0x00, 0x00, 0xEA }; /* b 0x080000C0 */
	char path[600];
	const char* tmp = getenv("TMPDIR");
	rom[0xB2] = 0x96;
	for (size_t i = 0; i < sizeof(code) / sizeof(code[0]); ++i)
		for (int b = 0; b < 4; ++b) rom[0xC0 + i * 4 + b] = (uint8_t) (code[i] >> (8 * b));
	snprintf(path, sizeof(path), "%s/gbads-module-check-%d.gba", tmp && tmp[0] ? tmp : "/tmp", (int) getpid());
	FILE* f = fopen(path, "wb");
	bool wrote = f && fwrite(rom, 1, sizeof(rom), f) == sizeof(rom);
	if (f) wrote &= !fclose(f);
	bool opened = wrote && emu_open(e, path, NULL, false);
	remove(path);
	return opened;
}

/* emu_frame_aside on a game with the HUD split and its band on: a grab
 * asked for isn't done into its buffer, and the next emu_frame does all of
 * it; the band's rows and Emu.frames are as before. NULL, or what went
 * wrong. */
static const char* aside_check(void) {
	static uint32_t hudPx[GBA_W * GBA_H], grab[GBA_W * GBA_H];
	static Emu e;
	if (!test_rom_open(&e)) return "a test ROM didn't run";
	const char* why = NULL;
	int y0, y1;
	emu_hud_split(&e, true, 1, NULL, 0, hudPx);
	emu_frame(&e, 0); /* (the first frame starts part way down the screen) */
	emu_hud_band(true, false, false); /* (no rows yet: 0, -1) */
	for (int i = 0; i < GBA_W * GBA_H; ++i) grab[i] = 0x12345678;
	emu_hud_grab(&e, 1, grab);
	emu_write16(&e, 0x05000000, 0x001F); /* (a new backdrop colour: every line drawn again) */
	unsigned long frames = e.frames;
	emu_frame_aside(&e, 0);
	bool rows = emu_hud_band_rows(&y0, &y1) || y0 || y1 != -1;
	if (e.frames != frames) why = "counted in Emu.frames";
	else if (emu_hud_grabbed() || grab[0] != 0x12345678) why = "did the grab asked for the next frame";
	else if (rows) why = "changed the band's last rows";
	else {
		emu_frame(&e, 0);
		if (!emu_hud_grabbed() || grab[0] == 0x12345678 || grab[GBA_W * GBA_H - 1] == 0x12345678) why = "left no grab, or not all of it, for the next frame";
	}
	emu_hud_band(false, false, false);
	emu_hud_split(&e, false, 0, NULL, 0, hudPx);
	emu_close(&e);
	return why;
}

/* The rewind buffer (issue #156), with states added one straight after another,
 * so that mGBA's rewind thread has often not made the last one's diff when the
 * next arrives, or when the rewinding starts: each step back still gives the
 * state before. Each state has its own value in the game's RAM. Back some of the
 * way, on again, then all the way. (Stock mGBA, MGBA_PATCHES=0, fails this.)
 * NULL, or what went wrong. */
#define REWIND_N 48
#define REWIND_RAM 0x02000000
static const char* rewind_check(void) {
	static Emu e;
	static char why[160];
	uint32_t want[REWIND_N];
	int n = 0;
	uint32_t next = 0;
	if (!test_rom_open(&e)) return "a test ROM didn't run";
	why[0] = 0;
	emu_frame(&e, 0);
	emu_rewind_init(&e, REWIND_N);
	for (int round = 0; round < 8 && !why[0]; ++round) {
		while (n < REWIND_N) {
			want[n] = ++next * 0x9E3779B9u;
			emu_write32(&e, REWIND_RAM, want[n++]);
			emu_rewind_append(&e);
		}
		int keep = round == 7 ? 1 : REWIND_N / 2;
		while (n > keep) {
			bool ok = emu_rewind_step(&e);
			uint32_t got = emu_read32(&e, REWIND_RAM);
			--n;
			if (!ok || got != want[n - 1]) {
				snprintf(why, sizeof(why), "round %d, back to state %d of %d: %s (RAM %08x, not %08x)", round + 1, n, REWIND_N,
				         ok ? "another state" : "nothing left", got, want[n - 1]);
				break;
			}
		}
	}
	if (!why[0] && emu_rewind_step(&e)) snprintf(why, sizeof(why), "goes back further than its first state");
	emu_close(&e); /* (and the rewind buffer with it) */
	return why[0] ? why : NULL;
}

static uint8_t* title_block(const char* code, size_t* n) {
	uint32_t v[] = { 1, 4 + GBA_W * 4, 1, 0xFF012345 }; /* version, TITL size, rows, first pixel */
	*n = 12 + 8 + v[1];
	uint8_t* b = calloc(1, *n);
	if (!b) return NULL;
	memcpy(b, "GDS2", 4), memcpy(b + 4, &v[0], 4), memcpy(b + 8, code, 4);
	memcpy(b + 12, "TITL", 4), memcpy(b + 16, &v[1], sizeof(v) - 4);
	return b;
}

int main(void) {
	const void* calls[] = {
		(const void*) second_open, (const void*) second_switch, (const void*) second_drop, (const void*) second_step, (const void*) second_close,
		(const void*) second_new_subject, (const void*) second_state_save, (const void*) second_state_load,
		(const void*) second_state_max_size,
		(const void*) second_idle_picture, (const void*) logo_draw,
		(const void*) second_run_frame, (const void*) second_game_pieces, (const void*) emu_frame_aside, (const void*) second_frame_start,
		(const void*) second_shown, (const void*) second_jump, (const void*) second_state_loaded,
		(const void*) second_restarted, (const void*) second_logo_changed, (const void*) second_game_start,
		(const void*) second_loop_start, (const void*) emu_set_sync_work,
		(const void*) emu_state_save_mem, (const void*) emu_state_load_mem, (const void*) emu_state_mem_get_extra,
		(const void*) emu_state_save_mem_no_metadata, (const void*) emu_state_load_mem_through, (const void*) emu_state_max_size,
		(const void*) emu_save_memory, (const void*) emu_save_memory_size, (const void*) emu_save_clock_size,
		(const void*) profiles_shutdown, (const void*) second_trace_state_mem,
		(const void*) logo_mod_crc, (const void*) logo_cache_path,
	};
	/* the synchronous-work setting (checklist item 4): off unless GBADS_SYNC says so, then
	 * as a core sets it */
	const char* env = getenv("GBADS_SYNC");
	bool want = env && atoi(env);
	if (emu_sync_work() != want) {
		printf("module-check: emu_sync_work() is %d with GBADS_SYNC=%s\n", emu_sync_work(), env ? env : "(unset)");
		return 1;
	}
	emu_set_sync_work(true);
	bool on = emu_sync_work();
	emu_set_sync_work(false);
	if (!on || emu_sync_work()) {
		printf("module-check: emu_set_sync_work doesn't take\n");
		return 1;
	}
	/* the sections one block can hold together: MAP or SNAP (second_state_save
	 * writes MAP only without a snap profile, SNAP only with one), TITL, HELD,
	 * HNUM, CARD, HUDP */
	size_t rest = 12 + (8 + 4 + GBA_W * 32 * 4) + (8 + 4 + GBA_W * GBA_H * 4) + (8 + 8 + GBA_W * GBA_H * 4) +
	              (8 + 4 + sizeof(hud.cardBest)) + (8 + sizeof(hud.hudPx));
	size_t withMap = rest + 8 + 16 + (size_t) GBA_W * GBA_H * 4 * MAP_MAX_FRAMES, withSnap = rest + 8 + sizeof(sec.snapShown);
	if (second_state_max_size() < withMap || second_state_max_size() < withSnap) {
		printf("module-check: second_state_max_size() is %zu, a block can be %zu bytes (MAP) or %zu (SNAP)\n", second_state_max_size(), withMap, withSnap);
		return 1;
	}
	/* the profiles' workers joined with none started, and again (a core's
	 * retro_deinit after second_close) */
	profiles_shutdown();
	profiles_shutdown();
	/* the logo's file name, as the game list names it (rev: the revision of
	 * the recipe the ROM plays with, a known mod's own if it has one, at its
	 * end) */
	static const struct {
		const char* code;
		uint32_t romCrc, fileCrc;
		const char* key;
		bool rev;
	} names[] = {
		{ "AE7E", 0, 0x12345678, "AE7E", true },
		{ "AZLE", 0xabd1a38b, 0x12345678, "AZLE-ABD1A38B", true }, /* (a known mod, GEN-20) */
		{ "BPRE", 0, 0x12345678, "BPRE-12345678", false },         /* (logoPerRom: per ROM file) */
		{ "BPRE", 0, 0, "BPRE", true },                            /* (its file's CRC32 not known) */
		{ "BPPE", 0x58c582ac, 0x12345678, "BPPE-58C582AC", true }, /* (a known mod with a recipe of its own) */
	};
	for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i) {
		const MapProfile* p = profile_find(names[i].code);
		char got[64], want[64];
		logo_cache_path("D", names[i].code, names[i].romCrc, names[i].fileCrc, got, sizeof(got));
		const LogoSpec* spec = profile_logo_spec(p, names[i].romCrc);
		if (names[i].rev && spec && spec->rev) snprintf(want, sizeof(want), "D/logos/%s-r%d.png", names[i].key, spec->rev);
		else snprintf(want, sizeof(want), "D/logos/%s.png", names[i].key);
		if (strcmp(got, want)) {
			printf("module-check: logo_cache_path for %s %08x %08x is %s, not %s\n", names[i].code, names[i].romCrc,
			       names[i].fileCrc, got, want);
			return 1;
		}
	}
	if (logo_mod_crc("AZLE", 0xabd1a38b) != 0xabd1a38b || logo_mod_crc("AZLE", 0x12345678) ||
	    logo_mod_crc("AXVE", 0x41d07817)) { /* (AXVE's known mod: logoPerRom, its own file's) */
		printf("module-check: logo_mod_crc is %08x, %08x, %08x for AZLE's known mod, AZLE, AXVE's known mod\n",
		       logo_mod_crc("AZLE", 0xabd1a38b), logo_mod_crc("AZLE", 0x12345678), logo_mod_crc("AXVE", 0x41d07817));
		return 1;
	}
	/* the logo queue after logo_shutdown (a core's retro_deinit, then its
	 * retro_init in the same process): it runs again, a file tried before too */
	const MapProfile* fe = profile_find("AE7E");
	if (!fe || (!fe->logo.wait && !fe->logo.steps[0].frames)) {
		printf("module-check: AE7E has no logo recipe\n");
		return 1;
	}
	const char* outs[] = { "/nonexistent-gbads/a.png", "/nonexistent-gbads/b.png", "/nonexistent-gbads/a.png" };
	for (int i = 0; i < 3; ++i) {
		uint32_t gen = logo_generation();
		logo_request("/nonexistent-gbads/x.gba", "AE7E", 0, outs[i]);
		for (int t = 0; t < 500 && logo_generation() == gen; ++t) usleep(10000);
		bool ran = logo_generation() != gen;
		logo_shutdown();
		if (!ran) {
			printf("module-check: logo_request%s never ran%s\n", i ? " after logo_shutdown" : "",
			       i == 2 ? " (a file tried before it)" : "");
			return 1;
		}
	}
	/* a save between a load and the next frame: the loaded block, as it is; a second
	 * load before that frame replaces the first, whose block is freed (two startup
	 * loads; a leak checker sees the first block go) */
	uint8_t* first = malloc(12), *second = malloc(12);
	if (!first || !second) return 1;
	memcpy(first, "GDS2\1\0\0\0AAAA", 12), memcpy(second, "GDS2\1\0\0\0BBBB", 12);
	second_state_loaded(first, 12);
	second_state_loaded(second, 12);
	size_t got[3];
	uint8_t* saved[3];
	saved[0] = second_state_save(&got[0]);
	second_frame_start();
	saved[1] = second_state_save(&got[1]);
	second_state_loaded(NULL, 0);
	saved[2] = second_state_save(&got[2]);
	second_frame_start();
	const char* why = NULL;
	if (got[0] != 12 || !saved[0] || memcmp(saved[0], "GDS2\1\0\0\0BBBB", 12)) why = "after two loads isn't the second's block";
	else if (!saved[1] || got[1] < 12 || !memcmp(saved[1] + 8, "BBBB", 4)) why = "after the next frame is still the loaded block";
	else if (saved[2] || got[2]) why = "after a load with no block isn't empty";
	for (int i = 0; i < 3; ++i) free(saved[i]);
	if (why) {
		printf("module-check: second_state_save %s\n", why);
		return 1;
	}
	static Config cfg; /* (map off: second_open needs no game) */
	static Emu emptyEmu;
	sec.cfg = &cfg;
	sec.emu = &emptyEmu;

	/* The core queues a loaded block after frame start, then detects the
	 * subgame switch on the same frame. The next frame uses the saved picture. */
	second_open("/nonexistent-gbads/x.gba", "AAAA", 2);
	second_frame_start();
	size_t tn;
	uint8_t* titled = title_block("BBBB", &tn);
	if (!titled) return 1;
	second_state_loaded(titled, tn);
	second_switch("/nonexistent-gbads/x.gba", "BBBB", 2);
	second_frame_start();
	if (hud.mapTitleN != 1 || hud.mapTitle[0] != 0xFF012345) {
		second_close();
		puts("module-check: the destination's saved picture was lost on a subgame switch");
		return 1;
	}
	second_state_load(NULL, 0);

	titled = title_block("BBBB", &tn);
	if (!titled) return 1;
	second_state_loaded(titled, tn);
	second_switch("/nonexistent-gbads/x.gba", "AAAA", 2);
	saved[0] = second_state_save(&got[0]);
	bool dropped = got[0] == 12 && saved[0] && !memcmp(saved[0] + 8, "AAAA", 4);
	free(saved[0]);
	if (!dropped) {
		second_close();
		puts("module-check: a block for another subgame survived the switch");
		return 1;
	}

	titled = title_block("AAAA", &tn);
	if (!titled) return 1;
	second_state_loaded(titled, tn);
	second_open("/nonexistent-gbads/y.gba", "AAAA", 2);
	second_frame_start();
	if (hud.mapTitleN) {
		second_close();
		puts("module-check: a pending block survived opening another ROM");
		return 1;
	}

	/* a block loaded, then second_close with no frame: the next game (the same one
	 * again too) gets nothing back, and the block is freed */
	second_open("/nonexistent-gbads/x.gba", "AAAA", 2);
	titled = title_block("AAAA", &tn);
	if (!titled) return 1;
	second_state_loaded(titled, tn);
	second_close();
	second_open("/nonexistent-gbads/x.gba", "AAAA", 2);
	saved[0] = second_state_save(&got[0]);
	second_frame_start();
	free(saved[0]);
	if (got[0] != 12 || hud.mapTitleN) {
		printf("module-check: a block loaded before second_close came back in the next game (%zu bytes saved, %d title rows)\n", got[0],
		       hud.mapTitleN);
		return 1;
	}
	if ((why = aside_check())) {
		printf("module-check: emu_frame_aside %s\n", why);
		return 1;
	}
	if ((why = rewind_check())) {
		printf("module-check: the rewind buffer: %s\n", why);
		return 1;
	}
	int n = 0;
	for (size_t i = 0; i < sizeof(calls) / sizeof(calls[0]); ++i) n += calls[i] != NULL;
	printf("module-check: the second-screen module builds and links without SDL (%d calls, SecondState %zu bytes, HudState %zu bytes)\n",
	       n, sizeof(SecondState), sizeof(HudState));
	return n == (int) (sizeof(calls) / sizeof(calls[0])) ? 0 : 1;
}
