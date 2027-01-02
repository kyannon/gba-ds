/* The HUD split (profile .hud: part of the live game screen moved over to
 * the second screen, Mario Kart's race HUD, Super Mario Advance's status bar,
 * Advance Wars' conversations...) and the fights' picture (profile .combat),
 * without SDL (libretro core, discussion #75): moved out of game.c without
 * changing what they do. Their state is hud (hud.h); what puts their pictures
 * on screen, and the logo, are the app's (hud.hooks). */
#include "hud.h"
#include "logo.h"
#include "second.h"
#include "toggle.h"
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "clamp.h"


HudState hud = { .cardScore = -1, .cardAway = 1000, .sideScore = -1, .heldArmed = true };

/* the steps' own counters and last values (were static in their functions,
 * so they carried over from one game to the next: hud_setup starts them
 * again) */
static struct {
	long lastLevel; /* hud_make_backdrop: the last take's brightness */
	int lastRacing; /* hud_compose: the layout last logged (debug) */
	int emptyFor; /* update_hud: frames of an empty HUD (hud.emptyIsOff) */
	int darkRun; /* update_hud: frames of a dark game screen (a scene change) */
	int goneFor; /* update_hud: frames since the HUD went */
	bool first; /* HudMove.notFirst: a place has just begun */
	int firstGone; /* ... and for how many frames the piece has been gone */
	bool soonWas; /* hud.onSoon matched last frame */
	bool withDark; /* hud.onWith: the game screen has been black with no such sprite */
	bool splitting; /* update_hud: the HUD split is on in emu.c */
	unsigned long long onOffAt; /* update_hud: when the split last went off (hud.onAgain) */
	bool onAgainOk; /* ... and an onWith sprite has shown since it last came on, so `on` may bring it back */
	int altOrLeft; /* update_hud: frames the other layer has left after it stopped (hud.alt.onOrHold) */
	int streak; /* hud_combat_step: frames the fights' state has differed */
	int freezeLeft; /* update_hud: frames hud.freezeTail still holds */
	/* hud.resumeHold / backdropKeep: the last frame was a kept one (`keep` matched, the split off); resumeFb is its picture */
	bool kept;
	bool backGrabbed; /* hud.backdropKeep: this race's backdrop has been taken */
	bool backdropKept; /* hud.backdropKeep: the split came back after `keep`, so the backdrop isn't taken again */
	int resumeLeft; /* hud.resumeWith: frames left to hold the map's dots after a resume */
	bool mapSaved; /* hud.resumeWith: resumeMap has the map box with its dots, from before the pause */
} run = { .lastRacing = -1 };
/* made when first used, so a game without these options (and the 3DS) pays nothing */
static uint32_t* resumeFb; /* hud.resumeHold: the game screen's last picture while `keep` held */
static uint32_t* resumeMap; /* hud.resumeWith: the HUD picture's map box when a dot sprite was last shown */
static uint32_t* resume_buf(uint32_t** b) {
	if (!*b) *b = calloc(GBA_W * GBA_H, sizeof(uint32_t));
	return *b;
}
/* a piece at 1 1/2 times its size (HudMove.q 3, fit) has no place on the app's layers, a GBA pixel to a pixel: the picture is
 * made whole on the canvas then, as without them */
static bool hudWhole;
static const HudLayerHooks* hud_layers(void) {
	return hudWhole ? NULL : hud.hooks.layers;
}
bool hud_fades_itself(void) {
	return hud.hudOn && hud.hudProf && hud.hudProf->hud.fadeLitHud && !hud_layers() &&
	       !(hud.hudProf->hud.freeze[0].addr && memprobes_match(hud.hudProf->hud.freeze, 2, sec.emu)); /* (held: it hasn't) */
}
static int seeMin = INT_MAX; /* update_hud: the fewest see-through pixels since the HUD showed (hud.holdClear) */
static bool keepStale; /* hud.keepNotRewound: the HUD picture is from after where a rewind went back to */
/* hud.gameBack's held picture. drawn: the frame just made had the split on; lifted: a lift sprite is up; sig: the frame
 * layer's checksum when taken; stale (with staleSig): the next microgame's frame isn't loaded since the split came on;
 * streak: frames `take` has matched; cands: takes so far that differed from the one before */
static struct {
	uint32_t *px, *cand, *out; /* GBA_W x GBA_H each, made by hud_setup where ok: a profile with one, a core that draws it */
	bool ok, have, drawn, grab, fresh, lifted, stale;
	uint32_t sig, staleSig;
	int streak, cands;
} gb;
/* hud.gameBack.tint: bank 0's colours blending from `from` to `to`, `step` frames in (-1: none followed yet); trusted:
 * `to` came in play, not with a layer just up; loaded: a state was loaded, so the colours are its moment's; idx: the
 * frame layer's pixels as palette entries (0 see-through); live: bank 0 as the game has it, this frame and the one before */
static struct {
	uint32_t from[16], to[16];
	int step;
	bool trusted, loaded;
	uint8_t* idx;
	uint32_t live[2][16];
} tint = { .step = -1 };
/* hud.replay: pic, the last pictures drawn (a ring of cap 1x ones, n of them, the next at head) then the 2x one shown;
 * mode: 0 not looked at since the last drawn, -1 nothing to replay, 1 a loop of len, 2 back and forth over len (shift:
 * each one's rows below swing.y moved to match); pos, dir: the one shown; brk: a picture was held, a new run begins */
#define REPLAY_MAX 64
static struct {
	uint32_t* pic;
	int cap, n, head;
	int mode, len, pos, dir;
	int8_t shift[REPLAY_MAX];
	bool brk;
} rp;
/* hud.slide: step, the frames moved (-1: not sliding); down: the second screen is below; fresh: it began this frame; live:
 * the live HUD picture slides (the game screen was dark); made at the first slide: held (as it began), back (the logo),
 * pic (this frame's) and canvas (the second screen's), all at its size, and game (the game screen's) */
static struct {
	int step;
	bool down, fresh, live;
	uint32_t *held, *back, *pic, *canvas, *game;
} slide = { .step = -1 };

/* How bright each of the first 8 BG palettes is (the map's; the menus use
 * the others): games that fade the screen by scaling their palettes. */
static void bg_pal_levels(long out[8]) {
	for (int p = 0; p < 8; ++p) {
		out[p] = 0;
		for (int i = 0; i < 16; ++i) {
			uint16_t c = emu_read16(sec.emu, 0x05000000 + (p * 16 + i) * 2);
			out[p] += (c & 31) + ((c >> 5) & 31) + ((c >> 10) & 31);
		}
	}
}

/* How far the palettes have faded since ref, in 64ths: negative to black,
 * positive to white; the median over the palettes (one replaced, not
 * faded, doesn't count) */
static int bg_pal_fade(const long ref[8]) {
	long cur[8];
	bg_pal_levels(cur);
	int v[8], n = 0;
	for (int p = 0; p < 8; ++p) {
		if (ref[p] <= 0) continue;
		long full = 16 * 93;
		if (cur[p] < ref[p]) v[n++] = (int) -(64 - cur[p] * 64 / ref[p]);
		else v[n++] = ref[p] < full ? (int) ((cur[p] - ref[p]) * 64 / (full - ref[p])) : 0;
	}
	if (!n) return 0;
	for (int i = 1; i < n; ++i) {
		for (int j = i; j > 0 && v[j - 1] > v[j]; --j) {
			int t = v[j];
			v[j] = v[j - 1], v[j - 1] = t;
		}
	}
	return v[n / 2];
}

/* A checksum of a BG layer's tile graphics (its char block, the first 8 KB):
 * the same through a battle however the camera moves (its tile map, though,
 * is rewritten as the camera goes), another map's differ. */
static uint32_t map_tiles_sum(int bg) {
	uint16_t cnt = emu_read16(sec.emu, 0x04000008 + bg * 2);
	uint32_t base = 0x06000000 + ((cnt >> 2) & 3) * 0x4000, sum = 2166136261u;
	for (uint32_t a = 0; a < 0x2000; a += 4) sum = (sum ^ emu_read32(sec.emu, base + a)) * 16777619u;
	return sum;
}

/* hud.hold: in each box, a pixel the game didn't draw this frame is the one
 * it drew last, for up to the box's frames (a piece it blinks, steady) */
static void hud_hold(const typeof(hud.hudProf->hud)* h) {
	static uint32_t held[GBA_W * GBA_H];
	static uint16_t age[GBA_W * GBA_H];
	uint32_t clear = emu_hud_clear();
	/* (nothing carried over from before the HUD came on: its first pictures may be a blank's) */
	if (hud.hudFrames <= 2) {
		memset(age, 0, sizeof(age));
		return;
	}
	for (int b = 0; b < 2; ++b) {
		const int x0 = S_MAX(h->hold[b].x0, 0), x1 = S_MIN(h->hold[b].x1, GBA_W - 1);
		const int y0 = S_MAX(h->hold[b].y0, 0), y1 = S_MIN(h->hold[b].y1, GBA_H - 1);
		if (h->hold[b].x1 <= h->hold[b].x0) break;
		for (int y = y0; y <= y1; ++y) {
			for (int x = x0; x <= x1; ++x) {
				int i = y * GBA_W + x;
				if ((hud.hudPx[i] & 0xFFFFFF) != clear) {
					held[i] = hud.hudPx[i], age[i] = 1;
				} else if (age[i] && age[i] <= h->hold[b].frames) {
					hud.hudPx[i] = held[i], ++age[i];
				} else {
					age[i] = 0;
				}
			}
		}
	}
}

/* hud.freeze, held hud.freezeTail frames after its probes stop matching */
static bool hud_frozen(const typeof(hud.hudProf->hud)* h) {
	if ((h->freeze[0].addr && memprobes_match(h->freeze, 2, sec.emu)) ||
	    (h->freezeOr[0].addr && memprobes_match(h->freezeOr, 2, sec.emu))) {
		run.freezeLeft = h->freezeTail;
		return true;
	}
	if (run.freezeLeft <= 0) return false;
	--run.freezeLeft;
	return true;
}

static void hud_make_backdrop(void) {
	int h = S_CLAMP(hud.hudProf->hud.backdropRows ? hud.hudProf->hud.backdropRows : GBA_H, 1, GBA_H);
	if (hud.hudProf->hud.mapCnt) {
		/* a map layer taken mid-fade, or with the camera on the sky, makes
		 * a poor picture: try again in half a second, until it's mostly
		 * there and not dark (then it stays) */
		uint32_t clear = emu_hud_clear();
		long drawn = 0, luma = 0;
		for (int i = 0; i < GBA_W * GBA_H; ++i) {
			uint32_t c = hud.hudGrab[i];
			if ((c & 0xFFFFFF) == clear) continue;
			++drawn;
			luma += (c & 0xFF) + ((c >> 8) & 0xFF) + ((c >> 16) & 0xFF);
		}
		long level = luma / S_MAX(drawn, 1) / 3;
		bool good = drawn > GBA_W * GBA_H / 2 && level > 60 && !frame_is_flat(NULL, hud.hudGrab);
		/* after a fade, only once the brightness has stopped rising */
		if (hud.hudSettle && good && labs(level - run.lastLevel) > 3) good = false;
		run.lastLevel = level;
		hud.hudSettle = !good; /* (a poor take: the next must also hold steady) */
		hud.hudRegrab = good ? 0 : hud.hudFrames + (hud.hudSettle ? 5 : 30);
		if (sec.debug) fprintf(stderr, "frame %llu: backdrop taken: %ld%% drawn, brightness %ld%s\n", (unsigned long long) sec.frame,
		                   drawn * 100 / (GBA_W * GBA_H), luma / S_MAX(drawn, 1) / 3, good ? "" : " (again later)");
		if (!good) return; /* keep the last good one meanwhile (or none: black) */
	}
	if (!hud.hudBackValid && hud.hudFadeEff) hud.hudFadeIn = 16; /* (after a fade out) */
	hud.hudBackValid = true;
	++hud.hudBackGen;
	bg_pal_levels(hud.hudPalRef);
#ifdef __3DS__
	if (0) { /* (a picture written to the SD card: most of a second there) */
#else
	if (sec.debug) {
#endif
		char path[1200];
		snprintf(path, sizeof(path), "%s/hud-backdrop.bmp", sec.cfg->stateDir);
		hud.hooks.saveBmp(hud.hudGrab, GBA_W, GBA_H, path);
		fprintf(stderr, "frame %llu: backdrop from %d rows (%s)\n", (unsigned long long) sec.frame, h, path);
	}
	/* where the layers drew nothing: black, not the 'nothing here' colour */
	uint32_t clear = emu_hud_clear();
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		if ((hud.hudGrab[i] & 0xFFFFFF) == clear) hud.hudGrab[i] = 0xFF000000;
	}
	bool grey = hud.hudProf->hud.backdropGrey;
	int top = S_CLAMP(hud.hudProf->hud.backdropTop, 0, h - 1);
	float sc = S_MAX((float) HUD_CW / GBA_W, (float) HUD_CH / (h - top));
	float ox = (GBA_W - HUD_CW / sc) / 2, oy = top + (h - top - HUD_CH / sc) / 2;
#ifdef __3DS__
	/* the same scaling in whole numbers, two channels at a time (weights in
	 * 256ths, dimmed by 82/256): the source rows blended once per output
	 * row, then across. Floats took the 3DS 76 ms, a hitch as each race
	 * starts */
	{
		static int xs0[HUD_CW], xs1[HUD_CW], xw[HUD_CW];
		static uint32_t rowv[GBA_W];
		for (int x = 0; x < HUD_CW; ++x) {
			float fx = ox + (x + 0.5f) / sc - 0.5f;
			xs0[x] = S_CLAMP((int) fx, 0, GBA_W - 1), xs1[x] = S_MIN(xs0[x] + 1, GBA_W - 1);
			xw[x] = (int) (S_CLAMP(fx - xs0[x], 0.0f, 1.0f) * 256);
		}
#define LERP2(p, q, w) (((((p) & 0xFF00FFu) * (256u - (w)) + ((q) & 0xFF00FFu) * (w)) >> 8) & 0xFF00FFu) | \
	(((((p) & 0x00FF00u) * (256u - (w)) + ((q) & 0x00FF00u) * (w)) >> 8) & 0x00FF00u)
		int lastY0 = -1, lastWy = -1;
		for (int y = 0; y < HUD_CH; ++y) {
			float fy = oy + (y + 0.5f) / sc - 0.5f;
			int y0 = S_CLAMP((int) fy, top, h - 1), y1 = S_MIN(y0 + 1, h - 1);
			unsigned wy = (unsigned) (S_CLAMP(fy - y0, 0.0f, 1.0f) * 256);
			if (y0 != lastY0 || (int) wy != lastWy) {
				const uint32_t* r0 = &hud.hudGrab[y0 * GBA_W];
				const uint32_t* r1 = &hud.hudGrab[y1 * GBA_W];
				for (int x = 0; x < GBA_W; ++x) rowv[x] = LERP2(r0[x], r1[x], wy);
				lastY0 = y0, lastWy = (int) wy;
			}
			uint32_t* o = &hud.hudBack[y * HUD_CW];
			for (int x = 0; x < HUD_CW; ++x) {
				uint32_t v = LERP2(rowv[xs0[x]], rowv[xs1[x]], (unsigned) xw[x]);
				v = ((((v & 0xFF00FFu) * 82) >> 8) & 0xFF00FFu) | ((((v & 0x00FF00u) * 82) >> 8) & 0x00FF00u);
				if (grey) {
					unsigned rr = v & 0xFF, g = (v >> 8) & 0xFF, bb = (v >> 16) & 0xFF;
					unsigned l = (rr * 77 + g * 150 + bb * 29) >> 8;
					v = l << 16 | l << 8 | l;
				}
				o[x] = 0xFF000000u | v;
			}
		}
#undef LERP2
		return;
	}
#endif
	for (int y = 0; y < HUD_CH; ++y) {
		float fy = oy + (y + 0.5f) / sc - 0.5f;
		int y0 = S_CLAMP((int) fy, top, h - 1), y1 = S_MIN(y0 + 1, h - 1);
		float wy = S_CLAMP(fy - y0, 0.0f, 1.0f);
		for (int x = 0; x < HUD_CW; ++x) {
			float fx = ox + (x + 0.5f) / sc - 0.5f;
			int x0 = S_CLAMP((int) fx, 0, GBA_W - 1), x1 = S_MIN(x0 + 1, GBA_W - 1);
			float wx = S_CLAMP(fx - x0, 0.0f, 1.0f);
			uint32_t a = hud.hudGrab[y0 * GBA_W + x0], b = hud.hudGrab[y0 * GBA_W + x1];
			uint32_t c = hud.hudGrab[y1 * GBA_W + x0], d = hud.hudGrab[y1 * GBA_W + x1];
			uint32_t out = 0xFF000000;
			for (int sh = 0; sh < 24; sh += 8) {
				float top = ((a >> sh) & 0xFF) * (1 - wx) + ((b >> sh) & 0xFF) * wx;
				float bot = ((c >> sh) & 0xFF) * (1 - wx) + ((d >> sh) & 0xFF) * wx;
				float v = (top * (1 - wy) + bot * wy) * 0.32f; /* dimmed */
				out |= (uint32_t) v << sh;
			}
			if (grey) {
				unsigned r = out & 0xFF, g = (out >> 8) & 0xFF, b = (out >> 16) & 0xFF;
				unsigned l = (r * 77 + g * 150 + b * 29) >> 8;
				out = 0xFF000000u | l << 16 | l << 8 | l;
			}
			hud.hudBack[y * HUD_CW + x] = out;
		}
	}
}

/* GEN-30: the game screen's wipe (an iris, a star...), laid over the HUD's picture at the same moment */
static struct {
	int phase; /* 0: none, 1: under way, 2: closed, held till the game shows something */
	int last; /* the pixels wiped last frame (-1: not known) */
	int way, run; /* whether they've been getting more (1) or fewer (-1), and for how many frames */
	int stood; /* frames under way with none more or fewer */
	bool fresh; /* the canvas was made again since it was last wiped: src isn't its picture */
	bool on; /* the canvas has the wipe on it */
	bool counted; /* its shape can't be drawn here: a fade in its place (hud_wipe_fade) */
	int dark; /* that fade, 0 to 256 */
	int waited; /* frames it has waited, the wipe over, for the new scene's HUD */
	unsigned serial; /* the HUD's picture (hudPicSerial) while the scene had no backdrop yet */
	int tail; /* frames the HUD's renderer goes without windows after it */
	uint32_t colour, shut; /* what it wipes to; and what it was as it closed */
	uint32_t* src; /* the canvas without it (HUD_CW x HUD_CH, made at the first wipe) */
} wipe = { .last = -1 };

/* ---- hud.still: a backdrop of the game's own, held still (GEN-29) */
static int rule_count(const SpriteRule* r, int max);

static void hud_canvas_whole(void);

static struct {
	uint32_t *src, *cand; /* the picture as taken (before its cut, scale and dim), and the take being looked at (GBA_W x GBA_H each,
	                       * made by hud_setup for a profile with one) */
	int phase; /* 0: nothing asked for, 1: its layers asked for, 2: `over`'s, 3: `orLayers`' */
	int next; /* frames till the next take is asked for */
	int tries;
	long last; /* the last take's brightness (-1: none) */
	int held; /* how many takes it has been the same for */
	bool have; /* src is one */
	uint32_t* prev; /* the last place's on the canvas (HUD_CW x HUD_CH), while the new one's fades in over it */
	int mix; /* frames of that left, of 16 */
	bool quick; /* a state was loaded: its first take shows at once, till one that has held steady */
	int peak; /* its brightest dot */
	bool none, left; /* hud.still.noneIf: the place has none */
	bool look; /* the HUD came back, the screen was blank, or a rewind: is it another place? */
	bool again; /* another place: taken again */
	int blank; /* frames the game screen has been blank */
	uint32_t sig; /* what src's place is known by */
	bool others; /* ... and it's of hud.still.orLayers, its own being off there */
	int taken; /* hud.fadeLitHud: how lit the game was at src's take, 1 to 256 (0: all of it), for the fade isn't on it twice */
	bool dawn; /* ... for the HUD came on in the dark, its place fading in */
	int drawn, coming; /* ... how lit the picture just drawn is, and the next (its colours are set by now); 0: whitened */
	int riseAt; /* ... how far the fade was at src's take, of 31 */
	bool rise; /* the place is fading in, its takes shown as they get brighter (hud.fadeAll) */
	bool cut; /* the game opened a wipe on another place: the first take shows at once, not over the last place's (GEN-30) */
	long lit; /* hud.still.anew: how bright src is (still.last's measure) */
	bool dimmed, wasDim; /* ... and whether the game was fading in as it was taken; and the one before it */
	bool loaded; /* a state's own is in (hud.still.anew: not dropped as the HUD comes on) */
	bool bare; /* hud.still.bare: src was taken that way */
	int rows[2]; /* hud.still.crop: src's first and last rows with anything on them */
	int box[4]; /* HudMove.fit: the piece's extent since the place changed (box[2] < box[0]: none) */
} still = { .last = -1, .box = { GBA_W, GBA_H, -1, -1 } };

/* The backdrop to look for now: hud.alt.still on the other layer, else hud.still */
static const HudStill* still_now(void) {
	const typeof(hud.hudProf->hud)* h = &hud.hudProf->hud;
	return hud.hudAlt && h->alt.still.dim ? &h->alt.still : &h->still;
}
static void still_forget(void) {
	hud.hudBackValid = still.have = still.again = false, still.quick = true, still.last = -1, still.tries = still.next = 0, still.phase = 0, still.mix = 0;
}

/* (MapProfile.whiteIf: a battle on its way, the last one's scenery isn't its) */
void hud_still_forget(void) {
	if (!hud.hudProf || !hud.hudProf->hud.still.dim || !still.src || hud.hudOn) return;
	still_forget();
}

/* What the place is known by: hud.still.place's values, else the tiles of the backdrop's lowest layer */
static uint32_t still_sig(const HudStill* st) {
	uint32_t sum = 2166136261u;
	if (st->place[0].addr) {
		for (int i = 0; i < 2 && st->place[i].addr; ++i) {
			const MemProbe* m = &st->place[i];
			uint32_t v = m->size == 1 ? emu_read8(sec.emu, m->addr) : m->size == 2 ? emu_read16(sec.emu, m->addr) : emu_read32(sec.emu, m->addr);
			sum = (sum ^ (v & m->mask)) * 16777619u;
		}
		return sum;
	}
	if (!st->layers) return 1; /* (one place as long as the HUD is on) */
	int bg = 0;
	for (int i = 0, low = -1; i < 4; ++i) {
		int pr = emu_read16(sec.emu, 0x04000008 + i * 2) & 3;
		if (((st->layers >> i) & 1) && pr >= low) low = pr, bg = i;
	}
	return map_tiles_sum(bg);
}

/* hud.still.orLayers: its own layers are switched off here (Ninja Five-O's rooms with no far scenery); a picture taken of
 * the others there is known by STILL_OTHER in its sig, so the next place with its own is taken again */
#define STILL_OTHER 0x10000000u
static bool still_off(const HudStill* st) {
	return st->orLayers && !(emu_read16(sec.emu, 0x04000000) >> 8 & st->layers);
}
static bool still_moved(const HudStill* st, uint32_t sig) {
	return ((sig ^ still.sig) & ~(still_off(st) ? STILL_OTHER : 0u)) != 0;
}

/* c at dim / 256 of its brightness, in grey or not */
static inline uint32_t still_px(uint32_t c, unsigned dim, bool grey) {
	unsigned r = c & 0xFF, g = (c >> 8) & 0xFF, b = (c >> 16) & 0xFF;
	if (grey) r = g = b = (r * 77 + g * 150 + b * 29) >> 8;
	return 0xFF000000u | ((b * dim) >> 8) << 16 | ((g * dim) >> 8) << 8 | ((r * dim) >> 8);
}

/* How many of a row's pixels aren't black */
static int row_lit(const uint32_t* row) {
	int n = 0;
	for (int x = 0; x < GBA_W; ++x) n += (row[x] & 0xFFFFFF) != 0;
	return n;
}

/* hud.still.block: the brightest one in px (GBA_W x GBA_H), its top left */
static void still_block(const HudStill* st, const uint32_t* px, int* bx, int* by) {
	const int w = st->block.w, h = st->block.h;
	long best = -1;
	if (st->block.x) {
		/* (the ground's own shades are in every cell of it, with or without a tuft of grass; a wall's aren't) */
		static uint8_t in[4096];
		memset(in, 0, sizeof(in));
#define SHADE(c) (((c) >> 3 & 31) | ((c) >> 11 & 31) << 5 | ((c) >> 19 & 31) << 10)
		*bx = st->block.x, *by = st->block.y;
		for (int i = 0; i < w * h; ++i) {
			const uint32_t c = SHADE(px[(*by + i / w) * GBA_W + *bx + i % w]);
			in[c >> 3] |= (uint8_t) (1u << (c & 7));
		}
		for (int y = st->block.y % h; y + h <= GBA_H; y += h) {
			for (int x = st->block.x % w; x + w <= GBA_W; x += w) {
				long m[3] = { 0 }, off = 0;
				int same = 0;
				for (int i = 0; i < w * h; ++i) {
					const uint32_t p = px[(y + i / w) * GBA_W + x + i % w], c = SHADE(p);
					same += in[c >> 3] >> (c & 7) & 1;
					for (int k = 0; k < 3; ++k) m[k] += p >> (k * 8) & 0xFF;
				}
				if (same < w * h * 9 / 10) continue;
				for (int i = 0; i < w * h; ++i) {
					for (int k = 0; k < 3; ++k) off += labs((long) (px[(y + i / w) * GBA_W + x + i % w] >> (k * 8) & 0xFF) - m[k] / (w * h));
				}
				if (best < 0 || off < best) best = off, *bx = x, *by = y;
			}
		}
#undef SHADE
		return;
	}
	for (int y = 0; y + h <= GBA_H; y += 4) {
		for (int x = 0; x + w <= GBA_W; x += 4) {
			long sum = 0;
			for (int i = 0; i < h; i += 2) {
				for (int k = 0; k < w; k += 2) {
					const uint32_t c = px[(y + i) * GBA_W + x + k];
					sum += (long) ((c & 0xFF) + ((c >> 8) & 0xFF) + ((c >> 16) & 0xFF));
				}
			}
			if (sum > best) best = sum, *bx = x, *by = y;
		}
	}
}

/* hud.card with hud.still: the card's own pixels, laid over the backdrop at full strength (0: the backdrop shows) */
static uint32_t cardOver[GBA_W * GBA_H];
static void card_over_put(void) {
	if (!hud.cardHave) return;
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		if (!cardOver[i]) continue;
		uint32_t* o = &hud.hudBack[i / GBA_W * 2 * HUD_CW + i % GBA_W * 2];
		o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = cardOver[i];
	}
}
/* The card as taken (hud.cardBest) into cardOver. A whole-screen one's large black areas are the backdrop's, but for a
 * pixel of black round what's drawn; the black inside its lettering stays */
#define CARD_BLACK 400
static void card_over_make(bool whole, uint32_t clear) {
	static int stack[GBA_W * GBA_H];
	static uint8_t seen[GBA_W * GBA_H]; /* 1: looked at, 2: in a large black area */
	memset(seen, 0, sizeof(seen));
#define BLACK(i) (!(hud.cardBest[i] & 0xFFFFFF))
	for (int s = 0; whole && s < GBA_W * GBA_H; ++s) {
		if (seen[s] || !BLACK(s)) continue;
		int n = 0;
		stack[n++] = s, seen[s] = 1;
		for (int k = 0; k < n; ++k) {
			const int x = stack[k] % GBA_W, y = stack[k] / GBA_W;
			const int near[4] = { x > 0 ? stack[k] - 1 : -1, x < GBA_W - 1 ? stack[k] + 1 : -1, y > 0 ? stack[k] - GBA_W : -1, y < GBA_H - 1 ? stack[k] + GBA_W : -1 };
			for (int d = 0; d < 4; ++d) {
				if (near[d] >= 0 && !seen[near[d]] && BLACK(near[d])) seen[near[d]] = 1, stack[n++] = near[d];
			}
		}
		for (int k = 0; n >= CARD_BLACK && k < n; ++k) seen[stack[k]] = 2;
	}
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		bool out = whole ? seen[i] == 2 : (hud.cardBest[i] & 0xFFFFFF) == clear || (hud.cardBest[i] & 0xFFFFFF) == 0x080008; /* (a state's, the split not on yet: HUD_CLEAR_555) */
		for (int dy = -1; whole && out && dy <= 1; ++dy) {
			for (int dx = -1; out && dx <= 1; ++dx) {
				const int x = i % GBA_W + dx, y = i / GBA_W + dy;
				if (x >= 0 && x < GBA_W && y >= 0 && y < GBA_H && !BLACK(y * GBA_W + x)) out = false;
			}
		}
		cardOver[i] = out ? 0 : hud.cardBest[i] | 0xFF000000;
	}
#undef BLACK
	hud.cardHave = true;
}

/* The backdrop on the canvas from still.src: cut, scaled or repeated, dimmed. In whole numbers (weights in 256ths): the
 * 3DS takes it as a race starts */
static void still_draw(const HudStill* st) {
	still.rows[0] = 0, still.rows[1] = GBA_H - 1;
	if (st->crop) {
#define EMPTY(y) (row_lit(&still.src[(y) * GBA_W]) < GBA_W / 4)
		while (still.rows[0] < GBA_H - 1 && EMPTY(still.rows[0])) ++still.rows[0];
		while (still.rows[1] > still.rows[0] && EMPTY(still.rows[1])) --still.rows[1];
#undef EMPTY
	}
	int pct = st->dim;
	if (st->dimDark) {
		int n = 0;
		for (int i = 0; i < GBA_W * GBA_H; ++i) n += (still.src[i] & 0xFFFFFF) != 0;
		if (n < GBA_W * GBA_H / 2) pct = st->dimDark;
	}
	const unsigned dim = (unsigned) (pct * 256 + 50) / 100;
	const bool crop = st->crop && still.rows[1] - still.rows[0] >= GBA_H / 4 && still.rows[1] - still.rows[0] < GBA_H - 4;
	const bool part = st->from.x1 > st->from.x0 || crop;
	int x0 = part && !crop ? st->from.x0 : 0, y0 = crop ? still.rows[0] : part ? st->from.y0 : 0;
	int w = part && !crop ? st->from.x1 - x0 + 1 : GBA_W, h = crop ? still.rows[1] - y0 + 1 : part ? st->from.y1 - y0 + 1 : GBA_H;
	if (still.bare) x0 = st->bareFrom.x0, y0 = st->bareFrom.y0, w = st->bareFrom.x1 - x0 + 1, h = st->bareFrom.y1 - y0 + 1;
	if (st->block.w) still_block(st, still.src, &x0, &y0), w = st->block.w, h = st->block.h;
	if (!part || st->tile) {
		for (int y = 0; y < GBA_H; ++y) {
			const uint32_t* row = &still.src[(y0 + y % h) * GBA_W + x0];
			uint32_t* o = &hud.hudBack[y * 2 * HUD_CW];
			for (int x = 0; x < GBA_W; ++x) o[x * 2] = o[x * 2 + 1] = still_px(row[x % w], dim, st->grey);
			memcpy(o + HUD_CW, o, HUD_CW * 4);
		}
	} else {
		/* (as many source pixels to a canvas one, in 65536ths, as covers it both ways; cut evenly) */
		const int step = S_MIN(w * 65536 / HUD_CW, h * 65536 / HUD_CH);
		const int ox = (w * 65536 - step * HUD_CW) / 2, oy = (h * 65536 - step * HUD_CH) / 2;
		for (int y = 0; y < HUD_CH; ++y) {
			int fy = S_CLAMP(oy + step * y + step / 2 - 32768, 0, (h - 1) * 65536);
			int sy = fy >> 16;
			unsigned wy = (unsigned) (fy >> 8) & 0xFF;
			const uint32_t* r0 = &still.src[(y0 + sy) * GBA_W + x0];
			const uint32_t* r1 = sy + 1 < h ? r0 + GBA_W : r0;
			for (int x = 0; x < HUD_CW; ++x) {
				int fx = S_CLAMP(ox + step * x + step / 2 - 32768, 0, (w - 1) * 65536);
				int sx = fx >> 16, sx1 = S_MIN(sx + 1, w - 1);
				unsigned wx = (unsigned) (fx >> 8) & 0xFF;
#define MIX(p, q, k) (((((p) & 0xFF00FFu) * (256u - (k)) + ((q) & 0xFF00FFu) * (k)) >> 8 & 0xFF00FFu) | \
	((((p) & 0x00FF00u) * (256u - (k)) + ((q) & 0x00FF00u) * (k)) >> 8 & 0x00FF00u))
				uint32_t a = MIX(r0[sx], r0[sx1], wx), b = MIX(r1[sx], r1[sx1], wx);
				hud.hudBack[y * HUD_CW + x] = still_px(MIX(a, b, wy), dim, st->grey);
#undef MIX
			}
		}
	}
	card_over_put();
	/* (hud.held.layers: what's kept of the game's other screen, over it) */
	if (hud.hudProf->hud.held.layers && hud.heldN > 0) {
		for (int y = 0; y < hud.heldN && hud.hudProf->hud.held.at + y < GBA_H; ++y) {
			for (int x = 0; x < GBA_W; ++x) {
				const uint32_t c = hud.heldPic[y * GBA_W + x];
				if (!(c >> 24)) continue;
				uint32_t* o = &hud.hudBack[(hud.hudProf->hud.held.at + y) * 2 * HUD_CW + x * 2];
				o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = c;
			}
		}
	}
	hud.hudBackValid = true;
	++hud.hudBackGen;
	bg_pal_levels(hud.hudPalRef);
}

