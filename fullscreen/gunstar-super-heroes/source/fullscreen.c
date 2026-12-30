/* Gunstar Super Heroes full screen: the game shows its HUD on lines 0-14 with display registers of its own
 * and switches to the scene's at line 14. This has the scene's in place from line 0. */
#include ADDRESSES /* "usa.h", "europe.h" or "japan.h": build.py */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef signed short s16; typedef int s32; typedef _Bool bool;
#define true 1
#define false 0
#define V16(a) (*(volatile u16*)(a))
#define V32(a) (*(volatile u32*)(a))
#define V8(a) (*(volatile u8*)(a))
#define EARLY 200
typedef void (*Fn)(void);

/* room for the top lines' table: the end of EWRAM, never used by the game */
#define TOP 0x0203F800       /* 256 bytes for each of the two */
#define STACK 0x0203FF40     /* (down from here) */
#define SEEN 0x0203FF60      /* for each table, as line 14 had it: where it was, its line 17, and how that moved */
#define NOW 0x0203FFA0       /* line 200's windows and blending, DISPCNT, BG0CNT */
#define LAST 0x0203FFC0      /* DMA 0's last entry and control */
#define BACK 0x0203FF50      /* DMA 0 at line 15: the scroll as it is, for line 16 on */
#define STRIP 0x0203FF80     /* the scene's strips: the one on now, the next one, and the line that starts at */
#define ROUND 0x0203FF86     /* sprites kept off the top: how many, then for each its attributes' address and the first of them */
#define SHADOW 0x0203FFD0    /* for each: the game's copy of the registers, how many halfwords, line 15's */

/* where the sprites' top is, for the game's own check, in place of the HUD's last line */
__asm__(".text\n .balign 4\n .global none\nnone: .word 0\n");

static inline void dma3(u32 s, u32 d, u32 c) { V32(0x040000D4) = s; V32(0x040000D8) = d; V32(0x040000DC) = c; (void) V32(0x040000DC); }

/* Lines 1 to 15 by DMA 0, from line 0's entry on */
static void run(const u16* o, u32 n, u32 dst) {
	u32 count = !(dst & 2) && n > 1 ? 0xA4600000 | n / 2 : 0xA0600000 | n;
	V32(0x040000B0) = (u32) (o + n);
	V32(0x040000B4) = dst;
	V32(LAST) = (u32) (o + 15 * n);
	V32(LAST + 4) = count;
	V32(0x040000B8) = count | 0x02000000;
}

/* A flash's circle, a window's left and right on each line from line 16: the 16 lines above. The square of its width
 * changes by the same step more with each line */
static void circle(const u16* t, u16* o) {
	s32 l = t[1] >> 8, r = t[1] & 255, c = l + r, w = r - l, s, sh = 4, ws = 0, y;
	bool open = w > 0 && (l || r < 0xF0);
	for (; open && sh >= 0; --sh) {
		s = 1 << sh;
		s32 ls = t[1 + s] >> 8, rs = t[1 + s] & 255;
		if (l && ls) ws = c - 2 * ls;
		else if (r < 0xF0 && rs < 0xF0) ws = 2 * rs - c;
		else continue;
		break;
	}
	if (sh < 0) open = false, sh = 0;
	s = 1 << sh;
	s32 f = w * w, step = open ? (ws * ws - f) >> sh : 0;
	for (y = 15; y >= 0; --y) {
		s32 j = 17 - y, f1 = f - j * step - 4 * j * (j + s);
		if (!open) {
			o[y] = t[1];
			continue;
		}
		while (w > 0 && w * w > f1) --w;
		o[y] = w > 0 ? (c - w) >> 1 << 8 | (c + w) >> 1 : 0;
	}
}

/* The game's line tables start at line 16. The lines before: its own, where it works out the whole screen; else the
 * table's first lines carried on upwards (every other line apart: some are two pictures interlaced). Its line 0 by
 * hand, the others by DMA 0 where they change */
