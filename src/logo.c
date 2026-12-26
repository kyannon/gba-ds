#include "logo.h"
#include "trace.h"
#include "emu.h"
#include "profiles.h"
#if defined(__ANDROID__) && !defined(GBADS_LIBRETRO)
#include "android.h"
#endif

#ifndef GBADS_ARMGBA
#include <mgba/flags.h>
#include <mgba/core/core.h>
#endif

#include <pthread.h>
#ifdef __3DS__
#include <SDL.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifndef _WIN32
#include <sys/resource.h>
#include <sys/syscall.h>
#endif
#include <unistd.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wunused-function"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBIW_WINDOWS_UTF8 0
#include "stb_image_write.h"
#pragma GCC diagnostic pop

#include "logo_prints.h" /* (tools/make_logo_prints.py) */

enum { NLAYERS = 5 }; /* bg0-3, obj */
static volatile bool cancelAll;
/* The queue's job running is called off (logo_yield: a game is starting
 * whose own logo is ready): only the worker's extraction stops, not one a
 * game's start runs itself (ui_game_prepare). */
static volatile bool cancelJob;
#ifdef __3DS__
static volatile Uint32 holdUntil; /* the list's in use until this tick (logo_hold) */
static volatile bool jobWanted;   /* the job running is one a game waits for */
static bool held(void) {
	return (Sint32) (holdUntil - SDL_GetTicks()) > 0;
}
#endif
#ifdef __wasi__
static bool onWorker; /* (no threads there) */
#else
static __thread bool onWorker;
#endif
static bool stopped(void) {
	return cancelAll || (onWorker && cancelJob);
}

/* One frame of a logo's run. On the 3DS a background job stands still while the list's in use (logo_hold). */
static void job_frame(Emu* e, uint32_t keys) {
#ifdef __3DS__
	while (onWorker && !jobWanted && held() && !stopped()) SDL_Delay(20);
#endif
	emu_frame(e, keys);
}

static void layers(Emu* e, int only) {
	emu_layers(e, only == -2 ? 0x1F : only < 0 ? 0 : 1u << only);
}

/* several layers at once (bit i: BG i, bit 4: sprites) */
static void layer_set(Emu* e, unsigned mask) {
	emu_layers(e, mask);
}

/* ---- LogoSpec.back: the title screen as a backdrop */

static void back_path(const char* outPng, char* path, size_t n) {
	snprintf(path, n, "%s.title", outPng);
}

/* c at pct per cent of its brightness */
static uint32_t back_shade(uint32_t c, int pct) {
	uint32_t o = 0xFF000000u;
	for (int sh = 0; sh < 24; sh += 8) o |= (((c >> sh) & 0xFF) * (unsigned) pct / 100) << sh;
	return o;
}

/* Made from the title screen in state st (e is left with every layer on, at another frame), three bytes a pixel */
static void back_make(Emu* e, const LogoSpec* L, const void* st, const char* outPng) {
	const size_t n = GBA_W * GBA_H;
	uint32_t* pic = malloc(4 * n * sizeof(uint32_t));
	uint8_t* rgb = malloc(n * 3);
	if (pic && rgb) {
		/* the whole frame, `under` alone, `below` alone, the logo's layer alone (its backdrop marked) */
		const unsigned set[4] = { 0x1F, L->back.under, L->back.below, 1u << L->layer };
		for (int k = 0; k < 4; ++k) {
			emu_mark_backdrop(e, k == 3);
			emu_layers(e, set[k]);
			emu_state_load(e, st);
			emu_frame(e, 0);
			memcpy(pic + k * n, emu_fb(e), n * 4);
		}
		const uint32_t *full = pic, *under = pic + n, *below = pic + 2 * n, *logo = pic + 3 * n;
		/* (the logo's layer alone: its first pixel is its backdrop's) */
		for (int y = 0; y < GBA_H; ++y) {
			for (int x = 0; x < GBA_W; ++x) {
				const size_t i = (size_t) y * GBA_W + x;
				uint32_t c = full[i];
				bool out = y >= L->back.top && (logo[i] & 0xFFFFFF) != (logo[0] & 0xFFFFFF);
				for (int b = 0; b < 2; ++b)
					out |= x >= L->back.box[b].x0 && x <= L->back.box[b].x1 && y >= L->back.box[b].y0 && y <= L->back.box[b].y1;
				if (y < L->back.top) c = back_shade(under[i] & 0xFFFFFF ? under[i] : below[i], L->back.pct);
				else if (out) c = y <= L->back.shade ? back_shade(under[i], L->back.pct) : under[i];
				rgb[i * 3] = c & 0xFF, rgb[i * 3 + 1] = (c >> 8) & 0xFF, rgb[i * 3 + 2] = (c >> 16) & 0xFF;
			}
		}
		emu_mark_backdrop(e, false);
		char path[1100], tmp[1200];
		back_path(outPng, path, sizeof(path));
		snprintf(tmp, sizeof(tmp), "%s.%lx.tmp", path, (unsigned long) (uintptr_t) &cancelAll);
		FILE* f = fopen(tmp, "wb");
		bool ok = f && fwrite(rgb, 3, n, f) == n;
		if (f) ok &= fclose(f) == 0;
		if (!ok || rename(tmp, path) != 0) unlink(tmp), fprintf(stderr, "logo: the title screen's picture wasn't written\n");
	}
	free(pic), free(rgb);
}

bool logo_back_load(const char* outPng, uint32_t* px) {
	char path[1100];
	back_path(outPng, path, sizeof(path));
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	const size_t n = GBA_W * GBA_H;
	uint8_t* rgb = malloc(n * 3);
	bool ok = rgb && fread(rgb, 3, n, f) == n;
	fclose(f);
	for (size_t i = 0; ok && i < n; ++i) px[i] = 0xFF000000u | (uint32_t) rgb[i * 3 + 2] << 16 | (uint32_t) rgb[i * 3 + 1] << 8 | rgb[i * 3];
	free(rgb);
	return ok;
}

static bool openFailed; /* the last extraction didn't get as far as running the game */
/* the profile's sprites to leave out, for the render that follows */
static void logo_hide(Emu* e, const LogoSpec* L) {
	int n = 0;
	while (n < 2 && (L->hide[n].x1 > L->hide[n].x0 || L->hide[n].y1 > L->hide[n].y0)) ++n;
	emu_hide_sprites(e, n ? L->hide : NULL, n);
}

#ifndef GBADS_VERSION
#define GBADS_VERSION "dev"
#endif
static void failed_path(const char* outPng, char* path, size_t n) {
	snprintf(path, n, "%s.none", outPng);
}
bool logo_failed(const char* outPng) {
	char path[1100], line[64] = "";
	failed_path(outPng, path, sizeof(path));
	FILE* f = fopen(path, "r");
	if (!f) return false;
	if (!fgets(line, sizeof(line), f)) line[0] = 0;
	fclose(f);
	line[strcspn(line, "\r\n")] = 0;
	return !strcmp(line, GBADS_VERSION);
}
/* The ROM files whose logo wasn't like the release's (GEN-24), so they aren't tried again at
 * every start: <outPng>.unlike, a line each, "VERSION<TAB>SIZE<TAB>MTIME<TAB>PATH" (the file
 * changed, or a new version: tried once more). */
static bool unlike_key(const char* romPath, char* key, size_t n) {
	struct stat st;
	if (stat(romPath, &st) != 0) return false;
	snprintf(key, n, "%s\t%lld\t%lld\t%s", GBADS_VERSION, (long long) st.st_size, (long long) st.st_mtime, romPath);
	return true;
}
static bool unlike_marked(const char* outPng, const char* romPath) {
	char path[1100], key[1300], line[1300];
	if (!unlike_key(romPath, key, sizeof(key))) return false;
	snprintf(path, sizeof(path), "%s.unlike", outPng);
	FILE* f = fopen(path, "r");
	if (!f) return false;
	bool found = false;
	while (!found && fgets(line, sizeof(line), f)) {
		line[strcspn(line, "\r\n")] = 0;
		found = !strcmp(line, key);
	}
	fclose(f);
	return found;
}
static void unlike_mark(const char* outPng, const char* romPath) {
	char path[1100], key[1300];
	if (unlike_marked(outPng, romPath) || !unlike_key(romPath, key, sizeof(key))) return;
	snprintf(path, sizeof(path), "%s.unlike", outPng);
	FILE* f = fopen(path, "a");
	if (!f) return;
	fprintf(f, "%s\n", key);
	fclose(f);
}

static void failed_mark(const char* outPng, bool failed) {
	char path[1100];
	failed_path(outPng, path, sizeof(path));
	if (!failed) {
		unlink(path);
		return;
	}
	FILE* f = fopen(path, "w");
	if (!f) return;
	fprintf(f, "%s\n", GBADS_VERSION);
	fclose(f);
}

/* ------------------------------------------------------------ prints (GEN-24) */

