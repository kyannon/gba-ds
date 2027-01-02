/* ---------------------------------------------------------------- Shining Soul (AHUE, AHUP, AHUJ)
 *
 * docs/games/shining-soul.md. In the game the second screen is the Status page of START's menu, opened on the hidden copy,
 * with the HUD of the game screen live over its own. Everything is told by the display, the same in every release. */
#define SHS_V_ON 0xF0000A60u   /* the HUD is up, and not the player's own Status page: it goes to the second screen (SHS-3) */
#define SHS_V_TAKE 0xF0000A61u /* playing: the page can be taken (SHS-2) */
#define SHS_V_LOGO 0xF0000A62u /* the player's own Status page (SHS-5), or a picture without the HUD (SHS-7) */
#define SHS_V_OUT 0xF0000A63u  /* the title: the page forgotten (SHS-7) */
#define SHS_MAP0 0x0600E000u   /* BG0's map: text boxes */
#define SHS_MAP2 0x0600F000u   /* BG2's: the menus' panels */

static int shs_map(Emu* e, uint32_t map, int x, int y) {
	return emu_read16(e, map + (uint32_t) (y * 32 + x) * 2);
}
static bool shs_hud(Emu* e);
static bool shs_status(Emu* e);
/* how lit the game screen is, 0 to 256, *white how far to white: its fades by the blend registers, and as much as it closes
 * its picture with window 0, which leaves nothing but sprites (a floor's name) or nothing at all outside it (SHS-6) */
static int shs_lit(Emu* e, int* white) {
	const int disp = emu_io16(e, 0x00);
	if (!(disp & 0x1F00) && !(disp & 0x80)) {
		/* nothing on, one colour: the screen's own, not the backdrop's in the palette, which is the coming page's already
		 * while the screen is still black (found in the recorded run: the second screen white as the Status page opened) */
		const uint32_t c = emu_pixel_n(e, 0);
		const int r = c & 0xFF, g = c >> 8 & 0xFF, b = c >> 16 & 0xFF, most = r > g ? (r > b ? r : b) : g > b ? g : b;
		*white = most ? 255 : 0;
		return most * 256 / 255;
	}
	const int lit = screen_fade_lit(e, white);
	if (!(disp & 0x2000) || *white) return lit;
	const int layers = disp >> 8 & 15, in = emu_io16(e, 0x48) & layers, out = emu_io16(e, 0x4A) & layers;
	if (in && out) return lit;
	const int h = emu_io16(e, 0x40), v = emu_io16(e, 0x44);
	int x0 = h >> 8, x1 = h & 0xFF, y0 = v >> 8, y1 = v & 0xFF;
	if (x1 > GBA_W || x1 < x0) x1 = GBA_W;
	if (y1 > GBA_H || y1 < y0) y1 = GBA_H;
	const int area = x0 < x1 && y0 < y1 ? (x1 - x0) * (y1 - y0) * 256 / (GBA_W * GBA_H) : 0;
	const int open = in ? area : out ? 256 - area : 0;
	/* (with the HUD on the second screen, the box is laid on it there, GEN-30: no darker than that) */
	return open && shs_hud(e) && !shs_status(e) ? lit : lit * open / 256;
}
/* shs_lit for the second screen, which also follows a picture that is plain black while the registers and the palette say it
 * is lit (found in the recorded runs: the logo lit again in the black before the title, and between the ending's pictures).
 * After a fade it stays dark until the game shows something; a black picture that comes at once fades it once it has lasted
 * (the credits have gaps of a few frames between two lines). Then it comes up over a quarter of a second, unless the game
 * fades its own picture in. Only the live game is read with this: the hidden copy, on its own thread, uses shs_lit. The HUD's
 * probe (SHS_V_ON, the live game's alone) keeps it going every frame, as not every frame is drawn. */