/* The game fading its picture by BLDCNT right now */
static bool still_fading(void) {
	if (hud.hudProf && still_now()->plain) return false;
	uint16_t bld = emu_read16(sec.emu, 0x04000050);
	int eff = (bld >> 6) & 3;
	return eff >= 2 && (bld & 0x0F) && (emu_read16(sec.emu, 0x04000054) & 31);
}

/* The backdrop's pixel i, over the last place's while the one gives way to the other */
static inline uint32_t still_mixed(size_t i) {
	const uint32_t a = hud.hudBack[i];
	if (still.mix <= 0 || !still.prev) return a;
	const uint32_t b = still.prev[i], k = (uint32_t) still.mix * 16;
	return 0xFF000000u | ((((a & 0xFF00FFu) * (256 - k) + (b & 0xFF00FFu) * k) >> 8) & 0xFF00FFu) |
	       ((((a & 0x00FF00u) * (256 - k) + (b & 0x00FF00u) * k) >> 8) & 0x00FF00u);
}

/* Whether the take in still.cand is of the place still.src is: much the same colours in much the same amounts, however far
 * it has scrolled */
static bool still_alike(void) {
	if (hud.hudProf->hud.still.frame) {
		/* (a whole screen, whose view doesn't move: the same things in the same places. Two of Mario Pinball Land's
		 * lawns have the same colours) */
		int off = 0;
		for (int i = 0; i < GBA_W * GBA_H; ++i) {
			int d = 0;
			for (int sh = 0; sh < 24; sh += 8) d += abs((int) (still.src[i] >> sh & 0xFF) - (int) (still.cand[i] >> sh & 0xFF));
			off += d > 60;
		}
		return off < GBA_W * GBA_H / 8;
	}
	static int n[2][512];
	memset(n, 0, sizeof(n));
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		for (int k = 0; k < 2; ++k) {
			uint32_t c = k ? still.cand[i] : still.src[i];
			++n[k][(c >> 5 & 7) | (c >> 13 & 7) << 3 | (c >> 21 & 7) << 6];
		}
	}
	int same = 0;
	for (int i = 0; i < 512; ++i) same += S_MIN(n[0][i], n[1][i]);
	return same > GBA_W * GBA_H * 3 / 4;
}

static bool still_across(const int* across) {
	for (int i = 0; i < 8; ++i) {
		if (across[i] < GBA_W / 8 * GBA_H / 20) return false;
	}
	return true;
}

/* A take is in still.cand: kept once it's as bright as the one before (the place has faded in) */
static void still_look(const HudStill* st) {
	long luma = 0;
	int lit = 0, peak = 0;
	const uint32_t clear = emu_hud_clear();
	for (int y = 0; st->fill && y < GBA_H; ++y) {
		uint32_t* row = &still.cand[y * GBA_W];
		for (int x = 0; x < GBA_W; ++x) {
			if ((row[x] & 0xFFFFFF) != clear) continue;
			int e = x;
			while (e < GBA_W && (row[e] & 0xFFFFFF) == clear) ++e;
			if (x == 0 && e == GBA_W) break; /* (nothing drawn on the whole row) */
			const uint32_t a = x > 0 ? row[x - 1] : row[e], b = e < GBA_W ? row[e] : a;
			const unsigned n = (unsigned) (e - x + 1);
			for (unsigned k = 1; k < n; ++k) {
				uint32_t o = 0xFF000000u;
				for (int sh = 0; sh < 24; sh += 8) o |= ((((a >> sh) & 0xFF) * (n - k) + ((b >> sh) & 0xFF) * k) / n) << sh;
				row[x + (int) k - 1] = o;
			}
			x = e;
		}
	}
	int across[8] = { 0 };
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		uint32_t c = still.cand[i];
		if ((c & 0xFFFFFF) == clear) c = still.cand[i] = 0xFF000000;
		int l = (int) ((c & 0xFF) + ((c >> 8) & 0xFF) + ((c >> 16) & 0xFF));
		luma += l, lit += l > 0, peak = S_MAX(peak, l);
		across[i % GBA_W * 8 / GBA_W] += l > 0;
	}
	if (st->wide && still.phase != 3 && !still_across(across)) {
		if (st->orLayers && !(still_off(st) && hud.hudBackValid && !still.quick)) {
			/* (hud.still.orLayers: those looked at instead; not where its own are off and there's a backdrop already) */
			emu_hud_grab(sec.emu, st->orLayers, hud.hudGrab);
			emu_hud_grab_whole(sec.emu);
			still.phase = 3;
			return;
		}
		lit = 0;
	}
	const bool others = still.phase == 3 && still_off(st);
	still.phase = 0;
	luma /= GBA_W * GBA_H / 16; /* (16ths of a level, the three channels together) */
	const bool same = still.last >= 0 && labs(luma - still.last) <= S_MAX(8, luma / 64);
	const int all = still.rise ? second_fade_all() : -1;
	const bool rising = all >= 0 && all < 256;
	/* (the 3DS's takes are far apart: the last one as the place came up can be from well before it was all there) */
	const bool paler = emu_hud_every() > 1 && !rising && still.have && still.lit && still.tries <= 8 && peak > still.peak + still.peak / 32;
	const bool brighter = (paler && still.rise) || (still.last >= 0 && (rising ? luma > still.last : (st->anew && still.dimmed && luma > still.lit + still.lit / 32) || ((st->frame || st->anew) && luma > still.last + still.last / 8))); /* (still fading in) */
	still.last = luma;
	still.next = rising || (st->anew && brighter && still.quick) ? 2 : /* (the HUD's renderer draws the takes: its pieces need the frames between) */ ++still.tries > 20 ? 30 : 5;
	if (emu_hud_every() > 1) still.next = S_MAX(still.next, emu_hud_every() + 2); /* (the 3DS draws one picture in five: the HUD's between the takes) */
	still.held = same && !rising ? still.held + 1 : 0; /* (a fade by the palettes can take 4 frames a step) */
	/* (hud.still.anew: a state loaded in a race at speed never holds steady: the one put up at once is it) */
	const bool moving = st->anew && still.quick && hud.hudBackValid && still.have && still.tries > 12;
	/* (hud.still.once: the first with no fade on is the one, wherever the camera goes: a state loaded high in the air) */
	const bool good = (still.held >= 2 || moving || st->once) && !(still_fading() && still.tries < 40);
	/* (GEN-30: a wipe opening on another place; the last one's goes as soon as there's a picture of this one) */
	if (still.cut && hud.hudBackValid && lit >= GBA_W * GBA_H / 50 && !still_alike()) hud.hudBackValid = false, still.quick = true;
	still.cut = false;
	const bool other = hud.hudBackValid && still.have && !still.quick; /* (the place may have changed) */
	if (other && ((still.tries >= 12 && !good) || (good && still_alike()))) {
		/* (the same place after all, back from a pause; or nothing to take there, a signpost's board over a stage: the
		 * last one stays) */
		still.again = false, still.last = -1, still.tries = 0, still.sig = still_sig(st) ^ (still.others && still_off(st) ? STILL_OTHER : 0);
		if (good) bg_pal_levels(hud.hudPalRef);
		if (sec.debug) fprintf(stderr, "frame %llu: the backdrop kept\n", (unsigned long long) sec.frame);
		return;
	}
	if (lit < GBA_W * GBA_H / 50 || !(good || (still.quick && (!hud.hudBackValid || !still.have || brighter)))) return;
	const bool had = still.have; /* (hud.card: the card alone, on black, may be up already) */
	const bool dimmer = peak > still.peak + still.peak / 8; /* (its brightest dot was darker: taken as the game screen faded in) */
	still.wasDim = still.dimmed;
	still.have = true, still.again = !good, still.lit = luma, still.peak = peak, still.dimmed = still_fading() || second_place_rising();
	if (good) still.last = -1, still.tries = 0;
	/* (the one put up at once was much the same: it stays, not moved on by a few frames' scrolling) */
	const bool stays = good && still.quick && !still.rise && hud.hudBackValid && had && (moving || (!dimmer && still_alike()));
	if (good) still.rise = false;
	if (good) still.quick = false;
	if (stays && !paler && !(st->anew && still.wasDim && brighter)) {
		bg_pal_levels(hud.hudPalRef);
		return;
	}
	uint32_t* t = still.src;
	still.src = still.cand, still.cand = t;
	if (hud.hudProf->hud.fadeLitHud) {
		still.taken = still.dawn && still.drawn > 0 && still.drawn < 256 ? still.drawn : 0;
	}
	still.others = others;
	still.sig = still_sig(st) ^ (others ? STILL_OTHER : 0);
	if ((other || (!had && hud.hudBackValid)) && still.prev) memcpy(still.prev, hud.hudBack, sizeof(hud.hudBack)), still.mix = 16; /* (over the last place's) */
	still.riseAt = rising ? second_fade_step_at() : 31;
	still_draw(st);
	if (sec.debug) fprintf(stderr, "frame %llu: backdrop taken (brightness %ld%s)\n", (unsigned long long) sec.frame, luma / 16, good ? "" : ", for now");
}

/* This frame's picture of the layers asked for is in hud.hudGrab */
static void still_grabbed(const HudStill* st) {
	if (still.phase == 1) {
		memcpy(still.cand, hud.hudGrab, sizeof(hud.hudGrab));
		if (st->over) {
			emu_hud_grab(sec.emu, st->over, hud.hudGrab);
			emu_hud_grab_whole(sec.emu);
			still.phase = 2;
			return;
		}
	} else if (still.phase == 2) {
		const uint32_t clear = emu_hud_clear();
		for (int i = 0; i < GBA_W * S_MIN(st->overRows, GBA_H); ++i) {
			if ((hud.hudGrab[i] & 0xFFFFFF) != clear) still.cand[i] = hud.hudGrab[i];
		}
	} else if (still.phase == 3) {
		memcpy(still.cand, hud.hudGrab, sizeof(hud.hudGrab));
		for (int i = 0; i < GBA_W * hud.hudProf->hud.rows; ++i) still.cand[i] = 0xFF000000;
	} else {
		return;
	}
	if (still.phase != 3) still.phase = 0;
	still_look(st);
}

/* Once a frame while the HUD is on the second screen (held: a pause or the like, whose picture stays) */
/* hud.fadeAll, between two takes as a place fades in: the game lets no colour over the step it's at, so what's at the step
 * the take was at moves on with it, and the rest is as it will be */
static void still_rise(const HudStill* st) {
	const uint32_t to = (uint32_t) second_fade_step_at(), at = (uint32_t) still.riseAt;
	if (!hud.hudBackValid || to <= at) return;
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		uint32_t c = still.src[i], o = 0xFF000000u;
		for (int sh = 0; sh < 24; sh += 8) {
			uint32_t v = c >> sh & 0xFF;
			if (v >> 3 >= at) v = to << 3 | (v & 7 ? to >> 2 : 0);
			o |= v << sh;
		}
		still.src[i] = o;
	}
	still.riseAt = (int) to;
	still_draw(st);
}

static bool oam_rule_shown(const SpriteRule* r);

/* A HUD that comes on while the game's whole screen fades in (hud.fadeWhole): its backdrop is taken without the fade, so it
 * can be up before there's anything to see, not as the fade ends. Not where a take has the fade in it (the 3DS) */
static bool still_early(void) {
	return hud.hudProf->hud.fadeWhole && hud.hudProf->hud.still.once && hud.hudAlt && !hud.hudShown && emu_hud_grab_plain(sec.emu);
}

/* The priority of the hindmost of these layers */
static int still_prio(unsigned layers) {
	int low = 0;
	for (int i = 0; i < 4; ++i) {
		if (layers >> i & 1) low = S_MAX(low, emu_read16(sec.emu, 0x04000008 + i * 2) & 3);
	}
	return low;
}

/* hud.still.back's layers that are behind hud.still.layers now */
static unsigned still_behind(const HudStill* st) {
	unsigned m = 0;
	for (int i = 0; i < 4; ++i) {
		if ((st->back >> i & 1) && still_prio(1u << i) >= still_prio(st->layers)) m |= 1u << i;
	}
	return m;
}

/* hud.still.pale: one colour all over, not just one shade */
static bool screen_one_colour(void) {
	int off = 0;
	const uint32_t mid = emu_pixel_n(sec.emu, GBA_W * GBA_H / 2 + GBA_W / 2);
	for (int i = 0; i < GBA_W * GBA_H; i += 7) off += ((emu_pixel_n(sec.emu, i) ^ mid) & 0xFFFFFF) != 0;
	return off < GBA_W * GBA_H / 7 / 50;
}

static void still_step(const HudStill* st, bool held) {
	if (!still.src) return;
	const bool early = still_early();
	if (early) held = false;
	if (st->title) {
		/* (made with the logo, which may come some seconds after a first start) */
		if (still.have || (still.next > 0 && --still.next > 0)) return;
		char logo[1024];
		logo_cache_path(sec.cfg->stateDir, sec.emu->gameCode, sec.emu->romCrc, sec.emu->fileCrc, logo, sizeof(logo));
		still.next = 30;
		if (!logo_back_load(logo, still.src)) return;
		still.have = true;
		still_draw(st);
		return;
	}
	/* (hud.fadeAll: on as the game fades in, from the map: no backdrop of the last level's, this one's taken over and over as
	 * it comes up) */
	const int all = second_fade_all();
	if (hud.hudFrames <= 1 && all >= 0 && all < 256) {
		still.rise = still.again = still.quick = true, still.cut = false, still.last = -1, still.tries = still.next = 0;
		hud.hudBackValid = false;
	}
	if (still.rise && all >= 0) still_rise(st);
	/* (as it comes up from black the game screen is one shade at first) */
	const bool blank = !early && (st->pale ? screen_one_colour() : frame_is_flat(sec.emu, NULL)) && wipe.phase != 1 && !(still.rise && all > 0);
	if (blank) {
		if (++still.blank == 3) still.look = true;
		return;
	}
	still.blank = 0;
	if (held) return;
	/* (hud.mapSeeThrough: a new one only as the map's own is taken, not with every view of the game screen between) */
	if (hud.hudProf->hud.mapSeeThrough && still.have && !still.phase && hud.hudBackValid && !memprobes_match(hud.hudProf->live, (int) (sizeof(hud.hudProf->live) / sizeof(hud.hudProf->live[0])), sec.emu)) return;
	const bool none = st->noneIf[0].addr && memprobes_match(st->noneIf, 1, sec.emu);
	if (none != still.none) {
		/* (the last place's goes at once: this one may have nothing but black) */
		still.none = none;
		if (none && hud.hudBackValid) {
			if (sec.debug) fprintf(stderr, "frame %llu: no scenery here: the backdrop goes\n", (unsigned long long) sec.frame);
			hud.hudBackValid = still.have = still.again = still.rise = false;
			hud_canvas_whole();
		}
		still.left = !none && still.have;
		if (!still.have) still.quick = true, still.phase = 0, still.last = -1, still.tries = still.next = 0;
	}
	if (still.have && !still.again && (still.look || st->place[0].addr) && !still.phase) {
		still.look = false;
		uint32_t sig = still_sig(st);
		if (still_moved(st, sig)) {
			still.again = true, still.quick = false, still.last = -1, still.tries = 0, still.next = 0;
			still.cut = st->frame || (wipe.phase == 1 && wipe.way < 0); /* (a whole screen's rooms: black in between) */
			still.box[0] = GBA_W, still.box[1] = GBA_H, still.box[2] = still.box[3] = -1;
			if (sec.debug) fprintf(stderr, "frame %llu: another place, maybe: the backdrop looked at again\n", (unsigned long long) sec.frame);
			if (none && hud.hudBackValid) { /* (it may have none) */
				hud.hudBackValid = still.have = still.again = false, still.quick = true;
				hud_canvas_whole();
			}
		}
	}
	if ((still.have && !still.again && !still.left) || still.phase || hud.hudFrames < 2) return;
	if (still.next > 0 && --still.next > 0) return;
	if (st->when[0].addr && !memprobes_match(st->when, 2, sec.emu)) return;
	if (still.left) {
		/* (out of a place without scenery, into one whose own can be taken: that one's picture isn't this place's) */
		still.left = hud.hudBackValid = still.have = still.again = false, still.quick = true, still.last = -1, still.tries = 0;
		hud_canvas_whole();
	}
	if (st->frame) {
		if (wipe.phase) return; /* (it would have the wipe in it) */
		still.bare = rule_count(&st->bare, 1) && oam_rule_shown(&st->bare);
		if (still.bare) emu_layers(sec.emu, 0x10);
		snapshot_hiding_sprites(st->hide, rule_count(st->hide, 4), hud.hudObjs, rule_count(hud.hudObjs, 12), still.cand);
		if (still.bare) emu_layers(sec.emu, 0x1F);
		still_look(st);
		return;
	}
	/* (not a layer the game blends into the scene: alone it's far brighter, the clouds at a Ghost House's door) */
	const uint16_t blend = emu_read16(sec.emu, 0x04000050);
	if (none && st->orLayers && still_prio(st->orLayers) == 3 && !((blend >> 6 & 3) == 1 && (blend & st->orLayers))) {
		emu_hud_grab(sec.emu, st->orLayers, hud.hudGrab);
		emu_hud_grab_whole(sec.emu);
		still.phase = 3;
		return;
	}
	const unsigned own = st->offIf.addr && memprobes_match(&st->offIf, 1, sec.emu) ? st->layers & ~st->off : st->layers;
	emu_hud_grab(sec.emu, none ? 0 : own | still_behind(st), hud.hudGrab);
	emu_hud_grab_whole(sec.emu);
	if (st->sky) emu_hud_grab_sky(sec.emu);
	if (early || st->plain) emu_hud_grab_plain(sec.emu);
	still.phase = 1;
}

const uint32_t* hud_still_picture(uint32_t* sig) {
	*sig = still.sig;
	return hud.hudProf && !hud.hudProf->hud.still.title && still.have && !still.again && hud.hudBackValid ? still.src : NULL;
}

/* a state's card (second_state_load): this act's own, kept as its HUD comes on */
void hud_card_loaded(void) {
	card_backdrop();
	still.loaded = true;
}

void hud_still_loaded(const void* px, uint32_t sig) {
	if (!still.src || !hud.hudProf || hud.hudProf->hud.still.title) return;
	memcpy(still.src, px, (size_t) GBA_W * GBA_H * 4);
	still.loaded = true;
	still.sig = sig, still.have = true, still.again = still.quick = false, still.look = true, still.phase = 0;
	hud.hudFadeEff = 0, hud.hudFadeIn = 0;
	still_draw(still_now());
}

/* hud.scene.layers: the scene's own backdrop, from the layers just grabbed; asked for again till it's no brighter (it
 * may be fading in) */
static long sceneLit;
static void scene_backdrop(int dim) {
	const uint32_t clear = emu_hud_clear();
	long lit = 0;
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		const uint32_t c = hud.hudGrab[i];
		if ((c & 0xFFFFFF) == clear) hud.hudGrab[i] = 0xFF000000;
		else lit += (c & 0xFF) + (c >> 8 & 0xFF) + (c >> 16 & 0xFF);
	}
	if (lit <= sceneLit + sceneLit / 100) return;
	sceneLit = lit;
	hud.hudRegrab = hud.hudFrames + 6;
	for (int y = 0; y < HUD_CH; ++y) {
		for (int x = 0; x < HUD_CW; ++x) hud.hudBack[y * HUD_CW + x] = still_px(hud.hudGrab[y / 2 * GBA_W + x / 2], (unsigned) dim * 256 / 100, false);
	}
	hud.hudBackValid = true, hud.hudFadeIn = 0;
	++hud.hudBackGen;
	bg_pal_levels(hud.hudPalRef);
}

/* The scene's backdrop (Mario Kart's podium): black (GEN-1; until v1.4.11
 * dark grey). (Until v1.3.2's
 * later test builds the logo was behind it, as large as fitted and
 * dimmed; at its own size, as GEN-1 has it, it's right behind the place
 * and the cup table, and they can't be read over it.) */
static void hud_make_logo_back(void) {
	hud.hudLogoDone = true;
	++hud.hudLogoBackGen;
	for (int i = 0; i < HUD_CW * HUD_CH; ++i) hud.hudLogoBack[i] = SCREEN_LIVE;
}

/* hud.bgLive: the level's own background behind the HUD, and the idle picture
 * fading into it (hud.kbgT, hud.kbgLogoDone) */
#define KBG_FULL 256
#define KBG_GRACE 8 /* the game drops the HUD for a few frames between one course and the next: no fade for that */
typedef struct {
	uint32_t px[GBA_W * GBA_H]; /* emu_hud_bg's layer as drawn */
	uint32_t logoP[HUD_CW * HUD_CH]; /* the logo over black (its colour times its alpha) */
	uint8_t logoA[HUD_CW * HUD_CH];
	uint32_t idle[HUD_CW * HUD_CH]; /* the idle picture: the logo at half strength on the idle grey */
	uint32_t live[HUD_CW * HUD_CH]; /* the last live picture, held while it fades out */
	uint32_t keep[GBA_W * GBA_H]; /* the last scenery drawn, held while the game has none (a level restarting) */
	bool keepOk;
	int up; /* how much of the scenery shows, eased in and out as the game loses and regains it */
	int gone; /* frames the HUD has been off while the picture is held */
	uint32_t cacheLayer[GBA_W * GBA_H], cache[HUD_CW * HUD_CH]; /* kbg_base's last picture, and what it drew */
	int cacheGain; /* its dimming (-1: none kept) */
} Kbg;
static Kbg* kbgp; /* (3 MB: made by hud_setup only for a profile with hud.bgLive) */
#define kbg (*kbgp)

static void kbg_make_logo(void) {
	hud.kbgLogoDone = true;
	kbg.cacheGain = -1;
	const typeof(hud.hudProf->hud)* h = &hud.hudProf->hud;
	int top = h->logoTop ? h->logoTop * 2 : h->rows * 2;
	static uint32_t white[HUD_CW * HUD_CH];
	for (int i = 0; i < HUD_CW * HUD_CH; ++i) kbg.logoP[i] = 0xFF000000, white[i] = 0xFFFFFFFF, kbg.idle[i] = second_idle_back();
	int num = h->logoScale.den ? h->logoScale.num : 1, den = h->logoScale.den ? h->logoScale.den : 1;
	logo_draw_scaled(kbg.logoP, HUD_CW, HUD_CH, HUD_CW / GBA_W, top, 255, num, den);
	logo_draw_scaled(white, HUD_CW, HUD_CH, HUD_CW / GBA_W, top, 255, num, den);
	logo_draw_scaled(kbg.idle, HUD_CW, HUD_CH, HUD_CW / GBA_W, top, LOGO_IDLE, num, den);
	/* (over white a pixel is 255 less its alpha lighter than over black) */
	for (int i = 0; i < HUD_CW * HUD_CH; ++i) kbg.logoA[i] = (uint8_t) (255 - (((white[i] >> 8) & 0xFF) - ((kbg.logoP[i] >> 8) & 0xFF)));
}

/* The live picture's base: the still scenery dimmed, 2x, with the logo at full strength over it */
static void kbg_base(uint32_t* out) {
	const typeof(hud.hudProf->hud.bgLive)* bl = &hud.hudProf->hud.bgLive;
	static uint32_t layer[GBA_W * GBA_H];
	uint32_t clear = emu_hud_clear(), backdrop = emu_backdrop();
	/* (its see-through pixels the game's backdrop) */
	for (int i = 0; i < GBA_W * GBA_H; ++i) layer[i] = (kbg.px[i] & 0xFFFFFF) == clear ? backdrop | 0xFF000000 : kbg.px[i];
	/* (else nothing is picked: the layer is empty, cut or still being loaded, a level restarting) */
	bool up = emu_hud_bg_still() >= 0;
	if (up) memcpy(kbg.keep, layer, sizeof(kbg.keep)), kbg.keepOk = true;
	else if (kbg.keepOk) memcpy(layer, kbg.keep, sizeof(layer));
	if (hud.kbgT >= KBG_FULL) { /* (while it fades in or out, that is the only ease) */
		if (up) kbg.up = S_MIN(KBG_FULL, kbg.up + (KBG_FULL + bl->fadeIn - 1) / bl->fadeIn);
		else kbg.up = S_MAX(0, kbg.up - (KBG_FULL + bl->fadeOut - 1) / bl->fadeOut);
	}
	int gain = bl->dim * (kbg.up * kbg.up * (768 - 2 * kbg.up) >> 16); /* smoothstep, 0..256 */
	/* (a still picture is dimmed and put under the logo once, then copied until it or its ease changes) */
	if (gain == kbg.cacheGain && !memcmp(layer, kbg.cacheLayer, sizeof(kbg.cacheLayer))) {
		memcpy(out, kbg.cache, sizeof(kbg.cache));
		return;
	}
	for (int y = 0; y < GBA_H; ++y) {
		for (int x = 0; x < GBA_W; ++x) {
			uint32_t c = layer[y * GBA_W + x], d = 0xFF000000;
			for (int k = 0; k < 24; k += 8) d |= (uint32_t) (((c >> k) & 0xFF) * gain + 12800) / 25600 << k;
			uint32_t* o = &out[y * 2 * HUD_CW + x * 2];
			o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = d;
		}
	}
	for (int i = 0; i < HUD_CW * HUD_CH; ++i) {
		int a = kbg.logoA[i];
		if (!a) continue;
		uint32_t o = 0xFF000000;
		for (int k = 0; k < 24; k += 8) o |= (uint32_t) S_MIN(255, (int) ((out[i] >> k) & 0xFF) * (255 - a) / 255 + (int) ((kbg.logoP[i] >> k) & 0xFF)) << k;
		out[i] = o;
	}
	memcpy(kbg.cacheLayer, layer, sizeof(kbg.cacheLayer));
	memcpy(kbg.cache, out, sizeof(kbg.cache));
	kbg.cacheGain = gain;
}

/* Whether the game has begun to bring the HUD in. As a level opens its layers
 * still hold the starfield or nothing for a few frames, so the fade waits for
 * the HUD's first pieces, which come as the game's own picture opens. */
static bool kbg_ready(void) {
	if (emu_hud_bg_still() < 0) return false; /* (nothing picked yet: no flat picture first) */
	uint32_t clear = emu_hud_clear();
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		if ((hud.hudPx[i] & 0xFFFFFF) != clear) return true;
	}
	return false;
}

/* dst = the idle picture and live crossfaded, t of KBG_FULL in (eased) */
static void kbg_blend(uint32_t* dst, int t) {
	int w = t * t * (768 - 2 * t) >> 16; /* smoothstep, 0..256 */
	for (int i = 0; i < HUD_CW * HUD_CH; ++i) {
		uint32_t o = 0xFF000000;
		for (int k = 0; k < 24; k += 8) {
			int a = (kbg.idle[i] >> k) & 0xFF, b = (kbg.live[i] >> k) & 0xFF;
			o |= (uint32_t) (a + (((b - a) * w + 128) >> 8)) << k;
		}
		dst[i] = o;
	}
}

/* Profile hud.logoBelow: the logo as on any other second screen (GEN-1),
 * centred, kept below the HUD's rows. */
static void hud_make_logo_below(void) {
	hud.hudLogoBelowDone = true;
	++hud.hudLogoBelowGen;
	for (int i = 0; i < HUD_CW * HUD_CH; ++i) hud.hudLogoBelow[i] = SCREEN_LIVE; /* (under the HUD: GEN-1) */
	const typeof(hud.hudProf->hud.held)* hp = &hud.hudProf->hud.held;
	if (hp->y1 && hud.heldN > 0) {
		/* (hud.held: the kept picture instead of the logo, at its own size) */
		for (int y = 0; y < hud.heldN && hp->at + y < GBA_H; ++y) {
			for (int x = 0; x < GBA_W; ++x) {
				uint32_t* o = &hud.hudLogoBelow[(hp->at + y) * 2 * HUD_CW + x * 2];
				o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = hud.heldPic[y * GBA_W + x] | 0xFF000000;
			}
		}
		/* (hud.held.over: the number from the capture over its own) */
		const typeof(hp->over)* ov = &hp->over;
		if (ov->x1 && hud.heldNumW > 0) {
			uint32_t fill = 0xFF000000 | (ov->fill >> 16 & 0xFF) | (ov->fill & 0xFF00) | (ov->fill & 0xFF) << 16;
			uint32_t key = (ov->key >> 16 & 0xFF) | (ov->key & 0xFF00) | (ov->key & 0xFF) << 16;
			for (int gy = ov->y0; gy <= ov->y1; ++gy) {
				for (int gx = ov->x0; gx <= ov->x1; ++gx) {
					int y = gy - hp->y0 + hp->at;
					if (gy < hp->y0 || y < 0 || y >= GBA_H || gx < 0 || gx >= GBA_W) continue;
					uint32_t c = fill;
					int sx = gx - (ov->x1 - hud.heldNumW + 1), sy = gy - ov->y0;
					if (sx >= 0 && sx < hud.heldNumW && sy >= 0 && sy < hud.heldNumH && (hud.heldNum[sy * hud.heldNumW + sx] & 0xFFFFFF) != key)
						c = hud.heldNum[sy * hud.heldNumW + sx] | 0xFF000000;
					uint32_t* o = &hud.hudLogoBelow[y * 2 * HUD_CW + gx * 2];
					o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = c;
				}
			}
		}
		return;
	}
	int top = 0; /* below the HUD: its lowest row on the canvas */
	for (int m = 0; m < HUD_MOVES; ++m) {
		const HudMove* mv = &hud.hudProf->hud.moves[m];
		if (mv->toGame && !mv->how && !mv->vhow && mv->x0 == 0 && mv->x1 >= GBA_W - 1 && mv->y0 > 0) top = mv->y0 * 2;
	}
	if (hud.hudProf->hud.rows) top = hud.hudProf->hud.rows * 2;
	if (hud.hudProf->hud.logoTop) top = hud.hudProf->hud.logoTop * 2;
	if (hud.hudProf->hud.mapTitleRows && hud.mapTitleN) top += (hud.mapTitleN + 2) * 2; /* (and the level's name above it) */
	const typeof(hud.hudProf->hud.logoScale)* sc = &hud.hudProf->hud.logoScale;
	/* (hud.logoAbove: in the rows above that one instead, a HUD below it; from logoTop's row, or the top) */
	int above = hud.hudProf->hud.logoAbove;
	if (above > 0) top = hud.hudProf->hud.logoTop * 2;
	int lch = above > 0 ? S_MIN(above * 2, HUD_CH) : HUD_CH, left = above > 0 ? hud.hudProf->hud.logoLeft : 0;
	if (left > 0) {
		/* (hud.logoLeft: drawn centred on a clear canvas, then moved so its left edge is that far in) */
		uint32_t* tmp = calloc((size_t) HUD_CW * lch, sizeof(uint32_t));
		if (tmp) {
			logo_draw_scaled(tmp, HUD_CW, lch, HUD_CW / GBA_W, top, 255, sc->den ? sc->num : 1, sc->den ? sc->den : 1);
			int x0 = HUD_CW;
			for (int i = 0; i < HUD_CW * lch; ++i)
				if (tmp[i] >> 24) x0 = S_MIN(x0, i % HUD_CW);
			int dx = left * 2 - x0;
			for (int y = 0; x0 < HUD_CW && y < lch; ++y) {
				for (int x = 0; x < HUD_CW; ++x) {
					uint32_t c = tmp[y * HUD_CW + x];
					int nx = x + dx;
					if ((c >> 24) && nx >= 0 && nx < HUD_CW) hud.hudLogoBelow[y * HUD_CW + nx] = c;
				}
			}
			free(tmp);
		}
	} else {
		logo_draw_scaled(hud.hudLogoBelow, HUD_CW, lch, HUD_CW / GBA_W, top, 255, sc->den ? sc->num : 1,
		                 sc->den ? sc->den : 1);
	}
}

static int rule_count(const SpriteRule* r, int max) {
	int n = 0;
	while (n < max && (r[n].x1 || r[n].tileMax)) ++n;
	return n;
}

/* A sprite with this tile (the 1D character number) is shown */
static bool oam_has_tile(int tile) {
	for (int i = 0; i < 128; ++i) {
		uint16_t a0 = emu_read16(sec.emu, 0x07000000 + i * 8);
		if ((a0 & 0x300) == 0x200) continue; /* hidden */
		if ((emu_read16(sec.emu, 0x07000004 + i * 8) & 0x3FF) == tile) return true;
	}
	return false;
}

/* A sprite with a tile from tile to tileMax (0: tile alone) in this
 * palette is shown */