enum { PRINT_GX = 16, PRINT_GY = 8 };

/* A logo's print, as tools/make_logo_prints.py makes them (keep the two in step): over a
 * PRINT_GX x PRINT_GY grid of its box, each cell's share of opaque pixels and its mean
 * brightness, transparent pixels counting as black. rgba: R, G, B, A bytes. */
static void print_of(const uint8_t* rgba, int w, int h, unsigned char* cell) {
	for (int cy = 0; cy < PRINT_GY; ++cy) {
		int y0 = cy * h / PRINT_GY, y1 = (cy + 1) * h / PRINT_GY;
		if (y1 < y0 + 1) y1 = y0 + 1;
		if (y1 > h) y1 = h;
		for (int cx = 0; cx < PRINT_GX; ++cx) {
			int x0 = cx * w / PRINT_GX, x1 = (cx + 1) * w / PRINT_GX;
			if (x1 < x0 + 1) x1 = x0 + 1;
			if (x1 > w) x1 = w;
			long n = 0, op = 0, lum = 0;
			for (int y = y0; y < y1; ++y) {
				for (int x = x0; x < x1; ++x) {
					const uint8_t* p = &rgba[((size_t) y * w + x) * 4];
					++n;
					if (p[3] >= 128) ++op, lum += (p[0] * 77 + p[1] * 150 + p[2] * 29) >> 8;
				}
			}
			cell[(cy * PRINT_GX + cx) * 2] = (unsigned char) (n ? op * 255 / n : 0);
			cell[(cy * PRINT_GX + cx) * 2 + 1] = (unsigned char) (n ? lum / n : 0);
		}
	}
}

int logo_print_check(const char* gameCode, const uint8_t* rgba, int w, int h, int* dist) {
	const LogoPrint* lp = NULL;
	for (size_t i = 0; i < sizeof(logoPrints) / sizeof(logoPrints[0]) && !lp; ++i) {
		if (!strncmp(logoPrints[i].code, gameCode, 4)) lp = &logoPrints[i];
	}
	if (dist) *dist = 0;
	if (!lp || !rgba || w <= 0 || h <= 0) return -1;
	unsigned char cell[sizeof(lp->cell)];
	print_of(rgba, w, h, cell);
	long sum = 0;
	for (size_t i = 0; i < sizeof(cell); ++i) sum += abs((int) cell[i] - (int) lp->cell[i]);
	/* (in thousandths of the most two prints can differ by) */
	int d = (int) (sum * 1000 / ((long) sizeof(cell) * 255));
	if (dist) *dist = d;
	/* Alike: within a tenth of the release's size each way, and of its print. Regions of
	 * one game differ by up to about 0.09 (another language's subtitle), different games
	 * by about 0.29 (median, the fixtures' 221 releases, Nov 28, 2026). */
	bool sizeOk = abs(w - lp->w) * 10 <= lp->w && abs(h - lp->h) * 10 <= lp->h;
	return sizeOk && d <= LOGO_PRINT_NEAR;
}

/* The last logo made, kept for the game thread so its pickup reads nothing back: on the 3DS each read of the file waited, for
 * up to seconds, behind the SD card's other writes. Let go by logo_fresh_drop once the pickup is done. */
static pthread_mutex_t freshLock = PTHREAD_MUTEX_INITIALIZER;
static struct { char path[1100], rom[1100]; unsigned char* rgba; int w, h; } fresh;
static void fresh_put(const char* rom, const char* path, unsigned char* rgba, int w, int h) {
	pthread_mutex_lock(&freshLock);
	free(fresh.rgba);
	snprintf(fresh.path, sizeof(fresh.path), "%s", path);
	snprintf(fresh.rom, sizeof(fresh.rom), "%s", rom);
	fresh.rgba = rgba, fresh.w = w, fresh.h = h;
	pthread_mutex_unlock(&freshLock);
}
bool logo_fresh_copy(const char* path, unsigned char** rgba, int* w, int* h) {
	pthread_mutex_lock(&freshLock);
	unsigned char* copy = fresh.rgba && !strcmp(fresh.path, path) ? malloc((size_t) fresh.w * fresh.h * 4) : NULL;
	if (copy) memcpy(copy, fresh.rgba, (size_t) fresh.w * fresh.h * 4), *rgba = copy, *w = fresh.w, *h = fresh.h;
	pthread_mutex_unlock(&freshLock);
	return copy != NULL;
}
bool logo_fresh_name(const char* romPath, char* out, size_t n) {
	pthread_mutex_lock(&freshLock);
	bool mine = fresh.rgba && !strcmp(fresh.rom, romPath);
	if (mine) snprintf(out, n, "%s", fresh.path);
	pthread_mutex_unlock(&freshLock);
	return mine;
}
void logo_fresh_drop(void) {
	pthread_mutex_lock(&freshLock);
	free(fresh.rgba);
	fresh.rgba = NULL;
	pthread_mutex_unlock(&freshLock);
}
void logo_fresh_forget(const char* path) {
	pthread_mutex_lock(&freshLock);
	if (fresh.rgba && !strcmp(fresh.path, path)) free(fresh.rgba), fresh.rgba = NULL;
	pthread_mutex_unlock(&freshLock);
}

/* logo.innerBlack: the clear areas the logo closes in (no way out to the picture's edge, up, down, left or
 * right), solid where the title screen is black, in the title's shade */
static void inner_black(const LogoSpec* L, uint8_t* opaque, uint32_t* fg, const uint32_t* title) {
	uint8_t* seen = calloc(GBA_W * GBA_H, 1);
	int* area = malloc(sizeof(int) * GBA_W * GBA_H);
	for (int s = 0; seen && area && s < GBA_W * GBA_H; ++s) {
		if (opaque[s] || seen[s]) continue;
		int n = 0;
		bool out = false;
		area[n++] = s, seen[s] = 1;
		for (int k = 0; k < n; ++k) {
			int i = area[k], x = i % GBA_W, y = i / GBA_W;
			if (x == 0 || y == 0 || x == GBA_W - 1 || y == GBA_H - 1) out = true;
			const int nb[4] = { x > 0 ? i - 1 : -1, x < GBA_W - 1 ? i + 1 : -1, y > 0 ? i - GBA_W : -1, y < GBA_H - 1 ? i + GBA_W : -1 };
			for (int q = 0; q < 4; ++q) {
				if (nb[q] >= 0 && !opaque[nb[q]] && !seen[nb[q]]) seen[nb[q]] = 1, area[n++] = nb[q];
			}
		}
		if (out || n < L->innerBlack) continue;
		/* (seen, so an area made solid isn't looked at again) */
		for (int k = 0; k < n; ++k) {
			uint32_t t = title[area[k]];
			if ((t & 0xFF) < 24 && ((t >> 8) & 0xFF) < 24 && ((t >> 16) & 0xFF) < 24) opaque[area[k]] = 1, fg[area[k]] = t;
		}
	}
	free(seen);
	free(area);
}

static int stray_piece(const uint8_t* on, bool want, bool diag, int s, uint8_t* seen, int* area);

/* logo.fillHoles: the clear pieces of up to that many pixels closed in by the logo, solid in the mean colour of the logo's
 * pixels beside each */
static void fill_holes(const LogoSpec* L, uint8_t* opaque, uint32_t* fg) {
	enum { N = GBA_W * GBA_H };
	uint8_t* seen = calloc(N, 1);
	uint8_t* was = malloc(N);
	int* area = malloc(sizeof(int) * N);
	if (seen && was && area) {
		memcpy(was, opaque, N);
		for (int s = 0; s < N; ++s) {
			if (was[s] || seen[s]) continue;
			int n = stray_piece(was, false, false, s, seen, area);
			bool edge = false;
			for (int k = 0; n <= L->fillHoles && k < n; ++k) {
				int x = area[k] % GBA_W, y = area[k] / GBA_W;
				edge |= !x || !y || x == GBA_W - 1 || y == GBA_H - 1;
			}
			if (n > L->fillHoles || edge) continue;
			for (int k = 0; k < n; ++k) {
				const int side[4] = { area[k] - 1, area[k] + 1, area[k] - GBA_W, area[k] + GBA_W };
				int c[3] = { 0 }, m = 0;
				for (int j = 0; j < 4; ++j) {
					if (!was[side[j]]) continue;
					++m;
					for (int q = 0; q < 3; ++q) c[q] += fg[side[j]] >> q * 8 & 0xFF;
				}
				if (!m) continue; /* (its middle: none that small has one) */
				fg[area[k]] = 0xFF000000u | (uint32_t) (c[2] / m) << 16 | (uint32_t) (c[1] / m) << 8 | (uint32_t) (c[0] / m);
				opaque[area[k]] = 1;
			}
		}
	}
	free(seen);
	free(was);
	free(area);
}

/* logo.stray's flood fill: the piece of `on` (or, with !want, of what isn't) that holds pixel s, into area, marked
 * in seen; corners count where diag. Its size */
