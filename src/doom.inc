/* ---------------------------------------------------------------- Doom (ADME)
 *
 * docs/games/doom.md. In a level the second screen is the game's own automap (SELECT), opened on the hidden copy.
 * The loop a level is played in leaves its return address at a fixed place on the stack (DOOM_LOOP): there from the
 * first frame of a level to its last, the menu and the automap included; anything else there is the title, the main
 * menu, LOADING, a level's end or a story text (checked through a run of the whole game, 28 levels' ends). */
#define DOOM_LOOP 0x03007E98u
#define DOOM_IN_LEVEL 0x08002C85u
#define DOOM_MENU 0x03004F2Cu /* 1 while START's menu is up in a level */
#define DOOM_AM 0x030005A8u   /* the player's automap flags: bit 0 open, bit 4 follow off (L), bit 7 the menu up */
#define DOOM_SET 0x030002E0u  /* Set Control's choice: 0 to 5 for A to F */
#define DOOM_BAR 128          /* the status bar's first row */
#define DOOM_V_PLAY 0xF0000A00u /* in a level, no menu, the automap closed: it can be taken (DOOM-2) */
#define DOOM_V_OUT 0xF0000A01u  /* no level: the logo, the map forgotten (DOOM-5) */
#define DOOM_V_MAP 0xF0000A02u  /* the player's own automap open: the logo, the map kept (DOOM-3) */

static bool doom_level(Emu* e) {
	return emu_read32(e, DOOM_LOOP) == DOOM_IN_LEVEL;
}

static uint32_t doom_virt(Emu* e, uint32_t addr) {
	const bool in = doom_level(e), menu = emu_read32(e, DOOM_MENU) != 0, map = emu_read32(e, DOOM_AM) & 1;
	switch (addr) {
	case DOOM_V_PLAY: return in && !menu && !map;
	case DOOM_V_OUT: return !in;
	case DOOM_V_MAP: return in && map;
	}
	return 0;
}

/* SELECT until the automap says it's open; following the player even if they turned that off (L), so the map is where
 * they are; two drawings later the picture is whole. The status bar's rows black (DOOM-2) */
static const char* doom_compose(Emu* s, const void* state, uint32_t* out, int w, int h) {
	if (w != GBA_W || h != GBA_H) return "wrong size";
	if (!emu_state_load(s, state)) return "state load failed";
	emu_frame_blind(s, 0);
	if (!doom_virt(s, DOOM_V_PLAY)) return "not playing";
	for (int f = 0; f < 40 && !(emu_read32(s, DOOM_AM) & 1) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 < 8 ? K_SELECT : 0);
	if (!(emu_read32(s, DOOM_AM) & 1)) return "the automap didn't open";
	emu_write32(s, DOOM_AM, emu_read32(s, DOOM_AM) & ~0x10u);
	aw_run_blind(s, 0, 8);
	aw_run(s, 0, 2);
	if (emu_cancelled(s)) return "called off";
	if (!doom_level(s) || !(emu_read32(s, DOOM_AM) & 1)) return "the automap closed";
	const uint32_t* fb = emu_fb(s);
	for (int i = 0; i < GBA_W * GBA_H; ++i) out[i] = i < DOOM_BAR * GBA_W ? fb[i] | 0xFF000000 : 0xFF000000;
	return NULL;
}

/* The two-stick layout (DOOM-6): what each control set (Options > Set Control) gives each thing */
static int doom_fps(Emu* e, FpsKeys* k) {
	if (!doom_level(e) || emu_read32(e, DOOM_MENU)) return FPS_NOT;
	enum { A = K_A, B = K_B, L = K_L, R = K_R, COMBO = FPS_TAP | FPS_ALONE };
	static const struct { uint16_t fire, use, run, next, prev, left, right; } sets[6] = {
		{ A, B, B, L | R | K_UP | COMBO, L | R | K_DOWN | COMBO, L, R },
		{ B, A, A, L | A | COMBO, R | A | COMBO, L, R },
		{ A, B, 0, R | FPS_TAP, L | FPS_TAP, B | K_LEFT, B | K_RIGHT },
		{ A, B, R, L | FPS_TAP, L | FPS_TAP, B | K_LEFT, B | K_RIGHT },
		{ B, A, L, R | FPS_TAP, R | FPS_TAP, A | K_LEFT, A | K_RIGHT },
		{ A, B, 0, B | K_UP | COMBO, B | K_DOWN | COMBO, L, R },
	};
	const uint32_t n = emu_read32(e, DOOM_SET);
	const bool map = emu_read32(e, DOOM_AM) & 1;
	const typeof(sets[0])* c = &sets[n < 6 ? n : 0];
	*k = (FpsKeys) { .up = K_UP, .down = K_DOWN, .left = K_LEFT, .right = K_RIGHT, .strafeL = c->left, .strafeR = c->right, .run = c->run,
		         .fire = c->fire, .bottom = c->use, .leftBtn = c->use, .select = K_SELECT };
	if (map) return FPS_MAP; /* (L turns the map's following off there, so nothing that uses it) */
	k->top = c->next, k->rightBtn = k->l1 = c->prev;
	return FPS_PLAY;
}
