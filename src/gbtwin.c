/* A Game Boy game's other screen from a copy of it (GB-18, docs/GAME-BOY.md; profile gbTwin).
 *
 * The copy is taken from the game's state before each of the game's frames (gbtwin_begin) and runs
 * that same frame with the same keys (gbtwin_step, once the game's has run): its VRAM, colours and the profile's `keep` RAM are its own from its last frame (the screen it
 * drew), the rest is the game's (where everything is now), and each `flip` byte is the game's with its
 * bits turned over (the screen the copy is on). The first time, and whenever a flip byte changes in the
 * game, the copy is taken fresh, flipped and run until `ready` matches: the game's own code draws the
 * other screen into its VRAM, as it does when the game goes there itself. Run on the caller's thread: a
 * Game Boy frame is cheap. */
#include "clamp.h"
#include "gbtwin.h"
#include "trace.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void live_close(void);
static void live_reset(void);
static void live_begin(void);
static bool live_open(Emu* game);
static bool gbtwin_hook(const MapProfile* p, Emu* game, EmuGbHook* h);

static struct {
	bool open;
	Emu e;
	const MapProfile* p;
	void *game, *own; /* states: the game's before its frame, the copy's after its last */
	bool have;        /* game holds this frame's */
	uint32_t keys;
	uint8_t flipNow[2]; /* the game's flip bytes before its frame */
	size_t size;
	bool entered;     /* the copy is on its screen, its VRAM its own */
	uint8_t flipWas[2]; /* the game's flip bytes the copy was entered with */
	bool havePic;
	uint32_t pic[GBA_W * GBA_H];
} T;

bool gbtwin_open(const char* rom, const MapProfile* p, Emu* game) {
	gbtwin_close();
	if (!p || !p->gbTwin.on[0].addr || !emu_is_gb(game)) return false;
	EmuGbHook probe;
	if (p->gbTwin.live && !gbtwin_hook(p, game, &probe)) {
		fprintf(stderr, "gb twin: not this ROM's program: off\n");
		return false;
	}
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
	if (p->gbTwin.live) live_open(game);
	fprintf(stderr, "gb twin: a copy of the game for its other screen (GB-18)\n");
	return true;
}

void gbtwin_close(void) {
	if (!T.open) return;
	live_close();
	emu_close(&T.e);
	free(T.game), free(T.own);
	memset(&T, 0, sizeof(T));
}

void gbtwin_reset(void) {
	if (T.entered) fprintf(stderr, "gb twin: the game jumped: the copy taken again\n");
	T.entered = false;
	T.havePic = false;
	live_reset();
	T.have = false;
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
	if (T.open && T.p->gbTwin.live) {
		live_begin();
		return;
	}
	if (!T.open) return;
	T.have = emu_state_save(game, T.game);
	T.keys = keys & 0xFF;
	for (int i = 0; i < 2; ++i) T.flipNow[i] = T.p->gbTwin.flip[i].addr ? emu_read8(game, T.p->gbTwin.flip[i].addr) : 0;
}