static int stray_piece(const uint8_t* on, bool want, bool diag, int s, uint8_t* seen, int* area) {
	int n = 0;
	area[n++] = s, seen[s] = 1;
	for (int k = 0; k < n; ++k) {
		int x = area[k] % GBA_W, y = area[k] / GBA_W;
		for (int dy = -1; dy <= 1; ++dy) {
			for (int dx = -1; dx <= 1; ++dx) {
				int nx = x + dx, ny = y + dy, j = ny * GBA_W + nx;
				if ((!diag && dx && dy) || nx < 0 || ny < 0 || nx >= GBA_W || ny >= GBA_H || seen[j] || !on[j] == want) continue;
				seen[j] = 1, area[n++] = j;
			}
		}
	}
	return n;
}

/* a pixel of one of logo.stray's first n colours (as near as edgeClear's) */
static bool stray_colour(const LogoSpec* L, uint32_t c, int n) {
	int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
	for (int k = 0; k < n && k < STRAY_COLOURS && L->stray.colour[k]; ++k) {
		uint32_t e = L->stray.colour[k];
		if (abs(r - (int) (e >> 16 & 0xFF)) + abs(g - (int) (e >> 8 & 0xFF)) + abs(b - (int) (e & 0xFF)) < 20) return true;
	}
	return false;
}

/* inside logo.stray's boxes (or it has none) */
static bool stray_in(const LogoSpec* L, int x, int y) {
	bool any = false;
	for (int k = 0; k < 2 && L->stray.box[k].x1; ++k) {
		any = true;
		if (x >= L->stray.box[k].x0 && x <= L->stray.box[k].x1 && y >= L->stray.box[k].y0 && y <= L->stray.box[k].y1) return true;
	}
	return !any;
}

static int stray_lum(uint32_t c) {
	return (int) (((c & 0xFF) * 77 + (c >> 8 & 0xFF) * 150 + (c >> 16 & 0xFF) * 29) >> 8);
}

/* The colours of a list's own pixels (`on` as wanted) within r of (x, y), each once: how many */
static int stray_near(const uint32_t* px, const uint8_t* on, bool want, int x, int y, int r, uint32_t* c, int max, int* seen) {
	int n = 0;
	*seen = 0;
	for (int ny = y - r; ny <= y + r; ++ny) {
		for (int nx = x - r; nx <= x + r; ++nx) {
			if (nx < 0 || ny < 0 || nx >= GBA_W || ny >= GBA_H || !on[ny * GBA_W + nx] == want) continue;
			uint32_t v = px[ny * GBA_W + nx] & 0xFFFFFF;
			int k = 0;
			++*seen;
			while (k < n && c[k] != v) ++k;
			if (k == n && n < max) c[n++] = v;
		}
	}
	return n;
}

/* One stray pixel made see-through: it's a mix of the logo's outline and what the art was softened against (the title's
 * picture beside it, or plain black or white), so the outline's colour at the mix's own strength gives the soft edge on any
 * background. Every pair near it is tried, for the one that explains it best (a darker outline when it's close).
 * Sets its colour, and returns its strength (0: no mix of them, a fringe colour of the game's own) */
static int stray_soften(const LogoSpec* L, const uint8_t* opaque, const uint8_t* was, uint32_t* fg, const uint32_t* title, int i) {
	enum { MOST = 96, FAR = 60, UNLIKE = 40 };
	int x = i % GBA_W, y = i / GBA_W, seen = 0, nf = 0, nb = 0;
	if (stray_colour(L, fg[i], L->stray.drop)) return 0;
	uint32_t f[MOST], b[MOST + 2];
	for (int r = 1; r <= 3 && !nf; ++r) nf = stray_near(fg, opaque, true, x, y, r, f, MOST, &seen);
	/* (nothing kept right beside it: only the outline counts, or it would be a loose speck of the lettering's colour) */
	int close = 0;
	for (int dy = -1; dy <= 1; ++dy) {
		for (int dx = -1; dx <= 1; ++dx) {
			if (x + dx >= 0 && y + dy >= 0 && x + dx < GBA_W && y + dy < GBA_H) close |= opaque[i + dy * GBA_W + dx];
		}
	}
	if (!close && !L->stray.mixed) {
		int n = 0;
		for (int j = 0; j < nf; ++j) {
			if (stray_lum(f[j]) <= L->stray.dark) f[n++] = f[j];
		}
		nf = n;
	}
	static const int reach[] = { 2, 3, 5, 8 };
	for (int k = 0; k < 4 && (!k || seen < 4); ++k) nb = stray_near(title, was, false, x, y, reach[k], b, MOST, &seen);
	b[nb] = 0, b[nb + 1] = 0xFFFFFF;
	/* (as light a part of the logo, or lighter, right beside it, where the outline is broken: as likely the mix's colour as the outline) */
	int own = stray_lum(fg[i]), nl = 0;
	uint32_t light[4];
	const int side[4] = { x ? i - 1 : -1, x < GBA_W - 1 ? i + 1 : -1, y ? i - GBA_W : -1, y < GBA_H - 1 ? i + GBA_W : -1 };
	for (int k = 0; k < 4; ++k) {
		if (side[k] >= 0 && opaque[side[k]] && stray_lum(fg[side[k]]) >= own) light[nl++] = fg[side[k]] & 0xFFFFFF;
	}
	float best = 1e9f, off = 0, a = 0;
	uint32_t colour = 0;
	for (int j = 0; j < nf; ++j) {
		bool beside = false;
		for (int k = 0; k < nl; ++k) beside |= light[k] == f[j];
		for (int k = 0; k < nb + 2; ++k) {
			float d2 = 0, dc = 0, res = 0;
			for (int c = 0; c < 24; c += 8) {
				float d = (float) (int) (f[j] >> c & 0xFF) - (float) (int) (b[k] >> c & 0xFF);
				d2 += d * d, dc += d * ((float) (int) (fg[i] >> c & 0xFF) - (float) (int) (b[k] >> c & 0xFF));
			}
			if (d2 < FAR * FAR) continue;
			float t = dc / d2;
			t = t < 0 ? 0 : t > 1 ? 1 : t;
			for (int c = 0; c < 24; c += 8) {
				float bg = (float) (int) (b[k] >> c & 0xFF), v = bg + ((float) (int) (f[j] >> c & 0xFF) - bg) * t;
				float o = (float) (int) (fg[i] >> c & 0xFF) - v;
				if (o < 0) o = -o;
				if (o > res) res = o;
			}
			float score = res + (beside ? 0 : stray_lum(f[j]) * 0.05f) + (1 - t) * 12 /* (the nearer colour) */ + (k >= nb ? 6 : 0) -
			              (L->stray.listed && stray_lum(f[j]) <= L->stray.dark ? 40 : 0);
			if (score < best) best = score, off = res, a = t, colour = f[j];
		}
	}
	if (best >= 1e9f || (off > UNLIKE && !L->stray.mixed && stray_colour(L, fg[i], STRAY_COLOURS))) return 0;
	fg[i] = 0xFF000000u | colour;
	return (int) (a * 255 + 0.5f);
}

/* logo.stray: the light pixels outside the logo's dark outline, down to the outline, made see-through: soft gets the strength
 * of each (255 for the rest of the logo) */