#define SHS_BLACK_WAIT 24
static struct {
	unsigned long frame;
	int lit, white; /* what this frame's answer was */
	int dark, level, black; /* frames kept dark here, how lit it leaves it, frames the picture has been black */
} shsFade;
static int shs_fade(Emu* e, int* white) {
	const unsigned long f = e->frames;
	if (f == shsFade.frame && f) {
		*white = shsFade.white;
		return shsFade.lit;
	}
	int lit = shs_lit(e, white);
	const bool next = f == shsFade.frame + 1; /* (else another game, a state or a rewind: nothing to go on from) */
	if (!next) shsFade.dark = shsFade.black = 0, shsFade.level = 256;
	bool black = lit && !*white;
	for (int i = 0; i < GBA_W * GBA_H && black; ++i) black = !(emu_pixel_n(e, i) & 0xFFFFFF);
	if (black) {
		++shsFade.black;
		if (next && !shsFade.lit) shsFade.level = 0;
		else if (shsFade.black > SHS_BLACK_WAIT) shsFade.level = shsFade.level > 16 ? shsFade.level - 16 : 0;
		if (shsFade.level < 256) ++shsFade.dark;
	} else {
		shsFade.black = 0;
		if (!lit || lit < 256 || *white || shsFade.dark < 3 || shsFade.level > 240) shsFade.level = 256, shsFade.dark = 0;
		else shsFade.level += 16;
	}
	if (shsFade.level < lit) lit = shsFade.level;
	shsFade.frame = f, shsFade.lit = lit, shsFade.white = *white;
	return lit;
}
static bool shs_dark(Emu* e) {
	int w = 0;
	return !shs_lit(e, &w);
}
/* a window of the game's in the lower half: a conversation, START's menu (its name), a question. By its edge: the same tile
 * twice running in the windows' own colours (dungeons put things on this layer too, and the second game an item's name) */
static bool shs_box(Emu* e) {
	if (!(emu_io16(e, 0x00) & 0x100)) return false; /* (what's left of the last one, the layer off) */
	for (int y = 10; y < 20; ++y) {
		for (int x = 0; x < 29; ++x) {
			const int t = shs_map(e, SHS_MAP0, x, y);
			if (t >> 12 == 15 && t == shs_map(e, SHS_MAP0, x + 1, y)) return true;
		}
	}
	return false;
}
static bool shs_hud(Emu* e) {
	for (uint32_t o = 0x07000000u; o < 0x07000400u; o += 8) {
		if ((emu_read16(e, o) & 0xC3FF) == 0x4002 && (emu_read16(e, o + 2) & 0xC1FF) == 0xC1FD && !(emu_read16(e, o + 4) & 0xC00)) return true;
	}
	return false;
}
/* one of the game's full pages: the Status, the Item page, a shop */
static bool shs_page(Emu* e) {
	return emu_io16(e, 0x0A) != 0x1D01;
}
/* the Status page, by its two panels side by side (their corners, whatever the tiles are) */
static bool shs_status(Emu* e) {
	if (emu_io16(e, 0x0A) != 0x5A01) return false;
	const int l = shs_map(e, SHS_MAP2, 7, 3), r = shs_map(e, SHS_MAP2, 14, 3);
	/* (Japan's are a column apart) */
	return l && r && l != r && (shs_map(e, SHS_MAP2, 15, 3) == l || shs_map(e, SHS_MAP2, 16, 3) == l) && shs_map(e, SHS_MAP2, 29, 3) == r && shs_map(e, SHS_MAP2, 7, 4) != l;
}
static bool shs_status_lit(Emu* e) {
	int w = 0;
	return shs_status(e) && shs_lit(e, &w) == 256 && !w; /* (and its box all the way open) */
}

static void shs_fade_step(Emu* e) {
	int w;
	shs_fade(e, &w);
}
static uint32_t shs_virt(Emu* e, uint32_t addr) {
	switch (addr) {
	case SHS_V_ON: shs_fade_step(e); return shs_hud(e) && !shs_status(e);
	case SHS_V_TAKE: return shs_hud(e) && !shs_page(e) && !shs_dark(e);
	case SHS_V_LOGO: return shs_hud(e) ? shs_status(e) : !shs_dark(e);
	case SHS_V_OUT: return (emu_io16(e, 0x00) & 0xFF07) == 0x1200 && emu_io16(e, 0x0A) == 0x1D00;
	}
	return 0;
}

