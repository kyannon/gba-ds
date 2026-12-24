#!/usr/bin/env python3
"""Makes three tiny Game Boy test ROMs (no copyrighted code, no tools needed):
a DMG one (.gb), a dual-mode one (.gbc: CGB flag 0x80, works on both) and a
Game Boy Color only one (-gbconly.gbc: CGB flag 0xC0), for trying the GB core
without a commercial game (issue #77) and for the regression cases (GB-2 to
GB-10). The three differ in the header (title, flag, checksums), so each has
its own app-made code (`emu_rom_code`: `g...` for the plain one, `c...` for
the other two). A fourth, gbads-test-clock.gb, is the plain one on an MBC3
cartridge with a clock and 8 KB of battery RAM: at the start it latches the
clock and copies its five registers into the battery RAM, as a game reads its
clock and keeps it. gbads-test-clock.rtc is a clock for it as a libretro
frontend keeps one (mGBA's 48 bytes), at 12:34:56 on day 291, for make
core-check's libretro-host --rtc. A fifth, gbads-test-map.gbc (Game Boy Color only), has a
"map screen" for the Game Boy profile machinery's tests (GB-15, GB-16): SELECT turns it on and off
(a checkerboard of 8x8 white and blue squares, not scrolling), and while it is up the byte at
$D000 in work RAM bank 2 is $5A and $C000 is 1 (both 0 otherwise); bank 1 stays switched in, its
$D000 always $11, so only a probe that names bank 2 sees the flag. A sixth,
gbads-test-collide.gbc, is the same program under another title, chosen so that its header comes
to the map ROM's code: GB-15's test that a profile's code stays that game's (emu_rom_code gives
this one another). A seventh, gbads-test-tilt.gb, is an MBC7 cartridge (the tilt sensor, GB-17):
one solid square on white, put where a ball would roll as the cartridge is tilted (level: at
(76, 64) of the Game Boy's picture; each count of the sensor a pixel), the shades the other way
round while LEFT is held. An eighth, gbads-test-rooms.gb, has two rooms drawn only as it goes into
them, as Pokemon Pinball's table halves are (SELECT goes to the other): GB-18's test.

Each shows four vertical stripes (the four shades / four palette colours),
scrolls sideways by one pixel a frame, plays a steady tone, and while A is
held it inverts the DMG palette and moves the picture down (so input is
visible in a screenshot). The GBC one sets its four colours white, red,
green, blue through the colour palette registers.

    tools/make_gb_test_rom.py OUTDIR      # OUTDIR/gbads-test.gb, gbads-test.gbc, gbads-test-gbconly.gbc,
                                          # gbads-test-clock.gb, gbads-test-clock.rtc, gbads-test-map.gbc
                                          # gbads-test-collide.gbc, gbads-test-tilt.gb and gbads-test-rooms.gb
"""
import sys, os, struct

LOGO = bytes.fromhex(
    "CEED6666CC0D000B03730083000C000D0008111F8889000EDCCC6EE6DDDDD999"
    "BBBB67636E0EECCCDDDC999FBBB9333E")