static void stray_clear(const LogoSpec* L, uint8_t* opaque, uint32_t* fg, const uint32_t* title, uint8_t* soft) {
	enum { N = GBA_W * GBA_H, WHOLE = 300, CRUMB = 6 };
	uint8_t* mem = calloc(N, 5); /* lum, big, seen, out, was */
	int* area = malloc(sizeof(int) * N);
	if (mem && area) {
		uint8_t *lum = mem, *big = mem + N, *seen = mem + 2 * N, *out = mem + 3 * N, *was = mem + 4 * N;
		memcpy(was, opaque, N);
		for (int i = 0; i < N; ++i) lum[i] = (uint8_t) stray_lum(fg[i]);
		for (int i = 0; i < N; ++i) {
			if (!opaque[i] || seen[i]) continue;
			/* (joined by their sides: a TM can touch the fringe at a corner, Made in Wario's) */
			int n = stray_piece(opaque, true, false, i, seen, area);
			for (int k = 0; n >= WHOLE && k < n; ++k) big[area[k]] = stray_in(L, area[k] % GBA_W, area[k] / GBA_W);
		}
		int depth = L->stray.depth ? L->stray.depth : 2;
		bool byColour = L->stray.colour[0] != 0; /* (its own colours first, till none is left at the edge) */
		for (int d = 0; d < depth && (byColour || !L->stray.listed);) {
			memset(seen, 0, N), memset(out, 0, N);
			for (int i = 0; i < N; ++i) {
				int x = i % GBA_W, y = i / GBA_W;
				if (opaque[i] || seen[i] || (!L->stray.inside && x && y && x < GBA_W - 1 && y < GBA_H - 1)) continue;
				int n = stray_piece(opaque, false, false, i, seen, area);
				for (int k = 0; k < n; ++k) out[area[k]] = 1;
			}
			int n = 0;
			for (int i = 0; i < N; ++i) {
				if (!opaque[i] || !big[i] || (byColour ? !stray_colour(L, fg[i], STRAY_COLOURS) : lum[i] <= L->stray.dark)) continue;
				int x = i % GBA_W, y = i / GBA_W;
				if (!(x == 0 || y == 0 || x == GBA_W - 1 || y == GBA_H - 1 || out[i - 1] || out[i + 1] || out[i - GBA_W] || out[i + GBA_W])) continue;
				bool outline = byColour;
				for (int j = 0; j < 9 && !outline; ++j) {
					int nx = x + j % 3 - 1, ny = y + j / 3 - 1, at = ny * GBA_W + nx;
					outline = nx >= 0 && ny >= 0 && nx < GBA_W && ny < GBA_H && opaque[at] && lum[at] <= L->stray.dark;
				}
				if (outline) area[n++] = i;
			}
			for (int k = 0; k < n; ++k) opaque[area[k]] = 0;
			if (byColour) byColour = n > 0;
			else if (n) ++d;
			else break;
		}
		/* (light bits that leaves on their own are more of it; dark ones are the outline) */
		memset(seen, 0, N);
		for (int i = 0; i < N; ++i) {
			if (!opaque[i] || seen[i]) continue;
			int n = stray_piece(opaque, true, true, i, seen, area);
			for (int k = 0; !L->stray.mixed && n < CRUMB && k < n; ++k) {
				if (big[area[k]] && lum[area[k]] > L->stray.dark) opaque[area[k]] = 0;
			}
		}
		for (int i = 0; i < N; ++i) {
			if (was[i] && !opaque[i]) soft[i] = (uint8_t) stray_soften(L, opaque, was, fg, title, i);
		}
		for (int i = 0; i < N; ++i) {
			if (was[i] && soft[i]) opaque[i] = 1;
		}
		/* (and the crumbs that cut off) */
		memset(seen, 0, N);
		for (int i = 0; i < N; ++i) {
			if (!opaque[i] || seen[i]) continue;
			int n = stray_piece(opaque, true, true, i, seen, area);
			for (int k = 0; !L->stray.mixed && n < CRUMB && k < n; ++k) {
				if (big[area[k]]) opaque[area[k]] = 0;
			}
		}
	}
	free(mem);
	free(area);
}

/* logo.stray.any: every pixel at the logo's edge that is a mix of a pixel beside it and the title's picture there, depth
 * pixels in (0: 1), made as see-through as it's mixed */
static void stray_any(const LogoSpec* L, uint8_t* opaque, uint32_t* fg, const uint32_t* title, uint8_t* soft) {
	enum { N = GBA_W * GBA_H, MOST = 96, FAR = 60, WHOLE = 60 };
	uint8_t* mem = calloc(N, 5); /* was, out, seen, big, solid */
	uint32_t* to = malloc(sizeof(uint32_t) * N);
	int* area = malloc(sizeof(int) * N);
	if (mem && to && area) {
		uint8_t *was = mem, *out = mem + N, *seen = mem + 2 * N, *big = mem + 3 * N, *solid = mem + 4 * N;
		memcpy(was, opaque, N), memcpy(solid, opaque, N);
		for (int i = 0; i < N; ++i) {
			if (!opaque[i] || seen[i]) continue;
			int n = stray_piece(opaque, true, false, i, seen, area);
			for (int k = 0; n >= WHOLE && k < n; ++k) big[area[k]] = stray_in(L, area[k] % GBA_W, area[k] / GBA_W);
		}
		for (int d = 0; d < (L->stray.depth ? L->stray.depth : 1); ++d) {
			memset(seen, 0, N), memset(out, 0, N);
			for (int i = 0; i < N; ++i) {
				int x = i % GBA_W, y = i / GBA_W;
				if (solid[i] || seen[i] || (!L->stray.inside && x && y && x < GBA_W - 1 && y < GBA_H - 1)) continue;
				int n = stray_piece(solid, false, false, i, seen, area);
				for (int k = 0; k < n; ++k) out[area[k]] = 1;
			}
			int n = 0;
			for (int i = 0; i < N; ++i) {
				int x = i % GBA_W, y = i / GBA_W;
				if (!solid[i] || !big[i] || soft[i] != 255) continue;
				if (x && y && x < GBA_W - 1 && y < GBA_H - 1 && !out[i - 1] && !out[i + 1] && !out[i - GBA_W] && !out[i + GBA_W]) continue;
				uint32_t b[MOST];
				int cnt = 0, nb = 0;
				static const int reach[] = { 2, 3, 5, 8 };
				for (int k = 0; k < 4 && (!k || cnt < 4); ++k) nb = stray_near(title, was, false, x, y, reach[k], b, MOST, &cnt);
				float best = 1e9f;
				for (int j = 0; j < 9; ++j) {
					int nx = x + j % 3 - 1, ny = y + j / 3 - 1, at = ny * GBA_W + nx;
					if (at == i || nx < 0 || ny < 0 || nx >= GBA_W || ny >= GBA_H || !solid[at]) continue;
					for (int k = 0; k < nb; ++k) {
						float d2 = 0, dc = 0, res = 0;
						for (int c = 0; c < 24; c += 8) {
							float bg = (float) (int) (b[k] >> c & 0xFF), v = (float) (int) (fg[at] >> c & 0xFF) - bg;
							d2 += v * v, dc += v * ((float) (int) (fg[i] >> c & 0xFF) - bg);
						}
						if (d2 < FAR * FAR) continue;
						float t = dc < 0 ? 0 : dc / d2;
						if (t > 0.93f) continue; /* (as good as the pixel beside it) */
						for (int c = 0; c < 24; c += 8) {
							float bg = (float) (int) (b[k] >> c & 0xFF);
							float o = (float) (int) (fg[i] >> c & 0xFF) - bg - ((float) (int) (fg[at] >> c & 0xFF) - bg) * t;
							if (o < 0) o = -o;
							if (o > res) res = o;
						}
						float score = res + (1 - t) * 6;
						if (res > L->stray.any || score >= best) continue;
						best = score;
						to[i] = (uint32_t) (t * 255 + 0.5f) << 24 | (fg[at] & 0xFFFFFF);
					}
				}
				if (best < 1e9f) area[n++] = i;
			}
			for (int k = 0; k < n; ++k) {
				int i = area[k];
				soft[i] = (uint8_t) (to[i] >> 24), solid[i] = 0;
				fg[i] = 0xFF000000u | (to[i] & 0xFFFFFF);
				if (!soft[i]) opaque[i] = 0;
			}
			if (!n) break;
		}
	}
	free(mem);
	free(to);
	free(area);
}

/* a pixel of the logo (past the screen's edge: none) */
static bool logo_at(const uint8_t* opaque, int x, int y) {
	return x >= 0 && y >= 0 && x < GBA_W && y < GBA_H && opaque[y * GBA_W + x];
}

/* logo.rim: the pixel at x, y, which isn't the logo's, into o: the line's colour within rim.px of the logo
 * (rounded: 1 takes the corners, 2 all but the far ones), clear black further out */
static void rim_pixel(const LogoSpec* L, const uint8_t* opaque, const uint32_t* title, int x, int y, uint8_t* o) {
	int px = L->rim.px;
	bool on = false;
	for (int dy = -px; dy <= px && !on; ++dy) {
		for (int dx = -px; dx <= px && !on; ++dx) on = dx * dx + dy * dy <= px * px + 1 && logo_at(opaque, x + dx, y + dy);
	}
	o[0] = o[1] = o[2] = o[3] = 0;
	if (!on) return;
	uint32_t c = L->rim.colour[0];
	int best = 1 << 30;
	/* (the title's pixel nearest the one on the screen here, or at its edge, that is one of the two colours) */
	int cx = x < 0 ? 0 : x >= GBA_W ? GBA_W - 1 : x, cy = y < 0 ? 0 : y >= GBA_H ? GBA_H - 1 : y;
	for (int Y = title ? cy - 8 : GBA_H; Y <= cy + 8 && Y < GBA_H; ++Y) {
		for (int X = cx - 8; X <= cx + 8 && X < GBA_W; ++X) {
			int d = (X - cx) * (X - cx) + (Y - cy) * (Y - cy);
			if (X < 0 || Y < 0 || d >= best) continue;
			uint32_t t = title[Y * GBA_W + X], rgb = (t & 0xFF) << 16 | (t & 0xFF00) | (t >> 16 & 0xFF);
			if (rgb == L->rim.colour[0] || rgb == L->rim.colour[1]) c = rgb, best = d;
		}
	}
	o[0] = c >> 16 & 0xFF, o[1] = c >> 8 & 0xFF, o[2] = c & 0xFF, o[3] = 255;
}

