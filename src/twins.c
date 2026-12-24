/* The Pinball copies: see twins.h. */
#include "twins.h"
#include "second.h"
#include "trace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "clamp.h"

/* (only this file's: declared here so their order in the file doesn't matter) */
static bool twinSweep, twinSweepRan;
static bool twinRun;
static void* twinStates[2];
static uint32_t twinKeys[2];
static int twinHave, twinCur;
static const MapProfile* twinProf;
static bool tallTrace;
static int twinShakeNow, twinShakeNext;
static bool tallMsg, tallGameTop;
static bool tallTopLogo;
static bool tallFixedBot;
static int tallFixedHold;
static uint32_t lastTop[GBA_W * GBA_H];
static bool haveLastTop;
static bool twin_ball(Emu* e, uint32_t S, int32_t* x, int32_t* y);
static bool tall_carry(const MapProfile* p);
static bool tall_fixed(const MapProfile* p);
static int tall_rows_of(const MapProfile* p, Emu* e);
static int tall_top_of(const MapProfile* p);
static int tall_view(const MapProfile* p, Emu* e);
static int tall_shake(const MapProfile* p, Emu* e);
static int obj_height(uint16_t a0, uint16_t a1);
static int obj_width(uint16_t a0, uint16_t a1);
static uint16_t tallFixed[128][3];
static int nTallFixed;
static int tallBandY0, tallBandY1;
static uint16_t tallBandFixed[128][3];
static int nTallBandFixed;
static void game_oam_take(void);
static void twin_hide(Twin* tw);
static void twin_first(void* arg);
static uint32_t twinFrameKeys;
static void twin_second(void* arg);
static void twin_step(void);



/* profile tall.live: two more copies of the game drawing the table's rows
 * the game's camera doesn't (update_tall). twins[0] is held at the top of
 * the lower view (row tall.rows - 320), twins[1] 160 rows below the view's
 * top (the game's view, at most rows - 320). Every frame each copy is
 * taken from the game's state from before the frame before (run_frame
 * keeps the last two), held at its row and run that frame with the game's
 * keys, then this frame, whose picture it shows: its logic is always the
 * game's, but its picture is of its own rows, with its own sprites and
 * scroll for them. (A copy left running on its own fell behind the game:
 * the game counts some things only when they're on its own screen, such as
 * the bumper hits that uncover catch mode's portrait.) The copies' camera
 * stores are no-ops: they're moved by setting their camera. The copies run
 * on two worker threads, the second frame while the game runs its own. */

Twin twins[TWINS];
bool twinOpen;
uint64_t twinSeq; /* counts run_frame calls; jumps on a load or rewind (bug_reset) */
static bool twinSweep; /* (carry) the game's intro and opening sweep (profile carry.sweep): the copies' pictures before the game's */
static bool twinSweepRan; /* (what this frame's copies ran with: update_tall prefers their pictures) */
static bool twinNeedBase; /* (carry restore) plain with nothing kept yet: the copies' rows from the ROM */
/* (carry) the game's sideways scroll for this frame, read before it runs
 * (twins_before): the view's shadows (profile carry.hofs) and BG0/BG1's
 * registers, put into each copy before its second frame (twin_second) */
static uint16_t twinHofs[4], twinHofsReg[2];
static uint32_t twinCamX;
static bool twinRun;       /* the copies are to run (a table they know, its sweep over, a ball) */
static int twinArmed;      /* frames on a table they know, with no sweep of the table going on */
static void* twinStates[2]; /* the game's state from before each of the last two frames */
static uint32_t twinKeys[2];
static int twinHave, twinCur; /* how many of them there are; the latest */
static int twinPanAt, twinPanStill; /* (carry) the game's view layer's sideways scroll, and for how many frames it's held */
static int twinShakeStill; /* (carry) for how many frames the game's table hasn't shaken */
static bool twinMapLag; /* (carry) the game's map behind its scroll and its picture left out: the top screen all a copy */
static const MapProfile* twinProf;
static bool tallTrace; /* GBADS_TALL_TRACE: a line a frame about the live view */
static int twinShakeNow, twinShakeNext; /* the game's screen shake in this frame's picture / the next's */
static int twinViewHist[4], twinViewHave; /* viewLag: the camera after each of the last frames, newest first */
static bool tallMsg, tallGameTop; /* (for the log: PP-11's screen, the top screen's picture) */
static bool tallTopLogo; /* PP-11's screen up with no table rows above it: the logo on the top screen */
static uint32_t tallLogo[GBA_W * GBA_H]; /* that logo picture, kept */
static bool tallLogoMade;
static unsigned tallLogoGen;
static uint32_t tallLogoBack;
static bool tallFixedBot; /* PP-10: the game's banners on the bottom screen (the ball's there) */
static int tallFixedHold; /* frames the banners stay where they went with none shown */
static uint32_t lastTop[GBA_W * GBA_H]; /* the top screen before PP-11's screen came up */
static bool haveLastTop;
static int sweepHold; /* (carry) frames the sweep's arrangement is kept after it (twin_step) */

static bool twin_ball(Emu* e, uint32_t S, int32_t* x, int32_t* y) {
	uint32_t b = emu_read32(e, S + twinProf->tall.live.ball);
	if (b < 0x02000000 || b >= 0x02040000) return false;
	*x = (int32_t) emu_read32(e, b + 0x34), *y = (int32_t) emu_read32(e, b + 0x38);
	return true;
}

/* The table's rows: all of them, or (carry) the visible ones of the table
 * up now; the view's top row at its highest; the screen shake */
static bool tall_carry(const MapProfile* p) { return p && p->tall.live.carry.cam; }
/* (live.fixed: Mario Power Tennis's court, a view that stands still) */
static bool tall_fixed(const MapProfile* p) { return p && p->tall.live.fixed.cam; }
static int tall_rows_of(const MapProfile* p, Emu* e) {
	const typeof(p->tall.live.carry)* C = &p->tall.live.carry;
	if (C->cam && C->rowsAlt && C->rowsAltOn.addr && memprobes_match(&C->rowsAltOn, 1, e)) return C->rowsAlt;
	if (!C->cam || !C->rowsAt) return p->tall.rows;
	int h = emu_read16(e, C->rowsAt) - C->bottomLess;
	return h > 2 * GBA_H + C->top && h < 1024 ? h : 2 * GBA_H + C->top;
}
static int tall_top_of(const MapProfile* p) { return p->tall.live.carry.cam ? p->tall.live.carry.top : 0; }
/* the view's row as the game keeps it (the next frame's BG VOFS; carry:
 * less viewOff, Muppet Pinball Mayhem's camera being 16 rows below it) */
static int tall_view(const MapProfile* p, Emu* e) {
	int v = p->tall.live.view ? (int16_t) emu_read16(e, p->tall.live.view) : (emu_io16(e, 0x10 + 4 * p->tall.live.viewBg + 2) & 0x1FF);
	return v - p->tall.live.carry.viewOff;
}
static int tall_cam(const MapProfile* p, Emu* e);
static int tall_shake(const MapProfile* p, Emu* e) {
	const typeof(p->tall.live)* L = &p->tall.live;
	if (L->carry.cam) return L->carry.shakeAt ? (L->carry.shakeByte ? (int8_t) emu_read8(e, L->carry.shakeAt) : (int16_t) emu_read16(e, L->carry.shakeAt)) : 0;
	if (L->fixed.cam) return 0;
	uint32_t S = emu_read32(e, L->state);
	return S >= 0x02000000 && S < 0x02040000 ? (int8_t) emu_read8(e, S + L->shake) : 0;
}
/* the camera's row without its shake (viewNoShake: the profile's view is that already, The Pinball of the Dead's camera) */
static int tall_cam(const MapProfile* p, Emu* e) { return tall_view(p, e) - (p->tall.live.carry.viewNoShake ? 0 : tall_shake(p, e)); }

/* A copy just taken from the game: its scroll and table tiles set for
 * camera row `row` at once, as if it had scrolled there (profile
 * tall.live.jump). */
static void twin_jump(Emu* e, uint32_t T, int row) {
	const typeof(twinProf->tall.live.jump)* J = &twinProf->tall.live.jump;
	if (!J->ring) return;
	int nt = row >> 3;
	size_t ewSize;
	const uint8_t* ew = emu_memory(e, 2, &ewSize); /* (EWRAM, 0x02000000) */
	for (int R = S_MAX(nt, 0); R < nt + J->slots && R < J->tileRows; ++R) {
		uint32_t src = R < J->split ? J->src[0] + R * 0x400 : J->src[1] + (R - J->split) * 0x400;
		uint32_t dst = J->ring + ((R + J->slotOff) % J->slots) * 0x400;
		if (ew && src - 0x02000000 + 0x400 <= ewSize) emu_vram_write(e, dst - 0x06000000, ew + (src - 0x02000000), 0x400);
	}
	emu_write16(e, T + J->last, (uint16_t) nt);
	for (int i = 0; i < 4; ++i) if (J->scroll[i]) emu_write16(e, T + J->scroll[i], (uint16_t) row);
	for (int i = 0; i < 3; ++i) if (J->scrollAt[i]) emu_write16(e, J->scrollAt[i], (uint16_t) row);
	for (int bg = 0; bg < 4; ++bg) if ((J->scrollVofs >> bg) & 1) emu_write16(e, 0x04000012 + bg * 4, (uint16_t) row);
	if (J->plus16) emu_write16(e, J->plus16, (uint16_t) (J->plus16Base + row + 16));
}

/* A sprite's height from its attribute 0 and 1 (double for an affine one
 * drawn double size). */
static int obj_height(uint16_t a0, uint16_t a1) {
	static const uint8_t h[3][4] = { { 8, 16, 32, 64 }, { 8, 8, 16, 32 }, { 16, 32, 32, 64 } };
	int s = a0 >> 14;
	int v = s < 3 ? h[s][a1 >> 14] : 8;
	return (a0 & 0x0300) == 0x0300 ? v * 2 : v;
}
static int obj_width(uint16_t a0, uint16_t a1) {
	static const uint8_t w[3][4] = { { 8, 16, 32, 64 }, { 16, 32, 32, 64 }, { 8, 8, 16, 32 } };
	int s = a0 >> 14;
	int v = s < 3 ? w[s][a1 >> 14] : 8;
	return (a0 & 0x0300) == 0x0300 ? v * 2 : v;
}
/* the game's sprites at the same place on the screen whatever the camera,
 * this frame (found against twins[0]; drawn by the HUD split, to be laid
 * over the top screen) */
static uint16_t tallFixed[128][3];
static int nTallFixed;
/* (carry) the rows where the score bar's layers drew something over the
 * table last frame (a box, a banner; -1: none): only the fixed sprites
 * there go to the top screen with it */
static int tallBandY0 = -1, tallBandY1 = -1;
static uint16_t tallBandFixed[128][3];
static int nTallBandFixed;

static uint8_t gameOam[1024]; /* the game's shadow sprite table and view before this frame (run_frame) */
static int gameView;
static void game_oam_take(void) {
	const typeof(twinProf->tall.live)* L = &twinProf->tall.live;
	for (int i = 0; i < 1024; i += 2) { uint16_t v = emu_read16(sec.emu, L->oam + i); gameOam[i] = v & 0xFF, gameOam[i + 1] = v >> 8; }
	gameView = tall_view(twinProf, sec.emu);
}
#define GAME_OAM16(off) ((uint16_t) (gameOam[(off)] | gameOam[(off) + 1] << 8))

/* The sprites each copy leaves out this frame, from the shadow sprite
 * tables (what this frame shows) and the views each shows them with
 * (PP-10). A copy's sprite alike one of the game's sprites on the game's
 * screen (attributes 1 and 2, the high byte of 0) is either the same thing
 * on the table, seen from the copy's camera: kept if that puts it on the
 * copy's screen, left out if it's only there because the hardware wraps its
 * position round (a message's letters); or at the same place on the screen
 * whatever the camera (a banner, the Mart's items): left out, the game's
 * picture shows it. */
/* The copy the game's sprites fixed to its screen are found against (they
 * are where they are on the game's screen while the copy's view differs):
 * twins[0]; live.fixed's twins[1], whose view is never the game's (twins[0]'s
 * is now and then, and then nothing is found: the scores stayed in the top
 * copy's picture and out of the HUD split's, on both screens at once) */
static Twin* twin_fixer(void) { return tall_fixed(twinProf) ? &twins[1] : &twins[0]; }
/* (hudUpFrom) one of the HUD's sprites, by its row and tile: found fixed to
 * the screen or not (as the table speeds up, the copies can't tell) */
static bool hud_up_sprite(uint16_t a0, uint16_t a2) {
	const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
	int y = a0 & 0xFF, tile = a2 & 0x3FF;
	return C->hudUpFrom && y >= C->hudUpFrom && y < GBA_H && tile >= C->hudUpTiles[0] && tile <= C->hudUpTiles[1];
}
static void twin_hide(Twin* tw) {
	const typeof(twinProf->tall.live)* L = &twinProf->tall.live;
	uint32_t o = L->oam;
	int gs = gameView, cs = tall_view(twinProf, &tw->e);
	static uint16_t gA[128][4]; /* the game's sprites on its screen: attributes 0-2, y on its screen + 256 */
	int ng = 0;
	for (int i = 0; i < 128; ++i) {
		uint16_t a0 = GAME_OAM16(i * 8);
		if ((a0 & 0x0300) == 0x0200 || (a0 >> 14) == 3) continue;
		uint16_t a1 = GAME_OAM16(i * 8 + 2);
		int y = a0 & 0xFF, h = obj_height(a0, a1);
		if (y >= GBA_H) y -= 256;
		if (y >= GBA_H || y + h <= 0) continue; /* (off its screen) */
		gA[ng][0] = a0, gA[ng][1] = a1, gA[ng][2] = GAME_OAM16(i * 8 + 4), gA[ng][3] = (uint16_t) (y + 256), ++ng;
	}
	static uint16_t out[128][3];
	static bool gFixed[128];
	memset(gFixed, 0, sizeof(gFixed));
	int n = 0;
	for (int j = 0; j < 128 && n < 128; ++j) {
		uint16_t b0 = emu_read16(&tw->e, o + j * 8);
		if ((b0 & 0x0300) == 0x0200 || (b0 >> 14) == 3) continue;
		uint16_t b1 = emu_read16(&tw->e, o + j * 8 + 2), b2 = emu_read16(&tw->e, o + j * 8 + 4);
		bool table = false, fixed = false;
		int h = obj_height(b0, b1);
		const int* bt = twinProf->tall.live.carry.bannerTiles;
		bool tableTile = tall_carry(twinProf) && bt[1] && ((b2 & 0x3FF) < bt[0] || (b2 & 0x3FF) > bt[1]);
		bool wordTile = tall_carry(twinProf) && bt[1] && !tableTile && twinProf->tall.live.carry.bannerAll;
		for (int i = 0; i < ng && !table; ++i) {
			if (gA[i][1] != b1 || gA[i][2] != b2 || (gA[i][0] & 0xFF00) != (b0 & 0xFF00)) continue;
			int yt = (int) gA[i][3] - 256 + gs - cs; /* where the table puts it on the copy's screen */
			if (((yt + 256) & 0xFF) == (b0 & 0xFF)) {
				if (yt < GBA_H && yt + h > 0) table = true;
				else fixed = true; /* (wrapped round) */
			} else if ((gA[i][0] & 0xFF) == (b0 & 0xFF) && !tableTile) {
				fixed = gFixed[i] = true;
			}
		}
		/* (and those found fixed to the screen against twins[0], for one at
		 * the game's own camera, which can't tell) */
		for (int i = 0; i < nTallFixed && tw != twin_fixer() && !fixed && !tableTile; ++i) {
			fixed = tallFixed[i][0] == b0 && tallFixed[i][1] == b1 && tallFixed[i][2] == b2;
			if (fixed) table = false;
		}
		/* (live.fixed: a player's marker at its edge, the player in sight on
		 * the other screen) */
		const typeof(twinProf->tall.live.fixed)* F = &twinProf->tall.live.fixed;
		int ty = b0 & 0xFF, tile = b2 & 0x3FF;
		if (F->edgeHi && tile >= F->edgeLo && tile <= F->edgeHi && (ty <= 2 || (ty >= GBA_H - h - 2 && ty < GBA_H))) fixed = true, table = false;

		/* (hudUpFrom: the HUD's sprites always, even from a copy at the game's own
		 * camera, where they look like the table's) */
		if ((fixed && !table) || wordTile || hud_up_sprite(b0, b2)) out[n][0] = b0, out[n][1] = b1, out[n][2] = b2, ++n;
	}
	bool keepTop = tall_carry(twinProf) && twinProf->tall.live.carry.wholeScreens
	               && !twinProf->tall.hudBg && twinProf->tall.hudRow == GBA_H && tw == &twins[0]
	               && !twinProf->tall.live.carry.hudUpFrom && !twinProf->tall.live.carry.banners;
	if (keepTop) emu_hide_exact(&tw->e, NULL, 0), tw->hidden = 0;
	else emu_hide_exact(&tw->e, out, n), tw->hidden = n;
	if (tw == twin_fixer()) {
		nTallFixed = 0;
		const int* bt = twinProf->tall.live.carry.bannerTiles;
		for (int i = 0; i < ng; ++i) {
			bool word = tall_carry(twinProf) && twinProf->tall.live.carry.bannerAll && (gA[i][2] & 0x3FF) >= bt[0] && (gA[i][2] & 0x3FF) <= bt[1];
			if (!gFixed[i] && !word) continue;
			tallFixed[nTallFixed][0] = gA[i][0], tallFixed[nTallFixed][1] = gA[i][1], tallFixed[nTallFixed][2] = gA[i][2];
			++nTallFixed;
		}
	}
}

