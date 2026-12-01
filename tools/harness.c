/* Headless scripted runner used for development and regression tests.
 *
 * usage: harness ROM OUTDIR [SCRIPT]   (script read from stdin if omitted)
 *
 * Script commands (one per line, '#' comments):
 *   hold KEYS N          hold KEYS for N frames (KEYS: A+B+START..., or '-')
 *   wait N               run N frames with no input
 *   tap KEYS [COUNT]     press KEYS 3 frames then release 9 frames, COUNT times
 *   shot NAME            write OUTDIR/NAME.png
 *   seq NAME N STEP      N shots STEP frames apart (no input) NAME_00.png...
 *   save NAME / load NAME   savestate to/from OUTDIR/NAME.ss (or NAME itself, if it has a '/')
 *   map NAME             run shadow map capture, write OUTDIR/NAME.png
 *   peek ADDR LEN        hex dump memory
 *   watch ADDR LEN       record bytes; 'diff' prints addresses that changed
 *   diff
 *   poke ADDR LEN VAL    write VAL (little-endian, LEN bytes)
 *   layershot NAME       per-layer renders of the next frame (transparent = magenta)
 *   dumpram NAME         write EWRAM+IWRAM to OUTDIR/NAME.ram
 */
#include "../src/emu.h"
#include "../src/mapcap.h"
#include "../src/profiles.h"
#include "../src/logo.h"

#ifndef GBADS_ARMGBA
#include <mgba/flags.h>
#include <mgba/core/core.h>
#endif

#include <ctype.h>
#include <stdio.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>

static Emu emu;
static const char* outdir;
static uint32_t frameNo;

static uint32_t parse_keys(const char* s) {
	uint32_t k = 0;
	char buf[128];
	strncpy(buf, s, sizeof(buf) - 1);
	buf[sizeof(buf) - 1] = 0;
	for (char* t = strtok(buf, "+"); t; t = strtok(NULL, "+")) {
		if (!strcmp(t, "A")) k |= K_A;
		else if (!strcmp(t, "B")) k |= K_B;
		else if (!strcmp(t, "SELECT") || !strcmp(t, "SEL")) k |= K_SELECT;
		else if (!strcmp(t, "START")) k |= K_START;
		else if (!strcmp(t, "RIGHT")) k |= K_RIGHT;
		else if (!strcmp(t, "LEFT")) k |= K_LEFT;
		else if (!strcmp(t, "UP")) k |= K_UP;
		else if (!strcmp(t, "DOWN")) k |= K_DOWN;
		else if (!strcmp(t, "R")) k |= K_R;
		else if (!strcmp(t, "L")) k |= K_L;
		else if (!strcmp(t, "-")) ;
		else fprintf(stderr, "unknown key %s\n", t);
	}
	return k;
}

/* GBADS_AUDIO_HASH=1 (needs GBADS_THREADED_VIDEO, which opens the core with sound): every frame's samples go into a hash
 * that `save` writes to NAME.audio, so two builds can be compared on the sound they make */
static bool audioHashOn;
static uint64_t audioHash = 1469598103934665603ull;
static uint64_t audioFrames;

static void audio_drain(void) {
	static int16_t buf[2 * 2048];
	size_t n;
	while ((n = emu_audio_read(&emu, buf, 2048)) > 0) {
		const uint8_t* b = (const uint8_t*) buf;
		for (size_t i = 0; i < n * 2 * sizeof(int16_t); ++i) {
			audioHash = (audioHash ^ b[i]) * 1099511628211ull;
		}
		audioFrames += n;
	}
}

static void run(uint32_t keys, int n) {
	for (int i = 0; i < n; ++i) {
		emu_frame(&emu, keys);
		++frameNo;
		if (audioHashOn) audio_drain();
	}
}

static uint32_t* hudBuf; /* split's picture */

static void shot(const char* name) {
	char path[512];
	snprintf(path, sizeof(path), "%s/%s.png", outdir, name);
	write_png(path, emu.fb, GBA_W, GBA_H, GBA_W);
}

