#!/usr/bin/env python3
"""James Bond 007: Everything or Nothing (BJBE): edit a battery save's file 1.

  tools/eon_save.py IN.sav OUT.sav [--done N] [OFFSET=VALUE ...]

The save is a 512-byte EEPROM as mGBA writes it (each 8-byte block's bytes
reversed). In the game's order: "BOND0053" and a header (0x00-0x27), then the
files. File 1's bytes, counted from 0x28 as here: 0x00 style points (word),
0x04-0x0B the eight missions' ids, 0x0C-0x3B each mission's six objective
states, 0x6C missions done (0-8: 0 starts Sahara Desert; 7 reaches Moscow, the
driving one; higher than 8 hangs), 0x94 its checksum (0xB749 minus the sum of
0x00-0x93, little-endian). docs/games/007-everything-or-nothing.md has the rest;
run the harness with HARNESS_SAVE=OUT.sav and Load Game's file 1 (the world
map then offers every mission done and the next one).
"""
import sys

def main():
    a = sys.argv[1:]
    if len(a) < 2:
        sys.exit(__doc__)
    src, dst, edits = a[0], a[1], []
    i = 2
    while i < len(a):
        if a[i] == "--done":
            edits.append((0x6C, int(a[i + 1], 0))); i += 2
        else:
            o, v = a[i].split("="); edits.append((int(o, 0), int(v, 0))); i += 1
    d = open(src, "rb").read()
    if len(d) != 512:
        sys.exit("not a 512-byte EEPROM save")
    g = bytearray(b"".join(d[k:k + 8][::-1] for k in range(0, len(d), 8)))
    if g[:8] != b"BOND0053":
        sys.exit("no BOND0053 header: not this game's save, or not in mGBA's byte order")
    base = 0x28
    for o, v in edits:
        g[base + o] = v & 0xFF
    cs = (0xB749 - sum(g[base:base + 0x94])) & 0xFFFF
    g[base + 0x94], g[base + 0x95] = cs & 0xFF, cs >> 8
    open(dst, "wb").write(b"".join(bytes(g[k:k + 8])[::-1] for k in range(0, len(g), 8)))
    print("file 1 checksum %04X" % cs)

if __name__ == "__main__":
    main()