/* A copy's camera held so that its view (less the shake) is `target`: its
 * view is its camera's row plus the shake and its own pans' offsets, which
 * depend on where its camera is, so its camera is held that much higher
 * (as they are now, and as they moved last frame) */
static uint32_t twin_hold(Twin* tw, int target, int step) {
	const typeof(twinProf->tall.live)* L = &twinProf->tall.live;
	uint32_t T = emu_read32(&tw->e, L->state);
	if (T < 0x02000000 || T >= 0x02040000) return 0;
	int shake = (int8_t) emu_read8(&tw->e, T + L->shake);
	int own = (int16_t) emu_read16(&tw->e, L->view) - (int16_t) emu_read16(&tw->e, T + L->camRow) - shake;
	int row = target - own - step;
	emu_write32(&tw->e, T + L->cam, (uint32_t) row << 8);
	emu_write16(&tw->e, T + L->camRow, (uint16_t) row);
	return T;
}

/* (carry) the game's queue of copies at the next vblank: its entries into
 * the copy's BG tiles left out, the copy's own put in. Entries of qStride
 * bytes (12 by default: Sonic Pinball Party's destination, source, size;
 * Muppet Pinball Mayhem's 16: source, destination, size, kind), the count a
 * byte (or a word: qWide), from slot 0 (or a ring of qSlots from the start
 * index at qIndex) */
#define CARRY_Q 64
static int carry_q_stride(const typeof(twinProf->tall.live.carry)* C) { return C->qStride ? C->qStride : 12; }
static int carry_q_count(const typeof(twinProf->tall.live.carry)* C, Emu* e) {
	int n = C->qWide ? (int) emu_read32(e, C->qCount) : emu_read8(e, C->qCount);
	return n < 0 ? 0 : n > CARRY_Q ? CARRY_Q : n;
}
static void carry_q_set_count(const typeof(twinProf->tall.live.carry)* C, Emu* e, int n) {
	if (C->qWide) emu_write32(e, C->qCount, (uint32_t) n);
	else emu_write8(e, C->qCount, (uint8_t) n);
}
/* the address of the queue's i-th entry, from its start */
static uint32_t carry_q_at(const typeof(twinProf->tall.live.carry)* C, Emu* e, int i) {
	int slot = i;
	if (C->qIndex) {
		int slots = C->qSlots ? C->qSlots : CARRY_Q;
		slot = (int) ((emu_read32(e, C->qIndex) + (uint32_t) i) % (uint32_t) slots);
	}
	return C->qEntries + (uint32_t) (slot * carry_q_stride(C));
}
static bool carry_ring(const typeof(twinProf->tall.live.carry)* C, uint32_t d) {
	return d >= 0x06000000 + C->ringLo && d < 0x06000000 + C->ringHi;
}
static bool carry_q_ring(const typeof(twinProf->tall.live.carry)* C, Emu* e, uint32_t at) {
	return carry_ring(C, emu_read32(e, at + (uint32_t) C->qDst));
}
/* (and into the sprite tiles it keeps: the copy's own, as the ring's) */
static bool carry_q_own(const typeof(twinProf->tall.live.carry)* C, Emu* e, uint32_t at) {
	uint32_t d = emu_read32(e, at + (uint32_t) C->qDst);
	return carry_ring(C, d) || (C->objHi > C->objLo && d >= 0x06000000 + C->objLo && d < 0x06000000 + C->objHi);
}
/* (carry) the game's queue holds more than a row's copy into the ring (the
 * whole table's tiles loaded afresh) */
static bool carry_reload(Emu* e) {
	const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
	if (!C->qCount || C->qOverlay) return false;
	int n = carry_q_count(C, e);
	uint32_t big = C->qReload ? (uint32_t) C->qReload : 0x400;
	for (int i = 0; i < n; ++i) {
		uint32_t at = carry_q_at(C, e, i);
		if (carry_q_ring(C, e, at) && emu_read32(e, at + (uint32_t) (C->qSize ? C->qSize : 8)) > big) return true;
	}
	return false;
}
/* (carry layout) the copy's ring layout table, from its own ring slot */
static void carry_layout(Emu* e) {
	const typeof(twinProf->tall.live.carry.layout)* Ly = &twinProf->tall.live.carry.layout;
	if (!Ly->addr || Ly->slots <= 0) return;
	int slot = emu_read16(e, Ly->slotAt);
	for (int r = 0; r < Ly->rows; ++r)
		for (int c = 0; c < Ly->cols; ++c) {
			emu_write16(e, Ly->addr + (uint32_t) (r * Ly->cols + c) * 2, (uint16_t) (((slot + r) % Ly->slots) * Ly->cols + c));
		}
}
/* (restore and layout) the table row in the ring's start slot: the game keeps row R in slot (R + slotOff) mod slots, and its
 * slot moves a frame after its camera on a launch's climb, so the camera alone put redraws a row off */
static int carry_top_row(Emu* e) {
	const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
	const int n = C->restore.slots, cam = tall_view(twinProf, e) >> 3;
	int r = ((emu_read16(e, C->layout.slotAt) % n - C->restore.slotOff - cam) % n + n) % n;
	return cam + (r > n / 2 ? r - n : r);
}
static void carry_put(Twin* tw) {
	const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
	Emu* e = &tw->e;
	/* (restore and layout: the game's ring slot and row, before its own are put back: fixture redraws below) */
	const typeof(C->restore)* Rs = &C->restore;
	const bool remap = C->layout.slotAt && Rs->baseAt && Rs->slots > 0 && Rs->size > 0;
	const int headG = remap ? emu_read16(e, C->layout.slotAt) % Rs->slots : 0, rowG = remap ? carry_top_row(e) : 0;
	if (C->ringHi > C->ringLo) emu_vram_write(e, C->ringLo, tw->ring, C->ringHi - C->ringLo);
	if (C->objHi > C->objLo && tw->obj) emu_vram_write(e, C->objLo, tw->obj, C->objHi - C->objLo);
	for (int k = 0; k < 4 && C->vars[k].addr; ++k)
		for (int j = 0; j < C->vars[k].n; ++j) emu_write8(e, C->vars[k].addr + j, tw->vars[k][j]);
	carry_layout(e); /* (after the vars: its own ring slot is among them) */
	if (!C->qCount) return;
	int n = carry_q_count(C, e), m = 0, st = carry_q_stride(C);
	const int rowC = remap ? carry_top_row(e) : 0;
	tw->remapped = 0;
	/* (the game's other entries kept, in order, then the copy's own; read
	 * them all first: they're written back from the same start) */
	static uint32_t keep[2][CARRY_Q][4];
	uint32_t (*kp)[4] = keep[tw == &twins[0] ? 0 : 1];
	for (int i = 0; i < n; ++i) {
		uint32_t at = carry_q_at(C, e, i);
		uint32_t to = 0;
		int k = 0;
		if (carry_q_own(C, e, at)) {
			if (!remap) continue; /* (no ring to remap into: Rs->size can be 0, so not divided by below) */
			/* (restore and layout: a redraw inside one row's slot (The Pinball of the Dead's head, beaten, drawn back a
			 * row a frame) to that row's slot in the copy, which never drew it: its head stayed in another pose) */
			uint32_t d = emu_read32(e, at + (uint32_t) C->qDst) - 0x06000000 - C->ringLo, sz = emu_read32(e, at + (uint32_t) C->qSize) & 0xFFFF;
			uint32_t slot = d / (uint32_t) Rs->size, off = d % (uint32_t) Rs->size;
			if (!remap || slot >= (uint32_t) Rs->slots || off == 0 || off + sz > (uint32_t) Rs->size) continue;
			k = rowG + (int) ((slot + (uint32_t) Rs->slots - (uint32_t) headG) % (uint32_t) Rs->slots) - rowC;
			if (k < 0 || k >= Rs->slots) continue;
			to = 0x06000000 + C->ringLo + (uint32_t) (((emu_read16(e, C->layout.slotAt) % Rs->slots + k) % Rs->slots) * Rs->size) + off;
		}
		for (int j = 0; j < st / 4; ++j) kp[m][j] = emu_read32(e, at + (uint32_t) j * 4);
		/* (held while the top screen is all the copy: passed on a row a frame up a launch's climb, its head was two poses) */
		if (to && twinMapLag && tw->nheld < 16) {
			memcpy(tw->held[tw->nheld], kp[m], sizeof kp[m]);
			tw->held[tw->nheld][C->qDst / 4] = to, tw->heldRow[tw->nheld++] = rowC + k;
			continue;
		}
		if (to) kp[m][C->qDst / 4] = to, tw->remapped |= 1u << ((to - 0x06000000 - C->ringLo) / (uint32_t) Rs->size);
		++m;
	}
	for (int i = 0; i < tw->nheld && !twinMapLag && m < CARRY_Q; ++i) {
		const int k = tw->heldRow[i] - rowC;
		if (k < 0 || k >= Rs->slots) continue;
		const uint32_t off = (tw->held[i][C->qDst / 4] - 0x06000000 - C->ringLo) % (uint32_t) Rs->size;
		const uint32_t slot = (uint32_t) ((emu_read16(e, C->layout.slotAt) % Rs->slots + k) % Rs->slots);
		memcpy(kp[m], tw->held[i], sizeof kp[m]);
		kp[m++][C->qDst / 4] = 0x06000000 + C->ringLo + slot * (uint32_t) Rs->size + off, tw->remapped |= 1u << slot;
	}
	if (!twinMapLag) tw->nheld = 0;
	for (int i = 0; i < m; ++i)
		for (int j = 0; j < st / 4; ++j) emu_write32(e, carry_q_at(C, e, i) + (uint32_t) j * 4, kp[i][j]);
	for (int i = 0; i < tw->nq && m < CARRY_Q; ++i, ++m)
		for (int j = 0; j < st / 4; ++j) emu_write32(e, carry_q_at(C, e, m) + (uint32_t) j * 4, tw->q[i][j]);
	carry_q_set_count(C, e, m);
}
/* (carry, restore and layout) the game's copies of rows' first tiles into the ring as its table pans worked out from its
 * camera row before the frame and its ring slot after: a copy walking two tile rows a frame had row R's first tile in row
 * R + 2's slot, a black column down the table's left edge (The Pinball of the Dead). Each sent to its row's own slot */
static void carry_fix_columns(Twin* tw) {
	const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
	const typeof(C->restore)* Rs = &C->restore;
	if (!C->qCount || !C->qSrc || !C->layout.slotAt || !Rs->baseAt || Rs->slots <= 0 || Rs->stride <= Rs->size) return;
	Emu* e = &tw->e;
	uint32_t base = emu_read32(e, Rs->baseAt), tile = (uint32_t) (Rs->stride - Rs->size);
	int head = emu_read16(e, C->layout.slotAt) % Rs->slots, r0 = tall_view(twinProf, e) >> 3;
	int n = carry_q_count(C, e), m = 0, st = carry_q_stride(C);
	/* (and the redraws it made inside a row streaming in this frame (the queue holds only this frame's: the vblank took
	 * the rest), by as far as its start slot went: walking back two rows a frame, the boss's strips went two slots on.
	 * Its other redraws (the head's) were in their rows) */
	const int moved = ((head - tw->headBefore) % Rs->slots + Rs->slots) % Rs->slots;
	uint32_t streamed = 0;
	for (int i = 0; moved && i < n; ++i) {
		uint32_t at = carry_q_at(C, e, i), dst = emu_read32(e, at + (uint32_t) C->qDst), d = dst - 0x06000000;
		if (carry_ring(C, dst) && d % (uint32_t) Rs->size == 0 && (emu_read32(e, at + (uint32_t) C->qSize) & 0xFFFF) == (uint32_t) Rs->size
		    && d / (uint32_t) Rs->size < 32)
			streamed |= 1u << (d / (uint32_t) Rs->size);
	}
	for (int i = 0; streamed && i < n; ++i) {
		uint32_t at = carry_q_at(C, e, i), dst = emu_read32(e, at + (uint32_t) C->qDst);
		uint32_t size = emu_read32(e, at + (uint32_t) C->qSize) & 0xFFFF, d = dst - 0x06000000;
		uint32_t slot = d / (uint32_t) Rs->size, o = d % (uint32_t) Rs->size, to = (slot + (uint32_t) moved) % (uint32_t) Rs->slots;
		if (carry_ring(C, dst) && slot < (uint32_t) Rs->slots && o && o + size <= (uint32_t) Rs->size && (streamed >> to) & 1)
			emu_write32(e, at + (uint32_t) C->qDst, 0x06000000 + to * (uint32_t) Rs->size + o);
	}
	for (int i = 0; i < n; ++i) {
		uint32_t at = carry_q_at(C, e, i);
		uint32_t dst = emu_read32(e, at + (uint32_t) C->qDst), src = emu_read32(e, at + (uint32_t) C->qSrc);
		uint32_t size = emu_read32(e, at + (uint32_t) C->qSize) & 0xFFFF, off = src - base;
		int R = (int) (off / (uint32_t) Rs->stride), k = R - r0;
		uint32_t w = off % (uint32_t) Rs->stride;
		bool column = size == tile && carry_ring(C, dst) && (dst - 0x06000000) % (uint32_t) Rs->size == 0 && src >= base && R < Rs->rows
		              && (w == 0 || w == (uint32_t) Rs->size);
		if (column && (k < 0 || k >= Rs->slots)) continue;
		if (column) emu_write32(e, at + (uint32_t) C->qDst, 0x06000000 + (uint32_t) (((head + k) % Rs->slots) * Rs->size));
		if (m != i)
			for (int j = 0; j < st / 4; ++j) emu_write32(e, carry_q_at(C, e, m) + (uint32_t) j * 4, emu_read32(e, at + (uint32_t) j * 4));
		++m;
	}
	carry_q_set_count(C, e, m);
}
/* (carry) whether the profile can tell a frame's logic is done, and whether it is */
static bool carry_knows_done(const typeof(twinProf->tall.live.carry)* C) {
	return C->frameDone || C->waitHi > C->waitLo;
}
static bool carry_done(const typeof(twinProf->tall.live.carry)* C, Emu* e) {
	if (C->frameDone) return emu_read8(e, C->frameDone) != 0;
	if (C->waitHi > C->waitLo) {
		uint32_t pc = emu_pc(e);
		return pc >= C->waitLo && pc < C->waitHi;
	}
	return true;
}
/* (carry layout) the tile rows its picture had: the ring's window by its start slot, less an edge row whose slot has a
 * whole row still queued, its picture drawn before that lands (a copy following a fast scroll up: a black line) */
static void carry_window(Emu* e, int* first, int* last) {
	const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
	const typeof(C->restore)* Rs = &C->restore;
	const int top = carry_top_row(e), head = emu_read16(e, C->layout.slotAt) % Rs->slots;
	uint32_t queued = 0;
	for (int i = 0, n = carry_q_count(C, e); i < n; ++i) {
		const uint32_t at = carry_q_at(C, e, i), dst = emu_read32(e, at + (uint32_t) C->qDst), d = dst - 0x06000000 - C->ringLo;
		if (carry_ring(C, dst) && d % (uint32_t) Rs->size == 0 && (emu_read32(e, at + (uint32_t) C->qSize) & 0xFFFF) == (uint32_t) Rs->size
		    && d / (uint32_t) Rs->size < 32)
			queued |= 1u << (d / (uint32_t) Rs->size);
	}
	*first = top, *last = top + Rs->slots - 1;
	while (*first < *last && (queued >> ((head + *first - top) % Rs->slots)) & 1) ++*first;
	while (*last > *first && (queued >> ((head + *last - top) % Rs->slots)) & 1) --*last;
}
/* (carry) the game's queued copies into [dst, dst + n) laid over buf in order: what it shows there from its next vblank.
 * The copies' first frames run before the game's, its queue still waiting. False if a whole row queued there is another
 * row's: the slot changing hands as the game's view moves (row 60's, past the table's end, over row 39: stripes) */