static bool top(u32 slot, u32 p, bool mayRun) {
	u32 e = A_DMA + slot * 12, sh = SHADOW + slot * 16;
	V32(sh + 4) = 0;
	u32 c = V32(e + 8);
	if (!c) return false;
	u32 src = V32(e), dst = V32(e + 4), n = c & 0xFFFF, k, y;
	if (c & 0x04000000) n *= 2;
	if (n > 8) return false;
	u16* o = (u16*) (TOP + slot * 256);
	u32 moves = 0;
	if (dst == 0x04000020 && n == 8) {
		/* (each line has its own start: straight up from line 16's) */
		volatile u32* t = (volatile u32*) src, *q = (volatile u32*) o;
		for (y = 0; y < 16; ++y, q += 4) q[0] = t[0], q[1] = t[1], q[2] = t[2], q[3] = t[3] - ((16 - y) << 8);
		moves = 1;
	} else if (dst == 0x04000020) {
		/* (the layer moves on by each line's own PB and PD: back by what the new lines add) */
		s32 x = 0, v = 0;
		o = (u16*) (src - 16 * 2 * n);
		for (y = 0; y < 16; ++y) {
			x += (s16) o[y * 4 + 1];
			v += (s16) o[y * 4 + 3] - *(volatile s16*) (p + 0x16);
		}
		V32(0x04000028) = V32(p + 0x18) - x;
		V32(0x0400002C) = V32(p + 0x1C) - v;
		moves = 1;
	} else if (dst == 0x04000040 && n == 1) {
		circle((const u16*) src, o);
		moves = 1;
	} else {
		volatile u16* t = (volatile u16*) src;
		/* (the burning city's boss: its two tables never get their first line) */
		bool gap = dst == 0x04000052 || (dst == 0x04000010 && V32(A_DMA + 16) == 0x04000052);
		bool late = V32(SEEN + slot * 16) == src && V32(SEEN + slot * 16 + 4) != src;
		bool scroll = dst >= 0x04000010 && dst < 0x04000020;
		for (k = 0; k < n; ++k) {
			s32 a = t[k + 2 * n], b = t[k + n], da = 0, db = 0;
			if (scroll) {
				da = (s32) ((t[k + 18 * n] - a) << 23) >> 23;
				db = (s32) ((t[k + 17 * n] - b) << 23) >> 23;
			}
			moves |= da | db;
			/* (a table worked out while the first lines are drawn, into the other of two: this is the last frame's still) */
			if (k < 2 && late) a += (s16) V16(SEEN + slot * 16 + 12 + k * 2), b += (s16) V16(SEEN + slot * 16 + 12 + k * 2);
			/* (line y is entry y - 16: 18 - y lines above entry 2, 17 - y above entry 1) */
			a = (a << 4) - 18 * da;
			b = (b << 4) - 16 * db;
			for (y = 0; y < 16; y += 2) {
				o[y * n + k] = a >> 4, a += 2 * da;
				o[(y + 1) * n + k] = b >> 4, b += 2 * db;
			}
			if (gap) t[k] = a >> 4;
		}
	}
	for (k = 0; k < n; ++k) V16(dst + k * 2) = o[k];
	V32(sh + 8) = (u32) (o + 15 * n);
	/* (the registers the switch sets: BG0's scroll, the windows and blending) */
	if (dst == 0x04000010 || dst >= 0x04000040) {
		V32(sh) = dst == 0x04000010 ? p : A_WIN2 + (dst - 0x04000040);
		V32(sh + 4) = dst == 0x04000010 ? 2 : n;
	}
	if (!moves || !mayRun) return false;
	run(o, n, dst);
	return true;
}

/* A layer whose picture ends at its row `end`, under the HUD, and has another room's (or its own other end) above it:
 * that row again up to the top. n halfwords from the register dst, its copy at from; the scrolls down are the odd ones */
static void ends(u32 dst, u32 from, u32 n, u32 end) {
	u16* o = (u16*) TOP;
	u32 v = V16(from) & 0x1FF, k, y;
	if (v >= end || v + 32 < end) return;
	for (y = 0; y < 16; ++y)
		for (k = 0; k < n; ++k) o[y * n + k] = (k & 1) || v + y >= end ? V16(from + k * 2) : end - y;
	for (k = 0; k < n; ++k) V16(dst + k * 2) = o[k];
	run(o, n, dst);
	V32(BACK) = from, V32(BACK + 4) = dst, V32(BACK + 8) = 0xA0000000 | n;
}

