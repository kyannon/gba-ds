/* A Game Boy game's other screen from a copy of it (GB-18, docs/GAME-BOY.md; profile gbTwin).
 *
 * The copy is taken from the game's state before each of the game's frames (gbtwin_begin) and runs
 * that same frame with the same keys (gbtwin_step, once the game's has run): its VRAM, colours and the profile's `keep` RAM are its own from its last frame (the screen it
 * drew), the rest is the game's (where everything is now), and each `flip` byte is the game's with its
 * bits turned over (the screen the copy is on). The first time, and whenever a flip byte changes in the
 * game, the copy is taken fresh, flipped and run until `ready` matches: the game's own code draws the
 * other screen into its VRAM, as it does when the game goes there itself. Run on the caller's thread: a
 * Game Boy frame is cheap. With gbTwin.still the copy is taken only then (the view coming up, a flip byte
 * changing), its picture kept, and nothing is run on the frames between. When the game goes across, the still is of the
 * screen it left, from its state before the frame it left in (saved each frame of play): a few frames of the copy,
 * with nothing to load. */
#include "gbtwin.h"
#include "trace.h"

#define STILL_FRAMES 3 /* (gbTwin.still) frames the copy runs with the profile's step before a still is taken */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct {
	bool open;
	Emu e;
	const MapProfile* p;
	void *game, *own; /* states: the game's before its frame, the copy's after its last */
	bool have;        /* game holds this frame's */
	bool before;      /* (still) game holds the last frame's on the screen of flipWas: for the still as the game leaves it */
	uint32_t keys;
	uint8_t flipNow[2]; /* the game's flip bytes before its frame */
	size_t size;
	bool entered;     /* the copy is on its screen, its VRAM its own */
	uint8_t flipWas[2]; /* the game's flip bytes the copy was entered with */
	bool havePic;
	uint32_t pic[GBA_W * GBA_H];
	bool haveSide[2];                  /* (still) the last still of each screen, by the first flip byte's bits */
	uint32_t side[2][GBA_W * GBA_H];
	int sideScx[2];
	bool wantOwn;                      /* (still) the game's own screen's still to be taken again at the next frame */
} T;

bool gbtwin_open(const char* rom, const MapProfile* p, Emu* game) {
	gbtwin_close();
	if (!p || !p->gbTwin.on[0].addr || !emu_is_gb(game)) return false;
	if (!emu_open(&T.e, rom, NULL, false)) return false;
	T.size = emu_state_size(game);
	if (emu_state_size(&T.e) != T.size || !(T.game = malloc(T.size)) || !(T.own = malloc(T.size))) {
		emu_close(&T.e);
		free(T.game), free(T.own);
		memset(&T, 0, sizeof(T));
		return false;
	}
	T.p = p;
	T.open = true;
	fprintf(stderr, "gb twin: a copy of the game for its other screen (GB-18)\n");
	return true;
}

void gbtwin_close(void) {
	if (!T.open) return;
	emu_close(&T.e);
	free(T.game), free(T.own);
	memset(&T, 0, sizeof(T));
}

void gbtwin_reset(void) {
	if (T.entered) fprintf(stderr, "gb twin: the game jumped: the copy taken again\n");
	T.entered = false;
	T.havePic = false;
	T.have = T.before = false;
	T.haveSide[0] = T.haveSide[1] = false;
}

const uint32_t* gbtwin_still_of(int side) {
	return T.open && side >= 0 && side < 2 && T.haveSide[side] ? T.side[side] : NULL;
}

int gbtwin_still_scx(int side) {
	return side >= 0 && side < 2 ? T.sideScx[side] : 0;
}

bool gbtwin_stale(Emu* game) {
	if (!T.open || !T.p->gbTwin.still || !T.entered || !T.p->gbTwin.flip[0].addr) return false;
	for (int i = 0; i < 2 && T.p->gbTwin.flip[i].addr; ++i)
		if (emu_read8(game, T.p->gbTwin.flip[i].addr) != T.flipWas[i]) return true;
	return false;
}

/* the flip bytes: the game's (in the copy, just taken from its state) with their bits turned over */
static void flip(void) {
	for (int i = 0; i < 2 && T.p->gbTwin.flip[i].addr; ++i) emu_write8(&T.e, T.p->gbTwin.flip[i].addr, T.flipNow[i] ^ T.p->gbTwin.flip[i].bits);
}

static bool flip_moved(void) {
	for (int i = 0; i < 2 && T.p->gbTwin.flip[i].addr; ++i)
		if (T.flipNow[i] != T.flipWas[i]) return true;
	return false;
}

/* the copy's flip bytes are the game's turned over: it is on the other screen */
static bool flipped(void) {
	for (int i = 0; i < 2 && T.p->gbTwin.flip[i].addr; ++i)
		if (emu_read8(&T.e, T.p->gbTwin.flip[i].addr) != (T.flipNow[i] ^ T.p->gbTwin.flip[i].bits)) return false;
	return true;
}

/* the copy taken fresh and brought to its screen by the game's code */
static bool enter(void) {
	if (!emu_state_load(&T.e, T.game)) return false;
	memcpy(T.flipWas, T.flipNow, sizeof(T.flipWas));
	if (T.p->gbTwin.enter) T.p->gbTwin.enter(&T.e);
	else flip();
	int most = T.p->gbTwin.enterFrames > 0 ? T.p->gbTwin.enterFrames : 60;
	for (int f = 0; f < most; ++f) {
		emu_frame(&T.e, 0);
		if (flipped() && memprobes_match(T.p->gbTwin.ready, 2, &T.e)) {
			emu_frame(&T.e, 0); /* (one more: a whole picture of it, not the frame its screen came on in) */
			fprintf(stderr, "gb twin: on its screen after %d frame(s)\n", f + 2);
			return true;
		}
	}
	fprintf(stderr, "gb twin: not on its screen after %d frames\n", most);
	return false;
}

