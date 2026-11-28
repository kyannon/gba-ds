/* GBA DS as a libretro core (discussion #75): the game and its second screen
 * in one frame, the two screens stacked, each 480 x 320. The second screen is
 * the module's (second.c, hud.c): this file makes its calls in the app's
 * order, as docs/LIBRETRO.md gives them and tools/second_driver.c makes them,
 * and keeps the pictures its hooks hand over. tools/libretro_host.c runs it
 * against the app's traces through three test hooks (below). */
#include "libretro_core_options.h"
#include "hud.h"
#include "logo.h"
#include "second.h"
#include <libretro.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define CORE_W (GBA_W * 2) /* two pixels to a GBA pixel */
#define CORE_H (GBA_H * 4) /* the two screens stacked */
#define CORE_HALF (CORE_H / 2)

static retro_environment_t envCb;
static retro_video_refresh_t videoCb;
static retro_audio_sample_t audioCb;
static retro_audio_sample_batch_t audioBatchCb;
static retro_input_poll_t inputPollCb;
static retro_input_state_t inputStateCb;
static retro_log_printf_t logCb;

static Emu emu;
static Config cfg;
static bool loaded, looping; /* a game is open; its first frame has run (second_loop_start) */
static char* romPath;        /* the game's path, which the module opens its copies from */
static char stateDir[512];   /* the save folder's gba-ds folder ("": none) */

/* the test hooks' Config and trace folder, for the next game */
static Config testCfg;
static bool testCfgSet;
static char* testTrace;

/* the last picture each hook handed over (cap: pixels allocated) */
typedef struct {
	uint32_t* px;
	int w, h;
	size_t cap;
} CorePic;
static CorePic mapPic, hudPic, combatPic; /* map: present's and presentGba's */
static uint32_t* idlePx;                  /* second_idle_picture's */
static int idleKind, idleW, idleH, idleSub;
static uint32_t framePx[CORE_W * CORE_H]; /* the frame, when the frontend lends none */
static int shownKind;                     /* the last frame's second screen (SHOWN_*), dimmed or not */
static bool shownDim;
static bool viewsCleared; /* the frontend presents no views, and the map is cleared */
static unsigned audioRate; /* the sample rate the frontend was last told */

/* the RetroPad's buttons as the GBA's keys */
static const struct {
	unsigned id;
	uint32_t key;
	const char* name;
} coreButtons[] = {
	{ RETRO_DEVICE_ID_JOYPAD_B, K_B, "B" },
	{ RETRO_DEVICE_ID_JOYPAD_A, K_A, "A" },
	{ RETRO_DEVICE_ID_JOYPAD_SELECT, K_SELECT, "Select" },
	{ RETRO_DEVICE_ID_JOYPAD_START, K_START, "Start" },
	{ RETRO_DEVICE_ID_JOYPAD_RIGHT, K_RIGHT, "D-Pad Right" },
	{ RETRO_DEVICE_ID_JOYPAD_LEFT, K_LEFT, "D-Pad Left" },
	{ RETRO_DEVICE_ID_JOYPAD_UP, K_UP, "D-Pad Up" },
	{ RETRO_DEVICE_ID_JOYPAD_DOWN, K_DOWN, "D-Pad Down" },
	{ RETRO_DEVICE_ID_JOYPAD_R, K_R, "R" },
	{ RETRO_DEVICE_ID_JOYPAD_L, K_L, "L" },
};
#define CORE_BUTTONS (sizeof(coreButtons) / sizeof(coreButtons[0]))

static void core_log(enum retro_log_level level, const char* fmt, ...) __attribute__((format(printf, 2, 3)));
static void core_log(enum retro_log_level level, const char* fmt, ...) {
	char msg[1024];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(msg, sizeof(msg), fmt, ap);
	va_end(ap);
	if (logCb) logCb(level, "%s", msg);
	else fputs(msg, stderr);
}

/* an option's value (its default when the frontend gives none) */
static const char* core_option(const char* key) {
	struct retro_variable v = { key, NULL };
	if (envCb(RETRO_ENVIRONMENT_GET_VARIABLE, &v) && v.value) return v.value;
	for (size_t i = 0; core_option_defs[i].key; ++i)
		if (!strcmp(core_option_defs[i].key, key)) return core_option_defs[i].default_value;
	return "";
}
static bool core_option_is(const char* key, const char* value) {
	return !strcmp(core_option(key), value);
}

