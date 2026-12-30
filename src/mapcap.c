#include "mapcap.h"
#include "trace.h"
#include "profiles.h"
#if defined(__ANDROID__) && !defined(GBADS_LIBRETRO)
#include "android.h"
#endif
#ifdef __3DS__
#include "host.h"
#endif

#include <pthread.h>
#ifndef _WIN32
#include <sys/resource.h>
#include <sys/syscall.h>
#endif
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#ifdef __3DS__
#include "host.h"
#endif

struct MapCapture {
	const MapProfile* prof;
	Emu shadow;
	size_t stateSize;
	size_t cropPixels;
	int cx, cy, cw, ch; /* active crop */
	bool tight;
	bool clean; /* mapcap_create's tight: also tidy the picture (the profile's under rectangles, glyphs, recolouring and tab) */
	int failures; /* consecutive failed captures (guarded by lock) */
	/* profile.rate: the label copied from the pause screen (worker thread only) */
	uint32_t rateBuf[256 * 16];
	bool rateMask[256 * 16];
	bool rateValid;
	uint32_t* rateRef; /* map (frame 0) when the label was last refreshed */
	int captures;
	uint32_t tile[16 * 16]; /* empty grid cell used to paint over masks */
	bool tileValid;

	/* scratch buffers used by the capture routine (worker thread only) */
	uint32_t* work[MAP_MAX_FRAMES];
	uint32_t* prev;
	uint32_t* under;   /* full-screen render of underLayers (profile.underRect) */
	void* underState;
	bool underValid;
	int workFrames;
	int workStep;     /* emulated frames between work[] frames */
	bool workPages;   /* work[] are pages (MapProfile.pages), not blinking frames */
	volatile bool still; /* "Map Animations: Off": record the whole loop (animCycle) */

	/* async machinery */
	pthread_t thread;
	bool noThread; /* no threads (the web build): captures run in mapcap_request */
	pthread_mutex_t lock;
	pthread_cond_t cond;
	bool running;
	bool pending; /* a snapshot is waiting for the worker */
	bool busy;
	volatile bool cancel; /* mapcap_cancel: the capture running is called off */
	bool lent;    /* the shadow core is a profile's worker's (mapcap_lend) */
	void* snapshot;
	void* playState; /* the last state in play whose pause opened, and the one before (a briefing's Status comes from them, MF-6) */
	void* playOld;
	volatile bool playForget; /* mapcap_forget_play: neither is of this game any more, dropped as the next capture starts */
	bool noFlip;     /* the game wouldn't turn the pause page last time: don't wait for it */
	bool onPageB;    /* this capture is of the second page (the Status): the map's own tidy-ups that aren't lettering (underRect, tab) are left out */
	uint32_t* mapTop; /* the last map's pixels, for the second page's pageBFromMap rects (MZM-6) */
	bool mapTopValid;

	/* MapProfile.mapBack: the backdrop as the game drew it, and its place (worker thread; from the game's thread only
	 * while no capture runs) */
	uint32_t* back;
	uint32_t backSig;
	int backTakes; /* 0: none yet */

	uint32_t* published[MAP_MAX_FRAMES];
	int pubFrames;
	int pubStep;
	bool pubPages;
	uint32_t serial;
	const char* lastError;
#ifdef __wasi__
	uint32_t webWant; /* the web player's capture worker: the job wanted back (0: none) */
#endif
};

#ifdef __wasi__
/* the web player's capture worker (below, by mapcap_request) */
static bool webOffload;
static MapCapture* webLive;
static uint32_t webJobN;
static char webRom[512], webCode[8];
static bool webTight;
#endif

static int probe_count(const MapProfile* p) {
	int n = 0;
	while (n < 8 && (p->probes[n].x || p->probes[n].y || p->probes[n].rgb)) {
		++n;
	}
	return n;
}

static bool color_near(uint32_t c, uint32_t rgb, int tol) {
	int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
	int er = (rgb >> 16) & 0xFF, eg = (rgb >> 8) & 0xFF, eb = rgb & 0xFF;
	return abs(r - er) <= tol && abs(g - eg) <= tol && abs(b - eb) <= tol;
}

static bool screen_matches(const MapProfile* p, const uint32_t* fb) {
	int n = probe_count(p);
	int need = p->minProbes ? p->minProbes : n;
	int hit = 0;
	for (int i = 0; i < n; ++i) {
		const Probe* pr = &p->probes[i];
		if (color_near(fb[pr->y * GBA_W + pr->x], pr->rgb, p->tolerance)) {
			++hit;
		}
	}
	if (hit < need) {
		return false;
	}
	if (p->minForeground > 0) {
		int fg = 0;
		for (int y = p->crop_y; y < p->crop_y + p->crop_h && fg < p->minForeground; ++y) {
			for (int x = p->crop_x; x < p->crop_x + p->crop_w; ++x) {
				if (!color_near(fb[y * GBA_W + x], p->bgColor, p->tolerance) && ++fg >= p->minForeground) {
					break;
				}
			}
		}
		if (fg < p->minForeground) {
			return false;
		}
	}
	return true;
}

uint32_t (*memprobe_virtual)(Emu* e, uint32_t addr);

/* a probe's value: its byte, halfword or word, or a profile's virtual address (0xF...) */
static uint32_t memprobe_read(Emu* e, const MemProbe* m) {
	if (m->addr >= 0xF0000000u) return memprobe_virtual ? memprobe_virtual(e, m->addr) : 0;
	switch (m->size) {
	case 2: return emu_read16(e, m->addr);
	case 4: return emu_read32(e, m->addr);
	default: return emu_read8(e, m->addr);
	}
}

bool memprobes_match(const MemProbe* list, int n, Emu* e) {
	for (int i = 0; i < n && list[i].addr; ++i) {
		const MemProbe* m = &list[i];
		uint32_t v = memprobe_read(e, m);
		uint32_t mask = m->mask ? m->mask : 0xFFFFFFFF;
		if (m->range ? (v & mask) < m->value || (v & mask) > m->alt
		             : (v & mask) != (m->value & mask) && !(m->hasAlt && (v & mask) == (m->alt & mask))) {
			return false;
		}
	}
	return true;
}

/* The most common grid cell on screen is an empty one. */
static void find_tile(MapCapture* mc, const uint32_t* fb) {
	const MapProfile* p = mc->prof;
	int k = p->gridCell;
	if (k <= 0 || k > 16) return;
	enum { MAXC = 30 * 20 };
	static uint64_t hash[MAXC];
	static int cellX[MAXC], cellY[MAXC];
	int n = 0;
	for (int y = mc->cy + ((p->gridY - mc->cy) % k + k) % k; y + k <= mc->cy + mc->ch && n < MAXC; y += k) {
		for (int x = mc->cx + ((p->gridX - mc->cx) % k + k) % k; x + k <= mc->cx + mc->cw && n < MAXC; x += k) {
			uint64_t h = 1469598103934665603ull;
			for (int j = 0; j < k; ++j) {
				for (int i = 0; i < k; ++i) h = (h ^ fb[(y + j) * GBA_W + x + i]) * 1099511628211ull;
			}
			hash[n] = h;
			cellX[n] = x;
			cellY[n] = y;
			++n;
		}
	}
	int best = -1, bestCount = 0;
	for (int i = 0; i < n; ++i) {
		int c = 0;
		for (int j = 0; j < n; ++j) c += hash[j] == hash[i];
		if (c > bestCount) bestCount = c, best = i;
	}
	if (best < 0 || bestCount < 4) return;
	for (int j = 0; j < k; ++j) {
		for (int i = 0; i < k; ++i) mc->tile[j * k + i] = fb[(cellY[best] + j) * GBA_W + cellX[best] + i];
	}
	mc->tileValid = true;
}

static bool is_arrow(int key, uint32_t c) {
	int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
	if (key == 1) return r > 140 && b > 140 && g < 110;          /* magenta */
	if (key == 2) return r > 200 && b < 110 && (g > 150 || g < 110); /* yellow, orange, red */
	return false;
}

/* Removes scroll arrows drawn over the map (crop coordinates in out). */
static void remove_arrows(MapCapture* mc, uint32_t* out) {
	const MapProfile* p = mc->prof;
	int k = p->gridCell > 0 ? p->gridCell : 8;
	for (int a = 0; a < 2 && p->arrows[a].w; ++a) {
		for (int y = p->arrows[a].y; y < p->arrows[a].y + p->arrows[a].h; ++y) {
			if (y < mc->cy || y >= mc->cy + mc->ch) continue;
			uint32_t* row = &out[(y - mc->cy) * mc->cw];
			for (int x = p->arrows[a].x; x < p->arrows[a].x + p->arrows[a].w; ++x) {
				int u = x - mc->cx;
				if (u < 0 || u >= mc->cw || !is_arrow(p->arrowKey, row[u])) continue;
				/* majority vote among the same pixel 1-3 grid cells to either side,
				 * so one-off details (door dividers) don't get copied */
				uint32_t cands[6];
				int nc = 0;
				for (int d = 1; d <= 3; ++d) {
					int c1 = u - d * k, c2 = u + d * k;
					if (c1 >= 0 && !is_arrow(p->arrowKey, row[c1])) cands[nc++] = row[c1];
					if (c2 < mc->cw && !is_arrow(p->arrowKey, row[c2])) cands[nc++] = row[c2];
				}
				uint32_t rep = 0;
				bool found = false;
				int bestN = 0;
				for (int i = 0; i < nc; ++i) {
					int n = 0;
					for (int j = 0; j < nc; ++j) n += cands[j] == cands[i];
					if (n > bestN) bestN = n, rep = cands[i], found = true;
				}
				if (!found && mc->tileValid) {
					rep = mc->tile[(((y - p->gridY) % k + k) % k) * k + ((x - p->gridX) % k + k) % k];
					found = true;
				}
				if (found) row[u] = rep;
			}
		}
	}
}

