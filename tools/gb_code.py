#!/usr/bin/env python3
"""A Game Boy / Game Boy Color ROM's code as GBA DS makes it (src/emu.c emu_rom_code), and the
header id a profile needs beside it (GB-15, docs/GAME-BOY.md):

    tools/gb_code.py ROM [ROM ...]      # .gb / .gbc, or a .zip holding one

prints, per ROM: the code ("g" plain Game Boy or "c" Game Boy Color, then 3 base-36 digits),
the id (the 32-bit hash of the header the code is made from: a profile's `.gbId`, in the same
place as the code in `.codes`), the header's title and the file's CRC32.

The code is the hash modulo 46656, so two different games can have the same one: a profile
claims its codes with their ids, and a ROM whose header gives a claimed code but another id
gets another code (emu_rom_code), so it never picks up the profile.
"""
import os, re, sys, zipfile, zlib

DIGITS = "0123456789abcdefghijklmnopqrstuvwxyz"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def claims(path=os.path.join(ROOT, "src", "profiles.c")):
    """The Game Boy codes profiles claim, and their ids: {code: {id, ...}} (profile_gb_claim)."""
    out = {}
    text = open(path, encoding="utf-8").read()
    for m in re.finditer(r'\.codes\s*=\s*\{([^}]*)\}\s*,\s*\.gbId\s*=\s*\{([^}]*)\}', text):
        codes = re.findall(r'"([^"]*)"', m.group(1))
        ids = [int(v, 16) for v in re.findall(r"0x([0-9A-Fa-f]+)", m.group(2))]
        for c, i in zip(codes, ids):
            out.setdefault(c, set()).add(i)
    # (variants[]: { "code", "base", memShift, patch, gbId })
    for m in re.finditer(r'\{\s*"([gc][0-9a-z]{3})",\s*"[^"]*",\s*[^,]+,\s*[^,]+,\s*0x([0-9A-Fa-f]+)\s*\}', text):
        out.setdefault(m.group(1), set()).add(int(m.group(2), 16))
    return out


def header_id(h):
    """FNV-1a over the header from the title to the checksums (0x134..0x14F)."""
    x = 2166136261
    for b in h[0x134:0x150]:
        x = ((x ^ b) * 16777619) & 0xFFFFFFFF
    return x


def code_of(h, x, claimed=None):
    """As emu_rom_code: a code a profile claims for another header is hashed again."""
    claimed = claims() if claimed is None else claimed
    ident = x
    for rnd in range(16):
        v = x % 46656
        code = ("c" if h[0x143] & 0x80 else "g") + DIGITS[v // 1296] + DIGITS[v // 36 % 36] + DIGITS[v % 36]
        if code not in claimed or ident in claimed[code]:
            break
        x = (((x ^ rnd ^ 0x9E3779B9) & 0xFFFFFFFF) * 16777619) & 0xFFFFFFFF
    return code


def read(path):
    if path.lower().endswith(".zip"):
        with zipfile.ZipFile(path) as z:
            for i in z.infolist():
                if i.filename.lower().endswith((".gb", ".gbc", ".sgb", ".dmg", ".cgb")):
                    return i.filename, z.read(i)
        sys.exit("%s: no Game Boy ROM inside" % path)
    return path, open(path, "rb").read()


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for path in sys.argv[1:]:
        name, rom = read(path)
        if len(rom) < 0x150 or rom[0x104:0x108] != b"\xCE\xED\x66\x66":
            print("%s: not a Game Boy ROM" % name)
            continue
        x = header_id(rom)
        tlen = 11 if rom[0x143] & 0x80 else 15
        title = rom[0x134:0x134 + tlen].split(b"\0")[0].decode("ascii", "replace")
        plain = code_of(rom, x, {})
        code = code_of(rom, x)
        moved = "" if code == plain else "  (%s is claimed by a profile for another header)" % plain
        print("%s  code %s  id 0x%08x  title %r  crc32 %08x%s" % (name, code, x, title, zlib.crc32(rom) & 0xFFFFFFFF, moved))


if __name__ == "__main__":
    main()