static bool carry_game_pending(const typeof(twinProf->tall.live.carry)* C, uint32_t dst, uint8_t* buf, uint32_t n, int row) {
	Emu* g = sec.emu;
	const typeof(C->restore)* Rs = &C->restore;
	if (!C->qSrc) return true;
	const uint32_t base = emu_read32(g, Rs->baseAt);
	for (int i = 0, k = carry_q_count(C, g); i < k; ++i) {
		const uint32_t at = carry_q_at(C, g, i), qd = emu_read32(g, at + (uint32_t) C->qDst), qs = emu_read32(g, at + (uint32_t) C->qSrc);
		const uint32_t qn = emu_read32(g, at + (uint32_t) C->qSize) & 0xFFFF, lo = S_MAX(qd, dst), hi = S_MIN(qd + qn, dst + n);
		if (lo >= hi) continue;
		if (qn == (uint32_t) Rs->size && (qs < base || (int) ((qs - base) / (uint32_t) Rs->stride) != row)) return false;
		for (uint32_t a = lo; a < hi; ++a) buf[a - dst] = emu_read8(g, qs + (a - qd));
	}
	return true;
}
/* (qOverlay) a picture loaded over the ring, not a row: bigger than qReload, or from a row's middle on past the table's
 * last row (The Pinball of the Dead's BALL SAVED, 0xA80 bytes from row 39's middle: stripes in the top copy's row) */
static bool carry_overlay(const typeof(twinProf->tall.live.carry)* C, uint32_t dst, uint32_t sz) {
	if (!C->qOverlay || !carry_ring(C, dst)) return false;
	const uint32_t sl = (uint32_t) C->restore.size, d = dst - 0x06000000 - C->ringLo, end = sl * (uint32_t) S_MAX(C->restore.slots, 0);
	return sz > (uint32_t) C->qReload || (sl && d < end && d % sl && d + sz > end);
}
static void carry_take(Twin* tw) {
	const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
	if (C->ringHi <= C->ringLo && !C->vars[0].addr && !C->qCount && !carry_knows_done(C) && C->objHi <= C->objLo) return;
	Emu* e = &tw->e;
	tw->stillFor = tw->cam == tw->camLast ? tw->stillFor + 1 : 0;
	/* (qOverlay: its own copy of the picture undone, before a burst of it could have it taken again from the game's) */
	for (int i = 0, n = C->qOverlay && tw->carried ? carry_q_count(C, e) : 0; i < n; ++i) {
		const uint32_t at = carry_q_at(C, e, i), dst = emu_read32(e, at + (uint32_t) C->qDst), d = dst - 0x06000000 - C->ringLo;
		const uint32_t sz = emu_read32(e, at + (uint32_t) C->qSize) & 0xFFFF;
		if (carry_overlay(C, dst, sz) && d < C->ringHi - C->ringLo)
			emu_vram_write(e, C->ringLo + d, tw->ring + d, S_MIN(sz, C->ringHi - C->ringLo - d));
	}
	/* (not just come to a stop: its streamer finishes its last rows a frame or two after) */
	/* (not for the game's own redraws passed on to it: taken again and walking back, it drew The Pinball of the Dead's
	 * head in the pose it was coming to, rows the game hadn't drawn it in yet: a step in its hair at the seam) */
	if (C->refreshAfter && tw->carried && !tw->refresh && tw->stillFor >= 8 && C->ringHi > C->ringLo) {
		const uint8_t* v = (const uint8_t*) emu_vram(e) + C->ringLo;
		for (uint32_t at = 0; at < C->ringHi - C->ringLo; at += 0x800) {
			if (at / 0x800 < 32 && (tw->remapped >> (at / 0x800)) & 1) continue;
			int d = 0;
			for (uint32_t j = at; j < at + 0x800 && j < C->ringHi - C->ringLo; ++j) d += v[j] != tw->ring[j];
			if (d > 256) tw->burstSeq = twinSeq;
		}
	}
	tw->camLast = tw->cam;
	tw->nq = 0;
	int n = C->qCount ? carry_q_count(C, e) : 0, st = carry_q_stride(C), m = 0;
	/* (layout: its own redraws inside a row the game's ring holds too take the game's bytes, the game's being passed on.
	 * Walking back, it drew The Pinball of the Dead's boss two rows off, a block of claws the game never drew) */
	const typeof(C->restore)* Rs = &C->restore;
	const bool lay = C->qCount && C->layout.slotAt && Rs->baseAt && Rs->slots > 0 && Rs->size > 0;
	const int gTop = lay ? carry_top_row(sec.emu) : 0, headC = lay ? emu_read16(e, C->layout.slotAt) % Rs->slots : 0;
	const int topC = lay ? carry_top_row(e) : 0;
	/* (not into a row it streams this frame: that row's bytes land at the vblank, after the game's put in now, and wiped
	 * them; its own redraw comes after the row, as the game's own does: the boss's scalp bare below the seam) */
	uint32_t streamed = 0;
	for (int i = 0; lay && i < n; ++i) {
		const uint32_t at = carry_q_at(C, e, i), dst = emu_read32(e, at + (uint32_t) C->qDst), d = dst - 0x06000000 - C->ringLo;
		if (carry_ring(C, dst) && d % (uint32_t) Rs->size == 0 && (emu_read32(e, at + (uint32_t) C->qSize) & 0xFFFF) == (uint32_t) Rs->size
		    && d / (uint32_t) Rs->size < 32)
			streamed |= 1u << (d / (uint32_t) Rs->size);
	}
	/* (one for each copy, as carry_put's: the two run at once, on two threads. Shared, one's queue could get the other's
	 * entries, a block of the table drawn with the wrong tiles now and then) */
	static uint32_t keeps[TWINS][128][4];
	static uint8_t nexts[TWINS][0x800];
	uint32_t (*kept)[4] = keeps[tw - twins];
	uint8_t* next = nexts[tw - twins];
	for (int i = 0; i < n && m < 128; ++i) {
		uint32_t at = carry_q_at(C, e, i);
		const bool own = carry_q_own(C, e, at);
		if (own && carry_overlay(C, emu_read32(e, at + (uint32_t) C->qDst), emu_read32(e, at + (uint32_t) C->qSize) & 0xFFFF))
			continue;
		if (own && lay) {
			const uint32_t d = emu_read32(e, at + (uint32_t) C->qDst) - 0x06000000 - C->ringLo, sz = emu_read32(e, at + (uint32_t) C->qSize) & 0xFFFF;
			const uint32_t slot = d / (uint32_t) Rs->size, off = d % (uint32_t) Rs->size;
			const int row = topC + (int) ((slot + (uint32_t) Rs->slots - (uint32_t) headC) % (uint32_t) Rs->slots);
			if (slot < (uint32_t) Rs->slots && off && off + sz <= (uint32_t) Rs->size && row >= gTop && row < gTop + Rs->slots
			    && !((streamed >> slot) & 1)) {
				const uint32_t g = C->ringLo + (uint32_t) (((emu_read16(sec.emu, C->layout.slotAt) % Rs->slots + row - gTop) % Rs->slots) * Rs->size) + off;
				memcpy(next, (const uint8_t*) emu_vram(sec.emu) + g, sz);
				if (carry_game_pending(C, 0x06000000 + g, next, sz, row)) {
					emu_vram_write(e, C->ringLo + d, next, sz);
					continue;
				}
			}
		}
		for (int j = 0; j < st / 4; ++j) kept[m][j] = emu_read32(e, at + (uint32_t) j * 4);
		++m;
		if (!own || tw->nq >= 64) continue;
		memcpy(tw->q[tw->nq++], kept[m - 1], sizeof kept[m - 1]);
	}
	if (m < n) {
		for (int i = 0; i < m; ++i)
			for (int j = 0; j < st / 4; ++j) emu_write32(e, carry_q_at(C, e, i) + (uint32_t) j * 4, kept[i][j]);
		carry_q_set_count(C, e, m);
	}
	/* (restore: back at its row after being taken again, the game's edge rows then, which it streamed without the boss's
	 * strips: a tile the copy took bare from it gets back what the copy had. The Pinball of the Dead's boss, a band out) */
	if (lay && tw->preHave && tw->refresh == 1) {
		size_t romSize;
		const uint8_t* rom = emu_memory(e, 8, &romSize);
		const uint32_t base = emu_read32(e, Rs->baseAt) - 0x08000000, sz = (uint32_t) Rs->size;
		const int edge[4] = { tw->preGTop, tw->preGTop + 1, tw->preGTop + Rs->slots - 2, tw->preGTop + Rs->slots - 1 };
		for (int k = 0; rom && k < 4; ++k) {
			const int R = edge[k];
			if (R < 0 || R >= Rs->rows || R < topC || R >= topC + Rs->slots || R < tw->preTop || R >= tw->preTop + Rs->slots) continue;
			const uint32_t src = base + (uint32_t) (R * Rs->stride);
			if (src + (uint32_t) Rs->stride > romSize) continue;
			const uint32_t now = C->ringLo + (uint32_t) ((headC + R - topC) % Rs->slots) * sz;
			const uint8_t* was = tw->pre + (uint32_t) ((tw->preHead + R - tw->preTop) % Rs->slots) * sz;
			const uint8_t* cur = (const uint8_t*) emu_vram(e) + now;
			for (uint32_t j = 0x40; j + 0x40 <= sz; j += 0x40)
				if (!memcmp(cur + j, rom + src + j, 0x40) && memcmp(was + j, rom + src + j, 0x40)) emu_vram_write(e, now + j, was + j, 0x40);
		}
	}
	if (!tw->refresh || tw->refresh == 1) tw->preHave = false;
	if (lay) tw->lastTop = topC, tw->lastHead = headC;
	if (C->ringHi > C->ringLo) memcpy(tw->ring, (const uint8_t*) emu_vram(e) + C->ringLo, C->ringHi - C->ringLo);
	if (C->objHi > C->objLo && tw->obj) memcpy(tw->obj, (const uint8_t*) emu_vram(e) + C->objLo, C->objHi - C->objLo);
	for (int k = 0; k < 4 && C->vars[k].addr; ++k)
		for (int j = 0; j < C->vars[k].n; ++j) tw->vars[k][j] = emu_read8(e, C->vars[k].addr + j);
	tw->carried = true;
}
/* (a bitmap mode) a sum of the shown page; 0 for a tiled mode */
static uint32_t page_sum(Emu* e) {
	uint16_t d = emu_io16(e, 0x00);
	int mode = d & 7;
	if (mode < 3 || mode > 5) return 0;
	const uint8_t* v = (const uint8_t*) emu_vram(e) + (mode != 3 && (d & 0x10) ? 0xA000 : 0);
	size_t n = mode == 3 ? GBA_W * GBA_H * 2 : mode == 4 ? GBA_W * GBA_H : 160 * 128 * 2;
	uint32_t h = 2166136261u;
	for (size_t i = 0; i < n; i += 4) {
		uint32_t w;
		memcpy(&w, v + i, 4);
		h = (h ^ w) * 16777619u;
	}
	return h | 1;
}
/* (carry restore) the table rows a copy shows, as the ROM has them */
static void carry_restore(Twin* tw) {
	const typeof(twinProf->tall.live.carry.restore)* Rs = &twinProf->tall.live.carry.restore;
	uint32_t base = emu_read32(&tw->e, Rs->baseAt);
	size_t romSize;
	const uint8_t* rom = emu_memory(&tw->e, 8, &romSize);
	/* (from the copy's own start slot when the layout says where it is: a copy's walk to its row can leave it
	 * off (row + slotOff) mod slots, its map going by it, and rows went into the wrong slots) */
	const typeof(twinProf->tall.live.carry.layout)* Ly = &twinProf->tall.live.carry.layout;
	int r0 = Ly->slotAt ? tall_view(twinProf, &tw->e) >> 3 : tw->cam >> 3;
	int slot0 = Ly->slotAt ? emu_read16(&tw->e, Ly->slotAt) % Rs->slots : (r0 + Rs->slotOff) % Rs->slots;
	for (int R = S_MAX(r0, 0); rom && base >= 0x08000000 && R < r0 + Rs->slots && R < Rs->rows; ++R) {
		uint32_t src = base - 0x08000000 + (uint32_t) (R * Rs->stride);
		uint32_t dst = (uint32_t) (((slot0 + R - r0) % Rs->slots) * Rs->size);
		if (src + (uint32_t) Rs->stride <= romSize) {
			emu_vram_write(&tw->e, dst, rom + src, (size_t) Rs->size);
			/* (a row's bytes past size are its first tile: the column the table's right edge shows) */
			if (Rs->stride > Rs->size) emu_vram_write(&tw->e, dst, rom + src + Rs->size, (size_t) (Rs->stride - Rs->size));
		}
	}
	/* (and its layout table and the table layer's map from that slot: the copy's map can be a patchwork
	 * of rows from different moments, the right rows shown in the wrong order: a torn table) */
	if (Ly->slotAt && Ly->addr) {
		carry_layout(&tw->e);
		uint32_t map = 0x06000000u + ((emu_io16(&tw->e, 0x08 + 2 * Ly->bg) >> 8) & 0x1F) * 0x800u;
		for (int r = 0; r < Ly->rows; ++r)
			for (int c = 0; c < Ly->cols; ++c)
				emu_write16(&tw->e, map + (uint32_t) (r * 32 + c) * 2, emu_read16(&tw->e, Ly->addr + (uint32_t) (r * Ly->cols + c) * 2));
	}
	tw->burstSeq = twinSeq; /* (and streamed fresh once it's over: the lamps the game draws on its rows) */
}
/* (carry) the copy's first frame: taken from the game, its own tiles kept,
 * its camera walked toward its row (up to 16 rows a frame: the game
 * streams two tile rows a frame at most) */
static void twin_first_carry(Twin* tw) {
	const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
	/* (the layers before the state: a change takes effect as the display
	 * registers are written, which loading a state does) */
	emu_layers(&tw->e, 0x1F & ~twinProf->tall.hudBg);
	if (!emu_state_load(&tw->e, twinStates[twinCur])) return;
	/* (a bitmap game copies its page to VRAM at the vblank: a copy whose frames both ran long still
	 * shows the game's page, the game's rows: Hardcore Pinball's top or bottom screen for a frame) */
	tw->pageSum = page_sum(&tw->e), tw->pageAt = tall_cam(twinProf, &tw->e);
	if (tw->seq + 1 != twinSeq) tw->carried = false; /* (not run last frame, or a load since: its tiles are stale) */
	/* (still: one going with the view streams its rows anyway, and its last picture would lag it) */
	/* (and not while the table pans sideways: its last picture, kept on the walk back, stayed put as the game's slid on,
	 * the screens sliding past each other: The Pinball of the Dead's after a launch) */
	if (C->refreshAfter && tw->burstSeq && twinSeq - tw->burstSeq >= (uint64_t) C->refreshAfter && tw->carried && tw->havePic && tw->stillFor >= 8
	    && (twinPanStill >= 8 || twinProf->tall.live.viewBg < 0) && twinShakeStill >= 8) {
		tw->carried = false, tw->refresh = 3, tw->burstSeq = 0, tw->refreshRow = tw->row;
		if (tw->pre && C->layout.slotAt && C->restore.slots > 0) {
			memcpy(tw->pre, tw->ring, C->ringHi - C->ringLo);
			tw->preTop = tw->lastTop, tw->preHead = tw->lastHead, tw->preGTop = carry_top_row(sec.emu), tw->preHave = true;
		}
		if (tallTrace) fprintf(stderr, "copy %d: its rows taken again from the game, to stream them fresh\n", (int) (tw - twins));
	}
	if (tw->carried && carry_reload(&tw->e)) {
		/* the game is loading its table's tiles afresh (a table or a ball
		 * starting): what the copy kept is from before; it starts again
		 * from the game's */
		tw->carried = false;
		if (tallTrace) fprintf(stderr, "copy %d: the table's tiles reloaded, starting again\n", (int) (tw - twins));
	}
	tw->seq = twinSeq;
	if (C->ready.addr && !memprobes_match(&C->ready, 1, &tw->e)) tw->carried = false;
	if (tw->carried) carry_put(tw);
	else tw->nheld = 0;
	/* (its own shadow sprite table: a frame whose logic runs long leaves
	 * part of it as it was, which would be the game's, placed for the
	 * game's view, and copied to the sprite table at the vblank all the
	 * same) */
	if (tw->carried) for (int i = 0; i < 1024; i += 4) emu_write32(&tw->e, twinProf->tall.live.oam + i, (uint32_t) tw->shadow[i] | tw->shadow[i + 1] << 8 | tw->shadow[i + 2] << 16 | (uint32_t) tw->shadow[i + 3] << 24);
	/* (from where its view is, not where its camera was put: the game
	 * moves the view only when its camera code runs, which it doesn't in
	 * a table's intro, and streams at most two tile rows a frame: a view
	 * jumping further leaves its tiles behind for good) */
	int at = tall_cam(twinProf, &tw->e) + C->camOff;
	int want = tw->row + C->camOff;
	tw->cam = C->ringHi > C->ringLo && C->ringLo < 0x10000 ? (want > at ? S_MIN(at + 16, want) : S_MAX(at - 16, want)) : want;

	uint32_t camAddr = C->camPtr ? emu_read32(&tw->e, C->camPtr) + C->cam : C->cam;
	if (C->camPtr && (camAddr < 0x02000000 || camAddr >= 0x03008000)) return;
	if (C->cam32 || C->camShift) emu_write32(&tw->e, camAddr, (uint32_t) ((int32_t) tw->cam << C->camShift));
	else emu_write16(&tw->e, camAddr, (uint16_t) tw->cam);
	bool fresh = !tw->carried;
	/* (not drawn: only its second frame's picture is shown) */
	/* (the game's state taken mid-frame: a frame whose logic ran long,
	 * still placing its sprites, for the game's view worked out before:
	 * what the copy places for the rest of it is the game's sprites, so
	 * its whole table looked fixed to the screen and was left out, the top
	 * screen's table bare for a frame before SHOOT BONUS. Its own last
	 * complete table again, for the vblank to copy) */
	bool mid = carry_knows_done(C) && !carry_done(C, &tw->e);
	if (twinNeedBase && C->restore.baseAt) carry_restore(tw);
	tw->headBefore = C->layout.slotAt && C->restore.slots > 0 ? emu_read16(&tw->e, C->layout.slotAt) % C->restore.slots : 0;
	emu_frame_blind(&tw->e, twinKeys[twinCur] & 0x3FF);
	carry_fix_columns(tw);
	/* (ringless: put at its row at once, so a first frame ending short of it ran long, its scroll,
	 * tiles and sprites still the game's at the vblank; its next frame draws torn: Ottifanten's spinner) */
	bool ringless = C->ringHi <= C->ringLo;
	tw->lateFor = ringless && tall_cam(twinProf, &tw->e) != tw->row ? tw->lateFor + 1 : 0;
	if (mid && tw->carried) for (int i = 0; i < 1024; i += 4) emu_write32(&tw->e, twinProf->tall.live.oam + i, (uint32_t) tw->shadow[i] | tw->shadow[i + 1] << 8 | tw->shadow[i + 2] << 16 | (uint32_t) tw->shadow[i + 3] << 24);
	/* (and the logic its shown frame ends: its own only if it began in the
	 * copy. One taken mid-frame and still running (the game's ran long for
	 * several frames as it reloaded the table's tiles after SHOOT BONUS)
	 * ends placing the game's sprites, and kept as its last table, showed
	 * them the frame after) */
	tw->ownLogic = !mid || (carry_knows_done(C) && carry_done(C, &tw->e));
	carry_take(tw);
	/* (starting again: its own sprites are the ones it just drew, not
	 * what it kept from when it last ran, on another table or before a
	 * state was loaded) */
	if (fresh) emu_oam_read(&tw->e, tw->oam);
	tw->up = true;
}

