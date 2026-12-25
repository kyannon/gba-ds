/* The New 3DS's menu font (rule HW-18): Jost Semi and Medium, upright (Medium for both under 12 pixels tall), on whole pixels, at fixed
 * cap heights (tools/make_ctrfont.py, src/ctrfont.c). textfont.c draws with it when tf_pixel(true):
 * anti-aliased Jost at 6 to 10 pixels tall was blurry on the 3DS's screens. */
#ifndef GBADS_CTRFONT_H
#define GBADS_CTRFONT_H

#include <stdint.h>

#include "textfont.h" /* TF_BOLD, TF_BODY */

typedef struct {
	uint16_t cp;     /* the code point */
	int16_t adv;     /* the pen's move after it, 1/64 pixel */
	int8_t x, top;   /* its bitmap's left from the pen, and its top row from the baseline (negative: above) */
	uint8_t w, h;    /* its bitmap */
	uint32_t bit;    /* its first pixel in bits[], rows top to bottom, a bit a pixel, MSB first */
} CtrGlyph;

typedef struct {
	int style, cap;   /* TF_BOLD / TF_BODY; the capitals' height in pixels */
	int asc, desc;    /* rows above and below the baseline that any glyph may use */
	int space;        /* a space's advance, 1/64 pixel */
	const CtrGlyph* g; /* sorted by code point */
	int n;
	const uint8_t* bits;
} CtrFont;

extern const CtrFont ctrFonts[];
extern const int ctrFontCount;

#endif