/* The same for a whole row of tiles, again in the n rows above it of the layer's map: for a layer that comes further
 * down than the HUD (the rows are off the screen's bottom, or the player can't be low enough to see them) */
static void above(u32 map, u32 row, u32 n) {
	volatile u32* from = (volatile u32*) (map + (row & 31) * 64);
	while (n--) {
		volatile u32* to = (volatile u32*) (map + (--row & 31) * 64);
		for (u32 k = 0; k < 16; ++k) to[k] = from[k];
	}
}

/* Stage 1's hall at its top: over its first row, the game's empty tile, a striped beam. The pillars go on (their stripes
 * are four rows long), the sky is clear between them, the room beside has its ceiling's tile; and the poles and wires
 * that hold the lift (BG3) go on up, the wires a column over for each row */
static void hall(u32 v, u32 up) {
	volatile u16 *m = (volatile u16*) 0x0600E000, *w = (volatile u16*) 0x0600F800;
	if (v >= 480) {
		/* (its last two rows, and two more while the camera shakes) */
		volatile u16* to = m + (v < 496 ? 28 : 30) * 32;
		for (u32 j = v < 496 ? 0 : 2; j < 4; ++j) {
			for (u32 k = 0; k < 32; ++k, ++to) {
				u32 e = m[k], t = e & 0x3FF;
				*to = t >= 8 && t <= 10 ? m[j * 32 + k] : t == 7 || t == 11 || !e ? e : 0x2045;
			}
		}
	}
	for (u32 y = 32; y > (up < 504 ? 30 : 31); --y) {
		volatile u16 *from = w + (y & 31) * 32, *to = w + (y - 1) * 32;
		u32 l = from[31], b = from[0], r;
		for (u32 k = 0; k < 32; ++k, l = b, b = r) {
			/* (what comes from below, and from each side) */
			r = from[(k + 1) & 31];
			to[k] = (b & 0x3FF) == 0x103 ? b : r == 0x2505 || r == 0x2104 ? r : l == 0x2105 || l == 0x2504 ? l : 0x000B;
		}
	}
}

static void rooms(u32 p, bool free) {
	u32 c = V32(A_CNT), d = V32(A_CNT + 4);
	/* stage 1's factory: the ceiling (BG1 and BG2) */
	if (c == 0x1C009802 && (d | 0x80000000) == 0x9E011D01) free ? ends(0x04000016, p + 6, 3, 328) : (void) 0;
	/* its arena: the beam that comes down over it (BG3) */
	else if (c == 0x1C011B08 && d == 0x1F001E03) {
		if (free) ends(0x0400001E, p + 14, 1, 504);
		if ((V16(p + 14) & 0x1FF) >= 496) hall(V16(p + 6) & 0x1FF, V16(p + 14) & 0x1FF);
		/* and the hall beside it: nothing over its ceiling (BG1, its rows 9 to 11), so the sky and its missing piece showed */
		if ((V16(p + 6) & 0x1FF) >= 320 && (V16(p + 6) & 0x1FF) < 352)
			for (volatile u16* m = (volatile u16*) (0x0600E000 + 9 * 64); m < (volatile u16*) (0x0600E000 + 12 * 64); ++m)
				if (*m == 0x000B) *m = 0x2045;
	}
	/* the watch tower of stage 4's board: its sky (BG3) */
	else if (c == 0x58011E03 && d == 0x5C011F04) {
		if ((V16(p + 14) & 0x1FF) - 256 < 56) above(0x0600E000, 7, 3), above(0x0600E800, 7, 3);
	}
	/* its steam room (BG0), turret (BG0 and BG1), junk town (BG1) and hot spring (BG0 and BG1) */
	else if (c == 0x18001601 && d == 0x1C031A02) {
		if ((V16(p + 2) & 0x1FF) - 320 < 24) above(0x0600B000, 11, 2);
	} else if (c == 0x1F011E02) {
		if ((V16(p + 2) & 0x1FF) >= 480) above(0x0600F000, 32, 3), above(0x0600F800, 32, 3);
	} else if ((c == 0x18021C03 || c == 0x18001C02) && (d & 0xFFFFFFF0) == 0x1A00) {
		if ((V16(p + 6) & 0x1FF) - 224 < 32) {
			above(0x0600C000, 32, 3);
			if (c == 0x18001C02) above(0x0600E000, 32, 3); /* (the spring's room itself, BG0) */
		}
	}
	/* Pink's pit: her machine (BG0 and BG2) waits so far under the screen that its feet come round to the top */
	else if ((d & 0xFFFFFFBF) == 0x9E031802 && (s16) V16(p + 2) < -140) V16(0x04000000) &= ~0x500;
	/* stage 4's gate: something new coming in on BG1, line by line, whose first two tables aren't worked out yet */
	else if (c == 0x1D001C02 && d == 0x5E031A02) {
		for (u32 i = 0; i < 2; ++i) {
			u32 src = V32(A_DMA + i * 12), h = SEEN + i * 16;
			if (V32(A_DMA + i * 12 + 8) && V32(A_DMA + i * 12 + 4) == 0x04000014 && V32(h + 4) != src) V16(0x04000000) &= ~0x200;
		}
	}
	/* the train: the tunnel's girder (BG1) */
	else if (c == 0x1A001806 && (d == 0x1E059C02 || d == 0x1E039C02)) free ? ends(0x04000016, p + 6, 1, 40) : (void) 0;
}

