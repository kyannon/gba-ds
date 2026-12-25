#!/usr/bin/env python3
"""The New 3DS's menu font (rule HW-18): Jost Semi and Medium, upright (Medium
for both styles under BOLD_FROM pixels tall), drawn
on whole pixels (italics, as the other devices draw Jost, don't read at the
3DS's pixel sizes: the owner, Dec 23, 2026), one bitmap per size, so the 3DS's 320 x 240 and 400 x 240
screens get text with no grey edges (anti-aliased Jost at 6 to 10 pixels tall
came out blurry there).

FreeType (through Pillow) renders each glyph in its monochrome mode, with the
font's hinting, at the em size whose capital H is exactly CAP pixels tall. The
result is src/ctrfont.c: for each style and cap height, the glyphs of Latin
(ASCII, Latin-1, Latin Extended-A) and the punctuation the menus use, with
their advance and place. Scripts Jost lacks (Chinese, Japanese, Korean) are
left to textfont.c's anti-aliased fallback faces.

  tools/make_ctrfont.py              writes src/ctrfont.c
  tools/make_ctrfont.py --preview F  writes a proof sheet (PNG), 4x
"""
import os, sys
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONTS = {'TF_BOLD': 'Jost-600-Semi.ttf', 'TF_BODY': 'Jost-500-Medium.ttf'}
# Under this cap height the bold style is drawn in Medium too: heavier weights' stems come out one pixel in
# some letters and two in others there, which made labels hard to read (the owner, Dec 24, 2026)
EVEN_TO = 9      # up to this cap, even spacing (one pixel between inks); above, the font's own advances
BOLD_FROM = 99   # one weight throughout: Jost Medium for both styles (owner, Dec 24 and 25; Semi Bold read as choppy)
CAPS = [6, 7, 8, 9, 10, 11, 12, 14, 16, 18, 20]
CODEPOINTS = list(range(0x21, 0x7F)) + list(range(0xA1, 0x180)) + [
    0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2026, 0x2039, 0x203A,
    0x2190, 0x2191, 0x2192, 0x2193, 0x2122, 0x2212, 0x00D7]


# Glyphs FreeType's hinting leaves unclear at a size, drawn by hand: (style, cap, char) -> rows top to bottom,
# 'X' a pixel, the top row where FreeType put it. None needed at present.
OVERRIDES = {}


def font_for_cap(path, cap):
    """the em size (and the font) whose monochrome H is cap pixels tall"""
    best = None
    for size in range(4, 64):
        f = ImageFont.truetype(path, size)
        m = ink(f, 'H', cap)
        h = m.size[1]
        if h == cap:
            return f, size
        if h > cap:
            break
        best = (f, size)
    return best


def threshold(cap):
    """the coverage (0-255) a pixel needs to be drawn: FreeType's own black-and-white mode left spurs and
    two-pixel stems in some letters at 8 to 9 pixels (e like a, s scrambled); anti-aliased glyphs cut at a high
    coverage give clean one-pixel strokes there, lower ones keep larger sizes' weight"""
    return 110 if cap <= 7 else 160 if cap <= 9 else 140 if cap <= 11 else 128


def ink(f, ch, cap):
    """the inked part of a character at a cap's threshold, as a 1-bit image (for its height)"""
    from PIL import Image
    core = f.getmask('x' if ch is None else ch, mode='L')
    w, h = core.size
    im = Image.new('1', (max(w, 1), max(h, 1)), 0)
    th = threshold(cap)
    for y in range(h):
        for x in range(w):
            if core.getpixel((x, y)) >= th: im.putpixel((x, y), 1)
    bb = im.getbbox()
    return im.crop(bb) if bb else im


def glyph(f, ch, cap=None):
    """(bitmap rows as lists of 0/1, x offset from the pen, top row's offset from the baseline, advance)"""
    asc, desc = f.getmetrics()
    if cap is None:
        mask, off = f.getmask2(ch, mode='1')
        on = lambda v: v
    else:
        mask, off = f.getmask2(ch, mode='L')
        th = threshold(cap)
        on = lambda v: v >= th
    w, h = mask.size
    rows = [[1 if on(mask.getpixel((x, y))) else 0 for x in range(w)] for y in range(h)]
    # trim empty columns and rows
    while rows and not any(rows[0]): rows.pop(0); off = (off[0], off[1] + 1)
    while rows and not any(rows[-1]): rows.pop()
    if rows:
        while not any(r[0] for r in rows): rows = [r[1:] for r in rows]; off = (off[0] + 1, off[1])
        while not any(r[-1] for r in rows): rows = [r[:-1] for r in rows]
    adv = int(round(f.getlength(ch) * 64)) # (1/64 pixel: the pen moves in fractions, each glyph lands on whole pixels)
    return rows, off[0], off[1] - asc, adv


def space_glyph(rows, x, top, adv, xh, gap):
    """Even spacing, as a pixel font has it: the glyph's ink starts at the pen, and the next letter starts gap
    pixels after its right edge. Returns (x offset from the pen, advance in 1/64 pixel)."""
    if not rows:
        return x, adv
    # (upright now: the whole glyph's ink; the band alone let a T's or a 7's bar hang over the space before it)
    cols = [xx for r in rows for xx, v in enumerate(r) if v]
    lo, hi = min(cols), max(cols)
    return -lo, (hi - lo + 1 + gap) * 64