/* ---- The module's hooks */
static void core_keep(CorePic* p, const uint32_t* px, int w, int h) {
	size_t n = (size_t) w * h;
	if (!px || w <= 0 || h <= 0) return;
	if (n > p->cap) {
		uint32_t* b = realloc(p->px, n * sizeof(*b));
		if (!b) return;
		p->px = b, p->cap = n;
	}
	memcpy(p->px, px, n * sizeof(*px));
	p->w = w, p->h = h;
}
static void core_pic_free(CorePic* p) {
	free(p->px);
	*p = (CorePic) { 0 };
}
static void core_present(const uint32_t* px) { core_keep(&mapPic, px, sec.mapW, sec.mapH); }
static void core_present_gba(const uint32_t* px) { core_keep(&mapPic, px, GBA_W, GBA_H); }
static void core_present_hud(const uint32_t* canvas) { core_keep(&hudPic, canvas, HUD_CW, HUD_CH); }
static void core_present_combat(const uint32_t* px) { core_keep(&combatPic, px, sec.mapW, sec.mapH); }
static bool core_has_combat(void) { return hud.combatProf != NULL; }
static void core_save_bmp(const uint32_t* px, int w, int h, const char* path) { (void) px, (void) w, (void) h, (void) path; }
static bool core_logo_load(LogoPic* p, int* sub) { (void) p, (void) sub; return false; }
static void core_logo_free(LogoPic* p) { (void) p; }

static void core_idle_picture(void) {
	free(idlePx);
	idleKind = second_idle_picture(&idlePx, &idleW, &idleH, &idleSub);
}

/* ---- The frame (docs/LIBRETRO.md, Frame layout) */
static uint32_t core_xrgb(uint32_t p) { return (p & 0xFF) << 16 | (p & 0xFF00) | (p >> 16 & 0xFF); }
/* as the app dims the second screen: black at alpha 120 over it (SDL: c * 135 / 255) */
static uint32_t core_dimmed(uint32_t p) {
	return ((p >> 16 & 0xFF) * 135 / 255) << 16 | ((p >> 8 & 0xFF) * 135 / 255) << 8 | (p & 0xFF) * 135 / 255;
}

/* A 480 x 320 half (pitchPx pixels a row): a w x h picture (mGBA's XBGR;
 * NULL: none) at k pixels to one, centred on back (XRGB); dim: all of it
 * dimmed. Rows are made in row and copied, so a frontend's memory is only
 * written. A picture bigger than the half isn't drawn. */
static void core_put(uint32_t* half, size_t pitchPx, const uint32_t* px, int w, int h, int k, uint32_t back, bool dim) {
	uint32_t row[CORE_W];
	if (!px || w <= 0 || h <= 0 || k * w > CORE_W || k * h > CORE_HALF) px = NULL, w = h = 0;
	int x0 = (CORE_W - k * w) / 2, y0 = (CORE_HALF - k * h) / 2, y = 0;
	if (dim) back = core_dimmed(back);
	for (int x = 0; x < CORE_W; ++x) row[x] = back;
	for (; y < y0; ++y) memcpy(half + y * pitchPx, row, sizeof(row));
	for (int sy = 0; sy < h; ++sy) {
		const uint32_t* s = px + (size_t) sy * w;
		for (int sx = 0; sx < w; ++sx) {
			uint32_t p = core_xrgb(s[sx]);
			if (dim) p = core_dimmed(p);
			for (int j = 0; j < k; ++j) row[x0 + sx * k + j] = p;
		}
		for (int j = 0; j < k; ++j, ++y) memcpy(half + y * pitchPx, row, sizeof(row));
	}
	for (int x = 0; x < CORE_W; ++x) row[x] = back;
	for (; y < CORE_HALF; ++y) memcpy(half + y * pitchPx, row, sizeof(row));
}

/* the two screens: the game at 2x in its half (the top one, or the bottom
 * with swap); in the other what second_shown says: the HUD as it is, the
 * others at 2x on black, the idle logo with no picture grey, nothing black
 * (a Game Boy game's: the idle grey, GB-3) */