static void swap(u32 x, u32 y, u32 n) {
	volatile u16 *a = (volatile u16*) x, *b = (volatile u16*) y;
	for (; n; --n) {
		u16 t = *a;
		*a++ = *b, *b++ = t;
	}
}
static void swaps(bool back) {
	u32 sh = SHADOW;
	if (!back) {
		swap(A_WIN2, NOW, 11);
		swap(A_DISP + 2, NOW + 22, 1);
		swap(A_CNT, NOW + 24, 1);
	}
	swap(V32(sh), V32(sh + 8), V32(sh + 4));
	swap(V32(sh + 16), V32(sh + 24), V32(sh + 20));
	if (back) {
		swap(A_WIN2, NOW, 11);
		swap(A_DISP + 2, NOW + 22, 1);
		swap(A_CNT, NOW + 24, 1);
	}
}

/* One strip's registers, and what the game says of the next */
static void strip(u32 at) {
	V16(A_AT) = at;
	((Fn) V32(A_STRIP))();
	u32 to = V16(A_AT);
	V16(STRIP) = at;
	V16(STRIP + 2) = to;
	V16(STRIP + 4) = to == at ? 255 : V16(0x04000004) >> 8;
}

void line14(void);
void between(void);
/* what the next line's interrupt is: another strip over line 14, or line 14 */
static void next(void) {
	u32 y = V16(STRIP + 4), st = V16(0x04000004) & 0xFF;
	bool more = y < 14;
	V32(A_VEC + 8) = more ? (u32) between : (u32) line14;
	V16(0x04000004) = st | (more ? y : 14) << 8 | 0x20;
	V16(0x04000200) |= 4; /* (the last strip turns the interrupt off) */
}
void between(void) {
	bool last = V16(STRIP + 4) == 13;
	strip(V16(STRIP + 2));
	if (!last) {
		next();
		return;
	}
	/* (too late to ask for line 14) */
	while (V16(0x04000006) < 14);
	V16(0x04000200) |= 4;
	line14();
}

/* A large turning sprite low on the screen goes past line 255 and round to the top. Those wait until line 32 */
static void round(u32 w, volatile u16* o) {
	u32 n = V16(ROUND), y = w & 0xFF;
	if ((w & 0x300) != 0x300 || w >> 30 != 3 || (w >> 14 & 3) == 1 || y <= 128 || y >= 160 || n > 3) return;
	V16(ROUND + 2 + n * 4) = (u32) o;
	V16(ROUND + 4 + n * 4) = w;
	V16(ROUND) = n + 1;
	*o = 0x200;
}
static void hblank(void) {
	while (V16(0x04000004) & 2);
	while (!(V16(0x04000004) & 2));
}
void back(void) {
	/* (sprites can be written in the blanking after a line with this on) */
	hblank();
	u16 d = V16(0x04000000);
	V16(0x04000000) = d | 0x20;
	hblank();
	for (u32 n = V16(ROUND), a = ROUND + 2; n; --n, a += 4) V16(0x07000000 | V16(a)) = V16(a + 2);
	V16(0x04000000) = d;
	V16(ROUND) = 0;
}
void line32(void) {
	V16(0x04000200) &= ~4;
	back();
}