#define IMAX(a, b) ((a) > (b) ? (a) : (b))
#define IMIN(a, b) ((a) < (b) ? (a) : (b))

static bool in_grid_glyph(const MapProfile* p, int x, int y) {
	for (int g = 0; g < 10 && p->glyphs[g].w; ++g) {
		if (p->glyphs[g].grid && x >= p->glyphs[g].x && x < p->glyphs[g].x + p->glyphs[g].w &&
		    y >= p->glyphs[g].y && y < p->glyphs[g].y + p->glyphs[g].h) {
			return true;
		}
	}
	return false;
}

/* Rebuilds a patch of the map grid: each pixel becomes the most common value
 * of the same pixel 1-3 cells above and to either side (never below: the
 * prompts sit just above the frame), skipping spots inside any grid rect. */
static void rebuild_grid(MapCapture* mc, uint32_t* out, int x0, int y0, int x1, int y1) {
	const MapProfile* p = mc->prof;
	int k = p->gridCell > 0 ? p->gridCell : 8;
	for (int y = y0; y < y1; ++y) {
		for (int x = x0; x < x1; ++x) {
			uint32_t cands[9];
			int nc = 0;
			static const int dirs[3][2] = { { 0, -1 }, { -1, 0 }, { 1, 0 } };
			for (int d = 0; d < 3; ++d) {
				for (int s = 1; s <= 3; ++s) {
					int u = x + dirs[d][0] * s * k, v = y + dirs[d][1] * s * k;
					if (u < mc->cx || v < mc->cy || u >= mc->cx + mc->cw || v >= mc->cy + mc->ch) continue;
					if (in_grid_glyph(p, u, v)) continue;
					cands[nc++] = out[(v - mc->cy) * mc->cw + (u - mc->cx)];
				}
			}
			if (!nc) continue;
			uint32_t rep = cands[0];
			int bestN = 0;
			for (int i = 0; i < nc; ++i) {
				int n = 0;
				for (int j = 0; j < nc; ++j) n += cands[j] == cands[i];
				if (n > bestN) bestN = n, rep = cands[i];
			}
			out[(y - mc->cy) * mc->cw + (x - mc->cx)] = rep;
		}
	}
}

static bool is_key(const uint32_t* keys, int nk, uint32_t c) {
	for (int i = 0; i < nk; ++i) {
		if ((c & 0xFFFFFF) == keys[i]) return true;
	}
	return false;
}

/* Erases button-prompt letters (profile glyphs): pixels of the letter's colours
 * are replaced, outside in, by the most common colour among their already-clean
 * 8 neighbours, so the letter takes on the button face around it (or, as the
 * glyph says: the grid rebuilt, a flat plate's colour, or one colour over all). */
static void remove_glyphs(MapCapture* mc, uint32_t* out) {
	const MapProfile* p = mc->prof;
	for (int g = 0; g < 10 && p->glyphs[g].w; ++g) {
		/* framebuffer pixels are 0xAABBGGRR */
		uint32_t keys[8];
		int nk = p->glyphs[g].n > 0 ? IMIN(p->glyphs[g].n, 8) : 1;
		for (int i = 0; i < nk; ++i) {
			uint32_t rgb = p->glyphs[g].rgb[i];
			keys[i] = ((rgb >> 16) & 0xFF) | (rgb & 0xFF00) | ((rgb & 0xFF) << 16);
		}
		int x0 = IMAX(p->glyphs[g].x, mc->cx), x1 = IMIN(p->glyphs[g].x + p->glyphs[g].w, mc->cx + mc->cw);
		int y0 = IMAX(p->glyphs[g].y, mc->cy), y1 = IMIN(p->glyphs[g].y + p->glyphs[g].h, mc->cy + mc->ch);
		if (x0 >= x1 || y0 >= y1) continue;
		if (p->glyphs[g].grid) {
			rebuild_grid(mc, out, x0, y0, x1, y1);
			continue;
		}
		if (p->glyphs[g].n < 0) {
			for (int y = y0; y < y1; ++y) {
				for (int x = x0; x < x1; ++x) {
					uint32_t* px = &out[(y - mc->cy) * mc->cw + (x - mc->cx)];
					*px = (*px & 0xFF000000) | keys[0];
				}
			}
			continue;
		}
		if (p->glyphs[g].flat) {
			/* a flat plate: paint the letters in the plate's main colour */
			uint32_t cols[64];
			int counts[64], ncols = 0;
			for (int y = y0; y < y1; ++y) {
				for (int x = x0; x < x1; ++x) {
					uint32_t c = out[(y - mc->cy) * mc->cw + (x - mc->cx)];
					if (is_key(keys, nk, c)) continue;
					int i = 0;
					while (i < ncols && cols[i] != c) ++i;
					if (i == ncols) {
						if (ncols == 64) continue;
						cols[ncols] = c, counts[ncols++] = 0;
					}
					++counts[i];
				}
			}
			if (!ncols) continue;
			int best = 0;
			for (int i = 1; i < ncols; ++i) {
				if (counts[i] > counts[best]) best = i;
			}
			for (int y = y0; y < y1; ++y) {
				for (int x = x0; x < x1; ++x) {
					uint32_t* px = &out[(y - mc->cy) * mc->cw + (x - mc->cx)];
					if (is_key(keys, nk, *px)) *px = cols[best];
				}
			}
			continue;
		}
		bool changed = true;
		for (int pass = 0; pass < 16 && changed; ++pass) {
			changed = false;
			for (int y = y0; y < y1; ++y) {
				for (int x = x0; x < x1; ++x) {
					uint32_t* px = &out[(y - mc->cy) * mc->cw + (x - mc->cx)];
					if (!is_key(keys, nk, *px)) continue;
					uint32_t cands[8];
					int nc = 0;
					for (int dy = -1; dy <= 1; ++dy) {
						for (int dx = -1; dx <= 1; ++dx) {
							int u = x + dx - mc->cx, v = y + dy - mc->cy;
							if ((!dx && !dy) || u < 0 || v < 0 || u >= mc->cw || v >= mc->ch) continue;
							uint32_t c = out[v * mc->cw + u];
							if (!is_key(keys, nk, c)) cands[nc++] = c;
						}
					}
					if (nc < 2) continue; /* deep inside the letter: wait for the next pass */
					uint32_t rep = cands[0];
					int bestN = 0;
					for (int i = 0; i < nc; ++i) {
						int n = 0;
						for (int j = 0; j < nc; ++j) n += cands[j] == cands[i];
						if (n > bestN) bestN = n, rep = cands[i];
					}
					*px = rep;
					changed = true;
				}
			}
		}
	}
}

static uint32_t to_fb(uint32_t rgb) { /* 0xRRGGBB -> framebuffer 0xBBGGRR */
	return ((rgb >> 16) & 0xFF) | (rgb & 0xFF00) | ((rgb & 0xFF) << 16);
}

static void recolor(MapCapture* mc, uint32_t* out) {
	const MapProfile* p = mc->prof;
	for (int r = 0; r < 8 && p->recolor[r].w; ++r) {
		int x0 = IMAX(p->recolor[r].x, mc->cx), x1 = IMIN(p->recolor[r].x + p->recolor[r].w, mc->cx + mc->cw);
		int y0 = IMAX(p->recolor[r].y, mc->cy), y1 = IMIN(p->recolor[r].y + p->recolor[r].h, mc->cy + mc->ch);
		int n = IMIN(p->recolor[r].n, 16);
		for (int y = y0; y < y1; ++y) {
			for (int x = x0; x < x1; ++x) {
				uint32_t* px = &out[(y - mc->cy) * mc->cw + (x - mc->cx)];
				for (int i = 0; i < n; ++i) {
					if ((*px & 0xFFFFFF) == to_fb(p->recolor[r].from[i])) {
						*px = (*px & 0xFF000000) | to_fb(p->recolor[r].to[i]);
						break;
					}
				}
			}
		}
	}
}