/* Before the game's frame: the frame before again, from the game's state
 * then, held at its row (which gives it this frame's sprites and scroll) */
static void twin_first(void* arg) {
	Twin* tw = arg;
	if (tall_carry(twinProf)) {
		tw->up = false;
		twin_first_carry(tw);
		return;
	}
	const typeof(twinProf->tall.live)* L = &twinProf->tall.live;
	tw->up = false;
	if (tall_fixed(twinProf)) {
		/* (fixed: the camera's vertical word set for its row, its store a
		 * no-op; nothing streams, so it's there at once) */
		if (!emu_state_load(&tw->e, twinStates[twinCur])) return;
		if (L->fixed.camHalf) emu_write16(&tw->e, L->fixed.cam, (uint16_t) (tw->row + L->fixed.camAdd));
		else emu_write32(&tw->e, L->fixed.cam, (uint32_t) (L->fixed.camK - tw->row) << 8);
		emu_frame_blind(&tw->e, twinKeys[twinCur] & 0x3FF);
		tw->up = true;
		return;
	}
	/* (its pans' step is guessed from last frame's; when the game's view
	 * starts or stops moving (the ball let go from a trap) the guess is a
	 * frame out, the copy's picture a few rows off its place and the rows
	 * between the screens wrong: then the frame is run again with the step
	 * it really took) */
	for (int again = 0; again < 2; ++again) {
		double tq = trace_ms();
		if (!emu_state_load(&tw->e, twinStates[twinCur])) return;
		TRACE_ADD("pinball.state_load", trace_ms() - tq);
		uint32_t T = twin_hold(tw, tw->row, tw->panStep);
		if (!T) return;
		twin_jump(&tw->e, T, tw->row + (int8_t) emu_read8(&tw->e, T + L->shake));
		/* not drawn: its picture is never shown (twin_second's is), and
		 * drawing is about half of a frame's work, on the frame's critical
		 * path (twins[1]'s runs before the game's frame, on its thread) */
		tq = trace_ms();
		emu_frame_blind(&tw->e, twinKeys[twinCur] & 0x3FF);
		TRACE_ADD("pinball.copy_blind_frame", trace_ms() - tq);
		/* (how far its pans moved it: put right) */
		int at = (int16_t) emu_read16(&tw->e, L->view) - (int8_t) emu_read8(&tw->e, T + L->shake);
		int miss = at - tw->row;
		tw->panStep += miss;
		if (tw->panStep > 8 || tw->panStep < -8) tw->panStep = 0;
		if (!miss) break;
		TRACE_ADD("pinball.copy_rerun", miss);
		if (tallTrace || sec.debug) fprintf(stderr, "copy %d: %d row(s) off, run again\n", (int) (tw - twins), miss);
	}
	tw->up = true;
}
/* With the game's frame: this frame, whose picture it shows */
static uint32_t twinFrameKeys;
static void twin_second(void* arg) {
	Twin* tw = arg;
	const typeof(twinProf->tall.live)* L = &twinProf->tall.live;
	/* (carry: its own sprites as it last drew them, not the game's. The
	 * game copies its sprites to the sprite table at a vblank only once
	 * its frame's logic is done; after a frame whose logic ran long it
	 * shows its last frame's sprites again, and so would a copy, but the
	 * last ones a copy has (from the game's state) are the game's, placed
	 * for the game's view) */
	if (tall_carry(twinProf) && tw->carried) emu_oam_write(&tw->e, tw->oam);
	/* (carry: and the game's sideways scroll. A copy runs the game's camera
	 * code, whose sideways pan follows the ball as it sees it from its own
	 * row: held below the game's view at a table's start (NiGHTS', which is
	 * wider than the screen), it panned on its own and its picture jumped
	 * back when the registers were written again. Both screens are one
	 * view: the game's, sideways) */
	if (tall_carry(twinProf)) {
		const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
		for (int k = 0; k < 4 && C->hofs[k]; ++k) emu_write16(&tw->e, C->hofs[k], twinHofs[k]);
		if (C->camPtr) {
			uint32_t p = emu_read32(&tw->e, C->camPtr);
			if (p >= 0x02000000 && p < 0x03007FF8) emu_write32(&tw->e, p + 4, twinCamX);
		}
		for (int b = 0; b < 2; ++b) emu_io_write16(&tw->e, 0x10 + 4 * b, twinHofsReg[b]);
		/* (and on a frame the vblank won't write its scroll (its logic not
		 * done: the game's ran long, as it reloads the table's tiles once
		 * SHOOT BONUS has gone), its own rows as it last showed them, not
		 * the game's from the state it was taken from: those dropped the
		 * live view for a few frames) */
		/* (a copy told by the main loop's wait, walking to its row: its last scroll is a step behind, its
		 * bottom screen jumping a few rows; only a still one's) */
		if (tw->carried && carry_knows_done(C) && !carry_done(C, &tw->e) && (C->frameDone || tw->stillFor > 0))
			for (int b = 0; b < 2; ++b) emu_io_write16(&tw->e, 0x12 + 4 * b, tw->vofsLast[b]);
	}
	/* (live.fixed: the top copy's first rows, the fence's, show only the
	 * court's own layers: a sprite or BG2's effects there are things far
	 * below its view (sprite rows wrap at 256, BG2 every 256 rows), the bottom
	 * copy's: the ball and its glow behind the near baseline showed at the top
	 * of the top screen too, found on the device. The game's window 0 covers
	 * its whole screen with every layer; the copy's is cut to below those
	 * rows, and outside it only BG0, BG1, BG3 and the effects) */
	const typeof(L->fixed)* F = &L->fixed;
	if (F->wrapRows && F->win0v && tw == &twins[0] && (emu_io16(&tw->e, 0x00) & 0x2000) && emu_read16(&tw->e, F->win0v) == GBA_H) {
		emu_write16(&tw->e, F->win0v, (uint16_t) (F->wrapRows << 8 | GBA_H)); /* (the game writes WIN0V from it at the vblank) */
		emu_io_write16(&tw->e, 0x44, (uint16_t) (F->wrapRows << 8 | GBA_H));
		emu_io_write16(&tw->e, 0x4A, (uint16_t) ((emu_io16(&tw->e, 0x4A) & 0xFF00) | 0x2B));
	}
	if (tall_carry(twinProf) && twinNeedBase && twinProf->tall.live.carry.restore.baseAt) carry_restore(tw);
	if (tall_carry(twinProf) && tw->carried) carry_layout(&tw->e); /* (its first frame may have streamed it on a row) */
	emu_frame(&tw->e, twinFrameKeys & 0x3FF);
	/* (its last picture again for a frame or two after one that ran long) */
	bool stale = tall_carry(twinProf) && tw->pageSum && tw->pageAt != tw->row && page_sum(&tw->e) == tw->pageSum;
	/* (back at its row: its picture is the one it drew there two frames on, the frame before
	 * having drawn its last step's rows with its scroll read as this one's) */
	if (tw->refresh) tw->refresh = tall_cam(twinProf, &tw->e) == tw->row ? tw->refresh - 1 : 3;
	if (tw->refresh && tw->row != tw->refreshRow) tw->refresh = 0; /* (the view moved on: as any copy walking to its row) */
	bool keepPic = tall_carry(twinProf) && (stale || (tw->havePic && ((tw->lateFor > 0 && tw->lateFor <= 2) || tw->refresh > 0)));
	if (keepPic && tallTrace) fprintf(stderr, "copy %d: its frame ran long, last picture kept%s\n", (int) (tw - twins), stale ? " (the game's page)" : "");
	if (!keepPic && tall_carry(twinProf))
		memcpy(tw->prev, tw->pic, sizeof(tw->pic)), tw->prevRow = tw->picRow, tw->prevHave = tw->havePic && tw->picSeq + 1 == twinSeq;
	if (!keepPic) emu_fb_copy(&tw->e, tw->pic), tw->picSeq = twinSeq;
	if (tall_carry(twinProf)) {
		emu_oam_read(&tw->e, tw->oam);
		/* (its last complete table: not one its frame's logic is still
		 * placing, nor one the game's logic began) */
		const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
		if (!carry_knows_done(C) || (tw->ownLogic && carry_done(C, &tw->e)))
			for (int i = 0; i < 1024; ++i) tw->shadow[i] = emu_read8(&tw->e, twinProf->tall.live.oam + i);
	}
	if (tall_carry(twinProf)) for (int b = 0; b < 2; ++b) tw->vofsLast[b] = emu_io16(&tw->e, 0x12 + 4 * b);
	if (keepPic) return;
	tw->picRow = L->viewBg < 0 ? tall_view(twinProf, &tw->e) : (emu_io16(&tw->e, 0x10 + 4 * L->viewBg + 2) & 0x1FF);
	/* (a negative row wraps to 512 less; above a table's top by its shake too: Pinball Challenge Deluxe's
	 * camera at its top, -16, nudged 3 more as the ball enters a structure) */
	if (tw->picRow >= tall_rows_of(twinProf, &tw->e) || (tall_top_of(twinProf) < 0 && tw->picRow >= 512 + tall_top_of(twinProf) - 24)) tw->picRow -= 512;
	/* (carry: a copy still walking to its row isn't shown. Ringless, it's put
	 * at its row at once, so it's there unless its camera can't be held: Ottifanten
	 * Pinball's fading out at a ball's end, its copies on the game's own view) */
	int off = abs(tw->picRow - tall_shake(twinProf, &tw->e) - tw->row);
	/* (aimBelowBar: a row or two off is fine, its rows are placed by its own row; a copy following
	 * the camera lands a row past its row every frame, so it might never be exactly there) */
	int near = tall_carry(twinProf) && L->carry.aimBelowBar ? 2 : 0;
	tw->havePic = !tall_carry(twinProf) || off <= near || ((tw->havePic || L->carry.ringHi <= L->carry.ringLo) && off <= 16);
}

/* After this frame of the game: whether the copies run next frame, and
 * where they're held for its picture: twins[0] at rows - 320, twins[1] 160
 * rows below the game's view (its pans included; less the shake k, which
 * the copies add alike), or below rows - 320 once the game's is further
 * down. The game itself is never changed. */
static void twin_step(void) {
	const typeof(twinProf->tall.live)* L = &twinProf->tall.live;
	if (tall_fixed(twinProf)) {
		/* (fixed: one screen apart from its top, whatever the game's view;
		 * while play is on (idle) and the game's screen isn't dimmed) */
		uint16_t bld = emu_io16(sec.emu, 0x50);
		bool dim = (bld & 0xC0) == 0xC0 && (emu_io16(sec.emu, 0x54) & 0x1F);
		twins[0].row = L->fixed.top, twins[1].row = L->fixed.top + GBA_H;
		twins[0].need = twins[1].need = true;
		/* (held 40 frames: between the camera's sweep over the stands and the
		 * "Vs." card it's in play's mode for about 20) */
		twinArmed = !dim && memprobes_match(L->idle, 2, sec.emu) ? twinArmed + 1 : 0;
		/* (and not on a frame the game shows no layers at all: Pac-Man Collection's pause menu
		 * opening, black for 14 frames with its play's registers still set; without resetting
		 * the count, so the view comes back at once after) */
		uint16_t dc = emu_io16(sec.emu, 0x00);
		twinRun = twinArmed >= 40 && !(dc & 0x80) && (dc & 0x1F00);
		return;
	}
	if (tall_carry(twinProf)) {
		/* (the same, for a game whose camera is a row and whose table's
		 * height is known from the game) */
		int k = tall_shake(twinProf, sec.emu);
		twinShakeNow = twinShakeNext, twinShakeNext = k;
		int top = tall_top_of(twinProf), vmax = tall_rows_of(twinProf, sec.emu) - 2 * GBA_H;
		int u = tall_cam(twinProf, sec.emu);
		memmove(&twinViewHist[1], &twinViewHist[0], sizeof(int) * 3), twinViewHist[0] = tall_view(twinProf, sec.emu);
		if (twinViewHave < 4) ++twinViewHave;
		/* (aimAhead: the bottom copy is aimed where the view is going, by its last
		 * move. Run beside the game's frame, it can't know the move, and aimed at
		 * the view on screen it was a frame behind: rows missing at the seam or the
		 * bottom whenever the table scrolled) */
		static int uLast;
		int d = u - uLast, ub = L->carry.aimAhead && !L->carry.viewLag && abs(d) <= 24 ? u + d : u;
		/* (viewLag: what the next frame's picture will show, the camera viewLag - 1 frames ago) */
		if (L->carry.viewLag && twinViewHave > L->carry.viewLag) ub = twinViewHist[L->carry.viewLag - 1] - k;
		uLast = u;
		/* (and for two frames after: the game's first frame after the sweep
		 * still shows the sprites where the sweep moved them) */
		if (L->carry.sweep.addr && memprobes_match(&L->carry.sweep, 1, sec.emu)) sweepHold = 3;
		twinSweep = sweepHold > 0;
		if (sweepHold > 0) --sweepHold;
		twins[0].row = vmax, twins[1].row = S_MAX(S_MIN(ub, vmax), top) + GBA_H;
		/* (aimBelowBar: the seam's first rows from a copy aimed lift rows higher: the top one while the game
		 * is the top screen, else the bottom one once the game's own picture no longer reaches the seam) */
		/* (gameFrom + 7: under the bar the game streams only whole tile rows below it, so the one
		 * straddling its edge can be stale too: up to 7 lines more, by where the camera stands) */
		int lift = L->carry.aimBelowBar ? L->carry.gameFrom + 7 : 0;
		if (lift && u <= vmax) twins[0].row = twins[1].row - lift;
		else if (lift && u + L->carry.gameFrom - (vmax + GBA_H) > vmax + GBA_H - u) twins[1].row -= lift; /* (fewer rows left to the memory: the seam's or the bottom edge's) */
		/* (both always: a copy walking to its row from the game's isn't
		 * shown for a few frames, so the top screen's copy is kept at its
		 * row while the game itself is there too) */
		twins[0].need = twins[1].need = true;
		twinRun = true;
		return;
	}
	uint32_t S = emu_read32(sec.emu, L->state);
	twinRun = false;
	/* (states saved by v1.3.2's earlier test builds have the camera limit
	 * those lowered to 186 for the table: put back) */
	if (emu_read16(sec.emu, L->bound) == 186) emu_write16(sec.emu, L->bound, L->boundFrom);
	if (S < 0x02000000 || S >= 0x02040000 || emu_read16(sec.emu, L->bound) != L->boundFrom) {
		twinArmed = 0; /* not on a table we know */
		return;
	}
	twinArmed = memprobes_match(L->idle, 2, sec.emu) ? twinArmed + 1 : 0;
	int32_t ax, ay;
	/* (no ball: the same. A couple of frames after the sweep: the copies are
	 * taken from the game every frame, so there's nothing to wait for) */
	if (twinArmed < 2 || !twin_ball(sec.emu, S, &ax, &ay)) return;
	int k = (int8_t) emu_read8(sec.emu, S + L->shake);
	twinShakeNow = twinShakeNext, twinShakeNext = k;
	int u = (int16_t) emu_read16(sec.emu, L->view) - k, vmax = twinProf->tall.rows - 2 * GBA_H;
	int want[TWINS] = { vmax, S_MAX(S_MIN(u, vmax), 0) + GBA_H };
	/* (PP-11: the game's whole screen is on the bottom one; the top screen
	 * shows the rows just above it, from twins[0] held there, when the
	 * table has them) */
	bool above = tallMsg && u - GBA_H >= 0;
	if (above) want[0] = u - GBA_H;
	for (int i = 0; i < TWINS; ++i) {
		if (twins[i].row != want[i] && !twins[i].up) twins[i].panStep = 0;
		twins[i].row = want[i];
	}
	/* (in the table's upper part the game itself is on the top screen:
	 * twins[0] isn't needed, and since the copies are taken from the game
	 * every frame, it's back at once when it is) */
	twins[0].need = u > vmax || above, twins[1].need = true;
	twinRun = true;
}

