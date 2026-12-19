/* Season of Ice's Sparx levels: a map from a copy whose camera is steered (experiment).
 *   sparxpan ROM STATE OUT.png W H (USA; built as spyropan.c). The camera
 * stepped 128 px a frame at most: the game scrolls a level at most 255. */
#include <stdio.h>
#include <stdlib.h>
#include "emu.h"
bool write_png(const char* path, const uint32_t* px, int w, int h, int stride);
static Emu e;
int main(int argc, char** argv) {
	if (argc < 6) return 2;
	if (!emu_open(&e, argv[1], NULL, false)) return 1;
	if (!emu_state_load_file(&e, argv[2])) return 1;
	int LW = atoi(argv[4]), LH = atoi(argv[5]);
	emu_frame(&e, 0);
	emu_write16(&e, 0x08045930, 0x46C0);
	emu_write16(&e, 0x0804594E, 0x46C0);
	uint32_t s = emu_read32(&e, 0x03002134);
	fprintf(stderr, "struct %08X max %d,%d\n", s, emu_read32(&e, s) >> 16, emu_read32(&e, s + 4) >> 16);
	uint32_t* pic = calloc((size_t) LW * LH, 4);
	size_t sz = emu_state_size(&e); void* st = malloc(sz);
	for (int y = 0;; y += 160) {
		if (y > LH - 160) y = LH - 160;
		for (int x = 0;; x += 240) {
			if (x > LW - 240) x = LW - 240;
			for (int f = 0; f < 200; ++f) {
				int cx = emu_read16(&e, s + 0x48), cy = emu_read16(&e, s + 0x4A);
				if (cx == x && cy == y) break;
				int dx = x - cx, dy = y - cy;
				if (dx > 128) dx = 128; if (dx < -128) dx = -128; if (dy > 128) dy = 128; if (dy < -128) dy = -128;
				emu_write32(&e, s + 0x4C, cx + dx); emu_write32(&e, s + 0x50, cy + dy);
				emu_frame_blind(&e, 0);
			}
			for (int i = 0; i < 2; ++i) emu_frame_blind(&e, 0);
			int ax = emu_read16(&e, s + 0x48), ay = emu_read16(&e, s + 0x4A);
			emu_state_save(&e, st); emu_layers(&e, 0x0F); emu_state_load(&e, st); emu_frame(&e, 0);
			if (ax != x || ay != y) fprintf(stderr, "asked %d,%d got %d,%d\n", x, y, ax, ay);
			for (int r = 0; r < 160; ++r) for (int c = 0; c < 240; ++c) {
				int px = ax + c, py = ay + r;
				if (px >= 0 && px < LW && py >= 0 && py < LH) pic[py * LW + px] = emu_fb(&e)[r * 240 + c];
			}
			emu_layers(&e, 0x1F); emu_state_load(&e, st);
			if (x == LW - 240) break;
		}
		if (y == LH - 160) break;
	}
	write_png(argv[3], pic, LW, LH, LW);
	return 0;
}