/* line 14: the last line's entry on its own, so DMA 0 is free by the time the game takes it; then the game's own
 * switch to the scene, as it was */
void line14(void) {
	u32 c = V32(LAST + 4);
	if (c) {
		V16(0x040000BA) = 0;
		V32(0x040000B0) = V32(LAST);
		V32(0x040000B8) = c;
	}
	/* line 15 is the last of these, but the switch sets it as the scene's own registers have it: they have what the
	 * table's line would, while it does */
	swaps(false);
	/* (it does the strips from here on itself; but one that starts right here it would start early) */
	bool strips = V32(A_STRIP) == A_STRIPS;
	u32 y = V16(STRIP + 4);
	if (strips) V16(A_AT) = V16(STRIP + (y <= 14 ? 2 : 0));
	((Fn) (A_LINE14))();
	swaps(true);
	V16(0x04000000) = V16(A_DISP + 2); /* (it leaves it, where the HUD's is the same) */
	if (V32(BACK + 8)) {
		V32(0x040000B0) = V32(BACK);
		V32(0x040000B4) = V32(BACK + 4);
		V32(0x040000B8) = V32(BACK + 8);
	}
	if (strips && y > 14 && y < 19) {
		while (V16(0x04000006) < y);
		strip(V16(STRIP + 2));
		V16(0x04000202) = 4; /* (its own interrupt has been waiting) */
	}
	if (V16(ROUND)) {
		if (V16(0x04000200) & 4) back(); /* (the game has another line to wait for) */
		else {
			V32(A_VEC + 8) = (u32) line32;
			V16(0x04000004) = (V16(0x04000004) & 0xFF) | 32 << 8 | 0x20;
			V16(0x04000202) = 4;
			V16(0x04000200) |= 4;
		}
	}
	for (u32 i = 0; i < 2; ++i) {
		u32 h = SEEN + i * 16, e = A_DMA + i * 12, src = V32(e), n = (V32(e + 8) & 0xFFFF) << (V32(e + 8) >> 26 & 1), k;
		V32(h + 4) = V32(h);
		V32(h) = src;
		for (k = 0; k < 2 && k < n; ++k) {
			u16 t = V16(src + (n + k) * 2);
			V16(h + 12 + k * 2) = t - V16(h + 8 + k * 2);
			V16(h + 8 + k * 2) = t;
		}
	}
}

/* Moon 2's carrier: its picture ends flat under the HUD. Its two halves' and two wings' first row of tiles again, mirrored
 * and then as it is, over it; as the last sprites, so behind the others */
static void carrier(u32 w, u32 tile) {
	u32 y = w & 255, t = tile & 0x3FF, form = w & 0xC000FF00;
	if (!y || y > 16 || !((t == 0x80 && form == 0xC0008000) || (t == 0x40 && form == 0x80000000))) return;
	volatile u32* o = (volatile u32*) 0x070003F8;
	for (u32 k = 1; k < 3; ++k) {
		while (o > (volatile u32*) 0x07000100 && (*o & 0x300) != 0x200) o -= 2;
		if (o == (volatile u32*) 0x07000100) return;
		/* (32 by 8) */
		*o = ((y - 8 * k) & 255) | 0x40004000 | (w & 0x11FF0000) | (k == 1 ? 0x20000000 : 0);
		*(volatile u16*) (o + 1) = tile;
		o -= 2;
	}
}