void twin_close(void) {
	worker_stop_all();
	for (int i = 0; i < TWINS; ++i) {
		if (twinOpen) emu_close(&twins[i].e);
		twins[i].up = twins[i].havePic = false;
		twins[i].carried = false;
		free(twins[i].ring), twins[i].ring = NULL;
		free(twins[i].obj), twins[i].obj = NULL;
		free(twins[i].pre), twins[i].pre = NULL, twins[i].preHave = false;
	}
	twinOpen = twinRun = false;
	for (int i = 0; i < 2; ++i) free(twinStates[i]), twinStates[i] = NULL;
	twinHave = 0;
}

void twin_open(const char* rom, const MapProfile* p) {
	double tTwin = trace_ms();
	twin_close();
	/* (what the last table game left: its banners, shake, sprites fixed to the screen, the copies' readiness
	 * and the live view's log, which a bug report in this game would carry) */
	twinArmed = 0, twinShakeNow = twinShakeNext = 0, twinSweep = twinSweepRan = false, sweepHold = 0, twinCur = 0;
	twinViewHave = 0;
	nTallFixed = nTallBandFixed = 0, tallBandY0 = tallBandY1 = -1;
	tallLogN = 0;
	if (!p || (!p->tall.live.state && !tall_carry(p) && !tall_fixed(p))) return;
	if (tall_carry(p) && p->tall.live.carry.ringHi > p->tall.live.carry.ringLo) {
		for (int i = 0; i < TWINS; ++i) {
			twins[i].ring = malloc(p->tall.live.carry.ringHi - p->tall.live.carry.ringLo);
			if (!twins[i].ring) return;
			if (p->tall.live.carry.restore.baseAt) twins[i].pre = malloc(p->tall.live.carry.ringHi - p->tall.live.carry.ringLo);
		}
	}
	if (tall_carry(p) && p->tall.live.carry.objHi > p->tall.live.carry.objLo)
		for (int i = 0; i < TWINS; ++i)
			if (!(twins[i].obj = malloc(p->tall.live.carry.objHi - p->tall.live.carry.objLo))) return;
	size_t sz = emu_state_size(sec.emu);
	twinStates[0] = malloc(sz), twinStates[1] = malloc(sz);
	int opened = 0;
	while (twinStates[0] && twinStates[1] && opened < TWINS && emu_open(&twins[opened].e, rom, NULL, false)) ++opened;
	if (opened < TWINS) {
		for (int i = 0; i < opened; ++i) emu_close(&twins[i].e);
		for (int i = 0; i < 2; ++i) free(twinStates[i]), twinStates[i] = NULL;
		return;
	}
	/* The camera's stores (a dump of its own: its Rev's set, by CRC32) are Thumb
	 * STR / STRH with an immediate offset (top bits 6 / 8). A ROM whose code is
	 * elsewhere (an untried dump of the release) has something else there: no
	 * copies (the logo on the other screen), not a copy with its code broken. */
	const uint32_t* nops = p->tall.live.rev.crc && p->tall.live.rev.crc == sec.emu->romCrc ? p->tall.live.rev.nop : p->tall.live.nop;
	for (int i = 0; i < 4 && nops[i]; ++i) {
		unsigned op = emu_read16(&twins[0].e, nops[i]) >> 12;
		if (op == 6 || op == 8) continue;
		fprintf(stderr, "live view: not this ROM's camera store at %08x (%04x), copies off\n", nops[i], emu_read16(&twins[0].e, nops[i]));
		for (int j = 0; j < opened; ++j) emu_close(&twins[j].e);
		for (int j = 0; j < 2; ++j) free(twinStates[j]), twinStates[j] = NULL;
		return;
	}
	for (int k = 0; k < TWINS; ++k) {
		for (int i = 0; i < 4 && nops[i]; ++i) emu_write16(&twins[k].e, nops[i], 0x46C0); /* mov r8, r8 */
		for (int i = 0; i < 16 && p->tall.live.carry.patch[i].addr; ++i) emu_write16(&twins[k].e, p->tall.live.carry.patch[i].addr, p->tall.live.carry.patch[i].v);
		emu_layers(&twins[k].e, 0x1F & ~p->tall.hudBg); /* (its score bar's layers: fixed to the screen, the game's are shown) */
	}
	twinProf = p;
	twinOpen = true;
	tallTrace = getenv("GBADS_TALL_TRACE") != NULL;
	fprintf(stderr, "live view: two more copies of the game for the table's other rows\n");
	trace("live view: copies opened in %.0f ms (a state is %zu KB; two copies run two frames each beside the game's)", trace_ms() - tTwin, sz / 1024);
}

/* ---- the tall view's composer (was game.c's update_tall) ---- */
/* the state second.c and game.c read: whether the table is up and the live
 * view on, the profile, and the two screens' pictures */
bool tallOn;        /* the table's up: the screens show it */
const MapProfile* tallProf; /* logo-only game with a table over both screens (profile.tall) */
uint32_t tallTop[GBA_W * GBA_H], tallBot[GBA_W * GBA_H];
static uint32_t tallBaseTop[GBA_W * GBA_H], tallBaseBot[GBA_W * GBA_H]; /* (pauseKeep) the last live frame's */
static unsigned tallHudMask; /* the HUD split's layers now (hudAltBg) */
static uint32_t hudBotPx[GBA_W * GBA_H]; /* (pauseKeep) what the last live frame put on the bottom screen from the HUD layers (0: nothing) */
static bool tallBaseHave;
static int tallBaseLvl; /* (pauseKeep) how dimmed the game's screen was when it was taken (BLDY, 0 to 16): its copies' too */
static uint32_t tallLastBot[GBA_W * GBA_H]; /* (banners) the bottom screen as last shown */
static bool tallLastBotHave;
bool tallLive;      /* the live view: the table over both screens (update_tall), the level over both (second.c update_climb) */

/* profile.tall: the table over both screens (see profiles.h, PP-1). The
 * view's top row v is the game's scroll, at most rows - 320: the top screen
 * shows rows v to v + 159, the bottom one the 160 below. Each line comes
 * from the first picture that has its row: on the top screen the game's
 * while v is its scroll, else twins[0]'s (held at rows - 320) with what the
 * game puts on its screen laid over it; on the bottom screen twins[1]'s
 * (held at v + 160). Rows none has are black (only until the copies are
 * up). The score bar goes to the bottom of the bottom screen. Called after
 * each frame. */
/* (safe, safeTo: lines kept for when no other picture has the row) */
typedef struct { const uint32_t* px; int row; int from, safe, to, safeTo; } TallSrc;
/* (carry layout and restore) row R bare table in the game's ring, the ROM's own, in a tile where the copy has something
 * drawn: the game streams the rows at its view's edges without the boss's strips */
static bool tall_edge_bare(int R, Twin* tw) {
	const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
	const typeof(C->restore)* Rs = &C->restore;
	if (!C->layout.slotAt || !Rs->baseAt || Rs->slots <= 0 || R < 0 || R >= Rs->rows) return false;
	/* (walking back after being taken again, its picture is the one from before: judged by that ring) */
	const bool kept = tw->refresh > 0 && tw->preHave;
	const int gTop = carry_top_row(sec.emu), cTop = kept ? tw->preTop : carry_top_row(&tw->e);
	if (R < gTop || R >= gTop + Rs->slots || R < cTop || R >= cTop + Rs->slots) return false;
	size_t romSize;
	const uint8_t* rom = emu_memory(sec.emu, 8, &romSize);
	const uint32_t src = emu_read32(sec.emu, Rs->baseAt) - 0x08000000 + (uint32_t) (R * Rs->stride);
	if (!rom || src + (uint32_t) Rs->stride > romSize) return false;
	const uint8_t* g = (const uint8_t*) emu_vram(sec.emu) + C->ringLo
	                 + (uint32_t) ((emu_read16(sec.emu, C->layout.slotAt) % Rs->slots + R - gTop) % Rs->slots) * (uint32_t) Rs->size;
	const uint8_t* c = kept ? tw->pre + (uint32_t) ((tw->preHead + R - cTop) % Rs->slots) * (uint32_t) Rs->size
	                      : (const uint8_t*) emu_vram(&tw->e) + C->ringLo
	                            + (uint32_t) ((emu_read16(&tw->e, C->layout.slotAt) % Rs->slots + R - cTop) % Rs->slots) * (uint32_t) Rs->size;
	for (uint32_t j = 0x40; j + 0x40 <= (uint32_t) Rs->size; j += 0x40)
		if (!memcmp(g + j, rom + src + j, 0x40) && memcmp(c + j, rom + src + j, 0x40)) return true;
	return false;
}
/* (from: its first line with table rows; safe: its first line whose rows
 * are sure to be right: a carry copy's lines above gameFrom - 1 are the
 * rows its game hides under the score bar, whose tiles the game doesn't
 * keep (Muppet Pinball Mayhem's, moving down the table): used only when
 * no other picture has the row lower down) */
int stbi_write_png(char const* filename, int w, int h, int comp, const void* data, int stride_in_bytes);
static bool tallKeep; /* (carry) a row no picture has keeps what it showed last */
/* the live view's last 10 seconds, a line a frame, for bug reports
 * (GBADS_TALL_TRACE's lines, kept whether it's set or not) */
char tallLog[TALL_LOG][176];
unsigned tallLogN;
/* (aimBelowBar: each table row as last drawn from a picture's sure lines, for a row no picture
 * has this frame, rather than a copy's lines under its score bar) */
#define ROWMEM_MAX 1024
static uint32_t rowMem[ROWMEM_MAX][GBA_W], rowMemGen[ROWMEM_MAX], rowMemNow = 1;
static int rowMemX[ROWMEM_MAX]; /* (the table's column at its left edge then: a table wider than the screen pans) */
static int rowMemUsed; /* (trace) rows from it this frame */
static bool tall_line_mem(uint32_t* dst, int row, const TallSrc* src, int n, int top, int hx) {
	int m = row - top;
	bool inMem = m >= 0 && m < ROWMEM_MAX;
	for (int i = 0; i < n; ++i) {
		int y = row - src[i].row, hi = src[i].to ? src[i].to : GBA_H;
		if (src[i].px && y >= S_MAX(src[i].from, src[i].safe) && y < hi) {
			memcpy(dst, &src[i].px[y * GBA_W], sizeof(uint32_t) * GBA_W);
			if (inMem) memcpy(rowMem[m], dst, sizeof(rowMem[m])), rowMemGen[m] = rowMemNow, rowMemX[m] = hx;
			return true;
		}
	}
	int dx = inMem ? hx - rowMemX[m] : 0;
	if (inMem && rowMemGen[m] == rowMemNow && abs(dx) < GBA_W) {
		for (int x = S_MAX(0, -dx); x < S_MIN(GBA_W, GBA_W - dx); ++x) dst[x] = rowMem[m][x + dx];
		++rowMemUsed;
		return true;
	}
	if (!tallKeep) for (int x = 0; x < GBA_W; ++x) dst[x] = 0xFF000000;
	return false;
}
static bool tall_line(uint32_t* dst, int row, const TallSrc* src, int n) {
	for (int pass = 0; pass < 2; ++pass)
		for (int i = 0; i < n; ++i) {
			int y = row - src[i].row;
			int lo = pass ? src[i].from : S_MAX(src[i].from, src[i].safe);
			int hi = src[i].to ? src[i].to : GBA_H;
			if (!pass && src[i].safeTo) hi = S_MIN(hi, src[i].safeTo);
			if (src[i].px && y >= lo && y < hi) {
				memcpy(dst, &src[i].px[y * GBA_W], sizeof(uint32_t) * GBA_W);
				return true;
			}
		}
	if (!tallKeep) for (int x = 0; x < GBA_W; ++x) dst[x] = 0xFF000000;
	return false;
}
/* Whether the game's BG0 has a pixel at screen (x, y) above the score bar
 * (its map from the profile's msg.map, row0 being the map row of screen row
 * 0; no horizontal scroll): the catch timer's digits. PP-10: the banner
 * boxes take only what isn't BG0's, so a banner flying across the timer
 * doesn't carry part of it to the bottom screen. */
static bool tall_bg0_pixel(uint32_t map, int row0, int x, int y) {
	uint16_t cnt = emu_io16(sec.emu, 0x08);
	uint32_t chr = 0x06000000 + ((cnt >> 2) & 3) * 0x4000;
	uint16_t e = emu_read16(sec.emu, map + (((row0 + (y >> 3)) & 31) * 32 + (x >> 3)) * 2);
	int px = x & 7, py = y & 7;
	if (e & 0x400) px = 7 - px;
	if (e & 0x800) py = 7 - py;
	uint32_t t = e & 0x3FF;
	if (cnt & 0x80) return emu_read8(sec.emu, chr + t * 64 + py * 8 + px) != 0;
	uint8_t b = emu_read8(sec.emu, chr + t * 32 + py * 4 + px / 2);
	return (px & 1 ? b >> 4 : b & 15) != 0;
}

/* profile tall.live.fixed (Mario Power Tennis, MPT-2 to MPT-5): the view
 * stands still, its top row live.fixed.top: the top screen twins[0]'s
 * picture, the bottom screen twins[1]'s down to the band (tall.band below
 * it), the game's sprites fixed to its screen (messages, boards) laid over
 * the top screen where they are on its own (the HUD split, keeping only
 * those: twins_before). Until both copies are up, or while play isn't on
 * (twin_step), the game as it is and the logo on the second screen. */
static void update_tall_fixed(const TallEnv* env) {
	const typeof(tallProf->tall)* t = &tallProf->tall;
	const typeof(t->live.fixed)* F = &t->live.fixed;
	bool up = twinOpen && twins[0].up && twins[0].havePic && twins[1].up && twins[1].havePic;
	/* (a frame the game's logic ran long: the vblank didn't write a copy's
	 * scroll, so it shows the game's own rows. Both screens keep their last
	 * picture: found on the device, a frame or two black now and then) */
	if (up && tallLive && (twins[0].picRow != F->top || twins[1].picRow != F->top + GBA_H)) {
		char* tl = tallLog[tallLogN++ % TALL_LOG];
		snprintf(tl, sizeof(tallLog[0]), "T %llu fixed a %d b %d: off their rows, last picture kept", (unsigned long long) env->frame,
		         twins[0].picRow, twins[1].picRow);
		if (tallTrace) fprintf(stderr, "%s\n", tl);
		env->show(env->swap ? tallTop : tallBot);
		return;
	}
	if (!up) {
		if (tallLive && sec.debug) fprintf(stderr, "frame %llu: live view off\n", (unsigned long long) env->frame);
		tallLive = false;
		(*env->mapShownIdx) = -1;
		return;
	}
	TallSrc src[2] = { { twins[0].pic, twins[0].picRow, 0, 0 }, { twins[1].pic, twins[1].picRow, 0, 0 } };
	tallKeep = false;
	int band = F->band > GBA_H && F->band < 2 * GBA_H ? F->band - GBA_H : GBA_H, missing = 0;
	for (int y = 0; y < GBA_H; ++y) {
		missing += !tall_line(&tallTop[y * GBA_W], F->top + y, src, 2);
		if (y < band) missing += !tall_line(&tallBot[y * GBA_W], F->top + GBA_H + y, src, 2);
		else for (int x = 0; x < GBA_W; ++x) tallBot[y * GBA_W + x] = 0xFF000000u;
	}
	if (getenv("GBADS_TALL_DUMP")) { char fn[256]; snprintf(fn, sizeof fn, "%s/f%llu.raw", getenv("GBADS_TALL_DUMP"), (unsigned long long) env->frame); FILE* f = fopen(fn, "wb"); if (f) { fwrite(twins[0].pic, 4, GBA_W * GBA_H, f); fwrite(env->hudPx, 4, GBA_W * GBA_H, f); for (int i = 0; i < 512; ++i) { uint16_t v = emu_read16(&twins[0].e, 0x07000000 + i * 2); fwrite(&v, 2, 1, f); } fclose(f); } }
	uint32_t clear = emu_hud_clear();
	int laid = 0;
	/* (hudDown: the game's bottom bar at the bottom of the bottom screen, as it is on the game's) */
	int down = F->hudDown > 0 && F->hudDown < GBA_H ? F->hudDown : GBA_H;
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		if ((env->hudPx[i] & 0xFFFFFF) == clear) continue;
		if (i / GBA_W >= down) tallBot[i] = env->hudPx[i] | 0xFF000000u;
		else if (i / GBA_W < F->hudUp && F->hudUpAt + F->hudUp <= GBA_H)
			tallBot[(F->hudUpAt + i / GBA_W) * GBA_W + i % GBA_W] = env->hudPx[i] | 0xFF000000u;
		else tallTop[i] = env->hudPx[i] | 0xFF000000u;
		++laid;
	}
	if (t->band && band < GBA_H) t->band(sec.emu, env->hudPx, clear, &tallBot[band * GBA_W], GBA_H - band);
	uint32_t* second = env->swap ? tallTop : tallBot;
	env->show(second);
	char* tl = tallLog[tallLogN++ % TALL_LOG];
	snprintf(tl, sizeof(tallLog[0]), "T %llu s %d fixed a %d b %d hid %d/%d missing %d laid %d fixed %d",
	         (unsigned long long) env->frame, emu_io16(sec.emu, 0x10 + 4 * t->live.viewBg + 2) & 0x1FF, twins[0].picRow, twins[1].picRow,
	         twins[0].hidden, twins[1].hidden, missing, laid, nTallFixed);
	if (tallTrace) fprintf(stderr, "%s\n", tl);
	if (!tallLive) fprintf(stderr, "frame %llu: live view\n", (unsigned long long) env->frame);
	tallLive = true;
	(*env->mapShownIdx) = 0;
}