static bool oam_has_tile_pal(int tile, int tileMax, int pal, int prio1) {
	if (tileMax < tile) tileMax = tile;
	for (int i = 0; i < 128; ++i) {
		uint16_t a0 = emu_read16(sec.emu, 0x07000000 + i * 8);
		if ((a0 & 0x300) == 0x200) continue;
		uint16_t a2 = emu_read16(sec.emu, 0x07000004 + i * 8);
		if ((a2 & 0x3FF) >= tile && (a2 & 0x3FF) <= tileMax && a2 >> 12 == pal
		    && (!prio1 || ((a2 >> 10) & 3) == prio1 - 1)) return true;
	}
	return false;
}

/* A sprite's attributes (a0-a2) match r: shown, in r's box, tiles, priority, palettes, shapes and modes (not the
 * sprite window; `tagged` isn't read) */
static bool oam_rule_match(const SpriteRule* r, uint16_t a0, uint16_t a1, uint16_t a2) {
	if ((a0 & 0x300) == 0x200 || a0 >> 14 == 3 || ((a0 >> 10) & 3) == 2) return false;
	int x = (int) ((uint32_t) a1 << 23) >> 23, y = a0 & 0xFF, tile = a2 & 0x3FF, prio = (a2 >> 10) & 3, pal = a2 >> 12;
	if (y >= 160) y -= 256;
	return !(x < r->x0 || x > r->x1 || y < r->y0 || y > r->y1 || tile < r->tileMin || tile > r->tileMax ||
	         (r->prio >= 0 && prio != r->prio) || (r->palMask && !(r->palMask >> pal & 1)) ||
	         (r->shapes && !(r->shapes >> ((a0 >> 14) * 4 + (a1 >> 14)) & 1)) ||
	         (r->modes && !(r->modes >> ((a0 >> 10) & 3) & 1)) ||
	         (r->plain && (a0 & 0x100)));
}

/* A shown sprite matching r's box, tiles, priority, palettes, shapes and modes (not the sprite window; `tagged` isn't
 * read); with box, the union of their boxes (x0, y0, x1, y1), double-size affine ones doubled */
static bool oam_rule_box(const SpriteRule* r, int box[4]) {
	static const uint8_t dim[3][4][2] = { { { 8, 8 }, { 16, 16 }, { 32, 32 }, { 64, 64 } },
	                                      { { 16, 8 }, { 32, 8 }, { 32, 16 }, { 64, 32 } },
	                                      { { 8, 16 }, { 8, 32 }, { 16, 32 }, { 32, 64 } } };
	bool any = false;
	for (int i = 0; i < 128; ++i) {
		uint16_t a0 = emu_read16(sec.emu, 0x07000000 + i * 8), a1 = emu_read16(sec.emu, 0x07000002 + i * 8);
		uint16_t a2 = emu_read16(sec.emu, 0x07000004 + i * 8);
		if (!oam_rule_match(r, a0, a1, a2)) continue;
		if (!box) return true;
		int x = (int) ((uint32_t) a1 << 23) >> 23, y = a0 & 0xFF;
		if (y >= 160) y -= 256;
		int w = dim[a0 >> 14][a1 >> 14][0], h = dim[a0 >> 14][a1 >> 14][1];
		if ((a0 & 0x300) == 0x300) w *= 2, h *= 2;
		if (!any) box[0] = x, box[1] = y, box[2] = x + w - 1, box[3] = y + h - 1;
		else box[0] = S_MIN(box[0], x), box[1] = S_MIN(box[1], y),
		     box[2] = S_MAX(box[2], x + w - 1), box[3] = S_MAX(box[3], y + h - 1);
		any = true;
	}
	return any;
}
static bool oam_rule_shown(const SpriteRule* r) {
	return oam_rule_box(r, NULL);
}

/* Text BG `bg`'s pixels in x0-x1, y0-y1 from its own map and tiles, scrolled (windows and mosaic aside): how many
 * are see-through, and with out, each one's palette entry (GBA_W wide, 0 see-through); -1: not a text BG */
static int bg_pixels(int bg, int x0, int y0, int x1, int y1, uint8_t* out) {
	Emu* e = sec.emu;
	const uint8_t* vram = (const uint8_t*) emu_vram(e);
	if (!vram) return -1;
	uint16_t cnt = emu_read16(e, 0x04000008 + bg * 2);
	int hofs = emu_read16(e, 0x04000010 + bg * 4) & 0x1FF, vofs = emu_read16(e, 0x04000012 + bg * 4) & 0x1FF;
	int wide = (cnt >> 14) & 1, tall = cnt >> 15, sb = (cnt >> 8) & 0x1F;
	uint32_t chars = ((cnt >> 2) & 3) * 0x4000;
	bool bpp8 = cnt & 0x80;
	int mode = emu_read16(e, 0x04000000) & 7;
	if (mode > 1 || (mode == 1 && bg == 2)) return -1;
	int n = 0;
	x0 = S_MAX(x0, 0), x1 = S_MIN(x1, GBA_W - 1);
	y0 = S_MAX(y0, 0), y1 = S_MIN(y1, GBA_H - 1);
	for (int y = y0; y <= y1; ++y) {
		int sy = (y + vofs) & (tall ? 511 : 255);
		for (int x = x0; x <= x1; ++x) {
			int sx = (x + hofs) & (wide ? 511 : 255);
			int block = sb + (sx >> 8) + ((sy >> 8) << wide);
			uint16_t m = ((const uint16_t*) vram)[(block * 0x400 + ((sy & 255) >> 3) * 32 + ((sx & 255) >> 3)) & 0x7FFF];
			int px = (m & 0x400) ? 7 - (sx & 7) : sx & 7, py = (m & 0x800) ? 7 - (sy & 7) : sy & 7;
			uint32_t a = chars + (m & 0x3FF) * (bpp8 ? 64 : 32) + py * (bpp8 ? 8 : 4) + (bpp8 ? px : px >> 1);
			/* (BG tiles past BG VRAM aren't drawn) */
			int v = a >= 0x10000 ? 0 : bpp8 ? vram[a] : (px & 1) ? vram[a] >> 4 : vram[a] & 15;
			n += !v;
			if (out) out[y * GBA_W + x] = v && !bpp8 ? (m >> 12) << 4 | v : v;
		}
	}
	return n;
}

/* hud.card: this frame's card (hudPx) as a take: kept if its name (dark
 * pixels on rows y0..y1) is clear of both edges and nearer the centre
 * than the best so far (hud.cardScore: how far off the centre). */
static void card_take(void) {
	const typeof(hud.hudProf->hud.card)* c = &hud.hudProf->hud.card;
	uint32_t clear = emu_hud_clear();
	/* (the band across the whole screen: it slides in and off, and its name with it) */
	const uint32_t* band = &hud.hudPx[S_MAX(c->y0, 0) * GBA_W];
	for (int x = 0; x < GBA_W; ++x) {
		if ((band[x] & 0xFFFFFF) == clear) return;
	}
	int lo = GBA_W, hi = -1;
	for (int y = S_MAX(c->y0, 0); y <= S_MIN(c->y1, GBA_H - 1); ++y) {
		for (int x = 0; x < GBA_W; ++x) {
			uint32_t p = hud.hudPx[y * GBA_W + x];
			if ((p & 0xFFFFFF) == clear) continue;
			int luma = (p & 0xFF) + ((p >> 8) & 0xFF) + ((p >> 16) & 0xFF);
			if (luma < 3 * 96) lo = S_MIN(lo, x), hi = S_MAX(hi, x);
		}
	}
	/* (ten pixels clear: more than the gap between two words, so the name isn't cut between them) */
	if (hi < 0 || lo < 10 || hi > GBA_W - 11) return;
	int off = abs(lo - (GBA_W - 1 - hi));
	if (hud.cardScore < 0 || off < hud.cardScore) {
		hud.cardScore = off;
		memcpy(hud.cardBest, hud.hudPx, sizeof(hud.cardBest));
	}
}
/* hud.card.side: this frame's side part (hudPx) as its take: kept if
 * what's dark in it is clear of its top and bottom and nearer the centre
 * than the best so far. True if it was kept. */
static bool side_take(void) {
	const int* r = hud.hudProf->hud.card.side;
	uint32_t clear = emu_hud_clear();
	int top = -1, bot = -1;
	/* (the stripe itself isn't its lettering, dark as Sonic's blue is) */
	const uint32_t stripe = hud.hudPx[S_MAX(r[1], 0) * GBA_W + 2] & 0xFFFFFF;
	for (int y = S_MAX(r[1], 0); y <= S_MIN(r[3], GBA_H - 1); ++y) {
		for (int x = S_MAX(r[0], 0); x <= S_MIN(r[2], GBA_W - 1); ++x) {
			uint32_t p = hud.hudPx[y * GBA_W + x];
			if ((p & 0xFFFFFF) == clear || (p & 0xFFFFFF) == stripe) continue;
			int luma = (p & 0xFF) + ((p >> 8) & 0xFF) + ((p >> 16) & 0xFF);
			if (luma < 3 * 96) {
				if (top < 0) top = y;
				bot = y;
				break;
			}
		}
	}
	if (top < 0 || top < r[1] + 2 || bot > r[3] - 2) return false;
	int off = abs((top - r[1]) - (r[3] - bot));
	if (hud.sideScore >= 0 && off >= hud.sideScore) return false;
	hud.sideScore = off;
	memcpy(hud.sideBest, hud.hudPx, sizeof(hud.sideBest));
	if (sec.debug) fprintf(stderr, "frame %llu: title card's side part taken (rows %d-%d, %d off centre)\n", (unsigned long long) sec.frame, top, bot, off);
	return true;
}

/* Both of the card's names have been seen whole: a card skipped before that isn't kept (SA-2) */
static bool card_whole(void) {
	const typeof(hud.hudProf->hud.card)* c = &hud.hudProf->hud.card;
	return c->side[2] <= c->side[0] || hud.sideScore >= 0;
}

/* hud.card: the best take as the backdrop (at its own size, black where
 * the card has nothing), with the side part's best take over it */
void card_backdrop(void) {
	uint32_t clear = emu_hud_clear();
	const int* r = hud.hudProf->hud.card.side;
	if (hud.sideScore >= 0) {
		for (int y = S_MAX(r[1], 0); y <= S_MIN(r[3], GBA_H - 1); ++y) {
			for (int x = S_MAX(r[0], 0); x <= S_MIN(r[2], GBA_W - 1); ++x) hud.cardBest[y * GBA_W + x] = hud.sideBest[y * GBA_W + x];
		}
	}
	const HudStill* st = &hud.hudProf->hud.still;
	if (st->dim) {
		/* (over the game's own backdrop, or black till there is one) */
		card_over_make(hud.hudProf->hud.card.whole, clear);
		if (still.src && still.have) {
			still_draw(st);
		} else {
			for (int i = 0; i < HUD_CW * HUD_CH; ++i) hud.hudBack[i] = SCREEN_LIVE;
			card_over_put();
		}
	}
	for (int y = 0; !st->dim && y < GBA_H; ++y) {
		for (int x = 0; x < GBA_W; ++x) {
			uint32_t c = hud.cardBest[y * GBA_W + x];
			c = (c & 0xFFFFFF) == clear && !hud.hudProf->hud.card.whole ? 0xFF000000 : c | 0xFF000000;
			uint32_t* o = &hud.hudBack[y * 2 * HUD_CW + x * 2];
			o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = c;
		}
	}
	++hud.hudBackGen;
	hud.hudBackValid = true;
	hud.hudFadeIn = 0;
	bg_pal_levels(hud.hudPalRef);
	if (sec.debug) fprintf(stderr, "frame %llu: title card taken (%d pixels off centre)\n", (unsigned long long) sec.frame, hud.cardScore);
}

/* hud.card: no card taken yet: the logo, below the HUD's pieces; for a
 * whole-screen card, Sonic Advance 2's, centred, above the HUD along the
 * bottom */
static const uint32_t* card_logo(void) {
	static uint32_t cardLogo[HUD_CW * HUD_CH];
	if (!hud.cardLogoMade) {
		++hud.cardLogoGen;
		for (int i = 0; i < HUD_CW * HUD_CH; ++i) cardLogo[i] = SCREEN_LIVE; /* (under the HUD: GEN-1) */
		hud.cardLogoMade = logo_draw(cardLogo, HUD_CW, HUD_CH, HUD_CW / GBA_W, hud.hudProf->hud.card.whole ? 0 : 48 * 2, 255);
	}
	return cardLogo;
}


/* An OAM entry's pixel (px, py inside it, as on the screen) is opaque */
static bool obj_opaque(const uint16_t* a, int w, int h, int px, int py) {
	if (a[1] & 0x1000) px = w - 1 - px; /* (flips) */
	if (a[1] & 0x2000) py = h - 1 - py;
	bool b8 = a[0] & 0x2000;
	bool oneD = emu_read16(sec.emu, 0x04000000) & 0x40;
	int tile = a[2] & 0x3FF, step = b8 ? 2 : 1;
	tile += (py / 8) * (oneD ? (w / 8) * step : 32) + (px / 8) * step;
	const uint8_t* v = (const uint8_t*) emu_vram(sec.emu) + 0x10000 + (tile & 0x3FF) * 32;
	int x = px & 7, y = py & 7;
	if (b8) return v[y * 8 + x] != 0;
	uint8_t byte = v[y * 4 + x / 2];
	return ((x & 1) ? byte >> 4 : byte & 15) != 0;
}

static void obj_size(const uint16_t* a, int* w, int* h) {
	static const uint8_t sz[3][4][2] = { { { 8, 8 }, { 16, 16 }, { 32, 32 }, { 64, 64 } },
	                                     { { 16, 8 }, { 32, 8 }, { 32, 16 }, { 64, 32 } },
	                                     { { 8, 16 }, { 8, 32 }, { 16, 32 }, { 32, 64 } } };
	int shape = S_MIN((a[0] >> 14) & 3, 2), size = (a[1] >> 14) & 3;
	*w = sz[shape][size][0], *h = sz[shape][size][1];
}

/* marks a sprite's opaque pixels inside the box (x0, y0, w x h) */
static void obj_mark(const uint16_t* a, uint8_t* mask, int x0, int y0, int bw, int bh) {
	int w, h;
	obj_size(a, &w, &h);
	int ox = a[1] & 0x1FF, oy = a[0] & 0xFF;
	if (ox >= 256) ox -= 512;
	if (oy >= 160) oy -= 256;
	for (int y = S_MAX(oy, y0); y < S_MIN(oy + h, y0 + bh); ++y) {
		for (int x = S_MAX(ox, x0); x < S_MIN(ox + w, x0 + bw); ++x) {
			if (obj_opaque(a, w, h, x - ox, y - oy)) mask[(y - y0) * bw + (x - x0)] = 1;
		}
	}
}

/* hud.mapAt.holdTile: after each racing frame. The game writes the sprites
 * for the next frame after one, so this frame's dots are the ones read
 * after the last frame; to be safe, those read now are left out too. A
 * frame with anything else in the map's box drew the map: its pixels
 * there, but the dots', go into mapHeld. */
static void map_hold_update(const typeof(hud.hudProf->hud)* h, uint32_t clear) {
	if (!hud.mapHeldOk) {
		for (int i = 0; i < GBA_W * GBA_H; ++i) hud.mapHeld[i] = clear;
		hud.mapHeldOk = true;
	}
	int x0 = S_MAX(h->map.x0, 0), y0 = S_MAX(h->map.y0, 0);
	int bw = S_MIN(h->map.x1, GBA_W - 1) - x0 + 1, bh = S_MIN(h->map.y1, GBA_H - 1) - y0 + 1;
	if (bw <= 0 || bh <= 0) return;
	static uint8_t mask[GBA_W * GBA_H];
	memset(mask, 0, (size_t) bw * bh);
	for (int d = 0; d < hud.nMapDots; ++d) obj_mark(hud.mapDots[d], mask, x0, y0, bw, bh);
	hud.nMapDots = 0;
	for (int i = 0; i < 128; ++i) {
		uint16_t a[3];
		for (int k = 0; k < 3; ++k) a[k] = emu_read16(sec.emu, 0x07000000 + i * 8 + k * 2);
		if ((a[0] & 0x300) == 0x200 || (a[0] & 0x100)) continue; /* hidden, rotated */
		if ((a[2] & 0x3FF) != h->mapAt.dotTile || hud.nMapDots >= 32) continue;
		memcpy(hud.mapDots[hud.nMapDots++], a, sizeof(a));
		obj_mark(a, mask, x0, y0, bw, bh);
	}
	int other = 0;
	for (int y = 0; y < bh; ++y) {
		for (int x = 0; x < bw; ++x) {
			if (!mask[y * bw + x] && (hud.hudPx[(y + y0) * GBA_W + x + x0] & 0xFFFFFF) != clear) ++other;
		}
	}
	/* (the dots alone: the map isn't drawn this frame. Where the HUD
	 * picture is from a few frames back (armGBA on the 3DS: emu_hud_fresh
	 * isn't every frame), its dots aren't where the sprites read now are:
	 * a course's outline is thousands of pixels, a few dots tens) */
	if (other < (emu_hud_every() > 1 ? 256 : 16)) {
		++hud.mapUndrawn;
		return;
	}
	hud.mapUndrawn = 0;
	for (int y = 0; y < bh; ++y) {
		for (int x = 0; x < bw; ++x) {
			if (!mask[y * bw + x]) hud.mapHeld[(y + y0) * GBA_W + x + x0] = hud.hudPx[(y + y0) * GBA_W + x + x0];
		}
	}
}

/* The first pixel of a row from x to x1 that isn't the clear colour (x1 + 1: none), over the empty stretches eight at a time */
static inline int next_lit(const uint32_t* row, int x, int x1, uint32_t clear) {
	if (x > x1 || (row[x] & 0xFFFFFF) != clear) return x;
	for (++x; x + 7 <= x1; x += 8) {
		uint32_t d = (row[x] ^ clear) | (row[x + 1] ^ clear) | (row[x + 2] ^ clear) | (row[x + 3] ^ clear) | (row[x + 4] ^ clear) |
		             (row[x + 5] ^ clear) | (row[x + 6] ^ clear) | (row[x + 7] ^ clear);
		if (d & 0xFFFFFF) break;
	}
	while (x <= x1 && (row[x] & 0xFFFFFF) == clear) ++x;
	return x;
}

/* ---- hud.hooks.layers: the app draws the picture from layers (hud.h) */

/* the level's name is on hud.hudCanvas over its backdrop, whose key stays: the app needs the canvas, and it isn't remade */
static void hud_canvas_titled(void) {
	hud.hooks.layers->baseChanged();
	hud.hudTitleSerial = hud.hudBaseSerial, hud.hudTitleGen = hud.mapTitleGen;
}

/* hud.hudCanvas has changed: held as the backdrop `key` (0: edited in place, so made again next time) */
static void hud_base_changed(uint64_t key) {
	hud.hudBaseKey = key;
	++hud.hudBaseSerial;
	if (hud_layers()) hud.hooks.layers->baseChanged();
}

/* a backdrop's key with the profile's live picture laid on it, and that picture (hud_compose's liveOver) */
#define HUD_KEY_LIVE (1ull << 63)
static uint32_t liveLaid[GBA_W * GBA_H];

/* hud.hudCanvas is made from src, unless it already is that backdrop */
static void hud_backdrop_from(const uint32_t* src, uint64_t key) {
	if (hud_layers() && hud.hudBaseKey == key) return;
	memcpy(hud.hudCanvas, src, sizeof(hud.hudCanvas));
	hud_base_changed(key);
}

/* ... or, with no layers, the canvas rows c0 .. c0 + cn - 1 of it (hud_compose's band) */
static void hud_backdrop_band(const uint32_t* src, uint64_t key, size_t c0, size_t cn) {
	if (hud_layers()) hud_backdrop_from(src, key);
	else memcpy(hud.hudCanvas + c0, src + c0, cn * 4);
}

/* No pieces or map over the canvas */
static void hud_layers_off(void) {
	const HudLayerHooks* L = hud.hooks.layers;
	L->overBegin();
	L->overEnd();
	L->mapOff();
}

#define WIPE_STOOD 90 /* frames a wipe can stand still before it's taken for part of the scene */
static void present_canvas(void) {
	wipe.fresh = true;
	hud.hooks.presentHud(hud.hudCanvas);
}

/* hud.hudCanvas holds the whole picture (no pieces or map over it) and has to be shown: the layers off */
static void hud_canvas_whole(void) {
	if (!hud.hooks.layers) {
		present_canvas();
		return;
	}
	hud_base_changed(0);
	if (hudWhole) hud.hooks.layers->baseChanged();
	hud_layers_off();
}

/* the sign (hud.sign), while racing: back onto the game picture when
 * nothing else of the HUD is on its rows nearby; whether it is */
static bool hud_sign(const typeof(hud.hudProf->hud)* h, bool racing, uint32_t clear) {
	bool sign = false;
	if (racing && h->sign.x1) {
		bool inside = false, beside = false;
		for (int y = h->sign.y0; y <= h->sign.y1 && !beside; ++y) {
			for (int x = S_MAX(0, h->sign.x0 - 40); x <= S_MIN(GBA_W - 1, h->sign.x1 + 40); ++x) {
				if ((hud.hudPx[y * GBA_W + x] & 0xFFFFFF) == clear) continue;
				if (x >= h->sign.x0 && x <= h->sign.x1) inside = true;
				else beside = true;
			}
		}
		sign = inside && !beside;
	}
	if (sign) {
		for (int y = h->sign.y0; y <= h->sign.y1; ++y) {
			for (int x = h->sign.x0; x <= h->sign.x1; ++x) {
				uint32_t c = hud.hudPx[y * GBA_W + x];
				if ((c & 0xFFFFFF) != clear) emu_fb_put(sec.emu, x, y, c);
			}
		}
	}
	return sign;
}

/* the moved pieces (the scene's, or racing's) this frame: the moves in
 * force (NULL: none), and for each whether it has a piece now and how far
 * it goes */
typedef struct {
	const HudMove* moves;
	HudMove copy[HUD_MOVES]; /* (the moves, when made here) */
	bool moving[HUD_MOVES];
	int dx[HUD_MOVES], dy[HUD_MOVES];
	int lo[HUD_MOVES], top[HUD_MOVES]; /* (the piece's own left and top: a scaled one is drawn from there) */
	int hi[HUD_MOVES]; /* (and right: HudMove.turn) */
	int q[HUD_MOVES], cx[HUD_MOVES], cy[HUD_MOVES]; /* (HudMove.q: canvas pixels to one of its own, and where its left and top go there) */
	const HudMove* in; /* the profile's own list they came from (NULL: put together here, hud.moves' `always` pieces) */
	int mosV; /* the BG mosaic's rows their boxes were fitted to */
} HudMoves;

/* HudMove.turn: a row of a piece, from lo to hi, with its border the other way round and its words where they were */
static const uint32_t* turn_border(uint32_t* out, const uint32_t* row, int lo, int hi, uint32_t border, uint32_t clear) {
	const uint32_t line = (border >> 16 & 0xFF) | (border & 0xFF00) | (border & 0xFF) << 16; /* (as the pixels are) */
	memcpy(out, row, GBA_W * sizeof(*out));
#define WORDS(c) (((c) & 0xFFFFFF) != clear && ((c) & 0xFFFFFF) != line && ((c) & 0xF8F8F8))
	for (int x = lo; x <= hi; ++x) {
		const uint32_t other = row[lo + hi - x];
		if (!WORDS(row[x])) out[x] = WORDS(other) ? 0xFF000000u : other;
	}
#undef WORDS
	return out;
}

/* HudMove.rise: how far up the game's HUD has slid, and the piece as it was at rest, put in the HUD picture for it */
static struct {
	uint32_t* px;
	int w, h, up;
	bool have;
} rise;
static void rise_step(const HudMove* mv) {
	rise.up = 0;
	for (int i = 0; i < 128; ++i) {
		const uint16_t a0 = emu_read16(sec.emu, 0x07000000 + i * 8);
		if ((a0 & 0x0300) == 0x0200 || emu_read16(sec.emu, 0x07000004 + i * 8) != mv->rise.tile) continue;
		if ((a0 & 0xFF) >= GBA_H && (a0 & 0xFF) < 192) continue; /* (parked below the screen) */
		const int y = (a0 & 0xFF) >= GBA_H ? (a0 & 0xFF) - 256 : a0 & 0xFF;
		rise.up = S_MAX(mv->rise.y - y, 0);
		break;
	}
	const int x0 = S_MAX(mv->x0, 0), y0 = S_MAX(mv->y0, 0), w = S_MIN(mv->x1, GBA_W - 1) - x0 + 1, h = S_MIN(mv->y1, GBA_H - 1) - y0 + 1;
	if (!rise.px || rise.w != w || rise.h != h) {
		free(rise.px);
		rise.px = malloc((size_t) w * h * 4), rise.w = w, rise.h = h, rise.have = false;
	}
	if (!rise.px || (rise.up && !rise.have)) {
		rise.up = 0; /* (none kept: as the game has it) */
		return;
	}
	for (int y = 0; y < h; ++y) {
		uint32_t *at = &hud.hudPx[(y0 + y) * GBA_W + x0], *kept = &rise.px[y * w];
		memcpy(rise.up ? at : kept, rise.up ? kept : at, (size_t) w * 4);
	}
	if (!rise.up) rise.have = true;
	else ++hud.hudPicSerial; /* (where the piece lies is found again) */
}

static void hud_moves(HudMoves* ms, const typeof(hud.hudProf->hud)* h, bool racing, uint32_t clear) {
	const HudMove* movesIn = hud.hudScene ? h->scene.moves : racing ? h->moves : NULL;
	/* (hud.alt.moves: its own, on the other layer) */
	if (movesIn == h->moves && hud.hudAlt && (h->alt.moves[0].how || h->alt.moves[0].vhow || h->alt.moves[0].toGame)) movesIn = h->alt.moves;
	if (hud.hudAlt && h->alt.rows) movesIn = NULL; /* (hud.alt.rows: the game draws the rest itself) */
	/* (hud.moves' `always` pieces, where no other moves are) */
	if (!movesIn && !hud.hudScene) {
		int n = 0;
		for (int m = 0; m < HUD_MOVES; ++m)
			if (h->moves[m].always && !(h->moves[m].plain && racing) && !(h->moves[m].fit.x1 && hud.hudAlt)) ms->copy[n++] = h->moves[m];
		if (n) {
			memset(&ms->copy[n], 0, sizeof(HudMove) * (HUD_MOVES - n));
			movesIn = ms->copy;
		}
	}
	/* (the 3DS's own core only: emu.c's HUD has no mosaic, GEN-30)
	 * with a BG mosaic on (fading out through a pipe), the boxes' top and
	 * bottom go to the blocks' edges: a block across a box's edge is drawn
	 * from its first row, so it goes with the box above */
	const HudMove* moves = movesIn;
	int mosV = HUD_TEX_SHARED ? ((emu_io16(sec.emu, 0x4C) >> 4) & 15) + 1 : 1;
	if (movesIn && mosV > 1) {
		for (int m = 0; m < HUD_MOVES; ++m) {
			ms->copy[m] = movesIn[m];
			if (ms->copy[m].y0 > 0) ms->copy[m].y0 = (ms->copy[m].y0 + mosV - 1) / mosV * mosV;
			if (ms->copy[m].y1 < GBA_H - 1) ms->copy[m].y1 = (ms->copy[m].y1 + mosV) / mosV * mosV - 1;
		}
		moves = ms->copy;
	}
	ms->moves = moves;
	ms->in = movesIn == ms->copy ? NULL : movesIn;
	ms->mosV = mosV;
	memset(ms->moving, 0, sizeof(ms->moving));
	memset(ms->dx, 0, sizeof(ms->dx));
	memset(ms->dy, 0, sizeof(ms->dy));
	memset(ms->q, 0, sizeof(ms->q));
	int pieceLo[HUD_MOVES] = { 0 }, pieceTop[HUD_MOVES] = { 0 };
	/* where each piece's lit pixels lie, found once for each HUD picture, as the 3DS's core makes one in five frames
	 * (not for a list put together here: it has no name to be known again by) */
	static struct {
		uint32_t pic, clear;
		const HudMove* in;
		int mosV;
		bool have[HUD_MOVES];
		int lo[HUD_MOVES], hi[HUD_MOVES], top[HUD_MOVES], bot[HUD_MOVES];
	} found;
	if (!ms->in || found.pic != hud.hudPicSerial || found.in != ms->in || found.mosV != mosV || found.clear != clear) {
		memset(&found, 0, sizeof(found));
		found.pic = hud.hudPicSerial, found.in = ms->in, found.mosV = mosV, found.clear = clear;
	}
	for (int m = 0; moves && m < HUD_MOVES; ++m) {
		const HudMove* mv = &moves[m];
		if (!mv->how && !mv->vhow && !mv->toGame) continue;
		if (mv->plain && racing) continue;
		if (mv->ifTile && !oam_has_tile(mv->ifTile)) continue;
		if (mv->noTile && oam_has_tile(mv->noTile)) continue;
		if (mv->ifObj && !oam_rule_shown(mv->ifObj)) continue;
		if (mv->ifMem && !memprobes_match(mv->ifMem, 1, sec.emu)) continue;
		if (!found.have[m]) {
			int lo = GBA_W, hi = -1, top = GBA_H, bot = -1;
			for (int y = S_MAX(mv->y0, 0); y <= S_MIN(mv->y1, GBA_H - 1); ++y) {
				int x1 = S_MIN(mv->x1, GBA_W - 1);
				for (int x = S_MAX(mv->x0, 0); (x = next_lit(&hud.hudPx[y * GBA_W], x, x1, clear)) <= x1; ++x) {
					lo = S_MIN(lo, x), hi = S_MAX(hi, x), top = S_MIN(top, y), bot = S_MAX(bot, y);
				}
			}
			found.have[m] = true;
			found.lo[m] = lo, found.hi[m] = hi, found.top[m] = top, found.bot[m] = bot;
		}
		int lo = found.lo[m], hi = found.hi[m], top = found.top[m], bot = found.bot[m];
		if (mv->steady && ms->in) {
			/* (HudMove.steady: the most it has been, till it has been less for that long) */
			static struct { const HudMove* of; int lo, hi, less; unsigned long long at; } was;
			const int w = hi < 0 ? -1 : hi - lo, kept = was.of == mv && sec.frame - was.at <= 2 ? was.hi - was.lo : -2;
			const bool same = kept >= 0 && (hi < 0 || (lo >= was.lo && hi <= was.hi));
			if (!same || w == kept || was.less >= mv->steady) was.of = mv, was.lo = lo, was.hi = hi, was.less = 0;
			else if (sec.frame != was.at) ++was.less;
			was.at = sec.frame;
			if (hi >= 0) lo = was.lo, hi = was.hi;
		}
		if (mv->notFirst && run.first) {
			run.firstGone = hi < 0 && !wipe.phase ? run.firstGone + 1 : 0;
			if (run.firstGone > 30) run.first = false;
		}
		if (hi < 0) continue;
		ms->moving[m] = true;
		ms->dx[m] = mv->how == 'C' ? mv->x - (lo + hi) / 2 : mv->how == 'R' ? mv->x - hi : mv->how == 'L' ? mv->x - lo : 0;
		ms->dy[m] = mv->vhow == 'M' ? mv->y - (top + bot) / 2 : mv->vhow == 'B' ? mv->y - bot : mv->vhow == 'T' ? mv->y - top :
		            mv->vhow == 'F' ? mv->y : 0;
		if (mv->scale > 1 && !mv->toGame) {
			/* (hud.moves' scale: placed by its size as drawn; dx / dy say where its own left and top go) */
			int s = mv->scale, w = (hi - lo + 1) * s, hh = (bot - top + 1) * s;
			ms->dx[m] = (mv->how == 'C' ? mv->x - w / 2 : mv->how == 'R' ? mv->x - w + 1 : mv->how == 'L' ? mv->x :
			             mv->how == 'X' ? mv->x + (lo - mv->x0) * s : lo) - lo;
			ms->dy[m] = (mv->vhow == 'M' ? mv->y - hh / 2 : mv->vhow == 'B' ? mv->y - hh + 1 : mv->vhow == 'T' ? mv->y :
			             mv->vhow == 'F' ? top + mv->y : top) - top;
		}
		if (mv->q && !mv->toGame) {
			int w = hi - lo + 1, hh = bot - top + 1, q = mv->q;
			while (mv->most && q > 2 && w * q > mv->most * 2) --q;
			if (mv->fit.x1 > mv->fit.x0) {
				/* (HudMove.fit: by the most it has been here; placed below, once every piece of it has been measured) */
				int* e = still.box;
				e[0] = S_MIN(e[0], lo), e[1] = S_MIN(e[1], top), e[2] = S_MAX(e[2], hi), e[3] = S_MAX(e[3], bot);
				ms->cx[m] = ms->cy[m] = 0;
			} else {
				ms->cx[m] = mv->how == 'C' ? mv->x * 2 - w * q / 2 : mv->how == 'R' ? mv->x * 2 + 2 - w * q :
				            mv->how == 'X' ? mv->x * 2 + (lo - mv->x0) * q : mv->how == 'L' ? mv->x * 2 : lo * 2;
				ms->cy[m] = mv->vhow == 'M' ? mv->y * 2 - hh * q / 2 : mv->vhow == 'B' ? mv->y * 2 + 2 - hh * q :
				            mv->vhow == 'Y' ? mv->y * 2 + (top - moves[m].y0) * q : mv->vhow == 'T' ? mv->y * 2 : top * 2;
			}
			ms->cx[m] += mv->ox, ms->cy[m] += mv->oy;
			if (mv->rise.over && rise.up > 0) ms->cy[m] -= (ms->cy[m] + hh * q) * S_MIN(rise.up, mv->rise.over) / mv->rise.over;
			if ((mv->notFirst && run.first) || (mv->with && !oam_rule_shown(mv->with))) ms->cy[m] = HUD_CH; /* (off the picture) */
			ms->q[m] = q;
			ms->dx[m] = ms->dy[m] = 0;
		}
		ms->lo[m] = lo, ms->top[m] = top, ms->hi[m] = hi;
		pieceLo[m] = lo, pieceTop[m] = top;
	}
	/* HudMove.fit: its size and place, from all of its pieces' extent */
	for (int m = 0; moves && m < HUD_MOVES; ++m) {
		const HudMove* mv = &moves[m];
		if (!ms->moving[m] || !ms->q[m] || mv->fit.x1 <= mv->fit.x0) continue;
		const int* b = still.box;
		const int w = b[2] - b[0] + 1, hh = b[3] - b[1] + 1;
		const int fw = (mv->fit.x1 - mv->fit.x0 + 1) * 2, fh = (mv->fit.y1 - mv->fit.y0 + 1) * 2;
		int q = 4;
		while (q > 2 && (w * q > fw || hh * q > fh)) --q;
		ms->q[m] = q;
		ms->cx[m] = S_MAX(S_MIN(HUD_CW / 2 - w * q / 2, (mv->fit.x1 + 1) * 2 - w * q), mv->fit.x0 * 2) + (ms->lo[m] - b[0]) * q;
		ms->cy[m] = S_MAX(S_MIN(HUD_CH / 2 - hh * q / 2, (mv->fit.y1 + 1) * 2 - hh * q), mv->fit.y0 * 2) + (ms->top[m] - b[1]) * q;
	}
	/* `under`: below whatever stays in its corner (what's above its box in
	 * its columns, outside the other moving pieces), lined up with it */
	for (int m = 0; moves && m < HUD_MOVES; ++m) {
		const HudMove* mv = &moves[m];
		if (!ms->moving[m] || !mv->under) continue;
		int ulo = GBA_W, ubot = -1;
		for (int y = 0; y < S_MIN(mv->y0, GBA_H); ++y) {
			for (int x = S_MAX(mv->x0, 0); x <= S_MIN(mv->x1, GBA_W - 1); ++x) {
				if ((hud.hudPx[y * GBA_W + x] & 0xFFFFFF) == clear) continue;
				bool other = false;
				for (int k = 0; k < HUD_MOVES && !other; ++k) {
					const HudMove* o = &moves[k];
					other = k != m && ms->moving[k] && x >= o->x0 && x <= o->x1 && y >= o->y0 && y <= o->y1;
				}
				if (!other) ulo = S_MIN(ulo, x), ubot = S_MAX(ubot, y);
			}
		}
		if (ubot >= 0) ms->dx[m] = ulo - pieceLo[m], ms->dy[m] = ubot + 1 + mv->under - pieceTop[m];
	}
}