static void paint_tab(MapCapture* mc, uint32_t* out) {
	const MapProfile* p = mc->prof;
	int h = p->tab.base - p->tab.top;
	int xa = IMIN(p->tab.x0 - h, p->tab.n0), xb = IMAX(p->tab.x1 + h, p->tab.n1);
	for (int x = xa; x <= xb; ++x) {
		int t;
		if (x >= p->tab.x0 && x <= p->tab.x1) t = p->tab.top;
		else if (x < p->tab.x0 && x >= p->tab.x0 - h) t = p->tab.top + (p->tab.x0 - x);
		else if (x > p->tab.x1 && x <= p->tab.x1 + h) t = p->tab.top + (x - p->tab.x1);
		else t = p->tab.base;
		if (t >= p->tab.base && (x < p->tab.n0 || x > p->tab.n1)) continue;
		if (x < mc->cx || x >= mc->cx + mc->cw) continue;
		for (int y = t; y <= p->tab.bottom; ++y) {
			if (y < mc->cy || y >= mc->cy + mc->ch) continue;
			int d = IMIN(y - t, p->tab.n - 1);
			uint32_t* px = &out[(y - mc->cy) * mc->cw + (x - mc->cx)];
			*px = (*px & 0xFF000000) | to_fb(p->tab.colors[d]);
		}
	}
}

static void patch_under(MapCapture* mc, uint32_t* out) {
	const MapProfile* p = mc->prof;
	for (int r = 0; r < 3 && p->underRect[r].x1; ++r) {
		int x0 = IMAX(p->underRect[r].x0, mc->cx), x1 = IMIN(p->underRect[r].x1, mc->cx + mc->cw - 1);
		int y0 = IMAX(p->underRect[r].y0, mc->cy), y1 = IMIN(p->underRect[r].y1, mc->cy + mc->ch - 1);
		for (int y = y0; y <= y1; ++y) {
			for (int x = x0; x <= x1; ++x) out[(y - mc->cy) * mc->cw + (x - mc->cx)] = mc->under[y * GBA_W + x];
		}
	}
}

/* Renders the current frame with only the profile's underLayers, then puts
 * the core back exactly as it was (layer switches apply on the state reload). */
static void grab_under(MapCapture* mc, Emu* s) {
	const MapProfile* p = mc->prof;
	if (!emu_state_save(s, mc->underState)) return;
	SpriteRule rules[8];
	int n = 0, base;
	while (n < 6 && p->captureHide[n].x1) rules[n] = p->captureHide[n], ++n;
	base = n;
	for (int i = 0; i < 2 && p->underHide[i].x1; ++i) rules[n++] = p->underHide[i];
	if (n > base) emu_hide_sprites(s, rules, n);
	emu_layers(s, p->underLayers);
	emu_state_load(s, mc->underState);
	emu_frame(s, 0);
	memcpy(mc->under, emu_fb(s), GBA_W * GBA_H * sizeof(uint32_t));
	emu_layers(s, 0x1F);
	if (n > base) emu_hide_sprites(s, rules, base);
	emu_state_load(s, mc->underState);
	mc->underValid = true;
}

static void crop(MapCapture* mc, const uint32_t* fb, uint32_t* out) {
	const MapProfile* p = mc->prof;
	for (int y = 0; y < mc->ch; ++y) {
		memcpy(&out[y * mc->cw], &fb[(mc->cy + y) * GBA_W + mc->cx], mc->cw * sizeof(uint32_t));
	}
	if (mc->clean && mc->underValid && !mc->onPageB) patch_under(mc, out);
	if (mc->clean && p->glyphs[0].w) remove_glyphs(mc, out);
	if (mc->clean && p->recolor[0].w) recolor(mc, out);
	if (mc->clean && p->tab.n && !mc->onPageB) paint_tab(mc, out);
	if (mc->clean && mc->onPageB && mc->mapTopValid) {
		for (int r = 0; r < 3 && p->pageBFromMap[r].x1; ++r) {
			for (int y = IMAX(p->pageBFromMap[r].y0, mc->cy); y <= IMIN(p->pageBFromMap[r].y1, mc->cy + mc->ch - 1); ++y) {
				for (int x = IMAX(p->pageBFromMap[r].x0, mc->cx); x <= IMIN(p->pageBFromMap[r].x1, mc->cx + mc->cw - 1); ++x) {
					size_t i = (size_t) (y - mc->cy) * mc->cw + (x - mc->cx);
					out[i] = mc->mapTop[i];
				}
			}
		}
	}
	if (!mc->tight || !p->masks[0].w) return;
	if (!mc->tileValid) find_tile(mc, fb);
	if (p->arrows[0].w) remove_arrows(mc, out);
	if (!mc->tileValid) return;
	int k = p->gridCell;
	for (int m = 0; m < 8 && p->masks[m].w; ++m) {
		for (int y = p->masks[m].y; y < p->masks[m].y + p->masks[m].h; ++y) {
			for (int x = p->masks[m].x; x < p->masks[m].x + p->masks[m].w; ++x) {
				if (x < mc->cx || y < mc->cy || x >= mc->cx + mc->cw || y >= mc->cy + mc->ch) continue;
				int ty = ((y - p->gridY) % k + k) % k, tx = ((x - p->gridX) % k + k) % k;
				out[(y - mc->cy) * mc->cw + (x - mc->cx)] = mc->tile[ty * k + tx];
			}
		}
	}
}

static int count_diff(const uint32_t* a, const uint32_t* b, size_t n, int limit) {
	int d = 0;
	for (size_t i = 0; i < n; ++i) {
		if (a[i] != b[i] && ++d > limit) {
			break;
		}
	}
	return d;
}

/* A frame of the shadow core, drawn only if its picture is looked at after. */
static void frame_if(Emu* s, uint32_t keys, bool drawn) {
	if (drawn) emu_frame(s, keys);
	else emu_frame_blind(s, keys);
}

static bool map_up(const MapProfile* p, Emu* s) {
	return memprobes_match(p->mem, 4, s) && screen_matches(p, emu_fb(s));
}
/* want: a pause page's probes; the second page's frame isn't the map's, so its RAM value says it's up; the first
 * page is the map, which has to look like it too (the pause just opened says it's on the map before it's drawn: MZM-6) */
static bool page_up(const MapProfile* p, Emu* s, const MemProbe* want) {
	if (want == p->pageA) return memprobes_match(want, 2, s) && map_up(p, s);
	return want ? memprobes_match(p->mem, 4, s) && memprobes_match(want, 2, s) : map_up(p, s);
}

static bool grab_rate(MapCapture* mc, const void* state);

/* sprites up in this frame's OAM (not switched off, on the screen's rows) */
static int oam_shown(Emu* s) {
	uint16_t oam[512];
	emu_oam_read(s, oam);
	int n = 0;
	for (int i = 0; i < 128; ++i) {
		uint16_t a0 = oam[i * 4];
		if ((a0 & 0x0300) == 0x0200) continue; /* (off) */
		int y = a0 & 0xFF;
		if (y >= 160 && y < 192) continue; /* (below the screen, not wrapped round) */
		++n;
	}
	return n;
}

/* Summed brightness of a frame (fast, for comparing fade levels). */
static long frame_luma(const uint32_t* px, size_t n) {
	long sum = 0;
	for (size_t i = 0; i < n; i += 3) sum += (px[i] & 0xFF) + ((px[i] >> 8) & 0xFF) * 2 + ((px[i] >> 16) & 0xFF);
	return sum + 1;
}
static void place_rate(MapCapture* mc);

static const char* do_capture_(MapCapture* mc, const void* state);
/* The bench's sums: finished captures plus the one running so far, so a capture that outlasts a bench window is shared
 * out over the windows it ran in (the game thread reads; it also owns mc). */
static pthread_mutex_t workLock = PTHREAD_MUTEX_INITIALIZER;
static struct {
	uint32_t us, frames, since;
	MapCapture* mc;
	unsigned long f0;
} work;

static uint32_t clock_us(const struct timespec* t) {
	return (uint32_t) t->tv_sec * 1000000u + (uint32_t) (t->tv_nsec / 1000);
}

void mapcap_work_totals(uint32_t* us, uint32_t* frames) {
	struct timespec t;
	pthread_mutex_lock(&workLock);
	clock_gettime(CLOCK_MONOTONIC, &t); /* (inside the lock: a total never reads more than its capture's end gives) */
	*us = work.us;
	*frames = work.frames;
	if (work.mc) {
		*us += clock_us(&t) - work.since;
		*frames += (uint32_t) (__atomic_load_n(&work.mc->shadow.frames, __ATOMIC_RELAXED) - work.f0);
	}
	pthread_mutex_unlock(&workLock);
}
/* MapProfile.mapBack: whether two views have much the same colours in much the same amounts */
static bool back_alike(const uint32_t* a, const uint32_t* b) {
	static uint16_t n[2][512]; /* (one capture at a time) */
	memset(n, 0, sizeof(n));
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		++n[0][(a[i] >> 5 & 7) | (a[i] >> 13 & 7) << 3 | (a[i] >> 21 & 7) << 6];
		++n[1][(b[i] >> 5 & 7) | (b[i] >> 13 & 7) << 3 | (b[i] >> 21 & 7) << 6];
	}
	int same = 0;
	for (int i = 0; i < 512; ++i) same += n[0][i] < n[1][i] ? n[0][i] : n[1][i];
	return same > GBA_W * GBA_H / 2;
}

