/* The HUD's second screen drawn from layers (hud.h's HudLayerHooks, gba-ds.cfg's hud_layers): the backdrop is a
 * texture sent only when it changes, and the HUD's pieces (a pixel to a GBA pixel) and the big map are textures of
 * their own that the GPU lays over it as the picture is drawn (ui_image_pixels_over). A frame then sends the rows
 * that moved, not the whole 480x320 picture: on the 3DS that picture was 600 KB a frame through the GPU's copy.
 * Where a view can't draw layers (the Smooth filter, an upscaler), they are flattened into one picture as before. */
#include "hud_layers.h"
#include "ui.h"
#include <SDL.h>
#include <stdlib.h>
#include <string.h>

static struct {
	bool on;
	SDL_Texture* baseTex[2]; /* hud.hudCanvas, the backdrop alone */
	SDL_Texture* overTex[2];
	SDL_Texture* mapTex[2];
	SDL_Texture* flatTex[2]; /* the layers flattened, where they can't be drawn as layers */
	uint32_t* over;  /* the pieces as the textures have them: alpha 0 where nothing (GBA_W x GBA_H) */
	uint32_t* build; /* this frame's */
	bool row[GBA_H], use[GBA_H]; /* rows of over, of build with a piece in them */
	int16_t span[GBA_H][2], buildSpan[GBA_H][2]; /* the first and last pixel of a piece in those rows */
	uint32_t *mapPx, *mapBuild; /* the big map's box, rows mapTexW apart */
	int mapTexW, mapTexH;
	HudRect mapSrc, mapDst; /* the map's part of mapTex, and its place on the canvas (w 0: no big map) */
	uint32_t* flat;
	unsigned gen, flatGen; /* a count of changes to the layers (from 1), and as of the flattened picture */
	/* what each view's textures don't have yet */
	struct {
		bool base, map, flat;
		unsigned overStrips; /* bit i: rows 8i to 8i + 7 of over */
	} old[2];
	Uint32 tried[2]; /* when a view's textures were last asked for */
} L = { .gen = 1 };

void hud_layers_stale(void) {
	for (int v = 0; v < 2; ++v) L.old[v].base = L.old[v].map = L.old[v].flat = true, L.old[v].overStrips = (1u << (GBA_H / 8)) - 1;
	++L.gen;
}

/* ---- hud.c's hooks */

static void base_changed(void) {
	for (int v = 0; v < 2; ++v) L.old[v].base = true;
	++L.gen;
}

/* A frame's pieces are made in build, from a clean sheet */
static uint32_t* over_begin(void) {
	for (int y = 0; y < GBA_H; ++y) {
		if (!L.use[y]) continue;
		memset(&L.build[y * GBA_W + L.buildSpan[y][0]], 0, (size_t) (L.buildSpan[y][1] - L.buildSpan[y][0] + 1) * 4);
		L.use[y] = false;
	}
	return L.build;
}

static void over_span(int y, int lo, int hi) {
	if (y < 0 || y >= GBA_H) return;
	if (!L.use[y]) L.use[y] = true, L.buildSpan[y][0] = (int16_t) lo, L.buildSpan[y][1] = (int16_t) hi;
	else L.buildSpan[y][0] = (int16_t) SDL_min(L.buildSpan[y][0], lo), L.buildSpan[y][1] = (int16_t) SDL_max(L.buildSpan[y][1], hi);
}

/* ... and the rows that differ from the textures' go into over, to be sent */
static void over_end(void) {
	for (int y = 0; y < GBA_H; ++y) {
		if (!L.use[y] && !L.row[y]) continue;
		/* (only the stretch either row has pieces in: the rest is clear in both) */
		int x0 = GBA_W, x1 = -1;
		if (L.row[y]) x0 = L.span[y][0], x1 = L.span[y][1];
		if (L.use[y]) x0 = SDL_min(x0, L.buildSpan[y][0]), x1 = SDL_max(x1, L.buildSpan[y][1]);
		L.row[y] = L.use[y];
		L.span[y][0] = L.buildSpan[y][0], L.span[y][1] = L.buildSpan[y][1];
		if (!memcmp(&L.over[y * GBA_W + x0], &L.build[y * GBA_W + x0], (size_t) (x1 - x0 + 1) * 4)) continue;
		memcpy(&L.over[y * GBA_W + x0], &L.build[y * GBA_W + x0], (size_t) (x1 - x0 + 1) * 4);
		for (int v = 0; v < 2; ++v) L.old[v].overStrips |= 1u << (y / 8);
		++L.gen;
	}
}

static void map_off(void) {
	if (L.mapSrc.w) L.mapSrc.w = 0, ++L.gen;
}

static uint32_t* map_box(int w, int h, int* stride) {
	if (w > L.mapTexW || h > L.mapTexH) return NULL;
	*stride = L.mapTexW;
	return L.mapBuild;
}

