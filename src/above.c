#include "above.h"
#include "emu.h"
#if defined(__ANDROID__) && !defined(GBADS_LIBRETRO)
#include "android.h"
#endif

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* The game draws a view into the page that isn't on the screen, then turns to it (DISPCNT's page bit) and starts the
 * next. The copy is taken from the game's state before the frame a page is turned in, and runs as the game does up to
 * that same turn; there, and not before, its horizon is lowered, so the view it draws next is the one the game draws
 * next, seen from the same place. When it turns the page again its top rows are the ones above the game's. */

enum { SLOTS = 4, VIEW = 128, MAX_FRAMES = 40 };

typedef struct {
	uint8_t px[GBA_W * VIEW]; /* colour numbers: they take the game's own colours when they're shown */
	bool ok;
} View;

static struct {
	Emu e;
	const MapProfile* p;
	bool open, sync;
	void* st[SLOTS];
	bool slotBusy; /* slot `jobSlot` isn't loaded yet */
	int slot, slot0, jobSlot; /* the states from before this frame and the one before it */
	bool saved, saved0;
	uint32_t keys, keys0, jobKeys, jobKeys0;
	int page;       /* the game's page at the last frame; -1: not known */
	bool wasMenu, jobPaused; /* a menu was up at the last frame; the view asked for is the first after one */
	bool pending;   /* the view asked for at the last turn is the one shown at the next */
	unsigned epoch, jobEpoch;
	View work, shown;
	bool fresh;     /* `shown` is of the view on the screen now, not one before it */
	bool late;      /* the copy hadn't finished when the page turned */
	uint32_t out[GBA_W * GBA_H];
	bool entering;  /* a level has begun and its first view isn't up yet: the page still has what was there before */
	int layout;     /* how the picture is laid out: the view, or the player's own map in the middle (-1: not known) */
	int toGo;       /* a page turn until the page has what the game says is up */
	int menuFrames; /* ... that a menu's sprites are still taken to be up */
	int waited;     /* ... and the frames so far */
	unsigned views, lates, skips;
	int turns;      /* (the copy's own page turns in this job) */
	bool lowered, done, plain;
	pthread_t thread;
	pthread_mutex_t lock;
	pthread_cond_t cond;
	bool started, req, busy, quit;
} A = { .lock = PTHREAD_MUTEX_INITIALIZER, .cond = PTHREAD_COND_INITIALIZER, .page = -1 };

static bool in_rom(uint32_t a) { return a >= 0x08000000; }

/* the profile's changes, made (or, in the ROM, taken back: its memory isn't in the states) */
static void lower(bool on) {
	for (const AbovePatch* q = A.p->above.patch; q->addr; ++q) {
		if (!on && !in_rom(q->addr)) continue;
		if (on && !in_rom(q->addr) && emu_read32(&A.e, q->addr) != q->orig) continue;
		emu_write32(&A.e, q->addr, on ? q->word : q->orig);
	}
}

/* a view of a level that is being drawn: not a menu over it (the game stands still) nor the player's own map */
static bool in_view(Emu* game) {
	return memprobes_match(A.p->above.on, 1, game) && !memprobes_match(A.p->above.map, 1, game);
}
static bool drawing(Emu* game) {
	return in_view(game) && !memprobes_match(A.p->above.menu, 1, game);
}

static void turned(bool page) {
	/* (`ready`: the frame it starts from can begin with the turn of a view before: right by a wall, one is drawn every frame) */
	if (page && (A.lowered || !A.p->above.ready)) ++A.turns;
	if (page != !A.p->above.ready) return;
	if (!A.lowered) {
		A.lowered = true, lower(true);
	} else if (!A.done) {
		/* (the view is finished: with a menu or the map in it, opened as it was begun, it's no use: the game stands still, and
		 * the rows from the view before are the same) */
		A.done = true;
		A.plain = drawing(&A.e);
	}
}