static long back_luma(const uint32_t* px) {
	long sum = 0;
	for (int i = 0; i < GBA_W * GBA_H; ++i) sum += (long) ((px[i] & 0xFF) + (px[i] >> 8 & 0xFF) + (px[i] >> 16 & 0xFF));
	return sum;
}

/* MapProfile.mapBack: the pictures just captured, from `state`, laid on the backdrop */
static void map_back(MapCapture* mc, const void* state) {
	const MapProfile* p = mc->prof;
	Emu* s = &mc->shadow;
	if (mc->cropPixels != (size_t) GBA_W * GBA_H || mc->cancel) return;
	if (!mc->back && !(mc->back = calloc((size_t) GBA_W * GBA_H, sizeof(uint32_t)))) return;
	if (!emu_state_load(s, state)) return;
	bool on = !p->mapBack.when[0].addr || memprobes_match(p->mapBack.when, 2, s);
	if (on) {
		uint32_t sig = 2166136261u;
		for (int i = 0; i < 2 && p->mapBack.place[i].addr; ++i) sig = (sig ^ (memprobe_read(s, &p->mapBack.place[i]) & p->mapBack.place[i].mask)) * 16777619u;
		const bool keep = p->mapBack.keepIf.addr && memprobes_match(&p->mapBack.keepIf, 1, s);
		if (!keep && (!mc->backTakes || sig != mc->backSig || mc->backTakes < 2 || p->mapBack.alike)) {
			emu_layers(s, p->mapBack.layers & 0xF);
			emu_write16(s, 0x04000000, emu_read16(s, 0x04000000)); /* (the renderer takes them at DISPCNT's next write) */
			emu_frame(s, 0);
			if (mc->cancel) on = false;
			else {
				const uint32_t* fb = emu_fb(s);
				const long lit = back_luma(fb);
				const bool other = !mc->backTakes || sig != mc->backSig || (p->mapBack.alike && !back_alike(mc->back, fb));
				/* (the first can be from a place still fading in: the second, if it's brighter) */
				if (lit > (long) GBA_W * GBA_H * 8 && (other || (mc->backTakes < 2 && lit > back_luma(mc->back) * 5 / 4))) {
					for (int i = 0; i < GBA_W * GBA_H; ++i) mc->back[i] = fb[i] | 0xFF000000u;
					mc->backTakes = other ? 1 : 2, mc->backSig = sig;
				} else if (!other) {
					mc->backTakes = 2;
				}
			}
			emu_layers(s, p->captureLayers ? (p->captureLayers & 0xF) | 0x10 : 0x1F);
			emu_write16(s, 0x04000000, emu_read16(s, 0x04000000));
		}
		on = on && mc->backTakes && sig == mc->backSig;
	}
	const unsigned dim = (unsigned) (p->mapBack.dim * 256 + 50) / 100;
	for (int k = 0; k < mc->workFrames; ++k) {
		uint32_t* o = mc->work[k];
		const int d = p->mapBack.down;
		if (d > 0) {
			memmove(o + d * GBA_W, o, (size_t) (GBA_H - d) * GBA_W * sizeof(uint32_t));
			for (int i = 0; i < d * GBA_W; ++i) o[i] = 0xFF000000u;
		}
		if (!on) continue;
		static uint8_t lit[GBA_W * GBA_H];
		for (int i = 0; i < GBA_W * GBA_H; ++i) lit[i] = (o[i] & 0xFFFFFF) != 0;
		for (int y = 0; y < GBA_H; ++y) {
			for (int x = 0; x < GBA_W; ++x) {
				const int i = y * GBA_W + x;
				if (lit[i]) continue;
				bool by = false;
				for (int yy = y > 0 ? y - 1 : 0; yy <= y + 1 && yy < GBA_H && !by; ++yy) {
					for (int xx = x > 0 ? x - 1 : 0; xx <= x + 1 && xx < GBA_W && !by; ++xx) by = lit[yy * GBA_W + xx];
				}
				if (by) continue;
				uint32_t r = mc->back[i] & 0xFF, g = mc->back[i] >> 8 & 0xFF, b = mc->back[i] >> 16 & 0xFF;
				if (p->mapBack.grey) r = g = b = (r * 77 + g * 150 + b * 29) >> 8;
				o[i] = 0xFF000000u | (b * dim >> 8) << 16 | (g * dim >> 8) << 8 | (r * dim >> 8);
			}
		}
	}
}

const uint32_t* mapcap_back(MapCapture* mc, uint32_t* sig) {
	if (!mc || !mc->backTakes || mapcap_busy(mc)) return NULL;
	*sig = mc->backSig;
	return mc->back;
}

void mapcap_back_set(MapCapture* mc, const void* px, uint32_t sig) {
	if (!mc || !mc->prof->mapBack.dim || mapcap_busy(mc)) return;
	if (!mc->back && !(mc->back = malloc((size_t) GBA_W * GBA_H * sizeof(uint32_t)))) return;
	memcpy(mc->back, px, (size_t) GBA_W * GBA_H * sizeof(uint32_t));
	mc->backSig = sig, mc->backTakes = 2;
}

/* A capture, timed for GBADS_DEBUG: how long, how many of the shadow
 * core's frames */
