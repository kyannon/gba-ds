#include "colorpick.h"
#include "i18n.h"
#include "ui.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const SDL_Color C_BG = { 14, 14, 26, 255 };
static const SDL_Color C_TEXT = { 236, 236, 244, 255 };
static const SDL_Color C_DIM = { 140, 140, 172, 255 };
static const SDL_Color C_WELL = { 30, 26, 50, 255 };

static uint32_t hsv_rgb(float h, float s, float v) {
	float c = v * s, x = c * (1 - fabsf(fmodf(h / 60, 2) - 1)), m = v - c, r = 0, g = 0, b = 0;
	if (h < 60) r = c, g = x;
	else if (h < 120) r = x, g = c;
	else if (h < 180) g = c, b = x;
	else if (h < 240) g = x, b = c;
	else if (h < 300) r = x, b = c;
	else r = c, b = x;
	return ((uint32_t) lroundf((r + m) * 255) << 16) | ((uint32_t) lroundf((g + m) * 255) << 8) | (uint32_t) lroundf((b + m) * 255);
}
static void rgb_hsv(uint32_t rgb, float* h, float* s, float* v) {
	float r = ((rgb >> 16) & 0xFF) / 255.0f, g = ((rgb >> 8) & 0xFF) / 255.0f, b = (rgb & 0xFF) / 255.0f;
	float mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b)), d = mx - mn;
	float hh = 0;
	if (d > 0) {
		if (mx == r) hh = fmodf((g - b) / d, 6);
		else if (mx == g) hh = (b - r) / d + 2;
		else hh = (r - g) / d + 4;
		hh *= 60;
		if (hh < 0) hh += 360;
	}
	*h = hh, *s = mx > 0 ? d / mx : 0, *v = mx;
}
static SDL_Color rgb_color(uint32_t rgb) {
	return (SDL_Color) { (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, 255 };
}

typedef struct {
	float u;
	SDL_Rect title, sq, hue, was, now, presets[8], hex, cancel, ok;
	int hintY;
} Geom;

static Geom geom(int scr) {
	SDL_Rect r = screens[scr].rect;
	Geom g;
	g.u = SDL_min(r.h / 768.0f, r.w / 600.0f);
	float u = g.u;
	int m = (int) (18 * u), gap = (int) (14 * u), w = r.w - m * 2;
	g.title = (SDL_Rect) { m, (int) (14 * u), w, (int) (56 * u) };
	int bh = (int) (70 * u), hw = (w - gap) / 2;
	g.cancel = (SDL_Rect) { m, r.h - m - bh, hw, bh };
	g.ok = (SDL_Rect) { m + w - hw, r.h - m - bh, hw, bh };
	g.hintY = g.cancel.y - (int) (26 * u);
	int top = g.title.y + g.title.h + gap, bot = g.hintY - (int) (26 * u);
	int side = SDL_min(bot - top, w * 9 / 20);
	g.sq = (SDL_Rect) { m, top, side, side };
	g.hue = (SDL_Rect) { m + side + gap, top, SDL_max(8, side / 9), side };
	int rx = g.hue.x + g.hue.w + gap, rw = m + w - rx;
	int ph = side / 5;
	g.was = (SDL_Rect) { rx, top, rw / 2, ph };
	g.now = (SDL_Rect) { rx + rw / 2, top, rw - rw / 2, ph };
	int hexH = SDL_min(bh, side / 5);
	g.hex = (SDL_Rect) { rx, top + side - hexH, rw, hexH };
	int py = top + ph + gap, pgap = (int) (8 * u);
	int pph = (g.hex.y - gap - py - pgap) / 2, ppw = (rw - pgap * 3) / 4;
	for (int i = 0; i < 8; ++i) g.presets[i] = (SDL_Rect) { rx + (i % 4) * (ppw + pgap), py + (i / 4) * (pph + pgap), ppw, pph };
	return g;
}

/* the hex keypad: 0-F, then Delete and Done */
static SDL_Rect key_rect(int scr, int i) {
	SDL_Rect r = screens[scr].rect;
	float u = SDL_min(r.h / 768.0f, r.w / 600.0f);
	int m = (int) (18 * u), gap = (int) (10 * u), w = r.w - m * 2;
	int top = (int) (200 * u), rowH = (r.h - m - top - gap * 2) / 3;
	if (i < 16) {
		int kw = (w - gap * 7) / 8;
		return (SDL_Rect) { m + (i % 8) * (kw + gap), top + (i / 8) * (rowH + gap), kw, rowH };
	}
	int kw = (w - gap) / 2;
	return (SDL_Rect) { m + (i - 16) * (kw + gap), top + 2 * (rowH + gap), kw, rowH };
}

static SDL_Texture *sqTex[2], *hueTex[2];
static float sqHue = -1;
static int sqW, sqH;

static void textures(float h) {
	const int n = 64;
	if (!hueTex[0] && !hueTex[1]) {
		SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, 1, 360, 32, SDL_PIXELFORMAT_RGBA32);
		if (s) {
			for (int y = 0; y < 360; ++y) {
				uint32_t c = hsv_rgb((float) y, 1, 1);
				uint8_t* q = (uint8_t*) s->pixels + y * s->pitch;
				q[0] = c >> 16, q[1] = c >> 8, q[2] = c, q[3] = 255;
			}
			int w, hh;
			ui_load_surface(s, hueTex, &w, &hh, true);
		}
	}
	if (sqHue != h) {
		ui_free_image(sqTex);
		sqHue = h;
		SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, n, n, 32, SDL_PIXELFORMAT_RGBA32);
		if (s) {
			for (int y = 0; y < n; ++y) {
				for (int x = 0; x < n; ++x) {
					uint32_t c = hsv_rgb(h, x / (float) (n - 1), 1 - y / (float) (n - 1));
					uint8_t* q = (uint8_t*) s->pixels + y * s->pitch + x * 4;
					q[0] = c >> 16, q[1] = c >> 8, q[2] = c, q[3] = 255;
				}
			}
			ui_load_surface(s, sqTex, &sqW, &sqH, true);
		}
	}
}

