/* ---------------------------------------------------------------- Doom (ADME)
 *
 * docs/games/doom.md. In a level the second screen is the game's own automap (SELECT), opened on the hidden copy.
 * The loop a level is played in leaves its return address at a fixed place on the stack (DOOM_LOOP): there from the
 * first frame of a level to its last, the menu and the automap included; anything else there is the title, the main
 * menu, LOADING, a level's end or a story text (checked through a run of the whole game, 28 levels' ends). */
#include "doom_bar.inc"
#include "doom_above.inc"

#define DOOM_LOOP 0x03007E98u
#define DOOM_IN_LEVEL 0x08002C85u
#define DOOM_MENU 0x03004F2Cu /* 1 while START's menu is up in a level */
#define DOOM_AM 0x030005A8u   /* the player's automap flags: bit 0 open, bit 4 follow off (L), bit 7 the menu up */
#define DOOM_SET 0x030002E0u  /* Set Control's choice: 0 to 5 for A to F */
#define DOOM_MSG 0x03000558u  /* the message on the screen (a pointer to its text), 0 for none */
#define DOOM_V_PLAY 0xF0000A00u /* in a level, no menu, the automap closed: it can be taken (DOOM-2) */
#define DOOM_V_OUT 0xF0000A01u  /* no level: the logo, the map forgotten (DOOM-5) */
#define DOOM_V_MAP 0xF0000A02u  /* the player's own automap open: the logo under the status bar, the map kept (DOOM-3) */
#define DOOM_V_MENU 0xF0000A04u /* ... with its menu up */
#define DOOM_V_IN 0xF0000A03u   /* in a level: the status bar is on the second screen */

/* the PC conversion (GBADoom-PC 1.7: another engine, PrBoom's; its header has no code, so it's known by its CRC32 as
 * GBDM) says the same with flags of its own (DOOM-7) */
#define DPC_MODE 0x0200001Cu  /* the automap: 0 off, 1 all of the view, 7 over it (SELECT goes round) */
#define DPC_STATE 0x020000A4u /* what the engine shows: 0 a level, 1 a level's tally, 2 a story text, 3 the title */
#define DPC_DEMO 0x020000A8u  /* 1 while a recorded demo plays */
#define DPC_EPISODE 0x02000394u /* the episode being played, 0 before the first game */
#define DPC_MENU 0x0200057Eu  /* 1 while a menu is up */
#define DPC_ARUN 0x0200055Cu  /* Options > Always Run: 1 on. A then walks */
#define DPC_TICS 0x02000CF0u  /* the level's clock: it stands at 2 until the old picture has melted away */

static bool doom_pc(Emu* e) {
	return e->gameCode[0] == 'G';
}
static bool doom_level(Emu* e) {
	if (doom_pc(e)) return !emu_read8(e, DPC_STATE) && !emu_read8(e, DPC_DEMO) && emu_read8(e, DPC_EPISODE) && emu_read32(e, DPC_TICS) > 2;
	return emu_read32(e, DOOM_LOOP) == DOOM_IN_LEVEL;
}
static bool doom_menu(Emu* e) {
	return doom_pc(e) ? emu_read8(e, DPC_MENU) != 0 : emu_read32(e, DOOM_MENU) != 0;
}
static bool doom_map(Emu* e) {
	return doom_pc(e) ? emu_read8(e, DPC_MODE) != 0 : emu_read32(e, DOOM_AM) & 1;
}

static uint32_t doom_virt(Emu* e, uint32_t addr) {
	const bool in = doom_level(e);
	switch (addr) {
	case DOOM_V_PLAY: return in && !doom_menu(e) && !doom_map(e);
	case DOOM_V_OUT: return !in;
	case DOOM_V_MAP: return in && doom_map(e);
	case DOOM_V_MENU: return in && doom_menu(e);
	case DOOM_V_IN: return in;
	}
	return 0;
}

/* SELECT until the automap says it's open; following the player even if they turned that off (L), so the map is where
 * they are; two drawings later the picture is whole */
static const char* doom_compose(Emu* s, const void* state, uint32_t* out, int w, int h) {
	if (w != GBA_W || h != GBA_H) return "wrong size";
	if (!emu_state_load(s, state)) return "state load failed";
	emu_frame_blind(s, 0);
	if (!doom_virt(s, DOOM_V_PLAY)) return "not playing";
	for (int f = 0; f < 40 && !doom_map(s) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 < 8 ? K_SELECT : 0);
	if (!doom_map(s)) return "the automap didn't open";
	if (!doom_pc(s)) emu_write32(s, DOOM_AM, emu_read32(s, DOOM_AM) & ~0x10u);
	if (!doom_pc(s)) emu_write32(s, DOOM_MSG, 0); /* (it's on the game screen: DOOM-2) */
	aw_run_blind(s, 0, 8);
	aw_run(s, 0, 2);
	if (emu_cancelled(s)) return "called off";
	if (!doom_level(s) || !doom_map(s)) return "the automap closed";
	doom_lower(emu_fb(s), out);
	/* (the PC conversion writes its messages over the map too, on its first rows: they're on the game screen) */
	for (int i = DOOM_DOWN * GBA_W; doom_pc(s) && i < (DOOM_DOWN + 8) * GBA_W; ++i) out[i] = 0xFF000000;
	return NULL;
}

/* The two-stick layout (DOOM-6): what each control set (Options > Set Control) gives each thing */
static int doom_fps(Emu* e, FpsKeys* k) {
	if (!doom_level(e) || doom_menu(e)) return FPS_NOT;
	enum { A = K_A, B = K_B, L = K_L, R = K_R, COMBO = FPS_TAP | FPS_ALONE };
	static const struct { uint16_t fire, use, run, next, prev, left, right; } sets[7] = {
		{ A, B, B, L | R | K_UP | COMBO, L | R | K_DOWN | COMBO, L, R },
		{ B, A, A, L | A | COMBO, R | A | COMBO, L, R },
		{ A, B, 0, R | FPS_TAP, L | FPS_TAP, B | K_LEFT, B | K_RIGHT },
		{ A, B, R, L | FPS_TAP, L | FPS_TAP, B | K_LEFT, B | K_RIGHT },
		{ B, A, L, R | FPS_TAP, R | FPS_TAP, A | K_LEFT, A | K_RIGHT },
		{ A, B, 0, B | K_UP | COMBO, B | K_DOWN | COMBO, L, R },
		{ B, A, A, A | R | COMBO, A | L | COMBO, L, R }, /* (the PC conversion's one) */
	};
	uint32_t n = doom_pc(e) ? 6 : emu_read32(e, DOOM_SET);
	if (n > 5 && !doom_pc(e)) n = 0;
	const bool map = doom_map(e);
	const typeof(sets[0])* c = &sets[n];
	*k = (FpsKeys) { .up = K_UP, .down = K_DOWN, .left = K_LEFT, .right = K_RIGHT, .strafeL = c->left, .strafeR = c->right, .run = c->run,
		         .fire = c->fire, .bottom = c->use, .leftBtn = c->use, .select = K_SELECT };
	if (doom_pc(e) && emu_read32(e, DPC_ARUN)) k->run = 0; /* (it runs by itself) */
	if (map) return FPS_MAP; /* (L turns the map's following off there, so nothing that uses it) */
	k->top = c->next, k->rightBtn = k->l1 = c->prev;
	return FPS_PLAY;
}