static void map_end(int w, int h, HudRect dst) {
	HudRect src = { 0, 0, w, h };
	bool same = L.mapSrc.w == w && L.mapSrc.h == h && !memcmp(&L.mapDst, &dst, sizeof(dst));
	for (int y = 0; y < h && same; ++y) same = !memcmp(&L.mapPx[y * L.mapTexW], &L.mapBuild[y * L.mapTexW], (size_t) w * 4);
	if (same) return;
	for (int y = 0; y < h; ++y) memcpy(&L.mapPx[y * L.mapTexW], &L.mapBuild[y * L.mapTexW], (size_t) w * 4);
	L.mapSrc = src, L.mapDst = dst;
	for (int v = 0; v < 2; ++v) L.old[v].map = true;
	++L.gen;
}

static const HudLayerHooks hooks = { base_changed, over_begin, over_span, over_end, map_box, map_end, map_off };

/* ---- the textures */

static void textures_free(void) {
	for (int i = 0; i < 2; ++i) {
		if (L.baseTex[i]) SDL_DestroyTexture(L.baseTex[i]);
		if (L.overTex[i]) SDL_DestroyTexture(L.overTex[i]);
		if (L.mapTex[i]) SDL_DestroyTexture(L.mapTex[i]);
		if (L.flatTex[i]) SDL_DestroyTexture(L.flatTex[i]);
		L.baseTex[i] = L.overTex[i] = L.mapTex[i] = L.flatTex[i] = NULL;
		L.tried[i] = 0;
	}
}

void hud_layers_close(void) {
	textures_free();
	free(L.over), free(L.build), free(L.mapPx), free(L.mapBuild), free(L.flat);
	L.over = L.build = L.mapPx = L.mapBuild = L.flat = NULL;
	L.on = false;
}

const HudLayerHooks* hud_layers_open(const MapProfile* prof) {
	hud_layers_close();
	/* (nor with hud.bgLive: its fade and its held picture are of the whole HUD picture, pieces too) */
	if (!prof || prof->hud.bgLive.layers) return NULL;
	const size_t n = GBA_W * GBA_H;
	L.over = calloc(n, sizeof(uint32_t)), L.build = calloc(n, sizeof(uint32_t));
	L.mapPx = calloc(n, sizeof(uint32_t)), L.mapBuild = calloc(n, sizeof(uint32_t));
	if (!L.over || !L.build || !L.mapPx || !L.mapBuild) {
		hud_layers_close(); /* (no room: the HUD as one picture) */
		return NULL;
	}
	memset(L.row, 0, sizeof(L.row)), memset(L.use, 0, sizeof(L.use));
	L.mapSrc.w = 0;
	L.mapTexW = L.mapTexH = 0;
	/* (the big map's texture: its box on the HUD, to a multiple of 8) */
	const typeof(prof->hud.map)* m = &prof->hud.map;
	if (m->x1) L.mapTexW = (SDL_clamp(m->x1, 0, GBA_W - 1) - SDL_max(m->x0, 0) + 8) & ~7, L.mapTexH = (SDL_clamp(m->y1, 0, GBA_H - 1) - SDL_max(m->y0, 0) + 8) & ~7;
	L.on = true;
	hud_layers_stale();
	return &hooks;
}

/* A view's textures, made when it first shows the HUD (not for the screen that never does) */
static void view_textures(int v) {
	if (L.baseTex[v] && L.overTex[v] && (L.mapTex[v] || !L.mapTexW)) return;
	if (L.tried[v] && SDL_GetTicks() - L.tried[v] < 1000) return; /* (no room: not tried again every frame) */
	L.tried[v] = SDL_GetTicks() | 1;
	if (!L.baseTex[v]) {
		L.baseTex[v] = SDL_CreateTexture(views[v].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, HUD_CW, HUD_CH);
		if (L.baseTex[v]) SDL_SetTextureBlendMode(L.baseTex[v], SDL_BLENDMODE_NONE), L.old[v].base = true;
	}
	if (!L.overTex[v]) {
		L.overTex[v] = SDL_CreateTexture(views[v].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, GBA_W, GBA_H);
		if (L.overTex[v]) SDL_SetTextureBlendMode(L.overTex[v], SDL_BLENDMODE_BLEND), L.old[v].overStrips = (1u << (GBA_H / 8)) - 1;
	}
	if (!L.mapTex[v] && L.mapTexW) {
		L.mapTex[v] = SDL_CreateTexture(views[v].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, L.mapTexW, L.mapTexH);
		if (L.mapTex[v]) SDL_SetTextureBlendMode(L.mapTex[v], SDL_BLENDMODE_BLEND), L.old[v].map = true;
	}
}