static bool tallCopied; /* the score bar left in the game's picture */

void tall_reset(uint32_t* hudPx) {
	if (tallOn) {
		emu_hud_split(sec.emu, false, 0, NULL, 0, hudPx);
		emu_hud_copy_above(0);
	}
	tallOn = tallLive = tallCopied = false;
	tallMsg = haveLastTop = tallLogoMade = tallTopLogo = tallFixedBot = tallBaseHave = tallLastBotHave = false;
	++rowMemNow;
	tallFixedHold = 0;
	memset(hudBotPx, 0, sizeof(hudBotPx));
	twins_jump();
}

void update_tall(const TallEnv* env) {
	const typeof(tallProf->tall)* t = &tallProf->tall;
	const typeof(t->live)* L = &t->live;
	bool on = env->nScreens > 1 && memprobes_match(t->on, 3, sec.emu);
	static int offFor;
	offFor = on ? 0 : offFor + 1;
	/* (onHold: the probes failing for fewer frames than that, on a table already
	 * live, is still the table, rather than the logo and the copies started again;
	 * a table just come up isn't held: menus pass for one a few frames) */
	if (!on && tallOn && tallLive && env->nScreens > 1 && offFor < t->onHold) on = true;

	if (on != tallOn) {
		emu_hud_split(sec.emu, on, t->hudBg, NULL, 0, env->hudPx);
		tallHudMask = t->hudBg;
		emu_hud_copy_above(0);
		tallOn = on;
		tallCopied = false;
		tallMsg = haveLastTop = false;
		tallLogoMade = false; /* (another game, another logo) */
		tallTopLogo = tallFixedBot = false, tallFixedHold = 0;
		tallLive = false;
		/* (pauseKeep: and the table kept, the last one's: a table come up after a state load or the next game
		 * kept the logo through its tutorial, its first view never composed with one already kept) */
		tallBaseHave = false, tallBaseLvl = 0, twinMapLag = false;
		memset(hudBotPx, 0, sizeof(hudBotPx));
		(*env->mapShownIdx) = -1;
		/* (carry: the copies start again from the game's: what they kept,
		 * running on through the menus, is the last table's tiles, which
		 * a new table's (Muppet Pinball Mayhem's, after its curtains)
		 * doesn't reload in one go) */
		for (int i = 0; i < TWINS; ++i) twins[i].carried = false;
		/* (and the game's state kept for them, from before the table went: their first frame ran The Pinball of the
		 * Dead's stage select, its title card's streaks left in the tiles they keep, over the table for good) */
		twinHave = 0;
		if (sec.debug) fprintf(stderr, "frame %llu: table %s\n", (unsigned long long) env->frame, on ? "up" : "gone");
		return;
	}
	if (!on) return;
	if (tall_carry(tallProf) && L->carry.hudAltBg) {
		unsigned m = memprobes_match(&L->carry.hudAltOn, 1, sec.emu) ? L->carry.hudAltBg : t->hudBg;
		if (m != tallHudMask) {
			emu_hud_split(sec.emu, true, m, NULL, 0, env->hudPx), tallHudMask = m;
			if (tallCopied) emu_hud_copy(sec.emu, true);
		}
	}
	if (tall_fixed(tallProf)) {
		update_tall_fixed(env);
		return;
	}
	bool up = twinOpen && twins[1].up && twins[1].havePic;
	/* (carry: paused, whether or not the copies are up: they drop as the game's camera code stops) */
	bool plainNow = false;
	for (int i = 0; tall_carry(tallProf) && i < 3 && L->carry.plain[i].addr; ++i)
		if (memprobes_match(&L->carry.plain[i], 1, sec.emu)) plainNow = true;
	const bool plainProbe = plainNow; /* (a plain probe itself, not the held scroll below) */
	/* (pauseKeep: both copies on one same row, not theirs: the game holds its scroll apart from its
	 * camera (The Pinball of the Dead's BONUS, a boss's tally), so the table as it was, as paused) */
	if (tall_carry(tallProf) && L->carry.pauseKeep && twinOpen && twins[0].up && twins[1].up && twins[0].picRow == twins[1].picRow
	    && twins[1].picRow != twins[1].row && twins[0].picRow != twins[0].row)
		plainNow = true;
	/* (and the game's own: its view layer far from its camera, which a copy only shows once its frame is through: the
	 * view went to the logo as The Pinball of the Dead's head took the ball, the BONUS after it) */
	if (tall_carry(tallProf) && L->carry.pauseKeep && L->viewBg >= 0) {
		const int held = (emu_io16(sec.emu, 0x12 + 4 * L->viewBg) & 0x1FF) - tall_view(tallProf, sec.emu);
		if (abs(held) > 40 && abs(held) < 512 - 40) plainNow = true;
	}
	/* (only a probe: just after a load both copies stand on the game's row, which the held-scroll rule reads as paused) */
	const int dimNow = (emu_io16(sec.emu, 0x50) & 0xC0) == 0xC0 ? S_MIN(emu_io16(sec.emu, 0x54) & 0x1F, 16) : 0;
	/* (restore: one taken as a table fades in under its first tutorial box, taken again as it brightens:
	 * it stayed dim to the skill shot, then jumped) */
	if (plainProbe && L->carry.restore.baseAt && tallBaseHave && tallBaseLvl > dimNow) tallBaseHave = false;
	twinNeedBase = plainProbe && L->carry.pauseKeep && L->carry.restore.baseAt && !tallBaseHave;
	/* (carry: and the top screen's copy, when its rows are on the top
	 * screen: one still walking to its row would leave them blank) */
	if (up && tall_carry(tallProf)) {
		int r0 = tall_rows_of(tallProf, sec.emu), s0 = L->viewBg < 0 ? tall_view(tallProf, sec.emu) : (emu_io16(sec.emu, 0x10 + 4 * L->viewBg + 2) & 0x1FF);
		if (s0 >= r0 || (tall_top_of(tallProf) < 0 && s0 >= 512 + tall_top_of(tallProf) - 24)) s0 -= 512;
		/* (aimBelowBar: its walk back from the bottom screen's last rows is filled from the row memory) */
		if ((twinSweepRan || s0 - twinShakeNow > r0 - 2 * GBA_H) && !(twins[0].up && twins[0].havePic) && !L->carry.aimBelowBar) up = false;
		/* (restore: a table's first skill shot, nothing kept yet: this frame composed live, to keep) */
		if (plainNow && !twinNeedBase) up = false;
	}
	/* (carry, live: copies off their rows for a frame or few, not a pause, keep
	 * both screens' last pictures rather than the logo, up to 8 frames. A frame
	 * whose logic ran long leaves a copy's scroll unwritten, on the game's rows:
	 * Pac-Man Pinball Advance as a power-up ends) */
	/* (pauseKeep: paused, the table as it last was, the HUD split's layers over it) */
	if (!up && plainNow && tallLive && L->carry.pauseKeep && tallBaseHave) {
		memcpy(tallTop, tallBaseTop, sizeof(tallTop));
		memcpy(tallBot, tallBaseBot, sizeof(tallBot));
		uint32_t cl = emu_hud_clear();
		for (int i = 0; i < GBA_W * GBA_H; ++i) {
			if ((env->hudPx[i] & 0xFFFFFF) == cl) continue;
			/* (banners: all of it, the game's screen as it is, so a paused box's last line isn't split; but what
			 * was on the bottom screen before stays there: The Pinball of the Dead's ball count) */
			bool kept = hudBotPx[i] && (hudBotPx[i] & 0xFFFFFF) == (env->hudPx[i] & 0xFFFFFF);
			if ((i < GBA_W * t->hudRow || L->carry.banners) && !kept) tallTop[i] = env->hudPx[i] | 0xFF000000;
			else tallBot[i] = env->hudPx[i] | 0xFF000000;
		}
		/* (and as dark as the game's screen, past what the table was kept at: The Pinball of the Dead fades out
		 * between a ball's tally and the next) */
		if (dimNow > tallBaseLvl)
			for (int i = 0; i < GBA_W * GBA_H; ++i)
				for (uint32_t* px = &tallTop[i]; px; px = px == &tallTop[i] ? &tallBot[i] : NULL) {
					uint32_t c = *px, r = c & 0xFF, g = (c >> 8) & 0xFF, bl = (c >> 16) & 0xFF;
					int num = dimNow - tallBaseLvl, den = 16 - tallBaseLvl;
					*px = (c & 0xFF000000) | (r - r * num / den) | (g - g * num / den) << 8 | (bl - bl * num / den) << 16;
				}
		env->show(env->swap ? tallTop : tallBot);
		return;
	}
	static int keptFor;
	if (up) keptFor = 0;
	else if (!plainNow && tallLive && twinOpen && tall_carry(tallProf) && keptFor < 8) {
		++keptFor;
		env->show(env->swap ? tallTop : tallBot);
		return;
	}
	/* (carry, back from the logo: live once the copies have been up three frames
	 * in a row: at a table's start they're up a frame, then taken again) */
	static int upFor;
	upFor = up ? upFor + 1 : 0;
	if (up && !tallLive && tall_carry(tallProf) && upFor < 3) up = false;
	if (!up) {
		if (!tallCopied) emu_hud_copy(sec.emu, true), tallCopied = true;
		emu_hud_copy_above(0);
		if (tallLive && sec.debug) fprintf(stderr, "frame %llu: live view off\n", (unsigned long long) env->frame);
		tallLive = false;
		(*env->mapShownIdx) = -1;
		return;
	}
	/* the game's picture: what's over the table (the catch timer, messages)
	 * kept, the score bar not (it goes below) */
	bool firstLive = tallCopied; /* (the game's picture has its score bar until the next frame) */
	if (tallCopied) emu_hud_copy(sec.emu, false), tallCopied = false;
	/* (carry: not on that first frame: the boxes over the table and what
	 * comes down into the message line's rows can't be told from the score
	 * bar's layers yet, so the zone card's ribbon came out split between the
	 * screens for a frame. The logo one frame more) */
	if (firstLive && tall_carry(tallProf) && L->carry.gameFrom) {
		(*env->mapShownIdx) = -1;
		return;
	}
	/* (carry: the game's picture has none of the score bar's layers on any
	 * row, so it can go on either screen; they're laid over the top screen
	 * below) */
	bool carry = tall_carry(tallProf);
	emu_hud_copy_above(carry ? 0 : t->hudRow);
	int rows = tall_rows_of(tallProf, sec.emu), vmax = rows - 2 * GBA_H, top = tall_top_of(tallProf);
	int s = L->viewBg < 0 ? tall_view(tallProf, sec.emu) : (emu_io16(sec.emu, 0x10 + 4 * L->viewBg + 2) & 0x1FF); /* this frame's */
	if (carry && L->carry.viewLag && twinViewHave > L->carry.viewLag) s = twinViewHist[L->carry.viewLag] + twinShakeNow;
	if (s >= rows || (top < 0 && s >= 512 + top - 24)) s -= 512; /* (and its shake above the top) */
	/* (the screen shake moves the whole view, as it does the game's screen;
	 * the copies shake alike, by themselves) */
	int k = twinShakeNow;
	int v = S_MAX(S_MIN(s - k, vmax), top) + k;
	int safe = carry && L->carry.gameFrom ? L->carry.gameFrom - 1 : 0;
	bool botHud = carry && !t->hudBg && t->hudRow < GBA_H;
	/* (ringBehind: rows the table layer's map shows behind the scroll, as the frame drew its first line) */
	int ringLag = 0;
	uint16_t bg0Vofs, bg0Map;
	if (carry && L->carry.ringBehind && L->carry.layout.cols > 0 && L->carry.layout.slots > 0 && emu_hud_vofs_drawn(sec.emu, 0, &bg0Vofs)
	    && emu_hud_map_drawn(sec.emu, 0, &bg0Map)) {
		int n = L->carry.layout.slots, vofs = (int16_t) (bg0Vofs << 7) >> 7, mr = (vofs >> 3) & 31;
		int slot0 = (((bg0Map & 0x3FF) / L->carry.layout.cols - mr) % n + n) % n;
		/* (the game keeps row R in slot (R + slotOff) mod slots; its start slot goes with the camera variable, a frame on) */
		int kk = ((slot0 - L->carry.restore.slotOff - (s >> 3)) % n + n) % n;
		if (kk > n / 2) kk -= n;
		int lag = ((s >> 3) + kk) * 8 + vofs - s;
		if (lag && abs(lag) <= 16) ringLag = lag;
	}
	twinMapLag = ringLag && s != v;
	if (ringLag && tallTrace) fprintf(stderr, "frame %llu: the table's map %d rows behind its scroll\n", (unsigned long long) env->frame, ringLag);
	/* (restore: not the game's own picture for the table kept at a first skill shot: its rows behind the alley are the alley's tiles) */
	TallSrc game = { twinNeedBase || (ringLag && s != v) ? NULL : emu_fb(sec.emu), s, carry ? L->carry.gameFrom : 0, 0, botHud ? t->hudRow : GBA_H };
	/* (layout: its top tile row under the top copy's rows, or its bottom one over the bottom copy's, bare where the copy's
	 * isn't: the copy's lines there. Its camera resting a row up, The Pinball of the Dead's boss had a band out of his head) */
	if (carry && game.px && L->carry.layout.slotAt && L->carry.restore.baseAt) {
		if (s != v && twins[0].up && twins[0].havePic && tall_edge_bare(s >> 3, &twins[0])) game.from = S_MAX(game.from, ((s >> 3) + 1) * 8 - s);
		const int last = s + game.to - 1;
		if (last >= v + GBA_H && twins[1].up && twins[1].havePic && tall_edge_bare(last >> 3, &twins[1])) game.to = S_MIN(game.to, (last >> 3) * 8 - s);
	}
	/* (its own ring the same: shaken a line up from its camera's tile row, the game's first line is the row above its
	 * window, black on The Pinball of the Dead's Movement: a copy's there, where the game's isn't the screen's edge) */
	if (carry && game.px && L->carry.layout.slotAt && L->carry.restore.slots > 0) {
		int r0, r1;
		carry_window(sec.emu, &r0, &r1);
		const int lo = r0 * 8 - s, hi = (r1 + 1) * 8 - s;
		if (s != v && lo > 0 && lo <= 16) game.safe = S_MAX(game.safe, lo);
		if (s + game.to < v + 2 * GBA_H && hi < game.to && hi >= game.to - 16) game.safeTo = hi;
	}
	const int vBot = v + GBA_H + (s == v ? S_MIN(ringLag, vmax - v) : 0); /* (the bottom screen's first row: on from the game's table) */
	TallSrc a = { twins[0].up && twins[0].havePic ? twins[0].pic : NULL, twins[0].picRow, 0, safe }; /* (this frame's only) */
	TallSrc b = { twins[1].pic, twins[1].picRow, 0, safe };
	/* (layout: only the lines whose tile rows its ring holds, when that's part of a tile row at an edge. Shaken a line up
	 * from a tile row's top, a copy shows the row above its window: The Pinball of the Dead's seam a line wrong) */
	if (carry && L->carry.layout.slotAt && L->carry.restore.slots > 0)
		for (int i = 0; i < TWINS; ++i) {
			TallSrc* S = i ? &b : &a;
			if (!S->px || twins[i].refresh || twins[i].picSeq != twinSeq) continue;
			int r0, r1;
			carry_window(&twins[i].e, &r0, &r1);
			const int lo = S_MAX(0, r0 * 8 - S->row), hi = S_MIN(GBA_H, (r1 + 1) * 8 - S->row);
			if (lo <= 16 && hi >= GBA_H - 16) S->safe = S_MAX(S->safe, lo), S->safeTo = hi < GBA_H ? hi : 0;
		}
	/* (aimBelowBar, the bottom screen: the seam's rows from the copy lifted gameFrom + 7 rows, as the
	 * whole tile rows below the bar end that far down at most) */
	TallSrc aBot = a, bBot = b;
	if (carry && L->carry.aimBelowBar) aBot.safe = bBot.safe = L->carry.gameFrom + 7;
	TallSrc topSrc[3] = { game, a, b }, botSrc[3] = { bBot, aBot, game };
	bool gameOnTop = s == v;
	if (!gameOnTop) topSrc[0] = a, topSrc[1] = game;
	/* (carry: wherever the game's own picture has the rows, it's used: the
	 * copies only draw the rows it doesn't) */
	if (carry && L->carry.wholeScreens) {
		topSrc[0] = gameOnTop ? game : a, topSrc[1] = a, topSrc[2] = game;
		bool keepTopHud = !t->hudBg && t->hudRow == GBA_H;
		bool botGame = !keepTopHud && s == v + GBA_H;
		botSrc[0] = botGame ? game : b, botSrc[1] = b, botSrc[2] = game;
		/* (hudUpFrom: the top copy keeps no HUD, so it fills what the bottom copy
		 * lacks at the seam, a row or two as the table speeds up) */
		if (L->carry.hudUpFrom) botSrc[1] = botGame ? b : a, botSrc[2] = botGame ? a : game;
	} else if (carry) {
		topSrc[0] = game, topSrc[1] = a, botSrc[0] = game, botSrc[1] = bBot, botSrc[2] = aBot;
	}
	/* (carry: a frame the game's own picture shows its camera of two frames before, its logic having
	 * run long, the bottom copy, aimed a frame ahead, is a step past the view: its picture the frame
	 * before is at the view's row. The Pinball of the Dead's head split at the seam, fast scrolls) */
	if (carry && twins[1].up && twins[1].picSeq == twinSeq && twins[1].prevHave && twins[1].picRow != vBot && twins[1].prevRow == vBot)
		for (int i = 0; i < 3; ++i)
			if (botSrc[i].px == twins[1].pic) botSrc[i].px = twins[1].prev, botSrc[i].row = twins[1].prevRow;
	/* (carry, in the opening sweep: the copies' pictures first, the game's
	 * only for the rows above twins[0]'s, which were on its screen as the
	 * sweep began: it doesn't place the sprites coming into its view then,
	 * where the copies place their own (the profile's patch). Every row
	 * below those is twins[0]'s or twins[1]'s) */
	if (carry && twinSweepRan) topSrc[0] = a, topSrc[1] = game, topSrc[2] = b, botSrc[0] = b, botSrc[1] = a, botSrc[2] = game;
	tallKeep = carry && tallLive;
	int missing = 0;
	/* (carry with gameFrom: the top screen's lines above gameFrom - 1 are
	 * the game's own, the score bar's alone, where the table doesn't show:
	 * its layers are laid over them below, on what the game has behind
	 * them. The line between is the score bar's black edge, drawn black:
	 * the game's own has it black but for a sprite passing under the bar
	 * (or, in its picture without the score bar's layers, a row from under
	 * its own view, which with the lower view is another part of the
	 * table); the copies' have the table) */
	int gf = carry && L->carry.gameFrom ? L->carry.gameFrom - 1 : 0;
	/* (what the top screen showed last frame, for a frame whose rows aren't
	 * all there: below) */
	static uint32_t prevTop[GBA_W * GBA_H];
	memcpy(prevTop, tallTop, sizeof(prevTop));
	bool havePrevTop = tallLive && !firstLive;
	int topMissing = 0;
	const bool mem = carry && L->carry.aimBelowBar;
	const int hx = L->viewBg >= 0 ? emu_io16(sec.emu, 0x10 + 4 * L->viewBg) & 0x1FF : 0;
	rowMemUsed = 0;
	if (mem && !tallLive) ++rowMemNow; /* (each live stretch starts with nothing remembered) */
	for (int y = 0; y < GBA_H; ++y) {
		if (y < gf) memcpy(&tallTop[y * GBA_W], &emu_fb(sec.emu)[y * GBA_W], sizeof(uint32_t) * GBA_W);
		else if (gf && y == gf) for (int x = 0; x < GBA_W; ++x) tallTop[y * GBA_W + x] = 0xFF000000u;
		else topMissing += !(mem ? tall_line_mem(&tallTop[y * GBA_W], v + y, topSrc, 3, top, hx) : tall_line(&tallTop[y * GBA_W], v + y, topSrc, 3));
		if (botHud && y >= t->hudRow) memcpy(&tallBot[y * GBA_W], &emu_fb(sec.emu)[y * GBA_W], sizeof(uint32_t) * GBA_W);
		else missing += !(mem ? tall_line_mem(&tallBot[y * GBA_W], vBot + y, botSrc, 3, top, hx) : tall_line(&tallBot[y * GBA_W], vBot + y, botSrc, 3));
	}
	missing += topMissing;
	/* (carry, back from the logo: live only once the rows are there. After a pause
	 * the copies start again from the game's camera, and rows they don't have yet
	 * keep what the screen last had: Pac-Man Pinball Advance's whole top, black.
	 * A row or two at a table's edge is always missing on some tables) */
	if (carry && !tallLive && missing > 8) {
		emu_hud_copy(sec.emu, true), tallCopied = true;
		(*env->mapShownIdx) = -1;
		return;
	}
	if (carry) topMissing = 0; /* (carry keeps its own rows: tallKeep) */
	/* PP-11: the game dims its screen (paused, the Mart: brightness down)
	 * or shows a message box: its whole screen on the bottom one */
	uint16_t bld = emu_io16(sec.emu, 0x50);
	bool msg = (bld & 0xC0) == 0xC0 && (emu_io16(sec.emu, 0x54) & 0x1F) && !(carry && L->carry.keepDim);
	if (!msg && L->msg.map) {
		int n = 0;
		for (int r = L->msg.row0; r < L->msg.row0 + L->msg.rows; ++r) {
			for (int c = 0; c < 30; ++c) n += (emu_read16(sec.emu, L->msg.map + (r * 32 + c) * 2) & 0x3FF) != L->msg.blank;
		}
		msg = n > L->msg.min;
	}
	if (msg && !carry) {
		/* (the top screen: the table's rows just above the game's screen,
		 * from twins[0] held there (twin_step); none above it (the game's
		 * view near the table's top): the logo, as the rows it would show
		 * are the game's own again. Until the copy is there, what the top
		 * screen showed last) */
		if (s - k - GBA_H < top) {
			/* (drawn once and kept: loading and drawing the logo every frame
			 * took ~7 ms a frame on GammaOS while the Mart was up, issue #36) */
			if (!tallLogoMade || tallLogoGen != sec.logoGen || tallLogoBack != second_idle_back()) {
				for (int i = 0; i < GBA_W * GBA_H; ++i) tallLogo[i] = second_idle_back();
				logo_draw(tallLogo, GBA_W, GBA_H, 1, 0, LOGO_IDLE);
				tallLogoMade = true, tallLogoGen = sec.logoGen, tallLogoBack = second_idle_back();
			}
			memcpy(tallTop, tallLogo, sizeof(tallTop));
			tallTopLogo = true;
		} else {
			int off = 0;
			for (int y = 0; y < GBA_H; ++y) off += !tall_line(&tallTop[y * GBA_W], s - GBA_H + y, &a, 1);
			if (off) memcpy(tallTop, prevTop, sizeof(tallTop));
			else tallTopLogo = false;
		}
	} else {
		/* (the top screen: the table's rows, or while that would be the game's
		 * screen again, as they were before it) */
		if (msg && gameOnTop && haveLastTop) memcpy(tallTop, lastTop, sizeof(tallTop));
		/* (a copy not yet back at its place (just after PP-11's screen, which
		 * held it elsewhere): what the top screen showed last, for the frame
		 * or two it takes) */
		if (!msg && topMissing && havePrevTop) memcpy(tallTop, prevTop, sizeof(tallTop));
		else if (!msg) tallTopLogo = false;
	}
	if (msg) emu_fb_copy(sec.emu, tallBot); /* (and its score bar, below) */
	if (msg != tallMsg && sec.debug) fprintf(stderr, "frame %llu: %s\n", (unsigned long long) env->frame, msg ? "the game's screen on the bottom one (dimmed or a message)" : "the table on both screens again");
	tallMsg = msg;
	if (gameOnTop != tallGameTop && sec.debug) fprintf(stderr, "frame %llu: top screen: %s\n", (unsigned long long) env->frame, gameOnTop ? "the game" : "a copy (the lower view)");
	tallGameTop = gameOnTop;
	/* (pauseKeep with banners: the table as it was before the words went on it, which change
	 * as the game pauses: Hardcore Pinball's Balls Left under CONTINUE / QUIT) */
	const bool baseBare = L->carry.pauseKeep && L->carry.banners && !firstLive && !msg;
	if (baseBare) memcpy(tallBaseTop, tallTop, sizeof(tallTop)), memcpy(tallBaseBot, tallBot, sizeof(tallBot)), tallBaseHave = true, tallBaseLvl = (bld & 0xC0) == 0xC0 ? S_MIN(emu_io16(sec.emu, 0x54) & 0x1F, 16) : 0;
	int laid = 0;
	/* (restore: the game's picture with the HUD's layers on it isn't used, so they're laid on the first live frame too) */
	if ((!gameOnTop || carry) && (!firstLive || twinNeedBase) && !msg) {
		/* What the game puts on its screen rather than on the table, which
		 * the copies leave out (PP-10), laid over the top screen where it is
		 * on the game's: what the HUD split draws above the score bar, its
		 * BG0 (the catch timer, messages) and the game's sprites at the same
		 * place on the screen whatever the camera (banners, the Mart's items:
		 * run_frame). (Drawn on their own: the copies' pictures can differ
		 * a little from the game's, so it can't be found by comparing.) */
		uint32_t clear = emu_hud_clear();
		/* (the game's sprites among it (banners such as BALL SAVE): on the
		 * screen with the ball, at their place on the game's screen. Which
		 * screen is settled as they come up, from where the ball is then,
		 * and kept while they're up: they never move between the screens) */
		static uint8_t box[GBA_W * GBA_H];
		bool anyFixed = false;
		const bool banners = !carry || L->carry.banners;
		if (banners) {
			memset(box, 0, sizeof(box));
			for (int f = 0; f < nTallFixed; ++f) {
				uint16_t a0 = tallFixed[f][0], a1 = tallFixed[f][1];
				if (hud_up_sprite(a0, tallFixed[f][2])) continue;
				int y0 = a0 & 0xFF, x0 = a1 & 0x1FF, h = obj_height(a0, a1), w = obj_width(a0, a1);
				if (y0 >= GBA_H) y0 -= 256;
				if (x0 >= GBA_W) x0 -= 512;
				for (int y = S_MAX(y0, 0); y < S_MIN(y0 + h, t->hudRow); ++y)
					for (int x = S_MAX(x0, 0); x < S_MIN(x0 + w, GBA_W); ++x) {
						if ((env->hudPx[y * GBA_W + x] & 0xFFFFFF) == clear) continue;
						if (L->msg.map && tall_bg0_pixel(L->msg.map, L->msg.row0, x, y)) continue; /* (BG0's: the timer) */
						box[y * GBA_W + x] = 1, anyFixed = true;
					}
			}
			if (anyFixed) {
				if (!tallFixedHold) {
					uint32_t S = emu_read32(sec.emu, L->state);
					int32_t bx, by;
					bool bot = !carry && twin_ball(sec.emu, S, &bx, &by) && (by >> 8) >= v + GBA_H - k; /* (carry: SPP-4's, the top screen) */
					if (bot != tallFixedBot && sec.debug) fprintf(stderr, "frame %llu: banners on the %s screen (the ball's there)\n", (unsigned long long) env->frame, bot ? "bottom" : "top");
					tallFixedBot = bot;
				}
				tallFixedHold = 20;
			} else if (tallFixedHold) {
				--tallFixedHold;
			}
		}
		/* (on the bottom screen, when it shows the very rows the game's
		 * screen does (the ball down at the flippers): the game's own
		 * picture there, not the banner drawn on its own, so what the game
		 * draws in front of a banner stays in front: the ball Latios or
		 * Latias holds during BALL SAVE. Until v1.6.6 the ball was behind
		 * the banner) */
		bool sameRows = s == v + GBA_H;
		const int upFrom = carry ? L->carry.hudUpFrom : 0, up = upFrom - L->carry.hudUpTo;
		for (int i = 0; i < GBA_W * t->hudRow; ++i) {
			if ((env->hudPx[i] & 0xFFFFFF) == clear) continue;
			if (banners && box[i] && tallFixedBot) tallBot[i] = (sameRows && !carry ? emu_fb(sec.emu)[i] : env->hudPx[i]) | 0xFF000000;
			else if (upFrom && i >= upFrom * GBA_W) tallTop[i - up * GBA_W] = env->hudPx[i] | 0xFF000000;
			else tallTop[i] = env->hudPx[i] | 0xFF000000;
			++laid;
		}
	}
	if (carry) {
		/* (the rows the score bar's layers drew over the table: below the
		 * score bar itself, above the message line) */
		uint32_t cl = emu_hud_clear();
		tallBandY0 = tallBandY1 = -1;
		for (int y = 24; y < t->hudRow; ++y) {
			int n = 0;
			for (int x = 0; x < GBA_W; ++x) n += (env->hudPx[y * GBA_W + x] & 0xFFFFFF) != cl;
			if (n > 8) tallBandY1 = y, tallBandY0 = tallBandY0 < 0 ? y : tallBandY0;
		}
	}
	/* the score bar at the bottom of the bottom screen */
	uint32_t clear = emu_hud_clear();
	/* (carry: but what comes down into its rows from above, part of
	 * something over the table (the zone card's ribbon down the screen's
	 * left edge, a banner sliding up through them), stays with the rest of
	 * it on the top screen: the columns with something in the two rows just
	 * above, and 8 either side) */
	static bool down[GBA_W];
	bool anyDown = false;
	memset(down, 0, sizeof(down));
	if (carry && (!firstLive || twinNeedBase) && !msg && t->hudRow >= 2) {
		for (int x = 0; x < GBA_W; ++x) {
			if ((env->hudPx[(t->hudRow - 1) * GBA_W + x] & 0xFFFFFF) == clear && (env->hudPx[(t->hudRow - 2) * GBA_W + x] & 0xFFFFFF) == clear) continue;
			for (int d = S_MAX(0, x - 8); d <= S_MIN(GBA_W - 1, x + 8); ++d) down[d] = true;
			anyDown = true;
		}
	}
	/* (carry: the message line's rows on the bottom screen a frame late, so
	 * what comes up into them from below the game's screen (a banner rising
	 * to its place) is seen to be coming down into them from above by then,
	 * and goes whole to the top screen; it showed at the bottom of the bottom
	 * screen for a frame. Not for a column that was going to the top screen
	 * last frame: what's left of it now is the message line's own) */
	static uint32_t msgLast[GBA_W * GBA_H];
	static bool msgHave, downLast[GBA_W];
	bool late = carry && msgHave && !msg && !firstLive && tallLive;
	for (int i = GBA_W * t->hudRow; i < GBA_W * GBA_H; ++i) {
		int x = i % GBA_W;
		uint32_t px = late && !downLast[x] && !(anyDown && down[x]) ? msgLast[i] : env->hudPx[i];
		if (L->carry.pauseKeep && !msg) hudBotPx[i] = 0;
		if ((px & 0xFFFFFF) == clear) continue;
		if (anyDown && down[x]) tallTop[i] = px | 0xFF000000;
		else {
			tallBot[i] = px | 0xFF000000;
			if (L->carry.pauseKeep && !msg) hudBotPx[i] = px | 0xFF000000;
		}
	}
	if (carry) {
		memcpy(&msgLast[GBA_W * t->hudRow], &env->hudPx[GBA_W * t->hudRow], sizeof(uint32_t) * GBA_W * (GBA_H - t->hudRow));
		for (int x = 0; x < GBA_W; ++x) downLast[x] = anyDown && down[x];
		msgHave = !msg;
	}
	if (!msg) memcpy(lastTop, tallTop, sizeof(lastTop)), haveLastTop = true;
	uint32_t* second = env->swap ? tallTop : tallBot;
	/* (banners: one that came up this frame, after the copies' sprites were picked, is
	 * on the bottom screen too for a frame (!TILT!, a blinking pause option): last frame's
	 * pixels there. Fixed to the screen: at the same place in a copy at another row) */
	static bool tileLast[1024]; /* (banners) the game's sprites' tiles last frame */
	if (carry && L->carry.banners && tallLastBotHave) {
		for (int i = 0; i < 128; ++i) {
			uint16_t a0 = emu_read16(sec.emu, 0x07000000 + i * 8), a1 = emu_read16(sec.emu, 0x07000000 + i * 8 + 2), a2 = emu_read16(sec.emu, 0x07000000 + i * 8 + 4);
			if ((a0 & 0x0300) == 0x0200 || hud_up_sprite(a0, a2)) continue;
			int y0 = a0 & 0xFF, x0 = a1 & 0x1FF, h = obj_height(a0, a1), w = obj_width(a0, a1);
			if (y0 >= GBA_H) y0 -= 256;
			if (x0 >= GBA_W) x0 -= 512;
			if (y0 >= GBA_H || y0 + h <= 0) continue;
			bool known = false, inA = false;
			for (int f = 0; f < nTallFixed && !known; ++f) known = tallFixed[f][0] == a0 && tallFixed[f][1] == a1 && tallFixed[f][2] == a2;
			/* (a copy at the game's own row can't tell, unless the sprite's tile is new this frame:
			 * a word coming up, not the table's moving: the pause opening, the ball at the bottom) */
			bool newTile = !tileLast[a2 & 0x3FF];
			for (int k = 0; k < TWINS && !known && !inA; ++k)
				for (int j = 0; j < 128 && twins[k].up && (twins[k].picRow != s || newTile) && !inA; ++j) inA = twins[k].oam[j * 4] == a0 && twins[k].oam[j * 4 + 1] == a1 && twins[k].oam[j * 4 + 2] == a2;
			if (known || !inA) continue;
			for (int y = S_MAX(y0, 0); y < S_MIN(y0 + h, GBA_H); ++y)
				memcpy(&tallBot[y * GBA_W + S_MAX(x0, 0)], &tallLastBot[y * GBA_W + S_MAX(x0, 0)], sizeof(uint32_t) * (S_MIN(x0 + w, GBA_W) - S_MAX(x0, 0)));
			if (tallTrace) fprintf(stderr, "banner came up at %d,%d: last frame's bottom screen there\n", x0, y0);
		}
	}
	memcpy(tallLastBot, tallBot, sizeof(tallBot)), tallLastBotHave = true;
	if (carry && L->carry.banners) {
		memset(tileLast, 0, sizeof(tileLast));
		for (int i = 0; i < 128; ++i) {
			uint16_t a0 = emu_read16(sec.emu, 0x07000000 + i * 8);
			int y = a0 & 0xFF; /* (on its screen: Ottifanten keeps its pause words at row 160 in play) */
			if ((a0 & 0x0300) != 0x0200 && (y < GBA_H || y >= 256 - 64)) tileLast[emu_read16(sec.emu, 0x07000000 + i * 8 + 4) & 0x3FF] = true;
		}
	}
	/* (not the first live frame's: the game's own picture still has the HUD's layers on it, a skill shot's alley
	 * among them, which would show twice) */
	if (L->carry.pauseKeep && !baseBare && !firstLive) memcpy(tallBaseTop, tallTop, sizeof(tallTop)), memcpy(tallBaseBot, tallBot, sizeof(tallBot)), tallBaseHave = true, tallBaseLvl = (bld & 0xC0) == 0xC0 ? S_MIN(emu_io16(sec.emu, 0x54) & 0x1F, 16) : 0;
	env->show(second);
	int same = -1; /* (trace: where a copy shows the game's own rows, how many pixels differ) */
	if (tallTrace && twins[1].picRow == s) {
		same = 0;
		for (int i = GBA_W * 24; i < GBA_W * t->hudRow; ++i) same += (twins[1].pic[i] & 0xFFFFFF) != (emu_fb(sec.emu)[i] & 0xFFFFFF);
	}
	if (tallTrace && carry) {
		/* (trace: the game's picture against the copies' at the same table
		 * rows: under the score bar, the middle, under the message line) */
		int d[3] = { 0, 0, 0 }, n[3] = { 0, 0, 0 };
		for (int k = 0; k < 2; ++k) {
			const Twin* tw = &twins[k];
			if (!tw->up || !tw->havePic) continue;
			for (int y = 0; y < GBA_H; ++y) {
				int cy = s + y - tw->picRow;
				if (cy < 0 || cy >= GBA_H) continue;
				int r = y < 24 ? 0 : y < 150 ? 1 : 2;
				++n[r];
				for (int x = 0; x < GBA_W; ++x) d[r] += (tw->pic[cy * GBA_W + x] & 0xFFFFFF) != (emu_fb(sec.emu)[y * GBA_W + x] & 0xFFFFFF);
			}
		}
		if (n[0] + n[1] + n[2]) fprintf(stderr, "cmp %d/%d %d/%d %d/%d\n", d[0], n[0], d[1], n[1], d[2], n[2]);
	}
	if (getenv("GBADS_TALL_AT") && env->frame == (unsigned long long) atoll(getenv("GBADS_TALL_AT"))) {
		static uint32_t sh[GBA_W * 3 * GBA_H];
		for (int y = 0; y < GBA_H; ++y) for (int x = 0; x < GBA_W; ++x) {
			sh[y * GBA_W * 3 + x] = emu_fb(sec.emu)[y * GBA_W + x] | 0xFF000000;
			sh[y * GBA_W * 3 + GBA_W + x] = twins[0].pic[y * GBA_W + x] | 0xFF000000;
			sh[y * GBA_W * 3 + 2 * GBA_W + x] = twins[1].pic[y * GBA_W + x] | 0xFF000000;
		}
		stbi_write_png(getenv("GBADS_TALL_PNG"), GBA_W * 3, GBA_H, 4, sh, GBA_W * 3 * 4);
		char sp[1200];
		snprintf(sp, sizeof sp, "%s.game.ss", getenv("GBADS_TALL_PNG")); emu_state_save_file(sec.emu, sp);
		snprintf(sp, sizeof sp, "%s.b.ss", getenv("GBADS_TALL_PNG")); emu_state_save_file(&twins[1].e, sp);
		snprintf(sp, sizeof sp, "%s.a.ss", getenv("GBADS_TALL_PNG")); emu_state_save_file(&twins[0].e, sp);
		FILE* of = fopen(getenv("GBADS_TALL_PNG"), "ab"); if (of) fclose(of);
		for (int w = 0; w < 2; ++w) {
			snprintf(sp, sizeof sp, "%s.%s.oam", getenv("GBADS_TALL_PNG"), w ? "b" : "game");
			FILE* f = fopen(sp, "wb");
			for (int i = 0; f && i < 512; ++i) { uint16_t v = emu_read16(w ? &twins[1].e : sec.emu, 0x07000000 + i * 2); fwrite(&v, 2, 1, f); }
			if (f) fclose(f);
		}
	}
	char* tl = tallLog[tallLogN++ % TALL_LOG];
	snprintf(tl, sizeof(tallLog[0]), "T %llu s %d v %d top %s a %d%s%s b %d%s%s hid %d/%d missing %d laid %d band %d-%d fixed %d/%d same %d sweep %d mem %d%s%s",
	         (unsigned long long) env->frame, s, v, gameOnTop ? "game" : "copy", twins[0].picRow, twins[0].havePic ? "" : " away",
	         twins[0].up ? "" : " down", twins[1].picRow, twins[1].havePic ? "" : " away", twins[1].up ? "" : " down", twins[0].hidden,
	         twins[1].hidden, missing, laid, tallBandY0, tallBandY1, nTallBandFixed, nTallFixed, same, (int) twinSweepRan, rowMemUsed,
	         tallFixedHold && tallFixedBot ? " banners below" : "", msg && tallTopLogo ? " logo above" : "");
	if (tallTrace) fprintf(stderr, "%s\n", tl);
	if (!tallLive) fprintf(stderr, "frame %llu: live view\n", (unsigned long long) env->frame);
	tallLive = true;
	(*env->mapShownIdx) = 0;
}

