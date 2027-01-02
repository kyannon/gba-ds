#!/usr/bin/env python3
"""Makes src/logo_masks.c: the shapes of title logos that are painted into a
full-screen title picture rather than drawn on a layer of their own.

    GBADS_LOGO_DEBUG=1 build/host/harness THPS2.gba out logo.txt   # 'logo logo'
    (writes out/logo.png.fg.png: the exact title frame GBA DS renders)
    tools/make_logo_masks.py THPS2=THPS2-frame.png [SK8=SK8-frame.png] [THPS3=...] [AMW=...] [SAR=...] [CBJ=...]
    tools/make_logo_masks.py AR6=T_L2.png  (Rainbow Six: Rogue Spear: BG2 at frame 500)
    tools/make_logo_masks.py MPTE=title.fg.png MPTEH=T_L1.png ...  (Mario Power Tennis, each release: the title,
        and BG1 alone with magenta where it has nothing, see mpt; Mario Golf: Advance Tour's MGAE and MGAJ the same)
    tools/make_logo_masks.py SRTOG=AOGE-frame.png  (Super Robot Taisen: Original Generation,
        USA and Europe: the title at frame 900, see srtog)
    tools/make_logo_masks.py DKE=AL4E.png DKD=AC5E.png DKJL=AL4J.png DKJD=AC5J.png  (DemiKids and
        Devil Children: the title frame without its sprites, PUSH START: see dk)
    tools/make_logo_masks.py YSCE=AY7E.png YSCP=AY7P.png RSD=AY8E.png RSDP=AY8P.png RSDI=AY8E-index.png
        RSDJ=AY8J.png YSCJ=AY7J.png  (the
        Yu-Gi-Oh! Sacred Cards and Reshef titles: GBADS_LOGO_DEBUG's .fg.png; RSDI from
        tools/bg8_index.py AY8E 1300 3, see rsd)
    tools/make_logo_masks.py MMBN2J=AE2J.fg.png  (Battle Network 2, Japan: BG3 alone, `layershot`'s L3 with black where
        it's empty, see bn2_jpn); MMBN3J=A6BJ.fg.png; MRA=A9ME.fg.png
    tools/make_logo_masks.py SRC=AYLE.png SA2=A2NE_L2.png SA2J=A2NJ_L2.png GT3J=A2GJ.png  (the title's frame; Sonic
        Advance 2's logo layer alone, see sonic2)
    tools/make_logo_masks.py FF12=BFFE.png FF12W=BFFE_L1.png FF12B=BFFE_L3.png FF12J=BFFJ.png FF12JW=BFFJ_L1.png
        FF12JB=BFFJ_L2.png FF12JS=BFFJ_L3.png  (the title's frame and its layers alone, see ff12)
    tools/make_logo_masks.py KTT=c8kl.fg.png KTTJ=c49u.fg.png  (Kirby Tilt 'n' Tumble: GBADS_LOGO_DEBUG's
        .fg.png of each title, see ktt)
    tools/make_logo_masks.py TJ=AIFE.png TJP=AIFP.png  (Tom and Jerry in Infurnal Escape: the first
        title card, frame 2000; Europe's 2340 with English chosen, see tj)
    tools/make_logo_masks.py MPL=full.png MPLL=fg.png MPLP=... MPLPL=... MBKJ=... MBKJL=... MBQJ=... MBQJL=...
        (Mario Pinball Land and Medarot Ni Core: GBADS_LOGO_DEBUG's .full.png of the title, and the .fg.png of its
        lettering's layers alone, BG3; BG0 and the sprites)
    tools/make_logo_masks.py WL4=full.png WL4L=fg.png GZDJ=... GZDJL=... M3=... M3L=... PMDJ=... PMDJL=...  (Wario Land 4,
        Japan's Godzilla, MOTHER 3 and Japan's Mystery Dungeon, the same way)
    tools/make_logo_masks.py SIA=fg.png  (Lady Sia: GBADS_LOGO_DEBUG's .fg.png of BG1 and BG2 alone, taken
        without a mask, see lady_sia)
    tools/make_logo_masks.py SIMS=ASIE.png SIMSJ=B4PJ.png  (The Sims Bustin' Out: the title frame at
        the logo's frame, see sims)
    tools/make_logo_masks.py RCRJ=BDTJ.fg.png  (River City Ransom EX, Japan: GBADS_LOGO_DEBUG's .fg.png of
        its title card, see rcr_jpn)
    tools/make_logo_masks.py SSS=B3GE.png  (Sigma Star Saga: the title frame at the logo's frame, see sss)
    tools/make_logo_masks.py SSF2=AXRE.png SSF2X=AXRJ.png  (Super Street Fighter II: the title frame, see ssf2)
    tools/make_logo_masks.py TCG=c6ge.fg.png TCG2=cbav.fg.png TCG2E=cgmp.fg.png  (Pokemon Trading Card Game and
        Pokemon Card GB 2, in Japanese and with the English translation: GBADS_LOGO_DEBUG's .fg.png, see tcg)
    tools/make_logo_masks.py PPG=cjng.fg.png  (Pokemon Pinball (GBC): GBADS_LOGO_DEBUG's .fg.png
        of its title at frame 300, layer 0, see ppg; Europe's PPGP=cjl9.fg.png and Japan's PPGJ=c9wf.fg.png
        are given with it)
    tools/make_logo_masks.py TMNT=BEXE.png  (TMNT: the title at the logo's frame, see tmnt)
    tools/make_logo_masks.py LS2=BLSE.png LS2P=BLSP.png LS2J=BLSJ.png  (Lilo & Stitch 2: the titles, see ls2)
    tools/make_logo_masks.py UY=AYIE.png  (Urban Yeti!: the title frame at the logo's frame, see uy)
    tools/make_logo_masks.py MAD=BMFE.png MADB=BMFE-back.png  (Madden NFL 2005: the main menu's frame, at the logo's
        frame, and its picture without the disc: 240x160 at 0x0830A9F0, a byte a pixel, colours at 0x0830A7F0, the
        screen's (0, 0) its (1, 1); see mad. MAD27: the same frame of the 2027 Edition, the patched ROM, with MADB and
        MAD27B, its picture with the disc: at 0x0831D9F0, colours at 0x0831D7F0, one pixel up and left too)
    tools/make_logo_masks.py ACA=BAEE.png ACAP=BAEE-start.png  (Ace Combat Advance: the title's frame with the
        lettering, 1090, and with PRESS START, 1490, see aca)
    tools/make_logo_masks.py SHS=AHUE_L1.png  (Shining Soul: BG1 alone of the title at frame 900, `layershot`'s L1, see shs;
        SHS2=AU2E_L1.png SHS2J=AU2J_L1.png the same of Shining Soul II, see shs2)
    tools/make_logo_masks.py MMBN6GE=BR5E-index.png ...  (Mega Man Battle Network 6: BG1's
        palette indices from tools/bg8_index.py, see mmbn6)
    tools/make_logo_masks.py NSU=BNSE.png NSU2=BNFE.png NSMW=BNWE.png SRR=A4AE.png SRRE=A4AX-logo.png DR3=B3RE.png
        TX3=AXQF.png  (the driving games of Dec 27, 2026: the title's frame, Driv3r's first menu after a new game's name;
        SRRE the five-language Road Rage's finished logo, magenta round it; see nsu, nsu2, nsmw, srr, dr3, tx3)

Masks not named on the command line are kept as they are in
src/logo_masks.c, so one can be redone without the other games' ROMs.

Only the outline (which pixels are logo) goes into the source; the pixels
themselves are taken from the ROM when the logo is extracted, but for any a
mask draws itself (Dragon Ball Z's Z where Goku's hair covers it: patchAt /
patchRgb, see dbz). Needs Pillow, numpy and scipy.
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
H, W = 160, 240


def fit_ellipse(rim, columns):
    """Axis-aligned ellipse through the top-most and bottom-most rim pixel of
    each column (least squares)."""
    pts = []
    for xr in columns:
        for x in xr:
            col = np.nonzero(rim[:, x])[0]
            if len(col):
                pts.append((x, col.min()))
                pts.append((x, col.max()))
    p = np.array(pts, float)
    a, b, c, d = np.linalg.lstsq(np.c_[p[:, 0] ** 2, p[:, 1] ** 2, p[:, 0], p[:, 1]], np.ones(len(p)), rcond=None)[0]
    cx, cy = -c / (2 * a), -d / (2 * b)
    k = 1 + c * c / (4 * a) + d * d / (4 * b)
    return cx, cy, np.sqrt(k / a), np.sqrt(k / b)


def largest(m):
    lab, n = ndimage.label(m)
    if not n:
        return m
    sizes = ndimage.sum(m, lab, range(1, n + 1))
    return lab == (1 + int(np.argmax(sizes)))


def oval(pts):
    """The upright ellipse through points on its edge (least squares), as a test of a pixel's place: 1 on the edge."""
    p = np.array(pts, float)
    x, y = p[:, 0] - 120, p[:, 1] - 80
    a, b, c, d = np.linalg.lstsq(np.c_[x * x, y * y, x, y], np.ones(len(p)), rcond=None)[0]
    cx, cy = -c / (2 * a), -d / (2 * b)
    k = 1 + c * c / (4 * a) + d * d / (4 * b)
    ys, xs = np.mgrid[0:H, 0:W]
    return ((xs - cx - 120) ** 2 * a + (ys - cy - 80) ** 2 * b) / k


