/* ---------------------------------------------------------------- Duke Nukem Advance (AD9E, AD9P)
 *
 * docs/games/duke-nukem-advance.md. In a level the second screen is the MAP page of START's menu, opened on the hidden
 * copy. DUKE_SCREEN says what the game shows, in both releases: 1 play, 2 MAP, 3 a menu, a briefing, a story picture or
 * the title, 4 a conversation. */
#define DUKE_SCREEN 0x030000C0u
#define DUKE_LEVEL 0x03001344u /* the level's data (a pointer), 0 until the first level is loaded */
#define DUKE_MENU 0x030011C8u  /* the menu that is up (a pointer into the ROM), 0 in play */
#define DUKE_PAUSE_E 0x08030724u /* DUKE_MENU's for START's menu: USA, Europe */
#define DUKE_PAUSE_P 0x080338E0u
#define DUKE_SET 0x03000EA5u   /* Edit Control Settings: 0 Standard, 1 to 3 Control 1 to 3 */
#define DUKE_V_PLAY 0xF0000A20u  /* playing: the page can be taken (DNA-2) */
#define DUKE_V_OUT 0xF0000A21u   /* no level: the logo, the page forgotten (DNA-5) */
#define DUKE_V_HELD 0xF0000A23u  /* paused, or a conversation: the page and the HUD as they were (DNA-4) */
#define DUKE_V_STILL 0xF0000A24u /* and through a fade: the HUD's picture is the last from before it */
#define DUKE_V_MAP 0xF0000A22u   /* the player's own MAP open: the logo, the page kept (DNA-3) */

static bool duke_paused(Emu* e) {
	return emu_read8(e, DUKE_SCREEN) == 3 && emu_read32(e, DUKE_LEVEL) && emu_read32(e, DUKE_MENU) == (e->gameCode[3] == 'P' ? DUKE_PAUSE_P : DUKE_PAUSE_E);
}

/* The game marks the columns under its HUD as covered before it draws a view, once a picture, in a routine of its own: with
 * the HUD on the second screen those corners would keep an old picture. The routine returns at once instead (DNA-8). */
static const GamePatch dukeView[] = { { 0x0802039C, 0x22254812, 0x22254770 }, { 0 } };
static const GamePatch dukeViewE[] = { { 0x08020580, 0x4813B500, 0x48134770 }, { 0 } };

/* A level opens in black: 8 frames of play without its HUD, then its conversation. The logo is up till its first page, so
 * those don't count (DNA-5); nor is there a page to take. The game's fades are all BLDY's, up to 15 */
static bool duke_opening(Emu* e) {
	if ((emu_io16(e, 0x54) & 0x1F) < 15) return false;
	const int banks = e->gameCode[3] == 'P' ? 1 << 5 | 1 << 9 : 1 << 11 | 1 << 15;
	for (uint32_t o = 0x07000000u; o < 0x07000400u; o += 8) {
		const int a0 = emu_read16(e, o), a2 = emu_read16(e, o + 4);
		if ((a0 & 0x300) != 0x200 && (a0 & 0xFF) <= 28 && !(a2 & 0xC00) && banks >> (a2 >> 12) & 1) return false;
	}
	return true;
}

static uint32_t duke_virt(Emu* e, uint32_t addr) {
	const int sc = emu_read8(e, DUKE_SCREEN);
	switch (addr) {
	case DUKE_V_PLAY: return sc == 1 && !duke_opening(e);
	case DUKE_V_OUT: return sc != 1 && sc != 2 && sc != 4 && !duke_paused(e);
	case DUKE_V_MAP: return sc == 2;
	case DUKE_V_HELD: return sc == 4 || duke_paused(e);
	case DUKE_V_STILL: return sc == 4 || duke_paused(e) || emu_io16(e, 0x54) & 0x1F;
	}
	return 0;
}

/* START, then A on MAP, the menu's first line; taken once the page has stood still for three frames */
static const char* duke_compose(Emu* s, const void* state, uint32_t* out, int w, int h) {
	if (w != GBA_W || h != GBA_H) return "wrong size";
	if (!emu_state_load(s, state)) return "state load failed";
	emu_frame_blind(s, 0);
	if (emu_read8(s, DUKE_SCREEN) != 1) return "not playing";
	for (int f = 0; f < 60 && !duke_paused(s) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 < 8 ? K_START : 0);
	if (!duke_paused(s)) return "START's menu didn't open";
	for (int f = 0; f < 90 && emu_read8(s, DUKE_SCREEN) != 2 && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 >= 12 ? K_A : 0);
	if (emu_read8(s, DUKE_SCREEN) != 2) return "MAP didn't open";
	int still = 0;
	for (int f = 0; f < 60 && !emu_cancelled(s); ++f) {
		emu_frame(s, 0);
		if (held_still(s, true, &still, 6)) break;
	}
	if (emu_cancelled(s)) return "called off";
	if (still < 6 || emu_read8(s, DUKE_SCREEN) != 2) return "MAP not still";
	emu_fb_copy(s, out);
	return NULL;
}

/* The two-stick layout (DNA-6): what each of the game's four control settings gives each thing */
static int duke_fps(Emu* e, FpsKeys* k) {
	if (emu_read8(e, DUKE_SCREEN) != 1) return FPS_NOT;
	static const struct { uint16_t fire, jump, weapon, left, right; } sets[4] = {
		{ K_B, K_A, K_SELECT, K_L, K_R },
		{ K_A, K_B, K_SELECT, K_L, K_R },
		{ K_R, K_L, K_SELECT, K_B, K_A },
		{ K_R, K_SELECT, K_L, K_B, K_A },
	};
	const typeof(sets[0])* c = &sets[emu_read8(e, DUKE_SET) & 3];
	*k = (FpsKeys) { .up = K_UP, .down = K_DOWN, .left = K_LEFT, .right = K_RIGHT, .strafeL = c->left, .strafeR = c->right, .fire = c->fire,
		         .bottom = c->jump, .leftBtn = c->jump, .top = c->weapon | FPS_TAP, .rightBtn = c->weapon | FPS_TAP, .l1 = c->weapon | FPS_TAP,
		         .select = c->weapon | FPS_TAP };
	return FPS_PLAY;
}