static const char* do_capture(MapCapture* mc, const void* state) {
	static int dbg = -1;
	if (dbg < 0) dbg = getenv("GBADS_DEBUG") != NULL;
	struct timespec t0, t1;
	unsigned long f0 = mc->shadow.frames, b0 = mc->shadow.blindFrames;
	pthread_mutex_lock(&workLock);
	clock_gettime(CLOCK_MONOTONIC, &t0);
	work.since = clock_us(&t0), work.f0 = f0, work.mc = mc;
	pthread_mutex_unlock(&workLock);
	const char* err = do_capture_(mc, state);
	if (!err && mc->prof->mapBack.dim) map_back(mc, state);
	pthread_mutex_lock(&workLock);
	clock_gettime(CLOCK_MONOTONIC, &t1);
	work.us += clock_us(&t1) - clock_us(&t0), work.frames += (uint32_t) (mc->shadow.frames - f0), work.mc = NULL;
	pthread_mutex_unlock(&workLock);
	if (traceOn) {
		double ms = (t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6;
		TRACE_ADD("mapcap.capture_ms", ms);
		TRACE_ADD("mapcap.capture_frames", (double) (mc->shadow.frames - f0));
		if (mc->cancel) TRACE_ADD("mapcap.called_off", 1);
		if (ms > 400) trace("mapcap: a capture took %.0f ms (%lu frames of the hidden copy)%s", ms, mc->shadow.frames - f0, mc->cancel ? ", called off" : "");
	}
	if (dbg) fprintf(stderr, "capture: %.0f ms, %lu frames (%lu drawn)%s%s\n", (t1.tv_sec - t0.tv_sec) * 1e3 + (t1.tv_nsec - t0.tv_nsec) / 1e6,
	                 mc->shadow.frames - f0, (mc->shadow.frames - f0) - (mc->shadow.blindFrames - b0),
	                 mc->cancel ? ", called off" : err ? ": " : "", mc->cancel ? "" : err ? err : "");
	return err;
}
/* Runs the shadow core from `state`; returns NULL on success or a reason.
 * Fills mc->work[0..workFrames). */
static const char* do_capture_(MapCapture* mc, const void* state) {
	const MapProfile* p = mc->prof;
	Emu* s = &mc->shadow;
	size_t n = mc->cropPixels;
	mc->workFrames = 0;
	mc->workPages = false;
	mc->tileValid = false;
	mc->underValid = false;
	if (p->composePages) {
		int nf = MAP_MAX_FRAMES, step = 1;
		const char* err = p->composePages(s, state, mc->work, &nf, &step, mc->cw, mc->ch);
		mc->workFrames = err ? 0 : nf < 1 ? 1 : nf > MAP_MAX_FRAMES ? MAP_MAX_FRAMES : nf;
		mc->workStep = step < 1 ? 1 : step;
		mc->workPages = (p->pages || p->views) && mc->workFrames > 1;
		return err;
	}
	if (p->compose) {
		const char* err = p->compose(s, state, mc->work[0], mc->cw, mc->ch);
		mc->workFrames = err ? 0 : 1;
		mc->workStep = 1;
		mc->workPages = false;
		return err;
	}
	if (p->pageBHideLayers) emu_layers(s, 0x1F); /* (every layer again: the page isn't known yet) */
	if (!emu_state_load(s, state)) {
		return "state load failed";
	}
	/* If the screen already passes as "the map" before we press anything,
	 * the probes can't tell it apart from whatever is showing (or the player
	 * has the map open themselves). Either way, don't trust a capture. */
	emu_frame(s, 0);
	/* paused on one page: capture the other (MF-6) */
	const bool onA = p->pageA[0].addr && memprobes_match(p->pageA, 2, s);
	const bool onB = p->pageB[0].addr && memprobes_match(p->pageB, 2, s);
	const MemProbe* wantPage = onA ? p->pageB : onB ? p->pageA : NULL;
	/* in play, the toggle's other view (GEN-14, ONPRESS): the second page, opened from the first (MF-7, MZM-7) */
	const bool altPage = !wantPage && p->onPress && !p->altHere && p->pageB[0].addr && mapcap_alt_view();
	mc->onPageB = false;
	if (!wantPage && map_up(p, s)) {
		return "screen already looks like the map";
	}
	if (mc->playForget) {
		mc->playForget = false;
		free(mc->playState);
		free(mc->playOld);
		mc->playState = mc->playOld = NULL;
	}
	const bool inPlay = p->pageA[0].addr && !wantPage && memprobes_match(p->live, 4, s);
	if (inPlay) mc->noFlip = false;
	if (onA && !mc->noFlip) {
		/* the pause just opened: its map drawn and the page button taken before it's pressed (MZM-6) */
		int g = 0;
		while (g < 90 && !page_up(p, s, p->pageA)) emu_frame_blind(s, 0), ++g;
		/* (the game opened it on another page itself, the Status of an item found, saying it's on the map for its
		 * first frames only: the map from before stays up. A briefing still says it's on the map, and goes on: MF-6) */
		if (g >= 90 && !memprobes_match(p->pageA, 2, s)) return "the pause didn't open on the map";
		if (g < 90) for (g = 0; g < 40; ++g) emu_frame_blind(s, 0);
	}
	if (p->openPoke.addr && !wantPage) emu_write8(s, p->openPoke.addr, p->openPoke.value);
	/* (openAlt: the game's other way to the map, from where it's asked for) */
	const MacroStep* open = onA ? p->toB : onB ? p->toA :
	                        p->openAlt[0].frames && memprobes_match(p->openAltIf, 2, s) ? p->openAlt : p->open;
	/* (the button presses and the waits on memory aren't looked at: they run without drawing) */
	for (int i = 0; i < 8 && open[i].frames; ++i) {
		for (int f = 0; f < open[i].frames; ++f) {
			emu_frame_blind(s, open[i].keys);
		}
	}
	if (altPage) {
		/* the pause up on its first page, then its button to the second (the pause still opening takes none) */
		int g = 0;
		while (g < 90 && !memprobes_match(p->pageA, 2, s)) emu_frame_blind(s, 0), ++g;
		if (g >= 90) return "pause screen did not open";
		for (g = 0; g < 40; ++g) emu_frame_blind(s, 0);
		for (int i = 0; i < 2 && p->toB[i].frames; ++i) {
			for (int f = 0; f < p->toB[i].frames; ++f) emu_frame_blind(s, p->toB[i].keys);
		}
		g = 0;
		while (g < 90 && !page_up(p, s, p->pageB)) emu_frame_blind(s, 0), ++g;
		if (g >= 90) return "no other page here";
		wantPage = p->pageB;
	}
	mc->onPageB = wantPage && wantPage == p->pageB;
	if (mc->onPageB && p->pageBHideLayers) {
		emu_layers(s, 0x1F & ~p->pageBHideLayers);
		emu_write16(s, 0x04000000, emu_read16(s, 0x04000000)); /* (the renderer takes it at DISPCNT's next write) */
	}
	if (wantPage && !altPage) {
		/* the game turns the page, or doesn't (a briefing shows the map but takes no R): then the
		 * page is taken from a recent state in play (the last may be from as the briefing began) */
		int g = 0;
		while (!mc->noFlip && g < 90 && !page_up(p, s, wantPage)) emu_frame(s, 0), ++g;
		if (mc->noFlip || g >= 90) {
			bool got = false;
			void* cand[2] = { mc->playState, mc->playOld };
			for (int c = 0; c < 2 && !got; ++c) {
				if (!cand[c] || !emu_state_load(s, cand[c])) continue;
				emu_frame(s, 0);
				for (int i = 0; i < 8 && p->open[i].frames; ++i) {
					for (int f = 0; f < p->open[i].frames; ++f) emu_frame(s, p->open[i].keys);
				}
				for (g = 0; g < 90 && !memprobes_match(p->pageA, 2, s); ++g) emu_frame(s, 0);
				if (g >= 90) continue;
				if (wantPage == p->pageB) {
					for (g = 0; g < 40; ++g) emu_frame(s, 0); /* (the pause still opening takes no R) */
					for (int i = 0; i < 2 && p->toB[i].frames; ++i) {
						for (int f = 0; f < p->toB[i].frames; ++f) emu_frame(s, p->toB[i].keys);
					}
					for (g = 0; g < 90 && !memprobes_match(p->pageB, 2, s); ++g) emu_frame(s, 0);
					if (g >= 90) continue;
				}
				got = true;
			}
			mc->noFlip = got;
			if (!got) return "no other page here";
		}
	}
	if (mc->onPageB && p->pageBWait) {
		/* (what the page draws in as it opens, blinking: over before it's taken) */
		int g = 0;
		while (g < 90 && !page_up(p, s, p->pageB)) emu_frame_blind(s, 0), ++g;
		for (g = 0; g < p->pageBWait; ++g) emu_frame_blind(s, 0);
	}
	if (p->open2[0].frames) {
		int limit = p->openWithin ? p->openWithin : p->settleMax;
		int g = 0;
		while (g < limit && !memprobes_match(p->mem, 4, s)) emu_frame_blind(s, 0), ++g;
		if (g >= limit) return "map button did nothing";
		if (memprobes_match(p->open2If, 2, s)) {
			for (int f = 0; f < p->open2Delay; ++f) emu_frame_blind(s, 0);
			for (int i = 0; i < 4 && p->open2[i].frames; ++i) {
				for (int f = 0; f < p->open2[i].frames; ++f) emu_frame_blind(s, p->open2[i].keys);
			}
		}
	}
	int stable = 0;
	bool havePrev = false;
	bool everUp = false;
	int f, presses = 1, base = 0;
	for (f = 0; f < p->settleMax; ++f) {
		if (p->captureLayers) emu_write16(s, 0x05000000, p->captureBack); /* black (or the profile's colour) behind the layers shown */
		emu_frame(s, 0);
		if (!everUp && p->openWithin && f - base >= p->openWithin) {
			if (presses < p->openTries) {
				/* ignored for now: press it again */
				for (int i = 0; i < 8 && open[i].frames; ++i) {
					for (int g = 0; g < open[i].frames; ++g) emu_frame_blind(s, open[i].keys);
				}
				++presses, base = f;
				continue;
			}
			return "map button did nothing"; /* quick: no map available here */
		}
		if (!page_up(p, s, wantPage)) {
			stable = 0;
			havePrev = false;
			continue;
		}
		everUp = true;
		crop(mc, emu_fb(s), mc->work[0]);
		if (havePrev && count_diff(mc->prev, mc->work[0], n, p->maxDiff) <= p->maxDiff) {
			if (++stable >= p->stableFrames) {
				break;
			}
		} else {
			stable = 0;
		}
		memcpy(mc->prev, mc->work[0], n * sizeof(uint32_t));
		havePrev = true;
	}
	if (f >= p->settleMax) {
		return everUp ? "map screen never settled" : "map screen did not appear";
	}
	if (p->flicker) {
		/* (the frame with more sprites up: the next one, or the one after, back on this one's beat) */
		int now = oam_shown(s);
		emu_frame(s, 0);
		if (oam_shown(s) < now) emu_frame(s, 0);
		if (!page_up(p, s, wantPage)) return "map screen never settled";
		crop(mc, emu_fb(s), mc->work[0]);
	}
	if (mc->clean && p->underRect[0].x1 && !mc->onPageB) {
		grab_under(mc, s);
		if (mc->underValid) patch_under(mc, mc->work[0]);
	}
	mc->workFrames = 1;
	int want = p->animFrames > MAP_ANIM_FRAMES ? MAP_ANIM_FRAMES : p->animFrames;
	int step = p->animStep;
	/* (fewer frames than the profile's: spread over the same time) */
	if (p->animFrames > want && want > 0) step = (p->animFrames * p->animStep + want - 1) / want;
	if (mc->still && p->animCycle > want * step) {
		want = MAP_ANIM_FRAMES;
		step = (p->animCycle + want - 1) / want;
	}
	mc->workStep = step;
	mc->workPages = false; /* (blinking markers) */
	bool animated = false;
	for (int i = 1; i < want; ++i) {
		for (int k = 0; k < step; ++k) frame_if(s, 0, k == step - 1);
		if (!page_up(p, s, wantPage)) {
			break;
		}
		crop(mc, emu_fb(s), mc->work[i]);
		if (memcmp(mc->work[i], mc->work[0], n * sizeof(uint32_t))) {
			animated = true;
		}
		mc->workFrames = i + 1;
	}
	if (!animated) {
		mc->workFrames = 1;
	}
	/* A fade still in progress isn't animation: drop leading frames whose
	 * brightness differs from the last one by more than 3% of full scale
	 * (a blinking marker changes far less). */
	if (mc->workFrames > 1) {
		long last = frame_luma(mc->work[mc->workFrames - 1], n);
		long full = (long) ((n + 2) / 3) * 1020; /* every sampled pixel white */
		int skip = 0;
		while (skip < mc->workFrames - 1 && labs(frame_luma(mc->work[skip], n) - last) * 100 > full * 3) ++skip;
		if (skip) {
			for (int i = skip; i < mc->workFrames; ++i) memcpy(mc->work[i - skip], mc->work[i], n * sizeof(uint32_t));
			mc->workFrames -= skip;
		}
	}
	if (p->rate.w) {
		/* refresh the label when the map gained pixels (a new room, or the
		 * marker moved to another one), and now and then regardless */
		int grown = 0;
		if (mc->rateValid) {
			for (size_t i = 0; i < n && grown < 4; ++i) {
				grown += (mc->rateRef[i] & 0xFFFFFF) != (mc->work[0][i] & 0xFFFFFF) &&
				         (mc->rateRef[i] & 0xFFFFFF) == (to_fb(p->bgColor) & 0xFFFFFF);
			}
		}
		if (!mc->rateValid || grown >= 4 || ++mc->captures % 8 == 0) {
			if (grab_rate(mc, state)) {
				mc->rateValid = true;
				memcpy(mc->rateRef, mc->work[0], n * sizeof(uint32_t));
			}
		}
		if (mc->rateValid) place_rate(mc);
	}
	if (mc->mapTop && !mc->onPageB) memcpy(mc->mapTop, mc->work[0], n * sizeof(uint32_t)), mc->mapTopValid = true;
	if (inPlay) {
		/* (only now, with the pause seen to open there: walking onto a Navigation Room's console the game is
		 * in play but takes no START, and two tries there would leave a briefing nothing to go by, MF-6) */
		void* t = mc->playOld ? mc->playOld : malloc(mc->stateSize);
		if (t) {
			mc->playOld = mc->playState;
			mc->playState = t;
			memcpy(t, state, mc->stateSize);
		}
	}
	return NULL;
}

/* Opens the pause screen in the shadow core and copies the rate label. */
static bool grab_rate(MapCapture* mc, const void* state) {
	const MapProfile* p = mc->prof;
	Emu* s = &mc->shadow;
	int w = p->rate.w, h = p->rate.h;
	if ((w + 2) * (h + 2) > 256 * 16 || !emu_state_load(s, state)) return false;
	/* (only the last frame is looked at: the others run without drawing) */
	int left = 1 + p->rate.wait;
	for (int i = 0; i < 4 && p->rate.open[i].frames; ++i) left += p->rate.open[i].frames;
	frame_if(s, 0, --left == 0);
	for (int i = 0; i < 4 && p->rate.open[i].frames; ++i) {
		for (int f = 0; f < p->rate.open[i].frames; ++f) frame_if(s, p->rate.open[i].keys, --left == 0);
	}
	for (int f = 0; f < p->rate.wait; ++f) frame_if(s, 0, --left == 0);
	uint32_t text = to_fb(p->rate.text);
	/* the digits, plus a 1-pixel outline in the map's background colour */
	int count = 0;
	uint32_t bg = 0xFF000000 | to_fb(p->bgColor);
	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			mc->rateMask[y * w + x] = false;
			if ((emu_fb(s)[(p->rate.y + y) * GBA_W + p->rate.x + x] & 0xFFFFFF) == text) ++count;
		}
	}
	if (count < 12) return false; /* the pause screen didn't come up */
	/* stored with a 1px border all round for the outline */
	int bw = w + 2, bh = h + 2;
	for (int y = 0; y < bh; ++y) {
		for (int x = 0; x < bw; ++x) {
			bool isText = false, nearText = false;
			for (int dy = -1; dy <= 1; ++dy) {
				for (int dx = -1; dx <= 1; ++dx) {
					int u = x - 1 + dx, v = y - 1 + dy;
					if (u < 0 || v < 0 || u >= w || v >= h) continue;
					bool t = (emu_fb(s)[(p->rate.y + v) * GBA_W + p->rate.x + u] & 0xFFFFFF) == text;
					if (t && !dx && !dy) isText = true;
					if (t) nearText = true;
				}
			}
			mc->rateBuf[y * bw + x] = isText ? (0xFF000000 | text) : bg;
			mc->rateMask[y * bw + x] = nearText;
		}
	}
	return true;
}

