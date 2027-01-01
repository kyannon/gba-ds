/* WarioWare: Twisted! (docs/games/warioware-twisted.md, WWT-1 to WWT-10): the cartridge's gyro, the
 * dial that stands in for it on the touchscreen, and the wheel the second screen turns with the
 * dial. Included by game.c (after the quick bar's canvas helpers, cv_*, and the toggle button),
 * so it is one translation unit with it and adds nothing to the build lists.
 *
 * Gyro mode (every start): the device's gyro sensor is what the game reads; the second screen is
 * the logo with a Touch! button. Touch mode: a finger dragged round the wheel's centre turns a dial,
 * one for one, and it stays where it's left,
 * and what the game reads is how fast the dial's angle changes (the cartridge's gyro reads a turning
 * speed; the game adds it up), so the game's own angle follows the dial's. The second screen shows
 * the game's main menu wheel, taken once from a hidden copy of the game, turned to the dial's angle;
 * a Gyro! button goes back, with a Pause button in the other corner.
 *
 * A tilt cartridge (tiltDial: Yoshi Topsy-Turvy, YTT-2 to YTT-8) has the same two modes, named Tilt and
 * Touch: the cartridge reads which way gravity pulls, so the game is given the console's angle itself
 * (x = G sin, y = G cos, in the sensor's counts), from the left stick and L / R in Tilt mode (L and R together a flick, the top
 * edge lifted for a few frames) and from the dial in Touch mode, about the screen's centre. The second
 * screen is the logo on white turned to that angle in both; there's no wheel, and the buttons read Touch,
 * Tilt and Menu. */

/* (the web build has no sensors, and no <unistd.h> here: Touch mode only) */
#ifndef __wasi__
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#define WW_SENSORS 1
#if SDL_VERSION_ATLEAST(2, 0, 9)
#define WW_SDL_SENSOR 1
#endif
#endif
#ifndef WW_SDL_SENSOR
#define WW_SDL_SENSOR 0
#endif
#ifndef WW_SENSORS
#define WW_SENSORS 0
#endif

#define WW_FPS 59.7275f
/* mGBA's gyro value is 2^21 to a count of the cartridge's 12-bit sample; RetroArch's mGBA core gives
 * 5.5e8 to a radian a second, which is 4.58 counts to a degree a second (WWT-6) */
#define WW_COUNTS_PER_DEG_S 4.577f
#define WW_MAX_COUNTS 1000
#define WW_VMAX_DEG_S 200.0f  /* the quickest the game's angle turns: what the cartridge's sample can carry (WWT-6) */
#define WW_MAX_DEG 180.0f
#define WW_DISC_R 34.0f       /* the pink circle the console sits on: a tap within it turns the dial upright (WWT-5) */
#define WW_TAP_MOVE 4.0f      /* a tap moves less than this many GBA pixels... */
#define WW_TAP_FRAMES 30      /* ...and lifts within this many frames */
#define WW_DEAD_R 8.0f        /* within this many GBA pixels of the wheel's centre the finger's direction isn't read (WWT-5) */
#define WW_TILT_KEEP 0.985f   /* Gyro mode's logo eases back to level, a frame's share */
#define WW_RN 176             /* the wheel's rings: radii in pixels */
#define WW_TILE 4             /* the checkered disc's squares */
#define WW_KEY_W 46
#define WW_KEY_H 17
#define WW_ROWS GBA_H
#define WW_CX 119.5f          /* the wheel's centre in the menu's picture */
#define WW_CY 111.5f
#define YT_G 110              /* a tilt cartridge: the earth's pull, in its sensor's counts (YTT-5) */
#define YT_STICK_DEG 35.0f    /* the stick pushed all the way: the console turned this far (YTT-3) */
#define YT_DEAD 0.12f         /* the stick's dead zone */
#define YT_FLICK_FRAMES 4     /* the flick (L and R together): the top edge lifted for this many frames */
#define YT_SHOULDER_FRAMES 10 /* L or R held: the console turned all the way over this many frames, and back as fast (YTT-3) */

enum { WWP_NONE, WWP_BUTTON, WWP_DIAL, WWP_PAUSE, WWP_IGNORE };
static void open_menu(void);
static SDL_Rect bar_to_screen(int s, SDL_Rect g);
enum { WWS_NONE, WWS_TEST, WWS_IIO, WWS_SDL };

typedef struct {
	bool ok;
	uint32_t ring[WW_RN]; /* the rings at each radius (the game's own colours) */
	bool ringOn[WW_RN];   /* false: the ring layer is clear there, so the disc or the console shows */
	uint32_t chk[2];      /* the checkered disc's two colours, by (x / 4 + y / 4) & 1 */
	int ix, iy, iw, ih;   /* the console's picture and where it is in the menu's picture */
	uint32_t* icon;       /* iw * ih, alpha 0 where clear */
} WwWheel;

static struct {
	bool dial;                 /* the profile has the dial (the game is WarioWare: Twisted!, or a tilt cartridge) */
	bool tiltCart;             /* ...a tilt cartridge (Yoshi Topsy-Turvy: tiltDial): the game reads the angle itself */
	int flick;                 /* a tilt cartridge: the flick (L and R together), frames left */
	bool gbTilt;               /* ...a Game Boy one (Kirby Tilt 'n' Tumble: KTT-2 to KTT-6): gb_tilt.inc tilts it (the
	                            * stick and R, the drag in Touch mode only), and sets angle from its tilt for the logo */
	bool rWas;                 /* (L and R were both down) */
	float shoulder;            /* a tilt cartridge: L / R's turn, -1 (L all the way) to 1 (R) */
	bool touch;                /* Touch mode */
	volatile bool down;        /* a finger is on the dial */
	float gameAngle;           /* the angle the game has been given, -180..180 (it chases angle: WWT-6) */
	float target;              /* where the finger has turned the dial to, in degrees, clockwise positive (no end stop) */
	float lastDir;             /* the finger's direction from the wheel's centre at its last move (degrees) */
	bool dirKnown;             /* lastDir is read (false while the finger is at the centre) */
	int downX, downY;          /* where the finger went down (screen pixels), and when */
	unsigned long long downFrame;
	float moved;               /* the farthest it has gone from there, in GBA pixels */
	float angle;               /* the dial's angle in degrees, right (clockwise) positive */
	float tilt, shownTilt;     /* Gyro mode's logo: the sensor's turning added up, easing back to 0 */
	uint32_t* logo;            /* the logo, RGBA bytes, and its size and source pixels to a screen pixel */
	int logoW, logoH;
	float logoK;
	bool logoTried;
	uint64_t logoRetry;
	int rumOn, rumOff;         /* the motor's own pulse, in frames left on and off (WWT-11) */
	long rumPulses;            /* pulses sent to the motor this run (one command each) */
	float rumLevel;
	float resid;               /* the counts not yet given to the game (they're whole counts) */
	int scale, invert;         /* the sensor's scale (%), the sensor's direction */
	char axis;                 /* the sensor's axis: z, through the screen */
	int press;                 /* what a finger is on (WWP_*) */
	bool dirty;                /* the wheel's picture is to be made again */
	/* the sensor (WWT-6) */
	int skind, fd;
	char path[300], name[80];
	float sscale;              /* IIO: radians a second to a unit of the raw reading */
	void* sdl;                 /* SDL_Sensor* */
	float testRate;            /* GBADS_GYRO_RATE: a constant rate for the tests */
	float bias;
	int still;
	bool biasKnown, logged;
	long lastLog;
	/* the wheel */
	WwWheel wheel;
	volatile bool wheelReady, wheelFailed, wheelRunning;
	volatile bool wheelCancel;
	char rom[1024];
	pthread_t thread;
	bool threadStarted;
	uint32_t px[GBA_W * GBA_H];
	float shownAngle;
	float lift, shownLift;     /* a Game Boy tilt cartridge: the logo moved down this many of the GBA's pixels (up: less than 0)
	                            * with the forward and back tilt (KTT-2) */
	SDL_Texture* tex[2];
	SDL_Renderer* texRen[2];
	/* the buttons' canvas */
	uint32_t cv[GBA_W * WW_ROWS];
	SDL_Texture* cvTex[2];
	SDL_Renderer* cvTexRen[2];
	char cfgPath[600];
} ww = { .scale = 100, .axis = 'z', .fd = -1 };

static float ww_clampf(float v, float lo, float hi) {
	return v < lo ? lo : v > hi ? hi : v;
}

/* ---- the settings kept for the game: the sensor's scale, direction and axis (`states/<game>.gyro`, written
 * by hand for the device test: lines "scale 100", "invert 0", "axis z"; an older version's "sensitivity" line
 * is ignored, WWT-7 being retired) */
static void ww_cfg_load(void) {
	ww.scale = 100, ww.invert = 0, ww.axis = 'z';
	snprintf(ww.cfgPath, sizeof(ww.cfgPath), "%s/%s.gyro", cfg->stateDir, gp.base);
	FILE* f = fopen(ww.cfgPath, "r");
	if (!f) return;
	char k[32], v[32];
	while (fscanf(f, "%31s %31s", k, v) == 2) {
		if (!strcmp(k, "scale")) ww.scale = (int) ww_clampf((float) atoi(v), 10, 1000);
		else if (!strcmp(k, "invert")) ww.invert = atoi(v) != 0;
		else if (!strcmp(k, "axis") && (v[0] == 'x' || v[0] == 'y' || v[0] == 'z')) ww.axis = v[0];
	}
	fclose(f);
}

/* ---- the sensor (WWT-6): an IIO gyro (the RG DS's, as Linux gives it), else an SDL gyro sensor
 * (Android's); the tests give a constant rate (GBADS_GYRO_RATE, degrees a second) */
static void ww_sensor_close(void) {
#if WW_SENSORS
	if (ww.fd >= 0) close(ww.fd);
#endif
	ww.fd = -1;
#if WW_SDL_SENSOR
	if (ww.sdl) SDL_SensorClose((SDL_Sensor*) ww.sdl);
#endif
	ww.sdl = NULL;
	ww.skind = WWS_NONE;
}

#if WW_SENSORS
static double ww_read_number(const char* path, bool* ok) {
	char buf[64] = "";
	int fd = open(path, O_RDONLY);
	*ok = false;
	if (fd < 0) return 0;
	ssize_t n = read(fd, buf, sizeof(buf) - 1);
	close(fd);
	if (n <= 0) return 0;
	buf[n] = 0;
	*ok = true;
	return atof(buf);
}

#endif