/* the moving piece's move whose box (x, y) is in; -1: none */
static int hud_move_at(const HudMoves* ms, int x, int y) {
	for (int m = 0; ms->moves && m < HUD_MOVES; ++m) {
		const HudMove* mv = &ms->moves[m];
		if (ms->moving[m] && x >= mv->x0 && x <= mv->x1 && y >= mv->y0 && y <= mv->y1) return m;
	}
	return -1;
}

/* hud.statePic: a state was loaded and the game is paused in it, its HUD up as it was (or none, from an old state) */
static bool hud_from_state(const typeof(hud.hudProf->hud)* h) {
	return h->statePic && hud.stateLoaded && memprobes_match(h->stay, 2, sec.emu);
}

/* The pieces that go back onto the game picture, from a list of runs made once for each HUD picture and set of moves
 * (the game picture is new every frame, the core makes a HUD picture one frame in five). */
#define HUD_PUT_MAX 2048
static void hud_put_pieces(const HudMove* moves, const HudMove* movesIn, int mosV, uint32_t clear, const bool* moving, const int* moveDx,
                           const int* moveDy) {
	static struct {
		uint32_t pic, clear;
		const HudMove* in;
		int mosV, n;
		bool ok, moving[HUD_MOVES];
		int dx[HUD_MOVES], dy[HUD_MOVES];
		struct { uint16_t x, y, n; uint32_t src; } run[HUD_PUT_MAX]; /* n pixels from hud.hudPx[src] to the picture's row y, from x */
	} put;
	bool any = false;
	for (int m = 0; moves && m < HUD_MOVES; ++m) any |= moving[m] && moves[m].toGame;
	if (!any) return;
	/* (hud.backdropHudGame: with the HUD) */
	if (hud.hudProf->hud.backdropHudGame && hud.hudProf->hud.backdropHud && !hud.hudBackValid && !hud.hudNoBack) return;
	if (hud_from_state(&hud.hudProf->hud)) return; /* (hud.statePic: a pause has none on the game screen) */
	bool same = put.ok && movesIn && put.pic == hud.hudPicSerial && put.in == movesIn && put.mosV == mosV && put.clear == clear &&
	            !memcmp(put.moving, moving, sizeof(put.moving)) && !memcmp(put.dx, moveDx, sizeof(put.dx)) && !memcmp(put.dy, moveDy, sizeof(put.dy));
	if (same) {
		for (int i = 0; i < put.n; ++i) {
			emu_fb_put_run(sec.emu, put.run[i].x, put.run[i].y, &hud.hudPx[put.run[i].src], put.run[i].n);
		}
		return;
	}
	put.pic = hud.hudPicSerial, put.in = movesIn, put.mosV = mosV, put.clear = clear, put.n = 0, put.ok = true;
	memcpy(put.moving, moving, sizeof(put.moving)), memcpy(put.dx, moveDx, sizeof(put.dx)), memcpy(put.dy, moveDy, sizeof(put.dy));
	for (int m = 0; m < HUD_MOVES; ++m) {
		const HudMove* mv = &moves[m];
		if (!moving[m] || !mv->toGame) continue;
		int dx = moveDx[m], dy = moveDy[m], left = S_MAX(mv->x0, 0), right = S_MIN(mv->x1, GBA_W - 1) + 1;
		if (left >= right) continue;
		for (int y = S_MAX(mv->y0, 0); y <= S_MIN(mv->y1, GBA_H - 1); ++y) {
			int ny = y + dy;
			if (ny < 0 || ny >= GBA_H) continue;
			/* (an earlier piece's box owns its pixels: where one meets this row, the row is cut at its edges) */
			const HudMove* before[HUD_MOVES];
			int nBefore = 0, cuts[2 * HUD_MOVES + 2], nCuts = 0;
			cuts[nCuts++] = left, cuts[nCuts++] = right;
			for (int k = 0; k < m && !mv->copy; ++k) { /* (hud.moves' copy: owns nothing, and isn't held off by it) */
				const HudMove* o = &moves[k];
				if (!moving[k] || o->copy || y < o->y0 || y > o->y1) continue;
				before[nBefore++] = o;
				cuts[nCuts++] = S_CLAMP(o->x0, left, right), cuts[nCuts++] = S_CLAMP(o->x1 + 1, left, right);
			}
			for (int i = 1; i < nCuts; ++i) {
				int v = cuts[i], j = i;
				for (; j > 0 && cuts[j - 1] > v; --j) cuts[j] = cuts[j - 1];
				cuts[j] = v;
			}
			const uint32_t* row = &hud.hudPx[y * GBA_W];
			for (int seg = 0; seg + 1 < nCuts; ++seg) {
				bool taken = false;
				for (int k = 0; k < nBefore && !taken; ++k) taken = cuts[seg] >= before[k]->x0 && cuts[seg] <= before[k]->x1;
				int lo = S_MAX(cuts[seg], -dx), hi = S_MIN(cuts[seg + 1], GBA_W - dx);
				for (int x = lo; !taken && (x = next_lit(row, x, hi - 1, clear)) < hi;) {
					int e = x + 1;
					while (e < hi && (row[e] & 0xFFFFFF) != clear) ++e;
					for (int i = x; i < e; ++i) emu_fb_put(sec.emu, i + dx, ny, row[i]); /* back onto the game picture */
					if (put.n < HUD_PUT_MAX) put.run[put.n++] = (typeof(put.run[0])) { (uint16_t) (x + dx), (uint16_t) ny, (uint16_t) (e - x), (uint32_t) (y * GBA_W + x) };
					else put.ok = false; /* (too many to list: made again each frame) */
					x = e;
				}
			}
		}
	}
	if (!movesIn) put.ok = false; /* (a list put together for this frame: found again next time) */
}

static bool mostly_black(void);

/* hud.alt.rows with hud.still: the backdrop's top rows as hud.hudHeld has them, for the live rows drawn over it */
static uint32_t heldBack[HUD_CW * 2 * 16];
static bool heldBackOk;

/* The second screen from this frame's HUD (hudPx). While racing, the turn
 * sign goes back onto the game picture and the map is drawn larger. */
/* hud_compose's band: the whole picture, none of it (only what goes on the
 * game screen: the sign, the pieces moved back there), or a third of its
 * rows (whole bands of 8 rows, the last one taking the rest) */
#define HB_NONE (-1)
#define HB_ALL 3
#define HUD_BAND_ROWS (HUD_CH / 3 / 8 * 8)
static int hud_band_y0(int band) { return band * HUD_BAND_ROWS; }
static int hud_band_n(int band) { return band == 2 ? HUD_CH - 2 * HUD_BAND_ROWS : HUD_BAND_ROWS; }
/* hud.mapAt.top: the rows the `with` sprite draws itself (the map, not the dots), wherever it has slid to: the
 * first, y0, and how many, n */
static bool map_own_rows(const typeof(hud.hudProf->hud)* h, int* y0, int* n) {
	SpriteRule r = h->mapAt.with;
	if (!rule_count(&r, 1)) {
		/* (hud.mapAt.holdTile: that sprite, drawn every other frame: its rows kept from when it was) */
		if (!h->mapAt.holdTile) return false;
		if (hud.mapOwnN) {
			*y0 = hud.mapOwnY0, *n = hud.mapOwnN;
			return true;
		}
		r = (SpriteRule) { -128, 0, GBA_W, GBA_H, h->mapAt.holdTile, h->mapAt.holdTile, -1 };
	}
	r.x0 -= 256;
	for (int i = 0; i < 128; ++i) {
		uint16_t a[3];
		for (int k = 0; k < 3; ++k) a[k] = emu_read16(sec.emu, 0x07000000 + i * 8 + k * 2);
		if (!oam_rule_match(&r, a[0], a[1], a[2]) || (a[0] & 0x100)) continue;
		int w, ht, top = -1, bot = -1;
		obj_size(a, &w, &ht);
		for (int y = 0; y < ht; ++y) {
			for (int x = 0; x < w; ++x) {
				if (!obj_opaque(a, w, ht, x, y)) continue;
				top = top < 0 ? y : top, bot = y;
				break;
			}
		}
		if (top < 0) return false;
		int oy = a[0] & 0xFF;
		*y0 = (oy >= 160 ? oy - 256 : oy) + top, *n = bot - top + 1;
		if (h->mapAt.holdTile) hud.mapOwnY0 = *y0, hud.mapOwnN = *n;
		return true;
	}
	return false;
}

/* hud.mapAt.mid: what the map's BG layer (4 bits a pixel, not scrolled) draws in its box */
static bool map_bg_box(const typeof(hud.hudProf->hud)* h, int* x0, int* y0, int* x1, int* y1) {
	const int bg = __builtin_ctz(h->bgMask | 0x10);
	if (bg > 3) return false;
	const uint16_t cnt = emu_read16(sec.emu, 0x04000008 + bg * 2);
	const uint8_t* v = (const uint8_t*) emu_vram(sec.emu);
	*x0 = GBA_W, *y0 = GBA_H, *x1 = *y1 = -1;
	for (int y = h->map.y0; y <= h->map.y1; ++y) {
		for (int x = h->map.x0; x <= h->map.x1; ++x) {
			const uint16_t c = (uint16_t) emu_read16(sec.emu, 0x06000000 + (cnt >> 8 & 31) * 0x800 + (y / 8 * 32 + x / 8) * 2);
			const int px = c & 0x400 ? 7 - (x & 7) : x & 7, py = c & 0x800 ? 7 - (y & 7) : y & 7;
			const uint8_t b = v[(cnt >> 2 & 3) * 0x4000 + (c & 0x3FF) * 32 + py * 4 + px / 2];
			if (!(px & 1 ? b >> 4 : b & 15)) continue;
			*x0 = S_MIN(*x0, x), *x1 = S_MAX(*x1, x), *y0 = S_MIN(*y0, y), *y1 = S_MAX(*y1, y);
		}
	}
	return *x1 >= 0;
}

/* The big map's place on the canvas: 2x if it fits in the room for it (hud.mapFit; by default Mario Kart's, right of
 * its faces and below its top row), else 1.5x, centred there (q canvas pixels to a HUD pixel, its top left tx, ty) */
static void map_place(const typeof(hud.hudProf->hud)* h, int bx0, int by0, int w, int hh, int* qOut, int* txOut, int* tyOut) {
	int fx0 = 49, fy0 = 34, fx1 = 229, fy1 = 154;
	if (h->mapFit.x1 > h->mapFit.x0) fx0 = h->mapFit.x0, fy0 = h->mapFit.y0, fx1 = h->mapFit.x1, fy1 = h->mapFit.y1;
	int q = (w * 2 <= fx1 - fx0 && hh * 2 <= fy1 - fy0) ? 4 : 3;
	int cx = fx0 + fx1, cy = fy0 + fy1;
	if (h->mapAt.scale) q = h->mapAt.scale * 2, cx = h->mapAt.cx * 2, cy = h->mapAt.bottom * 2 + 2 - hh * q / 2;
	/* hud.mapAt.top: as much room above as below (an odd row below), on whole rows; by the map's own rows where
	 * it has a `with` sprite (not dots past its edges), until it's placed */
	if (h->mapAt.scale && h->mapAt.top) {
		int y0 = by0, n = hh;
		if (!hud.mapPlaced) map_own_rows(h, &y0, &n);
		int row = h->mapAt.top + (h->mapAt.bottom - h->mapAt.top + 1 - n * h->mapAt.scale) / 2;
		cy = (row - (y0 - by0) * h->mapAt.scale) * 2 + hh * q / 2;
	}
	int gx0, gy0, gx1, gy1;
	if (rule_count(&h->mapAt.mid.with, 1) && oam_rule_shown(&h->mapAt.mid.with) && map_bg_box(h, &gx0, &gy0, &gx1, &gy1)) {
		if ((gy1 - gy0 + 1) * q > h->mapAt.mid.most * 2) q = 3;
		cx = h->mapAt.mid.cx * 2 - (gx0 + gx1 + 1 - 2 * bx0) * q / 2 + w * q / 2;
		cy = h->mapAt.mid.cy * 2 - (gy0 + gy1 + 1 - 2 * by0) * q / 2 + hh * q / 2;
	}
	int tx = S_CLAMP(cx - w * q / 2, 0, HUD_CW - w * q), ty = S_CLAMP(cy - hh * q / 2, 0, HUD_CH - hh * q);
	/* hud.mapAt.with: placed by its first frame in place; a dot past the track's edge later grows the box
	 * outwards from there, the map itself not moving */
	if (rule_count(&h->mapAt.with, 1) && hud.mapFound) {
		if (!hud.mapPlaced) hud.mapPlaced = true, hud.mapPlX0 = bx0, hud.mapPlY0 = by0, hud.mapPlTx = tx, hud.mapPlTy = ty;
		tx = S_CLAMP(hud.mapPlTx + (bx0 - hud.mapPlX0) * q, 0, HUD_CW - w * q);
		ty = S_CLAMP(hud.mapPlTy + (by0 - hud.mapPlY0) * q, 0, HUD_CH - hh * q);
	}
	*qOut = q, *txOut = tx, *tyOut = ty;
}

/* c darkened by d 64ths (hud.backdropHud) */
static uint32_t hud_dark(uint32_t c, int d) {
	return (c & 0xFF000000u) | ((((c & 0xFF00FFu) * (unsigned) (64 - d)) >> 6) & 0xFF00FFu) |
	       ((((c & 0x00FF00u) * (unsigned) (64 - d)) >> 6) & 0x00FF00u);
}

