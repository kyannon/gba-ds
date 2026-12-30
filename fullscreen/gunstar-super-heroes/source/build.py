#!/usr/bin/env python3
"""Make the full screen patch from its source.

    python3 build.py ROM OUT.ips

ROM is an unpatched copy of one of the three releases (known by its CRC32).
Needs clang with ARM support, lld and llvm-objcopy / llvm-nm.
"""
import os, struct, subprocess, sys, tempfile, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
BASE = 0x087C0000  # free space near the end of the ROM, in all three releases

# CRC32: addresses, then the three places where the game refreshes a layer's map
RELEASES = {
    0x7CD86B02: ("usa.h", 0x08008680, 0x080087EE, 0x08008928),    # Gunstar Super Heroes (USA)
    0x8C541D13: ("usa.h", 0x08008680, 0x080087EE, 0x08008928),    # Gunstar Future Heroes (Europe)
    0x6D4307F7: ("japan.h", 0x0800858C, 0x080086FA, 0x08008834),  # Gunstar Super Heroes (Japan)
}


def halves(*a):
    return struct.pack("<%dH" % len(a), *a)


def compile_code(addresses):
    with tempfile.TemporaryDirectory() as tmp:
        o, elf, out = (os.path.join(tmp, n) for n in ("f.o", "f.elf", "f.bin"))
        subprocess.check_call(["clang", "-target", "armv4t-none-eabi", "-mcpu=arm7tdmi", "-mthumb", "-Os",
                               "-ffreestanding", "-fno-jump-tables", "-mno-unaligned-access", "-Wall",
                               '-DADDRESSES="%s"' % addresses, "-I", HERE,
                               "-c", os.path.join(HERE, "fullscreen.c"), "-o", o])
        subprocess.check_call(["ld.lld", "-Ttext=0x%X" % BASE, "-e", "vblank", o, "-o", elf])
        subprocess.check_call(["llvm-objcopy", "-O", "binary", "-j", ".text", "-j", ".rodata", elf, out])
        names = subprocess.check_output(["llvm-nm", elf], text=True).split("\n")
        vblank = next(int(n.split()[0], 16) for n in names if n.endswith(" vblank"))
        return open(out, "rb").read(), vblank


def ips(old, new):
    out, runs, i = b"PATCH", [], 0
    for i in (k for k in range(len(old)) if old[k] != new[k]):
        if runs and i - runs[-1][1] <= 8:
            runs[-1][1] = i
        else:
            runs.append([i, i])
    for a, b in runs:
        out += a.to_bytes(3, "big") + (b + 1 - a).to_bytes(2, "big") + new[a:b + 1]
    return out + b"EOF"


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    old = open(sys.argv[1], "rb").read()
    release = RELEASES.get(zlib.crc32(old))
    if not release:
        sys.exit("not an unpatched copy of a release this patch is for")
    addresses, refresh, first, second = release
    code, vblank = compile_code(addresses)
    new = bytearray(old)

    def put(address, data, was=None):
        at = address - 0x08000000
        assert was is None or new[at:at + len(was)] == was, hex(address)
        new[at:at + len(data)] = data

    put(BASE, code, bytes(len(code)))
    # The end of the VBlank handler: call vblank() where it set the next VCount interrupt
    # (bl to the two instructions after the branch, then on at 0x0800055A)
    put(0x0800054A, halves(0xF000, 0xF801, 0xE004, 0x4B00, 0x4718) + struct.pack("<I", vblank | 1))
    # The map refresh starts at the row under the HUD in some layers: two rows more above it
    put(refresh, halves(0x3802, 0x46C0), halves(0x0400, 0x0C00))
    put(first, halves(0x2816), halves(0x2814))
    put(second, halves(0x2916), halves(0x2914))
    open(sys.argv[2], "wb").write(ips(old, bytes(new)))
    print("%s: %d bytes of code, patched CRC32 %08X" % (sys.argv[2], len(code), zlib.crc32(new)))


if __name__ == "__main__":
    main()