static void ww_sensor_open(void) {
	ww_sensor_close();
	ww.bias = 0, ww.biasKnown = false, ww.still = 0, ww.logged = false;
	const char* t = getenv("GBADS_GYRO_RATE");
	if (t) {
		ww.skind = WWS_TEST, ww.testRate = (float) atof(t);
		fprintf(stderr, "gyro: test rate %.1f deg/s\n", ww.testRate);
		return;
	}
#if WW_SENSORS
	/* Linux: /sys/bus/iio/devices/iio:deviceN with in_anglvel_<axis>_raw (and its scale, radians a second) */
	char dirs[8][512];
	int nd = 0;
	const char* over = getenv("GBADS_GYRO_IIO");
	if (over) snprintf(dirs[nd++], sizeof(dirs[0]), "%s", over);
	else {
		DIR* d = opendir("/sys/bus/iio/devices");
		struct dirent* e;
		while (d && (e = readdir(d)) && nd < 8)
			if (!strncmp(e->d_name, "iio:device", 10)) snprintf(dirs[nd++], sizeof(dirs[0]), "/sys/bus/iio/devices/%s", e->d_name);
		if (d) closedir(d);
	}
	for (int i = 0; i < nd; ++i) {
		char p[600];
		bool ok;
		snprintf(p, sizeof(p), "%s/in_anglvel_%c_raw", dirs[i], ww.axis);
		if (access(p, R_OK)) continue;
		double sc;
		snprintf(p, sizeof(p), "%s/in_anglvel_%c_scale", dirs[i], ww.axis);
		sc = ww_read_number(p, &ok);
		if (!ok) {
			snprintf(p, sizeof(p), "%s/in_anglvel_scale", dirs[i]);
			sc = ww_read_number(p, &ok);
		}
		if (!ok || sc <= 0) sc = 1.0;
		snprintf(ww.path, sizeof(ww.path), "%s/in_anglvel_%c_raw", dirs[i], ww.axis);
		ww.fd = open(ww.path, O_RDONLY);
		if (ww.fd < 0) continue;
		snprintf(p, sizeof(p), "%s/name", dirs[i]);
		FILE* f = fopen(p, "r");
		ww.name[0] = 0;
		if (f) {
			if (fgets(ww.name, sizeof(ww.name), f)) ww.name[strcspn(ww.name, "\r\n")] = 0;
			fclose(f);
		}
		ww.sscale = (float) sc;
		ww.skind = WWS_IIO;
		fprintf(stderr, "gyro: IIO sensor %s (%s), axis %c, %g radians a second to a unit\n", dirs[i], ww.name[0] ? ww.name : "unnamed", ww.axis, sc);
		return;
	}
#endif
#if WW_SDL_SENSOR
	SDL_InitSubSystem(SDL_INIT_SENSOR);
	for (int i = 0; i < SDL_NumSensors(); ++i) {
		if (SDL_SensorGetDeviceType(i) != SDL_SENSOR_GYRO) continue;
		SDL_Sensor* s = SDL_SensorOpen(i);
		if (!s) continue;
		ww.sdl = s, ww.skind = WWS_SDL;
		snprintf(ww.name, sizeof(ww.name), "%s", SDL_SensorGetName(s) ? SDL_SensorGetName(s) : "");
		fprintf(stderr, "gyro: SDL sensor %s, axis %c\n", ww.name, ww.axis);
		return;
	}
#endif
	fprintf(stderr, "gyro: no sensor found (Gyro mode gives the game its resting zero; Touch mode is the way to play)\n");
}

/* the sensor's turning speed about the axis, in degrees a second, left (counter-clockwise) negative as
 * the game reads it: with its resting error taken off and a small dead zone; 0 with no sensor */
static float ww_sensor_rate(void) {
	float raw = 0;
	if (ww.skind == WWS_TEST) {
		raw = ww.testRate;
		return raw;
	}
#if WW_SENSORS
	else if (ww.skind == WWS_IIO && ww.fd >= 0) {
		char buf[40] = "";
		ssize_t n = pread(ww.fd, buf, sizeof(buf) - 1, 0);
		if (n <= 0) return 0;
		buf[n] = 0;
		raw = (float) (atof(buf) * ww.sscale * (180.0 / M_PI));
	}
#endif
#if WW_SDL_SENSOR
	else if (ww.skind == WWS_SDL && ww.sdl) {
		float v[3] = { 0, 0, 0 };
		if (SDL_SensorGetData((SDL_Sensor*) ww.sdl, v, 3) < 0) return 0;
		raw = v[ww.axis == 'x' ? 0 : ww.axis == 'y' ? 1 : 2] * (float) (180.0 / M_PI);
	}
#endif
	else return 0;
	/* a right-handed axis: turned left (counter-clockwise, seen from the front) reads positive, which the game
	 * reads as negative */
	raw = -raw;
	if (ww.invert) raw = -raw;
	if (!ww.biasKnown) ww.bias = raw, ww.biasKnown = true;
	if (fabsf(raw - ww.bias) < 2.0f) {
		if (++ww.still > 60) ww.bias += (raw - ww.bias) * 0.01f; /* (held still: the resting error is followed) */
	} else ww.still = 0;
	float r = raw - ww.bias;
	if (fabsf(r) < 0.7f) r = 0;
	return r;
}

/* a GBA tilt cartridge (Yoshi Topsy-Turvy): Tilt mode only, no Touch mode or its buttons (YTT-3, the owner's choice,
 * Dec 21: the device's sensor or L / R) */
static bool yt_gba(void) {
	return ww.tiltCart && !emu_is_gb(&emu);
}

/* ---- a GBA tilt cartridge's own reading of the device (YTT-3): its accelerometer, where it has one (SDL's, else a
 * Linux IIO device's in_accel_x / y), as the angle the device is turned about its screen's axis, from how it was held
 * when the game started (that is level). GBADS_TILT_INVERT=1 turns its direction round. */
static struct {
	int kind;        /* 0 none, 1 SDL, 2 IIO */
	void* sdl;       /* SDL_Sensor* */
	int fdx, fdy;
	bool restKnown;
	float rest;      /* the angle as the game started */
	bool invert;
} yacc = { 0, NULL, -1, -1, false, 0, false };

static void yt_accel_close(void) {
#if WW_SDL_SENSOR
	if (yacc.sdl) SDL_SensorClose((SDL_Sensor*) yacc.sdl);
#endif
#if WW_SENSORS
	if (yacc.fdx >= 0) close(yacc.fdx);
	if (yacc.fdy >= 0) close(yacc.fdy);
#endif
	yacc = (typeof(yacc)) { 0, NULL, -1, -1, false, 0, false };
}

static void yt_accel_open(void) {
	yt_accel_close();
	const char* inv = getenv("GBADS_TILT_INVERT");
	yacc.invert = inv && *inv == '1';
#if WW_SDL_SENSOR
	SDL_InitSubSystem(SDL_INIT_SENSOR);
	for (int i = 0; i < SDL_NumSensors(); ++i) {
		if (SDL_SensorGetDeviceType(i) != SDL_SENSOR_ACCEL) continue;
		SDL_Sensor* sn = SDL_SensorOpen(i);
		if (!sn) continue;
		yacc.sdl = sn, yacc.kind = 1;
		fprintf(stderr, "tilt: the device's accelerometer (SDL: %s) tilts the game, with L and R (YTT-3)\n", SDL_SensorGetName(sn));
		return;
	}
#endif
#if WW_SENSORS
	DIR* d = opendir("/sys/bus/iio/devices");
	struct dirent* e;
	while (d && (e = readdir(d))) {
		if (strncmp(e->d_name, "iio:device", 10)) continue;
		char px[600], py[600];
		snprintf(px, sizeof(px), "/sys/bus/iio/devices/%s/in_accel_x_raw", e->d_name);
		snprintf(py, sizeof(py), "/sys/bus/iio/devices/%s/in_accel_y_raw", e->d_name);
		int fx = open(px, O_RDONLY), fy = fx >= 0 ? open(py, O_RDONLY) : -1;
		if (fx >= 0 && fy >= 0) {
			yacc.fdx = fx, yacc.fdy = fy, yacc.kind = 2;
			fprintf(stderr, "tilt: the device's accelerometer (IIO %s) tilts the game, with L and R (YTT-3)\n", e->d_name);
			break;
		}
		if (fx >= 0) close(fx);
	}
	if (d) closedir(d);
	if (yacc.kind) return;
#endif
	fprintf(stderr, "tilt: no accelerometer: L and R tilt the game (YTT-3)\n");
}

#if WW_SENSORS
static bool yt_iio_value(int fd, float* v) {
	char b[32];
	ssize_t n = pread(fd, b, sizeof(b) - 1, 0);
	if (n <= 0) return false;
	b[n] = 0;
	*v = (float) atof(b);
	return true;
}
#endif

/* the device's turn from how it was held at the start, in degrees clockwise; false: no accelerometer */
static bool yt_accel_deg(float* deg) {
	float gx = 0, gy = 0;
	bool ok = false;
#if WW_SDL_SENSOR
	if (yacc.kind == 1) {
		float d[3];
		ok = SDL_SensorGetData((SDL_Sensor*) yacc.sdl, d, 3) == 0, gx = d[0], gy = d[1];
	}
#endif
#if WW_SENSORS
	if (yacc.kind == 2) ok = yt_iio_value(yacc.fdx, &gx) && yt_iio_value(yacc.fdy, &gy);
#endif
	if (!ok || (gx == 0 && gy == 0)) return false;
	float a = atan2f(gx, gy) * (float) (180.0 / M_PI);
	if (!yacc.restKnown) yacc.rest = a, yacc.restKnown = true;
	float t = remainderf(a - yacc.rest, 360.0f);
	*deg = SDL_clamp(yacc.invert ? -t : t, -90.0f, 90.0f);
	return true;
}

/* ---- the dial (WWT-5) and what the game is given (WWT-6): once a frame, before the game runs it */
/* a tilt cartridge's frame (YTT-3 to YTT-5): the console's angle, from L / R and the device's accelerometer, given
 * as gravity */
static void yt_step(uint32_t keys) {
	float prev = ww.angle;
	/* L / R (the game reads neither): the console turned left / right while held, gently, and back to level when let
	 * go; added to the accelerometer's turn where the device has one (the owner's choice, Dec 21: the D-pad steers
	 * Yoshi meanwhile; no stick, no Touch mode) */
	bool l = keys & K_L, r = keys & K_R;
	float want = l == r ? 0.0f : (r ? 1.0f : -1.0f), step = 1.0f / YT_SHOULDER_FRAMES;
	ww.shoulder = ww.shoulder < want ? SDL_min(ww.shoulder + step, want) : SDL_max(ww.shoulder - step, want);
	float dev = 0;
	bool sensor = yt_accel_deg(&dev);
	ww.angle = SDL_clamp(ww.shoulder * YT_STICK_DEG + dev, -90.0f, 90.0f);
	bool both = l && r;
	if (both && !ww.rWas) ww.flick = YT_FLICK_FRAMES; /* (L and R together: the flick, YTT-3) */
	ww.rWas = both;
	float rad = ww.angle * (float) (M_PI / 180.0);
	int x = (int) lrintf(YT_G * sinf(rad)), y = (int) lrintf(YT_G * cosf(rad));
	bool flicking = ww.flick > 0;
	if (flicking) y = -YT_G, --ww.flick;
	emu_set_tilt(&emu, x, y);
	if ((prev != ww.angle || flicking) && debug) fprintf(stderr, "tilt: frame %llu %s angle %.1f (x %d, y %d)\n", (unsigned long long) sec.frame, sensor ? "sensor" : "stick", ww.angle, x, y);
}