/* Puts the rate label into every captured frame, in the first corner that
 * has no rooms (or the emptiest one). */
static void place_rate(MapCapture* mc) {
	const MapProfile* p = mc->prof;
	int w = p->rate.w + 2, h = p->rate.h + 2; /* with the outline */
	if (w + 2 > mc->cw || h + 4 > mc->ch) return;
	int ys[2] = { 1, mc->ch - h - 1 };
	int x0 = mc->cw - w - 1;
	uint32_t bg = to_fb(p->bgColor) & 0xFFFFFF;
	int best = 0, bestCount = 1 << 30;
	for (int c = 0; c < 2; ++c) {
		int count = 0;
		for (int y = ys[c]; y < ys[c] + h; ++y) {
			for (int x = x0; x < x0 + w; ++x) {
				if ((mc->work[0][y * mc->cw + x] & 0xFFFFFF) != bg) ++count;
			}
		}
		if (count < bestCount) bestCount = count, best = c;
		if (!count) break;
	}
	int y0 = ys[best];
	for (int i = 0; i < mc->workFrames; ++i) {
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				if (mc->rateMask[y * w + x]) mc->work[i][(y0 + y) * mc->cw + x0 + x] = mc->rateBuf[y * w + x];
			}
		}
	}
}

static void publish(MapCapture* mc, const char* err);

static void* worker(void* arg) {
	MapCapture* mc = arg;
	trace_thread("gbads-mapcap");
	/* the live game (and its audio) gets the CPU first */
#if !defined(__wasi__) && !defined(_WIN32) && !defined(__APPLE__) /* (a thread of its own: Linux; macOS and Windows keep the default) */
	setpriority(PRIO_PROCESS, (id_t) syscall(SYS_gettid), 10);
#endif
#if defined(__ANDROID__) && !defined(GBADS_LIBRETRO)
	android_pin_worker_thread("map capture");
#endif
#ifdef __3DS__
	host_capture_thread_lower();
#endif
	pthread_mutex_lock(&mc->lock);
	while (mc->running) {
		if (!mc->pending) {
			pthread_cond_wait(&mc->cond, &mc->lock);
			continue;
		}
		/* (busy first: the game thread reads pending and then busy without the lock, and must never see both clear) */
		__atomic_store_n(&mc->busy, true, __ATOMIC_SEQ_CST);
		__atomic_store_n(&mc->pending, false, __ATOMIC_SEQ_CST);
		pthread_mutex_unlock(&mc->lock);

		const char* err = do_capture(mc, mc->snapshot);

		pthread_mutex_lock(&mc->lock);
		/* (called off: a newer one's wanted; neither a result nor a failure) */
		if (!mc->cancel) publish(mc, err);
		mc->cancel = false;
		__atomic_store_n(&mc->busy, false, __ATOMIC_SEQ_CST);
	}
	pthread_mutex_unlock(&mc->lock);
	return NULL;
}

/* A capture's result, for mapcap_poll (lock held). */
static void publish(MapCapture* mc, const char* err) {
	size_t n = mc->cropPixels;
	/* (the game thread reads failures, then lastError, without the lock) */
	__atomic_store_n(&mc->lastError, err, __ATOMIC_RELEASE);
	__atomic_store_n(&mc->failures, err ? mc->failures + 1 : 0, __ATOMIC_RELEASE);
	if (err) return;
	for (int i = 0; i < mc->workFrames; ++i) {
		memcpy(mc->published[i], mc->work[i], n * sizeof(uint32_t));
	}
	mc->pubFrames = mc->workFrames;
	mc->pubStep = mc->workStep;
	mc->pubPages = mc->workPages;
	__atomic_store_n(&mc->serial, mc->serial + 1, __ATOMIC_RELEASE);
}

static MapCapture* lender; /* the last one made: the game's */

bool mapcap_lends(void) {
#ifdef GBADS_ARMGBA
	return lender != NULL;
#else
	return false;
#endif
}
Emu* mapcap_lend(void) {
	MapCapture* mc = mapcap_lends() ? lender : NULL;
	if (!mc || pthread_mutex_trylock(&mc->lock) != 0) return NULL;
	bool ok = !mc->busy && !mc->pending && !__atomic_load_n(&mc->lent, __ATOMIC_ACQUIRE);
	if (ok) mc->lent = true;
	pthread_mutex_unlock(&mc->lock);
	return ok ? &mc->shadow : NULL;
}
void mapcap_lend_end(void) {
	if (lender) __atomic_store_n(&lender->lent, false, __ATOMIC_RELEASE);
}

