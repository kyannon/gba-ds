/* ---------------------------------------------------------------- Shining Soul II (AU2E, AU2P, AU2J)
 *
 * docs/games/shining-soul-ii.md. As Shining Soul (shining_soul.inc, whose fades, windows and way into the page it uses), with
 * the HUD on BG0's top two rows. Everything is told by the display, the same in every release. */
#define SH2_MAP1 0x0600E800u /* BG1's map: the pages' words */
#define SH2_TICK 1           /* the page's background, which moves a row every four frames: its first step */

static bool sh2_hud(Emu* e) {
	return shs_map(e, SHS_MAP0, 0, 0) == 0xF001 && shs_map(e, SHS_MAP0, 1, 0) == 0xF002;
}
/* one of the game's full pages: the Status, the Item page, the monster book, a shop */
static bool sh2_page(Emu* e) {
	return emu_io16(e, 0x0C) >> 8 != 0x1E;
}
/* the Status page, by its skills' seven columns of dots, all one tile */
static bool sh2_status(Emu* e) {
	if (emu_io16(e, 0x0C) != 0x9A02) return false;
	const int t = shs_map(e, SH2_MAP1, 22, 5);
	if (!t) return false;
	for (int x = 23; x < 29; ++x) {
		if (shs_map(e, SH2_MAP1, x, 5) != t) return false;
	}
	return true;
}
static bool sh2_status_lit(Emu* e) {
	int w = 0;
	return sh2_status(e) && shs_lit(e, &w) == 256 && !w;
}

static uint32_t sh2_virt(Emu* e, uint32_t addr) {
	switch (addr) {
	case SHS_V_ON: shs_fade_step(e); return sh2_hud(e) && !sh2_status(e);
	case SHS_V_TAKE: return sh2_hud(e) && !sh2_page(e) && !shs_dark(e);
	case SHS_V_LOGO: return sh2_hud(e) ? sh2_status(e) : !shs_dark(e);
	case SHS_V_OUT: return shs_virt(e, addr);
	}
	return 0;
}

static const char* sh2_compose(Emu* s, const void* state, uint32_t* out, int w, int h) {
	if (w != GBA_W || h != GBA_H) return "wrong size";
	const char* why = shs_open(s, state, sh2_hud, sh2_page, sh2_status_lit);
	if (why) return why;
	for (int f = 0; f < 8 && emu_io16(s, 0x1E) != SH2_TICK && !emu_cancelled(s); ++f) emu_frame_blind(s, 0);
	if (emu_io16(s, 0x1E) != SH2_TICK || !sh2_status_lit(s)) return "the Status page closed again";
	paint_layers(s, out, w, 0x1F, 0, 0, GBA_W - 1, GBA_H - 1);
	paint_layers(s, out, w, 0x1E, 0, 0, 183, 15);            /* its own HP, SP and SOUL: the live ones go there (SHS2-3) */
	paint_layers(s, out, w, 0x1E, 0, 136, GBA_W - 1, 151);   /* the line of help (SHS2-2) */
	paint_layers(s, out, w, 0x1D, 80, 24, 103, 31);          /* the D-pad between the two lists (SHS2-2) */
	return NULL;
}