/* want: the ROM's CRC32 as played must be this known mod's, or (0) not a known
 * mod's (GEN-20); NULL: any ROM */
static bool extract(const char* romPath, const char* gameCode, const char* outPng, const uint32_t* want) {
	/* The game's own profile, not the one being played's (issue #123): profile_find
	 * gives the profile profile_set_rom rewrites each time a game starts (a romhack's
	 * addresses, a colour patch's colours), which a game started while this job runs
	 * would change under it. Nothing a logo uses is in what it rewrites: a colour
	 * swap changes probes, glyphs, recolour, tab colours, bgColor and rate.text,
	 * never the LogoSpec, and a romhack's own logo is in logoFor, picked below by
	 * this job's own ROM's CRC32. */
	const MapProfile* p = profile_find_stable(gameCode);
	if (!p) return false; /* (a Game Boy game's too: GB-3, its title on the GB core's layers, 0 BG, 1 window, 2 sprites) */
	Emu e;
	/* a game whose logos are per ROM file: the file's own logo, whatever
	 * patch is beside it or switched on (a patched game shows its base's) */
	if (p->logoPerRom) emu_open_unpatched(true);
#ifdef __3DS__
	void emu_read_cancel(const volatile bool* flag);
	emu_read_cancel(&cancelJob);
#endif
	bool opened = emu_open(&e, romPath, NULL, false);
#ifdef __3DS__
	emu_read_cancel(NULL);
#endif
	if (p->logoPerRom) emu_open_unpatched(false);
	if (!opened) {
		openFailed = true;
		return false;
	}
	/* this ROM's recipe (a romhack's own, by its CRC32 as played: the file's
	 * for a game whose logos are per ROM file, which never uses a patched
	 * copy (a patched game is the base game: it uses the base's logo, from
	 * the unpatched file)) */
	const LogoSpec* L = profile_logo_spec(p, e.romCrc);
	if ((!L->wait && !L->steps[0].frames) || (p->logoPerRom && e.romCrc != e.fileCrc)) {
		emu_close(&e);
		return false;
	}
	/* the release's logo from a ROM that's no known dump: checked against the release's
	 * print before it's kept (GEN-24) */
	bool unknownRom = want && !*want && !p->logoPerRom && profile_dump(gameCode, e.romCrc, NULL) == DUMP_MODIFIED;
	uint32_t romCrc = e.romCrc;
	if (want && !p->logoPerRom && (*want ? e.romCrc != *want : profile_known_mod(gameCode, e.romCrc))) {
		fprintf(stderr, "logo: %s is CRC32 %08x as played, not the ROM %s is for\n", romPath, e.romCrc, outPng);
		emu_close(&e);
		return false;
	}
	/* the profile's patches for this copy only, all or none (another
	 * revision of the ROM is left alone) */
	bool patchOk = true;
	for (int k = 0; k < 2 && L->patch[k].addr; ++k) {
		const RomPatch* r = &L->patch[k];
		for (int i = 0; i < r->len; ++i) patchOk &= emu_read8(&e, r->addr + i) == (r->orig ? r->orig[i] : 0xFF);
	}
	for (int k = 0; k < 2 && patchOk && L->patch[k].addr; ++k) {
		const RomPatch* r = &L->patch[k];
		for (int i = 0; i < r->len; ++i) emu_write8(&e, r->addr + i, r->bytes[i]);
	}

	for (int i = 0; i < LOGO_STEPS && L->steps[i].frames && !stopped(); ++i) {
		for (int f = 0; f < L->steps[i].frames && !stopped(); ++f) job_frame(&e, L->steps[i].keys);
	}
	for (int f = 0; f < L->wait && !stopped(); ++f) job_frame(&e, 0);
	if (L->pressStart) {
		for (int f = 0; f < 4; ++f) job_frame(&e, K_START);
		for (int f = 0; f < L->wait2 && !stopped(); ++f) job_frame(&e, 0);
	}
	if (stopped()) {
		emu_close(&e);
		return false;
	}

	size_t sz = emu_state_size(&e);
	void* st = malloc(sz);
	uint32_t* back = malloc(GBA_W * GBA_H * 4);
	uint32_t* fg = malloc(GBA_W * GBA_H * 4);
	uint8_t* opaque = calloc(GBA_W * GBA_H, 1);
	if (!st || !back || !fg || !opaque) {
		emu_close(&e);
		free(st), free(back), free(fg), free(opaque);
		return false;
	}
	emu_state_save(&e, st);
	uint32_t* title = NULL; /* (logo.rim in two colours, logo.innerBlack: the whole title screen, to see what's where) */
	if (((L->rim.px && L->rim.colour[1]) || L->innerBlack || L->stray.dark || L->stray.any || getenv("GBADS_LOGO_DEBUG")) && (title = malloc(GBA_W * GBA_H * 4))) {
		layers(&e, -2);
		emu_state_load(&e, st);
		emu_frame(&e, 0);
		memcpy(title, emu_fb(&e), GBA_W * GBA_H * 4);
	}
	if (L->back.under) back_make(&e, L, st, outPng);
	/* (a pixel of the logo's layer the backdrop's colour is still the
	 * logo's: Sonic Advance 3's white glow on white) */
	emu_mark_backdrop(&e, true);
	/* Layer switches only take effect when the display registers are
	 * written; loading the state after setting them rewrites the registers
	 * (some titles, e.g. Circle of the Moon JP, never rewrite them). */
	layers(&e, -1); /* backdrop only */
	emu_state_load(&e, st);
	emu_frame(&e, 0);
	memcpy(back, emu_fb(&e), GBA_W * GBA_H * 4);
	if (L->mask) layers(&e, -2); /* a mask cuts the logo out of the whole picture */
	else if (L->layers) layer_set(&e, L->layers); /* a logo over several layers (FFTA: its shadow) */
	else layers(&e, L->layer);
	emu_state_load(&e, st);
	logo_hide(&e, L);
	emu_frame(&e, 0);
	memcpy(fg, emu_fb(&e), GBA_W * GBA_H * 4);
	if (!L->mask && L->layers && L->objMaxY > 0 && L->objMaxY < GBA_H) {
		/* below objMaxY, the BG layers without the sprites (Summon Night:
		 * its PRESS START BUTTON is a sprite across the sword's hilt) */
		layer_set(&e, L->layers & ~0x10u);
		emu_state_load(&e, st);
		emu_frame(&e, 0);
		memcpy(fg + L->objMaxY * GBA_W, emu_fb(&e) + L->objMaxY * GBA_W, (size_t) (GBA_H - L->objMaxY) * GBA_W * 4);
	}
	if (!L->mask && L->layers && L->lowFrom > 0 && L->lowFrom < GBA_H) {
		/* from lowFrom down, only lowLayers (Sonic Pinball Party: its
		 * badge's lowest rows beside the copyright line's) */
		layer_set(&e, L->lowLayers);
		emu_state_load(&e, st);
		logo_hide(&e, L);
		emu_frame(&e, 0);
		memcpy(fg + L->lowFrom * GBA_W, emu_fb(&e) + L->lowFrom * GBA_W, (size_t) (GBA_H - L->lowFrom) * GBA_W * 4);
	}
	emu_hide_sprites(&e, NULL, 0);
	layers(&e, -2);
	emu_close(&e);
	free(st);

	if (getenv("GBADS_LOGO_DEBUG")) {
		char dbg[1200];
		snprintf(dbg, sizeof(dbg), "%s.fg.png", outPng);
		stbi_write_png(dbg, GBA_W, GBA_H, 4, fg, GBA_W * 4);
		snprintf(dbg, sizeof(dbg), "%s.back.png", outPng);
		stbi_write_png(dbg, GBA_W, GBA_H, 4, back, GBA_W * 4);
		snprintf(dbg, sizeof(dbg), "%s.title.png", outPng);
		if (title) stbi_write_png(dbg, GBA_W, GBA_H, 4, title, GBA_W * 4);
	}
	uint8_t* inMask = NULL;
	if (L->mask) {
		const LogoMask* m = L->mask;
		inMask = calloc(GBA_W * GBA_H, 1);
		int pos = 0;
		for (int r = 0; r < m->nRuns; ++r) {
			for (int k = 0; k < m->runs[r] && pos < m->w * m->h; ++k, ++pos) {
				int x = m->x + pos % m->w, y = m->y + pos / m->w;
				if ((r & 1) && x < GBA_W && y < GBA_H) inMask[y * GBA_W + x] = 1;
			}
		}
		for (int i = 0; i < m->nPatch; ++i) {
			int at = m->patchAt[i];
			if (at >= GBA_W * GBA_H) continue;
			uint32_t c = m->patchRgb[i];
			inMask[at] = 1;
			fg[at] = 0xFF000000u | (c & 0xFF) << 16 | (c & 0xFF00) | (c >> 16 & 0xFF);
		}
	}
	/* opaque mask and bounding box above maxY */
	int x0 = GBA_W, y0 = GBA_H, x1 = -1, y1 = -1, count = 0;
	int maxY = L->maxY ? L->maxY : GBA_H;
	int maxX = L->maxX ? L->maxX : GBA_W;
	for (int y = L->minY; y < maxY; ++y) {
		for (int x = L->minX; x < maxX; ++x) {
			uint32_t c = fg[y * GBA_W + x];
			bool clear = inMask ? !inMask[y * GBA_W + x] : c == back[y * GBA_W + x];
			int dark = L->pureBlack ? 1 : 24;
			if (L->blackIsClear && (int) (c & 0xFF) < dark && (int) ((c >> 8) & 0xFF) < dark && (int) ((c >> 16) & 0xFF) < dark) clear = true;
			for (int h = 0; h < 4; ++h) {
				const typeof(L->holes[0])* hb = &L->holes[h];
				if (hb->x1 && x >= hb->x0 && x <= hb->x1 && y >= hb->y0 && y <= hb->y1) clear = true;
			}
			if (!clear) opaque[y * GBA_W + x] = 1;
		}
	}
	if (L->lightEdgeClear) {
		/* the layer's light background (Pokemon Pinball's white, striped):
		 * light grey to white pixels reached from the picture's edges
		 * through others like them, not the logo's own white inside it */
		int* stack = malloc(sizeof(int) * GBA_W * GBA_H);
		uint8_t* seen = calloc(GBA_W * GBA_H, 1);
		int n = 0;
		for (int y = 0; stack && seen && y < maxY; ++y) {
			for (int x = 0; x < GBA_W; ++x) {
				if (x == 0 || y == 0 || x == GBA_W - 1 || y == maxY - 1) stack[n++] = y * GBA_W + x, seen[y * GBA_W + x] = 1;
			}
		}
		while (n) {
			int i = stack[--n], x = i % GBA_W, y = i / GBA_W;
			uint32_t c = fg[i];
			int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
			int hi = r > g ? (r > b ? r : b) : (g > b ? g : b), lo = r < g ? (r < b ? r : b) : (g < b ? g : b);
			if (opaque[i] && !(lo >= 190 && hi - lo <= 40)) continue;
			opaque[i] = 0;
			const int nb[4] = { x > 0 ? i - 1 : -1, x < GBA_W - 1 ? i + 1 : -1, y > 0 ? i - GBA_W : -1, y < maxY - 1 ? i + GBA_W : -1 };
			for (int k = 0; k < 4; ++k) {
				if (nb[k] >= 0 && !seen[nb[k]]) seen[nb[k]] = 1, stack[n++] = nb[k];
			}
		}
		free(stack);
		free(seen);
		/* and its white outline back: two pixels around what's left */
		for (int pass = 0; pass < 2; ++pass) {
			memcpy(back, opaque, GBA_W * GBA_H); /* (back's done with: a scratch copy) */
			const uint8_t* was = (const uint8_t*) back;
			for (int y = 0; y < maxY; ++y) {
				for (int x = 0; x < GBA_W; ++x) {
					int i = y * GBA_W + x;
					if (was[i]) continue;
					if ((x > 0 && was[i - 1]) || (x < GBA_W - 1 && was[i + 1]) || (y > 0 && was[i - GBA_W]) || (y < maxY - 1 && was[i + GBA_W])) opaque[i] = 1;
				}
			}
		}
	}
	if (L->edgeClear[0] || L->cyanEdgeClear) {
		int* stack = malloc(sizeof(int) * GBA_W * GBA_H);
		uint8_t* seen = calloc(GBA_W * GBA_H, 1);
		int n = 0;
		/* (from outside the logo, and from the picture's edges: a layer
		 * that fills the screen with the background, Battle Network
		 * Rockman EXE's blue) */
		for (int i = 0; stack && seen && i < GBA_W * maxY; ++i) {
			int x = i % GBA_W, y = i / GBA_W;
			bool seed = !opaque[i] || x == 0 || x == GBA_W - 1 || y == 0 || y == maxY - 1;
			if (!seed && L->edgeClearAll) {
				/* (edgeClearAll: every pixel of a clear colour starts a flood, inside a closed shape too) */
				uint32_t c = fg[i];
				int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
				for (int k = 0; k < 8 && L->edgeClear[k] && !seed; ++k) {
					uint32_t e = L->edgeClear[k];
					seed = abs(r - (int) (e >> 16 & 0xFF)) + abs(g - (int) (e >> 8 & 0xFF)) + abs(b - (int) (e & 0xFF)) < 20;
				}
			}
			if (seed) stack[n++] = i, seen[i] = 1;
		}
		while (stack && seen && n) {
			int i = stack[--n], x = i % GBA_W, y = i / GBA_W;
			if (opaque[i]) {
				uint32_t c = fg[i];
				int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
				bool clearIt = L->cyanEdgeClear && g > r + 30 && b > r + 20;
				for (int k = 0; k < 8 && L->edgeClear[k] && !clearIt; ++k) {
					uint32_t e = L->edgeClear[k];
					clearIt = abs(r - (int) (e >> 16 & 0xFF)) + abs(g - (int) (e >> 8 & 0xFF)) + abs(b - (int) (e & 0xFF)) < 20;
				}
				if (!clearIt) continue;
				opaque[i] = 0;
			}
			const int nb[4] = { x > 0 ? i - 1 : -1, x < GBA_W - 1 ? i + 1 : -1, y > 0 ? i - GBA_W : -1, y < maxY - 1 ? i + GBA_W : -1 };
			for (int k = 0; k < 4; ++k) {
				if (nb[k] >= 0 && !seen[nb[k]]) seen[nb[k]] = 1, stack[n++] = nb[k];
			}
		}
		free(stack);
		free(seen);
		/* (and what's left alone: at most one opaque neighbour) */
		memcpy(back, opaque, GBA_W * GBA_H); /* (back's done with: a scratch copy) */
		const uint8_t* was = (const uint8_t*) back;
		for (int y = 0; y < maxY; ++y) {
			for (int x = 0; x < GBA_W; ++x) {
				int i = y * GBA_W + x;
				if (!was[i]) continue;
				int nb = (x > 0 && was[i - 1]) + (x < GBA_W - 1 && was[i + 1]) + (y > 0 && was[i - GBA_W]) + (y < maxY - 1 && was[i + GBA_W]);
				if (nb <= 1) opaque[i] = 0;
			}
		}
		/* (and specks: pieces under 16 pixels, 8-connected) */
		int* q = malloc(sizeof(int) * GBA_W * GBA_H);
		uint8_t* done = calloc(GBA_W * GBA_H, 1);
		for (int s0 = 0; q && done && s0 < GBA_W * maxY; ++s0) {
			if (!opaque[s0] || done[s0]) continue;
			int head = 0, tail = 0;
			q[tail++] = s0;
			done[s0] = 1;
			while (head < tail) {
				int i = q[head++], x = i % GBA_W, y = i / GBA_W;
				for (int dy = -1; dy <= 1; ++dy) {
					for (int dx = -1; dx <= 1; ++dx) {
						int nx = x + dx, ny = y + dy, j = ny * GBA_W + nx;
						if (nx < 0 || nx >= GBA_W || ny < 0 || ny >= maxY || !opaque[j] || done[j]) continue;
						done[j] = 1;
						q[tail++] = j;
					}
				}
			}
			if (tail < 16) {
				for (int k = 0; k < tail; ++k) opaque[q[k]] = 0;
			}
		}
		free(q);
		free(done);
	}
	if (L->shadow[0] && L->shadowReach > 0) {
		/* (logo.shadow: row by row, each shadow pixel kept or not) */
		int reach = L->shadowReach;
		uint8_t* shade = calloc(GBA_W * GBA_H, 1); /* 1 shadow, 2 shadow kept */
		for (int i = 0; shade && i < GBA_W * maxY; ++i) {
			if (!opaque[i]) continue;
			uint32_t c = fg[i];
			int r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
			for (int k = 0; k < 2 && L->shadow[k]; ++k) {
				uint32_t e = L->shadow[k];
				if (abs(r - (int) (e >> 16 & 0xFF)) + abs(g - (int) (e >> 8 & 0xFF)) + abs(b - (int) (e & 0xFF)) < 12) shade[i] = 1;
			}
		}
		for (int y = 0; shade && y < maxY; ++y) {
			for (int x = 0; x < GBA_W; ++x) {
				int i = y * GBA_W + x;
				if (shade[i] != 1) continue;
				bool keep = false;
				for (int dy = 1; dy <= reach && !keep; ++dy) {
					for (int dx = 0; dx <= reach && !keep; ++dx) {
						int X = x - dx, Y = y - dy, j = Y * GBA_W + X;
						if (X >= 0 && Y >= 0 && opaque[j] && shade[j] != 1) keep = true;
					}
				}
				if (keep) shade[i] = 2;
				else opaque[i] = 0;
			}
		}
		free(shade);
	}
	if (L->innerBlack && title) inner_black(L, opaque, fg, title);
	if (L->fillHoles) fill_holes(L, opaque, fg);
	uint8_t* soft = (L->stray.dark || L->stray.any) && title ? malloc(GBA_W * GBA_H) : NULL; /* (logo.stray: how solid each pixel is) */
	if (soft) memset(soft, 255, GBA_W * GBA_H);
	if (soft && L->stray.dark) stray_clear(L, opaque, fg, title, soft);
	if (soft && L->stray.any) stray_any(L, opaque, fg, title, soft);
	for (int y = 0; y < maxY; ++y) {
		for (int x = 0; x < GBA_W; ++x) {
			if (!opaque[y * GBA_W + x]) continue;
			++count;
			if (x < x0) x0 = x;
			if (x > x1) x1 = x;
			if (y < y0) y0 = y;
			if (y > y1) y1 = y;
		}
	}
	bool ok = false;
	if (count >= 400) {
		/* (logo.rim: room for it on every side, past the screen's edge too) */
		x0 -= L->rim.px, y0 -= L->rim.px, x1 += L->rim.px, y1 += L->rim.px;
		int w = x1 - x0 + 1, h = y1 - y0 + 1;
		uint8_t* rgba = malloc((size_t) w * h * 4);
		for (int y = 0; rgba && y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				uint8_t* o = &rgba[(y * w + x) * 4];
				if (L->rim.px && !logo_at(opaque, x0 + x, y0 + y)) {
					rim_pixel(L, opaque, title, x0 + x, y0 + y, o);
					continue;
				}
				int i = (y0 + y) * GBA_W + x0 + x;
				uint32_t c = fg[i];
				o[0] = c & 0xFF;
				o[1] = (c >> 8) & 0xFF;
				o[2] = (c >> 16) & 0xFF;
				o[3] = !opaque[i] ? 0 : soft ? soft[i] : 255;
				if (!opaque[i] && L->clearBlack) o[0] = o[1] = o[2] = 0; /* (logo.clearBlack) */
			}
		}
		int dist = 0, like = rgba ? logo_print_check(gameCode, rgba, w, h, &dist) : -1;
		if (!want && like >= 0) /* (the harness: says how it compares, for the logo cases) */
			fprintf(stderr, "logo print: %s (%d.%03d)\n", like ? "like" : "unlike", dist / 1000, dist % 1000);
		if (unknownRom && like == 0) {
			/* The release's logo from a ROM GBA DS doesn't know, not like the release's
			 * (GEN-24): not kept; the game's name meanwhile, and this ROM file isn't
			 * tried again by this version */
			fprintf(stderr, "logo: %s from %s (CRC32 %08x, not a known dump) is %dx%d, not like the release's logo "
			                "(print %d.%03d off): not kept\n",
			        gameCode, romPath, romCrc, w, h, dist / 1000, dist % 1000);
			unlike_mark(outPng, romPath);
			free(rgba);
			free(back);
			free(fg);
			free(opaque);
			free(inMask);
			free(title);
			free(soft);
			return false;
		}
		/* (the temporary file is this process's and this copy of the code's
		 * own: two copies of a libretro core, RetroArch's run-ahead one, can
		 * make the same logo at once; outPng only ever appears whole) */
		char tmp[1100];
#ifdef __wasi__
		snprintf(tmp, sizeof(tmp), "%s.%lx.tmp", outPng, (unsigned long) (uintptr_t) &cancelAll);
#else
		snprintf(tmp, sizeof(tmp), "%s.%ld-%lx.tmp", outPng, (long) getpid(), (unsigned long) (uintptr_t) &cancelAll);
#endif
		ok = rgba && stbi_write_png(tmp, w, h, 4, rgba, w * 4) && rename(tmp, outPng) == 0;
		if (!ok) unlink(tmp);
		if (ok) fresh_put(romPath, outPng, rgba, w, h);
		else free(rgba);
		fprintf(stderr, "logo: %s %dx%d -> %s\n", gameCode, w, h, ok ? outPng : "write failed");
		if (ok) failed_mark(outPng, false);
	} else {
		fprintf(stderr, "logo: %s not found on the title screen (%d px)\n", gameCode, count);
		failed_mark(outPng, true); /* (not again at every start: logo_failed) */
	}
	free(back);
	free(fg);
	free(opaque);
	free(inMask);
	free(title);
	free(soft);
	return ok;
}

