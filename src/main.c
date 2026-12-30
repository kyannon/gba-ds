/* GBA DS: a GBA emulator for dual-screen handhelds that keeps the game's own
 * map on the second screen.
 *
 *   library.c  game list (the ROM folder is scanned, what it learns about each ROM is cached,
 *              and the list is kept while no folder has changed)
 *   game.c     play session, pause menu, auto save/resume
 *   mapcap.c   map capture with a shadow emulator core; profiles.c per game
 *   ui.c       windows, screens, touch/buttons, drawing
 */
#include "android.h"
#include "config.h"
#include "esde.h"
#include "esinteg.h"
#include "bench.h"
#include "game.h"
#include "library.h"
#include "logo.h"
#include "paths.h"
#include "ui.h"
#include "ra.h"
#include "update.h"
#include "trace.h"
#include "clocks.h"
#include "i18n.h"
#ifdef __wasi__
#include "mapcap.h"
#include "climb.h"
#endif
#include "emu.h"
#include "profiles.h"

#include <dirent.h>
#include <libgen.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#ifdef __3DS__
#include "host.h"
#endif

/* true if the folder has a .png in it */
static bool dir_has_png(const char* path) {
	DIR* d = opendir(path);
	if (!d) return false;
	bool found = false;
	struct dirent* e;
	while (!found && (e = readdir(d))) {
		size_t n = strlen(e->d_name);
		found = n > 4 && !strcasecmp(e->d_name + n - 4, ".png");
	}
	closedir(d);
	return found;
}

static void on_signal(int sig) {
	(void) sig;
	uiQuit = 1;
}

#if defined(__linux__) && !defined(__ANDROID__) && defined(__GLIBC__)
#include <execinfo.h>
/* A crash: where it was, into the log (for reports from systems we can't
 * run ourselves); then the default action. */
static void on_crash(int sig) {
	char msg[64];
	int n = snprintf(msg, sizeof(msg), "crashed: signal %d; backtrace:\n", sig);
	if (write(2, msg, n) < 0) { /* (nothing to do) */ }
	void* frames[48];
	int k = backtrace(frames, 48);
	backtrace_symbols_fd(frames, k, 2);
	signal(sig, SIG_DFL);
	raise(sig);
}
#endif