def program(gbc, clock=False, mapscreen=False, tilt=False):
    code = bytearray()
    labels = {}
    fixups = []  # (position of the offset byte, label)
    absfix = []  # (position of a jp's address, label)

    def emit(*b):
        code.extend(b)

    def label(n):
        labels[n] = len(code)

    def jr(op, n):
        emit(op, 0)
        fixups.append((len(code) - 1, n))

    def jp(n):
        emit(0xC3, 0, 0)
        absfix.append((len(code) - 2, n))

    emit(0xF3)                    # di
    emit(0x31, 0xFE, 0xFF)        # ld sp,$FFFE
    if clock:
        emit(0x3E, 0x0A, 0xEA, 0x00, 0x00)  # RAM and clock on
        emit(0xAF, 0xEA, 0x00, 0x60)        # latch: 0 then 1 to $6000
        emit(0x3C, 0xEA, 0x00, 0x60)
        emit(0x21, 0x80, 0xFF, 0x06, 0x08)  # ld hl,$FF80 ; ld b,8
        label("rtc")
        emit(0x78, 0xEA, 0x00, 0x40)        # ld a,b ; ld ($4000),a   (clock register b)
        emit(0xFA, 0x00, 0xA0, 0x22)        # ld a,($A000) ; ld (hl+),a
        emit(0x04, 0x78, 0xFE, 0x0D)        # inc b ; ld a,b ; cp $0D
        jr(0x20, "rtc")
        emit(0xAF, 0xEA, 0x00, 0x40)        # RAM bank 0
        emit(0x21, 0x80, 0xFF, 0x11, 0x00, 0xA0, 0x06, 0x05)  # ld hl,$FF80 ; ld de,$A000 ; ld b,5
        label("keep")
        emit(0x2A, 0x12, 0x13, 0x05)        # ld a,(hl+) ; ld (de),a ; inc de ; dec b
        jr(0x20, "keep")
    label("w1")
    emit(0xF0, 0x44, 0xFE, 0x90)  # ldh a,(LY); cp 144
    jr(0x20, "w1")                # jr nz,w1
    emit(0xAF, 0xE0, 0x40)        # xor a; ldh (LCDC),a   (LCD off)
    emit(0x3E, 0xE4, 0xE0, 0x47)  # BGP = %11100100
    if gbc:
        emit(0x3E, 0x80, 0xE0, 0x68)  # BCPS = auto-increment from 0
        for lo, hi in ((0xFF, 0x7F), (0x1F, 0x00), (0xE0, 0x03), (0x00, 0x7C)):
            emit(0x3E, lo, 0xE0, 0x69, 0x3E, hi, 0xE0, 0x69)
    emit(0x21, 0x00, 0x80)        # ld hl,$8000
    emit(0x11, 0, 0)              # ld de,table (patched below)
    table_fix = len(code) - 2
    emit(0x06, 64)                # ld b,64
    label("cp")
    emit(0x1A, 0x22, 0x13, 0x05)  # ld a,(de); ld (hl+),a; inc de; dec b
    jr(0x20, "cp")
    emit(0x21, 0x00, 0x98)        # ld hl,$9800
    label("map")
    emit(0x7D, 0xE6, 0x03, 0x22)  # ld a,l; and 3; ld (hl+),a
    emit(0x7C, 0xFE, 0x9C)        # ld a,h; cp $9C
    jr(0x20, "map")
    if tilt:
        # the second tile map, $9C00: blank but for one solid square, tile (2, 2)
        emit(0xAF)                    # xor a
        label("tmap")
        emit(0x22, 0x7C, 0xFE, 0xA0)  # ld (hl+),a ; ld a,h ; cp $A0
        emit(0x3E, 0x00)              # ld a,0   (keeps a zero; flags from the cp)
        jr(0x20, "tmap")
        emit(0x3E, 0x03, 0xEA, 0x42, 0x9C)  # ld a,3 ; ld ($9C42),a
    if mapscreen:
        # the "map screen": a checkerboard of 8x8 squares (tiles 0 and 3) in the second tile map, $9C00
        label("map2")
        emit(0x7D, 0x07, 0x07, 0x07)  # ld a,l ; rlca x3   (bit 5, the row's parity, to bit 0)
        emit(0xAD, 0xE6, 0x01)        # xor l ; and 1      (row parity ^ column parity)
        emit(0x5F, 0x87, 0x83, 0x22)  # ld e,a ; add a,a ; add a,e ; ld (hl+),a   (0 or 3)
        emit(0x7C, 0xFE, 0xA0)        # ld a,h ; cp $A0
        jr(0x20, "map2")
        # work RAM bank 1 switched in, its $D000 = $11 (bank 2's is the flag: a probe of $D000 without
        # a bank reads bank 1's); HRAM $90 (SELECT last frame) and $91 (the map up) and $C000 cleared
        emit(0x3E, 0x01, 0xE0, 0x70, 0x3E, 0x11, 0xEA, 0x00, 0xD0)
        emit(0xAF, 0xE0, 0x90, 0xE0, 0x91, 0xEA, 0x00, 0xC0)
    emit(0x3E, 0x80, 0xE0, 0x26)  # NR52: sound on
    emit(0x3E, 0xFF, 0xE0, 0x25)  # NR51: all channels to both outputs
    emit(0x3E, 0x77, 0xE0, 0x24)  # NR50: full volume
    emit(0x3E, 0x80, 0xE0, 0x11)  # NR11: duty 50%
    emit(0x3E, 0xA0, 0xE0, 0x12)  # NR12: volume
    emit(0x3E, 0x00, 0xE0, 0x13)  # NR13
    emit(0x3E, 0x86, 0xE0, 0x14)  # NR14: trigger, frequency high bits
    emit(0x3E, 0x91, 0xE0, 0x40)  # LCDC: on, BG on, tile data $8000
    label("frame")
    emit(0xF0, 0x44, 0xFE, 0x90)  # wait for line 144
    jr(0x20, "frame")
    if tilt:
        # the cartridge's tilt sensor (MBC7): RAM on, its registers in ($4000 = $40), latched; the square
        # put where a ball would roll: SCX = X's low byte + $F4, SCY = Y's low byte (level: 0x81D0, the
        # square at (76, 64)); jp over the rest
        emit(0x3E, 0x0A, 0xEA, 0x00, 0x00)  # ld a,$0A ; ld ($0000),a
        emit(0x3E, 0x40, 0xEA, 0x00, 0x40)  # ld a,$40 ; ld ($4000),a
        emit(0x3E, 0x55, 0xEA, 0x00, 0xA0, 0x3E, 0xAA, 0xEA, 0x10, 0xA0)  # the latch
        emit(0xFA, 0x20, 0xA0, 0xC6, 0xF4, 0xE0, 0x43)  # ld a,($A020) ; add a,$F4 ; SCX
        emit(0xFA, 0x40, 0xA0, 0xE0, 0x42)  # ld a,($A040) ; SCY
        emit(0x3E, 0x99, 0xE0, 0x40)        # LCDC: on, BG map $9C00
        # BGP: the usual shades, the other way round while LEFT is held (the D-pad's lines: a stick
        # that tilts must press none of it)
        emit(0x3E, 0x20, 0xE0, 0x00, 0xF0, 0x00, 0xF0, 0x00)  # P1: the D-pad; read twice
        emit(0xE6, 0x02, 0x3E, 0xE4)        # and 2 (LEFT: 0 when held) ; ld a,$E4   (flags kept)
        jr(0x20, "tbgp")
        emit(0x3E, 0x1B)                    # ld a,$1B
        label("tbgp")
        emit(0xE0, 0x47)                    # BGP
        jp("w2")
    emit(0xF0, 0x43, 0x3C, 0xE0, 0x43)  # SCX += 1
    emit(0x3E, 0x10, 0xE0, 0x00)  # P1: select the buttons
    emit(0xF0, 0x00, 0xF0, 0x00)  # (read twice, the lines settle)
    emit(0x47)                    # ld b,a
    if mapscreen:
        # SELECT (bit 2, 0 when held) pressed this frame and not the last: the map screen on or off
        emit(0x78, 0x2F, 0xE6, 0x04, 0x4F)  # ld a,b ; cpl ; and 4 ; ld c,a   (4: held)
        emit(0xF0, 0x90, 0x57)              # ldh a,($90) ; ld d,a
        emit(0x79, 0xE0, 0x90)              # ld a,c ; ldh ($90),a
        emit(0x7A, 0xB7)                    # ld a,d ; or a
        jr(0x20, "noedge")
        emit(0x79, 0xB7)                    # ld a,c ; or a
        jr(0x28, "noedge")
        emit(0xF0, 0x91, 0xEE, 0x01, 0xE0, 0x91)  # ldh a,($91) ; xor 1 ; ldh ($91),a
        label("noedge")
        emit(0xF0, 0x91, 0xB7)              # ldh a,($91) ; or a
        jr(0x28, "play")
        # the map: tile map $9C00, not scrolled; bank 2's $D000 = $5A and $C000 = 1, bank 1 back
        emit(0x3E, 0x99, 0xE0, 0x40)        # LCDC: on, BG map $9C00
        emit(0xAF, 0xE0, 0x43, 0xE0, 0x42)  # SCX = SCY = 0
        emit(0x3E, 0x02, 0xE0, 0x70, 0x3E, 0x5A, 0xEA, 0x00, 0xD0)
        emit(0x3E, 0x01, 0xE0, 0x70, 0xEA, 0x00, 0xC0)
        jp("w2")
        label("play")
        emit(0x3E, 0x91, 0xE0, 0x40)        # LCDC: on, BG map $9800
        emit(0x3E, 0x02, 0xE0, 0x70, 0xAF, 0xEA, 0x00, 0xD0)
        emit(0x3E, 0x01, 0xE0, 0x70, 0xAF, 0xEA, 0x00, 0xC0)
    emit(0x3E, 0xE4, 0x0E, 0x00)  # ld a,$E4 ; ld c,0
    emit(0xCB, 0x40)              # bit 0,b   (A: 0 when held)
    jr(0x20, "up")                # jr nz,up
    emit(0x3E, 0x1B, 0x0E, 0x28)  # ld a,$1B ; ld c,40
    label("up")
    emit(0xE0, 0x47)              # BGP = a
    emit(0x79, 0xE0, 0x42)        # SCY = c
    label("w2")
    emit(0xF0, 0x44, 0xFE, 0x90)
    jr(0x28, "w2")                # jr z,w2   (until line 144 has passed)
    if mapscreen or tilt:
        jp("frame")                # (too far for jr)
    else:
        jr(0x18, "frame")
    label("table")
    for _ in range(8):
        emit(0x00, 0x00)
    for _ in range(8):
        emit(0xFF, 0x00)
    for _ in range(8):
        emit(0x00, 0xFF)
    for _ in range(8):
        emit(0xFF, 0xFF)
    for pos, n in fixups:
        d = labels[n] - (pos + 1)
        assert -128 <= d <= 127, n
        code[pos] = d & 0xFF
    for pos, n in absfix:
        a = 0x150 + labels[n]
        code[pos], code[pos + 1] = a & 0xFF, a >> 8
    t = 0x150 + labels["table"]
    code[table_fix], code[table_fix + 1] = t & 0xFF, t >> 8
    return bytes(code)


