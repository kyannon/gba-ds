/* Spyro: Season of Ice: a map from a copy whose camera is steered (experiment).
 *   spyropan ROM STATE OUT.png LAYERS (USA only so far)
 * Build like wwatch.c (docs/PINBALL.md), with src/patch.c, src/trace.c and
 * third_party/rzstd/src/*.c (-Ithird_party/rzstd/include).
 * Camera object: pointer at 0x03001C14; +0x14/+0x18 its place (pixels << 10),
 * +0x20.. its target, copied over it by the stm at 0x0801874C (NOPed here);
 * +0x34/+0x36 the level's width and height in pixels. */
#include <stdio.h>
#include <stdlib.h>
#include "emu.h"
bool write_png(const char* path, const uint32_t* px, int w, int h, int stride);
static Emu e;
static uint32_t cam;
static int cx(void) { return (int32_t) emu_read32(&e, cam + 0x14) >> 10; }
static int cy(void) { return (int32_t) emu_read32(&e, cam + 0x18) >> 10; }
static void go(int x, int y) {
	for (int f = 0; f < 2000; ++f) {
		int ax = cx(), ay = cy();
		if (ax == x && ay == y) break;
		int dx = x - ax, dy = y - ay, s = 8;
		if (dx > s) dx = s; if (dx < -s) dx = -s; if (dy > s) dy = s; if (dy < -s) dy = -s;
		emu_write32(&e, cam + 0x14, (uint32_t) (ax + dx) << 10);
		emu_write32(&e, cam + 0x18, (uint32_t) (ay + dy) << 10);
		emu_frame(&e, 0);
	}
}
int main(int argc, char** argv) {
	if (argc < 5) return 2;
	if (!emu_open(&e, argv[1], NULL, false)) return 1;
	if (!emu_state_load_file(&e, argv[2])) return 1;
	int layers = (int) strtol(argv[4], 0, 0);
	emu_frame(&e, 0);
	emu_write16(&e, 0x0801874C, 0x46C0);
	cam = emu_read32(&e, 0x03001C14);
	int LW = emu_read16(&e, cam + 0x34), LH = emu_read16(&e, cam + 0x36);
	int x1 = LW - 240, y1 = LH - 160;
	fprintf(stderr, "cam obj %08X level %dx%d now %d,%d\n", cam, LW, LH, cx(), cy());
	uint32_t* pic = calloc((size_t) LW * LH, 4);
	size_t sz = emu_state_size(&e); void* st = malloc(sz);
	int stops = 0;
	for (int y = 0;; y += 160) {
		if (y > y1) y = y1;
		for (int x = 0;; x += 240) {
			if (x > x1) x = x1;
			go(x, y);
			for (int i = 0; i < 4; ++i) emu_frame(&e, 0);
			int ax = cx(), ay = cy();
			emu_state_save(&e, st);
			emu_layers(&e, layers);
			emu_state_load(&e, st);
			emu_frame(&e, 0);
			for (int r = 0; r < 160; ++r) for (int c = 0; c < 240; ++c) {
				int px = ax + c, py = ay + r;
				if (px >= 0 && px < LW && py >= 0 && py < LH) pic[py * LW + px] = emu_fb(&e)[r * 240 + c];
			}
			emu_layers(&e, 0x1F);
			emu_state_load(&e, st);
			++stops;
			if (x == x1) break;
		}
		if (y == y1) break;
	}
	fprintf(stderr, "%d stops\n", stops);
	write_png(argv[3], pic, LW, LH, LW);
	return 0;
}