bool logo_extract(const char* romPath, const char* gameCode, const char* outPng) {
	return extract(romPath, gameCode, outPng, NULL);
}

uint32_t logo_mod_crc(const char* code, uint32_t romCrc) {
	const MapProfile* prof = profile_find(code);
	return prof && !prof->logoPerRom && profile_known_mod(code, romCrc) ? romCrc : 0;
}

void logo_cache_path(const char* stateDir, const char* code, uint32_t romCrc, uint32_t fileCrc, char* out, size_t n) {
	const MapProfile* prof = profile_find(code);
	if (prof && prof->logoPerRom && fileCrc) {
		snprintf(out, n, "%s/logos/%.4s-%08X.png", stateDir, code, fileCrc);
		return;
	}
	uint32_t mod = logo_mod_crc(code, romCrc);
	char key[16];
	if (mod) snprintf(key, sizeof(key), "%.4s-%08X", code, mod);
	else snprintf(key, sizeof(key), "%.4s", code);
	const LogoSpec* spec = profile_logo_spec(prof, mod); /* (a known mod's own recipe, if it has one) */
	if (spec && spec->rev) snprintf(out, n, "%s/logos/%s-r%d.png", stateDir, key, spec->rev);
	else snprintf(out, n, "%s/logos/%s.png", stateDir, key);
}