/* YTT-9: in a level, the HUD (BG3 from its bar's row down, and the apples) off the game screen: the HUD split takes
 * them (its own picture unused: yt_draw draws the second screen), BG3 left on the game above the bar (its text boxes);
 * the owner's ask, Dec 22. Switched as a level starts and ends, on the frame's own path */
static uint32_t ytHudPx[GBA_W * GBA_H];
static bool ytHudOff;
static bool ytFull; /* (the full screen patch is on: the level is drawn behind the bar too, so the bar goes; YTT-10, GEN-42) */
/* (the symbols at the bar's ends: each course's goal has its own, sprites of sizes of their own at priority 0, in any
 * palette: apples and feathers (32x32, 16x32), gold (those and 8x16 at its inner edge: the owner's report of Dec 31, its
 * edges left on the game screen in world 2), dumbbells and roses (six smaller pieces from row 112), the bat (from row 120)) */
#define YT_O(shape, size) (1u << ((shape) * 4 + (size)))
static const SpriteRule ytApples[] = {
	{ -8, 100, 48, 108, 0, 1023, 0, 0, 0, YT_O(0, 2) | YT_O(2, 2) | YT_O(2, 1) },
	{ 176, 100, 216, 108, 0, 1023, 0, 0, 0, YT_O(0, 2) | YT_O(2, 2) | YT_O(2, 1) },
	{ 0, 112, 52, 112, 0, 1023, 0, 0, 0, YT_O(1, 2) | YT_O(0, 1) | YT_O(2, 0) },
	{ 180, 112, 208, 120, 0, 1023, 0, 0, 0, YT_O(1, 2) | YT_O(0, 1) | YT_O(2, 0) },
	{ 0, 128, 52, 128, 0, 1023, 0, 0, 0, YT_O(1, 1) | YT_O(1, 0) | YT_O(0, 0) },
	{ 180, 128, 208, 128, 0, 1023, 0, 0, 0, YT_O(1, 1) | YT_O(1, 0) | YT_O(0, 0) },
};
#undef YT_O
#define YT_HOLD 20 /* (frames a level's picture and HUD are held over a moment that fails the level test) */
#define YT_BAR_ROW 136 /* (BG3's bar: its tile rows 17 to 19; row 16 is empty) */
#define YT_FILL_ROW 136 /* (with the camera at its lowest, the level's bottom is here: the rows under it are never drawn) */
/* the first row past the level's bottom on screen: its height (the level's header: width, height in tiles; 0x03003C80,
 * Europe's 0x03003C90) less the camera's y (24.8: 0x03001E4C, Europe's 0x03001E5C; x is the word before); GBA_H when the edge is below the
 * screen (the camera has risen: the owner's note, Dec 23); YT_FILL_ROW if they don't make sense */
static uint32_t ytStage;
/* the stage: its header's size (width, height in tiles) and the camera's reach in x, mixed (0x03003C80, Europe's +0x10) */
static uint32_t yt_stage(void) {
	uint32_t d = emu.gameCode[3] == 'P' ? 0x10 : 0;
	return emu_read32(&emu, 0x03003C80 + d) ^ emu_read32(&emu, 0x03003C88 + d) * 2654435761u;
}
static int yt_level(uint16_t* oam);
static void yt_text_at(uint32_t* out, int rows, int y0, const char* t, uint32_t dim);
/* the HUD the game has up, from its own object (0x030008F0 points to it, Europe's 0x03000900; 0: none), whose first byte
 * is the design: 0 feathers (time), 1 gold (coins), 2 dumbbells (enemies), 3 apples (eggs), 4 roses, 6 a boss's, and
 * from 7 two goals, a half of the bar each; -1: no HUD */
#define YT_APPLES 3
#define YT_ROSES 4
#define YT_TWO_GOALS 7
static int yt_hud_kind(void) {
	uint32_t o = emu_read32(&emu, emu.gameCode[3] == 'P' ? 0x03000900 : 0x030008F0);
	if (o < 0x02000000 || o >= 0x02040000) return -1;
	int k = emu_read16(&emu, o & ~1u) >> (o & 1) * 8 & 255;
	return k <= 15 && k != 5 ? k : -1;
}
/* BG3 the bar's, BG1 and BG3 on and BG2 off or the game's HUD up (the fade out after a level has BG2 on, the screen after it BG1 off, the
 * mission screen its own BG3), and a level's size in its header: a level for the HUD's split from the frame before it
 * shows (BG0 not on yet), before Yoshi's sprite is up: the bar and apples were on the game screen for its first frames,
 * the owner's report of Dec 24 */
static bool yt_level_regs(void) {
	uint16_t disp = emu_io16(&emu, 0);
	if ((disp & 0x1A00) != 0x1A00 || emu_io16(&emu, 0x0E) != 0x1E08) return false;
	if ((disp & 0x400) && yt_hud_kind() < 0) return false; /* (world 6's waterfalls are on BG2, and come up before the level) */
	uint32_t d = emu.gameCode[3] == 'P' ? 0x10 : 0;
	int w = emu_read16(&emu, 0x03003C80 + d), h = emu_read16(&emu, 0x03003C82 + d);
	return w >= 30 && h >= 20 && w <= 1024 && h <= 1024;
}
/* a level by its HUD (YTT-2), whatever Yoshi is (a ball, on a pole, off the screen: 36 of the
 * game's 204 pages start so, and a page of sky or poles has no BG1): BG3's settings the bar's, BG0, BG3 and sprites on,
 * and the game's HUD up (until Dec 31 one of the two big apples in its place: the other worlds' symbols aren't apples).
 * oam: the sprites, read here */
static bool yt_play(uint16_t* oam) {
	if ((emu_io16(&emu, 0) & 0x1900) != 0x1900 || emu_io16(&emu, 0x0E) != 0x1E08) return false;
	emu_oam_read(&emu, oam);
	return yt_hud_kind() >= 0;
}
static void yt_hud_off_step(void) {
	static uint16_t oam[512];
	static int miss;
	/* (held over a frame or so between a level's screens, as the second screen's picture is: the HUD steady) */
	bool lvl = yt_level(oam) >= 0 || yt_level_regs() || yt_play(oam);
	/* (a screen faded all the way to black, the game's whole palette black: nothing to hide, and the screen after it may
	 * come up at the next frame, a frame before the test can see it: the split dropped here, no hold) */
	bool dark = true;
	for (int i = 0; i < 512 && dark; i += 2) dark = !emu_read16(&emu, 0x05000000 + i);
	if (dark && !yt_level_regs()) lvl = false, miss = YT_HOLD;
	miss = lvl ? 0 : miss + 1;
	/* (held only while BG3 is still the bar's: the screen after a level, its BG3 its own, dropped them at once, else the
	 * bar's rows and the fill stayed over it as it faded in: the owner's report of Dec 23) */
	bool want = yt_gba() && (lvl || (ytHudOff && miss <= YT_HOLD && emu_io16(&emu, 0x0E) == 0x1E08 &&
	                             (emu_io16(&emu, 0x00) & 0x1B00) == (emu_io16(&emu, 0x00) & 0x0200) + 0x1900));
	if (want != ytHudOff) {
		ytHudOff = want;
		emu_hud_split(&emu, want, 0x08, ytApples, want ? (int) (sizeof(ytApples) / sizeof(ytApples[0])) : 0, ytHudPx);
		if (want) emu_hud_copy_above(ytFull ? YT_BAR_ROW : GBA_H); /* (BG3 stays on the game: the bar, its covered columns pasted over; the apples go; with the
		                                                              * full screen patch only its boxes above the bar) */
		else emu_hud_rows_fill(&emu, 0, 0, NULL, 0, 0);
		if (debug) fprintf(stderr, "frame %llu: Yoshi's HUD %s the game screen\n", (unsigned long long) sec.frame, want ? "off" : "back on");
	}
	if (!want || ytFull) return;
	/* the bar on the game screen, the game's own, with the apples (sprites, on the second screen) gone and redrawn where
	 * they and the egg counter were (the owner's design, Dec 24, in place of the fill under the level, which painted over
	 * a growing snowball): its dark top line drawn across the whole width (the big half-apples rose through it); the big
	 * half-apples (what's reached from the top line's light pixels through anything but the bar's medium pink) and the
	 * counter's box (x 89-153, rows 137 down: its egg and figures with it) coloured in that medium pink; then the bar's
	 * own medium apple (x 50-61, rows 137-150) once in the middle of each half-apple's space and twice across the
	 * counter's. Nothing else painted. From the split's own copy of BG3, so the colours are the stage's and fade with it */
	static uint32_t pic[GBA_W * (GBA_H - YT_BAR_ROW)];
	static uint8_t mark[GBA_W * (GBA_H - YT_BAR_ROW)];
	static int stack[GBA_W * (GBA_H - YT_BAR_ROW)];
	const int H = GBA_H - YT_BAR_ROW;
	const uint32_t* bar = &ytHudPx[YT_BAR_ROW * GBA_W];
	uint32_t clear = emu_hud_clear();
#define YT_C(i) (bar[i] & 0xFFFFFF)
	static int kind = YT_APPLES; /* (the last one known, over a moment with none) */
	int k0 = yt_hud_kind();
	if (k0 >= 0) kind = k0;
	uint32_t mid = YT_C(14 * GBA_W + 85), line = YT_C(60);
	memset(pic, 0, sizeof(pic));
	memset(mark, 0, sizeof(mark));
	if (kind >= YT_TWO_GOALS || kind == YT_ROSES) {
		/* two goals, each with its own color and a counter that fills its half; or the roses, whose leaves and thorns
		 * reach under the line: the bar plain, its dark top line and its own colors (read under the counters), and the
		 * line of text */
		for (int h = 0; h < 2; ++h) {
			int at = h ? 130 : 110;
			uint32_t m = YT_C((H - 1) * GBA_W + at), l = YT_C(at);
			if (m == clear || l == clear || m == l) { memset(pic, 0, sizeof(pic)); goto paint; }
			for (int y = 0; y < H; ++y)
				for (int x = h * GBA_W / 2; x < (h + 1) * GBA_W / 2; ++x) pic[y * GBA_W + x] = (y ? m : l) | 0xFF000000u;
		}
		goto text;
	}
	if (mid == clear || line == clear || mid == line) goto paint; /* (no bar to read: as the game draws it) */
	{
		int sp = 0, lx[2] = { GBA_W, GBA_W }, rx[2] = { -1, -1 };
		for (int x = 0; x < GBA_W; ++x)
			if (YT_C(x) != line && YT_C(x) != mid && YT_C(x) != clear) mark[x] = 1, stack[sp++] = x;
		while (sp) {
			int k = stack[--sp], x = k % GBA_W, y = k / GBA_W;
			int side = x >= GBA_W / 2;
			if (x < lx[side]) lx[side] = x;
			if (x > rx[side]) rx[side] = x;
			const int nb[4] = { x > 0 ? k - 1 : -1, x < GBA_W - 1 ? k + 1 : -1, y > 0 ? k - GBA_W : -1, y < H - 1 ? k + GBA_W : -1 };
			for (int q = 0; q < 4; ++q)
				if (nb[q] >= 0 && !mark[nb[q]] && YT_C(nb[q]) != mid && YT_C(nb[q]) != clear) mark[nb[q]] = 1, stack[sp++] = nb[q];
		}
		for (int k = GBA_W; k < GBA_W * H; ++k)
			if (mark[k] || (k % GBA_W >= 89 && k % GBA_W <= 153 && YT_C(k) != mid && YT_C(k) != clear)) pic[k] = mid | 0xFF000000u;
		for (int x = 0; x < GBA_W; ++x)
			if (YT_C(x) != line) pic[x] = line | 0xFF000000u;
		/* the medium apple, in the middles of the spaces */
		int at[4] = { -1, -1, -1, -1 }; /* (the counter's space has the line of text: below) */
		/* (only the apples' bar has one there: the others' had a cut-off bit of their symbol) */
		if (kind == YT_APPLES && rx[0] >= 0) at[0] = (lx[0] + rx[0]) / 2;
		if (kind == YT_APPLES && rx[1] >= 0) at[1] = (lx[1] + rx[1]) / 2;
		for (int a = 0; a < 4; ++a) {
			if (at[a] < 0) continue;
			for (int y = 1; y <= 14; ++y)
				for (int c = 0; c < 12; ++c) {
					uint32_t v = YT_C(y * GBA_W + 50 + c);
					int x = at[a] - 6 + c;
					if (v != mid && v != clear && x >= 0 && x < GBA_W) pic[y * GBA_W + x] = v | 0xFF000000u;
				}
		}
	}
text:
	{
		/* GBA DS's line, centred in the strip (the owner's ask, Dec 24: moved from the second screen's top), dimmed with the
		 * game's colours as they fade */
		uint32_t lum = 0;
		for (int i = 0; i < 512; ++i) {
			uint16_t c = emu_read16(&emu, 0x05000000 + i * 2);
			lum += (c & 31) * 8 + ((c >> 5) & 31) * 8 + ((c >> 10) & 31) * 8;
		}
		static uint32_t lumLevel;
		static uint32_t lumStage;
		if (yt_stage() != lumStage || lum > lumLevel) lumLevel = lum, lumStage = yt_stage();
		uint32_t dim = lumLevel ? (uint32_t) ((uint64_t) lum * 256 / lumLevel) : 256;
		yt_text_at(pic + GBA_W, H - 1, (H - 1 - pixfont_large.height) / 2, "Press L and R to tilt!", dim);
	}
#undef YT_C
paint:
	emu_hud_rows_pic(&emu, YT_BAR_ROW, 0, pic);
}