MapCapture* mapcap_create(const char* romPath, const char* gameCode, bool tight) {
	const MapProfile* p = profile_find(gameCode);
	if (!p || p->logoOnly) {
		return NULL;
	}
	MapCapture* mc = calloc(1, sizeof(*mc));
	if (!mc) return NULL;
	mc->prof = p;
	memprobe_virtual = p->virt;
	if (!emu_open(&mc->shadow, romPath, NULL, false)) {
		free(mc);
		return NULL;
	}
	pthread_mutex_init(&mc->lock, NULL);
	pthread_cond_init(&mc->cond, NULL);
	mc->shadow.cancel = &mc->cancel;
	mc->stateSize = emu_state_size(&mc->shadow);
	mc->snapshot = malloc(mc->stateSize);
	mc->tight = tight && p->tight_w > 0;
	mc->clean = tight;
	if ((mc->clean || p->captureLayers) && p->captureHide[0].x1) {
		int n = 0;
		while (n < 6 && p->captureHide[n].x1) ++n;
		emu_hide_sprites(&mc->shadow, p->captureHide, n);
	}
	if (p->captureKeep[0].x1) {
		int n = 0;
		while (n < 12 && p->captureKeep[n].x1) ++n;
		emu_keep_sprites(&mc->shadow, p->captureKeep, n);
	}
	if (p->captureLayers) emu_layers(&mc->shadow, (p->captureLayers & 0xF) | 0x10);
	if (mc->tight) {
		mc->cx = p->tight_x, mc->cy = p->tight_y, mc->cw = p->tight_w, mc->ch = p->tight_h;
	} else {
		mc->cx = p->crop_x, mc->cy = p->crop_y, mc->cw = p->crop_w, mc->ch = p->crop_h;
	}
	mc->cropPixels = (size_t) mc->cw * mc->ch;
	for (int i = 0; i < MAP_MAX_FRAMES; ++i) {
		mc->work[i] = calloc(mc->cropPixels, sizeof(uint32_t));
		mc->published[i] = calloc(mc->cropPixels, sizeof(uint32_t));
	}
	mc->prev = calloc(mc->cropPixels, sizeof(uint32_t));
	if (mc->clean && p->underRect[0].x1) {
		mc->under = calloc((size_t) GBA_W * GBA_H, sizeof(uint32_t));
		mc->underState = malloc(mc->stateSize);
	}
	mc->rateRef = calloc(mc->cropPixels, sizeof(uint32_t));
	if (p->pageBFromMap[0].x1) mc->mapTop = calloc(mc->cropPixels, sizeof(uint32_t));
	bool ok = mc->snapshot && mc->prev && mc->rateRef;
	for (int i = 0; i < MAP_MAX_FRAMES; ++i) ok &= mc->work[i] && mc->published[i];
	if (mc->clean && p->underRect[0].x1) ok &= mc->under && mc->underState;
	if (!ok) {
		mapcap_destroy(mc);
		return NULL;
	}
	lender = mc;
#ifdef __wasi__
	snprintf(webRom, sizeof(webRom), "%s", romPath);
	snprintf(webCode, sizeof(webCode), "%s", gameCode);
	webTight = tight;
#endif
	return mc;
}

/* emu_sync_work (the regression tests' GBADS_SYNC=1, a core's choice):
 * captures run in mapcap_request, the game waiting for them, as in the web
 * build, so every run gives the same pictures at the same frames. */
static void start_thread(MapCapture* mc) {
	if (emu_sync_work()) mc->noThread = true;
	if (!mc->running && !mc->noThread) {
		mc->running = true;
#ifdef __3DS__
		host_next_thread_core(host_capture_core());
		host_next_thread_name("hidden copy");
#endif
		if (pthread_create(&mc->thread, NULL, worker, mc) != 0) mc->running = false, mc->noThread = true;
	}
}

void mapcap_destroy(MapCapture* mc) {
	if (!mc) {
		return;
	}
	if (lender == mc) lender = NULL;
#ifdef __wasi__
	if (webLive == mc) webLive = NULL;
#endif
	if (mc->running) {
		trace("mapcap: stopping the capture thread%s", mc->busy ? " (a capture is running: called off)" : "");
		pthread_mutex_lock(&mc->lock);
		mc->running = false;
		if (mc->busy) mc->cancel = true; /* (closing: a capture running isn't waited for: some take seconds) */
		pthread_cond_signal(&mc->cond);
		pthread_mutex_unlock(&mc->lock);
		pthread_join(mc->thread, NULL);
	}
	emu_close(&mc->shadow);
	for (int i = 0; i < MAP_MAX_FRAMES; ++i) {
		free(mc->work[i]);
		free(mc->published[i]);
	}
	free(mc->prev);
	free(mc->under);
	free(mc->back);
	free(mc->underState);
	free(mc->rateRef);
	free(mc->mapTop);
	free(mc->snapshot);
	free(mc->playState);
	free(mc->playOld);
	pthread_mutex_destroy(&mc->lock);
	pthread_cond_destroy(&mc->cond);
	free(mc);
}

const char* mapcap_title(MapCapture* mc) {
	return mc->prof->title;
}

void mapcap_size(MapCapture* mc, int* w, int* h) {
	*w = mc->cw;
	*h = mc->ch;
}

MapResult mapcap_capture_sync(MapCapture* mc, Emu* live) {
	MapResult r;
	memset(&r, 0, sizeof(r));
	if (!emu_state_save(live, mc->snapshot)) {
		r.why = "state save failed";
		return r;
	}
	r.why = do_capture(mc, mc->snapshot);
	r.ok = !r.why;
	r.w = mc->cw;
	r.h = mc->ch;
	r.nFrames = mc->workFrames;
	r.frameStep = mc->workStep;
	r.pages = mc->workPages;
	for (int i = 0; i < MAP_MAX_FRAMES; ++i) {
		r.frames[i] = mc->work[i];
	}
	r.pixels = r.frames[0];
	return r;
}

#ifdef __wasi__
/* The web player runs captures in a second copy of the app, in a worker of
 * its own (web/player/worker.js, started with GBADS_CAPTURE_SERVE): the
 * game here goes on while it works, as it does beside a capture thread on a
 * device. Without the page asking for that (State Saver's tab), captures
 * run in mapcap_request, the game waiting for them. Live side: a request
 * leaves the snapshot for the page (web_capture_job), which hands the result
 * back (web_capture_deliver); cancelling only forgets the job. */
static uint8_t* webInbox;
static size_t webInboxLen;
static char webErr[160];

/* On (the page has a capture worker) or off (it hasn't, or it failed: a job
 * it had is let go, and captures run here again). */
__attribute__((export_name("web_capture_offload"))) void web_capture_offload(int on) {
	webOffload = on;
	if (!on && webLive) webLive->busy = webLive->pending = false, webLive->webWant = 0;
}

/* A capture to run, if one's waiting: its number (0: none), and in info the
 * snapshot (pointer, size), Map Animations off (still), and what the worker
 * starts with: the ROM's path, the game's code and the tight crop. */
__attribute__((export_name("web_capture_job"))) uint32_t web_capture_job(uint32_t* info) {
	MapCapture* mc = webLive;
	if (!webOffload || !mc || !mc->pending) return 0;
	mc->pending = false;
	info[0] = (uint32_t) (uintptr_t) mc->snapshot;
	info[1] = (uint32_t) mc->stateSize;
	info[2] = mc->still;
	info[3] = (uint32_t) (uintptr_t) webRom;
	info[4] = (uint32_t) (uintptr_t) webCode;
	info[5] = webTight;
	return mc->webWant;
}

/* Room for a result: its frames one after another, then the grid cell
 * (16 x 16), then an error's text. */
__attribute__((export_name("web_capture_inbox"))) void* web_capture_inbox(size_t n) {
	if (n > webInboxLen) {
		free(webInbox);
		webInbox = malloc(n);
		webInboxLen = webInbox ? n : 0;
	}
	return webInbox;
}

/* A capture's result is in the inbox (failed: its reason's text after the
 * cell). Kept as a capture thread's would be, if it's still the one wanted. */
__attribute__((export_name("web_capture_deliver"))) void web_capture_deliver(uint32_t job, int frames, int step, int tileValid, int failed) {
	MapCapture* mc = webLive;
	if (!mc || !job || job != mc->webWant || !webInbox) return;
	size_t n = mc->cropPixels;
	if (frames < 0 || frames > MAP_MAX_FRAMES || (n * frames + 256) * 4 > webInboxLen) frames = 0, failed = 1;
	const uint32_t* px = (const uint32_t*) webInbox;
	for (int i = 0; i < frames; ++i) memcpy(mc->work[i], px + n * i, n * sizeof(uint32_t));
	mc->workFrames = frames;
	mc->workStep = step < 1 ? 1 : step;
	mc->workPages = mc->prof && (mc->prof->pages || mc->prof->views) && frames > 1;
	mc->tileValid = tileValid && !failed;
	if (mc->tileValid) memcpy(mc->tile, px + n * frames, sizeof(mc->tile));
	const char* err = NULL;
	if (failed) {
		size_t at = (n * frames + 256) * 4;
		snprintf(webErr, sizeof(webErr), "%s", at < webInboxLen && webInbox[at] ? (const char*) webInbox + at : "the capture worker failed");
		err = webErr;
	}
	publish(mc, err);
	mc->busy = false;
	mc->webWant = 0;
}

/* ---- the capture worker's copy */
extern void web_sleep(unsigned ms) __attribute__((import_module("env"), import_name("web_sleep")));
static MapCapture* serveMc;
static uint32_t serveJob, serveDone;
static const char* serveErr;