/* ---- the copies' part of one game frame (was in game.c's run_frame) ----
 * twins_before: the copies' first frame and what to leave out, the game's
 * state kept for the next frame's copies; returns whether the live view is
 * on. twins_second_start: their second frame (this one) alongside the game's.
 * twins_after: once the game's frame has run, wait for them and step. */
static double trP0, trP2, trE0;
static bool trRun; /* (this frame's marks, for the stats) */
bool twins_before(uint32_t keys) {
	bool live = twinOpen && tallOn;
	bool run = live && twinRun && twinHave > 0;
	if (live && twinProf && twinProf->tall.live.viewBg >= 0) {
		int h = emu_io16(sec.emu, 0x10 + 4 * twinProf->tall.live.viewBg) & 0x1FF;
		twinPanStill = h == twinPanAt ? twinPanStill + 1 : 0, twinPanAt = h;
		twinShakeStill = tall_shake(twinProf, sec.emu) ? 0 : twinShakeStill + 1;
	}
	++twinSeq;
	twinSweepRan = run && twinSweep;
	if (!run) for (int i = 0; i < TWINS; ++i) twins[i].up = false;
	nTallFixed = 0;
	trP0 = live ? trace_ms() : 0;
	trP2 = trP0;
	trRun = run;
	if (run) {
		/* the copies' first frame (the game's frame before again, at their
		 * own cameras), then which of their sprites to leave out, and the
		 * game's fixed to the screen, for the HUD split to draw */
		game_oam_take();
		if (tall_carry(twinProf)) {
			const typeof(twinProf->tall.live.carry)* C = &twinProf->tall.live.carry;
			for (int k = 0; k < 4 && C->hofs[k]; ++k) twinHofs[k] = emu_read16(sec.emu, C->hofs[k]);
		if (C->camPtr) {
			uint32_t p = emu_read32(sec.emu, C->camPtr);
			if (p >= 0x02000000 && p < 0x03007FF8) twinCamX = emu_read32(sec.emu, p + 4);
		}
			for (int b = 0; b < 2; ++b) twinHofsReg[b] = emu_io16(sec.emu, 0x10 + 4 * b);
		}
		for (int i = 0; i < TWINS; ++i) twins[i].up = false;
		if (twins[0].need) worker_start(0, twin_first, &twins[0]);
		twin_first(&twins[1]);
		double tP1 = trace_ms();
		TRACE_ADD("pinball.first_main", tP1 - trP0); /* the copy on this thread (and starting the other) */
		if (twins[0].need) worker_wait(0);
		trP2 = trace_ms();
		TRACE_ADD("pinball.first_wait", trP2 - tP1); /* waiting for the other copy's first frame */
		if (!twinProf->tall.live.carry.keepObj)
			for (int k = 0; k < TWINS; ++k) {
				/* (the one fixed sprites are found against first) */
				int i = tall_fixed(twinProf) ? TWINS - 1 - k : k;
				if (twins[i].up) twin_hide(&twins[i]);
			}
		/* (banners: a frame the fixer ran long it finds nothing fixed: last frame's list again) */
		static uint16_t fixedLast[128][3];
		static int nFixedLast;
		if (twinProf->tall.live.carry.banners && twin_fixer()->lateFor > 0) memcpy(tallFixed, fixedLast, sizeof(fixedLast)), nTallFixed = nFixedLast;
		else memcpy(fixedLast, tallFixed, sizeof(fixedLast)), nFixedLast = nTallFixed;
		/* (only while a copy's rows are on the top screen this frame) */
		bool topCopy = tall_fixed(twinProf) || tall_cam(twinProf, sec.emu) > tall_rows_of(twinProf, sec.emu) - 2 * GBA_H;
		emu_hud_keep_exact(tallFixed, topCopy ? nTallFixed : 0);
		/* (carry: and left out of the game's picture, which can be on the
		 * bottom screen) */
		if (tall_carry(twinProf)) {
			nTallBandFixed = 0;
			/* (in front of the score bar's and boxes' layers, as a banner's
			 * own sprites are: the table's are behind them. On a frame whose
			 * logic runs long the table's can look fixed to the screen too) */
			int hudPrio = 3;
			for (int b = 0; b < 4; ++b)
				if (twinProf->tall.hudBg & (1 << b)) hudPrio = S_MIN(hudPrio, emu_io16(sec.emu, 0x08 + 2 * b) & 3);
			/* (whichever is on the top screen: the game's own picture is
			 * laid over by the boxes too, which would cover a sprite drawn
			 * on them, such as the pause menu's arrow) */
			for (int i = 0; i < nTallFixed; ++i) {
				int y = tallFixed[i][0] & 0xFF, h = obj_height(tallFixed[i][0], tallFixed[i][1]);
				if (y >= GBA_H) y -= 256;
				/* (and those coming up into the message line's rows from below,
				 * ahead of their box: SHOOT BONUS's Sonic, rising with it from
				 * the bottom of the game's screen, showed on the bottom screen
				 * for the frames before the box reached the rows above) */
				bool rising = twinProf->tall.hudRow < GBA_H && y + h > twinProf->tall.hudRow && y < GBA_H && ((tallFixed[i][2] >> 10) & 3) <= hudPrio;
				/* (hudUpFrom: the HUD's sprites are below, only while live: its rows, drawn
				 * at the top, would hide them from the game's own picture when paused) */
				if (hud_up_sprite(tallFixed[i][0], tallFixed[i][2])) continue;
				if ((tallBandY0 >= 0 && y < tallBandY1 + 1 && y + h > tallBandY0) || rising || twinProf->tall.live.carry.banners) memcpy(tallBandFixed[nTallBandFixed++], tallFixed[i], sizeof(tallFixed[i]));
			}
			/* (hudUpFrom: the HUD's sprites too, drawn at the top of the top screen; only
			 * while live: otherwise the game is shown as it is, its HUD in place) */
			const bool upFrom = twinProf->tall.live.carry.hudUpFrom != 0;
			for (int i = 0; upFrom && tallLive && i < 128 && nTallBandFixed < 128; ++i) {
				uint16_t a0 = emu_read16(sec.emu, 0x07000000 + i * 8), a2 = emu_read16(sec.emu, 0x07000000 + i * 8 + 4);
				if ((a0 & 0x0300) == 0x0200 || !hud_up_sprite(a0, a2)) continue;
				tallBandFixed[nTallBandFixed][0] = a0, tallBandFixed[nTallBandFixed][1] = emu_read16(sec.emu, 0x07000000 + i * 8 + 2);
				tallBandFixed[nTallBandFixed++][2] = a2;
			}
			emu_hud_keep_exact(tallBandFixed, nTallBandFixed);
			/* (bannerAll: not while the game is shown as it is, the live view off: The Pinball of the Dead's
			 * first skill shot of a table lost its crosshair and SHOOT!) */
			emu_hide_exact(sec.emu, tallBandFixed, twinProf->tall.live.carry.bannerAll && !tallLive ? 0 : nTallBandFixed);
		}
	} else if (live) {
		emu_hud_keep_exact(tallFixed, 0);
		if (tall_carry(twinProf)) emu_hide_exact(sec.emu, tallFixed, 0);
	}
	if (live) {
		double tS0 = trace_ms();
		if (run) TRACE_ADD("pinball.hide_hud", tS0 - trP2); /* sprites to hide, the HUD split's fixed ones */
		/* the game's state from before this frame, for next frame's copies */
		twinCur ^= 1;
		if (emu_state_save(sec.emu, twinStates[twinCur])) twinKeys[twinCur] = keys, twinHave = 1;
		else twinHave = 0;
		TRACE_ADD("pinball.state_save", trace_ms() - tS0);
	}
	trE0 = live ? trace_ms() : 0;
	return live;
}

