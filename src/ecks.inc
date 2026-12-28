/* ---------------------------------------------------------------- Ecks vs. Sever (AESE)
 *
 * docs/games/ecks-vs-sever.md. The HUD (health, ammunition, clips) moves to the second screen at twice its size, over
 * the picture of the game's own menus. Only the USA release was to hand: Europe's (AESP) needs these two addresses
 * and the title's timing (see its rules' "Not covered yet"). */
#define EVS_STATE 0x0200B7B0u  /* 0x2C playing, 0x2E paused, 0x28 a briefing, others outside a mission */
#define EVS_PLAYER 0x02012750u /* the player (a pointer), 0 outside a mission; +0x38 their weapon, its +0x22 which one */
#define EVS_V_PLAY 0xF0000A30u
#define EVS_V_PAUSE 0xF0000A31u

static uint32_t evs_virt(Emu* e, uint32_t addr) {
	const bool in = emu_read32(e, EVS_PLAYER) >> 24 == 2 || emu_read32(e, EVS_PLAYER) >> 24 == 3;
	const uint32_t st = emu_read32(e, EVS_STATE);
	switch (addr) {
	case EVS_V_PLAY: return in && st == 0x2C;
	case EVS_V_PAUSE: return in && st == 0x2E;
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
	if (!evs_virt(e, EVS_V_PLAY)) return FPS_NOT;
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