static void core_draw(uint32_t* dst, size_t pitchPx) {
	uint32_t* game = dst + (cfg.swap ? CORE_HALF * pitchPx : 0);
	uint32_t* other = dst + (cfg.swap ? 0 : CORE_HALF * pitchPx);
	const CorePic* p = NULL;
	shownKind = second_shown(&shownDim);
	core_put(game, pitchPx, emu.fb, GBA_W, GBA_H, 2, 0, false);
	if (shownKind == SHOWN_COMBAT) p = &combatPic;
	else if (shownKind == SHOWN_HUD) p = &hudPic;
	else if (shownKind == SHOWN_MAP) p = &mapPic;
	if (p) core_put(other, pitchPx, p->px, p->w, p->h, shownKind == SHOWN_HUD ? 1 : 2, 0, shownDim);
	else if (shownKind == SHOWN_LOGO || (shownKind == SHOWN_OFF && emu_is_gb(&emu)))
		core_put(other, pitchPx, idlePx, idleW, idleH, 2, idlePx ? 0 : core_xrgb(SCREEN_GREY), shownDim);
	else core_put(other, pitchPx, NULL, 0, 0, 2, 0, shownDim);
}

/* where the frame goes: the frontend's memory when it lends a 480 x 640
 * XRGB8888 frame, else the core's own */
static uint32_t* core_frame(size_t* pitchPx) {
	struct retro_framebuffer fb = { .width = CORE_W, .height = CORE_H, .access_flags = RETRO_MEMORY_ACCESS_WRITE };
	if (envCb(RETRO_ENVIRONMENT_GET_CURRENT_SOFTWARE_FRAMEBUFFER, &fb) && fb.data && fb.width == CORE_W && fb.height == CORE_H &&
	    fb.format == RETRO_PIXEL_FORMAT_XRGB8888 && fb.pitch >= CORE_W * sizeof(uint32_t) && !(fb.pitch % sizeof(uint32_t))) {
		*pitchPx = fb.pitch / sizeof(uint32_t);
		return fb.data;
	}
	*pitchPx = CORE_W;
	return framePx;
}

/* the views (docs/LIBRETRO.md): the two screens every frame while the
 * frontend presents them (a state load or run-ahead covered); else the map
 * cleared once */
static void core_views(void) {
	static const struct retro_video_view screens[2] = {
		{ 0, 0, CORE_W, CORE_HALF, 0, RETRO_VIDEO_VIEW_EYE_NONE, 0.0f },
		{ 0, CORE_HALF, CORE_W, CORE_HALF, 1, RETRO_VIDEO_VIEW_EYE_NONE, 0.0f },
	};
	unsigned status = 0;
	if (!envCb(RETRO_ENVIRONMENT_GET_VIDEO_VIEWS_STATUS, &status)) status = 0;
	if (status & RETRO_VIDEO_VIEWS_STATUS_PRESENTS) {
		struct retro_video_views map = { .views = screens, .num_views = 2 };
		envCb(RETRO_ENVIRONMENT_SET_VIDEO_VIEWS, &map);
		viewsCleared = false;
	} else if (!viewsCleared) {
		struct retro_video_views none = { .num_views = 0 };
		envCb(RETRO_ENVIRONMENT_SET_VIDEO_VIEWS, &none);
		viewsCleared = true;
	}
}

/* the game's frame done: its sound, at a rate the frontend knows (a GBA game
 * sets its own once it runs, SOUNDBIAS: the frontend is told again, as mGBA's
 * libretro core tells it) */
static void core_audio(void) {
	int16_t buf[2 * 1024];
	size_t n;
	if (emu_audio_rate(&emu) != audioRate) {
		struct retro_system_av_info av;
		retro_get_system_av_info(&av);
		envCb(RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO, &av);
	}
	while ((n = emu_audio_read(&emu, buf, 1024))) audioBatchCb(buf, n);
}

static uint32_t core_keys(void) {
	uint32_t keys = 0;
	inputPollCb();
	for (size_t i = 0; i < CORE_BUTTONS; ++i)
		if (inputStateCb(0, RETRO_DEVICE_JOYPAD, 0, coreButtons[i].id)) keys |= coreButtons[i].key;
	return keys;
}