static void hud_compose(int band) {
	const typeof(hud.hudProf->hud)* h = &hud.hudProf->hud;
	uint32_t clear = emu_hud_clear();
	const HudLayerHooks* const L = hud_layers();
	const bool lay = L != NULL; /* (whole pictures only: bands are for the layers off) */
	/* (what's done once a picture: with its first band, or the whole) */
	bool first = band == HB_ALL || band == 0;
	bool canvas = band != HB_NONE;
	/* the canvas rows made this time */
	int cr0 = band == HB_ALL ? 0 : canvas ? hud_band_y0(band) : 0;
	int cr1 = band == HB_ALL ? HUD_CH : canvas ? cr0 + hud_band_n(band) : 0;
	size_t c0 = (size_t) cr0 * HUD_CW, cn = (size_t) (cr1 - cr0) * HUD_CW;
	/* (hud.statePic: the race's layout, as it was) */
	bool racing = !hud.hudScene && (hud_from_state(h) || memprobes_match(h->layout, 4, sec.emu));
	if (sec.debug && racing != run.lastRacing) fprintf(stderr, "frame %llu: HUD layout %s\n", (unsigned long long) sec.frame, racing ? "racing" : "plain");
	run.lastRacing = racing;
	/* hud.mapAt.with: the map only while it's in its place */
	int slideDx = 0, slideW = 1;
	/* (hud.mapAt.slide: anywhere on its way) */
	const bool sliding = rule_count(&h->mapAt.slide, 1) && emu_hud_slid(&slideDx, &slideW);
	bool mapAway = racing && h->mapAt.scale && rule_count(&h->mapAt.with, 1) && !(sliding || oam_rule_shown(&h->mapAt.with));
	/* hud.backdropHud: the HUD's pixels black till the backdrop is taken, then faded in with it (64ths) */
	if (first && h->backdropHud && h->backdropHudMax) hud.hudWait = hud.hudBackValid ? 0 : hud.hudWait + 1;
	if (h->backdropHud && h->backdropHudMax && !hud.hudBackValid && hud.hudWait >= h->backdropHudMax) hud.hudNoBack = true;
	int dark = !h->backdropHud || (h->backdropHudMax && hud.hudNoBack) ? 0 : !hud.hudBackValid ? 64 : hud.hudFadeIn * 4;
	/* the map's box: grown over the race's first frames, then kept (or
	 * over 8 frames from the first picture with it: the 3DS's first HUD
	 * picture of a race can come 12 frames in) */
	if (first && racing && h->map.x1 && !mapAway &&
	    (hud.hudFrames <= 8 || !hud.mapFound || hud.hudFrames <= hud.mapFoundAt + 8 || h->mapAt.scale)) {
		for (int y = h->map.y0; y <= h->map.y1; ++y) {
			for (int x = h->map.x0; (x = next_lit(&hud.hudPx[y * GBA_W], x, h->map.x1, clear)) <= h->map.x1; ++x) {
				if (!hud.mapFound) hud.mapX0 = hud.mapX1 = x, hud.mapY0 = hud.mapY1 = y, hud.mapFound = true, hud.mapFoundAt = hud.hudFrames > 8 ? hud.hudFrames : 0;
				hud.mapX0 = S_MIN(hud.mapX0, x), hud.mapX1 = S_MAX(hud.mapX1, x);
				hud.mapY0 = S_MIN(hud.mapY0, y), hud.mapY1 = S_MAX(hud.mapY1, y);
			}
		}
	}
	bool bigMap = racing && hud.mapFound;
	int bx0 = S_MAX(hud.mapX0 - 2, h->map.x0), by0 = S_MAX(hud.mapY0 - 2, h->map.y0);
	int bx1 = S_MIN(hud.mapX1 + 2, h->map.x1), by1 = S_MIN(hud.mapY1 + 2, h->map.y1);
	if (racing && h->map.x1 && h->mapAt.scale) {
		/* (hud.mapAt: what the map has drawn so far this race, grown frame
		 * by frame, as it may blink; the whole box until then) */
		bigMap = true;
		if (hud.mapFound) bx0 = hud.mapX0, by0 = hud.mapY0, bx1 = hud.mapX1, by1 = hud.mapY1;
		else bx0 = h->map.x0, by0 = h->map.y0, bx1 = h->map.x1, by1 = h->map.y1;
	}
	/* (hud.mapAt.holdTile: the map held between the frames it's drawn in) */
	bool hold = bigMap && h->mapAt.holdTile;
	/* (once a HUD picture: mapUndrawn counts pictures, and armGBA on the 3DS
	 * draws one every few frames) */
	if (hold && first && !hud.hudPicOld) map_hold_update(h, clear);
	bool sign = hud_sign(h, racing, clear);
	uint32_t plain = h->mapCnt ? (hud.hudFadeEff == 2 ? 0xFFFFFFFF : 0xFF000000) : h->black ? SCREEN_LIVE : 0xFF1A1010;
	/* (the level's name has gone: the backdrop it was laid on is made again) */
	if (lay && canvas && hud.hudBaseKey && hud.hudTitleSerial == hud.hudBaseSerial && !(h->mapTitleRows && hud.mapTitleN)) hud.hudBaseKey = 0;
	bool lit = false; /* (a base that isn't the game's own fades with the game screen: GEN-30) */
	/* (hud.mapBelow with hud.still: the profile's live picture over the backdrop, which shows where it has nothing) */
	const bool liveOver = (hud.hudAlt ? h->alt.mapBelow && h->alt.still.dim : h->mapBelow && h->still.dim) && sec.liveOn && sec.livePx;
	/* (that picture on the canvas already, over the same backdrop: neither is made or sent again. Klonoa's planks change a
	 * few times a minute, and the canvas is 600 KB) */
	if (lay && canvas && liveOver && (hud.hudBaseKey & HUD_KEY_LIVE))
		hud.hudBaseKey = memcmp(liveLaid, sec.livePx, sizeof(liveLaid)) ? 0 : hud.hudBaseKey & ~HUD_KEY_LIVE;
	const unsigned baseSerial = hud.hudBaseSerial;
	if (!canvas) {
		/* (the picture kept as it is: only the pieces that go back onto the
		 * game screen, below, which the game picture needs every frame) */
	} else if (hud.hudScene && !(h->scene.dim && hud.hudBackValid)) {
		if (!hud.hudLogoDone) hud_make_logo_back();
		hud_backdrop_band(hud.hudLogoBack, HUD_KEY(1, hud.hudLogoBackGen), c0, cn);
	} else if (hud.hudAlt && h->alt.rows && hud.hudHeldOk) {
		/* (hud.alt.rows: the last picture below the live rows) */
		memcpy(hud.hudCanvas + c0, hud.hudHeld + c0, cn * 4);
		/* (hud.still: a row more, its status line a row lower than the game's) */
		const bool back = h->still.dim && heldBackOk; /* (as it was in that picture) */
		for (size_t i = c0; i < c0 + cn && i < (size_t) (h->alt.rows + (h->still.dim != 0)) * 2 * HUD_CW; ++i) hud.hudCanvas[i] = back ? heldBack[i] : plain;
		hud_base_changed(0);
	} else if (h->logoFor[0].addr && memprobes_match(h->logoFor, 2, sec.emu)) {
		/* (hud.logoFor) */
		for (size_t i = c0; i < c0 + cn; ++i) hud.hudCanvas[i] = plain;
		logo_draw_scaled(hud.hudCanvas, HUD_CW, h->logoAbove ? S_MIN(h->logoAbove * 2, HUD_CH) : HUD_CH, HUD_CW / GBA_W, h->logoTop * 2, 255, 1, 1);
		hud_base_changed(0);
	} else if (!liveOver && (hud.hudAlt ? h->alt.mapBelow : h->mapBelow) && ((sec.liveOn && sec.livePx) || (sec.mapShownIdx >= 0 && sec.mapW == GBA_W && sec.mapH == GBA_H && map_px(sec.mapShownIdx)))) {
		/* (hud.mapBelow, hud.alt.mapBelow: the map picture behind, at the game's size; the profile's live
		 * picture when it has one: Godzilla: Domination!'s arena, GZD-7) */
		const uint32_t* mp = sec.liveOn && sec.livePx ? sec.livePx : map_px(sec.mapShownIdx);
		for (int y = cr0 / 2; y < cr1 / 2; ++y) {
			for (int x = 0; x < GBA_W; ++x) {
				uint32_t* o = &hud.hudCanvas[y * 2 * HUD_CW + x * 2];
				const uint32_t c = mp[y * GBA_W + x];
				if (h->mapSeeThrough && !(c >> 24) && hud.hudBackValid) {
					const size_t i = (size_t) (y * 2 * HUD_CW + x * 2);
					o[0] = still_mixed(i), o[1] = still_mixed(i + 1), o[HUD_CW] = still_mixed(i + HUD_CW), o[HUD_CW + 1] = still_mixed(i + HUD_CW + 1);
				} else o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = c | 0xFF000000;
			}
		}
		if (h->mapSeeThrough && still.mix > 0 && first) --still.mix;
		/* (hud.logoOverMap: the logo over it, between logoTop and logoAbove) */
		if (h->logoOverMap && !hud.hudAlt)
			logo_draw_scaled(hud.hudCanvas, HUD_CW, h->logoAbove ? S_MIN(h->logoAbove * 2, HUD_CH) : HUD_CH, HUD_CW / GBA_W, h->logoTop * 2, 255, 1, 1);
		hud_base_changed(0);
		lit = !(sec.liveOn && sec.livePx);
	} else if (h->logoBelow && h->bgLive.layers && kbgp) {
		if (!hud.kbgLogoDone) kbg_make_logo();
		if (emu_hud_bg_drawn()) kbg_base(hud.hudCanvas);
		else memcpy(hud.hudCanvas, kbg.idle, sizeof(hud.hudCanvas)); /* (no frame of the layer yet) */
		hud_base_changed(0);
	} else if ((h->logoBelow || h->logoBehind) && (!h->still.dim || (hud.hudAlt && h->alt.mapBelow && !(h->alt.still.dim && hud.hudBackValid)) || (h->held.y1 && hud.heldN > 0))) {
		/* (with hud.still: only on the other layer, where there's no map picture: Super Mario Advance 4's houses; or once
		 * there's a picture kept, hud.held: Super Mario Advance's course board) */
		if (!hud.hudLogoBelowDone) hud_make_logo_below();
		hud_backdrop_band(hud.hudLogoBelow, HUD_KEY(2, hud.hudLogoBelowGen), c0, cn);
		lit = true;
	} else if (hud.hudBackValid) {
		/* the game fading the whole screen to black or white: the
		 * backdrop too. By BLDCNT (every BG layer, darken or brighten, by
		 * BLDY, in 16ths) */
		uint16_t bld = emu_read16(sec.emu, 0x04000050);
		int fade = S_MIN(emu_read16(sec.emu, 0x04000054) & 31, 16), eff = (bld >> 6) & 3;
		if (!((bld & 0x0F) == 0x0F && (eff == 2 || eff == 3) && fade)) fade = 0;
		/* (not behind a whole-screen card: it stays lit through the act.
		 * Sonic Advance 2 darkens the level with BLDCNT under the card's
		 * windows as it wipes off, then brings in the level's palettes) */
		if (h->card.whole) fade = 0;
		/* (hud.still.plain: a band behind the game's words) */
		if (h->still.plain) fade = 0;
		/* (hud.fadeWhole: laid over the finished picture instead; anything else the game darkens isn't a fade) */
		if (h->fadeWhole || h->fadeLitHud) fade = 0;
		/* (hud.still: to white only as the game screen is: Shantae Advance brightens its layers under a window as its
		 * pause wipes away) */
		if (h->still.dim && eff == 2 && fade && !frame_is_flat(sec.emu, NULL)) fade = 0;
		/* or by scaling its palettes (to black, or white): against how
		 * bright they were as the backdrop was taken (in 64ths) */
		int pf = fade || h->card.whole || h->fadeBanks || h->fadeWhole || h->fadeLitHud ? 0 : bg_pal_fade(hud.hudPalRef);
		/* (hud.still: to black only: a palette the game fills after the take isn't a fade to white) */
		if (h->still.dim) pf = S_MIN(pf, 0);
		if (pf <= -2) eff = 3, fade = -pf;
		else if (pf >= 2) eff = 2, fade = pf;
		else fade *= 4;
		fade = S_CLAMP(fade, 0, 64);
		/* faded out all the way: that backdrop is done (the next scene's
		 * comes in as the game fades in, or after: then fading in too) */
		if (fade >= 62 && h->mapCnt) {
			hud.hudBackValid = false;
			hud.hudFadeEff = eff;
			for (size_t i = c0; i < c0 + cn; ++i) hud.hudCanvas[i] = eff == 2 ? 0xFFFFFFFF : 0xFF000000;
			hud_base_changed(0);
			fade = 0;
		} else {
			if (hud.hudFadeIn > 0) {
				/* a new backdrop, faded in over 16 frames from how the last
				 * scene faded out, or less if the game's own fade is less */
				int in = (first ? hud.hudFadeIn-- : hud.hudFadeIn) * 4;
				if (in > fade || eff != hud.hudFadeEff) eff = hud.hudFadeEff, fade = in;
			}
			/* (the backdrop as faded by this much: kept while it stays so, not faded again each frame) */
			uint64_t key = HUD_KEY(3, hud.hudBackGen) | (fade ? ((uint64_t) ((eff & 3) << 7 | fade) + 1) << 48 : 0);
			if (!lay || hud.hudBaseKey != key) {
				memcpy(hud.hudCanvas + c0, hud.hudBack + c0, cn * 4);
				if (still.mix > 0 && h->still.dim) {
					/* (hud.still: over the last place's) */
					for (size_t i = c0; i < c0 + cn; ++i) hud.hudCanvas[i] = still_mixed(i);
					if (first) --still.mix;
					key = 0;
				}
				if (fade) {
					uint8_t lut[256];
					for (int v = 0; v < 256; ++v) lut[v] = (uint8_t) (eff == 3 ? v - v * fade / 64 : v + (255 - v) * fade / 64);
					for (size_t i = c0; i < c0 + cn; ++i) {
						uint32_t c = hud.hudCanvas[i];
						hud.hudCanvas[i] = 0xFF000000 | lut[c & 0xFF] | (uint32_t) lut[(c >> 8) & 0xFF] << 8 | (uint32_t) lut[(c >> 16) & 0xFF] << 16;
					}
				}
				hud_base_changed(key);
			}
		}
	} else if (h->card.tile && !h->still.dim) {
		const uint32_t* cl = card_logo();
		hud_backdrop_band(cl, HUD_KEY(4, hud.cardLogoGen), c0, cn);
	} else {
		if (!lay || hud.hudBaseKey != HUD_KEY(5, plain)) {
			for (size_t i = c0; i < c0 + cn; ++i) hud.hudCanvas[i] = plain;
			hud_base_changed(HUD_KEY(5, plain));
		}
	}
	if (h->fadeLitHud && !hud_layers()) {
		/* (hud.fadeLitHud: by as much as the game fades, to black or to white; the pieces, drawn over it, have it already) */
		int w = 0, k = h->fadeLit(sec.emu, &w);
		if (k < 0 || k > 256) k = 256;
		const int from = still.taken && still.src ? still.taken : 256; /* (a backdrop taken on the way up has that much of it already) */
		if (k != from || w > 0) {
			uint8_t lut[256];
			for (int v = 0; v < 256; ++v) {
				const int c = S_MIN(255, v * k / from);
				lut[v] = (uint8_t) (c + (255 - c) * w / 255);
			}
			for (size_t i = c0; i < c0 + cn; ++i) {
				const uint32_t c = hud.hudCanvas[i];
				hud.hudCanvas[i] = 0xFF000000u | lut[c & 0xFF] | (uint32_t) lut[c >> 8 & 0xFF] << 8 | (uint32_t) lut[c >> 16 & 0xFF] << 16;
			}
			hud_base_changed(0);
		}
	} else if (lit && sec.gameFade < 256 && !(sec.blackLevel > 0 && sec.blackTo) && !hud_shot_up() && !hud_layers()) { /* (blackTo: up from its colour instead; blackShot's own fades: hud_shot_step) */
		const uint32_t k = (uint32_t) sec.gameFade;
		for (size_t i = c0; i < c0 + cn; ++i) {
			const uint32_t c = hud.hudCanvas[i];
			hud.hudCanvas[i] = 0xFF000000u | (((c & 0xFF00FFu) * k >> 8) & 0xFF00FFu) | (((c & 0x00FF00u) * k >> 8) & 0x00FF00u);
		}
		hud_base_changed(0);
	}
	if (liveOver && canvas && lay && hud.hudBaseKey && hud.hudBaseSerial == baseSerial) {
		hud.hudBaseKey |= HUD_KEY_LIVE;
	} else if (liveOver && canvas) {
		for (int y = cr0 / 2; y < cr1 / 2; ++y) {
			for (int x = 0; x < GBA_W; ++x) {
				const uint32_t c = sec.livePx[y * GBA_W + x];
				uint32_t* o = &hud.hudCanvas[y * 2 * HUD_CW + x * 2];
				if (c >> 24) o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = c;
			}
		}
		if (lay) memcpy(liveLaid, sec.livePx, sizeof(liveLaid));
		hud_base_changed(lay && hud.hudBaseKey ? hud.hudBaseKey | HUD_KEY_LIVE : 0);
	}
	/* hud.mapPiece: a box of the map picture on the backdrop */
	if (canvas && h->mapPiece.x1 && sec.mapShownIdx >= 0 && sec.mapW == GBA_W && sec.mapH == GBA_H && map_px(sec.mapShownIdx)) {
		const uint32_t* mp = map_px(sec.mapShownIdx);
		for (int y = h->mapPiece.y0; y <= h->mapPiece.y1; ++y) {
			const int cy = (y - h->mapPiece.y0 + h->mapPiece.y) * 2;
			if (cy < cr0 || cy >= cr1) continue;
			for (int x = h->mapPiece.x0; x <= h->mapPiece.x1; ++x) {
				const uint32_t c = mp[y * GBA_W + x];
				if (!(c >> 24)) continue;
				uint32_t* o = &hud.hudCanvas[cy * HUD_CW + (x - h->mapPiece.x0 + h->mapPiece.x) * 2];
				o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = c;
			}
		}
		hud_base_changed(0);
	}
	/* moved pieces (the scene's, or racing's): how far each goes this frame */
	for (int m = 0; m < HUD_MOVES && racing && first; ++m) {
		if (h->moves[m].rise.over) rise_step(&h->moves[m]);
	}
	HudMoves ms;
	hud_moves(&ms, h, racing, clear);
	/* hud.mapTitleRows: the level's name from the map picture on top, the
	 * HUD that far down */
	int titleDy = h->mapTitleRows && hud.mapTitleN ? hud.mapTitleN + 2 : 0; /* (2 rows apart) */
	const int all = second_fade_all();
	const uint32_t titleLit = (uint32_t) (all >= 0 ? all : sec.gameLit); /* (GEN-30) */
	/* (a kept backdrop still has the name on it: laid over again, the whole canvas would be sent every frame) */
	const bool titleKept = lay && hud.hudBaseKey && hud.hudTitleSerial == hud.hudBaseSerial && hud.hudTitleGen == hud.mapTitleGen;
	for (int y = 0; canvas && y < (h->still.dim ? S_MIN(titleDy, hud.mapTitleN) : titleDy) && !titleKept; ++y) {
		if (y * 2 < cr0 || y * 2 >= cr1) continue;
		for (int x = 0; x < GBA_W; ++x) {
			uint32_t* o = &hud.hudCanvas[y * 2 * HUD_CW + x * 2];
			uint32_t c = hud.mapTitle[y * GBA_W + x];
			if (!lay && titleLit < 256) c = 0xFF000000u | (((c & 0xFF00FFu) * titleLit >> 8) & 0xFF00FFu) | (((c & 0x00FF00u) * titleLit >> 8) & 0x00FF00u);
			o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = c;
		}
	}
	if (titleDy && !titleKept) {
		if (lay && canvas && hud.hudBaseKey) hud_canvas_titled();
		else hud_base_changed(0);
	}
	int rowsNow = hud.hudAlt && h->alt.rows ? h->alt.rows : h->rows;
	hud_put_pieces(ms.moves, ms.in, ms.mosV, clear, ms.moving, ms.dx, ms.dy);
	if (!canvas) return;
	uint32_t* const over = lay ? L->overBegin() : NULL;
	/* hud.mapAt.under: the big map first, in the HUD's own layer (a map pixel 2x2 of the HUD's), so the pieces go
	 * over its dots; hud.mapAt.slide: as far left of its place as the game's slide has it, off the left edge at first */
	const bool under = bigMap && !mapAway && h->mapAt.under && h->mapAt.scale == 2;
	if (under) {
		int w = bx1 - bx0 + 1, hh = by1 - by0 + 1, q, tx, ty;
		map_place(h, bx0, by0, w, hh, &q, &tx, &ty);
		const bool holdDots = run.resumeLeft > 0 && run.mapSaved && rule_count(&h->resumeWith, 1) &&
		                      !oam_rule_shown(&h->resumeWith);
		int gx = tx / 2, gy = ty / 2;
		if (slideDx) gx -= (gx + w * 2) * S_MIN(slideDx, slideW) / slideW;
		for (int y = by0; y <= by1; ++y) {
			for (int x = bx0; x <= bx1; ++x) {
				uint32_t c = (holdDots ? resumeMap : hud.hudPx)[y * GBA_W + x];
				if (hold && hud.mapUndrawn <= 3 && (c & 0xFFFFFF) == clear) c = hud.mapHeld[y * GBA_W + x];
				if ((c & 0xFFFFFF) == clear) continue;
				if (dark) c = hud_dark(c, dark);
				for (int j = 0; j < 4; ++j) {
					int nx = gx + (x - bx0) * 2 + (j & 1), ny = gy + (y - by0) * 2 + (j >> 1);
					if (nx < 0 || nx >= GBA_W || ny < 0 || ny >= GBA_H) continue;
					if (lay) {
						over[ny * GBA_W + nx] = c | 0xFF000000;
						L->overSpan(ny, nx, nx);
					} else if (ny * 2 >= cr0 && ny * 2 < cr1) {
						uint32_t* o = &hud.hudCanvas[ny * 2 * HUD_CW + nx * 2];
						o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = c;
					}
				}
			}
		}
	}
	int drew = 0; /* (the pieces' lit pixels on this screen, but the map's) */
	int movingIdx[HUD_MOVES], nMoving = 0; /* (the pieces that move, to look through for each pixel) */
	for (int m = 0; m < HUD_MOVES; ++m) {
		if (ms.moving[m]) movingIdx[nMoving++] = m;
	}
	for (int y = 0; y < GBA_H; ++y) {
		if (band != HB_ALL) {
			/* (a row whose pixels can't land in these canvas rows, as they
			 * are or moved: passed by) */
			int r = (y + titleDy) * 2;
			bool may = r + 1 >= cr0 && r < cr1;
			for (int m = 0; !may && ms.moves && m < HUD_MOVES; ++m) {
				const HudMove* mv = &ms.moves[m];
				if (!ms.moving[m] || mv->toGame || y < mv->y0 || y > mv->y1) continue;
				int sc = mv->scale > 1 ? mv->scale : 1;
				int rr = (ms.top[m] + ms.dy[m] + (y - ms.top[m]) * sc + titleDy) * 2, rn = 2 * sc;
				if (ms.q[m]) rr = ms.cy[m] + (y - ms.top[m]) * ms.q[m], rn = ms.q[m];
				may = rr + rn - 1 >= cr0 && rr < cr1;
			}
			if (!may) continue;
		}
		if (rowsNow && y >= rowsNow) continue; /* (hud.rows: the game draws the rest) */
		/* (the moving boxes this row meets, and where the sign and the map are not shown) */
		int rowBox[HUD_MOVES], nRowBox = 0;
		for (int k = 0; k < nMoving; ++k) {
			const HudMove* mv = &ms.moves[movingIdx[k]];
			if (y >= mv->y0 && y <= mv->y1) rowBox[nRowBox++] = movingIdx[k];
		}
		bool signRow = sign && y >= h->sign.y0 && y <= h->sign.y1, mapRow = bigMap && y >= by0 && y <= by1;
		/* (the row cut where a box starts or ends: each stretch has one box, or none, and is placed as it is) */
		int cuts[2 * HUD_MOVES + 6], nCuts = 0;
		cuts[nCuts++] = 0;
		for (int k = 0; k < nRowBox; ++k) cuts[nCuts++] = ms.moves[rowBox[k]].x0, cuts[nCuts++] = ms.moves[rowBox[k]].x1 + 1;
		if (signRow) cuts[nCuts++] = h->sign.x0, cuts[nCuts++] = h->sign.x1 + 1;
		if (mapRow) cuts[nCuts++] = bx0, cuts[nCuts++] = bx1 + 1;
		cuts[nCuts++] = GBA_W;
		for (int i = 1; i < nCuts; ++i) {
			int v = cuts[i], j = i;
			for (; j > 0 && cuts[j - 1] > v; --j) cuts[j] = cuts[j - 1];
			cuts[j] = v;
		}
		const uint32_t* const ownRow = &hud.hudPx[y * GBA_W];
		for (int seg = 0; seg + 1 < nCuts; ++seg) {
			int a = S_CLAMP(cuts[seg], 0, GBA_W), b = S_CLAMP(cuts[seg + 1], 0, GBA_W);
			if (a >= b) continue;
			const uint32_t* row = ownRow;
			if (signRow && a >= h->sign.x0 && a <= h->sign.x1) continue;
			if (mapRow && a >= bx0 && a <= bx1) continue;
			int dx = 0, dy = 0, sc = 1, slo = 0, stop = 0, qm = -1;
			bool toGame = false;
			for (int k = 0; k < nRowBox; ++k) {
				const HudMove* mv = &ms.moves[rowBox[k]];
				if (a >= mv->x0 && a <= mv->x1) {
					dx = ms.dx[rowBox[k]], dy = ms.dy[rowBox[k]];
					toGame = mv->toGame; /* (on the game picture, above) */
					if (mv->scale > 1 && !toGame) sc = mv->scale, slo = ms.lo[rowBox[k]], stop = ms.top[rowBox[k]];
					if (ms.q[rowBox[k]] && !toGame) qm = rowBox[k];
					break;
				}
			}
			if (qm >= 0) {
				/* (HudMove.q: each of the piece's pixels q x q canvas pixels) */
				const int q = ms.q[qm], oy = ms.cy[qm] + (y - ms.top[qm]) * q; /* (its own place, the level's name or not) */
				uint32_t turned[GBA_W];
				if (ms.moves[qm].turn) row = turn_border(turned, row, ms.lo[qm], ms.hi[qm], ms.moves[qm].turn, clear);
				for (int x = a; (x = next_lit(row, x, b - 1, clear)) < b; ++x) {
					const int ox = ms.cx[qm] + (x - ms.lo[qm]) * q;
					drew += (row[x] & 0xF0F0F0) != 0;
					const uint32_t c = (dark ? hud_dark(row[x], dark) : row[x]) | 0xFF000000;
					if (lay) {
						/* (twice its size, on whole GBA pixels: 2x2 of the layer's) */
						for (int yy = S_MAX(oy / 2, 0); yy < S_MIN((oy + q) / 2, GBA_H); ++yy) {
							int l = S_MAX(ox / 2, 0), r = S_MIN((ox + q) / 2, GBA_W) - 1;
							for (int xx = l; xx <= r; ++xx) over[yy * GBA_W + xx] = c;
							if (l <= r) L->overSpan(yy, l, r);
						}
						continue;
					}
					for (int yy = S_MAX(oy, cr0); yy < S_MIN(oy + q, cr1); ++yy) {
						for (int xx = S_MAX(ox, 0); xx < S_MIN(ox + q, HUD_CW); ++xx) hud.hudCanvas[yy * HUD_CW + xx] = c;
					}
				}
				continue;
			}
			if (sc > 1) {
				/* (hud.moves' scale: each of the piece's pixels sc x sc second-screen pixels, from its own left
				 * and top as placed) */
				for (int x = a; (x = next_lit(row, x, b - 1, clear)) < b; ++x) {
					int ox = slo + dx + (x - slo) * sc, oy = stop + dy + (y - stop) * sc + titleDy;
					for (int j = 0; j < sc; ++j) {
						int yy = oy + j;
						if (yy < 0 || yy >= GBA_H) continue;
						if (!lay && (yy * 2 + 1 < cr0 || yy * 2 >= cr1)) continue;
						int x0 = S_MAX(ox, 0), x1 = S_MIN(ox + sc, GBA_W);
						if (x0 >= x1) continue;
						for (int xx = x0; xx < x1; ++xx) {
							if (lay) {
								over[yy * GBA_W + xx] = row[x] | 0xFF000000;
							} else {
								uint32_t* o = &hud.hudCanvas[yy * 2 * HUD_CW + xx * 2];
								o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = row[x];
							}
						}
						if (lay) L->overSpan(yy, x0, x1 - 1);
					}
				}
				continue;
			}
			int ny = y + dy;
			if (toGame || ny < 0 || ny >= GBA_H) continue;
			ny += titleDy;
			int lo = S_MAX(a, -dx), hi = S_MIN(b, GBA_W - dx);
			if (ny >= GBA_H || lo >= hi || (!lay && (ny * 2 < cr0 || ny * 2 >= cr1))) continue;
			int first = -1, last = 0;
			for (int x = lo; (x = next_lit(row, x, hi - 1, clear)) < hi;) {
				int e = x + 1;
				while (e < hi && (row[e] & 0xFFFFFF) != clear) ++e;
				for (int i = x; i < e; ++i) {
					uint32_t c = dark ? hud_dark(row[i], dark) : row[i];
					if (lay) {
						over[ny * GBA_W + i + dx] = c | 0xFF000000;
					} else {
						uint32_t* o = &hud.hudCanvas[ny * 2 * HUD_CW + (i + dx) * 2];
						o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = c;
					}
				}
				if (first < 0) first = x;
				drew += (row[x] & 0xF0F0F0) ? e - x : 0;
				last = e - 1;
				x = e;
			}
			if (lay && first >= 0) L->overSpan(ny, first + dx, last + dx);
		}
	}
	if (lay) L->overEnd();
	/* (hud.still.anew: next to nothing of the HUD left for this screen and the game's black: a race's end, not the backdrop alone.
	 * Racing Gears Advance, before its rankings) */
	if (h->still.anew && h->emptyIsOff && !lay && band == HB_ALL && drew < 200 && hud.hudBackValid && mostly_black()) {
		for (size_t i = c0; i < c0 + cn; ++i) hud.hudCanvas[i] = plain;
	}
	if (bigMap && !mapAway && !under) {
		int w = bx1 - bx0 + 1, hh = by1 - by0 + 1, q, tx, ty;
		map_place(h, bx0, by0, w, hh, &q, &tx, &ty);
		/* (hud.resumeWith: back from a pause, the dots the map had, till the game draws its sprites again) */
		const bool holdDots = run.resumeLeft > 0 && run.mapSaved && rule_count(&h->resumeWith, 1) &&
		                      !oam_rule_shown(&h->resumeWith);
		if (lay) {
			/* (the map's own picture, put on by the app at q to a pixel) */
			int stride = 0;
			uint32_t* box = L->mapBox(w, hh, &stride);
			if (!box) {
				L->mapOff();
				return;
			}
			for (int y = by0; y <= by1; ++y) {
				for (int x = bx0; x <= bx1; ++x) {
					uint32_t c = (holdDots ? resumeMap : hud.hudPx)[y * GBA_W + x];
					if (hold && hud.mapUndrawn <= 3 && (c & 0xFFFFFF) == clear) c = hud.mapHeld[y * GBA_W + x];
					box[(y - by0) * stride + x - bx0] = (c & 0xFFFFFF) == clear ? 0 : (dark ? hud_dark(c, dark) : c) | 0xFF000000;
				}
			}
			L->mapEnd(w, hh, (HudRect) { tx, ty, w * q, hh * q });
			return;
		}
		for (int y = by0; y <= by1; ++y) {
			for (int x = bx0; x <= bx1; ++x) {
				uint32_t c = (holdDots ? resumeMap : hud.hudPx)[y * GBA_W + x];
				/* (the dots on the map held; not once the game's stopped
				 * drawing it, as a Grand Prix ends) */
				if (hold && hud.mapUndrawn <= 3 && (c & 0xFFFFFF) == clear) c = hud.mapHeld[y * GBA_W + x];
				if ((c & 0xFFFFFF) == clear) continue;
				if (dark) c = hud_dark(c, dark);
				for (int j = 0; j < q; ++j) {
					int row = ty + (y - by0) * q + j;
					if (row < cr0 || row >= cr1) continue;
					uint32_t* o = &hud.hudCanvas[row * HUD_CW + tx + (x - bx0) * q];
					for (int i = 0; i < q; ++i) o[i] = c;
				}
			}
		}
	}
	if (lay) L->mapOff(); /* (no big map this frame) */
	if (h->logoBelow && h->bgLive.layers && kbgp) {
		/* the picture held for the fade out, and the fade in from idle */
		memcpy(kbg.live, hud.hudCanvas, sizeof(kbg.live));
		if (hud.kbgT < KBG_FULL) kbg_blend(hud.hudCanvas, hud.kbgT), hud_base_changed(0);
	}
}

/* What hud_compose puts back onto the game picture (the sign, the moves'
 * toGame pieces), onto it again for a frame the module doesn't step (a
 * frontend's speculative frame or replay): from that frame's HUD layer, with
 * the HUD as the last update_hud left it, which this doesn't change */
void hud_game_pieces(void) {
	if (!hud.hudProf || !hud.composed) return;
	const typeof(hud.hudProf->hud)* h = &hud.hudProf->hud;
	if (hud_from_state(h)) return; /* (hud.statePic: none on a pause's game screen) */
	uint32_t clear = emu_hud_clear();
	bool racing = !hud.hudScene && memprobes_match(h->layout, 4, sec.emu);
	HudMoves ms;
	hud_sign(h, racing, clear);
	hud_moves(&ms, h, racing, clear);
	for (int y = 0; ms.moves && y < GBA_H; ++y) {
		for (int x = 0; x < GBA_W; ++x) {
			uint32_t c = hud.hudPx[y * GBA_W + x];
			int m = (c & 0xFFFFFF) == clear ? -1 : hud_move_at(&ms, x, y);
			if (m < 0 || !ms.moves[m].toGame) continue;
			int nx = x + ms.dx[m], ny = y + ms.dy[m];
			if (nx >= 0 && nx < GBA_W && ny >= 0 && ny < GBA_H) emu_fb_put(sec.emu, nx, ny, c); /* back onto the game picture */
		}
	}
	for (int m = 0; ms.moves && m < HUD_MOVES; ++m) {
		const HudMove* mv = &ms.moves[m];
		if (!ms.moving[m] || !mv->copy) continue;
		for (int y = S_MAX(mv->y0, 0); y <= S_MIN(mv->y1, GBA_H - 1); ++y) {
			for (int x = S_MAX(mv->x0, 0); x <= S_MIN(mv->x1, GBA_W - 1); ++x) {
				uint32_t c = hud.hudPx[y * GBA_W + x];
				int nx = x + ms.dx[m], ny = y + ms.dy[m];
				if ((c & 0xFFFFFF) != clear && nx >= 0 && nx < GBA_W && ny >= 0 && ny < GBA_H) emu_fb_put(sec.emu, nx, ny, c);
			}
		}
	}
}

/* The BG layers whose tile maps mostly use palettes below pal (shown or
 * not: one turned on next frame is filled already) */
static unsigned effect_bgs(int pal) {
	const uint16_t* vram = emu_vram(sec.emu);
	unsigned m = 0;
	for (int i = 0; i < 4; ++i) {
		uint16_t cnt = emu_read16(sec.emu, 0x04000008 + i * 2);
		int n = 1024 * ((cnt >> 14) == 0 ? 1 : (cnt >> 14) == 3 ? 4 : 2);
		const uint16_t* map = vram + ((cnt >> 8) & 31) * 1024;
		int low = 0, high = 0;
		for (int j = 0; j < n && ((cnt >> 8) & 31) * 1024 + j < 0x8000; ++j) {
			if (!(map[j] & 0x3FF)) continue;
			if ((map[j] >> 12) < pal) ++low;
			else ++high;
		}
		if (low > high) m |= 1u << i;
	}
	return m;
}

/* hud.overMap: this frame's HUD pieces into pieces[]; true if one changed. */
static bool hud_take_pieces(const typeof(hud.hudProf->hud)* h) {
	uint32_t clear = emu_hud_clear();
	bool changed = false, seen[4] = { false };
	int found[4][4];
	if (h->findPieces) h->findPieces(sec.emu, hud.hudPx, clear, found);
	for (int m = 0; m < 4; ++m) {
		const HudMove* mv = &h->moves[m];
		Piece* pc = &hud.pieces[m];
		if ((!mv->how && !mv->vhow && !mv->asIs) || mv->toGame) continue; /* (toGame: the game screen's, a boss's bar) */
		int bx0 = mv->x0, by0 = mv->y0, bx1 = mv->x1, by1 = mv->y1;
		if (h->findPieces) bx0 = found[m][0], by0 = found[m][1], bx1 = found[m][2], by1 = found[m][3];
		int lo = GBA_W, hi = -1, top = GBA_H, bot = -1;
		for (int y = S_MAX(by0, 0); y <= S_MIN(by1, GBA_H - 1); ++y) {
			for (int x = S_MAX(bx0, 0); x <= S_MIN(bx1, GBA_W - 1); ++x) {
				if ((hud.hudPx[y * GBA_W + x] & 0xFFFFFF) == clear) continue;
				lo = S_MIN(lo, x), hi = S_MAX(hi, x), top = S_MIN(top, y), bot = S_MAX(bot, y);
			}
		}
		if (hi < 0) {
			/* not there: the last one stays (one that follows another goes
			 * when that one is there without it) */
			if (mv->follow && pc->valid && seen[mv->follow - 1]) pc->valid = false, changed = true;
			if (mv->settle) pc->still = 0;
			if (mv->dropAfter && pc->valid && ++pc->gone >= mv->dropAfter) pc->valid = false, changed = true;
			continue;
		}
		seen[m] = true;
		pc->gone = 0;
		if (!mv->latch && (pc->sx != lo || pc->sy != top)) changed = true; /* (its followers move) */
		if (!mv->latch) pc->sx = lo, pc->sy = top;
		if (pc->atBottom != (bot == GBA_H - 1)) pc->atBottom = bot == GBA_H - 1, changed = true;
		static uint32_t cut[GBA_W * GBA_H];
		int w = hi - lo + 1, hh = bot - top + 1;
		for (int y = 0; y < hh; ++y) {
			for (int x = 0; x < w; ++x) {
				uint32_t c = hud.hudPx[(top + y) * GBA_W + lo + x];
				cut[y * w + x] = (c & 0xFFFFFF) == clear ? 0 : c | 0xFF000000;
			}
		}
		size_t n = (size_t) w * hh * 4;
		if (mv->latch) {
			/* only for a new value, once it's held still for 8 frames (in
			 * the same place, the same size: it may animate, as the CO
			 * power meter does when it's full) */
			uint32_t key = emu_read8(sec.emu, mv->latch);
			if (pc->valid && key == pc->key && !pc->stale) continue;
			bool same = pc->cw == w && pc->ch == hh && pc->cx == lo && pc->cy == top;
			pc->still = same ? pc->still + 1 : 0;
			pc->cw = w, pc->ch = hh, pc->cx = lo, pc->cy = top;
			if (pc->still < 8) continue;
			pc->key = key;
		} else if (pc->valid && pc->w == w && pc->h == hh && !memcmp(pc->px, cut, n)) {
			continue;
		} else if (mv->settle) {
			bool same = pc->cw == w && pc->ch == hh && !memcmp(pc->cand, cut, n);
			pc->still = same ? pc->still + 1 : 0;
			pc->cw = w, pc->ch = hh;
			memcpy(pc->cand, cut, n);
			if (pc->still < mv->settle) continue;
		}
		pc->valid = true;
		pc->stale = false;
		pc->w = w, pc->h = hh;
		memcpy(pc->px, cut, n);
		changed = true;
		if (mv->clears) {
			for (int o = 0; o < 4; ++o) {
				if (o != m) hud.pieces[o].valid = false, hud.pieces[o].still = 0;
			}
		}
	}
	return changed;
}

/* A checksum of text BG `bg`'s map (its first screen block) and the colours it uses */
static uint32_t bg_hash(int bg) {
	const uint16_t* vram = emu_vram(sec.emu);
	if (!vram) return 0;
	uint16_t cnt = emu_read16(sec.emu, 0x04000008 + bg * 2);
	const uint16_t* map = vram + ((cnt >> 8) & 0x1F) * 0x400;
	uint32_t h = 2166136261u, banks = 0;
	for (int i = 0; i < 0x400; ++i) h = (h ^ map[i]) * 16777619u, banks |= 1u << (map[i] >> 12);
	for (int c = 0; c < 256; ++c) {
		if ((cnt & 0x80) || (banks >> (c >> 4) & 1)) h = (h ^ emu_read16(sec.emu, 0x05000000 + c * 2)) * 16777619u;
	}
	return h;
}

/* hud.gameBack: a take is kept if almost nothing is drawn inside `empty` and it's the same as the one before (the colours
 * can come a few frames after the tiles), or after four that differ (three when stale) so a layer that never settles
 * still gets one */
static void game_back_take(void) {
	uint32_t clear = emu_hud_clear();
	const typeof(hud.hudProf->hud.gameBack->empty)* b = &hud.hudProf->hud.gameBack->empty;
	gb.grab = false;
	int drawn = 0;
	for (int y = b->y0; y <= b->y1 && b->x1 > b->x0; ++y) {
		for (int x = b->x0; x <= b->x1; ++x) drawn += (hud.hudGrab[y * GBA_W + x] & 0xFFFFFF) != clear;
	}
	if (drawn > (b->x1 - b->x0 + 1) * (b->y1 - b->y0 + 1) / 50) {
		if (sec.debug)
			fprintf(stderr, "frame %llu: game backdrop not taken: %d pixels inside\n", (unsigned long long) sec.frame, drawn);
		return;
	}
	for (int i = 0; i < GBA_W * GBA_H; ++i) hud.hudGrab[i] = (hud.hudGrab[i] & 0xFFFFFF) == clear ? 0xFF000000 : hud.hudGrab[i];
	bool same = gb.cands && !memcmp(hud.hudGrab, gb.cand, sizeof(hud.hudGrab));
	memcpy(gb.cand, hud.hudGrab, sizeof(hud.hudGrab));
	if (!same && ++gb.cands < (gb.stale ? 3 : 4)) return;
	memcpy(gb.px, hud.hudGrab, sizeof(hud.hudGrab));
	gb.have = gb.fresh = true;
	if (sec.debug) fprintf(stderr, "frame %llu: game backdrop taken\n", (unsigned long long) sec.frame);
}

/* The gameBack layers to take: the lowest (the frame) with nothing inside `empty`, and those above it alike (not one
 * already holding the next microgame's picture) */
static unsigned game_back_layers(void) {
	const HudGameBack* g = hud.hudProf->hud.gameBack;
	int area = (g->empty.x1 - g->empty.x0 + 1) * (g->empty.y1 - g->empty.y0 + 1);
	unsigned m = 0;
	for (int bg = 0; bg < 4; ++bg) {
		if (!(g->bgMask >> bg & 1)) continue;
		int see = bg_pixels(bg, g->empty.x0, g->empty.y0, g->empty.x1, g->empty.y1, NULL);
		bool empty = see >= 0 && area - see <= area / 50;
		if (!m && !empty) return 0;
		if (empty) m |= 1u << bg;
	}
	return m;
}

static uint32_t rgb555(uint16_t c) {
	uint32_t r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31;
	return 0xFF000000 | (b << 3 | b >> 2) << 16 | (g << 3 | g >> 2) << 8 | (r << 3 | r >> 2);
}

static uint32_t tint_colour(int i) {
	int n = hud.hudProf->hud.gameBack->tint.frames;
	float t = n > 0 ? S_CLAMP((float) tint.step / n, 0.0f, 1.0f) : 1.0f;
	t = t * t * (3 - 2 * t);
	uint32_t c = 0xFF000000;
	for (int sh = 0; sh < 24; sh += 8) {
		float a = tint.from[i] >> sh & 0xFF, b = tint.to[i] >> sh & 0xFF;
		c |= (uint32_t) lroundf(a + (b - a) * t) << sh;
	}
	return c;
}

/* the game fades the frame's colours with the whole picture: follow its copy of them at `pal` and blend each change in */
static void game_back_tint_step(void) {
	const typeof(hud.hudProf->hud.gameBack->tint)* t = &hud.hudProf->hud.gameBack->tint;
	if (!t->pal) return;
	if (!memprobes_match(t->when, 2, sec.emu)) {
		tint.step = -1, tint.loaded = false;
		return;
	}
	uint32_t now[16];
	memcpy(tint.live[1], tint.live[0], sizeof(tint.live[0]));
	for (int i = 0; i < 16; ++i)
		now[i] = rgb555(emu_read16(sec.emu, t->pal + i * 2)),
		tint.live[0][i] = rgb555(emu_read16(sec.emu, 0x05000000 + i * 2));
	if (tint.step < 0) memcpy(tint.to, now, sizeof(now)), tint.step = t->frames, tint.trusted = tint.loaded, tint.loaded = false;
	if (memcmp(now, tint.to, sizeof(now))) {
		/* (the first colours as the frame's layer comes up in play are the arrival's or the boss's: from `fade`, as
		 * the game's own frame is until then) */
		for (int i = 0; i < 16; ++i) tint.from[i] = tint.trusted ? tint_colour(i) : rgb555(t->fade);
		memcpy(tint.to, now, sizeof(now));
		tint.step = 0;
		tint.trusted = true;
	} else {
		tint.step = S_MIN(tint.step + 1, t->frames);
	}
}

/* (a layer already holding the next microgame's picture isn't the frame: that has nothing inside `empty`) */
static bool tint_frame(void) {
	const HudGameBack* g = hud.hudProf->hud.gameBack;
	if (!g->tint.pal || tint.step < 0 || !tint.trusted) return false;
	if (bg_pixels(__builtin_ctz(g->bgMask), 0, 0, GBA_W - 1, GBA_H - 1, tint.idx) < 0) return false;
	int inside = 0, outside = 0, in = 0, out = 0;
	for (int y = 0; y < GBA_H; ++y) {
		for (int x = 0; x < GBA_W; ++x) {
			bool drawn = tint.idx[y * GBA_W + x] != 0;
			if (x >= g->empty.x0 && x <= g->empty.x1 && y >= g->empty.y0 && y <= g->empty.y1) ++in, inside += drawn;
			else if (x < g->liftTo.x0 || x > g->liftTo.x1 || y < g->liftTo.y0 || y > g->liftTo.y1) ++out, outside += drawn;
		}
	}
	return inside <= in / 50 && out - outside <= out / 50;
}

static void game_back_tint_draw(void) {
	if (!tint_frame()) return;
	uint32_t pal[16];
	for (int i = 0; i < 16; ++i) pal[i] = tint_colour(i);
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		int c = tint.idx[i];
		gb.px[i] = !c ? 0xFF000000 : c < 16 ? pal[c] : rgb555(emu_read16(sec.emu, 0x05000000 + c * 2));
	}
	gb.have = true;
}

/* The game's own fade into or out of an in-between (bank 0 on its way between `pal` and `fade`): the frame's colours
 * held there, so it doesn't dip into `fade` either side of the held picture (mid-frame, so this frame's or the last's) */
static void game_back_tint_hold(void) {
	const typeof(hud.hudProf->hud.gameBack->tint)* t = &hud.hudProf->hud.gameBack->tint;
	if (!t->fade || tint.step < 0 || !tint.trusted) return;
	uint32_t f = rgb555(t->fade), held[16];
	bool moved = false, faded = true;
	for (int i = 0; i < 16; ++i) {
		moved |= tint.live[0][i] != tint.to[i], faded &= tint.live[0][i] == f;
		for (int sh = 0; sh < 24; sh += 8) {
			int l = tint.live[0][i] >> sh & 0xFF, a = tint.to[i] >> sh & 0xFF, b = f >> sh & 0xFF;
			if (l < S_MIN(a, b) || l > S_MAX(a, b)) return;
		}
	}
	if (!moved || faded || !tint_frame()) return;
	unsigned used = 0; /* (the frame's own colours: not the microgame's picture where it comes into that band) */
	for (int i = 0; i < GBA_W * GBA_H; ++i) used |= tint.idx[i] < 16 ? 1u << tint.idx[i] : 0;
	for (int i = 0; i < 16; ++i) held[i] = tint_colour(i);
	const uint32_t* fb = emu_fb(sec.emu);
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		if (!tint.idx[i]) continue;
		uint32_t px = fb[i] & 0xFFFFFF;
		for (int c = 1; c < 16; ++c) {
			if (!(used >> c & 1) || (px != (tint.live[0][c] & 0xFFFFFF) && px != (tint.live[1][c] & 0xFFFFFF))) continue;
			emu_fb_put(sec.emu, i % GBA_W, i / GBA_W, held[c]);
			break;
		}
	}
}

/* hud.gameBack: the held picture where the game screen drew nothing (or black, none taken yet), and the `lift`
 * sprites over it, centred and scaled */