static bool draw_view(void) {
	lower(false);
	bool ok = emu_state_load(&A.e, A.st[A.jobSlot]);
	pthread_mutex_lock(&A.lock);
	A.slotBusy = false;
	pthread_cond_broadcast(&A.cond);
	pthread_mutex_unlock(&A.lock);
	if (!ok) return false;
	A.turns = 0, A.lowered = A.done = A.plain = false;
	if (A.jobPaused) A.turns = 1, A.lowered = true, lower(true); /* (no view was under way) */
	emu_page_hook(&A.e, A.p->above.ready, turned);
	for (int f = 0; f < MAX_FRAMES && A.turns < 2 && !A.quit; ++f) emu_frame_blind(&A.e, (f ? A.jobKeys : A.jobKeys0) & 0x3FF);
	emu_page_hook(&A.e, 0, NULL);
	if (A.turns < 2 || !A.plain) return false;
	const uint8_t* v = (const uint8_t*) emu_vram(&A.e) + (emu_io16(&A.e, 0) & 0x10 ? 0xA000 : 0);
	memcpy(A.work.px, v, sizeof(A.work.px));
	return true;
}

static void* worker(void* arg) {
	(void) arg;
#if defined(__ANDROID__) && !defined(GBADS_LIBRETRO)
	android_pin_worker_thread("view copy");
#endif
	pthread_mutex_lock(&A.lock);
	for (;;) {
		while (!A.req && !A.quit) pthread_cond_wait(&A.cond, &A.lock);
		if (A.quit) break;
		A.req = false;
		pthread_mutex_unlock(&A.lock);
		bool ok = draw_view();
		pthread_mutex_lock(&A.lock);
		A.work.ok = ok;
		A.busy = false;
		pthread_cond_broadcast(&A.cond);
	}
	pthread_mutex_unlock(&A.lock);
	return NULL;
}

/* the copy's view, waited for at most `ms` (-1: until it's there) */
static bool finished(int ms) {
	pthread_mutex_lock(&A.lock);
	if (ms < 0) {
		while (A.busy) pthread_cond_wait(&A.cond, &A.lock);
	} else if (ms && A.busy) {
		struct timespec t;
		clock_gettime(CLOCK_REALTIME, &t);
		t.tv_nsec += ms * 1000000L;
		if (t.tv_nsec >= 1000000000L) t.tv_nsec -= 1000000000L, ++t.tv_sec;
		while (A.busy && pthread_cond_timedwait(&A.cond, &A.lock, &t) == 0) {}
	}
	bool done = !A.busy;
	pthread_mutex_unlock(&A.lock);
	return done;
}

static void take(void) {
	A.pending = A.late = false;
	if (A.jobEpoch != A.epoch || !A.work.ok) return;
	memcpy(&A.shown, &A.work, sizeof(A.shown));
	A.fresh = true;
	++A.views;
}

void above_close(void) {
	pthread_mutex_lock(&A.lock);
	A.quit = true;
	pthread_cond_broadcast(&A.cond);
	pthread_mutex_unlock(&A.lock);
	if (A.started) pthread_join(A.thread, NULL);
	A.started = A.quit = A.req = A.busy = A.slotBusy = false;
	if (A.open) {
		if (getenv("GBADS_DEBUG")) fprintf(stderr, "view copy: %u views drawn, %u late, %u not asked for (the copy was busy)\n", A.views, A.lates, A.skips);
		emu_close(&A.e);
	}
	for (int i = 0; i < SLOTS; ++i) free(A.st[i]), A.st[i] = NULL;
	A.open = false;
	A.views = A.lates = A.skips = 0;
	above_reset();
}

