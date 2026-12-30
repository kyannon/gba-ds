#!/usr/bin/env python3
"""Makes the picture of a game for the README and the wiki's compatible-games pages.

    tools/make_game_picture.py SHOT.png NAME

SHOT is a picture of both screens at 1024x1536 at Pixel perfect with no bezel: a
regression golden (gba-ds-tests/golden/<game>/<case>/<shot>.png) or the app's SHOT:.
Writes docs/images/games/NAME.png: the two 240x160 pictures at twice their size, one
above the other. NAME is the game's title in lower case with dashes, and the
`<a name="NAME">` of its row in wiki/<kind>.md. Needs Pillow.
"""
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    im = Image.open(sys.argv[1]).convert("RGB")
    if im.size != (1024, 1536):
        sys.exit("%s is %dx%d, not 1024x1536" % (sys.argv[1], *im.size))
    out = Image.new("RGB", (480, 652), (26, 26, 26))
    out.paste(im.crop((32, 64, 992, 704)).resize((480, 320), Image.NEAREST), (0, 0))
    out.paste(im.crop((32, 832, 992, 1472)).resize((480, 320), Image.NEAREST), (0, 332))
    path = os.path.join(ROOT, "docs", "images", "games", sys.argv[2] + ".png")
    out.quantize(256, dither=0).save(path, optimize=True)
    print("wrote", os.path.relpath(path, ROOT))


main()
