#!/usr/bin/env python3
"""Makes the app icons from the stacked GBA DS logo.

    tools/make_icon.py

Source: assets/brand/gba-ds-icon-transparent.png (1024x1024, the owner's artwork, see-through round the logo).
Linux: assets/brand/gba-ds-icon.png, the logo on a square of its outline's navy, dimmed
(scripts/build-rocknix.sh puts it in the zip for the Ports entry and BananaOS's tile).
Android: res/mipmap-*/ic_launcher_foreground.png, for the adaptive icon every Android GBA DS
runs on uses (mipmap-anydpi-v26/ic_launcher.xml; its background is transparent: a plain PNG
gets a white tile from many launchers), and ic_launcher.png, the same logo as a plain PNG for
anything that reads the APK's PNGs. Needs Pillow.
"""
import math
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BRAND = os.path.join(ROOT, "assets", "brand")
RES = os.path.join(ROOT, "android", "app", "src", "main", "res")
NAVY = (16, 32, 96)        # the logo's outline
DIM = 0.5                  # the square behind it, as a share of the outline's brightness
DENSITIES = {"mdpi": 1, "hdpi": 1.5, "xhdpi": 2, "xxhdpi": 3, "xxxhdpi": 4}
LAYER, MASK = 108, 72      # an adaptive icon's layer, and the circle of it a launcher may cut to (dp)


def resize(im, size):
    """Scaled with the colours weighted by alpha, so the see-through edge gets no dark or light rim."""
    return im.convert("RGBa").resize(size, Image.LANCZOS).convert("RGBA")


def centred(logo, size, scale):
    out = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    im = resize(logo, (round(logo.width * scale), round(logo.height * scale)))
    out.alpha_composite(im, ((size - im.width) // 2, (size - im.height) // 2))
    return out


def reach(logo):
    """How far the logo's drawn pixels go from its centre: the circle it needs."""
    a = logo.getchannel("A").load()
    cx, cy = (logo.width - 1) / 2, (logo.height - 1) / 2
    return max(math.hypot(x - cx, y - cy) for y in range(logo.height) for x in range(logo.width) if a[x, y] > 8)


def main():
    art = Image.open(os.path.join(BRAND, "gba-ds-icon-transparent.png")).convert("RGBA")
    square = Image.new("RGBA", art.size, tuple(round(c * DIM) for c in NAVY) + (255,))
    square.alpha_composite(art)
    square.convert("RGB").save(os.path.join(BRAND, "gba-ds-icon.png"), optimize=True)

    logo = art.crop(art.getchannel("A").getbbox())
    r = reach(logo)
    for name, d in DENSITIES.items():
        folder = os.path.join(RES, "mipmap-" + name)
        size = round(48 * d)
        centred(logo, size, size * 0.96 / logo.width).save(os.path.join(folder, "ic_launcher.png"), optimize=True)
        # just inside the circle, so no launcher's shape cuts the logo
        centred(logo, round(LAYER * d), (MASK / 2 - 1) * d / r).save(
            os.path.join(folder, "ic_launcher_foreground.png"), optimize=True)


if __name__ == "__main__":
    main()