void twins_jump(void) {
	/* (issue #127: the copies' next first frame was run from the state kept
	 * from before the jump, the other table's in Sonic Pinball Party, and
	 * what it drew carried on into the loaded one, its tiles showing through
	 * wherever the view didn't stream new ones. Now the next frame runs no
	 * copies, and the one after runs them from the loaded game) */
	twinHave = 0;
	for (int i = 0; i < TWINS; ++i) twins[i].up = twins[i].havePic = twins[i].carried = false;
	twinSweep = twinSweepRan = false, sweepHold = 0;
	twinShakeNow = twinShakeNext = 0;
	twinArmed = 0;
	/* the profile's band keeps a picture from before the jump (MPT-4's last score) */
	if (tallProf && tallProf->tall.band) tallProf->tall.band(NULL, NULL, 0, NULL, 0);
}

void twins_second_start(uint32_t keys) {
	twinFrameKeys = keys;
	for (int i = 0; i < TWINS; ++i) if (twins[i].up) worker_start(i, twin_second, &twins[i]);
}

void twins_after(bool live) {
	double tE1 = live ? trace_ms() : 0;
	for (int i = 0; i < TWINS; ++i) if (twins[i].up) worker_wait(i);
	double tE2 = live ? trace_ms() : 0;
	if (live) twin_step();
	if (live) {
		TRACE_ADD("pinball.game_frame", tE1 - trE0); /* the game's own emu_frame (with starting the copies) */
		TRACE_ADD("pinball.second_wait", tE2 - tE1); /* waiting for the copies after the game's frame: the cost of their being slower */
		TRACE_ADD("pinball.step", trace_ms() - tE2);
		TRACE_ADD("pinball.run_frame_total", trace_ms() - trP0);
		if (trRun) TRACE_ADD("pinball.copies_running", 1); /* (two call sites: TRACE_ADD keeps its stat's id per site) */
		else TRACE_ADD("pinball.copies_idle", 1);
	}
}