static void ring(int scr, int x, int y, int r, SDL_Color fill) {
	ui_fill_round(scr, (SDL_Rect) { x - r - 2, y - r - 2, r * 2 + 4, r * 2 + 4 }, (SDL_Color) { 0, 0, 0, 255 }, r + 2);
	ui_fill_round(scr, (SDL_Rect) { x - r, y - r, r * 2, r * 2 }, (SDL_Color) { 255, 255, 255, 255 }, r);
	int k = SDL_max(1, r * 2 / 3);
	ui_fill_round(scr, (SDL_Rect) { x - k, y - k, k * 2, k * 2 }, fill, k);
}

typedef struct {
	const char* title;
	uint32_t was;
	const uint32_t* presets;
	float h, s, v;
	int preset;            /* the last preset X stepped to */
	bool keypad;
	char hex[8];
	int hexLen, keySel;    /* the keypad's text and its selected key */
	int sel;               /* 0 the picker, 1 Cancel, 2 OK (the D-pad's down from the picker) */
} Pick;

static void draw(int scr, const Pick* p) {
	SDL_Rect r = screens[scr].rect;
	Geom g = geom(scr);
	float u = g.u;
	int cap = (int) (20 * u), small = (int) (14 * u), rad = (int) (12 * u);
	ui_backdrop(scr, (SDL_Rect) { 0, 0, r.w, r.h });
	ui_font_text(scr, TF_BOLD, r.w / 2, g.title.y + g.title.h / 2, ui_fit_cap(TF_BOLD, 24 * u, r.w - (int) (40 * u), p->title), p->title, C_TEXT, 0);
	uint32_t now = hsv_rgb(p->h, p->s, p->v);
	if (p->keypad) {
		SDL_Rect f = { g.title.x, g.title.y + g.title.h + (int) (10 * u), g.title.w, (int) (90 * u) };
		ui_fill_round(scr, f, C_WELL, rad);
		char shown[16];
		snprintf(shown, sizeof(shown), "#%s%s", p->hex, p->hexLen < 6 && (SDL_GetTicks() / 500) & 1 ? "|" : "");
		ui_font_text(scr, TF_BOLD, f.x + f.w / 2, f.y + f.h / 2, (int) (34 * u), shown, p->hexLen ? C_TEXT : C_DIM, 0);
		bool canDone = p->hexLen == 6 || p->hexLen == 3;
		for (int i = 0; i < 18; ++i) {
			SDL_Rect k = key_rect(scr, i);
			ui_key(scr, k, rad, i == p->keySel ? KEY_SEL : KEY_PLAIN);
			char t[8];
			snprintf(t, sizeof(t), "%X", i);
			const char* lab = i < 16 ? t : i == 16 ? N_("Delete") : N_("Done");
			ui_font_text(scr, TF_BOLD, k.x + k.w / 2, k.y + k.h / 2, cap, lab, i == 17 && !canDone ? C_DIM : C_TEXT, 0);
		}
		return;
	}
	textures(p->h);
	ui_image(scr, sqTex, sqW, sqH, "stretch", &g.sq);
	ui_image(scr, hueTex, 1, 360, "stretch", &g.hue);
	ring(scr, g.sq.x + (int) lroundf(p->s * g.sq.w), g.sq.y + (int) lroundf((1 - p->v) * g.sq.h), SDL_max(6, g.sq.w / 28), rgb_color(now));
	int hy = g.hue.y + (int) lroundf(p->h / 360 * g.hue.h);
	ui_fill_round(scr, (SDL_Rect) { g.hue.x - 6, hy - 6, g.hue.w + 12, 12 }, (SDL_Color) { 0, 0, 0, 255 }, 5);
	ui_fill_round(scr, (SDL_Rect) { g.hue.x - 4, hy - 4, g.hue.w + 8, 8 }, (SDL_Color) { 255, 255, 255, 255 }, 3);
	ui_fill(scr, g.was, rgb_color(p->was));
	ui_fill(scr, g.now, rgb_color(now));
	ui_font_text(scr, TF_BOLD, g.was.x + (int) (8 * u), g.was.y + g.was.h - small, small, N_("Now"), C_TEXT, -1);
	ui_font_text(scr, TF_BOLD, g.now.x + (int) (8 * u), g.now.y + g.now.h - small, small, N_("New"), C_TEXT, -1);
	for (int i = 0; i < 8; ++i) {
		SDL_Rect q = g.presets[i];
		bool on = p->presets[i] == now;
		int e = on ? SDL_max(3, q.h / 10) : 2;
		ui_fill_round(scr, q, on ? C_TEXT : (SDL_Color) { 58, 54, 80, 255 }, rad);
		ui_fill_round(scr, (SDL_Rect) { q.x + e, q.y + e, q.w - e * 2, q.h - e * 2 }, rgb_color(p->presets[i]), SDL_max(1, rad - e));
	}
	char hv[12];
	snprintf(hv, sizeof(hv), "#%06X", (unsigned) now);
	ui_fill_round(scr, g.hex, C_WELL, rad);
	ui_font_text(scr, TF_BOLD, g.hex.x + g.hex.w / 2, g.hex.y + g.hex.h / 2, SDL_min(cap, g.hex.h * 2 / 5), hv, C_TEXT, 0);
	const char* keys = N_("D-pad picks a color   L1 / R1 hue   X presets   Y hex");
	ui_font_text(scr, TF_BODY, r.w / 2, g.hintY, ui_fit_cap(TF_BODY, small, r.w - (int) (20 * u), keys), keys, C_DIM, 0);
	ui_key(scr, g.cancel, rad, p->sel == 1 ? KEY_SEL : KEY_PLAIN);
	ui_font_text(scr, TF_BOLD, g.cancel.x + g.cancel.w / 2, g.cancel.y + g.cancel.h / 2, cap, N_("Cancel"), C_TEXT, 0);
	ui_key(scr, g.ok, rad, p->sel != 1 ? KEY_SEL : KEY_PLAIN);
	ui_font_text(scr, TF_BOLD, g.ok.x + g.ok.w / 2, g.ok.y + g.ok.h / 2, cap, N_("OK"), C_TEXT, 0);
}