bool above_open(const char* rom, const MapProfile* p, Emu* game) {
	above_close();
	if (!p || !p->above.patch || !emu_open(&A.e, rom, NULL, false)) return false;
	A.p = p;
	bool ok = emu_page_hook(&A.e, 0, NULL);
	for (const AbovePatch* q = p->above.patch; q->addr && ok; ++q) ok = !in_rom(q->addr) || emu_read32(&A.e, q->addr) == q->orig;
	for (int i = 0; i < SLOTS && ok; ++i) ok = (A.st[i] = malloc(emu_state_size(game))) != NULL;
	if (!ok) {
		fprintf(stderr, "view copy: not for this ROM or here, the view is centred\n");
		emu_close(&A.e);
		for (int i = 0; i < SLOTS; ++i) free(A.st[i]), A.st[i] = NULL;
		return false;
	}
	A.sync = emu_sync_work();
#ifndef __wasi__ /* (no threads: each view drawn as it's asked for) */
	A.started = pthread_create(&A.thread, NULL, worker, NULL) == 0;
#endif
	A.open = true;
	return true;
}

void above_reset(void) {
	++A.epoch;
	A.page = -1, A.saved = A.saved0 = A.wasMenu = A.pending = A.late = A.fresh = false;
	A.shown.ok = false;
	A.layout = -1, A.menuFrames = 0;
	A.entering = false;
}

void above_begin(Emu* game, uint32_t keys) {
	A.saved0 = A.saved, A.slot0 = A.slot, A.keys0 = A.keys;
	A.saved = false;
	if (!A.open || !in_view(game)) return;
	pthread_mutex_lock(&A.lock);
	do A.slot = (A.slot + 1) % SLOTS;
	while (A.slotBusy && A.slot == A.jobSlot);
	pthread_mutex_unlock(&A.lock);
	A.saved = emu_state_save(game, A.st[A.slot]);
	A.keys = keys;
}

/* the copy's next view: from the state in `slot`, run with these keys in its first frame and after it */
static void ask(int slot, uint32_t first, uint32_t keys, bool paused) {
	A.jobSlot = slot, A.jobKeys0 = first, A.jobKeys = keys, A.jobEpoch = A.epoch, A.jobPaused = paused, A.pending = true;
	pthread_mutex_lock(&A.lock);
	A.slotBusy = A.busy = A.req = true;
	pthread_cond_broadcast(&A.cond);
	pthread_mutex_unlock(&A.lock);
	if (!A.started) {
		A.req = false;
		A.work.ok = draw_view();
		A.busy = false;
	}
}

void above_end(Emu* game) {
	if (!A.open) return;
	if (!memprobes_match(A.p->above.on, 1, game)) {
		if (A.page >= 0) above_reset();
		A.entering = true;
		return;
	}
	int page = emu_io16(game, 0) >> 4 & 1, was = A.page;
	A.page = page;
	if (A.late && finished(0)) take();
	const bool menu = memprobes_match(A.p->above.menu, 1, game), closed = A.wasMenu && !menu;
	A.wasMenu = menu;
	if (page == was || was < 0) {
		/* (`ready`: no page is turned while a menu is up, and the first view after it is begun without a turn to
		 * ask for it at; the one asked for as the menu opened never came) */
		if (closed && A.p->above.ready && A.saved && finished(A.sync ? -1 : 0)) ask(A.slot, A.keys, A.keys, true);
		return;
	}
	if (A.toGo > 0) --A.toGo;
	A.entering = false;
	A.fresh = false;
	if (A.late) A.pending = A.late = false; /* (two views behind: no use now) */
	if (A.pending) {
		if (finished(A.sync ? -1 : 10)) take();
		else A.late = true, ++A.lates;
	}
	const bool early = A.p->above.ready != 0; /* (the next view was started in the frame before) */
	if (!(early ? A.saved0 : A.saved) || !in_view(game)) return;
	if (!finished(0)) {
		++A.skips;
		return;
	}
	ask(early ? A.slot0 : A.slot, early ? A.keys0 : A.keys, A.keys, false);
}