def thps2(a):
    """Tony Hawk's Pro Skater 2 (USA/Europe, France, Germany): the oval badge
    with its white rim, plus the red 2 with its black outline and the skull in
    its bend. The oval's edge is measured on the title (points on the rim's
    outer edge, left and right); right of the 2's own strokes it's behind them."""
    mx = a.max(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    ell = oval([(24, 77.5), (30, 69), (30, 87), (40, 62), (40, 94), (50, 57), (50, 98.5), (60, 54.5), (60, 101.5),
                (70, 52.5), (70, 103.5), (88, 50.5), (88, 105.5), (170, 54), (170, 102.5)]) <= 1
    red = largest((a[..., 0] > 150) & (a[..., 1] < 125) & (a[..., 2] > 60) & (a[..., 2] < 150) & (a[..., 0] - a[..., 1] > 90)
                  & (xs >= 176) & (ys > 50) & (ys < 102))
    line = (mx < 75) & (ndimage.distance_transform_edt(~red) <= 2.3)
    two = ndimage.binary_fill_holes(red | line)
    # the title's picture behind it, brown, shows through the 2's bend, inside its black outline: out
    brown = ndimage.binary_opening((a[..., 0] >= a[..., 2] + 8) & (mx >= 24) & (mx < 90) & (xs >= 194) & (xs <= 206)
                                   & (ys >= 57) & (ys <= 70), np.ones((2, 2), bool)) & (ndimage.distance_transform_edt(~red) > 1.5)
    end = np.where(red.any(axis=1), W - 1 - np.argmax(red[:, ::-1], axis=1), 0)[:, None]
    return largest(ndimage.binary_fill_holes((ell & ((xs <= 178) | (xs <= end))) | two)) & ~brown


def sk8(a):
    """SK8 (Japan): the oval badge with the lettering inside it, and the yellow starburst's eight
    rays, whole: each ray is the title's yellows and oranges inside a wedge from the badge to its tip."""
    from PIL import ImageDraw
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ell = oval([(24, 80), (214.5, 80), (60, 53.5), (60, 106.5), (190, 57.5), (190, 102.5), (118, 46), (118, 114.5)]) <= 1
    warm = (r > 150) & (g > 100) & (b < 130) & (r - b > 60)
    ys, xs = np.mgrid[0:H, 0:W]
    ell &= ~((xs > 185) & (a.max(axis=2) < np.where((xs > 205) & (ys < 77), 115, 80)))  # (the badge's dark shadow at its right)
    m = ell.copy()
    for tip, p, q in (((70, 32), (82, 54), (102, 54)), ((109, 36), (109, 56), (121, 56)), ((134, 36), (122, 56), (135, 56)),
                      ((184, 22), (138, 58), (162, 52)), ((55, 135), (80, 104), (96, 112)), ((109, 118), (108, 106), (116, 106)),
                      ((134, 118), (129, 106), (135, 106)), ((175, 123), (152, 106), (166, 108))):
        im = Image.new("L", (W, H), 0)
        ImageDraw.Draw(im).polygon([tip, p, q], fill=255)
        wedge = ndimage.binary_dilation(np.asarray(im) > 0, np.ones((3, 3), bool))
        m |= ndimage.binary_closing(warm & wedge, np.ones((3, 3), bool)) & wedge
    return largest(ndimage.binary_fill_holes(m))


def thps3(a):
    """Tony Hawk's Pro Skater 3 (USA/Europe, France, Germany: the same
    picture): the oval badge, its edge measured on the title (its dark right end, beside the 3, is no part of the
    same ellipse: a shape of its own), and the lettering out to its yellow outline, without the navy the edges
    fade to on the title's blue."""
    r, b = a[..., 0], a[..., 2]
    luma = (r * 3 + a[..., 1] * 6 + b) / 10
    m = oval([(20, 58.6), (40, 47.6), (60, 41.6), (80, 37), (100, 34.8), (120, 34.6), (140, 35), (160, 37.6), (170, 39.6),
              (180, 42.6), (30, 100.3), (40, 105.3), (60, 110.4), (80, 113.8), (100, 116.3), (120, 117.3), (140, 116.4),
              (160, 114), (170, 112)]) <= 1
    m |= _poly([(224, 62), (229, 64), (231, 67), (232, 70), (232, 74), (232, 79), (231, 83), (229, 86), (226, 90), (224, 91)])
    m |= ndimage.binary_fill_holes(largest((r > b + 45) & (luma > 78)))
    return _parts(m & (_near(m) >= 3), 30)


def wl4(a, layer):
    """Wario Land 4 (USA and Europe): the lettering without the light tan pixels outside its dark outline, and along
    the bottom the browner ones too (WL4-1)."""
    ys = np.mgrid[0:H, 0:W][0]
    m = _cut(_alone(layer), _colours(a, [0xAD9473, 0xAD9463]))
    return _parts(_peel(m, _colours(a, [0x947B52, 0x6B5A42]) & (ys >= 50), 2), 12)


def gzd_jpn(a, layer):
    """Gojira: Kaijuu Dairantou Advance (Japan): the lettering and its star without the blue their edges fade to, nor
    the TM, which is all that blue (GZD-1). (`layer`: the sprites alone, black where they're clear)"""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    on = ((layer > 0).any(axis=2) | ((layer == 0) & (a == 0)).all(axis=2)) & (np.mgrid[0:H, 0:W][0] < 119)
    return _parts(_cut(on, (b > r + 18) & (b > g + 14)), 30)


def dbz(a):
    """Dragon Ball Z: The Legacy of Goku (USA, Europe): DRAGON BALL Z and THE LEGACY OF GOKU, without the blue
    behind them, their navy shadow on it, the (R) or Goku. His hair is painted over the Z's lower left corner, so
    that corner is drawn again (an exception, DBZ-1): the Z's left edge goes on in the line it has above the hair,
    down to its bottom edge, in the title's own red, black and the dark red between them. The rest of the Z is the
    title's, with a black outline of one thickness all round: where the title's is thinner, or lost in the shadow,
    black is drawn. Returns the mask and the drawn pixels (0xRRGGBB, -1 elsewhere)."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ys, xs = np.mgrid[0:H, 0:W]
    mx = a.max(axis=2)
    zside = (xs > 164) | ((ys >= 66) & (xs >= 155))  # the Z's part of the picture
    blue = (b > r + 24) & (b > g + 8)
    dark = (mx < 80) & ~blue
    band = (ys < 100) & ~zside
    core = band & ~blue & ~dark
    m = ndimage.binary_fill_holes(core | (dark & ndimage.binary_dilation(core, iterations=2))) & ~blue & band
    lab, n = ndimage.label(m, structure=np.ones((3, 3)))
    sizes = ndimage.sum(m, lab, range(1, n + 1))
    m = np.isin(lab, [i + 1 for i, v in enumerate(sizes) if v >= 6])
    # the Z's red as the title has it, and the corner under the hair: its left edge's line, the bottom at row 66
    own = comps(zside & (r > 170) & (g < 60) & (b < 60) & (ys < 67) & (xs < 228), 60)  # (the hair parts it in two)
    edge = 183 + (43 - ys) * 0.727
    corner = (ys >= 52) & (ys <= 66) & (xs <= 196) & (xs >= edge) & ~((ys < 54) & (xs > 193))
    z = own | corner
    near = ndimage.distance_transform_edt(~z)
    line = (near > 0) & (near <= 2.3) & (ys <= 68)
    soft = line & (r > b + 40) & (mx < 170) & ~((xs < 196) & (ys >= 55))  # (the title's dark red at the red's edge)
    pick = lambda sel: tuple(int(v) for v in np.median(a[sel], axis=0))
    red, black = pick(own & (r > 230)), pick(line & dark & (r >= b) & (mx < 40) & (xs > 196))
    patch = np.full((H, W), -1, np.int64)
    patch[corner & (np.abs(a - np.array(red)).sum(axis=2) > 24)] = red[0] << 16 | red[1] << 8 | red[2]
    keep = line & (soft | ((mx < 45) & (b <= r + 8) & ~((xs < 196) & (ys >= 55))))
    patch[line & ~keep] = black[0] << 16 | black[1] << 8 | black[2]
    return m | z | line, patch


def dbz2(a):
    """Dragon Ball Z: The Legacy of Goku II (USA, Europe): DRAGON BALL Z and
    THE LEGACY OF GOKU II painted over Goku, the Androids and the sky. The
    lettering's saturated warm colours (yellow, red, the orange ball), in
    pieces of 120 pixels or more (not Goku's hair's yellow streaks or 17's
    scarf). DRAGON BALL Z has its black outline: the title's pure black
    beside it (the picture's own darks are blue). THE LEGACY OF, GOKU and
    the II end on their red edge, with the black letters it closes in, not
    the sky between the II's strokes. The (R) and TM, white, are left out,
    as is all from the START / OPTIONS box down."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ys, xs = np.mgrid[0:H, 0:W]
    warm = comps((r - b > 100) & (r > 150) & (ys < 106), 120)
    top = warm & (ys <= 60) & ~((ys >= 59) & (xs < 158))
    sub = warm & ~top
    top |= (xs - 90) ** 2 + (ys - 43) ** 2 <= 10.2 ** 2  # (the ball, its white shine too)
    d = ndimage.distance_transform_edt(~top)
    top |= (ys <= 60) & (((a.max(axis=2) <= 8) & (d <= 3.2)) | ((d <= 1.5) & (r >= g) & (r > b + 16)))
    words = ndimage.binary_fill_holes(sub)
    lab, n = ndimage.label(words & ~sub)
    for i in range(1, n + 1):
        hole = lab == i
        if ((b - r)[hole] > 6).mean() > 0.5:
            words &= ~hole
    m = top | words
    lab, n = ndimage.label(ndimage.binary_fill_holes(m) & ~m)
    for i in range(1, n + 1):
        if (lab == i).sum() <= 3:
            m |= lab == i
    return _parts(m, 60)


def dbz2_jpn(a):
    """Dragon Ball Z: The Legacy of Goku II International (Japan): DRAGON
    BALL Z as in the USA's (saturated warm and the title's navy beside it;
    not Goku's paler hair, at the left edge), and the subtitle band below
    (THE LEGACY OF GOKU II, the blue bar, INTERNATIONAL, on cream lines) by
    its own colours, from its left end to the II, rows 67-93: Goku's aura
    is the same cream, so the band's ends are where it stops."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ys, xs = np.mgrid[0:H, 0:W]
    rgb = r << 16 | g << 8 | b
    navy = rgb == 0x182939
    top = _parts((r - b > 100) & (r >= 200) & (xs >= 32) & (ys < 96), 20) & (ys < 65)
    d = ndimage.distance_transform_edt(~top)
    top |= (navy & (d <= 3.2) & (ys <= 65)) | ((d <= 1.5) & (r > g + 20) & (r > b + 20) & (a.max(axis=2) < 235) & (ys <= 64))
    pal = [0xFFFFCE, 0x182939, 0x8C8C8C, 0xFF9C00, 0xFF7300, 0xCE6300, 0x733108, 0x2163E7, 0x21BD7B, 0x7BD6AD]
    sub = (ys >= 67) & (ys <= 93) & (xs >= 33) & (xs <= 202) & np.isin(rgb, pal)
    # (INTERNATIONAL's own rows start at its I: the hair shows left of it; the picture's navy above, below and
    # beside the band; its cream past the II)
    sub &= ~((ys >= 85) & (ys <= 89) & (xs < 54)) & ~((ys == 67) & (xs < 138)) & ~((ys >= 91) & navy)
    sub &= ~((xs >= 201) & (ys >= 69) & (rgb != 0xFFFFCE)) & ~((xs >= 202) & (ys >= 70)) & ~((xs < 57) & (ys >= 84) & (ys <= 89) & navy)
    lab, n = ndimage.label(~sub)
    for i in range(1, n + 1):
        if (lab == i).sum() <= 5:
            sub |= lab == i
    return _parts(top, 60) | _parts(sub, 60)


def bf(a):
    """Dragon Ball Z: Buu's Fury (USA): DRAGON BALL Z and BUU'S FURY painted
    over the fighters, Buu and an orange sun much the colour of the
    lettering, BUU'S FURY on a dark band with orange sparks. First the
    lettering's area, by its black outline: the outline's large pieces
    (rows 0-72, left of the (R)), their one-pixel gaps closed, and all they
    enclose, Buu's pink left out; between BALL and the Z's diagonal (from x
    140, rows 0-48), where that encloses a sliver of the sun, only the red
    letters and the outline next to them. Then, inside it, the letters
    themselves: the coloured pieces (not outline-dark) of 100 pixels or
    more, or of 10 or more in the letters' saturated yellow or red (a piece
    of the G); not the sun's slivers, the band's sparks or the strip
    under the Z. The mask is those letters, a one-pixel ring round them and
    all they enclose (the letters' counters), so each letter ends on a
    black edge (the owner's request, Nov 9, 2026: see BF-1): wherever that
    ring or counter isn't the game's outline-dark already, it's drawn black.
    Returns the mask and the drawn pixels (0xRRGGBB, -1 elsewhere)."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ys, xs = np.mgrid[0:H, 0:W]
    band = (ys <= 72) & (xs <= 212)
    dark = (a.max(axis=2) < 60) & (b < 20)
    outline = comps(dark & band, 150)
    m = ndimage.binary_fill_holes(ndimage.binary_closing(outline, structure=np.ones((3, 3)))) & band
    m &= ~((r > 200) & (b > 100))
    zone = (xs >= 140) & (ys <= 48)
    red = (r >= 80) & (g < 40) & (b < 40) & zone
    near = ndimage.distance_transform_edt(~red) <= 1.5
    m = (m & ~zone) | (ndimage.binary_fill_holes(red | (near & dark)) & zone)
    m = comps(m, 150)
    # the letters: the coloured pieces inside it (4-connected)
    fill = m & ~dark
    sat = (r > 150) & ((g > 150) | (g < 40)) & (b < 60)
    lab, n = ndimage.label(fill)
    keep = []
    for i in range(1, n + 1):
        piece = lab == i
        size = int(piece.sum())
        if size >= 100 or (size >= 10 and sat[piece].mean() > 0.5):
            keep.append(i)
    fill = np.isin(lab, keep)
    mask = ndimage.binary_fill_holes(ndimage.binary_dilation(fill, structure=np.ones((3, 3))))
    patch = np.full((H, W), -1, np.int64)
    patch[mask & ~fill & ~dark] = 0
    return mask, patch


def comps(m, mn):
    """The parts of m (8-connected) of mn pixels or more."""
    lab, n = ndimage.label(m, structure=np.ones((3, 3)))
    if not n:
        return m
    s = ndimage.sum(m, lab, range(1, n + 1))
    return np.isin(lab, [i + 1 for i, v in enumerate(s) if v >= mn])


def _gs2(a):
    """Golden Sun: The Lost Age (every release; its title only comes with a
    save, so the logo profile patches the save check): the emblem painted
    over a picture of the lighthouse. The gold (redder than blue) and the
    dark outline beside it, the dial and the lettering: only what joins up
    into them (150 pixels or more), so the subtitle and the TM / (R), apart
    from the rest, are left out, as are the dial's few loose specks.
    Nothing from the copyright line down."""
    def comps(m, mn):
        lab, n = ndimage.label(m)
        if not n:
            return m
        s = ndimage.sum(m, lab, range(1, n + 1))
        return np.isin(lab, [i + 1 for i, v in enumerate(s) if v >= mn])
    R, G, B = a[..., 0], a[..., 1], a[..., 2]
    warm = comps(R > B + 24, 4)
    near = ndimage.distance_transform_edt(~warm) <= 5
    m = warm | ((a.max(axis=2) < 0x50) & near)
    m[118:] = False
    lab, n = ndimage.label(m, structure=np.ones((3, 3)))
    s = ndimage.sum(m, lab, range(1, n + 1))
    return np.isin(lab, [i + 1 for i, v in enumerate(s) if v >= 150])


def _gs2_tidy(a, m):
    """gs2's emblem without the sky its edges fade to (blue, or pale), the notches in the lettering's dark outline
    filled where the title is dark there, and the white highlights inside the letters, which aren't gold, back in."""
    r, b = a[..., 0], a[..., 2]
    luma = (r * 3 + a[..., 1] * 6 + b) / 10
    ys, xs = np.mgrid[0:H, 0:W]
    m = _peel(m, ((r - b < 30) & (luma > 70)) | ((r - b < 60) & (luma > 165)), 3)
    m = _peel(m, (b > r + 4) & (luma > 26), 1)
    m |= ~m & (_near(m) >= 5) & (luma < 110) & (r >= b) & (xs > 85)
    lab, _ = ndimage.label(~m)
    m |= (lab > 0) & (np.bincount(lab.ravel())[lab] <= 16) & ((xs > 92) | ((xs > 40) & (ys > 56)))
    return _parts(m & (_near(m) >= 2), 10)


# Golden Sun: The Lost Age's subtitle in each release: its lines' boxes in the title (x0, y0, x1, y1), then the
# boxes inside them that hold bits of the dial or of the lettering above
GS2_SUB = {
    "GS2E": ([(64, 82, 146, 92)], [(62, 80, 66, 84), (62, 91, 72, 95), (134, 80, 146, 83)]),
    "GS2D": ([(64, 91, 146, 99), (71, 98, 111, 107)], [(62, 105, 73, 110), (144, 88, 150, 95)]),
    "GS2F": ([(67, 89, 144, 101)], [(130, 85, 146, 91)]),
    "GS2I": ([(64, 90, 147, 99)], [(130, 86, 150, 91), (145, 86, 150, 94)]),
    "GS2S": ([(72, 90, 132, 102), (82, 102, 140, 113)], []),
}
GS2_GOLD, GS2_EDGE = np.array((255, 206, 49)), np.array((41, 24, 0))


def _gs2_drawn(m, plate, rgb):
    """The emblem m with the subtitle's pixels rgb drawn where plate is, but not over the emblem."""
    plate = plate & ~m
    c = rgb.astype(int)
    return m | plate, np.where(plate, c[..., 0] << 16 | c[..., 1] << 8 | c[..., 2], -1)


def _gs2_sub(a, m, name):
    """The subtitle (The Lost Age, Die Vergessene Epoche...), dark red and blended into the blue mountains in the
    title: how much of each pixel is letter is read from its blue, against the blue round it, and the same letters
    are drawn in the lettering's gold on a dark edge (the owner's exception, GS2-5), to be read on any background."""
    b = a[..., 2].astype(float)
    bg = np.maximum(ndimage.percentile_filter(b, 85, size=9), 1)
    lines, cuts = GS2_SUB[name]
    box = np.zeros(m.shape, bool)
    for x0, y0, x1, y1 in lines:
        box[y0:y1, x0:x1] = True
    for x0, y0, x1, y1 in cuts:
        box[y0:y1, x0:x1] = False
    al = np.where(box, np.clip((1 - b / bg) / 0.86, 0, 1), 0)
    al = np.where(al < 0.2, 0, np.clip((al - 0.12) / 0.68, 0, 1)) ** 0.8
    lab, n = ndimage.label(al > 0, np.ones((3, 3)))
    al = np.where(np.isin(lab, [i for i in range(1, n + 1) if al[lab == i].max() > 0.6]), al, 0)
    plate = ndimage.binary_dilation(al > 0.3, np.ones((3, 3)))
    al = al[..., None]
    return _gs2_drawn(m, plate, (al * GS2_GOLD + (1 - al) * GS2_EDGE).round())


def _gs2_sub_jpn(a, m):
    """Japan's subtitle, white with a dark edge in the title: its white and grey strokes without the blue in them,
    the faint joins of わ and れ lifted, the edge drawn dark all round."""
    lo = a.min(axis=2).astype(int)
    box = np.zeros(m.shape, bool)
    box[84:97, 51:131] = True
    grey = (a[..., 2] - a[..., 0] < 40) & box
    lab, n = ndimage.label(grey & (lo > 150), np.ones((3, 3)))
    let = np.isin(lab, [i for i in range(1, n + 1) if (lab == i).sum() >= 2 and lo[lab == i].max() > 200])
    for x, y, v in ((72, 88, 140), (73, 88, 165), (74, 88, 180), (83, 88, 165), (84, 88, 150), (85, 87, 165)):
        let[y, x], lo[y, x] = True, v
    plate = ndimage.binary_dilation(let, np.ones((3, 3)))
    v = np.where(let, lo, np.where(grey, np.minimum(lo, 56), 24))
    return _gs2_drawn(m, plate, np.repeat(v[..., None], 3, axis=2))


def gs2(a):
    """Golden Sun: The Lost Age (USA and Europe): see _gs2, _gs2_tidy and _gs2_sub."""
    return _gs2_sub(a, _gs2_tidy(a, _gs2(a)), "GS2E")


def gs2_ita(a):
    """Golden Sun: The Lost Age (Italy): as gs2."""
    return _gs2_sub(a, _gs2_tidy(a, _gs2(a)), "GS2I")


def gs2_jpn(a):
    """Golden Sun: The Lost Age (Japan): as gs2, without the bits of cloud in the dial's rim at the top right."""
    r, b = a[..., 0], a[..., 2]
    m = _gs2_tidy(a, _gs2(a))
    cloud = (r - b < 30) & ((r * 3 + a[..., 1] * 6 + b) / 10 > 66)
    cloud[:25] = cloud[43:] = False
    cloud[:, :90] = cloud[:, 114:] = False
    return _gs2_sub_jpn(a, _parts(m & ~cloud, 10))



FRAMES = {}  # the frames given on the command line, by mask name (main)


def gs2_dial(a, name):
    """Golden Sun: The Lost Age in Germany, France and Spain: as gs2, with
    the dial filled out from the USA / Europe and Italian ones (their
    subtitles sit apart from it, so more of its ornament joins up): the
    same emblem, the USA one 8 rows higher and 2 columns right of the
    others. Only dial-coloured pixels (redder than blue, or dark) left of
    the lettering are added, so none of the sky comes in. Needs GS2E and
    GS2I's frames in the same run."""
    if "GS2E" not in FRAMES or "GS2I" not in FRAMES:
        sys.exit("GS2D, GS2F, GS2S need GS2E and GS2I's frames too")
    m = _gs2(a)
    us = _gs2(FRAMES["GS2E"])
    ref = np.zeros_like(m)
    ref[8:, :-2] = us[:-8, 2:]
    ref |= _gs2(FRAMES["GS2I"])
    ref[:, 120:] = False
    ok = (a[..., 0] >= a[..., 2]) | (a.max(axis=2) < 0x60)
    return _gs2_sub(a, _gs2_tidy(a, m | (ref & ok)), name)


def _from_edges(bgc):
    """Everything not reached from the frame's edges through `bgc` pixels,
    its specks dropped and holes filled, without single-pixel spurs."""
    lab, _ = ndimage.label(bgc)
    edge = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    logo = ~np.isin(lab, list(edge))
    lab2, n = ndimage.label(logo)
    sizes = ndimage.sum(logo, lab2, range(1, n + 1))
    keep = np.isin(lab2, [i + 1 for i, s in enumerate(sizes) if s >= 30])
    keep = ndimage.binary_fill_holes(keep)
    nb = ndimage.convolve(keep.astype(int), np.ones((3, 3), int), mode="constant") - keep
    return keep & (nb >= 2)


def _flood(p, seeds=()):
    """What `p` reaches from the frame's edges (4-connected), and from the seeds (x, y)."""
    lab, _ = ndimage.label(np.pad(p, 1, constant_values=True))
    return np.isin(lab, [lab[0, 0]] + [lab[y + 1, x + 1] for x, y in seeds])[1:-1, 1:-1] & p


def _poly(points):
    from PIL import ImageDraw
    im = Image.new("L", (W, H), 0)
    ImageDraw.Draw(im).polygon(points, fill=255)
    return np.asarray(im) > 0


def _parts(m, least):
    """m's parts (8-connected) of at least so many pixels."""
    lab, n = ndimage.label(m, structure=np.ones((3, 3)))
    sizes = ndimage.sum(m, lab, range(1, n + 1))
    return np.isin(lab, [i + 1 for i, v in enumerate(sizes) if v >= least])


def _near(m):
    return ndimage.convolve(m.astype(int), np.ones((3, 3)), mode="constant") - 1


def _peel(m, off, rounds):
    """m without its `off` pixels reached from outside, so many deep."""
    for _ in range(rounds):
        m = m & ~(ndimage.binary_dilation(~m) & off)
    return m


def bn3_jpn(a):
    """Battle Network Rockman EXE 3 (Japan): the lettering, swoosh (the title's code inside it), emblem, 3 and (R), from
    BG1 and BG2 (its .fg.png): not the orange circuit board, reached from the edges or closed in by the letters, or its
    orange blended into their black. Not by its colours alone: the 3 has them too, inside its black outline."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ys, xs = np.mgrid[0:H, 0:W]
    e8 = np.ones((3, 3), bool)
    board = np.isin((r << 16) | (g << 8) | b, [0xFF8400, 0xFFBD10, 0xFFA500, 0xF76B10, 0xFFE710])
    out = _flood(board | (ys >= 136), [(48, 51), (208, 54), (187, 66), (23, 66), (199, 79)])
    mark = (xs - 187) ** 2 + (ys - 34) ** 2 <= 5.4 ** 2
    blend = (r >= g) & (g >= b) & (r > b + 22)
    # (the narrow gaps inside the ro and ku, and between the two lines)
    gaps = ((xs >= 54) & (xs <= 66) | (xs >= 20) & (xs <= 27)) & (ys >= 60) & (ys <= 76) | (ys >= 40) & (ys <= 46) & (xs < 110)
    out |= ndimage.binary_dilation(gaps & (r > 200) & (g > 100) & (g < 200) & (b < 70), e8) & blend
    for _ in range(4):
        out |= ndimage.binary_dilation(out, e8) & blend
    warm = blend & (r > g + 36)
    out |= blend & (ys >= 43) & (ys <= 46) & (xs < 110)
    out |= warm & ((xs >= 165) & (xs <= 182) & (ys >= 44) & (ys <= 84) & (b < 90) | (xs >= 140) & (xs <= 151) & (ys >= 74) & (ys <= 83))
    out |= warm & (xs >= 174) & (xs <= 188) & (ys >= 40) & (ys <= 60) & (b < 110) & (r < 250) & ~((xs >= 187) & (ys >= 52)) \
        & ndimage.binary_dilation(out, e8, iterations=2)
    out |= ndimage.binary_dilation(out) & (r > g + 16) & (r > 0x58) & (b < 0xA0) & (b > r - 50)  # (blended into the purple)
    m = ~out | mark
    return m & ((_near(m) > 1) | mark)


def sega_rally(a):
    """SEGA Rally Championship: the red badge out to its outer red line, whole down to its lower corners (the car's roof
    starts beside them), CHAMPIONSHIP and the TM in black, each with a rim one pixel wide in the title's white."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    luma = (r * 3 + g * 6 + b) / 10
    ys, xs = np.mgrid[0:H, 0:W]
    e8 = np.ones((3, 3), bool)
    arch = 47.5 + ((xs - 120) / 84.) ** 2 * 19.5  # (the badge's lower line)
    red = (r > 200) & (g < 130) & (b < 130) & (ys <= 68) & (xs <= 214) & (ys <= arch + 3)
    badge = ndimage.binary_fill_holes(_parts(red, 200))
    text = (ys >= arch - 2) & (ys <= 56.6 + ((xs - 118) / 47.) ** 2 * 6) & (xs >= 68) & (xs <= 168)
    ink = (luma < 150) & (text | (xs >= 215) & (xs <= 228) & (ys >= 60) & (ys <= 68)) & ~badge
    rim = ndimage.binary_dilation(ink, e8) & ~ink & ~badge
    patch = np.full((H, W), -1, np.int64)
    patch[rim & (a.min(axis=2) < 255)] = 0xFFFFFF
    return badge | ink | rim, patch


def sonic2(a):
    """Sonic Advance 2: the logo's own layer (BG2: SA2, and SA2J for Japan's, black where it's empty) out to its white
    border, without the blue its border was smoothed into the sky with."""
    ys = np.mgrid[0:H, 0:W][0]
    m = ~_flood(a.max(axis=2) == 0) & (ys < 120)
    return _peel(m, (a[..., 2] > a[..., 0] + 50) & (a[..., 2] > 0xC0), 3)


def ff12(a, word, banner, small=None):
    """Final Fantasy I & II: Dawn of Souls, and I, II Advance (Japan): the black lettering with an even white rim of two
    pixels, as IV, V and VI Advance have (the title's own line is one pixel, broken, and grey in places), the banner
    under it with its white frame of two, and Japan's small katakana with a rim of one. `word`, `banner` and `small`:
    their layers alone (FF12W, FF12B; FF12JW, FF12JB, FF12JS), the backdrop's colour where they're empty. The rim is
    the title's white ground, drawn where the crystal or a figure is behind it, or the title's line is grey."""
    e8 = np.ones((3, 3), bool)

    def layer(f):
        return (f != f[0, 0]).any(axis=2), (f[..., 0] * 3 + f[..., 1] * 6 + f[..., 2]) / 10
    on, luma = layer(word)
    ink = on & (luma < 165)
    m = ndimage.distance_transform_edt(~ink) <= 2.0
    box, _ = layer(banner)
    m |= ndimage.binary_dilation(box, e8)
    if small is not None:
        on, luma = layer(small)
        dark = on & (luma < 165)
        m |= ndimage.binary_dilation(dark, e8)
        ink |= dark
    patch = np.full((H, W), -1, np.int64)
    patch[m & ~ink & ~box & (a.min(axis=2) < 255)] = 0xFFFFFF
    return m, patch


def bn2_jpn(a):
    """Battle Network Rockman EXE 2 (Japan): the lettering, swoosh, emblem, 2 and TM out to their white border, from
    BG3 alone (its .fg.png; inside the swoosh it's empty, 000000, where the title's code scrolls behind it): not
    the grid, the streak of light behind it, or the grid closed in above the small tsu."""
    v = (a[..., 0] << 16) | (a[..., 1] << 8) | a[..., 2]
    grid = np.isin(v, [0x080808, 0x214A29, 0x316329, 0x4A7B39, 0x000800, 0x001000, 0x000000])
    ys, xs = np.mgrid[0:H, 0:W]
    rows = (ys >= 53) & (ys <= 73)
    streak = rows & ((v == v[:, 3:4]) & (xs < 24) | (v == v[:, 236:237]) & (xs > 220) | (xs < 3) | (xs > 236))
    out = _flood((grid & (ys < 140)) | streak | (ys >= 134), [(50, 46)])
    mx = a.max(axis=2)
    for _ in range(2):
        out |= ndimage.binary_dilation(out) & ((mx < 130) | rows & (xs > 220) & (mx < 200))
    return ~out & (v != 0)


def mra(a):
    """Moto Racer Advance: the big MRA, white inside its grey edge, out to that edge's dark line (its soft shadow on
    the title's white left out), and Motoracer Advance in black with a rim one pixel wide in the title's white."""
    luma = (a[..., 0] * 3 + a[..., 1] * 6 + a[..., 2]) / 10
    ys, xs = np.mgrid[0:H, 0:W]
    e8 = np.ones((3, 3), bool)
    line = (luma < 140) & (ys <= 114)
    out = ndimage.binary_dilation(_flood(~ndimage.binary_dilation(line, e8)), e8) & ~line
    for _ in range(4):  # (the M's two narrow arches)
        out |= ndimage.binary_dilation(out, e8) & (luma >= 178) & ~line & (ys > 78) & (ys < 112)
    big = ~out & (ys <= 114) & ~((xs >= 177) & (xs <= 181) & (ys >= 90) & (ys <= 95) & (luma > 110))
    text = (luma < 205) & (ys >= 118) & (ys <= 133)
    rim = ndimage.binary_dilation(text, e8) & ~text & ~big
    patch = np.full((H, W), -1, np.int64)
    patch[rim & (a.min(axis=2) < 255)] = 0xFFFFFF
    return big | text | rim, patch


def cnk(a):
    """Crash Nitro Kart (USA, Europe): the tyre, lettering, flame and TM over
    a blue swirl. The swirl is blue with more green than red; the tyre is
    lavender, with more red than green. The swirl between the wheel's spokes
    is out too, and the black dots round the flame."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    mx = a.max(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    m = ~_flood((g > r) & (b >= r + 20))
    hub = (xs >= 80) & (xs <= 158) & (ys >= 57) & (ys <= 97)
    gaps = _parts(hub & (b > r + 14) & (g >= r) & (b >= 0x48), 5)
    m &= ~(gaps | (ndimage.binary_dilation(gaps) & hub & (b > r + 4) & (g >= r - 4)))
    for _ in range(3):
        m &= ~(ndimage.binary_dilation(_flood(~m)) & (mx < 0x48) & (xs >= 196) & (ys < 84))
    m &= ~((ys >= 149) & (mx > 0x60))  # (a streak of the swirl's light under the tyre)
    m = _parts(m, 12)
    return m & (_near(m) > 2)


def cnk_jpn(a):
    """Crash Bandicoot Bakusou! Nitro Cart (Japan): its tyre and lettering
    over purple space (blue well above green, red at least green), without
    the purple blended into its edges, or the blue light by the tyre and TM."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ys, xs = np.mgrid[0:H, 0:W]
    m = ~_flood(((b >= r + 20) & (b >= g + 30)) | ((b > r + 20) & (xs > 186)))
    purple = ((b >= g + 22) & (r >= g + 10) & (b >= r * 0.62)) | ((b > r + 20) & (b > g + 10))
    for _ in range(3):
        m &= ~(ndimage.binary_dilation(~m, border_value=1) & purple)
    m &= ~((xs >= 190) & (b > g + 20) & (b > r - 30))
    tm = (xs >= 199) & (xs <= 216) & (ys >= 87) & (ys <= 97)
    m &= ~tm | ((r > 170) & (g < 90) & (b < 110))
    m &= ~((xs >= 194) & (ys >= 80) & ~tm & (b > r + 10) & (b > g + 10))
    m = _parts(m, 8)
    return m & ((_near(m) > 2) | tm)


def amw(a):
    """Muppet Pinball Mayhem (USA, Europe): the three words with their blue outlines, without the badge behind them
    (its bumpers, starbursts and swoosh are partly behind the title's Muppets and roller coaster). Each word: a rough
    shape round it, what isn't blue taken off from outside until the outline stops it; the P of PINBALL and the E of
    MUPPET, whose outlines have a gap, filled in. Drawn: the title showing in the U and between the E and T, in the
    letters' navy, and the P's foot and its blue side down to MAYHEM, where the badge covers them (MPM-1)."""
    from PIL import ImageDraw

    def shape(points):
        im = Image.new("L", (W, H), 0)
        ImageDraw.Draw(im).polygon(points, fill=255)
        return np.asarray(im) > 0
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    blue = (b > r + 34) & (b > g - 12)
    words = ([(41, 5), (56, 4), (72, 4), (88, 5), (100, 6), (111, 8), (111, 11), (109, 13), (109, 21), (107, 22), (100, 22),
              (96, 21), (86, 20), (70, 19), (41, 19)],
             [(33, 29), (37, 26), (46, 24), (56, 22), (70, 21), (92, 20), (101, 21), (102, 29), (107, 30), (106, 35), (105, 36),
              (104, 37), (91, 37), (82, 38), (74, 40), (66, 42), (50, 43), (40, 44), (35, 41), (33, 36)],
             [(25, 50), (30, 47), (38, 45), (50, 44), (62, 44), (80, 44), (100, 44), (105, 44), (105, 52), (103, 57), (100, 63),
              (99, 70), (89, 70), (84, 70), (74, 67), (60, 65), (25, 64)])
    gaps = shape([(88, 6), (98, 6), (98, 20), (92, 20), (88, 18)]) \
        | shape([(37, 28), (46, 28), (47, 37), (43, 38), (42, 44), (40, 44), (37, 36)])
    m = np.zeros((H, W), bool)
    for w in words:
        z = shape(w)
        lab, _ = ndimage.label(np.pad(~(z & blue), 1, constant_values=True))
        k = (z & (lab != lab[0, 0])[1:-1, 1:-1]) | (z & gaps)
        lab, n = ndimage.label(k, structure=np.ones((3, 3)))
        sizes = ndimage.sum(k, lab, range(1, n + 1))
        m |= np.isin(lab, [i + 1 for i, v in enumerate(sizes) if v >= 60])
    for x, y in ((47, 18), (107, 30), (82, 38), (44, 43), (105, 44)):  # (loose pixels at the edge)
        m[y, x] = False
    m[44, 39:44] = True  # (the P's foot)
    patch = np.full((H, W), -1, np.int64)
    patch[9:13, 61] = 0x3142BD
    patch[9:12, 62] = 0x3142BD
    patch[15, 98:101] = 0x3118A5
    patch[17, 99:101] = 0x3118A5
    # the P runs down behind MAYHEM: the one row between them, where the swoosh crosses it, and the notch under it
    patch[45, 39:44] = (0x3142BD, 0x94B5DE, 0xFFFFFF, 0xFFFFFF, 0x52EFEF)
    patch[46, 43] = 0x3118A5
    # its blue side, as thick down to MAYHEM as above (the starburst covers it there)
    patch[41, 35:38] = (0x3118A5, 0x3142BD, 0x3118A5)
    patch[42, 35:39] = (0x3118A5, 0x3118A5, 0x3142BD, 0x3118A5)
    for y in (43, 44, 45):
        patch[y, 36:39] = (0x3118A5, 0x3142BD, 0x3118A5)
    patch[46, 36] = 0x3118A5
    return m | (patch >= 0), patch


def nfo(a):
    """Ninja Five-O (USA): NINJA and FIVE-O without the black brush-stroke
    kanji behind them or the white title screen. Every colour but the
    greys (the kanji, NINJA's white outline, the background, the TM, the
    copyright line) is lettering; then the light pixels left on the
    lettering's edge (its blend into the white) are peeled off, three
    deep, and spurs with fewer than three neighbours dropped."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    keep = ~((abs(r - g) <= 12) & (abs(g - b) <= 12))
    keep[146:] = False
    lab, n = ndimage.label(keep)
    sizes = ndimage.sum(keep, lab, range(1, n + 1))
    keep = np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s >= 30])
    light = a.min(axis=2) >= 150
    for _ in range(3):
        keep &= ~(light & keep & ~ndimage.binary_erosion(keep, border_value=0))
    # FIVE-O (from row 95): the greyish blends where its letters met the
    # kanji (between the I and V, under the I and the dash), greener
    # than red and dull; not its navy, blues or the V's purple
    dull = (g > r) & (a.max(axis=2) - a.min(axis=2) < 60) & (r >= 40)
    dull[:95] = False
    keep &= ~dull
    for _ in range(2):
        nb = ndimage.convolve(keep.astype(int), np.ones((3, 3), int), mode="constant") - keep
        keep &= nb >= 3
    return keep


def nfo_eur(a):
    """Ninja Cop (Europe): NINJA COP to the outside of its white outline,
    without the ragged black and purple rim round it or the blue screen:
    dark pixels, the blue, and the rim's mauve (red well above green, blue
    above green) reached from the edges are clear."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    bgc = (a.max(axis=2) < 160) | ((b > r + 80) & (b > g + 80)) | ((r > g + 20) & (b > g) & (g > 60))
    keep = _from_edges(bgc)
    keep[100:] = False
    return keep


def _ellipse(cx, cy, rx, ry):
    y, x = np.mgrid[0:160, 0:240]
    return ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1


def tmnt(a):
    """TMNT (2007): the four green letters to the outside of their white outline, over the dark globe behind them,
    without the globe's green fire or the city: the globe is a circle, the letters outside it are what's green or
    near white between rows 46 and 97, in one piece with it."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    green = (g > r + 24) & (g > b + 10)
    lit = green | (a.min(axis=2) > 150) & ndimage.binary_dilation(ndimage.binary_opening(green, np.ones((3, 3), bool)), iterations=3)
    lit[:46], lit[97:] = False, False
    lit[:, :30], lit[:, 212:] = False, False
    lit = ndimage.binary_opening(lit, np.ones((2, 2), bool))
    keep = largest(ndimage.binary_closing(lit, np.ones((3, 3), bool)))
    return ndimage.binary_fill_holes(keep | _ellipse(124, 68, 55.5, 56))


def ls2(a, japan=False, usa=False):
    """Lilo & Stitch 2: the cream surfboard with the name on it, and the USA's and Europe's badge with the 2; in the
    USA the box with Hamsterviel Havoc below. Without the green towel, Stitch, Lilo or the beach. The shapes are plain
    ones, measured on the title."""
    if japan:
        return _ellipse(131.6, 110.8, 91.8, 24.6)
    keep = _ellipse(121, 110.8, 97, 24.6) | _ellipse(210.2, 110.2, 20.6, 20.6)
    if usa:
        keep[128:143, 41:188] = True
        keep[130:141, 40:189] = True
    return keep


def vr3(a):
    """V-Rally 3: the main menu's heading (the game has no title screen),
    V-RALLY 3 in cream and gold with a dark outline and its heartbeat line,
    over purple stripes (blue at least 12 above red); the menu below the
    heading's band (from row 44) is left out."""
    r, b = a[..., 0], a[..., 2]
    ys = np.mgrid[0:H, 0:W][0]
    return _from_edges((b >= r + 12) | (ys >= 44))


def rga(a):
    """Racing Gears Advance (USA, Europe): RACING GEARS ADVANCE in white and orange on its dark brown
    shape with the chequered flag, painted into the title picture over a night sky, with the light rim round all
    of it: whatever the sky's dark blues and blacks reach from the picture's edges is out, up to the rim. The strip
    of small lettering along the top, the car and what's below row 84 are left out."""
    mx = a.max(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    return largest(_from_edges((mx < 125) | ((a[..., 2] > a[..., 0] + 40) & (mx < 175)) | (ys < 16) | (ys > 84) | (xs < 66)))


def gt3(a):
    """GT Advance 3: Pro Concept Racing (USA, Europe): GT3 ADVANCE PRO
    CONCEPT RACING painted over a highway and white sky, the GT3 silver
    with blue reflections, ADVANCE black, the subtitle navy: colours the
    highway shares, so no rule on them cuts the lettering out cleanly. The
    outline is a stencil instead, tools/logo_stencils/gt3.png: the
    publisher's logo artwork's silhouette (its glow left out) scaled to
    the title's lettering (0.30 x 0.32, at 59.5, 0: the best overlap with
    the title's grey and black pixels), without the PRO CONCEPT RACING
    line (navy, unreadable on the idle screen's grey). Only its outline is
    used; the pixels are the title's."""
    st = np.asarray(Image.open(os.path.join(ROOT, "tools", "logo_stencils", "gt3.png")).convert("L")) > 127
    return st


def gt3_jpn(a):
    """Advance GT2 (GT Advance 3 in Japan): Advance, GT2 and the bar under them with its katakana, each out to its own
    black outline: the dark lines above the car that don't run on into the picture's edges, what they close in, and
    not the white glow round them or the road's blue between them."""
    luma = (a[..., 0] * 3 + a[..., 1] * 6 + a[..., 2]) / 10
    sat = a.max(axis=2) - a.min(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    e8 = np.ones((3, 3), bool)
    lab, n = ndimage.label((luma < 92) & (sat < 60) & (ys <= 53), structure=e8)
    keep = np.zeros((H, W), bool)
    for i in range(1, n + 1):
        y, x = np.nonzero(lab == i)
        if len(y) >= 4 and x.min() >= 8 and x.max() <= 233 and y.min() >= 5 and not (x.max() < 34 and y.min() < 38):
            keep |= lab == i
    m = ndimage.binary_fill_holes(ndimage.binary_closing(keep, e8)) & ~((ys >= 41) & (ys <= 42))
    m &= ~((a[..., 2] > a[..., 0] + 40) & (a[..., 0] < 0x70) & (ys >= 34) & (ys <= 42) & (xs >= 140))
    white, _ = ndimage.label(luma >= 88)  # (the title's white, down between the e and the G)
    m &= ~((white == white[28, 156]) & (xs >= 150) & (xs <= 159))
    return _parts(_peel(m, luma >= 100, 5), 20)


def er(a):
    """Eragon (USA, Europe: the same title picture): the carved "eragon"
    without the stone it's carved into or its TM. The owner's outline of
    the word (tools/logo_stencils/er.png, from the film's logo), scaled and
    placed on the title's letters (187.5 frame pixels wide, its top left at
    26.75, 15.25: where its outline best follows the letters' edges), and
    one pixel wider all round so the carved rims (the light top edge, the
    shadow below) come too, but for the near-black of the
    deepest shadow, which came out as a ragged dark edge."""
    ink = np.asarray(Image.open(os.path.join(ROOT, "tools", "logo_stencils", "er.png")).convert("L")) >= 128
    ss, x0, y0, w = 4, 26.75, 15.25, 187.5
    h = w * ink.shape[0] / ink.shape[1]
    sw, sh = int(round(w * ss)), int(round(h * ss))
    big = np.zeros((H * ss, W * ss))
    ox, oy = int(round(x0 * ss)), int(round(y0 * ss))
    big[oy:oy + sh, ox:ox + sw] = np.asarray(Image.fromarray(ink.astype(np.uint8) * 255).resize((sw, sh), Image.BILINEAR)) / 255
    m = big.reshape(H, ss, W, ss).mean(axis=(1, 3)) >= 0.5
    luma = (a[..., 0] * 3 + a[..., 1] * 6 + a[..., 2]) / 10
    xs = np.mgrid[0:H, 0:W][1]
    m = _peel(ndimage.binary_dilation(m, iterations=1), luma < np.where(xs < 62, 36, 44), 3)
    near = _near(m)
    return _parts((m & (near >= 3)) | (~m & (near >= 6)), 12)


def _mvdk_cut(a, below):
    """The lettering of Mario vs. Donkey Kong's title: its sky (light blue
    and white, with its stars and white band; the band's blue stripes)
    cleared from the frame's edges; of what's left, anything touching an
    edge (Mario's and Donkey Kong's faces in the corners, Japan's top
    stripe) or from row `below` down goes, and specks under 40 pixels
    (the TM); then the greys and whites left outside the black outline."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    sky = ((a.min(axis=2) >= 0x90) & (b >= r - 8)) | ((b >= 0xC0) & (r < 0x80) & (g >= 0x90))
    lab, _ = ndimage.label(sky)
    edge = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    logo = ~np.isin(lab, list(edge))
    logo[below:] = False
    lab2, n = ndimage.label(logo)
    border = set(np.unique(np.concatenate([lab2[0], lab2[-1], lab2[:, 0], lab2[:, -1]]))) - {0}
    sizes = ndimage.sum(logo, lab2, range(1, n + 1))
    keep = np.isin(lab2, [i + 1 for i, s in enumerate(sizes) if s >= 40 and (i + 1) not in border])
    # the greys and whites outside the black outline (where it blends into
    # the sky, Japan's white rim round マリオ), peeled off the edge until
    # the black is the edge all round
    grey = (a.min(axis=2) >= 0x30) & (a.max(axis=2) - a.min(axis=2) < 48)
    for _ in range(12):
        peel = grey & keep & ~ndimage.binary_erosion(keep, border_value=0)
        if not peel.any():
            break
        keep &= ~peel
    return keep


def mvdk(a):
    """Mario vs. Donkey Kong (USA, Europe: the same title): MARIO, vs. and
    DONKEY KONG with their black shadows and outlines, without the sky,
    the faces, the TM, PRESS START or the copyright line (rows 146 on)."""
    return _mvdk_cut(a, 146)


def mvdk_jpn(a):
    """Mario vs. Donkey Kong (Japan): its katakana lettering and vs.
    burst, without the black MARIO vs. DONKEYKONG line under it (rows 88
    on: unreadable on the second screen's dark), the sky, the stripes,
    PRESS START, the Mini-Marios or the copyright line."""
    return _mvdk_cut(a, 88)


def bgd(a):
    """Baldur's Gate: Dark Alliance (USA, Europe: the same title picture):
    FORGOTTEN REALMS on its plaque, Baldur's Gate, the red crescent and
    DARK ALLIANCE, painted into the title's parchment map with soft edges
    that no colour rule follows. The outline is a stencil,
    tools/logo_stencils/bgd.png: the owner's full-size logo artwork's
    silhouette (1312x592, Nov 15, 2026), each part scaled and placed on
    the title's lettering on its own, as the game draws them a little
    apart (frame x = tx + sx * artwork x, y = ty + sy * artwork y): the
    plaque 0.1670 x 0.1667 at 9.92, 7.50 (its box measured: the frame,
    its outer border and the ornament); Baldur's Gate 0.1641 x 0.1757 at
    5.61, 4.05; the crescent with DARK 0.1251 x 0.1341 at 35.09, 12.43;
    ALLIANCE 0.1278 x 0.1369 at 38.51, 11.58 (the last three where their
    edges best follow the title's). A pixel is in where the artwork
    covers 30% of it or more, so the letters' dark rims and the
    crescent's red edge come along; the TMs aren't in the artwork and
    are left out. Only its outline is used; the pixels are the title's. Then the edge's pixels that are
    the map's own colour there (its average round about, the lettering left out) go, but for the plaque's
    and the apostrophe, three pixels in all."""
    art = np.asarray(Image.open(os.path.join(ROOT, "tools", "logo_stencils", "bgd.png")).convert("L")) > 127
    ys, xs = np.mgrid[0:H, 0:W]
    e8 = np.ones((3, 3), bool)
    plain = ~ndimage.binary_dilation(art, e8, iterations=2)
    part = np.maximum(ndimage.gaussian_filter(plain.astype(float), 5), 1e-3)
    local = np.stack([ndimage.gaussian_filter(a[..., n] * plain.astype(float), 5) / part for n in range(3)], axis=2)
    apostrophe = art & (xs == 120) & (ys >= 23) & (ys <= 25)
    m = _peel(art, (np.abs(a - local).sum(axis=2) < 30) & (ys > 21), 1)
    m |= ~m & art & (_near(m) >= 6)
    return _parts(m, 6) | apostrophe


def rs(a):
    """Rebelstar: Tactical Command (USA, Europe: the same title picture): rebelstar, the star and TACTICAL
    COMMAND, painted into the title picture over a planet and space with
    the same greys and dark outlines, so no rule on colours cuts them out.
    The outline is a stencil instead, tools/logo_stencils/rs.png: the
    silhouette of the owner's copy of the logo (its transparency), scaled
    to 0.21 of its size with its top left at 7.5, 10.5 (where it best
    matches the title's lettering, a correlation of 0.90 over the stencil:
    found by search). Only its outline is used; the pixels are the
    title's. Not the TM or Press START."""
    st = np.asarray(Image.open(os.path.join(ROOT, "tools", "logo_stencils", "rs.png")).convert("L")) >= 128
    ss, x0, y0, scale = 4, 7.5, 10.5, 0.21
    sw, sh = int(round(st.shape[1] * scale * ss)), int(round(st.shape[0] * scale * ss))
    big = np.zeros((H * ss, W * ss))
    ox, oy = int(round(x0 * ss)), int(round(y0 * ss))
    sm = np.asarray(Image.fromarray(st.astype(np.uint8) * 255).resize((sw, sh), Image.BILINEAR)) / 255
    hh, ww = min(sh, H * ss - oy), min(sw, W * ss - ox)
    big[oy:oy + hh, ox:ox + ww] = sm[:hh, :ww]
    return big.reshape(H, ss, W, ss).mean(axis=(1, 3)) >= 0.5


def sar(a):
    """Shantae Advance: Risky Revolution: the lettering, its red swoosh and "Risky Revolution!" over
    the title's purple gradient, all one layer with the menu and copyright from row 114 (the
    "y" of "Risky" reaches row 113). The gradient is the colours on the frame's sides and top above
    that row: what they reach from the edges is out (its 26 shades are too many for edgeClear)."""
    top = a[:114]
    key = lambda p: (p[..., 0] << 16) | (p[..., 1] << 8) | p[..., 2]
    sides = np.concatenate([key(top[:, :2]).ravel(), key(top[:, -2:]).ravel(), key(top[0]).ravel()])
    bgc = np.isin(key(a), np.unique(sides))
    bgc[114:] = True
    lab, _ = ndimage.label(bgc)
    edge = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    return ~np.isin(lab, list(edge))



def _cbj(a, ymax, burst, shadow, fist, cut, keep, through):
    """Car Battler Joe's lettering and badge, painted into one title picture with Joe: out goes what the title's light
    background, the yellow `burst` behind and the lilac drop `shadow` reach from the frame's edges, Joe's `fist` and
    the scraps beside it (`cut`), the light pixels blended into the background at the edge, and the background seen
    through the machine (`through`). `keep`: the badge's own light top. The largest part."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    luma, sat, mn = (r * 3 + g * 6 + b) / 10, a.max(axis=2) - a.min(axis=2), a.min(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    pale = (mn >= 212) | ((luma >= 200) & (sat <= 18))
    out = _flood((pale | burst | shadow | cut | _poly(fist) | (xs >= 135) | (ys >= ymax)) & ~keep)
    pipe = (b > r + 14) & (luma < 225)
    for _ in range(3):
        out |= ndimage.binary_dilation(out) & ~keep & (((luma >= 150) & (sat <= 30) & ~pipe) | shadow | burst)
    m = largest(_parts(~out & ~cut & ~through, 1))
    return m & (_near(m) > 1)


def cbj(a):
    """Car Battler Joe (USA): CAR BATTLER JOE and its badge, without its drop shadow."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    luma, mn = (r * 3 + g * 6 + b) / 10, a.min(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    burst = (r > 225) & (g > 170) & (b < 140) & (xs >= 114) & (ys >= 55)
    shadow = (b > g + 10) & (r > g) & (b > r) & (luma > 95)
    cut = ((xs >= 116) & (ys >= 54)) | ((xs >= 115) & (ys >= 62)) | ((ys <= 17) & (xs >= 121)) | (ys <= 16) \
        | ((ys >= 54) & (xs <= 32)) | ((ys >= 62) & (xs >= 113) & (ys <= 65))
    through = ((mn >= 196) | ((luma >= 170) & (b > g + 4) & (r > g))) & (ys >= 62) & ~((xs >= 48) & (xs <= 87) & (ys <= 78))
    return _cbj(a, 104, burst, shadow, [(123, 0), (160, 0), (160, 42), (135, 42), (134, 27), (130, 22), (124, 19), (124, 16),
                                        (121, 15)], cut, _poly([(20, 19), (121, 19), (121, 21), (20, 21)]), through)


def cbj_jpn(a):
    """Gekitou! Car Battler Go!! (Japan): 激闘! カーバトラー GO!! and its badge, down to its tip."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    luma, sat, mn = (r * 3 + g * 6 + b) / 10, a.max(axis=2) - a.min(axis=2), a.min(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    burst = (r > 225) & (g > 170) & (b < 140) & (xs >= 72) & (ys >= 48)
    yellow = (r > 200) & (g > 200) & (b < 150)
    cut = ((ys <= 21) & (xs >= 66)) | ((ys <= 21) & (ys >= 20) & ~yellow & (xs < 66)) | ((xs >= 125) & (ys <= 39) & (sat > 30)) \
        | ((xs >= 70) & (ys >= 112) & (r > 150) & (r > b + 60)) | ((ys == 53) & (xs >= 104) & (luma > 140))
    # (not GO, the long stroke of the to, the !! or the tip)
    through = (mn >= 214) & (ys >= 62) & ~((xs >= 40) & (xs <= 84) & (ys <= 99)) \
        & ~((xs >= 74) & (xs <= np.where(ys > 99, 79, 82)) & (ys <= 113)) & ~((xs >= 85) & (xs <= 99) & (ys >= 68) & (ys <= 92)) \
        & ~((xs >= 60) & (xs <= 76) & (ys >= 106))
    return _cbj(a, 131, burst, np.zeros((H, W), bool), [(105, 0), (160, 0), (160, 45), (130, 37), (119, 37), (116, 30), (121, 22),
                                                        (119, 20), (105, 20)], cut, _poly([(60, 23), (116, 23), (112, 28), (60, 28)]), through)


CRV_ARM = [(216, 91), (224, 84), (230.5, 80), (232.5, 82.5), (218, 97), (214.5, 94.5)]


def crv(a):
    """Cruis'n Velocity (USA, Europe): Cruis'n and VELOCITY over the title's grey and light
    burst. What those reach from the edges is out, then the pale glow and grey shadow along the
    script's strokes are peeled off, so it ends on its own yellow and orange; the Y's white arm stays."""
    from PIL import ImageDraw
    mx, mn = a.max(axis=2), a.min(axis=2)
    sat = np.where(mx > 0, (mx - mn) / np.maximum(mx, 1), 0)
    luma = 0.3 * a[..., 0] + 0.59 * a[..., 1] + 0.11 * a[..., 2]
    rows = np.mgrid[0:H, 0:W][0]
    poly = Image.new("L", (W, H), 0)
    ImageDraw.Draw(poly).polygon(CRV_ARM, fill=255)
    arm = np.asarray(poly) > 0
    arm_px = arm & ((luma >= 200) | (luma < 100) | (sat > 0.15))
    bgc = (sat < 0.18) & (luma >= 112) & ~arm_px
    bgc[118:] = True
    lab, _ = ndimage.label(bgc)
    edge = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    reached = np.isin(lab, list(edge))
    logo = ~reached
    shut, n = ndimage.label(bgc & ~reached)
    for i, size in enumerate(ndimage.sum(bgc & ~reached, shut, range(1, n + 1))):
        if size >= 50:
            logo[shut == i + 1] = False
    logo[118:] = False
    logo = comps(logo, 30)
    # the glow and shadow: pale or grey pixels by a yellow / orange stroke, and dark grey ones above and below the letters
    neutral = (mx - mn) <= 28
    warm = (sat >= 0.55) & (luma >= 100) & (a[..., 0] >= 200)
    strong = (sat >= 0.55) & (luma >= 55)
    near = ndimage.distance_transform_edt(~warm) <= 4
    glow = ((~strong & (luma >= 130)) | (neutral & (luma >= 34) & (luma < 130))) & near
    dark = neutral & (luma >= 34) & (luma < 100) & ((rows < 72) | (rows >= 104))
    bar = neutral & (luma >= 34) & (luma < 200) & (rows >= 105)
    peelable = (glow | dark | bar) & ~ndimage.binary_dilation(arm, iterations=1)
    # small pale pieces shut in by the strokes (the o's counter) are background
    lab, n = ndimage.label(~strong & (luma >= 130) & logo & ~arm)
    for i in range(1, n + 1):
        piece = lab == i
        if piece.sum() <= 30 and (ndimage.distance_transform_edt(~warm)[piece] <= 1.5).mean() >= 0.8:
            logo[piece] = False
    four = ndimage.generate_binary_structure(2, 1)
    for _ in range(7):
        peel = ndimage.binary_dilation(~logo, structure=four) & logo & peelable
        if not peel.any():
            break
        logo &= ~peel
    # no spurs: a pixel with fewer than two 4-neighbours goes, twice
    for _ in range(2):
        nb = ndimage.convolve(logo.astype(int), np.array([[0, 1, 0], [1, 0, 1], [0, 1, 0]]), mode="constant")
        logo &= nb >= 2
    # the base bar: its three rows over the orange line (silver dashes and all) are the title's own,
    # the grey shadow under the line is not
    orange = (a[..., 0] >= 200) & (a[..., 1] >= 80) & (a[..., 1] <= 140) & (a[..., 2] <= 90)
    line = 105 + int(orange[105:118].sum(axis=1).argmax())
    ends = np.nonzero(orange[line])[0]
    logo[line - 3:line, ends.min():ends.max() + 2] = True
    logo[line + 1:] = False
    return comps(logo, 30)


def m12(a):
    """MOTHER 1+2 (Japan; the English translation's title is the same): the
    MOTHER 1+2 lettering with its globe and (R), painted into the title's
    red with it (one layer): every pixel but the red and its darker edge
    (DE2908, BD2108), down to row 60 (not the copyright line); the red
    inside the R, the (R) and between the letters goes too, and specks
    under 16 pixels."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    red = np.zeros(r.shape, bool)
    for c in ((0xDE, 0x29, 0x08), (0xBD, 0x21, 0x08)):
        red |= (abs(r - c[0]) + abs(g - c[1]) + abs(b - c[2])) < 20
    keep = ~red & ~(r > g + 40)
    keep[60:] = False
    return comps(keep, 16)


def _mmbn4(a, below):
    """Mega Man Battle Network 4 (USA, Europe): the lettering on the title's
    streaked backdrop, the same layer. The backdrop's colours are the ones at
    the picture's edges and from row `below` down (under the lettering);
    reached from the edges through them, they're clear, the lettering's own
    outline (colours the backdrop doesn't have) stopping them. The shine
    running over the lettering stays inside it."""
    k = (a[..., 0] << 16) | (a[..., 1] << 8) | a[..., 2]
    ref = np.zeros(k.shape, bool)
    ref[below:, :] = True
    ref[:, :4] = ref[:, -4:] = ref[:3, :] = True
    bg = np.isin(k, np.unique(k[ref]))
    m = _from_edges(bg)
    # the backdrop closed in by the lettering (Europe's, between NETWORK
    # and the 4): patches of its colours of 8 pixels or more
    lab, n = ndimage.label(m & bg)
    sizes = ndimage.sum(m & bg, lab, range(1, n + 1))
    return m & ~np.isin(lab, [i + 1 for i, sz in enumerate(sizes) if sz >= 8])


def mmbn4_usa(a):
    """Mega Man Battle Network 4: Red Sun and Blue Moon (USA)."""
    return _mmbn4(a, 118)


def _cut(m, off):
    """m without its `off` pixels reached from outside (4-way): a title's softened edge."""
    lab, _ = ndimage.label(~m | (m & off))
    return m & ~np.isin(lab, np.setdiff1d(np.unique(lab[~m]), [0]))


def _colours(a, colours, within=20):
    """Pixels within so much of one of the colours (0xRRGGBB)."""
    near = np.zeros(a.shape[:2], bool)
    for c in colours:
        near |= np.abs(a - [c >> 16, c >> 8 & 255, c & 255]).sum(axis=2) < within
    return near


def _alone(layer):
    """What a layer shown alone (its .fg.png) has on it: all but the backdrop reached from the picture's edges."""
    lab, _ = ndimage.label((layer == layer[0, 0]).all(axis=2))
    edge = np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))
    return ~np.isin(lab, edge[edge > 0])


def mpl(a, layer):
    """Mario Pinball Land (USA): the lettering out to its yellow border, without the greens and blues that border
    fades to on the title's sky (MPL-1)."""
    luma = (a[..., 0] * 3 + a[..., 1] * 6 + a[..., 2]) / 10
    return _parts(_cut(_alone(layer), (a[..., 0] < 0xD0) & (luma > 60)), 4)


def mpl_eur(a, layer):
    """Super Mario Ball (Europe): the lettering out to its silver edge, without the title's blue round it (MPL-1)."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    return _parts(_cut(_alone(layer), (b > r + 34) & (b > g + 18)), 4)


def medarot(a, layer):
    """Medarot Ni Core (Japan; the frame's layers BG0 and the sprites): the lettering and the emblem without the
    dotted green and grey they fade to on the circuit board; the emblem's own dark green line stays whole (MB-1)."""
    luma = (a[..., 0] * 3 + a[..., 1] * 6 + a[..., 2]) / 10
    ys, xs = np.mgrid[0:H, 0:W]
    line = _poly([(82, 41), (82, 38), (120, 16), (150, 35), (150, 41)]) | _poly([(82, 75), (100, 75), (100, 92), (82, 92)])
    green = _colours(a, [0x526B4A, 0x395239]) & ~line
    # (the layers alone are black where they're clear: black on the title too is the lettering's)
    on = (layer > 0).any(axis=2) | ((layer == 0) & (a == 0)).all(axis=2)
    m = _cut(on & (ys < 108), green)
    grey = _colours(a, [0x7B84A5, 0x8C9C9C, 0xA5B5B5])
    m &= ~(grey & np.roll(~m, -1, 1) & np.roll(luma < 40, 1, 1) & (xs >= 165))  # (dots right of its black line)
    loose = grey | _colours(a, [0x526B4A, 0x395239, 0x6B7B84, 0x636B73, 0x525252, 0x082108])
    for _ in range(2):
        beside = ndimage.convolve(m.astype(int), np.array([[0, 1, 0], [1, 0, 1], [0, 1, 0]]), mode="constant")
        m = _cut(m & ~(loose & (beside <= 1) & ~line), green)
    return _parts(m, 8)


def mmbn4_eur(a):
    """Mega Man Battle Network 4: Red Sun and Blue Moon (Europe: the
    lettering laid out its own way, the TM at its top right): without the light edge
    it fades to on the backdrop, but for the gold of the coin; the TM's black alone."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    luma = (r * 3 + g * 6 + b) / 10
    ys, xs = np.mgrid[0:H, 0:W]
    coin = (r > g) & (g > b + 60) & (luma >= 95) & (xs >= 135) & (xs <= 150) & (ys >= 44) & (ys <= 63)
    # (the backdrop shut in by the 4)
    shut = ((g > 70) | (b > 60)) & (luma >= 60) & (xs >= 166) & (xs <= 177) & (ys >= 60) & (ys <= 67)
    m = _cut(_mmbn4(a, 125) & ~shut, (luma >= 74) & ~coin)
    return _parts(m & ~((xs >= 208) & (luma >= 30)), 4)


def mmbn4_jpn(a):
    """Rockman EXE 4: Tournament Red Sun and Blue Moon (Japan): the lettering
    with the emblem's ring behind it, on a gradient (one colour a row, two
    where it turns): a pixel is backdrop when its colour is one of the
    picture's edge columns' within two rows of it. Out too: the edge's shades
    between that and black, and the backdrop seen between the letters, in pieces
    of 3 pixels up, and the emblem's edge down to its solid black. The small ROCKMAN EXE over it is left out
    (the owner's word, Dec 26: too small and soft to read)."""
    cols = list(range(4)) + list(range(W - 4, W))
    k = (a[..., 0] << 16) | (a[..., 1] << 8) | a[..., 2]
    bg = np.zeros(k.shape, bool)
    same, rim = np.zeros(k.shape, bool), np.zeros(k.shape, bool)
    size = np.linalg.norm(a, axis=2)
    share = np.zeros(k.shape)  # (how near the backdrop's brightness)
    for y in range(H):
        rows = a[max(0, y - 2):y + 3][:, cols].reshape(-1, 3)
        bg[y] = np.isin(k[y], np.unique(k[max(0, y - 2):y + 3][:, cols]))
        for c in np.unique(rows, axis=0):
            n = np.linalg.norm(c)
            same[y] |= np.abs(a[y] - c).sum(axis=1) < 8
            rim[y] |= ((a[y] @ c) / np.maximum(size[y] * n, 1) > 0.985) & (size[y] <= n * 1.03) & (size[y] > 34)
        share[y] = size[y] / np.linalg.norm(a[y][cols].mean(axis=0))
    ys, xs = np.mgrid[0:H, 0:W]
    m = _from_edges(bg | (ys >= 142))  # (the copyright line below)
    title = (ys >= 26) & (ys <= 33) & (xs >= 26) & (xs <= 97)
    lower = (ys >= 77) & (ys <= 108) & (xs <= 176)  # (the lower line of lettering has the backdrop's blue or red in it)
    seen = (same | ((share > 0.8) & rim & (ys < 77) & (xs <= 112))) & m
    lab, n = ndimage.label(seen)
    count = np.bincount(lab.ravel(), minlength=n + 1)
    above = np.bincount(lab[~lower], minlength=n + 1)
    m &= ~((lab > 0) & (count[lab] >= 3) & (above[lab] > 0)) & ~title
    m = _cut(m, rim | same)
    # the emblem's own edge: down to its solid black. Not beside the lettering and the 4, whose edges are silver
    emblem = (ys >= 109) | ((ys <= 37) & (xs + ys <= 218)) | ((ys >= 64) & (xs >= 183))
    emblem |= ((ys >= 100) & (xs <= 66)) | ((ys >= 23) & (xs >= 195))
    luma = (a[..., 0] * 3 + a[..., 1] * 6 + a[..., 2]) / 10
    bright = ndimage.binary_dilation(ndimage.binary_opening(m & (luma > 90), np.ones((3, 3), bool)), np.ones((3, 3), bool))
    m = _peel(m, emblem & ~bright & (a.max(axis=2) > 0x10), 3)  # (the ring's gold and the 4 are kept)
    return _parts(m, 12)


def mmbn6(a):
    """Mega Man Battle Network 6 (all six releases): the lettering is painted
    into the title's backdrop (its gradient and the cybeast behind it) on
    BG1, a 256-colour layer; the lettering's pixels are palette indices 1-79,
    the backdrop's 80 and up. Its frame is BG1's index picture, not its
    colours: tools/bg8_index.py ROM 450 1 OUT.png (the grey is the index).
    Specks of under 8 pixels are dropped."""
    idx = a[..., 0]
    m = (idx >= 1) & (idx < 80)
    lab, n = ndimage.label(m)
    sizes = ndimage.sum(m, lab, range(1, n + 1))
    return np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s >= 8])


def peel(m, good, rounds=5):
    """m less its outermost pixels that aren't the outline's own (good), a layer at a time: the background and the
    shades between it and the outline."""
    m = m.copy()
    for _ in range(rounds):
        edge = m & ndimage.binary_dilation(~np.pad(m, 1), iterations=1)[1:-1, 1:-1]
        bad = edge & ~good
        if not bad.any():
            break
        m &= ~bad
    return m


def lone(m, light, least=4):
    """m less its light edge pixels with fewer than `least` of the eight round them in it: specks along the edge."""
    m = m.copy()
    for _ in range(3):
        n = ndimage.convolve(m.astype(int), np.ones((3, 3), int), mode="constant") - 1
        bad = m & light & (n < least)
        if not bad.any():
            break
        m &= ~bad
    return m


def mpt_us(a, hole):
    """Mario Tennis: Power Tour (USA): the title's lettering out to its own dark outline (MPT-1). a: the title frame;
    hole: BG1 alone (see mpt), which gives the lettering's place, with a ring of sky, cloud and houses round it."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    good = ((a.max(axis=2) < 118) & (b < r + 28)) | ((r < 45) & (g >= 98) & (b > 120) & (b < 215))  # (and the I's blue)
    m = mpt(hole) & ~((b > 125) & (r < 50) & (g < 92))  # (the sky between the letters)
    return comps(peel(m, good), 20)


def mpt_eur(a, hole):
    """Mario Power Tennis (Europe): as mpt_us, its outline dark green; the grey shadow under it out."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    good = ((g > r + 10) & (g > b + 5) & (g < 115)) | ((a.max(axis=2) < 40) & (b < r + 20))
    m = mpt(hole) & ~((b > 190) & (r < 40) & (g < 100))
    return comps(peel(m, good), 20)


def mpt_jpn(a, hole):
    """Mario Tennis Advance (Japan): as mpt_us, its outline silver grey, Advance's black. The name in katakana,
    black on a cloud, gets a rim of the cloud's white one pixel wide, drawn where the title has sky there."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ys, xs = np.mgrid[0:H, 0:W]
    mx, mn = a.max(axis=2), a.min(axis=2)
    name = (ys >= 49) & (ys <= 58) & (xs <= 100)
    script = (xs >= 95) & (ys >= 46) | (xs >= 214) & (ys >= 38)  # (Advance, where it's clear of the letters above)
    sky = (b > r + 28) & ~((g >= 120) & (b > 200) & (r < 60))  # (not the I's blue)
    bad = sky | ((mn > 212) & ~script) | ((mn > 212) & (xs < 118) & (ys > 50)) | (script & (mx - mn > 42)) \
        | ((xs >= 206) & (ys < 46) & (r > g + 40) & (b < 110)) | ((xs >= 206) & (ys < 46) & (mx - mn > 60) & (xs > 211))
    m = mpt(hole) & ~name & ~((b > 130) & (r < 50) & (g < 100))
    m = comps(peel(m, ~bad, 6), 20)
    # Advance: pen strokes in greys and black, sloping up to the right over coloured houses (the cloud at its left
    # end is white, the pen's end there grey)
    pen = ((mx - mn <= 24) | ((mx < 75) & (mx - mn < 42) & (b < r + 24))) & (xs >= 95) & (ys <= 70 - (xs - 95) * 0.155) \
        & ~((mn > 200) & (xs < 116) & (ys >= 57)) & ~((mn > 200) & (xs < 102))
    lab, n = ndimage.label(pen, structure=np.ones((3, 3)))
    sizes = ndimage.sum(pen, lab, range(1, n + 1))
    pen = np.isin(lab, [i + 1 for i, v in enumerate(sizes) if v >= 25])
    free = (ys >= 48) | ((xs >= 216) & (ys >= 38))
    m = lone((m & ~free) | (pen & free), mx > 90, 3) & ~((ys >= 44) & (xs >= 95) & (mx - mn > 55))
    m |= mpt(hole) & (mn > 190) & (xs >= 213) & (xs <= 220) & (ys >= 13) & (ys <= 18)  # (the TM)
    kana = name & (ys >= 51) & (ys <= 56) & (mx < 150) & (b < r + 40)
    rim = ndimage.binary_dilation(kana, np.ones((3, 3), bool)) & ~kana & ~m
    patch = np.full((H, W), -1, np.int64)
    patch[rim] = 0xFFFFFF
    return m | kana | rim, patch


def mga_us(a, hole):
    """Mario Golf: Advance Tour (every release but Japan's): the lettering, the golfer and the plate, out to their own
    edges: black, gold, and the golfer's and plate's lilac greys; the TM as it is."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ys, xs = np.mgrid[0:H, 0:W]
    mx, mn = a.max(axis=2), a.min(axis=2)
    # (the golfer's and plate's lilac greys, the letters' gold edges and black, and the letters' own colours)
    good = ((mx < 110) & (b < r + 25) & (g < r + 16)) | ((r > 140) & (g > 115) & (b < r - 25) & (g > r - 60)) \
        | ((b >= r + 5) & (b <= r + 26) & (g >= r - 5) & (mx > 110)) | ((xs < 80) & (mx - mn <= 24) & (mn < 250)) \
        | ((r > 150) & (g < 48) & (b < 60)) | ((g > 130) & (r > 70) & (r < 150) & (b < 80)) \
        | ((xs >= 100) & (xs <= 126) & (ys >= 16) & (r > 40) & (r < 105) & (g > 85) & (g < 150) & (b > 140) & (b < 205))
    tm = (xs >= 217) & (ys >= 38) & (ys <= 45)
    sky = ((b > 180) & (r < 60)) | ((r > 200) & (g > 50) & (g < 180) & (b > 30) & (b < 170) & (g < r - 55) & (b > g - 60)) \
        | ((b > 215) & (b > r + 40))
    m = mpt(hole) & (ys <= 66) & (xs <= 232)  # (the last columns: holes for a tree, not the logo)
    # the castle, between the L and the F and under the O and the G
    sky |= (xs >= 198) & (xs <= 207) & (ys >= 14) & (ys <= 34) & (((r > 130) & (g < 120)) | (mn > 150))
    sky |= (ys >= 43) & (((xs >= 144) & (xs <= 160)) | ((xs >= 168) & (xs <= 188))) & (ys <= 46) & (r > g + 35)
    keep = comps(lone(peel(m & ~sky & ~tm, good, 6), mn > 150), 12)
    return keep | (m & tm & ((mx < 110) | (mn > 200)))


def mga_jpn(a, hole):
    """Mario Golf: GBA Tour (Japan): as mga_us, its edges lavender, purple and navy; the (R) as it is."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    mx, mn = a.max(axis=2), a.min(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    good = ((g <= r + np.where(r < 140, 34, 8)) & (b >= r + 6) & (mn < 246)) | ((mx < 80) & (g < r + 14))
    mark = (xs - 212) ** 2 + (ys - 38) ** 2 <= 34
    sky = ((b > 180) & (r < 60) & (g > 90)) | ((r > 200) & (g > 90) & (g < 150) & (b > 60) & (b < 110))
    sky |= (mn > 250) & (xs >= 28) & (xs <= 48) & (ys >= 38) & (ys <= 50)  # (the cloud between the golfer's legs)
    return comps(lone(peel(mpt(hole) & ~sky & ~mark, good, 6), mn > 150), 12) | mark


def mpt(a):
    """Mario Power Tennis (all three releases: MPTE, MPTP, MPTJ): the title's
    lettering is painted into its whole picture (BG2), the sky (BG1) laid
    over it with a hole where the lettering is. Its frame is BG1 alone (the
    harness's `layershot`: T_L1.png, magenta where BG1 has nothing): the
    lettering is the magenta in the rows the sky covers, its specks dropped
    (the TM is BG1's own)."""
    hole = (a[..., 0] == 255) & (a[..., 1] == 0) & (a[..., 2] == 255)
    rows = np.nonzero((~hole).any(axis=1))[0]
    m = np.zeros(hole.shape, bool)
    m[:rows.max() + 1] = hole[:rows.max() + 1]
    lab, n = ndimage.label(m)
    sizes = ndimage.sum(m, lab, range(1, n + 1))
    return np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s >= 20])


def a2t(a):
    """Pinball Tycoon (USA, Europe): the whole silver pinball, PINBALL TYCOON
    and the lightning on it, without the floating dollar bills (PT-1). The
    title's PRESS START, painted on the ball's bottom, is painted over (the
    exception to PT-1), and so is the title's black where the ball's shadowed
    lower right falls to nothing (a logo leaves black see-through) and the
    specks round its lower edge: each of those pixels the mean of its
    neighbours, repeated until settled, between the ball's own pixels round
    them and a dark rim just outside the ball, so the ball's shading carries
    on to its edge as a sphere's does. Returns the mask and the painted pixels
    (0xRRGGBB, -1 elsewhere)."""
    r, g, b = (a[..., i].astype(int) for i in range(3))
    mx, mn = a.max(axis=2), a.min(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    dist = np.sqrt((xs - 122.0) ** 2 + (ys - 78.0) ** 2)
    inball = dist <= 76
    text = inball & (ys >= 134) & (ys <= 152) & (mn > 120)
    text = ndimage.binary_dilation(text, iterations=1) & inball & (ys >= 133) & (ys <= 153)
    # (the lower half's edge: the title's near-black and stray pixels within 4 of the rim)
    lum = a.astype(float).mean(axis=2)
    low = inball & (ys >= 100)
    specks = low & (dist > 72) & ((mx < 20) | (np.abs(lum - ndimage.median_filter(lum, size=5)) > 40))
    paint = text | (low & (mx == 0)) | specks
    known = inball & ~paint
    fill = a.astype(float)
    fill[~inball] = 0x10
    fill[paint] = fill[known & (ys >= 100)].mean(axis=0)
    for _ in range(3000):
        acc = sum(np.roll(fill, d, (0, 1)) for d in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        fill[paint] = (acc / 4)[paint]
    rgb = np.clip(np.round(fill), 0, 255).astype(np.int64)
    # (its lower half the whole disc: its shadowed lower right is nearly black, and cut by
    # brightness the edge there didn't follow the curve)
    ball = ((mx > 18) | (ys >= 100)) & inball
    lightning = (b > g + 18) & (r > g + 8) & (mx > 45) & (ys < 138) & (dist <= 101)
    m = ndimage.binary_fill_holes(largest(ball | lightning | text))
    patch = np.full((H, W), -1, np.int64)
    p = paint & m
    patch[p] = (rgb[..., 0] << 16 | rgb[..., 1] << 8 | rgb[..., 2])[p]
    return m, patch

def bp8(a):
    """Pac-Man Pinball Advance (USA, Europe): the whole emblem (red badge,
    letters, pinball, ADVANCE) off the white title, with an even white
    outline round it (the title's white, cut to a smoothed shape)."""
    mx, mn = a.max(axis=2).astype(int), a.min(axis=2).astype(int)
    white = (mn > 200) & (mx - mn < 30)
    core = ~white
    core[130:] = False
    core = ndimage.binary_fill_holes(largest(core))
    y, x = np.mgrid[-6:7, -6:7]
    shape = ndimage.binary_closing(np.pad(core, 8), structure=x * x + y * y <= 42)
    shape = ndimage.binary_fill_holes(shape)[8:-8, 8:-8]
    y, x = np.mgrid[-2:3, -2:3]
    shape = ndimage.binary_dilation(shape, structure=x * x + y * y <= 6)
    return (ndimage.gaussian_filter(shape.astype(float), 1.5) > 0.5) | core


def bofd(a):
    """Ottifanten Pinball (Germany): the red/yellow Ottifanten Pinball
    lettering with its black outline (rows 0-54), without the horizontal
    blue sky gradient (any colour appearing in the left/right edge columns)."""
    ys = np.mgrid[0:H, 0:W][0]
    k = (a[..., 0] << 16) | (a[..., 1] << 8) | a[..., 2]
    cols = list(range(10)) + list(range(W - 10, W))
    bg = np.zeros(k.shape, bool)
    for y in range(55):
        bg[y] = np.isin(k[y], np.unique(k[max(0, y - 1):min(55, y + 2)][:, cols]))
    m = ~bg & (ys < 55)
    return comps(m, 8)


def ah6(a):
    """Hardcore Pinball (USA, Europe): the pink Hardcore and green Pinball
    lettering on the intro screen (rows 0-94, before the copyright text),
    black background removed."""
    ys = np.mgrid[0:H, 0:W][0]
    m = (a.max(axis=2) > 12) & (ys < 91)
    return comps(m, 15)


def apl(a):
    """Pinball Challenge Deluxe (Europe): the PINBALL CHALLENGE DELUXE lettering
    inside its white outline, without the fire, the frame or the characters."""
    mx, mn = a.max(axis=2).astype(int), a.min(axis=2).astype(int)
    r, g, b = (a[..., i].astype(int) for i in range(3))
    white = (mn > 185) & (mx - mn < 45)
    # (orange and brown: blue well under green; the letters' reds and pinks have them alike)
    fire = (r - b > 50) & ((b < 0.65 * g) | ((mx < 170) & (b < 0.75 * g)))
    lab, n = ndimage.label(white)
    best, best_n = 0, 0
    for i, sl in enumerate(ndimage.find_objects(lab)):
        if sl[1].start < 8 or sl[1].stop > W - 8 or sl[0].start < 16 or sl[0].stop > 120:
            continue  # (the frame's white, round the screen's edges)
        k = int((lab[sl] == i + 1).sum())
        if k > best_n:
            best, best_n = i + 1, k
    region = ndimage.binary_closing(np.pad(lab == best, 4), iterations=2)
    region = ndimage.binary_fill_holes(region)[4:-4, 4:-4]
    m = region & ~fire
    m |= ndimage.binary_fill_holes(m) & ~fire
    m &= ~((g > r + 20) & (g > b))
    m = (ndimage.gaussian_filter(m.astype(float), 1.0) > 0.5) & ~fire
    for _ in range(2):
        edge = m & ~ndimage.binary_erosion(m)
        m &= ~(edge & (mn < 170) & (r > b))
    holes = ndimage.binary_fill_holes(m) & ~m
    lab, n = ndimage.label(holes)
    sizes = ndimage.sum(holes, lab, range(1, n + 1))
    m |= np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s < 60])  # (the letters' own orange shading)
    lab, n = ndimage.label(m)
    sizes = ndimage.sum(m, lab, range(1, n + 1))
    return np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s >= 40])


def gt1_jpn(a):
    """Advance GTA (AG7J): crisp cutout of the Advance GTA emblem (y<56)
    stopping cleanly at its dark outer outline, removing all white/light-grey
    anti-aliased fringe from the white title background (GT1-1)."""
    sub = a[:56, :]
    # Background is pure white (255,255,255) plus light-grey outer halo (>140 neutral)
    light = (sub[:, :, 0] > 140) & (sub[:, :, 1] > 140) & (sub[:, :, 2] > 140) & (
        np.max(sub, axis=2) - np.min(sub, axis=2) < 30
    )
    # Flood-fill from the outer border of the y<56 strip
    seed = np.zeros_like(light)
    seed[0, :] = light[0, :]
    seed[-1, :] = light[-1, :]
    seed[:, 0] = light[:, 0]
    seed[:, -1] = light[:, -1]
    bg = ndimage.binary_propagation(seed, mask=light)
    m = np.zeros((H, W), dtype=bool)
    m[:56, :] = ~bg
    return m


def gt1(a):
    """GT Advance Championship Racing (USA, Europe): yellow/silver GT ADVANCE
    CHAMPIONSHIP RACING lettering over the car windshield/roof (GT1-1), the lower line on its own dark plate;
    without the windscreen that shows between the G and the T, or its black frame right of the T."""
    r, g, b = a[:, :, 0], a[:, :, 1], a[:, :, 2]
    lum = (r * 77 + g * 150 + b * 29) >> 8
    yy, xx = np.mgrid[:H, :W]
    box = (xx >= 2) & (xx <= 145) & (yy >= 6) & (yy <= 54)
    yellow = box & (r > 125) & (g > 125) & (r - b > 35) & (g - b > 35)
    dark = box & (lum < 48)
    dark &= ~((yy >= 34) & (yy <= 39) & ((xx < 14) | (xx > 135)))
    lab, _ = ndimage.label(dark)
    touch = np.unique(lab[ndimage.binary_dilation(yellow, iterations=2) & (lab > 0)])
    outline = np.isin(lab, touch)
    m = ndimage.binary_fill_holes(outline | yellow) & box
    luma = (r * 3 + g * 6 + b) / 10
    screen = (luma >= 22) & (luma < 72) & (a.max(axis=2) - a.min(axis=2) < 26) & (yy >= 12) & (yy <= 36)
    lab, _ = ndimage.label(screen & m)
    hole = (lab > 0) & (np.bincount(lab.ravel())[lab] >= 120)
    beside = ndimage.binary_dilation(hole, np.ones((3, 3), bool), iterations=3)
    m = _peel(m & ~hole, screen & beside & (luma > 28), 3) & ~((yy >= 33) & (yy <= 36) & (xx >= 112))
    m[31:34, 78:80] = m[30, 79] = False  # its last corner, beside the G
    return _parts(m & (_near(m) >= 3), 30)


def sfa3(a):
    """Street Fighter Alpha 3 (USA, Europe) and Street Fighter Zero 3 Upper (Japan): the lettering, the
    3 and its arrow over the title's plain yellow (its backdrop, 0xFFCE18). Inside the outline the
    yellow is the logo's own: the LPHA / ERO letters are holes in their black boxes that show it, so
    they're kept (filled holes), as in the series' own logo. PRESS START and the copyright lines
    (rows 114 on) are left out, and so is the (R) beside the arrow's tail: its ring would keep a
    disc of the yellow (the largest part alone). The title softens the black outline into the
    yellow with two darker yellows (0xAD9418, 0x635218): those go from the outside edge, and where
    the yellow shows as a slit inside the black between the 3 and its arrow, it's painted black."""
    def colour(*rgbs):
        return np.logical_or.reduce([(a == rgb).all(axis=2) for rgb in rgbs])
    bg = colour((0xFF, 0xCE, 0x18))
    soft = colour((0xFF, 0xCE, 0x18), (0xAD, 0x94, 0x18), (0x63, 0x52, 0x18))
    letters = np.zeros((H, W), bool)
    letters[48:72, :150] = True
    soft &= ~letters
    bg[114:] = True
    logo = largest(_from_edges(bg))
    while True:
        rim = logo & soft & ndimage.binary_dilation(~logo, np.ones((3, 3)))
        if not rim.any():
            break
        logo &= ~rim
    logo = largest(logo)
    return logo, np.where(logo & soft, 0, -1)


def ssf2(a, name="ssf2"):
    """Super Street Fighter II Turbo: Revival (USA and Europe: the same title) and Super Street Fighter II X: Revival
    (Japan): SUPER, STREET FIGHTER II TURBO (X) and the REVIVAL plaque, painted into the title picture over its burst of
    light, whose whites and pinks are the letters' own shades too, so no colour rule follows their outline: it's a
    stencil, tools/logo_stencils/ssf2.png (ssf2x.png), cut from the title frame. The light seen between the
    letters stays, as on the title."""
    return np.asarray(Image.open(os.path.join(ROOT, "tools", "logo_stencils", name + ".png")).convert("L")) > 127


def ar6(a):
    """Tom Clancy's Rainbow Six: Rogue Spear (USA, Europe: the same title): the lettering painted
    into the title picture with the soldier and the sky. Its red (the crosshair, RAINBOW SIX, the line round ROGUE
    SPEAR) and white (ROGUE SPEAR, Tom Clancy's with its apostrophe), and the black round all of it, as wide as on
    the title (within 2.9 pixels of them), with the small gaps left inside filled (the letters' counters). The
    soldier's white suit left of the R, his black mask and the gun stay out."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    mx, mn = a.max(axis=2), a.min(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    e8 = np.ones((3, 3), bool)
    red = _parts((r > 95) & (g < 45) & (b < 70) & (r > g * 3.2), 3)
    red |= (r > 150) & (g < 110) & (r > g + 60) & ndimage.binary_dilation(red, e8)
    white = (mn > 120) & (mx - mn < 40)
    let = (mn > 200) & (ys >= 48) & (ys <= 108) & (xs >= 44)
    rs = let | (ndimage.binary_dilation(let, iterations=4) & ((mx < 70) | red))
    lab, n = ndimage.label(~rs)
    rs |= (lab > 0) & (np.bincount(lab.ravel())[lab] < 60)
    small = white & (ys >= 37) & (ys <= 45) & (xs >= 80) & (xs <= 134)
    seed = _parts(red | small | (white & rs & (ys >= 51) & (ys <= 108) & (xs >= 45)), 2)
    far = ndimage.distance_transform_edt(~seed)
    m = seed | ((mx <= 30) & (far <= 2.9)) | (rs & ~((mx > 30) & (far > 1.5) & ~ndimage.binary_erosion(rs, e8)))
    lab, n = ndimage.label(~m)
    m |= (lab > 0) & (np.bincount(lab.ravel())[lab] <= 12)
    m = _peel(m, (mx > 30) & ~seed, 2)
    return _parts(m & (_near(m) >= 3), 20)


def mother3(a, layer):
    """MOTHER 3 (and its translations, whose title is the same): the lettering without the near-black its edges fade
    to on the title's black, which came out as dark dots; its (R) kept (M3-1)."""
    luma = (a[..., 0] * 3 + a[..., 1] * 6 + a[..., 2]) / 10
    ys, xs = np.mgrid[0:H, 0:W]
    on = (layer > 0).any(axis=2)
    m = _peel(on, luma < 58, 2)
    mark = on & (luma >= 58) & (xs >= 183) & (xs <= 192) & (ys >= 26) & (ys <= 38)
    return _parts(m & (_near(m) >= 3), 20) | mark


def _shut(m, most):
    """The parts of m (joined by their sides) of `most` pixels or fewer."""
    lab, _ = ndimage.label(m)
    return (lab > 0) & (np.bincount(lab.ravel())[lab] <= most)


def lady_sia(a):
    """Lady Sia: the green lettering out to its yellow line, on a one-pixel edge in the dark red the title has next to
    that line, and the TM. The title's edge goes on from there through eight pinks to nearly white (a glow made for
    its white background): they're left out (LS-1). Drawn: the edge where the title's own isn't dark red, and the few
    clear or pink pixels shut in by the letters, in the colours beside them. Black is clear."""
    a = a.astype(int)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    v = r << 16 | g << 8 | b
    ys, xs = np.mgrid[0:H, 0:W]
    on = (v != 0) & (ys < 110)
    tm = on & (v == 0x5A1810) & (xs >= np.nonzero(on)[1].max() - 9)
    core = _parts(on & ~np.isin(v, (0xEFC6DE, 0xE763A5, 0xCE397B, 0xE78CBD, 0x941842, 0xEFA5CE, 0xC6216B, 0xA55252,
                                    0xC6637B, 0x5A1810)), 30)
    m = core | _shut(~core, 6)

    def beside(x):
        return ndimage.convolve(x.astype(int), np.ones((3, 3), int), mode="constant") - x
    luma = (r * 3 + g * 6 + b) / 10
    bright = (r > 150) & (g > 140)
    for _ in range(2):  # the soft dark dots outside the yellow line
        edge = m & ndimage.binary_dilation(~m)
        m &= ~(edge & ~bright & (beside(m) <= 3) & (beside(m & bright) >= 1))
        m &= ~(edge & (luma < 62) & (beside(m & bright) >= 2) & (beside(m) <= 4))
    m = _parts(m | (beside(m) >= 5), 30)
    rgb, have = a.copy(), core & m
    while (m & ~have).any():
        got = have.copy()
        for y, x in np.argwhere(m & ~have):
            box = np.s_[max(0, y - 1):y + 2, max(0, x - 1):x + 2]
            if have[box].sum() >= 2:
                c = rgb[box][have[box]]
                rgb[y, x] = c[np.argmin(np.abs(c - np.median(c, 0)).sum(1))]
                got[y, x] = True
        if (got == have).all():
            break
        have = got
    ring = ndimage.binary_dilation(m) & ~m
    ring |= _shut(~(m | ring), 6)
    # not in the narrow gap between the S and its tail, which the edges of both sides would fill
    ring[72, 85:103] = ring[73:79, 86:103] = False
    rgb[ring] = (0x5A, 0x18, 0x10)
    drawn = (m | ring) & (rgb != a).any(axis=2)
    return m | ring | tm, np.where(drawn, rgb[..., 0] << 16 | rgb[..., 1] << 8 | rgb[..., 2], -1)


def pmd_jpn(a, layer):
    """Pokemon Mystery Dungeon: Red Rescue Team (Japan): the lettering's layer, and round its black kana
    (the reading of its kanji) and TM, which can't be seen on a dark screen, one pixel of the white the lettering has
    round it, drawn (PMD-1). The layer's own picture, without the envelope flying over it."""
    luma = (layer[..., 0] * 3 + layer[..., 1] * 6 + layer[..., 2]) / 10
    ys, xs = np.mgrid[0:H, 0:W]
    m = _alone(layer)
    lab, _ = ndimage.label((layer == layer[0, 0]).all(axis=2) & (a != layer).any(axis=2))
    m &= ~((lab > 0) & (np.bincount(lab.ravel())[lab] >= 25))  # (the sunset shut in between the letters)
    lab, _ = ndimage.label(m & (luma < 105) & ((ys < 40) | ((xs >= 213) & (xs <= 230) & (ys >= 78) & (ys <= 92))),
                           structure=np.ones((3, 3)))
    kana = (lab > 0) & (np.bincount(lab.ravel())[lab] < 45)
    edge = ndimage.binary_dilation(kana, np.ones((3, 3), bool)) & ~m
    patch = np.full((H, W), -1, np.int64)
    patch[edge] = 0xF8F8F8
    return m | edge, patch


def _dk_even(a, fill, ok, colour, reach, holes=8):
    """DemiKids' lettering `fill` with an outline of one thickness (`reach`): the title's own pixels where they're the
    outline's (`ok`), `colour` where its background shows through it or it stops short; holes up to `holes` pixels
    closed. The mask, each pixel's colour, and which are drawn (not the title's)."""
    m = ndimage.distance_transform_edt(~fill) <= reach
    lab, n = ndimage.label(~m)
    for i in range(1, n + 1):
        if (lab == i).sum() <= holes:
            m |= lab == i
    rgb = (a[..., 0] << 16) | (a[..., 1] << 8) | a[..., 2]
    return m, np.where(fill | ok, rgb, colour), m & ~(fill | ok)


def dk(a):
    """DemiKids (Light and Dark Version, USA: the same title but for the sphere's colour): the title
    picture's DemiKids lettering (its orange-to-yellow letters and their black outline, without the
    red kanji above Kids), the sphere below it with its "Light Version" / "Dark Version" lettering
    across it, the lettering moved down to sit directly above the version's, over the sphere's top
    (the owner's request, Dec 17, 2026): drawn by the mask itself there (patchAt / patchRgb), from
    the title picture. The sphere is a circle centred at 118.7, 93 (measured on both releases' title)."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    mx = a.max(axis=2)
    luma = (r * 3 + g * 6 + b) // 10
    ys, xs = np.mgrid[0:H, 0:W]
    warm = (r >= 0xA0) & (b < 0x50) & (g >= 0x40)
    brown = (luma < 90) & (r >= g) & (g >= b)
    name, name_rgb, _ = _dk_even(a, _parts(warm & (ys >= 17) & (ys < 52) & ~((ys < 22) & (xs > 172)), 12),
                              (mx < 0x28) | (brown & (r > b + 16)), 0x000000, 2.0)
    version, version_rgb, drawn = _dk_even(a, _parts(warm & (ys >= 84) & (ys <= 99) & (xs >= 68) & (xs <= 170), 6), brown,
                                           0x211810, 2.0)
    d = np.hypot(xs - 118.7, ys - 93.0)
    disc = (d <= 37.7) & ~((d > 35.8) & (g > r + 6) & (g >= b - 14))  # (Light: the teal behind, at its red rim)
    patch = np.full((H, W), -1, dtype=np.int64)
    patch[drawn] = version_rgb[drawn]
    dy = np.nonzero(version.any(axis=1))[0].min() - 1 - np.nonzero(name.any(axis=1))[0].max()
    py, px = np.nonzero(name)
    patch[py + dy, px] = name_rgb[py, px]
    return disc | version | (patch >= 0), patch


def dk_jpn(a, light=True):
    """Shin Megami Tensei: Devil Children, Hikari no Sho and Yami no Sho (Japan): the title picture's
    gold katakana (デビルチルドレン, its small dots red) with their thick black outline, and below them the
    book's name (光の書 in black with a white outline, 闇の書 in white with a black one); not the red
    真・女神転生 above, the wings, the emblem between or the boys' hair beside them (the owner's request,
    Dec 17, 2026), the book's name moved up to sit just under the katakana."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    mx, mn = a.max(axis=2), a.min(axis=2)
    ys, xs = np.mgrid[0:H, 0:W]
    gold = (r >= 0x84) & (b < 0x60) & (r > b + 0x60) & (g <= r + 8) & (ys >= 33) & (ys <= 69) & (xs >= 58) & (xs <= 185) \
        & ~((xs >= 179) & (ys >= 55))
    kata, kata_rgb, drawn = _dk_even(a, _parts(gold, 4), mx < 0x50, 0x000000, 2.3)
    box = (ys >= 95) & (ys <= 123) & (xs >= 80) & (xs <= 165)
    if light:
        book, book_rgb, _ = _dk_even(a, _parts((mx < 0x70) & box, 8), mn >= 0xB8, 0xFFFFFF, 2.0, 4)
    else:  # (what the black closes in, but the background's lilac in a letter's counter)
        book = ndimage.binary_fill_holes(_parts((mx < 0x50) & box, 8)) & ((b - r < 25) | (mn > 150))
        book_rgb = (r << 16) | (g << 8) | b
    patch = np.full((H, W), -1, dtype=np.int64)
    patch[drawn] = kata_rgb[drawn]
    dy = np.nonzero(kata.any(axis=1))[0].max() + 2 - np.nonzero(book.any(axis=1))[0].min()
    py, px = np.nonzero(book)
    patch[py + dy, px] = book_rgb[py, px]
    return kata | (patch >= 0), patch


def srtog(a):
    """Super Robot Taisen: Original Generation (USA, Europe: the same title
    picture): its lettering and the ring round it, painted into the title's
    one 256-colour layer over a blue sky and planet, without the copyright
    line (SRTOG-1). The sky and planet are blue (blue well above red and
    green); the lettering's gold, orange, pink, white rim and dark outline
    aren't, nor is the ring's silver (light, little more blue than red) or
    the orange planet behind the lettering. The ring's blue edge is the
    sky's colour and is left out, as Japan's light-blue line is. Whole from
    top to bottom (the ring's top at row 3, its bottom at 118: the owner's
    report of Dec 26, the earlier mask cut both); no holes filled, so the
    sky inside the ring and between the lettering's parts stays clear."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    base = ~((b > r + 20) & (b > g + 10))
    base |= (r >= 120) & (b - r <= 75) & (g >= r - 10)
    base |= a.max(axis=2) < 110
    base[140:] = False
    m = ndimage.binary_closing(base, iterations=1) & base
    lab, n = ndimage.label(m)
    sizes = ndimage.sum(m, lab, range(1, n + 1))
    return np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s > 300])


def _keep_big(m, least):
    lab, n = ndimage.label(m)
    if not n:
        return m
    sizes = ndimage.sum(m, lab, range(1, n + 1))
    return np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s >= least])


def _outside(bg, box):
    """Within box (x0, y0, x1, y1): what isn't reached from the box's edges
    through `bg` pixels (4-connected, so a wall touching only at corners
    holds)."""
    x0, y0, x1, y1 = box
    sub = np.ones((y1 - y0 + 2, x1 - x0 + 2), bool)
    sub[1:-1, 1:-1] = bg[y0:y1, x0:x1]
    lab, _ = ndimage.label(sub)
    m = np.zeros((H, W), bool)
    m[y0:y1, x0:x1] = (lab != lab[0, 0])[1:-1, 1:-1]
    return m


def _walled(wall, box, grow=0):
    """Within box: the pixels a wall of `wall` pixels (made `grow` thicker to
    close its gaps) shuts off from the box's edges, and the wall itself."""
    x0, y0, x1, y1 = box
    sub = np.zeros((y1 - y0 + 2, x1 - x0 + 2), bool)
    sub[1:-1, 1:-1] = wall[y0:y1, x0:x1]
    bar = ndimage.binary_dilation(sub, iterations=grow) if grow else sub
    lab, _ = ndimage.label(~bar)
    out = lab == lab[0, 0]
    if grow:
        out = ndimage.binary_dilation(out, iterations=grow) & ~sub
    m = np.zeros((H, W), bool)
    m[y0:y1, x0:x1] = (~out)[1:-1, 1:-1]
    return m


def ysc(a):
    """Yu-Gi-Oh! The Sacred Cards (USA: YSCE; Europe: YSCP): the lettering
    alone, the owner's wish of Dec 19 (YSC-5). YU-GI-OH! (black-edged
    letters in a thin orange-yellow outline) is what the title's background
    doesn't reach: the red kanji behind it, the orange glow, the purple-grey
    and beige stone, flooded from the box's edges, then its outline put
    back; THE SACRED CARDS is its cream letters with the thick textured
    brown outline round them (up to 4 pixels out), the stone showing
    through it taken away."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    red = (r > 120) & (g < 70) & (b < 70)
    orange = (r > 200) & (g < 150) & (b < 90) & (r - g > 90)
    stone = (b >= g) & (b >= r - 30) & (r > 70)
    beige = (r > 150) & (r - b < 75) & (g > 120) & (np.minimum(np.minimum(r, g), b) < 225) & (r - b > 20)
    ygo = _outside(red | orange | stone | beige, (58, 18, 188, 57)) & ~((r > 150) & (g < 60) & (b < 70))
    ygo = _keep_big(ygo, 60)
    ygo |= ndimage.binary_dilation(ygo, iterations=1) & orange & (g > 60)
    cream = (r > 235) & (g > 195) & (b > 150)
    brown = (r - b >= 45) & (r < 215) & (r > 50) & ~cream
    dark = (r < 60) & (g < 50) & (b < 40)
    box = np.zeros((H, W), bool)
    box[60:108, 8:234] = True
    letters = _keep_big(cream & box, 15)
    words = ndimage.binary_fill_holes(ndimage.binary_dilation(letters, iterations=4) & (brown | cream | dark) & box)
    words = _keep_big(_keep_big(words, 40) & ~((b >= r - 10) & (r > 40) & (r < 200)), 40)
    return ygo | words


def ysc_jpn(a):
    """Yu-Gi-Oh! Duel Monsters 7: Kettou Toshi Densetsu (Japan: YSCJ): the
    lettering alone, as YSC-5 asks of the USA and Europe titles: YU-GI-OH!,
    遊戯王 with its white outline, 決闘都市伝説 with its red flames, The
    Duelcity Legend, デュエルモンスターズ, the 7 (its red shading, not the
    stone seen inside it) and the (R); about a pixel of the black outline
    round them, no stone or purple sky. Painted on the stone in its colours,
    so the outline is a stencil, tools/logo_stencils/ysc_jpn.png: drawn on
    the title frame itself (frame 1300, as GBADS_LOGO_DEBUG renders it),
    1:1, the owner's approval of Dec 19 2026. Only its outline is used; the
    pixels are the title's.
    Then the black round the lettering, which came in ragged pieces, and
    the stone between the katakana are taken off."""
    m = np.asarray(Image.open(os.path.join(ROOT, "tools", "logo_stencils", "ysc_jpn.png")).convert("L")) > 127
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    luma = (r * 3 + g * 6 + b) / 10
    ys, xs = np.mgrid[0:H, 0:W]
    dark = (luma < 105) & (r < g + 45)
    m = _peel(m, dark & (ys >= 10), 4) & ~(dark & (ys >= 78) & (xs < 212)) & ~((xs >= 211) & (ys >= 93))
    m = _parts(m | ((xs - 216) ** 2 + (ys - 100) ** 2 <= 3.7 ** 2), 6)  # (the (R), a disc)
    return m & (_near(m) > 1)


def rsd_jpn(a):
    """Yu-Gi-Oh! Duel Monsters 8: Hametsu no Daijashin (Japan: RSDJ): the
    lettering alone, as RSD-4 asks of the USA and Europe titles: YU-GI-OH!,
    遊戯王 with its white outline, デュエルモンスターズ with its navy outline,
    破滅の大邪神 (fire-coloured, white-rimmed), Reshef of Destruction, the
    blue 8 and the (R); no globe, flames or ring behind them, and the globe
    seen between the strokes left out. Painted on the picture in its
    colours (the globe's whites are the katakana's), so the outline is a
    stencil, tools/logo_stencils/rsd_jpn.png: drawn on the title frame
    itself (frame 1300, as GBADS_LOGO_DEBUG renders it), 1:1, the owner's
    approval of Dec 19 2026. Only its outline is used; the pixels are the
    title's.
    Then the black round the two lines of kanji, which came in ragged
    pieces, and the last of the globe are taken off."""
    m = np.asarray(Image.open(os.path.join(ROOT, "tools", "logo_stencils", "rsd_jpn.png")).convert("L")) > 127
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    luma = (r * 3 + g * 6 + b) / 10
    ys, xs = np.mgrid[0:H, 0:W]
    m[50:56, 101:120] = True  # (the mo's top stroke, whole)
    globe = (r > b + 4) & (luma < 215) & (ys >= 58) & (ys <= 66)
    for x0, x1 in ((74, 83), (121, 131), (138, 149)):  # (seen inside three of the katakana)
        m &= ~(globe & (xs >= x0) & (xs <= x1))
    m &= ~((xs >= 92) & (xs <= 111) & (ys >= 72) & (ys <= 79) & ((luma < 150) | (r < g + 75)))
    m &= ~((ys >= 111) & (xs < 64)) & ~((xs < 49) & (ys >= 72) & (ys <= 78))
    kanji = (ys >= 11) & (ys < 48) & (xs < 180) & (luma < 120) & ~((r > 150) & (g < 60))
    fire = (ys >= 72) & (xs < 165) & (luma < 78) & (r < 130)
    m = _parts(_peel(m, kanji | fire, 4), 8)
    return m & (_near(m) > 1)


def rsd(a):
    """Yu-Gi-Oh! Reshef of Destruction (USA and Europe: RSD, the USA frame;
    Europe's lettering is in the same place): the lettering alone, the
    owner's wishes of Dec 19 (RSD-4). YU-GI-OH! is what its yellow outline
    shuts in (the red kanji behind it left out). RESHEF OF DESTRUCTION is
    found near what its white outline (and DESTRUCTION's yellow) shuts in,
    the outline made a pixel thicker to close its gaps, but by the title
    picture's palette indices (it's one 256-colour layer, BG3: RSDI, from
    tools/bg8_index.py ROM 1300 3): the letters, their outline and their
    flames use indices 160 and up, the picture behind them and seen through
    the letters' own gaps (inside R, O, D...) lower ones. Pieces with no
    white outline (the kanji's underside) are dropped, and specks of 3
    pixels or fewer inside a letter are kept as the letter's.
    The scraps left by the letters are then taken off: what isn't the
    lettering's colour in Europe's title (RSDP, its frame: the outline is
    pure white there), pieces of the kanji and the eye above and between
    the letters, and the kanji's red inside YU-GI-OH!'s."""
    if "RSDI" not in FRAMES:
        sys.exit("RSD needs RSDI=<the title's BG3 indices, tools/bg8_index.py ROM 1300 3 OUT.png> too")
    idx = FRAMES["RSDI"][..., 0]
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    yellow = (r > 180) & (g > 140) & (b < 150) & (r - b > 70)
    white = (r > 200) & (g > 200) & (b > 180)
    ygo = _keep_big(_walled(yellow, (56, 8, 188, 48)), 30)
    walled = _keep_big(_walled(white | yellow, (0, 44, 240, 120), grow=1), 30)
    lit = np.minimum(np.minimum(r, g), b) > 180
    thick = ndimage.binary_dilation(ndimage.binary_erosion(lit, iterations=1), iterations=2)
    thick[:44] = False
    walled = _keep_big(walled & ~thick, 30)
    words = (idx >= 160) & ndimage.binary_dilation(walled, iterations=3)
    words[:44] = False
    holes = ndimage.binary_fill_holes(words) & ~words
    lab, n = ndimage.label(holes)
    if n:
        sizes = ndimage.sum(holes, lab, range(1, n + 1))
        words |= np.isin(lab, [i + 1 for i, sz in enumerate(sizes) if sz <= 3])
    words = _keep_big(words, 12)
    lab, n = ndimage.label(words)
    words = np.isin(lab, [i for i in range(1, n + 1) if (white & (lab == i)).sum() >= 5])
    m = ygo | words
    if "RSDP" not in FRAMES:
        sys.exit("RSD needs RSDP=<Europe's title, AY8P.fg.png> too")
    e = FRAMES["RSDP"]
    rim = e.min(axis=2) >= 0xF4
    ys, xs = np.mgrid[0:H, 0:W]
    m &= ~((ys >= 48) & ((e[..., 0] < 0xB0) | (e[..., 2] > e[..., 0] + 8)))
    # (x0, y0, x1, y1, whether the white outline there stays)
    for x0, y0, x1, y1, keep in ((30, 54, 42, 57, True), (33, 64, 37, 72, True), (44, 50, 55, 57, False), (56, 50, 59, 57, True),
                                 (134, 53, 142, 56, False), (151, 57, 158, 57, True), (162, 52, 167, 55, False),
                                 (183, 51, 194, 56, True), (200, 57, 204, 57, False), (200, 80, 204, 90, True),
                                 (200, 91, 206, 93, True), (213, 62, 217, 87, True), (110, 64, 117, 69, True)):
        box = (xs >= x0) & (xs <= x1) & (ys >= y0) & (ys <= y1)
        m &= ~(box & ~rim if keep else box)
    m &= ~((ys < 48) & (r > 150) & (g < 150) & (b < 100) & (r - g > 70))
    m = _parts(m, 12)
    return m & (_near(m) > 1)


def ktt(a, lines=None):
    """Kirby Tilt 'n' Tumble's title (layer 0; the Game Boy's picture at 40,8): the name on its cloud with
    Kirby, and the ™ beside it (KTT-1). The sky is the light blue reached from the picture's edges through
    light blue; the same light blue inside the cloud (its shading, the dither at its bottom) is the cloud's
    and kept. Taken: the cloud (the largest piece above the menu, rows < 97), the ™ (a small piece at its
    bottom right) and, in the USA, Kirby's motion lines just outside the cloud (`lines`: a box); left out:
    the sky, the sparkles (Japan), the menu, the lower cloud band and the copyright."""
    box = np.zeros((H, W), bool)
    box[8:152, 40:200] = True
    sky = a[12, 44]
    lab, _ = ndimage.label((a == sky).all(2) & box)
    edge = set(np.unique(np.r_[lab[8, 40:200], lab[151, 40:200], lab[8:152, 40], lab[8:152, 199]])) - {0}
    keep = box & ~np.isin(lab, list(edge))
    keep[97:, :] = False
    lab2, n2 = ndimage.label(keep, np.ones((3, 3), bool))
    out = lab2 == 1 + int(np.argmax(ndimage.sum(keep, lab2, range(1, n2 + 1))))
    for i in range(1, n2 + 1):
        ys, xs = np.nonzero(lab2 == i)
        tm = xs.min() >= 184 and ys.min() >= 78 and ys.max() <= 94 and len(xs) < 40
        inl = lines and xs.min() >= lines[0] and xs.max() <= lines[1] and ys.min() >= lines[2] and ys.max() <= lines[3]
        if tm or inl:
            out |= lab2 == i
    return out


def tcg(a, last):
    """Pokemon Trading Card Game's title and its sequel's (layer 0; the Game Boy's picture at 40,8): everything down to
    row `last` but the background, the corner's colour reached from the picture's edges through itself (TCG-7, TCG2-7).
    The same colour shut in by the logo (the Poke Ball's white, the letters' insides) is the logo's."""
    box = np.zeros((H, W), bool)
    box[8:152, 40:200] = True
    lab, _ = ndimage.label((a == a[9, 41]).all(2) & box)
    edge = set(np.unique(np.r_[lab[8, 40:200], lab[151, 40:200], lab[8:152, 40], lab[8:152, 199]])) - {0}
    keep = box & ~np.isin(lab, list(edge))
    keep[last + 1:, :] = False
    return keep


def ktt_usa(a):
    return ktt(a, (186, 200, 48, 64))


def tj(a):
    """Tom and Jerry in Infurnal Escape (USA, Europe): the first title card, one picture (BG0) of Tom,
    Jerry and TOM and JERRY over orange rings (TJ-1). Kept: Tom, Jerry and the lettering with its grey
    and near-black outline; left out: the rings and the brown shadows on them (the owner's note, Dec 21: the characters in, only the
    background out). The rings are circles about the screen's middle (120, 80), one colour at each
    distance: that colour is the median of the ring-coloured pixels (orange to brown: green under half of
    red, blue under a quarter) at that distance, filled in from its neighbours where Tom covers it; a
    pixel 30 or more off it is the picture's, its holes filled and specks under 40 pixels dropped. Where
    Tom and Jerry darken the rings (a shadow: the ring's colour scaled by one factor) at the picture's
    edge, above the lettering, it is peeled off. That finds Tom; the last brown at his edge is peeled off down to his black
    outline. Jerry is as brown as the rings: a shape round him, and the lettering its yellow with the grey and near-black
    beside it."""
    H_, W_ = a.shape[:2]
    a = a.astype(float)
    yy, xx = np.mgrid[0:H_, 0:W_]
    r = np.hypot(xx - 120, yy - 80).astype(int)
    R, G, B = a[..., 0], a[..., 1], a[..., 2]
    ringlike = (G < 0.5 * R) & (B < 0.25 * R + 8) & (R > 60)
    med = np.full((r.max() + 1, 3), np.nan)
    for rr in range(r.max() + 1):
        sel = (r == rr) & ringlike
        if sel.sum() >= 3:
            med[rr] = np.median(a[sel], axis=0)
    for k in range(3):
        v = med[:, k]
        ok = ~np.isnan(v)
        med[:, k] = np.interp(np.arange(len(v)), np.nonzero(ok)[0], v[ok])
    m = med[r]
    fg = np.abs(a - m).sum(2) >= 30
    fg = ndimage.binary_fill_holes(ndimage.binary_opening(fg, np.ones((2, 2), bool)))

    def specks(f):
        lab, n = ndimage.label(f)
        sizes = ndimage.sum(f, lab, range(1, n + 1))
        return np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s >= 40])

    fg = specks(fg)
    ratio = a / np.maximum(m, 1)
    k = ratio[..., 0]
    shadow = (k > 0.3) & (k < 0.88) & (np.abs(ratio[..., 1] - k) < 0.18) & (np.abs(B - m[..., 2] * k) < 20)
    above = np.zeros_like(fg)
    above[:104, :] = True
    for _ in range(4):
        edge = fg & ~ndimage.binary_erosion(fg, np.ones((3, 3), bool))
        fg &= ~(edge & shadow & above)
    tom = specks(ndimage.binary_opening(fg, np.ones((2, 2), bool)))
    a = a.astype(int)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    luma, sat = (r * 3 + g * 6 + b) / 10, a.max(axis=2) - a.min(axis=2)
    ys, xs = np.mgrid[0:H_, 0:W_]
    tom &= (ys < 108) & (xs <= 149)
    tom = _peel(tom, (r > b + 26) & (r > g * 1.45) & ~((r > 170) & (g > 95) & (b > 85)), 30)
    tom = _parts(tom & ~((ys >= 101) & (luma > 150) & (b < 110)), 60)
    jerry = _poly([(180, 67), (181, 64), (184, 63), (187, 63), (187, 70), (190, 70), (199, 70), (200, 72), (200, 78), (197, 83),
                   (193, 86), (188, 87), (181, 88), (181, 97), (185, 95), (188, 95), (188, 96), (184, 98), (181, 101), (184, 102),
                   (184, 107), (182, 110), (178, 111), (172, 110), (160, 111), (151, 111), (151, 104), (153, 102), (155, 102),
                   (156, 104), (160, 102), (160, 96), (156, 97), (151, 93), (153, 90), (156, 89), (159, 91), (161, 88), (165, 86),
                   (169, 85), (167, 81), (165, 79), (165, 76), (167, 75), (170, 76), (170, 72), (172, 70), (174, 68)])
    jerry &= ~((luma > 150) & (b < 80))
    jerry = _parts(_peel(jerry, ((r > g * 2.4) & (r > 50)) | ((r > 150) & (b < 50)), 6), 60)
    room = (ys >= 105) & (ys <= 145) & (xs >= 22) & (xs <= 214) & ~jerry & ~tom & ~((xs < 122) & (ys < 107) & (xs > 100))
    gold = _parts((r > 150) & (g > 110) & (b < 130) & (r > b + 60) & room, 20)
    near = ndimage.distance_transform_edt(~gold) <= 2.3
    small = (xs >= 97) & (xs <= 120) & (ys >= 111) & (ys <= 132) & (xs + ys <= 250)  # ("and")
    words = gold | ((g > r * 0.68) & (luma > 84) & (luma < 205) & room & (near | small))
    words |= (xs >= 203) & (xs <= 210) & (ys >= 138) & (ys <= 142) & (sat < 62) & (luma > 84)  # (the TM)
    # their dark outline: the near-black beside them, not the brown it fades to
    big = _parts(words, 12)
    words |= (luma < 36) & (r < 0x48) & room & (ndimage.distance_transform_edt(~big) <= 4.3)
    lab, n = ndimage.label(~words)
    for i in range(1, n + 1):
        if (lab == i).sum() <= 5:
            words |= lab == i
    words = _parts(words, 4)
    old = tom | jerry | (words & (_near(words) > 1))
    # one even near-black outline round all three, drawn (the owner's word, Dec 26: the title's own is broken
    # and fades to brown): the colours alone, smoothed, and 2 pixels of black round them
    def smooth(k, rounds):
        for _ in range(rounds):
            c = _near(k)
            k = (k & (c >= 4)) | (~k & (c >= 6))
        return k

    fill, box = ndimage.binary_fill_holes, np.ones((3, 3), bool)
    inside = ndimage.binary_erosion(tom, box)
    ear = tom & (xs >= 96) & (xs <= 130) & (ys <= 34) & (inside | (luma >= 40))
    brow = inside & (xs >= 128) & (xs <= 147) & (ys >= 36) & (ys <= 50)
    kt = _parts(smooth(fill(_parts(tom & (luma >= 62), 6) | ear | brow), 2), 40)
    mouse = old & (xs >= 150) & (ys <= 112) & ~((luma > 150) & (b < 80))
    kj = smooth(fill(_parts(mouse & (luma >= 46) & (ys <= 111), 4)), 1)
    kj |= mouse & (luma >= 36) & (xs >= 172) & (ys <= 71)
    kj |= _poly([(153, 91), (155, 90), (159, 92), (163, 89), (165, 89), (163, 95), (160, 94), (158, 95), (154, 94)])  # (his hand)
    behind = (xs >= 174) & (xs <= 180) & (ys >= 96) & (ys <= 101) & (r > g * 2.6) & (r > 50)  # (the title behind his tail)
    kj = _parts(kj, 8) & ~behind
    gold &= ~kj & ~kt
    yellow = gold & (b < r * 0.55) & (g > r * 0.68)
    small &= old & (luma > 84) & (g > r * 0.68)
    kw = _parts(smooth(gold | (ndimage.binary_closing(gold, box) & (luma > 84)) | small, 1), 12)
    for _ in range(3):  # the title's grey and pink fringe round the letters
        kw &= ~((_near(kw) < 8) & ~yellow & ~small)
    kw &= ~((r > g * 1.22) & ~gold)
    from PIL import ImageDraw
    img = Image.new("L", (W_, H_), 0)
    ImageDraw.Draw(img).line([(177, 100), (181, 98), (184, 96), (188, 95)], fill=255)
    tail = np.asarray(img) > 0
    tm = old & (xs >= 203) & (xs <= 210) & (ys >= 138) & (ys <= 142) & (luma > 84)
    k = kt | kj | kw
    keep = (ndimage.distance_transform_edt(~k) <= 2) | tail | tm
    lab, n = ndimage.label(~keep)
    for i in range(1, n + 1):
        if (lab == i).sum() <= 10:
            keep |= lab == i
    keep &= ~behind
    patch = np.full((H_, W_), -1, np.int64)
    patch[keep & ~k & ~tm & (a.max(axis=2) > 0)] = 0
    patch[keep & k & (xs >= 150) & (ys <= 111) & (r > g * 2.6) & (r > 50) & (luma < 60)] = 0
    return keep, patch


def sss(a):
    """Sigma Star Saga (USA, Europe): the title is one picture (BG0), the lettering over a nebula with a black shadow
    (SSS-1). Kept: the letters' steel blue and their white edges, the star's yellow and white with the black lines
    between its points, and the bar with SAGA in it; the shadow and the nebula (as red as it is blue) are left out."""
    r, g, b = (a[..., i].astype(int) for i in range(3))
    yy, xx = np.mgrid[0:H, 0:W]
    ink = ((b - r >= 14) & (b >= 135) & (g >= 100)) | (a.min(axis=2) >= 165) | ((r >= 170) & (g >= 135) & (r - b >= 45))
    ink &= (xx >= 9) & (xx <= 229) & (yy >= 10) & (yy <= 58)
    ink &= ~((xx >= 178) & (xx <= 188) & (yy >= 23) & (yy <= 31) & (r - b < 45) & (xx < 187))  # a star of the sky's
    lab, n = ndimage.label(ink, np.ones((3, 3), int))
    sizes = ndimage.sum(ink, lab, range(1, n + 1))
    ink = np.isin(lab, [i + 1 for i, v in enumerate(sizes) if v >= 30])
    star = ndimage.binary_closing(ink, np.ones((3, 3), int), 2) & (xx >= 176) & (xx <= 209) & (yy <= 58)
    return ink | star | ((xx >= 10) & (xx <= 228) & (yy >= 52) & (yy <= 58))


def aca(a, plain):
    """Ace Combat Advance (USA, Europe): the title is one painting (display mode 4), its white lettering in front of the
    planes and the clouds (ACA-1): ACE COMBAT, the line under it and ADVANCE, not its TM nor the lines below. First the
    pieces near white and lighter than the same painting without them (the title once PRESS START is up; under PRESS
    START's own letters what's near white alone); then the greys they are smoothed with, and the thin bars painted in grey
    alone (the middle of both Es); then the border round it all, a pixel wide, drawn black: the title's own
    is a dark grey that can't be told from the idle screen's, and over a cloud half cloud."""
    mn, was = a.min(axis=2).astype(int), plain.min(axis=2).astype(int)
    yy, xx = np.mgrid[0:H, 0:W]
    area = (xx >= 12) & (xx <= 227) & (yy >= 100) & (yy <= 135) & ~((yy >= 129) & (xx >= 190))
    ink = (mn >= 142) & ((mn - was >= 22) | (was >= 225) | (mn >= 225))
    ink |= ((mn >= 188) & (xx <= 36)) | ((mn >= 165) & (xx >= 49) & (xx <= 63) & (yy >= 124))  # two As before a pale cloud
    lab, n = ndimage.label(ink & area, np.ones((3, 3), int))
    white = ndimage.sum(mn >= 235, lab, range(1, n + 1))
    m = np.isin(lab, [i + 1 for i, v in enumerate(white) if v >= 5])
    around = np.ones((3, 3), bool)
    side = ndimage.generate_binary_structure(2, 1)
    m |= ndimage.binary_dilation(m, side) & (mn >= 96) & area
    # the middle bars of both Es, with the serif at their end
    bars = ((yy >= 104) & (yy <= 113) & (xx >= 66) & (xx <= 73)) | ((yy >= 125) & (yy <= 131) & (xx >= 180) & (xx <= 186))
    bars |= (yy >= 100) & (yy <= 101) & (xx >= 46) & (xx <= 51) & (mn >= 148)  # and the top of ACE's C, under PRESS START's P
    for _ in range(8):
        m |= ndimage.binary_dilation(m, side) & (mn >= 112) & bars
    ring = ndimage.binary_dilation(m, around) & ~m
    patch = np.full((H, W), -1, int)
    patch[ring] = 0
    return m | ring, patch


def uy(a):
    """Urban Yeti! (USA, Europe): the title is one painting (display mode 4), its URBAN YETI! in front of the moon
    (UY-1). The lettering is its flat red and its yellow to brown, and round it, 4 pixels wide, the lines painted
    with it: black, white, black. The gaps in and between the letters stay as painted."""
    r, g, b = (a[..., i].astype(int) for i in range(3))
    yy, xx = np.mgrid[0:H, 0:W]
    ink = ((r > 200) & (g < 90) & (b < 60)) | ((r > 140) & (g > 95) & (b < 60))
    ink &= (xx >= 111) & (xx <= 219) & (yy >= 15) & (yy <= 73)
    lab, n = ndimage.label(ink, np.ones((3, 3), int))
    sizes = ndimage.sum(ink, lab, range(1, n + 1))
    ink = np.isin(lab, [i + 1 for i, v in enumerate(sizes) if v >= 60])
    ball = np.hypot(*np.mgrid[-4:5, -4:5]) <= 3.7
    return ndimage.binary_fill_holes(ndimage.binary_dilation(ink, ball))


def mad(a, back=None, band=None):
    """Madden NFL 2005: the main menu's disc (MAD-1). The menu is blue, the disc and its lettering aren't: kept are the
    disc's middle, the ring round it and MADDEN's own box, each where it isn't blue. The menu's thin lines cross the
    first M: its black pixels there are drawn black.

    Round it, its shadow and its smooth edge, see-through. `back` is the menu's picture without the disc (MADB, from
    the ROM), so what darkens it can be measured: the disc's own shape 4 and a half pixels right and 4 down, blurred
    by 1.5, half black, within 3 parts in 100 of the menu everywhere nothing else is drawn. An edge pixel is the
    colour of the disc beside it over that shadow, by as much as fits the menu; where the menu's lines cross it, by how
    much of the disc is round it.

    `band` is for the 2027 Edition's menu (MAD-9), whose disc has a red band across its lower edge: the menu's picture
    with the disc, before the menu's lines and see-through bars go over it (MAD27B, from the ROM). The band is whole and
    in that picture's colours, its light edge, a fraction of a pixel wide, by as much as fits the menu, and its own
    shadow, a pixel and a half right and down, over the disc's."""
    yy, xx = np.mgrid[0:H, 0:W]
    top, low = a.max(axis=2), a.min(axis=2)
    blue = a[..., 2] - a[..., 0] > 16
    r = np.hypot(xx - 180, yy - 72)
    word = (yy >= 64) & (yy <= 83) & (xx >= 134 - (yy - 64) * 0.35) & (xx <= 227) & (top - low < 40) & ~blue
    m = _keep_big(ndimage.binary_fill_holes((r < 38) | ((r < 46) & ~blue) | word), 500)
    ribbon, edge = np.zeros((H, W), bool), np.zeros((H, W), bool)
    disc = m
    if band is not None:
        m = m & (yy < 98) # (the band covers the rest of the disc)
        a = np.where(((yy >= 96) & (xx >= 138))[..., None], band, a)
        red = (a[..., 0] - a[..., 1] > 60) & (a[..., 0] - a[..., 2] > 50) & (yy >= 97) & (yy <= 113) & (xx >= 139) & (xx <= 221)
        ribbon = _keep_big(ndimage.binary_fill_holes(red), 200)
        edge = ndimage.binary_dilation(ribbon, np.ones((3, 3), bool)) & ~ribbon & ~m
    dark = (top < 100) & (top > 0) & (top - low < 30)
    patch = np.full((H, W), -1, np.int64)
    for y in range(65, 82):
        for x in range(128, 152):
            above = top[y - 1, x] == 0 or patch[y - 1, x] == 0
            if dark[y, x] and (above or top[y + 1, x] == 0) and top[y, x - 1] < 100 and top[y, x + 1] < 100:
                patch[y, x] = 0
    if back is None:
        return m, patch
    solid = disc.astype(float)
    shade = 0.508 * ndimage.shift(ndimage.gaussian_filter(solid, 1.48), (3.91, 4.53), order=1)
    near = ndimage.gaussian_filter(solid, 0.7)
    if band is not None:
        for y, x in np.argwhere(ribbon):
            patch[y, x] = int(a[y, x, 0]) << 16 | int(a[y, x, 1]) << 8 | int(a[y, x, 2])
        whole = ndimage.binary_dilation(ribbon).astype(float)
        under = 0.5 * ndimage.shift(ndimage.gaussian_filter(whole, 1), (1.5, 1.5), order=1)
        shade = 1 - (1 - shade) * (1 - under)
        m = m | ribbon
    art = np.where((patch == 0)[..., None], 0, a).astype(float)
    # (the ring's own last pixels are part menu too; MADDEN's box has a grey line there, left as it is)
    rim = m & ~ndimage.binary_erosion(m) & ((yy < 62) | (yy > 86)) & ~ribbon
    deep = m & ~rim
    ink = np.stack([ndimage.uniform_filter(art[..., k] * (deep & ~ribbon), 5) for k in range(3)], 2)
    ink /= np.maximum(ndimage.uniform_filter((deep & ~ribbon).astype(float), 5), 1e-6)[..., None]
    ink[edge] = (235, 235, 240)
    for y, x in np.argwhere(rim | edge | (~m & ((shade > 0.02) | (near > 0.05)))):
        s, cover = min(max(shade[y, x], 0), 1), 0.0
        if m[max(0, y - 1):y + 2, max(0, x - 1):x + 2].any():
            under = back[y, x] * (1 - s)
            d = ink[y, x] - under
            cover = float(np.clip((d * (a[y, x] - under)).sum() / max((d * d).sum(), 1), 0, 1))
            if not edge[y, x] and np.abs(under + d * cover - a[y, x]).max() > 24:
                # (0.5 on a straight edge: a speck out on its own nearly goes, a pixel in a dent is filled)
                cover = float(np.clip((near[y, x] - 0.2) / 0.55, 0, 1))
        alpha = cover + (1 - cover) * s
        if alpha < 0.02:
            continue
        r, g, b = (int(round(v)) for v in np.clip(ink[y, x] * cover / alpha, 0, 255))
        patch[y, x] = int(255 - round(alpha * 255)) << 24 | r << 16 | g << 8 | b
    # the shadow is on two sides only: a pixel as good as clear as far out on the others, so the disc stays in the middle
    ys, xs = np.nonzero(m)
    ey, ex = np.nonzero(patch >= 0)
    patch[ys.min() + ys.max() - ey.max(), xs.min() + xs.max() - ex.max()] = 254 << 24
    return m | (patch >= 0), patch


def sims(a):
    """The Sims Bustin' Out (USA, Europe) and The Sims (Japan): the lettering is painted
    into BG2 with the title's dark red, purple and blue glow behind it (TSB-1). The glow is
    the colours whose green is the lowest channel (dark reds, purples, violet blues), the
    near-black, and below the lettering's middle the blue under BUSTIN' OUT, whose green is
    under 0.53 of its blue (the lettering's own blues have 0.57 or more); the rest, reached
    from the frame's edges through none of those, is the logo, within its box (x 56 to 184,
    above row 124: PRESS START and the bottom corners' glow left out)."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    yy = np.arange(H)[:, None] * np.ones((1, W), int)
    xx = np.ones((H, 1), int) * np.arange(W)[None, :]
    bgc = (a.max(axis=2) <= 60) | ((a.max(axis=2) <= 215) & (b >= g - 8) & (g <= r + 8)) \
        | ((yy >= 96) & (r <= 24) & (g * 100 < b * 53)) | (yy >= 124)
    lab, _ = ndimage.label(bgc)
    edge = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    logo = ~np.isin(lab, list(edge))
    lab2, n = ndimage.label(logo)
    sizes = ndimage.sum(logo, lab2, range(1, n + 1))
    keep = np.isin(lab2, [i + 1 for i, s in enumerate(sizes) if s >= 6])
    keep = ndimage.binary_fill_holes(keep)
    nb = ndimage.convolve(keep.astype(int), np.ones((3, 3), int), mode="constant") - keep
    keep &= (nb >= 2) & (xx >= 56) & (xx <= 184)
    # the glow's dark blues and near-blacks shut in between the letters or left under them go too (not the dark red
    # shadow of BUSTIN' OUT); and in, by their own boxes, the USA's whole TM and the dot of Japan's name
    keep &= ~((a.max(axis=2) < 80) & (r <= b + 8))
    keep = comps(keep, 6)
    if (r[90:112] > b[90:112] + 90).sum() > 200:
        keep = comps(keep & ~((yy >= 84) & (b > r + 8)), 6) | (keep & (yy < 84))
        return keep | ((b > 100) & (yy >= 36) & (yy <= 43) & (xx >= 162) & (xx <= 174))
    return (keep & (yy < 90)) | ((g > 70) & (yy >= 79) & (yy <= 83) & (xx >= 112) & (xx <= 117))

def rcr_jpn(a):
    """Downtown Nekketsu Monogatari EX (Japan's River City Ransom EX): the lettering with its black
    outline, cut out of the title card's red panel (rows 16 to 127, one flat FF4242; EX's own red is
    another): every pixel of the panel that isn't its red, so the red inside the letters goes too
    (RCR-1)."""
    keep = np.abs(a - np.array((0xFF, 0x42, 0x42))).sum(axis=2) >= 24
    keep[:16] = keep[128:] = False
    return keep


# The owner's touches to Pokemon Pinball (GBC)'s logo (Dec 21, marked on a device screenshot), in the
# title frame's pixels, all of them white there: made black (the ball's left tip and the pocket beside it)
PPG_BLACK = (
        (92, 112), (89, 113), (90, 113), (92, 113), (93, 113), (92, 114), (92, 115))
# The owner's smoothing of the ball's left edge (Dec 21, painted on a screenshot), made black: white
# pixels at the tip, and see-through ones that fill the notch and the step in the outline below it
PPG_BLACK_MORE = ((93, 115), (94, 116),)
PPG_OUTLINE = (
        (87, 114), (88, 114), (89, 114), (90, 114), (91, 114), (89, 115), (90, 115), (91, 115), (90, 116), (91, 116), (91, 117),
        (109, 126), (110, 126), (111, 126), (112, 126), (109, 127), (110, 127), (111, 127), (112, 127), (113, 127))
# and made see-through (the white line between Pikachu's back and PINBALL's L, specks in the motion lines)
PPG_CLEAR = (
        (177, 54), (178, 54), (179, 54), (180, 54), (163, 55), (164, 55), (165, 55), (166, 55), (167, 55),
        (177, 55), (181, 55), (182, 55), (183, 55), (164, 56), (165, 56), (166, 56), (167, 56), (168, 56),
        (169, 56), (170, 56), (171, 56), (172, 56), (177, 56), (165, 57), (166, 57), (167, 57), (168, 57),
        (169, 57), (170, 57), (171, 57), (172, 57), (173, 57), (174, 57), (175, 57), (176, 57), (165, 58),
        (166, 58), (167, 58), (168, 58), (174, 58), (175, 58), (176, 58), (166, 59), (175, 59), (176, 59),
        (176, 60), (166, 107), (167, 108), (167, 109), (147, 126), (148, 127), (149, 127), (134, 130),
        (135, 130))


def ppg(a):
    """Pokemon Pinball (GBC)'s title (layer 0; the Game Boy's picture at 40,8, 160x144): Pikachu, the
    name, the tagline, the Poke Ball and its black motion lines down to the bottom (PPG-6). Kept: all
    inside the art's outline, its own whites too (the eye's highlight, the ball's white). Left out:
    the white background (reached from the picture's edges through white) and the menu's letters
    (Game Start, Poke Dex, Option: white strokes outlined in black, in the same tilemap as the art).
    Under "Start" the game has no ball, so its pixels there are drawn (the owner's exception, PPG-6):
    each takes the colour of the nearest pixel that isn't a letter, then the ball's band (white,
    grey-blue, black) follows two circles fitted to the seams the game does show. Then the owner's
    touches: PPG_BLACK made black, PPG_CLEAR see-through, PPG_BLACK_MORE and PPG_OUTLINE black
    (the ball's left edge smoothed)."""
    a = a.copy()
    a[102:124, 44:60] = 255   # the menu's cursor, a sprite the frame may have
    box = np.zeros((H, W), bool)
    box[8:152, 40:200] = True
    white = (a == 255).all(2) & box
    dark = (a < 60).all(2)

    def outside(w):
        lab, _ = ndimage.label(w)
        edge = set(np.unique(np.r_[lab[8, 40:200], lab[151, 40:200], lab[8:152, 40], lab[8:152, 199]])) - {0}
        return np.isin(lab, list(edge))

    # the letters: white with dark on both sides within 2 px (strokes 1-2 px wide), and the dark touching them
    menu = np.zeros((H, W), bool)
    menu[110:148, 61:130] = True
    g = np.zeros((H, W), bool)
    for y in range(110, 148):
        for x in range(61, 130):
            if white[y, x]:
                g[y, x] = (dark[y, x - 2:x].any() and dark[y, x + 1:x + 3].any()) or \
                          (dark[y - 2:y, x].any() and dark[y + 1:y + 3, x].any())
    t = (g | (ndimage.binary_dilation(g, np.ones((3, 3), bool)) & dark)) & menu
    _, (iy, ix) = ndimage.distance_transform_edt(t, return_indices=True)
    b = a[iy, ix].copy()
    keep = box & ~outside((b == 255).all(2) & box)
    lab, n = ndimage.label(keep)
    keep &= ~(menu & (lab != 1 + int(np.argmax(ndimage.sum(keep, lab, range(1, n + 1))))))

    # the seams the game shows: white | grey-blue (the band's inner edge), grey-blue | black (its outer)
    wh, bl = np.array([255, 255, 255]), np.array([106, 106, 255])
    isw, isb = (a == wh).all(2) & ~t, (a == bl).all(2) & ~t

    def seam(A, B, y0, x1):
        pts = []
        for y in range(y0, 150):
            for x in range(60, x1):
                if A[y, x]:
                    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)):
                        if B[y + dy, x + dx]:
                            pts.append((x + dx / 2, y + dy / 2))
                            break
        p = np.array(pts)
        s = np.linalg.lstsq(np.c_[2 * p[:, 0], 2 * p[:, 1], np.ones(len(p))], (p ** 2).sum(1), rcond=None)[0]
        return s[0], s[1], np.sqrt(s[2] + s[0] ** 2 + s[1] ** 2)

    inner = seam(isw, isb, 88, 200)
    outer = seam(isb, dark & ~t, 100, 160)
    for y in range(104, 128):
        for x in range(88, 132):
            # the band under "Start" from x 104 (crumbs of letters too); further left only the drawn ones,
            # the ball's own outline being there
            if not keep[y, x] or not (t[y, x] or (x >= 104 and 110 <= y <= 122)):
                continue
            if not any((b[y, x] == q).all() for q in (wh, bl, np.zeros(3, int))):
                continue
            if np.hypot(x + .5 - inner[0], y + .5 - inner[1]) < inner[2]:
                b[y, x] = wh
            elif np.hypot(x + .5 - outer[0], y + .5 - outer[1]) < outer[2]:
                b[y, x] = bl
            else:
                b[y, x] = 0
    for x, y in PPG_BLACK + PPG_CLEAR:
        assert keep[y, x] and (b[y, x] == wh).all(), (x, y)   # only white pixels change
    for x, y in PPG_OUTLINE:
        assert not keep[y, x], (x, y)   # only see-through pixels
    for x, y in PPG_BLACK_MORE:
        assert keep[y, x] and (b[y, x] == wh).all(), (x, y)
    for x, y in PPG_BLACK + PPG_BLACK_MORE + PPG_OUTLINE:
        b[y, x] = 0
        keep[y, x] = True
    for x, y in PPG_CLEAR:
        keep[y, x] = False
    patch = np.full((H, W), -1, int)
    drawn = keep & (b != a).any(2)
    patch[drawn] = (b[drawn, 0] << 16) | (b[drawn, 1] << 8) | b[drawn, 2]
    return keep, patch


def ppg_final(a):
    """The USA logo as ppg leaves it: what's kept, and its colours (white where nothing is)."""
    keep, patch = ppg(a)
    b = np.where((patch >= 0)[..., None], np.stack([patch >> 16 & 255, patch >> 8 & 255, patch & 255], -1), a)
    return keep, np.where(keep[..., None], b, 255)


def ppg_drawn(a, keep, b):
    patch = np.full((H, W), -1, int)
    drawn = keep & (b != a).any(2)
    patch[drawn] = (b[drawn, 0] << 16) | (b[drawn, 1] << 8) | b[drawn, 2]
    return keep, patch


def ppg_eur(a):
    """Europe's title is the USA's but for the menu's letters (POKeDEX): the same logo, to the pixel."""
    keep, b = ppg_final(FRAMES["PPG"])
    assert (a == FRAMES["PPG"]).all(2)[:104].all()
    return ppg_drawn(a, keep, b)


def ppg_jpn(a):
    """Japan's title: its own name over the same Pikachu and ball. Down to row 100 its own picture (no menu
    there), from 101 on, where only the menu's letters differ, the USA logo with the ball drawn under them."""
    cut = 101
    keep, b = ppg_final(FRAMES["PPG"])
    b[:cut] = a[:cut]
    white = (b == 255).all(2)
    white[:8], white[152:], white[:, :40], white[:, 200:] = False, False, False, False
    lab, _ = ndimage.label(white)
    edge = set(np.unique(np.r_[lab[8, 40:200], lab[8:cut, 40], lab[8:cut, 199]])) - {0}
    up = ~np.isin(lab, list(edge))
    up[:8], up[:, :40], up[:, 200:] = False, False, False
    # the background shut in between Pikachu's back and the name (as PPG_CLEAR's in the USA logo)
    up &= lab != lab[57, 165]
    keep[:cut] = up[:cut]
    return ppg_drawn(a, keep, b)


def adm(a):
    """Doom: the DOOM at the top of the main menu (frame 1066, after START), over a grey picture of bones. Kept: the
    coloured pixels (the lettering is blue, red and gold; the bones and the shadow under it are greys), closed over the
    dark specks inside the letters; in the D's and the O's middles the letters' own dark blue and brown (DOOM-1)."""
    a = a.astype(int)
    c = (a.max(2) - a.min(2) >= 24)
    c[60:], c[:, :50], c[:, 186:] = False, False, False
    m = ndimage.binary_closing(np.pad(c, 4), np.ones((3, 3), bool), iterations=2)[4:-4, 4:-4]
    m |= ndimage.binary_fill_holes(m)
    return _keep_big(m, 200)


def dpc(a):
    """Doom's PC conversion: the DOOM over its main menu (DOOM-7). The frame to give is made from several of its pause menu
    over different places: the pixels that are the same in all of them, the rest magenta. Kept: those, but the menu's lines."""
    m = (a != (255, 0, 255)).any(2)
    m[50:] = False
    return _keep_big(m, 200)


def aes(a):
    """Ecks vs. Sever: ECKS SEVER in near-black teal and maroon, and the torn red V behind it, over the grey-blue
    picture of a gun and a tower (EVS-1), with PRESS START off. Kept: the red pixels, and the dark ones of the rows and
    columns the words are in (the picture is never that dark there)."""
    a = a.astype(int)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    red = (r > 120) & (g < 70) & (b < 70)
    dark = a.max(2) < 82
    words = np.zeros((H, W), bool)
    words[48:88, 6:232] = True
    m = red | (dark & words)
    return _keep_big(m, 5)


def a7o(a):
    """007: NightFire: the 007 NIGHTFIRE of the bar on top of its menus (rows 0-21): 007 in pale gold, NIGHTFIRE in
    white, over the bar's red and gold (NF-1). Kept: the pale pixels in the lettering's box; the two TM signs are left
    out."""
    a = a.astype(int)
    lum = a.min(2)
    box = np.zeros((H, W), bool)
    box[1:23, 60:174] = True
    pale = (lum > 138) & box
    pale[:6, 105:124] = False   # the first TM
    pale[:, 60:97] |= (a[:, 60:97, 1] > 128) & (a[:, 60:97, 2] > 70) & box[:, 60:97]
    m = _keep_big(pale, 6)
    return m


def _polygon(points):
    """The pixels inside a hand-drawn outline."""
    im = Image.new("L", (W, H), 0)
    ImageDraw.Draw(im).polygon(points, fill=255, outline=255)
    return np.asarray(im) > 0


def _white_letters(a, light, box, least, edge=1, seed=None):
    """White lettering painted over a photo: its light pixels in the box (x0, y0, x1, y1), pieces of at least that many
    pixels, and `edge` pixels round them, the title's own shading."""
    ys, xs = np.mgrid[0:H, 0:W]
    m = (a.min(axis=2) >= light) & (xs >= box[0]) & (xs <= box[2]) & (ys >= box[1]) & (ys <= box[3])
    lab, n = ndimage.label(m, structure=np.ones((3, 3), bool))
    size = ndimage.sum(m, lab, range(1, n + 1))
    m = np.isin(lab, [i + 1 for i in range(n) if size[i] >= least])
    return ndimage.binary_dilation(m, iterations=edge) if edge else m


def nsu(a):
    """Need for Speed: Underground: the white lettering, NEED FOR SPEED over UNDERGROUND, with its own dark edge; not the
    streaks of light behind it, the TM or PRESS START."""
    m = _white_letters(a, 214, (7, 53, 232, 87), 12) | _white_letters(a, 128, (66, 53, 178, 60), 5)  # (FOR is thin, and dimmer)
    ys, xs = np.mgrid[0:H, 0:W]
    m &= ~((ys <= 61) & (xs >= 179))  # (the TM)
    return _polygon([(66, 53), (180, 53), (178, 58), (232, 58), (232, 78), (226, 87), (6, 87), (12, 66), (7, 62), (7, 57), (64, 57)]) & m


def nsu2(a):
    """Need for Speed: Underground 2: the steel 2 and the plate across it with the lettering, along its own edge, by hand:
    the street behind has the same blues. Not the TM."""
    return _polygon([(7, 22), (9, 21), (50, 21), (52, 19), (69, 19), (69, 14), (74, 6), (133, 6), (136, 8), (135, 12), (132, 23),
                     (160, 24), (166, 26), (168, 30), (166, 37), (162, 45), (158, 47), (82, 47), (84, 50), (121, 50), (117, 58),
                     (114, 62), (43, 62), (51, 47), (10, 47), (8, 44), (10, 38), (11, 30), (8, 26)])


def nsmw(a):
    """Need for Speed: Most Wanted: the white lettering, NEED FOR SPEED over MOST WANTED, with a pixel of the black it's
    sprayed on; not the rest of the black, whose edges run into the picture."""
    return _white_letters(a, 176, (8, 12, 232, 52), 10) | _white_letters(a, 112, (98, 13, 134, 23), 4)  # (FOR is thin, and dimmer)


def srr(a, eu):
    """The Simpsons: Road Rage: the title's road sign, and what Homer, his hairs, Bart, Krusty and the burger cover of it
    drawn in, with the five-language release's whole one as the stencil (the owner's idea, Dec 28, 2026; an exception,
    SRR-1): the same drawing, fitted on the title where both show. The covered part is drawn as the rest of the sign is:
    white letters with lilac highlights, a black line round them, their dark blue shadow, the blue behind and the dark blue
    rim. `eu` is that release's logo as GBA DS makes it, magenta where it has nothing. Returns the mask and the drawn
    pixels (0xRRGGBB, -1 elsewhere)."""
    sx, sy, tx, ty = 0.97172602, 0.95505133, 28.74378703, -0.33693797  # (the least difference over THE SIMPSONS and ROAD)
    e4, e8 = ndimage.generate_binary_structure(2, 1), np.ones((3, 3), bool)

    def on_title(m, n=6):  # how much of each of the title's pixels a mask of eu's covers
        ys, xs = np.mgrid[0:H, 0:W].astype(float)
        s = np.zeros((H, W))
        for dy in (np.arange(n) + .5) / n - .5:
            for dx in (np.arange(n) + .5) / n - .5:
                u, v = np.round((xs + dx - tx) / sx).astype(int), np.round((ys + dy - ty) / sy).astype(int)
                ok = (u >= 0) & (v >= 0) & (u < m.shape[1]) & (v < m.shape[0])
                s[ok] += m[v[ok], u[ok]]
        return s / n / n

    whole = _keep_big(~np.all(eu == np.array([255, 0, 255]), axis=2), 2000)  # (not its TM)
    letters = whole & (eu.min(axis=2) >= 120)
    letters[:38] = False
    accent = whole & (eu.max(axis=2) < 40)
    accent[:38] = False
    in_e = np.zeros_like(whole)
    in_e[60:, 105:] = True
    white = on_title(letters | (accent & in_e & ndimage.binary_dilation(letters, iterations=2)))
    sign, dark = on_title(whole), on_title(accent)
    ys, xs = np.mgrid[0:H, 0:W]
    hidden = (((xs >= 139) & (ys >= 67)) | ((xs >= 137) & (ys >= 78)) | ((xs >= 131) & (ys >= 91))  # Homer
              | ((xs >= 109) & (xs < 131) & (ys >= 86)) | ((xs >= 84) & (ys >= 98))  # Bart and Krusty
              | ((xs >= 130) & (xs <= 163) & (ys >= 60) & (ys <= 68))  # Homer's hairs
              | ((xs <= 42) & (ys >= 51) & (ys <= 73)))  # the burger
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    shown = (ndimage.binary_erosion(sign > .5, e8, iterations=2)
             | (ndimage.binary_dilation(sign > .5, e8, iterations=2) & (b > 70) & (g < 95) & (r < 95))
             | ((sign > .5) & ~((g > 95) & (r < 120) & (b > 120))))
    m = _keep_big(np.where(hidden, sign > .5, shown), 2000)
    m = ndimage.binary_opening(ndimage.binary_fill_holes(m), np.ones((2, 2)))
    sky = m & ~ndimage.binary_erosion(m, e8) & (g > 28) & (r < 110) & (b > 90) & ~hidden  # the rim's pixels with sky in them
    m &= ~(sky & (sign < .5))
    top = (xs >= 149) & (xs <= 162) & (ys >= 67) & (ys <= 73)  # the E's top arm, its highlight in it
    lit = (white > .5) | ((dark > .1) & top)
    lit |= top & (ys >= 69) & ndimage.binary_closing(lit, e8, iterations=2) & ndimage.binary_erosion(ndimage.binary_fill_holes(lit), e4)
    line = ndimage.binary_dilation(lit, e4) & ~lit
    shade = ndimage.binary_dilation(lit, e8, iterations=2) & ~lit & ~line
    rim = m & ~ndimage.binary_erosion(m, e8, iterations=2)
    inner = m & ~ndimage.binary_erosion(m, e8, iterations=3) & ~rim
    c = np.full((H, W), 0x004AEF)
    for where, colour in ((inner, 0x085AFF), (shade, 0x0000B5), (rim, 0x0000A5), (line, 0x000000), (lit, 0xFFFFFF),
                          (lit & (xs >= 139) & (dark > .12), 0xBDADEF), (lit & (xs >= 139) & (dark > .35), 0x5231C6)):
        c[where] = colour
    return m, np.where(m & hidden, c, np.where(m & sky, 0x0000A5, -1))


def dr3(a):
    """Driv3r: the yellow flash across the menu's corner with DRIV3R on it, cut to a band along the lettering (the game has no
    title screen)."""
    return _polygon([(0, 34), (103, 0), (143, 0), (139, 13), (0, 62)]) & _polygon([(0, 30), (118, -11), (118, 21), (0, 62)])


def tx3(a):
    """Taxi 3: TAXi in orange and the 3 in its white ring, with their black shadow; not the taxi or the violet behind."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ys, xs = np.mgrid[0:H, 0:W]
    orange = (r > 170) & (g > 90) & (b < 110) & (ys <= 42) & (xs >= 18) & (xs <= 158)
    white = (a.min(axis=2) >= 190) & (xs >= 121) & (xs <= 192) & (ys >= 16) & (ys <= 64)
    m = _keep_big(orange, 20) | _keep_big(white, 40)
    dark = (a.max(axis=2) < 70) & (ys <= 66) & (xs >= 18) & (xs <= 194)
    near = ndimage.binary_dilation(m, structure=np.ones((3, 3), bool), iterations=3)
    return _keep_big(ndimage.binary_dilation(m) | (dark & near), 30)


def shs(a):
    """Shining Soul (every release; the title's own layer, BG1): the teal lettering, painted over a golden sky, with a
    pixel of the light rim the title has round it: its dark greens can't be read on the idle screen's grey without it
    (SHS-1). The TM and the sky are left out; the lettering's blackest dots are see-through on the layer alone (magenta)."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    ys, xs = np.mgrid[0:H, 0:W]
    m = ((g - r >= 18) & (b - r >= 18)) | (a.max(axis=2) < 60) | ((r == 255) & (g == 0) & (b == 255))
    m &= (ys > 6) & (ys < 97) & (xs > 30) & (xs < 211) & ~((xs > 181) & (ys > 86))
    m = _parts(ndimage.binary_opening(m, np.ones((2, 2))) & m, 200)
    return ndimage.binary_dilation(m)


def shs2(a, up=0, kana=False):
    """Shining Soul II (the title's own layer, BG1): the blue lettering with its grey side, and the gold and white numeral
    II behind it, whose cap, pillars and base run into the glow behind them: those by their shapes. Japan's title is five
    rows higher (up), with a line of Japanese in white and black under it (kana). The TM is left out (SHS2-1)."""
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    luma = (r * 3 + g * 6 + b) / 10
    ys, xs = np.mgrid[0:H, 0:W]
    blue = (b - r > 45) & (ys < 118 - up) & ~((ys < 24 - up) & (xs < 40))
    m = _parts(ndimage.binary_opening(blue, np.ones((2, 2))) & blue, 150)
    for _ in range(5):  # the side and the line round it: darker than the glow
        m |= ndimage.binary_dilation(m, np.ones((3, 3))) & (luma < 172) & (ys < 118 - up) & ~((xs > 190) & (ys > 96 - up))
    shapes = Image.new("1", (W, H))
    for p in (((91, 10), (146, 10), (148, 12), (148, 18), (140, 20), (138, 60), (132, 96), (105, 96), (100, 60), (96, 20), (89, 18), (89, 12)),
              ((68, 90), (168, 90), (173, 94), (179, 111), (179, 117), (57, 117), (57, 111))):
        ImageDraw.Draw(shapes).polygon([(x, y - up) for x, y in p], fill=1)
    m |= np.asarray(shapes)
    if kana:
        box = (ys >= 109) & (ys <= 127) & (xs >= 50) & (xs <= 181)
        k = ndimage.binary_dilation((luma < 120) & box, np.ones((3, 3))) & box
        k = ndimage.binary_closing(np.pad(k, 8), np.ones((7, 9)))[8:-8, 8:-8]
        m |= _parts(ndimage.binary_fill_holes(k), 60)
    return _parts(m, 200)


MASKS = (("SHS", shs), ("SHS2", shs2), ("SHS2J", lambda a: shs2(a, 5, True)), ("TMNT", tmnt), ("LS2", lambda a: ls2(a, usa=True)), ("LS2P", ls2), ("LS2J", lambda a: ls2(a, japan=True)),
         ("NSU", nsu), ("NSU2", nsu2), ("NSMW", nsmw), ("SRR", lambda a: srr(a, FRAMES["SRRE"])), ("DR3", dr3), ("TX3", tx3),
         ("MMBN2J", bn2_jpn), ("SRC", sega_rally), ("SA2", sonic2), ("SA2J", sonic2),
         ("FF12", lambda a: ff12(a, FRAMES["FF12W"], FRAMES["FF12B"])),
         ("FF12J", lambda a: ff12(a, FRAMES["FF12JW"], FRAMES["FF12JB"], FRAMES["FF12JS"])), ("MMBN3J", bn3_jpn), ("MRA", mra), ("THPS2", thps2), ("SK8", sk8), ("THPS3", thps3), ("DBZ", dbz), ("DBZP", dbz),
         ("GS2E", gs2), ("GS2D", lambda a: gs2_dial(a, "GS2D")), ("GS2F", lambda a: gs2_dial(a, "GS2F")),
         ("GS2I", gs2_ita), ("GS2S", lambda a: gs2_dial(a, "GS2S")),
         ("GS2J", gs2_jpn), ("CNK", cnk), ("CNKJ", cnk_jpn),
         ("DBZ2", dbz2), ("DBZ2J", dbz2_jpn), ("BF", bf),
         ("VR3", vr3), ("VR3J", vr3), ("GT1", gt1), ("GT1J", gt1_jpn), ("GT3", gt3), ("GT3J", gt3_jpn),
         ("NFO", nfo), ("NFOP", nfo_eur), ("AMW", amw), ("ER", er),
         ("MVDK", mvdk), ("MVDKJ", mvdk_jpn), ("BGD", bgd), ("RS", rs), ("SAR", sar), ("CRV", crv),
         ("M12", m12), ("CBJ", cbj), ("CBJJ", cbj_jpn),
         ("MMBN4WE", mmbn4_usa), ("MMBN4BE", mmbn4_usa), ("MMBN4WP", mmbn4_eur), ("MMBN4BP", mmbn4_eur),
         ("MMBN4WJ", mmbn4_jpn), ("MMBN4BJ", mmbn4_jpn),
         ("MPTE", lambda a: mpt_us(a, FRAMES["MPTEH"])), ("MPTP", lambda a: mpt_eur(a, FRAMES["MPTPH"])),
         ("MPTJ", lambda a: mpt_jpn(a, FRAMES["MPTJH"])),
         ("MGAE", lambda a: mga_us(a, FRAMES["MGAEH"])), ("MGAJ", lambda a: mga_jpn(a, FRAMES["MGAJH"])),
         ("MMBN6GE", mmbn6), ("MMBN6FE", mmbn6), ("MMBN6GP", mmbn6), ("MMBN6FP", mmbn6),
         ("MMBN6GJ", mmbn6), ("MMBN6FJ", mmbn6),
         ("A2T", a2t), ("BP8", bp8), ("BOFD", bofd), ("AH6", ah6), ("APL", apl),
         ("SFA3E", sfa3), ("SFA3P", sfa3), ("SFA3J", sfa3), ("RGA", rga),
         ("AR6", ar6),
         ("SRTOG", srtog),
         ("DKE", dk), ("DKD", dk), ("DKJL", dk_jpn), ("DKJD", lambda a: dk_jpn(a, light=False)),
         ("YSCJ", ysc_jpn), ("RSDJ", rsd_jpn),
         ("YSCE", ysc), ("YSCP", ysc), ("RSD", rsd),
         ("KTT", ktt_usa), ("KTTJ", ktt), ("TCG", lambda a: tcg(a, 119)), ("TCG2", lambda a: tcg(a, 112)),
         ("TCG2E", lambda a: tcg(a, 112)),
         ("TJ", tj), ("TJP", tj),
         ("MPL", lambda a: mpl(a, FRAMES["MPLL"])), ("MPLP", lambda a: mpl_eur(a, FRAMES["MPLPL"])),
         ("M3", lambda a: mother3(a, FRAMES["M3L"])), ("PMDJ", lambda a: pmd_jpn(a, FRAMES["PMDJL"])),
         ("SIA", lady_sia),
         ("WL4", lambda a: wl4(a, FRAMES["WL4L"])), ("GZDJ", lambda a: gzd_jpn(a, FRAMES["GZDJL"])),
         ("MBKJ", lambda a: medarot(a, FRAMES["MBKJL"])), ("MBQJ", lambda a: medarot(a, FRAMES["MBQJL"])),
         ("SIMS", sims), ("SIMSJ", sims),
         ("PPG", ppg), ("PPGP", ppg_eur), ("PPGJ", ppg_jpn),
         ("SSS", sss),
         ("RCRJ", rcr_jpn), ("UY", uy), ("MAD", lambda a: mad(a, FRAMES["MADB"])),
         ("MAD27", lambda a: mad(a, FRAMES["MADB"], FRAMES["MAD27B"])),
         ("ACA", lambda a: aca(a, FRAMES["ACAP"])),
         ("SSF2", ssf2), ("SSF2X", lambda a: ssf2(a, "ssf2x")),
         ("ADM", adm), ("DPC", dpc), ("AES", aes), ("A7O", a7o))
# frames some masks read beside their own (FRAMES), not masks themselves
INPUTS = ("MADB", "MAD27B", "SRRE", "FF12W", "FF12B", "FF12JW", "FF12JB", "FF12JS", "RSDI", "RSDP", "MPTEH", "MPTPH", "MPTJH", "MGAEH", "MGAJH", "MPLL", "MPLPL", "MBKJL", "MBQJL", "WL4L", "GZDJL", "M3L", "PMDJL", "ACAP")


def runs(mask):
    ys, xs = np.nonzero(mask)
    x0, x1, y0, y1 = xs.min(), xs.max(), ys.min(), ys.max()
    bits = mask[y0:y1 + 1, x0:x1 + 1].flatten()
    out, cur, n = [], False, 0
    for v in bits:
        if bool(v) != cur:
            while n > 65535:
                out += [65535, 0]
                n -= 65535
            out.append(n)
            cur, n = bool(v), 0
        n += 1
    out.append(n)
    return int(x0), int(y0), int(x1 - x0 + 1), int(y1 - y0 + 1), out


def existing_blocks(path):
    """The masks already in src/logo_masks.c, by name: their source lines."""
    blocks = {}
    if not os.path.exists(path):
        return blocks
    text = open(path).read()
    for name, _ in MASKS:
        start = text.find(f"static const uint16_t runs{name}[")
        end = text.find(f"const LogoMask logoMask{name} =")
        if start >= 0 and end >= 0:
            end = text.index("\n", end) + 1
            blocks[name] = text[start:end].rstrip("\n").split("\n")
    return blocks


def main():
    given = dict(arg.split("=", 1) for arg in sys.argv[1:] if "=" in arg)
    if not given or len(given) != len(sys.argv) - 1 or any(n not in dict(MASKS) and n not in INPUTS for n in given):
        sys.exit(__doc__)
    out = os.path.join(ROOT, "src", "logo_masks.c")
    old = existing_blocks(out)
    for name, path in given.items():
        FRAMES[name] = np.asarray(Image.open(path).convert("RGB")).astype(int)
    lines = ["/* Generated by tools/make_logo_masks.py - do not edit. */", '#include "logo_masks.h"', ""]
    for name, fn in MASKS:
        if name in given:
            a = np.asarray(Image.open(given[name]).convert("RGB")).astype(int)
            got = fn(a)
            mask, patch = got if isinstance(got, tuple) else (got, None)
            x, y, w, h, r = runs(mask)
            block = [f"static const uint16_t runs{name}[{len(r)}] = {{"]
            for i in range(0, len(r), 16):
                block.append("\t" + ", ".join(str(v) for v in r[i:i + 16]) + ",")
            block.append("};")
            extra = ""
            if patch is not None:
                py, px = np.nonzero(patch >= 0)
                at = [int(yy) * W + int(xx) for yy, xx in zip(py, px)]
                rgb = [int(patch[yy, xx]) for yy, xx in zip(py, px)]
                block.append(f"static const uint16_t patchAt{name}[{len(at)}] = {{")
                for i in range(0, len(at), 16):
                    block.append("\t" + ", ".join(str(v) for v in at[i:i + 16]) + ",")
                block.append("};")
                block.append(f"static const uint32_t patchRgb{name}[{len(rgb)}] = {{")
                for i in range(0, len(rgb), 8):
                    block.append("\t" + ", ".join(f"0x{v:06X}" for v in rgb[i:i + 8]) + ",")
                block.append("};")
                extra = f", patchAt{name}, patchRgb{name}, {len(at)}"
                print(f"{name}: {len(at)} pixels drawn")
            block.append(f"const LogoMask logoMask{name} = {{ {x}, {y}, {w}, {h}, runs{name}, {len(r)}{extra} }};")
            print(f"{name}: {w}x{h} at {x},{y}, {len(r)} runs")
        elif name in old:
            block = old[name]
            print(f"{name}: kept")
        else:
            sys.exit(f"{name}: no frame given and none in {out}")
        lines += block + [""]
    with open(out, "w") as f:
        f.write("\n".join(lines))


if __name__ == "__main__":
    main()