/* ------------------------------------------------------------ queue */

typedef struct Job {
	char rom[1024], code[5], out[1024];
	uint32_t crc; /* the known mod it's for, or 0 (GEN-20) */
	bool urgent; /* runs while the queue's paused: the game being started or played */
	struct Job* next;
} Job;

static pthread_mutex_t qlock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t qcond = PTHREAD_COND_INITIALIZER;
static Job* queue;
static bool running, stopping;
static pthread_t thread;
static volatile uint32_t generation;
static int pending, finished; /* jobs queued or running / done since the queue last went idle */
static bool paused; /* a game's playing: only urgent jobs run */
static char current[5]; /* the code of the job running, "" if none */

static bool exists(const char* p) {
	struct stat st;
	return stat(p, &st) == 0;
}

#ifdef __3DS__
/* A logo that couldn't be made is noted beside where it would be, so the
 * console doesn't run the game's title screen again at every start. */
static void none_path(const char* out, char* p, size_t n) {
	snprintf(p, n, "%s.none", out);
}
#endif

/* False: called off (logo_yield), the job kept for later. */
static bool do_job(Job* j) {
	if (!exists(j->out)) {
#ifdef __3DS__
		Uint32 t0 = SDL_GetTicks();
		openFailed = false;
		bool ok = extract(j->rom, j->code, j->out, &j->crc);
		fprintf(stderr, "logo: %s %s after %u ms\n", j->code, ok ? "made" : stopped() ? "stopped" : "not made", (unsigned) (SDL_GetTicks() - t0));
		if (!ok && !stopped() && !openFailed) {
			char none[1100];
			none_path(j->out, none, sizeof(none));
			FILE* f = fopen(none, "w");
			if (f) fclose(f);
		}
#else
		extract(j->rom, j->code, j->out, &j->crc);
#endif
		if (onWorker && cancelJob && !exists(j->out)) return false;
	}
	free(j);
	__atomic_add_fetch(&generation, 1, __ATOMIC_SEQ_CST);
	return true;
}

/* (qlock held) the first job, or while paused the first urgent one; NULL if none */
static Job* take_job(void) {
	Job** at = &queue;
	while (*at && paused && !(*at)->urgent) at = &(*at)->next;
	Job* j = *at;
	if (j) *at = j->next;
	return j;
}

/* (qlock held) a job taken from the queue, done with the lock let go meanwhile.
 * One called off for a game starting (only on the worker: logo_request) goes
 * back in the queue, after the urgent ones, to be made once the list is back. */
static void run_job(Job* j) {
	snprintf(current, sizeof(current), "%s", j->code);
	cancelJob = false;
#ifdef __3DS__
	jobWanted = j->urgent;
#endif
	pthread_mutex_unlock(&qlock);
	double tJob = trace_ms();
	char jobCode[8];
	snprintf(jobCode, sizeof(jobCode), "%.4s", j->code); /* (do_job frees the job when it is done) */
	const bool jobUrgent = j->urgent;
	bool done = do_job(j);
	if (traceOn && done) {
		trace("logo: %s extraction took %.0f ms%s", jobCode, trace_ms() - tJob, jobUrgent ? " (asked for by the game being played)" : "");
		TRACE_ADD("logo.extract_ms", trace_ms() - tJob);
	}
	pthread_mutex_lock(&qlock);
	current[0] = 0;
	cancelJob = false;
	if (done) {
		--pending;
		++finished;
	} else {
		fprintf(stderr, "logo: %s put off (a game is starting)\n", j->code);
		j->urgent = false;
		Job** tail = &queue;
		while (*tail && (*tail)->urgent) tail = &(*tail)->next;
		j->next = *tail;
		*tail = j;
	}
}