/* The picture's layers on one view's textures, what they lack sent */
static void sync_view(int v) {
	view_textures(v);
	if (L.old[v].base && L.baseTex[v]) {
		ui_update_texture(L.baseTex[v], hud.hudCanvas, HUD_CW * 4);
		L.old[v].base = false;
	}
	while (L.old[v].overStrips && L.overTex[v]) {
		unsigned m = L.old[v].overStrips;
		int a = __builtin_ctz(m), b = a;
		/* (a run of strips, over gaps of one: a send has its own cost) */
		while (b + 1 < GBA_H / 8 && (m >> (b + 1) & 1 || (b + 2 < GBA_H / 8 && m >> (b + 2) & 1))) ++b;
		for (int i = a; i <= b; ++i) L.old[v].overStrips &= ~(1u << i);
		ui_update_texture_rows(L.overTex[v], L.over, GBA_W * 4, a * 8, SDL_min(b * 8 + 8, GBA_H) - a * 8);
	}
	if (L.old[v].map && L.mapTex[v]) {
		ui_update_texture(L.mapTex[v], L.mapPx, L.mapTexW * 4);
		L.old[v].map = false;
	}
}

/* The layers as one picture, as hud.hudCanvas would have been without them (for a view that can't draw them) */
static const uint32_t* flatten(void) {
	if (!L.flat) L.flat = malloc(HUD_CW * HUD_CH * sizeof(uint32_t));
	if (!L.flat) return hud.hudCanvas;
	if (L.flatGen != L.gen) {
		memcpy(L.flat, hud.hudCanvas, HUD_CW * HUD_CH * sizeof(uint32_t));
		for (int y = 0; y < GBA_H; ++y) {
			if (!L.row[y]) continue;
			for (int x = 0; x < GBA_W; ++x) {
				uint32_t c = L.over[y * GBA_W + x];
				if (!c) continue;
				uint32_t* o = &L.flat[y * 2 * HUD_CW + x * 2];
				o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = c;
			}
		}
		if (L.mapSrc.w) {
			int q = L.mapDst.w / L.mapSrc.w;
			for (int y = 0; y < L.mapSrc.h; ++y) {
				for (int x = 0; x < L.mapSrc.w; ++x) {
					uint32_t c = L.mapPx[(L.mapSrc.y + y) * L.mapTexW + L.mapSrc.x + x];
					if (!c) continue;
					for (int j = 0; j < q; ++j) {
						uint32_t* o = &L.flat[(L.mapDst.y + y * q + j) * HUD_CW + L.mapDst.x + x * q];
						for (int i = 0; i < q; ++i) o[i] = c;
					}
				}
			}
		}
		L.flatGen = L.gen;
		for (int v = 0; v < 2; ++v) L.old[v].flat = true;
	}
	return L.flat;
}

/* The HUD's second screen on screen s */
void hud_layers_draw(int s, const char* scale, int lcd) {
	int v = screens[s].view;
	if (!ui_pixels_over_ok(s, HUD_CW, HUD_CH, scale, lcd)) {
		const uint32_t* flat = flatten();
		if (!L.flatTex[v]) {
			L.flatTex[v] = SDL_CreateTexture(views[v].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, HUD_CW, HUD_CH);
			if (L.flatTex[v]) SDL_SetTextureBlendMode(L.flatTex[v], SDL_BLENDMODE_NONE);
			L.old[v].flat = true;
		}
		if (L.old[v].flat) ui_update_texture(L.flatTex[v], flat, HUD_CW * 4), L.old[v].flat = false;
		ui_image_pixels(s, L.flatTex, HUD_CW, HUD_CH, scale, lcd);
		return;
	}
	sync_view(v);
	/* the pieces' rows, a layer for each stretch of them (the GPU draws no more than there is) */
	UiLayer layers[8];
	int n = 0;
	int last = -1;
	for (int y = 0; y < GBA_H; ++y) last = L.row[y] ? y : last;
	for (int y = 0; y <= last; ++y) {
		if (!L.row[y]) continue;
		int y1 = y;
		for (int k = y + 1; k <= last && k <= y1 + 8; ++k) y1 = L.row[k] ? k : y1;
		if (n == 6) y1 = last;
		layers[n++] = (UiLayer) { L.overTex, { 0, y, GBA_W, y1 - y + 1 }, { 0, y * 2, HUD_CW, (y1 - y + 1) * 2 } };
		y = y1;
	}
	if (L.mapSrc.w) {
		const HudRect ms = L.mapSrc, md = L.mapDst;
		layers[n++] = (UiLayer) { L.mapTex, { ms.x, ms.y, ms.w, ms.h }, { md.x, md.y, md.w, md.h } };
	}
	ui_image_pixels_over(s, L.baseTex, HUD_CW, HUD_CH, scale, lcd, layers, n);
}