def has_glyph(path, cp):
    from PIL import ImageFont as IF
    try:
        from fontTools.ttLib import TTFont
    except ImportError:
        return True
    t = TTFont(path)
    return cp in t.getBestCmap()


def build():
    out = []
    for style, fn0 in FONTS.items():
        for cap in CAPS:
            fn = FONTS['TF_BODY'] if style == 'TF_BOLD' and cap < BOLD_FROM else fn0
            path = os.path.join(ROOT, 'assets', 'fonts', fn)
            cmap = None
            try:
                from fontTools.ttLib import TTFont
                cmap = TTFont(path).getBestCmap()
            except ImportError:
                pass
            f, size = font_for_cap(path, cap)
            asc, desc = f.getmetrics()
            gl = []
            xh = ink(f, 'x', cap).size[1]
            gap = 1 if cap <= 16 else 2
            for cp in CODEPOINTS:
                if cmap is not None and cp not in cmap: continue
                rows, x, top, adv = glyph(f, chr(cp), cap)
                o = OVERRIDES.get((style, cap, chr(cp)))
                if o:
                    rows = [[1 if c == 'X' else 0 for c in r] for r in o.split('\n')]
                if cap <= EVEN_TO:
                    x, adv = space_glyph(rows, x, top, adv, xh, gap)
                else:
                    # (the font's own advance, rounded to a whole pixel: even spacing's one pixel between inks
                    # crowded larger letters, an S into its c, an r into its n, owner Dec 25)
                    adv = int(round(adv / 64.0)) * 64
                gl.append((cp, rows, x, top, adv))
            # the space (whole pixels)
            sp = int(round(f.getlength(' '))) * 64
            out.append(dict(file=fn, style=style, cap=cap, size=size, asc=asc, desc=desc, space=sp, glyphs=gl))
    return out


def write_c(fonts):
    lines = ['/* Written by tools/make_ctrfont.py from Jost (OFL, assets/fonts): don\'t edit. */',
             '#include "ctrfont.h"', '']
    bits = []
    names = []
    for k, fd in enumerate(fonts):
        gname = 'g%d' % k
        lines.append('static const CtrGlyph %s[] = {' % gname)
        for cp, rows, x, top, adv in fd['glyphs']:
            w = len(rows[0]) if rows else 0
            h = len(rows)
            off = len(bits)
            for r in rows: bits.extend(r)
            lines.append('\t{ 0x%04x, %d, %d, %d, %d, %d, %d },' % (cp, adv, x, top, w, h, off))
        lines.append('};')
        names.append((gname, fd))
    # the bits, packed
    by = []
    for i in range(0, len(bits), 8):
        b = 0
        for j, v in enumerate(bits[i:i + 8]):
            if v: b |= 0x80 >> j
        by.append(b)
    lines.append('static const uint8_t ctrBits[] = {')
    for i in range(0, len(by), 24):
        lines.append('\t' + ', '.join('0x%02x' % b for b in by[i:i + 24]) + ',')
    lines.append('};')
    lines.append('const CtrFont ctrFonts[] = {')
    for gname, fd in names:
        lines.append('\t{ %s, %d, %d, %d, %d, %s, %d, ctrBits }, /* %s, em %d px */' % (
            fd['style'], fd['cap'], fd['asc'], fd['desc'], fd['space'], gname, len(fd['glyphs']),
            fd['file'][:-4], fd['size']))
    lines.append('};')
    lines.append('const int ctrFontCount = %d;' % len(names))
    open(os.path.join(ROOT, 'src', 'ctrfont.c'), 'w').write('\n'.join(lines) + '\n')


def preview(fonts, path):
    sample = 'Game screen scale  Pixel perfect  Fast forward  Swap screens  Ä é ñ ß ç 0123456789 ‹ › …'
    rows = []
    for fd in fonts:
        g = {cp: (r, x, t, a) for cp, r, x, t, a in fd['glyphs']}
        h = fd['asc'] + fd['desc'] + 2
        im = Image.new('L', (520, h), 0)
        pen = 2 * 64
        base = fd['asc'] + 1
        for ch in '%s %d  ' % ('B' if fd['style'] == 'TF_BOLD' else 'M', fd['cap']) + sample:
            if ch == ' ':
                pen += fd['space']; continue
            if ord(ch) not in g: continue
            r, x, t, a = g[ord(ch)]
            px = (pen + 32) >> 6
            for yy, row in enumerate(r):
                for xx, v in enumerate(row):
                    if v and 0 <= px + x + xx < im.width and 0 <= base + t + yy < h: im.putpixel((px + x + xx, base + t + yy), 255)
            pen += a
        rows.append(im)
    H = sum(i.height for i in rows) + 2 * len(rows)
    sheet = Image.new('L', (520, H), 30)
    y = 0
    for i in rows:
        sheet.paste(i, (0, y)); y += i.height + 2
    sheet.resize((sheet.width * 4, sheet.height * 4), Image.NEAREST).save(path)


if __name__ == '__main__':
    fonts = build()
    if len(sys.argv) > 2 and sys.argv[1] == '--preview':
        preview(fonts, sys.argv[2])
    else:
        write_c(fonts)
        print('src/ctrfont.c: %d fonts, %d glyphs' % (len(fonts), sum(len(f['glyphs']) for f in fonts)))