static void game_back_apply(void) {
	const HudGameBack* g = hud.hudProf->hud.gameBack;
	const uint32_t* fb = emu_fb(sec.emu);
	uint32_t clear = emu_hud_clear();
	enum { LIFTS = sizeof g->lift / sizeof g->lift[0] };
	int box[LIFTS][4], n = 0;
	for (; n < LIFTS && rule_count(&g->lift[n].which, 1); ++n) {
		int* b = box[n];
		if (!oam_rule_box(&g->lift[n].which, b)) {
			b[2] = -1;
			continue;
		}
		/* (grown by 8 pixels, OAM being maybe a frame ahead of the picture, then shrunk to what's drawn) */
		int x0 = S_MAX(b[0] - 8, 0), y0 = S_MAX(b[1] - 8, 0), x1 = S_MIN(b[2] + 8, GBA_W - 1), y1 = S_MIN(b[3] + 8, GBA_H - 1);
		b[0] = GBA_W, b[1] = GBA_H, b[2] = b[3] = -1;
		for (int y = y0; y <= y1; ++y) {
			for (int x = x0; x <= x1; ++x) {
				if ((fb[y * GBA_W + x] & 0xFFFFFF) == clear) continue;
				b[0] = S_MIN(b[0], x), b[1] = S_MIN(b[1], y), b[2] = S_MAX(b[2], x), b[3] = S_MAX(b[3], y);
			}
		}
	}
	uint32_t* out = gb.out;
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		int x = i % GBA_W, y = i / GBA_W;
		bool lifted = false;
		for (int k = 0; k < n && !lifted; ++k) lifted = x >= box[k][0] && x <= box[k][2] && y >= box[k][1] && y <= box[k][3];
		out[i] = (fb[i] & 0xFFFFFF) != clear && !lifted ? fb[i] : gb.have ? gb.px[i] : 0xFF000000;
	}
	for (int k = 0; k < n; ++k) {
		if (box[k][2] < 0) continue;
		int w = box[k][2] - box[k][0] + 1, h = box[k][3] - box[k][1] + 1;
		int s = S_MAX(S_MIN(g->lift[k].scale,
		                    S_MIN((g->liftTo.x1 - g->liftTo.x0 + 1) / w, (g->liftTo.y1 - g->liftTo.y0 + 1) / h)),
		              1);
		int ox = g->liftTo.x0 + (g->liftTo.x1 - g->liftTo.x0 + 1 - w * s) / 2,
		    oy = g->liftTo.y0 + (g->liftTo.y1 - g->liftTo.y0 + 1 - h * s) / 2;
		for (int y = 0; y < h * s; ++y) {
			for (int x = 0; x < w * s; ++x) {
				uint32_t c = fb[(box[k][1] + y / s) * GBA_W + box[k][0] + x / s];
				if ((c & 0xFFFFFF) != clear && ox + x >= 0 && ox + x < GBA_W && oy + y >= 0 && oy + y < GBA_H)
					out[(oy + y) * GBA_W + ox + x] = c;
			}
		}
	}
	emu_fb_set(sec.emu, out);
	gb.lifted = false;
	for (int k = 0; k < n; ++k) gb.lifted |= box[k][2] >= 0;
}

/* the faces that react are drawn on the scene: a copy of their box, as just composed, goes over the held picture,
 * where the player looks */
static void game_hud_box_apply(void) {
	const HudGameBack* g = hud.hudProf->hud.gameBack;
	/* (the app's layers have the HUD's pieces apart from hudCanvas) */
	if (!gb.drawn || !gb.have || gb.lifted || !hud.hudShown || sec.logoForced || hud.hooks.layers) return;
	for (size_t n = 0; n < sizeof(g->hudBox) / sizeof(g->hudBox[0]); ++n) {
		const typeof(g->hudBox[0])* b = &g->hudBox[n];
		if (!b->scale || !memprobes_match(b->when, 4, sec.emu)) continue;
		bool with = !rule_count(b->with, 2);
		for (int i = 0; i < rule_count(b->with, 2) && !with; ++i) with = oam_rule_shown(&b->with[i]);
		if (!with) continue;
		int w = b->x1 - b->x0 + 1, h = b->y1 - b->y0 + 1, s = b->scale;
		int ox = g->liftTo.x0 + (g->liftTo.x1 - g->liftTo.x0 + 1 - w * s) / 2,
		    oy = g->liftTo.y0 + (g->liftTo.y1 - g->liftTo.y0 + 1 - h * s) / 2;
		for (int y = 0; y < h * s; ++y) {
			for (int x = 0; x < w * s; ++x) {
				uint32_t c = hud.hudCanvas[(b->y0 + y / s) * 2 * HUD_CW + (b->x0 + x / s) * 2]; /* (a GBA pixel is 2x2 there) */
				int lo = S_MIN(S_MIN(c & 0xFF, c >> 8 & 0xFF), c >> 16 & 0xFF),
				    hi = S_MAX(S_MAX(c & 0xFF, c >> 8 & 0xFF), c >> 16 & 0xFF);
				if (hi - lo < b->minColour || ox + x < 0 || ox + x >= GBA_W || oy + y < 0 || oy + y >= GBA_H) continue;
				emu_fb_put(sec.emu, ox + x, oy + y, c | 0xFF000000);
			}
		}
		return;
	}
}

/* the game screen's picture as the other layer comes on is what moves (or the live one, if that is dark): keep it before
 * the HUD takes the scene over */
static void slide_begin(void) {
	if (!sec.cfg->map || hud.hooks.layers) return; /* (the app's layers: the plain cut) */
	if (!slide.held) {
		const size_t n = (size_t) HUD_CW * HUD_CH;
		slide.held = malloc((4 * n + GBA_W * GBA_H) * sizeof(uint32_t));
		if (!slide.held) return;
		slide.back = slide.held + n, slide.pic = slide.back + n, slide.canvas = slide.pic + n, slide.game = slide.canvas + n;
	}
	const uint32_t* fb = emu_fb(sec.emu);
	int lit = 0;
	for (int i = 0; i < GBA_W * GBA_H; ++i) lit += S_MAX(S_MAX(fb[i] & 0xFF, fb[i] >> 8 & 0xFF), fb[i] >> 16 & 0xFF) > 16;
	/* (a dark picture: the arrival begins from black, so the live picture is what slides) */
	slide.live = lit < GBA_W * GBA_H / 8;
	if (sec.debug)
		fprintf(stderr, "frame %llu: slide begins: %d of %d pixels lit\n", (unsigned long long) sec.frame, lit, GBA_W * GBA_H);
	for (int y = 0; y < HUD_CH; ++y) {
		for (int x = 0; x < HUD_CW; ++x) slide.held[y * HUD_CW + x] = fb[y / 2 * GBA_W + x / 2] | 0xFF000000;
	}
	for (int i = 0; i < HUD_CW * HUD_CH; ++i) slide.back[i] = second_idle_back();
	logo_draw(slide.back, HUD_CW, HUD_CH, HUD_CW / GBA_W, 0, LOGO_IDLE);
	slide.down = !sec.cfg->swap;
	slide.step = 0;
	slide.fresh = true;
}

/* (the two screens' pictures of one moving picture are made together, so it crosses the seam in step) */
static void slide_step(void) {
	const typeof(hud.hudProf->hud.slide)* sl = &hud.hudProf->hud.slide;
	if (!hud.hudOn || !hud.hudShown || sec.logoForced) {
		if (sec.debug)
			fprintf(stderr, "frame %llu: slide: cut (HUD %d shown %d logo %d)\n", (unsigned long long) sec.frame, hud.hudOn,
			        hud.hudShown, sec.logoForced);
		slide.step = -1; /* (the HUD went, or the logo came back: the plain cut) */
		return;
	}
	int n = sl->frames, k = ++slide.step;
	float u = 1.0f - (float) k / n;
	int off = (int) lroundf(GBA_H * (1.0f - u * u * u)); /* GBA pixels moved, easing out */
	/* the live picture's share, 256ths */
	int a = slide.live ? 256 : sl->lit ? S_CLAMP((k - (n - sl->lit)) * 256 / sl->lit, 0, 256) : 0;
	for (int i = 0; i < HUD_CW * HUD_CH; ++i) {
		uint32_t h = slide.held[i], l = hud.hudCanvas[i], c = 0xFF000000;
		for (int sh = 0; sh < 24; sh += 8) c |= (((h >> sh & 0xFF) * (256 - a) + (l >> sh & 0xFF) * a) >> 8) << sh;
		slide.pic[i] = c;
	}
	for (int y = 0; y < GBA_H; ++y) {
		int p = slide.down ? y - off : y + off;
		for (int x = 0; x < GBA_W; ++x)
			slide.game[y * GBA_W + x] = p >= 0 && p < GBA_H ? slide.pic[p * 2 * HUD_CW + x * 2] : 0xFF000000;
	}
	for (int y = 0; y < HUD_CH; ++y) {
		int p = slide.down ? y + HUD_CH - off * 2 : y + off * 2 - HUD_CH;
		memcpy(&slide.canvas[y * HUD_CW], p >= 0 && p < HUD_CH ? &slide.pic[p * HUD_CW] : &slide.back[y * HUD_CW], HUD_CW * 4);
	}
	hud.hooks.presentHud(slide.canvas);
	hud.gameShown = slide.game;
	if (k >= n) slide.step = -1;
}

static const uint32_t* replay_at(int k) {
	return rp.pic + (size_t) ((rp.head - rp.n + k + rp.cap) % rp.cap) * GBA_W * GBA_H;
}

static void replay_record(const typeof(hud.hudProf->hud)* h) {
	if (hud.hooks.layers) return; /* (the app's layers have the HUD's pieces apart from hudCanvas) */
	if (!rp.pic) {
		rp.cap = S_MIN(h->replay.frames, REPLAY_MAX);
		rp.pic = malloc(((size_t) rp.cap * GBA_W * GBA_H + HUD_CW * HUD_CH) * 4);
		if (!rp.pic) return;
		rp.head = rp.n = 0;
	}
	if (rp.brk) rp.n = 0, rp.brk = false;
	/* (the top byte is the renderer's layer flags: the same colour can differ there) */
	uint32_t* p = rp.pic + (size_t) rp.head * GBA_W * GBA_H;
	for (int y = 0; y < GBA_H; ++y) {
		for (int x = 0; x < GBA_W; ++x) p[y * GBA_W + x] = hud.hudCanvas[y * 2 * HUD_CW + x * 2] | 0xFF000000;
	}
	rp.head = (rp.head + 1) % rp.cap;
	rp.n = S_MIN(rp.n + 1, rp.cap);
	rp.mode = 0;
}

/* a scene that came round to the same picture loops; one that never does (rain) goes back and forth, if the profile says so */
static void replay_arm(const typeof(hud.hudProf->hud)* h) {
	const size_t sz = (size_t) GBA_W * GBA_H * 4;
	const uint32_t* last = replay_at(rp.n - 1);
	const typeof(h->replay.swing)* sw = &h->replay.swing;
	rp.mode = -1;
	if (sw->when[0].addr && memprobes_match(sw->when, 1, sec.emu)) {
		int w = S_MIN(sw->frames, rp.n);
		if (w < 8) return;
		for (int k = 0; k < w; ++k) {
			const uint32_t* p = replay_at(rp.n - w + k);
			int best = INT_MAX;
			for (int d = -2; d <= 2; ++d) {
				int miss = 0;
				for (int y = sw->y + 2; y < GBA_H - 2; ++y) {
					for (int x = sw->x0; x <= sw->x1; ++x) miss += p[y * GBA_W + x] != last[(y - d) * GBA_W + x];
				}
				if (miss < best) best = miss, rp.shift[k] = (int8_t) d;
			}
		}
		rp.mode = 2, rp.len = w, rp.pos = w - 1, rp.dir = -1;
	} else {
		/* (where the last picture came before, the frames after it lead back to it) */
		for (int p = 2; p < rp.n && rp.mode < 0; ++p) {
			if (memcmp(replay_at(rp.n - 1 - p), last, sz)) continue;
			bool moves = false;
			for (int k = rp.n - p; k < rp.n - 1 && !moves; ++k) moves = memcmp(replay_at(k), last, sz) != 0;
			if (moves) rp.mode = 1, rp.len = p, rp.pos = p - 1;
		}
	}
	if (sec.debug) {
		if (rp.mode == 1)
			fprintf(stderr, "frame %llu: scene replayed: a loop of %d frames\n", (unsigned long long) sec.frame, rp.len);
		else if (rp.mode == 2)
			fprintf(stderr, "frame %llu: scene replayed: back and forth over %d frames\n", (unsigned long long) sec.frame,
			        rp.len);
		else
			fprintf(stderr, "frame %llu: scene replayed: no loop in %d frames, held\n", (unsigned long long) sec.frame, rp.n);
	}
}

/* (a state load or a rewind step: the pictures kept are another moment's, and a replayed one mustn't stay on the screen) */
static void replay_reset(void) {
	if (rp.mode > 0 && hud.hudShown && !hud.hooks.layers) present_canvas();
	rp.n = 0, rp.mode = 0;
}

/* while the game holds the HUD picture the scene would freeze: show the next replayed one instead */
static void replay_step(const typeof(hud.hudProf->hud)* h) {
	if (!h->replay.frames || hud.composed || hud.hooks.layers) return;
	if (!hud.hudShown) {
		rp.n = 0, rp.mode = 0;
		return;
	}
	rp.brk = true;
	if (!rp.pic || !rp.n || !memprobes_match(h->replay.when, 2, sec.emu)) return;
	if (rp.mode == 0) replay_arm(h);
	if (rp.mode < 0) return;
	if (rp.mode == 1) {
		rp.pos = (rp.pos + 1) % rp.len;
	} else {
		if (rp.pos + rp.dir < 0 || rp.pos + rp.dir >= rp.len) rp.dir = -rp.dir;
		rp.pos += rp.dir;
	}
	const uint32_t* last = replay_at(rp.n - 1);
	const uint32_t* p = replay_at(rp.n - rp.len + rp.pos);
	uint32_t* c = rp.pic + (size_t) rp.cap * GBA_W * GBA_H;
	for (int y = 0; y < GBA_H; ++y) {
		const uint32_t* row = p + y * GBA_W;
		if (rp.mode == 2 && y >= h->replay.swing.y) row = last + S_CLAMP(y - rp.shift[rp.pos], 0, GBA_H - 1) * GBA_W;
		for (int x = 0; x < GBA_W; ++x) {
			uint32_t* o = &c[y * 2 * HUD_CW + x * 2];
			o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = row[x];
		}
	}
	hud.hooks.presentHud(c);
}

/* After each frame: show the HUD it drew, and decide whether the next
 * one is split. A frame is shown only if it was split and still looks like
 * racing (the first pause-menu frame is split too, and is dropped). */

/* ---- MapProfile.blackShot: the game screen as a pause begins, in greys, in place of the HUD's picture (Jet Grind Radio,
 * JGR-4). One gives way to the other only in the black between: out with the game screen, in with it */
static struct {
	bool have;     /* px is this pause's */
	bool play;     /* the game was seen playing (a state saved paused hasn't its moment on the screen) */
	bool on;       /* it's the one up, not the HUD's picture */
	int lit;       /* how bright what's up is, 0 to 256 */
	int waited;    /* frames in the black with the game screen up again */
	int gone;      /* frames there's been no HUD picture to go back to */
	uint8_t px[GBA_W * GBA_H];
} shot;
#define SHOT_OUT 18 /* the game's own pace: black in 15 frames */
#define SHOT_IN 16
bool hud_shot_step(bool paused) {
	if (hud_layers()) return false;
	if (!paused) shot.play = true;
	if (paused && !shot.have && shot.play) {
		const uint32_t* fb = emu_fb(sec.emu);
		for (int i = 0; i < GBA_W * GBA_H; ++i) shot.px[i] = (uint8_t) (((fb[i] & 0xFF) * 77 + (fb[i] >> 8 & 0xFF) * 150 + (fb[i] >> 16 & 0xFF) * 29) >> 8);
		shot.have = true, shot.on = false, shot.lit = 256, shot.waited = 0;
	}
	if (!shot.have) return false;
	const bool black = second_game_black();
	/* (the game's own state is neither in the black on the way in: said once the game screen is up again) */
	if (black) paused = true;
	shot.gone = paused || hud.hudShown ? 0 : shot.gone + 1;
	const int was = shot.lit;
	bool first = false;
	if (shot.on != paused && shot.lit > 0) {
		shot.lit = S_MAX(0, shot.lit - SHOT_OUT);
	} else if (shot.on && paused && shot.lit > 0 && second_fading_out()) {
		/* (the pause closing: with the game screen; the pause is over only in the black) */
		shot.lit = S_MIN(shot.lit, sec.gameLit), shot.waited = 0;
	} else if (shot.lit < 256) {
		if (shot.lit == 0 && shot.on != paused) shot.on = paused, first = true, shot.waited = paused ? 6 : 0;
		if (shot.lit > 0 || (!black && (!paused || ++shot.waited > 6))) shot.lit = S_MIN(256, shot.lit + SHOT_IN);
	}
	/* (back to the HUD's picture, or gone from the game to the logo) */
	if (!paused && ((!shot.on && (shot.lit == 256 || shot.gone > 20)) || (shot.lit <= SHOT_IN && sec.logoForced))) {
		shot.have = false;
		return false;
	}
	static uint32_t c[HUD_CW * HUD_CH];
	if (shot.lit != was || first || !shot.on || hud.hudOn) {
		const uint32_t k = (uint32_t) shot.lit;
		for (int y = 0; y < HUD_CH; ++y) {
			for (int x = 0; x < HUD_CW; ++x) {
				const uint32_t p = shot.on ? shot.px[y / 2 * GBA_W + x / 2] * 0x010101u : hud.hudShown ? hud.hudCanvas[y * HUD_CW + x] : 0;
				c[y * HUD_CW + x] = 0xFF000000 | (((p & 0xFF00FF) * k >> 8) & 0xFF00FF) | (((p & 0x00FF00) * k >> 8) & 0x00FF00);
			}
		}
		hud.hooks.presentHud(c);
	}
	return true;
}
bool hud_shot_up(void) {
	return shot.have;
}
const uint8_t* hud_shot(void) {
	return shot.have ? shot.px : NULL;
}
void hud_shot_loaded(const uint8_t* px) {
	shot.play = false, shot.have = shot.on = px != NULL, shot.lit = px ? 255 : 256, shot.waited = 7; /* (whole at the next frame) */
	if (px) memcpy(shot.px, px, sizeof(shot.px));
}

/* hud.gameHold: the game screen's last picture without the HUD, till the game's own pause page is up */
static struct { uint32_t* pic; int have, at, shown; } gh; /* the last two (have, up to 2): the newest can have the page half painted in already */
void hud_game_hold(void) {
	const typeof(hud.hudProf->hud.gameHold)* g = &hud.hudProf->hud.gameHold;
	if (!g->when.addr || hud.hooks.layers) return;
	if (!memprobes_match(&g->when, 1, sec.emu)) {
		gh.shown = 0;
		if (!hud.hudOn || (!gh.pic && !(gh.pic = malloc(2 * GBA_W * GBA_H * sizeof(uint32_t))))) {
			gh.have = 0;
			return;
		}
		gh.at ^= 1;
		memcpy(gh.pic + gh.at * GBA_W * GBA_H, emu_fb(sec.emu), GBA_W * GBA_H * sizeof(uint32_t));
		gh.have = S_MIN(gh.have + 1, 2);
	} else if (gh.have == 2) {
		/* (and one more frame after they go: the game can change its sprites part way down one) */
		const bool there = oam_rule_shown(&g->sprites[0]) || (g->sprites[1].x1 && oam_rule_shown(&g->sprites[1]));
		if (++gh.shown <= 60) hud.gameShown = gh.pic + (gh.at ^ 1) * GBA_W * GBA_H;
		if (!there || gh.shown >= 60) gh.have = 0;
	}
}