static void ww_step(uint32_t keys) {
	if (!ww.dial || ww.gbTilt) return; /* (a Game Boy tilt cartridge: gb_tilt.inc's tilt_step) */
	if (ww.tiltCart) {
		yt_step(keys);
		yt_hud_off_step();
		return;
	}
	float prev = ww.angle, rate;
	if (ww.touch) {
		ww.tilt = 0;
		/* the dial is where the finger turned it, at once (WWT-5: no lag; it stops when the finger lifts) */
		if (fabsf(ww.target) > 360.0f) ww.target -= copysignf(360.0f, ww.target); /* (whole turns: the same picture) */
		ww.angle = ww.target;
		/* the game's angle chases it the shorter way round, no faster than the cartridge's reading can carry
		 * (WWT-6): after quick spins or a tap back to upright, at most half a turn behind */
		float gap = remainderf(ww.angle - ww.gameAngle, 360.0f);
		float step = ww_clampf(gap, -WW_VMAX_DEG_S / WW_FPS, WW_VMAX_DEG_S / WW_FPS);
		ww.gameAngle = remainderf(ww.gameAngle + step, 360.0f);
		rate = step * WW_FPS;
	} else {
		ww.angle = 0;
		rate = ww_sensor_rate() * ww.scale / 100.0f;
		ww.tilt = ww_clampf((ww.tilt + rate / WW_FPS) * WW_TILT_KEEP, -WW_MAX_DEG, WW_MAX_DEG);
	}
	float want = rate * WW_COUNTS_PER_DEG_S + ww.resid;
	int c = (int) lrintf(ww_clampf(want, -WW_MAX_COUNTS, WW_MAX_COUNTS));
	ww.resid = fabsf(want) > WW_MAX_COUNTS ? 0 : want - (float) c;
	emu_set_gyro(&emu, (int32_t) ((int64_t) c * (1 << 21)));
	if (c || prev != ww.angle) {
		static int logEvery = -1;
		if (logEvery < 0) logEvery = getenv("GBADS_GYRO_LOG") != NULL;
		if (logEvery) fprintf(stderr, "gyro: frame %llu %s counts %d angle %.2f game %.2f\n", (unsigned long long) sec.frame, ww.touch ? "dial" : "sensor", c, ww.angle, ww.gameAngle);
	}
}

/* ---- the motor (WWT-11): the game rumbles the cartridge's motor all through the microgames, and a hand that can
 * turn the device (or the dial) far faster than the original's could makes it ask for far more than a handheld's
 * motor and battery were found to take (the RG DS Plus crashed in play, with rumble on and off with it off). So this
 * game's motor is not the game's own: whenever it asks, a short fixed pulse, at a capped level, then a rest, and
 * nothing the game does makes it longer, stronger or more often. Called once a frame with the game's level;
 * the player's strength setting is applied after. */
#define WW_RUMBLE_ON 6     /* frames of a pulse (100 ms) */
#define WW_RUMBLE_OFF 9    /* frames of rest after it (150 ms) */
#define WW_RUMBLE_CAP 0.6f
/* the motor runs only when Rumble strength has a value of this game's own (WWT-11): 0..1, 0 off */
static float ww_motor_strength(void) {
	return game_has_key("rumble_strength") ? SDL_clamp(cfg->rumbleStrength, 0, 100) / 100.0f : 0.0f;
}
/* The motor is driven from here, one command a pulse (ui_rumble_once: no refresh, no stop; WWT-11), so what game.c
 * hands ui_rumble is always 0 for this game */
static float ww_rumble(float level) {
	if (!ww.dial || ww.tiltCart) return gb_rumble(level); /* (every other game's: GEN-36) */
	if (ww.rumOn > 0) {
		if (--ww.rumOn == 0) ww.rumOff = WW_RUMBLE_OFF;
		return 0;
	}
	if (ww.rumOff > 0) {
		--ww.rumOff;
		return 0;
	}
	if (level > 0.05f) {
		ww.rumLevel = WW_RUMBLE_CAP * (0.5f + 0.5f * fminf(level, 1.0f));
		ww.rumOn = WW_RUMBLE_ON - 1;
		float m = ww_motor_strength();
		if (m > 0) {
			ui_rumble_once(ww.rumLevel * m, WW_RUMBLE_ON * 1000 / 60);
			++ww.rumPulses;
		}
	}
	return 0;
}

/* the dial and the game's gyro back to rest (a state loaded, a mode switched) */
static void ww_rest(void) {
	ww.down = false, ww.target = 0, ww.gameAngle = 0, ww.dirKnown = false, ww.angle = 0, ww.tilt = 0, ww.resid = 0, ww.press = WWP_NONE, ww.dirty = true;
	ww.rumOn = ww.rumOff = 0, ww.flick = 0;
	if (ww.gbTilt) emu_set_tilt(&emu, 0, 0); /* (a Game Boy cartridge: level is 0, 0, GB-17) */
	else if (ww.tiltCart) emu_set_tilt(&emu, 0, YT_G); /* (level: gravity straight down the screen) */
	else if (ww.dial) emu_set_gyro(&emu, 0);
}

/* a state is loaded (WWT-2): Gyro mode, whatever was on */
static bool ytStillDrop; /* (a state loaded: Yoshi's second-screen still taken again, YTT-2) */
static void ww_state_loaded(void) {
	ytStillDrop = true;
	if (!ww.dial) return;
	ww.touch = false;
	ww_rest();
}

static bool ww_can_touch(void) {
	return ww.dial && nScreens > 1 && cfg->map;
}

/* the hotkey and the buttons: Touch mode and back (WWT-3, WWT-9) */
static void ww_switch(void) {
	if (!ww_can_touch() || yt_gba()) return;
	ww.touch = !ww.touch;
	ww_rest();
	fprintf(stderr, "frame %llu: gyro: %s mode\n", (unsigned long long) sec.frame, ww.touch ? "Touch" : ww.tiltCart ? "Tilt" : "Gyro");
}

/* ---- the wheel (WWT-4): the main menu's rings, checkered disc and console, from a hidden copy of the game
 * run from power-on to the menu: A pressed until the title and the how-to-play screen are past, START
 * pressed there until the menu is up. Each of BG1 (the rings), BG2 (the console) and BG3 (the disc) is
 * rendered alone (what equals the backdrop is clear); the rings are the same all round, so they're a
 * table of colours by radius, and the disc a pattern, which is what lets it turn. */
static bool ww_wheel_build(const uint32_t* back, const uint32_t* l1, const uint32_t* l2, const uint32_t* l3, WwWheel* W) {
	memset(W, 0, sizeof(*W));
	/* the rings: the most common colour (or clear) at each radius, from the rows above the text bar and clear of
	 * the R prompt in the corner */
	static uint32_t vcol[WW_RN][6];
	static int vcnt[WW_RN][6];
	memset(vcol, 0, sizeof(vcol)), memset(vcnt, 0, sizeof(vcnt));
	for (int y = 0; y < 144; ++y)
		for (int x = 0; x < GBA_W; ++x) {
			if (x >= 205 && y < 36) continue;
			int r = (int) lrintf(hypotf(x - WW_CX, y - WW_CY));
			if (r >= WW_RN) continue;
			uint32_t c = ((l1[y * GBA_W + x] ^ back[y * GBA_W + x]) & 0xFFFFFF) ? (l1[y * GBA_W + x] & 0xFFFFFF) | 0x01000000 : 0;
			int k = 0;
			while (k < 5 && vcnt[r][k] && vcol[r][k] != c) ++k;
			vcol[r][k] = c, ++vcnt[r][k];
		}
	int last = -1, changes = 0, clear = 0;
	for (int r = 0; r < WW_RN; ++r) {
		int best = -1;
		for (int k = 0; k < 6; ++k)
			if (vcnt[r][k] && (best < 0 || vcnt[r][k] > vcnt[r][best])) best = k;
		if (best < 0) {
			W->ring[r] = r ? W->ring[r - 1] : 0, W->ringOn[r] = r ? W->ringOn[r - 1] : false;
		} else {
			W->ringOn[r] = vcol[r][best] != 0;
			W->ring[r] = vcol[r][best] & 0xFFFFFF;
		}
		if (W->ringOn[r] != (last >= 0 ? W->ringOn[last] : W->ringOn[r]) || (last >= 0 && W->ringOn[r] && W->ring[r] != W->ring[last])) ++changes;
		clear += !W->ringOn[r];
		last = r;
	}
	/* the disc: two colours, squares of 4 */
	uint32_t col[2][4] = { { 0 } };
	int cnt[2][4] = { { 0 } };
	for (int y = 0; y < 144; ++y)
		for (int x = 0; x < GBA_W; ++x) {
			int p = ((x / WW_TILE) + (y / WW_TILE)) & 1;
			uint32_t c = l3[y * GBA_W + x] & 0xFFFFFF;
			int k = 0;
			while (k < 3 && cnt[p][k] && col[p][k] != c) ++k;
			col[p][k] = c, ++cnt[p][k];
		}
	int match = 0;
	for (int p = 0; p < 2; ++p) {
		int best = 0;
		for (int k = 1; k < 4; ++k)
			if (cnt[p][k] > cnt[p][best]) best = k;
		W->chk[p] = col[p][best];
		match += cnt[p][best];
	}
	/* the console: the box round what the BG2 layer draws */
	int x0 = GBA_W, y0 = GBA_H, x1 = -1, y1 = -1;
	for (int i = 0; i < GBA_W * GBA_H; ++i)
		if ((l2[i] ^ back[i]) & 0xFFFFFF) {
			int x = i % GBA_W, y = i / GBA_W;
			if (x < x0) x0 = x;
			if (x > x1) x1 = x;
			if (y < y0) y0 = y;
			if (y > y1) y1 = y;
		}
	bool ok = changes >= 4 && clear >= 8 && match >= 144 * GBA_W * 95 / 100 && x1 >= x0 && x1 - x0 < 150 && y1 - y0 < 150 && x1 - x0 > 20 && y1 - y0 > 20;
	if (!ok) {
		fprintf(stderr, "wheel: not as expected (ring changes %d, clear radii %d, disc match %d%%, console %dx%d)\n", changes, clear, match * 100 / (144 * GBA_W), x1 - x0 + 1, y1 - y0 + 1);
		return false;
	}
	W->ix = x0, W->iy = y0, W->iw = x1 - x0 + 1, W->ih = y1 - y0 + 1;
	W->icon = calloc((size_t) W->iw * W->ih, 4);
	if (!W->icon) return false;
	for (int y = 0; y < W->ih; ++y)
		for (int x = 0; x < W->iw; ++x) {
			int i = (y0 + y) * GBA_W + x0 + x;
			if ((l2[i] ^ back[i]) & 0xFFFFFF) W->icon[y * W->iw + x] = l2[i] | 0xFF000000;
		}
	W->ok = true;
	return true;
}

