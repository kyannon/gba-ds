/* GEN-38: first-person shooters played with two sticks, as on a console: the left stick walks and sidesteps, the
 * right one turns, R1 fires. (game.c's; a layout like the SNES's and the four-button one, kept in <game>.controls.)
 * The game only ever gets a GBA's buttons: what each thing is there right now is the profile's (controls.fps), from the
 * game's own control set. The right stick pushed part of the way presses the turn on and off, so it turns slowly. */

#define FPS_DEAD 0.22f  /* a stick at rest */
#define FPS_FULL 0.90f  /* the right stick from here on: the turn held */
#define FPS_ON 4        /* frames of a slow turn's press: these games look at the buttons every 2 to 4 frames */
#define FPS_OFF_MAX 18  /* and the longest pause between two */
#define FPS_TAP_FRAMES 8
#define FPS_GAP 4       /* a key already down let go this long, so the press is a new one */

enum { FB_FPS_FIRE, FB_FPS_L1, FB_FPS_BOTTOM, FB_FPS_LEFT, FB_FPS_TOP, FB_FPS_RIGHT, FB_FPS_SELECT, FB_FPS_START, FB_FPS_N };
static int fpsHere;      /* the FPS_ the game is in (after its last frame) */
static FpsKeys fpsKeys;
static struct {
	int8_t at[FB_FPS_N]; /* the layout each button went down in: 0 up, 1 the player's own, 2 this one */
	int tap[FB_FPS_N], gap[FB_FPS_N];
	uint32_t last;       /* the keys given last */
	int pulse[2], dir[2];
} fpsIn;

static bool ctl_fps(void) {
	return ctlProf && ctlProf->controls.fps && ui_two_sticks();
}

/* the layout is picked, and the game is where it applies */
static bool fps_live(void) {
	return ctlMode == CTL_FOUR && fpsHere != FPS_NOT && ctl_fps();
}

static void fps_reset(void) {
	fpsHere = FPS_NOT;
	memset(&fpsKeys, 0, sizeof(fpsKeys));
	memset(&fpsIn, 0, sizeof(fpsIn));
}

static void fps_look(void) {
	if (!ctlProf || !ctlProf->controls.fps) return;
	memset(&fpsKeys, 0, sizeof(fpsKeys));
	int was = fpsHere;
	fpsHere = ctlProf->controls.fps(&emu, &fpsKeys);
	if (debug && was != fpsHere && ctlMode == CTL_FOUR) {
		static const char* const names[] = { "not in play", "play", "aiming", "the game's map" };
		fprintf(stderr, "frame %llu: fps controls: %s\n", (unsigned long long) sec.frame, names[fpsHere]);
	}
}

/* one way of the right stick: 1, -1 or 0 this frame. Part of the way, FPS_ON frames on and the fewer off the further */
static int fps_axis(int a, float v) {
	const float m = fabsf(v);
	const int d = m < FPS_DEAD ? 0 : v > 0 ? 1 : -1;
	if (d != fpsIn.dir[a]) fpsIn.dir[a] = d, fpsIn.pulse[a] = 0; /* (at once in the new direction) */
	if (!d || m >= FPS_FULL) return d;
	const float left = (FPS_FULL - m) / (FPS_FULL - FPS_DEAD);
	const int off = 3 + (int) lroundf((FPS_OFF_MAX - 3) * left);
	const int at = fpsIn.pulse[a];
	fpsIn.pulse[a] = at + 1 >= FPS_ON + off ? 0 : at + 1;
	return at < FPS_ON ? d : 0;
}

