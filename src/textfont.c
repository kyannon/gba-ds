#include "textfont.h"
#include "ctrfont.h"
#include "fonts_data.h"
#include "pixfont.h"
#include "i18n.h" /* SCRIPT_* */

#pragma GCC diagnostic ignored "-Wunused-function" /* stb_truetype has many we don't call */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#pragma GCC diagnostic pop

#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

/* Each style (bold, body) is a chain of faces: Jost first, then the fallback
 * faces the language's script needs (tf_fallback_*). Every character is drawn
 * from the first face that has it, so Latin text (game titles, numbers) stays
 * in Jost whatever the interface's language, and a script Jost lacks comes
 * from its own font. A face is scaled by its own capital height, so the
 * letters of two faces match; text sits on one baseline. */
#define CHAIN_MAX 10 /* Jost, then tf_fallback_for_script's: up to four regular and four bold script faces */
typedef struct {
	stbtt_fontinfo fi;
	int capUnits; /* height of "H" in font units */
} Face;
static Face chain[TF_COUNT][CHAIN_MAX];
static int chainLen[TF_COUNT];
static bool ready[TF_COUNT];
static pthread_once_t once = PTHREAD_ONCE_INIT;

static bool face_init(Face* f, const unsigned char* ttf) {
	int off = stbtt_GetFontOffsetForIndex(ttf, 0);
	if (off < 0 || !stbtt_InitFont(&f->fi, ttf, off)) return false;
	int x0, y0, x1, y1;
	if (!stbtt_GetCodepointBox(&f->fi, 'H', &x0, &y0, &x1, &y1) || y1 <= 0) return false;
	f->capUnits = y1;
	return true;
}

static void init(void) {
	for (int f = 0; f < TF_COUNT; ++f) {
		const EmbeddedFont* e = &embeddedFonts[f == TF_BOLD ? EMBEDDED_JOST_BOLD_ITALIC : EMBEDDED_JOST_MEDIUM_ITALIC];
		if (!face_init(&chain[f][0], e->ttf)) continue;
		chainLen[f] = 1;
		ready[f] = true;
	}
}

void tf_fallback_clear(void) {
	pthread_once(&once, init);
	for (int f = 0; f < TF_COUNT; ++f)
		if (chainLen[f] > 1) chainLen[f] = 1;
}

bool tf_fallback_add(int font, const unsigned char* ttf) {
	pthread_once(&once, init);
	if (font < 0 || font >= TF_COUNT || !ready[font] || chainLen[font] >= CHAIN_MAX) return false;
	if (!face_init(&chain[font][chainLen[font]], ttf)) return false;
	++chainLen[font];
	return true;
}

/* The face a character comes from and its glyph (Jost's .notdef when none has it). */
static int pick(int font, int cp, int* glyph) {
	for (int k = 0; k < chainLen[font]; ++k) {
		int g = stbtt_FindGlyphIndex(&chain[font][k].fi, cp);
		if (g) {
			*glyph = g;
			return k;
		}
	}
	*glyph = 0;
	return 0;
}

/* The language's own script face goes first (Japanese shapes for the kanji,
 * Traditional's forms, Korean). After it come the others as last resorts, in
 * every language, because a game's or folder's name is the player's own and
 * can be in any script (and the Language list shows each language's own
 * name): Simplified Chinese, Traditional, Japanese (kana, and kanji Chinese
 * lacks), Korean (Hangul). The Chinese bold faces carry whole character sets
 * (tools/make_zh_font.py), the others the characters the catalogues use. */
void tf_fallback_for_script(int script) {
	static const int order[] = { EMBEDDED_NOTO_SC_BOLD, EMBEDDED_NOTO_TC_BOLD, EMBEDDED_NOTO_JP_BOLD, EMBEDDED_NOTO_KR_BOLD };
	int first = script == SCRIPT_HAN_TC ? EMBEDDED_NOTO_TC_BOLD : script == SCRIPT_JP ? EMBEDDED_NOTO_JP_BOLD
	          : script == SCRIPT_KO ? EMBEDDED_NOTO_KR_BOLD : -1;
	tf_fallback_clear();
	if (first >= 0) { /* (each _REGULAR face follows its _BOLD one in the enum) */
		tf_fallback_add(TF_BOLD, embeddedFonts[first].ttf);
		tf_fallback_add(TF_BODY, embeddedFonts[first + 1].ttf);
	}
	for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i) {
		if (order[i] == first) continue;
		tf_fallback_add(TF_BOLD, embeddedFonts[order[i]].ttf);
		tf_fallback_add(TF_BODY, embeddedFonts[order[i] + 1].ttf);
	}
	/* The regular faces hold only what the catalogues use; the bold ones hold the whole name sets. Text in the
	 * regular weight that isn't the catalogue's (a path with a Chinese folder name) draws from them, a heavier
	 * stroke for those characters rather than a box. */
	for (size_t i = 0; i < sizeof(order) / sizeof(order[0]); ++i)
		tf_fallback_add(TF_BODY, embeddedFonts[order[i]].ttf);
}