int main(int argc, char** argv) {
	trace_init(); /* the clock for every "[+ms]" line (trace.h) */
#ifdef __wasi__
	/* the web player's capture worker: GBADS_CAPTURE_SERVE=CODE, the ROM last,
	 * GBADS_CAPTURE_TIGHT=1 for the tight crop (mapcap.c) */
	if (getenv("GBADS_CAPTURE_SERVE") && argc > 1) {
		const char* t = getenv("GBADS_CAPTURE_TIGHT");
		return mapcap_web_serve(argv[argc - 1], getenv("GBADS_CAPTURE_SERVE"), t && *t == '1');
	}
	/* the web player's climb worker: GBADS_CLIMB_SERVE=CODE, the ROM last (climb.c) */
	if (getenv("GBADS_CLIMB_SERVE") && argc > 1) return climb_web_serve(argv[argc - 1], getenv("GBADS_CLIMB_SERVE"));
#endif
	for (int i = 1; i < argc; ++i) {
		if (!strcmp(argv[i], "--version")) {
			printf("GBA DS %s\n", GBADS_VERSION);
			return 0;
		}
		/* --supported ROM: exit 0 if GBA DS has second-screen support for the
		 * game (a profile for its code), 1 if not, 2 if it can't be read
		 * (BananaOS's banana-play.sh: other games go to RetroArch) */
		if (!strcmp(argv[i], "--supported") && i + 1 < argc) {
			char code[5];
			if (!emu_rom_file_code(argv[i + 1], code)) return 2;
			bool yes = profile_find(code) != NULL;
			printf("%s: %s\n", code, yes ? "supported" : "not supported");
			return yes ? 0 : 1;
		}
	}
#ifdef __ANDROID__
	/* GBA DS's folder where the player chose it (Settings > Folders), its
	 * files moved there first if it's new: before the log, which goes in it */
	android_data_setup();
	android_init_log();
#endif
	fprintf(stderr, "GBA DS %s\n", GBADS_VERSION);
	trace_thread("gbads-game"); /* (SDL's main thread: the game loop) */
	trace("main: native code started (the process is %.0f ms old)", trace_ms());
	trace_start();
	double tMain = trace_ms();
	Config cfg;
	config_defaults(&cfg);
#ifdef __ANDROID__
	android_config_defaults(&cfg);
#endif

	char exeDir[1024] = ".";
	char exe[1024];
	ssize_t n = readlink("/proc/self/exe", exe, sizeof(exe) - 1);
	if (n > 0) {
		exe[n] = 0;
		snprintf(exeDir, sizeof(exeDir), "%s", dirname(exe));
	}
	/* GBADS_HOME: the app's folder when the executable runs from a copy
	 * elsewhere (launch.sh, where the card won't run programs) */
	const char* homeOverride = getenv("GBADS_HOME");
	if (homeOverride && homeOverride[0]) snprintf(exeDir, sizeof(exeDir), "%s", homeOverride);
#ifdef __ANDROID__
	/* the executable is Android's app_process: use the app's own folder */
	if (android_home()) snprintf(exeDir, sizeof(exeDir), "%s", android_home());
#endif

#if !defined(__wasi__) && !defined(__3DS__) /* (the 3DS keeps the run before's always: log-prev.txt) */
	crash_log_keep(exeDir);
#endif
	fprintf(stderr, RUN_STARTED "\n");

	/* defaults < gba-ds.cfg < states/prefs.cfg (choices made in the menu),
	 * library.cfg and hotkeys.cfg (the game list's Settings) < command line */
	char path[1100];
	const char* configOverride = getenv("GBADS_CONFIG"); /* (the web player and State Saver: this one file, no data-folder.cfg) */
	if (configOverride) {
		config_load_file(&cfg, configOverride);
	} else {
		snprintf(path, sizeof(path), "%s/gba-ds.cfg", exeDir);
		config_load_file(&cfg, path);
		/* (GEN-5) the app's own file, kept by updates, has the second screen's scale as it came before v2.0: the default
		 * then, not a choice. One made in the menus is in prefs.cfg or the game's own file, below. */
#ifdef __3DS__
		if (!strcmp(cfg.mapScaleSet, "fit")) strcpy(cfg.mapScaleSet, "same");
#else
		if (!strcmp(cfg.mapScaleSet, "integer")) strcpy(cfg.mapScaleSet, "same");
#endif
		if (getenv("HOME")) {
			snprintf(path, sizeof(path), "%s/.config/gba-ds/gba-ds.cfg", getenv("HOME"));
			config_load_file(&cfg, path);
		}
#if !defined(__ANDROID__) && !defined(__wasi__)
		/* data-folder.cfg: data_dir, where GBA DS keeps its own files (in a
		 * file of its own, which neither the zip nor an update has) */
		snprintf(path, sizeof(path), "%s/data-folder.cfg", exeDir);
		config_load_file(&cfg, path);
#endif
	}
	if (!config_parse_args(&cfg, argc, argv)) {
		config_usage(argv[0]);
		return 1;
	}
	/* GBA DS's data folder (states/, cheats/, overlays/, logos/...): the
	 * app's folder, or data_dir, moved there when that changes (paths.c) */
	char dataDir[480];
	snprintf(dataDir, sizeof(dataDir), "%s", exeDir);
#if !defined(__ANDROID__) && !defined(__wasi__)
	snprintf(path, sizeof(path), "%s/data-folder.cfg", exeDir);
	data_dir_setup(exeDir, configOverride ? NULL : path, cfg.dataDir, false, dataDir, sizeof(dataDir));
#endif
	if (strcmp(dataDir, exeDir) || data_dir_note()[0])
		fprintf(stderr, "data folder: %s%s%s\n", dataDir, data_dir_note()[0] ? " - " : "", data_dir_note());
	if (!cfg.assetDir[0]) snprintf(cfg.assetDir, sizeof(cfg.assetDir), "%s", dataDir);
	if (!cfg.patchDir[0]) snprintf(cfg.patchDir, sizeof(cfg.patchDir), "%s/patches", cfg.assetDir); /* GEN-9 */
	if (!cfg.stateDir[0]) snprintf(cfg.stateDir, sizeof(cfg.stateDir), "%s/states", dataDir);
	/* a first install: no states folder yet, or an empty one (every run of GBA DS leaves its caches and
	 * settings there); the language question is asked, once (issue #92) */
	bool firstInstall = true;
	{
		DIR* d = opendir(cfg.stateDir);
		struct dirent* e;
		while (d && firstInstall && (e = readdir(d)) != NULL) firstInstall = e->d_name[0] == '.';
		if (d) closedir(d);
	}
	mkdirs(cfg.stateDir);
	configBase = cfg; /* (Settings' "Default" layer in a game) */
	snprintf(path, sizeof(path), "%s/prefs.cfg", cfg.stateDir);
	/* (map_interval and show_fps were left to gba-ds.cfg until v1.5.4; the game list's Settings can change them now) */
	config_load_file(&cfg, path);
	/* the game list's Settings (Android: the ROM folder) */
	snprintf(path, sizeof(path), "%s/library.cfg", cfg.stateDir);
	config_load_file(&cfg, path);
	/* Settings > Hotkeys */
	snprintf(path, sizeof(path), "%s/hotkeys.cfg", cfg.stateDir);
	config_load_file(&cfg, path);
	if (firstInstall && library_folders_picked_only()) {
		/* GEN-39: no folder is read until one is picked. Kept as an empty rom_dir, so the next start doesn't
		 * fall back on the usual folder either (an older install, with no such line, still does) */
		cfg.romDir[0] = 0;
		const char* kv[1][2] = { { "rom_dir", "" } };
		snprintf(path, sizeof(path), "%s/library.cfg", cfg.stateDir);
		config_kv_update(path, "# written by the game list", 1, kv);
	}
	config_parse_args(&cfg, argc, argv);
	/* the GBA folder chosen in the app, over gba-ds.cfg's and the one launch.sh found (GEN-39) */
	snprintf(cfg.romDefault, sizeof(cfg.romDefault), "%s", cfg.romDir);
	if (cfg.gbaDir[0]) snprintf(cfg.romDir, sizeof(cfg.romDir), "%s", cfg.gbaDir);
	/* Settings > Layout > Screens used: One screen (issue #159): one screen whatever
	 * else asks for two, launch.sh's --layout=dual on BananaOS included (the
	 * player's choice in the app, over a launcher's guess) */
	if (cfg.oneScreen && strcmp(cfg.layout, "single")) {
		fprintf(stderr, "screens: one screen (Settings > Layout > Screens used), not layout %s\n", cfg.layout);
		strcpy(cfg.layout, "single");
	}
	if (firstInstall && library_language_ask_built()) {
		/* kept as pending in prefs.cfg, so a first run that never reaches the game list or the pause menu asks next time */
		cfg.languageAsked = false;
		snprintf(path, sizeof(path), "%s/prefs.cfg", cfg.stateDir);
		const char* kv[1][2] = { { "language_asked", "0" } };
		config_kv_update(path, "# written by gba-ds's menus; overrides gba-ds.cfg", 1, kv);
		fprintf(stderr, "first install: the language will be asked\n");
	} else if (!cfg.languageAsked && !library_language_ask_built()) {
		cfg.languageAsked = true; /* (pending from a build that asks, now run by one that doesn't) */
	}
	library_bios_apply(&cfg);
	tMain = trace_since("main: settings loaded", tMain);
	emu_solar_level = cfg.solarLevel; /* (the sun sensor's reading, Boktai) */
	if (cfg.overlayMode == OVM_LEGACY) {
		/* overlays = top / both... from before v1.5 (the player's PNGs, which
		 * had no bezel to fall back on): Custom if overlays/ has any, else
		 * the generated bezel */
		snprintf(path, sizeof(path), "%s/overlays", cfg.assetDir);
		cfg.overlayMode = dir_has_png(path) ? OVM_CUSTOM : OVM_GENERATED;
	}

#ifndef __ANDROID__
	/* keep EmulationStation's entry for GBA DS current, if it's switched on */
	es_integration_refresh(&cfg);
	banana_integration_refresh();
#else
	/* and ES-DE's, on Android (ES-DE's RetroArch SAF mode may have changed) */
	esde_integration_refresh();
#endif
	tMain = trace_since("main: frontend integration checked", tMain);

#if defined(__linux__) && !defined(__ANDROID__) && defined(__GLIBC__)
	void* warm[1];
	backtrace(warm, 1); /* (the first call loads libgcc and may allocate: not inside a crash) */
	signal(SIGSEGV, on_crash);
	signal(SIGBUS, on_crash);
	signal(SIGILL, on_crash);
	signal(SIGFPE, on_crash);
	signal(SIGABRT, on_crash);
#endif
	/* the Performance setting (clocks.c; the game list's Settings) */
	if (cfg.perfMax || clocks_available()) clocks_set(cfg.perfMax);
	signal(SIGTERM, on_signal);
	signal(SIGINT, on_signal);
	signal(SIGHUP, on_signal);

	/* the interface's language (Settings > System > Language): before anything is drawn */
	i18n_init(cfg.language);

#ifdef __3DS__
	host_set_cores(cfg.sideCore, cfg.captureCore, cfg.aheadCore, cfg.videoCore, cfg.core1Limit, cfg.coreProbe);
	host_set_lines_first(cfg.linesFirst);
	host_set_capture_priority(cfg.capturePriority);
#endif
	tMain = trace_since("main: language set up", tMain);
	if (!ui_init(&cfg, true)) return 1;
	tMain = trace_since("main: screens made (ui_init)", tMain);
	ui_language_changed(); /* (the fonts the language's script needs) */
	ui_accent(cfg.accent);
	ui_theme(cfg.lightTheme);
	ui_brightness(cfg.brightTop, config_bright_bottom(&cfg));
	tMain = trace_since("main: language fonts, colours and brightness", tMain);
	ra_init(&cfg); /* signs in to RetroAchievements in the background */
	update_init(&cfg, exeDir, argc, argv);
	tMain = trace_since("main: RetroAchievements and update check started", tMain);
#ifdef __ANDROID__
	fprintf(stderr, "startup: screens ready\n"); /* logcat's timestamps time the start-up steps */
#endif
	if (cfg.inputScript[0]) ui_load_script(cfg.inputScript);

	trace("main: ready (everything up to here took %.0f ms of the process's life)", trace_ms());
	if (cfg.bench[0]) {
		bench_run(&cfg);
	} else if (cfg.rom[0]) {
		trace_phase("game-prepare");
		ui_game_prepare(&cfg, cfg.rom);
		while (game_run(&cfg, cfg.rom, false) == GAME_RELOAD && !uiQuit) fprintf(stderr, "restarting %s\n", cfg.rom);
	} else {
		char rom[1024];
		while (!uiQuit && (trace_phase("library"), library_run(&cfg, rom, sizeof(rom)))) {
			fprintf(stderr, "starting %s\n", rom);
			trace("main: starting %s", rom);
			trace_phase("game-prepare");
			double tPrep = trace_ms();
			ui_game_prepare(&cfg, rom);
			trace_since("main: game prepared (first-time checksum and logo, if any)", tPrep);
			enum GameExit x;
			while ((x = game_run(&cfg, rom, true)) == GAME_RELOAD && !uiQuit) fprintf(stderr, "restarting %s\n", rom);
			if (x == GAME_QUIT_APP) break;
			trace("main: back to the game list");
		}
	}
	trace_phase("exit");
	trace("main: shutting down (quit flag %d)", (int) uiQuit);
	tMain = trace_ms();
	logo_shutdown();
	tMain = trace_since("exit: logo workers stopped", tMain);
	ra_shutdown();
	tMain = trace_since("exit: RetroAchievements stopped", tMain);
	fprintf(stderr, RUN_CLOSED "\n"); /* (before the screens go: Android may end the process there) */
	ui_shutdown();
	tMain = trace_since("exit: screens and SDL shut down", tMain);
	if (cfg.perfMax) clocks_set(false); /* (the governors as they were) */
	trace("main: returning to the system (%.0f ms into the process)", trace_ms());
	return update_restart_if_installed(); /* an update was installed: start it */
}
