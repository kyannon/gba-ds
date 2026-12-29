/* Shadow-instance map capture.
 *
 * A second, silent emulator core is loaded with a snapshot of the live game,
 * fed the button presses that open the in-game map, and run until the map
 * screen is up and stable. The map area is cropped out and handed back.
 * The live game is never paused or touched.
 */
#ifndef GBADS_MAPCAP_H
#define GBADS_MAPCAP_H

#include "emu.h"

typedef struct MapCapture MapCapture;

#ifdef __3DS__
/* (each frame is kept three times over, 150 KiB a time: sixteen were 7 MiB of a 41 MiB heap) */
#define MAP_MAX_FRAMES 4
#define MAP_ANIM_FRAMES 4
#else
#define MAP_MAX_FRAMES 24 /* pages at most (Tekken Advance's longest list has 21, TK-3); web/player/worker.js has it too */
#define MAP_ANIM_FRAMES 16 /* and of a marker's blinking */
#endif

typedef struct MapResult {
	bool ok;
	const char* why; /* failure reason when !ok */
	int w, h;
	int nFrames;                 /* >1 when the map has an animated marker */
	int frameStep;               /* emulated frames between animation frames */
	bool pages;                  /* the frames are pages, a few seconds each (MapProfile.pages), not a marker's blinking */
	uint32_t* pixels;            /* == frames[0] */
	uint32_t* frames[MAP_MAX_FRAMES];
	uint32_t serial;             /* increments with each successful capture */
} MapResult;

/* Returns NULL when no profile matches gameCode. */
/* tight: use the profile's bezel-free crop and prompt masks when it has one. */
MapCapture* mapcap_create(const char* romPath, const char* gameCode, bool tight);
void mapcap_destroy(MapCapture* mc);
/* The game's hidden copy lent to a profile's own worker, so that needs no copy of its own (the 3DS's heap has no room
 * for a third): NULL while a capture runs or it's lent already (asked again next frame), or in a build that doesn't
 * lend. No capture starts until mapcap_lend_end (any thread's), which wants every layer on again. The borrower stops
 * before mapcap_destroy (profile_live_stop). */
bool mapcap_lends(void);
Emu* mapcap_lend(void);
void mapcap_lend_end(void);
const char* mapcap_title(MapCapture* mc);

/* Synchronous capture (used by tools). Result valid until next call. */
MapResult mapcap_capture_sync(MapCapture* mc, Emu* live);

/* Asynchronous API for the frontend. request() snapshots the live core if
 * the worker is idle and returns true if a capture was started. poll() copies
 * the newest successful result into *out (caller-owned buffers are managed
 * internally) and returns true if it is newer than lastSerial. */
bool mapcap_request(MapCapture* mc, Emu* live);
/* ONPRESS views (GEN-14): the next capture takes the game's other view (a
 * profile's compose reads it); set before mapcap_request */
void mapcap_set_alt(int on);
int mapcap_alt_view(void);
bool mapcap_busy(MapCapture* mc);
/* MapProfile.mapBack's backdrop as the game drew it, and what its place is known by (NULL: none, or a capture is
 * running), and one from a saved state put back */
const uint32_t* mapcap_back(MapCapture* mc, uint32_t* sig);
void mapcap_back_set(MapCapture* mc, const void* px, uint32_t sig);
/* What every capture has taken so far (the one running included, up to now), in microseconds and shadow-core frames:
 * sums that wrap (the bench's columns take differences). The game thread's, which owns the capture. */
void mapcap_work_totals(uint32_t* us, uint32_t* frames);
/* Calls off the capture running, if any (the game moved on: a newer one's
 * wanted): it stops at once and publishes nothing; mapcap_busy is false
 * again as soon as it has. */
void mapcap_cancel(MapCapture* mc);
/* "Map Animations: Off": later captures record the profile's whole marker loop. */
void mapcap_set_still(MapCapture* mc, bool still);
const struct MapProfile* mapcap_profile(MapCapture* mc);
bool mapcap_poll(MapCapture* mc, uint32_t lastSerial, MapResult* out);
/* Consecutive failed captures since the last success (and the last reason). */
int mapcap_failures(MapCapture* mc, const char** why);

/* Cheap check on the live core: is this a moment where capturing makes sense?
 * (in gameplay, not in a menu). Profiles without a check return true. */
bool mapcap_live_ok(MapCapture* mc, Emu* live);
/* GEN-14, ONPRESS: the live game has another view right now (the profile's altHere; with two pause pages,
 * in play and not paused; else always) */
bool mapcap_alt_here(MapCapture* mc, Emu* live);
/* paused on one of a profile's two pause pages (MF-6, MZM-6) */
bool mapcap_paused_page(MapCapture* mc, Emu* live);
/* The game is back on its title / file menus (profiles without a check: never). */
bool mapcap_in_menu(MapCapture* mc, Emu* live);
/* the profile's `place` as the game has it now, -1 with none told */
int64_t mapcap_place(MapCapture* mc, Emu* live);
/* the game that was being played is over: no picture from its moments of play any more (a briefing's Status, MF-6) */
void mapcap_forget_play(MapCapture* mc);

/* Returns a value that changes when the player moves to a new map cell
 * (or 0 if the profile cannot tell). Used to trigger captures early. */
uint32_t mapcap_room_key(MapCapture* mc, Emu* live);

/* Size of the map image this profile produces. */
void mapcap_size(MapCapture* mc, int* w, int* h);

#ifdef __wasi__
/* The web player's capture worker: its whole run (main, GBADS_CAPTURE_SERVE). */
int mapcap_web_serve(const char* romPath, const char* code, bool tight);
#endif

#endif