void update_hud(void) {
	const typeof(hud.hudProf->hud)* h = &hud.hudProf->hud;
	hud.composed = false;
	hud.gameShown = NULL;
	if (h->bgLive.layers) {
		emu_hud_bg_still_hold(hud.kbgT >= KBG_FULL); /* (picked as the level's picture fades in, then kept) */
		const StillPick* pick = NULL;
		for (const StillArea* a = h->bgLive.picks; a && a->when.addr && !pick; ++a) {
			if (memprobes_match(&a->when, 1, sec.emu)) pick = &a->pick;
		}
		emu_hud_bg_still_pick(pick);
	}
	/* hud.gameBack: the frame just made, drawn with the split on, with the held picture where the game drew nothing */
	if (h->gameBack && gb.ok) {
		game_back_tint_step();
		if (gb.drawn) game_back_tint_draw(), game_back_apply();
		else game_back_tint_hold(), gb.lifted = false;
	}
	/* hud.held: taken from the game screen the first frame it's shown in place */
	if (h->held.y1 && h->held.drop[0].addr && hud.heldN && memprobes_match(h->held.drop, 1, sec.emu)) hud.heldN = 0;
	if (h->held.y1) {
		if (!memprobes_match(h->held.when, 3, sec.emu)) {
			hud.heldArmed = true;
		} else if (hud.heldArmed) {
			int n = 0;
			while (n < 8 && (h->held.probes[n].x || h->held.probes[n].y || h->held.probes[n].rgb)) ++n;
			if (probes_hit(sec.emu, h->held.probes, h->held.tol) >= (h->held.min ? h->held.min : n)) {
				hud.heldArmed = false;
				hud.heldN = S_MIN(h->held.y1, GBA_H - 1) - h->held.y0 + 1;
				if (h->held.layers) {
					/* (hud.held.layers: drawn again with those alone, and with none, to tell where they draw nothing) */
					static uint32_t with[GBA_W * GBA_H], none[GBA_W * GBA_H];
					emu_mark_backdrop(sec.emu, true);
					emu_layers(sec.emu, h->held.layers);
					snapshot_hiding_sprites(NULL, 0, NULL, 0, with);
					emu_layers(sec.emu, 0);
					snapshot_hiding_sprites(NULL, 0, NULL, 0, none);
					emu_layers(sec.emu, 0x1F);
					emu_mark_backdrop(sec.emu, false);
					for (int i = 0; i < hud.heldN * GBA_W; ++i) {
						const int at = h->held.y0 * GBA_W + i;
						hud.heldPic[i] = with[at] == none[at] ? 0 : with[at] | 0xFF000000;
					}
					/* (the last fight's backdrop goes with its picture) */
					hud.hudBackValid = still.have = still.again = false, still.quick = true, still.last = -1, still.tries = 0;
				} else {
					memcpy(hud.heldPic, emu_fb(sec.emu) + h->held.y0 * GBA_W, (size_t) hud.heldN * GBA_W * 4);
				}
				hud.heldNumW = 0; /* (its own number is the latest till the next capture) */
				hud.hudLogoBelowDone = false;
				if (sec.debug) fprintf(stderr, "frame %llu: picture kept for under the HUD\n", (unsigned long long) sec.frame);
			}
		}
	}
	/* a conversation leaves the game screen only once there's a picture
	 * on the second screen to put it on */
	if (h->band) emu_hud_band(true, sec.mapShownIdx < 0, h->band == BAND_WATCH);
	if (h->mirror[0].addr || h->mirrorOr[0].addr) {
		bool mirMain = h->mirror[0].addr && memprobes_match(h->mirror, 2, sec.emu);
		bool mir = mirMain || (h->mirrorOr[0].addr && memprobes_match(h->mirrorOr, 2, sec.emu));
		if (mir) {
			/* here, the picture from before (none after loading a state in
			 * the middle of it: left as it is; shown instead of the game's picture,
			 * which can't be written over: the renderer redraws only the
			 * lines that change) */
			if (!hud.mirrorOn && sec.debug) fprintf(stderr, "frame %llu: the screen mirrored\n", (unsigned long long) sec.frame);
			hud.mirrorOn = hud.hudShown = true;
			if (mirMain && h->alt.on[0].addr && memprobes_match(h->alt.on, (int) (sizeof h->alt.on / sizeof h->alt.on[0]), sec.emu)) {
				/* hud.alt's probes too (a menu over the paused world): its
				 * layers alone, split as usual below; until the split's
				 * on, the background */
				if (!hud.hudOn || !hud.hudAlt) {
					if (h->logoBelow || h->logoBehind) {
						if (!hud.hudLogoBelowDone) hud_make_logo_below();
						memcpy(hud.hudCanvas, hud.hudLogoBelow, sizeof(hud.hudCanvas));
					} else {
						for (int i = 0; i < HUD_CW * HUD_CH; ++i) hud.hudCanvas[i] = 0xFF000000;
					}
					hud_canvas_whole();
				}
			} else {
				/* the whole screen over there */
				for (int y = 0; y < GBA_H; ++y) {
					for (int x = 0; x < GBA_W; ++x) {
						uint32_t* o = &hud.hudCanvas[y * 2 * HUD_CW + x * 2];
						o[0] = o[1] = o[HUD_CW] = o[HUD_CW + 1] = emu_fb(sec.emu)[y * GBA_W + x] | 0xFF000000;
					}
				}
				hud_canvas_whole();
				/* (and the split off, if it was on) */
				if (hud.hudOn) emu_hud_split(sec.emu, false, 0, NULL, 0, hud.hudPx), hud.hudOn = false;
				return;
			}
		} else {
			emu_fb_copy(sec.emu, hud.mirrorHeld);
			hud.mirrorHave = true;
			if (hud.mirrorOn) {
				hud.mirrorOn = hud.hudShown = false;
				if (sec.debug) fprintf(stderr, "frame %llu: the screen mirrored: off\n", (unsigned long long) sec.frame);
			}
		}
	}
	bool main = memprobes_match(h->on, 4, sec.emu);
	bool soon = !hud.hudOn && h->onSoon[0].addr && memprobes_match(h->onSoon, 5, sec.emu);
	if (rule_count(&h->onWith, 1)) {
		/* (with hud.onWith, only as they begin to match: the game's own sprite list can stay as it was, undrawn, behind
		 * a signpost's board) */
		const bool now = h->onSoon[0].addr && memprobes_match(h->onSoon, 5, sec.emu);
		soon = soon && !run.soonWas;
		run.soonWas = now;
	}
	if (soon) main = true;
	/* hud.alt.onOr: the other layer's moments that the main one mustn't take */
	bool altOr = false;
	for (int i = 0; !altOr && i < (int) (sizeof h->alt.onOr / sizeof h->alt.onOr[0]) && h->alt.onOr[i][0].addr; ++i)
		altOr = memprobes_match(h->alt.onOr[i], (int) (sizeof h->alt.onOr[0] / sizeof h->alt.onOr[0][0]), sec.emu);
	if (altOr) main = false, run.altOrLeft = h->alt.onOrHold;
	else if (main) run.altOrLeft = 0;
	else if (run.altOrLeft > 0) altOr = true, --run.altOrLeft;
	int see = h->holdClear.over && main ? bg_pixels(h->holdClear.bg, 0, 0, GBA_W - 1, GBA_H - 1, NULL) : -1;
	if (h->holdClear.gone && see >= h->holdClear.gone) main = false;
	if (rule_count(&h->onWith, 1)) {
		bool with = main && oam_rule_shown(&h->onWith);
		if (with) hud.onWithAt = sec.frame;
		if (main && (!hud.hudOn || hud.hudAlt)) {
			main = with || soon || (h->onAgain && run.onAgainOk && sec.frame - run.onOffAt <= (unsigned long long) h->onAgain) ||
			       (h->onCold[0].addr && memprobes_match(h->onCold, 2, sec.emu));
			if (main) hud.onWithAt = sec.frame;
		} else if (main && sec.frame - hud.onWithAt > (unsigned long long) h->onLost) {
			main = false, run.onAgainOk = false;
			if (sec.debug) fprintf(stderr, "frame %llu: HUD off: no onWith sprite\n", (unsigned long long) sec.frame);
		}
		if (with) run.onAgainOk = true;
		/* (the game screen went black without it and has opened on something: another screen, not this one's next place.
		 * Mario Pinball Land's cannon) */
		const bool dark = main && !with && hud.hudOn && !hud.hudAlt && h->still.frame && frame_is_flat(sec.emu, NULL);
		if (with || !main) run.withDark = false;
		else if (dark) run.withDark = true;
		else if (run.withDark) {
			run.withDark = main = false;
			hud.hudShown = hud.hudHeldOk = false, run.goneFor = 0;
			second_fade_dark(0);
			if (sec.debug) fprintf(stderr, "frame %llu: HUD gone (another screen)\n", (unsigned long long) sec.frame);
		}
		if (!main && hud.hudOn && !hud.hudAlt) run.onOffAt = sec.frame;
	}
	bool altOn = altOr || (!main && h->alt.on[0].addr &&
	                       memprobes_match(h->alt.on, (int) (sizeof h->alt.on / sizeof h->alt.on[0]), sec.emu));
	if (altOn && !altOr) run.altOrLeft = h->alt.onOrHold;
	/* (the other layer counts as the split just gone: `on` alone takes over from it) */
	if (h->onAgain && altOn && rule_count(&h->onWith, 1)) run.onAgainOk = true, run.onOffAt = sec.frame;
	bool race = main || altOn || (hud.hudOn && ((h->stay[0].addr && memprobes_match(h->stay, 2, sec.emu)) ||
	                                             (h->stayOr[0].addr && memprobes_match(h->stayOr, 2, sec.emu))));
	/* hud.statePic: a state loaded while paused puts its HUD picture up at once, till the backdrop has faded in under it
	 * (200 frames at most); `freeze` holds it from there */
	bool fromState = hud_from_state(h);
	if (fromState) {
		hud.stateSettled = hud.hudOn && hud.backdropTaken && hud.hudBackValid && hud.hudFadeIn <= 0 ? hud.stateSettled + 1 : 0;
		fromState = ++hud.stateFrames <= 200 && hud.stateSettled <= 1;
	}
	if (fromState) race = true;
	else hud.stateLoaded = false;
	/* hud.offAfter: off from when it matches (a battle's results) until
	 * on[0] stops matching (the battle's over) */
	if (h->offAfter[0].addr) {
		if (!memprobes_match(h->on, 1, sec.emu)) {
			if (hud.hudOffLatch && sec.debug) fprintf(stderr, "frame %llu: HUD held off: done\n", (unsigned long long) sec.frame);
			hud.hudOffLatch = false;
		} else if (!hud.hudOffLatch && memprobes_match(h->offAfter, 2, sec.emu)) {
			hud.hudOffLatch = true;
			if (sec.debug) fprintf(stderr, "frame %llu: HUD held off\n", (unsigned long long) sec.frame);
		}
		if (hud.hudOffLatch) race = altOn = false, main = false;
	}
	/* the HUD's other layer (alt): kept while it stays on through a fade */
	bool alt = main ? false : altOn ? true : hud.hudAlt;
	if (main && hud.hudOn && hud.hudAlt) run.first = true, run.firstGone = 0; /* (HudMove.notFirst) */
	/* the map layer: which BG has it (none: not on a map) */
	int mapBg = -1;
	bool world = false;
	for (int i = 0; h->mapCnt && i < 4; ++i) {
		uint16_t cnt = emu_read16(sec.emu, 0x04000008 + i * 2);
		if (cnt == h->mapCnt) mapBg = i;
		else if (h->world.mapCnt && cnt == h->world.mapCnt) mapBg = i, world = true;
	}
	if (h->mapCnt && mapBg < 0) race = false;
	if (race && h->offTile && oam_has_tile(h->offTile)) race = false;
	{
		/* off the race for half a second: the core may tidy up now rather
		 * than in the next race */
		static int offFor;
		offFor = race ? 0 : offFor + 1;
		if (offFor >= 30 && offFor % 60 == 30) emu_tidy(sec.emu);
	}
	if (h->drop) {
		/* (only left out of the game screen: the second screen keeps
		 * its map picture or logo) */
	} else if (h->overMap && !(alt && h->alt.plain)) {
		/* into the map picture: each piece as last seen, kept while the
		 * HUD is hidden (menus, moves, fights) until it shows again; all
		 * gone off the battle map (the first `on` probe) */
		bool changed = false;
		if (h->alt.plain && hud.hudShown) {
			/* (hud.alt.plain: its whole picture isn't this layout's; gone at once, not after the HUD's been off a
			 * while, which a state loaded from the other layer straight into this one never is: Dragon Ball:
			 * Advanced Adventure's fight to a stage, DBA-13) */
			hud.hudShown = false, hud.hudHeldOk = false, run.goneFor = 0;
			changed = true;
			if (sec.debug) fprintf(stderr, "frame %llu: HUD gone (its other layer's picture)\n", (unsigned long long) sec.frame);
		}
		if (!memprobes_match(h->on, 1, sec.emu)) {
			for (int m = 0; m < 4; ++m) changed |= hud.pieces[m].valid, hud.pieces[m].valid = false;
		} else if (hud.hudOn && race && h->freezePieces && hud_frozen(h)) {
			/* (the pieces as they were: Dragon Ball Z's, the game screen black between two places) */
		} else if (hud.hudOn && race) {
			changed = hud_take_pieces(h);
			/* moves whose pieces stay on the game screen (toGame): what the split's layers hold that
			 * isn't moved, put back every frame (Dragon Ball: Advanced Adventure's portrait and a
			 * boss's bar, on the HUD's layer with the health bar it moves: DBA-5) */
			bool back = false;
			for (int m = 0; m < HUD_MOVES; ++m) back |= h->moves[m].toGame;
			if (back) {
				hud.composed = true;
				++hud.hudPicSerial; /* (a new HUD picture: where its pieces lie is found again, hud_moves) */
				hud_game_pieces();
			}
		} else {
			/* the split's off: a piece that goes alone (a conversation)
			 * isn't up any more */
			for (int m = 0; m < 4; ++m) {
				if (h->moves[m].alone && hud.pieces[m].valid) hud.pieces[m].valid = false, changed = true;
			}
		}
		bool any = hud.pieces[0].valid || hud.pieces[1].valid || hud.pieces[2].valid || hud.pieces[3].valid;
		if (changed || any != sec.overOn) {
			sec.overOn = any;
			sec.overDirty = true;
			if (sec.mapShownIdx >= 0) {
				upload_map_frame(sec.mapShownIdx);
			} else if (h->logoUnder && hud.combatPx && hud.hooks.hasCombat()) {
				/* no map picture yet (the other armies' turn, after loading
				 * a state): a piece that goes alone (a conversation) on the
				 * logo picture itself */
				const uint32_t* px = hud_over_map(hud.combatPx);
				if (!hud.overAlone) px = hud.combatPx;
				hud.hooks.presentCombat(px);
			}
		}
	} else if (hud.hudOn && race && hud.hudCard) {
		/* the title card: a take a frame (once the split draws the card),
		 * the backdrop once it's centred; on the second screen from then */
		if (h->card.whole) {
			/* (the whole game screen, once the card has settled) */
			if (hud.cardScore < 0 && hud.hudFrames >= S_MAX(2, h->card.at)) {
				/* (card.hide / card.poke: drawn again, Sonic Advance 3's
				 * band on black without the HUD and the characters) */
				int nh = rule_count(h->card.hide, 6);
				if (nh || h->card.poke.addr) snapshot_hiding_sprites_poke(h->card.hide, nh, NULL, 0, hud.cardBest, h->card.poke.addr, h->card.poke.value);
				else emu_fb_copy(sec.emu, hud.cardBest);
				hud.cardScore = 0;
				card_backdrop();
				hud.cardTaken = h->card.hideTillTake || h->still.dim; /* (the HUD over it from the next frame) */
			}
		} else {
			/* (hud.still: this level's backdrop, behind its card on the game screen, looked at already) */
			if (h->still.dim && still.src) {
				if (still.phase && emu_hud_grabbed()) still_grabbed(&h->still);
				still_step(&h->still, false);
			}
			/* (the side part first, so the first backdrop has it if it's
			 * been seen; a better one later makes the backdrop again) */
			bool side = h->card.side[2] > h->card.side[0] && hud.hudFrames >= 2 && side_take();
			if (hud.hudFrames >= 2 && hud.cardScore != 0) card_take();
			if (hud.cardScore >= 0 && hud.cardScore <= 1 && card_whole() && (h->still.dim ? !hud.cardTaken : !hud.hudBackValid)) card_backdrop(), hud.cardTaken = true;
			else if (side && (h->still.dim ? hud.cardTaken : hud.hudBackValid)) card_backdrop();
		}
		if (hud.hudBackValid) {
			/* (a take already on the canvas as sent, with no level's name over it, isn't copied and sent again every
			 * frame: 600 KB each way, a few ms of a New 3DS's frame for as long as the card is up) */
			uint64_t key = HUD_KEY(3, hud.hudBackGen);
			if (hud.hooks.layers && hud.hudBaseKey == key && hud.hudTitleSerial != hud.hudBaseSerial) {
				hud_layers_off();
			} else {
				memcpy(hud.hudCanvas, hud.hudBack, sizeof(hud.hudCanvas));
				if (hud.hooks.layers) hud_base_changed(key), hud_layers_off();
				else present_canvas();
			}
			hud.hudShown = true;
		} else if (h->card.drop[0].addr && hud.hudFrames == 1) {
			/* (hud.card.drop, Sonic Advance 3, no take yet: its HUD stays
			 * on the game screen over the card, so not on the second
			 * screen too till the take: the logo alone) */
			if (h->still.dim) for (int i = 0; i < HUD_CW * HUD_CH; ++i) hud.hudCanvas[i] = SCREEN_LIVE;
			else memcpy(hud.hudCanvas, card_logo(), sizeof(hud.hudCanvas));
			hud_canvas_whole();
			hud.hudShown = true;
		}
	} else if (hud.hudOn && race) {
		/* (hud.copyAbove: the rest of that layer is the game screen's, not the HUD) */
		for (int i = 0, n = h->copyAbove * GBA_W, c = (int) emu_hud_clear(); i < n; ++i) hud.hudPx[i] = (uint32_t) c;
		/* hud.emptyIsOff: nothing drawn for 20 frames: the logo */
		bool empty = false;
		if (h->emptyIsOff) {
			uint32_t clear = emu_hud_clear();
			empty = true;
			for (int i = 0; i < GBA_W * GBA_H && empty; ++i) empty = (hud.hudPx[i] & 0xFFFFFF) == clear;
			run.emptyFor = empty ? run.emptyFor + 1 : 0;
		}
		const bool frozenNow = (h->freeze[0].addr && memprobes_match(h->freeze, 2, sec.emu)) || (h->freezeOr[0].addr && memprobes_match(h->freezeOr, 2, sec.emu));
		if (h->still.dim && still.src) {
			const HudStill* st = still_now();
			if (h->fadeLitHud) {
				int w = 0;
				still.drawn = still.coming, still.coming = h->fadeLit(sec.emu, &w);
				if (w) still.coming = 0;
				if (hud.hudFrames <= 1) still.dawn = still.coming < 256;
				else if (still.drawn == 256 || still.coming < still.drawn) still.dawn = false;
				if (still.coming < still.drawn && still.coming < still.taken) still.taken = 0; /* (going dark, not coming up: a state loaded there) */
			}
			/* (hud.alt.still: only where it's for) */
			if (st == &h->alt.still && st->when[0].addr && still.have && !memprobes_match(st->when, 2, sec.emu)) still_forget();
			if (still.phase && emu_hud_grabbed()) still_grabbed(st);
			still_step(st, frozenNow || (h->still.anew && empty) || sec.logoForced || (hud.hudAlt && h->alt.rows && !(h->fadeBanks && !hud.hudHeldOk))); /* (logoForced: a pause screen of the game's) */
		}
		bool seeHeld = false;
		if (see >= 0 && !alt) {
			seeMin = S_MIN(see, seeMin);
			seeHeld = see > seeMin + h->holdClear.over;
		}
		if (h->emptyIsOff && run.emptyFor >= 20) {
			if (hud.hudShown && sec.debug) fprintf(stderr, "frame %llu: HUD empty: the logo\n", (unsigned long long) sec.frame);
			hud.hudShown = false;
		} else if (((h->freeze[0].addr || h->freezeOr[0].addr) && !fromState && hud_frozen(h) && !(still_early() && hud.hudBackValid)) ||
		           (!alt && rule_count(&h->drawWith, 1) && !oam_rule_shown(&h->drawWith)) || seeHeld) {
			/* hud.freeze: the picture as it was (World-e's status bar
			 * sliding away as the inventory opens, and back, SM4-8; hud.drawWith, hud.holdClear) */
			if (h->heldGame && !h->overMap) hud.hudPicSerial += emu_hud_fresh(), hud_compose(HB_NONE); /* (the game screen's pieces go on: a pause's words) */
		} else if (!(empty && !hud.hudShown)) {
			if (fromState) {
				/* (an old state has none: the scenery alone) */
				if (hud.statePxHave) memcpy(hud.hudPx, hud.statePx, sizeof(hud.hudPx));
			} else if (hud.statePx) {
				memcpy(hud.statePx, hud.hudPx, sizeof(hud.hudPx)), hud.statePxHave = true;
			}
			bool grabbed = emu_hud_grabbed();
			/* (that frame drew no HUD: the last one is reused) */
			if (h->still.dim) { /* (looked at above, held or not) */
			} else if (grabbed && gb.grab) game_back_take();
			else if (grabbed && hud.hudScene && h->scene.dim) scene_backdrop(h->scene.dim);
			else if (grabbed) hud_make_backdrop();
			if (h->bgLive.layers && kbgp && hud.kbgT < KBG_FULL && (hud.kbgT > 0 || kbg_ready()))
				hud.kbgT = S_MIN(KBG_FULL, hud.kbgT + (KBG_FULL + h->bgLive.fadeIn - 1) / h->bgLive.fadeIn);
			/* (the picture made again only when there's a new one to make it
			 * from: armGBA on the 3DS draws the HUD one frame in five) */
			bool fresh = emu_hud_fresh() || (fromState && hud.stateFrames % 5 == 1); /* (the cadence of the 3DS's own pictures) */
			if (fresh && h->hold[0].x1 > h->hold[0].x0) hud_hold(h);
			/* (this frame was still drawn with the card's sprites: not where the HUD's go, SA-3) */
			if (hud.cardGoing && fresh) {
				const uint32_t clear = emu_hud_clear();
				for (int i = 0; i < GBA_W * GBA_H; ++i) hud.hudPx[i] = clear;
				hud.cardGoing = false;
			}
			hud.hudPicOld = !fresh;
			hud.composed = true;
			hud.hudPicSerial += fresh;
			if (hud.hooks.layers && hudWhole) {
				const bool made = fresh || grabbed || !hud.hudShown || hud.hudFrames <= 3;
				hud_compose(made ? HB_ALL : HB_NONE);
				if (made) hud_canvas_whole();
			} else if (hud.hooks.layers) {
				/* (the layers kept as they are between new pictures; the pieces that go on the game screen every frame) */
				hud_compose(fresh || grabbed || !hud.hudShown || hud.hudFrames <= 3 ? HB_ALL : HB_NONE);
			} else {
#if HUD_TEX_SHARED
			/* (the 3DS: a new HUD picture made and uploaded a third at a time
			 * over the next three frames, as making it (4.4 ms) and moving
			 * its 600 KB (35 ns a pixel) took longer than a frame has; in
			 * between, only the pieces that go on the game screen) */
			static int bandNext = 3;
			if (grabbed || !hud.hudShown || hud.hudFrames <= 3 || !hud.hooks.presentHudRows) {
				hud_compose(HB_ALL);
				present_canvas();
				bandNext = 3;
			} else {
				if (fresh) bandNext = 0;
				if (bandNext < 3) {
					hud_compose(bandNext);
					hud.hooks.presentHudRows(hud.hudCanvas, hud_band_y0(bandNext), hud_band_n(bandNext));
					++bandNext;
				} else {
					hud_compose(HB_NONE);
				}
			}
#else
			(void) fresh;
			hud_compose(HB_ALL);
			present_canvas();
#endif
			}
			if (h->replay.frames) replay_record(h);
			if (sec.logoForced && !(hud.hudProf->logoIf[0].addr && memprobes_match(hud.hudProf->logoIf, 2, sec.emu)) &&
			    !(hud.hudProf->logoIfOr[0].addr && memprobes_match(hud.hudProf->logoIfOr, 2, sec.emu))) {
				/* (a new HUD picture: the logo's hold is over) */
				sec.logoForced = false, sec.logoHolding = 0;
				if (sec.debug) fprintf(stderr, "frame %llu: logo only off: a new HUD picture\n", (unsigned long long) sec.frame);
			}
			if (!hud.hudShown && sec.debug) fprintf(stderr, "frame %llu: HUD on the second screen\n", (unsigned long long) sec.frame);
			hud.hudShown = true, keepStale = false, hud.hudAge = 0;
			if (!hud.hudAlt && h->alt.rows && memprobes_match(h->alt.heldWhen, 2, sec.emu)) {
				memcpy(hud.hudHeld, hud.hudCanvas, sizeof(hud.hudHeld)), hud.hudHeldOk = true;
				heldBackOk = h->still.dim && hud.hudBackValid;
				if (heldBackOk) memcpy(heldBack, hud.hudBack, sizeof(heldBack));
			}
		}
	}
	bool scene = race && h->scene.when[0].addr && memprobes_match(h->scene.when, 2, sec.emu);
	bool card = race && h->card.tile && oam_has_tile_pal(h->card.tile, h->card.tileMax, h->card.pal, h->card.prio1);
	if (h->card.hideTillTake) {
		/* (Sonic Advance 3, SA3-3: the card's start, its sprite or a
		 * little before it, until the take; a start seen again within 10
		 * frames is the same card) */
		bool pre = race && h->card.pre[0].addr && memprobes_match(h->card.pre, 2, sec.emu);
		hud.cardPreFor = pre && !card ? hud.cardPreFor + 1 : 0;
		bool starting = card || (pre && hud.cardPreFor <= 30);
		if (starting && hud.cardAway >= 10) hud.cardTaken = false;
		hud.cardAway = starting ? 0 : hud.cardAway + 1;
		card = starting && !hud.cardTaken;
	}
	/* hud.card.drop: no card here (Sonic Advance 3's hubs): the take is
	 * forgotten, the logo behind the HUD */
	if (race && h->card.drop[0].addr && ((h->still.dim ? hud.cardHave : hud.hudBackValid) || hud.cardScore >= 0) && memprobes_match(h->card.drop, 2, sec.emu)) {
		hud.hudBackValid = hud.cardHave = false, hud.cardScore = -1, hud.sideScore = -1;
		if (h->still.dim && still.have && !still.again) still_draw(&h->still);
		if (sec.debug) fprintf(stderr, "frame %llu: title card dropped\n", (unsigned long long) sec.frame);
	}
	if (card != hud.hudCard) {
		/* a card coming up: a new take; going: the best one, if not yet */
		/* (hud.card.drop, Sonic Advance 3: the last take stays till the
		 * new one, without the HUD, which stays on the game's card) */
		hud.cardGoing = !card && !h->card.whole;
		if (card) hud.cardScore = -1, hud.sideScore = -1, hud.hudBackValid = hud.hudBackValid && h->card.drop[0].addr;
		/* (hud.still: a new level's, its backdrop taken again, over the last one's) */
		if (card && h->still.dim) {
			if (!h->card.hideTillTake) hud.cardTaken = false;
			if (!h->card.whole) hud.cardHave = false; /* (the last act's: SA-2) */
			still.have = still.again = false, still.quick = true, still.last = -1, still.tries = still.next = 0;
		}
		if (card && h->card.hideTillTake) {
			/* (this frame was drawn before the split was on: drawn again
			 * without the HUD, so it isn't on the game screen for a frame,
			 * SA3-3) */
			static uint32_t noHud[GBA_W * GBA_H];
			snapshot_hiding_sprites(hud.hudObjs, rule_count(hud.hudObjs, 12), NULL, 0, noHud);
			emu_fb_set(sec.emu, noHud);
		}
		else if (hud.cardScore >= 0 && card_whole() && (h->still.dim ? !card && !hud.cardTaken : !hud.hudBackValid)) card_backdrop();
		if (sec.debug) fprintf(stderr, "frame %llu: title card %s\n", (unsigned long long) sec.frame, card ? "up" : "gone");
	}
	/* hud.slide: the game screen's picture as the other layer comes on over the logo is held to slide across */
	if (h->slide.frames && race && !hud.hudOn && alt && !hud.hudShown &&
	    !(h->slide.unless[0].addr && memprobes_match(h->slide.unless, 1, sec.emu)))
		slide_begin();
	else if (slide.step >= 0 && !race) slide.step = -1;
	const bool wasOn = hud.hudOn;
	if (race != hud.hudOn || scene != hud.hudScene || world != hud.hudWorld || alt != hud.hudAlt || card != hud.hudCard) {
		/* (hud.card.hideTillTake: the HUD split off as usual, but not shown
		 * till the take) */
		bool cardObjs = card && !h->card.hideTillTake;
		const int altMax = (int) (sizeof h->alt.objs / sizeof h->alt.objs[0]);
		bool altObjs = alt && rule_count(h->alt.objs, altMax);
		const SpriteRule* objs =
		    cardObjs ? h->card.objs : scene ? h->scene.objs : world ? hud.hudWorldObjs : altObjs ? h->alt.objs : hud.hudObjs;
		unsigned mask = alt ? h->alt.bgMask : h->bgMask;
		int nObjs = rule_count(objs, cardObjs || scene || world ? 4 : altObjs ? altMax : 12);
		/* (nothing split off: only the logo behind the map picture, as
		 * for Fire Emblem and Final Fantasy Tactics Advance; no second
		 * renderer) */
		bool some = mask || nObjs || h->band || h->key.bg1;
		if (alt != hud.hudAlt && h->alt.rows) emu_hud_rows(alt ? h->alt.rows : h->rows);
		if (some || run.splitting) {
			emu_hud_split(sec.emu, race && some, mask, objs, nObjs, hud.hudPx);
			++hud.hudPicSerial; /* (it clears hudPx when the split goes on or its layers change, with no new picture) */
		}
		if (h->bgLive.layers && kbgp) emu_hud_bg(sec.emu, race && some ? h->bgLive.layers : 0, kbg.px);
		/* hud.key: a layer's pixels in some colours the other way from the rest of it */
		if (h->key.bg1) {
			int kb = h->key.bg1 - 1;
			emu_hud_key(sec.emu, race && some ? kb : -1, h->key.lo, h->key.hi, h->key.x0, h->key.y0, h->key.x1, h->key.y1,
			            !((mask >> kb) & 1));
		}
		run.splitting = race && some;
		if (race && some) emu_hud_copy(sec.emu, cardObjs); /* (the card stays on the game screen too) */
		hud.hudCard = card;
		if (sec.debug && race && alt != hud.hudAlt) fprintf(stderr, "frame %llu: HUD on its other layer%s\n", (unsigned long long) sec.frame, alt ? "" : ": off");
		if (alt != hud.hudAlt && h->alt.still.dim) still_forget();
		hud.hudAlt = alt;
		/* (by priority: the renderer picks the layers line by line) */
		emu_hud_by_priority(h->bgPrioBelow);
		{
			uint32_t a[2], m[2], v[2];
			int sz[2], n = 0;
			for (; n < 2 && h->memLayers.when[n].addr; ++n) {
				a[n] = h->memLayers.when[n].addr, m[n] = h->memLayers.when[n].mask, v[n] = h->memLayers.when[n].value, sz[n] = h->memLayers.when[n].size;
			}
			emu_hud_mem_layers(a, m, v, sz, race ? n : 0, h->memLayers.any, h->memLayers.bgMask, h->memLayers.gamePal, h->memLayers.line);
		}
		hud.hudKeep = 0;
		if (sec.debug && race && scene != hud.hudScene) fprintf(stderr, "frame %llu: HUD scene %s\n", (unsigned long long) sec.frame, scene ? "on" : "off");
		if (race && !hud.hudOn && h->gameBack && gb.ok)
			gb.stale = true, gb.staleSig = bg_hash(__builtin_ctz(h->gameBack->bgMask));
		/* (hud.gameBack: the frame the split comes on with is the game's own, the scene on both screens: the held
		 * picture instead) */
		if (race && !hud.hudOn && !alt && h->gameBack && gb.ok) {
			game_back_tint_draw();
			for (int i = 0; i < GBA_W * GBA_H; ++i) gb.out[i] = gb.have ? gb.px[i] : 0xFF000000;
			emu_fb_set(sec.emu, gb.out);
		}
		/* (hud.resumeHold: this frame was drawn before the split was on, the game's HUD in it: the last kept picture
		 * instead) */
		if (h->resumeHold && race && !hud.hudOn && run.kept && resumeFb) emu_fb_set(sec.emu, resumeFb);
		hud.hudOn = race;
		if (scene != hud.hudScene && h->scene.dim) hud.hudBackValid = false, sceneLit = 0; /* (not the race's, nor its on the next) */
		hud.hudScene = scene;
		hud.hudWorld = world;
		hud.hudFrames = 0;
		hud.hudRegrab = 0;
		/* (hud.backdropKeep: back from a pause, this race's backdrop stays) */
		run.backdropKept = h->backdropKeep && race && !wasOn && run.kept && run.backGrabbed;
		if (race && !wasOn && !run.backdropKept) run.backGrabbed = false;
		/* (hud.resumeWith: back from a pause, the map keeps the dots it had for a few frames) */
		if (race && !wasOn) {
			run.resumeLeft = h->resumeHold && rule_count(&h->resumeWith, 1) && run.kept && run.mapSaved ? 8 : 0;
			if (!run.resumeLeft) run.mapSaved = false;
		}
		/* (hud.backdropWhen: not the last race's backdrop through this one's fly-round) */
		hud.backdropTaken = false, hud.hudNoBack = false, hud.hudWait = 0;
		if (race && h->backdropWhen[0].addr && !memprobes_match(h->backdropWhen, 2, sec.emu)) hud.hudBackValid = false;
		/* (hud.backdropFresh: not the last race's, even where backdropWhen matches) */
		if (race && !wasOn && h->backdropFresh) hud.hudBackValid = false;
		/* (hud.still: back from a pause, a talk, a door: looked at again; a take under way is asked for again) */
		if (race && !wasOn) {
			still.look = true;
			/* (the same place after all keeps it: F-Zero: Maximum Velocity's YOU LOST, once the wreck has been circled) */
			/* (a whole-screen card is the last act's too: the next one may be skipped, and never seen: Sonic Advance 2, SA2-2) */
			const bool cards = h->card.whole && !h->card.drop[0].addr;
			if (h->still.anew && (!h->card.tile || cards) && !hud.hudShown && !still.loaded && (cards || h->still.frame || h->still.place[0].addr || still_sig(&h->still) != still.sig)) {
				if (cards) hud.cardHave = false;
				still.box[0] = GBA_W, still.box[1] = GBA_H, still.box[2] = still.box[3] = -1;
				hud.hudBackValid = still.have = still.again = false, still.quick = true, still.last = -1, still.tries = 0;
			}
			still.loaded = false;
		}
		still.phase = 0, still.next = 0;
		hud.mapFound = false, hud.mapPlaced = false, hud.mapOwnN = 0;
		hud.mapHeldOk = false, hud.nMapDots = 0, hud.mapUndrawn = 0; /* (hud.mapAt.holdTile: none held yet) */
	}
	/* hud.hideBefore (from the next frame); once the HUD is on, the split's own hiding is left alone */
	bool hideBefore = !hud.hudOn && h->hideBefore[0].addr && memprobes_match(h->hideBefore, 2, sec.emu);
	if (hideBefore != hud.hideBeforeOn) {
		if (!hud.hudOn) emu_hide_sprites(sec.emu, hideBefore ? hud.hudObjs : NULL, hideBefore ? rule_count(hud.hudObjs, 12) : 0);
		if (sec.debug) fprintf(stderr, "frame %llu: HUD sprites hidden before it's on: %s\n", (unsigned long long) sec.frame,
		                       hideBefore ? "on" : "off");
		hud.hideBeforeOn = hideBefore;
	}
	/* hud.place: the profile's own places for the HUD's sprites, worked out
	 * each frame (Mario Pinball Land: where the game has them paused) */
	static uint32_t mapGone; /* (hud.place: never the picture of a place that's been left, MapProfile.menu) */
	if (sec.mapShownIdx < 0) mapGone = sec.mapRes.serial;
	profilesMapPic = sec.mapRes.ok && sec.mapShownIdx >= 0 && sec.mapRes.serial != mapGone && sec.mapW == GBA_W && sec.mapH == GBA_H ? map_px(sec.mapShownIdx) : NULL;
	if (h->place) h->place(sec.emu, sec.romPath, hud.hudOn && !hud.hudAlt);
	/* a spell or other animation: its effects are on the text box layers,
	 * in other palettes than the text boxes; those layers stay (from the
	 * next frame) */
	unsigned keep = 0;
	if (hud.hudOn && h->effects[0].addr && memprobes_match(h->effects, 2, sec.emu)) keep = effect_bgs(h->effectsPal);
	if (keep != hud.hudKeep) {
		emu_hud_keep_bgs(keep);
		if (sec.debug) fprintf(stderr, "frame %llu: effect layers %X\n", (unsigned long long) sec.frame, keep);
		hud.hudKeep = keep;
	}
	emu_hud_shift(hud.hudOn ? h->shift : NULL);
	if (h->retile) {
		int idx[8];
		uint16_t tile[8];
		emu_hud_retile(idx, tile, hud.hudOn ? h->retile(sec.emu, idx, tile) : 0);
	}
	if (rule_count(&h->mapAt.slide, 1)) {
		/* hud.mapAt.slide: the map's sprite anywhere left of its place */
		SpriteRule anchor = h->mapAt.with;
		anchor.x0 -= 256;
		emu_hud_slide(hud.hudOn ? &anchor : NULL, h->mapAt.with.x0, &h->mapAt.slide);
	}
	/* hud.gameBack: taken a few frames into each time `take` matches, then used while on */
	if (h->gameBack && gb.ok) {
		int frame = __builtin_ctz(h->gameBack->bgMask);
		if (gb.grab && emu_hud_grabbed()) game_back_take();
		if (!hud.hudOn) gb.grab = false; /* (asked for as the split ends: it never comes, and none was asked for again) */
		gb.streak = hud.hudOn && memprobes_match(h->gameBack->take, 3, sec.emu) ? gb.streak + 1 : 0;
		if (gb.streak == 1) gb.fresh = false, gb.cands = 0;
		uint32_t sig = gb.streak ? bg_hash(frame) : 0;
		if (gb.fresh && gb.streak && sig != gb.sig) gb.fresh = false, gb.cands = 0;
		if (gb.stale && gb.streak && sig != gb.staleSig) gb.stale = false;
		/* (until the next microgame's frame is loaded, the layers above the frame still hold the last one's floor) */
		unsigned layers = gb.streak % (gb.stale ? 2 : 8) == (gb.stale ? 0 : 4) && !gb.grab && !gb.fresh ? game_back_layers() : 0;
		if (gb.stale) layers &= 1u << frame;
		if (layers) emu_hud_grab(sec.emu, layers, hud.hudGrab), gb.grab = true, gb.sig = sig;
		emu_hud_game_backdrop(sec.emu, hud.hudOn);
		gb.drawn = hud.hudOn;
	}
	/* the course's backdrop, as each race starts (not for the scene) */
	if (hud.hudOn && ++hud.hudFrames == 2 && h->backdrop && !hud.hudScene && !h->backdropWhen[0].addr && !run.backdropKept) {
		emu_hud_grab(sec.emu, h->backdrop, hud.hudGrab);
		run.backGrabbed = true;
		if (h->backdropSky) emu_hud_grab_sky(sec.emu);
	}
	/* hud.scene.layers: the scene's own, as it comes on */
	if (hud.hudOn && hud.hudScene && h->scene.dim && (hud.hudFrames == 2 || hud.hudFrames == hud.hudRegrab)) emu_hud_grab(sec.emu, h->scene.layers, hud.hudGrab);
	/* (hud.backdropWhen: a loaded state's scenery is its moment's, taken again; a rewind stays in the same race, so its
	 * scenery stays; where backdropWhen fails, the old one is dropped for the next take) */
	if (hud.retakeBack && h->backdropWhen[0].addr) {
		const bool fails = !memprobes_match(h->backdropWhen, 2, sec.emu);
		if (hud.retakeBack == RETAKE_LOADED || fails) hud.backdropTaken = false;
		if (fails) hud.hudBackValid = false, hud.hudNoBack = false, hud.hudWait = 0;
	}
	hud.retakeBack = RETAKE_NONE;
	if (hud.hudOn && hud.hudFrames >= 2 && h->backdrop && h->backdropWhen[0].addr && !hud.backdropTaken &&
	    memprobes_match(h->backdropWhen, 2, sec.emu)) {
		if (!hud.hudBackValid) hud.hudFadeEff = 3; /* (faded in from black) */
		emu_hud_grab(sec.emu, h->backdrop, hud.hudGrab);
		if (h->backdropSky) emu_hud_grab_sky(sec.emu);
		hud.backdropTaken = true;
	}
	/* the backdrop, the game screen (map, units, no HUD): once per map (its tiles' checksum),
	 * when the HUD comes on, not again as it comes and goes in a battle */
	if (hud.hudOn && h->mapCnt && mapBg >= 0 && (hud.hudFrames == 2 || hud.hudFrames == hud.hudRegrab)) {
		uint32_t sum = map_tiles_sum(mapBg);
		if (hud.hudFrames == hud.hudRegrab || !hud.hudBackValid || sum != hud.hudMapSum) {
			hud.hudMapSum = sum;
			/* the game screen as it is now: the scene, without the HUD (nor
			 * the sprites the profile leaves out of it, rendered again) */
			int nh = rule_count(h->backdropHide, 2);
			if (world) {
				/* the world map: its layers below the HUD's (the land and the
				 * map, no sprites), drawn next frame */
				unsigned m = 0;
				for (int i = 0; i < 4; ++i) {
					if ((emu_read16(sec.emu, 0x04000008 + i * 2) & 3) >= h->bgPrioBelow) m |= 1u << i;
				}
				emu_hud_grab(sec.emu, m, hud.hudGrab);
			} else {
				if (nh) snapshot_hiding_sprites(h->backdropHide, nh, hud.hudObjs, rule_count(hud.hudObjs, 12), hud.hudGrab);
				else emu_fb_copy(sec.emu, hud.hudGrab);
				hud_make_backdrop();
			}
		}
	}
	/* a scene change: the game fades to black (or white) and back (to
	 * another map, or the same one elsewhere); once the picture's back,
	 * take the scene again (retried until its brightness settles) */
	if (h->mapCnt) {
		bool dark = frame_is_flat(sec.emu, NULL);
		if (dark) {
			++run.darkRun;
		} else {
			if (run.darkRun >= 6 && hud.hudBackValid) {
				if (sec.debug) fprintf(stderr, "frame %llu: faded in: the backdrop again\n", (unsigned long long) sec.frame);
				if (hud.hudOn) hud.hudRegrab = hud.hudFrames + 10;
				hud.hudSettle = true;
				hud.hudMapSum = 0; /* (and when the HUD comes back on) */
			}
			run.darkRun = 0;
		}
	}
	/* menus: the logo (or the map), once it's been gone for a third of a
	 * second (not for a moment between rooms); no keep probes: never kept */
	/* (not while the game screen is blank between scenes: the second
	 * screen stays as dark, or as white, as the fade left it) */
	bool gone = !race && hud.hudShown && !(h->keep[0].addr && !keepStale && memprobes_match(h->keep, 4, sec.emu)) &&
	            !(h->mapCnt && frame_is_flat(sec.emu, NULL)) && wipe.phase != 2; /* (GEN-30: closed, both screens stay black) */
	if (h->resumeHold || h->backdropKeep) {
		run.kept = !hud.hudOn && h->keep[0].addr && !keepStale && memprobes_match(h->keep, 4, sec.emu);
		if (run.kept && h->resumeHold && resume_buf(&resumeFb)) emu_fb_copy(sec.emu, resumeFb);
	}
	if (hud.hudOn && h->resumeHold && rule_count(&h->resumeWith, 1) && oam_rule_shown(&h->resumeWith) && resume_buf(&resumeMap)) {
		for (int y = S_MAX(h->map.y0, 0); y <= S_MIN(h->map.y1, GBA_H - 1); ++y) {
			int x0 = S_MAX(h->map.x0, 0), x1 = S_MIN(h->map.x1, GBA_W - 1);
			memcpy(&resumeMap[y * GBA_W + x0], &hud.hudPx[y * GBA_W + x0], (size_t) (x1 - x0 + 1) * sizeof(uint32_t));
		}
		run.mapSaved = true;
	}
	if (run.resumeLeft > 0) --run.resumeLeft;
	run.goneFor = gone ? run.goneFor + 1 : 0;
	/* (after a fade out, sooner: the game screen's lit and this one is still black) */
	if (run.goneFor >= S_MIN(h->goneAfter ? h->goneAfter : 20, second_fade_hud_black() ? 8 : 20)) {
		hud.hudShown = false;
		hud.hudHeldOk = false;
		run.goneFor = 0;
		seeMin = INT_MAX;
		/* (hud.gameBack: the next stage's frame is its own, not this one's) */
		gb.have = gb.drawn = gb.grab = gb.fresh = false, gb.streak = gb.cands = 0;
		slide.step = -1;
		second_fade_hud_gone();
		if (sec.debug) fprintf(stderr, "frame %llu: HUD gone\n", (unsigned long long) sec.frame);
	}
	replay_step(h);
	if (h->gameBack) game_hud_box_apply();
	/* (hud.slide: the frame that began it is the game's own: it moves from the next) */
	if (slide.step >= 0 && hud.hudOn) {
		if (slide.fresh) slide.fresh = false;
		else slide_step();
	}
	/* hud.bgLive: the live picture held and faded back to the idle grey, as the game's own exit goes on */
	if (h->bgLive.layers && kbgp && !hud.hudShown && hud.kbgT > 0) {
		if (++kbg.gone > KBG_GRACE) hud.kbgT = S_MAX(0, hud.kbgT - (KBG_FULL + h->bgLive.fadeOut - 1) / h->bgLive.fadeOut);
		if (hud.kbgT == 0) kbg.keepOk = false, kbg.up = KBG_FULL;
		if (hud.kbgT > 0) {
			kbg_blend(hud.hudCanvas, hud.kbgT);
			hud_canvas_whole();
		}
	} else if (kbgp) {
		kbg.gone = 0;
	}
}


