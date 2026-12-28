#!/usr/bin/env python3
"""Makes src/doom_above.inc: what the view copy (src/above.c) changes in Doom and its PC conversion so that they draw a
view with its horizon 32 rows lower (docs/games/doom.md, DOOM-8).

    tools/doom_above.py ADME.gba GBDM.gba      (the unpacked ROMs)

The game's code runs from IWRAM, copied there from the ROM at its start: those words are changed in RAM. In the ROM, the
floors' distance for each row, and the one place Doom's sprites take the horizon from."""
import struct, sys

ROOT = __file__.rsplit('/', 2)[0]
adme, gbdm = (open(p, 'rb').read() for p in sys.argv[1:3])
DOWN = 32


def word(rom, a):
    return struct.unpack('<I', rom[a - 0x08000000:a - 0x08000000 + 4])[0]




out = []


def lst(name, patches):
    out.append(f'static const AbovePatch {name}[] = {{')
    for i in range(0, len(patches), 4):
        out.append('\t' + ' '.join('{ 0x%08X, 0x%08X, 0x%08X },' % p for p in patches[i:i + 4]))
    out.append('\t{ 0 }\n};')


# Doom: "64 - y" and "63 - y" in the walls' and the floors' edges (rsb rX, rY, #64 / #63)
P = []
for a, w in ((0x3002974, 0xE2614040), (0x3002990, 0xE26C503F), (0x30029A8, 0xE2643040), (0x3002A54, 0xE2614040),
             (0x3002A70, 0xE26C603F), (0x3002A88, 0xE2643040), (0x3002B2C, 0xE263C040), (0x3002CB0, 0xE263403F),
             (0x3002DFC, 0xE2622040), (0x3002E38, 0xE262203F), (0x3002EAC, 0xE262403F), (0x3003128, 0xE2615040),
             (0x3003138, 0xE26C603F), (0x3003154, 0xE2653040)):
    P.append((a, w, w + DOWN))
# the sky over its own top row: the same sky upwards again (its picture ends there), a little stretched so that it's only
# the top of it: row y is half of 32 - y rows into it (rsb r3, r12, #32; lsl r3, r3, #15; a step of -0.5)
P += [(0x3002EC8, 0xE08C310C, 0xE26C3020), (0x3002ECC, 0xE0833103, 0xE1A03003), (0x3002ED0, 0xE1A03603, 0xE1A03783),
      (0x3002EF4, 0xE3A03A19, 0xE3E03902)]
P.append((0x8016D00, word(adme, 0x8016D00), 0xE2622606))  # the sprites: rsb r2, r2, #64.0
assert P[-1][1] == 0xE2622501
T = [min(65535, int(135168 / abs(y - 63.5 - DOWN))) for y in range(128)]
for y in range(0, 128, 2):
    a = 0x86BEB40 + y * 2
    P.append((a, word(adme, a), T[y] | T[y + 1] << 16))
lst('doomAbove', P)

# GBADoom: the horizon in the columns (sub r0, lr, #64), the sprites (rsb r3, r3, #64.0) and the walls (rsb rX, rX, #64.0 >> 4)
P = [(0x300184C, 0xE24E0040, 0xE24E0060), (0x300253C, 0xE2633501, 0xE2633606), (0x300294C, 0xE2633501, 0xE2633606),
     (0x3003BD0, 0xE2633701, 0xE2633806), (0x3003BF8, 0xE2633701, 0xE2633806), (0x3003C38, 0xE26CC701, 0xE26CC806),
     (0x3003C68, 0xE2611701, 0xE2611806)]
# its sky, stretched from the screen's top to where the game's own rows take over (32 + 12), and joining them there
P += [(0x30045E8, 0xE3A03719, 0xE3A0383D), (0x3004C98, 0x0001638E, 0x0000A2AB)]
for y in range(128):
    a = 0x8A522E8 + y * 4
    P.append((a, word(gbdm, a), int(8388604 / abs(y - 63.5 - DOWN))))
lst('dpcAbove', P)
open(ROOT + '/src/doom_above.inc', 'w').write('/* Made by tools/doom_above.py (DOOM-8, DOOM-7) */\n' + '\n'.join(out) + '\n')
