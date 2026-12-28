/* ---------------------------------------------------------------- Doom II (A9DE, A9DP)
 *
 * docs/games/doom-ii.md. As Doom, on another engine (Torus Games', Duke Nukem Advance's too): the game's own automap,
 * opened on the hidden copy. The same addresses in both releases. */
#include "doom_bar.inc"

#define D2_VIEW 0x03002694u /* a pointer to what draws the screen: D2_IN_LEVEL in a level, paused too; one in the ROM in the menus */
#define D2_IN_LEVEL 0x03007B8Cu
#define D2_MAP 0x03001140u  /* 1 while the automap is up */
#define D2_MENU 0x030026CCu /* the menu that is up (a pointer), 0 in play */
#define D2_KEYS 0x030010B0u /* the control setup in force: a halfword of buttons for each thing (d2_fps) */
#define D2_V_PLAY 0xF0000A10u
#define D2_V_OUT 0xF0000A11u
#define D2_V_MAP 0xF0000A12u
#define D2_V_IN 0xF0000A13u /* in a level: the status bar is on the second screen */

static bool d2_level(Emu* e) {
	return emu_read32(e, D2_VIEW) == D2_IN_LEVEL;
}

static uint32_t d2_virt(Emu* e, uint32_t addr) {
	const bool in = d2_level(e), menu = emu_read32(e, D2_MENU) != 0, map = emu_read32(e, D2_MAP) & 1;
	switch (addr) {
	case D2_V_PLAY: return in && !menu && !map;
	case D2_V_OUT: return !in;
	case D2_V_MAP: return in && map;
	case D2_V_IN: return in;
	}
	return 0;
}

/* The automap's button, or, with the control setup that has none (3), START's Toggle Map, the menu's first line */
static const char* d2_compose(Emu* s, const void* state, uint32_t* out, int w, int h) {
	if (w != GBA_W || h != GBA_H) return "wrong size";
	if (!emu_state_load(s, state)) return "state load failed";
	emu_frame_blind(s, 0);
	if (!d2_virt(s, D2_V_PLAY)) return "not playing";
	const uint32_t key = emu_read16(s, D2_KEYS + 26);
	if (key & ~0x3FFu) {
		for (int f = 0; f < 40 && !emu_read32(s, D2_MENU) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 < 8 ? K_START : 0);
		if (!emu_read32(s, D2_MENU)) return "the menu didn't open";
		aw_run_blind(s, 0, 20);
	}
	for (int f = 0; f < 60 && !(emu_read32(s, D2_MAP) & 1) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 < 8 ? (key & ~0x3FFu ? (uint32_t) K_A : key) : 0);
	if (!(emu_read32(s, D2_MAP) & 1)) return "the automap didn't open";
	for (int f = 0; f < 60 && emu_read32(s, D2_MENU) && !emu_cancelled(s); ++f) emu_frame_blind(s, 0);
	aw_run_blind(s, 0, 8);
	aw_run(s, 0, 2);
	if (emu_cancelled(s)) return "called off";
	if (!d2_level(s) || !(emu_read32(s, D2_MAP) & 1) || emu_read32(s, D2_MENU)) return "the automap closed";
	doom_lower(emu_fb(s), out);
	return NULL;
}

/* The two-stick layout (DOOM2-6), from the game's own list of buttons, so it fits whichever control setup is picked */
static int d2_fps(Emu* e, FpsKeys* k) {
	if (!d2_level(e) || emu_read32(e, D2_MENU)) return FPS_NOT;
	uint16_t m[14];
	for (int i = 2; i < 14; ++i) {
		m[i] = emu_read16(e, D2_KEYS + i * 2);
		if (m[i] & ~0x3FFu) m[i] = 0; /* (0xFFFF: none in this setup) */
	}
	if (!m[2] || !m[9]) return FPS_NOT;
	*k = (FpsKeys) { .up = m[2], .down = m[3], .strafeL = m[4], .strafeR = m[5], .left = m[6], .right = m[7], .fire = m[9],
		         .bottom = m[8], .leftBtn = m[8], .select = m[13] ? m[13] : K_SELECT };
	if (emu_read32(e, D2_MAP) & 1) return FPS_MAP;
	const uint16_t next = m[11], prev = m[10] ? m[10] : m[11];
	k->top = next | FPS_TAP | (next & (next - 1) ? FPS_ALONE : 0);
	k->rightBtn = k->l1 = prev | FPS_TAP | (prev & (prev - 1) ? FPS_ALONE : 0);
	return FPS_PLAY;
}