/* ---- Test hooks (tools/libretro_host.c; exported, so named retro_*), called
 * before retro_load_game. The next game's Config is these bytes (an app
 * trace's config-N.bin), every field but stateDir, which stays the core's
 * own; the core options then leave its fields alone at load. */
RETRO_API bool retro_gbads_test_config(const void* c, size_t n) {
	if (!c || n != sizeof(Config)) return false;
	memcpy(&testCfg, c, sizeof(testCfg));
	testCfgSet = true;
	return true;
}
/* the next game's module calls traced into dir (second_trace_begin) */
RETRO_API void retro_gbads_test_trace(const char* dir) {
	free(testTrace);
	testTrace = dir ? strdup(dir) : NULL;
}
/* what the screens show now, into the trace as name.second / name.game */
RETRO_API void retro_gbads_test_shot(const char* name) {
	second_trace_shot(name);
}
/* the last frame's second screen (SHOWN_*), and whether it was dimmed */
RETRO_API int retro_gbads_test_shown(bool* dim) {
	*dim = shownDim;
	return shownKind;
}

/* ---- The libretro API */
void retro_set_environment(retro_environment_t cb) {
	struct retro_log_callback logging;
	envCb = cb;
	logCb = cb(RETRO_ENVIRONMENT_GET_LOG_INTERFACE, &logging) ? logging.log : NULL;
	libretro_set_core_options(cb);
}
void retro_set_video_refresh(retro_video_refresh_t cb) { videoCb = cb; }
void retro_set_audio_sample(retro_audio_sample_t cb) { audioCb = cb; }
void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { audioBatchCb = cb; }
void retro_set_input_poll(retro_input_poll_t cb) { inputPollCb = cb; }
void retro_set_input_state(retro_input_state_t cb) { inputStateCb = cb; }

void retro_init(void) {}

void retro_deinit(void) {
	logo_shutdown();
	profiles_shutdown();
}

unsigned retro_api_version(void) { return RETRO_API_VERSION; }

void retro_get_system_info(struct retro_system_info* info) {
	memset(info, 0, sizeof(*info));
	info->library_name = "GBA DS";
	info->library_version = GBADS_VERSION;
	info->valid_extensions = "gba|gb|gbc|sgb|dmg|cgb|zip|7z";
	info->need_fullpath = true; /* (the module opens the game's copies from its path) */
	/* (no block_extract: RetroArch's extraction reads Zstandard zips, mGBA's minizip doesn't) */
}

void retro_get_system_av_info(struct retro_system_av_info* info) {
	memset(info, 0, sizeof(*info));
	audioRate = emu_audio_rate(&emu);
	info->geometry = (struct retro_game_geometry) { CORE_W, CORE_H, CORE_W, CORE_H, 0.75f };
	info->timing = (struct retro_system_timing) { 16777216.0 / 280896.0, audioRate };
}

void retro_set_controller_port_device(unsigned port, unsigned device) {}

void retro_reset(void) {}

size_t retro_serialize_size(void) { return 0; }
bool retro_serialize(void* data, size_t len) { return false; }
bool retro_unserialize(const void* data, size_t len) { return false; }

void retro_cheat_reset(void) {}
void retro_cheat_set(unsigned index, bool enabled, const char* code) {}

/* the save folder's gba-ds folder, made: the module's own files */
static void core_state_dir(void) {
	const char* save = NULL;
	stateDir[0] = 0;
	if (!envCb(RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY, &save) || !save || !save[0]) return;
	if ((size_t) snprintf(stateDir, sizeof(stateDir), "%s/gba-ds", save) >= sizeof(stateDir)) stateDir[0] = 0;
	else if (mkdir(stateDir, 0755) && errno != EEXIST) core_log(RETRO_LOG_WARN, "GBA DS: can't make %s\n", stateDir);
}

/* what emu.c reads for every copy of the game it opens: whether background
 * work runs on threads, the BIOS, the sun sensor */