static uint8_t watchBuf[0x40000];
static uint32_t watchAddr, watchLen;

int main(int argc, char** argv) {
	if (argc < 3) {
		fprintf(stderr, "usage: %s ROM OUTDIR [SCRIPT]\n", argv[0]);
		return 1;
	}
	outdir = argv[2];
	mkdir(outdir, 0755); /* (a folder that isn't there yet: made, rather than every write failing; a dumpram crashed on it) */
	FILE* in = argc > 3 ? fopen(argv[3], "r") : stdin;
	if (!in) {
		perror("script");
		return 1;
	}
	/* GBADS_THREADED_VIDEO=1: the picture drawn on mGBA's thread, as on the 3DS (opened as the game, with sound) */
	bool threaded = getenv("GBADS_THREADED_VIDEO") != NULL;
	audioHashOn = threaded && getenv("GBADS_AUDIO_HASH") != NULL;
	emu_threaded_video(threaded);
	emu_idle_loops(getenv("GBADS_IDLE_LOOPS")); /* remove (the default), detect, ignore or known */
	/* HARNESS_SAVE=path: a battery save to run with (the file is written to as the game saves) */
	emu_gbp = getenv("HARNESS_GBP") != NULL; /* as Settings > Controls > Game Boy Player (issue #85; with GBADS_HARNESS_RUMBLE, which makes this copy the live one) */
	if (getenv("HARNESS_BIOS")) snprintf(emu_bios_path, sizeof(emu_bios_path), "%s", getenv("HARNESS_BIOS")); /* a BIOS file, as Settings > GBA BIOS (issue #78) */
	if (!emu_open(&emu, argv[1], getenv("HARNESS_SAVE"), threaded)) {
		return 1;
	}
	fprintf(stderr, "game code %s\n", emu.gameCode);
	profile_set_rom(emu.gameCode, emu.romCrc); /* (a known mod's own profile, as the app has it) */
	/* the profile's ROM patches, as the app applies them (HUD split games) */
	if (profile_patch_rom(profile_find(emu.gameCode), &emu)) fprintf(stderr, "ROM patched\n");
	MapCapture* mc = mapcap_create(argv[1], emu.gameCode, getenv("FULLMAP") == NULL);

	char line[2048];
	while (fgets(line, sizeof(line), in)) {
		char* p = line;
		while (isspace((unsigned char) *p)) ++p;
		if (!*p || *p == '#') continue;
		char cmd[32] = "", a1[256] = "", a2[1400] = "", a3[64] = "";
		sscanf(p, "%31s %255s %1399s %63s", cmd, a1, a2, a3);
		if (!strcmp(cmd, "hold")) {
			run(parse_keys(a1), atoi(a2));
		} else if (!strcmp(cmd, "gyro")) { /* gyro COUNTS: the cartridge's gyro reads this many counts from rest (WarioWare: Twisted!) */
			emu_set_gyro(&emu, (int32_t) ((int64_t) atoi(a1) * (1 << 21)));
		} else if (!strcmp(cmd, "wait")) {
			run(0, atoi(a1));
		} else if (!strcmp(cmd, "tap")) {
			int c = a2[0] ? atoi(a2) : 1;
			uint32_t k = parse_keys(a1);
			for (int i = 0; i < c; ++i) {
				run(k, 3);
				run(0, 9);
			}
		} else if (!strcmp(cmd, "shot")) {
			shot(a1);
		} else if (!strcmp(cmd, "split")) {
			/* split BGMASK PRIO (on) / split off: the HUD split (emu_hud_split) */
			static uint32_t hud[GBA_W * GBA_H];
			if (!strcmp(a1, "off")) emu_hud_split(&emu, false, 0, NULL, 0, hud);
			else {
				/* sprites of priority PRIO */
				SpriteRule r = { -512, -256, 511, 255, 0, 1023, atoi(a2) };
				emu_hud_split(&emu, true, strtoul(a1, NULL, 0), &r, 1, hud);
			}
			hudBuf = hud;
		} else if (!strcmp(cmd, "hudshot")) {
			/* the HUD split's picture */
			char path[512];
			snprintf(path, sizeof(path), "%s/%s.png", outdir, a1);
			if (hudBuf) write_png(path, hudBuf, GBA_W, GBA_H, GBA_W);
		} else if (!strcmp(cmd, "seq")) {
			int n = atoi(a2), step = atoi(a3);
			for (int i = 0; i < n; ++i) {
				char name[300];
				snprintf(name, sizeof(name), "%s_%02d", a1, i);
				shot(name);
				run(0, step);
			}
		} else if (!strcmp(cmd, "save") || !strcmp(cmd, "load")) {
			char path[512];
			/* (a path with a '/' as it is: a bug report's states) */
			if (strchr(a1, '/')) snprintf(path, sizeof(path), "%s", a1);
			else snprintf(path, sizeof(path), "%s/%s.ss", outdir, a1);
			bool ok = cmd[0] == 's' ? emu_state_save_file(&emu, path) : emu_state_load_file(&emu, path);
			if (audioHashOn && cmd[0] == 's' && !strchr(a1, '/')) {
				snprintf(path, sizeof(path), "%s/%s.audio", outdir, a1);
				FILE* af = fopen(path, "w");
				if (af) {
					fprintf(af, "%016llx %llu %u\n", (unsigned long long) audioHash, (unsigned long long) audioFrames, emu_audio_rate(&emu));
					fclose(af);
				}
			}
			if (!ok) fprintf(stderr, "%s %s failed\n", cmd, path);
		} else if (!strcmp(cmd, "map")) {
			if (!mc) {
				fprintf(stderr, "no map profile for %s\n", emu.gameCode);
				continue;
			}
			MapResult r = mapcap_capture_sync(mc, &emu);
			fprintf(stderr, "map capture: %s\n", r.ok ? "ok" : r.why);
			if (r.ok) {
				char path[512];
				snprintf(path, sizeof(path), "%s/%s.png", outdir, a1);
				write_png(path, r.pixels, r.w, r.h, r.w);
				for (int i = 1; i < r.nFrames; ++i) {
					snprintf(path, sizeof(path), "%s/%s_f%02d.png", outdir, a1, i);
					write_png(path, r.frames[i], r.w, r.h, r.w);
				}
				fprintf(stderr, "map frames: %d\n", r.nFrames);
			}
		} else if (!strcmp(cmd, "peek")) {
			uint32_t addr = strtoul(a1, NULL, 0), len = strtoul(a2, NULL, 0);
			for (uint32_t i = 0; i < len; ++i) {
				if (i % 16 == 0) printf("%s%08X:", i ? "\n" : "", addr + i);
				printf(" %02X", emu_read8(&emu, addr + i));
			}
			printf("\n");
		} else if (!strcmp(cmd, "rumble")) {
			/* the motor's level now (GBADS_HARNESS_RUMBLE=1 gives the harness's game one; issue #83) */
			printf("RUMBLE %.2f\n", emu_rumble_level(&emu));
		} else if (!strcmp(cmd, "io")) {
			/* I/O registers as the renderer sees them: io OFFSET COUNT (16-bit) */
			uint32_t off = strtoul(a1, NULL, 0), n = strtoul(a2, NULL, 0);
			printf("IO %03X:", off);
			for (uint32_t i = 0; i < n; ++i) printf(" %04X", emu_io16(&emu, off + i * 2));
			printf("\n");
		} else if (!strcmp(cmd, "poke")) {
			uint32_t addr = strtoul(a1, NULL, 0), len = strtoul(a2, NULL, 0), val = strtoul(a3, NULL, 0);
			/* (little-endian: len bytes of val) */
			for (uint32_t i = 0; i < len; ++i) emu_write8(&emu, addr + i, i < 4 ? (val >> (8 * i)) & 0xFF : 0);
		} else if (!strcmp(cmd, "pokes")) {
			/* pokes ADDR HEXBYTES: write a run of bytes given as hex digits
			 * (a party of Pokemon is 600 of them) */
			uint32_t addr = strtoul(a1, NULL, 0);
			for (const char* h = a2; h[0] && h[1]; h += 2) {
				char b[3] = { h[0], h[1], 0 };
				emu_write8(&emu, addr++, (uint8_t) strtoul(b, NULL, 16));
			}
		} else if (!strcmp(cmd, "logo")) {
			char path[512];
			snprintf(path, sizeof(path), "%s/%s.png", outdir, a1);
			bool ok = logo_extract(argv[1], emu.gameCode, path);
			fprintf(stderr, "%s: %s\n", cmd, ok ? "ok" : "failed");
		} else if (!strcmp(cmd, "layershot")) {
			/* For each layer (bg0-3, obj) alone: render the next frame twice with
			 * different backdrop colours; pixels that differ are transparent
			 * (written as magenta). Also writes NAME_all for reference. */
			size_t sz = emu_state_size(&emu);
			void* st = malloc(sz);
			emu_state_save(&emu, st);
			static uint32_t a[GBA_W * GBA_H], b[GBA_W * GBA_H];
			/* b = backdrop only (all layers off) */
			emu_state_load(&emu, st);
			emu_layers(&emu, 0);
			emu_frame(&emu, 0);
			memcpy(b, emu.fb, sizeof(b));
			for (int L = -1; L < 5; ++L) {
				emu_state_load(&emu, st);
				emu_layers(&emu, L < 0 ? 0x1F : 1u << L);
				emu_frame(&emu, 0);
				memcpy(a, emu.fb, sizeof(a));
				if (L >= 0) {
					for (int i = 0; i < GBA_W * GBA_H; ++i) {
						if (a[i] == b[i]) a[i] = 0xFFFF00FF;
					}
				}
				char path[512];
				if (L < 0) snprintf(path, sizeof(path), "%s/%s_all.png", outdir, a1);
				else snprintf(path, sizeof(path), "%s/%s_L%d.png", outdir, a1, L);
				write_png(path, a, GBA_W, GBA_H, GBA_W);
			}
			emu_layers(&emu, 0x1F);
			emu_state_load(&emu, st);
			free(st);
		} else if (!strcmp(cmd, "dumpram")) {
			/* EWRAM (256K) followed by IWRAM (32K) */
			char path[512];
			snprintf(path, sizeof(path), "%s/%s.ram", outdir, a1);
			FILE* f = fopen(path, "wb");
			for (uint32_t i = 0; i < 0x40000; ++i) fputc(emu_read8(&emu, 0x02000000 + i), f);
			for (uint32_t i = 0; i < 0x8000; ++i) fputc(emu_read8(&emu, 0x03000000 + i), f);
			fclose(f);
		} else if (!strcmp(cmd, "watch")) {
			watchAddr = strtoul(a1, NULL, 0);
			watchLen = strtoul(a2, NULL, 0);
			if (watchLen > sizeof(watchBuf)) watchLen = sizeof(watchBuf);
			for (uint32_t i = 0; i < watchLen; ++i) watchBuf[i] = emu_read8(&emu, watchAddr + i);
		} else if (!strcmp(cmd, "diff")) {
			int shown = 0;
			for (uint32_t i = 0; i < watchLen && shown < 200; ++i) {
				uint8_t v = emu_read8(&emu, watchAddr + i);
				if (v != watchBuf[i]) {
					printf("%08X: %02X -> %02X\n", watchAddr + i, watchBuf[i], v);
					++shown;
				}
			}
		} else {
			fprintf(stderr, "unknown command %s\n", cmd);
		}
	}
	fprintf(stderr, "ran %u frames\n", frameNo);
	mapcap_destroy(mc);
	emu_close(&emu);
	return 0;
}
