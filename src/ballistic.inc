/* ---------------------------------------------------------------- Ballistic: Ecks vs. Sever (AEEE, AEEP)
 *
 * docs/games/ballistic-ecks-vs-sever.md. In a mission the second screen is the Objectives page from START's menu,
 * opened on the hidden copy, with the health dial, ammunition and clips moved onto it. The same addresses in both
 * releases. */
#define BES_STATE 0x02004E00u  /* 5 playing, 7 paused (START's menu and its pages), 0x0B complete, 0x14 the front
                               * end, and for two frames on the way into START's menu (BES_IDLE tells them apart) */
#define BES_IDLE 0x02000440u  /* a function of the game's: BES_IDLE_E or _P in a mission and its pauses, another in the front end */
#define BES_IDLE_E 0x08041A58u
#define BES_IDLE_P 0x08041C00u
#define BES_PLAYER 0x0200471Cu /* the player (a pointer; left as it was after a mission); its byte at 0x1F, bit 1: the scope is up */
#define BES_PAGE 0x020002E4u   /* START's menu's pages: 0x0B on Objectives */
#define BES_SET 0x02001E54u    /* Controls: 0 or 1 for A, 2 for B, 4 for C */
#define BES_V_PLAY 0xF0000A40u
#define BES_V_PAUSE 0xF0000A41u
#define BES_V_OUT 0xF0000A42u
#define BES_V_HELD 0xF0000A43u /* paused, or in play with every colour black: the way in and out of START's menu */

static uint32_t bes_virt(Emu* e, uint32_t addr) {
	const bool in = emu_read32(e, BES_PLAYER) != 0;
	uint32_t st = emu_read32(e, BES_STATE);
	if (st == 0x14 && emu_read32(e, BES_IDLE) == (e->gameCode[3] == 'P' ? BES_IDLE_P : BES_IDLE_E)) st = 7;
	switch (addr) {
	case BES_V_PLAY: return in && st == 5;
	case BES_V_PAUSE: return in && st == 7;
	case BES_V_HELD: return in && (st == 7 || (st == 5 && !emu_read32(e, 0x05000200)));
	case BES_V_OUT: return !in || (st != 5 && st != 7);
	}
	return 0;
}

/* The page's red heading, rows 0 to 14, and nothing of the menu's under it: the page is all the way in */
static bool bes_page(const uint32_t* fb) {
	for (int x = 100; x < 190; x += 10)
		if ((fb[6 * GBA_W + x] & 0xFF) < 200 || (fb[6 * GBA_W + x] >> 8 & 0xFFFF) > 0x4040) return false;
	return (fb[20 * GBA_W + 4] & 0xFFFFFF) != 0 && (fb[2 * GBA_W + 230] >> 16 & 0xFF) > 60;
}

/* START, DOWN to Objectives once the menu's lines have slid in, A, and the page once its heading is in place. The globe
 * that turns at its top right is left out, for the second screen would show it stopped (BES-2): the blue behind it
 * is BG0, drawn alone */
static const char* bes_compose(Emu* s, const void* state, uint32_t* out, int w, int h) {
	if (w != GBA_W || h != GBA_H) return "wrong size";
	if (!emu_state_load(s, state)) return "state load failed";
	emu_frame_blind(s, 0);
	if (!bes_virt(s, BES_V_PLAY)) return "not playing";
	for (int f = 0; f < 60 && !bes_virt(s, BES_V_PAUSE) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 < 6 ? K_START : 0);
	if (!bes_virt(s, BES_V_PAUSE)) return "START's menu didn't open";
	aw_run_blind(s, 0, 60);
	aw_run_blind(s, K_DOWN, 6);
	aw_run_blind(s, 0, 14);
	aw_run_blind(s, K_A, 6);
	bool ok = false;
	for (int f = 0; f < 150 && !ok && !emu_cancelled(s); ++f) {
		emu_frame(s, 0);
		ok = f > 20 && bes_page(emu_fb(s));
	}
	if (emu_cancelled(s)) return "called off";
	if (!ok) return "Objectives didn't open";
	aw_run(s, 0, 6);
	if (!bes_virt(s, BES_V_PAUSE) || !bes_page(emu_fb(s))) return "Objectives closed";
	emu_fb_copy(s, out);
	const size_t n = emu_state_size(s);
	void* tmp = malloc(n);
	if (!tmp || !emu_state_save(s, tmp)) {
		free(tmp);
		return "state save failed";
	}
	emu_layers(s, 1u << 0);
	emu_state_load(s, tmp);
	emu_frame(s, 0);
	const uint32_t* bg = emu_fb(s);
	for (int y = 0; y < 48; ++y)
		for (int x = 192; x < GBA_W; ++x) out[y * GBA_W + x] = bg[y * GBA_W + x] | 0xFF000000;
	emu_layers(s, 0x1F);
	free(tmp);
	return NULL;
}

/* The two-stick layout (BES-6), for each of the game's three sets */
static int bes_fps(Emu* e, FpsKeys* k) {
	if (!bes_virt(e, BES_V_PLAY)) return FPS_NOT;
	const uint32_t set = emu_read16(e, BES_SET), p = emu_read32(e, BES_PLAYER);
	const bool scope = emu_read8(e, p + 0x1F) & 2;
	*k = (FpsKeys) { .up = K_UP, .down = K_DOWN, .left = K_LEFT, .right = K_RIGHT };
	if (set == 4) { /* C */
		k->fire = K_R, k->strafeL = K_B, k->strafeR = K_A;
		k->bottom = k->leftBtn = K_L, k->top = K_L | FPS_TAP;
		k->rightBtn = K_SELECT, k->l1 = k->select = K_L | K_R | FPS_TAP;
	} else {
		k->fire = K_A, k->strafeL = K_L, k->strafeR = K_R;
		if (set == 2) k->left = K_L, k->right = K_R, k->strafeL = K_LEFT, k->strafeR = K_RIGHT; /* B: L and R turn */
		k->bottom = k->leftBtn = K_B, k->top = K_B | FPS_TAP;
		k->rightBtn = K_L | K_R, k->l1 = k->select = K_SELECT | FPS_TAP;
	}
	if (!scope) return FPS_PLAY;
	k->left = K_LEFT, k->right = K_RIGHT;
	k->strafeL = k->strafeR = 0;
	k->aimUp = set == 4 ? K_A : K_R, k->aimDown = set == 4 ? K_B : K_L; /* the left stick zooms */
	return FPS_AIM;
}