static bool ww_wheel_capture(const char* rom, WwWheel* W, volatile bool* cancel) {
	Emu e;
	if (!emu_open(&e, rom, NULL, false)) return false;
	e.cancel = cancel;
	bool ok = false;
	int total = 0;
	/* power-on to the menu: some 800 frames, then it's let settle */
	for (int f = 0; f < 200 && !emu_cancelled(&e); ++f, ++total) emu_frame_blind(&e, 0);
	for (int i = 0; i < 11 && !emu_cancelled(&e); ++i) {
		for (int f = 0; f < 4; ++f, ++total) emu_frame_blind(&e, K_A);
		for (int f = 0; f < 36; ++f, ++total) emu_frame_blind(&e, 0);
	}
	for (int i = 0; i < 4 && !emu_cancelled(&e); ++i) {
		for (int f = 0; f < 4; ++f, ++total) emu_frame_blind(&e, K_START);
		for (int f = 0; f < 36; ++f, ++total) emu_frame_blind(&e, 0);
	}
	for (int f = 0; f < 119 && !emu_cancelled(&e); ++f, ++total) emu_frame_blind(&e, 0);
	if (!emu_cancelled(&e)) {
		emu_frame(&e, 0);
		size_t sz = emu_state_size(&e);
		void* st = malloc(sz);
		uint32_t* img = malloc((size_t) GBA_W * GBA_H * 4 * 4);
		if (st && img && emu_state_save(&e, st)) {
			uint32_t* back = img;
			for (int pass = 0; pass < 4; ++pass) {
				/* pass 0: the backdrop alone; 1 to 3: BG1, BG2, BG3 alone (layer switches take effect when the
				 * display registers are written: loading the state after setting them writes them) */
				emu_layers(&e, pass ? 1u << pass : 0);
				emu_state_load(&e, st);
				emu_frame(&e, 0);
				emu_fb_copy(&e, img + (size_t) pass * GBA_W * GBA_H);
			}
			emu_layers(&e, 0x1F);
			ok = ww_wheel_build(back, img + GBA_W * GBA_H, img + 2 * GBA_W * GBA_H, img + 3 * GBA_W * GBA_H, W);
		}
		free(st), free(img);
	}
	emu_close(&e);
	return ok;
}

static void* ww_wheel_thread(void* arg) {
	(void) arg;
	ww.wheelRunning = true;
	WwWheel W;
	bool ok = ww_wheel_capture(ww.rom, &W, &ww.wheelCancel);
	if (!ww.wheelCancel) {
		if (ok) {
			ww.wheel = W;
			ww.wheelReady = true;
		} else {
			ww.wheelFailed = true;
		}
	} else if (ok) free(W.icon);
	ww.wheelRunning = false;
	fprintf(stderr, "wheel: %s\n", ww.wheelCancel ? "called off" : ok ? "taken" : "not found");
	return NULL;
}

static void ww_wheel_stop(void) {
	if (ww.threadStarted) {
		ww.wheelCancel = true;
		pthread_join(ww.thread, NULL);
		ww.threadStarted = false;
	}
	ww.wheelCancel = false;
	free(ww.wheel.icon);
	memset(&ww.wheel, 0, sizeof(ww.wheel));
	ww.wheelReady = ww.wheelFailed = false;
}

/* the wheel turned to an angle (clockwise positive): the rings as they are (the same turned any way), the disc
 * and the console each pixel from where the turn brought it from; whatever the console doesn't cover is the disc */
static void ww_wheel_draw(const WwWheel* W, float deg, uint32_t* out) {
	float a = deg * (float) (M_PI / 180.0), ca = cosf(a), sa = sinf(a);
	for (int y = 0; y < GBA_H; ++y)
		for (int x = 0; x < GBA_W; ++x) {
			float dx = x - WW_CX, dy = y - WW_CY;
			int r = (int) lrintf(hypotf(dx, dy));
			if (r >= WW_RN) r = WW_RN - 1;
			uint32_t c;
			if (W->ringOn[r]) c = W->ring[r];
			else {
				int sx = (int) lrintf(WW_CX + dx * ca + dy * sa), sy = (int) lrintf(WW_CY - dx * sa + dy * ca);
				int ix = sx - W->ix, iy = sy - W->iy;
				if (ix >= 0 && iy >= 0 && ix < W->iw && iy < W->ih && (W->icon[iy * W->iw + ix] >> 24)) c = W->icon[iy * W->iw + ix] & 0xFFFFFF;
				else c = W->chk[(((sx >= 0 ? sx : sx - (WW_TILE - 1)) / WW_TILE) + ((sy >= 0 ? sy : sy - (WW_TILE - 1)) / WW_TILE)) & 1];
			}
			out[y * GBA_W + x] = c | 0xFF000000;
		}
}

/* is the wheel what the second screen shows (Touch mode, once it's taken)? */
static bool ww_wheel_shown(void) {
	return ww.dial && !ww.tiltCart && ww.touch && ww.wheelReady && ww_can_touch();
}

/* ---- Gyro mode's second screen (WWT-2): the logo on white, tilting with the sensor's turning */
static void ww_logo_load(void) {
	/* (the logo is made in the background at the start: asked for again every half second until it's there) */
	if (ww.logo || (ww.logoTried && sec.frame < ww.logoRetry)) return;
	ww.logoTried = true;
	ww.logoRetry = sec.frame + 30;
	bool pixelArt = false;
	int sub = 1;
	SDL_Surface* lg = ui_logo_surface(cfg, romPath, emu.gameCode, emu.romCrc, &pixelArt, &sub);
	if (!lg) return;
	ww.logo = malloc((size_t) lg->w * lg->h * 4);
	if (ww.logo) {
		SDL_LockSurface(lg);
		for (int y = 0; y < lg->h; ++y) memcpy(ww.logo + (size_t) y * lg->w, (uint8_t*) lg->pixels + (size_t) y * lg->pitch, (size_t) lg->w * 4);
		SDL_UnlockSurface(lg);
		ww.logoW = lg->w, ww.logoH = lg->h;
		float fit = fminf(1.0f, fminf((float) GBA_W * sub / lg->w, (float) GBA_H * sub / lg->h));
		ww.logoK = (float) sub / fit; /* (source pixels to a screen pixel) */
	}
	SDL_FreeSurface(lg);
}

static bool ww_gyro_shown(void) {
	if (!ww.dial || (ww.touch && !ww.tiltCart) || !ww_can_touch()) return false; /* (a tilt cartridge: both modes, YTT-2) */
	ww_logo_load();
	return ww.logo != NULL;
}

static void ww_gyro_draw(float deg, uint32_t* out) {
	float a = deg * (float) (M_PI / 180.0), ca = cosf(a), sa = sinf(a);
	for (int y = 0; y < GBA_H; ++y)
		for (int x = 0; x < GBA_W; ++x) {
			float dx = x + 0.5f - GBA_W / 2.0f, dy = y + 0.5f - GBA_H / 2.0f - ww.lift;
			int sx = (int) floorf((dx * ca + dy * sa) * ww.logoK + ww.logoW / 2.0f);
			int sy = (int) floorf((-dx * sa + dy * ca) * ww.logoK + ww.logoH / 2.0f);
			uint32_t c = 0xFFFFFFFF;
			if (sx >= 0 && sy >= 0 && sx < ww.logoW && sy < ww.logoH) {
				uint8_t* p = (uint8_t*) &ww.logo[sy * ww.logoW + sx]; /* RGBA bytes */
				int al = p[3], o = 0xFF;
				c = 0xFF000000 | (uint32_t) (o + (p[2] - o) * al / 255) << 16 | (uint32_t) (o + (p[1] - o) * al / 255) << 8 | (uint32_t) (o + (p[0] - o) * al / 255);
			}
			out[y * GBA_W + x] = c;
		}
}

/* ---- Yoshi Topsy-Turvy's second screen in a level (YTT-2, the owner's design, Dec 21): drawn from the game's own
 * video memory each frame, the game screen untouched: BG1 (the sky) dimmed behind, BG3 (the HUD bar) and its apple
 * sprites where the game has them, Yoshi's own sprite (the 256-colour 64 x 64 one) half as large again in the middle,
 * turned with the console, and "Press L and R to tilt!" along the top in GBA DS's pixel font (an exception, YTT-8).
 * A level is told by its layers: DISPCNT BG0, BG1, BG3 and sprites on, BG3CNT 0x1E08 (the HUD's), and the sprite. */
