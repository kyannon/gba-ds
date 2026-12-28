/* ---------------------------------------------------------------- 007: NightFire (A7OE)
 *
 * docs/games/007-nightfire.md. In a mission the second screen is the Objectives page from START's menu, opened on the
 * hidden copy, with the health dial, the ammunition and the weapon's picture moved onto it. What the game is doing is
 * told by the functions its loops leave on the stack and in their variables, as pointers into the ROM. */
#define NF_LOOP 0x03007ED4u  /* a mission's loop, play and START's pages alike */
#define NF_IN_MISSION 0x08009997u
#define NF_PAUSE 0x03007E60u /* the loop of START's menu */
#define NF_PAUSED 0x08017497u
#define NF_PAGE 0x03007E04u  /* the page of it that is up */
#define NF_PAGES 0x0800Bu /* (all of them are in this part of the ROM) */
#define NF_OBJECTIVES 0x0800BD5Bu
#define NF_KEYS 0x020232D0u  /* the control setting in force: a halfword of buttons for each thing (nf_fps) */
#define NF_FLOAT 0x02027318u /* how Bond moves: 0 on foot, 2 and 3 floating (under water, in space) */
#define NF_V_PLAY 0xF0000A50u
#define NF_V_PAUSE 0xF0000A51u
#define NF_V_OUT 0xF0000A52u

static uint32_t nf_virt(Emu* e, uint32_t addr) {
	const bool in = emu_read32(e, NF_LOOP) == NF_IN_MISSION, 
		/* (its loop's word is left on the stack for a frame now and then in play: the page's says the menu is really up) */
		paused = emu_read32(e, NF_PAUSE) == NF_PAUSED && emu_read32(e, NF_PAGE) >> 12 == NF_PAGES;
	switch (addr) {
	case NF_V_PLAY: return in && !paused;
	case NF_V_PAUSE: return in && paused;
	case NF_V_OUT: return !in;
	}
	return 0;
}

/* START, then A on Objectives, the menu's first line. The "A Continue" in the bar at its foot is left out: it's a
 * prompt for the game screen (NF-2). The page is one painted picture, so the bar there takes its colours from either
 * side of the words, row by row */
static const char* nf_compose(Emu* s, const void* state, uint32_t* out, int w, int h) {
	if (w != GBA_W || h != GBA_H) return "wrong size";
	if (!emu_state_load(s, state)) return "state load failed";
	emu_frame_blind(s, 0);
	if (!nf_virt(s, NF_V_PLAY)) return "not playing";
	for (int f = 0; f < 60 && !nf_virt(s, NF_V_PAUSE) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 < 6 ? K_START : 0);
	if (!nf_virt(s, NF_V_PAUSE)) return "START's menu didn't open";
	for (int f = 0; f < 120 && emu_read32(s, NF_PAGE) != NF_OBJECTIVES && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 >= 14 ? K_A : 0);
	if (emu_read32(s, NF_PAGE) != NF_OBJECTIVES) return "Objectives didn't open";
	aw_run_blind(s, 0, 24);
	/* the dots before the objectives glow brighter and brighter, then start again (68 frames): the page as they're at their
	 * brightest, so no picture has an objective without its dot */
	long best = -1;
	for (int f = 0; f < 76 && !emu_cancelled(s); ++f) {
		emu_frame(s, 0);
		if ((emu_pixel(s, 40, 150) & 0xFF) <= 100) continue; /* (still fading in) */
		long dots = 0;
		for (int y = 40; y < 140; ++y)
			for (int x = 2; x < 8; ++x) dots += emu_pixel(s, x, y) >> 8 & 0xFF;
		if (best >= 0 && dots < best) break;
		if (dots > best) best = dots, emu_fb_copy(s, out);
	}
	if (emu_cancelled(s)) return "called off";
	if (best < 0 || emu_read32(s, NF_PAGE) != NF_OBJECTIVES) return "Objectives closed";
	enum { X0 = 84, X1 = 156 };
	for (int y = 141; y < GBA_H; ++y) {
		uint32_t* r = out + y * GBA_W;
		const uint32_t a = r[X0], b = r[X1];
		for (int x = X0 + 1; x < X1; ++x) {
			uint32_t c = 0xFF000000u;
			for (int sh = 0; sh < 24; sh += 8) c |= ((a >> sh & 0xFF) * (uint32_t) (X1 - x) + (b >> sh & 0xFF) * (uint32_t) (x - X0)) / (X1 - X0) << sh;
			r[x] = c;
		}
	}
	return NULL;
}

/* The two-stick layout (NF-6), from the game's own list of buttons, so it fits whichever setting is picked */
static int nf_fps(Emu* e, FpsKeys* k) {
	if (!nf_virt(e, NF_V_PLAY)) return FPS_NOT;
	uint16_t m[16];
	for (int i = 0; i < 16; ++i) {
		m[i] = emu_read16(e, NF_KEYS + i * 2);
		if (m[i] & ~0x3FFu) m[i] = 0;
	}
	if (!m[0] || !m[4]) return FPS_NOT;
	*k = (FpsKeys) { .up = m[0], .down = m[1], .left = m[2], .right = m[3], .fire = m[4], .select = m[14] };
	const uint16_t with = m[8]; /* held for the second thing each of these buttons does */
	k->top = with | m[6] | FPS_TAP | FPS_ALONE;
	k->leftBtn = m[14];
	if (emu_read16(e, NF_FLOAT) >= 2) {
		k->aimUp = m[15];
		k->bottom = m[15];
		return FPS_AIM;
	}
	k->strafeL = m[11], k->strafeR = m[12];
	k->bottom = with | m[9] | FPS_ALONE;
	k->rightBtn = with | m[10] | FPS_ALONE;
	k->l1 = m[5], k->l1Aims = true;
	return FPS_PLAY;
}
