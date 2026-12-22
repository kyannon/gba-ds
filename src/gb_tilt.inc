/* A Game Boy cartridge's tilt sensor (docs/GAME-BOY.md GB-17; MBC7: Kirby Tilt 'n' Tumble). Included by
 * game.c after ww_twisted.inc, so it is one translation unit with it and adds nothing to the build lists.
 *
 * Each frame the game runs it is given a tilt (emu_set_tilt, in the cartridge's counts): the left stick's
 * (which then presses no D-pad in the game), plus a drag on the touchscreen's (an exception to principle 5:
 * the finger's offset from where it went down, like a stick), and R's flick (the top edge lifted for a few
 * frames: Kirby's jump). A tap on the touchscreen still opens the pause menu, on lifting (in Kirby's Touch
 * mode it is the flick instead, KTT-4). Only the game
 * being played is given anything: the hidden copies' cartridges read level. */

#define TILT_FULL 64          /* counts for the stick pushed all the way, or a drag of TILT_DRAG (about 35 degrees) */
#define TILT_DEAD 0.15f       /* the stick's dead zone (of its full push), about where it rests */
#define TILT_REST_MAX 0.35f   /* a stick resting further off than this when the game starts isn't taken as its rest */
#define TILT_DRAG 32.0f       /* a drag this many of the GBA's pixels from where the finger went down tilts all the way */
#define TILT_TAP_MOVE 4.0f    /* a touch that moves less than this many of the GBA's pixels... */
#define TILT_TAP_FRAMES 30    /* ...and lifts within this many frames is a tap: the pause menu */
#define TILT_FLICK 0x70       /* R's flick: the top edge lifted this many counts (the earth's pull)... */
#define TILT_FLICK_FRAMES 4   /* ...for this many frames, then back */
#define TILT_FALL 8           /* the forward reading falls at most this many counts a frame, but in the flick: a faster fall
                               * is the game's jump (Kirby jumps when the console's top edge is jerked up), which a finger
                               * lifted after a drag upwards, or the stick let go, made at once (KTT-3, KTT-4) */

static struct {
	bool on;      /* the game's cartridge has the sensor */
	bool down;    /* a finger is down on the touchscreen, claimed here */
	bool drag;    /* ...and has moved: it tilts */
	int downX, downY, x, y; /* (the touchscreen's pixels) */
	uint64_t downFrame;
	int flick;    /* frames of the flick left */
	bool rWas;
	int lastX, lastY;
	int tyWas;    /* the forward reading given last frame */
	bool restKnown;
	float restX, restY; /* where the stick rests (read as the game starts): its centre (KTT-3) */
} tilt;

static void tilt_setup(void) {
	memset(&tilt, 0, sizeof(tilt));
	tilt.on = emu_gb_tilt(&emu);
	if (tilt.on) fprintf(stderr, "tilt: the cartridge has a tilt sensor: the left stick and a drag on the touchscreen tilt it, R flicks it (GB-17)\n");
}

static float tilt_dead(float v) {
	float a = fabsf(v);
	if (a <= TILT_DEAD) return 0;
	return copysignf((a - TILT_DEAD) / (1.0f - TILT_DEAD), v);
}