bool tf_has_codepoint(int font, unsigned cp) {
	pthread_once(&once, init);
	if (font < 0 || font >= TF_COUNT || !ready[font]) return false;
	int g;
	pick(font, (int) cp, &g);
	return g != 0;
}

/* Next code point from UTF-8 (invalid bytes come out as themselves). */
static int next_cp(const char** s) {
	const unsigned char* p = (const unsigned char*) *s;
	int c = *p++;
	int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
	if (extra) {
		c &= 0x3F >> extra;
		for (int i = 0; i < extra && (*p & 0xC0) == 0x80; ++i) c = (c << 6) | (*p++ & 0x3F);
	}
	*s = (const char*) p;
	return c;
}

/* ---- whole-pixel text (HW-18: the New 3DS) */
static bool pixelMode;
void tf_pixel(bool on) {
	pixelMode = on;
}
/* the whole-pixel font for a size: the largest of the style's no taller than capPx (none under 8: pixfont's) */
static const CtrFont* ctr_font(int font, int capPx) {
	const CtrFont* best = NULL;
	for (int i = 0; i < ctrFontCount; ++i)
		if (ctrFonts[i].style == font && ctrFonts[i].cap <= capPx && (!best || ctrFonts[i].cap > best->cap)) best = &ctrFonts[i];
	return best && best->cap >= 8 ? best : NULL;
}
static const CtrGlyph* ctr_glyph(const CtrFont* f, int cp) {
	int lo = 0, hi = f->n - 1;
	while (lo <= hi) {
		int mid = (lo + hi) / 2;
		if (f->g[mid].cp == cp) return &f->g[mid];
		if (f->g[mid].cp < cp) lo = mid + 1;
		else hi = mid - 1;
	}
	return NULL;
}
static int next_cp(const char** s);
/* whether a font has every character of text (spaces always) */
static bool ctr_covers(const CtrFont* f, const char* text) {
	for (const char* p = text; *p;) {
		int cp = next_cp(&p);
		if (cp != ' ' && cp != 0xA0 && !ctr_glyph(f, cp)) return false;
	}
	return true;
}
/* pixfont (GBA DS's own pixel font, upright) for the smallest sizes, plain ASCII only */
/* Big text (12 pixels tall and up) on the 3DS: the pixel font at twice its size, every stroke two pixels
 * wide, where Jost cut to whole pixels at those sizes had uneven stems (a u thicker on one side: owner,
 * Dec 25, 2026). 0: not for this size or text. */