/* the 256 colours of the game's picture, as its screen has them now */
static void colours(Emu* game, uint32_t* c) {
	const unsigned bld = emu_io16(game, 0x50), y = emu_io16(game, 0x54) & 0x1F, k = y > 16 ? 16 : y;
	const int eff = bld & 4 ? bld >> 6 & 3 : 0;
	for (int i = 0; i < 256; ++i) {
		uint32_t v = emu_read16(game, 0x05000000 + i * 2), o = 0xFF000000;
		for (int s = 0; s < 3; ++s) {
			uint32_t q = v >> (5 * s) & 31;
			if (eff == 2) q += (31 - q) * k / 16;
			else if (eff == 3) q -= q * k / 16;
			o |= (q << 3 | q >> 2) << (8 * s);
		}
		c[i] = o;
	}
}

const uint32_t* above_picture(Emu* game, const MapProfile* p) {
	const typeof(p->above)* a = &p->above;
	if (!memprobes_match(a->on, 1, game) || A.entering) return NULL;
	uint32_t col[256];
	colours(game, col);
	const uint8_t* bg = (const uint8_t*) emu_vram(game) + (emu_io16(game, 0) & 0x10 ? 0xA000 : 0);
	/* (the map is said to be up, or closed, before the page that has it, or the view, is turned to) */
	const int up = memprobes_match(a->map, 1, game);
	if (!A.open || A.layout < 0 || A.layout == up) A.layout = up, A.waited = 0;
	else if (!A.waited++) A.toGo = 1;
	else if (!A.toGo || A.waited > 24) A.layout = up, A.waited = 0;
	if (A.layout) A.shown.ok = false;
	bool menu = memprobes_match(a->menu, 1, game);
	/* (a menu of sprites stays up a few frames after the game says it's closed: until the next page turn, or it goes) */
	if (menu) A.menuFrames = 4;
	else if (a->sprites && A.menuFrames > 0) --A.menuFrames, menu = true;
	const bool map = A.layout;
	/* the player's own map, or no copy: the view in the middle */
	const int down = A.open && !map ? GBA_H - VIEW : (GBA_H - VIEW) / 2;
	const bool have = A.open && !map && A.shown.ok;
	/* the game writes its messages at the view's top: from the copy, they're at the screen's, so its rows go on past them */
	const int cut = have ? down + (A.fresh && !menu ? a->seam : 0) : down;
	for (int i = 0; i < GBA_W * GBA_H; ++i) A.out[i] = 0xFF000000;
	if (have)
		for (int i = 0; i < GBA_W * cut; ++i) A.out[i] = col[A.shown.px[i]];
	if (a->sprites && !menu) {
		/* (the gun is a sprite over it: the screen's own picture. The page can't be read here as the game draws its next view
		 * into it before it has turned to the other) */
		const uint32_t* fb = emu_fb(game);
		memcpy(A.out + GBA_W * cut, fb + GBA_W * (cut - down), sizeof(*fb) * (size_t) (GBA_W * (down + VIEW - cut)));
		return A.out;
	}
	/* (from the page itself: the game turns it in the middle of a frame, and half of the one before would show) */
	for (int i = GBA_W * cut; i < GBA_W * (down + VIEW); ++i) A.out[i] = col[bg[i - GBA_W * down]];
	if (a->sprites) {
		/* a menu of sprites stays where it is: what the screen shows that the page doesn't have */
		const uint32_t* fb = emu_fb(game);
		int n = 0;
		for (int i = 0; i < GBA_W * VIEW; ++i) n += (fb[i] ^ col[bg[i]]) & 0xFFFFFF ? 1 : 0;
		if (n < GBA_W * VIEW * 3 / 4)
			for (int i = 0; i < GBA_W * GBA_H; ++i)
				if ((fb[i] ^ (i < GBA_W * VIEW ? col[bg[i]] : col[0])) & 0xFFFFFF) A.out[i] = fb[i];
	}
	return A.out;
}