/* START, LEFT, A on the hidden copy, each once the one before shows, till `up`; its menu always starts on Item */
static const char* shs_open(Emu* s, const void* state, bool (*hud)(Emu*), bool (*page)(Emu*), bool (*up)(Emu*)) {
	if (!emu_state_load(s, state)) return "state load failed";
	emu_frame_blind(s, 0);
	if (!hud(s) || page(s)) return "not playing";
	if (shs_box(s)) return "a conversation, or a menu open";
	for (int f = 0; f < 60 && !shs_box(s) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 < 4 ? K_START : 0);
	if (!shs_box(s)) return "START's menu didn't open";
	for (int f = 0; f < 10; ++f) emu_frame_blind(s, 0);
	for (int f = 0; f < 12; ++f) emu_frame_blind(s, f < 4 ? K_LEFT : 0);
	for (int f = 0; f < 110 && !page(s) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 60 < 4 ? K_A : 0);
	/* (another page in its place, lit: Status can't be chosen in the second game's boss fights, and A opens the first) */
	int other = 0, held = 0;
	for (int f = 0, w = 0; f < 120 && other < 4 && held < 2 && !emu_cancelled(s); ++f) {
		emu_frame_blind(s, 0);
		held = up(s) ? held + 1 : 0;
		other = !held && page(s) && shs_lit(s, &w) == 256 ? other + 1 : 0;
	}
	return held >= 2 ? NULL : "the Status page didn't open";
}

/* the page's own HP (the live one goes there, SHS-3), the bar behind the chosen stat, and the line of help (SHS-2) */
static const SpriteRule shsPageHide[] = {
	{ -8, 2, 60, 2, 0, 1023, 0 },
	{ 48, 40, 64, 112, 0, 1023, 0, 0, 0, 1u << 5 },
	{ -8, 138, 239, 146, 0, 1023, 0 },
};
/* The page's blue background moves a row a frame from the moment it opens: a clock. Each picture is taken at the same tick
 * of it, so the faces over the points, which move too, and the background are alike in all of them. Early: the game goes
 * on behind its menus, and a hit closes the page. Not if the hero was just dealt one, which the page shows for 40 frames or
 * so (other colours, its figure over him): the next picture is a second away */
#define SHS_TICK 44
static bool shs_hit(Emu* s) {
	for (uint32_t o = 0x07000000u; o < 0x07000400u; o += 8) {
		const int a0 = emu_read16(s, o), a1 = emu_read16(s, o + 2), y = a0 & 0xFF;
		if ((a0 & 0xC300) == 0 && !(a1 & 0xC000) && y >= 44 && y <= 108 && (a1 & 0x1FF) < 56) return true;
	}
	return false;
}
static bool shs_tick(Emu* s, int tick) {
	for (int f = 0; f < 140 && emu_io16(s, 0x1E) != tick && !emu_cancelled(s); ++f) emu_frame_blind(s, 0);
	return emu_io16(s, 0x1E) == tick && shs_status_lit(s);
}
static const char* shs_compose(Emu* s, const void* state, uint32_t* out, int w, int h) {
	if (w != GBA_W || h != GBA_H) return "wrong size";
	const char* why = shs_open(s, state, shs_hud, shs_page, shs_status_lit);
	if (why) return why;
	if (!shs_tick(s, SHS_TICK)) return "the Status page closed again";
	if (shs_hit(s)) return "the hero was just hit";
	emu_hide_sprites(s, shsPageHide, COUNT(shsPageHide));
	paint_layers(s, out, w, 0x1F, 0, 0, GBA_W - 1, GBA_H - 1);
	paint_layers(s, out, w, 0x1B, 60, 0, GBA_W - 1, 7); /* (the prompts: BG2's top row) */
	emu_hide_sprites(s, NULL, 0);
	return NULL;
}
