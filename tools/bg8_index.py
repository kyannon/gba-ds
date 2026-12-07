#!/usr/bin/env python3
"""A 256-colour (8bpp) text BG's palette indices at a moment, as a greyscale
PNG (each pixel's grey is its index): for logo masks where the title's
lettering and backdrop are one layer told apart by their palette indices
(Mega Man Battle Network 6, tools/make_logo_masks.py's mmbn6).

    tools/bg8_index.py ROM FRAMES BG OUT.png

Runs the harness (build/host/harness) for FRAMES frames with no input, then
reads BG's control and scroll registers, its tile map and tiles from VRAM.
"""
import os
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    rom, frames, bg, out = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
    with tempfile.TemporaryDirectory() as tmp:
        script = os.path.join(tmp, "s.txt")
        with open(script, "w") as f:
            f.write(f"wait {frames}\npeek 0x06000000 0x10000\nio 0x08 4\nio 0x10 8\n")
        res = subprocess.run([os.path.join(ROOT, "build/host/harness"), rom, tmp, script],
                             capture_output=True, text=True).stdout
    vram = bytearray(0x10000)
    io = []
    for line in res.split("\n"):
        if line.startswith("06") and line[8:9] == ":":
            a = int(line[:8], 16) - 0x06000000
            data = bytes(int(x, 16) for x in line[9:].split())
            vram[a:a + len(data)] = data
        elif line.startswith("IO"):
            io += [int(x, 16) for x in line.split()[2:]]
    cnt, hof, vof = io[bg], io[4 + 2 * bg] & 0x1FF, io[5 + 2 * bg] & 0x1FF
    if not cnt & 0x80:
        sys.exit("not a 256-colour BG")
    sb, cb = ((cnt >> 8) & 0x1F) * 0x800, ((cnt >> 2) & 3) * 0x4000
    wide, tall = (cnt >> 14) in (1, 3), (cnt >> 14) in (2, 3)
    idx = np.zeros((160, 240), np.uint8)
    for y in range(160):
        for x in range(240):
            X, Y = (x + hof) % (512 if wide else 256), (y + vof) % (512 if tall else 256)
            blk = (X >> 8) + ((Y >> 8) << (1 if wide else 0))
            e = int.from_bytes(vram[sb + blk * 0x800 + (((Y & 255) >> 3) * 32 + ((X & 255) >> 3)) * 2:][:2], "little")
            px, py = X & 7, Y & 7
            if e & 0x400:
                px = 7 - px
            if e & 0x800:
                py = 7 - py
            idx[y, x] = vram[cb + (e & 0x3FF) * 64 + py * 8 + px]
    Image.fromarray(idx).save(out)


if __name__ == "__main__":
    main()