static int pix_double(int capPx, const char* text, const PixFont** out) {
	if (capPx < 12) return 0;
	const char* e = getenv("GBADS_BIG_TEXT");
	if (e && !strcmp(e, "ctr")) return 0;
	const PixFont* f = capPx >= 14 ? &pixfont_large : &pixfont_small;
	for (const unsigned char* p = (const unsigned char*) text; *p; ++p)
		if (*p >= 0x80) return 0;
	if (!pixfont_has(f, text)) return 0;
	*out = f;
	return 2;
}
static const PixFont* pix_font(int capPx, const char* text) {
	/* (8 to 11 too: the pixel font's 7 rather than Jost's bitmaps, so the 3DS's menus have the pause menu's
	 * sizes alone, 6, 7 and those doubled: owner, Dec 25, 2026) */
	if (capPx > 11) return NULL;
	const PixFont* f = capPx <= 6 ? &pixfont_small : &pixfont_large;
	for (const unsigned char* p = (const unsigned char*) text; *p; ++p)
		if (*p >= 0x80) return NULL;
	return pixfont_has(f, text) ? f : NULL;
}
static int ctr_width(const CtrFont* f, const char* text) {
	int pen = 0, right = 0;
	for (const char* p = text; *p;) {
		int cp = next_cp(&p);
		const CtrGlyph* g = cp == ' ' || cp == 0xA0 ? NULL : ctr_glyph(f, cp);
		pen += g ? g->adv : f->space;
	}
	(void) right;
	return (pen + 32) >> 6;
}
static bool ctr_render(const CtrFont* f, int capPx, const char* text, TfBitmap* out) {
	int pad = 2, w = ctr_width(f, text) + pad * 2 + 4, h = f->asc + f->desc + 2, base = f->asc + 1;
	uint8_t* a = calloc((size_t) w * h, 1);
	if (!a) return false;
	int pen = pad * 64;
	for (const char* p = text; *p;) {
		int cp = next_cp(&p);
		const CtrGlyph* g = cp == ' ' || cp == 0xA0 ? NULL : ctr_glyph(f, cp);
		if (!g) {
			pen += f->space;
			continue;
		}
		int ox = ((pen + 32) >> 6) + g->x, oy = base + g->top;
		for (int y = 0; y < g->h; ++y)
			for (int x = 0; x < g->w; ++x) {
				uint32_t b = g->bit + (uint32_t) (y * g->w + x);
				if (!(f->bits[b >> 3] & (0x80 >> (b & 7)))) continue;
				int tx = ox + x, ty = oy + y;
				if (tx >= 0 && tx < w && ty >= 0 && ty < h) a[ty * w + tx] = 255;
			}
		pen += g->adv;
	}
	out->alpha = a, out->w = w, out->h = h, out->left = pad;
	/* (placed as text capPx tall would be: centred on the same row) */
	out->baseline = base + (capPx - f->cap) / 2;
	return true;
}
/* (pixfont upright and one weight for both styles, as the 3DS's other small sizes: bold doubled up came out
 * blotchy) */
static int pix_width(const PixFont* f, int font, const char* text) {
	(void) font;
	return pixfont_width(f, text);
}
static bool pix_render_k(const PixFont* f, int k, int capPx, const char* text, TfBitmap* out) {
	int pad = k, w = pixfont_width(f, text) * k + pad * 2 + 3 * k, h = (f->height + 2) * k, base = (f->cap + 1) * k;
	uint8_t* a = calloc((size_t) w * h, 1);
	if (!a) return false;
	int x = pad;
	for (const unsigned char* p = (const unsigned char*) text; *p; ++p) {
		if (*p == ' ') {
			x += f->space * k;
			continue;
		}
		const PixGlyph* g = &f->g[*p - 32];
		for (int y = 0; y < f->height && y < 9; ++y)
			for (int c = 0; c < g->w; ++c)
				if (g->row[y] & (1u << (g->w - 1 - c)))
					for (int dy = 0; dy < k; ++dy)
						memset(&a[((y + 1) * k + dy) * w + x + c * k], 255, (size_t) k);
		x += (g->w + 1) * k;
	}
	out->alpha = a, out->w = w, out->h = h, out->left = pad;
	out->baseline = base + (capPx - f->cap * k) / 2;
	return true;
}
static bool pix_render(const PixFont* f, int font, int capPx, const char* text, TfBitmap* out) {
	int pad = 1, w = pix_width(f, font, text) + pad * 2 + 3, h = f->height + 2, base = f->cap + 1;
	uint8_t* a = calloc((size_t) w * h, 1);
	if (!a) return false;
	int x = pad;
	for (const unsigned char* p = (const unsigned char*) text; *p; ++p) {
		if (*p == ' ') {
			x += f->space;
			continue;
		}
		const PixGlyph* g = &f->g[*p - 32];
		for (int y = 0; y < f->height && y < 9; ++y)
			for (int c = 0; c < g->w; ++c)
				if (g->row[y] & (1u << (g->w - 1 - c))) {
					a[(y + 1) * w + x + c] = 255;
				}
		x += g->w + 1;
	}
	out->alpha = a, out->w = w, out->h = h, out->left = pad;
	out->baseline = base + (capPx - f->cap) / 2;
	return true;
}

static float scale_for(const Face* f, int capPx) {
	return (float) capPx / (float) f->capUnits;
}