/* every frame the game runs, with its keys (R is the flick's) */
static void tilt_step(uint32_t keys) {
	if (!tilt.on) return;
	float sx, sy;
	ui_left_stick(&sx, &sy);
	if (!tilt.restKnown) {
		/* (the stick's rest, as the game starts: a device's stick resting a little off centre would tip the console
		 * all the time; the owner's note, Dec 22: Kirby rolled down untouched) */
		tilt.restKnown = true;
		tilt.restX = fabsf(sx) <= TILT_REST_MAX ? sx : 0, tilt.restY = fabsf(sy) <= TILT_REST_MAX ? sy : 0;
		fprintf(stderr, "tilt: the stick rests at %.3f, %.3f%s\n", sx, sy,
		        fabsf(sx) > TILT_REST_MAX || fabsf(sy) > TILT_REST_MAX ? " (too far off to be its centre: not taken)" : ": its centre");
	}
	sx -= tilt.restX, sy -= tilt.restY;
	float x = tilt_dead(sx), y = -tilt_dead(sy); /* (the stick up: the top edge down, the ball rolls up the screen) */
	if (tilt.drag && (!ww.gbTilt || ww.touch)) { /* (with Tilt and Touch modes, KTT-4: the drag is Touch mode's) */
		float u = ui_px(ui_touch_screen());
		x += (float) (tilt.x - tilt.downX) / (u * TILT_DRAG);
		y -= (float) (tilt.y - tilt.downY) / (u * TILT_DRAG);
	}
	int tx = (int) lroundf(SDL_clamp(x, -1.0f, 1.0f) * TILT_FULL), ty = (int) lroundf(SDL_clamp(y, -1.0f, 1.0f) * TILT_FULL);
	bool r = keys & K_R;
	if (r && !tilt.rWas) tilt.flick = TILT_FLICK_FRAMES;
	tilt.rWas = r;
	if (tilt.flick > 0) ty = -TILT_FLICK, --tilt.flick;
	else if (ty < tilt.tyWas - TILT_FALL) ty = tilt.tyWas - TILT_FALL; /* (no jump the player didn't ask for) */
	tilt.tyWas = ty;
	if (debug && (abs(tx - tilt.lastX) >= 16 || abs(ty - tilt.lastY) >= 16 || (!tx && !ty && (tilt.lastX || tilt.lastY))))
		fprintf(stderr, "frame %llu: tilt %d, %d\n", (unsigned long long) sec.frame, tx, ty), tilt.lastX = tx, tilt.lastY = ty;
	emu_set_tilt(&emu, tx, ty);
	if (ww.gbTilt) {
		ww.angle = 35.0f * (float) tx / TILT_FULL; /* (the logo leans with the left-right tilt, KTT-2) */
		/* (and moves with the forward and back: up as the top edge goes down, the way the ball rolls, 20 of the GBA's
		 * pixels at a full tilt; down with the flick) */
		ww.lift = -20.0f * SDL_clamp((float) ty / TILT_FULL, -1.0f, 1.0f);
	}
}

/* the touchscreen in a tilt game (before "a tap opens the menu"): true if the touch is its */
static bool tilt_pointer(const Pointer* p) {
	if (!tilt.on || menuOpen || barOpen || barShown > 0) {
		if (tilt.down && p->kind == 2) tilt.down = tilt.drag = false;
		return false;
	}
	int ts = ui_touch_screen();
	float u = ui_px(ts);
	if (p->kind == 1) {
		if (p->screen != ts) return false;
		if (ww.gbTilt) {
			/* (Tilt and Touch modes, KTT-4: in Tilt mode a touch is as in any game; in Touch mode the drag is its,
			 * but not on the Tilt and Menu buttons) */
			int ws = ww_ui_screen();
			if (!ww.touch || (ws >= 0 && (ww_ui_hit(ws, p->x, p->y, 0) || ww_ui_hit(ws, p->x, p->y, 2)))) return false;
		}
		if (p->y >= screens[ts].rect.h - u * 36) return false; /* (the bottom edge: the quick bar's swipe) */
		tilt.down = true, tilt.drag = false;
		tilt.downX = tilt.x = p->x, tilt.downY = tilt.y = p->y, tilt.downFrame = sec.frame;
		return true;
	}
	if (!tilt.down) return false;
	if (p->kind == 3) {
		tilt.x = p->x, tilt.y = p->y;
		if (!tilt.drag && hypotf((float) (p->x - tilt.downX), (float) (p->y - tilt.downY)) >= u * TILT_TAP_MOVE) {
			tilt.drag = true;
			fprintf(stderr, "frame %llu: tilt: dragging\n", (unsigned long long) sec.frame);
		}
		return true;
	}
	if (p->kind == 2) {
		bool tap = !tilt.drag && sec.frame - tilt.downFrame <= TILT_TAP_FRAMES;
		tilt.down = tilt.drag = false;
		if (tap && ww.gbTilt && ww.touch) {
			/* (Touch mode, KTT-4: a tap is R's, the flick: Kirby's jump; the pause menu is the Menu button's) */
			tilt.flick = TILT_FLICK_FRAMES;
			fprintf(stderr, "frame %llu: tilt: a tap: the flick\n", (unsigned long long) sec.frame);
			return true;
		}
		if (tap && !cfg->menuHomeOnly) {
			open_menu();
			ignorePointerUp = false;
		}
		return true;
	}
	return false;
}