bool gbtwin_step(Emu* game) {
	if (!T.open || !T.have) return false;
	T.have = false;
	if (T.entered && flip_moved()) {
		T.entered = false;
		fprintf(stderr, "gb twin: the game went to another screen: the copy taken again\n");
	}
	if (!T.entered) {
		T.havePic = false;
		if (!(T.entered = enter())) return false;
		emu_fb_copy(&T.e, T.pic);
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

/* ---------------------------------------------------------------- the other screen live (gbTwin.live) */

#define WRAM 0x2000                /* 0xC000 to 0xDFFF, bank 1 in: a game that uses the first two banks */
#define CALL_TICKS 160000L         /* a routine's most, in machine cycles (a Game Boy frame is 17556): moving things rarely loads some too */
#define LOAD_TICKS 50000L          /* a load's a frame, once the view is up: a whole one in a few frames */
#define LOAD_ALL 1800000L          /* all of it: over 100 of the Game Boy's frames, never near it */
#define BAR_WAIT 20                /* frames after the game has gone across that its bar is kept where it was, at most */
#define LOAD_EVERY 20              /* frames from one load's end to the next's start */
enum { C_COPY, C_OWN, C_GAME };    /* a byte of work RAM (GbLive) */

static struct {
	const GbLive* L;
	Emu* game;
	EmuGbHook hook;
	uint8_t cls[WRAM];
	uint8_t last[WRAM];            /* the game's work RAM as the copy last took it */
	bool up;                       /* the copy is on its screen */
	uint8_t oam[0xA0];             /* its sprites, listed after the last frame: they show in the next, as the game's do */
	bool crossed;                  /* the game has gone across in this frame; the screen it left, as it was: */
	struct { uint8_t vram[0x4000], wram[WRAM], oam[0xA0]; uint16_t pal[64]; } left;
	uint8_t reads[WRAM];           /* what the screen's load reads (GbLive.load), and as it read it */
	uint8_t seen[WRAM];
	bool loading, call;
	int since;                     /* frames since the last load */
	int barWy, barWait;            /* the bar's row before the game went across, and how long it is still kept there */
	uint8_t safe[WRAM], safeVram[0x4000]; /* the copy before its routines, for one that doesn't return */
	uint16_t safePal[64];
	int failed, fails;
	double msDraw, msMove, msWorst, msCross;
	int frames, loads;
} V;

static int count_at(const EmuGbAt* a, int most) {
	int n = 0;
	while (n < most && a[n].pc) ++n;
	return n;
}

static void live_crossed(Emu* game) {
	if (game != V.game) return;
	V.msCross = trace_ms() - V.msCross;
	/* (what the buttons moved on the bottom screen is where it was shown as the game comes to it) */
	if (V.up && !memprobes_match(T.p->gbTwin.gameTop, 2, game))
		memcpy(emu_gb_mem(game).wram + (V.L->keysAt.from - 0xC000), emu_gb_mem(&T.e).wram + (V.L->keysAt.from - 0xC000), (size_t) (V.L->keysAt.to - V.L->keysAt.from));
}

static void live_crossing(Emu* game) {
	if (game != V.game) return;
	V.msCross = trace_ms();
	EmuGbMem g = emu_gb_mem(game);
	memcpy(V.left.vram, g.vram, sizeof(V.left.vram));
	memcpy(V.left.pal, g.pal, sizeof(V.left.pal));
	memcpy(V.left.oam, g.oam, sizeof(V.left.oam));
	memcpy(V.left.wram, g.wram, sizeof(V.left.wram));
	V.crossed = true;
}

static bool gbtwin_hook(const MapProfile* p, Emu* game, EmuGbHook* h) {
	const GbLive* L = p ? p->gbTwin.live : NULL;
	if (!L || !emu_is_gb(game)) return false;
	for (int i = 0; i < 8; ++i)
		if (emu_read8(game, L->cross.pc >= 0x4000 ? GB_BANK(L->cross.bank, L->cross.pc + i) : (uint32_t) L->cross.pc + i) != L->crossIs[i]) return false;
	*h = (EmuGbHook) { .at = L->cross, .skip = L->crossSkip, .nskip = count_at(L->crossSkip, 4), .armed = L->armed };
	return true;
}

static bool live_open(Emu* game) {
	memset(&V, 0, sizeof(V));
	V.L = T.p->gbTwin.live;
	V.game = game;
	for (int i = 0; i < 10; ++i)
		for (int a = V.L->game[i].from; a < V.L->game[i].to; ++a) V.cls[a - 0xC000] = C_GAME;
	for (int i = 0; i < 20; ++i)
		for (int a = V.L->own[i].from; a < V.L->own[i].to; ++a) V.cls[a - 0xC000] = C_OWN;
	if (!gbtwin_hook(T.p, game, &V.hook)) return false;
	V.hook.before = live_crossing, V.hook.after = live_crossed;
	game->gbHook = &V.hook;
	return true;
}

static void live_close(void) {
	if (V.game && V.game->gbHook == &V.hook) V.game->gbHook = NULL;
	V.game = NULL;
}

static void live_reset(void) {
	V.up = V.loading = V.call = V.crossed = false;
	V.barWait = 0;
}

static void live_begin(void) {
	V.crossed = false;
}

/* the copy's work RAM as the game's now, but for what is its own (GbLive) */
static void live_take(EmuGbMem* c, const EmuGbMem* g, bool again) {
	for (int i = 0; i < WRAM; ++i) {
		uint8_t v = g->wram[i];
		if (V.cls[i] == C_GAME || (V.cls[i] == C_COPY && !again && v != V.last[i])) c->wram[i] = v;
	}
	if (!again) memcpy(V.last, g->wram, WRAM);
	memcpy(c->hram, g->hram, 0x7F);
	c->wram[V.L->queue[0] - 0xC000] = c->wram[V.L->queue[1] - 0xC000];
}

static bool live_call(EmuGbMem* c, EmuGbAt at, bool noClock, long ticks, bool* busy) {
	if (!*busy) c->hram[V.L->bank - 0xFF80] = at.bank ? at.bank : 1;
	return emu_gb_call(&T.e, at, &V.L->clock, noClock ? 1 : 0, ticks, busy);
}

/* the copy's screen loaded by the game's own load, `ticks` of it now; what of the work RAM it reads is noted: a change
 * there later asks for another */
static bool live_load(EmuGbMem* c, long ticks) {
	if (!V.loading) {
		V.loading = true, V.call = false;
		memset(V.reads, 0, sizeof(V.reads));
		memcpy(V.seen, c->wram, WRAM);
		emu_gb_watch_reads(V.reads, true);
	} else emu_gb_watch_reads(V.reads, false);
	bool done = live_call(c, V.L->load, false, ticks, &V.call);
	emu_gb_watch_reads(NULL, false);
	if (!done) return false;
	for (int a = V.L->ball.from; a < V.L->ball.to; ++a) V.reads[a - 0xC000] = 0;
	V.loading = false, V.since = 0, ++V.loads;
	return true;
}

static void live_say(void) {
	if (++V.frames < 600) return;
	fprintf(stderr, "gb twin: live: a frame %.2f ms drawing, %.2f ms moving, %.1f ms at most; %d load(s) of the other screen, %d routine(s) not returned, in %d frames\n", V.msDraw / V.frames, V.msMove / V.frames, V.msWorst, V.loads, V.fails, V.frames);
	V.msDraw = V.msMove = V.msWorst = 0, V.frames = V.loads = V.fails = 0;
}

/* the bar (the window, with bit 4 of LCDC turned over for its rows) from wy down, without sprites */
static void live_bar(EmuGbScene s, uint8_t mask, uint32_t* out) {
	s.lcdc = (uint8_t) (0x80 | ((s.lcdc ^ 0x10) & mask & ~0x02));
	if (s.wy < 144) emu_gb_draw(&T.e, &s, s.wy, 144, out);
}

/* the copy's sprites listed, on the game's work RAM as the copy last took it */
static bool live_sprites(EmuGbMem* c, const EmuGbMem* g, bool gameTop) {
	const GbLive* L = V.L;
	live_take(c, g, true);
	uint8_t* only = L->drawOnly ? &c->wram[L->drawOnly - 0xC000] : NULL;
	uint8_t keep = only ? *only : 0;
	L->place(&T.e, true);
	c->wram[L->listN - 0xC000] = 0;
	bool busy = false, ok = live_call(c, L->sprites, gameTop, CALL_TICKS, &busy);
	if (only) *only = keep;
	if (!ok) return false;
	int n = S_MIN(0xA0, (int) c->wram[L->listN - 0xC000]);
	memcpy(V.oam, c->wram + (L->list - 0xC000), (size_t) n);
	memset(V.oam + n, 0, sizeof(V.oam) - (size_t) n);
	return true;
}

bool gbtwin_live(Emu* game, bool gameTop, uint32_t* top, uint32_t* bot) {
	if (!T.open || !V.L) return false;
	double t0 = trace_ms();
	EmuGbMem c = emu_gb_mem(&T.e), g = emu_gb_mem(game);
	const GbLive* L = V.L;
	if (!V.up) {
		memcpy(c.wram, g.wram, 0x8000);
		memcpy(V.last, g.wram, WRAM);
		memcpy(c.vram, g.vram, 0x4000);
		memcpy(c.pal, g.pal, 64 * sizeof(uint16_t));
		live_take(&c, &g, false);
		L->place(&T.e, true);
		V.loading = false;
		if (!live_load(&c, LOAD_ALL)) {
			V.loading = V.call = false;
			if (!V.failed++) fprintf(stderr, "gb twin: the other screen's load didn't return\n");
			return false;
		}
		memset(V.oam, 0, sizeof(V.oam));
		V.up = true, V.crossed = false;
		live_sprites(&c, &g, gameTop);
		fprintf(stderr, "gb twin: the other screen loaded in %.1f ms\n", trace_ms() - t0);
	}
	/* the game's registers as this frame began */
	uint8_t lcdc = (uint8_t) (0x80 | g.hram[L->lcdc - 0xFF80]), mask = g.hram[L->lcdcMask - 0xFF80];
	EmuGbScene s = { .lcdc = lcdc, .scx = g.io[0x43], .scy = g.io[0x42], .wx = g.io[0x4B], .wy = g.io[0x4A] };
	/* (its load puts the bar off the screen's bottom, and the game brings it back up a few frames later: it stays) */
	if (V.crossed) V.barWy = s.wy, V.barWait = BAR_WAIT;
	else if (V.barWait > 0 && (--V.barWait == 0 || s.wy <= V.barWy)) V.barWait = 0;
	if (V.barWait > 0) s.wy = (uint8_t) V.barWy;
	bool panel = g.io[0x4A] < L->panel;
	EmuGbScene other = s, mine = s;
	other.lcdc &= ~0x20, other.vram = V.loading ? V.safeVram : c.vram, other.pal = V.loading ? V.safePal : c.pal, other.oam = V.oam; /* (not half loaded) */
	/* the game's own: this frame's picture; the one it left, whole, as it was when it went across in this frame */
	bool mineTop = V.crossed ? !gameTop : gameTop;
	mine.vram = V.crossed ? V.left.vram : g.vram, mine.pal = V.crossed ? V.left.pal : g.pal, mine.oam = V.crossed ? V.left.oam : g.oam;
	memset(mineTop ? bot : top, 0, GBA_W * GBA_H * sizeof(uint32_t));
	emu_gb_draw(&T.e, &other, 0, 144, mineTop ? bot : top);
	/* (the clock is the top screen's: the game's own goes from the bottom one, the first of its sprites) */
	bool clock = !mineTop && g.wram[L->clockOn - 0xC000];
	uint8_t oam[0xA0];
	if (clock) {
		memcpy(oam, mine.oam, sizeof(oam));
		memset(oam, 0, (size_t) L->clockN * 4);
		mine.oam = oam;
	}
	if (mineTop || V.crossed || V.barWait > 0 || clock) {
		EmuGbScene m = mine;
		m.lcdc &= ~0x20;
		memset(mineTop ? top : bot, 0, GBA_W * GBA_H * sizeof(uint32_t));
		emu_gb_draw(&T.e, &m, 0, mineTop ? 144 : S_MIN(144, (int) m.wy), mineTop ? top : bot);
		live_bar(mine, mask, bot); /* (the bar on the bottom screen whichever one the game is on) */
	} else emu_fb_copy(game, bot);
	double t1 = trace_ms();
	if (V.crossed) {
		/* the copy is now of the screen the game left: its memory, as it left it */
		memcpy(c.vram, V.left.vram, sizeof(V.left.vram));
		memcpy(c.pal, V.left.pal, sizeof(V.left.pal));
		memcpy(c.wram, V.left.wram, WRAM);
		memcpy(V.last, V.left.wram, WRAM);
		V.loading = V.call = false, V.since = 0;
		memset(V.seen, 0xFF, sizeof(V.seen)); /* (and loaded again soon: what only shows with the ball there goes) */
		memset(V.oam, 0, sizeof(V.oam));
		fprintf(stderr, "gb twin: the game went to the %s screen, loaded in %.1f ms, nothing stopped (its frame %lu)\n", gameTop ? "top" : "bottom", V.msCross, game->frames);
	}
	/* (a load still going is finished as the ball comes: its place on this screen is wanted) */
	bool near = L->armed(game);
	if (V.loading) live_load(&c, near ? LOAD_ALL : LOAD_TICKS);
	if (!V.loading && !panel) {
		memcpy(V.safe, c.wram, WRAM), memcpy(V.safeVram, c.vram, sizeof(V.safeVram)), memcpy(V.safePal, c.pal, sizeof(V.safePal));
		live_take(&c, &g, false);
		L->place(&T.e, false);
		for (int i = 0; i < 20 && L->none[i]; ++i) c.wram[L->none[i] - 0xC000] = c.wram[L->none[i] + 1 - 0xC000] = 0;
		if (L->moreNone) c.wram[L->moreNone - 0xC000] = 0;
		bool busy = false, ok = live_call(&c, L->move, false, CALL_TICKS, &busy);
		if (ok && gameTop) ok = live_call(&c, L->keys, false, CALL_TICKS, &busy);
		if (!ok || !live_sprites(&c, &g, gameTop)) {
			memcpy(c.wram, V.safe, WRAM), memcpy(c.vram, V.safeVram, sizeof(V.safeVram)), memcpy(c.pal, V.safePal, sizeof(V.safePal));
			++V.fails;
			if (!V.failed++) fprintf(stderr, "gb twin: a routine of the other screen's didn't return: its picture kept\n");
		}
		/* something its load reads has changed: loaded again, a part each frame, its picture kept meanwhile */
		if (++V.since >= LOAD_EVERY && !near)
			for (int i = 0; i < WRAM; ++i)
				if (V.reads[i] && V.cls[i] != C_OWN && c.wram[i] != V.seen[i]) {
					memcpy(V.safeVram, c.vram, sizeof(V.safeVram)), memcpy(V.safePal, c.pal, sizeof(V.safePal));
					live_take(&c, &g, true);
					L->place(&T.e, true);
					live_load(&c, LOAD_TICKS);
					break;
				}
	}
	double t2 = trace_ms();
	V.msDraw += t1 - t0, V.msMove += t2 - t1;
	if (t2 - t0 > V.msWorst) V.msWorst = t2 - t0;
	live_say();
	return true;
}

void gbtwin_follow(Emu* game) {
	static uint32_t top[GBA_W * GBA_H], bot[GBA_W * GBA_H];
	if (!T.open || !V.L) return;
	if (!memprobes_match(T.p->gbTwin.on, 3, game) || (T.p->gbTwin.hold && T.p->gbTwin.hold(game))) gbtwin_reset();
	else gbtwin_live(game, memprobes_match(T.p->gbTwin.gameTop, 2, game), top, bot);
}
