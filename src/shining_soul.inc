/* ---------------------------------------------------------------- Shining Soul (AHUE, AHUP, AHUJ)
 *
 * docs/games/shining-soul.md. In the game the second screen is the Status page of START's menu, opened on the hidden copy,
 * with the HUD of the game screen live over its own, and the Item page while the player has the Status page open. Everything
 * but SHS_OAM is told by the display, the same in every release. */
#define SHS_V_ON 0xF0000A60u   /* the HUD is up, and not the player's own Status page: it goes to the second screen (SHS-3) */
#define SHS_V_TAKE 0xF0000A61u /* playing, or on the player's own Status page: the pages can be taken (SHS-2, SHS-5) */
#define SHS_V_LOGO 0xF0000A62u /* the player's own Status page with no Item page yet (SHS-5), or a picture without the HUD (SHS-7) */
#define SHS_V_OUT 0xF0000A63u  /* the title: the page forgotten (SHS-7) */
#define SHS_V_SOON 0xF0000A64u /* the HUD in the sprite list's copy in memory: drawn in a frame (SHS-3) */
#define SHS_OAM 0x03001D40u    /* (that copy, the same in every release) */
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
static bool shs_hud_in(Emu* e, uint32_t list) {
	for (uint32_t o = list; o < list + 0x400u; o += 8) {
		if ((emu_read16(e, o) & 0xC3FF) == 0x4002 && (emu_read16(e, o + 2) & 0xC1FF) == 0xC1FD && !(emu_read16(e, o + 4) & 0xC00)) return true;
	}
	return false;
}
static bool shs_hud(Emu* e) {
	return shs_hud_in(e, 0x07000000u);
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
/* The Item page, for while the player's own Status page is open (SHS-5): a picture kept from capture to capture, as it's only
 * taken with every third Status page in play. One set for both games: one is played at a time (reset by composers_forget) */
BIG_FILE2(uint32_t, shsItem, 1, GBA_W * GBA_H)
static bool shsItemHave; /* it has been taken */
static int shsItemWait;  /* Status pages till it's tried again */
static void shs_forget(void) {
	shsItemHave = false, shsItemWait = 0;
}

static uint32_t shs_virt(Emu* e, uint32_t addr) {
	switch (addr) {
	case SHS_V_SOON: return shs_hud_in(e, SHS_OAM) && !shs_status(e);
	case SHS_V_ON: shs_fade_step(e); return shs_hud(e) && !shs_status(e);
	case SHS_V_TAKE: return shs_hud(e) && (!shs_page(e) || shs_status(e)) && !shs_dark(e);
	case SHS_V_LOGO: return shs_hud(e) ? shs_status(e) && !shsItemHave : !shs_dark(e);
	case SHS_V_OUT: return (emu_io16(e, 0x00) & 0xFF07) == 0x1200 && emu_io16(e, 0x0A) == 0x1D00;
	}
	return 0;
}

/* the game's closing box all the way open, or none (shs_lit leaves it out with the HUD up) */
static bool shs_wide(Emu* e) {
	if (!(emu_io16(e, 0x00) & 0x2000)) return true;
	const int h = emu_io16(e, 0x40), v = emu_io16(e, 0x44);
	return !(h >> 8) && (h & 0xFF) >= GBA_W && !(v >> 8) && (v & 0xFF) >= GBA_H;
}
static int shs_hold(Emu* live) {
	return shs_status(live);
}

/* How a game's pages are told, for shs_open */
typedef struct {
	bool (*hud)(Emu*), (*page)(Emu*), (*status)(Emu*);
	bool (*up[2])(Emu*); /* the Status page and the Item page, lit */
} ShsPages;
/* START, LEFT, A on the hidden copy (item: START, UP, A), each once the one before shows: the menu is a cross, Item at its
 * top and Status at its left, and it starts on either (on Status with points to spend).
 * From the player's own Status page, B first, which goes straight back to the game */
static const char* shs_open(Emu* s, const void* state, const ShsPages* g, bool item) {
	if (!emu_state_load(s, state)) return "state load failed";
	emu_frame_blind(s, 0);
	int other = 0, held = 0, w = 0;
	if (g->hud(s) && g->status(s)) {
		for (int f = 0; f < 120 && g->page(s) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 30 < 4 ? K_B : 0);
		for (int f = 0; f < 120 && held < 30 && !emu_cancelled(s); ++f) {
			emu_frame_blind(s, 0);
			held = g->hud(s) && shs_wide(s) && shs_lit(s, &w) == 256 ? held + 1 : 0;
		}
		held = 0;
	}
	if (!g->hud(s) || g->page(s)) return "not playing";
	if (shs_box(s)) return "a conversation, or a menu open";
	for (int f = 0; f < 60 && !shs_box(s) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 20 < 4 ? K_START : 0);
	if (!shs_box(s)) return "START's menu didn't open";
	for (int f = 0; f < 10; ++f) emu_frame_blind(s, 0);
	for (int f = 0; f < 12; ++f) emu_frame_blind(s, f < 4 ? item ? K_UP : K_LEFT : 0);
	for (int f = 0; f < 110 && !g->page(s) && !emu_cancelled(s); ++f) emu_frame_blind(s, f % 60 < 4 ? K_A : 0);
	/* (another page in its place, lit: Status can't be chosen in the second game's boss fights, and A opens the first) */
	for (int f = 0; f < 120 && other < 4 && held < 2 && !emu_cancelled(s); ++f) {
		emu_frame_blind(s, 0);
		held = g->up[item](s) ? held + 1 : 0;
		other = !held && g->page(s) && shs_wide(s) && shs_lit(s, &w) == 256 ? other + 1 : 0;
	}
	return held >= 2 ? NULL : item ? "the Item page didn't open" : "the Status page didn't open";
}

/* A row of the pages' background (BG3: 32 x 32 tiles of 16 colours), as the renderer draws it, at the scroll `vofs` */
static void shs_back_row(Emu* s, uint32_t* out, int vofs, int y) {
	const int cnt = emu_io16(s, 0x0E), hofs = emu_io16(s, 0x1C), row = (vofs + y) & 0xFF;
	const uint32_t map = 0x06000000u + (uint32_t) (cnt >> 8 & 31) * 0x800u, tiles = 0x06000000u + (uint32_t) (cnt >> 2 & 3) * 0x4000u;
	for (int x = 0; x < GBA_W; ++x) {
		const int col = (hofs + x) & 0xFF, t = emu_read16(s, map + (uint32_t) ((row >> 3) * 32 + (col >> 3)) * 2);
		const int px = t & 0x400 ? 7 - (col & 7) : col & 7, py = t & 0x800 ? 7 - (row & 7) : row & 7;
		const int pair = emu_read8(s, tiles + (uint32_t) ((t & 0x3FF) * 32 + py * 4 + px / 2)), i = px & 1 ? pair >> 4 : pair & 15;
		const uint32_t c = emu_read16(s, 0x05000000u + (uint32_t) (i ? (t >> 12) * 16 + i : 0) * 2);
		const uint32_t rgb = (c & 31) << 3 | (c >> 5 & 31) << 11 | (c >> 10 & 31) << 19;
		out[x] = 0xFF000000u | rgb | (rgb >> 5 & 0x070707);
	}
}
/* The page without its box of words (rows 0 to `end` of px), `down` rows lower, in the middle of the screen, on its own
 * background, which goes down with it: above and below, its next rows (SHS-2) */
#define SHS_END 135
static void shs_centre(Emu* s, uint32_t* out, const uint32_t* px, int end, int down, int vofs) {
	for (int y = 0; y < GBA_H; ++y) {
		if (y >= down && y - down <= end) memcpy(&out[y * GBA_W], &px[(y - down) * GBA_W], GBA_W * 4);
		else shs_back_row(s, &out[y * GBA_W], vofs, y - down);
	}
}
/* The Item page's hand: the one 16x16 sprite in palette 12 (the things on it are in others) */
static SpriteRule shs_hand(Emu* s) {
	SpriteRule none = { -8, -8, -8, -8, 0, 0, 0 };
	for (uint32_t o = 0x07000000u; o < 0x07000400u; o += 8) {
		const int a0 = emu_read16(s, o), a1 = emu_read16(s, o + 2), a2 = emu_read16(s, o + 4);
		if ((a0 & 0xC300) || (a1 & 0xC000) != 0x4000 || a2 >> 12 != 12 || (a0 & 0xFF) >= GBA_H) continue;
		return (SpriteRule) { -16, -16, GBA_W, GBA_H, a2 & 0x3FF, a2 & 0x3FF, -1, .palMask = 1u << 12 };
	}
	return none;
}
/* The Item page (SHS-5, SHS2-5), by each game's own: `changed`: a figure is marked as what the thing under the hand would
 * make it (the second game shows it in the figure's place), so the hand is moved on till none is; `hud`: the page's own HP;
 * the box x0..x1, y0..y1: what else of its top is left out. Its background goes on from wherever it was: put at the Status
 * page's scroll, or it would jump with each new picture. Nothing on the page is see-through */
typedef struct {
	const ShsPages* g;
	bool (*changed)(Emu*);
	SpriteRule hud;
	int x1, y1, down, vofs;
} ShsItem;
static const char* shs_item_take(Emu* s, const void* state, uint32_t* out, const ShsItem* t) {
	const char* why = shs_open(s, state, t->g, true);
	if (why) return why;
	for (int i = 0; i < 12 && t->changed(s) && !emu_cancelled(s); ++i) {
		for (int f = 0; f < 14; ++f) emu_frame_blind(s, f < 4 ? i % 4 == 3 ? K_DOWN : K_RIGHT : 0);
	}
	if (t->changed(s) || !t->g->up[1](s)) return "the Item page closed again, or a figure on it is marked";
	uint32_t (*const pic)[GBA_W * GBA_H] = pageBufGet(); /* (made by shs_both) */
	uint32_t *px = pic[0], *back = pic[1], *bare = pic[3];
	const SpriteRule hide[] = { t->hud, shs_hand(s) };
	emu_hide_sprites(s, hide, COUNT(hide));
	paint_layers(s, px, GBA_W, 0x1F, 0, 0, GBA_W - 1, GBA_H - 1);
	paint_layers(s, back, GBA_W, 0x08, 0, 0, GBA_W - 1, GBA_H - 1);
	paint_layers(s, bare, GBA_W, 0x17, 0, 0, GBA_W - 1, GBA_H - 1);
	emu_hide_sprites(s, NULL, 0);
	/* what's the page's: unlike its background, or there without it */
	const uint32_t c = emu_read16(s, 0x05000000u), rgb = (c & 31) << 3 | (c >> 5 & 31) << 11 | (c >> 10 & 31) << 19, none = rgb | (rgb >> 5 & 0x070707);
	for (int y = 0; y <= SHS_END; ++y) {
		uint32_t row[GBA_W];
		shs_back_row(s, row, t->vofs, y);
		for (int x = 0, i = y * GBA_W; x < GBA_W; ++x, ++i) {
			if ((x <= t->x1 && y <= t->y1) || (!((px[i] ^ back[i]) & 0xFFFFFF) && (bare[i] & 0xFFFFFF) == none)) px[i] = row[x];
		}
	}
	shs_centre(s, out, px, SHS_END, t->down, t->vofs);
	return NULL;
}
/* Both pages, by each game's own two: the Status page every time, the Item page with it when it's its turn or the player is
 * on the Status page; without a Status page nothing (the second game's boss fights), without an Item page the last one */
static const char* shs_both(Emu* s, const void* state, uint32_t* const* out, int* n, int* step, const ShsPages* g,
                            const char* (*status)(Emu*, const void*, uint32_t*), const char* (*item)(Emu*, const void*, uint32_t*)) {
	uint32_t (*const pic)[GBA_W * GBA_H] = pageBufGet();
	uint32_t (*const kept)[GBA_W * GBA_H] = shsItemGet();
	if (!pic || !kept) return "out of memory"; /* (no memory for them: issue #140) */
	const char* why = status(s, state, out[0]);
	if (why) return why;
	if (!emu_state_load(s, state)) return "state load failed";
	emu_frame_blind(s, 0);
	if (g->status(s) || --shsItemWait < 0) {
		shsItemWait = 2;
		why = item(s, state, pic[2]);
		if (!why) memcpy(kept[0], pic[2], PICTURE_BYTES), shsItemHave = true;
		else if (getenv("GBADS_DEBUG")) fprintf(stderr, "Item page: %s\n", why);
		if (emu_cancelled(s)) return "called off";
	}
	if (shsItemHave) memcpy(out[1], kept[0], PICTURE_BYTES);
	*n = shsItemHave ? 2 : 1, *step = 1;
	return NULL;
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
static bool shs_tick(Emu* s, int tick, bool (*up)(Emu*)) {
	for (int f = 0; f < 140 && emu_io16(s, 0x1E) != tick && !emu_cancelled(s); ++f) emu_frame_blind(s, 0);
	return emu_io16(s, 0x1E) == tick && up(s);
}
static bool shs_item_lit(Emu* e) {
	int w = 0;
	return shs_page(e) && !shs_status(e) && shs_wide(e) && shs_lit(e, &w) == 256 && !w;
}
static const ShsPages shsPages = { shs_hud, shs_page, shs_status, { shs_status_lit, shs_item_lit } };
/* The face over STATUS (i 0) and over SKILL POINT (1): with points to spend it has an arrow and a purple background, without
 * any "No" and a grey one. True: "No", *rule its sprite */
static bool shs_no_points(Emu* s, int i, SpriteRule* rule) {
	const int at = i ? 128 : 56;
	for (uint32_t o = 0x07000000u; o < 0x07000400u; o += 8) {
		const int a0 = emu_read16(s, o), a1 = emu_read16(s, o + 2), a2 = emu_read16(s, o + 4);
		if ((a0 & 0xC0FF) != 15 || (a1 & 0xC000) != 0x8000 || (a1 & 0x1FF) != at || a2 >> 12 != 11) continue;
		int purple = 0;
		for (uint32_t b = 0; b < 16 * 32; ++b) {
			const int v = emu_read8(s, 0x06010000u + (uint32_t) (a2 & 0x3FF) * 32 + b);
			purple += ((v & 15) == 10) + (v >> 4 == 10);
		}
		*rule = (SpriteRule) { at - 16, 0, at + 16, 32, a2 & 0x3FF, a2 & 0x3FF, -1, .palMask = 1u << 11 };
		return !purple;
	}
	return false;
}
#define SHS_DOWN 10      /* the Status page, rows 4 to 135, to the middle; the live HP with it (SHS-2, SHS-3) */
#define SHS_ITEM_DOWN 8  /* the Item page, from its money in row 8 */
static const char* shs_status_page(Emu* s, const void* state, uint32_t* out) {
	const char* why = shs_open(s, state, &shsPages, false);
	if (why) return why;
	if (!shs_tick(s, SHS_TICK, shs_status_lit)) return "the Status page closed again";
	if (shs_hit(s)) return "the hero was just hit";
	uint32_t* px = *pageBufGet(); /* (made by shs_both) */
	SpriteRule hide[COUNT(shsPageHide) + 2];
	int n = COUNT(shsPageHide);
	memcpy(hide, shsPageHide, sizeof(shsPageHide));
	for (int i = 0; i < 2; ++i) n += shs_no_points(s, i, &hide[n]);
	emu_hide_sprites(s, hide, n);
	paint_layers(s, px, GBA_W, 0x1F, 0, 0, GBA_W - 1, GBA_H - 1);
	paint_layers(s, px, GBA_W, 0x1B, 60, 0, GBA_W - 1, 7); /* (the prompts: BG2's top row) */
	emu_hide_sprites(s, NULL, 0);
	shs_centre(s, out, px, SHS_END, SHS_DOWN, SHS_TICK);
	return NULL;
}
/* (the figures a thing would change them to come after the page's own, rows 14 to 16) */
static bool shs_changed(Emu* s) {
	for (int y = 14; y < 17; ++y) {
		for (int x = 0; x < 30; ++x) {
			if (x % 10 >= 7 && shs_map(s, SHS_MAP0, x, y)) return true;
		}
	}
	return false;
}
static const char* shs_item_page(Emu* s, const void* state, uint32_t* out) {
	static const ShsItem t = { &shsPages, shs_changed, { -8, 2, 60, 2, 0, 1023, 0 }, GBA_W - 1, 7, SHS_ITEM_DOWN, SHS_TICK };
	return shs_item_take(s, state, out, &t);
}
static const char* shs_compose(Emu* s, const void* state, uint32_t* const* out, int* n, int* step, int w, int h) {
	if (w != GBA_W || h != GBA_H) return "wrong size";
	return shs_both(s, state, out, n, step, &shsPages, shs_status_page, shs_item_page);
}