static void keypad_done(Pick* p) {
	if (p->hexLen != 6 && p->hexLen != 3) return;
	char full[8];
	if (p->hexLen == 3) snprintf(full, sizeof(full), "%c%c%c%c%c%c", p->hex[0], p->hex[0], p->hex[1], p->hex[1], p->hex[2], p->hex[2]);
	else snprintf(full, sizeof(full), "%s", p->hex);
	rgb_hsv((uint32_t) strtoul(full, NULL, 16) & 0xFFFFFF, &p->h, &p->s, &p->v);
	p->keypad = false;
}
static void keypad_press(Pick* p, int i) {
	if (i == 16) {
		if (p->hexLen) p->hex[--p->hexLen] = 0;
	} else if (i == 17) {
		keypad_done(p);
	} else if (p->hexLen < 6) {
		p->hex[p->hexLen++] = "0123456789ABCDEF"[i], p->hex[p->hexLen] = 0;
	}
}

bool colorpick_run(const char* title, uint32_t* rgb, const uint32_t presets[8]) {
	Pick p = { 0 };
	p.title = title, p.was = *rgb & 0xFFFFFF, p.presets = presets, p.preset = -1, p.sel = 0;
	rgb_hsv(p.was, &p.h, &p.s, &p.v);
	bool blocked[B_COUNT];
	memcpy(blocked, btnNow, sizeof(blocked)); /* (the press that opened it) */
	int drag = 0, repeat = 0;
	int result = -1; /* 0 cancel, 1 OK */
	while (result < 0) {
		if (!ui_events()) break;
		ui_tick();
		ui_read_buttons();
		for (int b = 0; b < B_COUNT; ++b) blocked[b] = blocked[b] && btnNow[b];
#define PRESSED(b) (btn_pressed(b) && !blocked[b])
		int scr = ui_touch_screen();
		Geom g = geom(scr);
		Pointer pt;
		while (ui_next_pointer(&pt)) {
			if (pt.screen != scr) continue;
			int x = pt.x, y = pt.y;
			SDL_Point q = { x, y };
			if (p.keypad) {
				if (pt.kind != 1) continue;
				for (int i = 0; i < 18; ++i) {
					SDL_Rect k = key_rect(scr, i);
					if (SDL_PointInRect(&q, &k)) p.keySel = i, keypad_press(&p, i);
				}
				continue;
			}
			if (pt.kind == 1) {
				SDL_Rect sq = { g.sq.x - 10, g.sq.y - 10, g.sq.w + 20, g.sq.h + 20 }, hue = { g.hue.x - 12, g.hue.y - 10, g.hue.w + 24, g.hue.h + 20 };
				drag = SDL_PointInRect(&q, &sq) ? 1 : SDL_PointInRect(&q, &hue) ? 2 : 0;
				for (int i = 0; i < 8; ++i)
					if (SDL_PointInRect(&q, &g.presets[i])) rgb_hsv(presets[i], &p.h, &p.s, &p.v), p.preset = i;
				if (SDL_PointInRect(&q, &g.hex)) p.keypad = true, p.hexLen = 0, p.hex[0] = 0, p.keySel = 0;
				if (SDL_PointInRect(&q, &g.cancel)) result = 0;
				if (SDL_PointInRect(&q, &g.ok)) result = 1;
			} else if (pt.kind == 2) {
				drag = 0;
				continue;
			}
			if (drag == 1) {
				p.s = SDL_clamp((float) (x - g.sq.x) / g.sq.w, 0.0f, 1.0f);
				p.v = SDL_clamp(1 - (float) (y - g.sq.y) / g.sq.h, 0.0f, 1.0f);
			} else if (drag == 2) {
				p.h = SDL_clamp((float) (y - g.hue.y) / g.hue.h * 360, 0.0f, 359.9f);
			}
		}
		if (p.keypad) {
			int k = p.keySel;
			if (PRESSED(B_LEFT)) k = k >= 16 ? 16 + (k - 16 + 1) % 2 : k / 8 * 8 + (k % 8 + 7) % 8;
			if (PRESSED(B_RIGHT)) k = k >= 16 ? 16 + (k - 16 + 1) % 2 : k / 8 * 8 + (k % 8 + 1) % 8;
			if (PRESSED(B_DOWN)) k = k < 8 ? k + 8 : k < 16 ? 16 + (k % 8 >= 4) : k % 2 * 4;
			if (PRESSED(B_UP)) k = k < 8 ? 16 + (k >= 4) : k < 16 ? k - 8 : 8 + (k - 16) * 4;
			p.keySel = k;
			if (PRESSED(B_A)) keypad_press(&p, k);
			if (PRESSED(B_B) || PRESSED(B_Y)) p.keypad = false;
			if (PRESSED(B_START)) keypad_done(&p);
		} else {
			/* the D-pad moves the colour in the square; held, faster */
			bool any = btnNow[B_LEFT] || btnNow[B_RIGHT] || btnNow[B_UP] || btnNow[B_DOWN];
			repeat = any ? repeat + 1 : 0;
			float step = repeat > 30 ? 0.03f : 0.01f;
			if (p.sel == 0 && (repeat == 1 || repeat > 12)) {
				if (btnNow[B_LEFT] && !blocked[B_LEFT]) p.s = SDL_max(0.0f, p.s - step);
				if (btnNow[B_RIGHT] && !blocked[B_RIGHT]) p.s = SDL_min(1.0f, p.s + step);
				if (btnNow[B_UP] && !blocked[B_UP]) p.v = SDL_min(1.0f, p.v + step);
				if (btnNow[B_DOWN] && !blocked[B_DOWN]) p.v = SDL_max(0.0f, p.v - step);
			} else if (p.sel) {
				if (PRESSED(B_LEFT) || PRESSED(B_RIGHT)) p.sel = p.sel == 1 ? 2 : 1;
				if (PRESSED(B_UP)) p.sel = 0;
			}
			if (btnNow[B_L] || btnNow[B_R]) {
				float d = btnNow[B_R] ? 2.0f : -2.0f;
				p.h = fmodf(p.h + d + 360.0f, 360.0f);
			}
			if (PRESSED(B_X)) {
				p.preset = (p.preset + 1) % 8;
				rgb_hsv(presets[p.preset], &p.h, &p.s, &p.v);
			}
			if (PRESSED(B_Y)) p.keypad = true, p.hexLen = 0, p.hex[0] = 0, p.keySel = 0;
			if (PRESSED(B_SELECT)) p.sel = p.sel ? 0 : 2; /* (to the buttons and back) */
			if (PRESSED(B_A) || PRESSED(B_START)) result = p.sel == 1 ? 0 : 1;
			if (PRESSED(B_B)) result = 0;
		}
#undef PRESSED
		ui_clear();
		ui_draw_backdrop();
		draw(scr, &p);
		ui_present();
		SDL_Delay(15);
	}
	ui_free_image(sqTex);
	sqHue = -1;
	ui_read_buttons();
	ui_read_buttons();
	if (result != 1) return false;
	*rgb = hsv_rgb(p.h, p.s, p.v);
	return true;
}