/* The GBA's keys for this frame. now[], the hotkey's state and asGame as in snes_held_keys. Called once a frame. */
static uint32_t fps_held_keys(const bool* now, bool asGame, int modBtn, int comboHold) {
#define FPS_HELD(b) (now[b] && !suppress[b])
	const FpsKeys* k = &fpsKeys;
	const bool here = fpsHere != FPS_NOT;
	const int right = cfg->abSwap ? B_B : B_A, bottom = cfg->abSwap ? B_A : B_B;
	const bool down[FB_FPS_N] = { FPS_HELD(B_R) || FPS_HELD(B_R2), FPS_HELD(B_L) || FPS_HELD(B_L2), FPS_HELD(bottom), FPS_HELD(B_Y),
		                      FPS_HELD(B_X), FPS_HELD(right), FPS_HELD(B_SELECT), FPS_HELD(B_START) };
	const uint32_t gives[FB_FPS_N] = { k->fire, k->l1, k->bottom, k->leftBtn, k->top, k->rightBtn, k->select, K_START };
	const int own[FB_FPS_N] = { FB_R, FB_L, FB_BOTTOM, FB_LEFT, FB_TOP, FB_RIGHT, FB_SELECT, FB_START };
	uint32_t keys = 0, held = 0, drop = 0;
	bool alone = false, aims = fpsHere == FPS_AIM;
	for (int i = 0; i < FB_FPS_N; ++i) {
		const uint32_t g = gives[i] & 0x3FF;
		const bool mod = (i == FB_FPS_SELECT && (modBtn == B_SELECT || comboHold == B_SELECT)) || (i == FB_FPS_START && (modBtn == B_START || comboHold == B_START));
		if (down[i] && !fpsIn.at[i]) {
			fpsIn.at[i] = here ? 2 : 1;
			if (here && asGame && !mod) {
				if (gives[i] & FPS_TAP) fpsIn.tap[i] = FPS_TAP_FRAMES + FPS_GAP;
				fpsIn.gap[i] = g && (fpsIn.last & g) == g ? FPS_GAP : 0;
			}
		} else if (!down[i]) {
			fpsIn.at[i] = 0;
		}
		if (!here || !asGame || mod) {
			if (!here) fpsIn.tap[i] = fpsIn.gap[i] = 0;
			/* (menus: a button pressed there is the player's own; one still down from play does nothing) */
			if (down[i] && asGame && !mod && fpsIn.at[i] == 1 && (now[B_R] || i != FB_FPS_FIRE) && (now[B_L] || i != FB_FPS_L1)) keys |= fb_key(own[i]);
			continue;
		}
		if (fpsIn.at[i] == 1) continue; /* (pressed in a menu: nothing in play until it's pressed again) */
		const bool tap = gives[i] & FPS_TAP;
		if (fpsIn.gap[i] > 0) {
			--fpsIn.gap[i];
			drop |= g;
			if (tap) --fpsIn.tap[i];
			if (gives[i] & FPS_ALONE) alone = true;
			continue;
		}
		if (tap ? fpsIn.tap[i] <= 0 : !down[i]) continue;
		if (tap) {
			if (fpsIn.tap[i] > FPS_TAP_FRAMES) fpsIn.tap[i] = FPS_TAP_FRAMES;
			--fpsIn.tap[i];
		}
		held |= g;
		if (gives[i] & FPS_ALONE) alone = true;
		if (i == FB_FPS_L1 && k->l1Aims) aims = true;
	}
	if (here && asGame) {
		float lx, ly, rx, ry;
		ui_left_stick(&lx, &ly);
		ui_right_stick(&rx, &ry);
		const float m = sqrtf(lx * lx + ly * ly);
		/* eight ways, as a D-pad */
		const bool on = m > 0.30f;
		const int sx = on && fabsf(lx) > 0.383f * m ? (lx > 0 ? 1 : -1) : 0, sy = on && fabsf(ly) > 0.383f * m ? (ly > 0 ? 1 : -1) : 0;
		const int tx = fps_axis(0, rx), ty = aims ? fps_axis(1, ry) : 0;
		uint32_t move = 0, turn = 0;
		if (tx) turn |= tx > 0 ? k->right : k->left;
		if (aims) {
			if (ty) turn |= ty > 0 ? k->down : k->up;
			if (sy && fpsHere == FPS_AIM) move |= sy > 0 ? k->aimDown : k->aimUp;
		} else {
			if (sy) move |= sy > 0 ? k->down : k->up;
			if (sx && fpsHere == FPS_PLAY) {
				const uint32_t s = sx > 0 ? k->strafeR : k->strafeL;
				/* (a control set that sidesteps with the turn's own keys: turning comes first) */
				if (!(s & (k->left | k->right)) || !fpsIn.dir[0]) move |= s;
			}
			if (move && m > 0.80f) move |= k->run;
		}
		/* the D-pad as the game has it */
		uint32_t pad = 0;
		if (FPS_HELD(B_UP)) pad |= K_UP;
		if (FPS_HELD(B_DOWN)) pad |= K_DOWN;
		if (FPS_HELD(B_LEFT)) pad |= K_LEFT;
		if (FPS_HELD(B_RIGHT)) pad |= K_RIGHT;
		move |= pad;
		/* What moves the player never makes up a weapon button's keys by itself, or with a door's button held (Doom's
		 * PC conversion: A runs and opens doors, A with L or R changes weapon and doesn't sidestep). The run goes
		 * first; with the door's button down, the step does. */
		for (int i = 0; i < FB_FPS_N && !alone; ++i) {
			const uint32_t g = gives[i] & 0x3FF;
			if (!(gives[i] & FPS_ALONE) || !(g & (g - 1)) || ((move | held) & g) != g) continue;
			move &= ~(k->run & g & move & ~held ? k->run : g);
		}
		if (!alone) keys |= move | turn;
		keys = (keys & ~drop) | held;
	} else if (asGame) {
		keys |= fb_keys_in(now, false) & (K_UP | K_DOWN | K_LEFT | K_RIGHT);
	}
	fpsIn.last = keys;
	return keys;
#undef FPS_HELD
}
