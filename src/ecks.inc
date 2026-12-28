/* ---------------------------------------------------------------- Ecks vs. Sever (AESE)
 *
 * docs/games/ecks-vs-sever.md. The HUD (health, ammunition, clips) moves to the second screen at twice its size, over
 * the picture of the game's own menus. Only the USA release was to hand: Europe's (AESP) needs these two addresses
 * and the title's timing (see its rules' "Not covered yet"). */
#define EVS_STATE 0x0200B7B0u  /* 0x2C playing, 0x2E paused, 0x28 a briefing; the fades with the mission on screen: 0x2A and
                                * 0x2B into it, 0x2F out of it by QUIT GAME, 0x30 and 0x31 a two-player game's end, 0x36 and 0x37
                                * a mission's end */
#define EVS_PLAYER 0x02012750u /* the player (a pointer; left as it was after a mission); +0x38 their weapon, its +0x22 which one */
#define EVS_V_PLAY 0xF0000A30u
#define EVS_V_FREE 0xF0000A31u

static uint32_t evs_virt(Emu* e, uint32_t addr) {
	const bool in = emu_read32(e, EVS_PLAYER) >> 24 == 2 || emu_read32(e, EVS_PLAYER) >> 24 == 3;
	const uint32_t st = emu_read32(e, EVS_STATE);
	switch (addr) {
	case EVS_V_PLAY: return in && ((st >= 0x2A && st <= 0x31) || st == 0x36 || st == 0x37); /* the HUD is on (EVS-2, EVS-4) */
	case EVS_V_FREE: return in && st == 0x2C; /* the player can move (EVS-6) */
	}
	return 0;
}

/* Looking through the sniper rifle's scope: the weapon in hand is number 0 */
static bool evs_scope(Emu* e) {
	const uint32_t p = emu_read32(e, EVS_PLAYER), w = p ? emu_read32(e, p + 0x38) : 0;
	return w && emu_read16(e, w + 0x22) == 0;
}

/* The two-stick layout (EVS-6). The game's buttons are fixed */
static int evs_fps(Emu* e, FpsKeys* k) {
	if (!evs_virt(e, EVS_V_FREE)) return FPS_NOT;
	*k = (FpsKeys) { .up = K_UP, .down = K_DOWN, .left = K_LEFT, .right = K_RIGHT, .fire = K_A, .bottom = K_B, .leftBtn = K_B,
		         .top = K_SELECT | FPS_TAP, .select = K_SELECT | FPS_TAP };
	if (evs_scope(e)) {
		/* the right stick aims, up and down too; the left one zooms (R in, L out) */
		k->strafeL = k->strafeR = 0;
		k->aimUp = K_R, k->aimDown = K_L;
		return FPS_AIM;
	}
	k->strafeL = K_L, k->strafeR = K_R;
	k->rightBtn = k->l1 = K_L | K_R;
	return FPS_PLAY;
}
