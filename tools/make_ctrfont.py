#!/usr/bin/env python3
"""The New 3DS's menu font (rule HW-18): Jost Bold and Medium, upright, drawn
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
FONTS = {'TF_BOLD': 'Jost-700-Bold.ttf', 'TF_BODY': 'Jost-500-Medium.ttf'}
CAPS = [6, 7, 8, 9, 10, 11, 12, 14, 16, 18, 20]
CODEPOINTS = list(range(0x21, 0x7F)) + list(range(0xA1, 0x180)) + [
    0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2026, 0x2039, 0x203A,
    0x2190, 0x2191, 0x2192, 0x2193, 0x2122, 0x2212, 0x00D7]


# Glyphs FreeType's hinting left unclear at a size, drawn by hand (rows top to bottom, 'X' a pixel; the top row
# stays where FreeType put it): Bold at 8 drew t's crossbar on one side only, like a 1, and f's stem a pixel thin.
OVERRIDES = {
    ('TF_BOLD', 8, 't'): ".XX.\n.XX.\nXXXX\n.XX.\n.XX.\n.XX.\n.XX.",
    ('TF_BOLD', 8, 'f'): ".XXX\n.XX.\nXXXX\n.XX.\n.XX.\n.XX.\n.XX.\n.XX.",
}


def font_for_cap(path, cap):
    """the em size (and the font) whose monochrome H is cap pixels tall"""
    best = None
    for size in range(4, 64):
        f = ImageFont.truetype(path, size)
        m = f.getmask('H', mode='1')
        h = m.size[1]
        if h == cap:
            return f, size
        if h > cap:
            break
        best = (f, size)
    return best


def glyph(f, ch):
    """(bitmap rows as lists of 0/1, x offset from the pen, top row's offset from the baseline, advance)"""
    asc, desc = f.getmetrics()
    mask, off = f.getmask2(ch, mode='1')
    w, h = mask.size
    rows = [[1 if mask.getpixel((x, y)) else 0 for x in range(w)] for y in range(h)]
    # trim empty columns and rows
    while rows and not any(rows[0]): rows.pop(0); off = (off[0], off[1] + 1)
    while rows and not any(rows[-1]): rows.pop()
    if rows:
        while not any(r[0] for r in rows): rows = [r[1:] for r in rows]; off = (off[0] + 1, off[1])
        while not any(r[-1] for r in rows): rows = [r[:-1] for r in rows]
    adv = int(round(f.getlength(ch) * 64)) # (1/64 pixel: the pen moves in fractions, each glyph lands on whole pixels)
    return rows, off[0], off[1] - asc, adv


def space_glyph(rows, x, top, adv, xh, gap):
    """Even spacing, as a pixel font has it: the glyph's ink in the rows between the x-height and the baseline
    (where italic letters stand, so an f's or a p's overhang doesn't push the next letter away) starts at the pen,
    and the next letter starts gap pixels after its right edge there. Ink with nothing in those rows (an
    apostrophe, a caret) uses its whole width. Returns (x offset from the pen, advance in 1/64 pixel)."""
    if not rows:
        return x, adv
    band = [y for y in range(len(rows)) if -xh <= top + y < 0]  # (upright letters: the same as their whole width, but for f's and j's overhangs)
    cols = [xx for y in (band or range(len(rows))) for xx, v in enumerate(rows[y]) if v]
    if not cols:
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
    for style, fn in FONTS.items():
        path = os.path.join(ROOT, 'assets', 'fonts', fn)
        cmap = None
        try:
            from fontTools.ttLib import TTFont
            cmap = TTFont(path).getBestCmap()
        except ImportError:
            pass
        for cap in CAPS:
            f, size = font_for_cap(path, cap)
            asc, desc = f.getmetrics()
            gl = []
            xh = f.getmask('x', mode='1').size[1]
            gap = 1 if cap <= 16 else 2
            for cp in CODEPOINTS:
                if cmap is not None and cp not in cmap: continue
                rows, x, top, adv = glyph(f, chr(cp))
                o = OVERRIDES.get((style, cap, chr(cp)))
                if o:
                    rows = [[1 if c == 'X' else 0 for c in r] for r in o.split('\n')]
                x, adv = space_glyph(rows, x, top, adv, xh, gap)
                gl.append((cp, rows, x, top, adv))
            # the space
            sp = int(round(f.getlength(' ') * 64))
            out.append(dict(style=style, cap=cap, size=size, asc=asc, desc=desc, space=sp, glyphs=gl))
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
        lines.append('\t{ %s, %d, %d, %d, %d, %s, %d, ctrBits }, /* Jost %s, em %d px */' % (
            fd['style'], fd['cap'], fd['asc'], fd['desc'], fd['space'], gname, len(fd['glyphs']),
            'Bold' if fd['style'] == 'TF_BOLD' else 'Medium', fd['size']))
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