void gbtwin_begin(Emu* game, uint32_t keys) {
	if (!T.open) return;
	T.have = false;
	/* (the game's state is saved only while the view is up) */
	if (!memprobes_match(T.p->gbTwin.on, 3, game)) return;
	for (int i = 0; i < 2; ++i) T.flipNow[i] = T.p->gbTwin.flip[i].addr ? emu_read8(game, T.p->gbTwin.flip[i].addr) : 0;
	/* (still: the game has gone across and its state from before is here: kept for the still) */
	if (T.p->gbTwin.still && T.entered && T.havePic && T.before && flip_moved()) return;
	/* (and not while the game is between its screens) */
	if (T.p->gbTwin.still && T.p->gbTwin.hold && T.p->gbTwin.hold(game)) return;
	bool saved = emu_state_save(game, T.game);
	T.before = saved && T.p->gbTwin.still && T.entered && T.havePic && !flip_moved();
	T.have = saved && (!T.before || T.wantOwn);
	T.keys = keys & 0xFF;
}

/* (still) a still of the game's own screen, as it is now, with the profile's step: Pokemon Pinball's top half without
 * its bar, for the bar's rows while the game is there (PPG-4), and any screen as the game leaves it: the copy taken from
 * the game's state, not flipped, STILL_FRAMES frames */
static void own_still(Emu* game, int sd) {
	if (!T.p->gbTwin.step || !emu_state_load(&T.e, T.game)) return;
	for (int f = 0; f < STILL_FRAMES; ++f) T.p->gbTwin.step(game, &T.e), emu_frame(&T.e, 0);
	emu_fb_copy(&T.e, T.side[sd]);
	T.haveSide[sd] = true;
	T.sideScx[sd] = emu_read8(&T.e, 0xFF43);
}

void gbtwin_want_own(void) {
	T.wantOwn = true;
}

bool gbtwin_step(Emu* game) {
	if (T.open && T.before && T.p->gbTwin.still && T.entered && T.havePic && flip_moved()) {
		/* (the game went across: the still of the screen it left, from its last frame there; it is now the other one) */
		double t0 = trace_ms();
		int sd = (T.flipWas[0] & T.p->gbTwin.flip[0].bits) ? 1 : 0;
		T.before = T.have = false;
		own_still(game, sd);
		memcpy(T.pic, T.side[sd], sizeof(T.pic));
		memcpy(T.flipWas, T.flipNow, sizeof(T.flipWas));
		T.wantOwn = T.p->gbTwin.bar && memprobes_match(T.p->gbTwin.gameTop, 2, game); /* (its bar's rows: the still of the screen it is on now, as it is now) */
		fprintf(stderr, "gb twin: the still of the screen the game left in %.1f ms\n", trace_ms() - t0);
		return true;
	}
	if (T.open && T.have && T.wantOwn && T.p->gbTwin.still && T.entered && T.havePic && !flip_moved()) {
		/* (asked for: the game's own screen's still taken again, the other's kept) */
		T.have = T.wantOwn = false;
		own_still(game, (T.flipNow[0] & T.p->gbTwin.flip[0].bits) ? 1 : 0);
		return true;
	}
	if (T.open && !T.have && T.p->gbTwin.still && T.entered && T.havePic) return true; /* (the still kept) */
	if (!T.open || !T.have) return false;
	T.have = false;
	if (T.entered && flip_moved()) {
		T.entered = false;
		fprintf(stderr, "gb twin: the game went to another screen: the copy taken again\n");
	}
	if (!T.entered) {
		T.havePic = false;
		if (!(T.entered = enter())) return false;
		if (T.p->gbTwin.still && T.p->gbTwin.step) {
			/* (the profile's step, and frames for it to show: the copy's ball hidden, its bar off; three, since a game's
			 * sprite list can show a frame late: Pokemon Pinball's ball stayed in the still after one, the owner's note,
			 * Dec 22) */
			for (int f = 0; f < STILL_FRAMES; ++f) T.p->gbTwin.step(game, &T.e), emu_frame(&T.e, 0);
			fprintf(stderr, "gb twin: the other screen's still taken\n");
		}
		emu_fb_copy(&T.e, T.pic);
		if (T.p->gbTwin.still) {
			int sd = (emu_read8(&T.e, T.p->gbTwin.flip[0].addr) & T.p->gbTwin.flip[0].bits) ? 1 : 0;
			memcpy(T.side[sd], T.pic, sizeof(T.pic));
			T.haveSide[sd] = true;
			T.sideScx[sd] = emu_read8(&T.e, 0xFF43);
			own_still(game, !sd);
		}
		T.havePic = true;
		return true;
	}
	int n = 0;
	while (n < 6 && T.p->gbTwin.keep[n].addr) ++n;
	if (!emu_state_save(&T.e, T.own) || !emu_gb_state_keep(&T.e, T.game, T.own, true, T.p->gbTwin.keep, n) || !emu_state_load(&T.e, T.game)) {
		T.entered = false;
		return false;
	}
	flip();
	if (T.p->gbTwin.step && !T.p->gbTwin.step(game, &T.e)) return T.havePic;
	emu_frame(&T.e, T.keys);
	emu_fb_copy(&T.e, T.pic);
	T.havePic = true;
	return true;
}

const uint32_t* gbtwin_picture(void) {
	return T.open && T.havePic ? T.pic : NULL;
}
