/* Android glue (android.c, Android builds only): the second screen, which
 * Android gives to a Presentation window in Java instead of to SDL, the log,
 * and the start-up defaults. */
#ifndef GBADS_ANDROID_H
#define GBADS_ANDROID_H
#ifdef __ANDROID__

#include "config.h"

#include <SDL.h>
#include <stdbool.h>

/* windowID on the finger events forwarded from the second screen */
#define GBADS_SECOND_WINDOW_ID 0x6BD50002u

/* stderr (where all of GBA DS's logging goes) to logcat (tag GBADS) and to
 * <GBADS_HOME>/gba-ds.log. Call first thing in main. */
void android_init_log(void);
/* The folder Java gave us for config, states, logos (GBADS_HOME), or NULL. */
const char* android_home(void);
/* GBA DS's folder (issue #34): "GBA DS" on the internal storage, or the one
 * the player chose (Settings > Folders: data_dir in data-folder.cfg in the
 * app's own storage, GBADS_APP_FILES, which updates keep), moved there
 * first if that's new; GBADS_HOME is set to it. Before android_init_log. */
void android_data_setup(void);
/* data-folder.cfg (in the app's own storage), or false if there's none */
bool android_data_record(char* out, size_t size);
/* Android defaults: ROM folders, screenshots, cheats, no sway. */
void android_config_defaults(Config* cfg);
/* Opens Android's folder picker (the activity goes to the background while
 * it's up). False if it couldn't. The answer comes later: */
bool android_pick_folder(void);
/* 1: a folder was picked (its path in out), -1: cancelled, 0: no answer yet. */
int android_take_picked_folder(char* out, size_t size);

/* RetroAchievements: an HTTP request through Java (Http.java), from any
 * thread. post NULL: GET. outPath: download to that file (body unused).
 * Returns the HTTP status, or -1 if there was no answer; *body is
 * malloc'd and 0-terminated. */
int android_http(const char* url, const char* contentType, const char* post, const char* userAgent, const char* outPath,
                 char** body, size_t* len);
/* Updates: stops (true) a download to a file, or lets the next one run. */
void android_http_cancel(bool on);
/* Hands a downloaded APK to Android's package installer (from a worker
 * thread). False (and why in err) if it couldn't. The installer answers
 * later: */
bool android_install_apk(const char* path, char* err, size_t errSize);
/* 0 nothing new; 1 asking the player to confirm; 2 installed; -1 failed
 * (msg says why); -2 the player cancelled; -3 signed with another key (a
 * test build installed); -4 not enough storage; -5 an older build than
 * the one installed (a test APK built after the release). */
int android_take_install_result(char* msg, size_t size);
/* The sign-in dialog (username prefilled): false if it couldn't open. Its
 * answer comes later: 1 entered (user, password), -1 cancelled, 0 none yet. */
bool android_ra_dialog(const char* user);
int android_take_ra_credentials(char* user, size_t userSize, char* pass, size_t passSize);

/* Performance hint (Android 13+): on the game thread, once; then each
 * frame's work time (excluding the wait for the next frame). */
void android_perf_init(int64_t targetNs);
void android_perf_report(int64_t workNs);
/* the menus and the game list: a press there asks for full speed for a moment (issue #36) */
#define PERF_UI_TARGET_NS 8372000 /* (the game's: half a GBA frame) */
void android_perf_ui(bool on);
void android_perf_input(void); /* a button press or touch */
void android_perf_tick(void);  /* once per read of the buttons */
bool android_menus_up(void);   /* a menu or the game list is up (as android_perf_ui was told) */
/* HW-7: an AYN device, whose OLED Screen Protection starts over a picture that
 * has stayed still, even while the player is using the menus */
bool android_still_watch(void);
/* GammaOS's Dual-Stack Display for GBA DS: 1 on, 0 off, -1 not GammaOS */
int android_gammaos_dualstack(void);

/* Cores: the game thread alone on the fastest core (the highest-numbered of
 * equals, away from cpu0's interrupts), the map capture thread on the
 * others. android_set_pinning(false) (pin_cores = 0) turns it off; call it
 * before either thread pins itself. */
void android_set_pinning(bool on);
/* The calling thread to the game thread's priority (nice -10, or what the
 * system allows); returns the nice value, or 0 if refused. */
int android_raise_thread(void);
void android_pin_game_thread(void);
void android_pin_worker_thread(const char* what); /* what: for the log */

/* Pixels hidden by a hinge across the middle of the activity's window of
 * w x h (a Surface Duo spanned over both screens), 0 if none. */
int android_hinge_gap(int w, int h);
/* Settings > Rotation (issue #60), for a phone or a Surface Duo (one
 * display): 0 auto (follow the phone), 1 portrait, 2 landscape. Kept in the
 * app's own storage; set also turns the window to it. */
bool android_one_display(void);
/* Whether the app with that package name is installed (and visible to GBA DS: Android 11+ needs it in
 * the manifest's <queries>). Settings > System's RAOfflineProxy row (PR #115). */
bool android_package_installed(const char* package);
int android_rotation_get(void);
void android_rotation_set(int mode);
/* Size of the second display, if there is one. */
bool android_second_size(int* w, int* h);
/* A display's pixels per inch (view 0: the activity's, 1: the second), as
 * Android reports them; 0 if not known. */
float android_display_ppi(int view);
/* A display came or went and the activity is restarting the game (issue
 * #90): the quit saves where the player is, and the next start loads it,
 * whatever Save on quit / Auto-load say. _resume is true once per start. */
bool android_relayout_save(void);
bool android_relayout_resume(void);
/* Copies a finished frame (ABGR8888, i.e. R,G,B,A bytes) to the second
 * display's surface, if it has one right now. */
void android_second_present(SDL_Surface* frame);

/* GPU path: draw the second screen with the game activity's OpenGL ES
 * context. _gpu_init on the game thread with the context current (w x h: the
 * activity's screen size); then each redraw between _begin (false: no window
 * yet, or it failed) and _end, after which that surface stays current. */
bool android_second_gpu_init(int w, int h);
bool android_second_begin(void);
void android_second_end(void);
/* Back to SDL's own window surface (before drawing the game activity's
 * screen, and before Android pauses the app). */
void android_second_restore(void);
void android_second_log_timing(int frames);
/* Swap interval of the second display's surface (applied at the next
 * _begin): 1 shows every frame posted, in order; 0 only the latest at each
 * refresh, dropping any that came too late. */
void android_second_set_interval(int interval);

#endif
#endif