static void core_emu_settings(void) {
	const char* system = NULL;
	emu_set_sync_work(core_option_is("gbads_background_captures", "disabled"));
	emu_bios_path[0] = 0;
	if (core_option_is("gbads_bios", "enabled") && envCb(RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY, &system) && system && system[0])
		snprintf(emu_bios_path, sizeof(emu_bios_path), "%s/gba_bios.bin", system);
	emu_solar_level = atoi(core_option("gbads_solar_level"));
}

/* the module's settings (docs/LIBRETRO.md, Settings): the test hook's, else
 * the options' and the ones a core sets */
static void core_config(void) {
	if (testCfgSet) cfg = testCfg;
	else {
		cfg = (Config) { 0 };
		cfg.map = core_option_is("gbads_second_screen", "enabled");
		cfg.mapInterval = atoi(core_option("gbads_map_refresh"));
		cfg.swap = core_option_is("gbads_screens", "game_bottom");
		cfg.autoRotate = true; /* (tallLive off: the two-screen views draw a game half this core doesn't; toggle off) */
	}
	snprintf(cfg.stateDir, sizeof(cfg.stateDir), "%s", stateDir);
}

static void core_input_descriptors(void) {
	struct retro_input_descriptor d[CORE_BUTTONS + 1];
	memset(d, 0, sizeof(d));
	for (size_t i = 0; i < CORE_BUTTONS; ++i)
		d[i] = (struct retro_input_descriptor) { 0, RETRO_DEVICE_JOYPAD, 0, coreButtons[i].id, coreButtons[i].name };
	envCb(RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS, d);
}

bool retro_load_game(const struct retro_game_info* game) {
	enum retro_pixel_format fmt = RETRO_PIXEL_FORMAT_XRGB8888;
	if (!game || !game->path) return false;
	if (!envCb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt)) {
		core_log(RETRO_LOG_ERROR, "GBA DS: the frontend can't take XRGB8888 frames\n");
		return false;
	}
	core_state_dir();
	core_emu_settings();
	profile_set_rom(NULL, 0);
	if (!(romPath = strdup(game->path)) || !emu_open(&emu, romPath, NULL, true)) {
		core_log(RETRO_LOG_ERROR, "GBA DS: can't open %s\n", game->path);
		free(romPath), romPath = NULL;
		return false;
	}
	profile_set_rom(emu.gameCode, emu.romCrc);
	core_config();
	sec.emu = &emu, sec.cfg = &cfg, sec.debug = getenv("GBADS_DEBUG") != NULL, sec.romPath = romPath;
	sec.hooks = (SecondHooks) { core_present, core_present_gba, core_logo_load, core_logo_free };
	hud.hooks = (HudHooks) { core_present_hud, core_present_combat, core_has_combat, core_save_bmp };
	if (testTrace && !second_trace_begin(testTrace)) {
		core_log(RETRO_LOG_ERROR, "GBA DS: can't trace into %s\n", testTrace);
		emu_close(&emu);
		free(romPath), romPath = NULL;
		return false;
	}
	free(testTrace), testTrace = NULL;
	second_game_start();
	second_open(romPath, emu.gameCode, 2);
	core_idle_picture();
	core_input_descriptors();
	loaded = true, looping = false;
	shownKind = SHOWN_OFF, shownDim = viewsCleared = false;
	return true;
}

bool retro_load_game_special(unsigned type, const struct retro_game_info* info, size_t num) { return false; }

void retro_run(void) {
	size_t pitchPx;
	if (!looping) looping = true, second_loop_start();
	second_frame_start();
	second_run_frame(core_keys());
	++sec.frame;
	second_step(2);
	core_views();
	uint32_t* dst = core_frame(&pitchPx);
	core_draw(dst, pitchPx);
	videoCb(dst, CORE_W, CORE_H, pitchPx * sizeof(*dst));
	core_audio();
}

void retro_unload_game(void) {
	if (!loaded) return;
	second_close();
	emu_close(&emu);
	core_pic_free(&mapPic), core_pic_free(&hudPic), core_pic_free(&combatPic);
	free(idlePx), idlePx = NULL;
	free(romPath), romPath = NULL;
	loaded = looping = testCfgSet = false;
}

unsigned retro_get_region(void) { return RETRO_REGION_NTSC; }

void* retro_get_memory_data(unsigned id) { return NULL; }
size_t retro_get_memory_size(unsigned id) { return 0; }