def rooms_program():
    """gbads-test-rooms.gb (GB-18's test): two rooms, as Pokemon Pinball's table halves: the room at $C100
    (0 or 1, SELECT turns it over), drawn into the tile map only when it changes (the screen off meanwhile;
    $C101 the room drawn, $C103 1 once it is up), room 0 stripes, room 1 a checkerboard, scrolled
    sideways by a frame counter ($C102) in both."""
    code = bytearray()
    labels = {}
    fixups = []
    absfix = []

    def emit(*b):
        code.extend(b)

    def label(n):
        labels[n] = len(code)

    def jr(op, n):
        emit(op, 0)
        fixups.append((len(code) - 1, n))

    def abs16(op, n):
        emit(op, 0, 0)
        absfix.append((len(code) - 2, n))

    emit(0xF3, 0x31, 0xFE, 0xFF)          # di ; ld sp,$FFFE
    label("w0")
    emit(0xF0, 0x44, 0xFE, 0x90)          # wait for line 144
    jr(0x20, "w0")
    emit(0xAF, 0xE0, 0x40)                # LCD off
    emit(0x21, 0x00, 0x80)                # ld hl,$8000
    abs16(0x11, "table")                  # ld de,table
    emit(0x06, 64)                        # ld b,64
    label("cp")
    emit(0x1A, 0x22, 0x13, 0x05)          # ld a,(de) ; ld (hl+),a ; inc de ; dec b
    jr(0x20, "cp")
    emit(0xAF, 0xEA, 0x00, 0xC1, 0xEA, 0x02, 0xC1, 0xEA, 0x03, 0xC1, 0xEA, 0x04, 0xC1)  # room, counter, up, SELECT before: 0
    emit(0x3E, 0xFF, 0xEA, 0x01, 0xC1)    # drawn: none
    emit(0x3E, 0xE4, 0xE0, 0x47)          # BGP
    label("main")
    emit(0x3E, 0x10, 0xE0, 0x00, 0xF0, 0x00, 0xF0, 0x00)  # P1: the buttons, read twice
    emit(0x2F, 0xE6, 0x04, 0x4F)          # cpl ; and 4 ; ld c,a   (4: SELECT held)
    emit(0xFA, 0x04, 0xC1, 0x57, 0x79, 0xEA, 0x04, 0xC1)  # ld a,($C104) ; ld d,a ; ld a,c ; ld ($C104),a
    emit(0x7A, 0xB7)                      # ld a,d ; or a
    jr(0x20, "noedge")
    emit(0x79, 0xB7)                      # ld a,c ; or a
    jr(0x28, "noedge")
    emit(0xFA, 0x00, 0xC1, 0xEE, 0x01, 0xEA, 0x00, 0xC1)  # the room turned over
    label("noedge")
    emit(0xFA, 0x00, 0xC1, 0x47, 0xFA, 0x01, 0xC1, 0xB8)  # ld a,($C100) ; ld b,a ; ld a,($C101) ; cp b
    jr(0x28, "same")
    emit(0xAF, 0xEA, 0x03, 0xC1)          # not up
    emit(0xF0, 0x40, 0xCB, 0x7F)          # ldh a,($40) ; bit 7,a
    jr(0x28, "off")
    label("w1")
    emit(0xF0, 0x44, 0xFE, 0x90)          # wait for the blank
    jr(0x38, "w1")
    emit(0xAF, 0xE0, 0x40)                # LCD off
    label("off")
    emit(0x21, 0x00, 0x98)                # ld hl,$9800
    emit(0x78, 0xB7)                      # ld a,b ; or a
    jr(0x20, "room1")
    label("room0")
    emit(0x7D, 0xE6, 0x03, 0x22, 0x7C, 0xFE, 0x9C)  # stripes
    jr(0x20, "room0")
    jr(0x18, "drawn")
    label("room1")
    emit(0x7D, 0x07, 0x07, 0x07, 0xAD, 0xE6, 0x01, 0x5F, 0x87, 0x83, 0x22, 0x7C, 0xFE, 0x9C)  # checkerboard
    jr(0x20, "room1")
    label("drawn")
    emit(0x78, 0xEA, 0x01, 0xC1)          # drawn = room
    emit(0x3E, 0x91, 0xE0, 0x40)          # LCD on
    jr(0x18, "end")
    label("same")
    emit(0x3E, 0x01, 0xEA, 0x03, 0xC1)    # up
    emit(0xFA, 0x02, 0xC1, 0x3C, 0xEA, 0x02, 0xC1, 0xE0, 0x43)  # the counter, SCX
    label("end")
    label("w2")
    emit(0xF0, 0x44, 0xFE, 0x90)
    jr(0x30, "w2")                        # (while in the blank)
    label("w3")
    emit(0xF0, 0x44, 0xFE, 0x90)
    jr(0x38, "w3")                        # (until the blank)
    abs16(0xC3, "main")
    label("table")
    for pair in ((0x00, 0x00), (0xFF, 0x00), (0x00, 0xFF), (0xFF, 0xFF)):
        for _ in range(8):
            emit(*pair)
    for pos, n in fixups:
        d = labels[n] - (pos + 1)
        assert -128 <= d <= 127, n
        code[pos] = d & 0xFF
    for pos, n in absfix:
        a = 0x150 + labels[n]
        code[pos], code[pos + 1] = a & 0xFF, a >> 8
    return bytes(code)