#define YT_SCALE 2.0f /* (the owner's ask, Dec 24: twice as large, the line of text moved to the game screen's bar) */
static uint32_t yt_rgb(uint16_t c) {
	unsigned r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
	return 0xFF000000u | ((b << 3 | b >> 2) << 16) | ((g << 3 | g >> 2) << 8) | (r << 3 | r >> 2);
}
/* a text BG's pixel at the screen's x, y: its colour index (0: see-through) and palette entry in pal */
static int yt_bg_px(const uint8_t* vram, uint16_t cnt, int hofs, int vofs, int x, int y, int* pal) {
	static const int W[4] = { 256, 512, 256, 512 }, H[4] = { 256, 256, 512, 512 };
	int sz = cnt >> 14, mx = (x + hofs) & (W[sz] - 1), my = (y + vofs) & (H[sz] - 1);
	int blk = sz == 1 ? mx / 256 : sz == 2 ? my / 256 : sz == 3 ? mx / 256 + (my / 256) * 2 : 0;
	uint32_t ea = ((cnt >> 8) & 31) * 0x800 + blk * 0x800 + (((my & 255) / 8) * 32 + (mx & 255) / 8) * 2;
	uint16_t en = vram[ea] | vram[ea + 1] << 8;
	int px = mx & 7, py = my & 7;
	if (en & 0x400) px = 7 - px;
	if (en & 0x800) py = 7 - py;
	uint32_t cb = ((cnt >> 2) & 3) * 0x4000;
	int tile = en & 0x3FF, idx;
	if (cnt & 0x80) {
		idx = vram[(cb + tile * 64 + py * 8 + px) & 0xFFFF];
		*pal = idx;
	} else {
		uint8_t b = vram[(cb + tile * 32 + py * 4 + px / 2) & 0xFFFF];
		idx = px & 1 ? b >> 4 : b & 15;
		*pal = (en >> 12) * 16 + idx;
	}
	return idx;
}
static const int ytObjW[3][4] = { { 8, 16, 32, 64 }, { 16, 32, 32, 64 }, { 8, 8, 16, 32 } };
static const int ytObjH[3][4] = { { 8, 16, 32, 64 }, { 8, 8, 16, 32 }, { 16, 32, 32, 64 } };
/* a sprite's pixel at u, v of its own w x h (flips applied): its OBJ palette entry, or -1 */
static int yt_obj_px(const uint8_t* vram, const uint16_t* a, bool oneD, int u, int v) {
	int shape = a[0] >> 14, size = a[1] >> 14, w = ytObjW[shape % 3][size], h = ytObjH[shape % 3][size];
	(void) h;
	if (a[1] & 0x1000) u = w - 1 - u;
	if (a[1] & 0x2000) v = h - 1 - v;
	bool c256 = a[0] & 0x2000;
	int tile = a[2] & 0x3FF, tx = u / 8, ty = v / 8, px = u & 7, py = v & 7;
	uint32_t base = 0x10000;
	if (c256) {
		uint32_t t = oneD ? tile * 32 + (ty * (w / 8) + tx) * 64 : (tile + ty * 32 + tx * 2) * 32;
		int idx = vram[(base + t + py * 8 + px) & 0x17FFF];
		return idx ? idx : -1;
	}
	uint32_t t = (oneD ? tile + ty * (w / 8) + tx : tile + ty * 32 + tx) * 32;
	uint8_t b = vram[(base + t + py * 4 + px / 2) & 0x17FFF];
	int idx = px & 1 ? b >> 4 : b & 15;
	return idx ? (a[2] >> 12) * 16 + idx : -1;
}
/* is this a level, and which sprite is Yoshi (-1: none) */
static int yt_level(uint16_t* oam) {
	if ((emu_io16(&emu, 0) & 0x1B00) != 0x1B00 || emu_io16(&emu, 0x0E) != 0x1E08) return -1;
	emu_oam_read(&emu, oam);
	for (int i = 0; i < 128; ++i) {
		const uint16_t* a = &oam[i * 4];
		if ((a[0] & 0x300) == 0x200) continue; /* (hidden) */
		if ((a[0] & 0x2000) && (a[0] >> 14) == 0 && (a[1] >> 14) == 3) return i;
	}
	return -1;
}
/* a line of GBA DS's pixel font, centred, white (dimmed by dim, of 256), outlined in black, into a picture GBA_W wide and
 * rows high, its top row y0 */
static void yt_text_at(uint32_t* out, int rows, int y0, const char* t, uint32_t dim) {
	const PixFont* f = &pixfont_large;
	int w = pixfont_width(f, t), x0 = (GBA_W - w) / 2;
	static uint8_t ink[GBA_H][GBA_W];
	memset(ink, 0, sizeof(ink));
	int x = x0;
	for (const char* c = t; *c; ++c) {
		if (*c == ' ') { x += f->space; continue; }
		const PixGlyph* g = &f->g[(unsigned char) *c - 32];
		for (int r = 0; r < f->height; ++r)
			for (int k = 0; k < g->w; ++k)
				if (g->row[r] >> (g->w - 1 - k) & 1) {
					int px = x + k, py = y0 + r;
					if (px >= 0 && px < GBA_W && py >= 0 && py < rows) ink[py][px] = 1;
				}
		x += g->w + 1;
	}
	for (int y = 0; y < rows; ++y)
		for (int xx = 0; xx < GBA_W; ++xx) {
			if (ink[y][xx]) continue;
			bool edge = false;
			for (int dy = -1; dy <= 1 && !edge; ++dy)
				for (int dx = -1; dx <= 1 && !edge; ++dx) {
					int yy = y + dy, xxx = xx + dx;
					edge = yy >= 0 && yy < rows && xxx >= 0 && xxx < GBA_W && ink[yy][xxx];
				}
			if (edge) out[y * GBA_W + xx] = 0xFF000000u;
		}
	uint32_t white = dim >= 255 ? 255 : dim;
	for (int y = 0; y < rows; ++y)
		for (int xx = 0; xx < GBA_W; ++xx)
			if (ink[y][xx]) out[y * GBA_W + xx] = 0xFF000000u | white << 16 | white << 8 | white;
}
/* (the still: the sky and Yoshi's sprite taken once as a level comes up, kept until it ends or a state is loaded;
 * the owner's note, Dec 22: the game's text boxes came through live) */
static struct {
	bool have;
	uint32_t sky[GBA_W * GBA_H];
	uint32_t spr[64 * 64];
	int bx0, by0, bx1, by1;
	bool noYoshi; /* (no sprite of his on the screen as it was taken) */
	uint32_t lum; /* (the palette's brightness as it was taken: YTT-2's fades) */
} ytStill;
static uint32_t ytLast[GBA_W * GBA_H];
static bool ytLastHave;
static int ytMiss;
#define YT_TALL 92.0f /* (Yoshi's most rows on the second screen: YTT-2) */
#define YT_TEXT_ROW 5 /* (the line's top row on the second screen: YTT-10) */
#define YT_HUD_ROW 128 /* (BG3 from this row down: the HUD's bar; its text boxes are above it) */

