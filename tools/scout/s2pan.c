/* Spyro 2: Season of Flame: a map from a copy whose camera is steered (experiment).
 *   s2pan ROM STATE OUT.png STEP [CALLS]  (USA and Europe; built as spyropan.c)
 * The camera: *(*0x030026B8): +0x18 / +0x1C its place (<< 8), +0x20 / +0x24
 * the area's size. 0x08004770 (cam, dx, dy) moves it and the layers by a
 * delta (<< 8), drawing a tile column or row as each layer crosses one: STEP
 * 8 at most. The follow's call to it is sent to a few instructions in EWRAM
 * that call it CALLS times a frame (see s2_worker in src/profiles.c). A first
 * try put them in ROM zeros (maybe tiles) and took the step from the camera's
 * +0x30 / +0x34 (read as a jump by something else: a crash). */
#include <stdio.h>
#include <stdlib.h>
#include "emu.h"
bool write_png(const char* path, const uint32_t* px, int w, int h, int stride);
static Emu e;
int main(int argc, char** argv) {
	if (argc < 5) return 2;
	if (!emu_open(&e, argv[1], NULL, false)) return 1;
	if (!emu_state_load_file(&e, argv[2])) return 1;
	int step = atoi(argv[4]);
	emu_frame(&e, 0);
	uint32_t c = 0x03004BDC;
	/* a trampoline in EWRAM's unused top: calls the mover MB[2] times with MB[0] / MB[1] */
	int eu = e.gameCode[3] == 'P';
	uint32_t T = 0x0203FF00, site = eu ? 0x0804F0B8 : 0x0804EF1C, mover = eu ? 0x080047A0 : 0x08004770, dead = eu ? 0x0804F06A : 0x0804EECE;
	const uint32_t MB = 0x0203FFF0;
	static const uint16_t tr[] = { 0xB570, 0x4640, 0x6800, 0x1C05, 0x4C08, 0x68A6, 0x2E00, 0xD007, 0x1C28, 0x6821, 0x6862, 0x4B06,
	                               0xF000, 0xF806, 0x3E01, 0xE7F5, 0xBC70, 0xBC01, 0x3001, 0x4700, 0x4718, 0x0000 };
	for (int i = 0; i < 22; ++i) emu_write16(&e, T + 2 * i, tr[i]);
	emu_write32(&e, T + 0x2C, MB);
	emu_write32(&e, T + 0x30, mover | 1);
	static const uint16_t cs[] = { 0x2381, 0x049B, 0x3BFF, 0x46FE, 0x4718, 0x46C0 };
	for (int i = 0; i < 6; ++i) emu_write16(&e, site + 2 * i, cs[i]);
	emu_write16(&e, dead, 0x46C0);
	c = emu_read32(&e, emu_read32(&e, eu ? 0x030026C8 : 0x030026B8));
	fprintf(stderr, "cam %08X\n", c);
	int n = argc > 5 ? atoi(argv[5]) : 1;
	int W = emu_read32(&e, c + 0x20), H = emu_read32(&e, c + 0x24);
	fprintf(stderr, "area %dx%d\n", W, H);
	uint32_t* pic = calloc((size_t) W * H, 4);
	void* st = malloc(emu_state_size(&e));
	int row = 0; long frames = 0;
	for (int y = 0;; y += 160, ++row) {
		if (y > H - 161) y = H - 161;
		int nx = (W - 241 + 239) / 240 + 1;
		for (int i = 0; i < nx; ++i) {
			int x = (row & 1 ? nx - 1 - i : i) * 240;
			if (x > W - 241) x = W - 241;
			for (int f = 0; f < 400; ++f) {
				int cx = (int32_t) emu_read32(&e, c + 0x18) >> 8, cy = (int32_t) emu_read32(&e, c + 0x1C) >> 8;
				if (cx == x && cy == y) break;
				int dx = x - cx, dy = y - cy, k = n;
				int mx = (abs(dx) + step - 1) / step, my = (abs(dy) + step - 1) / step, m = mx > my ? mx : my;
				if (m < k) k = m;
				dx = dx / k; dy = dy / k;
				if (dx > step) dx = step; if (dx < -step) dx = -step; if (dy > step) dy = step; if (dy < -step) dy = -step;
				emu_write32(&e, MB, (uint32_t) (dx << 8)); emu_write32(&e, MB + 4, (uint32_t) (dy << 8)); emu_write32(&e, MB + 8, k);
				emu_frame_blind(&e, 0); ++frames;
				if (frames < 6 || getenv("V")) fprintf(stderr, "f%ld want %d,%d at %d,%d d %d,%d k %d\n", frames, x, y, cx, cy, dx, dy, k);
			}
			emu_write32(&e, MB + 8, 0);
			for (int i = 0; i < 2; ++i) emu_frame_blind(&e, 0);
			int ax = (int32_t) emu_read32(&e, c + 0x18) >> 8, ay = (int32_t) emu_read32(&e, c + 0x1C) >> 8;
			if (ax != x || ay != y) fprintf(stderr, "asked %d,%d got %d,%d\n", x, y, ax, ay);
			emu_state_save(&e, st); emu_layers(&e, 0x0F); emu_state_load(&e, st); emu_frame(&e, 0);
			for (int r = 0; r < 160; ++r) for (int q = 0; q < 240; ++q) {
				int px = ax + q, py = ay + r;
				if (px >= 0 && px < W && py >= 0 && py < H) pic[py * W + px] = emu_fb(&e)[r * 240 + q];
			}
			emu_layers(&e, 0x1F); emu_state_load(&e, st);
		}
		if (y == H - 161) break;
	}
	fprintf(stderr, "frames %ld\n", frames);
	write_png(argv[3], pic, W, H, W);
	return 0;
}