def make_rooms():
    rom = bytearray(0x8000)
    rom[0x100:0x104] = bytes([0x00, 0xC3, 0x50, 0x01])
    rom[0x104:0x134] = LOGO
    rom[0x134:0x13E] = b"GBADSROOMS"
    rom[0x14A] = 0x01
    c = 0
    for i in range(0x134, 0x14D):
        c = (c - rom[i] - 1) & 0xFF
    rom[0x14D] = c
    p = rooms_program()
    rom[0x150:0x150 + len(p)] = p
    s = (sum(rom) - rom[0x14E] - rom[0x14F]) & 0xFFFF
    rom[0x14E], rom[0x14F] = s >> 8, s & 0xFF
    return bytes(rom)


def make(gbc, only=False, clock=False, mapscreen=False, tilt=False):
    """gbc: sets the colour palettes; only: the Game Boy Color only variant (CGB flag 0xC0);
    clock: the MBC3 cartridge with a clock; mapscreen: the Game Boy Color only map variant"""
    rom = bytearray(0x8000)
    rom[0x100:0x104] = bytes([0x00, 0xC3, 0x50, 0x01])  # nop; jp $0150
    rom[0x104:0x134] = LOGO
    title = b"GBADSTILT" if tilt else b"GBADSMAP" if mapscreen else b"GBADSCLOCK" if clock else b"GBADSONLY" if only else b"GBADSTEST" if gbc else b"GBADS TEST"
    rom[0x134:0x134 + len(title)] = title
    rom[0x143] = 0xC0 if only else 0x80 if gbc else 0x00  # CGB flag: Color only / works on both / plain
    rom[0x147] = 0x22 if tilt else 0x10 if clock else 0x00  # MBC7 (tilt sensor), MBC3 with a clock, RAM and a battery, else ROM only
    rom[0x148] = 0x00                   # 32 KB
    rom[0x149] = 0x02 if clock else 0x00  # 8 KB of RAM, else none
    rom[0x14A] = 0x01                   # not Japan
    c = 0
    for i in range(0x134, 0x14D):
        c = (c - rom[i] - 1) & 0xFF
    rom[0x14D] = c
    p = program(gbc, clock, mapscreen, tilt)
    rom[0x150:0x150 + len(p)] = p
    s = (sum(rom) - rom[0x14E] - rom[0x14F]) & 0xFFFF
    rom[0x14E], rom[0x14F] = s >> 8, s & 0xFF
    return bytes(rom)