/* the picture; false when it isn't a level (the logo instead) */
static bool yt_draw(uint32_t* out) {
	static uint16_t oam[512];
	int yi = yt_level(oam);
	bool level = yi >= 0;
	if (!level && yt_play(oam)) {
		/* (Yoshi as he is here: the 256-colour sprite, of any size; -1 while he's off the screen) */
		level = true;
		for (int i = 127; i >= 0; --i)
			if ((oam[i * 4] & 0x300) != 0x200 && (oam[i * 4] & 0x2000) && (oam[i * 4] >> 14) < 3) yi = i;
	}
	if (ytStillDrop) ytStill.have = false, ytStillDrop = false, ytLastHave = false;
	if (!level) {
		/* (a moment between a level's screens fails the test for a frame or so: the last picture held, YT_HOLD frames,
		 * not the logo: the owner's note, Dec 23) */
		if (ytLastHave && ++ytMiss <= YT_HOLD) {
			memcpy(out, ytLast, sizeof(ytLast));
			return true;
		}
		ytStill.have = false, ytLastHave = false;
		return false;
	}
	ytMiss = 0;
	/* (a new stage: its header changes (its size and the camera's reach); the new stage's sky and Yoshi taken, and its
	 * fill colour chosen again, after the page turn between a level's stages: the owner's report of Dec 23) */
	uint32_t stage = yt_stage();
	if (stage != ytStage) ytStill.have = false, ytStage = stage;
	const uint8_t* vram = (const uint8_t*) emu_vram(&emu);
	uint32_t pal[512];
	for (int i = 0; i < 512; ++i) pal[i] = yt_rgb(emu_read16(&emu, 0x05000000 + i * 2));
	uint16_t cnt1 = emu_io16(&emu, 0x0A), cnt3 = emu_io16(&emu, 0x0E);
	int h1 = emu_io16(&emu, 0x14) & 511, v1 = emu_io16(&emu, 0x16) & 511, h3 = emu_io16(&emu, 0x1C) & 511, v3 = emu_io16(&emu, 0x1E) & 511;
	bool oneD = emu_io16(&emu, 0) & 0x40;
	/* the palette's brightness: the game fades a level in and out by its colours; the still (taken from them) taken again
	 * once they're clearly brighter than they were (taken while the level faded in, Yoshi was a black shape: the owner's
	 * report of Dec 24), and the whole picture dimmed with them as they fade (only the bar faded with the game) */
	uint32_t lum = 0;
	for (int i = 0; i < 512; ++i) lum += (pal[i] & 255) + ((pal[i] >> 8) & 255) + ((pal[i] >> 16) & 255);
	if (ytStill.have && (lum > ytStill.lum + ytStill.lum / 10 || (ytStill.noYoshi && yi >= 0))) ytStill.have = false;
	if (!ytStill.have) {
		/* the sky at half strength, and Yoshi's sprite (his pixels' box), taken once */
		uint16_t disp = emu_io16(&emu, 0);
		if (!(disp & 0x200)) {
			/* (a page with no BG1, its sky on BG2, or on BG0: with no BG2, or where BG2 is only the walls beside a pole
			 * (2-4, part 2), which left a flat sky of the game's unused colour) */
			int b = disp & 0x400 ? 2 : 0;
			if (b && (disp & 0x100)) {
				uint16_t c2 = emu_io16(&emu, 0x0C);
				int h2 = emu_io16(&emu, 0x18) & 511, v2 = emu_io16(&emu, 0x1A) & 511, n = 0, p;
				for (int y = 0; y < YT_HUD_ROW; ++y)
					for (int x = 0; x < GBA_W; ++x) n += yt_bg_px(vram, c2, h2, v2, x, y, &p) != 0;
				if (n < GBA_W * YT_HUD_ROW / 2) b = 0;
			}
			cnt1 = emu_io16(&emu, 8 + b * 2), h1 = emu_io16(&emu, 0x10 + b * 4) & 511, v1 = emu_io16(&emu, 0x12 + b * 4) & 511;
		}
		for (int y = 0; y < GBA_H; ++y)
			for (int x = 0; x < GBA_W; ++x) {
				int p;
				uint32_t c = yt_bg_px(vram, cnt1, h1, v1, x, y, &p) ? pal[p] : pal[0];
				ytStill.sky[y * GBA_W + x] = 0xFF000000u | ((c >> 1) & 0x7F7F7Fu);
			}
		const uint16_t* ya = &oam[(yi < 0 ? 0 : yi) * 4];
		int yw = yi < 0 ? 0 : ytObjW[ya[0] >> 14][ya[1] >> 14], yh = yi < 0 ? 0 : ytObjH[ya[0] >> 14][ya[1] >> 14];
		ytStill.noYoshi = yi < 0;
		uint16_t yf[3] = { ya[0], ya[0] & 0x100 ? ya[1] & 0xC1FF : ya[1], ya[2] }; /* (turned by the hardware: no flips, his picture as it is) */
		ytStill.bx0 = ytStill.by0 = 64, ytStill.bx1 = ytStill.by1 = -1;
		for (int v = 0; v < 64; ++v)
			for (int u = 0; u < 64; ++u) {
				int pe = u < yw && v < yh ? yt_obj_px(vram, yf, oneD, u, v) : -1;
				ytStill.spr[v * 64 + u] = pe >= 0 ? pal[256 + pe] : 0;
				if (pe >= 0)
					ytStill.bx0 = SDL_min(ytStill.bx0, u), ytStill.by0 = SDL_min(ytStill.by0, v),
					ytStill.bx1 = SDL_max(ytStill.bx1, u), ytStill.by1 = SDL_max(ytStill.by1, v);
			}
		ytStill.have = true, ytStill.lum = lum;
		fprintf(stderr, "frame %llu: yoshi: the sky and Yoshi taken for the second screen (YTT-2)\n", (unsigned long long) sec.frame);
	}
	memcpy(out, ytStill.sky, sizeof(ytStill.sky));
	/* the HUD's bar, live, from its row down; held as it last was while the game has it mostly cleared (its page turn
	 * between a level's stages: the bar flickered, the owner's report of Dec 23) */
	int barPx = 0;
	for (int y = YT_HUD_ROW; y < GBA_H; ++y)
		for (int x = 0; x < GBA_W; ++x) {
			int p;
			if (yt_bg_px(vram, cnt3, h3, v3, x, y, &p)) out[y * GBA_W + x] = pal[p], ++barPx;
		}
	if (barPx < GBA_W * (GBA_H - YT_HUD_ROW) / 2 && ytLastHave)
		memcpy(&out[YT_HUD_ROW * GBA_W], &ytLast[YT_HUD_ROW * GBA_W], sizeof(uint32_t) * GBA_W * (GBA_H - YT_HUD_ROW));
	/* the HUD's sprites: the ones of BG3's priority over the bar's rows (the apples) */
	for (int i = 0; i < 128; ++i) {
		const uint16_t* a = &oam[i * 4];
		if (i == yi || (a[0] & 0x300) == 0x200 || (a[0] & 0x100)) continue;
		int y = a[0] & 255, x = a[1] & 511, shape = a[0] >> 14, size = a[1] >> 14;
		if (shape > 2) continue;
		int w = ytObjW[shape][size], h = ytObjH[shape][size];
		if (y >= 160) y -= 256;
		if (x >= 240) x -= 512;
		if (y < 96 || ((a[2] >> 10) & 3) != (cnt3 & 3)) continue;
		for (int v = 0; v < h; ++v)
			for (int u = 0; u < w; ++u) {
				int sx = x + u, sy = y + v;
				if (sx < 0 || sy < 0 || sx >= GBA_W || sy >= GBA_H) continue;
				int pe = yt_obj_px(vram, a, oneD, u, v);
				if (pe >= 0) out[sy * GBA_W + sx] = pal[256 + pe];
			}
	}
	/* Yoshi: the still of his sprite (his pixels' box), drawn twice as large about its middle, turned with the console */
	const uint32_t* spr = ytStill.spr;
	int bx0 = ytStill.bx0, by0 = ytStill.by0, bx1 = ytStill.bx1, by1 = ytStill.by1;
	if (bx1 >= 0) {
		float cx = (bx0 + bx1 + 1) / 2.0f, cy = (by0 + by1 + 1) / 2.0f, ox = GBA_W / 2.0f, oy = 62.0f;
		float rad = ww.angle * (float) (M_PI / 180.0), ca = cosf(rad), sa = sinf(rad);
		/* (a taller Yoshi, the balloon he turns into, smaller, clear of the bar and, with the full screen patch, of the line above him) */
		float big = YT_SCALE, box = (float) SDL_max(bx1 + 1 - bx0, by1 + 1 - by0);
		if (box * big > YT_TALL) big = YT_TALL / box;
		int reach = (int) (YT_SCALE * 46);
		for (int y = (int) oy - reach; y < (int) oy + reach; ++y)
			for (int x = (int) ox - reach; x < (int) ox + reach; ++x) {
				if (x < 0 || y < 0 || x >= GBA_W || y >= GBA_H) continue;
				float dx = x + 0.5f - ox, dy = y + 0.5f - oy;
				int u = (int) floorf((dx * ca + dy * sa) / big + cx), v = (int) floorf((-dx * sa + dy * ca) / big + cy);
				if (u < 0 || v < 0 || u >= 64 || v >= 64 || !spr[v * 64 + u]) continue;
				out[y * GBA_W + x] = spr[v * 64 + u];
			}
	}
	/* (no bar on the game screen for GBA DS's line: at the top here, as it was before Dec 24, and it fades with the rest) */
	if (ytFull) yt_text_at(out, GBA_H, YT_TEXT_ROW, "Press L and R to tilt!", 256);
	if (lum < ytStill.lum - ytStill.lum / 32) {
		/* (fading: everything as dim as the game's colours; the bar, live, goes a little faster) */
		uint32_t f = ytStill.lum ? (uint32_t) ((uint64_t) lum * 256 / ytStill.lum) : 0;
		for (int i = 0; i < GBA_W * GBA_H; ++i) {
			uint32_t c = out[i];
			out[i] = 0xFF000000u | ((((c & 255) * f) >> 8) & 255) | (((((c >> 8) & 255) * f) >> 8) << 8) | (((((c >> 16) & 255) * f) >> 8) << 16);
		}
	}
	memcpy(ytLast, out, sizeof(ytLast));
	ytLastHave = true;
	return true;
}

static void ww_tex_make(bool* fresh) {
	for (int v = 0; v < nViews; ++v) {
		if (ww.tex[v] && ww.texRen[v] != views[v].ren) ww.tex[v] = NULL;
		if (!ww.tex[v]) {
			ww.tex[v] = SDL_CreateTexture(views[v].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, GBA_W, GBA_H);
			ww.texRen[v] = views[v].ren;
			if (!ww.tex[v]) continue;
			SDL_SetTextureBlendMode(ww.tex[v], SDL_BLENDMODE_NONE);
			*fresh = true;
		}
	}
}

static void ww_gyro_update(void) {
	bool fresh = false;
	ww_tex_make(&fresh);
	if (yt_gba() && yt_draw(ww.px)) {
		/* (Yoshi in a level: drawn every frame, the HUD and the sky are the game's as they are) */
		ww.shownTilt = 1000, ww.dirty = true;
		for (int v = 0; v < nViews; ++v)
			if (ww.tex[v]) ui_update_texture(ww.tex[v], ww.px, GBA_W * 4);
		return;
	}
	float t = ww.tiltCart ? ww.angle : ww.tilt; /* (a tilt cartridge: the angle the game is given, YTT-2) */
	if (!fresh && !ww.dirty && ww.shownTilt == t && ww.shownLift == ww.lift) return;
	ww_gyro_draw(t, ww.px);
	ww.shownTilt = t, ww.shownLift = ww.lift, ww.shownAngle = 1000, ww.dirty = false;
	for (int v = 0; v < nViews; ++v)
		if (ww.tex[v]) ui_update_texture(ww.tex[v], ww.px, GBA_W * 4);
}

/* the wheel's picture for this frame, on every view's texture */
static void ww_wheel_update(void) {
	bool fresh = false;
	ww_tex_make(&fresh);
	if (!fresh && !ww.dirty && ww.shownAngle == ww.angle) return;
	ww_wheel_draw(&ww.wheel, ww.angle, ww.px);
	ww.shownAngle = ww.angle, ww.shownTilt = 1000, ww.dirty = false;
	for (int v = 0; v < nViews; ++v)
		if (ww.tex[v]) ui_update_texture(ww.tex[v], ww.px, GBA_W * 4);
}

/* ---- starting and ending (a game starts, a state loads, the game ends) */
static void ww_setup(const MapProfile* lp, const char* rom) {
	ww_wheel_stop();
	ww.dial = lp && (lp->gyroDial || lp->tiltDial);
	ww.tiltCart = lp && lp->tiltDial;
	ww.gbTilt = ww.tiltCart && emu_is_gb(&emu);
	if (ytHudOff) emu_hud_split(&emu, false, 0, NULL, 0, ytHudPx); /* (YTT-9: switched again on the next frame if wanted) */
	ytHudOff = false;
	EmuFull full;
	ytFull = ww.tiltCart && !ww.gbTilt && emu_full_find(&emu, &full);
	if (ytFull) fprintf(stderr, "yoshi: the full screen patch, the bar off the game screen (YTT-10)\n");
	ww.flick = 0, ww.rWas = false, ww.shoulder = 0;
	wwBarRow = false; /* (WWT-7, the slider, retired) */
	ww.touch = false, ww.down = false, ww.target = 0, ww.gameAngle = 0, ww.dirKnown = false, ww.angle = 0, ww.tilt = 0, ww.resid = 0, ww.press = WWP_NONE, ww.dirty = true, ww.shownAngle = ww.shownTilt = 1000, ww.lift = 0;
	free(ww.logo), ww.logo = NULL, ww.logoTried = false;
	if (!ww.dial) {
		ww_sensor_close();
		yt_accel_close();
		return;
	}
	if (ww.tiltCart) {
		/* (no wheel, no motor of its own: L and R, and the device's accelerometer where it has one, YTT-3) */
		ww_rest();
		fprintf(stderr, "tilt: tilt cartridge: L and R tilt it, both together a flick (YTT-3)\n");
		if (!emu_is_gb(&emu)) yt_accel_open();
		return;
	}
	ww_cfg_load();
	ww_sensor_open();
	snprintf(ww.rom, sizeof(ww.rom), "%s", rom);
	fprintf(stderr, "gyro: build 8: the buttons are drawn under the RetroAchievements banner, the logo is asked for until it is there\n");
	ww.rumPulses = 0;
	if (!game_has_key("rumble_strength")) {
		/* (off unless this game has a Rumble strength of its own: the row reads Off; the value for all games is
		 * put back when the game ends, as for every per-game setting) */
		cfg->rumbleStrength = 0;
		fprintf(stderr, "rumble: off in this game (no Rumble strength of its own; WWT-11)\n");
	} else {
		fprintf(stderr, "rumble: this game's own Rumble strength %d%%: one 100 ms pulse at a time, one command each (WWT-11)\n", cfg->rumbleStrength);
	}
	fprintf(stderr, "gyro: dial on (turned round the wheel), sensor scale %d%%%s\n", ww.scale, ww.invert ? ", inverted" : "");
	if (ww_can_touch()) {
		/* the wheel is taken in the background, or inline in the tests (and where there are no threads) so that
		 * runs are exact */
#ifndef __wasi__
		if (!getenv("GBADS_SYNC")) {
			ww.threadStarted = pthread_create(&ww.thread, NULL, ww_wheel_thread, NULL) == 0;
			if (ww.threadStarted) return;
		}
#endif
		ww_wheel_thread(NULL);
	}
}