/* A map under the HUD's other layer (hud.alt.mapBelow), and that layer empty: the game has left the map for something else
 * (Super Mario Advance 4's MARIO START!), though its probes don't say so yet */
static bool map_unlit(void) {
	if (!hud.hudOn || !hud.hudAlt || !hud.hudProf || !hud.hudProf->hud.alt.mapBelow) return false;
	const uint32_t clear = emu_hud_clear();
	for (int i = 0; i < GBA_W * GBA_H; ++i) {
		if ((hud.hudPx[i] & 0xFFFFFF) != clear) return false;
	}
	return true;
}

bool hud_wiped_shut(void) {
	return hud.hudProf && hud.hudShown && wipe.phase == 2;
}

int hud_wipe_fade(bool* toWhite) {
	const uint32_t c = wipe.phase == 2 ? wipe.shut : wipe.colour;
	*toWhite = (c & 0xFF) + (c >> 8 & 0xFF) + (c >> 16 & 0xFF) > 3 * 128;
	return wipe.dark * 255 / 256;
}

#define WIPE_UP 16 /* of 256: how much a frame may lighten it */
#define WIPE_DOWN 32
#define WIPE_HUD_WAIT 90
#define WIPE_STILL 20 /* a shape that stands this long isn't faded for */
/* wipe.dark, once a frame: down with the wipe; up with it too, but not before there's a new scene to show (its
 * backdrop, and a picture of the HUD over it: the 3DS draws one frame in five) nor all at once */
static void wipe_fade_step(int n) {
	if (!wipe.counted || !hud.hudShown || !hud.hudProf || hud.hudProf->hud.card.tile) {
		wipe.dark = 0;
		return;
	}
	const int to = wipe.phase == 2 ? 256 : wipe.phase == 1 && wipe.stood <= WIPE_STILL ? n * 256 / (GBA_W * GBA_H) : 0;
	if (hud.hudOn && !hud_ready()) wipe.serial = hud.hudPicSerial;
	if (to >= wipe.dark) {
		wipe.dark = to == 256 ? to : S_MIN(to, wipe.dark + WIPE_DOWN), wipe.waited = 0;
	} else {
		wipe.waited = to ? 0 : wipe.waited + 1;
		if (hud.hudOn && (!hud_ready() || hud.hudPicSerial == wipe.serial) && wipe.waited < WIPE_HUD_WAIT) return;
		wipe.dark = S_MAX(to, wipe.dark - WIPE_UP);
	}
}

/* second.c: the game screen has faded to black: a HUD picture that's only held (the split's off, and it isn't kept for
 * after) goes, so what comes up next is the logo or the map */
void hud_place_gone(void) {
	hud.hudHeldOk = hud.hudBackValid = still.have = still.again = false;
	still.quick = true, still.last = -1, still.tries = still.next = 0, still.phase = 0, still.lit = 0;
	still.box[0] = GBA_W, still.box[1] = GBA_H, still.box[2] = still.box[3] = -1;
}

bool hud_still_settled(void) {
	return hud_ready() && !still.again && !still.phase;
}

bool hud_ready(void) {
	return hud.hudOn && hud.hudShown && (!hud.hudProf->hud.still.dim || hud.hudBackValid || still.none);
}

bool hud_faded_out(void) {
	if (!hud.hudProf || !hud.hudShown || hud.hudOn || hud.hudProf->hud.card.tile) return false;
	if (hud.hudProf->hud.keep[0].addr && !keepStale && memprobes_match(hud.hudProf->hud.keep, 4, sec.emu)) return false;
	hud.hudShown = hud.hudHeldOk = false, run.goneFor = 0;
	if (sec.debug) fprintf(stderr, "frame %llu: HUD gone (faded out)\n", (unsigned long long) sec.frame);
	return true;
}

/* hud.alt.shade: a pixel darkened (to a third) */
/* GEN-30, once a frame after update_hud. The game's renderer says which pixels its windows hide (emu_hud_wipe); they are a
 * wipe while their number goes one way, frame after frame, in a shape that isn't a letterbox's bars. Closed all the way,
 * the picture stays so until the game shows something again */
/* nothing on the game screen but a few words at most */
static bool mostly_black(void) {
	int lit = 0;
	for (int i = 0; i < GBA_W * GBA_H; i += 7) lit += (emu_pixel_n(sec.emu, i) & 0xF0F0F0) != 0;
	return lit < GBA_W * GBA_H / 7 / 20;
}
/* The pixels wiped (n of them) are a box with the picture all round it: a message's window opening, not a wipe */
static bool wipe_box(const uint8_t* bits, int n) {
	int x0 = GBA_W, x1 = -1, y0 = GBA_H, y1 = -1;
	for (int y = 0; y < GBA_H; ++y) {
		for (int x = 0; x < GBA_W; ++x) {
			if (bits[y * (GBA_W / 8) + (x >> 3)] >> (x & 7) & 1) x0 = S_MIN(x0, x), x1 = S_MAX(x1, x), y0 = S_MIN(y0, y), y1 = y;
		}
	}
	return x0 > 0 && y0 > 0 && x1 < GBA_W - 1 && y1 < GBA_H - 1 && (x1 - x0 + 1) * (y1 - y0 + 1) == n;
}
static bool wipe_like(uint32_t a, uint32_t b) {
	for (int sh = 0; sh < 24; sh += 8) {
		if (abs((int) (a >> sh & 0xFF) - (int) (b >> sh & 0xFF)) > 0x10) return false;
	}
	return true;
}
void hud_wipe_step(void) {
	const uint8_t* bits;
	uint32_t colour;
	bool ragged;
	const int n = emu_hud_wipe(sec.emu, &bits, &colour, &ragged);
	const int all = GBA_W * GBA_H;
	const bool full = n >= all - all / 100;
	if (n) wipe.counted = !bits || hud.hooks.layers;
	const int darkWas = wipe.dark;
	const int way = wipe.last < 0 || n == wipe.last ? 0 : n > wipe.last ? 1 : -1;
	const int was = wipe.phase;
	if (way && way == wipe.way) ++wipe.run;
	else if (way) wipe.way = way, wipe.run = 1;
	else if (wipe.phase != 1) wipe.run = 0; /* (one can take a step every other frame: `stood`) */
	wipe.stood = way ? 0 : wipe.stood + 1;
	/* (all of it at once, in white, is a fade: the HUD follows those by itself) */
	const bool black = !((colour | colour >> 8 | colour >> 16) & 0xF0);
	/* (all the layers still out, over a backdrop that isn't the colour it closed in any more, isn't closed: the next place
	 * is coming in. And a picture with a hole in it opens only as something shows there, and as the hole grows: words
	 * over the black aren't one) */
	const bool lit = full && wipe.phase == 2 && !wipe_like(colour, wipe.shut);
	if (full) wipe.phase = lit ? 0 : wipe.phase || black ? 2 : 0;
	else if (wipe.phase == 2) wipe.phase = n ? way < 0 && !second_game_black() ? 1 : 2 : mostly_black() || map_unlit() ? 2 : 0;
	else if (wipe.phase == 1) wipe.phase = !n || wipe.stood > WIPE_STOOD ? 0 : 1;
	else if (n && ragged && way && wipe.run >= 2 && !(bits && wipe_box(bits, n))) wipe.phase = 1; /* (no bits: the core has told a box itself) */
	wipe.last = n;
	if (wipe.phase == 2) run.first = true, run.firstGone = 0; /* (HudMove.notFirst) */
	if (n) wipe.colour = 0xFF000000u | colour;
	if (wipe.phase == 2 && was != 2) wipe.shut = wipe.colour;
	if (sec.debug && wipe.phase != was) fprintf(stderr, "frame %llu: wipe %s (%d pixels, colour %06X)\n", (unsigned long long) sec.frame,
	                                            wipe.phase == 2 ? "closed" : wipe.phase ? "under way" : "over", n, (unsigned) (wipe.colour & 0xFFFFFF));
	if (was == 2 && wipe.phase != 2 && !hud.hudOn && hud.hudShown && hud.hudProf && !hud.hudProf->hud.card.tile &&
	    !(hud.hudProf->hud.keep[0].addr && !keepStale && memprobes_match(hud.hudProf->hud.keep, 4, sec.emu))) {
		/* (what comes after it has no HUD: the logo or the map at once, not the last picture again) */
		hud.hudShown = hud.hudHeldOk = false, run.goneFor = 0;
		second_fade_dark(4); /* (the HUD can come back a few frames later: a door between two stars) */
		if (sec.debug) fprintf(stderr, "frame %llu: HUD gone (closed by the wipe)\n", (unsigned long long) sec.frame);
	}
	/* (hud.card: the Sonic Advance games' act cards sweep in and off over black, and have the second screen to themselves) */
	const bool on = wipe.phase && hud.hudShown && !wipe.counted && hud.hudProf && !hud.hudProf->hud.card.tile;
	/* (a shape with sprites in it that has come and gone, a keyhole: the game leaves its windows on, and the HUD's sprites
	 * out of them, till it has faded out: the pieces stay whole till then) */
	if (wipe.phase == 1 && emu_hud_wipe_sprites()) wipe.tail = 60;
	else if (wipe.phase || !hud.hudOn) wipe.tail = 0;
	else if (wipe.tail) --wipe.tail;
	wipe_fade_step(n);
	if (sec.debug && wipe.dark != darkWas && (!wipe.dark || wipe.dark == 256 || !darkWas)) fprintf(stderr, "frame %llu: second screen %s\n", (unsigned long long) sec.frame, !wipe.dark ? "lit again after the wipe" : wipe.dark == 256 ? "dark with the wipe" : "darkening with the wipe");
	emu_hud_no_windows(on || wipe.dark || wipe.tail > 0);
	if (on) {
		if (!wipe.src && !(wipe.src = malloc(sizeof(hud.hudCanvas)))) return;
		if (wipe.fresh || !wipe.on) memcpy(wipe.src, hud.hudCanvas, sizeof(hud.hudCanvas));
		for (int y = 0; y < GBA_H; ++y) {
			uint32_t* o = &hud.hudCanvas[y * 2 * HUD_CW];
			const uint32_t* from = &wipe.src[y * 2 * HUD_CW];
			const uint8_t* b = bits + y * (GBA_W / 8);
			for (int x = 0; x < GBA_W; ++x) {
				const bool w = wipe.phase == 2 || ((b[x >> 3] >> (x & 7)) & 1);
				for (int k = 0; k < 4; ++k) {
					const int i = (k >> 1) * HUD_CW + x * 2 + (k & 1);
					o[i] = w ? wipe.colour : from[i];
				}
			}
		}
	} else if (wipe.on && !wipe.fresh && hud.hudShown) {
		memcpy(hud.hudCanvas, wipe.src, sizeof(hud.hudCanvas)); /* (over, and nothing new: the picture as it was) */
	} else {
		wipe.on = wipe.fresh = false;
		return;
	}
	hud.hooks.presentHud(hud.hudCanvas);
	wipe.on = on, wipe.fresh = false;
}

static uint32_t shade_px(uint32_t c) {
	return (c & 0xFF000000) | (((c >> 2) & 0x3F3F3F) + ((c >> 3) & 0x1F1F1F));
}

static uint32_t *over, *orig; /* (hud_over_map's picture and its shade's copy; hud_close frees them) */
static int overSize, origSize;
/* Profile hud.overMap: the map picture with the HUD's pieces in it (where
 * the picture has the profile's mapClear colour): each piece as last seen
 * (hud_take_pieces). */
const uint32_t* hud_over_map(const uint32_t* px) {
	if (!hud.hudProf || (!sec.overOn && !hud.hudProf->hud.logoUnder)) return px;
	const typeof(hud.hudProf->hud)* h = &hud.hudProf->hud;
	if (h->logoUnder && hud.combatProf && !hud.combatMade) make_combat_canvas();
	if (overSize != sec.mapW * sec.mapH) {
		free(over);
		over = malloc((size_t) sec.mapW * sec.mapH * 4);
		overSize = over ? sec.mapW * sec.mapH : 0;
		if (!over) return px;
	}
	uint32_t mapClr = h->mapClear & 0xFFFFFF;
	/* a piece that goes alone (a conversation): on the plain background,
	 * the others waiting */
	int alone = -1;
	for (int m = 0; m < 4; ++m) {
		if (h->moves[m].alone && hud.pieces[m].valid) alone = m;
	}
	hud.overAlone = alone >= 0;
	memcpy(over, alone >= 0 && h->logoUnder && hud.combatPx ? hud.combatPx : px, (size_t) sec.mapW * sec.mapH * 4);
	int px0[4] = { 0 }, py0[4] = { 0 };
	for (int k = 0; k < 8; ++k) {
		int m = k & 3;
		const HudMove* mv = &h->moves[m];
		const Piece* pc = &hud.pieces[m];
		/* the pieces, then the ones that follow them (over everything) */
		if (!pc->valid || (k < 4) == (mv->follow > 0 || mv->alone)) continue;
		if (alone >= 0 && m != alone) continue;
		int x0 = mv->how == 'C' ? mv->x - (pc->w - 1) / 2 : mv->how == 'R' ? mv->x - pc->w + 1 : mv->x;
		int y0 = mv->vhow == 'M' ? mv->y - (pc->h - 1) / 2 : mv->vhow == 'B' ? mv->y - pc->h + 1 : mv->y;
		if (mv->asIs) {
			x0 = pc->sx + (sec.mapW - GBA_W) / 2, y0 = pc->sy + (sec.mapH - GBA_H) / 2;
			if (mv->asIsBottom && pc->atBottom && !hud.hudAlt) y0 = sec.mapH - pc->h;
		}
		if (mv->wide) {
			/* as wide as the picture: each pixel from the piece's, scaled */
			int sw = pc->w * sec.mapW / GBA_W, sh = pc->h * sec.mapW / GBA_W;
			x0 = pc->sx * sec.mapW / GBA_W;
			for (int y = 0; y < sh; ++y) {
				for (int x = 0; x < sw; ++x) {
					uint32_t c = pc->px[(y * GBA_W / sec.mapW) * pc->w + x * GBA_W / sec.mapW];
					int nx = x0 + x, ny = y0 + y;
					if (!c || nx < 0 || ny < 0 || nx >= sec.mapW || ny >= sec.mapH) continue;
					over[ny * sec.mapW + nx] = c;
				}
			}
			px0[m] = x0, py0[m] = y0;
			continue;
		}
		if (mv->follow) {
			int a = mv->follow - 1;
			if (!hud.pieces[a].valid) continue;
			x0 = pc->sx + px0[a] - hud.pieces[a].sx;
			y0 = pc->sy + py0[a] - hud.pieces[a].sy;
		}
		px0[m] = x0, py0[m] = y0;
		uint32_t bc = mv->box ? (mv->box & 0xFF) << 16 | (mv->box & 0xFF00) | (mv->box >> 16 & 0xFF) : 0x1000000;
		if (mv->box) {
			/* the box goes round the piece */
			for (int y = y0 - mv->pad; y < y0 + pc->h + mv->pad; ++y) {
				for (int x = x0 - mv->pad; x < x0 + pc->w + mv->pad; ++x) {
					if (x < 0 || y < 0 || x >= sec.mapW || y >= sec.mapH) continue;
					uint32_t* o = &over[y * sec.mapW + x];
					if ((*o & 0xFFFFFF) == mapClr) *o = 0xFF000000u | bc;
				}
			}
		}
		bool shade = mv->alone && hud.hudAlt && h->alt.shade;
		if (shade) {
			if (origSize != sec.mapW * sec.mapH) free(orig), orig = malloc((size_t) sec.mapW * sec.mapH * 4), origSize = orig ? sec.mapW * sec.mapH : 0;
			if (orig) {
				/* the black (the game screen's, stretched over the whole
				 * picture) darkens; the piece's other pixels (the lettering)
				 * go where it is */
				memcpy(orig, over, (size_t) sec.mapW * sec.mapH * 4);
				for (int ny = 0; ny < sec.mapH; ++ny) {
					int ly = ny * GBA_H / sec.mapH - pc->sy;
					for (int nx = 0; nx < sec.mapW; ++nx) {
						int lx = nx * GBA_W / sec.mapW - pc->sx;
						uint32_t c = lx >= 0 && ly >= 0 && lx < pc->w && ly < pc->h ? pc->px[ly * pc->w + lx] : 0;
						if (c && (c & 0xFFFFFF) == 0) over[ny * sec.mapW + nx] = shade_px(orig[ny * sec.mapW + nx]);
					}
				}
				for (int y = 0; y < pc->h; ++y) {
					for (int x = 0; x < pc->w; ++x) {
						uint32_t c = pc->px[y * pc->w + x];
						int nx = x0 + x, ny = y0 + y;
						if (!c || (c & 0xFFFFFF) == 0 || nx < 0 || ny < 0 || nx >= sec.mapW || ny >= sec.mapH) continue;
						over[ny * sec.mapW + nx] = c;
					}
				}
				continue;
			}
		}
		for (int y = 0; y < pc->h; ++y) {
			for (int x = 0; x < pc->w; ++x) {
				uint32_t c = pc->px[y * pc->w + x];
				int nx = x0 + x, ny = y0 + y;
				if (!c || nx < 0 || ny < 0 || nx >= sec.mapW || ny >= sec.mapH) continue;
				uint32_t* o = &over[ny * sec.mapW + nx];
				if (mv->follow || mv->alone || mv->top || (*o & 0xFFFFFF) == mapClr || (*o & 0xFFFFFF) == bc) *o = c;
			}
		}
	}
	if (h->logoUnder && hud.combatPx) {
		/* the logo behind: where nothing else is: last */
		for (int i = 0; i < sec.mapW * sec.mapH; ++i) {
			if ((over[i] & 0xFFFFFF) == mapClr) over[i] = hud.combatPx[i];
		}
	}
	return over;
}

/* (second.h hook) a new map picture is in: what the HUD split keeps of it (the
 * held number, the level list's title row) */
void hud_new_map(bool fresh) {
	if (fresh && hud.hudProf && hud.hudProf->hud.held.over.x1 && sec.mapRes.frames[0] && sec.mapRes.w * sec.mapRes.h <= GBA_W * GBA_H) {
		/* hud.held.over: the number, laid over the held picture */
		hud.heldNumW = sec.mapRes.w, hud.heldNumH = sec.mapRes.h;
		memcpy(hud.heldNum, sec.mapRes.frames[0], (size_t) sec.mapRes.w * sec.mapRes.h * 4);
		hud.hudLogoBelowDone = false;
	}
	if (fresh && hud.hudProf && hud.hudProf->hud.mapTitleRows && sec.mapRes.w == GBA_W && sec.mapRes.frames[0]) {
		/* the level list's title row (SMA-7), held for the level */
		if (!hud.mapTitleN) hud.hudLogoBelowDone = false; /* (the logo moves down under it) */
		hud.mapTitleN = S_MIN(hud.hudProf->hud.mapTitleRows, 32);
		for (int i = 0; i < GBA_W * hud.mapTitleN; ++i) hud.mapTitle[i] = sec.mapRes.frames[0][i] | 0xFF000000;
		++hud.mapTitleGen;
	}
}

/* profile.combat's picture (and hud.logoUnder's): the logo as on any
 * other second screen (GEN-1), at a GBA pixel per GBA pixel of the map
 * picture. */
void make_combat_canvas(void) {
	hud.combatMade = true;
	uint32_t* px = malloc((size_t) sec.mapW * sec.mapH * 4);
	if (!px) return;
	for (int i = 0; i < sec.mapW * sec.mapH; ++i) px[i] = second_idle_back();
	logo_draw(px, sec.mapW, sec.mapH, S_MAX(1, sec.mapW / GBA_W), 0, LOGO_IDLE);
	hud.hooks.presentCombat(px);
	free(hud.combatPx);
	hud.combatPx = px; /* (hud.logoUnder) */
}

/* The HUD's pictures freed as the game ends (second_close): the fights'
 * picture and hud_over_map's. */
void hud_close(void) {
	free(gh.pic);
	memset(&gh, 0, sizeof(gh));
	free(rise.px);
	memset(&rise, 0, sizeof(rise));
	free(wipe.src);
	wipe = (typeof(wipe)) { .last = -1 };
	emu_hud_no_windows(false);
	free(slide.held);
	slide.held = NULL, slide.step = -1, hud.gameShown = NULL;
	free(rp.pic);
	rp.pic = NULL, rp.n = 0, rp.mode = 0;
	free(hud.combatPx);
	hud.combatPx = NULL, hud.combatMade = false;
	free(over), free(orig);
	over = orig = NULL, overSize = origSize = 0;
	free(resumeFb), free(resumeMap);
	resumeFb = resumeMap = NULL, run.kept = run.mapSaved = false;
	free(hud.statePx);
	hud.statePx = NULL, hud.statePxHave = hud.stateLoaded = false;
	free(still.src), free(still.cand), free(still.prev);
	still = (typeof(still)) { .last = -1, .box = { GBA_W, GBA_H, -1, -1 } };
	free(gb.px);
	gb.px = gb.cand = gb.out = NULL, tint.idx = NULL, gb.ok = false;
}

/* The HUD split's and the fights' picture's set-up for a game (lp: its
 * profile, or NULL), from ss_setup once the capture exists: the HUD moves
 * only when there's another screen to put it on (screens > 1). (Was inline
 * in game.c's ss_setup.) */
void hud_logo_pictures(void) {
	if (!hud.hudProf) return;
	const typeof(hud.hudProf->hud)* h = &hud.hudProf->hud;
	if (h->card.tile) card_logo();
	if ((h->logoBelow || h->logoBehind) && !h->held.y1 && !h->mapTitleRows && !hud.hudLogoBelowDone) hud_make_logo_below();
}

void hud_setup(const MapProfile* lp, int screens) {
	/* the HUD moves only when there's another screen to put it on */
	hud.hudProf = lp && lp->hud.on[0].addr && screens > 1 ? lp : NULL;
	emu_hud_game_reg(hud.hudProf ? hud.hudProf->hud.gameReg.addr : 0, hud.hudProf ? hud.hudProf->hud.gameReg.bits : 0);
	emu_hud_rows(hud.hudProf ? hud.hudProf->hud.rows : 0);
	emu_hud_rows_black(hud.hudProf ? hud.hudProf->hud.rowsBlack : 0);
	emu_hud_rows_under(hud.hudProf ? hud.hudProf->hud.rowsUnder : 0);
	EmuFull full = { .found = false };
	if (hud.hudProf && emu_full_find(sec.emu, &full)) fprintf(stderr, "HUD split: a full screen patch, the game screen whole\n");
	emu_hud_full(&full);
	profilesFull = full;
	emu_hud_last_row(hud.hudProf && hud.hudProf->hud.lastRow);
	gh.have = 0;
	emu_hud_copy_above(hud.hudProf ? hud.hudProf->hud.copyAbove : 0);
	emu_hud_redraw(hud.hudProf && hud.hudProf->hud.redraw);
	emu_hud_band(hud.hudProf && hud.hudProf->hud.band, true, hud.hudProf && hud.hudProf->hud.band == BAND_WATCH);
	hud.combatProf = sec.mc && lp && lp->combat[0].addr && screens > 1 ? lp : NULL;
	hud.combatOn = hud.combatMade = false;
	for (int m = 0; m < 4; ++m) hud.pieces[m].valid = false, hud.pieces[m].still = 0;
	if (hud.hudProf) {
		/* the sprites that move; tagged ones only if the tags go in */
		memcpy(hud.hudObjs, hud.hudProf->hud.objs, sizeof(hud.hudObjs));
		if (full.found && hud.hudProf->hud.fullObjs[0].tileMax) {
			memset(hud.hudObjs, 0, sizeof(hud.hudObjs));
			memcpy(hud.hudObjs, hud.hudProf->hud.fullObjs, sizeof(hud.hudProf->hud.fullObjs));
		}
		bool patched = profile_patch_rom(hud.hudProf, sec.emu);
		if (patched) fprintf(stderr, "HUD split: ROM patched\n");
		for (int i = 0; !patched && i < 12; ++i) hud.hudObjs[i].tagged = 0;
		memcpy(hud.hudWorldObjs, hud.hudProf->hud.world.objs, sizeof(hud.hudWorldObjs));
		for (int i = 0; !patched && i < 4; ++i) hud.hudWorldObjs[i].tagged = 0;
	}
	else if (lp) profile_unpatch_rom(lp, sec.emu);
	hud.hudOn = false;
	hud.composed = false;
	hud.hudShown = false;
	hud.hudHeldOk = false;
	hud.mirrorHave = hud.mirrorOn = false;
	hud.hudScene = false;
	hud.hudCard = false, hud.cardHave = false, hud.cardGoing = false, hud.cardScore = -1, hud.sideScore = -1;
	hud.hudFadeEff = hud.hudFadeIn = 0;
	memset(hud.hudPalRef, 0, sizeof(hud.hudPalRef));
	hud.hudWorld = false;
	hud.hudAlt = false;
	hud.hudOffLatch = false;
	hud.hudLogoDone = false;
	hud.hudLogoBelowDone = false;
	hud.cardLogoMade = false; /* (the last game's logo stays in card_logo's picture otherwise) */
	hud.kbgT = 0, hud.kbgLogoDone = false;
	bool wantKbg = lp && lp->hud.bgLive.layers;
	if (wantKbg && !kbgp) {
		kbgp = calloc(1, sizeof(*kbgp));
		if (kbgp) kbg.cacheGain = -1;
		else fprintf(stderr, "HUD: no memory for the live background (%u KiB): the logo instead\n", (unsigned) (sizeof(Kbg) >> 10));
	}
	if (!wantKbg) free(kbgp), kbgp = NULL;
	/* hud.statePic: its picture's room, made for such a profile only; none left over from the game before */
	const bool wantState = hud.hudProf && hud.hudProf->hud.statePic;
	if (wantState && !hud.statePx) hud.statePx = calloc(GBA_W * GBA_H, sizeof(*hud.statePx));
	if (!wantState) free(hud.statePx), hud.statePx = NULL;
	hud.statePxHave = hud.stateLoaded = false, hud.stateFrames = hud.stateSettled = 0;
	/* hud.still: its pictures' room, likewise */
	free(still.src), free(still.cand), free(still.prev);
	still = (typeof(still)) { .last = -1, .box = { GBA_W, GBA_H, -1, -1 } };
	hudWhole = false;
	if (hud.hudProf) {
		const typeof(hud.hudProf->hud)* h = &hud.hudProf->hud;
		if (h->still.dim) still.src = malloc(GBA_W * GBA_H * 4), still.cand = malloc(GBA_W * GBA_H * 4), still.prev = malloc(sizeof(hud.hudBack));
		if (!still.src || !still.cand) free(still.src), free(still.cand), still.src = still.cand = NULL;
		for (int m = 0; m < HUD_MOVES; ++m) hudWhole |= h->moves[m].q == 3 || h->moves[m].fit.x1 || h->alt.moves[m].q == 3;
	}
	if (kbgp) kbg.gone = 0, kbg.up = KBG_FULL, kbg.keepOk = false;
	hud.mapTitleN = 0;
	++hud.mapTitleGen;
	hud.hudBackValid = false, hud.hudNoBack = false, hud.hudWait = 0, hud.retakeBack = RETAKE_NONE;
	hud.hudRegrab = 0;
	/* (and what carried over from the game played before: its card's logo, its kept picture and number,
	 * the card's and the onWith sprite's timing, the kept effect layers, the steps' counters) */
	hud.cardLogoMade = false;
	hud.heldArmed = true, hud.heldN = 0, hud.heldNumW = 0;
	hud.cardTaken = false, hud.cardPreFor = 0, hud.cardAway = 1000;
	hud.onWithAt = 0;
	hud.hideBeforeOn = false;
	hud.hudKeep = 0;
	run = (typeof(run)) { .lastRacing = -1 };
	seeMin = INT_MAX;
	keepStale = false, hud.hudAge = 0;
	gb.have = gb.drawn = gb.grab = gb.fresh = gb.stale = gb.lifted = false, gb.streak = gb.cands = 0;
	tint.step = -1, tint.loaded = tint.trusted = false;
	/* (hud.gameBack: its pictures only for a profile with one, on a core that draws the backdrop it needs) */
	free(gb.px);
	gb.px = gb.cand = gb.out = NULL, tint.idx = NULL, gb.ok = false;
	if (hud.hudProf && hud.hudProf->hud.gameBack && emu_hud_game_backdrop(sec.emu, false)) {
		const size_t n = (size_t) GBA_W * GBA_H;
		gb.px = malloc(3 * n * sizeof(uint32_t) + n);
		if (gb.px) gb.cand = gb.px + n, gb.out = gb.cand + n, tint.idx = (uint8_t*) (gb.out + n), gb.ok = true;
	}
	slide.step = -1, hud.gameShown = NULL;
	rp.n = 0, rp.mode = 0;
}

void hud_state_loaded(void) {
	rise.have = false;
	wipe.phase = 0, wipe.last = -1, wipe.run = 0;
	hud.statePxHave = false, hud.stateFrames = hud.stateSettled = 0;
	hud.stateLoaded = hud.statePx != NULL; /* (the next update_hud drops it unless the game is paused) */
	tint.step = -1, tint.loaded = true; /* (hud.gameBack.tint: the colours followed are the loaded moment's) */
	gb.have = gb.fresh = false, gb.cands = 0; /* (and the frame held is another moment's: black till taken again) */
	replay_reset(); /* (hud.replay: the pictures kept are another moment's) */
	run.kept = run.backdropKept = run.backGrabbed = run.mapSaved = false, run.resumeLeft = 0;
	hud.retakeBack = RETAKE_LOADED;
	/* (hud.still: the loaded moment's own, from its block, or taken again) */
	if (still.src && !hud.hudProf->hud.still.title) {
		still.have = still.again = false, still.mix = 0, still.phase = still.next = still.tries = 0, still.last = -1;
		still.quick = true;
		still.box[0] = GBA_W, still.box[1] = GBA_H, still.box[2] = still.box[3] = -1;
		hud.hudBackValid = false, hud.hudFadeEff = hud.hudFadeIn = 0;
	}
	/* (hud.mapAt.with: the loaded moment's map measured and placed afresh: another course's, maybe) */
	if (hud.hudProf && rule_count(&hud.hudProf->hud.mapAt.with, 1)) hud.mapFound = hud.mapPlaced = false;
}

const uint32_t* hud_state_picture(void) {
	const typeof(hud.hudProf->hud)* h = hud.hudProf ? &hud.hudProf->hud : NULL;
	return h && h->statePic && hud.statePx && hud.statePxHave && hud.hudOn && memprobes_match(h->stay, 2, sec.emu)
	           ? hud.statePx
	           : NULL;
}

void hud_state_picture_loaded(const void* px) {
	if (!hud.statePx) return;
	memcpy(hud.statePx, px, sizeof(hud.hudPx));
	hud.statePxHave = hud.stateLoaded = true, hud.stateFrames = hud.stateSettled = 0;
}

void hud_rewound(void) {
	wipe.last = -1, wipe.run = 0;
	replay_reset();
	gh.have = 0;
	/* (run.backGrabbed stays: a rewind is in the same race) */
	run.kept = run.backdropKept = run.mapSaved = false, run.resumeLeft = 0;
	if (!hud.retakeBack) hud.retakeBack = RETAKE_REWOUND;
	still.look = true, still.phase = 0;
	hud.hudAge -= 2;
	if (hud.hudProf && hud.hudProf->hud.keepNotRewound && hud.hudAge < 0) keepStale = true;
	run.altOrLeft = 0; /* (hud.alt.onOrHold is for after an arrival, not before it) */
}

/* A game with fights shown as their own picture (profile .combat), once a
 * frame: the fights' picture made when the game starts a fight (or always,
 * logoAlways), and fights on or off after a few frames of it, not on one odd
 * frame. (Was inline in game.c's frame loop.) */
void hud_combat_step(void) {
	/* a fight: after a few frames of it, not on one odd frame */
	hud.combatInGame = hud.combatProf->hud.on[0].addr && memprobes_match(hud.combatProf->hud.on, 1, sec.emu);
	if ((hud.combatInGame || hud.combatProf->hud.logoAlways) && hud.combatProf->hud.logoUnder && !hud.combatMade) make_combat_canvas();
	bool c = memprobes_match(hud.combatProf->combat, 2, sec.emu) ||
	         (hud.combatProf->combatOr[0].addr && memprobes_match(hud.combatProf->combatOr, 2, sec.emu));
	run.streak = c != hud.combatOn ? run.streak + 1 : 0;
	if (run.streak >= 3) {
		hud.combatOn = c;
		run.streak = 0;
		if (hud.combatOn && !hud.combatMade) make_combat_canvas();
		fprintf(stderr, "frame %llu: fight %s (the second screen's logo %s)\n", (unsigned long long) sec.frame, hud.combatOn ? "on" : "off",
		        hud.combatOn ? "up" : "gone");
	}
}