def collide(target):
    """gbads-test-collide.gbc: the map ROM under another title (GBADSCO and three more bytes, searched
    for), whose header comes to the same code as the map ROM's, target, with another id: GB-15's test
    that a profile's code is never another game's (emu_rom_code hashes it again)."""
    rom = bytearray(make(True, only=True, mapscreen=True))
    rom[0x134:0x13F] = b"GBADSCO\0\0\0\0"
    rest = (sum(rom) - sum(rom[0x134:0x150])) & 0xFFFF
    for n in range(1 << 24):
        a, b, c = n >> 16, (n >> 8) & 0xFF, n & 0xFF
        if True:
            rom[0x13C], rom[0x13D], rom[0x13E] = a, b, c
            rom[0x14D] = (-(sum(rom[0x134:0x14D]) + 25)) & 0xFF
            g = (rest + sum(rom[0x134:0x14E])) & 0xFFFF
            rom[0x14E], rom[0x14F] = g >> 8, g & 0xFF
            x = 2166136261
            for v in rom[0x134:0x150]:
                x = ((x ^ v) * 16777619) & 0xFFFFFFFF
            v = x % 46656
            if "c" + DIGITS[v // 1296] + DIGITS[v // 36 % 36] + DIGITS[v % 36] == target:
                return bytes(rom)
    raise SystemExit("no title gives the code %s" % target)


DIGITS = "0123456789abcdefghijklmnopqrstuvwxyz"


def map_code():
    rom = make(True, only=True, mapscreen=True)
    x = 2166136261
    for v in rom[0x134:0x150]:
        x = ((x ^ v) * 16777619) & 0xFFFFFFFF
    v = x % 46656
    return "c" + DIGITS[v // 1296] + DIGITS[v // 36 % 36] + DIGITS[v % 36]


def clock_rtc():
    """gbads-test-clock.gb's clock as mGBA keeps it after the battery RAM (a libretro core's
    RETRO_MEMORY_RTC): the current registers (0 here: mGBA reads the latched ones), the latched
    ones, 12:34:56 on day 291 (its ninth bit in the last), each a u32, then when they were
    latched, a u64"""
    latched = [56, 34, 12, 291 & 0xFF, 291 >> 8]
    return bytes(20) + b"".join(struct.pack("<I", v) for v in latched) + struct.pack("<Q", 1700000000)


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    os.makedirs(out, exist_ok=True)
    open(os.path.join(out, "gbads-test.gb"), "wb").write(make(False))
    open(os.path.join(out, "gbads-test.gbc"), "wb").write(make(True))
    open(os.path.join(out, "gbads-test-gbconly.gbc"), "wb").write(make(True, only=True))
    open(os.path.join(out, "gbads-test-clock.gb"), "wb").write(make(False, clock=True))
    open(os.path.join(out, "gbads-test-clock.rtc"), "wb").write(clock_rtc())
    open(os.path.join(out, "gbads-test-map.gbc"), "wb").write(make(True, only=True, mapscreen=True))
    open(os.path.join(out, "gbads-test-collide.gbc"), "wb").write(collide(map_code()))
    open(os.path.join(out, "gbads-test-tilt.gb"), "wb").write(make(False, tilt=True))
    open(os.path.join(out, "gbads-test-rooms.gb"), "wb").write(make_rooms())
    print("wrote", out + "/gbads-test.gb, gbads-test.gbc, gbads-test-gbconly.gbc, gbads-test-clock.gb, gbads-test-clock.rtc,"
          " gbads-test-map.gbc, gbads-test-collide.gbc, gbads-test-tilt.gb and gbads-test-rooms.gb")