static void ww_free(void) {
	if (ww.dial && ww.rumPulses) fprintf(stderr, "rumble: %ld pulses sent this run (WWT-11)\n", ww.rumPulses);
	wwBarRow = false;
	free(ww.logo), ww.logo = NULL, ww.logoTried = false;
	ww_wheel_stop();
	ww_sensor_close();
	for (int v = 0; v < 2; ++v) {
		if (ww.tex[v]) SDL_DestroyTexture(ww.tex[v]);
		if (ww.cvTex[v]) SDL_DestroyTexture(ww.cvTex[v]);
		ww.tex[v] = ww.cvTex[v] = NULL;
	}
	ww.dial = false;
}

/* ---- the buttons and the slider (WWT-3, WWT-7, WWT-9), drawn on the quick bar's canvas at the second
 * screen's own pixel size, in the toggle button's look and place (GEN-14) but larger */
static int ww_ui_screen(void) {
	if (!ww_can_touch() || yt_gba() || menuOpen || barOpen || barShown > 0) return -1;
	int s = 1 - game_screen();
	return s == ui_touch_screen() ? s : -1;
}

static SDL_Rect wwPause; /* (set by ww_ui_geom) */

/* the key (and Pause) in the canvas's pixels: along the top of the picture, so the bottom edge is free for the quick bar's
 * swipe. The key is where the contextual toggle's button goes (Settings: left, centre, right; GEN-14), Pause in the
 * opposite corner (bottom right... top right when the key is centred or at the left) */
static void ww_ui_geom(SDL_Rect* key) {
	bool right = !strcmp(cfg->toggleButton, "right"), centre = !strcmp(cfg->toggleButton, "center");
	int kx = right ? GBA_W - 6 - WW_KEY_W : centre ? (GBA_W - WW_KEY_W) / 2 : 6;
	*key = (SDL_Rect) { kx, 6, WW_KEY_W, WW_KEY_H };
	wwPause = (SDL_Rect) { right ? 6 : GBA_W - 6 - WW_KEY_W, 6, WW_KEY_W, WW_KEY_H };
}

/* a canvas rect on the screen (its own pixels), grown by pad GBA pixels */
static SDL_Rect ww_on_screen(int s, SDL_Rect r, int pad) {
	SDL_Rect pic = bar_pic_full(s);
	float u = (float) pic.w / GBA_W;
	return (SDL_Rect) { pic.x + (int) ((r.x - pad) * u), pic.y + (int) ((r.y - pad) * u), (int) ((r.w + 2 * pad) * u), (int) ((r.h + 2 * pad) * u) };
}

static bool ww_ui_hit(int s, int x, int y, int what) { /* 0 the key, 2 Pause (Touch mode only) */
	SDL_Rect key;
	ww_ui_geom(&key);
	SDL_Rect r = what == 2 && ww.touch ? wwPause : key;
	SDL_Rect sr = ww_on_screen(s, r, 3);
	SDL_Point pt = { x, y };
	return SDL_PointInRect(&pt, &sr);
}

static void draw_ww_ui(void) {
	int s = ww_ui_screen();
	if (s < 0) return;
	SDL_Rect key;
	ww_ui_geom(&key);
	cvBuf = ww.cv, cvRows = WW_ROWS;
	memset(ww.cv, 0, sizeof(ww.cv));
	cv_key(key, ww.press == WWP_BUTTON ? KEY_SEL : KEY_PLAIN);
	cv_label(key.x + key.w / 2, key.y + key.h / 2, true, ww.tiltCart ? (ww.touch ? "Tilt" : "Touch") : ww.touch ? "Gyro!" : "Touch!", ui_key_ink(), key.w - 6);
	if (ww.touch) {
		cv_key(wwPause, ww.press == WWP_PAUSE ? KEY_SEL : KEY_PLAIN);
		cv_label(wwPause.x + wwPause.w / 2, wwPause.y + wwPause.h / 2, true, ww.tiltCart ? "Menu" : "Pause", ui_key_ink(), wwPause.w - 6);
	}
	cvBuf = barPx, cvRows = GBA_H;
	for (int v = 0; v < nViews; ++v) {
		if (ww.cvTex[v] && ww.cvTexRen[v] != views[v].ren) ww.cvTex[v] = NULL;
		if (!ww.cvTex[v]) {
			ww.cvTex[v] = SDL_CreateTexture(views[v].ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, GBA_W, WW_ROWS);
			ww.cvTexRen[v] = views[v].ren;
			if (!ww.cvTex[v]) continue;
			SDL_SetTextureBlendMode(ww.cvTex[v], SDL_BLENDMODE_BLEND);
			SDL_SetTextureScaleMode(ww.cvTex[v], SDL_ScaleModeNearest);
		}
		SDL_SetTextureAlphaMod(ww.cvTex[v], 189); /* 74%, as the toggle's button */
		ui_update_texture_plain(ww.cvTex[v], ww.cv, GBA_W * 4);
	}
	SDL_Rect pic = bar_pic_full(s), sr = screens[s].rect, clip = { sr.x, sr.y, sr.w, sr.h };
	SDL_Rect canvas = { pic.x, pic.y, pic.w, (int) ((float) pic.w / GBA_W * WW_ROWS + 0.5f) };
	ui_clip(s, &clip);
	ui_image(s, ww.cvTex, GBA_W, WW_ROWS, "stretch", &canvas);
	ui_clip(s, NULL);
}

/* (the quick bar's sensitivity slider, WWT-7, is retired: the quick bar has no row for this game) */
static void ww_bar_draw(void) {
}

static bool ww_bar_tap(int s, int x, int y) {
	(void) s, (void) x, (void) y;
	return false;
}

/* where a point is from the wheel's centre, in GBA pixels; false if the picture has no size */
static bool ww_dial_offset(int s, int x, int y, float* dx, float* dy, float* u) {
	SDL_Rect pic = ui_image_rect(s, GBA_W, GBA_H, map_scale()); /* (where the wheel is drawn) */
	*u = (float) pic.w / GBA_W;
	if (*u <= 0) return false;
	float cx = ww.tiltCart ? GBA_W / 2.0f : WW_CX + 0.5f, cy = ww.tiltCart ? GBA_H / 2.0f : WW_CY + 0.5f; /* (a tilt cartridge: the logo's centre, YTT-4) */
	*dx = ((float) x - pic.x) / *u - cx, *dy = ((float) y - pic.y) / *u - cy;
	return true;
}

/* the finger's direction from the wheel's centre, in degrees clockwise from the right (the screen's y runs
 * down); false within WW_DEAD_R of the centre, where it's too unsteady to read (WWT-5) */
static bool ww_dial_dir(int s, int x, int y, float* deg) {
	float dx, dy, u;
	if (!ww_dial_offset(s, x, y, &dx, &dy, &u) || hypotf(dx, dy) < WW_DEAD_R) return false;
	*deg = atan2f(dy, dx) * (float) (180.0 / M_PI);
	return true;
}

/* a finger on the dial moved: the dial turns by as much as it went round the centre (WWT-5) */
static void ww_dial_move(int s, int x, int y) {
	float d;
	if (!ww_dial_dir(s, x, y, &d)) {
		ww.dirKnown = false; /* (at the centre: held, read again from where it comes out) */
		return;
	}
	if (ww.dirKnown) {
		float step = d - ww.lastDir;
		while (step > 180.0f) step -= 360.0f;
		while (step < -180.0f) step += 360.0f;
		ww.target += step;
	}
	ww.lastDir = d, ww.dirKnown = true;
}

/* ---- touches (WWT-5, WWT-8): true when the event is the dial's or one of the buttons' */
static bool ww_pointer(const Pointer* p) {
	if (!ww_can_touch() || yt_gba() || barOpen || barShown > 0) return false;
	int ts = ui_touch_screen();
	float u = ui_px(ts);
	if (p->kind == 1) {
		int s = ww_ui_screen();
		if (s >= 0 && p->screen == s) {
			if (ww_ui_hit(s, p->x, p->y, 0)) {
				ww.press = WWP_BUTTON;
				return true;
			}
			if (ww.touch && ww_ui_hit(s, p->x, p->y, 2)) {
				ww.press = WWP_PAUSE;
				return true;
			}
		}
		if (!ww.touch || p->screen != ts) return false; /* (Gyro mode: a tap opens the menu as ever) */
		if (ww.gbTilt) return false; /* (a Game Boy tilt cartridge has no dial: Touch mode's drag is gb_tilt.inc's, KTT-4) */
		if (p->y >= screens[ts].rect.h - u * 36) return false; /* (the bottom edge: the quick bar's swipe) */
		ww.press = WWP_DIAL, ww.down = true, ww.dirKnown = false;
		ww.downX = p->x, ww.downY = p->y, ww.downFrame = sec.frame, ww.moved = 0;
		ww_dial_move(ts, p->x, p->y); /* (where it went down: the turn is counted from there) */
		fprintf(stderr, "frame %llu: dial: grabbed at %.1f degrees\n", (unsigned long long) sec.frame, ww.target);
		return true;
	}
	if (ww.press == WWP_NONE) return false;
	if (p->kind == 3) {
		if (ww.press == WWP_DIAL) {
			float dx, dy, u;
			if (ww_dial_offset(ts, p->x, p->y, &dx, &dy, &u)) ww.moved = fmaxf(ww.moved, hypotf((float) (p->x - ww.downX), (float) (p->y - ww.downY)) / u);
			ww_dial_move(ts, p->x, p->y);
		}
		return true;
	}
	if (p->kind == 2) {
		int press = ww.press;
		ww.press = WWP_NONE;
		if (press == WWP_DIAL) {
			ww.down = false;
			float dx, dy, u;
			if (ww.moved < WW_TAP_MOVE && sec.frame - ww.downFrame <= WW_TAP_FRAMES && ww_dial_offset(ts, ww.downX, ww.downY, &dx, &dy, &u) && hypotf(dx, dy) <= WW_DISC_R) {
				/* a tap on the pink circle: upright again, the shorter way round (WWT-5) */
				float from = ww.target;
				ww.target -= remainderf(ww.target, 360.0f);
				ww.angle = ww.target; /* (at once, WWT-5; the game chases it, WWT-6) */
				fprintf(stderr, "frame %llu: dial: tapped on the console: upright (%.1f -> %.1f degrees)\n", (unsigned long long) sec.frame, from, ww.target);
			} else {
				fprintf(stderr, "frame %llu: dial: let go at %.1f degrees (stays)\n", (unsigned long long) sec.frame, ww.target);
			}
		} else if (press == WWP_BUTTON) {
			int s = ww_ui_screen();
			if (s >= 0 && ww_ui_hit(s, p->x, p->y, 0)) ww_switch();
		} else if (press == WWP_PAUSE) {
			int s = ww_ui_screen();
			if (s >= 0 && ww_ui_hit(s, p->x, p->y, 2)) {
				fprintf(stderr, "frame %llu: pause button\n", (unsigned long long) sec.frame);
				open_menu();
				ignorePointerUp = true;
			}
		}
		return true;
	}
	return false;
}
