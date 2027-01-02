/* ---------------------------------------------------------------- Shining Soul II (AU2E, AU2P, AU2J)
 *
 * docs/games/shining-soul-ii.md. As Shining Soul (shining_soul.inc, whose fades, windows and way into the page it uses), with
 * the HUD on BG0's top two rows. Everything but the HUD's copy (SH2_V_SOON) is told by the display, the same in every release. */
#define SH2_MAP1 0x0600E800u /* BG1's map: the pages' words */
#define SH2_TICK 1           /* the page's background, which moves a row every four frames: its first step */

/* that map's copy in memory has the HUD: drawn in a frame (SHS2-3), by release */
#define SH2_V_SOON 0xF0000A68u
#define SH2_V_SOON_E 0xF0000A69u
#define SH2_V_SOON_J 0xF0000A6Au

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

static bool sh2_item_lit(Emu* e) {
	int w = 0;
	return emu_io16(e, 0x0C) == 0x9A01 && shs_lit(e, &w) == 256 && !w;
}
static const ShsPages sh2Pages = { sh2_hud, sh2_page, sh2_status, { sh2_status_lit, sh2_item_lit } };
static int sh2_hold(Emu* live) {
	return sh2_status(live);
}

static uint32_t sh2_virt(Emu* e, uint32_t addr) {
	switch (addr) {
	case SH2_V_SOON: return emu_read32(e, 0x03005890) == 0xF002F001u && !sh2_status(e);
	case SH2_V_SOON_E: return emu_read32(e, 0x03005740) == 0xF002F001u && !sh2_status(e);
	case SH2_V_SOON_J: return emu_read32(e, 0x03005800) == 0xF002F001u && !sh2_status(e);
	case SHS_V_ON: shs_fade_step(e); return sh2_hud(e) && !sh2_status(e);
	case SHS_V_TAKE: return sh2_hud(e) && (!sh2_page(e) || sh2_status(e)) && !shs_dark(e);
	case SHS_V_LOGO: return sh2_hud(e) ? sh2_status(e) && !shsItemHave : !shs_dark(e);
	case SHS_V_OUT: return shs_virt(e, addr);
	}
	return 0;
}

#define SH2_DOWN 15      /* the Status page, rows 1 to 127, to the middle; the live HP, SP and SOUL with it (SHS2-2, SHS2-3) */
#define SH2_ITEM_DOWN 12 /* the Item page, rows 1 to 135 */
static const char* sh2_status_page(Emu* s, const void* state, uint32_t* out) {
	const char* why = shs_open(s, state, &sh2Pages, false);
	if (why) return why;
	for (int f = 0; f < 8 && emu_io16(s, 0x1E) != SH2_TICK && !emu_cancelled(s); ++f) emu_frame_blind(s, 0);
	if (emu_io16(s, 0x1E) != SH2_TICK || !sh2_status_lit(s)) return "the Status page closed again";
	uint32_t* px = *pageBufGet(); /* (made by shs_both) */
	paint_layers(s, px, GBA_W, 0x1F, 0, 0, GBA_W - 1, GBA_H - 1);
	paint_layers(s, px, GBA_W, 0x1E, 0, 0, 175, 15);   /* its own HP, SP and SOUL: the live ones go there (SHS2-3) */
	paint_layers(s, px, GBA_W, 0x1D, 80, 24, 103, 31); /* the D-pad between the two lists (SHS2-2) */
	shs_centre(s, out, px, 129, SH2_DOWN, SH2_TICK);
	return NULL;
}
/* (a figure a thing would change is in other tiles than 0 to 9's, 0xF140 on: orange or blue) */
static bool sh2_changed(Emu* s) {
	for (int y = 14; y < 17; ++y) {
		for (int x = 0; x < 30; ++x) {
			if (shs_map(s, SHS_MAP0, x, y) > 0xF149) return true;
		}
	}
	return false;
}
static const char* sh2_item_page(Emu* s, const void* state, uint32_t* out) {
	static const ShsItem t = { &sh2Pages, sh2_changed, { -8, -8, -8, -8, 0, 0, 0 }, 170, 15, SH2_ITEM_DOWN, SH2_TICK };
	return shs_item_take(s, state, out, &t);
}
static const char* sh2_compose(Emu* s, const void* state, uint32_t* const* out, int* n, int* step, int w, int h) {
	if (w != GBA_W || h != GBA_H) return "wrong size";
	return shs_both(s, state, out, n, step, &sh2Pages, sh2_status_page, sh2_item_page);
}