static void* worker(void* arg) {
	(void) arg;
	trace_thread("gbads-logo");
	/* background work: let the game (and its audio) have the CPU first */
#if !defined(__wasi__) && !defined(_WIN32) && !defined(__APPLE__) /* (a thread of its own: Linux; macOS and Windows keep the default) */
	setpriority(PRIO_PROCESS, (id_t) syscall(SYS_gettid), 19);
#endif
#if defined(__ANDROID__) && !defined(GBADS_LIBRETRO)
	android_pin_worker_thread("logo extraction");
#endif
	onWorker = true;
	pthread_mutex_lock(&qlock);
	while (!stopping) {
#ifdef __3DS__
		if (held() && !(queue && queue->urgent)) { /* (a job waits to start, too: it begins by reading its ROM) */
			pthread_mutex_unlock(&qlock);
			SDL_Delay(50);
			pthread_mutex_lock(&qlock);
			continue;
		}
#endif
		Job* j = take_job();
		if (!j) {
			pthread_cond_wait(&qcond, &qlock);
			continue;
		}
		run_job(j);
		pthread_cond_broadcast(&qcond);
	}
	pthread_mutex_unlock(&qlock);
	return NULL;
}

/* Outputs already tried this run. A job that couldn't make its file (the
 * logo not found on the title screen, or the folder not writable) isn't
 * queued again until the next start: each finished job makes the game list
 * reload its logos, which asked for the missing one again, so one failure
 * looped for ever (and "Preparing games" counted up without end). */
static char (*tried)[2100];
static int nTried, capTried;

static bool tried_before(const char* out) {
	for (int i = 0; i < nTried; ++i) {
		if (!strcmp(tried[i], out)) return true;
	}
	if (nTried == capTried) {
		int cap = capTried ? capTried * 2 : 32;
		char (*t)[2100] = realloc(tried, sizeof(*tried) * cap);
		if (!t) return false;
		tried = t;
		capTried = cap;
	}
	snprintf(tried[nTried++], sizeof(*tried), "%s", out);
	return false;
}

static void enqueue(const char* romPath, const char* gameCode, uint32_t crc, const char* outPng) {
	pthread_mutex_lock(&qlock);
	for (Job* j = queue; j; j = j->next) {
		if (!strcmp(j->out, outPng) && !strcmp(j->rom, romPath)) {
			pthread_mutex_unlock(&qlock);
			return;
		}
	}
	/* (per ROM: one refused for being another version leaves the file to the
	 * others, GEN-20; and apart while a game's played, as its own patches
	 * apply there) */
	char key[2100];
	snprintf(key, sizeof(key), "%s%s|%s", paused ? "game:" : "", outPng, romPath);
	if (logo_failed(outPng) || (!crc && unlike_marked(outPng, romPath)) || tried_before(key)) {
		pthread_mutex_unlock(&qlock);
		return;
	}
	Job* j = calloc(1, sizeof(*j));
	if (!j) {
		pthread_mutex_unlock(&qlock);
		return;
	}
	snprintf(j->rom, sizeof(j->rom), "%s", romPath);
	snprintf(j->code, sizeof(j->code), "%.4s", gameCode);
	snprintf(j->out, sizeof(j->out), "%s", outPng);
	j->crc = crc;
	j->urgent = paused; /* (asked for by the game being played: its own logo) */
	if (!pending) finished = 0;
	++pending;
	Job** tail = &queue;
	if (j->urgent) {
		while (*tail && (*tail)->urgent) tail = &(*tail)->next; /* (after the other urgent ones) */
		j->next = *tail;
	} else {
		while (*tail) tail = &(*tail)->next;
	}
	*tail = j;
	/* (emu_sync_work: the regression tests, a core's choice: inline too, like the web build) */
	if (!running && !emu_sync_work()) running = pthread_create(&thread, NULL, worker, NULL) == 0;
	if (!running) {
		/* no threads (the web build), or emu_sync_work: the work now */
#ifdef __wasi__
		/* (the web build: only a game's own logo, asked for while it's
		 * played; the rest one a frame, logo_step, so the game list shows
		 * at once and the logos fill in, as a thread's would) */
		if (!j->urgent) {
			pthread_mutex_unlock(&qlock);
			return;
		}
		for (Job** at = &queue; *at;) {
			Job* q = *at;
			if (!q->urgent) {
				at = &q->next;
				continue;
			}
			*at = q->next;
			do_job(q);
			--pending;
			++finished;
		}
#else
		while (queue) {
			Job* q = queue;
			queue = q->next;
			do_job(q);
			--pending;
			++finished;
		}
#endif
		pthread_mutex_unlock(&qlock);
		return;
	}
	pthread_cond_signal(&qcond);
	pthread_mutex_unlock(&qlock);
}

/* The web build (no threads): the next job, as the worker would take it (while
 * a game's played, only urgent ones), once a frame: the game list and the
 * game call it before each frame they draw. Elsewhere a thread does them. */
#ifdef __wasi__
void logo_step(void) {
	pthread_mutex_lock(&qlock);
	Job* j = take_job();
	if (j) run_job(j);
	pthread_mutex_unlock(&qlock);
}
#endif

void logo_request(const char* romPath, const char* gameCode, uint32_t crc, const char* outPng) {
	if (exists(outPng)) return;
#ifdef __3DS__
	{
		char none[1100];
		none_path(outPng, none, sizeof(none));
		if (exists(none)) return;
	}
#endif
	const MapProfile* p = profile_find_stable(gameCode); /* (as extract's) */
	if (!p || (!p->logo.wait && !p->logo.steps[0].frames)) return;
	enqueue(romPath, gameCode, crc, outPng);
}

void logo_front(const char* gameCode, bool urgent) {
	pthread_mutex_lock(&qlock);
	Job *mine = NULL, **mineTail = &mine;
	for (Job** at = &queue; *at;) {
		Job* j = *at;
		if (!strncmp(j->code, gameCode, 4)) {
			*at = j->next;
			j->next = NULL;
			j->urgent |= urgent;
			*mineTail = j, mineTail = &j->next;
		} else {
			at = &j->next;
		}
	}
	if (mine) {
		*mineTail = queue;
		queue = mine;
		pthread_cond_signal(&qcond);
	}
#ifdef __3DS__
	if (urgent && !strncmp(current, gameCode, 4)) jobWanted = true;
#endif
	pthread_mutex_unlock(&qlock);
}

bool logo_busy(const char* gameCode) {
	pthread_mutex_lock(&qlock);
	bool busy = (gameCode && !strncmp(current, gameCode, 4)) || (!gameCode && current[0]);
	for (Job* j = queue; j && gameCode && !busy; j = j->next) busy = !strncmp(j->code, gameCode, 4);
	pthread_mutex_unlock(&qlock);
	return busy;
}

void logo_yield(const char* gameCode) {
	pthread_mutex_lock(&qlock);
	if (current[0] && strncmp(current, gameCode, 4)) cancelJob = true;
	pthread_mutex_unlock(&qlock);
}
void logo_pause(bool on) {
	pthread_mutex_lock(&qlock);
	paused = on;
	pthread_cond_signal(&qcond);
	pthread_mutex_unlock(&qlock);
}

#ifdef __3DS__
void logo_hold(unsigned ms) {
	if (!paused) holdUntil = SDL_GetTicks() + ms;
}
#endif

void logo_progress(int* done, int* total) {
	pthread_mutex_lock(&qlock);
	*done = finished;
	*total = finished + pending;
	pthread_mutex_unlock(&qlock);
}

uint32_t logo_generation(void) {
	return __atomic_load_n(&generation, __ATOMIC_SEQ_CST);
}

void logo_shutdown(void) {
	cancelAll = true;
	pthread_mutex_lock(&qlock);
	stopping = true;
	while (queue) {
		Job* j = queue;
		queue = j->next;
		free(j);
	}
	pending = 0;
	pthread_cond_signal(&qcond);
	pthread_mutex_unlock(&qlock);
	if (running) pthread_join(thread, NULL);
	/* (as at the start: a libretro core's retro_init can follow, in the same
	 * process, and ask again) */
	pthread_mutex_lock(&qlock);
	running = false;
	stopping = false;
	free(tried);
	tried = NULL;
	nTried = capTried = 0;
	pthread_mutex_unlock(&qlock);
	cancelAll = false;
}