/* Where the page puts a job's snapshot, and its size (0 until started). */
__attribute__((export_name("web_serve_snapshot"))) void* web_serve_snapshot(void) {
	return serveMc ? serveMc->snapshot : NULL;
}
__attribute__((export_name("web_serve_snapshot_size"))) uint32_t web_serve_snapshot_size(void) {
	return serveMc ? (uint32_t) serveMc->stateSize : 0;
}
/* The snapshot is in: run job `job` (at the next wake). */
__attribute__((export_name("web_serve_job"))) void web_serve_job(uint32_t job, int still) {
	if (!serveMc) return;
	serveMc->still = still;
	serveJob = job;
}
/* The job finished since the last call (0: none), with in info: frames,
 * step, cell valid, cell pointer, pixels per frame, error text (0: none),
 * then the frames' pointers (the worker's room for all of it: 32 words). */
_Static_assert(6 + MAP_MAX_FRAMES <= 32, "web/player/worker.js: serve.info");
__attribute__((export_name("web_serve_result"))) uint32_t web_serve_result(uint32_t* info) {
	MapCapture* mc = serveMc;
	uint32_t j = serveDone;
	if (!mc || !j) return 0;
	serveDone = 0;
	info[0] = (uint32_t) mc->workFrames;
	info[1] = (uint32_t) mc->workStep;
	info[2] = mc->tileValid;
	info[3] = (uint32_t) (uintptr_t) mc->tile;
	info[4] = (uint32_t) mc->cropPixels;
	info[5] = (uint32_t) (uintptr_t) serveErr;
	for (int i = 0; i < MAP_MAX_FRAMES; ++i) info[6 + i] = (uint32_t) (uintptr_t) mc->work[i];
	return j;
}

/* The capture worker's whole run (main, with GBADS_CAPTURE_SERVE=CODE): the
 * game's capture set up, then jobs as they come, between short sleeps. */
int mapcap_web_serve(const char* romPath, const char* code, bool tight) {
	serveMc = mapcap_create(romPath, code, tight);
	if (!serveMc) {
		fprintf(stderr, "capture worker: no capture for %s (%s)\n", code, romPath);
		return 1;
	}
	serveMc->noThread = true;
	fprintf(stderr, "capture worker: %s, %dx%d\n", serveMc->prof->title, serveMc->cw, serveMc->ch);
	for (;;) {
		if (serveJob) {
			uint32_t j = serveJob;
			serveJob = 0;
			serveErr = do_capture(serveMc, serveMc->snapshot);
			serveDone = j;
		}
		web_sleep(serveJob ? 0 : 2);
	}
}
#endif

static volatile int altViewWanted;
void mapcap_set_alt(int on) { altViewWanted = on; }
int mapcap_alt_view(void) { return altViewWanted; }

bool mapcap_request(MapCapture* mc, Emu* live) {
#ifdef __wasi__
	/* (the page asks for it from the start with GBADS_CAPTURE_OFFLOAD=1: a game
	 * can want its first capture before its first frame) */
	static bool envRead;
	if (!envRead) {
		const char* o = getenv("GBADS_CAPTURE_OFFLOAD");
		envRead = true;
		if (o && *o == '1') webOffload = true;
	}
	if (webOffload) {
		if (mc->busy || mc->pending) return false;
		if (!emu_state_save(live, mc->snapshot)) return false;
		webLive = mc;
		mc->webWant = ++webJobN ? webJobN : ++webJobN;
		mc->pending = mc->busy = true;
		return true;
	}
#endif
	if (__atomic_load_n(&mc->lent, __ATOMIC_ACQUIRE)) return false;
	start_thread(mc);
	if (mc->noThread) {
		/* no threads: the capture now, the game waiting for it */
		if (!emu_state_save(live, mc->snapshot)) return false;
		publish(mc, do_capture(mc, mc->snapshot));
		return true;
	}
	/* (no waiting for the worker's lock: a miss is tried again next frame) */
	if (pthread_mutex_trylock(&mc->lock) != 0) return false;
	if (mc->busy || mc->pending) {
		pthread_mutex_unlock(&mc->lock);
		return false;
	}
	/* The worker only reads the snapshot after `pending` is set. */
	bool ok = emu_state_save(live, mc->snapshot);
	if (ok) {
		__atomic_store_n(&mc->pending, true, __ATOMIC_SEQ_CST);
		pthread_cond_signal(&mc->cond);
	}
	pthread_mutex_unlock(&mc->lock);
	return ok;
}

void mapcap_set_still(MapCapture* mc, bool still) {
	mc->still = still;
}

const MapProfile* mapcap_profile(MapCapture* mc) {
	return mc->prof;
}

void mapcap_cancel(MapCapture* mc) {
#ifdef __wasi__
	if (webOffload && webLive == mc) {
		/* (the worker finishes it; its result is let go) */
		mc->busy = mc->pending = false;
		mc->webWant = 0;
		return;
	}
#endif
	/* (a miss is asked again next frame: the room is still changed) */
	if (pthread_mutex_trylock(&mc->lock) != 0) return;
	if (mc->busy) mc->cancel = true;
	pthread_mutex_unlock(&mc->lock);
}

/* The game thread's calls each frame (busy, failures, poll) never wait for the worker's lock: it can be held while the
 * worker is not running (a core 3 thread of the same priority has the core, and the kernel doesn't time-slice). */
bool mapcap_busy(MapCapture* mc) {
	/* (pending first: the worker sets busy before it clears pending) */
	bool pending = __atomic_load_n(&mc->pending, __ATOMIC_SEQ_CST);
	return pending || __atomic_load_n(&mc->busy, __ATOMIC_SEQ_CST);
}

bool mapcap_poll(MapCapture* mc, uint32_t lastSerial, MapResult* out) {
	size_t n = mc->cropPixels;
	uint32_t serial = __atomic_load_n(&mc->serial, __ATOMIC_ACQUIRE);
	if (serial == lastSerial || serial == 0 || pthread_mutex_trylock(&mc->lock) != 0) return false;
	bool fresh = mc->serial != lastSerial && mc->serial != 0;
	if (fresh) {
		out->ok = true;
		out->why = NULL;
		out->w = mc->cw;
		out->h = mc->ch;
		out->nFrames = mc->pubFrames;
		out->frameStep = mc->pubStep;
		out->pages = mc->pubPages;
		for (int i = 0; i < MAP_MAX_FRAMES; ++i) {
			if (!out->frames[i]) {
				out->frames[i] = malloc(n * sizeof(uint32_t));
			}
			if (i < mc->pubFrames && out->frames[i]) {
				memcpy(out->frames[i], mc->published[i], n * sizeof(uint32_t));
			}
		}
		out->pixels = out->frames[0];
		out->serial = mc->serial;
	}
	pthread_mutex_unlock(&mc->lock);
	return fresh;
}

int mapcap_failures(MapCapture* mc, const char** why) {
	int f = __atomic_load_n(&mc->failures, __ATOMIC_ACQUIRE);
	if (why) *why = __atomic_load_n(&mc->lastError, __ATOMIC_ACQUIRE);
	return f;
}

/* (a flag, as a capture may be running on its thread; one that is and keeps its state is before the next) */
void mapcap_forget_play(MapCapture* mc) {
	mc->playForget = true;
}

bool mapcap_in_menu(MapCapture* mc, Emu* live) {
	return mc->prof->menu[0].addr && memprobes_match(mc->prof->menu, 2, live);
}

int64_t mapcap_place(MapCapture* mc, Emu* live) {
	const MemProbe* p = &mc->prof->place;
	return p->addr ? (int64_t) (memprobe_read(live, p) & p->mask) : -1;
}

bool mapcap_alt_here(MapCapture* mc, Emu* live) {
	const MapProfile* p = mc ? mc->prof : NULL;
	if (!p) return false;
	if (p->altHere) return p->altHere(live);
	if (!p->pageB[0].addr) return true;
	/* two pause pages (MF-7, MZM-7): in play, not paused on either */
	return memprobes_match(p->live, 4, live) && !memprobes_match(p->pageA, 2, live) && !memprobes_match(p->pageB, 2, live);
}

bool mapcap_paused_page(MapCapture* mc, Emu* live) {
	const MapProfile* p = mc ? mc->prof : NULL;
	return p && p->pageA[0].addr && (memprobes_match(p->pageA, 2, live) || memprobes_match(p->pageB, 2, live));
}

bool mapcap_live_ok(MapCapture* mc, Emu* live) {
	const MapProfile* p = mc->prof;
	return memprobes_match(p->live, 4, live) ||
	       (p->pageA[0].addr && (memprobes_match(p->pageA, 2, live) || memprobes_match(p->pageB, 2, live)));
}

uint32_t mapcap_room_key(MapCapture* mc, Emu* live) {
	uint32_t key = 2166136261u;
	bool any = false;
	for (int i = 0; i < 4 && mc->prof->room[i].addr; ++i) {
		const MemProbe* m = &mc->prof->room[i];
		uint32_t v = memprobe_read(live, m);
		if (m->mask) {
			v &= m->mask;
		}
		key = (key ^ v) * 16777619u;
		any = true;
	}
	return any ? key : 0;
}