/* line 200: the scene's registers for the lines the HUD had */
static __attribute__((used, noinline)) void scene_c(void) {
	u32 ix = V16(A_SPLIT + 12), b;
	u32 p = A_SCROLL + ix * 48;
	u16 hudDisp = V16(A_DISP), disp = V16(A_DISP + 2), cnt = V16(A_CNT);
	/* the sprites the HUD's icons stand in for */
	if (V8(A_OAMN)) dma3(A_OAM + (ix << 11), 0x07000000, 0x84000000 | ((u32) V8(A_OAMN) * 2));
	/* the HUD's own sprites are the scene's too: the weapons, small and large, and the flash as one is taken. Always at the
	 * same three places */
	bool city = V16(A_AREA) == 0x200;
	V16(ROUND) = 0;
	for (volatile u32* o = (volatile u32*) 0x07000000; o < (volatile u32*) 0x07000400; o += 2) {
		u32 w = *o, at = w & 0xFF8FFFFF, x = w >> 20 & 7;
		if ((w & 0x300) == 0x200) continue;
		if ((at == 0x40080000 || at == 0x000C0004) && x >= 3 && x <= 5) *o = 0x200;
		if (city) carrier(w, o[1]);
		round(w, (volatile u16*) o);
	}
	V32(A_STATE + 0x14) = V8(A_OAMR + 1 + ix * 2);
	dma3(A_WIN2, 0x04000040, 0x8000000B);
	/* (as they are now, for line 14 too: the game may be working out the next while the first lines are drawn) */
	for (b = 0; b < 11; ++b) V16(NOW + b * 2) = V16(A_WIN2 + b * 2);
	V16(NOW + 22) = disp, V16(NOW + 24) = cnt;
	/* windows made to start under the HUD */
	for (b = 0; b < 2; ++b) {
		u16 v = V16(A_WIN2 + 4 + b * 2);
		if ((v >> 8) >= 14 && (v >> 8) <= 16) V16(0x04000044 + b * 2) = v & 0xFF;
	}
	/* a scene with nothing of its own on the HUD's layer */
	if (!((cnt ^ V16(A_HUDCNT)) & 0x1F0C)) disp &= ~0x100;
	V16(0x04000000) = disp;
	V16(0x04000008) = cnt;
	V32(0x04000010) = V32(p);
	/* the affine layers' start */
	if (disp & 7) {
		for (b = 0; b < 2; ++b) {
			u32 q = p + 0x10 + b * 16, r = 0x04000028 + b * 16;
			/* a text mode's lines don't move it on; and a layer the HUD's lines have off shows, and moves on, three
			 * lines after it's turned on */
			u32 n = !(hudDisp & (0x400 << b)) ? 18 : (hudDisp & 7) ? 0 : 15;
			V32(r) = V32(q + 8) - n * *(volatile s16*) (q + 2);
			V32(r + 4) = V32(q + 12) - n * *(volatile s16*) (q + 6);
		}
	}
	V32(0x040000B8) = 0;
	V32(LAST + 4) = V32(BACK + 8) = 0;
	bool busy = top(1, p, true);
	busy |= top(0, p, !busy);
	rooms(p, !busy);
	/* the strips the scene is in, each with its own speed (clouds, hills): the first one here */
	V16(STRIP + 4) = 255;
	u16 at = V16(A_AT);
	if (V8(A_CHAIN + ix) <= 17) {
		strip(at);
		if (V32(A_STRIP) != A_STRIPS) V16(STRIP + 4) = 255;
	}
	V16(A_AT) = at;
	next();
}

/* (on a stack of its own, as the game's interrupts have 160 bytes) */
__attribute__((naked)) void scene(void) {
	__asm__("mov r1, sp\n ldr r0, =0x0203FF40\n mov sp, r0\n push {r1, lr}\n bl scene_c\n pop {r0, r1}\n mov sp, r0\n bx r1\n .pool");
}

/* the end of the VBlank handler: what the next VCount interrupt is */
void vblank(void) {
	u32 st = V16(A_STAT), fn = V32(A_NEXT);
	if (fn == A_LINE12 && V16(A_SPLIT + 10) == 14) {
		st = (st & 0xFF) | EARLY << 8;
		fn = (u32) scene;
	}
	V16(0x04000004) = st;
	V32(A_VEC + 8) = fn;
}