int tf_width(int font, int capPx, const char* text) {
	pthread_once(&once, init);
	if (font < 0 || font >= TF_COUNT || !ready[font] || !text) return 0;
	if (pixelMode) {
		const PixFont* pf = pix_font(capPx, text);
		if (pf) return pix_width(pf, font, text);
		int k = pix_double(capPx, text, &pf);
		if (k) return pixfont_width(pf, text) * k;
		const CtrFont* cf = ctr_font(font, capPx < 8 ? 8 : capPx);
		if (cf && ctr_covers(cf, text)) return ctr_width(cf, text);
	}
	float x = 0;
	int prev = 0, prevFace = -1;
	for (const char* p = text; *p;) {
		int cp = next_cp(&p), g;
		int k = pick(font, cp, &g);
		const Face* f = &chain[font][k];
		float sc = scale_for(f, capPx);
		if (prev && k == prevFace) x += sc * stbtt_GetGlyphKernAdvance(&f->fi, prev, g);
		int adv, lsb;
		stbtt_GetGlyphHMetrics(&f->fi, g, &adv, &lsb);
		x += sc * adv;
		prev = g, prevFace = k;
	}
	return (int) ceilf(x);
}

bool tf_render(int font, int capPx, const char* text, TfBitmap* out) {
	pthread_once(&once, init);
	memset(out, 0, sizeof(*out));
	if (font < 0 || font >= TF_COUNT || !ready[font] || !text || capPx <= 0) return false;
	if (pixelMode) {
		const PixFont* pf = pix_font(capPx, text);
		if (pf) return pix_render(pf, font, capPx, text, out);
		int k = pix_double(capPx, text, &pf);
		if (k) return pix_render_k(pf, k, capPx, text, out);
		const CtrFont* cf = ctr_font(font, capPx < 8 ? 8 : capPx);
		if (cf && ctr_covers(cf, text)) return ctr_render(cf, capPx, text, out);
	}
	/* the rows the text needs: Jost's, or more where a fallback face reaches further */
	float asc = 0, desc = 0;
	{
		bool used[CHAIN_MAX] = { true };
		for (const char* p = text; *p;) {
			int g;
			used[pick(font, next_cp(&p), &g)] = true;
		}
		for (int k = 0; k < chainLen[font]; ++k) {
			if (!used[k]) continue;
			int a, d, gap;
			stbtt_GetFontVMetrics(&chain[font][k].fi, &a, &d, &gap);
			float sc = scale_for(&chain[font][k], capPx);
			if (a * sc > asc) asc = a * sc;
			if (-d * sc > desc) desc = -d * sc;
		}
	}
	int pad = capPx / 2 + 2; /* room for italic overhang either side */
	int base = (int) ceilf(asc) + 1;
	int h = base + (int) ceilf(desc) + 2;
	int w = tf_width(font, capPx, text) + pad * 2;
	if (w <= pad * 2) w = pad * 2 + 1;
	uint8_t* a = calloc((size_t) w * h, 1);
	if (!a) return false;
	float x = (float) pad;
	int prev = 0, prevFace = -1;
	for (const char* p = text; *p;) {
		int cp = next_cp(&p), g;
		int k = pick(font, cp, &g);
		const Face* f = &chain[font][k];
		const stbtt_fontinfo* fi = &f->fi;
		float sc = scale_for(f, capPx);
		if (prev && k == prevFace) x += sc * stbtt_GetGlyphKernAdvance(fi, prev, g);
		int adv, lsb;
		stbtt_GetGlyphHMetrics(fi, g, &adv, &lsb);
		int ix0, iy0, ix1, iy1;
		float sx = pixelMode ? 0 : x - floorf(x);
		stbtt_GetGlyphBitmapBoxSubpixel(fi, g, sc, sc, sx, 0, &ix0, &iy0, &ix1, &iy1);
		int gw = ix1 - ix0, gh = iy1 - iy0;
		if (gw > 0 && gh > 0) {
			uint8_t* gb = malloc((size_t) gw * gh);
			if (gb) {
				stbtt_MakeGlyphBitmapSubpixel(fi, gb, gw, gh, gw, sc, sc, sx, 0, g);
				int ox = (int) floorf(x) + ix0, oy = base + iy0;
				for (int yy = 0; yy < gh; ++yy) {
					int ty = oy + yy;
					if (ty < 0 || ty >= h) continue;
					for (int xx = 0; xx < gw; ++xx) {
						int tx = ox + xx;
						if (tx < 0 || tx >= w) continue;
						int v = a[ty * w + tx] + gb[yy * gw + xx]; /* glyphs may touch */
						a[ty * w + tx] = (uint8_t) (v > 255 ? 255 : v);
					}
				}
				free(gb);
			}
		}
		x += sc * adv;
		prev = g, prevFace = k;
	}
	out->alpha = a;
	out->w = w;
	out->h = h;
	out->baseline = base;
	out->left = pad;
	return true;
}

void tf_free(TfBitmap* b) {
	free(b->alpha);
	b->alpha = NULL;
}
