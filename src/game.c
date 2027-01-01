/* One play session: the emulator, the second-screen map, and the pause menu. */
#include "game.h"
#include "bench.h"
#include "hud_layers.h"
#include "library.h"
#include "i18n.h"
#include "trace.h"
#ifdef __wasi__
extern void web_sleep(unsigned ms) __attribute__((import_module("env"), import_name("web_sleep")));
#endif
#include "android.h"
#include "brand.h"
#include "emu.h"
#include "patchdl.h"
#include "chtdl.h"
#include "mapcap.h"
#include "hotkeys.h"
#include "paths.h"
#include "ui.h"
#include "bezel.h"
#include "ra.h"
#include "record.h"
#include "textfont.h"
#include "pixfont.h"
#include "logo.h"
#include <ctype.h>
#include <dirent.h>
#include <strings.h>
#include <math.h>
#include "profiles.h"
#include "workers.h"
#include "twins.h"
#include "toggle.h"
#include "second.h"
#include "hud.h"
#include "patch.h"
#include "cheats.h"
#include "patchlist.h"
#include "climb.h"

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#ifdef __ANDROID__
#include <sys/system_properties.h>
#endif
#ifdef __linux__
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#ifdef __3DS__
#include "host.h"
#include <3ds/synchronization.h>
#endif

/* Times the game thread was taken off its core (involuntary context
 * switches): another thread got it, so the frame ran late through no work
 * of ours. Linux only; 0 elsewhere. */
static long thread_preemptions(void) {
#if defined(__linux__) && defined(RUSAGE_THREAD)
	struct rusage ru;
	if (getrusage(RUSAGE_THREAD, &ru) == 0) return ru.ru_nivcsw;
#endif
	return 0;
}
static double thread_cpu_ms(void) {
	struct timespec t;
#ifdef __wasi__
	if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) return 0;
#else
	if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t) != 0) return 0;
#endif
	return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}
/* CLOCK_MONOTONIC in seconds: the time the kernel log and the journal's
 * monotonic stamps use, so a stall can be matched with what the system did
 * (launch.sh logs both on ROCKNIX) */
static double mono_seconds(void) {
	struct timespec t;
	if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) return 0;
	return t.tv_sec + t.tv_nsec / 1e9;
}
static int cpu_mhz(int cpu) {
#ifdef __linux__
	if (cpu < 0) return 0;
	char path[96];
	snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cpufreq/scaling_cur_freq", cpu);
	FILE* f = fopen(path, "r");
	long k = 0;
	if (f) {
		if (fscanf(f, "%ld", &k) != 1) k = 0;
		fclose(f);
	}
	return (int) (k / 1000);
#else
	(void) cpu;
	return 0;
#endif
}
static int current_cpu(void) {
#if defined(__linux__) && defined(SYS_getcpu)
	unsigned cpu = 0;
	return syscall(SYS_getcpu, &cpu, NULL, NULL) == 0 ? (int) cpu : -1;
#else
	return -1;
#endif
}

#define GBA_FPS (16777216.0 / 280896.0)
#define FF_MAX_RUNS 30 /* fast-forward at Max: at most this many frames a display frame */

static Config* cfg;
static Emu emu;

/* ------------------------------------------------- frame buffer (option)
 * With frame_buffer on, the next frame is emulated on this thread while the
 * game loop draws and shows the one before: a frame that runs long (the
 * game thread kept off the CPU for a few ms, common on Android) no longer
 * misses the screen's refresh, at the cost of one frame of input delay.
 * The worker only runs emu_frame; everything else that touches the core
 * (sound, RetroAchievements, map, probes, states, cheats, the menu) stays
 * on the game loop and runs while the worker is idle: the loop waits for
 * it at the top of each iteration and starts it again just before drawing. */
static struct {
	pthread_t thread;
	pthread_mutex_t lock;
	pthread_cond_t cond;
	bool started, busy, quit;
	uint32_t keys;
	double queued; /* trace_ms() when the frame was asked for */
} ahead = { .lock = PTHREAD_MUTEX_INITIALIZER, .cond = PTHREAD_COND_INITIALIZER };
static bool aheadInFlight; /* the worker is emulating the next frame */

/* The hand-off between the loop and the worker (called with ahead.lock held). On the 3DS it is two events: libctru's condition
 * variable loses wake-ups between two threads that pass a frame back and forth every few ms (Azahar: a ping-pong over one stops
 * after one or two rounds, events do 300 in 0.3 s), and the worker stopped waking after four frames. */
#ifdef __3DS__
static LightEvent aheadGo, aheadDone;
static void ahead_events_init(void) {
	LightEvent_Init(&aheadGo, RESET_ONESHOT);
	LightEvent_Init(&aheadDone, RESET_STICKY);
}
#endif
static void ahead_wait_go(void) {
#ifdef __3DS__
	pthread_mutex_unlock(&ahead.lock);
	LightEvent_Wait(&aheadGo);
	pthread_mutex_lock(&ahead.lock);
#else
	pthread_cond_wait(&ahead.cond, &ahead.lock);
#endif
}
static void ahead_wait_done(void) {
#ifdef __3DS__
	pthread_mutex_unlock(&ahead.lock);
	LightEvent_Wait(&aheadDone);
	pthread_mutex_lock(&ahead.lock);
#else
	pthread_cond_wait(&ahead.cond, &ahead.lock);
#endif
}
static void ahead_wake_go(void) {
#ifdef __3DS__
	LightEvent_Clear(&aheadDone);
	LightEvent_Signal(&aheadGo);
#else
	pthread_cond_broadcast(&ahead.cond);
#endif
}
static void ahead_wake_done(void) {
#ifdef __3DS__
	LightEvent_Signal(&aheadDone);
#else
	pthread_cond_broadcast(&ahead.cond);
#endif
}
static bool aheadReady;    /* it has: that frame is emulated but not yet used */
static uint32_t aheadFb[GBA_W * GBA_H]; /* the frame on screen, while the worker writes the next */

/* Bits above the GBA keys, for run_frame: the SNES layout's camera pan
 * (profile controls.snes) left / right while a shoulder is held. */
#define KX_PAN_L (1u << 20)
#define KX_PAN_R (1u << 21)
static bool debug; /* GBADS_DEBUG (declared again below) */
static const struct MapProfile* ctlProf; /* NULL: no alternate layout for this game */
static bool ctl_picker(void); /* its picker is offered here */
static bool fps_live(void); /* (GEN-38) */

/* One frame of the game with these keys (on the worker too, while the main
 * thread leaves the core alone). */
static uint32_t frameKeys; /* the GBA keys of the last frame run */
/* Bug reports (the quick bar's bug button): the keys of every frame run
 * and a state a second, kept for the last ~11 seconds, so a report can
 * hold the game from 10 seconds before and every key since. bugFrame
 * counts the frames run on the game's core (run_frame, on the worker
 * too); the states are taken between frames (bug_tick). Loading a state,
 * rewinding or restarting starts the log again (bug_reset). */
#define BUG_LOG 2048    /* frames of keys kept (a power of two) */
#define BUG_SNAPS 12    /* states kept */
#define BUG_EVERY 60    /* frames between them */
#define BUG_BACK 600    /* how far back a report goes: 10 seconds */
static uint64_t bugFrame, bugStart;
static uint16_t bugKeys[BUG_LOG];
static uint8_t bugPoke[BUG_LOG]; /* the SNES layout's camera pan written that frame (run_frame), 0 none */
static struct {
	void* st;
	size_t cap; /* what st holds room for: a Game Boy game's state is smaller than a GBA game's, and the buffers outlive the game */
	uint64_t frame;
	bool have;
} bugSnap[BUG_SNAPS];
/* (the Pinball copies: twins.c) */

/* a profile's hideSprites switched by its hideWhen (NULL: none, or always on) */

/* WarioWare: Twisted! (ww_twisted.inc, included below) */
static void ww_step(uint32_t keys);
static void ww_state_loaded(void);
static float ww_rumble(float level);
static float gb_rumble(float level);
static void tilt_step(uint32_t keys);

/* profile swallow: the game's keys held back while it matches (set in ss_setup) */
static const MapProfile* swallowProf;

static void run_frame_body(uint32_t keys);
static void run_frame(uint32_t keys) {
	double t0 = trace_ms();
	run_frame_body(keys);
	TRACE_ADD("emu.run_frame", trace_ms() - t0);
}
static void run_frame_body(uint32_t keys) {
	if (swallowProf && (keys & swallowProf->swallow.keys) && memprobes_match(swallowProf->swallow.when, 4, &emu)) keys &= ~(uint32_t) swallowProf->swallow.keys;
	frameKeys = keys;
	record_frame(keys); /* (dev builds: the whole session's buttons, record.h) */
	unsigned bugAt = bugFrame & (BUG_LOG - 1);
	bugKeys[bugAt] = keys & 0x3FF;
	bugPoke[bugAt] = 0;
	uint32_t want = keys & (KX_PAN_L | KX_PAN_R);
	if (want && !ra_hardcore() && ctlProf && ctlProf->controls.snes.pan) { /* (hardcore: nothing written into the game) */
		const typeof(ctlProf->controls.snes)* sn = &ctlProf->controls.snes;
		if (memprobes_match(sn->when, 3, &emu)) {
			emu_write8(&emu, sn->pan, want & KX_PAN_L ? 2 : 1);
			bugPoke[bugAt] = want & KX_PAN_L ? 2 : 1;
			record_poke(sn->pan, bugPoke[bugAt]);
			static bool told;
			if (!told) told = true, fprintf(stderr, "camera pan: first pan (%s, game mode %02x)\n", want & KX_PAN_L ? "left" : "right", emu_read8(&emu, sn->when[0].addr));
		} else {
			static bool told; /* (for reports: once) */
			if (!told) told = true, fprintf(stderr, "camera pan: not now (game mode %02x, paused %02x)\n", emu_read8(&emu, sn->when[0].addr), emu_read8(&emu, sn->when[2].addr));
		}
	}
	ww_step(keys); /* (WWT-6; a tilt cartridge's stick, dial and flick: YTT-3 to YTT-5) */
	tilt_step(keys); /* (GB-17) */
	record_motion();
	second_run_frame(keys); /* (second.c: the game's frame, with the Pinball and climb copies around it) */
	++bugFrame;
}

/* Start the bug log again from here (the frames before belong to another moment). */
static void bug_reset(void) {
	bugStart = bugFrame;
	record_jump();
	second_jump(); /* (second.c: what the copies kept is from before) */
	for (int i = 0; i < BUG_SNAPS; ++i) bugSnap[i].have = false;
}

/* Between frames (the worker idle): a state a second for the bug log. */
static void bug_tick(void) {
	if (!emu.core) return;
#ifdef __3DS__
	return; /* (twelve states are a quarter of the console's heap, and a state a second is time the game needs) */
#endif
	int oldest = 0;
	uint64_t newest = 0;
	bool any = false;
	for (int i = 0; i < BUG_SNAPS; ++i) {
		if (!bugSnap[i].have) {
			oldest = i;
			continue;
		}
		if (!any || bugSnap[i].frame > newest) newest = bugSnap[i].frame;
		any = true;
		if (bugSnap[oldest].have && bugSnap[i].frame < bugSnap[oldest].frame) oldest = i;
	}
	if (any && bugFrame < newest + BUG_EVERY) return;
	if (any && bugFrame == newest) return;
	size_t need = emu_state_size(&emu);
	if (!bugSnap[oldest].st || bugSnap[oldest].cap < need) {
		free(bugSnap[oldest].st);
		bugSnap[oldest].st = malloc(need);
		bugSnap[oldest].cap = bugSnap[oldest].st ? need : 0;
		bugSnap[oldest].have = false;
	}
	if (!bugSnap[oldest].st) return;
	bugSnap[oldest].have = emu_state_save(&emu, bugSnap[oldest].st);
	bugSnap[oldest].frame = bugFrame;
}

static void* ahead_worker(void* arg) {
	(void) arg;
	trace_thread("gbads-ahead");
#ifdef __ANDROID__
	int nice = android_raise_thread();
#else
	int nice = 0;
#endif
#ifdef __3DS__
	host_thread_raise("frame buffer", 3); /* (above the render worker it starved behind on core 2: 186 ms a frame in Azahar) */
#endif
	fprintf(stderr, "frame buffer: emulation thread started%s\n", nice ? " (priority raised)" : "");
	pthread_mutex_lock(&ahead.lock);
	for (;;) {
		while (!ahead.busy && !ahead.quit) ahead_wait_go();
		if (ahead.quit) break;
		uint32_t keys = ahead.keys;
		double queued = ahead.queued;
		pthread_mutex_unlock(&ahead.lock);
		double t0 = trace_ms();
		TRACE_ADD("emu.ahead_lag", t0 - queued); /* asked for -> the worker began (scheduling delay) */
		run_frame(keys);
		TRACE_ADD("emu.ahead_run", trace_ms() - t0);
		pthread_mutex_lock(&ahead.lock);
		ahead.busy = false;
		ahead_wake_done();
	}
	pthread_mutex_unlock(&ahead.lock);
	return NULL;
}

/* false: no thread (emulate inline instead) */
static bool ahead_start(uint32_t keys) {
	pthread_mutex_lock(&ahead.lock);
	if (!ahead.started) {
		ahead.quit = false;
#ifdef __3DS__
		ahead_events_init();
		host_next_thread_core(host_ahead_core()); /* (the New 3DS's third core) */
		host_next_thread_name("sec.frame buffer");
#endif
		ahead.started = pthread_create(&ahead.thread, NULL, ahead_worker, NULL) == 0;
	}
	bool ok = ahead.started;
	if (ok) {
		ahead.keys = keys;
		ahead.queued = trace_ms();
		ahead.busy = true;
		ahead_wake_go();
	}
	pthread_mutex_unlock(&ahead.lock);
	return ok;
}

/* Wait for the frame being emulated, if any (then the core is ours again). */
static void ahead_sync(void) {
	if (!aheadInFlight) return;
	double tW = trace_ms();
	pthread_mutex_lock(&ahead.lock);
	while (ahead.busy) ahead_wait_done();
	pthread_mutex_unlock(&ahead.lock);
	TRACE_ADD("emu.ahead_wait", trace_ms() - tW); /* the loop waiting for the frame emulated ahead */
	aheadInFlight = false;
	aheadReady = true;
}

static void ahead_stop(void) {
	ahead_sync();
	aheadReady = false;
	pthread_mutex_lock(&ahead.lock);
	bool started = ahead.started;
	ahead.quit = true;
	ahead_wake_go();
	pthread_mutex_unlock(&ahead.lock);
	if (started) pthread_join(ahead.thread, NULL);
	ahead.started = false;
}
static const MapProfile* pickProf; /* a compilation's profile (pick), or NULL */
/* the code whose logo the second screen shows: the game's, or with a compilation whose games each have
 * their own (logoPerPick), the game running in it (sec.subCode) */
static const char* logo_code(void) {
	return pickProf && pickProf->logoPerPick && sec.subCode[0] ? sec.subCode : emu.gameCode;
}
static const char* game_title(void);
/* what the ROM is, by its CRC32 (the log, bug reports) */
static const char* dump_text(char* buf, size_t n) {
	const char* name;
	/* (GB-14: No-Intro's Game Boy lists; a Game Boy game with a profile has its dumps listed as a GBA game's, GB-15) */
	if (profile_code_is_gb(emu.gameCode) && profile_dump(emu.gameCode, emu.romCrc, NULL) == DUMP_UNLISTED) {
		if (profile_gb_dump_known(emu.romCrc)) snprintf(buf, n, "CRC32 %08x, a known Game Boy dump", emu.romCrc);
		else snprintf(buf, n, "CRC32 %08x, not a known Game Boy dump: modified (a hack, translation or patch), trimmed or a bad dump", emu.romCrc);
	} else switch (profile_dump(emu.gameCode, emu.romCrc, &name)) {
	case DUMP_TESTED: snprintf(buf, n, "CRC32 %08x, the dump GBA DS is tested on (%s)", emu.romCrc, name); break;
	case DUMP_OFFICIAL: snprintf(buf, n, "CRC32 %08x, an official dump GBA DS isn't tested on (%s)", emu.romCrc, name); break;
	case DUMP_MOD_TESTED: snprintf(buf, n, "CRC32 %08x, a mod GBA DS is tested on (%s)", emu.romCrc, name); break;
	case DUMP_MOD: snprintf(buf, n, "CRC32 %08x, a known mod GBA DS isn't tested on (%s)", emu.romCrc, name); break;
	case DUMP_MODIFIED:
		snprintf(buf, n, "CRC32 %08x, not a known dump of %.4s: modified (a patch or hack), trimmed or a bad dump", emu.romCrc,
		         emu.gameCode);
		break;
	default: snprintf(buf, n, "CRC32 %08x, not checked (no list of %.4s's dumps)", emu.romCrc, emu.gameCode); break;
	}
	/* a patch file beside the ROM (GEN-9): which, and what the file was before it */
	size_t l = strlen(buf);
	if (emu.patch == PATCH_APPLIED || emu.patch == PATCH_PARTIAL) {
		const char* fname = NULL;
		bool gb = profile_code_is_gb(emu.gameCode);
		DumpKind fk = gb ? DUMP_UNLISTED : profile_dump(emu.gameCode, emu.fileCrc, &fname);
		snprintf(buf + l, n - l, "; patched as it started with %s, the ROM file itself CRC32 %08x (%s)", emu.patchName,
		         emu.fileCrc,
		         gb                    ? (profile_gb_dump_known(emu.fileCrc) ? "a known Game Boy dump" : "not a known dump")
		         : fk == DUMP_TESTED   ? "the tested dump"
		         : fk == DUMP_OFFICIAL ? "an official dump"
		         : fk == DUMP_MODIFIED ? "not a known dump"
		         : fk == DUMP_UNLISTED ? "not checked"
		                               : "a known mod");
		l = strlen(buf);
		if (emu.patch == PATCH_PARTIAL)
			snprintf(buf + l, n - l, "; not applied: %s (made for another ROM, or for the ROM before the patches above it, or can't be read)",
			         emu.patchSkipped);
	} else if (emu.patch == PATCH_WRONG_ROM) {
		snprintf(buf + l, n - l, "; %s beside it was made for another ROM, not applied", emu.patchName);
	} else if (emu.patch == PATCH_UNREADABLE) {
		snprintf(buf + l, n - l, "; %s beside it can't be read, not applied", emu.patchName);
	}
	return buf;
}
static GamePaths gp;

static SDL_Texture* gameTex[2];
/* A Game Boy game with Display > Game Boy size = Game Boy screen (GB-2, GB-2a): the game's texture
 * is just the 160x144 picture (taken from where emu.c put it in the frame), drawn in
 * Game Boy scale; else the whole 240x160 frame in the game screen's scale, as every game. */
static bool gb_native(void) {
	return emu_is_gb(&emu) && (emu_gb_border(&emu) || !strcmp(cfg->gbSize, "native"));
}
/* with the Super Game Boy's border (GB-12) the picture is the 256x224 frame: the border the core
 * drew, with the game's window (as filtered) set into it */
static int game_tex_w(void) {
	if (emu_wide_active()) return emu_wide_w(); /* (WS-2: a widescreen patch's wider picture) */
	return emu_gb_border(&emu) ? SGB_W : gb_native() ? emu.picW : GBA_W;
}
static int game_tex_h(void) {
	if (emu_wide_active()) return emu_wide_h();
	return emu_gb_border(&emu) ? SGB_H : gb_native() ? emu.picH : GBA_H;
}
static uint32_t borderOut[SGB_W * SGB_H];
/* The picture for the game's texture from fb, whose rows are `pitch` words apart (GBA_W, or the 3DS's raw_picture's 256),
 * and (bytes) how far apart the rows of what it returns are. */
static const uint32_t* game_tex_px(const uint32_t* fb, int pitch, int* bytes) {
	if ((emu_wide_active() || emu_gb_border(&emu)) && pitch != GBA_W) {
		/* (those are put together from rows of GBA_W) */
		static uint32_t rows[GBA_W * GBA_H];
		for (int y = 0; y < GBA_H; ++y) memcpy(&rows[y * GBA_W], &fb[y * pitch], GBA_W * sizeof(uint32_t));
		fb = rows, pitch = GBA_W;
	}
	if (emu_wide_active()) {
		*bytes = emu_wide_w() * 4;
		return emu_wide_compose(fb);
	}
	if (emu_gb_border(&emu)) {
		memcpy(borderOut, emu_gb_border_px(&emu), sizeof(borderOut));
		for (int y = 0; y < emu.picH; ++y) {
			memcpy(&borderOut[(SGB_WIN_Y + y) * SGB_W + SGB_WIN_X], fb + (emu.picY + y) * GBA_W + emu.picX, (size_t) emu.picW * sizeof(uint32_t));
		}
		*bytes = SGB_W * 4;
		return borderOut;
	}
	*bytes = pitch * 4; /* (a window in the frame has the frame's rows) */
	return gb_native() ? fb + emu.picY * pitch + emu.picX : fb;
}
static int game_tex_pitch(void) {
	if (emu_wide_active()) return emu_wide_w() * 4;
	return (emu_gb_border(&emu) ? SGB_W : GBA_W) * 4; /* (the picture's rows, in bytes: a window in the frame is GBA_W apart) */
}
static const char* game_scale(void) {
	/* WS-3: a widescreen patch's picture keeps its shape: Pixel Perfect
	 * stays, every other scale is Full Width (the picture's own ratio) */
	if (emu_wide_active()) return !strcmp(cfg->scale, "integer") ? "integer" : "fit";
	return gb_native() ? cfg->gbScale : cfg->scale;
}
/* the second screen's scale: the game screen's, unless the player picked another for it (GEN-5) */
static const char* map_scale(void) {
	return strcmp(cfg->mapScaleSet, "same") ? cfg->mapScaleSet : game_scale();
}
static SDL_Texture* mapTex[2];
/* A Game Boy game's own second picture (GB-18: the other half of its field) as its 160x144 alone: with the Game Boy
 * screen size the second screen's picture is that, as the game's is (GB-2), in the second screen's scale. */
static SDL_Texture* gbMapTex[2];
static bool ww_wheel_shown(void);
static bool ww_gyro_shown(void);
static bool second_native(void) { /* the second screen is a Game Boy screen too, whatever it shows (GB-2a) */
	return !emu_gb_border(&emu) && gb_native();
}
static bool map_native(void) {
	return tallLive && second_native() && (gbMapTex[0] || gbMapTex[1]);
}
/* the second screen's picture's size (Kirby Tilt 'n' Tumble's leaning logo and its buttons are laid out in the GBA frame) */
static int map_tex_w(void) {
	return second_native() && !ww_wheel_shown() && !ww_gyro_shown() ? emu.picW : GBA_W;
}
static int map_tex_h(void) {
	return second_native() && !ww_wheel_shown() && !ww_gyro_shown() ? emu.picH : GBA_H;
}
static SDL_Texture* combatTex[2];
static SDL_Texture* hudTex[2]; /* the HUD's second screen (HUD_CW x HUD_CH) */
static SDL_Texture* logoTex[2];
/* the logo centred in a GBA-sized picture, so it's scaled (and gridded)
 * like the game; NULL for a user's high-resolution logo */
static SDL_Texture* logoCanvasTex[2];
/* user overlay PNGs: [0] top screen, [1] bottom (load_overlay) */
static SDL_Texture* overlayTex[2][2];
static int overlayW[2], overlayH[2];
static char overlayMode[2][32];
/* GBA DS's own bezel (draw_bezel, bezel.c): [0] top screen, [1] bottom,
 * made again when anything it's drawn from changes */
static SDL_Texture* bezelTex[2][2];
static int bezelW[2], bezelH[2];
static char bezelKey[2][96];
static int logoW, logoH;
static bool logoPixel;
static int logoSub = 1; /* logoTex's pixels per GBA pixel (LOGO_SUB: a scraped logo at full resolution) */
static bool logoShrunk; /* the Game Boy screen size: the logo is larger than that screen, so its GBA-sized picture is shrunk into it (GB-2a) */
static bool logoCanvas2x; /* logoCanvasTex is HUD_CW x HUD_CH, the logo at hud.logoScale (IDLE_PIC_2X) */
static bool logoProvisional; /* a scraped logo sized before the extracted one existed (GEN-11) */
/* "Map Animations: Off" shows this composed still instead of mapRes.frames[] */
/* The map button did nothing at the last attempt (A Link to the Past indoors
 * without a map): keep showing the last map, dimmed. */
static bool tallSupported; /* the game has the table over both screens, whether or not pinball_live has it on */
static bool cpuBoostSupported; /* the game's profile has a faster CPU (cpuSpeed) for cpu_boost to turn on (GTA-8) */
static char gbPaletteAtStart[8], gbDualAtStart[8], gbBorderAtStart[8]; /* GB-6, GB-7 as this game started: a change counts from the next start */
/* a Game Boy game's colours (GB-6, GB-7), from the settings, for emu_open */
static void gb_colours_setup(void) {
	static const struct { const char* key; int colors; uint32_t rgb[4]; } pal[] = {
		{ "own", 1, { 0 } },
		{ "sgb", 3, { 0 } },
		{ "dmg", 0, { 0x9BBC0F, 0x8BAC0F, 0x306230, 0x0F380F } },
		{ "pocket", 0, { 0xC4CFA1, 0x8B956D, 0x4D533C, 0x1F1F1F } },
		{ "light", 0, { 0x00B581, 0x009A71, 0x00694A, 0x004F3B } },
		{ "gray", 0, { 0xFFFFFF, 0xAAAAAA, 0x555555, 0x000000 } },
	};
	snprintf(gbPaletteAtStart, sizeof(gbPaletteAtStart), "%s", cfg->gbPalette);
	snprintf(gbDualAtStart, sizeof(gbDualAtStart), "%s", cfg->gbDual);
	snprintf(gbBorderAtStart, sizeof(gbBorderAtStart), "%s", cfg->gbBorder);
	emu_gb_border_wanted(!strcmp(cfg->gbBorder, "sgb")); /* (GB-12) */
	int pick = 0;
	for (int i = 0; i < (int) (sizeof(pal) / sizeof(pal[0])); ++i) {
		if (!strcmp(pal[i].key, cfg->gbPalette)) pick = i;
	}
	emu_gb_colours(pal[pick].colors, pal[pick].colors ? NULL : pal[pick].rgb, !strcmp(cfg->gbDual, "mono"));
}
static bool gb_colours_changed(void) {
	return emu_is_gb(&emu) && (strcmp(cfg->gbPalette, gbPaletteAtStart) || strcmp(cfg->gbDual, gbDualAtStart) || strcmp(cfg->gbBorder, gbBorderAtStart));
}
/* Game Boy Player changed since this game started (GEN-26: it counts from a start) */
static bool gbp_changed(void) {
	return !emu_is_gb(&emu) && cfg->gbp != emu_gbp;
}
/* a setting changed that counts only once the game starts again (GB-6, GB-7, GEN-26) */
static bool restart_wanted(void) {
	return gb_colours_changed() || gbp_changed();
}
static void draw_gb_ask(int scr);
static bool gbAskOpen; /* leaving the menu with Game Boy colours or Game Boy Player that need a start: Restart now / Discard changes (GB-6, GB-7, GEN-26) */
static bool gbpHadGameKey; /* this game's own file had game_boy_player as the game started */
static int gbAskSel;
static bool gbHadGameKey[3]; /* this game's own file had gb_palette / gb_dual as the game started */
static bool tallLiveAtStart; /* pinball_live as this game started with it: a change counts only after a new start */
/* the second screen's picture: the HUD at 2x over the backdrop, its map
 * larger; the backdrop, made from the grabbed layers as each race starts */
/* the profile's logoIf probes match: the logo, the map picture and HUD kept */
/* logoIf just stopped matching: the logo still, until the second screen has
 * a new picture to show (a HUD picture drawn, a map picture taken), at
 * most a second; not the last picture from before for a frame (SM4-11) */
static void logo_refresh(void);

/* the contextual toggle (GEN-14, issue #37): where the pages' count starts
 * (0 with the toggle off: then nothing here is used), the picture's
 * brightness while a turn that waits fades (256: as it is), and whether
 * the capture under way is for a new subject (a room, a unit, a loaded
 * state: the pages start again at the first) */
/* ONPRESS views (GEN-14): the other view is up (viewAlt), a capture of the view wanted is to be asked for now (pressCap), how many captures have come in (capDone), and which one the press waits for (tgCapWant; 0: not asked for yet) */
/* (second_page: toggle.c) */
static bool singleShowsMap;
static double fps, speedPct;
static Uint64 emuTicks, drawTicks, screenTicks; /* time spent emulating / drawing / between them (the second screen's picture, the rewind buffer), for the 5 s report */

/* Slow frames (work over a frame's time): the worst each second, broken down,
 * logged on Android (where frame time is tight) or with GBADS_DEBUG. */
typedef struct {
	double total, input, emulate, ra, map, draw, top, bottom;
	int redraws;

	unsigned long long frame;
	long preempted; /* times the thread was put off its core during the frame */
	int cpu, mhz;   /* where it ended, and that core's clock then */
	double cpuMs;   /* time the thread actually ran (the rest it waited) */
	double waitEmu, waitDraw; /* of the waiting: during emulation, during drawing */
	double audio;   /* of emulating: handing the sound to SDL (its lock is shared with the audio thread) */
} SlowFrame;
static SlowFrame slowWorst;
static int slowCount;

/* Stalls (issue #50): a loop iteration over STALL_MS from top to top, any
 * build, no GBADS_DEBUG needed. Each part of the iteration is timed, the
 * wait before the frame and the sleep after it included (slow frames above
 * only see the work in between), so one line in a player's log says where
 * the time went. At most STALL_LINES lines per 5 s; the 5 s report counts
 * them all. */
#define STALL_MS 100
#define STALL_LINES 4
typedef struct {
	Uint64 top, synced, work, emu0, emu1, draw0, draw1, sleep0, end;
	double sleepWant;  /* s */
	double audio;      /* ms handing sound to SDL */
	double presentTop, presentBottom;
	double cpuMs;      /* the thread's CPU time at the top */
	long preempt;      /* its involuntary switches at the top */
	int queueMs;       /* the sound queue at the top */
	unsigned long long frame;
	int kept;          /* frames the keeper ran during the present */
	bool valid;
} LoopMarks;
static LoopMarks loopCur;
static int stallCount, stallLogged;
static unsigned keptTotal; /* frames the keeper ran (the 5 s report) */
static double stallWorst;

static void slow_frame_note(SlowFrame f) {
	++slowCount;
	if (f.total > slowWorst.total) slowWorst = f;
}

static void slow_frame_report(bool debug) {
#ifndef __ANDROID__
	if (!debug) {
		slowCount = 0;
		slowWorst.total = 0;
		return;
	}
#endif
	if (!slowCount) return;
	const SlowFrame* w = &slowWorst;
	fprintf(stderr,
	        "slow frames: %d in the last second; worst (frame %llu) %.1f ms: input/menu %.1f, emulating %.1f (sound hand-off %.1f), "
	        "RetroAchievements %.1f, map %.1f, drawing %.1f (top screen %s %.1f, bottom %s %.1f); "
	        "ran %.1f ms of it (waited %.1f: %.1f while emulating, %.1f while drawing), preempted %ld time(s), on cpu %d at %d MHz\n",
	        slowCount, w->frame, w->total, w->input, w->emulate, w->audio, w->ra, w->map, w->draw,
	        w->redraws & 1 ? "redrawn" : "kept", w->top, w->redraws & 2 ? "redrawn" : "kept", w->bottom, w->cpuMs, w->total - w->cpuMs, w->waitEmu, w->waitDraw, w->preempted, w->cpu, w->mhz);
	slowCount = 0;
	slowWorst.total = 0;
}
static bool debug;
static double traceGameT0; /* trace_ms() when game_run_inner began (the load's milestones) */

/* ---------------------------------------------------------------- menu */

/* the most items one page can hold (the Game page has 13 with RetroAchievements on and a game list to go back to) */
#define MENU_MAX_ITEMS 16
enum MenuItem { M_RESUME, M_CHEATS, M_PATCHES, M_ACH, M_SHOT, M_SWAP, M_SCALE, M_LCD, M_OVERLAY, M_FPS, M_SAVE, M_LOAD, M_RESTART, M_LIBRARY, M_EXIT, M_FRAMEBUF, M_LOGO, M_MATCH, M_REWIND, M_AUTOSAVE, M_AUTOLOAD, M_BUG, M_SLOT, M_SHAPES, M_FF, M_COLOR, M_GHOST, M_BUTTONS, M_PIXLOGO, M_PLACE, M_HARDCORE };
static const char* menuLabels[] = {
	/* title case: drawn in Futura from the built-in images (tools/make_brand.py) */
	[M_RESUME] = N_("Resume"), [M_SWAP] = N_("Swap screens"), [M_SAVE] = N_("Save state"), [M_SCALE] = "", [M_LCD] = "", [M_FPS] = "", [M_FRAMEBUF] = "", [M_OVERLAY] = "", [M_LOGO] = "", [M_MATCH] = "", [M_REWIND] = "", [M_RESTART] = N_("Restart game"),
	[M_LOAD] = N_("Load state"), [M_CHEATS] = "Cheats", [M_PATCHES] = "Patches", [M_BUTTONS] = N_("Buttons"), [M_ACH] = N_("Achievements"), [M_HARDCORE] = "", [M_SHOT] = N_("Take screenshot"), [M_LIBRARY] = N_("Close game"), [M_EXIT] = N_("Close GBA DS"),
	[M_AUTOSAVE] = "", [M_AUTOLOAD] = "", [M_BUG] = N_("Submit a bug report"), [M_SLOT] = "", [M_FF] = "", [M_COLOR] = "", [M_GHOST] = "", [M_PIXLOGO] = "", [M_PLACE] = "",
};
static int menuItems[MENU_MAX_ITEMS], nMenuItems;
/* Some buttons are half as wide, two to a row (Save State | Load State):
 * each item's row and side (-1: the whole row, 0 left, 1 right). */
static int itemRow[MENU_MAX_ITEMS], itemSide[MENU_MAX_ITEMS], nMenuRows;
static bool half_item(int item) {
	return item == M_RESUME || item == M_RESTART || item == M_SAVE || item == M_LOAD || item == M_AUTOSAVE || item == M_AUTOLOAD || item == M_REWIND || item == M_FF ||
	       item == M_COLOR || item == M_GHOST || item == M_ACH || item == M_HARDCORE || item == M_CHEATS || item == M_PATCHES || item == M_SHOT || item == M_BUG;
}
/* Close Game and Close GBA DS are double height: two rows tall, side by side
 * when both are there, else the one across the whole row */
static bool tall_item(int item) {
	return item == M_LIBRARY || item == M_EXIT;
}
static int item_span(int item) {
	return tall_item(item) ? 2 : 1;
}
/* rows, sides and the row count for a page's items (two half items in a row share it; a tall one takes two rows) */
static int layout_rows(const int* items, int n, int* row, int* side) {
	int rows = 0;
	for (int i = 0; i < n; ++i) {
		bool both = i + 1 < n && ((half_item(items[i]) && half_item(items[i + 1])) || (tall_item(items[i]) && tall_item(items[i + 1])));
		if (both) {
			row[i] = row[i + 1] = rows;
			rows += item_span(items[i]);
			side[i] = 0, side[i + 1] = 1;
			++i;
		} else {
			row[i] = rows;
			rows += item_span(items[i]);
			side[i] = -1;
		}
	}
	return rows;
}
/* Six pages, switched with L1/R1 or the tabs: Game holds buttons
 * (actions); the other five are rows of settings (docs/MENUS.md), the same
 * categories as the game list's Settings, each changed for this game (A) or
 * for all games (Y), kept in states/<game>.cfg or states/prefs.cfg. */
#define N_PAGES 6
enum { PG_GAME, PG_DISPLAY, PG_SCREENS, PG_CONTROLS, PG_SPEED, PG_MAP };
#define ICON_SYSTEM 100 /* a toolbox: Settings > System (not a page) */
static int pages[N_PAGES][MENU_MAX_ITEMS], pageLen[N_PAGES], curPage;
#define ROW_MAX 18 /* settings on a page */
#define ROW_VIS 8  /* most shown at once: more scroll */
static const char* rowKeys[N_PAGES][ROW_MAX]; /* a settings page's rows: the settings' keys, or "@name" for a button that opens something */
static int rowN[N_PAGES];
static int rowSel;     /* 0: the This game / All games bar; 1...: the rows */
static int rowTop;     /* the first row shown (0-based; the rows before it are scrolled off) */
static bool scopeAll;  /* the bar: changes go to all games */
static int rowPressed = -1;
static int rowDragY;       /* where a finger last moved the list from */
static bool rowDragged;    /* the finger scrolled the list: not a tap */
static bool page_is_rows(int p) {
	return p >= PG_DISPLAY;
}
/* Buttons still held when the menu closes (or after a HOME combo) are kept
 * from the game until released, so e.g. the A that picked "Save state"
 * doesn't make Samus jump. */
static bool suppress[B_COUNT];
#define HELD(b) (btnNow[b] && !suppress[b])
/* the hotkeys (hotkeys.c): the hotkey button, each action's button or -1 */
static int hkMod = B_HOME;
static int hkBtn[HK_COUNT];
static int hkHold[HOLD_COUNT]; /* the buttons held to rewind / fast-forward, or -1 (issue #88) */
static bool hkAlone[HK_COUNT]; /* the action's button does it alone, without the hotkey button (issue #112) */
/* an action's button pressed this frame; a D-pad direction only when the
 * left stick (as the D-pad) isn't what gave it: the stick has hotkeys of its own */
static bool hk_pressed(int b) {
	if (b < 0 || !btn_pressed(b)) return false;
	if (b >= B_LS_UP && b <= B_RS_RIGHT && fps_live()) return false; /* (the sticks are the game's: GEN-38) */
	return !(b >= B_UP && b <= B_RIGHT && btnNow[B_LS_UP + b - B_UP]);
}
static bool hk_alone_btn(int b) {
	for (int i = 0; i < HK_COUNT; ++i) {
		if (b >= 0 && hkAlone[i] && hkBtn[i] == b) return true;
	}
	return false;
}
static bool hk_is_action(int b) {
	for (int i = 0; i < HK_COUNT; ++i) {
		if (b >= 0 && hkBtn[i] == b) return true;
	}
	return false;
}

static void suppress_held(void) {
	for (int b = 0; b < B_COUNT; ++b) suppress[b] = btnNow[b];
}
/* Repeating a held direction in a menu: true on the frame the button goes down,
 * then every 4th frame once it has been held for 20 (*frames counts them) */
static bool key_repeat(int* frames, bool down) {
	*frames = down ? *frames + 1 : 0;
	return *frames == 1 || (*frames > 20 && *frames % 4 == 0);
}
static const char* pageNames[N_PAGES] = { "Game", N_("Display"), "Screens", "Controls", N_("Speed"), N_("Map")};
/* Restart Game, Close Game and Close GBA DS ask first: chosen once, the
 * button says "Are You Sure?" (and the note what happens); chosen again,
 * it's done. Another page, another button or closing the menu calls it off. */
static int armedItem = -1;
static void rebuild_textures(void);
static void commit_current(const char* key);
static bool confirm_item(int item) {
	return item == M_RESTART || item == M_LIBRARY || item == M_EXIT || item == M_HARDCORE;
}
static bool menuOpen;
static int menuSel;
static int menuPressed = -1;      /* item under a finger that went down in the menu */
static bool ignorePointerUp;      /* the tap that opened the menu */
static char menuNote[200]; /* (translated notes run longer than English ones; the drawing shrinks one to fit) */
static bool pacedFallback; /* Match Display Rate fell back to the GBA's rate (pacing_update) */

#define C_BTN ui_accent_color(AC_BTN)
#define C_BTN_SEL ui_accent_color(AC_BTN_SEL)
#define C_BTN_EDGE ui_accent_color(AC_EDGE)
static const SDL_Color C_TEXT = { 236, 236, 244, 255 };
static const SDL_Color C_DIS = { 100, 100, 120, 255 };
static SDL_Color qp_icon_col(bool sel, bool enabled);
#define C_GOLD ui_accent_color(AC_HI)

static Cheats cheats;
static SDL_Rect tab_rect(int scr, int t);
static SDL_Rect ach_area(int scr);

/* Every label a pause-menu button can show, for sizing the text so the
 * widest fits (menu_geom). */
static const char* const allLabels[] = {
	N_("Resume"), N_("Restart game"), N_("Are you sure?"), N_("Save state"), N_("Load state"), "Cheats", "Patches", "Achievements",
	N_("Take screenshot"), N_("Close game"), N_("Close GBA DS"), N_("Submit a bug report"),
	"\u2039   Slot 0: Sep 30, 12:59 PM   \u203A", /* (the slot row, with its arrows) */
};
/* the labels of the half-width buttons, which fit in half the width */
static const char* const halfLabels[] = {
	N_("Save state"), N_("Load state"), "Save State 0", "Load State 0", N_("Resume"), N_("Restart game"), N_("Are you sure?"),
	"Cheats", "Patches", N_("Take screenshot"), N_("Submit a bug report"),
};

/* The pause menu's layout: buttons across the whole screen (a small margin
 * at the edges), all the same size on every page, as tall as the page with
 * the most buttons allows (with the page tabs above and a line for notes
 * below), and the text as big as the button height and the widest label
 * allow. */
typedef struct {
	int margin, w, h, gap; /* buttons: x = margin, width w, height h, gap between them */
	int tabY, top;         /* the tab row's y; the first button's y */
	int cap, tabCap, noteCap, pad, rad;
	int prompt;            /* L1 / R1 prompt width, beside the tabs */
} MenuGeom;

static MenuGeom menu_geom(int scr) {
	static MenuGeom cache;
	static int cw = -1, ch = -1, cn = -1;
	SDL_Rect r = screens[scr].rect;
	int n = 1;
	for (int p = 0; p < N_PAGES; ++p) {
		int row[MENU_MAX_ITEMS], side[MENU_MAX_ITEMS];
		n = SDL_max(n, page_is_rows(p) ? SDL_min(rowN[p], ROW_VIS) + 1 : SDL_min(layout_rows(pages[p], pageLen[p], row, side), ROW_VIS));
	}
	if (r.w == cw && r.h == ch && n == cn) return cache;
	MenuGeom g;
	float px = ui_px(scr);
	g.margin = px * 4;
	g.w = r.w - g.margin * 2;
	/* margin, tab row (h), gap (h * 0.4), n rows (h) with gaps (h * 0.2),
	 * the note line (h * 0.7), margin */
	g.h = (int) ((r.h - g.margin * 2) / (1.0 + 0.4 + n + 0.2 * (n - 1) + 0.7));
	g.gap = g.h / 5;
	g.tabY = g.margin;
	g.top = g.tabY + g.h + g.h * 2 / 5;
	g.pad = g.h / 3;
	g.rad = SDL_max(2, g.h / 5);
	/* text: capitals at most 40% of the button, and the widest label fits */
	int ref = 100, widest = 1;
	for (size_t i = 0; i < sizeof(allLabels) / sizeof(*allLabels); ++i)
		widest = SDL_max(widest, ui_label_width(scr, ref, allLabels[i]));
	g.cap = SDL_min(g.h * 2 / 5, (g.w - g.pad * 2) * ref / widest);
	widest = 1;
	for (size_t i = 0; i < sizeof(halfLabels) / sizeof(*halfLabels); ++i)
		widest = SDL_max(widest, ui_label_width(scr, ref, halfLabels[i]));
	for (int k = 0; k < 2; ++k) { /* (the slot buttons: "Save State 0", "Load State 0" in the language's words) */
		char b[96];
		snprintf(b, sizeof(b), k ? tr("Load state %d") : tr("Save state %d"), 0);
		widest = SDL_max(widest, ui_label_width(scr, ref, b));
	}
	g.cap = SDL_min(g.cap, ((g.w - g.gap) / 2 - g.pad * 2) * ref / widest);
	g.noteCap = g.cap * 4 / 5;
	/* the tabs share the row between the L1 / R1 prompts, each as wide as its name needs */
	g.prompt = g.h * 9 / 10;
	int tabsW = g.w - (g.prompt + g.gap) * 2 - g.gap * (N_PAGES - 1), names = 0;
	for (int t = 0; t < N_PAGES; ++t) names += ui_label_width(scr, ref, pageNames[t]);
	/* each tab: its name plus pad on both sides */
	g.tabCap = SDL_min(g.cap, (tabsW - g.pad * 2 * N_PAGES) * ref / SDL_max(1, names));
	g.rad = SDL_max(2, g.h / 5);
	cache = g, cw = r.w, ch = r.h, cn = n;
	return g;
}


/* The pause menu's save slot (0-9): Save State and Load State use it.
 * At start, the slot saved to last (or 0). */
static int stateSlot;
static void slot_pick_newest(void) {
	time_t best = 0;
	stateSlot = 0;
	for (int i = 0; i < 10; ++i) {
		struct stat st;
		if (stat(gp.slot[i], &st) == 0 && st.st_mtime > best) best = st.st_mtime, stateSlot = i;
	}
}
/* What's in a slot shared with RetroArch (issue #39), looked at again
 * only when the file changes */
static StateFileKind slot_kind(const struct stat* st, bool* fromGbads) {
	static struct {
		char path[1024];
		time_t time;
		off_t size;
		StateFileKind kind;
		bool gbads;
	} seen[10];
	int i = stateSlot;
	if (strcmp(seen[i].path, gp.slot[i]) || seen[i].time != st->st_mtime || seen[i].size != st->st_size) {
		snprintf(seen[i].path, sizeof(seen[i].path), "%s", gp.slot[i]);
		seen[i].time = st->st_mtime, seen[i].size = st->st_size;
		seen[i].kind = emu_state_file_kind(&emu, gp.slot[i], &seen[i].gbads);
	}
	*fromGbads = seen[i].gbads;
	return seen[i].kind;
}
/* "Slot 3: Oct 31, 1:45 PM" (when it was saved), or "Slot 3: Empty";
 * shared with RetroArch, also who saved it: "Slot 3: Oct 31, 1:45 PM, RetroArch",
 * "Slot 3: Another emulator's" */
static const char* slot_label(void) {
	static char buf[80];
	struct stat st;
	if (stat(gp.slot[stateSlot], &st) != 0) {
		snprintf(buf, sizeof(buf), tr("Slot %d is empty"), stateSlot);
		return buf;
	}
	const char* by = "";
	if (gp.raDir[0]) {
		bool fromGbads;
		StateFileKind k = slot_kind(&st, &fromGbads);
		if (k == STATE_FILE_OTHER_CORE || k == STATE_FILE_UNREADABLE) {
			snprintf(buf, sizeof(buf), tr("Slot %d, %s"), stateSlot, k == STATE_FILE_OTHER_CORE ? tr("Another emulator's"): tr("Can't be read"));
			return buf;
		}
		if (!fromGbads) by = tr(", RetroArch");
	}
	struct tm t, now;
	time_t n = time(NULL);
	localtime_r(&st.st_mtime, &t);
	localtime_r(&n, &now);
	char date[40], clock[24];
	ui_date(&t, t.tm_year != now.tm_year, date, sizeof(date));
	ui_clock(&t, clock, sizeof(clock));
	if (t.tm_year != now.tm_year) snprintf(buf, sizeof(buf), tr("Slot %d, %s%s"), stateSlot, date, by);
	else snprintf(buf, sizeof(buf), tr("Slot %d, %s, %s%s"), stateSlot, date, clock, by);
	return buf;
}
static void slot_step(int d) {
	stateSlot = (stateSlot + d + 10) % 10;
	menuNote[0] = 0;
}

static bool item_enabled(int item) {
	if (item == M_CHEATS) return (cheats.n > 0 || chtdl_built()) && !ra_hardcore(); /* (none yet: the download is there) */
	if (item == M_LOAD && ra_hardcore()) return false; /* (hardcore: no state loads) */
	if (item == M_BUG && ra_hardcore()) return false;  /* (nor bug reports: they load an older state into the game) */
	if (item == M_SHAPES) return ui_screens_differ(); /* (two screens of a shape: nothing to match) */
	if (item == M_PLACE) return nScreens == 2;         /* (one screen: no gap) */
	if (item == M_FRAMEBUF) return !tallProf && !sec.climbProf; /* (always on in the two-screen views) */
	return item != M_LOAD || file_exists(gp.slot[stateSlot]);
}

/* ---------------------------------------------------------------- cheats screen
 *
 * "Cheats" on the Game page opens a list of the game's cheats with an On/Off
 * pill each: D-pad / A to toggle, L/R a page at a time, B (or the Back box)
 * back to the menu. Touch: tap a cheat to toggle it, drag to scroll. */
static bool cheatsOpen;
static bool stOpen; /* the save-state grid (the quick panel's Save / Load state) */
static bool menuSlide; /* the slide running is the whole menu's (not a page's in it) */
static int stSlide;    /* the grid sliding: 1 up over the quick panel, -1 down off it */
static void st_free(void);
/* the quick panel's rows (QP_*: its own section, below) */
enum { QP_HEAD, QP_RESUME, QP_STATES, QP_SWITCHES, QP_ACTIONS, QP_FOOT, QP_ROWS };
static const int qpColsAll[QP_ROWS] = { 1, 1, 2, 5, 5, 3 };
/* HW-18: the New 3DS's has three switches (Fast forward, Swap screens, Screen scale: no rewind, no shaders but the
 * LCD pattern's setting) and three screens (Cheats, Patches, Bug report: no achievements, no screenshots there) */
static const int qpColsCtr[QP_ROWS] = { 1, 1, 2, 3, 3, 3 };
static const int qpSwitchCtr[3] = { 0, 2, 4 }, qpActionCtr[3] = { 0, 1, 4 };
#define qpCols (ui_ctr_menus() ? qpColsCtr : qpColsAll)
/* a column of the switches' or screens' row as the full menu counts it */
static int qp_full_col(int row, int col) {
	if (!ui_ctr_menus()) return col;
	return row == QP_SWITCHES ? qpSwitchCtr[col % 3] : row == QP_ACTIONS ? qpActionCtr[col % 3] : col;
}
static int qpRow = QP_RESUME, qpCol;
static int qpPressRow = -1, qpPressCol;
static bool exitAsked; /* Close GBA DS was picked in that question */
static bool qpAsk;     /* Close asked: Keep playing / Close game / Close GBA DS */
static int qpAskSel;
static bool qpArmed;   /* Restart chosen once: again to restart */

/* "Achievements" (RetroAchievements signed in): the list from ra.c, under
 * the same Back / title boxes. D-pad scrolls, L/R a page, B back. */
static bool achOpen;
static int achPressY, achPressScroll;
static bool achPressed;
static int cheatSel;                 /* row index */
static int cheatScroll;              /* pixels */
/* >= 0 cheat index, < 0 file header (-1 - file), CHEAT_ROW_DL the download from libretro (chtdl.h);
 * room for every cheat the loader can read, plus a header per file and the download */
static const char* romPath; /* (the game's ROM; set by game_run) */
#define CHEAT_ROW_DL (-1000)
static int cheatRows[CHEAT_MAX_FILES * (CHEATS_PER_FILE_MAX + 1) + 1], nCheatRows;
static char cheatNote[300]; /* the download's outcome, under the list */
static bool cheatDlHave;    /* files fetched for this game before: "Refresh" */
static bool cheat_row_pickable(int row) {
	return row >= 0 && row < nCheatRows && (cheatRows[row] >= 0 || cheatRows[row] == CHEAT_ROW_DL);
}
static int cheatPressRow = -1, cheatPressY, cheatPressScroll;
static bool cheatDragging;

/* GBA DS's own cheats folder, where downloads go (chtdl.h) */
static const char* cheats_dir(void) {
	static char dir[1100];
	cheats_own_dir(cfg, dir, sizeof(dir));
	return dir;
}

static void build_cheat_rows(void) {
	nCheatRows = 0;
	if (chtdl_built()) {
		cheatRows[nCheatRows++] = CHEAT_ROW_DL;
		cheatDlHave = chtdl_have(cheats_dir(), emu.gameCode) > 0;
	}
	for (int f = 0; f < cheats.nFiles; ++f) {
		if (cheats.nFiles > 1) cheatRows[nCheatRows++] = -1 - f;
		for (int i = 0; i < cheats.n; ++i) {
			if (cheats.items[i].file == f) cheatRows[nCheatRows++] = i;
		}
	}
}

typedef struct {
	float px;
	int tpx, top, rowH, gap, x, w, listH, footY;
} CheatGeom;

static CheatGeom cheat_geom(int scr) {
	CheatGeom g;
	SDL_Rect r = screens[scr].rect;
	g.px = ui_px(scr);
	g.tpx = SDL_max(2, g.px * 3 / 4);
	g.top = g.px * 26;
	g.rowH = g.tpx * 7 + g.px * 5;
	g.gap = g.px * 2;
	g.x = g.px * 4; /* the pause menu's margin */
	g.w = r.w - g.px * 8;
	g.footY = r.h - g.tpx * 9 * 2 - g.px * 5;
	g.listH = g.footY - g.px * 6 - g.top;
	return g;
}

static int cheat_max_scroll(const CheatGeom* g) {
	return SDL_max(0, nCheatRows * (g->rowH + g->gap) - g->gap - g->listH);
}

static void cheat_keep_visible(int scr) {
	CheatGeom g = cheat_geom(scr);
	int y = cheatSel * (g.rowH + g.gap);
	if (y < cheatScroll) cheatScroll = y;
	if (y + g.rowH > cheatScroll + g.listH) cheatScroll = y + g.rowH - g.listH;
	cheatScroll = SDL_clamp(cheatScroll, 0, cheat_max_scroll(&g));
}

static void cheat_move(int dir) {
	int i = cheatSel;
	cheatNote[0] = 0;
	for (int k = 0; k < nCheatRows; ++k) {
		i += dir;
		if (i < 0 || i >= nCheatRows) return;
		if (cheat_row_pickable(i)) {
			cheatSel = i;
			cheat_keep_visible(ui_touch_screen());
			return;
		}
	}
}

/* Android without All files access (GbaDsActivity sets GBADS_FILES_ACCESS=0;
 * a test sets it on the host): GBA DS keeps its files in the app's own folder,
 * so cheat files a player put in "GBA DS/cheats" on the storage aren't seen
 * (issue #168). The Cheats screen says so while it finds none, and where
 * they go meanwhile. */
static bool files_access_missing(void) {
	const char* v = getenv("GBADS_FILES_ACCESS");
	return v && !strcmp(v, "0");
}

static void files_access_hint(char* out, size_t size) {
	const char* dir = cheats_dir();
	static const char storage[] = "/storage/emulated/0/";
	if (!strncmp(dir, storage, sizeof(storage) - 1)) dir += sizeof(storage) - 1;
	snprintf(out, size,
	         tr("GBA DS can't see your \"GBA DS\" folder: allow it All files access in Android's settings, or put cheat files in %s"),
	         dir);
}

/* The cheats the game runs with: the ones that are on, but none in hardcore
 * (switching hardcore off brings them back). */
static void cheats_sync(void) {
	if (ra_hardcore()) emu_cheats_clear(&emu);
	else cheats_apply(&cheats, &emu);
	char n[48];
	snprintf(n, sizeof(n), "cheats on: %d", ra_hardcore() ? 0 : cheats_on(&cheats));
	record_note(n);
}

static char autoOwn[1024]; /* the auto state that is this run's own (gp.autoState), or "" (auto_keep_previous: GEN-40) */
static void restart_game(void) {
	fprintf(stderr, "game restarted\n");
	record_note("game restarted");
	autoOwn[0] = 0; /* (from the beginning: the auto save there is another place, GEN-40) */
	emu_gbp = cfg->gbp; /* (issue #85: a change to Game Boy Player counts from here) */
	emu_reset(&emu);
	aheadReady = false;
	bug_reset();
	ra_reset();
	second_restarted(); /* (second.c: back to the logo until the next map) */
}

/* "Download / Refresh cheats from libretro": fetches the game's files, then
 * reads the cheats again (the ones on stay on: they're kept by file name and
 * description) */
static void cheats_download(void) {
	ui_notice(tr("Downloading cheats from libretro..."), tr("A few seconds"));
	char err[300] = "";
	int n = chtdl_fetch(cheats_dir(), romPath, emu.gameCode, err, sizeof(err));
	if (n > 0) {
		cheats_free(&cheats);
		cheats_load(&cheats, cfg, romPath, emu.gameCode, gp.cheats);
		cheats_sync();
		build_cheat_rows();
		cheatSel = 0;
		cheatScroll = 0;
		if (err[0]) snprintf(cheatNote, sizeof(cheatNote), "%s", tr(err));
		else snprintf(cheatNote, sizeof(cheatNote), tr("Done. %d cheats for this game"), cheats.n);
	} else if (n == 0) {
		snprintf(cheatNote, sizeof(cheatNote), "%s", tr("libretro has no cheats for this game"));
	} else {
		snprintf(cheatNote, sizeof(cheatNote), "%s", tr(err));
	}
	fprintf(stderr, "cheats: download: %d file(s), %d cheats, %s\n", n, cheats.n, err[0] ? err : "ok");
}


static void toggle_cheat(int row) {
	if (ra_hardcore()) return;
	if (row >= 0 && row < nCheatRows && cheatRows[row] == CHEAT_ROW_DL) {
		cheats_download();
		return;
	}
	if (row < 0 || row >= nCheatRows || cheatRows[row] < 0) return;
	Cheat* c = &cheats.items[cheatRows[row]];
	c->on = !c->on;
	cheats_sync();
	cheats_save(&cheats);
}

/* row under screen-local y, or -1 */
static int cheat_row_at(int scr, int x, int y) {
	CheatGeom g = cheat_geom(scr);
	if (y < g.top || y >= g.top + g.listH || x < g.x || x >= g.x + g.w) return -1;
	int ly = y - g.top + cheatScroll;
	int row = ly / (g.rowH + g.gap);
	if (ly % (g.rowH + g.gap) >= g.rowH || row >= nCheatRows) return -1;
	return row;
}

/* fits s into maxChars, ending in "..." when cut */
/* s in Jost, cut short with "..." if it's wider than maxW. */
static void fit_text(char* out, size_t size, int font, int capPx, const char* s, int maxW) {
	snprintf(out, size, "%s", s);
	if (ui_font_width(font, capPx, out) <= maxW) return;
	size_t n = strlen(out);
	while (n > 0) {
		do --n; while (n > 0 && ((unsigned char) out[n] & 0xC0) == 0x80); /* whole UTF-8 characters */
		snprintf(out, size, "%.*s...", (int) n, s);
		if (ui_font_width(font, capPx, out) <= maxW) return;
	}
}

static void draw_cheats(int scr) {
	CheatGeom g = cheat_geom(scr);
	SDL_Rect r = screens[scr].rect;
	float px = g.px;
	int rad = menu_geom(scr).rad, cap = menu_geom(scr).cap;
	/* top: Back box (where the Game tab is) and the title */
	SDL_Rect b = tab_rect(scr, 0), t = tab_rect(scr, 1);
	ui_fill_round(scr, b, C_BTN, rad);
	ui_label(scr, b.x + b.w / 2, b.y + b.h / 2, cap, "Back", C_TEXT);
	ui_fill_round(scr, t, C_BTN_EDGE, rad);
	ui_label(scr, t.x + t.w / 2, t.y + t.h / 2, cap, "Cheats", (SDL_Color) { 20, 16, 36, 255 });
	SDL_Rect clip = { screens[scr].rect.x, screens[scr].rect.y + g.top, r.w, g.listH };
	ui_clip(scr, &clip);
	int tcap = g.tpx * 5; /* Jost capitals, about the pixel font's height */
	int pillW = ui_label_width(scr, tcap, "Off") + px * 8;
	int nameW = g.w - pillW - px * 10;
	for (int i = 0; i < nCheatRows; ++i) {
		int y = g.top + i * (g.rowH + g.gap) - cheatScroll;
		if (y + g.rowH <= g.top || y >= g.top + g.listH) continue;
		char line[300];
		if (cheatRows[i] == CHEAT_ROW_DL) {
			SDL_Rect row = { g.x, y, g.w, g.rowH };
			ui_key(scr, row, rad, i == cheatSel ? KEY_SEL : KEY_PLAIN);
			fit_text(line, sizeof(line), TF_BOLD, tcap, cheatDlHave ? tr("Refresh cheats from libretro") : tr("Download cheats from libretro"),
			         g.w - px * 8);
			ui_font_text(scr, TF_BOLD, g.x + px * 4, y + g.rowH / 2, tcap, line, C_GOLD, -1);
			continue;
		}
		if (cheatRows[i] < 0) {
			const CheatFile* f = &cheats.files[-1 - cheatRows[i]];
			fit_text(line, sizeof(line), TF_BOLD, tcap, f->label, g.w - px * 4);
			ui_font_text(scr, TF_BOLD, g.x + px * 2, y + g.rowH / 2, tcap, line, C_GOLD, -1);
			continue;
		}
		const Cheat* c = &cheats.items[cheatRows[i]];
		bool sel = i == cheatSel;
		SDL_Rect row = { g.x, y, g.w, g.rowH };
		ui_key(scr, row, rad, sel ? KEY_SEL : KEY_PLAIN);
		fit_text(line, sizeof(line), TF_BODY, tcap, c->desc, nameW);
		ui_font_text(scr, TF_BODY, g.x + px * 4, y + g.rowH / 2, tcap, line, C_TEXT, -1);
		SDL_Rect pill = { g.x + g.w - pillW - px * 3, y + px * 2, pillW, g.rowH - px * 4 };
		ui_fill_round(scr, pill, c->on ? (SDL_Color) { 64, 168, 112, 255 } : (SDL_Color) { 60, 56, 84, 255 }, px * 2);
		ui_label(scr, pill.x + pill.w / 2, pill.y + pill.h / 2, tcap, c->on ? "On" : "Off",
		         c->on ? C_TEXT : (SDL_Color) { 160, 156, 184, 255 });
	}
	ui_clip(scr, NULL);
	/* scroll bar */
	int maxS = cheat_max_scroll(&g);
	if (maxS > 0) {
		int total = g.listH + maxS;
		int bh = SDL_max(px * 6, g.listH * g.listH / total);
		int by = g.top + (g.listH - bh) * cheatScroll / maxS;
		ui_fill_round(scr, (SDL_Rect) { r.w - px * 4, by, px * 2, bh }, C_BTN_EDGE, px);
	}
	/* footer: the download's outcome or what it does, or the selected cheat's whole name when the row had to cut it */
	if (!cheatNote[0] && !cheats.n && files_access_missing()) {
		char hint[400];
		files_access_hint(hint, sizeof(hint));
		ui_font_wrap(scr, TF_BODY, px * 6, g.footY - tcap / 2, r.w - px * 12, tcap, hint, C_GOLD);
	} else if (cheatNote[0] || (cheatSel >= 0 && cheatSel < nCheatRows && cheatRows[cheatSel] == CHEAT_ROW_DL)) {
		const char* note = cheatNote[0] ? cheatNote
		                   : cheatDlHave ? tr("Gets this game's cheats from libretro-database again, replacing the ones downloaded before (CC BY-SA 4.0)")
		                                 : tr("Gets this game's cheats from libretro-database, the same ones RetroArch uses (CC BY-SA 4.0)");
		ui_font_wrap(scr, TF_BODY, px * 6, g.footY - tcap / 2, r.w - px * 12, tcap, note, C_GOLD);
	} else if (cheatSel >= 0 && cheatSel < nCheatRows && cheatRows[cheatSel] >= 0 &&
	    ui_font_width(TF_BODY, tcap, cheats.items[cheatRows[cheatSel]].desc) > nameW) {
		ui_font_wrap(scr, TF_BODY, px * 6, g.footY - tcap / 2, r.w - px * 12, tcap, cheats.items[cheatRows[cheatSel]].desc,
		             C_GOLD);
	}
	char count[48];
	snprintf(count, sizeof(count), tr("%d on"), cheats_on(&cheats));
	ui_font_text(scr, TF_BODY, r.w - px * 4, r.h - g.tpx * 5, tcap, count, C_DIS, 1);
}

/* ---------------------------------------------------------------- patches screen (GEN-9)
 *
 * "Patches" on the Extras page: the game's patches folder's files with an
 * On/Off pill each, the file beside the ROM (always on, applied first), and
 * two switches for the patched game's own battery save and states. The ones
 * on come first, numbered in the order they're applied; X (or a tap on the
 * number) picks one up to move it. Switching a patch asks first: A again
 * restarts the game with the change, Y keeps it for later, B calls it off;
 * while the choice isn't what the game started with, a "Restart" row at the
 * top does it. Each patch is tried on the ROM as the list opens, and the
 * ones on are tried together, in order, so the list can say which can't
 * follow which (a UPS, BPS or xdelta is made for the unchanged ROM) and which
 * change the same bytes. */
static bool patchReload; /* the game restarted for a patch switched on or off: no auto-load */
static bool patchReloadNext;
/* (GEN-9) a change that can't upset the saves: the moment saved here before
 * the game reopens with it, and loaded straight back, so it carries on */
static bool patchHandoffNext;
static char patchHandoff[1100];
uint32_t doCrc32(const void* buf, size_t size); /* (libmgba's: its header wants zlib.h) */
static int patchScroll, patchArmed = -1;
static bool patchesOpen, patchMoving;
static char patchNote[300];
static int patchPressRow = -1, patchPressY, patchPressScroll;
static bool patchDragging;
static int patchGenSeen = -1;
static int game_screen(void);
static void patch_shapes(void) {
	/* WS-6: GBA DS's widescreen patches offered at the screens' shapes (the game's first) */
	int gs = game_screen(), sh[2][2], n = 0;
	for (int k = 0; k < nScreens && k < 2; ++k) {
		int s = k == 0 ? gs : 1 - gs;
		if (s < 0 || s >= nScreens) continue;
		sh[n][0] = screens[s].rect.w, sh[n][1] = screens[s].rect.h, ++n;
	}
	patchlist_shapes(sh, n);
}
static void patch_rebuild(void) {
	patch_shapes();
	patchlist_rebuild();
}

static void open_patches(void) {
	nPatchRows = 0;
	patchSel = patchScroll = 0;
	patchArmed = -1;
	patchMoving = false;
	patchNote[0] = 0;
	patchPressRow = -1;
	patchlist_set(romPath, emu.gameCode, emu.fileCrc);
	patchlist_scan(cfg);
	patchGenSeen = patchdl_generation();
	patch_rebuild();
	patchSel = 0;
	patchesOpen = true;
}

static bool patch_is_on(const PatchRow* r) {
	if (r->kind == PR_SAVE) return patchChoice.sepSave;
	if (r->kind == PR_STATES) return patchChoice.sepStates;
	if (r->kind == PR_BESIDE) return true;
	return r->kind == PR_PATCH && r->order >= 0;
}

static bool patch_row_text_only(int kind) {
	return kind == PR_HEADER || kind == PR_SUMMARY || kind == PR_EMPTY;
}

static int patch_max_scroll(const CheatGeom* g) {
	return SDL_max(0, nPatchRows * (g->rowH + g->gap) - g->gap - g->listH);
}

static void patch_keep_visible(int scr) {
	CheatGeom g = cheat_geom(scr);
	int y = patchSel * (g.rowH + g.gap);
	if (y < patchScroll) patchScroll = y;
	if (y + g.rowH > patchScroll + g.listH) patchScroll = y + g.rowH - g.listH;
	patchScroll = SDL_clamp(patchScroll, 0, patch_max_scroll(&g));
}

/* GEN-9: patches that only work in one order, put in it (and saved); the note says why */
static bool patch_order_now(void) {
	char why[600];
	if (!patch_choice_order(patchDir, emu.gameCode, &patchChoice, why, sizeof(why))) return false;
	patch_choice_save(gp.patches, &patchChoice);
	snprintf(patchNote, sizeof(patchNote), "%s", why);
	return true;
}

/* the one picked up (X) a place up or down among the ones on */
static void patch_shift(int dir) {
	if (patchSel < 0 || patchSel >= nPatchRows) return;
	int i = patchRows[patchSel].order, j = i + dir;
	if (i < 0 || j < 0 || j >= patchChoice.nOn) return;
	char t[256];
	memcpy(t, patchChoice.on[i], sizeof(t));
	memcpy(patchChoice.on[i], patchChoice.on[j], sizeof(t));
	memcpy(patchChoice.on[j], t, sizeof(t));
	patch_choice_save(gp.patches, &patchChoice);
	fprintf(stderr, "patches: %s moved to %d\n", t, j + 1);
	patch_order_now();
	patch_rebuild();
	patch_keep_visible(ui_touch_screen());
}

static void patch_move(int dir) {
	if (patchMoving) {
		patch_shift(dir);
		return;
	}
	for (int i = patchSel + dir; i >= 0 && i < nPatchRows; i += dir) {
		if (!patch_row_text_only(patchRows[i].kind)) {
			patchSel = i;
			break;
		}
	}
	patchArmed = -1;
	patchNote[0] = 0;
	patch_keep_visible(ui_touch_screen());
}

/* X (or a tap on its number): pick the selected patch up to move it, or put it down */
static void patch_pick_up(void) {
	patchArmed = -1;
	if (patchMoving) {
		patchMoving = false;
		snprintf(patchNote, sizeof(patchNote), "%s",
		         patch_choice_same(&patchChoice, &patchStarted) ? tr("As the game started"): tr("Restart from the top row to play with this order"));
		return;
	}
	const PatchRow* r = patchSel >= 0 && patchSel < nPatchRows ? &patchRows[patchSel] : NULL;
	if (!r || r->kind != PR_PATCH || r->order < 0) return;
	if (patchChoice.nOn < 2) {
		snprintf(patchNote, sizeof(patchNote), tr("Only patches that are on have an order, and this is the only one"));
		return;
	}
	patchMoving = true;
	snprintf(patchNote, sizeof(patchNote), tr("Moving it. Press Up or Down, or tap where it goes, then A (or tap it again). Patches lower in the list are applied later"));
}

/* Can the game carry on from this moment with the patches as chosen (GEN-9)?
 * The patched ROM the same size as the one playing, and the battery save and
 * save states the same files. */
static bool patch_live_ok(void) {
	char code[5] = "????";
	emu_rom_file_code(romPath, code);
	size_t nowN = 0, newN = 0;
	int nowR = PATCH_NONE, newR = PATCH_NONE;
	free(emu_rom_read_played(romPath, &nowN, &nowR, NULL, NULL));
	char files[PATCH_ON_MAX + 1][1024];
	int n = patch_plan(cfg, romPath, code, &patchChoice, files, PATCH_ON_MAX + 1);
	free(emu_rom_read_patched(romPath, files, n, &newN, &newR, NULL));
	if (!nowN || nowN != newN) return false;
	GamePaths a, b;
	game_paths(cfg, romPath, &a);
	game_paths(cfg, romPath, &b);
	if (nowR == PATCH_APPLIED || nowR == PATCH_PARTIAL) game_paths_patched(cfg, &a, &patchStarted);
	if (newR == PATCH_APPLIED || newR == PATCH_PARTIAL) game_paths_patched(cfg, &b, &patchChoice);
	return !strcmp(a.sav, b.sav) && !strcmp(a.quick, b.quick) && !strcmp(a.autoState, b.autoState);
}

static bool state_save(const char* path);
/* the restart for a change: carrying on from this moment when it can */
static bool patch_restart(void) {
	patchReloadNext = true;
	patchHandoffNext = false;
	if (patch_live_ok()) {
		snprintf(patchHandoff, sizeof(patchHandoff), "%s/%s.patch-switch.state", cfg->stateDir, gp.base);
		patchHandoffNext = state_save(patchHandoff);
	}
	fprintf(stderr, "patches: %s\n", patchHandoffNext ? "carrying on with the change" : "restarting with the change");
	return true;
}

/* A on a row (or a tap). Returns true when the game is to restart (GEN-9). */
static bool patch_choose(int row, bool later) {
	if (row < 0 || row >= nPatchRows) return false;
	PatchRow* r = &patchRows[row];
	if (patchMoving) {
		patch_pick_up();
		return false;
	}
	if (r->kind == PR_SAVE || r->kind == PR_STATES) {
		bool* v = r->kind == PR_SAVE ? &patchChoice.sepSave : &patchChoice.sepStates;
		*v = !*v;
		patch_choice_save(gp.patches, &patchChoice);
		snprintf(patchNote, sizeof(patchNote), "%s", patchChoice.nOn ? tr("Used from the next time the game starts"): tr("Saved for when a patch is on"));
		return false;
	}
	if (r->kind == PR_RESTART) {
		if (later) return false;
		if (patchArmed != row) {
			patchArmed = row;
			snprintf(patchNote, sizeof(patchNote), "%s",
			         patch_live_ok() ? tr("Are you sure? Press A to use them now and carry on from here, or B to cancel"): tr("Are you sure? Save your game first. Press A to restart now, or B to cancel"));
			return false;
		}
		patchArmed = -1;
		return patch_restart();
	}
	if (r->kind == PR_DOWNLOAD) {
		if (later) return false;
		if (patchArmed != row) {
			patchArmed = row;
			snprintf(patchNote, sizeof(patchNote), "%s", tr("Are you sure? Save your game first. Press A to download it, switch it on and restart, or B to cancel"));
			return false;
		}
		patchArmed = -1;
		const PatchEntry* e = NULL;
		for (int i = 0; i < nWideOffer; ++i)
			if (!strcmp(wideOffer[i].file, r->file)) e = &wideOffer[i];
		if (!e) return false;
		ui_notice(tr("Downloading the widescreen patch..."), e->file);
		char err[300] = "";
		if (!patchdl_fetch(e, patchDir, err, sizeof(err))) {
			snprintf(patchNote, sizeof(patchNote), "%s", tr(err));
			return false;
		}
		char file[256];
		snprintf(file, sizeof(file), "%s", e->file);
		open_patches(); /* (the new file read like the others) */
		PatchInfo* pi = patch_info(file);
		if (!pi || !pi->usable || !pi->wide.found) {
			snprintf(patchNote, sizeof(patchNote), "%s", tr("Downloaded, but it doesn't fit this ROM, so it's left off"));
			return false;
		}
		patch_wide_alone(file);
		if (patchChoice.nOn >= PATCH_ON_MAX) {
			snprintf(patchNote, sizeof(patchNote), tr("Downloaded. Up to %d patches can be on at once, so switch one off first"), PATCH_ON_MAX);
			patch_rebuild();
			return false;
		}
		snprintf(patchChoice.on[patchChoice.nOn++], sizeof(patchChoice.on[0]), "%s", file);
		patch_choice_save(gp.patches, &patchChoice);
		fprintf(stderr, "patches: %s downloaded and switched on\n", file);
		return patch_restart();
	}
	if (r->kind != PR_PATCH) return false;
	bool on = patch_is_on(r);
	if (!on && !r->usable) {
		snprintf(patchNote, sizeof(patchNote), "%s", r->note);
		return false;
	}
	if (!on && patchChoice.nOn >= PATCH_ON_MAX) {
		snprintf(patchNote, sizeof(patchNote), tr("Up to %d patches can be on at once"), PATCH_ON_MAX);
		return false;
	}
	if (patchArmed != row) {
		patchArmed = row;
		/* (what A would do: tried on a copy of the choice) */
		PatchChoice keep = patchChoice;
		if (on) {
			for (int k = r->order; k + 1 < patchChoice.nOn; ++k) memcpy(patchChoice.on[k], patchChoice.on[k + 1], sizeof(patchChoice.on[0]));
			--patchChoice.nOn;
		} else {
			const PatchInfo* pi = patch_info(r->file);
			if (pi && pi->wide.found) patch_wide_alone(r->file);
			snprintf(patchChoice.on[patchChoice.nOn++], sizeof(patchChoice.on[0]), "%s", r->file);
		}
		bool live = patch_live_ok();
		patchChoice = keep;
		if (live)
			snprintf(patchNote, sizeof(patchNote), tr("Are you sure? Press A to switch it %s now and carry on from here, Y to make more changes first, or B to cancel"),
			         on ? tr("off"): tr("on"));
		else
			snprintf(patchNote, sizeof(patchNote),
			         tr("Are you sure? Save your game first. Press A to restart %s it now, Y to make more changes first, or B to cancel"),
			         on ? tr("without"): tr("with"));
		return false;
	}
	patchArmed = -1;
	char file[256];
	snprintf(file, sizeof(file), "%s", r->file);
	if (on) {
		int i = r->order;
		for (int k = i; k + 1 < patchChoice.nOn; ++k) memcpy(patchChoice.on[k], patchChoice.on[k + 1], sizeof(patchChoice.on[0]));
		--patchChoice.nOn;
	} else {
		const PatchInfo* pi = patch_info(file);
		if (pi && pi->wide.found) patch_wide_alone(file); /* (WS-1: one widescreen patch at a time) */
		snprintf(patchChoice.on[patchChoice.nOn++], sizeof(patchChoice.on[0]), "%s", file); /* (applied last) */
	}
	patch_choice_save(gp.patches, &patchChoice);
	fprintf(stderr, "patches: %s %s%s\n", file, on ? "switched off" : "switched on", later ? ", for later" : "");
	const bool reordered = patch_order_now();
	if (later) {
		patch_rebuild();
		patch_keep_visible(ui_touch_screen());
		if (!reordered) /* (else the note says why the order changed) */
			snprintf(patchNote, sizeof(patchNote), "%s", patch_choice_same(&patchChoice, &patchStarted) ? tr("As the game started"): tr("Restart from the top row to play with it, or it's used from the next start"));
		return false;
	}
	return patch_restart();
}

/* is screen-local x on the number of a patch that's on (to pick it up) */
static bool patch_on_number(int scr, int row, int x) {
	CheatGeom g = cheat_geom(scr);
	return row >= 0 && row < nPatchRows && patchRows[row].kind == PR_PATCH && patchRows[row].order >= 0 && patchChoice.nOn > 1 &&
	       x < g.x + g.px * 14;
}

/* row under screen-local y, or -1 */
static int patch_row_at(int scr, int x, int y) {
	CheatGeom g = cheat_geom(scr);
	if (y < g.top || y >= g.top + g.listH || x < g.x || x >= g.x + g.w) return -1;
	int ly = y - g.top + patchScroll;
	int row = ly / (g.rowH + g.gap);
	if (ly % (g.rowH + g.gap) >= g.rowH || row >= nPatchRows) return -1;
	return row;
}

static void draw_patches(int scr) {
	if (patchdl_generation() != patchGenSeen) {
		/* (GEN-39, WS-6: the list came: its offers in) */
		patchGenSeen = patchdl_generation();
		patch_rebuild();
	}
	CheatGeom g = cheat_geom(scr);
	SDL_Rect r = screens[scr].rect;
	float px = g.px;
	int rad = menu_geom(scr).rad, cap = menu_geom(scr).cap;
	SDL_Rect b = tab_rect(scr, 0), t = tab_rect(scr, 1);
	ui_fill_round(scr, b, C_BTN, rad);
	ui_label(scr, b.x + b.w / 2, b.y + b.h / 2, cap, "Back", C_TEXT);
	ui_fill_round(scr, t, C_BTN_EDGE, rad);
	ui_label(scr, t.x + t.w / 2, t.y + t.h / 2, cap, "Patches", (SDL_Color) { 20, 16, 36, 255 });
	SDL_Rect clip = { screens[scr].rect.x, screens[scr].rect.y + g.top, r.w, g.listH };
	ui_clip(scr, &clip);
	int tcap = g.tpx * 5;
	int pillW = ui_label_width(scr, tcap, "Restart") + px * 8;
	int nameW = g.w - pillW - px * 10;
	for (int i = 0; i < nPatchRows; ++i) {
		int y = g.top + i * (g.rowH + g.gap) - patchScroll;
		if (y + g.rowH <= g.top || y >= g.top + g.listH) continue;
		const PatchRow* pr = &patchRows[i];
		char line[300];
		if (patch_row_text_only(pr->kind)) {
			fit_text(line, sizeof(line), pr->kind == PR_HEADER ? TF_BOLD : TF_BODY, tcap, pr->label, g.w - px * 4);
			ui_font_text(scr, pr->kind == PR_HEADER ? TF_BOLD : TF_BODY, g.x + px * 2, y + g.rowH / 2, tcap, line,
			             pr->kind == PR_HEADER ? C_GOLD : pr->kind == PR_SUMMARY ? C_TEXT : C_DIS, -1);
			continue;
		}
		bool sel = i == patchSel;
		SDL_Rect row = { g.x, y, g.w, g.rowH };
		ui_key(scr, row, rad, sel ? KEY_SEL : KEY_PLAIN);
		bool on = patch_is_on(pr);
		bool dim = pr->kind == PR_PATCH && !pr->usable && !on;
		bool moving = sel && patchMoving;
		fit_text(line, sizeof(line), TF_BODY, tcap, pr->label, nameW);
		/* (a patch that shares bytes with one above it: its name in gold) */
		ui_font_text(scr, TF_BODY, g.x + px * 4, y + g.rowH / 2, tcap, line, dim ? C_DIS : on && pr->chain == 1 ? C_GOLD : C_TEXT, -1);
		const char* pill = i == patchArmed ? N_("Sure?"): moving        ? N_("Move"): pr->kind == PR_RESTART ? "Restart": pr->kind == PR_DOWNLOAD ? N_("Get")
		                   : pr->kind == PR_BESIDE  ? (pr->chain == 2 ? N_("Fails"): N_("Always"))
		                   : dim                    ? "-"
		                   : on && pr->chain == 2   ? N_("Fails"): on                     ? "On"
		                                            : "Off";
		bool gold = i == patchArmed || moving || pr->kind == PR_RESTART;
		SDL_Rect pl = { g.x + g.w - pillW - px * 3, y + px * 2, pillW, g.rowH - px * 4 };
		SDL_Color pc = gold                   ? C_GOLD
		               : on && pr->chain == 2 ? (SDL_Color) { 176, 72, 72, 255 }
		               : on                   ? (SDL_Color) { 64, 168, 112, 255 }
		                                      : (SDL_Color) { 60, 56, 84, 255 };
		ui_fill_round(scr, pl, pc, px * 2);
		ui_label(scr, pl.x + pl.w / 2, pl.y + pl.h / 2, tcap, pill,
		         gold ? (SDL_Color) { 20, 16, 36, 255 } : on ? C_TEXT : (SDL_Color) { 160, 156, 184, 255 });
	}
	ui_clip(scr, NULL);
	int maxS = patch_max_scroll(&g);
	if (maxS > 0) {
		int total = g.listH + maxS;
		int bh = SDL_max(px * 6, g.listH * g.listH / total);
		int by = g.top + (g.listH - bh) * patchScroll / maxS;
		ui_fill_round(scr, (SDL_Rect) { r.w - px * 4, by, px * 2, bh }, C_BTN_EDGE, px);
	}
	/* footer: what was just done or asked, else what the selected row is */
	const char* foot = patchNote[0] ? patchNote : (patchSel >= 0 && patchSel < nPatchRows ? patchRows[patchSel].note : "");
	if (foot[0]) ui_font_wrap(scr, TF_BODY, px * 6, g.footY - tcap / 2, r.w - px * 12, tcap, foot, C_GOLD);
}

/* a button page with more rows than ROW_VIS scrolls: itemTop is its first row shown */
static int itemTop;
static bool item_shown(int i) {
	return itemRow[i] >= itemTop && itemRow[i] + item_span(menuItems[i]) <= itemTop + ROW_VIS;
}
/* the selected button kept on screen */
static void items_scroll_to_sel(void) {
	if (itemRow[menuSel] < itemTop) itemTop = itemRow[menuSel];
	if (itemRow[menuSel] + item_span(menuItems[menuSel]) > itemTop + ROW_VIS) itemTop = itemRow[menuSel] + item_span(menuItems[menuSel]) - ROW_VIS;
	itemTop = SDL_clamp(itemTop, 0, SDL_max(0, nMenuRows - ROW_VIS));
}
static SDL_Rect item_rect(int scr, int i) {
	MenuGeom g = menu_geom(scr);
	SDL_Rect r = { g.margin, g.top + (itemRow[i] - itemTop) * (g.h + g.gap), g.w, g.h * item_span(menuItems[i]) + g.gap * (item_span(menuItems[i]) - 1) };
	if (itemSide[i] >= 0) {
		int hw = (g.w - g.gap) / 2;
		r.x += itemSide[i] * (g.w - hw);
		r.w = hw;
	}
	return r;
}

/* box t of n across the top of the menu: the page tabs (n = N_PAGES), or
 * Back and the title on the cheats / achievements screens (n = 2) */
static SDL_Rect top_box(int scr, int t, int n) {
	MenuGeom g = menu_geom(scr);
	if (n == N_PAGES) {
		/* the page tabs (icons, drawn by draw_tab_icon) between the L1 / R1 prompts, sharing the width */
		int x = g.margin + g.prompt + g.gap, avail = g.w - (g.prompt + g.gap) * 2 - g.gap * (n - 1);
		int x0 = x + t * avail / n + t * g.gap, x1 = x + (t + 1) * avail / n + t * g.gap;
		return (SDL_Rect) { x0, g.tabY, x1 - x0, g.h };
	}
	int tw = (g.w - g.gap * (n - 1)) / n;
	return (SDL_Rect) { g.margin + t * (tw + g.gap), g.tabY, tw, g.h };
}

static SDL_Rect tab_rect(int scr, int t) {
	return top_box(scr, t, 2);
}

/* A page of the pause menu in the issue #112 look (the save-state grid's): the backdrop, "‹  Title"
 * at the top (a tap on it goes back), the content, and the help bar (the logo, the prompts) */
typedef struct { SDL_Rect r, head, body, help; float u; } PgGeom;
static PgGeom pg_geom(int scr) {
	PgGeom g;
	g.r = screens[scr].rect;
	g.r.x = g.r.y = 0;
	g.u = SDL_min(g.r.h / 768.0f, g.r.w / 600.0f);
	float u = g.u;
	int side = (int) (16 * u), gap = (int) (8 * u), helpH = (int) (58 * u);
	g.help = (SDL_Rect) { 0, g.r.h - helpH, g.r.w, helpH };
	g.head = (SDL_Rect) { side, (int) (8 * u), g.r.w - side * 2, (int) (48 * u) };
	int top = g.head.y + g.head.h + gap;
	g.body = (SDL_Rect) { side, top, g.r.w - side * 2, g.help.y - gap - top };
	return g;
}
/* the back arrow and title's half of the heading */
static bool pg_back_at(int scr, int x, int y) {
	PgGeom g = pg_geom(scr);
	return y >= 0 && y < g.head.y + g.head.h && x < g.r.w / 2;
}
static int hint_width(int scr, int cap, const char* btn, const char* words);
static int draw_btn_hint(int scr, int x, int cy, int cap, const char* btn, const char* words);
static void pg_draw(int scr, const char* title, int nHints, const char* const* btns, const char* const* words) {
	PgGeom g = pg_geom(scr);
	float u = g.u;
	ui_backdrop(scr, g.r);
	char t[160];
	snprintf(t, sizeof(t), "\u2039  %s", tr(title));
	ui_font_text_as_is(scr, TF_BOLD, g.head.x + (int) (4 * u), g.head.y + g.head.h / 2, (int) (21 * u), t, C_TEXT, -1);
	ui_fill(scr, g.help, ui_accent_color(AC_HEADER));
	int hc = ui_ctr_menus() ? 7 : (int) (13 * u), cy = g.help.y + g.help.h / 2; /* (the 3DS: Settings' size, HW-18) */
	static SDL_Texture* logoT[2];
	static int logoW, logoH;
	if (!ui_ctr_menus() && !logoT[0] && !logoT[1]) ui_load_brand(BRAND_LOGO, logoT, &logoW, &logoH); /* (not drawn on the 3DS) */
	int lh = (int) (26 * u), lw = logoH ? logoW * lh / logoH : 0, lx = (int) (20 * u);
	if (ui_ctr_menus()) lh = SDL_min(14, g.help.h - 4), ui_brand_exact(scr, BRAND_LOGO, lx, cy - lh / 2, lh); /* (shrunk by averaging, tall enough to read: HW-18) */
	else if (lw) ui_image(scr, logoT, logoW, logoH, "stretch", &(SDL_Rect) { lx, cy - lh / 2, lw, lh });
	int tw = 0;
	for (int i = 0; i < nHints; ++i) tw += hint_width(scr, hc, btns[i], words[i]);
	int x = g.r.w - (int) (14 * u) - tw;
	for (int i = 0; i < nHints; ++i) x = draw_btn_hint(scr, x, cy, hc, btns[i], words[i]);
}

/* ---------------------------------------------------------------- bug report note
 *
 * After the bug button (the quick bar's, or Extras > Submit a Bug Report),
 * the game paused: a note for the report, typed on a keyboard on the
 * touchscreen (or with the D-pad and A), written at the top of the
 * report's info file. Skip, or Done with nothing typed, saves it without
 * one. The report is the moment the button was pressed: its files are
 * gathered then (bug_report), and zipped with the note (bug_finish). */
static bool noteOpen;
static bool noteFromBar;   /* the quick bar's button: done closes the menu too */
static char noteText[241];
static int noteLen;
static bool noteShift;
static int noteRow, noteCol; /* the key the D-pad is on */
static int notePressKey = -1;
static bool bug_finish(const char* note, char* out, size_t outSize);
static void note_open(bool fromBar);
static void note_done(bool keep);

/* the keys: rows of labels, "\x01" Shift, "\x02" Del, "\x03" Space, "\x04" Done */
#define NOTE_ROWS 5
static const char* const noteKeys[NOTE_ROWS][11] = {
	{ "1", "2", "3", "4", "5", "6", "7", "8", "9", "0" },
	{ "q", "w", "e", "r", "t", "y", "u", "i", "o", "p" },
	{ "a", "s", "d", "f", "g", "h", "j", "k", "l", "'" },
	{ "\x01", "z", "x", "c", "v", "b", "n", "m", ",", ".", "\x02" },
	{ "\x03", "\x04" },
};
static const char* const noteShifted[10] = { "!", "?", "\"", "-", ":", ";", "/", "(", ")", "&" };
static int note_row_len(int r) {
	int n = 0;
	while (n < 11 && noteKeys[r][n]) ++n;
	return n;
}
/* a key's width in twelfths of the row: Shift and Del a half wider, Space most of the last row */
static int note_key_units(int r, int c) {
	const char* k = noteKeys[r][c];
	if (k[0] == '\x01' || k[0] == '\x02') return 15;
	if (k[0] == '\x03') return 80;
	if (k[0] == '\x04') return 40;
	return 10;
}
typedef struct { SDL_Rect field; int top, rowH, gap; } NoteGeom;
static NoteGeom note_geom(int scr) {
	PgGeom pg = pg_geom(scr);
	NoteGeom g;
	g.gap = (int) (8 * pg.u);
	g.field = (SDL_Rect) { pg.body.x, pg.body.y, pg.body.w, pg.body.h / 4 };
	g.top = g.field.y + g.field.h + g.gap * 2;
	g.rowH = (pg.body.y + pg.body.h - g.top - g.gap * (NOTE_ROWS - 1)) / NOTE_ROWS;
	return g;
}
static SDL_Rect note_key_rect(int scr, int r, int c) {
	PgGeom pg = pg_geom(scr);
	struct { int margin, w; } mg = { pg.body.x, pg.body.w };
	NoteGeom g = note_geom(scr);
	int n = note_row_len(r), units = 0, before = 0;
	for (int i = 0; i < n; ++i) units += note_key_units(r, i), before += i < c ? note_key_units(r, i) : 0;
	int avail = mg.w - g.gap * (n - 1);
	int x0 = mg.margin + before * avail / units + c * g.gap, x1 = mg.margin + (before + note_key_units(r, c)) * avail / units + c * g.gap;
	return (SDL_Rect) { x0, g.top + r * (g.rowH + g.gap), x1 - x0, g.rowH };
}
static const char* note_key_label(int r, int c) {
	const char* k = noteKeys[r][c];
	static char up[4];
	switch (k[0]) {
	case '\x01': return noteShift ? "ABC" : "abc";
	case '\x02': return N_("Del");
	case '\x03': return N_("Space");
	case '\x04': return noteLen ? N_("Done"): N_("Done (no note)");
	}
	if (!noteShift) return k;
	if (r == 0) return noteShifted[c];
	if (k[0] >= 'a' && k[0] <= 'z') return up[0] = (char) (k[0] - 32), up[1] = 0, up;
	return k;
}
static void note_type(const char* s) {
	size_t n = strlen(s);
	if (noteLen + n < sizeof(noteText)) memcpy(noteText + noteLen, s, n), noteLen += (int) n, noteText[noteLen] = 0;
}
/* a key pressed (touch or A) */
static void note_press(int r, int c) {
	const char* k = noteKeys[r][c];
	switch (k[0]) {
	case '\x01': noteShift = !noteShift; return;
	case '\x02': if (noteLen) noteText[--noteLen] = 0; return;
	case '\x03': note_type(" "); return;
	case '\x04': note_done(true); return;
	}
	note_type(note_key_label(r, c));
	noteShift = false; /* (one letter, as on a phone) */
}
static bool note_key_at(int scr, int x, int y, int* r, int* c) {
	for (int i = 0; i < NOTE_ROWS; ++i) {
		for (int j = 0; j < note_row_len(i); ++j) {
			SDL_Rect k = note_key_rect(scr, i, j);
			if (x >= k.x && x < k.x + k.w && y >= k.y && y < k.y + k.h) return *r = i, *c = j, true;
		}
	}
	return false;
}
/* the D-pad: across a row (round at the ends), or to the key above / below nearest across */
static void note_move(int scr, int dr, int dc) {
	if (dc) {
		int n = note_row_len(noteRow);
		noteCol = (noteCol + dc + n) % n;
		return;
	}
	SDL_Rect k = note_key_rect(scr, noteRow, noteCol);
	int cx = k.x + k.w / 2;
	noteRow = (noteRow + dr + NOTE_ROWS) % NOTE_ROWS;
	int best = 0, bd = INT_MAX;
	for (int j = 0; j < note_row_len(noteRow); ++j) {
		SDL_Rect o = note_key_rect(scr, noteRow, j);
		int d = abs(o.x + o.w / 2 - cx);
		if (d < bd) bd = d, best = j;
	}
	noteCol = best;
}
static void draw_note(int scr) {
	PgGeom pg = pg_geom(scr);
	NoteGeom g = note_geom(scr);
	float u = pg.u;
	int rad = (int) (12 * u), cap = (int) (19 * u);
	/* the page: "‹  Bug report" (a tap skips the note), the prompts */
	static const char* const hb[4] = { "A", "X", "B", "START" };
	static const char* const hw[4] = { N_("type"), N_("space"), N_("delete"), N_("done") };
	pg_draw(scr, N_("Bug report"), 4, hb, hw);
	/* the note so far, with a cursor; the hint while it's empty: a sunken well */
	ui_fill_round(scr, g.field, ui_accent_color(AC_ROW), rad);
	int tc = SDL_max(4, (int) (16 * u)), pad = (int) (14 * u);
	SDL_Rect clip = { screens[scr].rect.x + g.field.x, screens[scr].rect.y + g.field.y, g.field.w, g.field.h };
	ui_clip(scr, &clip);
	if (!noteLen) {
		ui_font_wrap(scr, TF_BODY, g.field.x + pad, g.field.y + pad / 2, g.field.w - pad * 2, tc,
		             "Add a note if you like. What happened, and what did you expect?", C_DIS);
	} else {
		char shown[sizeof(noteText) + 4];
		snprintf(shown, sizeof(shown), "%s%s", noteText, (SDL_GetTicks() / 500) & 1 ? "|" : "");
		ui_font_wrap(scr, TF_BODY, g.field.x + pad, g.field.y + pad / 2, g.field.w - pad * 2, tc, shown, C_TEXT);
	}
	ui_clip(scr, NULL);
	/* the keys */
	int kc = SDL_min(cap, g.rowH * 2 / 5);
	for (int r = 0; r < NOTE_ROWS; ++r) {
		for (int c = 0; c < note_row_len(r); ++c) {
			SDL_Rect k = note_key_rect(scr, r, c);
			bool sel = r == noteRow && c == noteCol;
			bool lit = noteKeys[r][c][0] == '\x01' && noteShift; /* (the special keys look like the others, Shift lit while on) */
			ui_key(scr, k, rad, sel ? KEY_SEL : lit ? KEY_LIT : KEY_PLAIN);
			ui_label(scr, k.x + k.w / 2, k.y + k.h / 2, kc, note_key_label(r, c), C_TEXT);
		}
	}
}

/* The device's battery, 0-100, or -1 if unknown: the battery in
 * /sys/class/power_supply (ROCKNIX), else SDL's (Android). Read at most
 * every 5 seconds. */
static int battery_percent(void) {
	static int pct = -1;
	static Uint32 last;
	static bool read;
	Uint32 now = SDL_GetTicks();
	if (read && now - last < 5000) return pct;
	read = true;
	last = now;
	pct = -1;
#ifndef __ANDROID__
	DIR* d = opendir("/sys/class/power_supply");
	if (d) {
		struct dirent* de;
		while (pct < 0 && (de = readdir(d))) {
			if (de->d_name[0] == '.') continue;
			char path[512], type[32] = "";
			snprintf(path, sizeof(path), "/sys/class/power_supply/%s/type", de->d_name);
			FILE* f = fopen(path, "r");
			if (!f) continue;
			if (!fgets(type, sizeof(type), f)) type[0] = 0;
			fclose(f);
			if (strncmp(type, "Battery", 7)) continue;
			snprintf(path, sizeof(path), "/sys/class/power_supply/%s/capacity", de->d_name);
			f = fopen(path, "r");
			if (!f) continue;
			int v;
			if (fscanf(f, "%d", &v) == 1 && v >= 0 && v <= 100) pct = v;
			fclose(f);
		}
		closedir(d);
	}
#endif
	if (pct < 0) {
		int p = -1;
		SDL_PowerState st = SDL_GetPowerInfo(NULL, &p);
		if (st != SDL_POWERSTATE_UNKNOWN && st != SDL_POWERSTATE_NO_BATTERY && p >= 0) pct = p;
	}
	return pct;
}

/* the pause menu sliding in or out (issue #112): only the touch screen moves; what draw_menu puts on
 * the other screens (the dimming, "Paused", the clock) stays where it is, one window or two */
static int menuSlideDy;
static void menu_unslid(bool on) {
	if (!menuSlideDy) return;
	int ts = ui_touch_screen();
	if (on) ui_slide(ts, 0, 0, NULL);
	else ui_slide(ts, 0, menuSlideDy, NULL);
}

/* "Paused" in the middle of the other screen, on a key; with Show ROM Path on, the game's file at its
 * bottom as on the game list (GEN-21) */
static void draw_paused_label_(int o);
static void draw_paused_label(int o) {
	menu_unslid(true);
	draw_paused_label_(o);
	menu_unslid(false);
}
static void draw_paused_label_(int o) {
	library_rom_path_band(cfg, o, romPath);
	float px = ui_px(o) + 1;
	int cap = px * 7 * 34 / 35, tw = ui_font_width(TF_BOLD, cap, "Paused"), padX = px * 10, h = cap * 2 + px * 8;
	SDL_Rect r = screens[o].rect;
	SDL_Rect k = { (r.w - tw) / 2 - padX, (r.h - h) / 2, tw + padX * 2, h };
	ui_key(o, k, px * 4, KEY_PLAIN);
	ui_label(o, r.w / 2, r.h / 2, cap, "Paused", ui_theme_light() ? ui_key_ink() : C_GOLD); /* (dark grey on the light theme's keys) */
}

/* Status text on the top (first) screen while paused, with a drop shadow:
 * align -1 at the top left, 1 at the top right. */
static void draw_status(const char* text, int align) {
	int s = 0; /* the top screen, whatever is on it */
	float px = ui_px(s);
	int cap = px * 5;
	int x = align < 0 ? (int) (px * 5) : screens[s].rect.w - (int) (px * 5), cy = px * 7;
	/* on a key, so it shows over the game's picture (dark or light, as the menus) */
	int tw = ui_font_width(TF_BOLD, cap, text), padX = px * 4, h = cap * 2 + px * 3;
	SDL_Rect k = { align < 0 ? x - padX : x - tw - padX, cy - h / 2, tw + padX * 2, h };
	ui_key(s, k, px * 3, KEY_PLAIN);
	ui_font_text(s, TF_BOLD, x, cy, cap, text, C_TEXT, align);
}

/* While paused: the time (24-hour HH:MM) at the top left of the top screen
 * and the battery level at the top right. */
static void draw_battery(void) {
	char buf[16];
	time_t now = time(NULL);
	struct tm tm;
	if (localtime_r(&now, &tm)) {
		snprintf(buf, sizeof(buf), "%02d:%02d", tm.tm_hour, tm.tm_min);
		if (getenv("GBADS_CLOCK")) snprintf(buf, sizeof(buf), "%.5s", getenv("GBADS_CLOCK")); /* (tests: the same picture each run) */
		draw_status(buf, -1);
	}
	int pct = battery_percent();
	if (pct >= 0) {
		snprintf(buf, sizeof(buf), "%d%%", pct);
		draw_status(buf, 1);
	}
}

/* ---------------------------------------------------------------- the quick bar
 *
 * Swiping up from the bottom of the touchscreen brings up a bar along its
 * bottom, over whatever it shows, without pausing: the time, the battery
 * and the frames a second, then icon buttons: Save State, Load State,
 * Settings (the pause menu), Bug Report (bug_report) and Close GBA DS
 * (tapped twice). In games with another button layout, Controls above.
 * Swiping down, the pause menu opening or 5 seconds untouched put it
 * away. It is drawn inside the second screen's picture (the GBA's 240x160
 * on the touchscreen, every size below in GBA pixels), in the menus' colour
 * (Settings > Display's accent) with the menus' raised keys. It is drawn at
 * the GBA's own resolution (a 240x160 canvas, no smoothing) and scaled up
 * with the picture. */
static bool barOpen;
static float barShown;          /* 0 hidden .. 1 all the way up (sliding) */
static Uint32 barSince;         /* last touched */
static Uint32 barLitAt;         /* a button's action just done: it shows white a moment */
static int barLit = -1;
static Uint32 barExitArmed;     /* Close GBA DS tapped once (a second tap within 3 s closes) */
enum { G_NONE, G_TRACK, G_DONE, G_BTN, G_PIN };
static int barGesture = G_NONE;
static int barBtn = -1;         /* the button under the finger (G_BTN) */
static int barGX, barGY;        /* where the finger went down */
static bool barDownOpen;        /* the bar was up when it went down */
enum { BB_SAVE, BB_LOAD, BB_SETTINGS, BB_BUG, BB_EXIT, BB_COUNT };

/* the bar's panel: a deep tint of the menu colour on the dark theme, the light theme's bar colour on
 * the light one; its edge the selection ring's colour. Its text: white, or the light theme's ink (the
 * bar is drawn in pixels: the menus' text colouring doesn't reach it). */
static SDL_Color bar_panel(void) {
	if (ui_theme_light()) return ui_accent_color(AC_HEADER);
	SDL_Color a = ui_accent_color(AC_SEL_EDGE), d = { 24, 22, 34, 255 };
	return (SDL_Color) { (Uint8) ((a.r * 2 + d.r * 3) / 5), (Uint8) ((a.g * 2 + d.g * 3) / 5), (Uint8) ((a.b * 2 + d.b * 3) / 5), 255 };
}
static SDL_Color bar_text(void) {
	return ui_theme_light() ? (SDL_Color) { 52, 54, 76, 255 } : (SDL_Color) { 236, 236, 244, 255 };
}
#define G_BG bar_panel()
#define G_EDGE ui_accent_color(AC_SEL_RING)
#define G_TEXT bar_text()
static const SDL_Color G_DIS = { 120, 120, 138, 255 }, G_LIT = { 255, 255, 255, 255 };

static const char* const icon_save[] = {
	"XXXXXXXXXXXXX...",
	"XX.XXXXXXX.XXX..",
	"XX.XXXXXXX.XXXX.",
	"XX.XXXX..X.XXXXX",
	"XX.XXXX..X.XXXXX",
	"XX.XXXXXXX.XXXXX",
	"XX.........XXXXX",
	"XXXXXXXXXXXXXXXX",
	"XXXXXXXXXXXXXXXX",
	"XX............XX",
	"XX............XX",
	"XX.XXXXXXXXXX.XX",
	"XX............XX",
	"XX.XXXXXXXXXX.XX",
	"XX............XX",
	"XXXXXXXXXXXXXXXX",
	NULL,
};
static const char* const icon_load[] = {
	"................",
	"XXXXXX..........",
	"XXXXXXX.........",
	"XX...XXXXXXXXX..",
	"XX..........XX..",
	"XX..........XX..",
	"XX..XXXXXXXXXXXX",
	"XX.XXXXXXXXXXXXX",
	"XX.XX........XX.",
	"XXXX........XX..",
	"XXX.........XX..",
	"XXX........XX...",
	"XXXXXXXXXXXXX...",
	"XXXXXXXXXXXX....",
	"................",
	"................",
	NULL,
};
static const char* const icon_gear[] = {
	"......XXXX......",
	"......XXXX......",
	"..XX.XXXXXX.XX..",
	"..XXXXXXXXXXXX..",
	"...XXXXXXXXXX...",
	"..XXXX....XXXX..",
	"XXXXX......XXXXX",
	"XXXXX......XXXXX",
	"XXXXX......XXXXX",
	"XXXXX......XXXXX",
	"..XXXX....XXXX..",
	"...XXXXXXXXXX...",
	"..XXXXXXXXXXXX..",
	"..XX.XXXXXX.XX..",
	"......XXXX......",
	"......XXXX......",
	NULL,
};
static const char* const icon_bug[] = {
	"..X.......X..",
	"...X.....X...",
	"....XXXXX....",
	"...XXXXXXX...",
	".............",
	"X..XXX.XXX..X",
	".X.XXX.XXX.X.",
	"..XXXX.XXXX..",
	"...XXX.XXX...",
	"XXXXXX.XXXXXX",
	"...XXX.XXX...",
	"..XXXX.XXXX..",
	".X.XXX.XXX.X.",
	"X...XX.XX...X",
	NULL,
};
static const char* const icon_exit[] = {
	"XXXXXXX.........",
	"X.....X.....XX..",
	"X.....X.....XX..",
	"X.....X.........",
	"X.....X....XXX..",
	"X.....X...XXXXX.",
	"X.....X..XX.XX.X",
	"X.....X....XX...",
	"X.....X....XXX..",
	"X.....X...XX.XX.",
	"X.....X..XX...XX",
	"X.....X.XX......",
	"X.....X.........",
	"X.....X.........",
	"X.....X.........",
	"XXXXXXX.........",
	NULL,
};

/* Top to bottom: in games with another button layout (profile
 * controls), the Controls picker, centred; the status row (time, FPS,
 * battery on the left, a message on the right, the pin); the buttons, across
 * the whole width, BAR_FOOT rows above the picture's bottom edge. All of it in
 * GBA pixels (the *_g functions: 240x160, the second screen's picture), drawn
 * into a canvas of that size (below) and scaled up with the picture. */
enum { BAR_M = 4, BAR_FOOT = 2, BAR_STATUS_H = 14, BAR_BUTTONS_H = 24, BAR_PICK_H = 24 };
static bool sunHere; /* the cartridge has a sun sensor: the Sun row stands in the Controls row's place */
static bool wwBarRow; /* WarioWare: Twisted!: its sensitivity slider stands in the same place (ww_twisted.inc) */
static int bar_pick_h(void) {
	return ctl_picker() || sunHere || wwBarRow ? BAR_PICK_H : 0;
}
/* the row of time, FPS and battery: without the Controls row above it, tall enough that the pin
 * (2 px down, 12 high, its edge a row more) has a clear pixel row before the buttons */
static int bar_status_h(void) {
	return ctl_picker() || sunHere || wwBarRow ? BAR_STATUS_H : SDL_max(BAR_STATUS_H, 2 + 12 + 1 + 1);
}
static int game_screen(void);

static SDL_Rect bar_rect_g(void) {
	int h = bar_pick_h() + bar_status_h() + BAR_BUTTONS_H + 2;
	int slide = (int) ((1.0f - barShown) * (h + BAR_FOOT + 1));
	return (SDL_Rect) { BAR_M, GBA_H - BAR_FOOT - h + slide, GBA_W - BAR_M * 2, h };
}
/* the buttons: the bottom row, sharing its width */
static SDL_Rect bar_button_g(int i) {
	SDL_Rect b = bar_rect_g();
	int in = 3, gap = 3, h = BAR_BUTTONS_H - in;
	int x0 = b.x + in + (b.w - in * 2 + gap) * i / BB_COUNT, x1 = b.x + in + (b.w - in * 2 + gap) * (i + 1) / BB_COUNT - gap;
	return (SDL_Rect) { x0, b.y + bar_pick_h() + bar_status_h(), x1 - x0, h };
}
/* the pin, a square in the top right corner */
static SDL_Rect bar_pin_g(void) {
	SDL_Rect b = bar_rect_g();
	return (SDL_Rect) { b.x + b.w - 2 - 12, b.y + 2, 12, 12 };
}
/* the time, FPS and battery: three cells across the row above the buttons */
static SDL_Rect bar_cell_g(int i) {
	SDL_Rect b = bar_rect_g();
	int x0 = b.x + b.w * i / 3, x1 = b.x + b.w * (i + 1) / 3;
	return (SDL_Rect) { x0, b.y + bar_pick_h(), x1 - x0, bar_status_h() };
}

/* Where the second screen's picture is on screen s (screen-local; unclipped:
 * zoom can run past the screen's edges). The bar is in it, a GBA pixel being
 * the picture's w / 240 screen pixels. With no map the touchscreen may show
 * the game: then the game's picture. */
static SDL_Rect bar_pic_full(int s) {
	bool gameHere = nScreens == 1 || s == game_screen() || !((sec.mc || sec.logoOnly) && cfg->map);
	return ui_image_rect(s, GBA_W, GBA_H, gameHere ? cfg->scale : map_scale());
}
static SDL_Rect bar_to_screen(int s, SDL_Rect g) {
	SDL_Rect p = bar_pic_full(s);
	int x0 = p.x + g.x * p.w / GBA_W, x1 = p.x + (g.x + g.w) * p.w / GBA_W;
	int y0 = p.y + g.y * p.h / GBA_H, y1 = p.y + (g.y + g.h) * p.h / GBA_H;
	return (SDL_Rect) { x0, y0, x1 - x0, y1 - y0 };
}
static SDL_Rect bar_rect(int s) {
	return bar_to_screen(s, bar_rect_g());
}
static SDL_Rect bar_button(int s, int i) {
	return bar_to_screen(s, bar_button_g(i));
}
static SDL_Rect bar_pin(int s) {
	return bar_to_screen(s, bar_pin_g());
}

static int bar_button_at(int s, int x, int y) {
	SDL_Point pt = { x, y };
	for (int i = 0; i < BB_COUNT; ++i) {
		SDL_Rect r = bar_button(s, i);
		if (SDL_PointInRect(&pt, &r)) return i;
	}
	return -1;
}

/* ---- The bar's canvas: 240x160, the GBA's own resolution, drawn pixel by
 * pixel (no smoothing: the text is Jost thresholded to whole pixels), uploaded
 * as a texture and scaled up in the picture's place by the same whole steps as
 * the picture. Transparent where the bar isn't. */
static uint32_t barPx[GBA_W * GBA_H]; /* ABGR8888 */
static SDL_Texture* barTex[2];
static SDL_Renderer* barTexRen[2];
/* everything the bar's picture is made from. While it stays the same the picture made before is kept, and not sent
 * again: made and sent every frame it also had the second screen drawn and shown every frame (HW-1), and a pinned bar
 * slowed the games whose speed it shows. */
typedef struct {
	char cell[3][24], msg[600];
	float shown;
	int lit, down, sun, ctlMode, ctlActive, ctlTiles;
	bool armed, canLoad, pinned, light, picker, snes, fps, sunHere, ww;
	SDL_Color bg, edge, text, ink, key[3][7];
	const void* lang;
} BarLook;
static BarLook barLook;
static bool barMade; /* barPx and both textures are barLook's (false: make it again) */
/* the canvas cv_put draws on: the bar's, or the toggle button's (taller: the margin under the picture) */
static uint32_t* cvBuf = barPx;
static int cvRows = GBA_H;

static uint32_t cv_rgba(SDL_Color c) {
	return (uint32_t) c.a << 24 | (uint32_t) c.b << 16 | (uint32_t) c.g << 8 | c.r;
}
static void cv_put(int x, int y, SDL_Color c) {
	if (x >= 0 && y >= 0 && x < GBA_W && y < cvRows) cvBuf[y * GBA_W + x] = cv_rgba(c);
}
static void cv_rect(SDL_Rect r, SDL_Color c) {
	for (int y = r.y; y < r.y + r.h; ++y)
		for (int x = r.x; x < r.x + r.w; ++x) cv_put(x, y, c);
}
/* a rectangle with rounded corners: the corner pixels outside a circle of radius rad left out */
static void cv_round(SDL_Rect r, int rad, SDL_Color c) {
	rad = SDL_min(rad, SDL_min(r.w, r.h) / 2);
	for (int y = r.y; y < r.y + r.h; ++y) {
		for (int x = r.x; x < r.x + r.w; ++x) {
			float cx = x - r.x + 0.5f, cy = y - r.y + 0.5f;
			float dx = cx < rad ? rad - cx : cx > r.w - rad ? cx - (r.w - rad) : 0;
			float dy = cy < rad ? rad - cy : cy > r.h - rad ? cy - (r.h - rad) : 0;
			if (dx * dx + dy * dy <= (float) rad * rad) cv_put(x, y, c);
		}
	}
}
static void cv_disc(float cx, float cy, float rad, SDL_Color c) {
	for (int y = (int) (cy - rad) - 1; y <= (int) (cy + rad) + 1; ++y)
		for (int x = (int) (cx - rad) - 1; x <= (int) (cx + rad) + 1; ++x) {
			float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
			if (dx * dx + dy * dy <= rad * rad) cv_put(x, y, c);
		}
}
static SDL_Color cv_mix(SDL_Color a, SDL_Color b, int pct) {
	return (SDL_Color) { a.r + (b.r - a.r) * pct / 100, a.g + (b.g - a.g) * pct / 100, a.b + (b.b - a.b) * pct / 100, 255 };
}
/* the menus' raised key at one pixel's detail: the edge a row below it, the border, the rim, the body in tones darker at the bottom */
static void cv_key(SDL_Rect r, int state) {
	SDL_Color border, rim, hi, lo, edge, ring;
	ui_key_palette(state, &border, &rim, &hi, &lo, &edge, &ring);
	if (state == KEY_SEL) cv_round((SDL_Rect) { r.x - 1, r.y - 1, r.w + 2, r.h + 3 }, 3, ring);
	cv_round((SDL_Rect) { r.x, r.y + 1, r.w, r.h }, 2, edge);
	cv_round(r, 2, border);
	cv_round((SDL_Rect) { r.x + 1, r.y + 1, r.w - 2, r.h - 2 }, 1, rim);
	SDL_Rect body = { r.x + 2, r.y + 2, r.w - 4, r.h - 4 };
	cv_round(body, 1, lo);
	cv_round((SDL_Rect) { body.x, body.y, body.w, body.h * 55 / 100 }, 1, cv_mix(lo, hi, 18));
	cv_round((SDL_Rect) { body.x, body.y, body.w, body.h * 25 / 100 + 1 }, 1, cv_mix(lo, hi, 30));
}
/* pixel art ('X' rows, NULL-ended) one pixel to a pixel, centred on cx, cy */
static void cv_icon(const char* const* art, int cx, int cy, SDL_Color c) {
	int rows = 0, cols = (int) strlen(art[0]);
	while (art[rows]) ++rows;
	for (int y = 0; y < rows; ++y)
		for (int x = 0; x < cols; ++x)
			if (art[y][x] == 'X') cv_put(cx - cols / 2 + x, cy - rows / 2 + y, c);
}

/* text rasterized at whole pixels: Jost (so every language works) at the
 * capitals' height cap, a pixel on where it covers over a third. Kept a while:
 * the same few strings come every frame. */
typedef struct { char* text; int cap; TfBitmap b; Uint32 used; } CvText;
static CvText cvText[16];
static CvText* cv_text_entry(const char* text, int cap) {
	CvText* slot = &cvText[0];
	for (int i = 0; i < 16; ++i) {
		CvText* e = &cvText[i];
		if (e->text && e->cap == cap && !strcmp(e->text, text)) {
			e->used = SDL_GetTicks();
			return e;
		}
		if (!e->text || (slot->text && e->used < slot->used)) slot = e;
	}
	if (slot->text) {
		free(slot->text);
		tf_free(&slot->b);
	}
	memset(slot, 0, sizeof(*slot));
	slot->text = strdup(text);
	slot->cap = cap;
	slot->used = SDL_GetTicks();
	if (!slot->text || !tf_render(TF_BOLD, cap, text, &slot->b)) memset(&slot->b, 0, sizeof(slot->b));
	return slot;
}
static void cv_text_drop(void) {
	for (int i = 0; i < 16; ++i) {
		if (cvText[i].text) {
			free(cvText[i].text);
			tf_free(&cvText[i].b);
		}
		memset(&cvText[i], 0, sizeof(cvText[i]));
	}
}
static int cvInk = 90; /* how much of a pixel a letter has to cover to be drawn */
/* centred on cx, the capitals centred on cy; smaller (down to 4 pixels) if it's wider than maxW; the width it took */
static int cv_text(int cx, int cy, int cap, const char* text, SDL_Color c, int maxW) {
	const char* t = tr(text);
	int w = tf_width(TF_BOLD, cap, t);
	while (maxW > 0 && w > maxW && cap > 4) w = tf_width(TF_BOLD, --cap, t);
	CvText* e = cv_text_entry(t, cap);
	if (!e->b.alpha) return w;
	int x0 = cx - w / 2 - e->b.left, y0 = cy + cap / 2 - e->b.baseline;
	for (int y = 0; y < e->b.h; ++y)
		for (int x = 0; x < e->b.w; ++x)
			if (e->b.alpha[y * e->b.w + x] > cvInk) cv_put(x0 + x, y0 + y, c);
	return w;
}
/* Text in GBA DS's pixel font (pixfont.h: Jost's forms, one pixel thick, in two
 * sizes). What has a letter it lacks (other scripts, accents) is drawn in Jost,
 * thresholded, as above. */
/* the text as plain ASCII for the pixel font (an em dash as a hyphen), or false if it has anything else */
static bool cv_ascii(const char* t, char* out, size_t n) {
	size_t k = 0;
	for (const unsigned char* p = (const unsigned char*) t; *p && k + 1 < n; ++p) {
		if (*p < 0x80) out[k++] = (char) *p;
		else if (p[0] == 0xE2 && p[1] == 0x80 && p[2] == 0x94) out[k++] = '-', p += 2;
		else return false;
	}
	out[k] = 0;
	return true;
}
static void cv_pix_draw(int x0, int y0, const PixFont* f, const char* a, SDL_Color c) {
	for (; *a; ++a) {
		unsigned char ch = (unsigned char) *a;
		if (ch == ' ') {
			x0 += f->space;
			continue;
		}
		const PixGlyph* g = &f->g[ch - 32];
		for (int y = 0; y < f->height; ++y)
			for (int x = 0; x < g->w; ++x)
				if (g->row[y] >> (g->w - 1 - x) & 1) cv_put(x0 + x, y0 + y, c);
		x0 += g->w + 1;
	}
}
/* centred on cx, the capitals centred on cy; the large font if big and it fits maxW, else the small */
static void cv_label(int cx, int cy, bool big, const char* text, SDL_Color c, int maxW) {
	const char* t = tr(text);
	char a[160];
	const PixFont* f = big ? &pixfont_large : &pixfont_small;
	if (!cv_ascii(t, a, sizeof(a)) || !pixfont_has(&pixfont_small, a)) {
		cv_text(cx, cy, f->cap, t, c, maxW);
		return;
	}
	if (big && maxW > 0 && pixfont_width(f, a) > maxW) f = &pixfont_small;
	cv_pix_draw(cx - pixfont_width(f, a) / 2, cy - f->cap / 2, f, a, c);
}
/* how wide cv_label draws text with big set and no limit */
static int cv_label_w(const char* text) {
	const char* t = tr(text);
	char a[160];
	if (!cv_ascii(t, a, sizeof(a)) || !pixfont_has(&pixfont_small, a)) return tf_width(TF_BOLD, pixfont_large.cap, t);
	return pixfont_width(&pixfont_large, a);
}
/* the message line: one line of the small font if it fits, else two, broken at the space that
 * makes the lines most alike (and cut with ".." if one still doesn't fit) */
static void cv_message(SDL_Rect area, const char* msg, SDL_Color c) {
	const PixFont* f = &pixfont_small;
	const char* t = tr(msg);
	int cx = area.x + area.w / 2, cy = area.y + area.h / 2;
	char a[200];
	if (!cv_ascii(t, a, sizeof(a)) || !pixfont_has(f, a)) {
		cv_text(cx, cy, f->cap, t, c, area.w);
		return;
	}
	if (pixfont_width(f, a) <= area.w) {
		cv_pix_draw(cx - pixfont_width(f, a) / 2, cy - f->cap / 2, f, a, c);
		return;
	}
	int best = -1, bestW = 1 << 30, n = (int) strlen(a);
	for (int i = 1; i < n; ++i) {
		if (a[i] != ' ') continue;
		char left[200];
		snprintf(left, sizeof(left), "%.*s", i, a);
		int w = SDL_max(pixfont_width(f, left), pixfont_width(f, a + i + 1));
		if (w < bestW) bestW = w, best = i;
	}
	char one[200], two[200];
	snprintf(one, sizeof(one), "%.*s", best < 0 ? n : best, a);
	snprintf(two, sizeof(two), "%s", best < 0 ? "" : a + best + 1);
	char* lines[2] = { one, two };
	int top = cy - f->height;
	for (int i = 0; i < 2; ++i) {
		while (strlen(lines[i]) > 3 && pixfont_width(f, lines[i]) > area.w) strcpy(lines[i] + strlen(lines[i]) - 3, "..");
		cv_pix_draw(cx - pixfont_width(f, lines[i]) / 2, top + i * f->height, f, lines[i], c);
	}
}

static void ctl_draw(void);
static bool ctl_tap(int s, int x, int y);
static void sun_draw(void);
static bool sun_tap(int s, int x, int y);
static void ww_bar_draw(void);
static bool ww_bar_tap(int s, int x, int y);
static void save_prefs(void);

/* the quick panel's icons (issue #112): pixel art like the quick bar's, X drawn */
static const char* const qpi_play[] = {
	"XX..........",
	"XXXX........",
	"XXXXXX......",
	"XXXXXXXX....",
	"XXXXXXXXXX..",
	"XXXXXXXXXXXX",
	"XXXXXXXXXXXX",
	"XXXXXXXXXX..",
	"XXXXXXXX....",
	"XXXXXX......",
	"XXXX........",
	"XX..........",
	NULL,
};
static const char* const qpi_ff[] = {
	"X.....X.....",
	"XX....XX....",
	"XXX...XXX...",
	"XXXX..XXXX..",
	"XXXXX.XXXXX.",
	"XXXXXXXXXXXX",
	"XXXXXXXXXXXX",
	"XXXXX.XXXXX.",
	"XXXX..XXXX..",
	"XXX...XXX...",
	"XX....XX....",
	"X.....X.....",
	NULL,
};
static const char* const qpi_swap[] = {
	"..XX........",
	".XXXX.......",
	"XXXXXX......",
	"..XX........",
	"..XX....XX..",
	"..XX....XX..",
	"..XX....XX..",
	"..XX....XX..",
	"........XX..",
	"......XXXXXX",
	".......XXXX.",
	"........XX..",
	NULL,
};
static const char* const qpi_grid[] = {
	"XXXXXXXXXXXXX",
	"X...X...X...X",
	"X...X...X...X",
	"X...X...X...X",
	"XXXXXXXXXXXXX",
	"X...X...X...X",
	"X...X...X...X",
	"X...X...X...X",
	"XXXXXXXXXXXXX",
	"X...X...X...X",
	"X...X...X...X",
	"X...X...X...X",
	"XXXXXXXXXXXXX",
	NULL,
};
static const char* const qpi_scale[] = {
	"XXXX....XXXX",
	"XXX......XXX",
	"XX.X....X.XX",
	"X...X..X...X",
	"............",
	"............",
	"............",
	"............",
	"X...X..X...X",
	"XX.X....X.XX",
	"XXX......XXX",
	"XXXX....XXXX",
	NULL,
};
static const char* const qpi_key[] = {
	".XXXX.......",
	"XX..XX......",
	"X....X......",
	"X....XXXXXXX",
	"XX..XX...X.X",
	".XXXX....X.X",
	NULL,
};
static const char* const qpi_patch[] = {
	"XXXXXXXX....",
	"X......XX...",
	"X......X.X..",
	"X......XXXX.",
	"X...XX....X.",
	"X...XX....X.",
	"X.XXXXXX..X.",
	"X.XXXXXX..X.",
	"X...XX....X.",
	"X...XX....X.",
	"X.........X.",
	"XXXXXXXXXXX.",
	NULL,
};
static const char* const qpi_trophy[] = {
	"XXXXXXXXXXXX",
	"XXXXXXXXXXXX",
	"X.XXXXXXXX.X",
	"X.XXXXXXXX.X",
	".X.XXXXXX.X.",
	"..XXXXXXXX..",
	"....XXXX....",
	".....XX.....",
	".....XX.....",
	"....XXXX....",
	"...XXXXXX...",
	"...XXXXXX...",
	NULL,
};
static const char* const qpi_camera[] = {
	"....XXXX....",
	"XXXXXXXXXXXX",
	"XXXXXXXXXXXX",
	"XXXX....XXXX",
	"XXX......XXX",
	"XXX......XXX",
	"XXX......XXX",
	"XXXX....XXXX",
	"XXXXXXXXXXXX",
	"XXXXXXXXXXXX",
	NULL,
};
static const char* const qpi_restart[] = {
	"....XXXX.XX.",
	"..XXXXXXXXX.",
	".XX.....XXX.",
	".XX....XXXX.",
	"XX..........",
	"XX..........",
	"XX........XX",
	"XX........XX",
	".XX......XX.",
	".XX......XX.",
	"..XXXXXXXX..",
	"....XXXX....",
	NULL,
};
static const char* const qpi_close[] = {
	"XX........XX",
	"XXX......XXX",
	".XXX....XXX.",
	"..XXX..XXX..",
	"...XXXXXX...",
	"....XXXX....",
	"....XXXX....",
	"...XXXXXX...",
	"..XXX..XXX..",
	".XXX....XXX.",
	"XXX......XXX",
	"XX........XX",
	NULL,
};
static const char* const qpi_rew[] = {
	".....X.....X",
	"....XX....XX",
	"...XXX...XXX",
	"..XXXX..XXXX",
	".XXXXX.XXXXX",
	"XXXXXXXXXXXX",
	"XXXXXXXXXXXX",
	".XXXXX.XXXXX",
	"..XXXX..XXXX",
	"...XXX...XXX",
	"....XX....XX",
	".....X.....X",
	NULL,
};
static const char* const icon_pin[] = {
	"..XXX..",
	"..XXX..",
	"..XXX..",
	".XXXXX.",
	"XXXXXXX",
	"...X...",
	"...X...",
	"...X...",
	NULL,
};

static void bar_close(void) {
	barOpen = false;
	barGesture = G_NONE;
	barExitArmed = 0;
}
/* L3, or the quick menu hotkey: up, as with a swipe; again: down */
static void bar_toggle(void) {
	if (barOpen) {
		bar_close();
		return;
	}
	barOpen = true;
	barSince = SDL_GetTicks();
}

/* While rewinding (L2): "Rewinding..." after a rewind sign (two arrows
 * pointing left) in a box in the middle of the
 * second screen; "Can't rewind further" at the rewind buffer's start. While
 * fast-forwarding (R2) the same box says "Fast forwarding..." after two
 * arrows pointing right. It fades as rewinding or fast-forwarding stops.
 * With one screen the box would sit over the game, so only the sign shows,
 * small, on a key in a top corner: rewind's at the top left (greyed at the
 * buffer's start), fast forward's at the top right. Settings > Speed and
 * sound's "Rewind/Fast Forward on-screen indicators" (ff_rewind_signs) turns
 * both off. */
static int game_screen(void);
static int rewindBox;       /* 0 none, 1 rewinding, 2 at the buffer's start (this frame) */
static bool ffBox;          /* fast-forwarding (this frame) */
static float rewindShown;   /* 0 .. 1 */
static bool rewindRight;    /* the sign shown points right (fast-forward) */
static bool rewindEnd;      /* the sign shown is at the rewind buffer's start */
static const char* rewindText = N_("Rewinding...");

/* the sign: two triangles side by side, pointing left (rewind) or right (fast-forward), ih high from ix, centred on cy */
static void draw_rewind_sign(int s, int ix, int cy, int ih, bool right, SDL_Color fg) {
	int half = ih / 2, tri = ih / 2;
	for (int t = 0; t < 2; ++t) {
		int x0 = ix + t * tri;
		for (int i = 0; i < tri; ++i) {
			int hh = half * (i + 1) / tri;
			int x = right ? x0 + tri - 1 - i : x0 + i;
			ui_fill(s, (SDL_Rect) { x, cy - hh, 1, hh * 2 }, fg);
		}
	}
}

static void draw_rewind(void) {
	if (rewindBox) {
		rewindShown = 1;
		rewindRight = false;
		rewindEnd = rewindBox == 2;
		rewindText = rewindEnd ? N_("Can't rewind further"): N_("Rewinding...");
	} else if (ffBox) {
		rewindShown = 1;
		rewindRight = true;
		rewindEnd = false;
		rewindText = N_("Fast forwarding...");
	} else {
		rewindShown = SDL_max(0.0f, rewindShown - 0.15f);
	}
	if (rewindShown <= 0 || !cfg->ffRewindSigns) return;
	if (rewindShown < 0.35f) return; /* (a key doesn't fade: it goes) */
	SDL_Color fg = ui_key_ink();
	if (nScreens < 2) {
		/* one screen: the sign alone on a small key, in the top left (rewind) or top right (fast forward) corner */
		int s = 0;
		float px = ui_px(s);
		int ih = px * 7, pad = px * 3, m = px * 4;
		int w = ih + pad * 2, h = ih + pad * 2;
		SDL_Rect r = screens[s].rect;
		SDL_Rect b = { rewindRight ? r.w - m - w : m, m, w, h };
		ui_key(s, b, px * 3, KEY_PLAIN);
		draw_rewind_sign(s, b.x + pad, b.y + b.h / 2, ih, rewindRight, rewindEnd ? G_DIS : fg);
		return;
	}
	int s = 1 - game_screen();
	float px = ui_px(s);
	int cap = px * 10, tw = ui_font_width(TF_BOLD, cap, rewindText);
	int padX = px * 8, padY = px * 6, ih = cap * 3 / 2, iw = ih, gap = px * 6;
	int w = padX + iw + gap + tw + padX, h = SDL_max(cap, ih) + padY * 2;
	SDL_Rect r = screens[s].rect;
	SDL_Rect b = { (r.w - w) / 2, (r.h - h) / 2, w, h };
	ui_key(s, b, px * 4, KEY_PLAIN);
	int ix = b.x + padX, cy = b.y + b.h / 2;
	draw_rewind_sign(s, ix, cy, ih, rewindRight, fg);
	ui_font_text(s, TF_BOLD, ix + iw + gap + tw / 2, cy, cap, rewindText, fg, 0);
}

static bool ctl_four(void);
static bool ctl_snes(void);
static int ctl_tiles(void);
static int ctlMode, sunLevel;
static void bar_look(BarLook* k, char cell[3][24], const char* msg, bool lit) {
	memset(k, 0, sizeof(*k)); /* (compared bytewise, padding too) */
	memcpy(k->cell, cell, sizeof(k->cell));
	if (msg) snprintf(k->msg, sizeof(k->msg), "%s", msg);
	k->shown = barShown;
	k->lit = lit ? barLit : -1;
	k->down = barGesture == G_BTN ? barBtn : -1;
	k->armed = barExitArmed != 0;
	k->canLoad = file_exists(gp.quick);
	k->pinned = cfg->barPinned;
	k->light = ui_theme_light();
	k->picker = ctl_picker();
	if (k->picker) k->ctlMode = ctlMode, k->ctlActive = ctl_four(), k->ctlTiles = ctl_tiles(), k->snes = ctl_snes(), k->fps = ctlProf->controls.fps;
	k->sunHere = sunHere, k->sun = sunLevel, k->ww = wwBarRow;
	k->bg = G_BG, k->edge = G_EDGE, k->text = G_TEXT, k->ink = ui_key_ink();
	static const int states[3] = { KEY_PLAIN, KEY_SEL, KEY_LIT };
	for (int i = 0; i < 3; ++i) ui_key_palette(states[i], &k->key[i][0], &k->key[i][1], &k->key[i][2], &k->key[i][3], &k->key[i][4], &k->key[i][5]);
	k->lang = i18n_lang();
}

static void draw_bar(void) {
	static bool wasShown;
	barShown = barOpen ? SDL_min(1.0f, barShown + 0.25f) : SDL_max(0.0f, barShown - 0.25f);
	if (barShown <= 0) {
		wasShown = false;
		return;
	}
	if (!wasShown) barMade = false, cv_text_drop(); /* (the language or its fonts may have changed) */
	wasShown = true;
	if (barExitArmed && SDL_GetTicks() - barExitArmed > 3000) barExitArmed = 0;
	int s = ui_touch_screen();
	char buf[3][24] = { "", "", "" };
	time_t now = time(NULL);
	struct tm tm;
	if (localtime_r(&now, &tm)) snprintf(buf[0], sizeof(buf[0]), "%02d:%02d", tm.tm_hour, tm.tm_min);
	if (getenv("GBADS_CLOCK")) snprintf(buf[0], sizeof(buf[0]), "%.5s", getenv("GBADS_CLOCK")); /* (tests: the same picture each run) */
	int pct = battery_percent();
	if (fps > 0) snprintf(buf[1], sizeof(buf[1]), "%.1f FPS", fps);
	else snprintf(buf[1], sizeof(buf[1]), "— FPS"); /* (the first second) */
	if (pct >= 0) snprintf(buf[2], sizeof(buf[2]), "%d%%", pct);
	else snprintf(buf[2], sizeof(buf[2]), "—"); /* (no battery found) */
	const char* msg = ui_osd_text();
	const bool lit = barLit >= 0 && SDL_GetTicks() - barLitAt < 1500;
	for (int v = 0; v < nViews; ++v)
		if (!barTex[v] || barTexRen[v] != views[v].ren) barMade = false;
	BarLook look;
	bar_look(&look, buf, msg, lit);
	if (barMade && !memcmp(&look, &barLook, sizeof(look))) goto show;
	memcpy(&barLook, &look, sizeof(look));
	memset(barPx, 0, sizeof(barPx));
	SDL_Rect b = bar_rect_g();
	cv_round((SDL_Rect) { b.x - 1, b.y - 1, b.w + 2, b.h + 2 }, 4, G_EDGE);
	cv_round(b, 3, G_BG);
	/* the status row (board 24): time, FPS and battery from the left, a message on the right */
	SDL_Rect row = bar_cell_g(0);
	int cy = row.y + row.h / 2, x = b.x + 7, statusEnd = x;
	for (int i = 0; i < 3; ++i) {
		int w = cv_label_w(buf[i]);
		cv_label(x + w / 2, cy, true, buf[i], G_TEXT, 0);
		statusEnd = x + w;
		x += w + 12;
	}
	if (ctl_picker()) ctl_draw();
	else if (sunHere) sun_draw();
	else if (wwBarRow) ww_bar_draw();
	static const char* const* const art[BB_COUNT] = { icon_save, icon_load, icon_gear, icon_bug, icon_exit };
	for (int i = 0; i < BB_COUNT; ++i) {
		SDL_Rect r = bar_button_g(i);
		bool down = barGesture == G_BTN && barBtn == i;
		bool armed = i == BB_EXIT && barExitArmed;
		bool en = i != BB_LOAD || look.canLoad;
		bool done = lit && barLit == i; /* (just saved, loaded or reported) */
		/* the menus' keys: raised, in the menu colour while pressed or armed, lighter for a moment once done */
		cv_key(r, down || armed ? KEY_SEL : done ? KEY_LIT : KEY_PLAIN);
		SDL_Color ink = !en ? G_DIS : done ? (SDL_Color) { 20, 16, 36, 255 } : down || armed ? G_LIT : ui_key_ink();
		cv_icon(art[i], r.x + r.w / 2, r.y + r.h / 2, ink);
	}
	/* the pin: a key too, in the menu colour while pinned */
	SDL_Rect pin = bar_pin_g();
	cv_key(pin, cfg->barPinned ? KEY_SEL : KEY_PLAIN);
	cv_icon(icon_pin, pin.x + pin.w / 2, pin.y + pin.h / 2, cfg->barPinned ? G_LIT : G_DIS);
	/* messages (the OSD's, while the bar covers where it's drawn): in the status row, right of the
	 * battery, the highlight's gold */
	if (msg) {
		int mx = statusEnd + 8, mw = pin.x - 6 - mx;
		if (mw > 20) cv_message((SDL_Rect) { mx, row.y, mw, row.h }, msg, ui_theme_light() ? (SDL_Color) { 150, 100, 10, 255 } : (SDL_Color) { 232, 200, 120, 255 });
	}
	/* up to the screen: one texture per view, made again for a new renderer; drawn in the picture's place, nearest */
	for (int v = 0; v < nViews; ++v) {
		if (barTex[v] && barTexRen[v] != views[v].ren) barTex[v] = NULL;
		if (!barTex[v]) {
			barTex[v] = SDL_CreateTexture(views[v].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, GBA_W, GBA_H);
			barTexRen[v] = views[v].ren;
			if (!barTex[v]) continue; /* (no texture: tried again next frame) */
			SDL_SetTextureBlendMode(barTex[v], SDL_BLENDMODE_BLEND);
			SDL_SetTextureScaleMode(barTex[v], SDL_ScaleModeNearest);
		}
		ui_update_texture_plain(barTex[v], barPx, GBA_W * 4);
	}
	barMade = true;
show:;
	SDL_Rect pic = bar_pic_full(s), sr = screens[s].rect;
	SDL_Rect clip = { sr.x, sr.y, sr.w, sr.h };
	ui_clip(s, &clip);
	ui_image(s, barTex, GBA_W, GBA_H, "stretch", &pic);
	ui_clip(s, NULL);
}

/* an item on a page (more than MENU_MAX_ITEMS would write over the next page) */
static void page_add(int page, int item) {
	if (pageLen[page] >= MENU_MAX_ITEMS) {
		fprintf(stderr, "menu: page %d is full, item %d left out\n", page, item);
		return;
	}
	pages[page][pageLen[page]++] = item;
}

static int settingsWant = -1; /* a settings tab asked for (set_page): the loop opens the tabbed Settings */
static void set_page(int page) {
	if (page > PG_GAME && page <= PG_MAP) {
		/* the settings pages: the tabbed Settings (issue #112), opened by the loop */
		static const int tabOf[] = { [PG_DISPLAY] = 0, [PG_SCREENS] = 1, [PG_CONTROLS] = 2, [PG_SPEED] = 3, [PG_MAP] = 1 };
		settingsWant = tabOf[page];
		page = PG_GAME;
		if (curPage == PG_GAME && nMenuItems) return;
	}
	curPage = page;
	nMenuItems = pageLen[page];
	memcpy(menuItems, pages[page], sizeof(int) * nMenuItems);
	nMenuRows = layout_rows(menuItems, nMenuItems, itemRow, itemSide);
	menuSel = 0;
	itemTop = 0;
	menuPressed = -1;
	menuNote[0] = 0;
	armedItem = -1;
	rowSel = page_is_rows(page) ? 1 : 0;
	rowTop = 0;
	rowPressed = -1;
}

/* D-pad up / down: the row above or below (round at the ends), the same side of a split row */
static void menu_move(int dir) {
	/* from the last row a tall button covers going down, the first going up */
	int from = dir > 0 ? itemRow[menuSel] + item_span(menuItems[menuSel]) - 1 : itemRow[menuSel];
	int row = (from + dir + nMenuRows) % nMenuRows, side = SDL_max(0, itemSide[menuSel]);
	int to = -1;
	for (int i = 0; i < nMenuItems; ++i) {
		if (row < itemRow[i] || row >= itemRow[i] + item_span(menuItems[i])) continue;
		if (to < 0 || itemSide[i] == side) to = i;
	}
	if (to >= 0) menuSel = to;
	items_scroll_to_sel();
}

static int tab_at(int scr, int x, int y, int n) {
	for (int t = 0; t < n; ++t) {
		SDL_Rect r = top_box(scr, t, n);
		if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return t;
	}
	return -1;
}

static int item_at(int scr, int x, int y) {
	for (int i = 0; i < nMenuItems; ++i) {
		if (!item_shown(i)) continue;
		SDL_Rect r = item_rect(scr, i);
		if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return i;
	}
	return -1;
}

/* Display > Shader: the label, by SH_* */
/* the pattern a Game Boy game has (GB-10): its own choice, else the GBA's; Dot matrix is the grid (and
 * dots_filter's shadows) */
static int shader_now(void) {
	if (ui_upscaling()) return SH_OFF; /* (an upscaler turns every shader off: issue #89) */
	if (ui_ctr_menus()) return SH_OFF; /* (HW-18: no shaders on the 3DS, its screens too coarse for them to show: owner, Dec 25, 2026) */
	if (emu_is_gb(&emu) && strcmp(cfg->gbShader, "same")) {
		static const struct { const char* key; int sh; } m[] = { { "grid", SH_GRID }, { "scanlines", SH_SCANLINES }, { "soft", SH_SOFT }, { "dots", SH_GRID } };
		for (size_t i = 0; i < sizeof(m) / sizeof(m[0]); ++i)
			if (!strcmp(cfg->gbShader, m[i].key)) return m[i].sh;
		return SH_OFF;
	}
	return cfg->shader;
}
static bool dots_on(void) {
	return emu_is_gb(&emu) && !strcmp(cfg->gbShader, "dots") && !ui_upscaling();
}
#define SHADER_ON (shader_now() != SH_OFF)
static const char* const shaderLabels[SH_COUNT] = {
	N_("Shader: Off"), N_("Shader: LCD grid"), N_("Shader: Scanlines"), N_("Shader: Soft cells"),
	N_("Shader: Subpixels (light)"), N_("Shader: Subpixels"), N_("Shader: Subpixels (strong)"),
};
static const char* shader_label(int sh) {
	return shaderLabels[sh >= 0 && sh < SH_COUNT ? sh : 0];
}
/* Display > LCD Ghosting: the game's last frame (as the emulator drew it),
 * to show each frame half and half with it */
static uint32_t ghostPrev[GBA_W * GBA_H], ghostPrev2[GBA_W * GBA_H], ghostOut[GBA_W * GBA_H];
static bool ghostHave;
static uint64_t ghostFrame;
/* how the picture is blended with the frames before (GB-9; 0 off): the GBA's own setting is Light */
enum { GH_OFF, GH_LIGHT, GH_SMART, GH_STRONG };
static int ghost_mode(void) {
	if (emu_is_gb(&emu) && strcmp(cfg->gbGhosting, "same")) {
		return !strcmp(cfg->gbGhosting, "light") ? GH_LIGHT : !strcmp(cfg->gbGhosting, "smart") ? GH_SMART : !strcmp(cfg->gbGhosting, "strong") ? GH_STRONG : GH_OFF;
	}
	return cfg->ghosting ? GH_LIGHT : GH_OFF;
}
/* a Game Boy game's colour correction (GB-8): 0 off, 1 the GBA's screen, 2 a Game Boy Color's */
static int correction_mode(void) {
	if (emu_is_gb(&emu) && strcmp(cfg->gbCorrection, "same")) return !strcmp(cfg->gbCorrection, "gbc") ? 2 : !strcmp(cfg->gbCorrection, "gba") ? 1 : 0;
	return cfg->colorCorrection ? 1 : 0;
}
/* Dot matrix (GB-10): a Game Boy's screen put a faint shadow, down and to the right, behind what
 * is darker than the background: each pixel is darkened by how much darker the pixel up and to
 * its left is than it. The grid is the shader's (shader_now). Only the 160x144 picture. */
static uint32_t dotsOut[GBA_W * GBA_H];
static const uint32_t* dots_filter(const uint32_t* fb) {
	memcpy(dotsOut, fb, sizeof(dotsOut));
	for (int y = 1; y < emu.picH; ++y) {
		for (int x = 1; x < emu.picW; ++x) {
			int at = (emu.picY + y) * GBA_W + emu.picX + x;
			uint32_t p = fb[at], s = fb[at - GBA_W - 1];
			int lp = ((p & 255) * 77 + (p >> 8 & 255) * 151 + (p >> 16 & 255) * 28) >> 8;
			int ls = ((s & 255) * 77 + (s >> 8 & 255) * 151 + (s >> 16 & 255) * 28) >> 8;
			int d = lp - ls; /* how much darker the one up and left is */
			if (d <= 0) continue;
			int keep = 256 - (d * 90 >> 8); /* (up to a third darker, for black beside white) */
			uint32_t r = p & 0xFF000000u;
			for (int sh = 0; sh < 24; sh += 8) r |= (uint32_t) (((p >> sh & 255) * keep) >> 8) << sh;
			dotsOut[at] = r;
		}
	}
	return dotsOut;
}
static const uint32_t* ghost_frame(const uint32_t* fb, int mode) {
	if (ghostHave && sec.frame == ghostFrame) return ghostOut; /* (the same frame drawn again) */
	if (!ghostHave) {
		memcpy(ghostPrev, fb, sizeof(ghostPrev));
		memcpy(ghostPrev2, fb, sizeof(ghostPrev2));
		memcpy(ghostOut, fb, sizeof(ghostOut));
		ghostHave = true;
	}
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		uint32_t a = fb[i], b = ghostPrev[i];
		if (mode == GH_STRONG) {
			/* each colour a third of the way from what was shown to the new one (rounded away from
			 * what was shown, so it arrives): about three frames to follow a change */
			uint32_t o = ghostOut[i], r = a & 0xFF000000u;
			for (int s = 0; s < 24; s += 8) {
				int cur = a >> s & 255, was = o >> s & 255, d = cur - was;
				was += (d + (d > 0 ? 2 : d < 0 ? -2 : 0)) / 3;
				r |= (uint32_t) was << s;
			}
			ghostOut[i] = r;
		} else if (mode == GH_SMART) {
			/* only a pixel that is back to what it was two frames ago, after a frame of something
			 * else, is blended: a flicker. A scroll or a fade has no such pixels */
			bool flicker = a == ghostPrev2[i] && a != b;
			ghostOut[i] = flicker ? (a | b) - (((a ^ b) & 0xFEFEFEFEu) >> 1) : a;
		} else {
			/* half this frame, half the one before: a sprite the game flickers
			 * every other frame shows half see-through, as on the GBA's slow LCD */
			ghostOut[i] = (a | b) - (((a ^ b) & 0xFEFEFEFEu) >> 1); /* the rounded-up average of each byte */
		}
		ghostPrev2[i] = b;
		ghostPrev[i] = a;
	}
	ghostFrame = sec.frame;
	return ghostOut;
}

/* HW-18: the New 3DS's prompts as the rest of its menus draw them (library.c draw_brand): a disc for a letter, a pill for
 * a longer name, each name of "L R" its own, the name in the prompt's ink as it is (the owner, Dec 25, 2026: the
 * pause menu's square keys looked worse, and their letters came out dark on the light theme's blue); the width */
static int ctr_prompts(int scr, int x, int cy, int cap, const char* btn, bool draw) {
	int h = SDL_max(9, cap * 2 - 2), x0 = x; /* (12 for the bars' 7: the size of Settings' prompts) */
	char tok[16];
	for (const char* p = btn; *p;) {
		while (*p == ' ') ++p;
		int n = 0;
		while (p[n] && p[n] != ' ' && n < 15) tok[n] = p[n], ++n;
		tok[n] = 0, p += n;
		if (!n) break;
		int tc = 6, w = n == 1 ? h : ui_font_width(TF_BOLD, tc, tok) + h * 2 / 3;
		if (draw) {
			ui_fill_round(scr, (SDL_Rect) { x, cy - h / 2, w, h }, ui_prompt_color(), h / 2);
			ui_font_text_as_is(scr, TF_BOLD, x + w / 2, cy, tc, tok, ui_prompt_ink(), 0);
		}
		x += w + 1;
	}
	return x - x0 - (x > x0 ? 1 : 0);
}

static int hint_width(int scr, int cap, const char* btn, const char* words) {
	if (ui_ctr_menus()) return ctr_prompts(scr, 0, 0, cap, btn, false) + cap / 2 + 3 + ui_font_width(TF_BODY, cap, words) + cap * 2;
	return ui_label_width(scr, cap, btn) + cap + cap / 2 + ui_font_width(TF_BODY, cap, words) + cap * 2;
}

/* a small button prompt ("A", "L1") and its words after it; returns the x after them */
static int draw_btn_hint(int scr, int x, int cy, int cap, const char* btn, const char* words) {
	if (ui_ctr_menus()) {
		/* (the words a few pixels clear of the disc: text within 2 of a light disc takes its ink) */
		int bw = ctr_prompts(scr, x, cy, cap, btn, true) + 3;
		ui_font_text(scr, TF_BODY, x + bw + cap / 2, cy, cap, words, ui_theme_light() ? C_DIS : C_TEXT, -1);
		return x + bw + cap / 2 + ui_font_width(TF_BODY, cap, words) + cap * 2;
	}
	int bw = ui_label_width(scr, cap, btn) + cap;
	ui_fill_round(scr, (SDL_Rect) { x, cy - cap, bw, cap * 2 }, ui_prompt_color(), cap / 2);
	ui_label(scr, x + bw / 2, cy, cap, btn, ui_prompt_ink());
	ui_font_text(scr, TF_BODY, x + bw + cap / 2, cy, cap, words, ui_theme_light() ? C_DIS : C_TEXT, -1); /* (white on the dark theme's bar: grey on grey was hard to read) */
	return x + bw + cap / 2 + ui_font_width(TF_BODY, cap, words) + cap * 2;
}

static bool in_rect(SDL_Rect r, int x, int y) {
	return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

/* RRGGBB to 0xRRGGBB */
static uint32_t hex_rgb(const char* h) {
	return (uint32_t) strtoul(h, NULL, 16) & 0xFFFFFF;
}


/* ---------------------------------------------------------------- face buttons
 *
 * GEN-10: which GBA button each face button gives the game, by position
 * (right, bottom, top, left): GBA A / B / L / R, Start, Select, Turbo A /
 * Turbo B or nothing. Controls > the four button rows (button_right ... in
 * gba-ds.cfg, for this game or for all games); with none chosen, ab_swap's
 * layout. Before v1.5.4 a game's choices were kept in <game>.buttons: read
 * once into the game's own settings (fb_load). Only the game's keys change
 * (run loop, the GBA layout's branch): GBA DS's own screens keep B_A / B_B.
 * In games with a layout picker (profile `controls`), the SNES / four-button
 * layout decides the face buttons wherever it's in use. */
/* (Start and Select last: fb_keys_in leaves them to build_keys, which knows the hotkey and the menu combo) */
enum { FB_RIGHT, FB_BOTTOM, FB_TOP, FB_LEFT, FB_FACES, FB_L = FB_FACES, FB_R, FB_UP, FB_DOWN, FB_PADLEFT, FB_PADRIGHT, FB_START, FB_SELECT, FB_COUNT };
enum { FG_A, FG_B, FG_L, FG_R, FG_UP, FG_DOWN, FG_LEFT, FG_RIGHT, FG_START, FG_SELECT, FG_TURBO_A, FG_TURBO_B, FG_NONE, FG_COUNT };
static const char* const fbNames[FB_COUNT] = { "right", "bottom", "top", "left", "l", "r", "dpad_up", "dpad_down", "dpad_left", "dpad_right", "start", "select" };
static const char* const fgNames[FG_COUNT] = { "a", "b", "l", "r", "up", "down", "left", "right", "start", "select", "turbo_a", "turbo_b", "none" };
static const char* const fgLabels[FG_COUNT] = { "GBA A", "GBA B", "GBA L", "GBA R", "GBA Up", "GBA Down", "GBA Left", "GBA Right", "Start", "Select", "Turbo A", "Turbo B", "Nothing" };
static int fbMap[FB_COUNT]; /* each face button's FG_ */
static bool fbSet;          /* a choice in force (else ab_swap's) */

/* from the settings in force (called again whenever one changes) */
static void fb_default(void) {
	fbMap[FB_RIGHT] = cfg->abSwap ? FG_B : FG_A;
	fbMap[FB_BOTTOM] = cfg->abSwap ? FG_A : FG_B;
	fbMap[FB_TOP] = fbMap[FB_LEFT] = FG_NONE;
	fbMap[FB_L] = FG_L, fbMap[FB_R] = FG_R, fbMap[FB_UP] = FG_UP, fbMap[FB_DOWN] = FG_DOWN, fbMap[FB_PADLEFT] = FG_LEFT, fbMap[FB_PADRIGHT] = FG_RIGHT;
	fbMap[FB_START] = FG_START, fbMap[FB_SELECT] = FG_SELECT;
	fbSet = false;
	for (int i = 0; i < FB_COUNT; ++i)
		for (int j = 0; j < FG_COUNT && cfg->faceBtn[i][0]; ++j)
			if (!strcmp(cfg->faceBtn[i], fgNames[j])) fbMap[i] = j, fbSet = true;
}

/* "right GBA A, bottom GBA B, ..." for the log and bug reports */
static const char* fb_describe(void) {
	static char s[320];
	s[0] = 0;
	for (int i = 0; i < FB_COUNT; ++i)
		snprintf(s + strlen(s), sizeof(s) - strlen(s), "%s%s %s", i ? ", " : "", fbNames[i], fgLabels[fbMap[i]]);
	return s;
}

static void game_keys_reload(void);
static void fb_load(void) {
	/* a game's <game>.buttons from before v1.5.4: moved into its own settings */
	char old[1400];
	snprintf(old, sizeof(old), "%s/%s.buttons", cfg->stateDir, gp.base);
	FILE* f = fopen(old, "r");
	if (f) {
		char k[16], v[16], lines[FB_COUNT][2][24];
		const char* kv[FB_COUNT][2];
		int n = 0;
		while (fscanf(f, "%15s %15s", k, v) == 2 && n < FB_COUNT) {
			for (int i = 0; i < FB_COUNT; ++i) {
				if (strcmp(k, fbNames[i])) continue;
				snprintf(lines[n][0], 24, "button_%s", fbNames[i]);
				snprintf(lines[n][1], 24, "%s", v);
				kv[n][0] = lines[n][0], kv[n][1] = lines[n][1];
				++n;
			}
		}
		fclose(f);
		if (n) {
			config_kv_update(gp.settings, "# this game's own settings: they win over the ones for all games", n, kv);
			config_load_game_file(cfg, gp.settings); /* (put over the settings now) */
			fprintf(stderr, "buttons: %s.buttons moved into %s\n", gp.base, gp.settings);
		}
		remove(old);
		game_keys_reload();
	}
	fb_default();
	if (fbSet) fprintf(stderr, "buttons: %s\n", fb_describe());
}

/* the GBA keys the face buttons give the game (the GBA layout) */
/* what button i (FB_*) gives the game while held */
static uint32_t fb_key(int i) {
	static const uint32_t key[FG_COUNT] = { K_A, K_B, K_L, K_R, K_UP, K_DOWN, K_LEFT, K_RIGHT, K_START, K_SELECT, K_A, K_B, 0 };
	/* Turbo A / B (#55): the key goes down and up turbo_rate times a second (60 frames a second) */
	int period = SDL_clamp(60 / SDL_max(1, cfg->turboRate), 2, 12);
	bool turboOn = (sec.frame % (uint64_t) period) < (uint64_t) (period / 2);
	return fbMap[i] != FG_TURBO_A && fbMap[i] != FG_TURBO_B ? key[fbMap[i]] : turboOn ? key[fbMap[i]] : 0;
}
static uint32_t fb_keys_in(const bool* now, bool faces) {
	/* (ui.c puts the bottom button on B_A with ab_swap: by position again) */
	int phys[FB_COUNT] = { cfg->abSwap ? B_B : B_A, cfg->abSwap ? B_A : B_B, B_X, B_Y, B_L, B_R, B_UP, B_DOWN, B_LEFT, B_RIGHT, B_START, B_SELECT };
	uint32_t keys = 0;
	/* faces only, or the shoulders and the D-pad (only = false) */
	for (int i = faces ? 0 : FB_FACES; i < (faces ? FB_FACES : FB_START); ++i)
		if (now[phys[i]] && !suppress[phys[i]]) keys |= fb_key(i);
	return keys;
}


static const char* scale_label(const char* scale) {
	return !strcmp(scale, "fit")       ? N_("Scale: Full width"):
	       !strcmp(scale, "zoom")      ? N_("Scale: Zoom"):
	       !strcmp(scale, "stretch")   ? N_("Scale: Stretch"):
	       !strcmp(scale, "edges")     ? N_("Scale: Edge stretch"): N_("Scale: Pixel perfect");
}

/* ---------------------------------------------------------------- settings pages
 *
 * Display, Screens, Controls, Speed and Map are rows of settings (config.c's
 * table), each changed for this game (A, or a tap with "This game" lit) or
 * for all games (Y, or "All games" lit): this game's go to states/<game>.cfg,
 * all games' to states/prefs.cfg. A row with a value of its own for this game
 * wears a "Game" tag; X (or a tap on the tag) takes it away. Row 0 is the
 * This game / All games bar. */
static char gameKeys[48][40]; /* the keys states/<game>.cfg holds */
static int nGameKeys;
static bool game_has_key(const char* k) {
	for (int i = 0; i < nGameKeys; ++i)
		if (!strcmp(gameKeys[i], k)) return true;
	return false;
}
static bool game_has(const Setting* st) {
	return st->field == SF_FF ? game_has_key("fast_forward") || game_has_key("ff_speed") : game_has_key(st->key);
}

/* row i (0 the bar, 1... the settings) on screen; a row scrolled off sits above or below the rows shown */
static SDL_Rect srow_rect(int scr, int i) {
	MenuGeom g = menu_geom(scr);
	int slot = i == 0 ? 0 : i - rowTop;
	return (SDL_Rect) { g.margin, g.top + slot * (g.h + g.gap), g.w, g.h };
}
static bool srow_shown(int i) {
	return i == 0 || (i > rowTop && i <= rowTop + ROW_VIS);
}
/* the selected row kept on screen */
static void rows_scroll_to_sel(void) {
	if (rowSel >= 1 && rowSel <= rowTop) rowTop = rowSel - 1;
	if (rowSel > rowTop + ROW_VIS) rowTop = rowSel - ROW_VIS;
	rowTop = SDL_clamp(rowTop, 0, SDL_max(0, rowN[curPage] - ROW_VIS));
}
static SDL_Rect scope_rect(int scr, int half) {
	MenuGeom g = menu_geom(scr);
	SDL_Rect r = srow_rect(scr, 0);
	int hw = (r.w - g.gap) / 2;
	return (SDL_Rect) { r.x + half * (r.w - hw), r.y, hw, r.h };
}
static SDL_Rect rowTag[ROW_MAX + 1], rowBack[ROW_MAX + 1]; /* where the last drawing put each row's Game tag and left arrow (for touch) */
static bool rowTagOn[ROW_MAX + 1];

/* the game has a second screen the toggle can turn (pages, or views: GEN-14) */
static bool toggle_supported(void) {
	const MapProfile* hp = sec.mc ? mapcap_profile(sec.mc) : NULL;
	return hp && (hp->pages || hp->views || hp->onPress);
}

/* why a row can't be changed here, or NULL */
static const char* row_disabled(const char* key) {
	if (!strcmp(key, "pinball_live") && !tallSupported) return N_("Not available in this game. Only the pinball games can use both screens as one");
	if (!strcmp(key, "cpu_boost") && !cpuBoostSupported) return N_("Not available in this game. Only games tested with a faster CPU have it");
	if ((!strcmp(key, "toggle") || !strcmp(key, "auto_rotate") || !strcmp(key, "toggle_button")) && !toggle_supported())
		return N_("Not available in this game, which has no pages on its second screen");
	if (!strcmp(key, "gb_dual") && emu_gb_kind(&emu) != 1) return N_("Not available in this game, which is made for Game Boy or Game Boy Color, not both");
	if (!strcmp(key, "gb_border") && !emu_gb_sgb_header(&emu)) return N_("Not available in this game, which doesn't support the Super Game Boy");
	if (!strcmp(key, "gb_border") && emu_gb_kind(&emu) == 1 && strcmp(cfg->gbDual, "mono")) return N_("Not available while this game plays in color. Choose In black and white under Dual-mode games");
	if (!strcmp(key, "gb_palette") && emu_gb_border(&emu)) return N_("Not available with the Super Game Boy border, which brings its own colors");
	if (!strcmp(key, "gb_palette") && emu_gb_kind(&emu) == 2) return N_("Not available in this game, which is made for Game Boy Color with its own colors");
	if (!strcmp(key, "gb_palette") && emu_gb_kind(&emu) == 1 && strcmp(cfg->gbDual, "mono")) return N_("Not available while this game plays in color. Choose In black and white under Dual-mode games");
	if ((!strcmp(key, "shader") || !strcmp(key, "lcd_strength") || !strcmp(key, "gb_shader")) && ui_upscaling())
		return N_("Off while a smoothing filter is on");
	if (!strcmp(key, "frame_buffer") && (tallProf || sec.climbProf)) return N_("Always on in this game, which needs it for full speed");
	if (!strcmp(key, "screen_match") && !ui_screens_differ()) return N_("Your screens are the same shape, so there's nothing to match");
	if (!strcmp(key, "screen_placement") && nScreens != 2) return N_("Only one screen, so nothing to move");
	if ((!strcmp(key, "single_layout") || !strcmp(key, "single_size")) && !ui_one_display()) return N_("Only with a single display. This device has two");
	if (!strcmp(key, "pad_cover") && nViews == 2) return N_("Only with a single display. This device has two");
	if (!strcmp(key, "single_size") && !strcmp(cfg->singleLayout, "off")) return N_("Choose how to show both screens first");
	if ((!strcmp(key, "auto_rotate") || !strcmp(key, "toggle_button")) && !cfg->toggle) return N_("Turn on Turn pages by hand first");
	if (!strcmp(key, "brightness_bottom") && cfg->brightMatch) return N_("Uses the top screen's brightness. Turn off Match screen brightness to set it separately");
	if (!strcmp(key, "ff_mute") && !cfg->fastForward) return N_("Turn on fast forward first");
	return NULL;
}

static void draw_rows_page(int scr, const MenuGeom* mg) {
	int cap = mg->cap, rad = mg->rad, n = rowN[curPage];
	/* the bar */
	for (int h = 0; h < 2; ++h) {
		SDL_Rect r = scope_rect(scr, h);
		bool on = (h == 1) == scopeAll;
		ui_key(scr, r, rad, on ? (rowSel == 0 ? KEY_SEL : KEY_LIT) : KEY_PLAIN);
		ui_label(scr, r.x + r.w / 2, r.y + r.h / 2, cap, h ? "All games" : "This game", on ? (rowSel == 0 ? C_TEXT : (SDL_Color) { 20, 16, 36, 255 }) : C_DIS);
	}
	const char* note = NULL;
	bool noteGold = false;
	rowTop = SDL_clamp(rowTop, 0, SDL_max(0, n - ROW_VIS));
	for (int i = 1; i <= n; ++i) {
		rowTagOn[i] = false;
		if (!srow_shown(i)) continue;
		SDL_Rect r = srow_rect(scr, i);
		bool sel = i == rowSel;
		ui_key(scr, r, rad, sel ? KEY_SEL : KEY_PLAIN);
		const char* key = rowKeys[curPage][i - 1];
		int cy = r.y + r.h / 2, lc = cap * 9 / 10;
		if (key[0] == '@') {
			ui_font_text(scr, TF_BOLD, r.x + mg->pad, cy, lc, "Bezel colors and logo", C_TEXT, -1);
			ui_font_text(scr, TF_BOLD, r.x + r.w - mg->pad, cy, cap, "›", sel ? C_TEXT : C_DIS, 1);
			if (sel) note = N_("Opens the bezel's colors, for the game or for all games");
			continue;
		}
		const Setting* st = config_setting(key);
		if (!st) continue;
		const char* off = row_disabled(key);
		char val[48];
		config_setting_text(cfg, st, val, sizeof(val));
		if (off && !strcmp(key, "frame_buffer")) snprintf(val, sizeof(val), tr("Always on here"));
		if (off && (!strcmp(key, "toggle") || !strcmp(key, "auto_rotate") || !strcmp(key, "toggle_button")) && !toggle_supported())
			snprintf(val, sizeof(val), tr("Not available"));
		if (off && !strcmp(key, "pinball_live") && !tallSupported) snprintf(val, sizeof(val), tr("Not available"));
		if (off && !strcmp(key, "cpu_boost") && !cpuBoostSupported) snprintf(val, sizeof(val), tr("Not available"));
		if (off && (!strcmp(key, "shader") || !strcmp(key, "gb_shader")) && ui_upscaling()) snprintf(val, sizeof(val), tr("Off"));
		bool has = game_has(st);
		bool fGrey = false;
		const char* fNote = !strcmp(key, "smooth") ? ui_filter_note(cfg->filter, &fGrey) : NULL;
		SDL_Color vc = off || fGrey ? C_DIS : C_GOLD;
		ui_font_text(scr, TF_BOLD, r.x + mg->pad, cy, lc, st->label, off ? C_DIS : C_TEXT, -1);
		int lw = ui_font_width(TF_BOLD, lc, st->label);
		int ax = r.x + r.w - mg->pad;
		ui_font_text(scr, TF_BOLD, ax, cy, cap, "›", sel ? C_TEXT : C_DIS, 1);
		int vw = ui_font_width(TF_BOLD, lc, val);
		ui_font_text(scr, TF_BOLD, ax - cap, cy, lc, val, vc, 1);
		int bx = ax - cap * 2 - vw;
		ui_font_text(scr, TF_BOLD, bx, cy, cap, "‹", sel ? C_TEXT : C_DIS, 1);
		rowBack[i] = (SDL_Rect) { bx - cap * 2, r.y, cap * 3, r.h };
		if (has) {
			/* the Game tag, after the label */
			int tc = SDL_max(6, cap * 5 / 8), tw = ui_font_width(TF_BOLD, tc, "Game") + mg->pad;
			rowTag[i] = (SDL_Rect) { r.x + mg->pad + lw + mg->pad / 2, cy - tc, tw, tc * 2 };
			ui_fill_round(scr, rowTag[i], C_GOLD, tc / 2);
			ui_font_text(scr, TF_BOLD, rowTag[i].x + tw / 2, cy, tc, "Game", (SDL_Color) { 20, 16, 36, 255 }, 0);
			rowTagOn[i] = true;
		}
		if ((!strcmp(key, "pinball_live") && cfg->tallLive != tallLiveAtStart) ||
		    (!strcmp(key, "game_boy_player") && gbp_changed()) ||
		    ((!strcmp(key, "gb_palette") || !strcmp(key, "gb_dual") || !strcmp(key, "gb_border")) && gb_colours_changed())) {
			/* changed since GBA DS started: it only counts once GBA DS is closed and started again */
			int tc = SDL_max(6, cap * 5 / 8), gp2 = mg->pad / 2;
			int px0 = r.x + mg->pad + lw + gp2 + (has ? ui_font_width(TF_BOLD, tc, "Game") + mg->pad + gp2 : 0);
			const char* txt = N_("Restart required");
			int tw = ui_font_width(TF_BOLD, tc, txt) + mg->pad;
			if (px0 + tw > bx - cap) txt = "Restart", tw = ui_font_width(TF_BOLD, tc, txt) + mg->pad;
			SDL_Rect pr = { px0, cy - tc, tw, tc * 2 };
			ui_fill_round(scr, pr, C_GOLD, tc / 2);
			ui_font_text(scr, TF_BOLD, pr.x + tw / 2, cy, tc, txt, (SDL_Color) { 20, 16, 36, 255 }, 0);
		}
		if (sel) {
			const char* ctl = (!strncmp(key, "button_", 7) && ctl_picker()) ? (ctlProf->controls.fps ? N_("With FPS picked under Controls in the quick bar, the two-stick layout is used instead while you play.") : ctlProf->controls.snes.startSelect ? N_("With SNES picked under Controls in the quick bar, the SNES layout is used instead while you play.") : ctlProf->controls.snes.bottom ? N_("With SNES picked under Controls in the quick bar, the SNES layout is used instead in levels."): N_("With Four buttons picked under Controls in the quick bar, the four-button layout is used instead.")) : NULL;
			note = off ? off : fNote ? fNote : has ? N_("This game has its own value. Press X, or go past the last choice, to use the all-games value"): ctl ? ctl : st->note;
		}
	}
	if (menuNote[0]) note = menuNote, noteGold = true;
	else if (rowSel == 0) note = N_("A: the one lit above. Y: all games. X: undo this game's value");
	if (n > ROW_VIS) {
		/* more rows than fit: a bar at the right edge, where the rows are in the list */
		SDL_Rect a = srow_rect(scr, rowTop + 1), z = srow_rect(scr, rowTop + ROW_VIS);
		int bw = SDL_max(2, mg->margin / 2), bx = screens[scr].rect.w - mg->margin + (mg->margin - bw) / 2;
		int th = z.y + z.h - a.y;
		ui_fill_round(scr, (SDL_Rect) { bx, a.y, bw, th }, (SDL_Color) { 60, 56, 84, 255 }, bw / 2);
		int bh = SDL_max(bw * 3, th * ROW_VIS / n), by = a.y + (th - bh) * rowTop / SDL_max(1, n - ROW_VIS);
		ui_fill_round(scr, (SDL_Rect) { bx, by, bw, bh }, C_GOLD, bw / 2);
	}
	if (note) {
		SDL_Rect last = srow_rect(scr, SDL_min(n, rowTop + ROW_VIS));
		int nc = SDL_min(mg->noteCap, mg->noteCap * mg->w / SDL_max(1, ui_font_width(TF_BOLD, mg->noteCap, note)));
		/* on a dark panel: the bezel's logo (or the game's picture) can be behind the line */
		int ny = last.y + last.h + mg->h * 3 / 5, nh = nc * 3;
		ui_fill_round(scr, (SDL_Rect) { last.x, ny - nh / 2, last.w, nh }, (SDL_Color) { 8, 6, 18, 245 }, rad);
		ui_font_text(scr, TF_BOLD, screens[scr].rect.w / 2, ny, nc, note, noteGold ? C_GOLD : (SDL_Color) { 190, 186, 205, 255 }, 0);
	}
}

/* The tabs' pictures, drawn from rectangles on a 24 x 24 grid (nothing to
 * load): Game a handheld, Tools a toolbox, Display a monitor, Screens two
 * screens, Controls a gamepad, Speed fast forward, Map a pin. fg is the
 * picture, bg what's behind it (its cut-outs). */
static void icon_fill(int scr, SDL_Rect box, int size, float gx, float gy, float gw, float gh, float gr, SDL_Color c) {
	float u = size / 24.0f;
	int x0 = box.x + (box.w - size) / 2, y0 = box.y + (box.h - size) / 2;
	int ix = x0 + (int) lroundf(gx * u), iy = y0 + (int) lroundf(gy * u);
	int iw = SDL_max(1, (int) lroundf((gx + gw) * u) - (int) lroundf(gx * u)), ih = SDL_max(1, (int) lroundf((gy + gh) * u) - (int) lroundf(gy * u));
	ui_fill_round(scr, (SDL_Rect) { ix, iy, iw, ih }, c, (int) lroundf(gr * u));
}
/* a triangle pointing right (dir 1) or down (dir 2), as one-row strips */
static void icon_tri(int scr, SDL_Rect box, int size, float gx, float gy, float gw, float gh, int dir, SDL_Color c) {
	float u = size / 24.0f;
	int x0 = box.x + (box.w - size) / 2, y0 = box.y + (box.h - size) / 2;
	int ix = x0 + (int) lroundf(gx * u), iy = y0 + (int) lroundf(gy * u), iw = (int) lroundf(gw * u), ih = (int) lroundf(gh * u);
	if (dir == 1) {
		for (int r = 0; r < ih; ++r) {
			float t = fabsf((r + 0.5f) / ih * 2 - 1);
			int w = SDL_max(1, (int) lroundf(iw * (1 - t)));
			ui_fill(scr, (SDL_Rect) { ix, iy + r, w, 1 }, c);
		}
	} else {
		for (int r = 0; r < ih; ++r) {
			int w = SDL_max(1, (int) lroundf(iw * (1 - (r + 0.5f) / ih)));
			ui_fill(scr, (SDL_Rect) { ix + (iw - w) / 2, iy + r, w, 1 }, c);
		}
	}
}
/* The 3DS's tab pictures (HW-18): drawn pixel by pixel on a 12 x 12 grid for its screens, where the
 * rectangles above, shrunk to 8 or 9 pixels, came out clipped and blurred (owner, Dec 24, 2026).
 * '#' the picture, 'o' a cut-out (bg), '.' nothing. Drawn at a whole multiple of its size. */
static const char* const iconPx[][12] = {
	[PG_GAME] = {
		"..########..", ".##########.", ".#oooooooo#.", ".#oooooooo#.", ".#oooooooo#.", ".#oooooooo#.",
		".##########.", ".#o#####o##.", ".ooo###o#o#.", ".#o######o#.", ".##########.", "..########.." },
	[PG_DISPLAY] = {
		"............", "############", "#oooooooooo#", "#oooooooooo#", "#oooooooooo#", "#oooooooooo#",
		"#oooooooooo#", "############", ".....##.....", "....####....", "...######...", "............" },
	[PG_SCREENS] = {
		"..########..", "..#oooooo#..", "..#oooooo#..", "..#oooooo#..", "..########..", "............",
		"..########..", "..#oooooo#..", "..#oooooo#..", "..#oooooo#..", "..########..", "............" },
	[PG_CONTROLS] = {
		"............", "............", "..########..", ".##########.", "###o#####o##", "##ooo###o#o#",
		"###o#####o##", "############", "#####..#####", ".###....###.", "............", "............" },
	[PG_SPEED] = {
		"............", "#.....#.....", "##....##....", "###...###...", "####..####..", "#####.#####.",
		"#####.#####.", "####..####..", "###...###...", "##....##....", "#.....#.....", "............" },
	[PG_MAP] = {
		"....####....", "..########..", ".####oo####.", ".###oooo###.", ".###oooo###.", ".####oo####.",
		"..########..", "...######...", "....####....", ".....##.....", ".....##.....", "............" },
	[PG_MAP + 1] = { /* ICON_SYSTEM: a toolbox */
		"............", "....####....", "...##oo##...", "############", "############", "############",
		"ooooo##ooooo", "#####oo#####", "############", "############", "############", "............" },
};
static void draw_icon_px(int scr, int page, SDL_Rect box, SDL_Color fg, SDL_Color bg) {
	int k = page == ICON_SYSTEM ? PG_MAP + 1 : page;
	if (k < 0 || k > PG_MAP + 1) return;
	int m = SDL_max(1, SDL_min(box.w, box.h) / 12);
	int x0 = box.x + (box.w - 12 * m) / 2, y0 = box.y + (box.h - 12 * m) / 2;
	for (int y = 0; y < 12; ++y)
		for (int x = 0; x < 12; ++x) {
			char c = iconPx[k][y][x];
			if (c == '#' || c == 'o') ui_fill(scr, (SDL_Rect) { x0 + x * m, y0 + y * m, m, m }, c == '#' ? fg : bg);
		}
}

static void draw_tab_icon(int scr, int page, SDL_Rect box, SDL_Color fg, SDL_Color bg) {
	if (ui_ctr_menus()) { draw_icon_px(scr, page, box, fg, bg); return; }
	int size = SDL_min(box.h * 68 / 100, box.w * 80 / 100);
	SDL_Rect b = box;
#define F(x, y, w, h, r, c) icon_fill(scr, b, size, x, y, w, h, r, c)
	switch (page) {
	case PG_GAME: /* a handheld: screen, D-pad, two buttons */
		F(5, 2, 14, 20, 3, fg);
		F(7, 4, 10, 8, 1, bg);
		F(7.5f, 16.8f, 4, 1.4f, 0.5f, bg);
		F(8.8f, 15.5f, 1.4f, 4, 0.5f, bg);
		F(14, 15.2f, 2.4f, 2.4f, 1.2f, bg);
		F(16.4f, 17.4f, 2.4f, 2.4f, 1.2f, bg);
		break;
	case ICON_SYSTEM: /* a toolbox */
		F(8, 2.5f, 8, 6, 2.5f, fg);
		F(10, 4.5f, 4, 4, 1, bg);
		F(3, 8, 18, 13.5f, 2, fg);
		F(3, 13.2f, 18, 1.4f, 0, bg);
		F(10.2f, 11.5f, 3.6f, 4.8f, 1, fg);
		break;
	case PG_DISPLAY: /* a monitor */
		F(2, 3.5f, 20, 14, 2, fg);
		F(4, 5.5f, 16, 10, 1, bg);
		F(10, 17.5f, 4, 3, 0, fg);
		F(7, 20, 10, 2, 1, fg);
		break;
	case PG_SCREENS: /* two screens, one over the other */
		F(4, 1.5f, 16, 9.5f, 1.5f, fg);
		F(6, 3.5f, 12, 5.5f, 0.5f, bg);
		F(4, 13, 16, 9.5f, 1.5f, fg);
		F(6, 15, 12, 5.5f, 0.5f, bg);
		break;
	case PG_CONTROLS: /* a gamepad */
		F(1, 6.5f, 22, 12, 6, fg);
		F(4.5f, 11.6f, 6, 1.8f, 0.5f, bg);
		F(6.6f, 9.5f, 1.8f, 6, 0.5f, bg);
		F(14.2f, 9.2f, 3.2f, 3.2f, 1.6f, bg);
		F(17.4f, 12.2f, 3.2f, 3.2f, 1.6f, bg);
		break;
	case PG_SPEED: /* fast forward */
		icon_tri(scr, b, size, 2.5f, 5, 9.5f, 14, 1, fg);
		icon_tri(scr, b, size, 12, 5, 9.5f, 14, 1, fg);
		break;
	case PG_MAP: /* a pin */
		icon_tri(scr, b, size, 6.2f, 12, 11.6f, 10.5f, 2, fg);
		F(4.5f, 1.5f, 15, 15, 7.5f, fg);
		F(9, 6, 6, 6, 3, bg);
		break;
	}
#undef F
}

void game_page_icon(int scr, int icon, SDL_Rect box, SDL_Color fg, SDL_Color bg) {
	draw_tab_icon(scr, icon, box, fg, bg);
}

static void qp_draw(int scr);
static void st_draw(int scr);
static void draw_menu(void) {
	static SDL_Texture* shoulderTex[2][2]; /* L1, R1 prompts, per view */
	static int shoulderW, shoulderH;
	if (!shoulderTex[0][0] && !shoulderTex[0][1]) {
		ui_load_brand(BRAND_BTN_L1, shoulderTex[0], &shoulderW, &shoulderH);
		ui_load_brand(BRAND_BTN_R1, shoulderTex[1], &shoulderW, &shoulderH);
	}
	int scr = ui_touch_screen();
	bool preview = false;
	menu_unslid(true);
	for (int s = 0; s < nScreens; ++s)
		if (s != scr && !preview) ui_dim(s, 170);
	draw_battery();
	menu_unslid(false);
	ui_dim(scr, 170);
	float px = ui_px(scr);
	int cap = px * 11 / 2;   /* Futura capital height */
	int rad = px * 3;        /* box corner radius */
	if (achOpen) {
		static const char* const hb[2] = { "L1/R1", "B" };
		static const char* const hw[2] = { N_("page"), N_("back") };
		pg_draw(scr, "Achievements", 2, hb, hw);
		ra_list_draw(scr, ach_area(scr));
		if (nScreens > 1) {
			int o = ui_other_screen();
			draw_paused_label(o);
		}
		return;
	}
	if (gbAskOpen) {
		draw_gb_ask(scr);
		if (nScreens > 1) draw_paused_label(ui_other_screen());
		return;
	}
	if (noteOpen) {
		draw_note(scr);
		if (nScreens > 1) {
			int o = ui_other_screen();
			draw_paused_label(o);
		}
		return;
	}
	if (patchesOpen) {
		draw_patches(scr);
		if (nScreens > 1) {
			int o = ui_other_screen();
			draw_paused_label(o);
		}
		return;
	}
	if (cheatsOpen) {
		draw_cheats(scr);
		if (nScreens > 1) {
			int o = ui_other_screen();
			draw_paused_label(o);
		}
		return;
	}
	int stk = stSlide && !menuSlide ? ui_slide_kind(scr) : 0;
	if (stSlide < 0 && !stk) st_free(), stSlide = 0;
	if (stSlide > 0 && !stk) stSlide = 0;
	if (stOpen || (stSlide < 0 && curPage == PG_GAME)) {
		if (stk) {
			/* the grid sliding up over the quick panel, or down off it */
			float t = ui_slide_t(scr);
			int h = screens[scr].rect.h, dy = stk == UI_SLIDE_UP ? (int) ((1.0f - t) * h) : (int) (t * h);
			qp_draw(scr);
			ui_slide(scr, 0, menuSlideDy + dy, NULL);
			st_draw(scr);
			if (menuSlideDy) ui_slide(scr, 0, menuSlideDy, NULL);
			else ui_slide(scr, 0, 0, NULL);
		} else st_draw(scr);
		if (nScreens > 1) draw_paused_label(ui_other_screen());
		return;
	}
	if (curPage == PG_GAME) {
		/* the quick panel (issue #112): the pause menu's front page */
		qp_draw(scr);
		if (nScreens > 1) draw_paused_label(ui_other_screen());
		return;
	}
	/* (moved off the button that asked: called off, by the D-pad or a finger) */
	if (armedItem >= 0 && menuItems[menuSel] != armedItem) armedItem = -1, menuNote[0] = 0;
	MenuGeom mg = menu_geom(scr);
	cap = mg.cap;
	rad = mg.rad;
	for (int t = 0; t < N_PAGES; ++t) {
		SDL_Rect r = top_box(scr, t, N_PAGES);
		bool on = t == curPage;
		ui_key(scr, r, rad, on ? KEY_LIT : KEY_PLAIN);
		draw_tab_icon(scr, t, r, on ? (SDL_Color) { 20, 16, 36, 255 } : ui_theme_light() ? (SDL_Color) { 92, 94, 112, 255 } : (SDL_Color) { 150, 152, 168, 255 }, ui_key_mid(on ? KEY_LIT : KEY_PLAIN));
	}
	SDL_Rect t0 = top_box(scr, 0, N_PAGES), t1 = top_box(scr, N_PAGES - 1, N_PAGES);
	/* L1 / R1 button prompts beside the tabs (the prompt art is 25:16) */
	int gw = mg.prompt, gh = gw * 16 / 25;
	SDL_Rect g0 = { mg.margin, t0.y + (t0.h - gh) / 2, gw, gh };
	SDL_Rect g1 = { mg.margin + mg.w - gw, t1.y + (t1.h - gh) / 2, gw, gh };
	if (shoulderTex[0][0] || shoulderTex[0][1]) {
		ui_image(scr, shoulderTex[0], shoulderW, shoulderH, "stretch", &g0);
		ui_image(scr, shoulderTex[1], shoulderW, shoulderH, "stretch", &g1);
	} else {
		ui_text(scr, t0.x - px * 14, t0.y + (t0.h - px * 7) / 2, px, "L1", C_DIS);
		ui_text(scr, t1.x + t1.w + px * 3, t1.y + (t1.h - px * 7) / 2, px, "R1", C_DIS);
	}
	if (page_is_rows(curPage)) {
		draw_rows_page(scr, &mg);
		if (nScreens > 1) {
			int o = ui_other_screen();
			draw_paused_label(o);
		}
		return;
	}
	itemTop = SDL_clamp(itemTop, 0, SDL_max(0, nMenuRows - ROW_VIS));
	if (nMenuRows > ROW_VIS) {
		/* more buttons than fit: a bar at the right edge */
		SDL_Rect a = { 0, mg.top, 0, 0 };
		int th = ROW_VIS * (mg.h + mg.gap) - mg.gap, bw = SDL_max(2, mg.margin / 2), bx = screens[scr].rect.w - mg.margin + (mg.margin - bw) / 2;
		ui_fill_round(scr, (SDL_Rect) { bx, a.y, bw, th }, (SDL_Color) { 60, 56, 84, 255 }, bw / 2);
		int bh = SDL_max(bw * 3, th * ROW_VIS / nMenuRows), by = a.y + (th - bh) * itemTop / SDL_max(1, nMenuRows - ROW_VIS);
		ui_fill_round(scr, (SDL_Rect) { bx, by, bw, bh }, C_GOLD, bw / 2);
	}
	for (int i = 0; i < nMenuItems; ++i) {
		if (!item_shown(i)) continue;
		SDL_Rect r = item_rect(scr, i);
		bool sel = i == menuSel;
		ui_key(scr, r, rad, sel ? KEY_SEL : KEY_PLAIN);
		bool en = item_enabled(menuItems[i]);
		const char* label = menuLabels[menuItems[i]];
		if (menuItems[i] == M_SCALE) label = scale_label(cfg->scale);
		if (menuItems[i] == M_LCD) label = shader_label(ui_upscaling() ? SH_OFF : cfg->shader);
		if (menuItems[i] == M_COLOR) label = cfg->colorCorrection ? N_("Color correction: On"): N_("Color correction: Off");
		if (menuItems[i] == M_GHOST) label = cfg->ghosting ? N_("LCD ghosting: On"): N_("LCD ghosting: Off");
		if (menuItems[i] == M_AUTOSAVE) label = cfg->autoSave ? N_("Save on quit: On"): N_("Save on quit: Off");
		if (menuItems[i] == M_AUTOLOAD) label = cfg->autoLoad ? N_("Auto-load: On"): N_("Auto-load: Off");
		if (menuItems[i] == M_FPS) label = cfg->showFps ? N_("Show FPS: On"): N_("Show FPS: Off");
		if (menuItems[i] == M_FRAMEBUF) label = tallProf || sec.climbProf ? N_("Frame buffer: Always on here"): cfg->frameBuffer ? N_("Frame buffer: On"): N_("Frame buffer: Off");
		if (menuItems[i] == M_REWIND) label = ra_hardcore() ? N_("Rewind: Off in hardcore"): cfg->rewind ? N_("Rewind: On"): N_("Rewind: Off");
		if (menuItems[i] == M_HARDCORE) label = ra_hardcore() ? N_("Hardcore: On"): N_("Hardcore: Off");
		if (menuItems[i] == M_FF) {
			static char ffLabel[32];
			if (cfg->fastForward && cfg->ffSpeed <= 0) snprintf(ffLabel, sizeof(ffLabel), tr("Fast forward: Max"));
			else if (cfg->fastForward) snprintf(ffLabel, sizeof(ffLabel), tr("Fast forward: %dx"), cfg->ffSpeed);
			label = ra_hardcore() ? N_("Fast forward: Off in hardcore") : cfg->fastForward ? ffLabel : N_("Fast forward: Off");
		}
		if (menuItems[i] == M_MATCH) label = !cfg->matchDisplay ? N_("Match display rate: Off"): pacedFallback ? N_("Match display rate: Off for now"): N_("Match display rate: On");
		if (menuItems[i] == M_SHAPES) label = !en || !strcmp(cfg->screenMatch, "keep") ? N_("Keep device shapes"):
		                                      !strcmp(cfg->screenMatch, "aspect") ? N_("Match aspect ratios"): N_("Match sizes and shapes");
		if (menuItems[i] == M_PLACE) label = en && !strcmp(cfg->screenPlace, "no_gap") ? N_("Screen placement: Close to the hinge"): N_("Screen placement: Centered");
		if (menuItems[i] == M_PIXLOGO) label = cfg->customLogos == CL_OFF ? N_("Custom logos: Not used"): cfg->customLogos == CL_FULL ? N_("Custom logos: Full detail"): N_("Custom logos: Pixelated");
		if (menuItems[i] == M_OVERLAY) {
			static const char* const ovl[3] = { N_("Overlays: Off"), N_("Overlays: Generated"), N_("Overlays: Custom")};
			label = ovl[SDL_clamp(cfg->overlayMode, 0, 2)];
		}
		if (menuItems[i] == armedItem) label = N_("Are you sure?");
		/* (the slot they use: "Save State 3", "Load State 3") */
		static char slotBtn[2][64];
		if (menuItems[i] == M_SAVE || menuItems[i] == M_LOAD) {
			int k = menuItems[i] == M_LOAD;
			snprintf(slotBtn[k], sizeof(slotBtn[k]), k ? tr("Load state %d") : tr("Save state %d"), stateSlot);
			label = slotBtn[k];
		}
		if (menuItems[i] == M_SLOT) {
			/* the slot, with arrows at the ends: LEFT / RIGHT, or a tap on an end */
			label = slot_label();
			ui_label(scr, r.x + mg.pad, r.y + r.h / 2, cap, "\u2039", sel ? C_TEXT : C_DIS);
			ui_label(scr, r.x + r.w - mg.pad, r.y + r.h / 2, cap, "\u203A", sel ? C_TEXT : C_DIS);
		}
		int lc = cap;
		if (tall_item(menuItems[i])) {
			/* double height: the text as big as the button and its widest label allow */
			static const char* const tallLabels[] = { "Close Game", "Close GBA DS", "Are You Sure?" };
			int widest = 1;
			for (size_t k = 0; k < sizeof(tallLabels) / sizeof(*tallLabels); ++k) widest = SDL_max(widest, ui_label_width(scr, 100, tallLabels[k]));
			lc = SDL_min(r.h * 2 / 5, (r.w - mg.pad * 2) * 100 / widest);
		}
		ui_label(scr, r.x + r.w / 2, r.y + r.h / 2, lc, label, en ? C_TEXT : C_DIS);
	}
	if (menuNote[0]) {
		int lastRow = SDL_min(nMenuRows, ROW_VIS) - 1;
		SDL_Rect last = { 0, mg.top + lastRow * (mg.h + mg.gap), 0, mg.h };
		int nc = SDL_min(mg.noteCap, mg.noteCap * mg.w / SDL_max(1, ui_font_width(TF_BOLD, mg.noteCap, menuNote)));
		/* (the last item is always a whole row: Close GBA DS, Show FPS...) */
		ui_font_text(scr, TF_BOLD, screens[scr].rect.w / 2, last.y + last.h + mg.h * 3 / 5, nc, menuNote, C_GOLD, 0);
	}
	if (nScreens > 1) {
		int o = ui_other_screen();
		draw_paused_label(o);
	}
}

/* ---------------------------------------------------------------- helpers */

/* (the logo-only games' screen copy: second.c; the HUD split: hud.c) */

/* (the tall view's composer, update_tall: twins.c) */
int stbi_write_png(char const* filename, int w, int h, int comp, const void* data, int stride_in_bytes);

/* (update_tall hands the second screen's picture over: the textures) */
/* (issue #36) The picture is kept and put up with the frame's other textures,
 * once the next frame has started (tall_flush, in the draw): handing it to the
 * GPU here, before the next frame starts, sometimes took 8 ms on GammaOS (the
 * GPU busy) instead of 1, and the game's frames went over their time. */
static uint32_t tallPending[GBA_W * GBA_H];
static bool tallHavePending;
static void tall_show(const uint32_t* second) {
	memcpy(tallPending, second, sizeof(tallPending));
	tallHavePending = true;
}
/* The second screen's pictures go to their textures by the rows that changed (HW-1): the HUD's is 600 KB, sent to both
 * panels' renderers, and most frames change a figure on it or nothing. A row is compared with what was sent last. Sent
 * whole after the textures are made again (sent_forget) or the color table changes. */
enum { SENT_MAP, SENT_HUD, SENT_COMBAT, SENT_COUNT };
static struct {
	uint32_t* was;
	int w, h;
	unsigned colors;
	bool ok;
} sent[SENT_COUNT];
static void sent_forget(int k) {
	sent[k].ok = false;
}
static void send_picture(int k, SDL_Texture* const* tex, const uint32_t* px, int w, int h) {
	const size_t row = (size_t) w * sizeof(uint32_t);
	bool rows = sent[k].ok && sent[k].w == w && sent[k].h == h && sent[k].colors == ui_color_serial();
#ifdef __3DS__
	rows = false; /* (its uploads have ways of their own, and its memory is short) */
#else
	if (sent[k].w != w || sent[k].h != h || !sent[k].was) {
		free(sent[k].was);
		sent[k].was = malloc(row * h), sent[k].w = w, sent[k].h = h;
	}
	if (!sent[k].was) rows = false;
#endif
	if (!rows) {
		for (int i = 0; i < nViews; ++i)
			if (tex[i] && !(i > 0 && tex[i] == tex[0])) ui_update_texture(tex[i], px, (int) row);
#ifndef __3DS__
		if (sent[k].was) memcpy(sent[k].was, px, row * h);
		sent[k].ok = sent[k].was != NULL, sent[k].colors = ui_color_serial();
#endif
		return;
	}
	for (int y = 0; y < h;) {
		if (!memcmp(&px[y * w], &sent[k].was[y * w], row)) {
			++y;
			continue;
		}
		/* (a run of rows, over gaps of up to 8: a send has its own cost) */
		int end = y + 1;
		for (int j = y + 1; j < h && j <= end + 8; ++j)
			if (memcmp(&px[j * w], &sent[k].was[j * w], row)) end = j + 1;
		memcpy(&sent[k].was[y * w], &px[y * w], row * (end - y));
		for (int i = 0; i < nViews; ++i)
			if (tex[i] && !(i > 0 && tex[i] == tex[0])) ui_update_texture_rows(tex[i], px, (int) row, y, end - y);
		y = end;
	}
}

static void tall_flush(void) {
	if (!tallHavePending) return;
	tallHavePending = false;
	sent_forget(SENT_MAP);
	for (int i = 0; i < nViews; ++i) {
		ui_update_texture(mapTex[i], tallPending, GBA_W * 4);
		if (!emu_is_gb(&emu)) continue;
		/* (both kept up: the size can be changed with the game paused) */
		if (!gbMapTex[i]) {
			gbMapTex[i] = SDL_CreateTexture(views[i].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, emu.picW, emu.picH);
			if (gbMapTex[i]) SDL_SetTextureBlendMode(gbMapTex[i], SDL_BLENDMODE_NONE);
		}
		if (gbMapTex[i]) ui_update_texture(gbMapTex[i], tallPending + emu.picY * GBA_W + emu.picX, GBA_W * 4);
	}
}


/* ---------------------------------------------------------- control scheme
 * Games with a four-face-button layout (profile `controls`): a picker on the
 * second screen (touch only) chooses the GBA layout, the four-face one, or
 * Auto (four-face while the player controls the character). Saved per game
 * in <state_dir>/<game>.controls. */
static int game_screen(void);
enum { CTL_GBA, CTL_FOUR, CTL_AUTO };
static const char* const ctlNames[] = { "gba", "four", "auto" };
enum { SNES_NOT, SNES_PLAY, SNES_MENUS };
static int snesHere; /* SNES layout: the game is where it applies (controls.snes.when: in a level; .menus) */
static int ctlMode;
static bool ctlPlaying; /* Auto: the player is controlling the character */
static char ctlPath[1400];

/* the profile with this code, if it has a layout besides the GBA's */
static const MapProfile* ctl_profile(const char* code) {
	const MapProfile* p = profile_find(code);
	return p && (p->controls.fourFace || p->controls.snes.bottom || p->controls.fps) ? p : NULL;
}

/* The game's own HUD is up (display mode and a sprite at each position). */
static bool ctl_playing_now(void) {
	const typeof(ctlProf->controls)* c = &ctlProf->controls;
	if (c->playing[0].addr) return memprobes_match(c->playing, 2, &emu);
	if ((emu_read16(&emu, 0x04000000) & 7) != c->mode) return false;
	int want = 0, found = 0;
	while (want < 4 && (c->hud[want].x || c->hud[want].y)) ++want;
	for (int i = 0; i < 128 && found != (1 << want) - 1; ++i) {
		uint16_t a0 = emu_read16(&emu, 0x07000000 + i * 8);
		if ((a0 & 0x0300) == 0x0200) continue; /* disabled */
		int y = a0 & 0xFF, x = emu_read16(&emu, 0x07000002 + i * 8) & 0x1FF;
		for (int k = 0; k < want; ++k) {
			if (x == c->hud[k].x && y == c->hud[k].y) found |= 1 << k;
		}
	}
	return want && found == (1 << want) - 1;
}

/* tiles in the picker: Auto only where the profile can tell when the player
 * is skating (its display mode and HUD sprites) */
static int ctl_tiles(void) {
	return ctlProf && (ctlProf->controls.hud[0].x || ctlProf->controls.hud[0].y || ctlProf->controls.playing[0].addr) ? 3 : 2;
}

static bool ctl_four(void) {
	if (ctlProf && ctlProf->controls.fps && !ui_two_sticks()) return false; /* (GEN-38: picked, but no controller with two sticks now: the GBA's) */
	return ctlProf && (ctlMode == CTL_FOUR || (ctlMode == CTL_AUTO && ctlPlaying));
}

/* the alternate layout is the SNES one (profile controls.snes), not four-face */
static bool ctl_snes(void) {
	return ctlProf && ctlProf->controls.snes.bottom;
}

static const char* ctl_name(int i) {
	return i == CTL_FOUR && ctlProf && ctlProf->controls.fps ? "fps" : i == CTL_FOUR && ctl_snes() ? "snes" : ctlNames[i];
}

static void ctl_load(void) {
	ctlMode = CTL_GBA;
	ctlPlaying = false;
	snprintf(ctlPath, sizeof(ctlPath), "%s/%s.controls", cfg->stateDir, gp.base);
	FILE* f = fopen(ctlPath, "r");
	if (!f) return;
	char w[16] = "";
	if (fscanf(f, "%15s", w) == 1) {
		for (int i = 0; i < 3; ++i) {
			if (!strcmp(w, ctl_name(i))) ctlMode = i;
		}
	}
	fclose(f);
	if (ctlMode >= ctl_tiles()) ctlMode = CTL_GBA;
}

static void ctl_save(void) {
	FILE* f = fopen(ctlPath, "w");
	if (!f) return;
	fprintf(f, "%s\n", ctl_name(ctlMode));
	fclose(f);
}

/* GEN-32: a game with a layout besides the GBA's asks which to use the first time it's played (no .controls
 * file yet), before it starts. Where the profile can tell play from menus (Tony Hawk's), the PlayStation's
 * buttons are Auto: the menus keep the GBA's A and B. */
static void ctl_ask_first(void) {
	if (!ctlProf || !library_controls_ask_built()) return;
	if (ctlProf->controls.fps && !ui_two_sticks()) return; /* (GEN-38: only with two sticks; asked once there are) */
	snprintf(ctlPath, sizeof(ctlPath), "%s/%s.controls", cfg->stateDir, gp.base);
	if (file_exists(ctlPath)) return;
	bool alt = false;
	const bool hasAuto = ctl_tiles() > CTL_AUTO;
	const bool fps = ctlProf->controls.fps != NULL;
	const ControlsAsk q = { romPath, emu.gameCode, emu.romCrc, game_title(), !ctl_snes() && !fps, hasAuto || fps, fps };
	if (!library_controls_ask(cfg, &q, &alt)) return;
	ctlMode = !alt ? CTL_GBA : hasAuto ? CTL_AUTO : CTL_FOUR;
	mkdirs(cfg->stateDir);
	ctl_save();
}

#include "fps_controls.inc" /* (GEN-38: two sticks) */

/* the game has a picker here: a first-person shooter's only with two sticks */
static bool ctl_picker(void) {
	return ctlProf && (!ctlProf->controls.fps || ui_two_sticks());
}

/* the picker is in the quick bar, while it's up */
static bool ctl_shown(int s) {
	return ctl_picker() && barOpen && s == ui_touch_screen();
}

typedef struct {
	SDL_Rect tile[3];
	SDL_Rect all; /* label and tiles: taps here never open the menu */
	int labelX, labelY, cap;
} CtlGeom;

/* The quick bar's top row: "Controls" and two or three square tiles,
 * centred across the bar (in GBA pixels). */
static CtlGeom ctl_geom_g(void) {
	CtlGeom g;
	SDL_Rect b = bar_rect_g();
	int t = BAR_PICK_H - 4, tw = 32, gap = 3; /* (tiles tw wide, t high) */
	g.cap = 6;
	char ca[64];
	const char* ct = tr("Controls");
	int lw = cv_ascii(ct, ca, sizeof(ca)) && pixfont_has(&pixfont_small, ca) ? pixfont_width(&pixfont_large, ca) : tf_width(TF_BOLD, pixfont_large.cap, ct);
	int n = ctl_tiles();
	int total = lw + gap * 3 + tw * n + gap * (n - 1);
	int x = b.x + (b.w - total) / 2;
	int y = b.y + 4;
	g.all = (SDL_Rect) { x - gap, y - 1, total + gap * 2, t + 2 };
	g.labelX = x + lw / 2;
	g.labelY = y + t / 2;
	x += lw + gap * 3;
	for (int i = 0; i < 3; ++i) g.tile[i] = (SDL_Rect) { x + i * (tw + gap), y, i < n ? tw : 0, i < n ? t : 0 };
	return g;
}
/* (on screen s, for taps) */
static CtlGeom ctl_geom(int s) {
	CtlGeom g = ctl_geom_g();
	g.all = bar_to_screen(s, g.all);
	for (int i = 0; i < 3; ++i) g.tile[i] = bar_to_screen(s, g.tile[i]);
	return g;
}

/* a tile's picture in ink, one pixel to a pixel: the GBA's two shoulder buttons and its B and A, or the four-button layout's diamond */
static void ctl_tile_art(int kind, SDL_Rect t, SDL_Color ink) {
	float cx = t.x + t.w / 2.0f, cy = t.y + t.h / 2.0f;
	if (kind == CTL_GBA) {
		cv_rect((SDL_Rect) { (int) cx - 9, t.y + 4, 5, 2 }, ink);
		cv_rect((SDL_Rect) { (int) cx + 4, t.y + 4, 5, 2 }, ink);
		cv_disc(cx - 3.5f, cy + 3.5f, 2.5f, ink);
		cv_disc(cx + 3.5f, cy + 1.5f, 2.5f, ink);
	} else {
		cv_disc(cx, cy - 4.5f, 2.2f, ink);
		cv_disc(cx - 4.5f, cy, 2.2f, ink);
		cv_disc(cx + 4.5f, cy, 2.2f, ink);
		cv_disc(cx, cy + 4.5f, 2.2f, ink);
	}
}

static void ctl_draw(void) {
	CtlGeom g = ctl_geom_g();
	int active = ctl_four() ? CTL_FOUR : CTL_GBA;
	cv_label(g.labelX, g.labelY, true, "Controls", G_TEXT, 0);
	for (int i = 0; i < ctl_tiles(); ++i) {
		SDL_Rect t = g.tile[i];
		bool sel = ctlMode == i;
		/* the menus' keys: chosen: in the menu colour; in Auto, the layout in use right now: lighter */
		bool inUse = !sel && ctlMode == CTL_AUTO && i == active;
		cv_key(t, sel ? KEY_SEL : inUse ? KEY_LIT : KEY_PLAIN);
		SDL_Color tink = inUse ? (SDL_Color) { 20, 16, 36, 255 } : sel ? G_TEXT : ui_key_ink();
		if (ctl_snes() || ctlProf->controls.fps) cv_label(t.x + t.w / 2, t.y + t.h / 2, true, i == CTL_GBA ? "GBA" : ctl_snes() ? "SNES" : "FPS", tink, t.w - 4);
		else if (i == CTL_GBA || i == CTL_FOUR) ctl_tile_art(i, t, tink);
		else cv_label(t.x + t.w / 2, t.y + t.h / 2, true, N_("Auto"), tink, t.w - 4);
	}
}

/* A tap on the quick bar's picker: true if it was there (it then doesn't open the menu). */
static bool ctl_tap(int s, int x, int y) {
	if (!ctl_shown(s)) return false;
	CtlGeom g = ctl_geom(s);
	SDL_Point pt = { x, y };
	if (!SDL_PointInRect(&pt, &g.all)) return false;
	for (int i = 0; i < ctl_tiles(); ++i) {
		if (SDL_PointInRect(&pt, &g.tile[i]) && ctlMode != i) {
			ctlMode = i;
			ctl_save();
			if (debug) fprintf(stderr, "frame %llu: controls %s\n", (unsigned long long) sec.frame, ctl_name(i));
		}
	}
	return true;
}


/* ------------------------------------------------------------------- the sun
 * Cartridges with a sun sensor (Boktai 1, 2 and 3) have a Sun row in the quick
 * bar, where Controls is in other games: Dark (0), - and + (one step, as
 * RetroArch's darken / brighten sensor buttons), the level between them, and
 * Full (10). The level is each core's sunlight (emu_solar_level), kept per game
 * in <state_dir>/<game>.sun and starting from the solar_level setting. */
enum { SUN_DARK, SUN_DOWN, SUN_LEVEL, SUN_UP, SUN_FULL, SUN_TILES };
static int sunLevel;
static char sunPath[1400];

static void sun_set(int v) {
	sunLevel = v < 0 ? 0 : v > 10 ? 10 : v;
	emu_solar_level = sunLevel;
}

static void sun_save(void) {
	FILE* f = fopen(sunPath, "w");
	if (!f) return;
	fprintf(f, "%d\n", sunLevel);
	fclose(f);
}

static void sun_load(void) {
	sunHere = emu_has_solar(&emu);
	if (!sunHere) return;
	snprintf(sunPath, sizeof(sunPath), "%s/%s.sun", cfg->stateDir, gp.base);
	int v = cfg->solarLevel;
	FILE* f = fopen(sunPath, "r");
	if (f) {
		int n;
		if (fscanf(f, "%d", &n) == 1) v = n;
		fclose(f);
	}
	sun_set(v);
	fprintf(stderr, "sun: level %d\n", sunLevel);
}

static SDL_Rect sun_tile_g(int i, int* labelX, int* labelY) {
	SDL_Rect b = bar_rect_g();
	int t = BAR_PICK_H - 4, tw = 30, gap = 3;
	char ca[64];
	const char* st = tr("Sun");
	int lw = cv_ascii(st, ca, sizeof(ca)) && pixfont_has(&pixfont_small, ca) ? pixfont_width(&pixfont_large, ca) : tf_width(TF_BOLD, pixfont_large.cap, st);
	int total = lw + gap * 3 + tw * SUN_TILES + gap * (SUN_TILES - 1);
	int x = b.x + (b.w - total) / 2, y = b.y + 4;
	if (labelX) *labelX = x + lw / 2;
	if (labelY) *labelY = y + t / 2;
	x += lw + gap * 3;
	return (SDL_Rect) { x + i * (tw + gap), y, tw, t };
}

static void sun_draw(void) {
	int lx, ly;
	sun_tile_g(0, &lx, &ly);
	cv_label(lx, ly, true, "Sun", G_TEXT, 0);
	for (int i = 0; i < SUN_TILES; ++i) {
		SDL_Rect t = sun_tile_g(i, NULL, NULL);
		bool lvl = i == SUN_LEVEL;
		cv_key(t, lvl ? KEY_LIT : KEY_PLAIN);
		SDL_Color ink = lvl ? (SDL_Color) { 20, 16, 36, 255 } : ui_key_ink();
		char b[8];
		const char* txt = i == SUN_DARK ? trc("sun", "Dark") : i == SUN_DOWN ? "-" : i == SUN_UP ? "+" : i == SUN_FULL ? trc("sun", "Full") : (snprintf(b, sizeof(b), "%d", sunLevel), b);
		cv_label(t.x + t.w / 2, t.y + t.h / 2, true, txt, ink, t.w - 4);
	}
}

/* A tap on the Sun row: true if it was there (it then doesn't open the menu). */
static bool sun_tap(int s, int x, int y) {
	if (!sunHere || ctlProf || !barOpen || s != ui_touch_screen()) return false;
	SDL_Point pt = { x, y };
	SDL_Rect br = bar_rect_g();
	SDL_Rect all = bar_to_screen(s, (SDL_Rect) { br.x, br.y + 3, br.w - 14, BAR_PICK_H - 2 }); /* (the pin is in the corner) */
	if (!SDL_PointInRect(&pt, &all)) return false;
	for (int i = 0; i < SUN_TILES; ++i) {
		SDL_Rect t = bar_to_screen(s, sun_tile_g(i, NULL, NULL));
		if (i == SUN_LEVEL || !SDL_PointInRect(&pt, &t)) continue;
		int was = sunLevel;
		sun_set(i == SUN_DARK ? 0 : i == SUN_FULL ? 10 : sunLevel + (i == SUN_UP ? 1 : -1));
		if (sunLevel != was) {
			sun_save();
			if (debug) fprintf(stderr, "frame %llu: sun %d\n", (unsigned long long) sec.frame, sunLevel);
		}
	}
	return true;
}

static void save_thumbs(void) {
	/* the picture as the game screen shows it (GB-13): a Game Boy game's own size or border too */
	int shotPitch;
	const uint32_t* shotPx = game_tex_px(emu_fb(&emu), GBA_W, &shotPitch);
	SDL_Surface* s = SDL_CreateRGBSurfaceWithFormatFrom((void*) shotPx, game_tex_w(), game_tex_h(), 32, shotPitch, SDL_PIXELFORMAT_XBGR8888);
	if (s) {
		SDL_SaveBMP(s, gp.thumb);
		SDL_FreeSurface(s);
	}
	const uint32_t* still = sec.stillValid ? sec.stillPx : sec.mapRes.frames[0];
	if (sec.mapShownIdx >= 0 && still) {
		s = SDL_CreateRGBSurfaceWithFormatFrom((void*) still, sec.mapW, sec.mapH, 32, sec.mapW * 4, SDL_PIXELFORMAT_XBGR8888);
		if (s) {
			SDL_SaveBMP(s, gp.mapThumb);
			SDL_FreeSurface(s);
		}
	}
}


/* (the second screen kept with save states: second.c, second_state_save / _load) */
/* a slot or the automatic state in RetroArch's folder (shared with it: issue #39) */
static bool state_is_retroarch(const char* path) {
	size_t n = strlen(gp.raDir);
	return n && !strncmp(path, gp.raDir, n) && path[n] == '/';
}
/* RetroArch's thumbnail beside a state (<state>.png, for its menu): the
 * game's picture as it is now, as the game screen shows it (GB-13) */
static bool slot_path_is(const char* path);
static void state_thumbnail(const char* path) {
	int w = game_tex_w(), h = game_tex_h(), pitch = game_tex_pitch();
	uint8_t* px = malloc((size_t) w * h * 4);
	if (!px) return;
	const uint8_t* src = (const uint8_t*) game_tex_px(emu_fb(&emu), GBA_W, &pitch);
	for (int y = 0; y < h; ++y) memcpy(px + (size_t) y * w * 4, src + (size_t) y * pitch, (size_t) w * 4); /* (bytes R, G, B, X) */
	for (size_t i = 0; i < (size_t) w * h; ++i) px[i * 4 + 3] = 255;
	char png[1100], tmp[1110];
	snprintf(png, sizeof(png), "%s.png", path);
	snprintf(tmp, sizeof(tmp), "%s.tmp.png", path);
	if (!stbi_write_png(tmp, w, h, 4, px, w * 4) || rename(tmp, png) != 0) {
		remove(tmp);
		fprintf(stderr, "save state: no thumbnail %s\n", png);
	}
	free(px);
}
/* A state the save-state grids show: a slot, the quick or the auto state */
static bool state_in_grid(const char* path) {
	return slot_path_is(path) || !strcmp(path, gp.quick) || !strcmp(path, gp.autoState) || !strcmp(path, gp.autoPrev);
}
/* One of those loaded with no picture beside it (copied here, or saved by a version that made none) gets it from the
 * first frame after the load (GEN-35) */
static char thumbWanted[1100];
static void state_thumbnail_step(void) {
	if (!thumbWanted[0]) return;
	state_thumbnail(thumbWanted);
	thumbWanted[0] = 0;
}
static bool state_file_save(const char* path) {
	size_t n;
	void* blob = second_state_save(&n);
	bool ra = state_is_retroarch(path);
	StateFormat fmt = !ra ? STATE_FORMAT_MGBA : gp.raCompress ? STATE_FORMAT_RETROARCH_RZIP : STATE_FORMAT_RETROARCH;
	if (ra) mkdirs(gp.raDir);
	bool ok = emu_state_save_file_as(&emu, path, blob, blob ? n : 0, fmt);
	free(blob);
	if (ok && (ra || state_in_grid(path))) state_thumbnail(path); /* (RetroArch's menu, and the save-state grids' pictures: the pause menu's, Game options') */
	return ok;
}
/* (a loaded state's second-screen block: second.c second_state_loaded, put
 * back by second_frame_start) */

/* Save states, with the RetroAchievements progress beside them (<state>.ra;
 * for one in RetroArch's folder, in GBA DS's own: <state_dir>/retroarch/) */
static const char* state_ra_side(const char* path) {
	static char side[1200];
	if (!state_is_retroarch(path)) return path;
	snprintf(side, sizeof(side), "%s/retroarch", cfg->stateDir);
	mkdirs(side);
	snprintf(side, sizeof(side), "%s/retroarch/%s", cfg->stateDir, strrchr(path, '/') + 1);
	return side;
}
static bool state_save(const char* path) {
	bool ok = state_file_save(path);
	if (ok) ra_state_saved(state_ra_side(path));
	return ok;
}

/* GEN-9: a state saved with another ROM than the one playing (other
 * patches, none, another dump) still loads, with a note */
static bool stateWarned; /* (the last load's note is up: callers' "loaded" notes wait) */
static bool stateNoCheck;
static void state_rom_check(const char* path) {
	uint32_t crc;
	stateWarned = false;
	if (!emu_state_file_rom_crc(path, &crc) || crc == emu.romCrc) return;
	const char* name = NULL;
	DumpKind k = profile_dump(emu.gameCode, crc, &name);
	char what[300];
	bool patched = emu.patch == PATCH_APPLIED || emu.patch == PATCH_PARTIAL;
	if (patched && crc == emu.fileCrc) snprintf(what, sizeof(what), tr("without the patches on"));
	else if (name && (k == DUMP_MOD || k == DUMP_MOD_TESTED)) snprintf(what, sizeof(what), tr("with %s"), name);
	else if (name) {
		/* (an official dump: the unchanged game, if this one's changed) */
		DumpKind now = profile_dump(emu.gameCode, emu.romCrc, NULL);
		bool changed = patched || now == DUMP_MOD || now == DUMP_MOD_TESTED || now == DUMP_MODIFIED;
		snprintf(what, sizeof(what), changed ? tr("with the unchanged game (%s)"): tr("with another copy of the game (%s)"), name);
	}
	else snprintf(what, sizeof(what), tr("with another version of the game (other patches, or another ROM)"));
	fprintf(stderr, "load state: %s was saved %s (ROM CRC32 %08x, playing %08x)\n", path, what, crc, emu.romCrc);
	ui_osd_long("This state was saved %s, so it may not work", what);
	stateWarned = true;
}

static StateFileKind stateLoadKind; /* (what the last state_load found: why it failed) */
static BiosRefusal stateLoadBios;   /* (and whether it was the GBA BIOS, issue #78) */
static bool state_load(const char* path) {
	ww_state_loaded(); /* (WWT-2: Gyro mode again, the dial at rest) */
	if (ra_hardcore()) {
		/* (RetroAchievements hardcore: no state loads, whichever way it was asked for) */
		fprintf(stderr, "load state: %s: refused in hardcore mode\n", path);
		stateLoadKind = STATE_FILE_NONE;
		stateLoadBios = BIOS_REFUSAL_NONE;
		ui_osd("Not in hardcore mode (achievements)"); /* (the pause menu's words) */
		return false;
	}
	bool fromGbads = false;
	stateLoadKind = emu_state_file_kind(&emu, path, &fromGbads);
	bool ok = emu_state_load_file(&emu, path);
	stateLoadBios = ok ? BIOS_REFUSAL_NONE : emu_state_file_bios_refusal(&emu, path);
	{
		static const char* const kinds[] = { "no file", "GBA DS's / mGBA's", "RetroArch's", "another emulator's", "unreadable" };
		fprintf(stderr, "load state: %s: %s (%s%s)\n", path, ok ? "loaded" : "not loaded", kinds[stateLoadKind],
		        stateLoadKind == STATE_FILE_RETROARCH ? (fromGbads ? ", saved by GBA DS" : ", saved by RetroArch") : "");
		if (stateLoadBios != BIOS_REFUSAL_NONE)
			fprintf(stderr, "load state: refused by mGBA: %s\n", stateLoadBios == BIOS_REFUSAL_STATE_HAS_BIOS
			                                                         ? "saved inside the GBA BIOS, which this game isn't run with"
			                                                         : "saved without the GBA BIOS, and this game runs with it");
	}
	stateWarned = false;
	if (ok && !stateNoCheck) state_rom_check(path);
	if (ok) {
		/* (saved by RetroArch over one of GBA DS's: the progress kept with
		 * that one is another moment's, so achievements start over) */
		const char* side = state_ra_side(path);
		if (side != path && !fromGbads) {
			char ra[1210];
			snprintf(ra, sizeof(ra), "%s.ra", side);
			remove(ra);
		}
		ra_state_loaded(side);
	}
	if (ok) bug_reset();
	if (ok && !strcmp(path, gp.autoState)) snprintf(autoOwn, sizeof(autoOwn), "%s", path); /* (carrying on from it: GEN-40) */
	if (ok) record_note("state loaded"), record_note(path);
	if (ok) second_trace_state_file(path); /* (tests: the module's trace keeps the file, when it's on) */
	if (ok) {
		/* (second.c: the second screen kept with it, put back at the next frame; the HUD's pictures from before dropped) */
		size_t n = 0;
		uint8_t* block = emu_state_file_get_extra(&emu, path, &n);
		second_state_loaded(block, n);
	}
	if (ok) aheadReady = false; /* a frame emulated before the load: emulate afresh */
	thumbWanted[0] = 0;
	if (ok && state_in_grid(path)) {
		char png[1110];
		snprintf(png, sizeof(png), "%s.png", path);
		if (!file_exists(png)) snprintf(thumbWanted, sizeof(thumbWanted), "%s", path);
	}
	return ok;
}

/* the quick bar's and the hotkey's word for a load that failed */
static const char* load_failed_osd(void) {
	/* (N_: ui_osd translates its format; without the marks they never reached the .pot) */
	if (stateLoadBios == BIOS_REFUSAL_STATE_HAS_BIOS) return N_("Saved with a GBA BIOS. See Settings > System > GBA BIOS.");
	if (stateLoadBios == BIOS_REFUSAL_CORE_HAS_BIOS) return N_("Saved without a GBA BIOS. Turn yours off in Settings > System.");
	return N_("Load failed.");
}

/* The wide view (docs/WIDESCREEN.md, "The wide web player"): a ratio forced on
 * whatever game, from GBADS_WIDE at the start or the wide web player's choice
 * (web_wide) while it runs, applied between frames (wide_force_apply); 0: none
 * (a widescreen patch's own marker counts again from the next start). */
static int wideForceNum, wideForceDen;
static bool wideForceFromPage; /* (web_wide was called: the page's choice, not GBADS_WIDE) */
static bool gameTexAll; /* (below) */
static bool wideForcePending;
static void wide_force_apply(void) {
	if (!wideForcePending) return;
	wideForcePending = false;
	EmuWide w;
	bool ok = wideForceNum > 0 && emu_wide_ratio(wideForceNum, wideForceDen, &w);
	if (!emu_wide_set(&emu, ok ? &w : NULL)) return;
	/* the game's pictures at the new size */
	for (int i = 0; i < nViews; ++i) {
		if (gameTex[i]) SDL_DestroyTexture(gameTex[i]);
		gameTex[i] = SDL_CreateTexture(views[i].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, game_tex_w(), game_tex_h());
		if (gameTex[i]) SDL_SetTextureBlendMode(gameTex[i], SDL_BLENDMODE_NONE);
	}
	gameTexAll = true;
}

#ifdef __wasi__
/* the wide web player's ratio (num:den; 0:0 off), from the next frame and for every game after */
__attribute__((export_name("web_wide"))) void web_wide(int num, int den) {
	wideForceNum = num > 0 && den > 0 ? num : 0;
	wideForceDen = wideForceNum ? den : 0;
	wideForceFromPage = wideForcePending = true;
}

/* State Saver's GBA DS tab: states saved and loaded from the page, between frames */
static bool webPlaying;
__attribute__((export_name("web_save_state"))) int web_save_state(const char* path) {
	return webPlaying && state_save(path);
}
__attribute__((export_name("web_load_state"))) int web_load_state(const char* path) {
	return webPlaying && state_load(path);
}
#endif

/* ---------------------------------------------------------------- bug reports (GEN-34)
 *
 * The quick bar's bug button: <asset_dir>/bug-reports/GAME-DATE_TIME.zip
 * holding the game now (GAME-DATE_TIME.state), 10 seconds before
 * (...-rewound.state) and every key the game got in between
 * (...-keys.txt: the presses and lifts to read, then the same as a
 * harness script that plays it back from the rewound state, exactly), and
 * what the screens showed (...-screens.png). With them, under the names
 * they have in GBA DS's folder, copies of the log, the settings and the
 * game's own files (bug_extras). */

/* README.txt in the bug-reports folder: how to send a report (written with
 * the first report, if it isn't there; replaced when the text changes) */
static const char bugReadme[] =
	"GBA DS bug reports\n"
	"==================\n"
	"\n"
	"Each zip in this folder is one bug report, saved by the quick bar's bug\n"
	"button or by Submit a Bug Report in the pause menu (Extras), after a\n"
	"note you can type (or skip) while the game waits. It holds:\n"
	"\n"
	"  - GAME-DATE.state           the game at the moment you made the report\n"
	"  - GAME-DATE-rewound.state   the game about 10 seconds before\n"
	"  - GAME-DATE-keys.txt        every button you pressed in between\n"
	"  - GAME-DATE-screens.png     what both screens showed\n"
	"  - GAME-DATE-info.txt        your note (if you typed one), your device,\n"
	"                              system, screens and settings, the end of\n"
	"                              GBA DS's log, and a list of these files\n"
	"\n"
	"and copies of these files, where you have them:\n"
	"\n"
	"  - gba-ds.log                the log of this run (launch.log too on\n"
	"                              Android)\n"
	"  - gba-ds-crash.log          the log of the last run that crashed or was\n"
	"                              cut off, if there was one (log-prev.txt,\n"
	"                              the run before, on the 3DS)\n"
	"  - gba-ds.cfg, data-folder.cfg and states/*.cfg\n"
	"                              GBA DS's settings and this game's own\n"
	"  - states/GAME.cheats, states/GAME.patches, cheats/\n"
	"                              which cheats and patches are on, and this\n"
	"                              game's cheat files\n"
	"  - states/controllers.txt, states/keys.txt\n"
	"                              buttons set with Map Buttons\n"
	"  - saves/                    this game's battery save\n"
	"  - recordings/               test builds only: the buttons pressed since\n"
	"                              the game started\n"
	"\n"
	"In the pinball games' two-screen view, also the two extra copies'\n"
	"pictures (GAME-DATE-tall.png), the view's last 10 seconds\n"
	"(GAME-DATE-tall.txt) and the copies themselves (GAME-DATE-copy0.state,\n"
	"-copy1.state).\n"
	"\n"
	"With these, the problem can be played back exactly as it happened.\n"
	"\n"
	"Your game itself (the ROM) is not in the report. Passwords and sign-in\n"
	"tokens are taken out of the log and the settings. File and folder names\n"
	"and your RetroAchievements user name can be in them. Anyone can read\n"
	"what you attach to an issue on GitHub, so look through the zip first if\n"
	"that matters to you.\n"
	"\n"
	"\n"
	"How to send a report\n"
	"--------------------\n"
	"\n"
	"1. Make the report right after the problem shows (it keeps only the\n"
	"   last 10 seconds or so). If it takes a while to happen, make one\n"
	"   while it's on the screen. After loading a state, rewinding or\n"
	"   restarting, play on for 10 seconds before making one.\n"
	"2. Copy the zip from this folder to a computer or phone.\n"
	"3. Open a new issue on GitHub:\n"
	"   https://github.com/kyannon/gba-ds/issues/new\n"
	"   (you need a free GitHub account).\n"
	"4. Give it a short title: the game and what's wrong, for example\n"
	"   \"F-Zero: GP Legend: the course map flickers\".\n"
	"5. Drag the zip into the description box to attach it.\n"
	"6. Write what's below, then press Create.\n"
	"\n"
	"\n"
	"What to write\n"
	"-------------\n"
	"\n"
	"  - The game and its release (USA, Europe, Japan...), if it isn't in\n"
	"    the title.\n"
	"  - What you were doing: where you were in the game (a level, a race,\n"
	"    a menu, a battle) and what you pressed.\n"
	"  - What happened, on which screen (the game screen or the second one).\n"
	"  - What you expected to see instead. For the second screen, say what\n"
	"    you'd like it to show there and when.\n"
	"  - Whether it happens every time, and how to make it happen again.\n"
	"  - A photo of the device, if what you see isn't in the report's\n"
	"    screens.png (a flicker, a wrong color, a menu).\n"
	"\n"
	"If GBA DS crashed: start it again, open any game and make a report. The\n"
	"report has the log of the run that crashed. In your note, say what you\n"
	"were doing when it crashed.\n"
	"\n"
	"If GBA DS won't start, or no game loads (so there's no way to make a\n"
	"report), attach gba-ds.log and, if it's there, gba-ds-crash.log instead:\n"
	"they're in the GBA DS folder, next to this bug-reports folder. Say which\n"
	"system you use (ROCKNIX, BananaOS, Anbernic's own system, Android) and\n"
	"which device.\n"
	"\n"
	"Please don't attach game ROMs or BIOS files.\n";

static void write_bug_readme(const char* dir) {
	char path[1200];
	snprintf(path, sizeof(path), "%s/README.txt", dir);
	FILE* f = fopen(path, "rb");
	if (f) {
		static char old[sizeof(bugReadme) + 1];
		size_t n = fread(old, 1, sizeof(old), f);
		fclose(f);
		if (n == sizeof(bugReadme) - 1 && !memcmp(old, bugReadme, n)) return;
	}
	f = fopen(path, "wb");
	if (!f) return;
	fwrite(bugReadme, 1, sizeof(bugReadme) - 1, f);
	fclose(f);
}

static uint32_t crc32_of(const uint8_t* p, size_t n) {
	static uint32_t table[256];
	if (!table[1]) {
		for (uint32_t i = 0; i < 256; ++i) {
			uint32_t c = i;
			for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
			table[i] = c;
		}
	}
	uint32_t c = 0xFFFFFFFFu;
	for (size_t i = 0; i < n; ++i) c = table[(c ^ p[i]) & 0xFF] ^ (c >> 8);
	return c ^ 0xFFFFFFFFu;
}

static void put16(FILE* f, unsigned v) {
	fputc(v & 0xFF, f), fputc((v >> 8) & 0xFF, f);
}
static void put32(FILE* f, uint32_t v) {
	put16(f, v & 0xFFFF), put16(f, v >> 16);
}

#define BUG_OWN 9    /* the files a report makes itself */
#define BUG_FILES 48 /* with the copies (bug_extras) */

/* A .zip of n files, stored (states don't shrink much, and it needs no zlib). */
static bool zip_write(const char* path, const char* const* names, uint8_t* const* data, const size_t* sizes, int n) {
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	time_t now = time(NULL);
	struct tm tm;
	localtime_r(&now, &tm);
	unsigned dosTime = (tm.tm_hour << 11) | (tm.tm_min << 5) | (tm.tm_sec / 2);
	unsigned dosDate = ((tm.tm_year - 80) << 9) | ((tm.tm_mon + 1) << 5) | tm.tm_mday;
	uint32_t offs[BUG_FILES], crcs[BUG_FILES];
	if (n > BUG_FILES) n = BUG_FILES;
	for (int i = 0; i < n; ++i) {
		offs[i] = (uint32_t) ftell(f);
		crcs[i] = crc32_of(data[i], sizes[i]);
		put32(f, 0x04034b50), put16(f, 20), put16(f, 0x0800), put16(f, 0), put16(f, dosTime), put16(f, dosDate);
		put32(f, crcs[i]), put32(f, (uint32_t) sizes[i]), put32(f, (uint32_t) sizes[i]);
		put16(f, (unsigned) strlen(names[i])), put16(f, 0);
		fwrite(names[i], 1, strlen(names[i]), f);
		fwrite(data[i], 1, sizes[i], f);
	}
	uint32_t cd = (uint32_t) ftell(f);
	for (int i = 0; i < n; ++i) {
		put32(f, 0x02014b50), put16(f, 20), put16(f, 20), put16(f, 0x0800), put16(f, 0), put16(f, dosTime), put16(f, dosDate);
		put32(f, crcs[i]), put32(f, (uint32_t) sizes[i]), put32(f, (uint32_t) sizes[i]);
		put16(f, (unsigned) strlen(names[i])), put16(f, 0), put16(f, 0), put16(f, 0), put16(f, 0), put32(f, 0), put32(f, offs[i]);
		fwrite(names[i], 1, strlen(names[i]), f);
	}
	uint32_t cdEnd = (uint32_t) ftell(f);
	put32(f, 0x06054b50), put16(f, 0), put16(f, 0), put16(f, n), put16(f, n), put32(f, cdEnd - cd), put32(f, cd), put16(f, 0);
	bool ok = !ferror(f);
	return fclose(f) == 0 && ok;
}

static uint8_t* read_whole(const char* path, size_t* size) {
	FILE* f = fopen(path, "rb");
	if (!f) return NULL;
	fseek(f, 0, SEEK_END);
	long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	uint8_t* b = n > 0 ? malloc(n) : NULL;
	if (b && fread(b, 1, n, f) != (size_t) n) free(b), b = NULL;
	fclose(f);
	*size = b ? (size_t) n : 0;
	return b;
}

static void keys_name(char* out, size_t size, unsigned k) {
	static const char* const names[10] = { "A", "B", "SELECT", "START", "RIGHT", "LEFT", "UP", "DOWN", "R", "L" };
	out[0] = 0;
	for (int i = 0; i < 10; ++i) {
		if (k & (1u << i)) snprintf(out + strlen(out), size - strlen(out), "%s%s", out[0] ? "+" : "", names[i]);
	}
	if (!out[0]) snprintf(out, size, "-");
}

typedef struct {
	char* s;
	size_t n, cap;
} Text;
static void text_add(Text* t, const char* fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	char line[512];
	int k = vsnprintf(line, sizeof(line), fmt, ap);
	va_end(ap);
	if (k < 0) return;
	if ((size_t) k >= sizeof(line)) k = sizeof(line) - 1;
	if (t->n + k + 1 > t->cap) {
		size_t cap = (t->cap ? t->cap * 2 : 16384) + k;
		char* s = realloc(t->s, cap);
		if (!s) return;
		t->s = s, t->cap = cap;
	}
	memcpy(t->s + t->n, line, k + 1);
	t->n += k;
}

/* the first line of a small file, or "" */
static void read_line(const char* path, char* out, size_t size) {
	out[0] = 0;
	FILE* f = fopen(path, "r");
	if (!f) return;
	if (fgets(out, (int) size, f)) out[strcspn(out, "\r\n")] = 0;
	fclose(f);
}

/* the app's folder, as main.c finds it (GBADS_HOME when run from a copy), or "" */
static void app_dir(char* out, size_t size) {
	out[0] = 0;
#ifdef __ANDROID__
	if (android_home()) snprintf(out, size, "%s", android_home());
#else
	const char* home = getenv("GBADS_HOME");
	if (home && home[0]) {
		snprintf(out, size, "%s", home);
		return;
	}
	ssize_t n = readlink("/proc/self/exe", out, size - 1);
	out[n > 0 ? n : 0] = 0;
	char* slash = strrchr(out, '/');
	if (slash) *slash = 0;
	else out[0] = 0;
#endif
}

/* a line that may hold a password or a sign-in token (in any case) */
static bool line_private(const char* p, size_t n) {
	static const char* const words[] = { "password", "token" };
	for (int w = 0; w < 2; ++w) {
		size_t k = strlen(words[w]);
		for (size_t i = 0; i + k <= n; ++i)
			if (!strncasecmp(p + i, words[w], k)) return true;
	}
	return false;
}

static void log_flush(void) {
#ifdef __3DS__
	host_log_flush();
#else
	fflush(stderr);
#endif
}

/* where the log (stderr) is being written, or "" */
static void log_path(char* out, size_t size) {
	out[0] = 0;
#ifdef __ANDROID__
	if (android_home()) snprintf(out, size, "%s/gba-ds.log", android_home());
#elif defined(__3DS__)
	char dir[1024];
	app_dir(dir, sizeof(dir));
	snprintf(out, size, "%s/log.txt", dir); /* (host.c's name for it) */
#else
	struct stat st;
	if (fstat(2, &st) == 0 && S_ISREG(st.st_mode)) {
		ssize_t n = readlink("/proc/self/fd/2", out, size - 1);
		out[n > 0 ? n : 0] = 0;
		if (out[0]) return;
	}
	/* launch.sh hands the output to `cat >> gba-ds.log` through a pipe (so the game never waits on the
	 * card): the log is then gba-ds.log in the app's folder */
	char dir[1024];
	app_dir(dir, sizeof(dir));
	if (!dir[0]) return;
	snprintf(out, size, "%s/gba-ds.log", dir);
	if (stat(out, &st) != 0 || !S_ISREG(st.st_mode)) out[0] = 0;
#endif
}

/* The report's -info.txt: the device and system, GBA DS's settings, the
 * game and the end of the log (without lines about passwords or tokens). */
static void bug_info(Text* t, const char* date, uint64_t back) {
#ifdef GBADS_VERSION
	text_add(t, "GBA DS %s bug report, %s\n\n", GBADS_VERSION, date);
#endif
	text_add(t, "== Device\n");
	char line[256];
#ifdef __ANDROID__
	char v[PROP_VALUE_MAX];
	__system_property_get("ro.product.manufacturer", v);
	text_add(t, "Device: %s", v);
	__system_property_get("ro.product.model", v);
	text_add(t, " %s\n", v);
	/* (GammaOS gives its own name as the model: HW-19) */
	text_add(t, "Known as: %s\n", ui_device_name() ? ui_device_name() : "?");
	static const char* const hwProps[] = { "ro.product.vendor.model", "ro.product.odm.model", "ro.soc.model", "ro.board.platform" };
	for (size_t i = 0; i < sizeof(hwProps) / sizeof(hwProps[0]); ++i) {
		v[0] = 0;
		__system_property_get(hwProps[i], v);
		text_add(t, "%s: %s\n", hwProps[i], v[0] ? v : "(not set)");
	}
	__system_property_get("ro.build.version.release", v);
	text_add(t, "Android %s", v);
	__system_property_get("ro.build.version.sdk", v);
	text_add(t, " (API %s)\n", v);
	__system_property_get("ro.build.display.id", v);
	text_add(t, "Build: %s\n", v);
#else
	read_line("/sys/firmware/devicetree/base/model", line, sizeof(line));
	if (line[0]) text_add(t, "Device: %s\n", line);
	FILE* f = fopen("/etc/os-release", "r");
	while (f && fgets(line, sizeof(line), f)) {
		if (!strncmp(line, "PRETTY_NAME=", 12) || !strncmp(line, "VERSION=", 8) || !strncmp(line, "BUILD_ID=", 9)) text_add(t, "os-release %s", line);
	}
	if (f) fclose(f);
	if (file_exists("/etc/banana")) text_add(t, "BananaOS (/etc/banana)\n");
#endif
	struct utsname u;
	if (uname(&u) == 0) text_add(t, "Kernel: %s %s %s\n", u.sysname, u.release, u.machine);
	text_add(t, "SDL video %s, audio %s\n", SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "?",
	         SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?");
	for (int i = 0; i < nScreens; ++i) {
		text_add(t, "Screen %d: %dx%d%s%s\n", i, screens[i].rect.w, screens[i].rect.h, i == ui_touch_screen() ? ", touch" : "",
		         i == game_screen() ? ", game" : "");
	}
	int pct = battery_percent();
	if (pct >= 0) text_add(t, "Battery: %d%%\n", pct);

	text_add(t, "\n== Game\n");
	const MapProfile* prof = profile_find(sec.subCode);
	text_add(t, "ROM: %s (%s%s%s), %s\n", gp.base, emu.gameCode, strcmp(sec.subCode, emu.gameCode) ? ", playing " : "",
	         strcmp(sec.subCode, emu.gameCode) ? sec.subCode : "", prof ? profile_title(sec.subCode) : "no profile");
	{
		char d[640];
		text_add(t, "ROM dump: %s\n", dump_text(d, sizeof(d)));
	}
	text_add(t, "Running %.1f minutes (%llu frames), %.1f FPS (%.0f%%) when the report was made\n", SDL_GetTicks() / 60000.0,
	         (unsigned long long) sec.frame, fps, speedPct);
	text_add(t, "Second screen: %s\n", hud.combatOn ? "logo (a fight)" : hud.hudShown ? "HUD" : sec.mapShownIdx >= 0 ? "map / status picture" : sec.logoOnly ? "logo (logo-only game)" : "logo");
	if (sec.mc) {
		const char* why = NULL;
		int fails = mapcap_failures(sec.mc, &why);
		if (fails) text_add(t, "Last capture: failed (%d in a row): %s\n", fails, why ? why : "?");
		else text_add(t, "Last capture: ok\n");
	}
	text_add(t, "Controls: %s. Cheats on: %d. RetroAchievements: %s\n", ctlProf ? ctl_name(ctlMode) : "GBA", cheats_on(&cheats),
	         ra_enabled() ? "signed in" : "off");
	if (sunHere) text_add(t, "Sun: %d of 10\n", sunLevel);
	{
		char rn[400];
		uint64_t rf;
		if (record_place(rn, sizeof(rn), &rf)) text_add(t, "Recording: recordings/%s, frame %llu\n", rn, (unsigned long long) rf);
	}
	text_add(t, "The rewound state is %llu frames before the other\n", (unsigned long long) back);
	/* (issue #39: slots 0-9 and the resume point shared with RetroArch, and where) */
	if (gp.raDir[0])
		text_add(t, "Save states: shared with RetroArch in %s (%s, %s); slot %d\n", gp.raDir, cfg->raStateDir[0] ? "chosen by hand" : "from its settings",
		         gp.raCompress ? "compressed" : "uncompressed", stateSlot);
	else
		text_add(t, "Save states: GBA DS's own%s; slot %d\n", !strcmp(cfg->stateFolder, "retroarch") ? " (shared with RetroArch, but its folder wasn't found)" : "",
		         stateSlot);

	text_add(t, "\n== Settings\n");
	text_add(t, "layout %s, swap %d, scale %s, map_scale %s, shader %s, color_correction %d, lcd_ghosting %d, smooth %d, overlays %d (screens %d, logo %d, %s / %s), border_color %s\n", cfg->layout,
	         cfg->swap, cfg->scale, cfg->mapScaleSet, shaderNames[cfg->shader], cfg->colorCorrection, cfg->ghosting, cfg->filter, cfg->overlayMode, cfg->overlays, cfg->bezelLogo, cfg->bezelInner, cfg->bezelOuter, cfg->borderColor);
	text_add(t, "map %d, map_interval %d, pinball_live %d, toggle %d, auto_rotate %d, toggle_button %s\n", cfg->map, cfg->mapInterval, cfg->tallLive,
	         cfg->toggle, cfg->autoRotate, cfg->toggleButton);
	text_add(t, "rumble_strength %d, game_boy_player %d (this run: %d, %s)\n", cfg->rumbleStrength, cfg->gbp, emu_gbp, emu_gbp_found(&emu) ? "found by the game" : "not found by the game");
	text_add(t, "logo_folder %s, custom_logos %s; logo: %s\n", cfg->logoFolder[0] ? cfg->logoFolder : "(not set)",
	         cfg->customLogos == CL_OFF ? "off" : cfg->customLogos == CL_FULL ? "full" : "pixelated", ui_logo_note());
	text_add(t, "frame_buffer %d, match_display %d, vsync %d, audio_latency %d, rewind %d (%d s), fast_forward %d, ff_speed %d, ff_mute %d\n", cfg->frameBuffer,
	         cfg->matchDisplay, cfg->vsync, cfg->audioLatency, cfg->rewind, cfg->rewindSeconds, cfg->fastForward, cfg->ffSpeed, cfg->ffMute);
	text_add(t, "hotkey %s, menu_combo %s, home_button %d, ab_swap %d, touch_map %s, touch_screen %s\n", cfg->hotkey, cfg->menuCombo,
	         cfg->homeButton, cfg->abSwap, cfg->touchMap, cfg->touchScreen);
	text_add(t, "hotkeys: %s +", hotkeyBtnNames[hkMod]);
	for (int i = 0; i < HK_COUNT; ++i) text_add(t, " %s %s%s", hotkeyNames[i], hkBtn[i] >= 0 ? hotkeyBtnNames[hkBtn[i]] : "none", i + 1 < HK_COUNT ? "," : "\n");
	text_add(t, "save_on_quit %d, auto_load %d, quick_bar_pinned %d\n", cfg->autoSave, cfg->autoLoad, cfg->barPinned);
	text_add(t, "buttons (this game): %s%s\n", fb_describe(), fbSet ? "" : " (the default)");

	char lp[1024];
	log_path(lp, sizeof(lp));
	text_add(t, "\n== The end of the log%s%s\n", lp[0] ? ", " : " (not found)", lp);
	log_flush();
	FILE* lf = lp[0] ? fopen(lp, "rb") : NULL;
	if (!lf) return;
	fseek(lf, 0, SEEK_END);
	long n = ftell(lf), keep = 48 * 1024;
	fseek(lf, n > keep ? n - keep : 0, SEEK_SET);
	/* whole lines, however long: a line is left out by what it says anywhere in it (fgets' 1 KB
	 * pieces let the rest of a long line about a token through) */
	char* big = NULL;
	size_t bigCap = 0;
	if (n > keep && getline(&big, &bigCap, lf) < 0) n = 0; /* (from the next whole line; nothing after it: none) */
	while (getline(&big, &bigCap, lf) > 0) {
		if (line_private(big, strlen(big))) continue;
		text_add(t, "%s", big);
	}
	free(big);
	fclose(lf);
}

/* Writes the report; out gets its file name (or why it failed). */
/* a report's files, gathered when the button was pressed, until it's zipped (bug_finish) */
static struct {
	bool pending;
	int nf;
	uint64_t back;
	char names[BUG_OWN][340], paths[BUG_OWN][1500], zip[1500], base[300];
	char rec[1500]; /* a dev build's recording, by its path: closed already if the game ends before the note does */
} bugPend;

static bool shotPending; /* (below: a screenshot is due, so draw_osd draws nothing) */
static void draw_game(void);

static bool bug_report(char* out, size_t outSize) {
	if (bugPend.pending) {
		char o[200];
		bug_finish("", o, sizeof(o)); /* (one still waiting for its note: saved as it is) */
	}
	/* the state closest to 10 seconds back (the oldest there is, if the log's younger) */
	int pick = -1;
	for (int i = 0; i < BUG_SNAPS; ++i) {
		if (!bugSnap[i].have) continue;
		if (pick < 0) {
			pick = i;
			continue;
		}
		bool fits = bugSnap[i].frame + BUG_BACK <= bugFrame, pickFits = bugSnap[pick].frame + BUG_BACK <= bugFrame;
		if (fits && (!pickFits || bugSnap[i].frame > bugSnap[pick].frame)) pick = i;
		else if (!fits && !pickFits && bugSnap[i].frame < bugSnap[pick].frame) pick = i;
	}
	if (pick < 0 || bugFrame - bugSnap[pick].frame >= BUG_LOG) {
		snprintf(out, outSize, tr("Nothing to report yet."));
		return false;
	}
	uint64_t from = bugSnap[pick].frame, to = bugFrame;

	char dir[1100], stamp[32], base[300], name[4][340], tmp[4][1500], zip[1500];
	snprintf(dir, sizeof(dir), "%s/bug-reports", cfg->assetDir);
	mkdirs(dir);
	write_bug_readme(dir);
	time_t now = time(NULL);
	struct tm tm;
	localtime_r(&now, &tm);
	strftime(stamp, sizeof(stamp), "%Y-%m-%d_%H-%M-%S", &tm);
	/* (a name the harness reads as one word: no spaces) */
	snprintf(base, sizeof(base), "%s-%s", gp.base, stamp);
	for (char* c = base; *c; ++c) {
		if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || *c == '-' || *c == '_' || *c == '.')) *c = '_';
	}
	snprintf(name[0], sizeof(name[0]), "%s.state", base);
	snprintf(name[1], sizeof(name[1]), "%s-rewound.state", base);
	snprintf(name[2], sizeof(name[2]), "%s-keys.txt", base);
	snprintf(name[3], sizeof(name[3]), "%s-info.txt", base);
	for (int i = 0; i < 4; ++i) snprintf(tmp[i], sizeof(tmp[i]), "%s/%s", dir, name[i]);
	snprintf(zip, sizeof(zip), "%s/%s.zip", dir, base);

	/* the game now; then the state from back then, written the same way, and the game put back */
	bool ok = state_file_save(tmp[0]);
	size_t sz = emu_state_size(&emu);
	void* cur = malloc(sz);
	if (ok && cur && emu_state_save(&emu, cur)) {
		ok = emu_state_load(&emu, bugSnap[pick].st) && emu_state_save_file(&emu, tmp[1]);
		emu_state_load(&emu, cur);
	} else {
		ok = false;
	}
	free(cur);

	/* the keys: presses and lifts to read, then the frames to play back */
	Text t = { 0 };
	double fps60 = GBA_FPS;
	char date[64], k[64];
	strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", &tm);
#ifdef GBADS_VERSION
	const char* version = GBADS_VERSION;
#else
	const char* version = "?";
#endif
	text_add(&t, "# GBA DS bug report, %s\n", date);
	text_add(&t, "# GBA DS %s, %s (%s%s%s)\n", version, gp.base, emu.gameCode, strcmp(sec.subCode, emu.gameCode) ? ", playing " : "",
	         strcmp(sec.subCode, emu.gameCode) ? sec.subCode : "");
	text_add(&t, "# Controls: %s. Cheats on: %d.\n", ctlProf ? ctl_name(ctlMode) : "GBA", cheats_on(&cheats));
	text_add(&t, "# %s is the game %.1f seconds (%llu frames) before %s.\n", name[1], (to - from) / fps60,
	         (unsigned long long) (to - from), name[0]);
	text_add(&t, "# The keys the game got from then on (after GBA DS's button layouts), by frame:\n#\n");
	text_add(&t, "#  frame    time  event\n");
	unsigned prev = 0;
	uint64_t since[10] = { 0 };
	for (uint64_t f = from; f <= to; ++f) {
		unsigned cur = f < to ? bugKeys[f & (BUG_LOG - 1)] : prev; /* (at the end: the keys still held) */
		unsigned on = cur & ~prev, off = prev & ~cur;
		for (int b = 0; b < 10; ++b) {
			keys_name(k, sizeof(k), 1u << b);
			if (off & (1u << b)) {
				text_add(&t, "# %6llu %6.2fs  lift %s (held %llu frames)\n", (unsigned long long) (f - from), (f - from) / fps60, k,
				         (unsigned long long) (f - since[b]));
			}
		}
		for (int b = 0; b < 10; ++b) {
			keys_name(k, sizeof(k), 1u << b);
			if (on & (1u << b)) {
				text_add(&t, "# %6llu %6.2fs  %s %s\n", (unsigned long long) (f - from), (f - from) / fps60, f == from ? "already holding" : "press", k);
				since[b] = f;
			}
		}
		if (f < to && bugPoke[f & (BUG_LOG - 1)]) {
			text_add(&t, "# %6llu %6.2fs  camera pan %s (SNES layout, L / R)\n", (unsigned long long) (f - from), (f - from) / fps60,
			         bugPoke[f & (BUG_LOG - 1)] == 2 ? "left" : "right");
		}
		prev = cur;
	}
	for (int b = 0; b < 10; ++b) {
		if (prev & (1u << b)) {
			keys_name(k, sizeof(k), 1u << b);
			text_add(&t, "# %6llu %6.2fs  still holding %s (for %llu frames)\n", (unsigned long long) (to - from), (to - from) / fps60, k,
			         (unsigned long long) (to - since[b]));
		}
	}
	text_add(&t, "#\n# To play it back: build/host/harness ROM OUTDIR %s, run in the folder this\n", name[2]);
	text_add(&t, "# report was unzipped to; it ends where %s is.\n", name[0]);
	text_add(&t, "load ./%s\n", name[1]);
	for (uint64_t f = from; f < to;) {
		unsigned kf = bugKeys[f & (BUG_LOG - 1)];
		uint64_t e = f + 1;
		while (e < to && bugKeys[e & (BUG_LOG - 1)] == kf && !bugPoke[e & (BUG_LOG - 1)]) ++e;
		if (bugPoke[f & (BUG_LOG - 1)] && ctlProf) {
			text_add(&t, "poke 0x%08X 1 %u\n", (unsigned) ctlProf->controls.snes.pan, bugPoke[f & (BUG_LOG - 1)]);
		}
		keys_name(k, sizeof(k), kf);
		text_add(&t, "hold %s %llu\n", k, (unsigned long long) (e - f));
		f = e;
	}
	if (t.s) {
		FILE* f = fopen(tmp[2], "wb");
		if (!f || fwrite(t.s, 1, t.n, f) != t.n) ok = false;
		if (f) fclose(f);
	} else {
		ok = false;
	}
	free(t.s);

	/* the device, settings and log */
	Text info = { 0 };
	bug_info(&info, date, to - from);
	FILE* inf = info.s ? fopen(tmp[3], "wb") : NULL;
	if (!inf || fwrite(info.s, 1, info.n, inf) != info.n) ok = false;
	if (inf) fclose(inf);
	free(info.s);

	/* the live view (profile tall): the two screens as shown and each
	 * copy's own picture side by side (-tall.png), its last 10 seconds a
	 * line a frame (-tall.txt), and the copies now (-copyN.state) */
	int nf = 4;
	char xname[4][340], xtmp[4][1500];
	if (ok && tallLive && twinOpen) {
		snprintf(xname[0], sizeof(xname[0]), "%s-tall.png", base);
		snprintf(xname[1], sizeof(xname[1]), "%s-tall.txt", base);
		snprintf(xname[2], sizeof(xname[2]), "%s-copy0.state", base);
		snprintf(xname[3], sizeof(xname[3]), "%s-copy1.state", base);
		for (int i = 0; i < 4; ++i) snprintf(xtmp[i], sizeof(xtmp[i]), "%s/%s", dir, xname[i]);
		static uint32_t sheet[GBA_W * 3 * GBA_H * 2];
		for (int y = 0; y < 2 * GBA_H; ++y) {
			for (int x = 0; x < GBA_W; ++x) {
				uint32_t* row = &sheet[y * GBA_W * 3];
				row[x] = (y < GBA_H ? tallTop[y * GBA_W + x] : tallBot[(y - GBA_H) * GBA_W + x]) | 0xFF000000;
				row[GBA_W + x] = y < GBA_H ? twins[0].pic[y * GBA_W + x] | 0xFF000000 : 0xFF000000;
				row[2 * GBA_W + x] = y < GBA_H ? twins[1].pic[y * GBA_W + x] | 0xFF000000 : 0xFF000000;
			}
		}
		bool xok = stbi_write_png(xtmp[0], GBA_W * 3, GBA_H * 2, 4, sheet, GBA_W * 3 * 4) != 0;
		FILE* f = fopen(xtmp[1], "wb");
		if (f) {
			fprintf(f, "# GBA DS live view, the last %u frames (top/bottom screen and the copies' rows; twins.c update_tall)\n",
			        tallLogN < TALL_LOG ? tallLogN : TALL_LOG);
			for (unsigned i = tallLogN > TALL_LOG ? tallLogN - TALL_LOG : 0; i < tallLogN; ++i) fprintf(f, "%s\n", tallLog[i % TALL_LOG]);
			fclose(f);
		}
		xok = xok && f && emu_state_save_file(&twins[0].e, xtmp[2]) && emu_state_save_file(&twins[1].e, xtmp[3]);
		if (xok) nf = 8;
		else for (int i = 0; i < 4; ++i) remove(xtmp[i]);
	}

	/* kept for bug_finish, which zips them with the player's note */
	const char* names[BUG_OWN] = { name[0], name[1], name[2], name[3], xname[0], xname[1], xname[2], xname[3] };
	const char* paths[BUG_OWN] = { tmp[0], tmp[1], tmp[2], tmp[3], xtmp[0], xtmp[1], xtmp[2], xtmp[3] };

#ifndef __3DS__ /* (HW-18: no screenshots there) */
	/* what the screens show, bezels and all, without the menu, the quick bar or a message: drawn again, read back
	 * and never shown (the next frame starts with ui_clear, as this one does) */
	char sname[340], stmp[1500];
	snprintf(sname, sizeof(sname), "%s-screens.png", base);
	snprintf(stmp, sizeof(stmp), "%s/%s", dir, sname);
	if (ok) {
		bool shotWas = shotPending;
		shotPending = true; /* (draw_osd: no message in it) */
		ui_clear();
		draw_game();
		shotPending = shotWas;
		if (ui_screenshot_stacked(stmp)) names[nf] = sname, paths[nf] = stmp, ++nf;
		else remove(stmp);
	}
#endif
	if (!ok) {
		for (int i = 0; i < nf; ++i) remove(paths[i]);
		fprintf(stderr, "bug report: %s failed\n", zip);
		snprintf(out, outSize, tr("Couldn't save the bug report."));
		return false;
	}
	bugPend.pending = true;
	bugPend.nf = nf;
	bugPend.back = to - from;
	bugPend.rec[0] = 0;
	{
		char rn[400];
		uint64_t rf;
		if (record_place(rn, sizeof(rn), &rf)) snprintf(bugPend.rec, sizeof(bugPend.rec), "%s/recordings/%s", cfg->assetDir, rn);
	}
	for (int i = 0; i < nf; ++i) {
		snprintf(bugPend.names[i], sizeof(bugPend.names[i]), "%s", names[i]);
		snprintf(bugPend.paths[i], sizeof(bugPend.paths[i]), "%s", paths[i]);
	}
	snprintf(bugPend.zip, sizeof(bugPend.zip), "%s", zip);
	snprintf(bugPend.base, sizeof(bugPend.base), "%s", base);
	snprintf(out, outSize, "bug-reports/%s.zip", base);
	return true;
}

/* ---- the copies that go with a report: the log, the settings, the game's own files */

#define BUG_LOG_HEAD (512u << 10)  /* a long log: its start (the system, the screens, the settings)... */
#define BUG_LOG_TAIL (3u << 20)    /* ...and its end */
#define BUG_COPY_MAX (1u << 20)    /* any other file */
#define BUG_REC_MAX (8u << 20)     /* a dev build's recording */
#define BUG_ZIP_MAX (24u << 20)    /* GitHub takes a .zip of up to 25 MB */

static struct {
	char name[BUG_FILES][340];
	uint8_t* data[BUG_FILES];
	size_t size[BUG_FILES];
	int n;
	size_t total;
	Text list; /* for the info file: what's in the report, and what isn't and why */
} bugZip;

/* takes data over (freed here if it doesn't go in) */
static bool bug_zip_add(const char* name, uint8_t* data, size_t size) {
	if (!data) return false;
	bool room = bugZip.total + size <= BUG_ZIP_MAX;
	if (bugZip.n >= BUG_FILES || !room) {
		text_add(&bugZip.list, "%s: left out, the report would be too large (%zu bytes)\n", name, size);
		free(data);
		return false;
	}
	char* o = bugZip.name[bugZip.n];
	snprintf(o, sizeof(bugZip.name[0]), "%s", name);
	for (int i = 0; i < bugZip.n; ++i) {
		if (strcmp(bugZip.name[i], o)) continue;
		snprintf(o, sizeof(bugZip.name[0]), "%d-%s", bugZip.n, name); /* (two of a name, from two folders) */
		break;
	}
	bugZip.data[bugZip.n] = data, bugZip.size[bugZip.n] = size;
	bugZip.total += size;
	++bugZip.n;
	text_add(&bugZip.list, "%s: %zu bytes\n", o, size);
	return true;
}

/* A text file without its passwords and tokens: "key = (left out)" for a setting (that it was set is worth
 * knowing), the whole line otherwise. Takes b over. */
static uint8_t* text_private(uint8_t* b, size_t* size) {
	static const char gone[] = "(left out: a password or a token)";
	size_t n = *size, o = 0, at = 0, extra = 0;
	for (size_t i = 0; i < n;) { /* (how much longer it can get) */
		const uint8_t* nl = memchr(b + i, '\n', n - i);
		size_t e = nl ? (size_t) (nl - b) + 1 : n;
		if (line_private((const char*) b + i, e - i)) extra += sizeof(gone) + 2;
		i = e;
	}
	if (!extra) return b;
	uint8_t* out = malloc(n + extra);
	if (!out) {
		free(b);
		return NULL; /* (never as it was) */
	}
	while (at < n) {
		const uint8_t* nl = memchr(b + at, '\n', n - at);
		size_t e = nl ? (size_t) (nl - b) + 1 : n;
		if (!line_private((const char*) b + at, e - at)) {
			memcpy(out + o, b + at, e - at), o += e - at;
		} else {
			/* a setting's name: letters, digits and _ up to the =, a # before it or not */
			size_t k = at;
			while (k < e && (b[k] == ' ' || b[k] == '\t' || b[k] == '#')) ++k;
			size_t k0 = k;
			while (k < e && (isalnum(b[k]) || b[k] == '_')) ++k;
			bool key = k > k0;
			while (k < e && (b[k] == ' ' || b[k] == '\t')) ++k;
			if (key && k < e && b[k] == '=') memcpy(out + o, b + at, k + 1 - at), o += k + 1 - at, out[o++] = ' ';
			memcpy(out + o, gone, sizeof(gone) - 1), o += sizeof(gone) - 1;
			out[o++] = '\n';
		}
		at = e;
	}
	free(b);
	*size = o;
	return out;
}

/* a log, whole or (a very long one) its start and its end */
static uint8_t* log_read(const char* path, size_t* size) {
	*size = 0;
	FILE* f = fopen(path, "rb");
	if (!f) return NULL;
	fseek(f, 0, SEEK_END);
	long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	static const char cut[] = "\n\n--- (the middle of this long log is left out) ---\n\n";
	bool whole = n <= (long) (BUG_LOG_HEAD + BUG_LOG_TAIL);
	size_t head = whole ? (size_t) SDL_max(n, 0) : BUG_LOG_HEAD, tail = whole ? 0 : BUG_LOG_TAIL;
	uint8_t* b = n > 0 ? malloc(head + sizeof(cut) + tail) : NULL;
	size_t k = 0;
	if (b) {
		k = fread(b, 1, head, f);
		if (!whole) {
			/* (whole lines on both sides: a cut one could hide what line_private looks for) */
			while (k && b[k - 1] != '\n') --k;
			memcpy(b + k, cut, sizeof(cut) - 1), k += sizeof(cut) - 1;
			fseek(f, n - (long) tail, SEEK_SET);
			size_t t = fread(b + k, 1, tail, f);
			const uint8_t* nl = memchr(b + k, '\n', t);
			size_t skip = nl ? (size_t) (nl - (b + k)) + 1 : t;
			memmove(b + k, b + k + skip, t - skip);
			k += t - skip;
		}
	}
	fclose(f);
	if (!k) free(b), b = NULL;
	*size = k;
	return b;
}

typedef enum { BUG_COPY, BUG_SETTINGS, BUG_LOGFILE } BugKind;
/* a copy of a file, if it's there: a settings file and a log without passwords and tokens */
static void bug_zip_file(const char* name, const char* path, BugKind kind, size_t max) {
	struct stat st;
	if (!path[0] || stat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0) return; /* (none: nothing to say) */
	if (kind != BUG_LOGFILE && (size_t) st.st_size > max) {
		text_add(&bugZip.list, "%s: left out, too large (%lld bytes): %s\n", name, (long long) st.st_size, path);
		return;
	}
	size_t n = 0;
	uint8_t* b = kind == BUG_LOGFILE ? log_read(path, &n) : read_whole(path, &n);
	if (b && kind != BUG_COPY) b = text_private(b, &n);
	if (!b) text_add(&bugZip.list, "%s: couldn't be read: %s\n", name, path);
	else bug_zip_add(name, b, n);
}
/* the same, in a folder of the .zip under its own name */
static void bug_zip_in(const char* folder, const char* path, BugKind kind, size_t max) {
	char name[340];
	const char* slash = strrchr(path, '/');
	snprintf(name, sizeof(name), "%s/%s", folder, slash ? slash + 1 : path);
	bug_zip_file(name, path, kind, max);
}

/* What we'd otherwise have to ask the player for: the log and the settings for a bug in the app, the game's own
 * files for one in a game. Named as in GBA DS's folder. Never the ROM, a BIOS or the RetroAchievements sign-in
 * (states/ra). */
static void bug_extras(void) {
	char app[1024], path[1200];
	log_flush();
	log_path(path, sizeof(path));
	bug_zip_file("gba-ds.log", path, BUG_LOGFILE, 0);
	if (!path[0]) text_add(&bugZip.list, "gba-ds.log: not found\n");
	app_dir(app, sizeof(app));
	/* the last run that ended without closing (paths.c crash_log_keep): what a crash left */
	snprintf(path, sizeof(path), "%s/gba-ds-crash.log", app);
	{
		struct stat st;
		struct tm tm;
		char when[40];
		if (stat(path, &st) == 0 && localtime_r(&st.st_mtime, &tm)) {
			strftime(when, sizeof(when), "%Y-%m-%d %H:%M", &tm);
			text_add(&bugZip.list, "(the next one: a run that ended without closing, its log last written %s)\n", when);
		}
	}
	bug_zip_file("gba-ds-crash.log", path, BUG_LOGFILE, 0);
#ifdef __3DS__
	snprintf(path, sizeof(path), "%s/log-prev.txt", app);
	bug_zip_file("log-prev.txt", path, BUG_LOGFILE, 0);
#endif
#ifdef __ANDROID__
	snprintf(path, sizeof(path), "%s/launch.log", app);
	bug_zip_file("launch.log", path, BUG_LOGFILE, 0);
#endif
	/* the settings, as main.c reads them */
	const char* one = getenv("GBADS_CONFIG");
	if (one) {
		bug_zip_file("gba-ds.cfg", one, BUG_SETTINGS, BUG_COPY_MAX);
	} else {
		snprintf(path, sizeof(path), "%s/gba-ds.cfg", app);
		bug_zip_file("gba-ds.cfg", path, BUG_SETTINGS, BUG_COPY_MAX);
		if (getenv("HOME")) {
			snprintf(path, sizeof(path), "%s/.config/gba-ds/gba-ds.cfg", getenv("HOME"));
			bug_zip_file("home/gba-ds.cfg", path, BUG_SETTINGS, BUG_COPY_MAX);
		}
#ifndef __ANDROID__
		snprintf(path, sizeof(path), "%s/data-folder.cfg", app);
		bug_zip_file("data-folder.cfg", path, BUG_SETTINGS, BUG_COPY_MAX);
#endif
	}
	static const char* const menus[] = { "prefs.cfg", "library.cfg", "hotkeys.cfg" };
	for (int i = 0; i < 3; ++i) {
		snprintf(path, sizeof(path), "%s/%s", cfg->stateDir, menus[i]);
		bug_zip_in("states", path, BUG_SETTINGS, BUG_COPY_MAX);
	}
	bug_zip_in("states", gp.settings, BUG_SETTINGS, BUG_COPY_MAX);
	static const char* const maps[] = { "controllers.txt", "keys.txt" };
	for (int i = 0; i < 2; ++i) {
		snprintf(path, sizeof(path), "%s/%s", cfg->stateDir, maps[i]);
		bug_zip_in("states", path, BUG_COPY, BUG_COPY_MAX);
	}
	/* the game's */
	bug_zip_in("states", gp.patches, BUG_COPY, BUG_COPY_MAX);
	bug_zip_in("states", gp.cheats, BUG_COPY, BUG_COPY_MAX);
	for (int i = 0; i < cheats.nFiles; ++i) bug_zip_in("cheats", cheats.files[i].path, BUG_COPY, BUG_COPY_MAX);
	bug_zip_in("saves", gp.sav, BUG_COPY, BUG_COPY_MAX);
	record_sync();
	bug_zip_in("recordings", bugPend.rec, BUG_COPY, BUG_REC_MAX);
}

/* The report's files into one .zip, with the player's note (if any) at the
 * top of its info file and the list of the files at its end. */
static bool bug_finish(const char* note, char* out, size_t outSize) {
	if (!bugPend.pending) {
		snprintf(out, outSize, tr("Couldn't save the bug report."));
		return false;
	}
	bugPend.pending = false;
	bool ok = true;
	memset(&bugZip, 0, sizeof(bugZip));
	for (int i = 0; i < bugPend.nf; ++i) {
		size_t n = 0;
		uint8_t* b = read_whole(bugPend.paths[i], &n);
		ok = ok && bug_zip_add(bugPend.names[i], b, n);
	}
	if (ok) bug_extras();
	/* (the info file is the fourth: the note after its first line) */
	if (ok) {
		const char* was = (const char*) bugZip.data[3];
		size_t wasN = bugZip.size[3];
		const char* nl = memchr(was, '\n', wasN);
		size_t head = nl ? (size_t) (nl - was) + 1 : 0;
		Text t = { 0 };
		if (note && note[0]) text_add(&t, "\n== Note from the player\n%s\n", note);
		size_t n = wasN + t.n + 64 + bugZip.list.n;
		char* m = malloc(n);
		if (m) {
			size_t k = 0;
			memcpy(m, was, head), k = head;
			if (t.n) memcpy(m + k, t.s, t.n), k += t.n;
			memcpy(m + k, was + head, wasN - head), k += wasN - head;
			k += (size_t) snprintf(m + k, n - k, "\n== Files in this report\n");
			if (bugZip.list.n) memcpy(m + k, bugZip.list.s, bugZip.list.n), k += bugZip.list.n;
			free(bugZip.data[3]), bugZip.data[3] = (uint8_t*) m, bugZip.size[3] = k;
		}
		free(t.s);
	}
	if (ok) {
		const char* names[BUG_FILES];
		for (int i = 0; i < bugZip.n; ++i) names[i] = bugZip.name[i];
		ok = zip_write(bugPend.zip, names, bugZip.data, bugZip.size, bugZip.n);
	}
	for (int i = 0; i < bugPend.nf; ++i) remove(bugPend.paths[i]);
	for (int i = 0; i < bugZip.n; ++i) free(bugZip.data[i]);
	free(bugZip.list.s);
	int files = bugZip.n;
	memset(&bugZip, 0, sizeof(bugZip));
	if (!ok) remove(bugPend.zip);
	fprintf(stderr, "bug report: %s %s (%d files, %llu frames back%s)\n", bugPend.zip, ok ? "saved" : "failed", files,
	        (unsigned long long) bugPend.back, note && note[0] ? ", with a note" : "");
	if (ok) snprintf(out, outSize, "bug-reports/%s.zip", bugPend.base);
	else snprintf(out, outSize, tr("Couldn't save the bug report."));
	return ok;
}

static void note_open(bool fromBar) {
	noteOpen = true;
	noteFromBar = fromBar;
	noteLen = 0, noteText[0] = 0;
	noteShift = true; /* (a capital first) */
	noteRow = 1, noteCol = 0;
	notePressKey = -1;
	menuNote[0] = 0;
}
/* Done (keep: with what's typed) or Skip: the report saved; back to the
 * menu, or (from the quick bar) to the game */
static void note_done(bool keep) {
	char out[200];
	bool ok = bug_finish(keep ? noteText : "", out, sizeof(out));
	noteOpen = false;
	if (noteFromBar) {
		menuOpen = false;
		ui_osd(ok ? "Bug report saved in bug-reports." : "%s", out);
	} else {
		snprintf(menuNote, sizeof(menuNote), "%s", ok ? tr("Bug report saved in bug-reports"): out);
	}
}

/* GB-6, GB-7: what a Game Boy game's colour settings come to for this game, as written beside its
 * resume point ("-" for a setting that does nothing to it); a resume point made with other colours
 * would bring them back (its palette RAM), so it isn't loaded */
static void gb_colours_key(char* out, size_t n) {
	int k = emu_gb_kind(&emu);
	bool mono = k == 0 || (k == 1 && !strcmp(gbDualAtStart, "mono"));
	/* (+sgb: it ran as a Super Game Boy, GB-11: another machine's state, so a resume point from before that, or from a game run the other way, isn't loaded) */
	snprintf(out, n, "%s%s%s %s", emu_is_gb(&emu) && mono ? gbPaletteAtStart : "-", emu_gb_sgb(&emu) ? "+sgb" : "", emu_gb_border(&emu) ? "+border" : "", k == 1 ? gbDualAtStart : "-");
}
static void gb_colours_note_path(char* out, size_t n) {
	snprintf(out, n, "%s.colours", gp.autoState);
}
static bool gb_resume_matches(void) {
	if (!emu_is_gb(&emu)) return true;
	char want[40], have[40] = "own colour", path[1100];
	gb_colours_key(want, sizeof(want));
	if (!strcmp(want, "- -")) return true;
	gb_colours_note_path(path, sizeof(path));
	FILE* f = fopen(path, "r"); /* (none: a resume point from before this: made with the defaults) */
	if (f) {
		if (!fgets(have, sizeof(have), f)) have[0] = 0;
		fclose(f);
		have[strcspn(have, "\r\n")] = 0;
	}
	if (!f) snprintf(have, sizeof(have), "%s", !strcmp(want, "own -") ? "own -" : "own colour");
	return !strcmp(want, have);
}

/* GEN-40: the auto state a run writes over is its own, or the one it carried on from. Another one (the
 * run began at the beginning, or from a slot) is somebody's place in the game: it's kept as the previous
 * auto save, unless it's less than a minute in, a title screen, which would push a real place out. */
#define AUTO_KEEP_FRAMES 3600
static bool auto_keep_previous(void) {
	uint32_t frames = 0;
	if (!strcmp(autoOwn, gp.autoState) || !file_exists(gp.autoState)) return false;
	if (emu_state_file_frames(gp.autoState, &frames) && frames < AUTO_KEEP_FRAMES) {
		fprintf(stderr, "auto save before this one: %u frames in, not kept\n", (unsigned) frames);
		return false;
	}
	char from[1300], to[1300];
	snprintf(from, sizeof(from), "%s.ra", state_ra_side(gp.autoState)); /* (first: state_ra_side's answer is a static) */
	snprintf(to, sizeof(to), "%s.ra", gp.autoPrev);
	if (!file_move(gp.autoState, gp.autoPrev)) {
		fprintf(stderr, "auto save before this one: couldn't be kept\n");
		return false;
	}
	remove(to);
	if (file_exists(from)) file_move(from, to);
	snprintf(from, sizeof(from), "%s.png", gp.autoState);
	snprintf(to, sizeof(to), "%s.png", gp.autoPrev);
	remove(to);
	if (file_exists(from)) file_move(from, to);
	fprintf(stderr, "auto save before this one kept: %s\n", gp.autoPrev);
	return true;
}

static void auto_save(void) {
#ifdef __ANDROID__
	if (!cfg->autoSave && !android_relayout_save()) return; /* (issue #90: a restart for a display keeps the place) */
#else
	if (!cfg->autoSave) return;
#endif
	bool moved = auto_keep_previous();
	if (state_save(gp.autoState)) {
		snprintf(autoOwn, sizeof(autoOwn), "%s", gp.autoState);
		if (emu_is_gb(&emu)) {
			char key[40], path[1100];
			gb_colours_key(key, sizeof(key));
			gb_colours_note_path(path, sizeof(path));
			FILE* f = fopen(path, "w");
			if (f) fprintf(f, "%s\n", key), fclose(f);
		}
		save_thumbs();
		fprintf(stderr, "auto-saved %s\n", gp.autoState);
	} else {
		fprintf(stderr, "auto-save failed\n");
		if (moved) file_move(gp.autoPrev, gp.autoState); /* (better the place it had than none) */
	}
}

/* The app is being put in the background (Android may kill it there):
 * keep a resume point. Called between frames, from ui_events. */
static void on_background(void) {
	auto_save();
	if (bugPend.pending) {
		/* (Android may kill the app there: a report waiting for its note saved with what's typed) */
		char out[200];
		bug_finish(noteOpen ? noteText : "", out, sizeof(out));
		if (noteOpen) noteOpen = false, menuNote[0] = 0;
	}
}

static void open_menu(void);

/* Back from Home / the app switcher: paused, rather than straight into the action. */
static void on_foreground(void) {
	if (!menuOpen) open_menu();
}



/* (map_px: second.c) */



/* (upload_map_frame: second.c) */


/* After a fresh capture: rebuild the still map. A capture that only differs
 * from the one on screen where the markers animate (a pulse caught at
 * another point of its loop) keeps the old still, so it doesn't jump around
 * every time the map is refreshed. Returns true if the still changed. */
/* The map animates, unless the game's is always still */
/* (map_anim: second.c) */




/* a profile's own live picture is up (liveView): drawn as it is */

/* (the contextual toggle's state machine: toggle.c) */

/* ---- the toggle button (GEN-14): a key in the quick bar's look, drawn at
 * the second screen's own pixel size on a canvas a little taller than the
 * picture, so it can sit in the margin under it. Hotkey-only on a screen
 * without touch. Hidden while the bar or a menu is up, and in games with
 * nothing to turn. */
#define TB_W 30
#define TB_H 13
#define TB_ROWS (GBA_H + 16)
static uint32_t tbPx[GBA_W * TB_ROWS];
static SDL_Texture* tbTex[2];
static SDL_Renderer* tbTexRen[2];
static bool tbDown; /* a finger is on it */
static int tbGX, tbGY;
static const char* const icon_toggle[] = {
	"...X.......X...",
	"..XX.......XX..",
	".XXXXXXXXXXXXX.",
	"..XX.......XX..",
	"...X.......X...",
	NULL,
};

/* the screen the button is on, or -1: the second screen, if it takes touch and the game has something to turn */
static int toggle_btn_screen(void) {
	if (!cfg->toggle || !strcmp(cfg->toggleButton, "off") || nScreens < 2 || !sec.mc) return -1;
	const MapProfile* hp = mapcap_profile(sec.mc);
	if (!hp || !(hp->pages || hp->views || hp->onPress)) return -1;
	int s = 1 - game_screen();
	if (s != ui_touch_screen() || !cfg->map) return -1;
	return s;
}

/* where it is: the key in the canvas's pixels (kx, ky), the canvas's size on screen s, and the area a tap counts in (screen-local) */
static void toggle_btn_geom(int s, SDL_Rect* key, SDL_Rect* canvas, SDL_Rect* tap) {
	SDL_Rect pic = bar_pic_full(s);
	float u = (float) pic.w / GBA_W;
	int margin = (int) ((screens[s].rect.h - (pic.y + pic.h)) / u);
	int x = !strcmp(cfg->toggleButton, "right") ? GBA_W - 6 - TB_W : !strcmp(cfg->toggleButton, "center") ? (GBA_W - TB_W) / 2 : 6;
	int y = margin >= TB_H + 3 ? GBA_H + (SDL_min(margin, 16) - TB_H - 1) / 2 : GBA_H - 6 - TB_H - 1;
	*key = (SDL_Rect) { x, y, TB_W, TB_H };
	*canvas = (SDL_Rect) { pic.x, pic.y, pic.w, (int) (u * TB_ROWS + 0.5f) };
	int cx = x + TB_W / 2, cy = y + TB_H / 2;
	int tx = pic.x + (int) ((cx - 32) * u), ty = pic.y + (int) ((cy - 14) * u);
	*tap = (SDL_Rect) { tx, ty, (int) (64 * u), (int) (28 * u) };
	if (tap->x < 0) tap->w += tap->x, tap->x = 0;
	if (tap->y + tap->h > screens[s].rect.h) tap->h = screens[s].rect.h - tap->y;
	if (tap->x + tap->w > screens[s].rect.w) tap->w = screens[s].rect.w - tap->x;
}

static bool toggle_btn_visible(void) {
	return toggle_btn_screen() >= 0 && !menuOpen && !barOpen && barShown <= 0;
}

static bool toggle_btn_hit(int screen, int x, int y) {
	if (!toggle_btn_visible() || screen != toggle_btn_screen()) return false;
	SDL_Rect key, canvas, tap;
	toggle_btn_geom(screen, &key, &canvas, &tap);
	SDL_Point pt = { x, y };
	return SDL_PointInRect(&pt, &tap);
}

static void draw_toggle_btn(void) {
	if (!toggle_btn_visible()) return;
	int s = toggle_btn_screen();
	SDL_Rect key, canvas, tap;
	toggle_btn_geom(s, &key, &canvas, &tap);
	bool ready = toggle_ready();
	bool pressed = tbDown && ready;
	cvBuf = tbPx, cvRows = TB_ROWS;
	memset(tbPx, 0, sizeof(tbPx));
	cv_key(key, pressed ? KEY_SEL : KEY_PLAIN);
	cv_icon(icon_toggle, key.x + key.w / 2, key.y + key.h / 2, !ready ? G_DIS : pressed ? G_LIT : ui_key_ink());
	cvBuf = barPx, cvRows = GBA_H;
	for (int v = 0; v < nViews; ++v) {
		if (tbTex[v] && tbTexRen[v] != views[v].ren) tbTex[v] = NULL;
		if (!tbTex[v]) {
			tbTex[v] = SDL_CreateTexture(views[v].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, GBA_W, TB_ROWS);
			tbTexRen[v] = views[v].ren;
			if (!tbTex[v]) continue;
			SDL_SetTextureBlendMode(tbTex[v], SDL_BLENDMODE_BLEND);
			SDL_SetTextureScaleMode(tbTex[v], SDL_ScaleModeNearest);
		}
		SDL_SetTextureAlphaMod(tbTex[v], ready ? 189 : 112); /* 74% (44% when there's nothing to turn right now) */
		ui_update_texture_plain(tbTex[v], tbPx, GBA_W * 4);
	}
	SDL_Rect sr = screens[s].rect, clip = { sr.x, sr.y, sr.w, sr.h };
	ui_clip(s, &clip);
	ui_image(s, tbTex, GBA_W, TB_ROWS, "stretch", &canvas);
	ui_clip(s, NULL);
}


/* ---- First-time setup's pictures (game.h): the bar and the turn button as a game draws them */
void game_preview_bar(Config* c, uint32_t* px) {
	Config* was = cfg;
	float shownWas = barShown;
	if (!cfg) cfg = c;
	barShown = 1.0f;
	cvBuf = px, cvRows = GBA_H;
	memset(px, 0, sizeof(uint32_t) * GBA_W * GBA_H);
	SDL_Rect b = bar_rect_g();
	cv_round((SDL_Rect) { b.x - 1, b.y - 1, b.w + 2, b.h + 2 }, 4, G_EDGE);
	cv_round(b, 3, G_BG);
	static const char* const status[3] = { "12:00", "60.0 FPS", "100%" };
	SDL_Rect row = bar_cell_g(0);
	int cy = row.y + row.h / 2, x = b.x + 7;
	for (int i = 0; i < 3; ++i) {
		int w = cv_label_w(status[i]);
		cv_label(x + w / 2, cy, true, status[i], G_TEXT, 0);
		x += w + 12;
	}
	static const char* const* const art[BB_COUNT] = { icon_save, icon_load, icon_gear, icon_bug, icon_exit };
	for (int i = 0; i < BB_COUNT; ++i) {
		SDL_Rect r = bar_button_g(i);
		cv_key(r, KEY_PLAIN);
		cv_icon(art[i], r.x + r.w / 2, r.y + r.h / 2, ui_key_ink());
	}
	SDL_Rect pin = bar_pin_g();
	cv_key(pin, KEY_PLAIN);
	cv_icon(icon_pin, pin.x + pin.w / 2, pin.y + pin.h / 2, G_DIS);
	cvBuf = barPx, cvRows = GBA_H;
	barShown = shownWas;
	cfg = was;
}
const char* const* game_bug_icon(void) {
	return icon_bug;
}
void game_preview_turn(Config* c, uint32_t* px, int* w, int* h) {
	(void) c;
	cvBuf = px, cvRows = 16;
	memset(px, 0, sizeof(uint32_t) * GBA_W * 16);
	SDL_Rect key = { 1, 1, TB_W, TB_H };
	cv_key(key, KEY_PLAIN);
	cv_icon(icon_toggle, key.x + key.w / 2, key.y + key.h / 2, ui_key_ink());
	cvBuf = barPx, cvRows = GBA_H;
	*w = TB_W + 2, *h = TB_H + 3;
}
void game_preview_text(uint32_t* px, int cx, int cy, bool big, const char* text, SDL_Color col) {
	cvBuf = px, cvRows = GBA_H;
	const char* t = tr(text);
	char a[160];
	if (big && !cv_ascii(t, a, sizeof(a))) {
		/* accents and other scripts: the pixel font's size is too small to read in Jost's bold (setup's step 4):
		 * larger, on two lines where it's too wide for one */
		const int cap = 10, room = GBA_W - 8;
		cvInk = 125;
		size_t n = strlen(t), cut = 0;
		if (tf_width(TF_BOLD, cap, t) > room && n < sizeof(a)) {
			for (size_t i = 1; i < n; ++i)
				if (t[i] == ' ' && (!cut || llabs((long long) i * 2 - (long long) n) < llabs((long long) cut * 2 - (long long) n))) cut = i;
		}
		if (cut) {
			snprintf(a, sizeof(a), "%.*s", (int) cut, t);
			cv_text(cx, cy, cap, a, col, room);
			cv_text(cx, cy + cap * 3 / 2, cap, t + cut + 1, col, room);
		} else {
			cv_text(cx, cy, cap, t, col, room);
		}
		cvInk = 90;
	} else {
		cv_label(cx, cy, big, text, col, GBA_W - 8);
	}
	cvBuf = barPx, cvRows = GBA_H;
}


static int game_screen(void) {
	if (nScreens < 2) return 0;
	const MapProfile* gp = sec.mc ? mapcap_profile(sec.mc) : NULL;
	return (cfg->swap != (gp && gp->gameBelow)) ? 1 : 0; /* (profile gameBelow: Pac-Mania) */
}

/* Frame pacing. The GBA runs at 59.73 frames a second; a 60 Hz screen then
 * shows one frame twice about every 3.7 s (a small, regular stutter).
 * "Match Display Rate" runs the game at the display's rate instead when it's
 * within 1.5% (60 Hz: 0.46% faster, sound resampled to match, a pitch change
 * nobody hears), and presents the game's screen in step with the display
 * (vsync), so each frame gets exactly one refresh. */
static double frameSec = 1.0 / GBA_FPS;
static double pacedHz;    /* the display's rate when matched, else 0 */
static double audioSpeed = 1.0; /* emulated time per real time */

/* ---- Keeping the game and its sound going while a frame's present is held
 * up (issue #50). On one player's RG DS Plus (ROCKNIX, a second SD card),
 * presenting a frame stalled for half a second every few seconds: the
 * graphics driver waiting for sway to give a buffer back. Nothing in GBA DS
 * can make the screen take the frame sooner, but the emulator isn't needed
 * for presenting: once a present has taken 1.5 frames, this thread runs the
 * game's frames on time with the last keys held (run_frame, as the frame
 * buffer's worker does, so the bug log keeps every frame's keys) and hands
 * their sound over, until the present returns. The picture freezes for the
 * stall and then carries on from where the game is; the sound doesn't
 * break and the game doesn't fall behind. Not run: RetroAchievements'
 * frame check (main thread only), the rewind buffer's states, the map's
 * room checks; those carry on with the next frame. keep_sound = 0: off. */
/* The GBA keys for the buttons in now[] (the loop's btnNow, or the keeper's
 * live read while a present is held up: issue #36). Pulses (the hotkey tapped
 * alone, the menu combo) are added by the loop. */
#define HELD_IN(b) (now[b] && !suppress[b])
/* A layout with START and SELECT of its own (controls.snes.startSelect: A Link to the Past, LTTP-7): every button
 * keeps the layout it was pressed in until it's let go. asGame: the buttons reach the game (not a hotkey's). */
static uint32_t snes_held_keys(const bool* now, bool asGame, int modBtn, int comboHold) {
	static int8_t at[FB_COUNT]; /* the SNES_ each button went down in, + 1; 0 up */
	const typeof(ctlProf->controls.snes)* sn = &ctlProf->controls.snes;
	/* by position, as fb_keys_in */
	const int phys[FB_COUNT] = { cfg->abSwap ? B_B : B_A, cfg->abSwap ? B_A : B_B, B_X, B_Y, B_L, B_R, B_UP, B_DOWN, B_LEFT, B_RIGHT, B_START, B_SELECT };
	const uint32_t snes[FB_COUNT] = { sn->right, sn->bottom, sn->top, sn->left, K_L, K_R, K_UP, K_DOWN, K_LEFT, K_RIGHT, sn->start, sn->select };
	uint32_t keys = 0;
	for (int i = 0; i < FB_COUNT; ++i) {
		int b = phys[i];
		if (!HELD_IN(b)) {
			at[i] = 0;
			continue;
		}
		if (!at[i]) at[i] = (int8_t) (snesHere + 1);
		if (!asGame || ((i == FB_START || i == FB_SELECT) && (modBtn == b || comboHold == b))) continue;
		int in = at[i] - 1;
		keys |= in == SNES_NOT ? fb_key(i) : in == SNES_MENUS && i == FB_RIGHT ? sn->menuRight : snes[i];
	}
	return keys;
}
static uint32_t build_keys(const bool* now, int modBtn, bool modIsGame, bool ffMod, int comboHold) {
	uint32_t keys = 0;
	const bool asGame = !now[modBtn] || modIsGame || ffMod;
	if (ctlMode == CTL_FOUR && ctl_fps()) return fps_held_keys(now, asGame, modBtn, comboHold);
	if (ctl_four() && ctl_snes() && ctlProf->controls.snes.startSelect) return snes_held_keys(now, asGame, modBtn, comboHold);
	if (asGame) {
		/* the SNES layout only where it applies (Super Mario Advance 2: in
		 * a level; on the world map R switches Mario and Luigi, and only A
		 * enters a level) */
		bool snes = ctl_four() && ctl_snes() && snesHere;
		if (snes) {
			/* by position, as the profile says (Super Mario Advance 2: B
			 * bottom jumps, Y left and X top run, A right spin jumps) */
			const typeof(ctlProf->controls.snes)* sn = &ctlProf->controls.snes;
			int right = cfg->abSwap ? B_B : B_A, bottom = cfg->abSwap ? B_A : B_B;
			if (HELD_IN(right)) keys |= sn->right;
			if (HELD_IN(bottom)) keys |= sn->bottom;
			if (HELD_IN(B_X)) keys |= sn->top;
			if (HELD_IN(B_Y)) keys |= sn->left;
		} else if (ctl_four() && !ctl_snes()) {
			/* by position: top A, bottom B, left L, right R (on the RG DS
			 * the top face button arrives as X, the left one as Y) */
			int right = cfg->abSwap ? B_B : B_A, bottom = cfg->abSwap ? B_A : B_B;
			if (HELD_IN(B_X)) keys |= K_A;
			if (HELD_IN(bottom)) keys |= K_B;
			if (HELD_IN(B_Y)) keys |= K_L;
			if (HELD_IN(right)) keys |= K_R;
		} else {
			keys |= fb_keys_in(now, true); /* the player's choices (GEN-10), else ab_swap's */
		}
		if (HELD_IN(B_START) && modBtn != B_START && comboHold != B_START) keys |= fb_key(FB_START);
		if (HELD_IN(B_SELECT) && modBtn != B_SELECT && comboHold != B_SELECT) keys |= fb_key(FB_SELECT);
		if (snes) {
			/* both shoulders are GBA L, panning the camera their own way */
			if (HELD_IN(B_L)) keys |= K_L | KX_PAN_L;
			else if (HELD_IN(B_R)) keys |= K_L | KX_PAN_R;
		} else {
			keys |= fb_keys_in(now, false); /* L, R and the D-pad, as chosen (GEN-10) */
			static bool told;
			if (!told && ctl_four() && ctl_snes() && (HELD_IN(B_L) || HELD_IN(B_R))) {
				told = true; /* (for reports: once) */
				fprintf(stderr, "controls: SNES chosen, but the GBA layout here (game mode %02x, paused %02x)\n",
				        emu_read8(&emu, ctlProf->controls.snes.when[0].addr), emu_read8(&emu, ctlProf->controls.snes.when[2].addr));
			}
		}
		if (snes) {
			if (HELD_IN(B_UP)) keys |= K_UP;
			if (HELD_IN(B_DOWN)) keys |= K_DOWN;
			if (HELD_IN(B_LEFT)) keys |= K_LEFT;
			if (HELD_IN(B_RIGHT)) keys |= K_RIGHT;
		}
	}
	return keys;
}
#undef HELD_IN

/* how long a held-up present may go on with the game running unseen */
#define KEEPER_CAP_S 0.25

#ifndef __wasi__
static struct {
	pthread_t thread;
	pthread_mutex_t lock;
	pthread_cond_t cond;
	bool started, quit, armed, running;
	Uint64 armedAt;
	uint32_t keys;
	/* (issue #36) the buttons are read live for each frame the keeper runs,
	 * through build_keys with the loop's hotkey state as it was when armed */
	int modBtn, comboHold;
	bool modIsGame, ffMod;
	unsigned capped;   /* presents held up past KEEPER_CAP_S: the game waited from there */
	int ran;      /* frames run while armed */
	int ahead;    /* frames already emulated ahead when armed (the frame buffer's) */
	double ms;    /* how long the present took, as the keeper saw it */
	SDL_AudioDeviceID audio;
	int outRate, maxQueued;
	SDL_AudioStream* conv;
	int convFrom;
} keeper = { .lock = PTHREAD_MUTEX_INITIALIZER, .cond = PTHREAD_COND_INITIALIZER };

/* the frames' sound, converted as the main loop does (not fast-forwarding,
 * not matched: none of its other adjustments apply) */
static void keeper_audio(void) {
	static int16_t in[4096 * 2], out[8192 * 2];
	size_t got;
	while ((got = emu_audio_read(&emu, in, 4096)) > 0) {
		if (!keeper.audio) continue;
		if ((int) (SDL_GetQueuedAudioSize(keeper.audio) / 4) > keeper.maxQueued) continue;
		int rate = (int) lround(emu_audio_rate(&emu) * audioSpeed);
		if (rate != keeper.convFrom || !keeper.conv) {
			if (keeper.conv) SDL_FreeAudioStream(keeper.conv);
			keeper.conv = SDL_NewAudioStream(AUDIO_S16SYS, 2, rate, AUDIO_S16SYS, 2, keeper.outRate);
			keeper.convFrom = rate;
		}
		if (!keeper.conv) continue;
		SDL_AudioStreamPut(keeper.conv, in, (int) got * 4);
		int bytes;
		while ((bytes = SDL_AudioStreamGet(keeper.conv, out, sizeof(out))) > 0) {
			int vol = ui_volume();
			if (vol < 100) {
				int gain = vol * vol * 65536 / 10000;
				for (int k = 0; k < bytes / 2; ++k) out[k] = (int16_t) (out[k] * gain >> 16);
			}
			SDL_QueueAudio(keeper.audio, out, bytes);
		}
	}
}

static void* keeper_worker(void* arg) {
	(void) arg;
	trace_thread("gbads-keeper");
	const double freq = (double) SDL_GetPerformanceFrequency();
	pthread_mutex_lock(&keeper.lock);
	for (;;) {
		while (!keeper.armed && !keeper.quit) pthread_cond_wait(&keeper.cond, &keeper.lock);
		if (keeper.quit) break;
		Uint64 t0 = keeper.armedAt;
		int n = 0;
		bool capNoted = false;
		while (keeper.armed && !keeper.quit) {
			/* the first frame once the present has taken 1.5 frames (one more if the
			 * frame buffer's worker already ran the next), then one a frame */
			double due = (1.5 + keeper.ahead + n) * frameSec, now = (double) (SDL_GetPerformanceCounter() - t0) / freq;
			if (due > KEEPER_CAP_S) {
				/* held up past the cap: the game waits for the screen rather
				 * than play on unseen (issue #36: flippers missed in half a
				 * second of play nobody could see) */
				if (!capNoted) ++keeper.capped, capNoted = true;
				pthread_cond_wait(&keeper.cond, &keeper.lock);
				continue;
			}
			if (now < due) {
				struct timespec ts;
				clock_gettime(CLOCK_REALTIME, &ts);
				long ns = (long) ((due - now) * 1e9);
				ts.tv_sec += (ts.tv_nsec + ns) / 1000000000L;
				ts.tv_nsec = (ts.tv_nsec + ns) % 1000000000L;
				pthread_cond_timedwait(&keeper.cond, &keeper.lock, &ts);
				continue;
			}
			keeper.running = true;
			uint32_t keys = keeper.keys;
			const int modBtn = keeper.modBtn, comboHold = keeper.comboHold;
			const bool modIsGame = keeper.modIsGame, ffMod = keeper.ffMod;
			pthread_mutex_unlock(&keeper.lock);
			{
				/* the buttons as they are now, not as they were when the present began */
				bool btns[B_COUNT];
				ui_peek_buttons(btns);
				keys = build_keys(btns, modBtn, modIsGame, ffMod, comboHold);
			}
			/* (a frame the frame buffer's worker is running comes first) */
			pthread_mutex_lock(&ahead.lock);
			while (ahead.busy) ahead_wait_done();
			pthread_mutex_unlock(&ahead.lock);
			run_frame(keys);
			keeper_audio();
			pthread_mutex_lock(&keeper.lock);
			keeper.running = false;
			++keeper.ran;
			++n;
			pthread_cond_broadcast(&keeper.cond);
		}
	}
	pthread_mutex_unlock(&keeper.lock);
	return NULL;
}

/* Before a present: the keeper may run frames until keeper_disarm. */
static void keeper_arm(uint32_t keys, SDL_AudioDeviceID audio, int outRate, int maxQueued, int ahead, int modBtn, bool modIsGame, bool ffMod, int comboHold) {
	pthread_mutex_lock(&keeper.lock);
	if (!keeper.started) {
		keeper.quit = false;
		keeper.started = pthread_create(&keeper.thread, NULL, keeper_worker, NULL) == 0;
	}
	if (keeper.started) {
		keeper.keys = keys;
		keeper.modBtn = modBtn, keeper.modIsGame = modIsGame, keeper.ffMod = ffMod, keeper.comboHold = comboHold;
		keeper.audio = audio, keeper.outRate = outRate, keeper.maxQueued = maxQueued;
		keeper.armedAt = SDL_GetPerformanceCounter();
		keeper.ran = 0;
		keeper.ahead = ahead;
		keeper.armed = true;
		pthread_cond_broadcast(&keeper.cond);
	}
	pthread_mutex_unlock(&keeper.lock);
}

/* After the present: the emulator is the loop's again; the frames run meanwhile. */
static int keeper_disarm(void) {
	pthread_mutex_lock(&keeper.lock);
	keeper.armed = false;
	pthread_cond_broadcast(&keeper.cond);
	while (keeper.running) pthread_cond_wait(&keeper.cond, &keeper.lock);
	int n = keeper.ran;
	keeper.ran = 0;
	pthread_mutex_unlock(&keeper.lock);
	return n;
}

static void keeper_stop(void) {
	pthread_mutex_lock(&keeper.lock);
	bool started = keeper.started;
	keeper.armed = false;
	keeper.quit = true;
	pthread_cond_broadcast(&keeper.cond);
	pthread_mutex_unlock(&keeper.lock);
	if (started) pthread_join(keeper.thread, NULL);
	keeper.started = false;
	if (keeper.conv) SDL_FreeAudioStream(keeper.conv);
	keeper.conv = NULL, keeper.convFrom = 0;
}
#else
static void keeper_arm(uint32_t keys, SDL_AudioDeviceID audio, int outRate, int maxQueued, int ahead, int modBtn, bool modIsGame, bool ffMod, int comboHold) {
	(void) keys, (void) audio, (void) outRate, (void) maxQueued, (void) ahead, (void) modBtn, (void) modIsGame, (void) ffMod, (void) comboHold;
}
static int keeper_disarm(void) { return 0; }
static void keeper_stop(void) {}
#endif
/* Matched, a frame that misses its refresh waits for the next one, and the
 * time is never made up: the game slows down (the GBA's rate catches up
 * after a slow frame). A game that keeps missing (three seconds in a row
 * with 3 or more) goes back to the GBA's rate until the setting is turned
 * on again or the game is started again (pacedFallback). */
static int pacedMisses, pacedMissSecs;

static void pacing_update(void) {
	double hz = nScreens > 0 ? ui_display_hz(screens[game_screen()].view) : 0;
	pacedHz = 0;
	pacedMisses = pacedMissSecs = 0;
	if (cfg->matchDisplay && !pacedFallback && hz > 0 && fabs(hz / GBA_FPS - 1) <= 0.015) pacedHz = hz;
	frameSec = 1.0 / (pacedHz > 0 ? pacedHz : GBA_FPS);
	audioSpeed = pacedHz > 0 ? pacedHz / GBA_FPS : 1.0;
	fprintf(stderr, "frame pacing: display %.3f Hz, game %.3f frames a second (%s)\n", hz, 1.0 / frameSec,
	        pacedHz > 0 ? "matched to the display" : cfg->matchDisplay && pacedFallback ? "the GBA's rate: frames kept missing the display's refresh" :
	        cfg->matchDisplay ? "display too far off to match" : "the GBA's rate");
}

/* Rewind (hold L2): mGBA's rewind buffer, a state every second frame,
 * rewind_seconds long (default 30 s: 900 states, each kept as its
 * difference from the next, a few MB). */
static int rewindTick;
static bool wasRewinding;

static void rewind_setup(void) {
	emu_rewind_deinit();
	rewindTick = 0;
#ifdef __3DS__
	cfg->rewind = false; /* (each step back a state of 0.8 MiB: 30 seconds of them are the console's memory many times over) */
#endif
	if (!cfg->rewind || !emu.core) return;
	int secs = cfg->rewindSeconds < 5 ? 5 : cfg->rewindSeconds > 300 ? 300 : cfg->rewindSeconds;
	emu_rewind_init(&emu, (size_t) secs * 30);
	fprintf(stderr, "rewind: %d s (%d states)\n", secs, secs * 30);
}

/* Display choices made in the menu are remembered for next time (and the
 * game list's Performance setting: prefs_save from library.c). */
static void save_prefs(void) {
	prefs_save(cfg);
}

void prefs_save(Config* cfg) {
	/* what the settings table doesn't hold (it writes its own lines: the game
	 * list's Settings, the pause menu): the quick bar's pin, the shader the
	 * hotkey turns back on, the generated bezel's colours. Every other line
	 * stays (config_kv_update). */
	char prefs[1100];
	snprintf(prefs, sizeof(prefs), "%s/prefs.cfg", cfg->stateDir);
	const char* kv[5][2] = {
		{ "quick_bar_pinned", cfg->barPinned ? "1" : "0" },
		{ "shader_last", shaderNames[cfg->shaderLast > SH_OFF && cfg->shaderLast < SH_COUNT ? cfg->shaderLast : SH_GRID] },
		{ "bezel_inner", cfg->bezelInner },
		{ "bezel_outer", cfg->bezelOuter },
		{ "ra_hardcore", cfg->raHardcore ? "1" : "0" },
	};
	config_kv_update(prefs, "# written by gba-ds's menus; overrides gba-ds.cfg", 5, kv);
}

static bool gameTexAll = true; /* upload the game's frame to every view next time */

/* The game's picture to view i's texture: `shown`, XBGR8888 with `pitch` words to a row, or (NULL) what mGBA drew. */
static void game_upload(int i, const uint32_t* shown, int pitch) {
	if (!shown) shown = emu_fb(&emu), pitch = GBA_W;
	int bytes;
	const uint32_t* px = game_tex_px(shown, pitch, &bytes);
	ui_update_texture(gameTex[i], px, bytes);
}

/* the textures draw_game puts on the views */
static SDL_Texture* const* game_textures(void) {
	return gameTex;
}

/* A live view over both screens (profile tall, climb, gbTwin): each screen's half put up again as it last was. The menu
 * runs no frame to give new ones, and the game's own picture is the half it is in, whichever screen that is. */
static bool tall_put(void) {
	if (!tallLive || nScreens < 2) return false;
	for (int i = 0; i < nViews; ++i) game_upload(i, cfg->swap ? tallBot : tallTop, GBA_W);
	tall_show(cfg->swap ? tallTop : tallBot);
	tall_flush();
	return true;
}

static void swap_screens(void) {
	/* the game moves to the other view, whose copy of the frame may be old
	 * (frames go only where the game is shown; the menu uploads none) */
	if (emu_fb_ready(&emu)) {
		for (int i = 0; i < nViews; ++i) game_upload(i, NULL, GBA_W);
	}
	if (nScreens < 2) {
		singleShowsMap = !singleShowsMap;
		return;
	}
	cfg->swap = !cfg->swap;
	tall_put();
	commit_current("swap"); /* (the layer in force: this game's own, or all games') */
}

/* Display > Shader, or the shader hotkey: the pattern over the pixels */
static void set_shader(int sh) {
	bool subBefore = cfg->shader >= SH_SUB_LIGHT;
	cfg->shader = sh;
	if (sh != SH_OFF) cfg->shaderLast = sh;
	ui_shader(shader_now());
	if (subBefore || cfg->shader >= SH_SUB_LIGHT) rebuild_textures(); /* (the subpixels' brightening is in the colour table) */
	commit_current("shader");
	save_prefs();
}

/* ---- hotkeys (hotkeys.c): the hotkey button (HOME, SELECT, START, L3 or R3)
 * held with an action's button (Settings > Hotkeys, gba-ds.cfg).
 * SELECT or START as the hotkey still reach the game when tapped alone;
 * L3 tapped alone opens the quick menu, as it does when it isn't the hotkey. */
static void hotkeys_setup(void) {
	hotkeys_resolve(cfg, &hkMod, hkBtn, true);
	hotkeys_resolve_holds(cfg, hkMod, hkHold, true);
	for (int i = 0; i < HK_COUNT; ++i) hkAlone[i] = cfg->hotkeyAlone[i] && hkBtn[i] >= 0;
	char line[400];
	int n = snprintf(line, sizeof(line), "hotkey: %s +", hotkeyBtnNames[hkMod]);
	for (int i = 0; i < HK_COUNT && n < (int) sizeof(line); ++i)
		n += snprintf(line + n, sizeof(line) - n, " %s %s%s,", hotkeyNames[i], hkBtn[i] >= 0 ? hotkeyBtnNames[hkBtn[i]] : "none", hkAlone[i] ? " (alone)" : "");
	for (int i = 0; i < HOLD_COUNT && n < (int) sizeof(line); ++i)
		n += snprintf(line + n, sizeof(line) - n, " %s %s%s", holdNames[i], hkHold[i] >= 0 ? hotkeyBtnNames[hkHold[i]] : "none", i + 1 < HOLD_COUNT ? "," : "");
	fprintf(stderr, "%s\n", line);
}

static SDL_Color borderColor;

/* User overlay PNGs in <asset_dir>/overlays/, drawn over a whole screen
 * (transparent where the picture should show). A name is the parts that
 * apply, in this order, joined by dashes: the game's code (optional), the
 * screen (top or bottom; or, from before v1.5, primary: the game screen,
 * secondary: the other, which follow the picture when the screens are
 * swapped), the scaling (integer, fit, zoom, stretch; optional) and the
 * screen shapes (aspect or size, for screen_match; optional, and only
 * looked for while it's on and the screens' shapes differ). The most
 * specific found wins, top / bottom before primary / secondary at each step:
 *   <CODE>-<screen>-<scale>-<match>, <CODE>-<screen>-<match>,
 *   <CODE>-<screen>-<scale>, <CODE>-<screen>,
 *   (the second screen only, older names: <CODE>-<scale>, <CODE>)
 *   <screen>-<scale>-<match>, <screen>-<match>, <screen>-<scale>, <screen>
 * each with "-no_gap" after it while Screen Placement moves the picture
 * (load_overlay). wiki/Overlays.md explains them for players (top and bottom only). */
static void overlays_reload(void) {
	overlayMode[0][0] = overlayMode[1][0] = 0;
	bezelKey[0][0] = bezelKey[1][0] = 0;
}

/* GEN-19: with both screens on one display the pause menu takes the whole
 * display (it is drawn on the touch screen, which would be half of it); the
 * two screens come back when it closes (ui.c ui_face says how for each). */
static void menu_layout_sync(void) {
	int was = nScreens;
	ui_face(menuOpen ? UI_FACE_MENU : UI_FACE_GAME);
	if (nScreens != was) overlays_reload(), gameTexAll = true;
}

/* s: the physical screen (0 top, 1 bottom); which: what's on it (0 the game, 1 the second screen) */
static void load_overlay(int s, int which) {
	const char* scale = which ? map_scale() : cfg->scale;
	const char* match = strcmp(cfg->screenMatch, "keep") && ui_screens_differ() ? cfg->screenMatch : NULL;
	/* Screen Placement: Closest to Gap moves the picture where it doesn't
	 * fill the screen's height (Pixel Perfect, Full Width): an overlay made
	 * for it has "-no_gap" at the end of its name, and ones without it are left
	 * alone (their hole is where a centred picture goes) */
	const char* place = nScreens == 2 && !strcmp(cfg->screenPlace, "no_gap") && (!strcmp(scale, "integer") || !strcmp(scale, "fit")) ? "-no_gap" : "";
	char key[sizeof(overlayMode[0])];
	snprintf(key, sizeof(key), "%d|%s|%s|%s", which, scale, match ? match : "", place);
	if (!strcmp(overlayMode[s], key)) return;
	snprintf(overlayMode[s], sizeof(overlayMode[s]), "%s", key);
	ui_free_image(overlayTex[s]);
	const char* sides[2] = { s == 1 && nScreens == 2 ? "bottom" : "top", which ? "secondary" : "primary" };
	char names[20][64];
	int n = 0;
	for (int g = 0; g < 2; ++g) { /* this game's, then every game's */
		char code[8] = "";
		if (!g) snprintf(code, sizeof(code), "%.4s-", emu.gameCode);
		for (int k = 0; k < 2; ++k) if (match) snprintf(names[n++], 64, "%s%s-%s-%s", code, sides[k], scale, match);
		for (int k = 0; k < 2; ++k) if (match) snprintf(names[n++], 64, "%s%s-%s", code, sides[k], match);
		for (int k = 0; k < 2; ++k) snprintf(names[n++], 64, "%s%s-%s", code, sides[k], scale);
		for (int k = 0; k < 2; ++k) snprintf(names[n++], 64, "%s%s", code, sides[k]);
		if (!g && which) {
			snprintf(names[n++], 64, "%.4s-%s", emu.gameCode, scale); /* older names */
			snprintf(names[n++], 64, "%.4s", emu.gameCode);
		}
	}
	char path[1200];
	for (int i = 0; i < n; ++i) {
		snprintf(path, sizeof(path), "%s/overlays/%s%s.png", cfg->assetDir, names[i], place);
		if (ui_load_image(path, overlayTex[s], &overlayW[s], &overlayH[s], true)) {
			if (debug) fprintf(stderr, "overlay (%s screen): %s\n", sides[0], path);
			return;
		}
	}
}

/* GBA DS's own bezel round screen s's picture (bezel.c): in the player's
 * colours and with their logo setting (Overlays: Generated; while the
 * colour picker is open, its colour as it's picked), or in the defaults
 * (a screen without a PNG in Overlays: Custom). Nothing where the picture
 * fills the screen. */
static void draw_bezel(int s, int pw, int ph, const char* mode, bool defaults) {
	SDL_Rect r = ui_image_rect(s, pw, ph, mode), sr = screens[s].rect;
	/* (Zoom: the part on the screen) */
	int x0 = SDL_max(r.x, 0), y0 = SDL_max(r.y, 0), x1 = SDL_min(r.x + r.w, sr.w), y1 = SDL_min(r.y + r.h, sr.h);
	if (x0 <= 0 && y0 <= 0 && x1 >= sr.w && y1 >= sr.h) return;
	r = (SDL_Rect) { x0, y0, x1 - x0, y1 - y0 };
	uint32_t in = BEZEL_INNER_DEFAULT, out = BEZEL_OUTER_DEFAULT;
	bool logo = true;
	if (!defaults) {
		in = hex_rgb(cfg->bezelInner), out = hex_rgb(cfg->bezelOuter), logo = cfg->bezelLogo;
	}
	bool bottom = s == 1 && nScreens == 2;
	/* the logo by the hinge (below the top screen's picture, above the
	 * bottom one's); Screen Placement: Closest to Gap leaves no room there,
	 * so it's on the bottom screen only, below the picture (GEN-12) */
	bool above = bottom;
	if (nScreens == 2 && !strcmp(cfg->screenPlace, "no_gap")) {
		if (!bottom) logo = false;
		above = false;
	}
	char key[96];
	snprintf(key, sizeof(key), "%dx%d %d,%d,%d,%d %d%d %06X %06X %d", sr.w, sr.h, r.x, r.y, r.w, r.h, bottom, above, (unsigned) in, (unsigned) out, logo);
	if (strcmp(key, bezelKey[s])) {
		snprintf(bezelKey[s], sizeof(bezelKey[s]), "%s", key);
		ui_free_image(bezelTex[s]);
		Uint64 t0 = SDL_GetPerformanceCounter();
		SDL_Surface* srf = bezel_surface(sr.w, sr.h, r, above, in, out, logo);
		if (srf) ui_load_surface(srf, bezelTex[s], &bezelW[s], &bezelH[s], false);
		if (debug) fprintf(stderr, "bezel (%s screen): %s, %.1f ms\n", bottom ? "bottom" : "top", key,
		                   (SDL_GetPerformanceCounter() - t0) * 1000.0 / SDL_GetPerformanceFrequency());
	}
	if (bezelTex[s][0] || bezelTex[s][1]) ui_image(s, bezelTex[s], bezelW[s], bezelH[s], "stretch", NULL);
}

/* Overlays: on for this physical screen (one screen: the top one's setting) */
static bool overlay_on(int s) {
	return cfg->overlayMode != OVM_OFF && (cfg->overlays & (s == 1 && nScreens == 2 ? OVL_BOTTOM : OVL_TOP));
}

/* which: what's on the screen (0 the game, 1 the second screen) */
static void draw_overlay(int s, int which) {
	if (cfg->overlayMode == OVM_CUSTOM) {
		load_overlay(s, which);
		if (overlayTex[s][0] || overlayTex[s][1]) {
			ui_image(s, overlayTex[s], overlayW[s], overlayH[s], "stretch", NULL);
			return;
		}
	}
	if (which) draw_bezel(s, map_tex_w(), map_tex_h(), map_scale(), cfg->overlayMode != OVM_GENERATED);
	else draw_bezel(s, game_tex_w(), game_tex_h(), game_scale(), cfg->overlayMode != OVM_GENERATED);
}


/* Text size for the FPS counter and messages, in screen pixels to a font pixel: the same share of
 * any screen as on the RG DS Plus, 3 to a font pixel on its 768 rows (the screen's shorter side, so
 * a tablet's or a phone's isn't drawn tiny). Where the band above or below the picture is too
 * small for it, the text goes over the picture rather than shrinking. */
static int small_text_px(int s) {
	SDL_Rect r = screens[s].rect;
	return SDL_max(1, (SDL_min(r.w, r.h) * 3 + 384) / 768);
}

/* Messages ("State saved.", "Load failed."...): bottom left of the touchscreen (the
 * bottom screen), in the band below the picture, at the FPS counter's size. */
static bool shotPending; /* Take Screenshot: capture the next frame drawn */

static void draw_osd(void) {
	const char* osd = ui_osd_text();
	if (!osd || menuOpen || shotPending || barShown > 0) return; /* (the quick bar shows it) */
	int s = ui_touch_screen();
	SDL_Rect r = screens[s].rect;
	bool gameHere = nScreens == 1 || s == game_screen() || !((sec.mc || sec.logoOnly) && cfg->map);
	SDL_Rect img = gameHere ? ui_image_rect(s, game_tex_w(), game_tex_h(), game_scale()) : ui_image_rect(s, map_tex_w(), map_tex_h(), map_scale());
	int gap = r.h - (img.y + img.h);
	int fpx = small_text_px(s);
	int fy = gap >= 7 * fpx + 2 ? img.y + img.h + (gap - 7 * fpx) / 2 : r.h - fpx * 9;
	int fx = img.x + fpx * 2, cy = fy + fpx * 7 / 2, cap = fpx * 6, sh = SDL_max(1, fpx / 2);
	/* too long for the picture's width: a little smaller, then on as many lines as it needs, going up */
	int room = img.w - fpx * 4, w = ui_font_width_as_is(TF_BOLD, cap, osd);
	if (w > room) cap = SDL_max(cap * 3 / 4, (int) ((long long) cap * room / w));
	if (ui_font_width_as_is(TF_BOLD, cap, osd) > room) {
		int y = fy + fpx * 7 - ui_font_wrap_height(TF_BOLD, room, cap, osd);
		ui_font_wrap(s, TF_BOLD, fx + sh, y + sh, room, cap, osd, (SDL_Color) { 0, 0, 0, 255 });
		ui_font_wrap(s, TF_BOLD, fx, y, room, cap, osd, C_TEXT);
		return;
	}
	ui_font_text(s, TF_BOLD, fx + sh, cy + sh, cap, osd, (SDL_Color) { 0, 0, 0, 255 }, -1);
	ui_font_text(s, TF_BOLD, fx, cy, cap, osd, C_TEXT, -1);
}

/* (logo_draw, the logo at its own size on a canvas (GEN-1): second.c. The logo's picture comes from here: second.h's
 * logoLoad / logoFree hooks, the player's own, a scraped or the extracted
 * logo as ui_logo_surface finds it, locked for reading) */
/* A HUD game's logo, kept decoded: its backdrops are built again as the level's name or the held picture change, and the
 * first build went to the SD card for the file in the middle of a frame (100-230 ms in Ninja Five-O, Sonic Advance 3). */
static SDL_Surface* hudLogoSurf;
static bool hudLogoPixel;
static int hudLogoSub;

static void hud_logo_surface_drop(void) {
	if (hudLogoSurf) SDL_FreeSurface(hudLogoSurf);
	hudLogoSurf = NULL;
}

/* A game with a HUD or a fight picture draws its logo in a frame, so the decoded logo is kept (a fight's first frame read and
 * decoded the file: 68-70 ms in Zoids: Legacy and Advance Wars 2) */
static bool logo_kept(void) {
	return hud.hudProf || hud.combatProf || tallProf;
}

static SDL_Surface* hud_logo_surface(bool* pixelArt, int* sub) {
	if (!logo_kept()) return ui_logo_surface(cfg, sec.romPath, logo_code(), emu.romCrc, pixelArt, sub);
	if (!hudLogoSurf) hudLogoSurf = ui_logo_surface(cfg, sec.romPath, logo_code(), emu.romCrc, &hudLogoPixel, &hudLogoSub);
	*pixelArt = hudLogoPixel, *sub = hudLogoSub;
	return hudLogoSurf;
}

/* (the logo's file read now, at the start or when the logo changes, where the frame has no hurry) */
static void hud_logo_prime(void) {
	hud_logo_surface_drop();
	if (!logo_kept()) return;
	bool pixelArt;
	int sub;
	hud_logo_surface(&pixelArt, &sub);
}

static bool logo_load(LogoPic* p, int* sub) {
	bool pixelArt = false;
	SDL_Surface* lg = hud_logo_surface(&pixelArt, sub);
	if (!lg) return false;
	SDL_LockSurface(lg);
	p->px = lg->pixels, p->w = lg->w, p->h = lg->h, p->pitch = lg->pitch, p->own = lg;
	return true;
}
static void logo_free(LogoPic* p) {
	SDL_Surface* lg = p->own;
	SDL_UnlockSurface(lg);
	if (lg != hudLogoSurf) SDL_FreeSurface(lg); /* (the kept one is the cache's own) */
}

/* The game's logo as a GBA screen would show it: centred on dark grey in a
 * 240x160 picture, at half strength (nothing live to show), drawn with the second screen's scaling and the LCD grid.
 * Logos extracted from the ROM are at GBA resolution; a user's own logo
 * that's bigger stays a high-resolution image (logoCanvasTex NULL). */
static void make_logo_canvas(void) {
	ui_free_image(logoCanvasTex);
	/* (the picture: second.c second_idle_picture; GB-3 plain grey, GEN-11 a
	 * scraped logo on a canvas of sub pixels per GBA pixel) */
	uint32_t* pic = NULL;
	int w = 0, h = 0, sub = 1;
	int kind = second_idle_picture(&pic, &w, &h, &sub);
	if (kind == IDLE_NONE) return;
	logoCanvas2x = kind == IDLE_PIC_2X;
	logoSub = logoCanvas2x ? 1 : sub;
	if (kind == IDLE_NOPIC) return;
	/* with the Game Boy screen size, its middle 160x144, unless the logo goes past that */
	const uint32_t* from = pic;
	int rows = w;
	logoShrunk = false;
	if (second_native() && !logoCanvas2x) {
		int x0 = emu.picX * sub, y0 = emu.picY * sub, x1 = x0 + emu.picW * sub, y1 = y0 + emu.picH * sub;
		for (int y = 0; y < h && !logoShrunk; ++y) {
			for (int x = 0; x < w; ++x) {
				if ((y < y0 || y >= y1 || x < x0 || x >= x1) && pic[y * w + x] != second_idle_back()) logoShrunk = true;
			}
		}
		if (!logoShrunk) from = &pic[y0 * w + x0], w = x1 - x0, h = y1 - y0;
	}
	for (int i = 0; i < nViews; ++i) {
		logoCanvasTex[i] = SDL_CreateTexture(views[i].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, w, h);
		if (!logoCanvasTex[i]) continue;
		SDL_SetTextureBlendMode(logoCanvasTex[i], SDL_BLENDMODE_NONE);
		if (logoSub > 1 || logoShrunk) SDL_SetTextureScaleMode(logoCanvasTex[i], SDL_ScaleModeLinear);
		ui_update_texture(logoCanvasTex[i], from, rows * 4);
	}
	free(pic);
}


#include "ww_twisted.inc"
#include "gb_tilt.inc" /* (GB-17: a Game Boy cartridge's tilt sensor) */

static void draw_game(void);
static void draw_menu(void);
/* what's behind "Quit GBA DS?" in a game: the game, and the menu when it's open */
static void game_under(void* arg) {
	(void) arg;
	draw_game();
	if (menuOpen) draw_menu();
}

/* GEN-36, GB-19: a game's motor goes on and off from frame to frame, and each change was a command to the device's,
 * which the RG DS Plus froze under (Drill Dozer: up to 60 in a second). One pulse that runs out by itself, then a rest,
 * as WWT-11's: for every game with a motor, Game Boy, GBA and through the Game Boy Player.
 * Called once a frame; returns what ui_rumble is to keep the motor at: nothing. */
static int gbRumWait;   /* frames until the next pulse can start */
static long gbRumPulses;
static float gb_rumble(float level) {
	if (gbRumWait > 0) {
		--gbRumWait;
	} else if (level > 0.05f && cfg->rumbleStrength > 0) {
		ui_rumble_once(WW_RUMBLE_CAP * SDL_clamp(cfg->rumbleStrength, 0, 100) / 100.0f, WW_RUMBLE_ON * 1000 / 60);
		gbRumWait = WW_RUMBLE_ON + WW_RUMBLE_OFF - 1;
		++gbRumPulses;
	}
	return 0;
}

/* the second screen's scale for a picture made at 2x (the HUD's): Pixel Perfect in whole GBA pixels, as a
 * GBA-sized picture on that screen is */
static const char* map_scale_2x(void) {
	return strcmp(map_scale(), "integer") ? map_scale() : "integer-2x";
}

/* the logo's picture (make_logo_canvas), or the idle grey, on the second screen */
static void draw_logo_canvas(int s) {
	int w = map_tex_w(), h = map_tex_h();
	if (logoShrunk && second_native()) {
		SDL_Rect area = ui_image_rect(s, w, h, map_scale());
		uint8_t g = second_idle_back() & 0xFF;
		ui_fill(s, area, (SDL_Color) { g, g, g, 255 });
		ui_image(s, logoCanvasTex, GBA_W * logoSub, GBA_H * logoSub, "fit", &area);
	} else if (logoSub > 1) {
		/* a scraped logo at full resolution (GEN-11): its picture made at
		 * LOGO_SUB pixels per GBA pixel, onto where the GBA picture goes */
		SDL_Rect area = ui_image_rect(s, w, h, map_scale());
		ui_image(s, logoCanvasTex, w * logoSub, h * logoSub, "stretch", &area);
	} else {
		ui_image_pixels(s, logoCanvasTex, w, h, map_scale(), SHADER_ON | UI_PIX_UPSCALE);
	}
}

/* GEN-30: the game's striped wipe over the second screen (second_stripes): its bars, in the picture's place and on to the
 * screen's edges */
static void draw_stripes(int s, int wide) {
	const SDL_Rect pic = ui_image_rect(s, map_tex_w(), map_tex_h(), map_scale());
	const int sw = screens[s].rect.w, sh = screens[s].rect.h, cover = wide * pic.w / GBA_W;
	const int rows = GBA_H / STRIPE_ROWS;
	for (int b = -rows; b < rows * 2; ++b) {
		const int y0 = SDL_max(0, pic.y + b * pic.h / rows), y1 = SDL_min(sh, pic.y + (b + 1) * pic.h / rows);
		if (y1 <= y0) continue;
		const int x0 = b & 1 ? pic.x + pic.w - cover : 0, x1 = b & 1 ? sw : pic.x + cover;
		ui_fill(s, (SDL_Rect) { x0, y0, x1 - x0, y1 - y0 }, (SDL_Color) { 0, 0, 0, 255 });
	}
}

static void draw_game(void) {
	bool dim = false;
	int shown = second_shown(&dim); /* (second.c: which picture the second screen shows) */
	bool mapOn = shown != SHOWN_OFF; /* logo-only games: the logo stands in for the map */
	for (int s = 0; s < nScreens; ++s) {
		bool showGame = nScreens == 1 ? !(singleShowsMap && mapOn) : (s == game_screen() || !mapOn);
		SDL_Rect r = screens[s].rect;
		if (showGame) {
			if (nScreens == 2 && !mapOn && s != game_screen()) {
				/* no map: the other screen black, in its bezel if it has one (a Game Boy game's:
				 * idle grey, the same as a logo's, with no logo: GB-3) */
				if (emu_is_gb(&emu) && (logoCanvasTex[0] || logoCanvasTex[1]))
					draw_logo_canvas(s);
				if (overlay_on(s)) draw_overlay(s, 1);
				continue;
			}
			ui_image_pixels(s, game_textures(), game_tex_w(), game_tex_h(), game_scale(), SHADER_ON | UI_PIX_UPSCALE);
			if (hud.hudProf && hud.hudOn && hud.hudAlt && hud.hudProf->hud.alt.dimGame) {
				/* (the phase banner moved to the other screen) */
				SDL_Rect img = ui_image_rect(s, game_tex_w(), game_tex_h(), game_scale());
				ui_fill(s, img, (SDL_Color) { 0, 0, 0, 150 });
			}
			if (overlay_on(s)) draw_overlay(s, 0);
			if (cfg->showFps) {
				/* sized to sit in the empty band above the picture */
				char buf[48];
				snprintf(buf, sizeof(buf), "%.1f FPS  %d%%", fps, (int) (speedPct + 0.5));
				SDL_Rect img = ui_image_rect(s, game_tex_w(), game_tex_h(), game_scale());
				int gap = img.y;
				int fpx = small_text_px(s);
				int fy = gap >= 7 * fpx + 2 ? (gap - 7 * fpx) / 2 : fpx * 2;
				int fx = img.x + fpx * 2;
				ui_text(s, fx + 1, fy + 1, fpx, buf, (SDL_Color) { 0, 0, 0, 255 });
				ui_text(s, fx, fy, fpx, buf, C_TEXT);
			}
			continue;
		}
		/* the map screen */
		if (ww_wheel_shown()) {
			/* WarioWare: Twisted!'s Touch mode: the menu's wheel, turned with the dial (WWT-4) */
			ww_wheel_update();
			ui_fill(s, (SDL_Rect) { 0, 0, r.w, r.h }, borderColor);
			ui_image_pixels(s, ww.tex, GBA_W, GBA_H, map_scale(), SHADER_ON | UI_PIX_UPSCALE);
		} else if (ww_gyro_shown()) {
			/* Gyro mode: the logo on white, tilting with the sensor (WWT-2) */
			ww_gyro_update();
			ui_fill(s, (SDL_Rect) { 0, 0, r.w, r.h }, borderColor);
			ui_image_pixels(s, ww.tex, GBA_W, GBA_H, map_scale(), SHADER_ON | UI_PIX_UPSCALE);
		} else if (shown == SHOWN_COMBAT) {
			ui_fill(s, (SDL_Rect) { 0, 0, r.w, r.h }, borderColor);
			ui_image_pixels(s, combatTex, sec.mapW, sec.mapH, map_scale(), SHADER_ON | UI_PIX_UPSCALE);
		} else if (shown == SHOWN_HUD) {
			/* the HUD picture is at 2x: a grid cell per GBA pixel */
			ui_fill(s, (SDL_Rect) { 0, 0, r.w, r.h }, borderColor);
			if (hud.hooks.layers) hud_layers_draw(s, map_scale_2x(), (SHADER_ON ? 2 : 0) | UI_PIX_UPSCALE);
			else ui_image_pixels(s, hudTex, HUD_CW, HUD_CH, map_scale_2x(), (SHADER_ON ? 2 : 0) | UI_PIX_UPSCALE);
		} else if (shown == SHOWN_MAP) {
			ui_fill(s, (SDL_Rect) { 0, 0, r.w, r.h }, borderColor);
			if (map_native()) ui_image_pixels(s, gbMapTex, map_tex_w(), map_tex_h(), map_scale(), SHADER_ON | UI_PIX_UPSCALE);
			else ui_image_pixels(s, mapTex, sec.mapW, sec.mapH, map_scale(), SHADER_ON | UI_PIX_UPSCALE);
		} else if ((logoCanvasTex[0] || logoCanvasTex[1]) && logoCanvas2x) {
			/* hud.logoScale: the logo made at 2x like the HUD picture, a grid cell per GBA pixel */
			ui_image_pixels(s, logoCanvasTex, HUD_CW, HUD_CH, map_scale_2x(), (SHADER_ON ? 2 : 0) | UI_PIX_UPSCALE);
		} else if (logoCanvasTex[0] || logoCanvasTex[1]) {
			/* no map yet (title screen, intro...): the game's logo, as if the
			 * game drew it on a second GBA screen */
			draw_logo_canvas(s);
		} else if (logoTex[0] || logoTex[1]) {
			/* a user's high-resolution logo: fitted to where the picture goes */
			SDL_Rect area = ui_image_rect(s, map_tex_w(), map_tex_h(), map_scale());
			ui_image(s, logoTex, logoW, logoH, logoPixel ? "integer" : "fit", &area);
		} else if (sec.logoOnly) {
			/* no logo to show (none extracted for this game yet): its name */
			const MapProfile* tp = profile_find(emu.gameCode);
			SDL_Rect area = ui_image_rect(s, map_tex_w(), map_tex_h(), map_scale());
			int in = area.w / 10;
			area = (SDL_Rect) { area.x + in, area.y + in, area.w - in * 2, area.h - in * 2 };
			if (tp) ui_title_block(s, area, game_title(), (int) (ui_px(s) * 14), (SDL_Color) { 236, 236, 244, 255 });
		}
		/* (GEN-30: fading with the game screen, the picture and not the bezel) */
		int fadeBlack = ww_wheel_shown() || ww_gyro_shown() ? 0 : second_fade_black(shown);
		const int fadeWhite = second_fade_white(shown);
		if (fadeWhite > 0) ui_fill(s, ui_image_rect(s, map_tex_w(), map_tex_h(), map_scale()), (SDL_Color) { 255, 255, 255, (Uint8) fadeWhite });
		if (fadeBlack > 0) ui_dim(s, (Uint8) fadeBlack); /* (over the white, as the core has it: from white to black) */
		if (shown != SHOWN_OFF && second_stripes() > 0) draw_stripes(s, second_stripes());
		if (sec.blackLevel > 0 && sec.blackTo) { /* (the profile's blackIf to a colour: a pause) */
			ui_fill(s, ui_image_rect(s, map_tex_w(), map_tex_h(), map_scale()),
			        (SDL_Color) { sec.blackTo & 0xFF, sec.blackTo >> 8 & 0xFF, sec.blackTo >> 16 & 0xFF, (Uint8) sec.blackLevel });
		}
		/* whatever this screen shows: map, HUD, logo or nothing */
		if (overlay_on(s)) draw_overlay(s, 1);
		if (dim) ui_dim(s, 120);
		if (sec.blackLevel > 0 && !sec.blackTo) ui_dim(s, (Uint8) sec.blackLevel); /* (the profile's blackIf: a pause) */
	}
	draw_osd();
}

static void close_ach(void) {
	if (achOpen) ra_list_close();
	achOpen = false;
}

/* the list's area: below the Back / title boxes */
static SDL_Rect ach_area(int scr) {
	return pg_geom(scr).body;
}

/* the pause menu, sliding up while it opens (or down while it closes, drawn over the game running) */
static void draw_menu_slid(void) {
	int ts = ui_touch_screen(), k = menuSlide ? ui_slide_kind(ts) : 0;
	if (k != UI_SLIDE_UP && k != UI_SLIDE_DOWN) {
		if (menuOpen) draw_menu();
		return;
	}
	float t = ui_slide_t(ts);
	int h = screens[ts].rect.h, dy = k == UI_SLIDE_UP ? (int) ((1.0f - t) * h) : (int) (t * h);
	ui_slide(ts, 0, dy, NULL);
	menuSlideDy = dy;
	draw_menu();
	menuSlideDy = 0;
	ui_slide(ts, 0, 0, NULL);
}

static void open_menu(void) {
	qpRow = QP_RESUME, qpCol = 0, qpAsk = false, qpArmed = false, qpPressRow = -1;
	bar_close();
	barShown = 0;
	cheatsOpen = false;
	patchesOpen = false;
	close_ach();
	scopeAll = false;
	set_page(0);
	menuOpen = true;
	menuSel = 0;
	menuPressed = -1;
	menuNote[0] = 0;
	armedItem = -1;
	patchlist_look(cfg); /* (GEN-39) */
}

/* ---- settings in layers (docs/MENUS.md): states/prefs.cfg for all games,
 * states/<game>.cfg over it for this one. uniCfg holds the settings for all
 * games while the game runs (cfg has this game's put over them). */
static Config uniCfg;
static const char* const gameHeader = "# this game's own settings: they win over the ones for all games";
static const char* const prefsHeader = "# written by gba-ds's menus; overrides gba-ds.cfg";

static void game_keys_reload(void) {
	nGameKeys = config_kv_keys(gp.settings, 48, gameKeys);
}

static void write_setting(const char* path, const char* header, const Config* c, const Setting* st) {
	char lines[2][2][24];
	const char* kv[2][2];
	int n = config_setting_lines(c, st, lines);
	for (int i = 0; i < n; ++i) kv[i][0] = lines[i][0], kv[i][1] = lines[i][1];
	config_kv_update(path, header, n, kv);
}
/* st's value is the same in a and b, as the files have it */
static bool setting_same(const Config* a, const Config* b, const Setting* st) {
	char x[2][2][24], y[2][2][24];
	int n = config_setting_lines(a, st, x);
	if (config_setting_lines(b, st, y) != n) return false;
	for (int i = 0; i < n; ++i)
		if (strcmp(x[i][0], y[i][0]) || strcmp(x[i][1], y[i][1])) return false;
	return true;
}
static void layer_remove(const char* path, const Setting* st);
/* this game's value after a step: kept in its own file, or, when it has come back to the one for all
 * games, taken out of it, so that it isn't counted as a change and follows all games' again. (One chosen
 * for this game in "Change ... for which games?" stays even when it's the same: sh_keep.) */
static void write_game_setting(const Setting* st) {
	if (setting_same(cfg, &uniCfg, st)) layer_remove(gp.settings, st);
	else write_setting(gp.settings, gameHeader, cfg, st);
	game_keys_reload();
}
static void prefs_file(char* out, size_t n) {
	snprintf(out, n, "%s/prefs.cfg", cfg->stateDir);
}

/* a choice made some other way (the hotkeys, the overlay page): kept in the layer
 * in force, this game's own file if it has a value there, else all games' */
static void commit_current(const char* key) {
	const Setting* st = config_setting(key);
	if (!st) return;
	if (game_has(st)) {
		write_game_setting(st);
	} else {
		char path[1100];
		prefs_file(path, sizeof(path));
		config_setting_copy(&uniCfg, cfg, st);
		write_setting(path, prefsHeader, &uniCfg, st);
	}
}

/* put a changed setting to use in the game now */
static void setting_applied(const Setting* st) {
	const char* k = st->key;
	if (!strcmp(k, "shader") || !strcmp(k, "lcd_strength") || !strcmp(k, "gb_shader")) {
		if (cfg->shader != SH_OFF) cfg->shaderLast = cfg->shader;
		ui_shader(shader_now());
		rebuild_textures();
	} else if (!strcmp(k, "color_correction") || !strcmp(k, "gb_correction")) {
		ui_color_correction(correction_mode());
		rebuild_textures(); /* (every picture given again, through it or not) */
	} else if (!strcmp(k, "gb_size")) {
		rebuild_textures(); /* (the game's texture is another size) */
	} else if (!strcmp(k, "smooth")) {
		/* the scaling filter: the game's picture reads it as it's drawn; the
		 * other pictures take Smooth from the hint when they're made */
		SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, cfg->filter == FILTER_SMOOTH ? "linear" : "nearest");
		ui_shader(shader_now()); /* (an upscaler turns every shader off; Sharp and Smooth give it back) */
		rebuild_textures(); /* (and the subpixels' brightening and the dot matrix with it) */
	} else if (!strcmp(k, "lcd_ghosting") || !strcmp(k, "gb_ghosting")) {
		ghostHave = false;
	} else if (!strcmp(k, "swap")) {
		if (ui_one_display()) ui_layout(); /* (which end the game is at) */
		if (emu_fb_ready(&emu)) {
			for (int i = 0; i < nViews; ++i) game_upload(i, NULL, GBA_W);
		}
		tall_put(); /* (a live view: each screen's own half) */
	} else if (!strcmp(k, "single_layout") || !strcmp(k, "single_size") || !strcmp(k, "pad_cover")) {
		ui_layout(); /* (the screens are cut again from the window) */
		overlays_reload();
		gameTexAll = true;
	} else if (!strcmp(k, "screen_match") || !strcmp(k, "screen_placement")) {
		ui_layout_pictures();
		overlays_reload(); /* (overlays can be made for each: overlay files) */
		gameTexAll = true;
	} else if (!strncmp(k, "brightness_", 11)) {
		ui_brightness(cfg->brightTop, config_bright_bottom(cfg));
	} else if (!strcmp(k, "rumble_strength")) {
		ui_rumble_pulse(cfg->rumbleStrength / 100.0f, 250); /* a buzz to feel it by */
	} else if (!strcmp(k, "match_display")) {
		pacedFallback = false;
		pacing_update();
	} else if (!strcmp(k, "rewind") || !strcmp(k, "rewind_seconds")) {
		rewind_setup();
	} else if (!strcmp(k, "custom_logos") || !strcmp(k, "logo_background")) {
		logo_refresh(); /* (every picture the idle logo is in, made again) */
	} else if (!strcmp(k, "ab_swap") || !strncmp(k, "button_", 7)) {
		fb_default();
	} else if (!strcmp(k, "pinball_live")) {
		snprintf(menuNote, sizeof(menuNote), tr("Takes effect after you restart GBA DS"));
	} else if (!strcmp(k, "cpu_boost")) {
		second_cpu_speed_apply(); /* (at once: GTA-8) */
	}
}

static void rows_note(const char* what, bool all, bool kept) {
	if (menuNote[0] && !strcmp(menuNote, tr("Takes effect after you restart GBA DS"))) return;
	snprintf(menuNote, sizeof(menuNote), "%s", all && kept ? tr("Saved for all games. This game keeps its own value")
	                                           : all       ? tr("Saved for all games") : tr("Saved as a per-game setting"));
	(void) what;
}

/* where a setting stands on its list (or its number), to tell when a step wrapped round */
static int step_pos(const Config* c, const Setting* st) {
	if (st->nChoices) return config_setting_index(c, st);
	return *(const int*) ((const char*) c + st->off);
}

/* step row `key` by dir, for all games or this game. For this game the list has
 * one more place, "same as all games": stepping past either end of the list
 * from a value of this game's own takes it away (row_reset) */

static void row_reset(const char* key);
static void row_change(const char* key, int dir, bool all) {
	menuNote[0] = 0;
	const Setting* st = config_setting(key);
	if (!st) return;
	const char* off = row_disabled(key);
	if (off) {
		snprintf(menuNote, sizeof(menuNote), "%s", off);
		return;
	}
	char path[1100];
	if (all) {
		if (!config_setting_step(&uniCfg, st, dir)) return;
		prefs_file(path, sizeof(path));
		write_setting(path, prefsHeader, &uniCfg, st);
		bool kept = game_has(st);
		if (!kept) {
			config_setting_copy(cfg, &uniCfg, st);
			setting_applied(st);
		}
		rows_note(key, true, kept);
	} else {
		int before = step_pos(cfg, st);
		bool had = game_has(st);
		if (!config_setting_step(cfg, st, dir)) return;
		int after = step_pos(cfg, st);
		if (had && (dir > 0 ? after < before : after > before)) {
			row_reset(key); /* (round the end of the list: back to the value for all games) */
			return;
		}
		write_game_setting(st);
		setting_applied(st);
		if (game_has(st)) rows_note(key, false, false);
		else snprintf(menuNote, sizeof(menuNote), "%s", tr("Back to the all-games value"));
	}
	fprintf(stderr, "setting: %s = %s (%s)\n", key, st->choices ? st->choices[config_setting_index(cfg, st) < 0 ? 0 : config_setting_index(cfg, st)].value : "?", all ? "all games" : "this game");
}

/* X: this game goes back to the value for all games */
static void row_reset(const char* key) {
	menuNote[0] = 0;
	const Setting* st = config_setting(key);
	if (!st) return;
	if (!game_has(st)) {
		snprintf(menuNote, sizeof(menuNote), tr("Already the all-games value"));
		return;
	}
	char lines[2][2][24];
	const char* keys[2];
	int n = config_setting_lines(cfg, st, lines);
	for (int i = 0; i < n; ++i) keys[i] = lines[i][0];
	config_kv_remove(gp.settings, n, keys);
	game_keys_reload();
	config_setting_copy(cfg, &uniCfg, st);
	setting_applied(st);
	snprintf(menuNote, sizeof(menuNote), tr("Back to the all-games value"));
}

/* ---- the pause menu's All settings (issue #112): library.c's tabbed Settings,
 * for this game, with the layers here: 0 GBA DS's default (configBase), 1 all
 * games (prefs.cfg), 2 this game (states/<game>.cfg) */
static char prefsKeys[200][40];
static int nPrefsKeys;
static void prefs_keys_reload(void) {
	char path[1100];
	prefs_file(path, sizeof(path));
	nPrefsKeys = config_kv_keys(path, 200, prefsKeys);
}
static bool all_has(const Setting* st) {
	char lines[2][2][24];
	int n = config_setting_lines(cfg, st, lines);
	for (int i = 0; i < n; ++i)
		for (int j = 0; j < nPrefsKeys; ++j)
			if (!strcmp(prefsKeys[j], lines[i][0])) return true;
	return false;
}
static int sh_layer(const Setting* st) {
	return game_has(st) ? 2 : all_has(st) ? 1 : 0;
}
static void sh_value_at(const Setting* st, int layer, char* out, size_t n) {
	out[0] = 0;
	if (layer == 0) config_setting_text(&configBase, st, out, n);
	else if (layer == 1 && all_has(st)) config_setting_text(&uniCfg, st, out, n);
	else if (layer == 2 && game_has(st)) config_setting_text(cfg, st, out, n);
}
static void sh_change(const char* key, int dir) {
	row_change(key, dir, !config_key_per_game(key)); /* (a setting no game has its own of: for all games) */
}
static void layer_remove(const char* path, const Setting* st) {
	char lines[2][2][24];
	const char* keys[2];
	int n = config_setting_lines(cfg, st, lines);
	for (int i = 0; i < n; ++i) keys[i] = lines[i][0];
	config_kv_remove(path, n, keys);
}
/* the value in force kept for a layer: this game's own, all games' (this game's
 * own goes), or back to the default (both go) */
static void sh_keep(const char* key, int layer) {
	const Setting* st = config_setting(key);
	if (!st) return;
	if (layer == 2 && !config_key_per_game(key)) layer = 1; /* (no game has its own of it) */
	char path[1100];
	prefs_file(path, sizeof(path));
	if (layer == 2) {
		if (!game_has(st)) write_setting(gp.settings, gameHeader, cfg, st);
	} else if (layer == 1) {
		config_setting_copy(&uniCfg, cfg, st);
		write_setting(path, prefsHeader, &uniCfg, st);
		if (game_has(st)) layer_remove(gp.settings, st);
	} else {
		if (game_has(st)) layer_remove(gp.settings, st);
		if (all_has(st)) layer_remove(path, st);
		config_setting_copy(&uniCfg, &configBase, st);
		config_setting_copy(cfg, &configBase, st);
		setting_applied(st);
	}
	game_keys_reload();
	prefs_keys_reload();
	char v[64];
	config_setting_text(cfg, st, v, sizeof(v));
	fprintf(stderr, "setting: %s = %s (kept for %s)\n", key, v, layer == 2 ? "this game" : layer == 1 ? "all games" : "the default");
}
static const char* sh_disabled(const char* key) {
	return row_disabled(key);
}
/* rows this game can't use are left out (GEN-14's toggle, the pinball games' view, GTA's CPU, Game Boy rows) */
static bool sh_shown(const char* key) {
	if (!strcmp(key, "@hardcore")) return ra_enabled() && ra_hardcore_menu(cfg->raHardcore); /* (GEN-16: hidden until approved) */
	if (!strcmp(key, "cpu_boost")) return cpuBoostSupported;
	if (!strcmp(key, "pinball_live")) return tallSupported;
	if (!strcmp(key, "@turning") || !strcmp(key, "toggle_button")) return toggle_supported();
	if (!strncmp(key, "gb_", 3)) return emu_is_gb(&emu);
	if (!strcmp(key, "custom_logos") || !strcmp(key, "@logofolder")) return !emu_is_gb(&emu);
	return true;
}
/* a change library.c made itself (a colour, the logos' folder): all games' too, and put to use */
static void sh_applied(const char* key) {
	snprintf(uniCfg.borderColor, sizeof(uniCfg.borderColor), "%s", cfg->borderColor);
	snprintf(uniCfg.bezelInner, sizeof(uniCfg.bezelInner), "%s", cfg->bezelInner);
	snprintf(uniCfg.bezelOuter, sizeof(uniCfg.bezelOuter), "%s", cfg->bezelOuter);
	snprintf(uniCfg.logoFolder, sizeof(uniCfg.logoFolder), "%s", cfg->logoFolder);
	if (!strcmp(key, "border_color")) {
		unsigned bc = (unsigned) strtoul(cfg->borderColor, NULL, 16);
		borderColor = (SDL_Color) { (bc >> 16) & 0xFF, (bc >> 8) & 0xFF, bc & 0xFF, 255 };
	} else if (!strcmp(key, "logo_folder")) {
		logo_refresh();
	} else {
		overlayMode[0][0] = overlayMode[1][0] = 0; /* (the bezel made again in its colours) */
		bezelKey[0][0] = bezelKey[1][0] = 0;
	}
}
static void sh_backdrop(void* arg) {
	(void) arg;
	draw_game();
	for (int s = 0; s < nScreens; ++s)
		if (s != ui_touch_screen()) ui_dim(s, 170);
}
/* behind Settings while it slides in and out: the pause menu over the game, the rest dimmed */
static void sh_under(void) {
	game_under(NULL);
	if (!menuOpen) /* (the menu dims them itself) */
		for (int s = 0; s < nScreens; ++s)
			if (s != ui_touch_screen()) ui_dim(s, 170);
}
static bool activate(int item, enum GameExit* exitTo);
static void sh_drop(const char* key) {
	row_reset(key);
	menuNote[0] = 0;
}
static bool sh_extra(const char* id, char* out, size_t n) {
	int k = 0;
	if (!strcmp(id, "@hardcore")) {
		snprintf(out, n, "%s", ra_hardcore() ? tr("On") : tr("Off"));
		return true;
	}
	if (!strcmp(id, "@patches")) {
		if (patchChoice.nOn <= 0) return false;
		k = patchChoice.nOn;
	} else {
		for (int i = 0; i < cheats.n; ++i) k += cheats.items[i].on;
		if (!k) return false;
	}
	snprintf(out, n, tr("%d on"), k);
	return true;
}
static void sh_action(const char* id) {
	enum GameExit unused;
	if (!strcmp(id, "@hardcore")) {
		/* (GEN-16: either way the game starts over, so it asks first) */
		bool on = !ra_hardcore();
		if (!ui_confirm(game_under, NULL, on ? tr("Start over in hardcore?") : tr("Start over in casual?"), tr("Cancel"), tr("Start over"), "hardcore switch"))
			return;
		armedItem = M_HARDCORE;
		activate(M_HARDCORE, &unused);
		return;
	}
	activate(!strcmp(id, "@patches") ? M_PATCHES : M_CHEATS, &unused);
}
/* the game's name in the menus (issue #112, as the game list: GEN-33): a romhack's own title, the release's, else the file's */
static const char* game_title(void) {
	const char* t = profile_mod_title(emu.gameCode, emu.fileCrc); /* (GEN-33) */
	if (!t) t = profile_title(emu.gameCode);
	return t ? t : gp.base[0] ? gp.base : "this game";
}
static SettingsHost* game_host(void) {
	static SettingsHost host;
	host = (SettingsHost) { .game = game_title(), .layer = sh_layer, .value_at = sh_value_at, .change = sh_change,
		                    .keep = sh_keep, .disabled = sh_disabled, .shown = sh_shown, .applied = sh_applied, .backdrop = sh_backdrop,
		                    .drop = sh_drop, .extra = sh_extra, .action = sh_action, .under = sh_under };
	return &host;
}
static void settings_open_in_game(int tab) {
	SettingsHost* host = game_host();
	game_keys_reload();
	prefs_keys_reload();
	settings_in_game(cfg, host, tab);
}
/* The pause menu's Cheats and Patches (issue #112): Game options' own pages, for this game. Cheats
 * switched are read again and run at once; patches switched ask to restart the game with them. */
static bool pause_page(bool patches, enum GameExit* exitTo) {
	PatchChoice started = patchStarted; /* (the page treats the choice as the game's next start: put back what this one started with) */
	bool changed = library_game_page(cfg, game_host(), romPath, emu.gameCode, emu.fileCrc, game_screen(), patches);
	patchStarted = started;
	if (!patches) {
		cheats_free(&cheats);
		cheats_load(&cheats, cfg, romPath, emu.gameCode, gp.cheats);
		cheats_sync();
		return false;
	}
	if (!changed) return false;
	if (ui_confirm(game_under, NULL, tr("Restart with these patches?"), tr("Later"), tr("Restart now"), "restart with the patches")) {
		patch_restart(); /* (carrying on from this moment where the saves stay the same) */
		*exitTo = GAME_RELOAD;
		return true;
	}
	snprintf(menuNote, sizeof(menuNote), "%s", tr("The patches change the next time the game starts"));
	return false;
}

/* Display > Game Boy palette / Dual-mode games: back to what the game started with, in the
 * layer they were changed in (a value this game's file got meanwhile goes away) */
static void gb_keys_at_start(void) {
	gbHadGameKey[0] = game_has(config_setting("gb_palette"));
	gbHadGameKey[1] = game_has(config_setting("gb_dual"));
	gbHadGameKey[2] = game_has(config_setting("gb_border"));
	gbpHadGameKey = game_has(config_setting("game_boy_player"));
}
static void gb_discard(void) {
	static const char* const keys[3] = { "gb_palette", "gb_dual", "gb_border" };
	char* const field[3] = { cfg->gbPalette, cfg->gbDual, cfg->gbBorder };
	const char* const start[3] = { gbPaletteAtStart, gbDualAtStart, gbBorderAtStart };
	for (int i = 0; i < 3; ++i) {
		if (!strcmp(field[i], start[i])) continue;
		const Setting* st = config_setting(keys[i]);
		if (!st) continue;
		if (game_has(st) && !gbHadGameKey[i]) row_reset(keys[i]);
		snprintf(field[i], 8, "%s", start[i]);
		commit_current(keys[i]); /* (in the layer in force: this game's file if it has the key, else all games') */
	}
	if (gbp_changed()) { /* (GEN-26: back to what this game started with, the same way) */
		const Setting* st = config_setting("game_boy_player");
		if (st) {
			if (game_has(st) && !gbpHadGameKey) row_reset("game_boy_player");
			cfg->gbp = emu_gbp;
			commit_current("game_boy_player");
		}
	}
	menuNote[0] = 0;
}

static SDL_Rect gb_ask_btn(int scr, int i) {
	MenuGeom g = menu_geom(scr);
	SDL_Rect r = screens[scr].rect;
	int w = SDL_min(r.w - g.margin * 2, g.h * 8), x = r.x - r.x + (r.w - w) / 2;
	return (SDL_Rect) { x, r.h * 11 / 20 + i * (g.h + g.gap), w, g.h };
}
static void draw_gb_ask(int scr) {
	MenuGeom g = menu_geom(scr);
	SDL_Rect r = screens[scr].rect;
	int cy = r.h * 3 / 10;
	ui_label(scr, r.w / 2, cy, g.cap * 5 / 4, tr("Restart required"), C_TEXT);
	ui_font_text(scr, TF_BODY, r.w / 2, cy + g.cap * 3, g.cap * 4 / 5, gbp_changed() ? tr("Game Boy Player counts when the game starts again.") : tr("The new colors count when the game starts again."), C_DIS, 0);
	ui_font_text(scr, TF_BODY, r.w / 2, cy + g.cap * 5, g.cap * 4 / 5, tr("Restarting starts it from the top."), C_DIS, 0);
	const char* label[2] = { tr("Restart now"), tr("Discard changes") };
	for (int i = 0; i < 2; ++i) {
		SDL_Rect b = gb_ask_btn(scr, i);
		ui_key(scr, b, g.rad, i == gbAskSel ? KEY_SEL : KEY_PLAIN);
		ui_label(scr, b.x + b.w / 2, b.y + b.h / 2, g.cap, label[i], C_TEXT);
	}
}
/* true: the game starts again (*exitTo set) */
static bool gb_ask_pick(int i, enum GameExit* exitTo) {
	gbAskOpen = false;
	if (i == 0) {
		patchReloadNext = true; /* (no resume point: it has the old colours, or the old Game Boy Player, in it) */
		*exitTo = GAME_RELOAD;
		return true;
	}
	gb_discard();
	menuOpen = false;
	return false;
}

/* the controller on a settings page (the bar, then the rows) */
static void rows_input(void) {
	int n = rowN[curPage];
	if (btn_pressed(B_DOWN)) rowSel = (rowSel + 1) % (n + 1), menuNote[0] = 0;
	if (btn_pressed(B_UP)) rowSel = (rowSel + n) % (n + 1), menuNote[0] = 0;
	rows_scroll_to_sel();
	if (rowSel == 0) {
		if (btn_pressed(B_LEFT)) scopeAll = false;
		if (btn_pressed(B_RIGHT)) scopeAll = true;
		if (btn_pressed(B_A)) scopeAll = !scopeAll;
		return;
	}
	const char* key = rowKeys[curPage][rowSel - 1];
	bool all = scopeAll || btnNow[B_Y]; /* (Y held with a button: all games) */
	int dir = btn_pressed(B_LEFT) ? -1 : (btn_pressed(B_RIGHT) || btn_pressed(B_A)) ? 1 : 0;
	if (!dir && btn_pressed(B_Y)) dir = 1, all = true;
	if (dir) row_change(key, dir, all);
	if (btn_pressed(B_X) && key[0] != '@') row_reset(key);
}

/* a touch on a settings page, on its own: the bar sets which it changes, a row is
 * changed when the finger lifts on it (the left arrow steps back, the Game tag
 * takes this game's value away, the rest steps forward) */
static void rows_touch(const Pointer* p) {
	int n = rowN[curPage];
	if (p->kind == 1) {
		ignorePointerUp = false;
		rowPressed = -1;
		for (int h = 0; h < 2; ++h)
			if (in_rect(scope_rect(p->screen, h), p->x, p->y)) scopeAll = h == 1, rowSel = 0, menuNote[0] = 0, ignorePointerUp = true;
		for (int i = 1; i <= n; ++i)
			if (srow_shown(i) && in_rect(srow_rect(p->screen, i), p->x, p->y)) rowPressed = i, rowSel = i, rowDragY = p->y, rowDragged = false;
		if (rowPressed < 0) rowDragY = p->y, rowDragged = false;
	} else if (p->kind == 3 && n > ROW_VIS) {
		/* a finger dragged up or down moves the list a row at a time, and no longer counts as a tap */
		int step = SDL_max(1, srow_rect(p->screen, 2).y - srow_rect(p->screen, 1).y);
		if (abs(p->y - rowDragY) >= step) {
			rowTop = SDL_clamp(rowTop + (p->y < rowDragY ? 1 : -1), 0, n - ROW_VIS);
			rowDragY = p->y, rowDragged = true;
			ignorePointerUp = true;
		}
	} else if (p->kind == 2) {
		int i = rowPressed;
		if (!ignorePointerUp && !rowDragged && i >= 1 && srow_shown(i) && in_rect(srow_rect(p->screen, i), p->x, p->y)) {
			const char* key = rowKeys[curPage][i - 1];
			if (key[0] != '@' && rowTagOn[i] && in_rect(rowTag[i], p->x, p->y)) row_reset(key);
			else row_change(key, key[0] != '@' && in_rect(rowBack[i], p->x, p->y) ? -1 : 1, scopeAll);
		}
		rowPressed = -1;
		ignorePointerUp = false;
	}
}

/* Returns true if the session should end (*exitTo set). */
static bool activate(int item, enum GameExit* exitTo) {
	if (confirm_item(item) && armedItem != item) {
		armedItem = item;
		const char* lost = cfg->autoSave ? N_("your place is saved"): N_("unsaved progress is lost");
		if (item == M_HARDCORE) snprintf(menuNote, sizeof(menuNote), ra_hardcore() ? tr("Choose it again to switch to casual. The game restarts.") : tr("Choose it again for hardcore. The game restarts, without cheats, loading or fast forward."));
		else if (item == M_RESTART) snprintf(menuNote, sizeof(menuNote), tr("Choose it again to restart: unsaved progress is lost"));
		else snprintf(menuNote, sizeof(menuNote), tr("Choose it again to close %s (%s)"), item == M_EXIT ? "GBA DS" : tr("the game"), tr(lost));
		return false;
	}
	armedItem = -1;
	switch (item) {
	case M_RESUME:
		menuOpen = false;
		break;
	case M_SHOT:
		menuOpen = false; /* taken from the next frame, without the menu */
		shotPending = true;
		break;
	case M_ACH:
		ra_list_open();
		achOpen = true;
		achPressed = false;
		break;
	case M_CHEATS:
		if (ra_hardcore()) snprintf(menuNote, sizeof(menuNote), tr("Not in hardcore mode (achievements)"));
		else if (!cheats.n && !chtdl_built()) snprintf(menuNote, sizeof(menuNote), tr("No cheats found. See Cheats in the wiki"));
		else pause_page(false, exitTo);
		break;
	case M_PATCHES:
		return pause_page(true, exitTo);
	case M_SLOT:
		slot_step(1);
		break;
	case M_SAVE:
		if (state_save(gp.slot[stateSlot])) {
			char m[96];
			snprintf(m, sizeof(m), tr("State saved to slot %d"), stateSlot);
			ui_osd(m);
			menuOpen = false;
		} else {
			snprintf(menuNote, sizeof(menuNote), tr("Save failed"));
		}
		break;
	case M_LOAD:
		if (ra_hardcore()) {
			snprintf(menuNote, sizeof(menuNote), tr("Not in hardcore mode (achievements)"));
		} else if (!item_enabled(M_LOAD)) {
			snprintf(menuNote, sizeof(menuNote), tr("Nothing saved in slot %d yet"), stateSlot);
		} else if (state_load(gp.slot[stateSlot])) {
			char m[40];
			snprintf(m, sizeof(m), tr("Slot %d loaded"), stateSlot);
			if (!stateWarned) ui_osd(m);
			menuOpen = false;
			return false;
		} else if (stateLoadKind == STATE_FILE_OTHER_CORE) {
			/* (RetroArch's, from another of its GBA cores: issue #39) */
			/* (Settings > Save States says RetroArch's core has to be mGBA) */
			snprintf(menuNote, sizeof(menuNote), tr("Saved by another emulator, so it can't be loaded"));
		} else if (stateLoadKind == STATE_FILE_UNREADABLE) {
			snprintf(menuNote, sizeof(menuNote), tr("This state can't be read"));
		} else if (stateLoadBios == BIOS_REFUSAL_STATE_HAS_BIOS) {
			/* (a RetroArch state from its core with a BIOS file: issue #78; Settings > System has the option) */
			snprintf(menuNote, sizeof(menuNote), tr("Saved with a GBA BIOS. See Settings > System"));
		} else if (stateLoadBios == BIOS_REFUSAL_CORE_HAS_BIOS) {
			snprintf(menuNote, sizeof(menuNote), tr("Saved without a GBA BIOS. See Settings > System"));
		} else {
			snprintf(menuNote, sizeof(menuNote), tr("Load failed"));
		}
		break;
	case M_BUG: {
		/* the moment the menu opened, and the 10 seconds before it */
		char what[200];
		if (ra_hardcore()) snprintf(menuNote, sizeof(menuNote), tr("Not in hardcore mode (achievements)"));
		else if (bug_report(what, sizeof(what))) note_open(false); /* (a note, then it's saved) */
		else snprintf(menuNote, sizeof(menuNote), "%s", what);
		break;
	}
	case M_RESTART:
		if (restart_wanted()) { /* (GB-6, GB-7, GEN-26: the game opens again with its new colours or Game Boy Player) */
			if (gbp_changed()) patchReloadNext = true; /* (from the top: the resume point has the game as it started) */
			*exitTo = GAME_RELOAD;
			return true;
		}
		restart_game();
		menuOpen = false;
		ui_osd("Game restarted");
		break;
	case M_HARDCORE: {
		/* either way the game starts over (a whole run counts as one mode), and the
		 * banner comes up again to say which */
		bool on = !ra_hardcore();
		if (on && ra_host_override_active()) {
			snprintf(menuNote, sizeof(menuNote), "%s", tr("Hardcore is off while a RetroAchievements proxy app is used"));
			break;
		}
		cfg->raHardcore = on;
		save_prefs();
		ra_set_hardcore(on);
		ra_reset_wanted(); /* (rc_client asks for it on switching on: done below for both) */
		cheats_sync();     /* (off in hardcore, back after it) */
		if (!on || ra_hardcore()) {
			restart_game();
			menuOpen = false;
			ra_show_banner();
		} else {
			snprintf(menuNote, sizeof(menuNote), tr("Hardcore needs this game's achievements"));
		}
		break;
	}
	case M_LIBRARY:
		*exitTo = GAME_TO_LIBRARY;
		return true;
	case M_EXIT:
		if (!exitAsked && !ui_confirm_quit(game_under, NULL)) return false; /* ("Quit GBA DS?" first: issue #112) */
		*exitTo = GAME_QUIT_APP;
		return true;
	}
	return false;
}

/* a cap height for text that has to fit maxW */
static int fit_cap_px(int face, int cap, int maxW, const char* text) {
	if (ui_ctr_menus()) {
		/* the 3DS (HW-18): only the pixel font's own sizes, 6 and 7 pixels, and twice them for big text (14 and
		 * 12), the largest that fits, so every label is drawn like Save state's (owner, Dec 25, 2026) */
		static const int steps[] = { 14, 12, 7, 6 };
		for (int i = 0; i < 4; ++i)
			if (steps[i] <= cap && ui_font_width(face, steps[i], tr(text)) <= maxW) return steps[i];
		return 6;
	}
	int w = ui_font_width(face, cap, tr(text));
	return w > maxW && w > 0 ? SDL_max(cap / 2, cap * maxW / w) : cap;
}

/* ---------------------------------------------------------------- the quick panel (issue #112)
 *
 * What HOME opens: the game's name and how many of its settings are its own
 * ("3 changes", opening the list of them), Resume, Save / Load state (L1 / R1
 * the slot), five switches (Fast forward, Rewind, Swap screens, Shader, Mute),
 * Cheats, Patches, Achievements, Screenshot, Bug report, then All settings,
 * Restart and Close (which asks: Keep playing, Close GBA DS, Close game). */

/* the shader hotkey and the quick panel's Shader: off, or back to the last one */
static void shader_switch(bool osd) {
	if (ui_ctr_menus()) return; /* (HW-18: no shaders there) */
	if (ui_upscaling()) { /* (every shader is off while an upscaler is the scaling filter) */
		if (osd) ui_osd("%s", tr("Shader off (a smoothing filter is on)"));
		return;
	}
	if (emu_is_gb(&emu) && strcmp(cfg->gbShader, "same")) { /* (this game has its own pattern: it turns that off and on) */
		snprintf(cfg->gbShader, sizeof(cfg->gbShader), "%s", shader_now() != SH_OFF ? "off" : "dots");
		ui_shader(shader_now());
		commit_current("gb_shader");
		if (osd) ui_osd("%s", shader_now() != SH_OFF ? tr("Shader on") : tr("Shader: Off")); /* (ui_osd translates its format, not a "%s" argument) */
		return;
	}
	set_shader(cfg->shader != SH_OFF ? SH_OFF : cfg->shaderLast > SH_OFF && cfg->shaderLast < SH_COUNT ? cfg->shaderLast : SH_GRID);
	if (osd) ui_osd("%s", tr(shader_label(cfg->shader)));
}

static bool page_has(int page, int item) {
	for (int i = 0; i < pageLen[page]; ++i)
		if (pages[page][i] == item) return true;
	return false;
}

/* this game's own settings, and its patches and cheats if any are on: the "n changes" */
static int qp_changes(void) {
	int n = 0;
	for (int i = 0; i < config_setting_count(); ++i)
		if (game_has(config_setting_at(i))) ++n;
	if (patchChoice.nOn > 0) ++n;
	for (int i = 0; i < cheats.n; ++i)
		if (cheats.items[i].on) {
			++n;
			break;
		}
	return n;
}

typedef struct {
	float u;
	SDL_Rect r, help, row[QP_ROWS];
	int gap;
} QpGeom;
static QpGeom qp_geom(int scr) {
	QpGeom g;
	g.r = screens[scr].rect;
	g.r.x = g.r.y = 0;
	g.u = SDL_min(g.r.h / 768.0f, g.r.w / 600.0f);
	if (ui_ctr_menus()) g.u = g.r.h / 571.0f; /* (HW-18: larger, on its three-across rows) */
	float u = g.u;
	g.gap = (int) (8 * u);
	int side = (int) (16 * u), helpH = (int) (58 * u);
	g.help = (SDL_Rect) { 0, g.r.h - helpH, g.r.w, helpH };
	static const int weight[QP_ROWS] = { 56, 100, 76, 92, 74, 66 };
	int total = 0;
	for (int i = 0; i < QP_ROWS; ++i) total += weight[i];
	int top = (int) (10 * u), avail = g.help.y - top - g.gap * QP_ROWS;
	int y = top;
	for (int i = 0; i < QP_ROWS; ++i) {
		int h = avail * weight[i] / total;
		g.row[i] = (SDL_Rect) { side, y, g.r.w - side * 2, h };
		y += h + g.gap;
	}
	return g;
}
static SDL_Rect qp_cell(const QpGeom* g, int row, int col) {
	SDL_Rect r = g->row[row];
	int n = qpCols[row];
	if (row == QP_HEAD) return r;
	int w = (r.w - g->gap * (n - 1)) / n;
	return (SDL_Rect) { r.x + col * (w + g->gap), r.y, col == n - 1 ? r.x + r.w - (r.x + col * (w + g->gap)) : w, r.h };
}
/* the Close question's buttons: Keep playing, Close GBA DS, (Close game) */
static int qp_ask_n(void) {
	return page_has(PG_GAME, M_LIBRARY) ? 3 : 2;
}
static SDL_Rect qp_ask_box(const QpGeom* g) {
	int h = (int) (220 * g->u);
	return (SDL_Rect) { g->row[0].x, g->r.h / 2 - h / 2, g->row[0].w, h };
}
static SDL_Rect qp_ask_btn(const QpGeom* g, int i) {
	SDL_Rect b = qp_ask_box(g);
	int n = qp_ask_n(), m = (int) (18 * g->u), w = (b.w - m * 2 - g->gap * (n - 1)) / n;
	return (SDL_Rect) { b.x + m + i * (w + g->gap), b.y + b.h - (int) (96 * g->u), w, (int) (70 * g->u) };
}

/* a pixel-art icon (rows of X), h tall, centred on cx, cy; runs of X drawn as one rect */
static void qp_icon(int scr, const char* const* art, int cx, int cy, int h, SDL_Color col) {
	int rows = 0;
	while (art[rows]) ++rows;
	if (!rows) return;
	int w = (int) strlen(art[0]), px = SDL_max(1, (h + rows / 3) / rows); /* (whole pixels, rounded: a shade bigger) */
	int x0 = cx - w * px / 2, y0 = cy - rows * px / 2;
	for (int y = 0; y < rows; ++y)
		for (int x = 0; x < w;) {
			if (art[y][x] != 'X') {
				++x;
				continue;
			}
			int e = x;
			while (art[y][e] == 'X') ++e;
			ui_fill(scr, (SDL_Rect) { x0 + x * px, y0 + y * px, (e - x) * px, px }, col);
			x = e;
		}
}
static bool icon_on_sel; /* the key qp_icon_label draws on is the selected one */
static int qp_icon_w(const char* const* art, int h);
/* an icon and a label side by side, centred in r */
static void qp_icon_label(int scr, SDL_Rect r, float u, const char* const* art, const char* text, int cap, SDL_Color col) {
	int ih = ui_ctr_menus() ? SDL_min(cap, 12) : cap * 3 / 2, gap = (int) (10 * u), iw = qp_icon_w(art, ih); /* (the 3DS: icons at their own size, not doubled with big text) */ /* (the width it's drawn at: on the 3DS whole pixels make it wider than ih) */
	int c = fit_cap_px(TF_BOLD, cap, r.w - iw - gap - (int) (24 * u), text);
	int tw = ui_font_width(TF_BOLD, c, tr(text));
	int x = r.x + (r.w - iw - gap - tw) / 2, cy = r.y + r.h / 2;
	SDL_Color ic = col;
	if (col.r == C_TEXT.r && col.g == C_TEXT.g) ic = qp_icon_col(icon_on_sel, true); /* (the accent on the light theme; the selected key's ink) */
	qp_icon(scr, art, x + iw / 2, cy, ih, ic);
	ui_font_text(scr, TF_BOLD, x + iw + gap, cy, c, text, col, -1);
}

/* how wide qp_icon draws art at h */
static int qp_icon_w(const char* const* art, int h) {
	int rows = 0;
	while (art[rows]) ++rows;
	if (!rows) return 0;
	return (int) strlen(art[0]) * SDL_max(1, (h + rows / 3) / rows);
}
/* the colour of a key's icon: the accent in the light theme (the key's own ink on the selected one) */
static SDL_Color qp_icon_col(bool sel, bool enabled) {
	if (!enabled) return C_DIS;
	if (sel) return ui_sel_ink(); /* (the selected key is the other theme's: its ink) */
	return ui_theme_light() ? ui_accent_color(AC_BTN_SEL) : C_TEXT;
}
/* the small value under a name: white in the dark theme unless it's Off, grey otherwise */
static SDL_Color qp_sub_col(const char* sub, bool sel) {
	bool off = sub && (!strcmp(sub, "Off") || !strcmp(sub, tr("Off")));
	if (sel) return C_TEXT; /* (on the selected key: the name's colour, Off too) */
	if (ui_theme_light()) return C_DIS;
	return off ? C_DIS : C_TEXT;
}
/* a key's icon (with its light beside it: lit 0 / 1, or -1 for none), its name and the value
 * under it, as one block centred in r, the gaps between them even */
static void qp_stack(int scr, SDL_Rect r, float u, bool sel, const char* const* art, int lit, const char* name, int nameCap, const char* sub,
                     SDL_Color iconCol, SDL_Color nameCol) {
	int ih = (int) (26 * u), gap = (int) (8 * u), subCap = (int) ((ui_ctr_menus() ? 15 : 12) * u);
	int nc = fit_cap_px(TF_BOLD, nameCap, r.w - (int) (10 * u), name);
	if (ui_ctr_menus()) {
		/* (the 3DS: the icon as tall as it's drawn, its whole pixels, and the gaps by the space left) */
		int rows = 0;
		while (art[rows]) ++rows;
		ih = rows ? rows * SDL_max(1, (ih + rows / 3) / rows) : ih;
		subCap = 6;
		int used = ih + nc + (sub && sub[0] ? subCap : 0), parts = sub && sub[0] ? 2 : 1;
		gap = SDL_max(2, SDL_min(gap, (r.h - used) / (parts + 2)));
	}
	bool hasSub = sub && sub[0];
	int H = ih + gap + nc + (hasSub ? gap + subCap : 0);
	int top = r.y + (r.h - H) / 2, cx = r.x + r.w / 2;
	int iw = qp_icon_w(art, ih), d = (int) (9 * u), dg = (int) (5 * u);
	int gw = iw + (lit >= 0 ? dg + d : 0), x0 = cx - gw / 2, iy = top + ih / 2;
	qp_icon(scr, art, x0 + iw / 2, iy, ih, iconCol);
	if (lit >= 0) ui_fill_round(scr, (SDL_Rect) { x0 + iw + dg, iy - d / 2, d, d }, lit ? iconCol : (ui_theme_light() ? (SDL_Color) { 170, 171, 182, 255 } : (SDL_Color) { 70, 70, 96, 255 }), d / 2);
	int ny = top + ih + gap + nc / 2;
	ui_font_text(scr, TF_BOLD, cx, ny, nc, name, nameCol, 0);
	if (hasSub) ui_font_text(scr, TF_BODY, cx, ny + nc / 2 + gap + subCap / 2, fit_cap_px(TF_BODY, subCap, r.w - (int) (10 * u), sub), sub, qp_sub_col(sub, sel), 0);
}

static void qp_text2(int scr, SDL_Rect r, float u, const char* a, const char* b, SDL_Color ca) {
	int c1 = fit_cap_px(TF_BOLD, (int) (17 * u), r.w - (int) (12 * u), a);
	if (b && b[0]) {
		ui_font_text(scr, TF_BOLD, r.x + r.w / 2, r.y + r.h / 2 - (int) (10 * u), c1, a, ca, 0);
		ui_font_text(scr, TF_BODY, r.x + r.w / 2, r.y + r.h / 2 + (int) (14 * u), fit_cap_px(TF_BODY, (int) (13 * u), r.w - (int) (12 * u), b), b, ca.r == C_DIS.r && ca.g == C_DIS.g ? C_DIS : qp_sub_col(b, icon_on_sel), 0);
	} else {
		ui_font_text(scr, TF_BOLD, r.x + r.w / 2, r.y + r.h / 2, c1, a, ca, 0);
	}
}

static void qp_draw(int scr) {
	icon_on_sel = false;
	QpGeom g = qp_geom(scr);
	float u = g.u;
	int rad = (int) (12 * u);
	ui_backdrop(scr, g.r);
	/* the head: the game, and its changes */
	SDL_Rect h = g.row[QP_HEAD];
	ui_fill_round(scr, h, ui_accent_color(AC_HEADER), rad);
	int nc = qp_changes();
	char chip[48];
	snprintf(chip, sizeof(chip), nc == 1 ? tr("1 change") : tr("%d changes"), nc);
	int cc = (int) (13 * u), cw = ui_font_width(TF_BOLD, cc, chip) + (int) (18 * u);
	SDL_Rect c = { h.x + h.w - cw - (int) (40 * u), h.y + h.h / 2 - (int) (14 * u), cw, (int) (28 * u) };
	bool headSel = qpRow == QP_HEAD;
	if (headSel) ui_key(scr, (SDL_Rect) { c.x - (int) (8 * u), h.y + (int) (4 * u), h.x + h.w - c.x + (int) (4 * u), h.h - (int) (8 * u) }, rad, KEY_SEL);
	ui_fill_round(scr, c, nc ? (SDL_Color) { 196, 150, 40, 255 } : (SDL_Color) { 60, 56, 84, 255 }, (int) (7 * u));
	ui_font_text(scr, TF_BOLD, c.x + c.w / 2, c.y + c.h / 2, cc, chip, nc ? (SDL_Color) { 30, 22, 6, 255 } : C_DIS, 0);
	ui_font_text(scr, TF_BOLD, h.x + h.w - (int) (16 * u), h.y + h.h / 2, (int) (20 * u), "›", C_TEXT, 1);
	ui_font_text(scr, TF_BOLD, h.x + (int) (18 * u), h.y + h.h / 2, fit_cap_px(TF_BOLD, (int) (19 * u), c.x - h.x - (int) (30 * u), game_title()), game_title(), C_TEXT, -1);
	/* Resume */
	SDL_Rect rr = qp_cell(&g, QP_RESUME, 0);
	ui_key(scr, rr, rad, qpRow == QP_RESUME ? KEY_SEL : KEY_PLAIN);
	char t[160];
	snprintf(t, sizeof(t), tr("Resume %s"), game_title());
	icon_on_sel = qpRow == QP_RESUME;
	qp_icon_label(scr, rr, u, qpi_play, t, ui_ctr_menus() ? 14 : (int) (26 * u), C_TEXT);
	/* Save / Load state, the slot under them */
	for (int i = 0; i < 2; ++i) {
		SDL_Rect r = qp_cell(&g, QP_STATES, i);
		bool sel = qpRow == QP_STATES && qpCol == i;
		bool en = i == 0 || item_enabled(M_LOAD);
		ui_key(scr, r, rad, sel ? KEY_SEL : KEY_PLAIN);
		int is = (int) (32 * u);
		icon_on_sel = sel;
		/* (selected, a greyed key is still the selected key's colours: it opens the grid) */
		qp_icon(scr, i ? icon_load : icon_save, r.x + (int) (20 * u) + is / 2, r.y + r.h / 2, is, qp_icon_col(sel, en || sel));
		SDL_Rect tr2 = { r.x + (int) (24 * u) + is, r.y, r.w - (int) (28 * u) - is, r.h };
		qp_text2(scr, tr2, u, i ? N_("Load state") : N_("Save state"), slot_label(), en || sel ? C_TEXT : C_DIS); /* (when it was saved, and by whom when shared: GEN-13) */
	}
	/* the switches: a light on each that's on, the name, and what it's set to under it */
	char ffl[48];
	if (!cfg->fastForward) snprintf(ffl, sizeof(ffl), "%s", tr("Off"));
	else if (cfg->ffSpeed <= 0) snprintf(ffl, sizeof(ffl), "%s", tr("Max enabled"));
	else snprintf(ffl, sizeof(ffl), tr("x%d enabled"), cfg->ffSpeed);
	char scl[48] = "";
	const Setting* sst = config_setting("scale");
	if (sst) config_setting_text(cfg, sst, scl, sizeof(scl));
	const char* names[5] = { N_("Fast forward"), N_("Rewind"), N_("Swap screens"), N_("Shader"), N_("Screen scale") };
	const char* subs[5] = { ffl, cfg->rewind ? N_("Enabled") : N_("Off"), cfg->swap ? N_("Game below") : N_("Game on top"),
		                    shader_now() != SH_OFF ? shader_label(shader_now()) : N_("Off"), scl };
	{
		/* (the shader's label without its "Shader: ") */
		const char* full = tr(subs[3]);
		const char* c = strstr(full, ": ");
		if (c) subs[3] = c + 2;
	}
	bool lit[5] = { cfg->fastForward != 0, cfg->rewind != 0, cfg->swap != 0, shader_now() != SH_OFF, false };
	int nameCap = (int) ((ui_ctr_menus() ? 20 : 16) * u);
	for (int c = 0; c < qpCols[QP_SWITCHES]; ++c) {
		int i = qp_full_col(QP_SWITCHES, c);
		SDL_Rect r = qp_cell(&g, QP_SWITCHES, c);
		ui_key(scr, r, rad, qpRow == QP_SWITCHES && qpCol == c ? KEY_SEL : KEY_PLAIN);
		/* the icon, the light beside it, then the name and its value */
		static const char* const* const art[5] = { qpi_ff, qpi_rew, qpi_swap, qpi_grid, qpi_scale };
		bool sel = qpRow == QP_SWITCHES && qpCol == c;
		qp_stack(scr, r, u, sel, art[i], i < 4 ? lit[i] : -1, names[i], nameCap, subs[i], qp_icon_col(sel, true), C_TEXT);
	}
	/* the screens of their own */
	const char* acts[5] = { "Cheats", "Patches", "Achievements", N_("Screenshot"), N_("Bug report") };
	bool actEn[5] = { true, true, page_has(PG_GAME, M_ACH), true, true };
	for (int c = 0; c < qpCols[QP_ACTIONS]; ++c) {
		int i = qp_full_col(QP_ACTIONS, c);
		SDL_Rect r = qp_cell(&g, QP_ACTIONS, c);
		ui_key(scr, r, rad, qpRow == QP_ACTIONS && qpCol == c ? KEY_SEL : KEY_PLAIN);
		static const char* const* const art[5] = { qpi_key, qpi_patch, qpi_trophy, qpi_camera, icon_bug };
		bool sel = qpRow == QP_ACTIONS && qpCol == c;
		/* GEN-39: a patch to download, in gold along the key's foot (the icon and the name above it) */
		if (i == 1) patch_shapes();
		bool available = i == 1 && patchlist_available(cfg, romPath, emu.gameCode, emu.fileCrc);
		SDL_Rect in = r;
		if (available) in.h -= (int) (26 * u);
		qp_stack(scr, in, u, sel && actEn[i], art[i], -1, acts[i], (int) ((ui_ctr_menus() ? 20 : 14) * u), NULL, qp_icon_col(sel, actEn[i]), actEn[i] ? C_TEXT : C_DIS);
		if (available) {
			const char* at = N_("Patch available!");
			SDL_Rect b = { r.x + (int) (6 * u), r.y + r.h - (int) (30 * u), r.w - (int) (12 * u), (int) (24 * u) };
			ui_fill_round(scr, b, (SDL_Color) { 196, 150, 40, 255 }, (int) (7 * u));
			ui_font_text(scr, TF_BOLD, b.x + b.w / 2, b.y + b.h / 2, fit_cap_px(TF_BOLD, (int) (14 * u), b.w - (int) (12 * u), at), at, (SDL_Color) { 30, 22, 6, 255 }, 0);
		}
	}
	/* All settings, Restart, Close */
	const char* foot[3] = { N_("All settings"), qpArmed ? N_("Restart? Are you sure?") : N_("Restart"), N_("Close") };
	for (int i = 0; i < 3; ++i) {
		SDL_Rect r = qp_cell(&g, QP_FOOT, i);
		ui_key(scr, r, rad, qpRow == QP_FOOT && qpCol == i ? KEY_SEL : KEY_PLAIN);
		static const char* const* const art[3] = { icon_gear, qpi_restart, qpi_close };
		icon_on_sel = qpRow == QP_FOOT && qpCol == i;
		qp_icon_label(scr, r, u, art[i], foot[i], (int) (18 * u), C_TEXT);
	}
	/* the help bar, and a note over it when there's one */
	ui_fill(scr, g.help, ui_accent_color(AC_HEADER));
	int hc = ui_ctr_menus() ? 7 : (int) (13 * u), cy = g.help.y + g.help.h / 2; /* (the 3DS: Settings' size, HW-18) */
	/* GBA DS's logo at the left, the buttons at the right */
	static SDL_Texture* logoT[2];
	static int logoW, logoH;
	if (!ui_ctr_menus() && !logoT[0] && !logoT[1]) ui_load_brand(BRAND_LOGO, logoT, &logoW, &logoH); /* (not drawn on the 3DS) */
	int lh = (int) (26 * u), lw = logoH ? logoW * lh / logoH : 0, lx = (int) (20 * u);
	if (ui_ctr_menus()) lh = SDL_min(14, g.help.h - 4), ui_brand_exact(scr, BRAND_LOGO, lx, cy - lh / 2, lh); /* (shrunk by averaging, tall enough to read: HW-18) */
	else if (lw) ui_image(scr, logoT, logoW, logoH, "stretch", &(SDL_Rect) { lx, cy - lh / 2, lw, lh });
	const char* hb[3] = { ui_ctr_menus() ? "L R" : "L1 R1", "A", "B" };
	const char* hw[3] = { N_("slot"), N_("choose"), N_("resume") };
	int tw = 0;
	for (int i = 0; i < 3; ++i) tw += hint_width(scr, hc, hb[i], hw[i]);
	int x = g.r.w - (int) (14 * u) - tw;
	for (int i = 0; i < 3; ++i) x = draw_btn_hint(scr, x, cy, hc, hb[i], hw[i]);
	if (menuNote[0]) {
		/* a note: between the logo and the buttons */
		int room = g.r.w - (int) (14 * u) - tw - (lx + lw + (int) (20 * u));
		ui_font_text(scr, TF_BOLD, lx + lw + (int) (16 * u), cy, fit_cap_px(TF_BOLD, hc, room, menuNote), menuNote, C_GOLD, -1);
	}
	if (qpAsk) {
		ui_fill(scr, g.r, (SDL_Color) { 0, 0, 0, 150 });
		SDL_Rect b = qp_ask_box(&g);
		ui_fill_round(scr, b, (SDL_Color) { 150, 120, 210, 255 }, rad);
		ui_fill_round(scr, (SDL_Rect) { b.x + 2, b.y + 2, b.w - 4, b.h - 4 }, (SDL_Color) { 30, 26, 52, 255 }, rad);
		snprintf(t, sizeof(t), tr("Close %s?"), game_title());
		ui_font_text(scr, TF_BOLD, b.x + (int) (22 * u), b.y + (int) (34 * u), fit_cap_px(TF_BOLD, (int) (22 * u), b.w - (int) (44 * u), t), t, C_TEXT, -1);
		const char* why = cfg->autoSave ? N_("Your place is saved first, because Save on quit is on.") : N_("Unsaved progress is lost.");
		ui_font_text(scr, TF_BODY, b.x + (int) (22 * u), b.y + (int) (72 * u), fit_cap_px(TF_BODY, (int) (14 * u), b.w - (int) (44 * u), why), why, C_DIS, -1);
		/* Keep playing, Close game (from the list only), Close GBA DS (the owner's order, Dec 8) */
		const char* opt[3] = { N_("Keep playing"), qp_ask_n() == 3 ? N_("Close game") : N_("Close GBA DS"), N_("Close GBA DS") };
		for (int i = 0; i < qp_ask_n(); ++i) {
			SDL_Rect r = qp_ask_btn(&g, i);
			ui_key(scr, r, rad, i == qpAskSel ? KEY_SEL : KEY_PLAIN);
			ui_font_text(scr, TF_BOLD, r.x + r.w / 2, r.y + r.h / 2, fit_cap_px(TF_BOLD, (int) (18 * u), r.w - (int) (12 * u), opt[i]), opt[i], C_TEXT, 0);
		}
	}
}

/* ---------------------------------------------------------------- the save-state grid (issue #112, board 21)
 *
 * The quick panel's Save state / Load state open it: slots 0 to 9, each with
 * its picture (<state>.png, written beside every slot saved since) and when
 * it was saved, then "Save to slot N" and "Load slot N". D-pad (or L1 / R1)
 * a slot, A on a slot picks it, A on a button does it, X deletes a slot
 * (twice), B back to the quick panel. */
enum { ST_SAVE = 10, ST_LOAD = 11 };
static SDL_Texture* stTex[10][2];
static int stW[10], stH[10];
static int stSel;          /* 0-9 a slot, ST_SAVE / ST_LOAD the buttons */
static int stMode;         /* 0 opened from Save state, 1 from Load state */
static int stDelArmed = -1; /* the slot X asked to delete: again to delete */
static int stPress = -1;

static bool slot_path_is(const char* path) {
	for (int i = 0; i < 10; ++i)
		if (!strcmp(path, gp.slot[i])) return true;
	return false;
}
static void st_thumbs(void) {
	for (int i = 0; i < 10; ++i) {
		ui_free_image(stTex[i]);
		stW[i] = stH[i] = 0;
		char png[1100];
		snprintf(png, sizeof(png), "%s.png", gp.slot[i]);
		if (file_exists(gp.slot[i]) && file_exists(png)) ui_load_image(png, stTex[i], &stW[i], &stH[i], true);
	}
}
static void st_free(void) {
	for (int i = 0; i < 10; ++i) ui_free_image(stTex[i]);
}
static void st_open(int mode) {
	if (stSlide < 0) st_free(); /* (the last one still sliding off) */
	if (menuOpen) {
		ui_transition(ui_touch_screen(), UI_SLIDE_UP);
		menuSlide = false, stSlide = 1;
	}
	stOpen = true;
	stMode = mode;
	stSel = mode ? ST_LOAD : ST_SAVE;
	stDelArmed = stPress = -1;
	menuNote[0] = 0;
	st_thumbs();
}
static void st_close(void) {
	if (!stOpen) return;
	stOpen = false;
	if (menuOpen && stSlide >= 0) {
		/* (slides down off the quick panel; its pictures go once it's off) */
		ui_transition(ui_touch_screen(), UI_SLIDE_DOWN);
		menuSlide = false, stSlide = -1;
		return;
	}
	st_free();
}
/* "Today 8:02 PM", "Yesterday", "Nov 21", or Empty */
static void st_date(int i, char* out, size_t n) {
	struct stat st;
	if (stat(gp.slot[i], &st) != 0) {
		snprintf(out, n, "%s", tr("Empty"));
		return;
	}
	struct tm t, now;
	time_t tn = time(NULL);
	localtime_r(&st.st_mtime, &t);
	localtime_r(&tn, &now);
	int days = (int) ((tn - st.st_mtime) / 86400);
	if (t.tm_yday == now.tm_yday && t.tm_year == now.tm_year) {
		char clock[24];
		ui_clock(&t, clock, sizeof(clock));
		snprintf(out, n, tr("Today %s"), clock);
	} else if (days < 2 && (now.tm_yday - t.tm_yday == 1 || (now.tm_yday == 0 && t.tm_mon == 11 && t.tm_mday == 31)))
		snprintf(out, n, "%s", tr("Yesterday"));
	else
		ui_date(&t, t.tm_year != now.tm_year, out, n);
}

typedef struct {
	float u;
	SDL_Rect r, head, tile[10], btn[2], help;
} StGeom;
static StGeom st_geom(int scr) {
	StGeom g;
	g.r = screens[scr].rect;
	g.r.x = g.r.y = 0;
	g.u = SDL_min(g.r.h / 768.0f, g.r.w / 600.0f);
	float u = g.u;
	int side = (int) (16 * u), gap = (int) (8 * u), helpH = (int) (58 * u), bh = (int) (64 * u);
	g.help = (SDL_Rect) { 0, g.r.h - helpH, g.r.w, helpH };
	g.head = (SDL_Rect) { side, (int) (8 * u), g.r.w - side * 2, (int) (48 * u) };
	int by = g.help.y - gap - bh, w = g.r.w - side * 2, hw = (w - gap) / 2;
	g.btn[0] = (SDL_Rect) { side, by, hw, bh };
	g.btn[1] = (SDL_Rect) { side + w - hw, by, hw, bh };
	int top = g.head.y + g.head.h + gap, th = (by - gap - top - gap) / 2, tw = (w - gap * 4) / 5;
	for (int i = 0; i < 10; ++i) g.tile[i] = (SDL_Rect) { side + (i % 5) * (tw + gap), top + (i / 5) * (th + gap), tw, th };
	return g;
}

static void st_draw(int scr) {
	StGeom g = st_geom(scr);
	float u = g.u;
	int rad = (int) (12 * u);
	ui_backdrop(scr, g.r);
	ui_font_text(scr, TF_BOLD, g.head.x + (int) (4 * u), g.head.y + g.head.h / 2, (int) (21 * u), "‹  Save states", C_TEXT, -1);
	const char* where = gp.raDir[0] ? N_("RetroArch's folder") : N_("GBA DS's folder");
	ui_font_text(scr, TF_BODY, g.head.x + g.head.w, g.head.y + g.head.h / 2, (int) (13 * u), where, C_DIS, 1);
	for (int i = 0; i < 10; ++i) {
		SDL_Rect t = g.tile[i];
		ui_key(scr, t, rad, stSel == i ? KEY_SEL : KEY_PLAIN);
		/* the picture: 3:2 across the top, or a dark well */
		int pw = t.w - (int) (12 * u), ph = pw * 2 / 3;
		ph = SDL_min(ph, t.h - (int) (44 * u));
		SDL_Rect pic = { t.x + (t.w - pw) / 2, t.y + (int) (8 * u), pw, ph };
		if (stW[i]) ui_image(scr, stTex[i], stW[i], stH[i], "stretch", &pic);
		else ui_fill_round(scr, pic, ui_accent_color(AC_ROW), (int) (6 * u));
		/* the slot's number over the picture's corner: gold for the slot in use */
		char num[4];
		snprintf(num, sizeof(num), "%d", i);
		int nb = (int) (24 * u);
		ui_fill_round(scr, (SDL_Rect) { pic.x + (int) (4 * u), pic.y + (int) (4 * u), nb, nb }, (SDL_Color) { 0, 0, 0, 170 }, (int) (5 * u));
		ui_font_text(scr, TF_BOLD, pic.x + (int) (4 * u) + nb / 2, pic.y + (int) (4 * u) + nb / 2, (int) (14 * u), num, i == stateSlot ? C_GOLD : C_TEXT, 0);
		char d[48];
		if (stDelArmed == i) snprintf(d, sizeof(d), "%s", tr("Press X again to delete"));
		else st_date(i, d, sizeof(d));
		/* shared with RetroArch: who saved it too (GEN-13) */
		const char* who = "";
		struct stat sst;
		if (gp.raDir[0] && stat(gp.slot[i], &sst) == 0) {
			int keep = stateSlot;
			bool fromGbads;
			stateSlot = i;
			StateFileKind k = slot_kind(&sst, &fromGbads);
			stateSlot = keep;
			who = k == STATE_FILE_OTHER_CORE ? N_("Another emulator's") : k == STATE_FILE_UNREADABLE ? N_("Can't be read") : !fromGbads ? "RetroArch" : "";
		}
		int ly = pic.y + pic.h + (t.y + t.h - pic.y - pic.h) / 2 - (who[0] ? (int) (8 * u) : 0);
		ui_font_text(scr, TF_BOLD, t.x + t.w / 2, ly, fit_cap_px(TF_BOLD, (int) (13 * u), t.w - (int) (8 * u), d), d,
		             stDelArmed == i ? C_GOLD : stW[i] || file_exists(gp.slot[i]) ? C_TEXT : C_DIS, 0);
		if (who[0]) ui_font_text(scr, TF_BODY, t.x + t.w / 2, ly + (int) (18 * u), fit_cap_px(TF_BODY, (int) (11 * u), t.w - (int) (8 * u), who), who, C_DIS, 0);
	}
	char b0[48], b1[48];
	snprintf(b0, sizeof(b0), tr("Save to slot %d"), stateSlot);
	snprintf(b1, sizeof(b1), tr("Load slot %d"), stateSlot);
	ui_key(scr, g.btn[0], rad, stSel == ST_SAVE ? KEY_SEL : KEY_PLAIN);
	icon_on_sel = stSel == ST_SAVE;
	qp_icon_label(scr, g.btn[0], u, icon_save, b0, (int) (19 * u), C_TEXT);
	ui_key(scr, g.btn[1], rad, stSel == ST_LOAD ? KEY_SEL : KEY_PLAIN);
	icon_on_sel = stSel == ST_LOAD;
	qp_icon_label(scr, g.btn[1], u, icon_load, b1, (int) (19 * u), item_enabled(M_LOAD) ? C_TEXT : C_DIS);
	/* the bar: the logo, a note, the buttons */
	ui_fill(scr, g.help, ui_accent_color(AC_HEADER));
	int hc = ui_ctr_menus() ? 7 : (int) (13 * u), cy = g.help.y + g.help.h / 2; /* (the 3DS: Settings' size, HW-18) */
	static SDL_Texture* logoT[2];
	static int logoW, logoH;
	if (!ui_ctr_menus() && !logoT[0] && !logoT[1]) ui_load_brand(BRAND_LOGO, logoT, &logoW, &logoH); /* (not drawn on the 3DS) */
	int lh = (int) (26 * u), lw = logoH ? logoW * lh / logoH : 0, lx = (int) (20 * u);
	if (ui_ctr_menus()) lh = SDL_min(14, g.help.h - 4), ui_brand_exact(scr, BRAND_LOGO, lx, cy - lh / 2, lh); /* (shrunk by averaging, tall enough to read: HW-18) */
	else if (lw) ui_image(scr, logoT, logoW, logoH, "stretch", &(SDL_Rect) { lx, cy - lh / 2, lw, lh });
	const char* hb[3] = { "A", "X", "B" };
	const char* hw[3] = { N_("choose"), N_("delete"), N_("back") };
	int tw = 0;
	for (int i = 0; i < 3; ++i) tw += hint_width(scr, hc, hb[i], hw[i]);
	int x = g.r.w - (int) (14 * u) - tw;
	for (int i = 0; i < 3; ++i) x = draw_btn_hint(scr, x, cy, hc, hb[i], hw[i]);
	if (menuNote[0]) {
		int room = g.r.w - (int) (14 * u) - tw - (lx + lw + (int) (20 * u));
		ui_font_text(scr, TF_BOLD, lx + lw + (int) (16 * u), cy, fit_cap_px(TF_BOLD, hc, room, menuNote), menuNote, C_GOLD, -1);
	}
}

/* Returns true if the session should end (*exitTo set). */
static bool st_do(int what, enum GameExit* exitTo) {
	menuNote[0] = 0;
	if (what < 10) {
		stateSlot = what;
		stSel = stMode ? ST_LOAD : ST_SAVE;
		return false;
	}
	bool end = activate(what == ST_SAVE ? M_SAVE : M_LOAD, exitTo);
	if (!menuOpen) st_close(); /* (saved or loaded: back to the game) */
	return end;
}
static void st_delete(int i) {
	if (!file_exists(gp.slot[i])) return;
	if (stDelArmed != i) {
		stDelArmed = i;
		return;
	}
	stDelArmed = -1;
	char png[1100];
	snprintf(png, sizeof(png), "%s.png", gp.slot[i]);
	remove(gp.slot[i]);
	remove(png);
	fprintf(stderr, "save state: slot %d deleted (%s)\n", i, gp.slot[i]);
	snprintf(menuNote, sizeof(menuNote), tr("Slot %d deleted"), i);
	st_thumbs();
}
static bool st_input(enum GameExit* exitTo) {
	int was = stSel;
	if (btn_pressed(B_B)) {
		st_close();
		return false;
	}
	if (btn_pressed(B_L) || btn_pressed(B_R)) {
		slot_step(btn_pressed(B_L) ? -1 : 1);
		if (stSel < 10) stSel = stateSlot;
	}
	if (stSel < 10) {
		int r = stSel / 5, c = stSel % 5;
		if (btn_pressed(B_LEFT)) stSel = r * 5 + (c + 4) % 5;
		if (btn_pressed(B_RIGHT)) stSel = r * 5 + (c + 1) % 5;
		if (btn_pressed(B_UP)) stSel = r ? stSel - 5 : (c < 3 ? ST_SAVE : ST_LOAD);
		if (btn_pressed(B_DOWN)) stSel = r ? (c < 3 ? ST_SAVE : ST_LOAD) : stSel + 5;
		if (btn_pressed(B_X)) st_delete(stSel);
	} else {
		if (btn_pressed(B_LEFT) || btn_pressed(B_RIGHT)) stSel = stSel == ST_SAVE ? ST_LOAD : ST_SAVE;
		if (btn_pressed(B_UP)) stSel = 5 + (stSel == ST_SAVE ? 1 : 3);
		if (btn_pressed(B_DOWN)) stSel = stSel == ST_SAVE ? 1 : 3;
		if (btn_pressed(B_X)) st_delete(stateSlot);
	}
	if (stSel != was) stDelArmed = -1;
	if (btn_pressed(B_A)) return st_do(stSel, exitTo);
	return false;
}
static bool st_pointer(const Pointer* p, enum GameExit* exitTo) {
	StGeom g = st_geom(p->screen);
	SDL_Point q = { p->x, p->y };
	int hit = -1;
	for (int i = 0; i < 10; ++i)
		if (SDL_PointInRect(&q, &g.tile[i])) hit = i;
	if (SDL_PointInRect(&q, &g.btn[0])) hit = ST_SAVE;
	if (SDL_PointInRect(&q, &g.btn[1])) hit = ST_LOAD;
	if (p->kind == 1) {
		stPress = hit;
		if (hit < 0 && p->y < g.head.y + g.head.h) st_close(); /* (the heading: back) */
		return false;
	}
	if (p->kind != 2) return false;
	bool same = hit >= 0 && hit == stPress;
	stPress = -1;
	if (!same) return false;
	if (hit < 10 && stSel == hit && stateSlot == hit) return st_do(stMode ? ST_LOAD : ST_SAVE, exitTo); /* (a second tap: the slot saved to or loaded) */
	if (hit < 10) {
		stSel = hit;
		stateSlot = hit;
		stDelArmed = -1;
		return false;
	}
	stSel = hit;
	return st_do(hit, exitTo);
}

/* a switch: the setting's next value, for this game (its own file, as the pause menu's
 * Settings do) */
static void qp_step(const char* key) {
	const Setting* st = config_setting(key);
	if (!st) return;
	const char* off = row_disabled(key);
	if (off) {
		snprintf(menuNote, sizeof(menuNote), "%s", tr(off));
		return;
	}
	if (!config_setting_step(cfg, st, 1)) return;
	write_game_setting(st);
	setting_applied(st);
	char v[64];
	config_setting_text(cfg, st, v, sizeof(v));
	fprintf(stderr, "setting: %s = %s (this game, quick panel)\n", key, v);
}

/* Returns true if the session should end (*exitTo set). */
static bool qp_choose(int row, int col, enum GameExit* exitTo) {
	menuNote[0] = 0;
	col = qp_full_col(row, col); /* (the 3DS's three: HW-18) */
	if (row != QP_FOOT || col != 1) qpArmed = false;
	switch (row) {
	case QP_HEAD:
		settings_open_in_game(-1);
		menuNote[0] = 0;
		break;
	case QP_RESUME: menuOpen = false; break;
	case QP_STATES:
		st_open(col);
		break;
	case QP_SWITCHES:
		if (col == 0) {
			if (ra_hardcore()) {
				snprintf(menuNote, sizeof(menuNote), "%s", tr("Not in hardcore mode (achievements)"));
				break;
			}
			qp_step("fast_forward"); /* (off, 2x ... 5x, Max, off) */
		} else if (col == 1) {
			if (ra_hardcore()) {
				snprintf(menuNote, sizeof(menuNote), "%s", tr("Not in hardcore mode (achievements)"));
				break;
			}
			qp_step("rewind");
		} else if (col == 2) {
			if (nScreens < 2) swap_screens(); /* (one display: the flip to the other screen, not a setting) */
			else qp_step("swap");
		} else if (col == 3) {
			qp_step(emu_is_gb(&emu) && strcmp(cfg->gbShader, "same") ? "gb_shader" : "shader"); /* (every shader in turn) */
		} else {
			qp_step("scale");
		}
		break;
	case QP_ACTIONS: {
		static const int items[5] = { M_CHEATS, M_PATCHES, M_ACH, M_SHOT, M_BUG };
		if (items[col] == M_ACH && !page_has(PG_GAME, M_ACH)) {
			snprintf(menuNote, sizeof(menuNote), "%s", tr("Sign in to RetroAchievements in Settings > System"));
			break;
		}
		return activate(items[col], exitTo);
	}
	case QP_FOOT:
		if (col == 0) {
			settings_open_in_game(0);
			menuNote[0] = 0;
		} else if (col == 1) {
			if (!qpArmed) {
				qpArmed = true;
				snprintf(menuNote, sizeof(menuNote), "%s", tr("Choose it again to restart: unsaved progress is lost"));
				break;
			}
			qpArmed = false;
			armedItem = M_RESTART; /* (asked already) */
			return activate(M_RESTART, exitTo);
		} else {
			qpAsk = true, qpAskSel = 0;
		}
		break;
	}
	return false;
}
static bool qp_answer(int i, enum GameExit* exitTo) {
	qpAsk = false;
	if (i <= 0) return false;
	int item = i == 1 && qp_ask_n() == 3 ? M_LIBRARY : M_EXIT;
	armedItem = item; /* (asked already) */
	exitAsked = true; /* (and "Close GBA DS" chosen there: not asked a second time) */
	bool end = activate(item, exitTo);
	exitAsked = false;
	return end;
}

/* the D-pad: rows up and down (the column kept in proportion), left and right along one */
static void qp_move(int dr, int dc) {
	if (dr) {
		int from = qpCols[qpRow];
		qpRow = (qpRow + dr + QP_ROWS) % QP_ROWS;
		qpCol = SDL_min(qpCols[qpRow] - 1, ((qpCol * 2 + 1) * qpCols[qpRow] - 1) / (from * 2)); /* (a middle on a line between two: the left one) */
	} else {
		qpCol = (qpCol + dc + qpCols[qpRow]) % qpCols[qpRow];
	}
}

static bool qp_input(enum GameExit* exitTo) {
	if (qpAsk) {
		int n = qp_ask_n();
		if (btn_pressed(B_LEFT)) qpAskSel = (qpAskSel + n - 1) % n;
		if (btn_pressed(B_RIGHT)) qpAskSel = (qpAskSel + 1) % n;
		if (btn_pressed(B_B)) qpAsk = false;
		else if (btn_pressed(B_A)) return qp_answer(qpAskSel, exitTo);
		return false;
	}
	if (btn_pressed(B_DOWN)) qp_move(1, 0);
	if (btn_pressed(B_UP)) qp_move(-1, 0);
	if (btn_pressed(B_LEFT)) qp_move(0, -1);
	if (btn_pressed(B_RIGHT)) qp_move(0, 1);
	if (btn_pressed(B_L)) slot_step(-1);
	if (btn_pressed(B_R)) slot_step(1);
	if (btn_pressed(B_B) || btn_pressed(B_START)) {
		menuOpen = false;
		return false;
	}
	if (btn_pressed(B_A)) return qp_choose(qpRow, qpCol, exitTo);
	return false;
}

static bool qp_pointer(const Pointer* p, enum GameExit* exitTo) {
	QpGeom g = qp_geom(p->screen);
	SDL_Point q = { p->x, p->y };
	if (qpAsk) {
		if (p->kind != 1) return false;
		for (int i = 0; i < qp_ask_n(); ++i) {
			SDL_Rect r = qp_ask_btn(&g, i);
			if (SDL_PointInRect(&q, &r)) return qp_answer(i, exitTo);
		}
		SDL_Rect b = qp_ask_box(&g);
		if (!SDL_PointInRect(&q, &b)) qpAsk = false;
		return false;
	}
	int row = -1, col = -1;
	for (int i = 0; i < QP_ROWS && row < 0; ++i)
		for (int j = 0; j < qpCols[i]; ++j) {
			SDL_Rect r = qp_cell(&g, i, j);
			if (SDL_PointInRect(&q, &r)) row = i, col = j;
		}
	if (p->kind == 1) {
		qpPressRow = row, qpPressCol = col;
		if (row >= 0) qpRow = row, qpCol = col;
	} else if (p->kind == 2) {
		bool hit = row >= 0 && row == qpPressRow && col == qpPressCol;
		qpPressRow = -1;
		if (hit) {
			if (row == QP_STATES && p->x < qp_cell(&g, row, col).x + qp_cell(&g, row, col).w / 5) {
				slot_step(-1); /* (a state's left edge: the slot before) */
				return false;
			}
			return qp_choose(row, col, exitTo);
		}
	}
	return false;
}

/* Saves what's on the screens now (before ui_present) as
 * <screenshot_dir>/<game>-YYYYMMDD-HHMMSS.png, screens stacked top to bottom. */
static void take_screenshot(void) {
	char dir[600], path[1400];
	snprintf(dir, sizeof(dir), "%s", cfg->screenshotDir);
	mkdirs(dir);
	struct stat st;
	if (stat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
		snprintf(dir, sizeof(dir), "%s/screenshots", cfg->stateDir);
		mkdirs(dir);
	}
	time_t now = time(NULL);
	struct tm tmv;
	localtime_r(&now, &tmv);
	char stamp[32];
	strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &tmv);
	snprintf(path, sizeof(path), "%s/%s-%s.png", dir, gp.base, stamp);
	for (int n = 2; file_exists(path) && n < 100; ++n) snprintf(path, sizeof(path), "%s/%s-%s-%d.png", dir, gp.base, stamp, n);
	ui_osd(ui_screenshot_stacked(path) ? "Screenshot saved" : "Screenshot failed");
}

/* ---------------------------------------------------------------- session */

/* The second screen's set-up for the profile with this code (the game's,
 * or for a compilation the game running in it: subCode): the map capture,
 * the HUD split, the fights' picture. */
static void ss_setup(const char* rom, const char* code) {
	singleShowsMap = false;
	ww_setup(NULL, rom);
	tilt_setup(); /* (GB-17) */
	{
		const MapProfile* cp = profile_find(code);
		ctlProf = ctl_profile(code);
		tallSupported = cp && cp->logoOnly && (cp->tall.on[0].addr || cp->climb.on[0].addr);
		cpuBoostSupported = cp && cp->cpuSpeed > 0 && cp->cpuSpeed != 100 && emu_cpu_speed_supported();
		snesHere = SNES_NOT;
		fps_reset();
		fb_load(); /* GEN-10 */
		if (ctlProf) {
			ctl_load();
			fprintf(stderr, "controls: %s\n", ctl_name(ctlMode));
		}
	}
#ifdef __ANDROID__
	if (cfg->map) android_set_pinning(cfg->pinCores);
#endif
	ui_set_game_alone(second_logo_only_game(code)); /* HW-14 (before second_open: it may cut the display again) */
#ifdef __3DS__
	ui_menu_pictures_drop(); /* (the list's, and the question's about the buttons: HW-18) */
#endif
	second_open(rom, code, nScreens); /* (second.c) */
	if (cfg->map) {
		const MapProfile* lp = profile_find(code);
		ww_setup(lp, rom);
		swallowProf = lp && lp->swallow.keys && nScreens > 1 ? lp : NULL;
	}
}

/* the textures the second screen's set-up needs (again after a switch) */
static void ss_textures(void) {
	/* (hud_layers: the HUD drawn from layers, hud_layers.c; not on Android, whose screens are drawn from recorded calls: see ui.c) */
#ifdef __ANDROID__
	hud.hooks.layers = NULL;
#else
	hud.hooks.layers = hud_layers_open(cfg->hudLayers ? hud.hudProf : NULL);
#endif
	hud.hudBaseKey = 0;
	for (int k = 0; k < SENT_COUNT; ++k) sent_forget(k);
	for (int i = 0; i < nViews; ++i) {
		if (mapTex[i]) SDL_DestroyTexture(mapTex[i]);
		if (gbMapTex[i]) SDL_DestroyTexture(gbMapTex[i]);
		gbMapTex[i] = NULL; /* (made with its next picture) */
		if (combatTex[i]) SDL_DestroyTexture(combatTex[i]);
		if (hudTex[i] && (i == 0 || hudTex[i] != hudTex[0])) SDL_DestroyTexture(hudTex[i]);
		mapTex[i] = SDL_CreateTexture(views[i].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, sec.mapW, sec.mapH);
		combatTex[i] = hud.combatProf ? SDL_CreateTexture(views[i].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, sec.mapW, sec.mapH) : NULL;
		if (combatTex[i]) SDL_SetTextureBlendMode(combatTex[i], SDL_BLENDMODE_NONE);
		hudTex[i] = hud.hudProf && !hud.hooks.layers ? (HUD_TEX_SHARED && i > 0 ? hudTex[0] : SDL_CreateTexture(views[i].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, HUD_CW, HUD_CH)) : NULL;
		if (hudTex[i]) SDL_SetTextureBlendMode(hudTex[i], SDL_BLENDMODE_NONE);
		SDL_SetTextureBlendMode(mapTex[i], SDL_BLENDMODE_NONE);
	}
}

/* After the device sleeps (or the renderer is reset), the GPU's copies of
 * the pictures may be gone: every texture is made again and given its
 * picture again (the game's comes with the next frame). */
static const char* romPath;
static Uint32 lastLoop; /* the last pass of the play loop (SDL_GetTicks) */
static void show_hud(const uint32_t* canvas);
static bool tall_put(void);
static void rebuild_textures(void) {
	barMade = false; /* (its textures may have lost their picture too) */
	for (int i = 0; i < nViews; ++i) {
		if (gameTex[i]) SDL_DestroyTexture(gameTex[i]);
		gameTex[i] = SDL_CreateTexture(views[i].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, game_tex_w(), game_tex_h());
		if (gameTex[i]) SDL_SetTextureBlendMode(gameTex[i], SDL_BLENDMODE_NONE);
	}
	ss_textures();
	if (!tall_put() && emu_fb_ready(&emu)) for (int i = 0; i < nViews; ++i) game_upload(i, NULL, GBA_W);
	if (sec.mapShownIdx >= 0) {
		int idx = sec.mapShownIdx;
		sec.overDirty = true;
		upload_map_frame(idx);
	}
	if (hud.combatMade) make_combat_canvas();
	if (hud.hudProf && hud.hooks.layers) hud_layers_stale();
	else if (hud.hudProf) show_hud(hud.hudCanvas);
	ui_free_image(logoTex);
	if (romPath && ui_load_logo(cfg, romPath, logo_code(), emu.romCrc, logoTex, &logoW, &logoH, &logoPixel)) make_logo_canvas();
	else make_logo_canvas();
	logoProvisional = ui_logo_provisional();
	ui_textures_reset();
}

/* A compilation (profile.pick): the game running in it changed, so the
 * second screen is set up again for that game's profile. */
static void ss_switch(const char* rom, const char* code) {
	fprintf(stderr, "frame %llu: now %s\n", (unsigned long long) sec.frame, code);
	snprintf(sec.subCode, sizeof(sec.subCode), "%.4s", code);
	second_drop(); /* (second.c: the old game's) */
	swallowProf = NULL;
	ss_setup(rom, sec.subCode);
	ss_textures();
	make_logo_canvas();
	if (pickProf && pickProf->logoPerPick) logo_refresh(); /* (that game's own logo: PMC-2) */
}

/* ---------------------------------------------------------------- patches (GEN-9)
 * The game's patches folder (made if it isn't there), what's switched on
 * (<game>.patches), and the patches every core opens the ROM with; with one
 * applied, the saves and states named "<game> + <patch>" as the switches
 * say. */

static void patches_setup(const char* rom) {
	char code[5] = "????";
	emu_rom_file_code(rom, code);
	patch_folder(cfg, rom, code, patchDir, sizeof(patchDir), true);
	patch_choice_load(gp.patches, &patchChoice);
	char orderWhy[600];
	if (patch_choice_order(patchDir, code, &patchChoice, orderWhy, sizeof(orderWhy))) patch_choice_save(gp.patches, &patchChoice); /* (GEN-9) */
	patchStarted = patchChoice;
	char files[PATCH_ON_MAX + 1][1024];
	int n = patch_plan(cfg, rom, code, &patchChoice, files, PATCH_ON_MAX + 1);
	emu_patch_plan(rom, files, n);
	if (patchChoice.nOn) {
		/* their own saves only when something applies: patches that don't
		 * fit leave the game as it is, with its own saves */
		size_t sz = 0;
		int r = PATCH_NONE;
		free(emu_rom_read_played(rom, &sz, &r, NULL, NULL));
		if (r == PATCH_APPLIED || r == PATCH_PARTIAL) game_paths_patched(cfg, &gp, &patchChoice);
	}
	patchReload = patchReloadNext;
	patchReloadNext = false;
	if (!patchHandoffNext) patchHandoff[0] = 0;
	patchHandoffNext = false;
	char on[PATCH_ON_MAX * 260] = "";
	for (int i = 0, l = 0; i < patchChoice.nOn; ++i) l += snprintf(on + l, sizeof(on) - (size_t) l, "%s%s", i ? ", " : ", on: ", patchChoice.on[i]);
	fprintf(stderr, "patches: %s, %d to apply%s\n", patchDir, n, on);
}

/* The logo loaded again, and every picture it's in made again (extracted at
 * last, or a scraped / own logo's pixelate switched: GEN-11). */
static void logo_refresh(void) {
	Uint64 t0 = SDL_GetPerformanceCounter();
	ui_free_image(logoTex);
	ui_free_image(logoCanvasTex);
	logoSub = 1;
	bool got = ui_load_logo(cfg, romPath, logo_code(), emu.romCrc, logoTex, &logoW, &logoH, &logoPixel);
	Uint64 t1 = SDL_GetPerformanceCounter();
	logoProvisional = ui_logo_provisional();
	hud_logo_prime();
	if (got) {
		make_logo_canvas();
		second_logo_changed(); /* (second.c: every picture the logo is in made again) */
	}
	logo_fresh_drop();
	if (debug) {
		double f = 1000.0 / SDL_GetPerformanceFrequency();
		fprintf(stderr, "frame %llu: logo picked up in %.1f ms (loading it %.1f)\n", (unsigned long long) sec.frame,
		        (SDL_GetPerformanceCounter() - t0) * f, (t1 - t0) * f);
	}
}

/* The 5-second health report and the sound delay's automatic raising. One per
 * game session, from health_init: the counts (its own and the stall, keeper,
 * timing and slow-frame counts it reports) are the session's own (not the
 * last game's: its last frame is the "slow" gap before this one's first, and
 * its time in the game list is not preemption of this one). */
typedef struct {
	int audioMs;                /* the sound delay in use: the setting, raised a step when the sound keeps running dry (audio_auto; only for this run, the setting is left alone) */
	int targetQueued;           /* the queue's target, in sample frames */
	int baseMs;                 /* the setting's delay: a raised one comes back down to it (issue #36) */
	uint64_t lastDry;           /* the frame the sound last ran dry */
	uint64_t quietUntil;        /* no dry-queue counting before this frame: the sound was being started again (a menu, a rewind) */
	uint64_t dryWindowStart;
	int dryQueueBefore, dryEvents;
	int underruns, slow, captureBusy, dropped, frames, quietWindows;
	int queueLo, queueHi;       /* the queue's range this window (ms) */
	long preemptT0;
	Uint64 lastIter;
	Uint64 windowT0;            /* when this report's window started (performance counter) */
	int emuFrames;              /* frames emulated in it (fast forward's several a loop counted; added by the loop) */
} Health;
typedef struct {
	uint64_t frame;
	int queuedNow, freq;        /* the sound queue, in sample frames; the device's rate */
	bool audio, ff, rewinding;
	bool dropAudio;             /* the queue is over 3x its target: this frame's sound is thrown away */
	bool mapBusy;               /* a map capture was running this frame */
	bool autoRaise;             /* cfg->audioAuto */
} HealthFrame;
static void health_init(Health* h, int audioLatencyMs, int freq) {
	*h = (Health) { .audioMs = audioLatencyMs, .baseMs = audioLatencyMs, .targetQueued = freq * audioLatencyMs / 1000, .dryQueueBefore = 1,
		            .queueLo = 1 << 30, .queueHi = -1, .preemptT0 = thread_preemptions(), .windowT0 = SDL_GetPerformanceCounter() };
	/* (the file-wide counts the reports read start again too: a game closed
	 * before its first report left its stalls and times in them) */
	stallCount = stallLogged = 0, stallWorst = 0;
	keptTotal = 0;
	emuTicks = drawTicks = screenTicks = 0;
	slowCount = 0, slowWorst.total = 0;
}
static void health_frame(Health* h, const HealthFrame* in) {
	const uint64_t frameNow = in->frame;
	const int queuedNow = in->queuedNow;
	const bool audio = in->audio, ff = in->ff, rewinding = in->rewinding, dropAudio = in->dropAudio;
	Uint64 nowT = SDL_GetPerformanceCounter();
	if (h->lastIter && !ff && (nowT - h->lastIter) * 1000 / SDL_GetPerformanceFrequency() > 25) ++h->slow;
	h->lastIter = nowT;
	if (audio && frameNow > 120 && queuedNow == 0 && !ff) ++h->underruns;
	/* The sound keeps running dry (a queue that had sound in it a frame ago and has
	 * none now, three times in about 10 s): the sound delay goes up a step. Not while
	 * fast-forwarding or rewinding, nor for 2.5 s after either or after the menu
	 * (the queue is being filled again then). */
	if (ff || rewinding || dropAudio) h->quietUntil = frameNow + 150;
	if (audio && in->autoRaise && frameNow > 120 && frameNow >= h->quietUntil) {
		if (queuedNow == 0 && h->dryQueueBefore > 0) {
			h->lastDry = frameNow;
			if (!h->dryEvents || frameNow - h->dryWindowStart > 600) h->dryWindowStart = frameNow, h->dryEvents = 0;
			if (++h->dryEvents >= 3) {
				static const int steps[] = { 32, 64, 96, 128, 192 };
				int to = h->audioMs;
				for (size_t k = 0; k < sizeof(steps) / sizeof(steps[0]); ++k)
					if (steps[k] > h->audioMs) { to = steps[k]; break; }
				if (to != h->audioMs) {
					fprintf(stderr, "frame %llu: the sound ran dry %d times in %.0f s: sound delay raised from %d to %d ms "
					                "for this run (audio_auto = 0 turns this off)\n",
					        (unsigned long long) frameNow, h->dryEvents, (double) (frameNow - h->dryWindowStart) / 60.0, h->audioMs, to);
					h->audioMs = to;
					h->targetQueued = in->freq * h->audioMs / 1000;
					ui_osd_long("Sound delay raised to %d ms because the sound kept cutting out", h->audioMs);
				}
				h->dryEvents = 0;
				h->quietUntil = frameNow + 150; /* (the queue climbs to the new level first) */
			}
		}
		h->dryQueueBefore = queuedNow;
		/* A raised delay comes back down a step after 15 s with the sound
		 * never running dry (issue #36: one bad moment on GammaOS left the sound
		 * 150 ms late for the rest of the game; then a minute a step, still over
		 * a minute of late sound after a few slow seconds) */
		if (h->audioMs > h->baseMs && frameNow > SDL_max(h->lastDry, h->quietUntil) + 900) { /* (not a difference: quietUntil can be ahead of now) */
			static const int steps[] = { 32, 64, 96, 128, 192 };
			int to = h->baseMs;
			for (size_t k = 0; k < sizeof(steps) / sizeof(steps[0]); ++k)
				if (steps[k] < h->audioMs && steps[k] > to) to = steps[k];
			fprintf(stderr, "frame %llu: the sound hasn't run dry for 15 s: sound delay lowered from %d to %d ms\n",
			        (unsigned long long) frameNow, h->audioMs, to);
			h->audioMs = to;
			h->targetQueued = in->freq * h->audioMs / 1000;
			h->lastDry = frameNow; /* (another 15 s before the next step) */
		}
	} else {
		h->dryQueueBefore = 1;
	}
	if (audio && frameNow > 120 && !ff && !rewinding) {
		int qMs = queuedNow * 1000 / in->freq;
		if (qMs < h->queueLo) h->queueLo = qMs;
		if (qMs > h->queueHi) h->queueHi = qMs;
	}
	if (in->mapBusy) ++h->captureBusy;
	if (dropAudio && !ff) ++h->dropped; /* (the queue over 3x its target: this frame's sound thrown away, a gap) */
	if (++h->frames >= 300) {
#ifdef __ANDROID__
		const bool report = true; /* performance on Android devices is still being measured */
#else
		const bool report = h->underruns || h->slow || h->dropped || stallCount || keptTotal || debug;
#endif
		/* (all well: the line still comes every 30 s, for the queue's range) */
		bool show = report;
		if (!show && audio && ++h->quietWindows >= 6) show = true;
		if (show) h->quietWindows = 0;
		if (show) {
			double ms = 1000.0 / SDL_GetPerformanceFrequency() / h->frames;
			/* (the window's own speed: frames emulated over its time, not the
			 * last second's, which a fast forward just before had pushed up) */
			double secs = (double) (SDL_GetPerformanceCounter() - h->windowT0) / (double) SDL_GetPerformanceFrequency();
			double fps = secs > 0 ? h->emuFrames / secs : 0;
			fprintf(stderr, "frame %llu: last %.0f s: %.1f fps, %d audio underrun(s), %d slow frame(s), map capture busy %d%%, "
			                "audio queue %d ms; per frame: emulating %.2f ms, drawing %.2f ms; game thread preempted %ld time(s); second screen and rewind %.2f ms, cpu %d MHz",
			        (unsigned long long) frameNow, secs, fps, h->underruns, h->slow, h->captureBusy * 100 / h->frames,
			        queuedNow * 1000 / in->freq, emuTicks * ms, drawTicks * ms, thread_preemptions() - h->preemptT0, screenTicks * ms, cpu_mhz(current_cpu()));
			long left, drawn;
			if (ui_still_counts(&left, &drawn)) fprintf(stderr, "; the second screen drawn on %ld of %ld frames", drawn, left + drawn);
			if (h->queueHi >= 0) fprintf(stderr, "; audio queue between %d and %d ms (sound delay %d ms)", h->queueLo, h->queueHi, h->audioMs);
			if (stallCount) fprintf(stderr, "; %d stall(s) over %d ms, the longest %.0f ms", stallCount, STALL_MS, stallWorst);
			if (h->dropped) fprintf(stderr, "; sound thrown away on %d frame(s) (queue too long)", h->dropped);
			if (keptTotal) fprintf(stderr, "; %u frame(s) run while the screen held a frame up", keptTotal);
#ifndef __wasi__
			if (keeper.capped) fprintf(stderr, "; %u hold(s) past %.2f s: the game waited for the screen", keeper.capped, KEEPER_CAP_S);
			keeper.capped = 0;
#endif
			fputc('\n', stderr);
		}
		h->underruns = h->slow = h->captureBusy = h->dropped = h->frames = h->emuFrames = 0;
		h->windowT0 = SDL_GetPerformanceCounter();
		h->queueLo = 1 << 30, h->queueHi = -1;
		stallCount = stallLogged = 0, stallWorst = 0;
		keptTotal = 0;
		h->preemptT0 = thread_preemptions();
		emuTicks = drawTicks = screenTicks = 0;
	}
}

/* Opens the sound device the game plays through (0 when none will open), in
 * *want: its format (the rate it runs at is fixed; see game_run_inner). Falls
 * back from the device launch.sh asked for (AUDIODEV), then through the other
 * drivers, and logs what it got. */
static SDL_AudioDeviceID open_game_audio(SDL_AudioSpec* want) {
	SDL_AudioSpec have;
	*want = (SDL_AudioSpec) { 0 };
	want->freq = 48000;
	want->format = AUDIO_S16SYS;
	want->channels = 2;
	/* GBADS_AUDIO_SAMPLES: testing only (SDL's dummy driver keeps exact time
	 * only when the buffer is a whole number of milliseconds, e.g. 480) */
	want->samples = getenv("GBADS_AUDIO_SAMPLES") ? atoi(getenv("GBADS_AUDIO_SAMPLES")) : 512;
	SDL_AudioDeviceID audio = SDL_OpenAudioDevice(NULL, 0, want, &have, 0);
#if !defined(__wasi__) && !defined(__ANDROID__)
	if (!audio && getenv("AUDIODEV")) {
		/* the device launch.sh asked for (the RG DS Plus's Stock Linux OS: ALSA's pulse)
		 * won't open: the driver's own default instead */
		fprintf(stderr, "no audio on %s (%s): the default device instead\n", getenv("AUDIODEV"), SDL_GetError());
		unsetenv("AUDIODEV");
		SDL_AudioQuit();
		SDL_AudioInit(NULL);
		audio = SDL_OpenAudioDevice(NULL, 0, want, &have, 0);
	}
#endif
#ifndef __wasi__
	if (!audio) {
		/* (a player on ROCKNIXDS heard nothing: the driver SDL picked may
		 * not reach the sound server; the others, in turn) */
		fprintf(stderr, "no audio with %s: %s\n", SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "no driver", SDL_GetError());
		static const char* const tryDrivers[] = { "pipewire", "pulseaudio", "alsa" };
		const char* first = SDL_GetCurrentAudioDriver();
		for (int i = 0; i < 3 && !audio; ++i) {
			if (first && !strcmp(first, tryDrivers[i])) continue;
			SDL_AudioQuit();
			if (SDL_AudioInit(tryDrivers[i]) != 0) continue;
			audio = SDL_OpenAudioDevice(NULL, 0, want, &have, 0);
			if (!audio) fprintf(stderr, "no audio with %s: %s\n", tryDrivers[i], SDL_GetError());
		}
		if (!audio) SDL_AudioQuit(), SDL_AudioInit(NULL);
	}
#endif
	if (audio) {
		SDL_PauseAudioDevice(audio, 0);
		fprintf(stderr, "audio: %s%s%s, %d Hz, %d channels, %d samples\n", SDL_GetCurrentAudioDriver(), getenv("AUDIODEV") ? " on " : "",
		        getenv("AUDIODEV") ? getenv("AUDIODEV") : "", have.freq, have.channels, have.samples);
	} else {
		fprintf(stderr, "no audio: %s\n", SDL_GetError());
	}
	return audio;
}

/* ---- the map refresh: once a frame, after the game's frame. When to
 * capture the map (a room change held 3 frames, a transition out of black, a
 * new subject, the interval, backing off while captures fail), the profile's
 * hideWhen and logoIf, picking up a finished capture, the pages and a
 * profile's live picture. Its state is mr's, set up again for each game; a
 * state load or a rewind sets mr.forceMap. (Was inline in game_run_inner.) */
/* (its state: sec.refresh, second.h) */


/* (second.h hook) the second screen's picture, put up as it is */
static void show_picture(const uint32_t* px) {
	tallHavePending = false; /* (a tall view's picture not yet up is older than this one) */
	send_picture(SENT_MAP, mapTex, px, sec.mapW, sec.mapH);
}

/* (hud.h hooks) the HUD's canvas and the fights' picture on the second
 * screen, whether there's a texture for the fights' picture, and the
 * backdrop's debug dump */
static void show_hud(const uint32_t* canvas) {
	send_picture(SENT_HUD, hudTex, canvas, HUD_CW, HUD_CH);
}
#if HUD_TEX_SHARED
static void show_hud_rows(const uint32_t* canvas, int y0, int rows) {
	ui_update_texture_rows(hudTex[0], canvas, HUD_CW * 4, y0, rows);
}
#else
#define show_hud_rows NULL
#endif
static void show_combat(const uint32_t* px) {
	send_picture(SENT_COMBAT, combatTex, px, sec.mapW, sec.mapH);
}
static bool has_combat(void) {
	return combatTex[0] || combatTex[1];
}
static void save_bmp(const uint32_t* px, int w, int h, const char* path) {
	SDL_Surface* bs = SDL_CreateRGBSurfaceWithFormatFrom((void*) px, w, h, 32, w * 4, SDL_PIXELFORMAT_XBGR8888);
	if (bs) SDL_SaveBMP(bs, path), SDL_FreeSurface(bs);
}

static enum GameExit game_run_inner(Config* c, const char* rom, bool fromLibrary);

/* A game's own settings (issue #53, states/<game>.cfg) are put over the
 * settings for the length of the game: what the file changed goes back to
 * what it was when the game ends, unless it was changed again meanwhile
 * (a menu choice for all games, which is saved already). */
enum GameExit game_run(Config* c, const char* rom, bool fromLibrary) {
	GamePaths p;
	game_paths(c, rom, &p);
	Config before = *c;
	int n = config_load_game_file(c, p.settings);
	Config after = *c;
	uniCfg = before;
	ui_face(UI_FACE_GAME); /* (GEN-19: before anything asks how many screens there are) */
	if (n) {
		fprintf(stderr, "game settings: %d from %s\n", n, p.settings);
		ui_layout_pictures();
	}
	enum GameExit x = game_run_inner(c, rom, fromLibrary);
	ui_stick_dpad(true);
	/* back to the settings for all games (with what was changed for them meanwhile) */
	const unsigned char *b = (const unsigned char*) &before, *a = (const unsigned char*) &after;
	unsigned char* cur = (unsigned char*) c;
	for (size_t i = 0; i < sizeof(Config); ++i)
		if (a[i] != b[i] && cur[i] == a[i]) cur[i] = b[i];
	for (int i = 0; i < config_setting_count(); ++i) {
		const Setting* st = config_setting_at(i);
		if (config_key_per_game(st->key)) config_setting_copy(c, &uniCfg, st);
	}
	ui_layout_pictures();
	ui_brightness(c->brightTop, config_bright_bottom(c));
	return x;
}

/* Dev builds: this session's buttons from here on (record.h), with what a replay has to know */
static void record_begin(void) {
	if (!record_wanted(cfg->recordPlay)) return;
	char dir[1100];
	snprintf(dir, sizeof(dir), "%s/recordings", cfg->assetDir);
	Text t = { 0 };
#ifdef GBADS_VERSION
	text_add(&t, "version: %s\n", GBADS_VERSION);
#endif
	text_add(&t, "game: %s\ncode: %s\nrom crc32: %08x\nfile crc32: %08x\n", gp.base, emu.gameCode, emu.romCrc, emu.fileCrc);
	if (emu.patchName[0]) text_add(&t, "patches: %s\n", emu.patchName);
	text_add(&t, "bios: %d\ngame boy player: %d\ncontrols: %s\ncheats: %d\n", emu_bios_path[0] != 0, emu_gbp,
	         ctlProf ? ctl_name(ctlMode) : "GBA", ra_hardcore() ? 0 : cheats_on(&cheats));
	text_add(&t, "frame buffer: %d\ntoggle: %d\n", cfg->frameBuffer, cfg->toggle);
	/* (a cartridge's clock shows local time) */
	time_t now = time(NULL);
	struct tm tm;
	char zone[8] = "";
	localtime_r(&now, &tm);
	strftime(zone, sizeof(zone), "%z", &tm);
	text_add(&t, "time zone: %s\n", zone);
	if (t.s) record_start(&emu, dir, gp.base, gp.sav, t.s);
	free(t.s);
}

static enum GameExit game_run_inner(Config* c, const char* rom, bool fromLibrary) {
	double tG = trace_ms();
	traceGameT0 = tG;
	trace_phase("game-load");
	trace("game: loading %s", rom);
	cfg = c;
	sec.lateness = 1;
	sec.captureFrames = sec.lastCaptureFrames = 0;
	config_apply_core_env(c);
	tallLiveAtStart = cfg->tallLive;
	debug = getenv("GBADS_DEBUG") != NULL;
	romPath = rom, lastLoop = 0;
	/* what the second screen reads, and how it puts its pictures up (second.h) */
	sec.emu = &emu, sec.cfg = cfg, sec.debug = debug, sec.romPath = romPath;
	sec.hooks = (SecondHooks) { show_picture, tall_show, logo_load, logo_free };
	hud.hooks = (HudHooks) { show_hud, show_combat, has_combat, save_bmp, show_hud_rows, hud.hooks.layers };
	/* tests (tools/regress.py's driver cases): the module's calls traced, and what the screens show at each screenshot */
	if (getenv("GBADS_MODULE_TRACE") && second_trace_begin(getenv("GBADS_MODULE_TRACE"))) ui_on_shot(second_trace_shot);
	game_paths(cfg, rom, &gp);
	ui_brightness(cfg->brightTop, config_bright_bottom(cfg)); /* (this game's own, if it has them) */
	game_keys_reload();
	gb_colours_setup(); /* (GB-6, GB-7: for a Game Boy game) */
	gb_keys_at_start();
	gbAskOpen = false;
	patches_setup(rom); /* GEN-9: the patches folder, what's on, and the plan every core opens the ROM with */
	profile_set_rom(NULL, 0);
#ifdef __3DS__
	/* (again for each game: the bench's per-job options) */
	host_set_cores(cfg->sideCore, cfg->captureCore, cfg->aheadCore, cfg->videoCore, cfg->core1Limit, false);
	host_set_video_wake(cfg->videoWake);
	host_set_lines_first(cfg->linesFirst);
	host_set_capture_priority(cfg->capturePriority);
	host_set_cpu_tile(cfg->cpuTile);
	host_set_async_upload(cfg->asyncUpload);
	host_set_gpu_twin(cfg->gpuTwin);
	host_set_twin_check(cfg->twinCheck);
	host_set_raw_picture(cfg->rawPicture);
	host_set_raw_check(cfg->rawCheck);
	host_set_tex_check(cfg->texCheck);
#endif
	emuRenderWorkers = cfg->renderWorkers == 2 ? 2 : 1;
#ifdef __3DS__
	{
		/* the second drawing thread is on the fourth core, a step above the
		 * hidden copy there: with one, Yoshi's Island's status screen took
		 * 6-11 s to capture (50 ms on its own), caught half drawn. So two only
		 * for a game without a hidden copy (Mario Kart: logo only, a HUD) */
		uint8_t hdr[0xB0];
		char code[5] = "";
		if (emu_rom_header(rom, hdr, sizeof(hdr))) memcpy(code, hdr + 0xAC, 4);
		const MapProfile* wp = code[0] ? profile_find(code) : NULL;
		emuHiddenCopy = cfg->map && wp && !wp->logoOnly;
		emuLiveRoom = emuHiddenCopy ? (size_t) wp->liveRoom << 10 : 0;
		if (emuHiddenCopy) emuRenderWorkers = 1;
	}
#endif
	emu_gbp = cfg->gbp; /* (issue #85: the game being played finds a Game Boy Player at its boot) */
	tG = trace_since("game load: settings, buttons and patch plan", tG);
	bool opened = emu_open(&emu, rom, gp.sav, true);
	if (!opened) {
		ui_osd_long("Couldn't load the game");
		return fromLibrary ? GAME_TO_LIBRARY : GAME_QUIT_APP;
	}
	tG = trace_since("game load: ROM and save opened (emu_open: file read / unzip, core reset)", tG);
#ifdef __ANDROID__
	{ /* issue #36: the system's memory settings, once */
		static bool memSetupLogged;
		if (!memSetupLogged) memSetupLogged = true, trace_memory_setup("at the first game");
	}
#endif
	sun_load();
	profile_set_rom(emu.gameCode, emu.romCrc); /* (a known colour patch: the profile's colours as it draws them) */
	{
		/* WS-1: a GBA DS widescreen patch's marker: the wider picture.
		 * (GBADS_WIDE=16:9, for writing a patch: that picture on any game,
		 * to see what it draws past the screen's edges) */
		EmuWide w;
		const char* force = getenv("GBADS_WIDE");
		int num = wideForceNum, den = wideForceDen;
		if (!wideForceFromPage && force) sscanf(force, "%d:%d", &num, &den);
		wideForcePending = false;
		if (num > 0 && emu_wide_ratio(num, den, &w)) emu_wide_on(&emu, &w);
		else if ((emu.patch == PATCH_APPLIED || emu.patch == PATCH_PARTIAL) && emu_wide_find(&emu, &w) && !emu_wide_on(&emu, &w))
			fprintf(stderr, "widescreen: marker found (%d x %d), not used\n", w.w, w.h);
	}
	fprintf(stderr, "game %s (%s), save %s\n", gp.base, emu.gameCode, gp.sav);
	{
		char d[640];
		fprintf(stderr, "ROM: %s\n", dump_text(d, sizeof(d)));
	}
	ctlProf = ctl_profile(emu.gameCode);
	ctl_ask_first(); /* (GEN-32; before the achievements, whose banner would run out behind it) */
#ifdef __wasi__
	webPlaying = true;
#endif
	if (emu.patch != PATCH_NONE) {
		ra_game_patched(); /* (RetroAchievements doesn't allow patched games) */
	} else {
		/* (a game that starts from a saved state or with an input script, resuming included, starts casual) */
		bool fromState = cfg->loadState[0] || cfg->inputScript[0] /* (a script plays recorded input: a testing option, never hardcore) */ || (patchHandoff[0] && file_exists(patchHandoff)) || (cfg->autoLoad && !cfg->skipAutoLoad && !patchReload && file_exists(gp.autoState) && gb_resume_matches());
		ra_start_mode(cfg->raHardcore, fromState);
		ra_game_start(&emu, rom);
		if (ra_loading()) {
			/* The server's answers for a game with a big set are parsed on this thread
			 * (a second or two of CPU on the device): behind a screen, not a second into play. */
			ui_notice("Loading achievements...", tr("A few seconds"));
			Uint32 t0 = SDL_GetTicks();
			while (ra_loading() && SDL_GetTicks() - t0 < 12000) {
				ui_events();
				ra_idle();
				SDL_Delay(20);
			}
			fprintf(stderr, "ra: waited %u ms for the achievements before starting\n", (unsigned) (SDL_GetTicks() - t0));
		}
	}
	tG = trace_since("game load: achievements (RetroAchievements: see its own lines)", tG);
	cheats_load(&cheats, cfg, rom, emu.gameCode, gp.cheats);
	if (cheats_on(&cheats)) cheats_sync();
	tG = trace_since("game load: cheats", tG);
	cheatsOpen = false;
	patchesOpen = false;
	ui_on_background(on_background);
	ui_on_foreground(on_foreground);

	second_game_start(); /* (second.c: the frame count and the map's animation start again) */
	gameTexAll = true;
	menuOpen = false;
	{
		/* a compilation: the profile of the game running in it (none yet) */
		const MapProfile* gp = profile_find(emu.gameCode);
		pickProf = gp && gp->pick ? gp : NULL;
		snprintf(sec.subCode, sizeof(sec.subCode), "%.4s", emu.gameCode);
	}
	tG = trace_since("game load: bookkeeping before the second screen", tG);
	ss_setup(rom, sec.subCode);
	tG = trace_since("game load: second screen set up (map capture thread, live view copies, HUD)", tG);
	for (int i = 0; i < nViews; ++i) {
		gameTex[i] = SDL_CreateTexture(views[i].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, game_tex_w(), game_tex_h());
		SDL_SetTextureBlendMode(gameTex[i], SDL_BLENDMODE_NONE);
	}
	ss_textures();
	tG = trace_since("game load: game textures", tG);
	unsigned bc = (unsigned) strtoul(cfg->borderColor, NULL, 16);
	borderColor = (SDL_Color) { (bc >> 16) & 0xFF, (bc >> 8) & 0xFF, bc & 0xFF, 255 };
	overlayMode[0][0] = overlayMode[1][0] = 0;
	bezelKey[0][0] = bezelKey[1][0] = 0;
	uint32_t logoGen = logo_generation();
	logoSub = 1;
	if (ui_load_logo(cfg, rom, logo_code(), emu.romCrc, logoTex, &logoW, &logoH, &logoPixel) || emu_is_gb(&emu)) make_logo_canvas();
	if (pickProf && pickProf->logoPerPick)
		/* (each game's own logo taken now, behind the compilation's, not when it's first played: PMC-2) */
		for (int i = 0; i < 6 && pickProf->pickCodes[i]; ++i) ui_logo_queue(cfg, rom, pickProf->pickCodes[i], emu.romCrc);
	logoProvisional = ui_logo_provisional();
	hud_logo_prime();
	hud_logo_pictures();
	tG = trace_since("game load: logo", tG);

	memset(pageLen, 0, sizeof(pageLen));
	memset(rowN, 0, sizeof(rowN));
	page_add(PG_GAME, M_RESUME);
	page_add(PG_GAME, M_RESTART);
	page_add(PG_GAME, M_SAVE);
	page_add(PG_GAME, M_LOAD);
	page_add(PG_GAME, M_SLOT);
	page_add(PG_GAME, M_CHEATS);
	page_add(PG_GAME, M_PATCHES);
	if (ra_enabled()) page_add(PG_GAME, M_ACH);
	if (ra_enabled() && ra_hardcore_menu(cfg->raHardcore)) page_add(PG_GAME, M_HARDCORE);
	page_add(PG_GAME, M_SHOT);
	page_add(PG_GAME, M_BUG);
	if (fromLibrary) page_add(PG_GAME, M_LIBRARY);
	page_add(PG_GAME, M_EXIT);
	ui_color_correction(correction_mode()); /* (Display > Color Correction, for this session's pictures) */
	ui_shader(shader_now());
#define ROW(pg, key) rowKeys[pg][rowN[pg]++] = key
	if (emu_is_gb(&emu)) ROW(PG_DISPLAY, "gb_size"), ROW(PG_DISPLAY, "gb_scale"), ROW(PG_DISPLAY, "gb_palette"), ROW(PG_DISPLAY, "gb_dual"), ROW(PG_DISPLAY, "gb_border"), ROW(PG_DISPLAY, "gb_correction"), ROW(PG_DISPLAY, "gb_ghosting"), ROW(PG_DISPLAY, "gb_shader"); /* (GB-2) */
	ROW(PG_DISPLAY, "scale");
	ROW(PG_DISPLAY, "map_scale");
	ROW(PG_DISPLAY, "shader");
	ROW(PG_DISPLAY, "lcd_strength");
	ROW(PG_DISPLAY, "color_correction");
	ROW(PG_DISPLAY, "lcd_ghosting");
	ROW(PG_DISPLAY, "smooth"); /* the scaling filter (issue #89) */
	if (!emu_is_gb(&emu) && ui_logo_custom(cfg, romPath, emu.gameCode)) ROW(PG_DISPLAY, "custom_logos"); /* the game has the player's own or a scraped logo (GEN-11; a Game Boy game's second screen shows none, GB-3) */
	if (nScreens >= 2) ROW(PG_SCREENS, "swap");
	ROW(PG_SCREENS, "single_layout");
	ROW(PG_SCREENS, "single_size");
	ROW(PG_SCREENS, "pad_cover");
	ROW(PG_SCREENS, "screen_match");
	ROW(PG_SCREENS, "screen_placement");
	ROW(PG_SCREENS, "overlays");
	ROW(PG_SCREENS, "overlay_screens");
	ROW(PG_SCREENS, "@overlay");
	ROW(PG_SCREENS, "brightness_top");
	if (nScreens >= 2) ROW(PG_SCREENS, "brightness_match");
	if (nScreens >= 2) ROW(PG_SCREENS, "brightness_bottom");
	ROW(PG_CONTROLS, "left_stick_dpad");
	ROW(PG_CONTROLS, "ab_swap");
	ROW(PG_CONTROLS, "button_right");
	ROW(PG_CONTROLS, "button_bottom");
	ROW(PG_CONTROLS, "button_top");
	ROW(PG_CONTROLS, "button_left");
	ROW(PG_CONTROLS, "button_l");
	ROW(PG_CONTROLS, "button_r");
	ROW(PG_CONTROLS, "button_dpad_up");
	ROW(PG_CONTROLS, "button_dpad_down");
	ROW(PG_CONTROLS, "button_dpad_left");
	ROW(PG_CONTROLS, "button_dpad_right");
	ROW(PG_CONTROLS, "button_start");
	ROW(PG_CONTROLS, "button_select");
	ROW(PG_CONTROLS, "turbo_rate");
	ROW(PG_CONTROLS, "rumble_strength");
	ROW(PG_CONTROLS, "game_boy_player");
	ROW(PG_CONTROLS, "pause_menu"); /* (last: the rows above keep their places, issue #114) */
	ROW(PG_SPEED, "show_fps");
	ROW(PG_SPEED, "match_display");
	ROW(PG_SPEED, "frame_buffer");
	ROW(PG_SPEED, "rewind");
	ROW(PG_SPEED, "rewind_seconds");
	ROW(PG_SPEED, "fast_forward");
	ROW(PG_SPEED, "ff_mute");
	ROW(PG_SPEED, "ff_rewind_signs");
	ROW(PG_SPEED, "cpu_boost");
	ROW(PG_SPEED, "save_on_quit");
	ROW(PG_SPEED, "auto_load");
	ROW(PG_MAP, "map");
	ROW(PG_MAP, "logo_background");
	ROW(PG_MAP, "map_interval");
	ROW(PG_MAP, "toggle");
	ROW(PG_MAP, "auto_rotate");
	ROW(PG_MAP, "toggle_button");
	ROW(PG_MAP, "pinball_live");
#undef ROW
	set_page(0);
	slot_pick_newest();

	record_begin();
	if (!patchHandoff[0]) autoOwn[0] = 0; /* (a new run; patches switched carry the same one on: GEN-40) */
	bool autoLoadNow = cfg->autoLoad && !cfg->skipAutoLoad; /* (Game options' Restart: from the beginning, once) */
	cfg->skipAutoLoad = false;
#ifdef __ANDROID__
	if (android_relayout_resume()) autoLoadNow = true; /* (issue #90: restarted for a display: pick up the place) */
#endif
	if (cfg->loadState[0]) {
		if (!state_load(cfg->loadState)) {
			fprintf(stderr, "could not load %s\n", cfg->loadState);
			if (!ra_hardcore()) ui_osd(load_failed_osd()); /* (hardcore: state_load has said so) */
		}
		cfg->loadState[0] = 0;
	} else if (patchHandoff[0] && file_exists(patchHandoff)) {
		/* GEN-9: patches switched without upsetting the saves: on from that very moment */
		stateNoCheck = true; /* (saved with the ROM before the change, on purpose) */
		bool ok = state_load(patchHandoff);
		stateNoCheck = false;
		remove(patchHandoff);
		patchHandoff[0] = 0;
		if (!stateWarned) ui_osd(ok ? "Patches changed. Carrying on from where you were" : "Patches changed");
	} else if (autoLoadNow && !patchReload && file_exists(gp.autoState) && !gb_resume_matches()) {
		ui_osd("Starting over, because the colors changed since the game was last played"); /* (GB-6, GB-7: a new start) */
	} else if (autoLoadNow && !patchReload && file_exists(gp.autoState)) { /* (not right after switching a patch) */
		if (state_load(gp.autoState)) {
			/* (no "Tap or press HOME for the menu" here or on a new start: first-time setup teaches it, GEN-18) */
			if (!stateWarned && cfg->raHardcore && ra_enabled() && !ra_hardcore() && !ra_host_override_active()) ui_osd("Resumed in casual mode (hardcore resumes from the menu)");
		} else if (stateLoadKind == STATE_FILE_OTHER_CORE) {
			/* (RetroArch's automatic state, from another of its GBA cores) */
			ui_osd_long("Not resumed. RetroArch's auto save is from another of its GBA cores. To share states, set RetroArch's GBA core to mGBA.");
		} else if (stateLoadBios == BIOS_REFUSAL_STATE_HAS_BIOS) {
			ui_osd_long("Not resumed. The auto save was made with a GBA BIOS (RetroArch's core had one). To use your own, see Settings > System > GBA BIOS.");
		} else if (stateLoadBios == BIOS_REFUSAL_CORE_HAS_BIOS) {
			ui_osd_long("Not resumed. The auto save was made without a GBA BIOS, and GBA DS is set to use yours. Turn it off in Settings > System > GBA BIOS.");
		}
	}
	tG = trace_since("game load: save state loaded (resume) / menu rows", tG);
	if (cfg->openPage[0]) {
		/* Game options' Patches / Cheats (issue #112): their page in the pause menu, at once */
		enum GameExit unusedExit;
		open_menu();
		activate(!strcmp(cfg->openPage, "patches") ? M_PATCHES : M_CHEATS, &unusedExit);
		cfg->openPage[0] = 0;
	}
	if (cfg->barPinned) barOpen = true, barSince = SDL_GetTicks(); /* (pinned: up from the start) */
	rewind_setup();
	tG = trace_since("game load: rewind buffer set up", tG);

	/* The device runs at a fixed rate. The GBA's own rate follows the game's
	 * sound settings (32768 Hz at power-on, 65536 Hz once Zero Mission is
	 * running...) and can change at any moment, so samples go through a
	 * converter that is rebuilt whenever it does. Opening the device at the
	 * rate of the moment made resumed games starve and fresh boots overflow. */
	SDL_AudioSpec want;
	SDL_AudioDeviceID audio = open_game_audio(&want);
	tG = trace_since("game load: audio device opened", tG);
	SDL_AudioStream* audioConv = NULL;
	int convFrom = 0;
	Health hl; /* (the sound delay in use, and the health report's counts: for this session) */
	health_init(&hl, cfg->audioLatency, want.freq);
	/* testing only: GBADS_TEST_STARVE=1 throws away the sound of 20 frames in every 100 (after frame 200) */
	const bool testStarve = getenv("GBADS_TEST_STARVE") && atoi(getenv("GBADS_TEST_STARVE"));

	static int16_t samples[4096 * 2];
	second_loop_start(); /* (second.c: the map refresh starts again for this game) */
	hotkeys_setup();
	const int modBtn = hkMod;
	/* SELECT or START as the hotkey: a GBA button, held back from the game
	 * while it's down and handed over if it comes up with nothing pressed */
	const bool modIsGame = modBtn == B_SELECT || modBtn == B_START;
	bool comboUsed = false, ffModUsed = false; /* (ffModUsed: hotkey + a held button rewound or fast-forwarded) */
	bool rewindOn = false, ffOn = false; /* turned on by their on/off hotkeys (issue #88), until pressed again */
	int comboHold = -1, comboFrames = 0; /* menu combo: the button held back, frames since */
	int comboPulse[2] = { 0, 0 };        /* SELECT, START handed to the game late */
	int modPulse = 0; /* the hotkey button (SELECT or START), tapped alone: handed to the game */
	unsigned ffPhase = 0;
	bool noPace = getenv("GBADS_NOPACE") != NULL;
	enum GameExit exitTo = GAME_QUIT_APP;
	bool done = false;
	bool wasMenu = false;

	pacedFallback = false; /* (a new game: matched again, if it's on) */
	pacing_update();
	const double freq = (double) SDL_GetPerformanceFrequency();
	double next = SDL_GetPerformanceCounter() / freq;
	double fpsT0 = next;
	int fpsFrames = 0;
#ifdef __ANDROID__
	/* a target well under the frame time: the system clocks the CPU so each
	 * frame's work takes about this long, leaving room for heavier frames
	 * (with the full 16.7 ms it clocked down until frames barely fit; with
	 * 65% the average was 11 ms and uneven frames went to 17-21 ms) */
	android_perf_init((int64_t) (frameSec * 0.5 * 1e9));
	android_set_pinning(cfg->pinCores);
	android_pin_game_thread();
#endif
	trace("game: loaded, entering the loop (%.0f ms since loading began; the map's first capture and logo may still be running)", trace_ms() - traceGameT0);
	ui_pointer_fence(); /* (taps made while it loaded, a double tap's second: dropped; issue #112) */
	trace_memory("game loaded");
	trace_phase("game");
	const char* tracePh = "game";
	/* the press that started it (the list's A) isn't the game's, however long it's held (GEN-37) */
	suppress_held();
	while (!done) {
		Uint64 loopT0 = SDL_GetPerformanceCounter(); /* (before the wait for the frame buffer's thread: capture_throttle counts it) */
		{
			/* the last iteration, if it was a stall (issue #50) */
			Uint64 t = SDL_GetPerformanceCounter();
			const double msPer = 1000.0 / (double) SDL_GetPerformanceFrequency();
			const LoopMarks* p = &loopCur;
			int queueMs = audio ? (int) (SDL_GetQueuedAudioSize(audio) / 4 * 1000 / want.freq) : 0;
			double gap = p->valid ? (double) (t - p->top) * msPer : 0;
			if (p->valid && gap < 5000) {
				TRACE_ADD("loop.interval", gap); /* top to top: the frames' spacing */
				if (gap > 20.0) TRACE_ADD("loop.over20ms", gap);
				if (gap > 33.4) TRACE_ADD("loop.over33ms", gap);
				TRACE_ADD("loop.wait_ahead", (double) (p->synced - p->top) * msPer);
				TRACE_ADD("loop.sleep", (double) (p->end - p->sleep0) * msPer);
				TRACE_ADD("audio.queue_ms", queueMs);
			}
		{
			const char* wantPh = menuOpen ? "menu" : "game";
			if (tracePh != wantPh) tracePh = wantPh, trace_phase(wantPh);
		}
			if (gap > STALL_MS && gap < 5000) {
				++stallCount;
				if (gap > stallWorst) stallWorst = gap;
				if (stallLogged < STALL_LINES) {
					++stallLogged;
					char keptNote[96] = "";
					if (p->kept) snprintf(keptNote, sizeof(keptNote), "; the game and its sound went on meanwhile (%d frame(s))", p->kept);
					fprintf(stderr,
					        "frame %llu: stall: %.0f ms between frames: waiting for the frame buffer %.1f, input and menu %.1f, emulating %.1f "
					        "(sound hand-off %.1f), second screen %.1f, drawing %.1f (top screen %.1f, bottom %.1f), after drawing %.1f, "
					        "sleeping %.1f (of %.1f asked); ran %.1f ms of it, preempted %ld time(s); sound queue %d -> %d ms; "
					        "ended at %.3f s on the system clock (as the kernel's and the journal's)%s\n",
					        p->frame, gap, (double) (p->synced - p->top) * msPer, (double) (p->emu0 - p->synced) * msPer,
					        (double) (p->emu1 - p->emu0) * msPer, p->audio, (double) (p->draw0 - p->emu1) * msPer,
					        (double) (p->draw1 - p->draw0) * msPer, p->presentTop, p->presentBottom, (double) (p->sleep0 - p->draw1) * msPer,
					        (double) (p->end - p->sleep0) * msPer, p->sleepWant * 1000.0, thread_cpu_ms() - p->cpuMs,
					        thread_preemptions() - p->preempt, p->queueMs, queueMs, mono_seconds(), p->kept ? keptNote : "");
				}
			}
			loopCur = (LoopMarks) { .top = t, .cpuMs = thread_cpu_ms(), .preempt = thread_preemptions(), .queueMs = queueMs, .frame = (unsigned long long) sec.frame };
		}
		ahead_sync(); /* the core is the loop's again */
		loopCur.synced = SDL_GetPerformanceCounter();
		second_frame_start(); /* (second.c: a loaded state's second screen put back) */
		bug_tick();
		Uint64 workT0 = SDL_GetPerformanceCounter(); /* this frame's work, without the wait at the end */
		Uint64 preM1 = workT0, preM2 = workT0, preM3 = workT0; /* (where "pre" went, for bench_pre_note) */
		long preempt0 = thread_preemptions();
		double cpuMs0 = thread_cpu_ms();
		if (((!logoTex[0] && !logoTex[1]) || logoProvisional) && logo_generation() != logoGen) {
			/* a logo finished extracting: the game's, or the one a scraped
			 * logo takes its size from (GEN-11) */
			logoGen = logo_generation();
			logo_refresh();
		}
		{
			/* back from sleep (frames stopped for over 2 seconds) or the
			 * renderer reset: the textures again */
			Uint32 nowT = SDL_GetTicks();
			bool reset = ui_render_reset();
			if (reset || (lastLoop && nowT - lastLoop > 2000)) {
				fprintf(stderr, "frame %llu: %s, pictures rebuilt\n", (unsigned long long) sec.frame,
				        reset ? "renderer reset" : "back after a pause");
				rebuild_textures();
			}
			lastLoop = SDL_GetTicks();
		}
		ui_stick_dpad((cfg->leftStickDpad && !tilt.on && !fps_live()) || menuOpen || barShown > 0); /* (#57: off for the game only; GB-17: a Game Boy tilt game's stick tilts) */
		menu_layout_sync();
		if (!ui_events()) {
			exitTo = GAME_QUIT_APP;
			break;
		}
		ui_tick();
		ui_read_buttons();
		preM1 = SDL_GetPerformanceCounter();
		{
			const char* ld = ui_script_load();
			if (ld && !state_load(ld)) fprintf(stderr, "could not load %s\n", ld);
		}

		/* ---- pointer: any tap opens the menu (unless pause_menu = home); taps in the menu press buttons */
		Pointer p;
		while (ui_next_pointer(&p)) {
			if (!menuOpen) {
				/* the quick bar: up from the bottom edge of the touchscreen
				 * brings it up, down puts it away; a tap still opens the
				 * menu (from the bottom edge or with the bar up: once the
				 * finger lifts without having swiped) */
				int ts = ui_touch_screen();
				float u = ui_px(ts);
				if (ww_pointer(&p)) continue; /* WarioWare: Twisted!'s dial and buttons */
				if (!tbDown && tilt_pointer(&p)) continue; /* GB-17: a Game Boy tilt cartridge's drag (and taps) */
				if (p.kind == 1 && toggle_btn_hit(p.screen, p.x, p.y)) {
					/* the toggle button: its tap is its own, before "a tap opens the menu" */
					tbDown = true, tbGX = p.x, tbGY = p.y;
					barGesture = G_NONE;
					continue;
				}
				if (tbDown) {
					if (p.kind == 3 && p.screen == ts && p.y - tbGY <= -u * 10) {
						/* a swipe up that began on it: the quick bar */
						tbDown = false;
						barOpen = true;
						barSince = SDL_GetTicks();
						barGesture = G_DONE;
					} else if (p.kind == 2) {
						bool in = toggle_btn_hit(p.screen, p.x, p.y);
						tbDown = false;
						if (in) toggle_press();
					}
					continue;
				}
				if (p.kind == 1) {
					barGesture = G_NONE;
					barDownOpen = barOpen;
					if (p.screen == ts && barOpen) {
						SDL_Rect pin = bar_pin(ts);
						SDL_Point pt = { p.x, p.y };
						barSince = SDL_GetTicks();
						barBtn = bar_button_at(ts, p.x, p.y);
						barGesture = barBtn >= 0 ? G_BTN : SDL_PointInRect(&pt, &pin) ? G_PIN : (ctl_tap(ts, p.x, p.y) || sun_tap(ts, p.x, p.y) || ww_bar_tap(ts, p.x, p.y)) ? G_DONE : G_TRACK;
						barGX = p.x, barGY = p.y;
						continue;
					}
					if (p.screen == ts && p.y >= screens[ts].rect.h - u * 36) {
						barGesture = G_TRACK;
						barGX = p.x, barGY = p.y;
						continue;
					}
					if (cfg->menuHomeOnly) continue; /* (In-game pause menu: HOME key only, issue #114: a touch doesn't pause) */
					open_menu();
					ignorePointerUp = true;
				} else if (p.kind == 3 && (barGesture == G_TRACK || barGesture == G_BTN || barGesture == G_PIN) && p.screen == ts) {
					int dy = p.y - barGY;
					if (!barOpen && dy <= -u * 10) {
						barOpen = true;
						barSince = SDL_GetTicks();
						barGesture = G_DONE;
						if (debug) fprintf(stderr, "frame %llu: quick bar up\n", (unsigned long long) sec.frame);
					} else if (barOpen && dy >= u * 10) {
						bar_close();
						barGesture = G_DONE;
					}
				} else if (p.kind == 2) {
					int g = barGesture;
					barGesture = G_NONE;
					if (g == G_BTN && p.screen == ts && bar_button_at(ts, p.x, p.y) == barBtn) {
						int bb = barBtn;
						barSince = SDL_GetTicks();
						if (bb != BB_EXIT) barExitArmed = 0;
						if (bb == BB_SAVE) {
							bool ok = state_save(gp.quick);
							ui_osd(ok ? "State saved." : "Save failed.");
							if (ok) barLit = bb, barLitAt = barSince;
						} else if (bb == BB_LOAD) {
							if (ra_hardcore()) ui_osd("Not in hardcore mode (achievements)"); /* (as the pause menu's Load State says, before anything else) */
							else if (!file_exists(gp.quick)) ui_osd("No quick state saved yet.");
							else if (state_load(gp.quick)) { if (!stateWarned) ui_osd("State loaded."); second_new_subject(), barLit = bb, barLitAt = barSince; }
							else ui_osd(load_failed_osd());
						} else if (bb == BB_SETTINGS) {
							open_menu();
							ignorePointerUp = false;
						} else if (bb == BB_BUG) {
							char what[200];
							/* the moment now, then the game paused for a note */
							if (ra_hardcore()) ui_osd("Bug reports aren't available in hardcore mode.");
							else if (bug_report(what, sizeof(what))) barLit = bb, barLitAt = barSince, open_menu(), note_open(true);
							else ui_osd("%s", what);
						} else if (bb == BB_EXIT) {
							/* the pause menu with "Close <game>?" up (issue #112; it was a second tap) */
							barLit = bb, barLitAt = barSince;
							open_menu();
							qpRow = QP_FOOT, qpCol = 2, qpAsk = true, qpAskSel = 0;
						}
					} else if (g == G_PIN && p.screen == ts) {
						SDL_Rect pin = bar_pin(ts);
						SDL_Point pt = { p.x, p.y };
						if (SDL_PointInRect(&pt, &pin)) {
							cfg->barPinned = !cfg->barPinned;
							barSince = SDL_GetTicks();
							save_prefs();
							ui_osd(cfg->barPinned ? "Pinned. The bar stays up." : "Unpinned. The bar hides after 5 seconds.");
						}
					} else if (g == G_TRACK) {
						/* a tap, not a swipe: with the bar up, it goes away (pinned,
						 * it stays, and a tap outside it opens the menu);
						 * otherwise the menu */
						SDL_Rect b = bar_rect(ts);
						SDL_Point pt = { barGX, barGY };
						if (barDownOpen && !cfg->barPinned) {
							bar_close();
						} else if (cfg->menuHomeOnly) {
							/* (HOME key only: a tap opens nothing; the bar's Settings button still does) */
						} else if (!barDownOpen || !SDL_PointInRect(&pt, &b)) {
							open_menu();
							ignorePointerUp = false;
						}
					}
				}
				continue;
			}
			if (p.screen != ui_touch_screen()) continue;
			if (gbAskOpen) {
				if (p.kind == 2) {
					for (int i = 0; i < 2; ++i) {
						if (in_rect(gb_ask_btn(p.screen, i), p.x, p.y)) {
							gbAskSel = i;
							if (gb_ask_pick(i, &exitTo)) done = true;
							break;
						}
					}
				}
				continue;
			}
			if (achOpen) {
				if (p.kind == 1) {
					if (pg_back_at(p.screen, p.x, p.y)) {
						close_ach(); /* Back */
						ignorePointerUp = true;
						continue;
					}
					achPressed = true;
					achPressY = p.y;
					achPressScroll = ra_list_scroll_pos();
				} else if (p.kind == 3 && achPressed) {
					ra_list_set_scroll(p.screen, achPressScroll - (p.y - achPressY));
				} else if (p.kind == 2) {
					achPressed = false;
					ignorePointerUp = false;
				}
				continue;
			}
			if (noteOpen) {
				int r, c;
				if (p.kind == 1) {
					ignorePointerUp = false;
					notePressKey = -1;
					if (pg_back_at(p.screen, p.x, p.y)) {
						note_done(false); /* Skip */
						ignorePointerUp = true;
						continue;
					}
					if (note_key_at(p.screen, p.x, p.y, &r, &c)) notePressKey = r * 16 + c, noteRow = r, noteCol = c;
				} else if (p.kind == 2) {
					if (!ignorePointerUp && note_key_at(p.screen, p.x, p.y, &r, &c) && r * 16 + c == notePressKey) note_press(r, c);
					notePressKey = -1;
					ignorePointerUp = false;
				}
				continue;
			}
			if (patchesOpen) {
				float px = ui_px(p.screen);
				if (p.kind == 1) {
					if (tab_at(p.screen, p.x, p.y, 2) == 0) {
						patchesOpen = false; /* Back */
						ignorePointerUp = true;
						continue;
					}
					patchPressRow = patch_row_at(p.screen, p.x, p.y);
					patchPressY = p.y;
					patchPressScroll = patchScroll;
					patchDragging = false;
					ignorePointerUp = false;
				} else if (p.kind == 3 && patchPressRow != -2) {
					if (abs(p.y - patchPressY) > px * 4) patchDragging = true;
					if (patchDragging) {
						CheatGeom g = cheat_geom(p.screen);
						patchScroll = SDL_clamp(patchPressScroll - (p.y - patchPressY), 0, patch_max_scroll(&g));
					}
				} else if (p.kind == 2) {
					int row = patch_row_at(p.screen, p.x, p.y);
					if (!ignorePointerUp && !patchDragging && row >= 0 && row == patchPressRow && patchMoving) {
						/* moving one: where it goes (another that's on), else put it down */
						int to = patchRows[row].kind == PR_PATCH ? patchRows[row].order : -1;
						int from = patchRows[patchSel].order;
						if (to >= 0 && to != from) {
							for (int k = 0; k < abs(to - from); ++k) patch_shift(to > from ? 1 : -1);
						} else {
							patch_pick_up();
						}
					} else if (!ignorePointerUp && !patchDragging && row >= 0 && row == patchPressRow &&
					           !patch_row_text_only(patchRows[row].kind)) {
						if (row != patchSel) patchArmed = -1, patchNote[0] = 0;
						patchSel = row;
						if (patch_on_number(p.screen, row, p.x)) {
							patch_pick_up(); /* (its number: picked up to move) */
						} else if (patch_choose(row, false)) {
							exitTo = GAME_RELOAD;
							done = true;
						}
					}
					patchPressRow = -2;
					patchDragging = false;
					ignorePointerUp = false;
				}
				continue;
			}
			if (cheatsOpen) {
				float px = ui_px(p.screen);
				if (p.kind == 1) {
					if (tab_at(p.screen, p.x, p.y, 2) == 0) {
						cheatsOpen = false; /* Back */
						ignorePointerUp = true;
						continue;
					}
					cheatPressRow = cheat_row_at(p.screen, p.x, p.y);
					cheatPressY = p.y;
					cheatPressScroll = cheatScroll;
					cheatDragging = false;
					ignorePointerUp = false;
				} else if (p.kind == 3 && cheatPressRow != -2) {
					if (abs(p.y - cheatPressY) > px * 4) cheatDragging = true;
					if (cheatDragging) {
						CheatGeom g = cheat_geom(p.screen);
						cheatScroll = SDL_clamp(cheatPressScroll - (p.y - cheatPressY), 0, cheat_max_scroll(&g));
					}
				} else if (p.kind == 2) {
					int row = cheat_row_at(p.screen, p.x, p.y);
					if (!ignorePointerUp && !cheatDragging && row >= 0 && row == cheatPressRow && cheat_row_pickable(row)) {
						cheatSel = row;
						toggle_cheat(row);
					}
					cheatPressRow = -2;
					cheatDragging = false;
					ignorePointerUp = false;
				}
				continue;
			}
			if (stOpen) {
				if (st_pointer(&p, &exitTo)) done = true;
				continue;
			}
			if (curPage == PG_GAME) {
				if (qp_pointer(&p, &exitTo)) done = true;
				continue;
			}
			if (p.kind == 1) {
				int t = tab_at(p.screen, p.x, p.y, N_PAGES);
				if (t >= 0) {
					if (t != curPage) set_page(t);
					ignorePointerUp = true;
					continue;
				}
			}
			if (page_is_rows(curPage)) {
				rows_touch(&p);
				continue;
			}
			int it = item_at(p.screen, p.x, p.y);
			if (p.kind == 1) {
				ignorePointerUp = false;
				menuPressed = it, rowDragY = p.y;
				if (it >= 0) menuSel = it;
			} else if (p.kind == 3 && nMenuRows > ROW_VIS && menuPressed >= 0 && abs(p.y - rowDragY) >= menu_geom(p.screen).h + menu_geom(p.screen).gap) {
				/* a finger dragged up or down moves the list a row at a time: no longer a tap */
				itemTop = SDL_clamp(itemTop + (p.y < rowDragY ? 1 : -1), 0, nMenuRows - ROW_VIS);
				rowDragY = p.y, menuPressed = -1, ignorePointerUp = true;
			} else if (p.kind == 3 && menuPressed >= 0 && it >= 0) {
				menuSel = it;
			} else if (p.kind == 2) {
				if (!ignorePointerUp && it >= 0 && it == menuPressed && menuItems[it] == M_SLOT) {
					/* (the slot row: its left third goes back a slot, the rest forward) */
					SDL_Rect r = item_rect(p.screen, it);
					slot_step(p.x < r.x + r.w / 3 ? -1 : 1);
				} else if (!ignorePointerUp && it >= 0 && it == menuPressed && activate(menuItems[it], &exitTo)) done = true;
				menuPressed = -1;
				ignorePointerUp = false;
			}
		}
		if (done) break;

		/* ---- the menu combo (menu_combo = select+start; on Android, where HOME
		 * belongs to the system): pressing both opens the menu. The first of
		 * the two is held back from the game for a few frames, so that a combo
		 * doesn't also press SELECT (a map in some games) or START (pause);
		 * if the other doesn't follow, it goes to the game after all. */
		bool comboOpened = false;
		if (!menuOpen && !strcmp(cfg->menuCombo, "select+start")) {
			if (comboHold < 0) {
				if (btn_pressed(B_SELECT) && btn_pressed(B_START)) comboHold = B_START, comboFrames = 0;
				else if (btn_pressed(B_SELECT) && !btnNow[B_START]) comboHold = B_SELECT, comboFrames = 0;
				else if (btn_pressed(B_START) && !btnNow[B_SELECT]) comboHold = B_START, comboFrames = 0;
			}
			if (comboHold >= 0) {
				int other = comboHold == B_SELECT ? B_START : B_SELECT;
				if (btnNow[comboHold] && btnNow[other]) {
					open_menu();
					comboOpened = true;
					comboUsed = true; /* not a hotkey, nor a plain SELECT for the game */
					comboHold = -1;
				} else if (!btnNow[comboHold]) {
					comboPulse[comboHold == B_START] = 4; /* a quick tap: give it to the game now */
					comboHold = -1;
				} else if (++comboFrames > 5) {
					comboHold = -1; /* just held: the game gets it from here */
				}
			}
		} else {
			comboHold = -1;
		}

		/* ---- HOME (or the hotkey modifier) alone toggles the menu; with a button it's a hotkey */
		bool mod = btnNow[modBtn];
		/* The held buttons (L2 / R2 at first; issue #88): held alone, or
		 * with the hotkey when no action has the button. Hotkey + the
		 * fast-forward button fast-forwards with the game's buttons going
		 * through, so text can still be skipped (RetroArch's habit; issue
		 * #44). No hotkeys meanwhile, and letting go of the hotkey doesn't
		 * open the menu. */
		const bool canRewind = cfg->rewind && !ra_hardcore();
		const bool canFF = cfg->fastForward && !ra_hardcore(); /* (hardcore: no fast forward either; RetroAchievements counts it with the speed-ups they don't allow) */
		if (!canFF) ffOn = false;
		bool rewindHeld = canRewind && hkHold[HOLD_REWIND] >= 0 && btnNow[hkHold[HOLD_REWIND]] && !(mod && hk_is_action(hkHold[HOLD_REWIND]));
		bool ffHeld = canFF && hkHold[HOLD_FF] >= 0 && btnNow[hkHold[HOLD_FF]] && !(mod && hk_is_action(hkHold[HOLD_FF]));
		bool ffMod = mod && !menuOpen && (rewindHeld || ffHeld);
		if (ffMod) comboUsed = ffModUsed = true;
		if (!menuOpen) {
			for (int i = 0; i < HK_COUNT; ++i) {
				if (!hk_pressed(hkBtn[i])) continue;
				if (!hkAlone[i] && !(mod && !ffMod)) continue; /* (alone: the button by itself, hotkey button or not) */
				if (i == HK_TOGGLE && !cfg->toggle && !ww.dial) continue; /* (off: HOME + its button is as it always was) */
				if (mod) comboUsed = true;
				if (debug) fprintf(stderr, "hotkey: %s\n", hotkeyNames[i]);
				switch (i) {
				case HK_QUIT:
					if (ui_confirm_quit(game_under, NULL)) exitTo = GAME_QUIT_APP, done = true; /* (asked first: issue #112) */
					break;
				/* (Close game: back to the game list; started straight into a
				 * game, by a launcher or --rom, there is none: it closes GBA DS, asked first) */
				case HK_GAME:
					if (fromLibrary || ui_confirm_quit(game_under, NULL)) exitTo = fromLibrary ? GAME_TO_LIBRARY : GAME_QUIT_APP, done = true;
					break;
				/* (the quick state, as the quick bar's buttons) */
				case HK_SAVE: ui_osd(state_save(gp.quick) ? "State saved." : "Save failed."); break;
				case HK_LOAD:
					if (ra_hardcore()) ui_osd("Not in hardcore mode (achievements)");
					else if (!file_exists(gp.quick)) ui_osd("No quick state saved yet.");
					else if (state_load(gp.quick)) { if (!stateWarned) ui_osd("State loaded."); second_new_subject(); }
					else ui_osd(load_failed_osd());
					break;
				case HK_BAR: bar_toggle(); break;
				case HK_SWAP: swap_screens(); break;
				case HK_TOGGLE: if (ww.dial) ww_switch(); else toggle_press(); break;
				/* (on until pressed again; the other one stops) */
				case HK_REWIND_TOGGLE:
					if (ra_hardcore()) ui_osd("Rewind isn't available in hardcore mode.");
					else if (!cfg->rewind) ui_osd("Rewind is off in the settings.");
					else rewindOn = !rewindOn, ffOn = false;
					break;
				case HK_FF_TOGGLE:
					if (ra_hardcore()) ui_osd("Fast forward isn't available in hardcore mode.");
					else if (!cfg->fastForward) ui_osd("Fast forward is off in the settings.");
					else ffOn = !ffOn, rewindOn = false;
					break;
				case HK_SHADER: shader_switch(true); break;
				}
			}
		}
		if (btn_released(B_HOME) && !(modBtn == B_HOME && comboUsed)) {
			if (menuOpen) menuOpen = false;
			else open_menu();
		}
		if (btn_released(modBtn)) {
			if (comboUsed && !ffModUsed) suppress_held(); /* (not after hotkey + R2: the game had them) */
			else if (!menuOpen && modIsGame) modPulse = 4; /* tapped alone: the game gets it */
			else if (!menuOpen && modBtn == B_L3) bar_toggle();
			comboUsed = ffModUsed = false;
		}
		if (done) break;

		if (menuOpen && settingsWant >= 0) {
			int t = settingsWant;
			settingsWant = -1;
			settings_open_in_game(t);
			menuNote[0] = 0;
		}
		if (menuOpen && gbAskOpen) {
			if (btn_pressed(B_UP) || btn_pressed(B_DOWN)) gbAskSel = !gbAskSel;
			if (btn_pressed(B_A)) {
				if (gb_ask_pick(gbAskSel, &exitTo)) done = true;
			} else if (btn_pressed(B_B) || btn_pressed(B_START)) {
				gbAskOpen = false; /* (back to the menu, the changes kept) */
			}
		} else if (menuOpen && achOpen) {
			int scr = ui_touch_screen();
			static int held[2];
			for (int k = 0; k < 2; ++k) {
				int b = k ? B_DOWN : B_UP;
				if (key_repeat(&held[k], btnNow[b])) ra_list_scroll(scr, (k ? 1 : -1) * ra_list_step(scr));
			}
			int page = ach_area(scr).h * 3 / 4;
			if (btn_pressed(B_L)) ra_list_scroll(scr, -page);
			if (btn_pressed(B_R)) ra_list_scroll(scr, page);
			if (btn_pressed(B_B)) close_ach();
			if (btn_pressed(B_START)) close_ach(), menuOpen = false;
		} else if (menuOpen && noteOpen) {
			/* D-pad (repeating while held) and A on the keys; B deletes (or,
			 * with nothing typed, skips), X a space, SELECT Shift, START done */
			static int held[4];
			const int dirs[4] = { B_UP, B_DOWN, B_LEFT, B_RIGHT };
			for (int k = 0; k < 4; ++k) {
				if (key_repeat(&held[k], btnNow[dirs[k]]))
					note_move(ui_touch_screen(), k == 0 ? -1 : k == 1 ? 1 : 0, k == 2 ? -1 : k == 3 ? 1 : 0);
			}
			if (btn_pressed(B_A)) note_press(noteRow, noteCol);
			else if (btn_pressed(B_B)) {
				if (noteLen) noteText[--noteLen] = 0;
				else note_done(false);
			} else if (btn_pressed(B_X)) note_type(" ");
			else if (btn_pressed(B_SELECT)) noteShift = !noteShift;
			else if (btn_pressed(B_START)) note_done(true);
		} else if (menuOpen && patchesOpen) {
			static int pheld[2];
			for (int k = 0; k < 2; ++k) {
				int b = k ? B_DOWN : B_UP;
				if (key_repeat(&pheld[k], btnNow[b])) patch_move(k ? 1 : -1);
			}
			CheatGeom g = cheat_geom(ui_touch_screen());
			int page = SDL_max(1, g.listH / (g.rowH + g.gap) - 1);
			if (!patchMoving && btn_pressed(B_L)) for (int k = 0; k < page; ++k) patch_move(-1);
			if (!patchMoving && btn_pressed(B_R)) for (int k = 0; k < page; ++k) patch_move(1);
			bool later = patchArmed >= 0 && btn_pressed(B_Y);
			if (btn_pressed(B_X)) patch_pick_up(); /* (pick a patch that's on up to move it, or put it down) */
			else if ((btn_pressed(B_A) || later) && patch_choose(patchSel, later)) {
				exitTo = GAME_RELOAD;
				done = true;
			}
			if (btn_pressed(B_B)) {
				if (patchMoving) patch_pick_up();
				else if (patchArmed >= 0) patchArmed = -1, patchNote[0] = 0;
				else patchesOpen = false;
			}
			if (btn_pressed(B_START)) patchMoving = false, patchesOpen = false, menuOpen = false;
		} else if (menuOpen && cheatsOpen) {
			/* D-pad repeats while held */
			static int held[2];
			for (int k = 0; k < 2; ++k) {
				int b = k ? B_DOWN : B_UP;
				if (key_repeat(&held[k], btnNow[b])) cheat_move(k ? 1 : -1);
			}
			CheatGeom g = cheat_geom(ui_touch_screen());
			int page = SDL_max(1, g.listH / (g.rowH + g.gap) - 1);
			if (btn_pressed(B_L)) for (int k = 0; k < page; ++k) cheat_move(-1);
			if (btn_pressed(B_R)) for (int k = 0; k < page; ++k) cheat_move(1);
			if (btn_pressed(B_A)) toggle_cheat(cheatSel);
			if (btn_pressed(B_B)) cheatsOpen = false;
			if (btn_pressed(B_START)) cheatsOpen = false, menuOpen = false;
		} else if (menuOpen && stOpen) {
			if (st_input(&exitTo)) break;
		} else if (menuOpen && curPage == PG_GAME && !comboOpened) {
			if (qp_input(&exitTo)) break;
		} else if (menuOpen) {
			if (!comboOpened) { /* (START just opened it: not also a close) */
				if (btn_pressed(B_L) && curPage > 0) set_page(curPage - 1);
				if (btn_pressed(B_R) && curPage < N_PAGES - 1) set_page(curPage + 1);
				if (page_is_rows(curPage)) {
					rows_input();
					if (btn_pressed(B_B) || btn_pressed(B_START)) menuOpen = false;
				} else {
					if (btn_pressed(B_DOWN)) menu_move(1);
					if (btn_pressed(B_UP)) menu_move(-1);
					if (menuItems[menuSel] == M_SLOT && (btn_pressed(B_LEFT) || btn_pressed(B_RIGHT))) slot_step(btn_pressed(B_LEFT) ? -1 : 1);
					if ((btn_pressed(B_LEFT) || btn_pressed(B_RIGHT)) && itemSide[menuSel] >= 0) {
						/* the other half of the row */
						int to = btn_pressed(B_LEFT) ? 0 : 1;
						for (int i = 0; i < nMenuItems; ++i)
							if (itemRow[i] == itemRow[menuSel] && itemSide[i] == to) menuSel = i;
					}
					if (btn_pressed(B_B) || btn_pressed(B_START)) menuOpen = false;
					else if (btn_pressed(B_A) && activate(menuItems[menuSel], &exitTo)) break;
				}
			}
			if (menuOpen && !wasMenu && audio) {
				SDL_PauseAudioDevice(audio, 1);
				SDL_ClearQueuedAudio(audio);
			}
		}
		if (wasMenu && !menuOpen && restart_wanted()) {
			menuOpen = true, gbAskOpen = true, gbAskSel = 0; /* (GB-6, GB-7, GEN-26: restart now, or discard the changes) */
		}
		if (wasMenu && !menuOpen) {
			st_close();
			if (noteOpen) note_done(true); /* (closed some other way: saved with what's typed) */
			suppress_held();
			if (cfg->barPinned) barOpen = true, barSince = SDL_GetTicks(); /* (pinned: back after the menu) */
			if (audio) SDL_PauseAudioDevice(audio, 0);
			next = SDL_GetPerformanceCounter() / freq;
			fpsT0 = next;
			fpsFrames = 0;
			pacedMisses = pacedMissSecs = 0; /* (the menu's time isn't the game's) */
			second_new_subject();
			hl.quietUntil = sec.frame + 150; /* (the queue was cleared for the menu: refilling) */
		}
#ifdef __ANDROID__
		android_perf_ui(menuOpen); /* (a press in the menu asks for full speed, issue #36; a menu in use is drawn every frame on a Thor, HW-7) */
#endif
		if (menuOpen && !wasMenu && !cfg->languageAsked) {
			/* launched straight into a game on a first install: the first pause asks the language, then the menu opens (issue #92) */
			if (audio) {
				SDL_PauseAudioDevice(audio, 1);
				SDL_ClearQueuedAudio(audio);
			}
			library_setup(cfg);
			suppress_held();
		}
		if (menuOpen != wasMenu) {
			ui_transition(ui_touch_screen(), menuOpen ? UI_SLIDE_UP : UI_SLIDE_DOWN); /* (the menu slides up over the game, down as it goes: issue #112) */
			if (stSlide < 0) st_free();
			menuSlide = true, stSlide = 0;
		}
		wasMenu = menuOpen;
		menu_layout_sync();

		if (menuOpen) {
			ra_idle();
			ui_clear();
			draw_game();
			draw_menu_slid();
			ui_present();
			SDL_Delay(16);
			next = SDL_GetPerformanceCounter() / freq;
			continue;
		}

		if (btn_pressed(B_L3) && modBtn != B_L3 && hkHold[HOLD_REWIND] != B_L3 && hkHold[HOLD_FF] != B_L3 && !hk_alone_btn(B_L3)) bar_toggle(); /* (L3: the quick menu, as a swipe up, unless it's held to rewind or fast-forward) */

		/* ---- emulate */
		uint32_t keys = 0;
		for (int b = 0; b < B_COUNT; ++b) {
			if (!btnNow[b]) suppress[b] = false; /* released: counts again */
		}
		/* a held button the game could use (one moved from L2 / R2) is kept
		 * from it, until released */
		for (int i = 0; i < HOLD_COUNT; ++i) {
			if (hkHold[i] >= 0 && btnNow[hkHold[i]] && !(btnNow[modBtn] && hk_is_action(hkHold[i]))) suppress[hkHold[i]] = true;
		}
		for (int i = 0; i < HK_COUNT; ++i) {
			if (hkAlone[i] && btnNow[hkBtn[i]]) suppress[hkBtn[i]] = true; /* (an action's alone: never the game's) */
		}
		if (modIsGame && btnNow[modBtn]) {
			/* the hotkey (SELECT or START) held: the actions' buttons are
			 * kept from the game until released, the rest go through */
			for (int i = 0; i < HK_COUNT; ++i) {
				if (hkBtn[i] >= 0 && btnNow[hkBtn[i]]) suppress[hkBtn[i]] = true;
			}
		}
		keys |= build_keys(btnNow, modBtn, modIsGame, ffMod, comboHold);
		if (modPulse > 0) keys |= modBtn == B_START ? K_START : K_SELECT, --modPulse;
		if (comboPulse[0] > 0) keys |= K_SELECT, --comboPulse[0];
		if (comboPulse[1] > 0) keys |= K_START, --comboPulse[1];
		{
			static uint32_t lastKeys;
			if (debug && keys != lastKeys) fprintf(stderr, "frame %llu: game keys %03x\n", (unsigned long long) sec.frame, keys);
			lastKeys = keys;
		}

		bool rewinding = rewindHeld || (rewindOn && canRewind);
		bool ff = (ffHeld || ffOn) && !rewinding;
		ffBox = ff;
		/* Max (ff_speed 0): as many frames as fit in about 70% of a display
		 * frame (the rest for drawing it), up to FF_MAX_RUNS; the sound
		 * thinned out by the last count */
		const bool ffMax = ff && cfg->ffSpeed <= 0;
		static int maxRan = 4;
		int runs = ffMax ? FF_MAX_RUNS : ff ? cfg->ffSpeed : 1;
		int thin = ffMax ? maxRan : runs; /* every thin-th sound sample kept */
		/* Audio keeps flowing during fast-forward: every runs-th sample is kept,
		 * so the device gets real-time worth of (sped-up) sound. Starving it
		 * makes PulseAudio/PipeWire grow their buffers after each underrun,
		 * which is what made the lag worse every time. */
		int queuedNow = audio ? (int) (SDL_GetQueuedAudioSize(audio) / 4) : 0;
		bool dropAudio = queuedNow > hl.targetQueued * 3; /* hard cap on drift */
		preM2 = SDL_GetPerformanceCounter();
		/* Health report (always on, every 5 s when something went wrong), and the sound delay
		 * raised when the sound keeps running dry */
		health_frame(&hl, &(HealthFrame) { .frame = sec.frame, .queuedNow = queuedNow, .freq = want.freq, .audio = audio != 0,
		                                   .ff = ff, .rewinding = rewinding, .dropAudio = dropAudio,
		                                   .mapBusy = sec.mc && mapcap_busy(sec.mc), .autoRaise = cfg->audioAuto });
		if (debug && audio && sec.frame % 30 == 0) {
			fprintf(stderr, "audio queue %d ms%s\n", queuedNow * 1000 / want.freq, ff ? " (ff)" : "");
		}
		preM3 = SDL_GetPerformanceCounter();
		Uint64 emuT0 = SDL_GetPerformanceCounter(), raT = 0, audT = 0;
		double emuCpu0 = thread_cpu_ms();
		if (rewinding) {
			/* Rewinding: each frame goes back one state of the buffer (two
			 * frames) and runs one frame to draw it, so it plays backwards at
			 * double speed; silent, no achievements. At the buffer's start
			 * the picture stays. */
			aheadReady = false; /* (a frame emulated ahead belongs to the present) */
			bug_reset();
			if (emu_rewind_step(&emu)) {
				emu_frame(&emu, 0);
				rewindBox = 1;
			} else {
				rewindBox = 2;
			}
			while (emu_audio_read(&emu, samples, 4096) > 0) {}
			rewindTick = 0;
			wasRewinding = true;
		} else if (wasRewinding) {
			wasRewinding = false;
			rewindBox = 0;
			second_new_subject(); /* the map, as of where the rewind stopped */
		}
		int ran = 0;
		for (int i = 0; i < (rewinding ? 0 : runs); ++i) {
			if (ffMax && i > 0 && (SDL_GetPerformanceCounter() - emuT0) / freq > frameSec * 0.7) break;
			++ran;
			if (i == 0 && aheadReady) aheadReady = false; /* emulated by the worker while the last frame was shown */
			else run_frame(keys);
			state_thumbnail_step();
			Uint64 raT0 = SDL_GetPerformanceCounter();
			ra_frame();
			raT += SDL_GetPerformanceCounter() - raT0;
			Uint64 audT0 = SDL_GetPerformanceCounter();
			size_t got;
			while ((got = emu_audio_read(&emu, samples, 4096)) > 0) {
				if (!audio || dropAudio) continue;
				if (testStarve && sec.frame > 200 && sec.frame % 100 >= 20 && sec.frame % 100 < 40) continue;
				if (thin > 1) {
					size_t outN = 0;
					for (size_t f = 0; f < got; ++f) {
						if (ffPhase++ % thin == 0) {
							samples[outN * 2] = samples[f * 2];
							samples[outN * 2 + 1] = samples[f * 2 + 1];
							++outN;
						}
					}
					got = outN;
				}
				if (!got) continue;
				/* matched to the display, the game makes its sound audioSpeed times
				 * faster than real time: resample it from that much higher a rate */
				int rate = (int) lround(emu_audio_rate(&emu) * audioSpeed);
				if (rate != convFrom || !audioConv) {
					if (audioConv) SDL_FreeAudioStream(audioConv);
					audioConv = SDL_NewAudioStream(AUDIO_S16SYS, 2, rate, AUDIO_S16SYS, 2, want.freq);
					if (debug || convFrom) fprintf(stderr, "frame %llu: game audio rate %d Hz\n", (unsigned long long) sec.frame, rate);
					convFrom = rate;
				}
				if (!audioConv) continue;
				SDL_AudioStreamPut(audioConv, samples, (int) got * 4);
				static int16_t conv[8192 * 2];
				int bytes;
				while ((bytes = SDL_AudioStreamGet(audioConv, conv, sizeof(conv))) > 0) {
					/* Paced by the display, the loop can't slow down or speed up to
					 * keep the sound queue level, so the sound gives: a sample frame
					 * dropped or repeated per chunk (at most ~0.1%, inaudible) while
					 * the queue is a quarter off its target. */
					if (pacedHz > 0 && bytes >= 8) {
						int q = (int) (SDL_GetQueuedAudioSize(audio) / 4);
						if (q > hl.targetQueued * 5 / 4) bytes -= 4;
						else if (q < hl.targetQueued * 3 / 4 && bytes + 4 <= (int) sizeof(conv)) {
							memcpy((char*) conv + bytes, (char*) conv + bytes - 4, 4);
							bytes += 4;
						}
					}
					int vol = ff && cfg->ffMute ? 0 : ui_volume(); /* (issue #109: muted, the sound still flows, as silence, so the queue keeps its level) */
					if (vol < 100) {
						/* (squared: closer to how loud it sounds) */
						int gain = vol * vol * 65536 / 10000;
						for (int k = 0; k < bytes / 2; ++k) conv[k] = (int16_t) (conv[k] * gain >> 16);
					}
					SDL_QueueAudio(audio, conv, bytes);
				}
			}
			audT += SDL_GetPerformanceCounter() - audT0;
		}
		if (ffMax) maxRan = SDL_max(1, ran);
		runs = rewinding ? runs : SDL_max(1, ran); /* (the frames run, for the rewind buffer and the speed) */
		hl.emuFrames += runs; /* (the health report's speed) */
		Uint64 emuT1 = SDL_GetPerformanceCounter();
		double emuCpu1 = thread_cpu_ms();
		emuTicks += emuT1 - emuT0;
		double benchEmuMs = (emuT1 - emuT0) * 1000.0 / SDL_GetPerformanceFrequency();
		++sec.frame;
		/* the game's motor, at the player's strength (issue #83); not while rewinding or fast-forwarding
		 * (a frame in the loop isn't a frame of the game's time), and a paused game stops by itself:
		 * each request to the motor runs out after 120 ms */
		ui_rumble((rewinding || ran > 1 || ffMax) ? 0.0f : (emu_is_gb(&emu) ? gb_rumble(emu_rumble_level(&emu)) : ww_rumble(emu_rumble_level(&emu))) * SDL_clamp(cfg->rumbleStrength, 0, 100) / 100.0f);
		{ /* (the log says what the game did, for a device that doesn't buzz) */
			static bool rumbleSaid, stopSaid;
			if (rumbleSaid && !stopSaid && emu_rumble_level(&emu) <= 0) stopSaid = true, fprintf(stderr, "rumble: the game stopped rumble (frame %llu)\n", (unsigned long long) sec.frame);
			static bool gbpSaid;
			if (!gbpSaid && emu_gbp_found(&emu)) gbpSaid = true, fprintf(stderr, "rumble: the game found a Game Boy Player (frame %llu; game_boy_player %d)\n", (unsigned long long) sec.frame, cfg->gbp); /* (issue #85) */
			if (!rumbleSaid && emu_rumble_level(&emu) > 0) rumbleSaid = true, fprintf(stderr, "rumble: the game asked for rumble (frame %llu, level %.2f, strength %d%%, motor %.2f)\n", (unsigned long long) sec.frame, emu_rumble_level(&emu), cfg->rumbleStrength, emu_rumble_level(&emu) * SDL_clamp(cfg->rumbleStrength, 0, 100) / 100.0f);
		}
		/* the rewind buffer: a state every second emulated frame */
		if (cfg->rewind && !ra_hardcore() && !rewinding && (rewindTick += runs) >= 2) {
			emu_rewind_append(&emu);
			rewindTick = 0;
		}

		/* ---- a compilation: the game running in it */
		if (pickProf && sec.frame % 15 == 0) {
			const char* pc = pickProf->pick(&emu);
			if (!pc) pc = emu.gameCode;
			if (strncmp(pc, sec.subCode, 4)) ss_switch(rom, pc);
		}

		/* ---- the second screen: map refresh, screen copy, tall view, HUD, fights (second.c) */
		second_step(nScreens);
		if (ctl_snes()) {
			const typeof(ctlProf->controls.snes)* sn = &ctlProf->controls.snes;
			snesHere = memprobes_match(sn->when, 3, &emu) ? SNES_PLAY : sn->menus[0].addr && memprobes_match(sn->menus, 3, &emu) ? SNES_MENUS : SNES_NOT;
		}
		fps_look();
		if (ctlProf) {
			/* switch after a few frames in the new state, not on one odd frame */
			static int ctlStreak;
			ctlStreak = ctl_playing_now() != ctlPlaying ? ctlStreak + 1 : 0;
			if (ctlStreak >= 3) {
				ctlPlaying = !ctlPlaying;
				ctlStreak = 0;
				if (debug && ctlMode == CTL_AUTO) {
					fprintf(stderr, "frame %llu: auto controls: %s\n", (unsigned long long) sec.frame, ctlPlaying ? "four-face" : "GBA");
				}
			}
		}

		wide_force_apply(); /* (the wide web player's ratio, changed) */
		Uint64 drawT0 = SDL_GetPerformanceCounter();
		double drawCpu0 = thread_cpu_ms();
		/* frame buffer: start the next frame now; this one is drawn from a copy */
		int shownPitch = GBA_W;
		const uint32_t* shownFb = emu_fb_rows(&emu, &shownPitch); /* (the 3DS's raw_picture: rows 256 words apart) */
		/* (Pokemon Pinball's tall view always: two copies of the game beside
		 * it only keep full speed with the frame emulated alongside the drawing) */
		if ((cfg->frameBuffer || tallProf || sec.climbProf) && !ff && !rewinding) {
			emu_fb_copy(&emu, aheadFb);
			if (ahead_start(keys)) aheadInFlight = true, shownFb = aheadFb, shownPitch = GBA_W;
		}
		if (hud.mirrorOn && hud.mirrorHave) shownFb = hud.mirrorHeld, shownPitch = GBA_W; /* (hud.mirror: the picture from before) */
		if (hud.gameTall) shownFb = hud.gameTall, shownPitch = GBA_W; /* (profile.above) */
		if (tallLive) shownFb = cfg->swap ? tallBot : tallTop, shownPitch = GBA_W; /* (profile.tall: the table's upper half on the top screen) */
		if (ghost_mode() != GH_OFF) shownFb = ghost_frame(shownFb && shownPitch == GBA_W ? shownFb : emu_fb(&emu), ghost_mode()), shownPitch = GBA_W;
		if (dots_on()) shownFb = dots_filter(shownFb && shownPitch == GBA_W ? shownFb : emu_fb(&emu)), shownPitch = GBA_W;
		if (hud.gameShown) shownFb = hud.gameShown, shownPitch = GBA_W; /* (hud.slide: the picture moving across the seam) */
#ifdef __3DS__
		emu_fb_to_gpu(&emu, ff || rewinding);
#endif
		/* only the view the game is on needs it (all of them right after a swap,
		 * since the menu draws the game without uploading) */
		double trU0 = trace_ms();
		tall_flush(); /* (issue #36: the live view's picture, kept by tall_show) */
		for (int i = 0; i < nViews; ++i) {
			if (gameTexAll || i == screens[game_screen()].view) game_upload(i, shownFb, shownPitch);
		}
		TRACE_ADD("loop.tex_upload", trace_ms() - trU0);
		gameTexAll = false;
		/* (tests, GBADS_DRAW_SHOTS_ONLY: only the frames a screenshot or a
		 * touch needs are drawn) */
		if (!ui_script_quiet()) {
			ui_sync_view(cfg->vsync || pacedHz > 0 ? screens[game_screen()].view : -1); /* Match Display Rate; vsync: testing (docs/ANDROID.md) */
			{
				/* the other screen's redraw waits a frame if this one is past 70% of its time */
				static double budget = -1;
				if (budget < 0) budget = getenv("GBADS_DRAW_BUDGET") ? atof(getenv("GBADS_DRAW_BUDGET")) : frameSec * 1000.0 * 0.7;
				ui_present_budget(ff ? -1 : screens[game_screen()].view, workT0, budget);
			}
			double trD0 = trace_ms();
			if (nScreens > 1 && !menuOpen && !ui_slide_kind(0) && !ui_slide_kind(1) &&
			    screens[0].view != screens[1].view) ui_still_view(screens[1 - game_screen()].view);
#ifdef __3DS__
			if (!menuOpen && !ui_slide_kind(0) && !ui_slide_kind(1)) ui_menu_pictures_drop(); /* (the game has their memory while it's played: HW-18) */
#endif
			ui_clear();
			draw_game();
			if (shotPending) {
				shotPending = false;
				take_screenshot();
			}
			draw_ww_ui(); /* (under the RetroAchievements banner) */
			ra_draw(nScreens > 1 ? 1 - game_screen() : 0); /* after the screenshot: not in it */
			if (barOpen && !cfg->barPinned && barGesture == G_NONE && SDL_GetTicks() - barSince > 5000) bar_close();
			draw_rewind();
			draw_bar();
			draw_toggle_btn();
			if (ui_slide_kind(ui_touch_screen()) == UI_SLIDE_DOWN) draw_menu_slid(); /* (the menu going) */
			/* (the keeper: the game and its sound go on if this is held up; not
			 * for tests, whose frames are counted exactly) */
			const bool keep = cfg->keepSound && audio && !ff && !rewinding && !noPace && !ui_scripted();
			if (keep) keeper_arm(keys, audio, want.freq, hl.targetQueued * 3, aheadInFlight ? 1 : 0, modBtn, modIsGame, ffMod, comboHold);
			double trD1 = trace_ms();
			TRACE_ADD("loop.draw_calls", trD1 - trD0); /* drawing the pictures (before the buffers are shown) */
			ui_present();
			TRACE_ADD("loop.present_call", trace_ms() - trD1); /* ui_present: the screens' buffer swaps */
			if (keep) {
				int kept = keeper_disarm();
				if (kept) {
					/* those frames are the game's time since: the next one is
					 * due a frame after the last of them */
					next += kept * (pacedHz > 0 ? frameSec / 1.005 : frameSec);
					sec.frame += (unsigned) kept;
					loopCur.kept = kept;
					keptTotal += kept;
				}
			}
		}
		Uint64 drawT1 = SDL_GetPerformanceCounter();
		drawTicks += drawT1 - drawT0;
		screenTicks += drawT0 - emuT1;
		bench_frame(sec.frame, benchEmuMs, (drawT1 - drawT0) * 1000.0 / SDL_GetPerformanceFrequency(),
		            (drawT0 - emuT1) * 1000.0 / SDL_GetPerformanceFrequency(), sec.mc && mapcap_busy(sec.mc),
		            (emuT0 - workT0) * 1000.0 / SDL_GetPerformanceFrequency(), (drawT1 - workT0) * 1000.0 / SDL_GetPerformanceFrequency());
		{
			const double toMs = 1000.0 / (double) SDL_GetPerformanceFrequency();
			bench_pre_note(sec.frame, (double) (emuT0 - workT0) * toMs, (double) (preM1 - workT0) * toMs, (double) (preM2 - preM1) * toMs,
			               (double) (preM3 - preM2) * toMs, (double) (emuT0 - preM3) * toMs);
		}
		bench_check(&emu, sec.frame);
		if (cfg->captureThrottle > 0 && !ff) {
			double over = (double) (drawT1 - loopT0) / SDL_GetPerformanceFrequency() / frameSec;
			sec.lateness += (SDL_max(over, 1.0) - sec.lateness) / 32;
		}
		{
			const double msPer = 1000.0 / (double) SDL_GetPerformanceFrequency();
			int vTop = screens[0].view, vBot = nScreens > 1 ? screens[1].view : vTop;
			loopCur.emu0 = emuT0, loopCur.emu1 = emuT1, loopCur.draw0 = drawT0, loopCur.draw1 = drawT1;
			loopCur.audio = (double) audT * msPer;
			loopCur.presentTop = ui_last_present_ms(vTop);
			loopCur.presentBottom = vBot != vTop ? ui_last_present_ms(vBot) : 0;
			loopCur.valid = !ff && !rewinding; /* (fast-forward and rewind run their own way) */
		}
		{
			double msPer = 1000.0 / (double) SDL_GetPerformanceFrequency();
			double total = (double) (drawT1 - workT0) * msPer;
			if (traceOn && !ff && !rewinding) {
				int tvTop = screens[0].view, tvBot = nScreens > 1 ? screens[1].view : tvTop;
				TRACE_ADD("loop.work", total); /* all of a frame's work, not the sleep */
				TRACE_ADD("loop.input", (double) (emuT0 - workT0) * msPer);
				TRACE_ADD("loop.emu", (double) (emuT1 - emuT0 - raT) * msPer);
				TRACE_ADD("loop.emu_sound", (double) audT * msPer); /* (of the emulation: the sound hand-off) */
				TRACE_ADD("loop.map_etc", (double) (drawT0 - emuT1) * msPer);
				TRACE_ADD("loop.draw", (double) (drawT1 - drawT0) * msPer);
				TRACE_ADD("loop.present_top", ui_last_present_ms(tvTop));
				if (tvBot != tvTop) TRACE_ADD("loop.present_bottom", ui_last_present_ms(tvBot));
			}
			/* matched, each frame includes the wait for the display's refresh:
			 * only one that missed its refresh (about two frames long) is slow */
			if (!ff && !rewinding && pacedHz > 0 && total > frameSec * 1000.0 * 1.4) ++pacedMisses;
			if (!ff && total > frameSec * 1000.0 * (pacedHz > 0 ? 1.4 : 1.0)) {
				SlowFrame f = { total, (double) (emuT0 - workT0) * msPer, (double) (emuT1 - emuT0 - raT) * msPer, (double) raT * msPer,
					            (double) (drawT0 - emuT1) * msPer, (double) (drawT1 - drawT0) * msPer, 0, 0, 0,
					            (unsigned long long) sec.frame };
				/* by screen (top first, as they're stacked), not by view */
				int sTop = 0, sBot = nScreens > 1 ? 1 : 0;
				int vTop = screens[sTop].view, vBot = screens[sBot].view;
				f.top = ui_last_present_ms(vTop);
				f.bottom = vBot != vTop ? ui_last_present_ms(vBot) : 0;
				int red = ui_last_redraws();
				f.redraws = ((red >> vTop) & 1) | (vBot != vTop ? ((red >> vBot) & 1) << 1 : 0);
				f.preempted = thread_preemptions() - preempt0;
				f.cpu = current_cpu();
				f.mhz = cpu_mhz(f.cpu);
				double cpuNow = thread_cpu_ms();
				f.cpuMs = cpuNow - cpuMs0;
				f.waitEmu = SDL_max(0.0, (double) (emuT1 - emuT0) * msPer - (emuCpu1 - emuCpu0));
				f.waitDraw = SDL_max(0.0, (double) (drawT1 - drawT0) * msPer - (cpuNow - drawCpu0));
				f.audio = (double) audT * msPer;
				slow_frame_note(f);
			}
			static Uint64 lastReport;
			if (drawT1 - lastReport > SDL_GetPerformanceFrequency()) {
				slow_frame_report(debug);
				lastReport = drawT1;
			}
		}
#ifdef __ANDROID__
		if (sec.frame == 1) fprintf(stderr, "startup: first frame shown\n");
#endif
		if (sec.frame == 1) ui_pointer_fence(); /* (and taps made since, before the game was on the screen) */
		if (sec.frame == 1 || sec.frame == 60 || sec.frame == 300 || sec.frame == 1800)
			trace("game: frame %llu shown, %.0f ms after loading began", (unsigned long long) sec.frame, trace_ms() - traceGameT0);

		/* ---- pacing: real-time clock nudged by audio queue depth */
		double now = SDL_GetPerformanceCounter() / freq;
		fpsFrames += runs; /* emulated frames */
		if (now - fpsT0 >= 1.0) {
			fps = fpsFrames / (now - fpsT0);
			speedPct = fps / GBA_FPS * 100.0;
			if (debug) fprintf(stderr, "speed %.1f fps (%.0f%%)\n", fps, speedPct);
			TRACE_ADD("loop.fps", fps);
			fpsFrames = 0;
			fpsT0 = now;
			if (pacedHz > 0) {
				pacedMissSecs = pacedMisses >= 3 ? pacedMissSecs + 1 : 0;
				if (pacedMisses >= 3) fprintf(stderr, "frame %llu: %d frame(s) missed the display's refresh in the last second\n", (unsigned long long) sec.frame, pacedMisses);
				pacedMisses = 0;
				if (pacedMissSecs >= 3) {
					pacedFallback = true;
					pacing_update(); /* (logs the "frame pacing:" line again) */
					next = now;
				}
			}
		}
		/* fast-forward is paced too: ff_speed frames per real frame. Matched to
		 * the display, presenting in step with it sets the pace; the clock runs
		 * a little faster, as a limit for when the display doesn't make us wait. */
		next += pacedHz > 0 ? frameSec / 1.005 : frameSec;
		if (audio) {
			int queued = (int) (SDL_GetQueuedAudioSize(audio) / 4);
			if (queued > hl.targetQueued * 3 / 2) next += frameSec * 0.015;
			else if (queued < hl.targetQueued / 2) next -= frameSec * 0.015;
		}
		if (next < now - 4 * frameSec) next = now;
		if (noPace) next = now; /* benchmarking: run as fast as possible */
#ifdef __ANDROID__
		android_perf_report((int64_t) ((SDL_GetPerformanceCounter() - workT0) * 1e9 / freq));
#endif
		double wait = next - now;
		loopCur.sleep0 = SDL_GetPerformanceCounter();
		loopCur.sleepWant = wait > 0 ? wait : 0;
#ifdef __wasi__
		/* the web build: back to the page every frame, for the wait or not */
		web_sleep(wait > 0 ? (unsigned) (wait * 1000) : 0);
		logo_step(); /* (a logo a frame: the game's own, started without the game list) */
#else
		/* the core's spare-time work, while a millisecond is left (it's for between frames: not while the frame
		 * buffer's worker runs one on the same core, whose recompiler it would write to from this thread) */
		if (!ff && !rewinding && !aheadInFlight) {
			while (wait > 0.001 && emu_idle_step(&emu)) wait = next - SDL_GetPerformanceCounter() / freq;
		}
		if (wait > 0) {
			struct timespec ts = { 0, (long) (wait * 1e9) };
			nanosleep(&ts, NULL);
		}
#endif
		loopCur.end = SDL_GetPerformanceCounter();
	}

	double tX = trace_ms();
	trace_phase("game-exit");
	trace("game exit: leaving after %llu frames", (unsigned long long) sec.frame);
	keeper_stop();
	tX = trace_since("game exit: sound keeper stopped", tX);
	ahead_stop(); /* before anything else touches the core */
	tX = trace_since("game exit: frame buffer worker stopped", tX);
	record_stop();
	tX = trace_since("game exit: recording closed", tX);
	ui_on_background(NULL);
	ui_on_foreground(NULL);
	ui_sync_view(-1);
	ui_shader_setting(); /* (the game list: Display > Shader again, not a Game Boy game's own pattern) */
	fprintf(stderr, "leaving game after %llu frames\n", (unsigned long long) sec.frame);
	if (bugPend.pending) {
		/* (a report waiting for its note: saved with what's typed) */
		char out[200];
		bug_finish(noteOpen ? noteText : "", out, sizeof(out));
		noteOpen = false;
	}
	tX = trace_since("game exit: pending bug report", tX);
	auto_save();
	tX = trace_since("game exit: resume state saved (auto_save)", tX);
	ra_game_end();
	tX = trace_since("game exit: achievements ended", tX);
	if (audio) SDL_CloseAudioDevice(audio);
	if (audioConv) SDL_FreeAudioStream(audioConv);
	tX = trace_since("game exit: audio closed", tX);
	ww_free();
	second_close(); /* (second.c: the capture, the copies, the pictures; before emu_close) */
	hud_logo_surface_drop();
	hud_layers_close();
	hud.hooks.layers = NULL;
#ifdef __3DS__
	host_checks_report();
#endif
	profile_live_end();
	tX = trace_since("game exit: map capture thread stopped", tX);
	emu_rewind_deinit();
#ifdef __wasi__
	webPlaying = false;
#endif
	ui_rumble(0);
	if (gbRumPulses) fprintf(stderr, "rumble: %ld pulses sent this run (GEN-36)\n", gbRumPulses);
	gbRumPulses = 0, gbRumWait = 0;
	tX = trace_since("game exit: live view copies closed", tX);
	emu_close(&emu); /* flushes the battery save */
	tX = trace_since("game exit: game closed (battery save flushed)", tX);
	profile_set_rom(NULL, 0); /* (the game list's profiles are every ROM's, not this one's) */
	for (int i = 0; i < nViews; ++i) {
		SDL_DestroyTexture(gameTex[i]);
		SDL_DestroyTexture(mapTex[i]);
		if (gbMapTex[i]) SDL_DestroyTexture(gbMapTex[i]);
		gbMapTex[i] = NULL;
		if (hudTex[i] && (i == 0 || hudTex[i] != hudTex[0])) SDL_DestroyTexture(hudTex[i]);
		gameTex[i] = mapTex[i] = hudTex[i] = NULL;
	}
	ui_free_image(logoTex);
	ui_free_image(combatTex);
	ui_free_image(logoCanvasTex);
	ui_free_image(overlayTex[0]);
	ui_free_image(overlayTex[1]);
	overlayMode[0][0] = overlayMode[1][0] = 0;
	ui_free_image(bezelTex[0]);
	ui_free_image(bezelTex[1]);
	bezelKey[0][0] = bezelKey[1][0] = 0;
#ifdef __3DS__
	/* (the scaling pipeline's targets first made mid-game sat at the heap's peak, and let-go textures waited for the next
	 * frame: they held malloc's break up, and no 32 MiB game could start after Baldur's Gate's live map, 2026-11-25) */
	ui_textures_reset();
	host_textures_free_now();
#endif
	trace_since("game exit: pictures freed", tX);
	trace("game exit: done, %s", exitTo == GAME_QUIT_APP ? "closing the app" : "back to the game list");
	return exitTo;
}
