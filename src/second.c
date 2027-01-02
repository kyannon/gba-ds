/* The second screen, without SDL (libretro core, discussion #75): its state
 * (sec, second.h); a game's set-up and teardown (second_open, second_drop,
 * second_close); the per-frame step (second_step: when to capture the map and
 * picking up what comes in, the screen copy, the tall and climb views, the
 * HUD, the fights); the states' block; the idle logo; the pixel steps. Moved
 * out of game.c without changing what it does; what puts the pictures on
 * screen is the app's (or a core's), through sec.hooks and hud.hooks. */
#include "second.h"
#include "toggle.h"
#include "hud.h"
#include "twins.h"
#include "rgba.h"
#include "above.h"
#include "climb.h"
#include "gbtwin.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "clamp.h"

/* (the trace: tests, second_trace_begin below) */
static void trace(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void trace_open(int screens);
static void trace_loaded(const uint8_t* block, size_t n);
static void trace_step_end(void);
static void trace_free_pictures(void);

/* (only this file's: the steps second_open / second_step / second_close run) */
/* the still map for "Map Animations: Off" into out (r->w * r->h), the pixels
 * that animate marked in mask; pick is the profile's stillPick (STILL_*) */
static void compose_still(const MapResult* r, int pick, uint32_t* out, unsigned char* mask);
/* the picture faded to level (0 .. 256) */
static const uint32_t* second_fade(const uint32_t* px, size_t n, int level);
/* once a frame, after the game's frame: when to capture the map, picking up a
 * finished capture, the pages, the profile's hideWhen / logoIf / liveView */
static bool shotPaused, shotFailed; /* MapProfile.blackShot: blackIf matches; no picture could be shown for it */
static void map_refresh_step(void);
static void live_view_step(const MapProfile* lvp);
static const MapProfile* liveOnlyProf; /* a logo-only game's profile with a liveView (live_view_step from second_step) */
/* a new map picture is in sec.mapRes (fresh: a capture; else kept with a state) */
static void map_show_new(bool fresh);
/* a logo-only game's screen copy (sec.snapProf), once a frame */
static void update_snapshot(void);
/* A game's set-up, in second_open: second_reset first; once the capture
 * exists (sec.mc), hud_setup (hud.h), then second_map_setup */
static void second_reset(void);
static void second_map_setup(const char* code, bool logoOnly);
/* the frame is mostly dark (a fade) */
static bool frame_is_dark(Emu* e);
static bool second_map_faded(void);
/* a loaded state's block, not yet put back, dropped (second_open) */
static void second_restore_drop(void);
static const MapProfile* gbTwinProf; /* (GB-18) a Game Boy game's copy for its other screen (gbtwin.c) */
/* the climb view's counters (update_climb), started again by second_open */
static int climbMissing; /* frames in a level with no picture from the copy */
static int climbBetween; /* frames of black since a level went, with the view still up */
static bool climbBlackTop;

SecondState sec = { .mapW = GBA_W, .mapH = GBA_H, .mapShownIdx = -1, .fadeLevel = 256, .gameFade = 256, .gameLit = 256, .tgWait = -1 };

/* GEN-7: a state GBA DS saved for this game while the second screen showed
 * the logo (its block, without a picture) leaves the picture from before the
 * load up only until the first capture after it answers; if that brings
 * none, or the game can't be captured there at all, the logo: never a
 * picture from another moment (a party on the file menu, a soldier from
 * another battle). A state without GBA DS's block (another emulator's, one
 * from before GEN-7, the tests' fixtures) or another release's loads as
 * before: the tests load fixtures to stand in for play going on.
 * loadStaleAsked: that capture has been asked for. */
static bool loadStale, loadStaleAsked;
static void load_stale_set(bool pic) {
	loadStale = !pic && sec.mc && sec.mapShownIdx >= 0;
	loadStaleAsked = false;
}

void second_new_subject(void) {
	trace("new_subject");
	sec.refresh.forceMap = true;
	sec.refresh.forceRoom = false;
}

/* the map's frames animate (not a profile whose map is still: mapStill) */
bool map_anim(void) {
	const MapProfile* p = sec.mc ? mapcap_profile(sec.mc) : NULL;
	return !(p && p->mapStill);
}


static int cmp_u32(const void* a, const void* b) {
	uint32_t x = *(const uint32_t*) a, y = *(const uint32_t*) b;
	return x < y ? -1 : x > y;
}

/* Builds the still map for "Map Animations: Off" into out (w * h), and marks
 * the pixels that animate in mask. Each animated spot (pixels that change,
 * grouped when they're within a few pixels of each other) is taken from the
 * frame where it is most visible: its brightest state (a marker that blinks
 * on and off, a pulsing glow at its peak), with STILL_RED its reddest if it
 * has red in it, or with STILL_COVER the state that
 * covers the most pixels unlike the spot's surroundings, ties going to the
 * one with the most contrast. */
static void compose_still(const MapResult* r, int pick, uint32_t* out, unsigned char* mask) {
	int n = r->nFrames, w = r->w, h = r->h, wh = w * h;
	memcpy(out, r->frames[0], (size_t) wh * 4);
	memset(mask, 0, (size_t) wh);
	if (n < 2 || pick == STILL_FIRST) return;
	for (int i = 0; i < wh; ++i) {
		uint32_t p = r->frames[0][i] & 0xFFFFFF;
		for (int f = 1; f < n && !mask[i]; ++f) mask[i] = (r->frames[f][i] & 0xFFFFFF) != p;
	}
	int* label = calloc((size_t) wh, sizeof(int));
	int* queue = malloc((size_t) wh * sizeof(int));
	if (!label || !queue) {
		free(label);
		free(queue);
		return;
	}
	static uint32_t sample[4096];
	const int R = 3; /* animated pixels this close belong to the same spot */
	int spots = 0;
	for (int seed = 0; seed < wh; ++seed) {
		if (!mask[seed] || label[seed]) continue;
		/* flood-fill one spot; list its pixels in queue[0..len) */
		int id = ++spots, len = 0, head = 0;
		int x0 = w, y0 = h, x1 = 0, y1 = 0;
		label[seed] = id;
		queue[len++] = seed;
		while (head < len) {
			int p = queue[head++], px = p % w, py = p / w;
			x0 = S_MIN(x0, px), x1 = S_MAX(x1, px), y0 = S_MIN(y0, py), y1 = S_MAX(y1, py);
			for (int dy = -R; dy <= R; ++dy) {
				for (int dx = -R; dx <= R; ++dx) {
					int nx = px + dx, ny = py + dy;
					if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
					int q = ny * w + nx;
					if (mask[q] && !label[q]) label[q] = id, queue[len++] = q;
				}
			}
		}
		x0 = S_MAX(x0 - 2, 0), y0 = S_MAX(y0 - 2, 0), x1 = S_MIN(x1 + 2, w - 1), y1 = S_MIN(y1 + 2, h - 1);
		/* the surroundings' colour: most common still pixel around the spot */
		uint32_t bg = 0;
		if (pick == STILL_COVER) {
			int ns = 0;
			for (int y = y0; y <= y1; ++y) {
				for (int x = x0; x <= x1 && ns < (int) (sizeof(sample) / sizeof(sample[0])); ++x) {
					if (!mask[y * w + x]) sample[ns++] = r->frames[0][y * w + x] & 0xFFFFFF;
				}
			}
			qsort(sample, ns, sizeof(sample[0]), cmp_u32);
			for (int i = 0, run = 0, top = 0; i < ns; ++i) {
				run = i && sample[i] == sample[i - 1] ? run + 1 : 1;
				if (run > top) top = run, bg = sample[i];
			}
		}
		int best = 0;
		long bestA = -1, bestB = -1;
		/* STILL_RED: a spot with real red in any frame is judged by how red it
		 * is (red above the mean of green and blue, summed); else brightest */
		bool red = false;
		for (int f = 0; f < n && pick == STILL_RED && !red; ++f) {
			for (int i = 0; i < len && !red; ++i) {
				uint32_t p = r->frames[f][queue[i]];
				int pr = p & 0xFF, pg = (p >> 8) & 0xFF, pb = (p >> 16) & 0xFF;
				red = pr - (pg > pb ? pg : pb) > 80;
			}
		}
		for (int f = 0; f < n; ++f) {
			const uint32_t* fr = r->frames[f];
			long a = 0, b = 0;
			for (int i = 0; i < len; ++i) {
				uint32_t p = fr[queue[i]];
				if (pick == STILL_COVER) a += (p & 0xFFFFFF) != bg;
				else if (red) a += S_MAX(0, (int) (p & 0xFF) - (int) (((p >> 8) & 0xFF) + ((p >> 16) & 0xFF)) / 2);
				else a += (p & 0xFF) + ((p >> 8) & 0xFF) + ((p >> 16) & 0xFF);
			}
			if (pick == STILL_COVER) {
				for (int y = y0; y <= y1; ++y) {
					for (int x = x0; x <= x1; ++x) {
						uint32_t p = fr[y * w + x];
						if (x < x1) {
							uint32_t q = fr[y * w + x + 1];
							for (int c = 0; c < 24; c += 8) b += abs((int) ((p >> c) & 0xFF) - (int) ((q >> c) & 0xFF));
						}
						if (y < y1) {
							uint32_t q = fr[(y + 1) * w + x];
							for (int c = 0; c < 24; c += 8) b += abs((int) ((p >> c) & 0xFF) - (int) ((q >> c) & 0xFF));
						}
					}
				}
			}
			if (a > bestA || (a == bestA && b > bestB)) best = f, bestA = a, bestB = b;
		}
		for (int i = 0; i < len; ++i) out[queue[i]] = r->frames[best][queue[i]];
	}
	free(label);
	free(queue);
}

static uint32_t* fadeBuf; /* (second_fade's; second_close frees it) */
static size_t fadeN;
/* A turn that waits (GEN-14): the picture at fade level (0 black .. 256 as
 * it is), in a buffer of its own kept between calls; px itself if there's
 * no room for one. (Was inline in game.c's upload_map_frame.) */
static const uint32_t* second_fade(const uint32_t* px, size_t n, int level) {
	if (n > fadeN) {
		uint32_t* grown = realloc(fadeBuf, n * 4);
		if (!grown) return px; /* (the old buffer kept, not lost) */
		fadeBuf = grown, fadeN = n;
	}
	for (size_t i = 0; i < n; ++i) {
		uint32_t c = px[i];
		uint32_t r = (c & 0xFF) * (uint32_t) level >> 8, g = ((c >> 8) & 0xFF) * (uint32_t) level >> 8, b = ((c >> 16) & 0xFF) * (uint32_t) level >> 8;
		fadeBuf[i] = (c & 0xFF000000u) | r | g << 8 | b << 16;
	}
	return fadeBuf;
}

/* One colour all over, nearly: a fade to black or to white, a blank screen. */
bool frame_is_flat(Emu* e, const uint32_t* fb) { /* (fb: a picture of its own; else the game's) */
	long sum = 0, n = 0;
	static int l[GBA_W * GBA_H / 7 + 1];
	for (int i = 0; i < GBA_W * GBA_H; i += 7) {
		uint32_t c = fb ? fb[i] : emu_pixel_n(e, i);
		l[n] = (int) ((c & 0xFF) + ((c >> 8) & 0xFF) + ((c >> 16) & 0xFF));
		sum += l[n++];
	}
	long mean = sum / n, off = 0;
	for (long i = 0; i < n; ++i) off += labs(l[i] - mean) > 36;
	return off * 20 < n; /* 95% within 12 a channel of the average */
}

static bool frame_is_dark(Emu* e) {
	/* dark: under 1 bright pixel in 40 of the ones sampled; a lit picture says no after the first few hundred */
	const int total = (GBA_W * GBA_H + EMU_DARK_STEP - 1) / EMU_DARK_STEP, most = (total - 1) / 40;
	/* (the 3DS's render workers count them as they make the picture: read here, each sample of a dark one costs a cache miss) */
	const int counted = emu_bright_samples(e);
	if (counted >= 0) return counted <= most;
	int bright = 0;
	for (int i = 0; i < GBA_W * GBA_H; i += EMU_DARK_STEP) {
		if (emu_bright(emu_pixel_n(e, i)) && ++bright > most) return false;
	}
	return true;
}

/* hud.fadeWhole: the game's own fade of its whole screen, as its blend registers have it */
#define WHOLE_FULL 16
#define WHOLE_BOOT 60
static struct {
	int amount; /* 0 (none) to WHOLE_FULL */
	bool white; /* to white, else to black */
	int held; /* frames the game has been black or white all over since, its registers cleared */
	int low, high, stood; /* the palette's darkest and brightest channels last frame, and how long they've been that */
	int byPal; /* a fade made with the whole palette: 1 to or from white, -1 up from black */
	int boot; /* frames left since the game was started or reset, in which a black game screen is a fade's start (RCR-6) */
} whole;
static uint32_t* wholeBuf; /* (whole_faded's; second_close frees it) */
static size_t wholeN;

/* the captured picture as faded as the game screen; px itself if it isn't, or there's no room */
static const uint32_t* whole_faded(const uint32_t* px, size_t n) {
	if (!whole.amount) return px;
	if (n > wholeN) {
		uint32_t* grown = realloc(wholeBuf, n * 4);
		if (!grown) return px;
		wholeBuf = grown, wholeN = n;
	}
	uint8_t lut[256];
	for (int v = 0; v < 256; ++v) lut[v] = (uint8_t) (whole.white ? v + (255 - v) * whole.amount / WHOLE_FULL : v - v * whole.amount / WHOLE_FULL);
	for (size_t i = 0; i < n; ++i) {
		const uint32_t c = px[i];
		wholeBuf[i] = (c & 0xFF000000u) | lut[c & 0xFF] | (uint32_t) lut[c >> 8 & 0xFF] << 8 | (uint32_t) lut[c >> 16 & 0xFF] << 16;
	}
	return wholeBuf;
}

/* put picture idx up: the HUD's pieces over it, faded during a turn that
 * waits (GEN-14), handed to the app (unless it is up already) */
void upload_map_frame(int idx) {
	const uint32_t* px = map_px(idx);
	if ((idx == sec.mapShownIdx && !sec.overDirty) || !px) return;
	sec.overDirty = false;
	px = whole_faded(px, (size_t) sec.mapW * sec.mapH); /* (under the pieces, which the game's fade is in already) */
	px = hud_over_map(px); /* (the HUD's pieces over it: hud.c) */
	if (sec.fadeLevel < 256) {
		/* (a turn that waits, GEN-14: only the picture fades, so the
		 * shader and the bezel stay as they are) */
		px = second_fade(px, (size_t) sec.mapW * sec.mapH, sec.fadeLevel);
	}
	sec.hooks.present(px);
	sec.mapShownIdx = idx;
}

/* stillPx is from an older map (built only when it's shown) */
static bool stillStale;
static bool update_still(void) {
	int w = sec.mapRes.w, h = sec.mapRes.h, wh = w * h;
	uint32_t* px = malloc((size_t) wh * 4);
	unsigned char* mask = malloc((size_t) wh);
	if (!px || !mask) {
		free(px);
		free(mask);
		return false;
	}
	const MapProfile* prof = sec.mc ? mapcap_profile(sec.mc) : NULL;
	compose_still(&sec.mapRes, prof ? (int) prof->stillPick : STILL_BRIGHT, px, mask);
	if (sec.stillValid && sec.stillW == w && sec.stillH == h) {
		bool same = true;
		for (int i = 0; i < wh && same; ++i) same = px[i] == sec.stillPx[i] || mask[i];
		if (same) {
			free(px);
			free(mask);
			return false;
		}
	}
	free(sec.stillPx);
	free(mask);
	sec.stillPx = px, sec.stillW = w, sec.stillH = h, sec.stillValid = true;
	return true;
}

/* A new map picture in mapRes (a capture; or one kept with a save state,
 * `fresh` false: the level name above the HUD isn't taken from it, it's
 * kept on its own) */
static void map_show_new(bool fresh) {
	sec.mapInactive = false;
	sec.mapPlace = fresh ? sec.capPlace : -1, sec.placeAway = 0;
	if (!fresh) sec.capRoom = false; /* (a state's own picture: a loaded state) */
	if (!fresh || sec.capSubject) sec.capSubject = false, toggle_new_subject();
	hud_new_map(fresh); /* (what the HUD split keeps of it: hud.c) */
	sec.mapShownIdx = -1;
	/* (pages, a few seconds each: Fire Emblem's unit status; they
	 * keep turning at their pace through new captures) */
	bool pages = sec.mapRes.pages;
	if (!pages) sec.mapAnimStart = sec.frame;
	/* the still (each marker frozen) is only shown with map animations
	 * off, and building it is real work: only then */
	bool stillChanged = false;
	stillStale = map_anim();
	if (!stillStale) stillChanged = update_still();
	/* (a profile that says which page is up, by what the player has open: that one at once, not the first for a frame) */
	const MapProfile* mp = sec.mc ? mapcap_profile(sec.mc) : NULL;
	int first = pages || (mp && mp->holdPage) ? second_page() : 0;
	upload_map_frame(map_anim() ? first : STILL_IDX);
	if (sec.debug) fprintf(stderr, "frame %llu: map %s (%d frame(s) %d apart%s)\n", (unsigned long long) sec.frame, fresh ? "updated" : "from the save state",
	                   sec.mapRes.nFrames, sec.mapRes.frameStep, stillStale ? "" : stillChanged ? ", still changed" : ", still unchanged");
}

/* a picture of the second screen by its index (STILL_IDX: the still) */
const uint32_t* map_px(int idx) {
	return idx == STILL_IDX ? (sec.stillValid ? sec.stillPx : NULL) : sec.mapRes.frames[idx];
}

static void map_refresh_step(void) {
	{
		/* (logoIf: the logo for now, SM4-11; a logo-only game's from its HUD's profile) */
		const MapProfile* lp = sec.mc ? mapcap_profile(sec.mc) : hud.hudProf;
		bool lf = lp && ((lp->logoIf[0].addr && memprobes_match(lp->logoIf, 2, sec.emu)) ||
		                 (lp->logoIfOr[0].addr && memprobes_match(lp->logoIfOr, 2, sec.emu)));
		if (lf && !sec.logoForced && hud_wiped_shut()) lf = false; /* (GEN-30: a place loading behind a closed wipe isn't a pause) */
		if (lf) sec.logoHolding = lp->logoIfLast ? 0 : 60;
		else if (sec.logoHolding > 0) --sec.logoHolding;
		lf = lf || sec.logoHolding > 0;
		if (lp && lp->logoLong.frames) {
			if (memprobes_match(&lp->logoLong.when, 1, sec.emu)) {
				sec.logoLongRun = S_MIN(sec.logoLongRun + 1, lp->logoLong.frames), sec.logoLongGap = 0;
			} else if (memprobes_match(&lp->logoLong.pause, 1, sec.emu)) {
				sec.logoLongGap = 0;
			} else if (++sec.logoLongGap >= lp->logoLong.gap) {
				sec.logoLongRun = sec.logoLongGap = 0;
			}
			lf = lf || sec.logoLongRun >= lp->logoLong.frames;
		}
		if (sec.debug && lf != sec.logoForced) fprintf(stderr, "frame %llu: logo only %s\n", (unsigned long long) sec.frame, lf ? "on" : "off");
		sec.logoForced = lf;
		/* (blackIf: the second screen fading to black while it matches, back as it stops; 16 frames) */
		bool black = lp && lp->blackIf[0].addr && memprobes_match(lp->blackIf, 2, sec.emu);
		if (lp && lp->blackShot) shotPaused = black, black = black && shotFailed;
		if (black) sec.blackTo = lp->blackTo;
		/* (blackTo: that colour until the game screen comes back from the black between, then one fade with it) */
		if (!black && sec.blackLevel > 0 && sec.blackTo && second_fading_out()) black = true;
		sec.blackLevel = black ? S_MIN(255, sec.blackLevel + 16) : S_MAX(0, sec.blackLevel - 16);
	}
	if (sec.mc) {
		++sec.refresh.sinceMapRequest;
		/* the profile's sprite hiding, where it's only for some moments
		 * (hideWhen: Lady Sia's HUD in play, not its credits or pause
		 * screen); from the next frame drawn */
		if (sec.hideWhenProf && memprobes_match(sec.hideWhenProf->hideWhen, 2, sec.emu) != sec.hideWhenOn) {
			sec.hideWhenOn = !sec.hideWhenOn;
			emu_hide_sprites(sec.emu, sec.hideWhenOn ? sec.hideWhenProf->hideSprites : NULL, sec.hideWhenOn ? sec.hideWhenN : 0);
			if (sec.hideWhenProf->hideLayers) emu_layers(sec.emu, sec.hideWhenOn ? 0x1F & ~sec.hideWhenProf->hideLayers : 0x1F);
			if (sec.hideWhenProf->hideLayers & HIDE_WINDOWS) emu_windows(sec.emu, !sec.hideWhenOn);
			if (sec.debug) fprintf(stderr, "frame %llu: sprite hiding %s\n", (unsigned long long) sec.frame, sec.hideWhenOn ? "on" : "off");
		}
		bool dark = frame_is_dark(sec.emu);
		if (sec.refresh.wasDark && !dark) sec.refresh.refreshAt = (long) sec.frame + 6;
		sec.refresh.wasDark = dark;
		if (sec.refresh.refreshAt >= 0 && (long) sec.frame >= sec.refresh.refreshAt) {
			sec.refresh.forceMap = true;
			sec.refresh.forceRoom = true;
			sec.refresh.refreshAt = -1;
			if (sec.debug) fprintf(stderr, "frame %llu: room transition\n", (unsigned long long) sec.frame);
		}
		const MapProfile* mp = mapcap_profile(sec.mc);
		int soon = mp ? mp->menuSoon : 0;
		if (soon) sec.menuHeld = sec.mapShownIdx >= 0 && mapcap_in_menu(sec.mc, sec.emu) ? sec.menuHeld + 1 : 0;
		if (sec.mapShownIdx >= 0 && (soon ? sec.menuHeld >= soon : (sec.frame % 30 == 0 || second_map_faded()) && mapcap_in_menu(sec.mc, sec.emu))) {
			/* quit to the title: the map belongs to the old session */
			mapcap_forget_play(sec.mc);
			sec.mapShownIdx = -1;
			sec.mapInactive = false;
			sec.refresh.forceMap = true, sec.refresh.forceRoom = false;
			/* (always logged: what sends the second screen back to the logo) */
			fprintf(stderr, "frame %llu: second screen back to the logo (the profile's menu probes matched)\n", (unsigned long long) sec.frame);
		}
		/* (place: a scene in another place than the map's, BF-4) */
		const MapProfile* pp = mapcap_profile(sec.mc);
		if (pp && pp->placeAway && sec.mapShownIdx >= 0 && sec.mapPlace >= 0) {
			int64_t at = mapcap_place(sec.mc, sec.emu);
			sec.placeAway = at && at != sec.mapPlace ? sec.placeAway + 1 : 0;
			if (sec.placeAway >= (second_map_faded() ? 1 : pp->placeAway)) {
				sec.mapShownIdx = -1;
				sec.mapInactive = false;
				sec.placeAway = 0;
				sec.refresh.forceMap = true, sec.refresh.forceRoom = false;
				fprintf(stderr, "frame %llu: second screen back to the logo (another place than the map's)\n", (unsigned long long) sec.frame);
			}
		}
		uint32_t rk = mapcap_room_key(sec.mc, sec.emu);
		if (rk != sec.refresh.seenRoomKey) sec.refresh.seenRoomKey = rk, sec.refresh.seenRoomFor = 0;
		else ++sec.refresh.seenRoomFor;
		/* a change counts once it has held for 3 frames (a cursor
		 * gliding to its place, Mario walking a path: not each step);
		 * a capture still running for the old one is called off, so
		 * the new one starts as soon as it has stopped */
		bool roomChanged = rk && rk != sec.refresh.lastRoomKey && sec.refresh.seenRoomFor >= 2;
		if (roomChanged && mapcap_busy(sec.mc)) mapcap_cancel(sec.mc);
		if (mapcap_busy(sec.mc)) ++sec.captureFrames;
		else if (sec.captureFrames) sec.lastCaptureFrames = sec.captureFrames, sec.captureFrames = 0;
		/* Back off while captures keep failing (e.g. the game says "playing"
		 * but the map can't open: intro cutscenes, briefings). Each failed
		 * attempt emulates a few seconds in the background, which starves
		 * the game and its audio on slower devices. */
		const char* why = NULL;
		int fails = mapcap_failures(sec.mc, &why);
		if (fails != sec.refresh.lastFails) {
			if (sec.debug && fails) fprintf(stderr, "frame %llu: map capture failed (%d in a row): %s\n",
			                            (unsigned long long) sec.frame, fails, why ? why : "?");
			const MapProfile* dp = mapcap_profile(sec.mc);
			if (fails && why && dp && dp->dimWhenUnavailable &&
			    (!strcmp(why, "map screen did not appear") || !strcmp(why, "map button did nothing"))) {
				sec.mapInactive = true;
			}
			sec.refresh.lastFails = fails;
		}
		/* quick "no map here" failures (A Link to the Past indoors) cost little
		 * and are expected, so they don't back off */
		bool cheapFail = why && !strncmp(why, "map button did nothing", 22); /* (Pokémon's menu failures say why in brackets) */
		/* (a profile's own interval, when it's quicker: Swordcraft Story) */
		const MapProfile* ip = mapcap_profile(sec.mc);
		int every = ip && ip->interval > 0 && ip->interval < sec.cfg->mapInterval ? ip->interval : sec.cfg->mapInterval;
		int interval = cheapFail ? every : every << S_MIN(fails, 3);
		/* capture_throttle: further apart while the frames run late (squared: 87% speed, 1.3 times); not after
		 * failures, whose backoff above already spaces them out */
		if (sec.cfg->captureThrottle > 0 && !fails) {
			double late = S_MAX(sec.lateness, 1.0); /* (never set, by a frontend that doesn't time its frames: on time) */
			interval = (int) (interval * S_MIN(late * late, (double) sec.cfg->captureThrottle));
		}
		/* capture_duty: the next periodic capture waits N times as long as the last one took, so one runs at most 1/N
		 * of the time (a room change still asks for one at once) */
		if (sec.cfg->captureDuty > 0 && !fails) interval = S_MAX(interval, sec.lastCaptureFrames * sec.cfg->captureDuty);
		/* after failures, a room change still triggers a try, but no more
		 * often than the normal interval */
		bool due = sec.refresh.sinceMapRequest >= interval || sec.pressCap ||
		           ((sec.refresh.forceMap || roomChanged) && (!fails || sec.refresh.sinceMapRequest >= every));
		if (due && !mapcap_busy(sec.mc) && mapcap_live_ok(sec.mc, sec.emu) && !(sec.viewWait && sec.tgState == TG_FADE_OUT)) { /* (not while the old view fades out: its picture is still the one up) */
			/* a new subject (a room, a loaded state) shows the game's own view again */
			if ((roomChanged || sec.refresh.forceMap) && !(ip && ip->keepView && !sec.cfg->autoRotate)) sec.viewAlt = false;
			mapcap_set_alt(sec.viewAlt && sec.cfg->toggle);
			if (mapcap_request(sec.mc, sec.emu)) {
				sec.refresh.sinceMapRequest = 0;
				sec.refresh.lastRoomKey = rk;
				sec.capPlace = mapcap_place(sec.mc, sec.emu);
				sec.capSubject = roomChanged || sec.refresh.forceMap; /* (not a refresh of the same subject) */
				sec.capRoom = sec.refresh.forceMap ? sec.refresh.forceRoom : roomChanged;
				sec.refresh.forceMap = false, sec.refresh.forceRoom = false;
				if (loadStale) loadStaleAsked = true;
				if (sec.pressCap) sec.pressCap = false, sec.tgCapWant = sec.capDone + 1;
			}
		}
		toggle_step();
		bool fresh = mapcap_poll(sec.mc, sec.mapRes.serial, &sec.mapRes);
		if (fresh && mapcap_in_menu(sec.mc, sec.emu)) {
			/* a capture that finished after quitting to the title: drop it */
		} else if (fresh) {
			map_show_new(true);
			++sec.capDone;
		} else if (((map_anim() && sec.mapRes.nFrames > 1) || sec.fadeUpload) && sec.mapShownIdx >= 0) {
			int idx = second_page();
			sec.fadeUpload = false;
			upload_map_frame(idx);
		}
		if (fresh) loadStale = false;
		else if (loadStale && !mapcap_busy(sec.mc) && (loadStaleAsked || !mapcap_live_ok(sec.mc, sec.emu))) {
			/* (GEN-7: a loaded state with no picture of its own, and none to be
			 * had here: not the picture from before the load) */
			loadStale = false;
			if (sec.mapShownIdx >= 0) {
				sec.mapShownIdx = -1;
				sec.mapInactive = false;
				/* (always logged, as the menu probes' drop is) */
				fprintf(stderr, "frame %llu: second screen back to the logo (the state loaded was saved on the logo, and none was captured here)\n",
				        (unsigned long long) sec.frame);
			}
		}
		/* a profile's own live picture (Mega Man Battle Network's maps on
		 * the net), drawn every frame over whatever was captured; when it
		 * stops, the captured picture again */
		live_view_step(mapcap_profile(sec.mc));
	}
}

/* A profile's own live picture (liveView), every frame: from the map refresh above, or (a logo-only game's, under its
 * HUD: Godzilla: Domination!'s arena, GZD-7) from second_step */
static void live_view_step(const MapProfile* lvp) {
	const uint32_t* lv = lvp && lvp->liveView && sec.romPath ? lvp->liveView(sec.emu, sec.romPath) : NULL;
	sec.livePx = lv;
	if (lv) {
		if (!sec.logoOnly) {
			sec.hooks.present(lv);
			if (sec.mapShownIdx < 0) sec.mapShownIdx = 0;
		}
		if (!sec.liveOn && sec.debug) fprintf(stderr, "frame %llu: live view on\n", (unsigned long long) sec.frame);
		sec.liveOn = true;
	} else if (sec.liveOn) {
		sec.liveOn = false;
		if (sec.debug) fprintf(stderr, "frame %llu: live view off\n", (unsigned long long) sec.frame);
		if (sec.logoOnly) return; /* (its picture was only ever under the HUD) */
		if (sec.mapRes.ok && map_px(sec.mapShownIdx)) {
			sec.overDirty = true;
			upload_map_frame(sec.mapShownIdx);
		} else {
			sec.mapShownIdx = -1;
		}
	}
}

/* how many of the probes (up to 8) the frame matches, each colour within tol */
int probes_hit(Emu* e, const Probe* p, int tol) {
	int n = 0;
	for (int i = 0; i < 8 && (p[i].x || p[i].y || p[i].rgb); ++i) {
		uint32_t c = emu_pixel(e, p[i].x, p[i].y);
		int dr = (int) (c & 0xFF) - (int) ((p[i].rgb >> 16) & 0xFF);
		int dg = (int) ((c >> 8) & 0xFF) - (int) ((p[i].rgb >> 8) & 0xFF);
		int db = (int) ((c >> 16) & 0xFF) - (int) (p[i].rgb & 0xFF);
		n += abs(dr) <= tol && abs(dg) <= tol && abs(db) <= tol;
	}
	return n;
}

/* Renders the current frame again without these sprites (on top of the
 * ones already hidden: `kept`, put back afterwards) into out, then puts the
 * game back exactly as it was (state, picture, sound). */
void snapshot_hiding_sprites_poke(const SpriteRule* hide, int n, const SpriteRule* kept, int nKept, uint32_t* out, uint32_t pokeAt, uint16_t pokeV);
void snapshot_hiding_sprites(const SpriteRule* hide, int n, const SpriteRule* kept, int nKept, uint32_t* out) {
	snapshot_hiding_sprites_poke(hide, n, kept, nKept, out, 0, 0);
}
static void* snapState; /* (snapshot_hiding_sprites_poke's; second_close frees it) */
static size_t snapStateN;
/* The same with a halfword written into the game's memory first (pokeAt 0:
 * none), for that one frame */
void snapshot_hiding_sprites_poke(const SpriteRule* hide, int n, const SpriteRule* kept, int nKept, uint32_t* out, uint32_t pokeAt, uint16_t pokeV) {
	static uint32_t raw[GBA_W * GBA_H];
	size_t sz = emu_state_size(sec.emu);
	if (sz > snapStateN) {
		free(snapState);
		snapState = malloc(sz);
		snapStateN = snapState ? sz : 0;
	}
	if (!snapState || !emu_state_save(sec.emu, snapState)) {
		emu_fb_copy(sec.emu, out);
		return;
	}
	emu_fb_copy(sec.emu, raw);
	SpriteRule all[12];
	int na = 0;
	for (int i = 0; i < nKept && na < 12; ++i) all[na++] = kept[i];
	for (int i = 0; i < n && na < 12; ++i) all[na++] = hide[i];
	emu_hide_sprites(sec.emu, all, na);
	emu_state_load(sec.emu, snapState);
	if (pokeAt) emu_write16(sec.emu, pokeAt, pokeV);
	/* (a core whose picture is a frame late (armGBA on the 3DS) runs another
	 * for the first one's picture: the state is put back after either way) */
	for (int i = 0, n = 1 + emu_frame_lag(sec.emu); i < n; ++i) emu_frame(sec.emu, 0);
	emu_fb_copy(sec.emu, out);
	emu_hide_sprites(sec.emu, nKept ? kept : NULL, nKept);
	emu_state_load(sec.emu, snapState);
	int16_t drop[2048];
	while (emu_audio_read(sec.emu, drop, 1024) > 0) {}
	emu_fb_set(sec.emu, raw);
}

/* The second screen kept with save states (inside the state file: emu.c
 * emu_state_file_*_extra): what it holds that the loaded game can't give
 * back at once. A block "GDS2", version, the game's code, then sections
 * (a 4-letter tag, a size, the data):
 *   MAP  the map or status pictures shown (w, h, frames, step, frames' pixels)
 *   SNAP the screen copied there (THPS2's goal sheet)
 *   TITL the level name kept above the HUD (Super Mario Advance 2)
 *   CARD the title card taken (Sonic Advance)
 *   HELD, HNUM  the HUD's held rows and the number over them (hud.held)
 *   HUDP the HUD picture of a pause (hud.statePic: Nicktoons Racing), GBA_W x GBA_H pixels; 153,608 bytes
 *        in every game's largest block
 *   SHOT blackShot's picture, the game screen as the pause began: GBA_W x GBA_H greys, a byte each; 38,400 bytes
 *   BACK the backdrop behind the HUD (hud.still, GEN-29): what its place is known by, then GBA_W x GBA_H pixels; 153,612 bytes
 * Put back at the next frame after the load (second_frame_start), where
 * the game's code is the same; anything else of the second screen comes
 * back from the loaded game as usual. */
typedef struct { uint8_t* p; size_t n, cap; } Blob;
static void blob_add(Blob* b, const void* d, size_t n) {
	if (b->n + n > b->cap) {
		size_t c = S_MAX(b->cap * 2, b->n + n + 4096);
		uint8_t* q = realloc(b->p, c);
		if (!q) return;
		b->p = q, b->cap = c;
	}
	memcpy(b->p + b->n, d, n), b->n += n;
}
static void blob_u32(Blob* b, uint32_t v) { blob_add(b, &v, 4); }
static void blob_section(Blob* b, const char* tag, const void* d, size_t n) {
	blob_add(b, tag, 4), blob_u32(b, (uint32_t) n), blob_add(b, d, n);
}
/* a loaded state's block, until second_frame_start puts it back (second_state_loaded) */
static uint8_t* restoreBlock;
static size_t restoreN;
static bool restorePending;
void* second_state_save(size_t* n) {
	if (restorePending) { /* (not put back yet: the loaded moment's block, as it is) */
		void* p = restoreBlock ? malloc(restoreN) : NULL;
		if (p) memcpy(p, restoreBlock, restoreN);
		*n = p ? restoreN : 0;
		return p;
	}
	Blob b = { 0 };
	blob_add(&b, "GDS2", 4), blob_u32(&b, 1), blob_add(&b, sec.subCode, 4);
	if (sec.mapShownIdx >= 0 && !sec.snapProf && sec.mapRes.ok && sec.mapRes.frames[0] && sec.mapRes.nFrames > 0 && sec.mapRes.w > 0 && sec.mapRes.h > 0) {
		Blob m = { 0 };
		size_t px = (size_t) sec.mapRes.w * sec.mapRes.h * 4;
		blob_u32(&m, (uint32_t) sec.mapRes.w), blob_u32(&m, (uint32_t) sec.mapRes.h), blob_u32(&m, (uint32_t) sec.mapRes.nFrames), blob_u32(&m, (uint32_t) sec.mapRes.frameStep);
		for (int i = 0; i < sec.mapRes.nFrames; ++i) blob_add(&m, sec.mapRes.frames[i], px);
		if (m.p) blob_section(&b, "MAP ", m.p, m.n);
		free(m.p);
	}
	if (sec.snapProf && sec.mapShownIdx >= 0) blob_section(&b, "SNAP", sec.snapShown, sizeof(sec.snapShown));
	if (hud_shot()) blob_section(&b, "SHOT", hud_shot(), GBA_W * GBA_H);
	if (hud.mapTitleN > 0) {
		Blob t = { 0 };
		blob_u32(&t, (uint32_t) hud.mapTitleN), blob_add(&t, hud.mapTitle, (size_t) GBA_W * hud.mapTitleN * 4);
		if (t.p) blob_section(&b, "TITL", t.p, t.n);
		free(t.p);
	}
	if (hud.hudProf && hud.hudProf->hud.held.y1 && hud.heldN > 0) {
		Blob t = { 0 };
		blob_u32(&t, (uint32_t) hud.heldN), blob_add(&t, hud.heldPic, (size_t) GBA_W * hud.heldN * 4);
		if (t.p) blob_section(&b, "HELD", t.p, t.n);
		free(t.p);
		if (hud.heldNumW > 0) {
			Blob u = { 0 };
			blob_u32(&u, (uint32_t) hud.heldNumW), blob_u32(&u, (uint32_t) hud.heldNumH), blob_add(&u, hud.heldNum, (size_t) hud.heldNumW * hud.heldNumH * 4);
			if (u.p) blob_section(&b, "HNUM", u.p, u.n);
			free(u.p);
		}
	}
	if (hud.hudProf && hud.hudProf->hud.card.tile && hud.hudBackValid && hud.cardScore >= 0) {
		Blob c = { 0 };
		blob_u32(&c, (uint32_t) hud.cardScore), blob_add(&c, hud.cardBest, sizeof(hud.cardBest));
		if (c.p) blob_section(&b, "CARD", c.p, c.n);
		free(c.p);
	}
	const uint32_t* hudPic = hud_state_picture(); /* (hud.statePic: a pause's HUD, which the game doesn't keep) */
	if (hudPic) blob_section(&b, "HUDP", hudPic, sizeof(hud.hudPx));
	uint32_t sig;
	const uint32_t* backPic = hud_still_picture(&sig);
	if (!backPic) backPic = mapcap_back(sec.mc, &sig);
	if (backPic) {
		Blob c = { 0 };
		blob_u32(&c, sig), blob_add(&c, backPic, (size_t) GBA_W * GBA_H * 4);
		if (c.p) blob_section(&b, "BACK", c.p, c.n);
		free(c.p);
	}
	const MapProfile* mp = sec.mc && !mapcap_busy(sec.mc) ? mapcap_profile(sec.mc) : NULL;
	if (mp && mp->composeKeep.n) blob_section(&b, "KEEP", mp->composeKeep.p, mp->composeKeep.n);
	*n = b.n;
	return b.p;
}

/* the header, then MAP or SNAP (never together: the larger), TITL (32 rows at
 * most), HELD, HNUM, CARD, HUDP, BACK and KEEP at their largest (crops are inside the GBA frame) */
size_t second_state_max_size(void) {
	size_t pic = (size_t) GBA_W * GBA_H * 4, map = 8 + 16 + pic * MAP_MAX_FRAMES, snap = 8 + sizeof(sec.snapShown);
	return 12 + (map > snap ? map : snap) + (8 + 4 + (size_t) GBA_W * 32 * 4) + (8 + 4 + pic) + (8 + 8 + pic) +
	       (8 + 4 + sizeof(hud.cardBest)) + (8 + pic) + (8 + 4 + pic) + (8 + COMPOSE_KEEP_MAX);
}

static const uint8_t* blob_find(const uint8_t* b, size_t n, const char* tag, uint32_t* size) {
	for (size_t at = 12; at + 8 <= n;) {
		uint32_t sz;
		memcpy(&sz, b + at + 4, 4);
		if (at + 8 + sz > n) break;
		if (!memcmp(b + at, tag, 4)) return *size = sz, b + at + 8;
		at += 8 + sz;
	}
	return NULL;
}
static uint32_t rd32(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
static bool second_state_matches(const uint8_t* b, size_t n, const char* code) {
	return b && n >= 12 && !memcmp(b, "GDS2", 4) && rd32(b + 4) == 1 && !memcmp(b + 8, code, 4);
}
/* a loaded state's frames are pages when this game's profile says its
 * frames are (a state keeps the frames and their pace, not what they are) */
static bool state_pages(int nFrames) {
	const MapProfile* hp = sec.mc ? mapcap_profile(sec.mc) : NULL;
	return nFrames > 1 && hp && (hp->pages || hp->views);
}

void second_state_load(const uint8_t* b, size_t n) {
	bool ours = second_state_matches(b, n, sec.subCode);
	/* what was kept from before the load is another moment's: the title
	 * card and the level name go (back from the state, if it has them) */
	if (hud.hudProf && hud.hudProf->hud.card.tile) hud.hudBackValid = hud.cardHave = false, hud.cardScore = -1, hud.sideScore = -1;
	hud.mapTitleN = 0, hud.hudLogoBelowDone = false;
	++hud.mapTitleGen;
	hud.heldN = 0, hud.heldNumW = 0, hud.heldArmed = true;
	sec.logoForced = false, sec.logoHolding = 0, sec.logoLongRun = sec.logoLongGap = 0, sec.blackLevel = 0;
	hud_shot_loaded(NULL), shotFailed = false;
	if (sec.snapProf && sec.snapProf->snap.step) sec.mapShownIdx = -1, sec.snapHave = sec.snapTaking = false; /* (the screen kept is another moment's: the state's own, below) */
	if (!ours) {
		if (b && sec.debug) fprintf(stderr, "load state: its second screen is for another game or version: not used\n");
		loadStale = false; /* (as before: GEN-7) */
		return;
	}
	bool pic = false; /* (a picture of its own put up: load_stale_set) */
	uint32_t sz;
	const uint8_t* d;
	if ((d = blob_find(b, n, "MAP ", &sz)) && sz >= 16) {
		int w = (int) rd32(d), h = (int) rd32(d + 4), nf = (int) rd32(d + 8), step = (int) rd32(d + 12);
		size_t px = (size_t) w * h * 4;
		/* (only at the size this game's captures are: frames are that big) */
		if (sec.mapRes.frames[0] && w == sec.mapRes.w && h == sec.mapRes.h && nf >= 1 && nf <= MAP_MAX_FRAMES && sz == 16 + px * nf) {
			for (int i = 0; i < nf; ++i) memcpy(sec.mapRes.frames[i], d + 16 + px * i, px);
			sec.mapRes.nFrames = nf, sec.mapRes.frameStep = step, sec.mapRes.pages = state_pages(nf), sec.mapRes.ok = true, sec.mapRes.pixels = sec.mapRes.frames[0];
			map_show_new(false);
			pic = true;
		} else if (!sec.mapRes.frames[0] && w > 0 && h > 0 && nf >= 1 && nf <= MAP_MAX_FRAMES && sz == 16 + px * nf) {
			/* (no capture yet this session: the frames made here, as mapcap_poll does) */
			for (int i = 0; i < MAP_MAX_FRAMES; ++i) sec.mapRes.frames[i] = malloc(px);
			bool ok = true;
			for (int i = 0; i < MAP_MAX_FRAMES; ++i) ok = ok && sec.mapRes.frames[i];
			if (ok) {
				for (int i = 0; i < nf; ++i) memcpy(sec.mapRes.frames[i], d + 16 + px * i, px);
				sec.mapRes.w = w, sec.mapRes.h = h, sec.mapRes.nFrames = nf, sec.mapRes.frameStep = step, sec.mapRes.pages = state_pages(nf), sec.mapRes.ok = true, sec.mapRes.pixels = sec.mapRes.frames[0];
				map_show_new(false);
				pic = true;
			}
		}
	}
	if (sec.snapProf && (d = blob_find(b, n, "SNAP", &sz)) && sz == sizeof(sec.snapShown)) {
		memcpy(sec.snapShown, d, sz);
		sec.hooks.presentGba(sec.snapShown);
		sec.mapShownIdx = 0;
		sec.snapHave = true;
		pic = true;
	}
	load_stale_set(pic);
	if ((d = blob_find(b, n, "SHOT", &sz)) && sz == GBA_W * GBA_H) hud_shot_loaded(d);
	if ((d = blob_find(b, n, "TITL", &sz)) && sz >= 4) {
		int rows = (int) rd32(d);
		if (rows > 0 && rows <= 32 && sz == 4 + (size_t) GBA_W * rows * 4) memcpy(hud.mapTitle, d + 4, sz - 4), hud.mapTitleN = rows, ++hud.mapTitleGen;
	}
	if (hud.hudProf && hud.hudProf->hud.held.y1 && (d = blob_find(b, n, "HELD", &sz)) && sz >= 4) {
		int rows = (int) rd32(d);
		/* (only a picture of the rows the profile takes: one an earlier build took otherwise
		 * would land in the wrong place, Street Fighter Alpha 3's VS screen, SFA-6) */
		const typeof(hud.hudProf->hud.held)* hp = &hud.hudProf->hud.held;
		int want = S_MIN(hp->y1, GBA_H - 1) - hp->y0 + 1;
		if (rows == want && sz == 4 + (size_t) GBA_W * rows * 4) memcpy(hud.heldPic, d + 4, sz - 4), hud.heldN = rows;
		/* (hud.held.layers: one an earlier version kept is the whole screen, nothing clear in it) */
		if (hp->layers) {
			int clear = 0;
			for (int i = 0; i < hud.heldN * GBA_W; ++i) clear += !(hud.heldPic[i] >> 24);
			if (!clear) hud.heldN = 0;
		}
	}
	if (hud.hudProf && hud.hudProf->hud.held.over.x1 && (d = blob_find(b, n, "HNUM", &sz)) && sz >= 8) {
		int w = (int) rd32(d), hh = (int) rd32(d + 4);
		if (w > 0 && hh > 0 && w * hh <= GBA_W * GBA_H && sz == 8 + (size_t) w * hh * 4) memcpy(hud.heldNum, d + 8, sz - 8), hud.heldNumW = w, hud.heldNumH = hh;
	}
	if (hud.hudProf && hud.hudProf->hud.card.tile && (d = blob_find(b, n, "CARD", &sz)) && sz == 4 + sizeof(hud.cardBest)) {
		hud.cardScore = (int) rd32(d);
		memcpy(hud.cardBest, d + 4, sizeof(hud.cardBest));
		hud_card_loaded();
	}
	if (hud.hudProf && hud.hudProf->hud.statePic && (d = blob_find(b, n, "HUDP", &sz)) && sz == sizeof(hud.hudPx))
		hud_state_picture_loaded(d);
	if (hud.hudProf && hud.hudProf->hud.still.dim && (d = blob_find(b, n, "BACK", &sz)) && sz == 4 + (size_t) GBA_W * GBA_H * 4)
		hud_still_loaded(d + 4, rd32(d));
	else if (sec.mc && (d = blob_find(b, n, "BACK", &sz)) && sz == 4 + (size_t) GBA_W * GBA_H * 4)
		mapcap_back_set(sec.mc, d + 4, rd32(d));
	{
		const MapProfile* kp = sec.mc && !mapcap_busy(sec.mc) ? mapcap_profile(sec.mc) : NULL;
		if (kp && kp->composeKeep.n && (d = blob_find(b, n, "KEEP", &sz)) && sz == kp->composeKeep.n) memcpy(kp->composeKeep.p, d, sz);
	}
	if (sec.debug) fprintf(stderr, "load state: the second screen from it (%s%s%s%s%s%s%s)\n", blob_find(b, n, "MAP ", &sz) ? " map" : "",
	                   blob_find(b, n, "SNAP", &sz) ? " copy" : "", blob_find(b, n, "TITL", &sz) ? " title" : "", blob_find(b, n, "CARD", &sz) ? " card" : "",
	                   blob_find(b, n, "HELD", &sz) ? " held" : "", blob_find(b, n, "HUDP", &sz) ? " HUD" : "",
	                   blob_find(b, n, "BACK", &sz) ? " backdrop" : "");
}

static void update_snapshot(void) {
	const typeof(sec.snapProf->snap)* sn = &sec.snapProf->snap;
	if (sn->step) {
		if (restorePending) return; /* (a state was just loaded: the screen kept is still the last moment's until second_frame_start) */
		const bool up = sec.mapShownIdx >= 0;
		const int what = sn->step(sec.emu, up);
		/* (not frame_is_flat: Night Walk's card is black but for its name, a few stars and a walker) */
		int i = 1;
		if (what == SNAP_TAKE && !sec.snapTaking) sec.snapHave = false; /* (a new one: the last isn't its picture) */
		if (what != SNAP_NOTHING) sec.snapTaking = what == SNAP_TAKE;
		while (what == SNAP_TAKE && i < GBA_W * GBA_H && !((emu_pixel_n(sec.emu, i) ^ emu_pixel_n(sec.emu, 0)) & 0xFFFFFF)) ++i;
		if (what == SNAP_TAKE && i < GBA_W * GBA_H) emu_fb_copy(sec.emu, sec.snapShown), sec.snapHave = true;
		if (what == SNAP_SHOW && !up && sec.snapHave) {
			sec.hooks.presentGba(sec.snapShown);
			sec.mapShownIdx = 0;
		} else if (what == SNAP_TAKE || what == SNAP_DROP) {
			sec.mapShownIdx = -1;
		}
		if (up != (sec.mapShownIdx >= 0) && sec.debug) fprintf(stderr, "frame %llu: the screen kept: %s\n", (unsigned long long) sec.frame, up ? "off, the logo" : "on the second screen");
		return;
	}
	int tol = sn->tol ? sn->tol : 12;
	if (probes_hit(sec.emu, sn->show, tol) >= sn->showMin) {
		sec.snapRevert = 0;
		if (++sec.snapShow >= S_MAX(1, sn->stable)) {
			const uint32_t* px = emu_fb(sec.emu);
			if (sn->hide[0].x1) {
				/* only when the picture changes (the sheets are still) */
				static uint32_t last[GBA_W * GBA_H], clean[GBA_W * GBA_H];
				if (sec.mapShownIdx < 0 || !emu_fb_same(sec.emu, last)) {
					emu_fb_copy(sec.emu, last);
					int n = 0;
					while (n < 4 && sn->hide[n].x1) ++n;
					snapshot_hiding_sprites(sn->hide, n, NULL, 0, clean);
					memcpy(sec.snapShown, clean, sizeof(sec.snapShown));
					sec.hooks.presentGba(clean);
				}
				px = NULL;
			}
			if (px) {
				memcpy(sec.snapShown, px, sizeof(sec.snapShown));
				sec.hooks.presentGba(px);
			}
			if (sec.mapShownIdx < 0 && sec.debug) fprintf(stderr, "frame %llu: screen copied to the second screen\n", (unsigned long long) sec.frame);
			sec.mapShownIdx = 0;
		}
		return;
	}
	sec.snapShow = 0;
	if (sec.mapShownIdx < 0) return;
	bool menu = false;
	for (int k = 0; k < 2; ++k) {
		if (sn->revertMin[k] && probes_hit(sec.emu, sn->revert[k], tol) >= sn->revertMin[k]) menu = true;
	}
	if (!menu) {
		sec.snapRevert = 0;
	} else if (++sec.snapRevert >= S_MAX(1, sn->stable)) {
		sec.mapShownIdx = -1;
		sec.snapRevert = 0;
		if (sec.debug) fprintf(stderr, "frame %llu: back at the menus, logo\n", (unsigned long long) sec.frame);
	}
}

/* The second screen as it is before a game's set-up: no picture, no map,
 * no screen copy, no HUD. (Was at the top of game.c's ss_setup.) */
static void second_reset(void) {
	sec.mapW = GBA_W;
	sec.mapH = GBA_H;
	memset(&sec.mapRes, 0, sizeof(sec.mapRes));
	sec.mapShownIdx = -1;
	sec.stillValid = false;
	sec.mapInactive = false;
	sec.snapProf = NULL;
	hud.hudProf = NULL;
	hud.hudOn = false;
	hud.onWithAt = 0;
}

/* The map's set-up for a game once its capture exists (code: the profile in
 * use; logoOnly: a game that shows only its logo, or a screen copy): which of
 * the game's sprites to hide (its corner mini-map: the full map is always up),
 * switched by hideWhen or not, and the picture's size. (Was inline in game.c's
 * ss_setup.) */
static void second_map_setup(const char* code, bool logoOnly) {
	sec.hideWhenProf = NULL;
	if (sec.mc) {
		fprintf(stderr, "map profile: %s\n", mapcap_title(sec.mc));
		mapcap_size(sec.mc, &sec.mapW, &sec.mapH);
		/* the full map is always up, so hide the game's own corner mini-map */
		const MapProfile* prof = profile_find(code);
		int nRules = 0;
		while (prof && nRules < (int) (sizeof(prof->hideSprites) / sizeof(prof->hideSprites[0])) && prof->hideSprites[nRules].x1) ++nRules;
		/* (with hideWhen: off until the frame loop finds it matching) */
		sec.hideWhenProf = prof && (nRules || prof->hideLayers) && prof->hideWhen[0].addr ? prof : NULL; /* (layers alone: SRTOG2-10) */
		sec.hideWhenN = nRules, sec.hideWhenOn = false;
		if (sec.hideWhenProf && sec.hideWhenProf->hideLayers) emu_layers(sec.emu, 0x1F); /* (hideLayers: on until hideWhen matches) */
		if (sec.hideWhenProf && (sec.hideWhenProf->hideLayers & HIDE_WINDOWS)) emu_windows(sec.emu, true);
		emu_hide_sprites(sec.emu, prof && !sec.hideWhenProf ? prof->hideSprites : NULL, sec.hideWhenProf ? 0 : nRules);
		emu_hide_grouped(sec.emu, prof && prof->hideGrouped);
	} else if (!logoOnly) {
		fprintf(stderr, "no map profile for %s\n", code);
	}
}

/* The second screen's set-up for a game, from nothing (code: the profile in
 * use: the game's, or for a compilation the game running in it, sec.subCode):
 * the capture, the HUD split, the fights' picture, a logo-only game's screen
 * copy, tall view or climb. What a core calls once the game is open and sec.emu,
 * sec.cfg, sec.romPath, sec.hooks and hud.hooks are set; the app calls it from
 * ss_setup beside its own set-up (controls, WarioWare's sensor, Android's
 * pinning). screens: how many there are (the tall view and climbs need two).
 * With the second screen off (cfg->map) only the reset. (Was inline in game.c's
 * ss_setup.) */
static void second_open_profile(const char* rom, const char* code, int screens, bool switching) {
	if (code != sec.subCode) snprintf(sec.subCode, sizeof(sec.subCode), "%.4s", code); /* (the app's callers set it already) */
	trace_open(screens);
	second_reset();
	second_cpu_speed_apply(); /* (whatever the second screen does) */
	sec.logoOnly = false;
	liveOnlyProf = NULL;
	tallProf = NULL;
	hud.combatProf = NULL; /* (not the last game's, for a game started with the live map off) */
	tallOn = false;
	tallLive = false;
	sec.climbProf = NULL;
	sec.climbOn = false;
	climb_close();
	above_close();
	sec.aboveProf = NULL, hud.gameTall = NULL;
	climbMissing = climbBetween = 0, climbBlackTop = false;
	/* (what the game before left: a toggle turn under way or its other view, the logo held by logoIf, a
	 * profile's live view) */
	sec.tgState = TG_IDLE, sec.fadeLevel = 256, sec.tgFrames = 0, sec.fadeUpload = false;
	sec.viewAlt = sec.viewWait = sec.pressCap = false, sec.tgCapWant = 0, sec.pageOffset = 0;
	sec.logoForced = false, sec.logoHolding = 0, sec.logoLongRun = sec.logoLongGap = 0, sec.blackLevel = 0;
	hud_shot_loaded(NULL), shotFailed = false;
	sec.liveOn = false, sec.livePx = NULL, sec.capSubject = false, sec.capRoom = false;
	sec.mapPlace = sec.capPlace = -1, sec.placeAway = 0;
	/* A quick-load can be queued just before the core detects the new subgame. */
	if (!switching || !restorePending || !second_state_matches(restoreBlock, restoreN, sec.subCode)) second_restore_drop();
	if (!sec.cfg->map) return;
	const MapProfile* lp = profile_find(code);
	/* (GB-16) a Game Boy game's profile: the captures on the hidden copy only; one that asks for
	 * anything a Game Boy game can't have gets no second screen at all (the idle one, GB-3) */
	if (lp && emu_is_gb(sec.emu)) {
		const char* no = profile_gb_unsupported(lp);
		if (no) {
			fprintf(stderr, "map profile: %s: %s isn't available for a Game Boy game: no second screen\n", lp->title, no);
			return;
		}
	}
	sec.mc = mapcap_create(rom, code, true);
	memprobe_virtual = lp ? lp->virt : NULL;
	sec.logoOnly = lp && lp->logoOnly;
	sec.snapProf = sec.logoOnly && lp->snap.showMin ? lp : NULL;
	tallProf = sec.logoOnly && lp->tall.on[0].addr && sec.cfg->tallLive ? lp : NULL;
	liveOnlyProf = sec.logoOnly && lp->liveView ? lp : NULL;
#ifdef __3DS__
	/* (never on the 3DS, whatever pinball_live says: up to three copies of
	 * the game a frame are far beyond a New 3DS; PP-9) */
	tallProf = NULL;
#endif
	if (tallProf && screens > 1) twin_open(rom, tallProf);
	else twin_close();
#ifndef __3DS__ /* (another copy of the game, as the tall view's: not on a New 3DS) */
	sec.climbProf = sec.logoOnly && lp->climb.on[0].addr && sec.cfg->tallLive && screens > 1 && climb_open(rom, lp, sec.emu, !getenv("GBADS_CLIMB_INSTEP")) ? lp : NULL;
#endif
	/* (the view and the rows over it: hud.gameTall; with no copy, centred) */
	sec.aboveProf = lp && lp->above.on[0].addr && screens > 1 ? lp : NULL, hud.gameTall = NULL;
	if (sec.aboveProf && sec.cfg->tallLive) above_open(rom, lp, sec.emu); /* (pinball_live = 0: no copies) */
	if (screens > 1) profile_game_patch(sec.emu);
	/* (GB-18) a Game Boy game's other screen from a copy */
	gbTwinProf = NULL;
	if (sec.logoOnly && lp->gbTwin.on[0].addr && sec.cfg->tallLive && screens > 1 && emu_is_gb(sec.emu)) {
		/* (the border is around the game's picture alone: the two screens' would be different sizes) */
		if (emu_gb_border(sec.emu)) fprintf(stderr, "gb twin: off with the Super Game Boy border (GB-18)\n");
		else if (gbtwin_open(rom, lp, sec.emu)) gbTwinProf = lp;
	}
	sec.overOn = false;
	hud_setup(lp, screens); /* (hud.c) */
	sec.snapShow = sec.snapRevert = 0;
	sec.snapHave = sec.snapTaking = false;
	if (sec.snapProf && lp->snap.step) lp->snap.step(NULL, false);
	if (sec.mc) mapcap_set_still(sec.mc, !map_anim());
	if (sec.logoOnly) fprintf(stderr, "logo only: %s\n", lp->title);
	second_map_setup(code, sec.logoOnly);
}

/* The game's CPU at the speed its profile asks for (cpuSpeed) while the cpu_boost setting is on,
 * else a GBA's own (GTA-8). At the game's start and when the setting changes. */
void second_cpu_speed_apply(void) {
	const MapProfile* sp = profile_find(sec.subCode);
	emu_set_cpu_speed(sec.emu, sp && sec.cfg->cpuBoost ? sp->cpuSpeed : 0);
}

void second_open(const char* rom, const char* code, int screens) {
	second_open_profile(rom, code, screens, false);
}

void second_switch(const char* rom, const char* code, int screens) {
	second_drop();
	second_open_profile(rom, code, screens, true);
}

/* Nothing but the game's logo can ever be on its second screen (code: the
 * profile in use): no map capture (no profile, or a logo-only one), no screen
 * copy, HUD split, tall view, climb or WarioWare dial, or the second screen
 * switched off. From the profile alone, before second_open, so the app can cut
 * the display for it first (HW-14: a small display gives such a game all of it). */
bool second_logo_only_game(const char* code) {
	if (!sec.cfg->map) return true;
	const MapProfile* lp = profile_find(code);
	if (!lp) return true;
	if (!lp->logoOnly) return false;
	bool live = (lp->tall.on[0].addr || lp->climb.on[0].addr || lp->gbTwin.on[0].addr) && sec.cfg->tallLive;
	return !live && !lp->snap.showMin && !lp->hud.on[0].addr && !lp->gyroDial;
}

/* the capture's pictures freed (second_drop, second_close) */
static void map_frames_free(void) {
	for (int i = 0; i < MAP_MAX_FRAMES; ++i) {
		free(sec.mapRes.frames[i]);
		sec.mapRes.frames[i] = NULL;
	}
}

/* One frame of the game (keys: the GBA's, plus the app's bits above them,
 * which only the copies read), with the Pinball copies (twins.c) and the climb
 * copy (climb.c) run around it: what a core calls instead of emu_frame. (Was
 * in game.c's run_frame, with the app's own parts before it: swallowed keys,
 * the SNES layout's camera pan, WarioWare's dial, the bug log.) */
void second_run_frame(uint32_t keys) {
	trace("run %x", (unsigned) keys);
	bool live = twins_before(keys);
	twins_second_start(keys);
	if (sec.climbProf) climb_begin(sec.emu, keys, sec.climbOn);
	if (sec.aboveProf) above_begin(sec.emu, keys);
	if (gbTwinProf) gbtwin_begin(sec.emu, keys);
	emu_frame(sec.emu, keys & 0x3FF);
	if (sec.climbProf) climb_end(sec.emu);
	if (sec.aboveProf) above_end(sec.emu);
	twins_after(live);
	++hud.hudAge;
}

/* MapProfile.whiteIf */
static struct {
	int level; /* 0 to 255 */
	int back;  /* frames left of the way back; 0: not on it */
	int waited;
	bool up;   /* going up, or white */
} wipeWhite;
static void fade_reset(void);
static bool jumped; /* second_jump with neither a state loaded nor a restart after it yet: a rewind step */

/* the game jumped (a state loaded, a rewind, a restart): what the Pinball
 * copies and the climb copy kept is another moment's. (Was in game.c's
 * bug_reset.) */
void second_jump(void) {
	trace("jump");
	twinSeq += 2;
	twins_jump();
	climb_reset();
	above_reset();
	gbtwin_reset();
	sec.logoLongRun = sec.logoLongGap = 0;
	jumped = true;
}

/* A state was loaded into the game (after second_jump): its second-screen
 * block (block, n bytes, malloc'd, taken over; NULL: none) is put back by the
 * next second_frame_start, and the HUD's pictures from before are dropped.
 * (Was in game.c's state_load and screen_restore_apply.) */
static void second_restore_drop(void) {
	free(restoreBlock);
	restoreBlock = NULL, restoreN = 0, restorePending = false;
}
void second_state_loaded(uint8_t* block, size_t n) {
	trace_loaded(block, n);
	jumped = false;
	fade_reset();
	free(restoreBlock);
	restoreBlock = block, restoreN = n;
	restorePending = true;
	/* HUD pieces from another moment: taken again from the loaded game */
	for (int m = 0; m < 4; ++m) hud.pieces[m].stale = true, hud.pieces[m].still = 0;
	hud.mirrorHave = false; /* (hud.mirror: the picture from before is another moment's) */
	hud.hudOffLatch = false; /* (hud.offAfter: found again from the loaded game) */
	hud.onWithAt = 0; /* (hud.onWith: a sprite seen before the load doesn't hold the HUD on after it) */
	hud_state_loaded();
	profile_state_loaded();
	if (hud.hudProf && hud.hudProf->hud.place) hud.hudProf->hud.place(sec.emu, sec.romPath, false); /* (hud.place: worked out again from the loaded game) */
}

/* At the start of a frame, before the game's (and outside second_run_frame,
 * which the app may run on another thread): a loaded state's block put back. */
void second_frame_start(void) {
	trace("frame_start");
	if (!restorePending) return;
	restorePending = false;
	second_state_load(restoreBlock, restoreN);
}

/* What the second screen shows now (the app draws it; a core puts it in its
 * frame): SHOWN_OFF none (no capture and not a logo-only game, or the second
 * screen switched off: the game alone, or the other screen black); else the
 * first that holds of SHOWN_COMBAT (the fights' picture, sec.mapW x mapH, from
 * presentCombat; only where the app has a place for it: hasCombat), SHOWN_HUD
 * (HUD_CW x HUD_CH, from presentHud), SHOWN_MAP (from present, sec.mapW x
 * mapH, or presentGba, GBA_W x GBA_H: the tall and climb views) and
 * SHOWN_LOGO (the idle logo, second_idle_picture, or none). *dim: the map
 * dimmed over whatever shows (the map button did nothing: sec.mapInactive).
 * WarioWare's dial and wheel come before all of these (the app's). (Was
 * inline in game.c's draw_game.) */
int second_shown(bool* dim) {
	*dim = !hud.hudShown && sec.mapShownIdx >= 0 && sec.mapInactive && !sec.logoForced;
	if (!((sec.mc || sec.logoOnly) && sec.cfg->map)) return SHOWN_OFF;
	if (hud_shot_up()) return SHOWN_HUD; /* (blackShot's picture goes up as the HUD's does) */
	/* (and with hud.logoUnder, on the map before there's a map picture) */
	bool logoBack = hud.combatProf && hud.combatProf->hud.logoUnder && sec.mapShownIdx < 0 && (hud.combatInGame || hud.combatProf->hud.logoAlways);
	if (hud.overAlone && sec.mapShownIdx >= 0) logoBack = false; /* (the phase banner, on the other armies' turn too) */
	if (((hud.combatOn && !(hud.overAlone && sec.mapShownIdx >= 0)) || logoBack) && hud.hooks.hasCombat && hud.hooks.hasCombat()) return SHOWN_COMBAT;
	if ((hud.hudShown || hud.kbgT > 0) && !sec.logoForced) return SHOWN_HUD; /* (hud.bgLive: its fade out too) */
	/* (hud.mapWithHud: the map only under the HUD, the logo without it) */
	if (sec.mapShownIdx >= 0 && !sec.logoForced && !(hud.hudProf && hud.hudProf->hud.mapWithHud)) return SHOWN_MAP;
	return SHOWN_LOGO;
}

/* The game was restarted (after second_jump): the logo until the next map.
 * (Was in game.c's restart_game.) */
void second_restarted(void) {
	trace("restarted"); /* (the host reset the game, emu_reset: a replay resets it here) */
	jumped = false;
	fade_reset();
	whole.boot = WHOLE_BOOT;
	sec.mapShownIdx = -1; /* back to the logo until the next map */
	loadStale = false;
	tall_reset(hud.hudPx);
}

/* The logo changed (it finished extracting, or the player's own or a scraped
 * one was switched: GEN-11): every picture it's in is made again, the HUD's,
 * the card's, the fights' and the map's logo behind. (Was in game.c's
 * logo_refresh, after the app's own logo textures.) */
void second_logo_changed(void) {
	trace("logo_changed");
	++sec.logoGen;
	hud.hudLogoBelowDone = hud.hudLogoDone = hud.kbgLogoDone = false; /* the HUD's pictures with it */
	hud.cardLogoMade = false;
	hud_logo_pictures();
	if (hud.combatMade) {
		/* and the fight picture (and the map picture's logo behind) */
		make_combat_canvas();
		sec.overDirty = true;
		if (sec.mapShownIdx >= 0) upload_map_frame(sec.mapShownIdx);
	}
}

/* The game's second screen taken down before second_open sets it up for
 * another game (a compilation: the game running in it changed, game.c's
 * ss_switch): the old game's HUD split and hidden sprites off, its capture and
 * pictures gone. */
void second_drop(void) {
	trace("drop");
	if (hud.hudOn) emu_hud_split(sec.emu, false, 0, NULL, 0, hud.hudPx); /* (the old game's HUD split off) */
	emu_hide_sprites(sec.emu, NULL, 0);
	sec.hideWhenProf = NULL;
	profile_live_stop();
	mapcap_destroy(sec.mc);
	sec.mc = NULL;
	profile_live_end();
	map_frames_free();
}

/* The game's second screen taken down as the game ends: its capture, the
 * Pinball copies, the climb copy and the profiles' own workers (their own
 * cores and threads), the pictures and the still, and any loaded block
 * still kept for the next frame. Call it before the game's
 * emulator is closed: the copies are taken from it. (Was inline in game.c's
 * end of a game.) */
void second_close(void) {
	trace("close");
	profile_live_stop();
	mapcap_destroy(sec.mc);
	sec.mc = NULL;
	profile_live_end();
	twin_close();
	climb_close();
	above_close();
	sec.aboveProf = NULL, hud.gameTall = NULL;
	gbtwin_close();
	gbTwinProf = NULL;
	map_frames_free();
	free(sec.stillPx);
	sec.stillPx = NULL;
	sec.stillValid = false;
	profiles_shutdown();
	second_restore_drop();
	loadStale = false;
	free(fadeBuf);
	fadeBuf = NULL, fadeN = 0;
	free(wholeBuf);
	wholeBuf = NULL, wholeN = 0;
	free(snapState);
	snapState = NULL, snapStateN = 0;
	hud_close();
	trace_free_pictures();
}

/* The game's logo at its own size (GEN-1) onto a cw x ch canvas: k canvas
 * pixels to a logo pixel (one GBA pixel each for an extracted logo),
 * centred, blended over what's there at `alpha` (255: opaque; the logo
 * alone, with nothing live to show, at half: LOGO_IDLE); with `top` (a HUD
 * above it), centred in the rows below that. A user's own logo too big
 * for that is shrunk to fit. False if there's no logo. (Was game.c's; the
 * picture comes from the app: sec.hooks.logoLoad.) */
bool logo_draw(uint32_t* px, int cw, int ch, int k, int top, int alpha) {
	return logo_draw_scaled(px, cw, ch, k, top, alpha, 1, 1);
}

/* px (w x h, pitch bytes a row) as an ow x oh picture into out, each pixel the
 * average of the area it covers (partial source pixels by their share,
 * weighted by alpha so the edges don't darken) */
static void area_scaled(const uint8_t* px, int w, int h, int pitch, uint8_t* out, int ow, int oh) {
	for (int y = 0; y < oh; ++y) {
		int64_t ya = (int64_t) y * h, yb = ya + h;
		uint8_t* o = out + (size_t) y * ow * 4;
		for (int x = 0; x < ow; ++x) {
			int64_t xa = (int64_t) x * w, xb = xa + w;
			int64_t r = 0, g = 0, b = 0, a = 0;
			for (int sy = (int) (ya / oh); sy < h && (int64_t) sy * oh < yb; ++sy) {
				int64_t wy = S_MIN(yb, (int64_t) (sy + 1) * oh) - S_MAX(ya, (int64_t) sy * oh);
				const uint8_t* p = px + (size_t) sy * pitch;
				for (int sx = (int) (xa / ow); sx < w && (int64_t) sx * ow < xb; ++sx) {
					int64_t wt = wy * (S_MIN(xb, (int64_t) (sx + 1) * ow) - S_MAX(xa, (int64_t) sx * ow)) * p[sx * 4 + 3];
					r += wt * p[sx * 4], g += wt * p[sx * 4 + 1], b += wt * p[sx * 4 + 2], a += wt;
				}
			}
			uint8_t* q = o + x * 4;
			q[0] = a ? (uint8_t) ((r + a / 2) / a) : 0, q[1] = a ? (uint8_t) ((g + a / 2) / a) : 0, q[2] = a ? (uint8_t) ((b + a / 2) / a) : 0;
			int64_t area = (int64_t) w * h;
			q[3] = (uint8_t) ((a + area / 2) / area);
		}
	}
}

/* logo_draw at num/den of the logo's size (hud.logoScale), area-averaged so
 * no line comes out wider than its neighbours */
bool logo_draw_scaled(uint32_t* px, int cw, int ch, int k, int top, int alpha, int num, int den) {
	int sub = 1;
	LogoPic lg;
	if (!sec.hooks.logoLoad(&lg, &sub)) return false;
	int room = ch - top;
	if (room <= 0) {
		/* (no room below a HUD that fills the screen: Mega Man Battle
		 * Network's custom screen, hud.rows GBA_H) */
		sec.hooks.logoFree(&lg);
		return false;
	}
	/* what's drawn: the logo as loaded, or averaged down to the canvas */
	const uint8_t* lpx = lg.px;
	int lw = lg.w, lh = lg.h, lpitch = lg.pitch;
	uint8_t* sm = NULL;
	int w = S_MAX(1, lw * k / sub), h = S_MAX(1, lh * k / sub);
	if (num != den) {
		w = S_MAX(1, lw * k * num / (sub * den)), h = S_MAX(1, lh * k * num / (sub * den));
		sm = malloc((size_t) w * h * 4);
		if (sm) area_scaled(lpx, lw, lh, lpitch, sm, w, h), lpx = sm, lw = w, lh = h, lpitch = w * 4;
	} else if (sub > k) {
		/* a scraped logo at full resolution, onto a canvas with fewer
		 * pixels per GBA pixel: averaged down to them (GEN-11) */
		sm = malloc((size_t) w * h * 4);
		if (sm) rgba_resample(lpx, lw, lh, lpitch, sm, w, h, w * 4), lpx = sm, lw = w, lh = h, lpitch = w * 4;
	}
	if (w > cw || h > room) {
		float sc = S_MIN((float) cw / lw, (float) room / lh);
		w = S_MAX(1, (int) (lw * sc)), h = S_MAX(1, (int) (lh * sc));
	}
	/* centred on the canvas, or with a HUD above it in the room below */
	int x0 = (cw - w) / 2, y0 = top ? top + (room - h) / 2 : (ch - h) / 2;
	/* (each column's source worked out once (a division a pixel was most of the 11 ms of a 372x142 logo on the 3DS),
	 * and a wholly opaque pixel stored as the blend comes to, not worked out) */
	int* col = malloc(sizeof(int) * (size_t) w);
	for (int x = 0; col && x < w; ++x) col[x] = x * lw / w;
	for (int y = 0; y < h; ++y) {
		const uint8_t* row = lpx + (size_t) (y * lh / h) * lpitch;
		for (int x = 0; x < w; ++x) {
			const uint8_t* p = row + (size_t) (col ? col[x] : x * lw / w) * 4; /* RGBA32: bytes R, G, B, A */
			int a = p[3] * alpha / 255;
			if (!a) continue;
			uint32_t* o = &px[(y0 + y) * cw + x0 + x];
			if (a == 255) {
				*o = 0xFF000000 | p[0] | (uint32_t) p[1] << 8 | (uint32_t) p[2] << 16;
				continue;
			}
			uint32_t out = 0xFF000000;
			for (int c = 0; c < 3; ++c) {
				int bg = (*o >> (c * 8)) & 0xFF;
				out |= (uint32_t) (bg + (p[c] - bg) * a / 255) << (c * 8); /* ABGR8888 */
			}
			*o = out;
		}
	}
	free(col);
	free(sm);
	sec.hooks.logoFree(&lg);
	return true;
}

/* the game's screen is darker than `max` (of 255) on average: a fade, or black while a room loads */
static bool screen_under(const uint32_t* fb, int max) {
	long sum = 0, n = 0;
	for (int y = 0; y < GBA_H; y += 4)
		for (int x = 0; x < GBA_W; x += 4, ++n) {
			uint32_t v = fb[y * GBA_W + x];
			sum += ((v >> 16) & 0xFF) + ((v >> 8) & 0xFF) + (v & 0xFF);
		}
	return sum < (long) max * 3 * n;
}

/* profile.climb: the game's picture on the bottom screen and the level above
 * it on the top one, from the copy (climb.c; DKKS-3). Called after each frame
 * by second_step; the picture goes up through sec.hooks.presentGba. */
static void update_climb(void) {
	bool on = memprobes_match(sec.climbProf->climb.on, 3, sec.emu);
	if (on != sec.climbOn) {
		sec.climbOn = on;
		climb_reset();
		climbMissing = climbBetween = 0;
		if (sec.debug) fprintf(stderr, "frame %llu: level %s\n", (unsigned long long) sec.frame, on ? "up" : "gone");
	}
	const uint32_t* top = on ? climb_picture() : NULL;
	if (top) {
		memcpy(tallTop, top, sizeof(tallTop));
		climbMissing = climbBetween = 0;
		climbBlackTop = false;
	} else if (on && (++climbMissing <= 4 || (climbMissing <= 90 && (screen_under(emu_fb(sec.emu), 100) || climb_waiting())))) {
		/* (a level starting or a state loaded: the copy has none for a frame or two, longer while the camera
		 * settles in a room's fade-in; black meanwhile, the view kept) */
		if (!tallLive || climbBlackTop) memset(tallTop, 0, sizeof(tallTop));
	} else if (!on && tallLive && ++climbBetween <= 120 && screen_under(emu_fb(sec.emu), 6)) {
		/* (the game is black between two rooms: the view stays, not the layout flipping to the logo and back) */
		memset(tallTop, 0, sizeof(tallTop));
		climbBlackTop = true;
	} else {
		if (tallLive) sec.mapShownIdx = -1;
		tallLive = false;
		climbBlackTop = false;
		return;
	}
	emu_fb_copy(sec.emu, tallBot);
	uint32_t* second = sec.cfg->swap ? tallTop : tallBot;
	sec.hooks.presentGba(second);
	if (!tallLive) fprintf(stderr, "frame %llu: level over both screens\n", (unsigned long long) sec.frame);
	tallLive = true;
	sec.mapShownIdx = 0;
}

/* gbTwin.live: both screens' pictures from gbtwin_live, while `on` matches; while the game stands still between them
 * (gbTwin.hold), the last ones */
static void update_gblive(bool on) {
	bool hold = on && gbTwinProf->gbTwin.hold && gbTwinProf->gbTwin.hold(sec.emu);
	bool gameTop = memprobes_match(gbTwinProf->gbTwin.gameTop, 2, sec.emu);
	if (!on || hold) gbtwin_reset(); /* (the copy taken again after) */
	if (hold && tallLive) {
		sec.hooks.presentGba(sec.cfg->swap ? tallTop : tallBot);
		return;
	}
	if (!on || hold || !gbtwin_live(sec.emu, gameTop, tallTop, tallBot)) {
		if (tallLive) {
			sec.mapShownIdx = -1;
			fprintf(stderr, "frame %llu: one screen again\n", (unsigned long long) sec.frame);
		}
		tallLive = false;
		return;
	}
	sec.hooks.presentGba(sec.cfg->swap ? tallTop : tallBot);
	if (!tallLive) fprintf(stderr, "frame %llu: the other screen from the copy (game on the %s)\n", (unsigned long long) sec.frame, gameTop ? "top" : "bottom");
	tallLive = true;
	sec.mapShownIdx = 0;
}

/* profile.gbTwin (GB-18): while `on` matches, the game's picture and the copy's (the other screen) over
 * both screens, the game's on top while gameTop matches; the copy's picture comes from the frame the
 * game has just run. Called after each frame by second_step, as update_climb. */
static void update_gbtwin(void) {
	bool on = memprobes_match(gbTwinProf->gbTwin.on, 3, sec.emu);
	const uint32_t* other = NULL;
	if (gbTwinProf->gbTwin.live) {
		update_gblive(on);
		return;
	}
	if (on && gbtwin_step(sec.emu)) other = gbtwin_picture();
	if (!on) gbtwin_reset();
	if (!other) {
		if (tallLive) {
			sec.mapShownIdx = -1;
			fprintf(stderr, "frame %llu: one screen again\n", (unsigned long long) sec.frame);
		}
		tallLive = false;
		return;
	}
	bool gameTop = gbTwinProf->gbTwin.gameTop[0].addr && memprobes_match(gbTwinProf->gbTwin.gameTop, 2, sec.emu);
	static int gameTopWas = -1;
	if (!tallLive) gameTopWas = -1;
	if (tallLive && gameTop != gameTopWas) fprintf(stderr, "frame %llu: the game on the %s screen\n", (unsigned long long) sec.frame, gameTop ? "top" : "bottom");
	gameTopWas = gameTop;
	if (gameTop) emu_fb_copy(sec.emu, tallTop), memcpy(tallBot, other, sizeof(tallBot));
	else memcpy(tallTop, other, sizeof(tallTop)), emu_fb_copy(sec.emu, tallBot);
	uint32_t* second = sec.cfg->swap ? tallTop : tallBot;
	sec.hooks.presentGba(second);
	if (!tallLive) fprintf(stderr, "frame %llu: the other screen from the copy (game on the %s)\n", (unsigned long long) sec.frame, gameTop ? "top" : "bottom");
	tallLive = true;
	sec.mapShownIdx = 0;
}

/* (GT Advance 3 and V-Rally 3 are black for 2 1/2 seconds as a race loads: the logo came back for the last of it) */
#define FADE_BLACK_MAX 240
/* GEN-30: the game screen fading to black, and what shows after. Told by its colours: the whole palette getting darker,
 * by itself or by BLDCNT, frame after frame, from a picture that had stood a while (so not an explosion's flash dying
 * away). The second screen follows from half way down, so a game that only darkens its picture behind a menu doesn't
 * reach it; then it's black as long as the game screen is, 4 seconds at most, and comes back in 16 frames as the game
 * screen does (what that will be when it's all there can't be told while it fades in) */
static struct {
	int phase; /* 0: lit, 1: getting darker, 2: black, 3: coming back */
	long ref, last; /* how bright the palette was before; and last frame */
	int steady; /* frames it has stood */
	int run, stood; /* steps down, and frames since the last one */
	int black; /* frames in phase 2 */
	int hold; /* second_fade_dark's */
	int stripes; /* second_stripes */
	bool map; /* a map comes up in the HUD's place as it lights up again, so it fades in too */
	bool gameBlack; /* MapProfile.cutBlack: the game screen was black last frame */
	int waited; /* hud.comeUp.wait: frames the game screen has been lit while this one waits for the HUD */
	int frozen; /* gameFade as the HUD's split went off, its picture held from then */
} fade;

/* hud.fadeBanks: how lit the place is, by its own palettes against what they were before */
static struct {
	int phase; /* 0: lit, 1: getting darker, 2: black, 3: coming back */
	long ref, last;
	int steady;
	bool gone; /* black, and the HUD hasn't been drawn since */
} place;

/* hud.fadeWhite: how white the game screen is, by its registers or its palette */
#define WHITE_FULL (16 * 31)
static struct {
	int amount; /* 0 to WHITE_FULL */
	int low, stood; /* the palette's darkest channel last frame, and how long it has been that */
	/* hud.fadeWhiteHud: it has been all white. The game left it for black at once (dark), or is fading back from it; frames
	 * since then (black by WHITE_OUT), and since the next place's picture was up (all there by WHITE_UP) */
	bool gone, card, dark;
	int since, up;
} white;
#define WHITE_UP 16
#define WHITE_OUT 8

static void fade_reset(void) {
	memset(&white, 0, sizeof(white));
	memset(&fade, 0, sizeof(fade));
	memset(&place, 0, sizeof(place));
	memset(&whole, 0, sizeof(whole));
	fade.last = -1, fade.frozen = 256, fade.steady = 12;
	sec.gameFade = sec.gameLit = 256;
	memset(&wipeWhite, 0, sizeof(wipeWhite));
}

void second_fade_dark(int hold) {
	fade.phase = 2, fade.black = 0, fade.hold = hold;
	fade.map = true;
	sec.gameFade = 0;
}

void second_fade_hud_gone(void) {
	if (fade.frozen <= 64 && fade.phase != 1 && !sec.logoForced) second_fade_dark(0); /* (logoForced: the logo's up already) */
}
bool second_fade_hud_black(void) {
	return fade.frozen <= 64 && !hud.hudOn && fade.phase != 2;
}

/* how bright the game's colours are, all of them */
static long fade_light(void) {
	long n = 0;
	for (int i = 0; i < 512; ++i) {
		const uint16_t c = emu_read16(sec.emu, 0x05000000 + (uint32_t) i * 2);
		n += (c & 31) + ((c >> 5) & 31) + ((c >> 10) & 31);
	}
	/* (BLDCNT darkening every layer that's on) */
	const uint16_t disp = emu_read16(sec.emu, 0x04000000), bld = emu_read16(sec.emu, 0x04000050);
	const unsigned on = (disp >> 8) & 0x1F;
	if (((bld >> 6) & 3) == 3 && !(on & ~bld)) n = n * (16 - S_MIN(emu_read16(sec.emu, 0x04000054) & 31, 16)) / 16;
	return n;
}

bool second_game_black(void) {
	for (int i = 0; i < GBA_W * GBA_H; i += 7) {
		if (emu_pixel_n(sec.emu, i) & 0xF0F0F0) return false;
	}
	return true;
}

/* it has something bright on it: not the first steps of a fade in */
static bool second_game_bright(void) {
	for (int i = 0; i < GBA_W * GBA_H; i += 7) {
		if (emu_pixel_n(sec.emu, i) & 0x808080) return true;
	}
	return false;
}

static bool second_game_white(void) {
	for (int i = 0; i < GBA_W * GBA_H; i += 7) {
		if ((emu_pixel_n(sec.emu, i) & 0xF0F0F0) != 0xF0F0F0) return false;
	}
	return true;
}

static void place_step(int banks) {
	long now = 0;
	for (int i = 1; i < banks * 16; ++i) {
		const uint16_t c = emu_read16(sec.emu, 0x05000000 + (uint32_t) i * 2);
		now += (c & 31) + ((c >> 5) & 31) + ((c >> 10) & 31);
	}
	place.steady = now == place.last ? place.steady + 1 : 0;
	if (place.phase == 0 && place.ref && now < place.last) place.phase = 1;
	if (now == 0 && (place.phase == 1 || place.phase == 3)) {
		place.phase = 2, place.gone = true;
		hud_place_gone();
		if (sec.debug) fprintf(stderr, "frame %llu: the place faded to black\n", (unsigned long long) sec.frame);
	} else if (now > 0 && place.phase == 2) {
		place.phase = 3;
	} else if (now > 0 && place.steady >= 12) {
		place.phase = 0, place.ref = now;
	}
	if (place.phase == 1 && now >= place.ref) place.phase = 0;
	if (place.phase == 3 && hud.composed) place.gone = false;
	place.last = now;
}
bool second_place_rising(void) { return place.phase == 3; }

#define PALETTE_LEFT 48
/* the darkest channel of the game's whole palette, 0 to 31: over 0 only while all of it is being raised to white, as a
 * scene's own colours always have a channel with nothing in it. `but`: this many of its 512 colours may be darker, left as
 * they are by the fade (Dragon Ball: Advanced Adventure's leaves up to 29; a scene of its own has 149 or more with nothing) */
static int palette_low(int but) {
	int n[32] = { 0 }, low = 0;
	for (uint32_t i = 0; i < 512; ++i) {
		const uint16_t c = emu_read16(sec.emu, 0x05000000 + i * 2);
		const int least = S_MIN(c & 31, S_MIN(c >> 5 & 31, c >> 10 & 31));
		if (!least && n[0] == but) return 0;
		++n[least];
	}
	for (int seen = n[0]; low < 31 && seen <= but; seen += n[low]) ++low;
	return low;
}

/* and the brightest: under 31 only while all of it is dark, as a scene's own colours have white or nearly (`but` as above) */
static int palette_high(int but) {
	int n[32] = { 0 }, high = 31;
	for (uint32_t i = 0; i < 512; ++i) {
		const uint16_t c = emu_read16(sec.emu, 0x05000000 + i * 2);
		const int most = S_MAX(c & 31, S_MAX(c >> 5 & 31, c >> 10 & 31));
		if (most == 31 && n[31] == but) return 31;
		++n[most];
	}
	for (int seen = n[31]; high && seen <= but; seen += n[high]) --high;
	return high;
}

/* hud.fadeWhole: a fade the game makes with its whole palette, 0 to WHOLE_FULL of white (> 0) or black (< 0). To white: from
 * nothing up step by step (all at once is a flash), or down from a white screen; from black: up after a black screen */
static int whole_palette(void) {
	const int low = palette_low(PALETTE_LEFT), high = palette_high(PALETTE_LEFT), lowWas = whole.low, full = whole.amount == WHOLE_FULL;
	whole.stood = low == whole.low && high == whole.high ? whole.stood + 1 : 0;
	whole.low = low, whole.high = high;
	if (!whole.byPal) {
		if (low && ((!lowWas && low <= 12) || (full && whole.white))) whole.byPal = 1;
		else if (high < 28 && full && !whole.white) whole.byPal = -1;
	}
	if (whole.byPal > 0 && (!low || (low < 31 && whole.stood > 12))) whole.byPal = 0;
	if (whole.byPal < 0 && (high >= 28 || (high && whole.stood > 12))) whole.byPal = 0;
	return whole.byPal > 0 ? (low * WHOLE_FULL + 15) / 31 : whole.byPal < 0 ? -((31 - high) * WHOLE_FULL / 31) : 0;
}

/* hud.fadeFrame: a fade read from the game screen, 0 to WHOLE_FULL of white (> 0) or black (< 0): its brightest channel
 * coming down from full by a few steps at a time (to black), or its darkest up from none (to white); back as they return.
 * frameFade.dir: 0 none, -1 black, 1 white */
static struct {
	int dir, high, low, stood;
} frameFade;
static int whole_frame(void) {
	int high = 0, low = 255;
	for (int i = 0; i < GBA_W * GBA_H; i += EMU_DARK_STEP) {
		const uint32_t c = emu_pixel_n(sec.emu, i);
		const int r = c & 0xFF, g = c >> 8 & 0xFF, b = c >> 16 & 0xFF, hi = S_MAX(r, S_MAX(g, b)), lo = S_MIN(r, S_MIN(g, b));
		if (hi > high) high = hi;
		if (lo < low) low = lo;
	}
	const int highWas = frameFade.high, lowWas = frameFade.low;
	frameFade.stood = high == highWas && low == lowWas ? frameFade.stood + 1 : 0;
	frameFade.high = high, frameFade.low = low;
	if (!frameFade.dir) {
		/* (a step of at most 40 of 255 from full: a fade, not a cut to a darker scene) */
		if (highWas >= 247 && high < highWas && highWas - high <= 40 && low == 0) frameFade.dir = -1;
		else if (lowWas <= 8 && low > lowWas && low - lowWas <= 40 && high >= 247) frameFade.dir = 1;
	}
	/* (over: all the way back, or standing part way for a while: a scene that is that dark) */
	if (frameFade.dir < 0 && (high >= 247 || (high && frameFade.stood > 12))) frameFade.dir = 0;
	if (frameFade.dir > 0 && (low <= 8 || (low < 255 && frameFade.stood > 12))) frameFade.dir = 0;
	return frameFade.dir < 0 ? -((255 - high) * WHOLE_FULL / 255) : frameFade.dir > 0 ? low * WHOLE_FULL / 255 : 0;
}

/* hud.fadeWhole: how far the game's fade is this frame */
static void whole_step(void) {
	const uint16_t disp = emu_read16(sec.emu, 0x04000000), bld = emu_read16(sec.emu, 0x04000050);
	const unsigned on = (disp >> 8) & 0x1F;
	const int mode = (bld >> 6) & 3, was = whole.amount;
	const bool wasWhite = whole.white;
	const bool own = hud.hudProf && hud.hudProf->hud.fadeRead;
	int pal = own ? hud.hudProf->hud.fadeRead(sec.emu) * WHOLE_FULL / 256 : whole_palette();
	if (!pal && !own && hud.hudProf && hud.hudProf->hud.fadeFrame) pal = whole_frame();
	const bool part = hud.hudProf && hud.hudProf->hud.fadeNot.addr && memprobes_match(&hud.hudProf->hud.fadeNot, 1, sec.emu);
	if (!part && on && mode >= 2 && !(on & ~bld)) {
		whole.amount = S_MIN(emu_read16(sec.emu, 0x04000054) & 31, WHOLE_FULL);
		whole.white = mode == 2;
		/* (up from black before there's anything on the game screen, or with it gone again on the way: black for as long as it is) */
		if (!whole.white && was && !wasWhite && whole.amount < was && whole.held < FADE_BLACK_MAX && second_game_black()) {
			whole.amount = WHOLE_FULL, ++whole.held;
		} else {
			whole.held = 0;
		}
		if (whole.white && pal > whole.amount) whole.amount = pal;
		/* (a fade cut short of its end by its colours going out: GAME OVER's) */
		if (!whole.white && was && whole.amount >= was && second_game_black()) whole.amount = WHOLE_FULL;
	} else if (whole.amount && whole.held < FADE_BLACK_MAX && (second_game_black() || second_game_white())) {
		/* (one scene put away and the next not there yet, the registers cleared for a few frames, or a fade cut short of
		 * its end, GAME OVER's: as the game screen is) */
		++whole.held;
		whole.amount = WHOLE_FULL, whole.white = !second_game_black();
	} else {
		whole.amount = pal < 0 ? -pal : pal, whole.white = pal > 0;
		if (!whole.amount) whole.held = 0;
		/* (just started, black before its first picture fades in) */
		if (!whole.amount && whole.boot && second_game_black()) whole.amount = WHOLE_FULL, whole.white = false;
	}
	if (whole.boot) --whole.boot;
	if (whole.amount != was || (was && whole.white != wasWhite)) sec.overDirty = true;
}

static void white_step(const MemProbe* when) {
	const int low = palette_low(0), was = white.low;
	white.low = low, white.stood = low == was ? white.stood + 1 : 0;
	/* (hud.fadeWhiteHud: one under way to its end, though the place is another by then) */
	if (!(white.amount && hud.hudProf->hud.fadeWhiteHud) && !memprobes_match(when, 2, sec.emu)) {
		white.amount = 0;
		return;
	}
	const uint16_t disp = emu_read16(sec.emu, 0x04000000), bld = emu_read16(sec.emu, 0x04000050);
	const unsigned on = ((disp >> 8) & 0x1F) | 0x20; /* (the backdrop too: all there is while the layers are off between scenes) */
	const int bldy = ((bld >> 6) & 3) == 2 && !(on & ~bld) ? S_MIN(emu_read16(sec.emu, 0x04000054) & 31, 16) : 0;
	/* (the palette: from nothing up, or down from white; one that stands part way isn't a fade) */
	const bool raised = low == 31 || (low && (!was || white.amount) && white.stood <= 12);
	white.amount = S_MAX(bldy * 31, raised ? low * 16 : 0);
	/* (at once: every layer off, on white) */
	if (hud.hudProf->hud.fadeWhiteHud && !(disp & 0x1F80) && (emu_read16(sec.emu, 0x05000000) & 0x7FFF) == 0x7FFF) white.amount = WHITE_FULL;
}

/* hud.fadeWhiteHud: white (then black, if the game goes there), till there's a picture of the next place: its title card, at
 * once, or its backdrop under the HUD, faded in */
static void white_hud_step(void) {
	const bool card = hud.cardTaken && !white.card;
	white.card = hud.cardTaken;
	if (white.amount >= WHITE_FULL) {
		if (!white.gone) hud_place_gone(); /* (never the last place's again: its own taken anew) */
		white.gone = true, white.dark = false, white.since = white.up = 0;
	} else if (white.gone) {
		if (!white.since++) white.dark = !white.amount;
		if (white.up || hud_still_settled() || white.since > 600) ++white.up;
		if (card || white.up >= WHITE_UP) white.gone = false, white.amount = 0;
	}
}

static void second_fade_step(void) {
	if (emu_is_gb(sec.emu)) return;
	const typeof(hud.hudProf->hud)* fh = hud.hudProf ? &hud.hudProf->hud : NULL;
	if (fh && fh->fadeWhole) {
		whole_step();
		return;
	}
	if (fh && fh->fadeWhite[0].addr) white_step(fh->fadeWhite);
	if (fh && fh->fadeWhiteHud) white_hud_step();
	if (fh && fh->fadeBanks) place_step(fh->fadeBanks);
	const long now = fade_light();
	const int was = fade.phase;
	if (fade.last < 0) fade.last = now;
	/* (hud.stripes: closed is black, as after a fade) */
	fade.stripes = fh && fh->stripes ? fh->stripes(sec.emu) : 0;
	if (fade.stripes >= GBA_W) fade.phase = 2, fade.waited = 0, fade.stripes = 0;
	/* (hud.comeUp.cut: from a picture straight to black) */
	if (fh && fh->comeUp.cut && (fade.phase == 0 || fade.phase == 3) && !hud.hudOn && second_game_black()) fade.phase = 2, fade.waited = 0;
	/* (cutBlack: the same, whatever the second screen shows) */
	const MapProfile* cp = sec.mc ? mapcap_profile(sec.mc) : hud.hudProf;
	const bool cut = cp && cp->cutBlack;
	if (cut) {
		const bool black = second_game_black();
		if (black && !fade.gameBlack && fade.phase != 2) fade.phase = 2, fade.waited = 0;
		fade.gameBlack = black;
	}
	if ((fade.phase == 0 || fade.phase == 3) && now < fade.last && fade.steady >= 12) {
		fade.phase = 1, fade.ref = fade.last, fade.run = 1, fade.stood = 0, fade.steady = 0;
	} else if (fade.phase == 0 || fade.phase == 3) {
		fade.steady = labs(now - fade.last) <= fade.last / 32 ? fade.steady + 1 : 0;
	} else if (fade.phase == 1) {
		if (now < fade.last) ++fade.run, fade.stood = 0;
		else ++fade.stood;
		if (now > fade.last + fade.ref / 16 || fade.stood > 12) fade.phase = sec.gameFade < 256 && second_game_black() ? 2 : 3;
	}
	if (fade.phase == 1) {
		if (fade.run >= 3 && now * 2 < fade.ref) sec.gameFade = S_MIN(sec.gameFade, (int) (now * 512 / fade.ref));
		if (sec.gameFade < 16 && second_game_black()) fade.phase = 2;
	}
	if (fade.phase == 2) {
		if (was != 2) fade.black = fade.steady = fade.waited = 0;
		sec.gameFade = 0;
		++fade.black;
		if (fade.hold > 0) --fade.hold;
		else if (fh && fh->comeUp.wait && hud_ready()) fade.phase = 3, sec.gameFade = fh->comeUp.cut ? 256 : 0;
		else if (!second_game_black()) {
			if (!fh || ++fade.waited > fh->comeUp.wait) fade.phase = 3;
			if (cut && fade.phase == 3 && second_game_bright()) sec.gameFade = sec.gameLit = 256;
		} else if (fade.black > FADE_BLACK_MAX) {
			fade.phase = 3;
		}
	}
	if (fade.phase == 3) {
		sec.gameFade = S_MIN(256, sec.gameFade + 16);
		if (sec.gameFade == 256) fade.phase = 0;
	}
	/* (a fade that stops half way: back up from there) */
	if (fade.phase == 1) sec.gameLit = fade.run >= 2 ? S_MIN(sec.gameLit, (int) (now * 256 / S_MAX(fade.ref, 1))) : sec.gameLit;
	else sec.gameLit = S_MIN(sec.gameFade, sec.gameLit + 16);
	/* (a HUD picture held as it was before the fade, the game paused say, and not after it; one that faded live and went
	 * in the dark stays black till it's gone, as the next room's can be a few frames away) */
	/* (hud.keep says which it is) */
	if (fade.phase >= 2 && (fade.frozen > 64 || (hud.hudProf && hud.hudProf->hud.keep[0].addr)) && hud_faded_out()) fade.map = true;
	if (cut && fade.phase >= 2) fade.map = true;
	if (fade.phase < 2) fade.map = false;
	fade.last = now;
	if (sec.debug && fade.phase != was && (fade.phase == 2 || was == 2 || (was == 3 && fade.phase == 0)))
		fprintf(stderr, "frame %llu: the game screen %s\n", (unsigned long long) sec.frame, fade.phase == 2 ? "faded to black" : was == 2 ? "comes back from black" : "back");
	if (hud.hudOn) fade.frozen = hud.hudProf && hud.hudProf->hud.fadeBy ? 256 : sec.gameFade; /* (fadeBy's is held lit) */
}
/* the game screen darkening, or black */
bool second_fading_out(void) { return fade.phase == 1 || fade.phase == 2; }
/* how lit the game is by the palette entry at addr, which is `full` when it's all there, 0 to 256 */
static int fade_by(uint32_t addr, uint16_t full) {
	const uint16_t now = emu_read16(sec.emu, addr);
	int a = 0, b = 0;
	for (int s = 0; s < 15; s += 5) a += (now >> s) & 31, b += (full >> s) & 31;
	return b ? S_MIN(256, a * 256 / b) : 256;
}
/* the same by the strongest of its red, green and blue: a fade to black takes all three alike, a flash of red only the
 * other two (hud.fadeBy; Max Payne's explosions, MP-3) */
static int fade_by_top(uint32_t addr, uint16_t full) {
	const uint16_t now = emu_read16(sec.emu, addr);
	int lit = 0;
	for (int s = 0; s < 15; s += 5) {
		const int b = (full >> s) & 31;
		if (b) lit = S_MAX(lit, S_MIN(256, ((now >> s) & 31) * 256 / b));
	}
	return lit;
}
int second_fade_step_at(void) {
	const uint16_t c = emu_read16(sec.emu, hud.hudProf->hud.fadeAll.addr);
	return S_MAX(c & 31, S_MAX(c >> 5 & 31, c >> 10 & 31));
}
/* hud.fadeLit's profile: a game whose HUD doesn't move can have one too (Driv3r) */
static const MapProfile* fade_lit_prof(void) {
	const MapProfile* p = hud.hudProf ? hud.hudProf : sec.mc ? mapcap_profile(sec.mc) : NULL;
	return p && p->hud.fadeLit ? p : NULL;
}
/* the map is gone in black or white with the game screen (hud.fadeLit), for a profile that tells the `place`: the moment to
 * drop another place's, or one a `menu` doesn't have */
static bool second_map_faded(void) {
	const MapProfile* p = fade_lit_prof();
	if (!p || !p->place.addr) return false;
	int toWhite = 0;
	const int lit = p->hud.fadeLit(sec.emu, &toWhite);
	return toWhite == 255 || !lit || (lit < 0 && fade.phase >= 2); /* (< 0: as GEN-30's own reading has it) */
}
int second_fade_all(void) {
	int toWhite;
	const MapProfile* lit = fade_lit_prof();
	if (lit) return lit->hud.fadeLit(sec.emu, &toWhite);
	if (!hud.hudProf || !hud.hudProf->hud.fadeAll.addr || !memprobes_match(&hud.hudProf->hud.fadeAll.when, 1, sec.emu)) return -1;
	return fade_by(hud.hudProf->hud.fadeAll.addr, hud.hudProf->hud.fadeAll.full);
}

int second_stripes(void) {
	return fade.stripes;
}

#define WIPE_BACK 16
#define WIPE_WAIT 180 /* (nothing came of it) */
static void wipe_white_step(void) {
	const MapProfile* lp = sec.mc ? mapcap_profile(sec.mc) : hud.hudProf;
	if (lp && lp->whiteBy) {
		const unsigned c = hud.hudOn && memprobes_match(lp->hud.on, 3, sec.emu) ? emu_read16(sec.emu, lp->whiteBy) & 0x7FFF : 0, r = c & 31;
		wipeWhite.level = c == r * 0x421 ? (int) r * 255 / 31 : 0; /* (a grey: on its way from black to white) */
	}
	if (!lp || !lp->whiteIf[0].addr) return;
	if (memprobes_match(lp->whiteIf, 2, sec.emu)) {
		if (!wipeWhite.up) wipeWhite.level = 0, hud_still_forget();
		wipeWhite.up = true, wipeWhite.back = wipeWhite.waited = 0;
	} else if (wipeWhite.up) {
		++wipeWhite.waited;
		if (wipeWhite.level >= 255 && ((hud.hudOn && hud.hudShown && hud.hudBackValid) || wipeWhite.waited > WIPE_WAIT)) wipeWhite.up = false, wipeWhite.back = WIPE_BACK;
	}
	if (wipeWhite.up) wipeWhite.level = S_MIN(255, wipeWhite.level + (255 + lp->whiteFrames - 1) / lp->whiteFrames);
	else if (wipeWhite.back > 0) wipeWhite.level = 255 * --wipeWhite.back / WIPE_BACK;
}

int second_fade_white(int shown) {
	if (wipeWhite.level > 0 && shown != SHOWN_OFF) return wipeWhite.level;
	bool wipeToWhite;
	const int wiped = shown == SHOWN_HUD ? hud_wipe_fade(&wipeToWhite) : 0;
	if (wiped) return wipeToWhite ? wiped : 0;
	const MapProfile* litBy = fade_lit_prof();
	if (litBy) {
		int toWhite = 0;
		litBy->hud.fadeLit(sec.emu, &toWhite);
		return shown == SHOWN_LOGO || shown == SHOWN_MAP || (shown == SHOWN_HUD && litBy->hud.fadeLitHud && !hud_fades_itself()) ? toWhite : 0;
	}
	/* (hud.fadeWhole: everything but a captured picture, which has it already, under its pieces) */
	if (hud.hudProf && hud.hudProf->hud.fadeWhole)
		return whole.white && (shown == SHOWN_LOGO || shown == SHOWN_HUD) ? whole.amount * 255 / WHOLE_FULL : 0;
	const bool too = shown == SHOWN_HUD && hud.hudProf && hud.hudProf->hud.fadeWhiteHud;
	if (too && white.gone) return white.dark ? (white.up ? 0 : 255) : (WHITE_UP - white.up) * 255 / WHITE_UP; /* (then to black over it) */
	return shown == SHOWN_LOGO || too ? white.amount * 255 / WHITE_FULL : 0;
}

int second_fade_black(int shown) {
	int lit = 256;
	if (sec.blackLevel > 0 && sec.blackTo) return 0; /* (blackTo: from and to its own colour, not through black) */
	if (hud_shot_up()) return 0; /* (blackShot: its own fades) */
	if (wipeWhite.level > 0) return 0; /* (whiteIf: to white, not black) */
	bool wipeToWhite;
	const int wiped = shown == SHOWN_HUD ? hud_wipe_fade(&wipeToWhite) : 0;
	if (wiped) return wipeToWhite ? 0 : wiped; /* (GEN-30: a fade in the wipe's place) */
	/* (hud.fadeWhole: a captured picture has it already, under its pieces) */
	if (hud.hudProf && hud.hudProf->hud.fadeWhole)
		return !whole.white && (shown == SHOWN_LOGO || shown == SHOWN_HUD) ? whole.amount * 255 / WHOLE_FULL : 0;
	if (white.gone && shown == SHOWN_HUD) /* (hud.fadeWhiteHud) */
		return !white.dark ? 0 : white.up ? (WHITE_UP - white.up) * 255 / WHITE_UP : S_MIN(white.since, WHITE_OUT) * 255 / WHITE_OUT;
	if (shown == SHOWN_HUD && hud_fades_itself()) return 0;
	const int all = second_fade_all();
	/* (the fights' picture too where its profile has hud.fadeLit: Super Robot Taisen A, R and D draw their windows and the
	 * logo between them there, GEN-30, SRTA-8...) */
	const bool combatLit = shown == SHOWN_COMBAT && hud.combatProf && hud.combatProf->hud.fadeLit;
	if (all >= 0 && (shown == SHOWN_LOGO || shown == SHOWN_MAP || combatLit || (shown == SHOWN_HUD && hud.hudProf && hud.hudProf->hud.fadeLitHud))) lit = all;
	else if (shown == SHOWN_LOGO || (shown == SHOWN_MAP && fade.map)) lit = sec.gameFade;
	else if (shown == SHOWN_MAP && second_map_faded()) lit = sec.gameLit;
	/* (hud.fadeBanks: with the place; the last one's picture never again after the black) */
	else if (shown == SHOWN_HUD && hud.hudProf && hud.hudProf->hud.fadeBanks)
		lit = place.phase == 1 ? (int) S_MIN(256, place.last * 256 / S_MAX(place.ref, 1)) : place.phase == 2 || place.gone ? 0 : 256;
	else if (shown == SHOWN_HUD && hud.hudOn && fade.phase >= 2 && hud.hudProf && hud.hudProf->hud.comeUp.wait)
		lit = hud.hudProf->hud.comeUp.cut && hud_ready() ? 256 : sec.gameFade;
	else if (shown == SHOWN_HUD && hud.hudOn && hud.hudProf && hud.hudProf->hud.fadeBy) lit = fade_by_top(hud.hudProf->hud.fadeBy, hud.hudProf->hud.fadeFull);
	/* (the HUD live fades by its own colours; its picture held, from as dark as it was) */
	else if (shown == SHOWN_HUD && !hud.hudOn && hud.hudProf && !hud.hudProf->hud.bgLive.layers && !hud.hudProf->hud.card.tile)
		lit = fade.frozen > 0 ? S_MIN(256, sec.gameFade * 256 / fade.frozen) : sec.gameFade;
	return 255 - lit * 255 / 256;
}

/* The second screen's part of a frame, once the game's frame has run, in
 * this order: the map refresh, a logo-only game's screen copy, the Pinball
 * games' tall view (screens: how many there are now), the climb view (profile
 * climb), the HUD split, the fights' picture. (Was inline in game.c's frame loop.) */
void second_step(int screens) {
	trace("step %d %llu", screens, (unsigned long long) sec.frame);
	if (jumped) jumped = false, hud_rewound(), fade_reset();
	second_fade_step();
	map_refresh_step();
	if (liveOnlyProf) live_view_step(liveOnlyProf);

	if (sec.snapProf) update_snapshot();
	if (tallProf) {
		TallEnv env = { screens, sec.frame, sec.cfg->swap, hud.hudPx, &sec.mapShownIdx, sec.hooks.presentGba };
		update_tall(&env);
	}
	if (sec.climbProf) update_climb();
	hud.gameTall = sec.aboveProf ? above_picture(sec.emu, sec.aboveProf) : NULL;
	if (gbTwinProf) update_gbtwin();
	if (hud.hudProf) {
		const bool was = hud.hudShown;
		update_hud(), hud_game_hold(), hud_wipe_step(), wipe_white_step();
		/* (hud.comeUp: up straight from the logo, with no black before it: faded in all the same. V-Rally 3, the next
		 * stage after one that was saved) */
		if (hud.hudOn && hud.hudShown && !was && fade.phase != 2 && sec.frame > 30 && hud.hudProf->hud.comeUp.wait && !hud.hudProf->hud.comeUp.cut)
			fade.phase = 3, sec.gameFade = 0;
	}
	{
		/* (blackShot: the game screen as the pause began, in greys) */
		const MapProfile* lp = sec.mc ? mapcap_profile(sec.mc) : hud.hudProf;
		if (lp && lp->blackShot) shotFailed = !hud_shot_step(shotPaused) && shotPaused;
	}
	if (hud.combatProf) hud_combat_step();
	/* (hud.fadeWhole: another step of the game's fade) */
	if (hud.hudProf && hud.hudProf->hud.fadeWhole && sec.overDirty && sec.mapShownIdx >= 0) upload_map_frame(sec.mapShownIdx);
	trace_step_end();
}

/* a frame run with emu_frame alone: what second_step draws onto the game's
 * picture (second.h) */
void second_game_pieces(void) {
	hud_game_pieces();
}

/* The game's logo as a GBA screen would show it, with nothing live to show:
 * centred on dark grey (black with logo_background, issue #113:
 * second_idle_back), at half strength (LOGO_IDLE). A Game Boy / Game Boy
 * Color game: plain dark grey (or black), no logo (docs/GAME-BOY.md, GB-3). A scraped
 * logo at full resolution (GEN-11): the same picture at sub pixels per GBA
 * pixel (GBA_W * sub x GBA_H * sub), to be scaled smoothly to the GBA
 * picture's place. A user's own logo bigger than that: no picture (the app
 * shows it as a high-resolution image). A game whose logo is smaller under its
 * HUD (hud.logoScale): the logo at that size here too, and an extracted one's
 * picture at 2x, as the HUD's (IDLE_PIC_2X). *px is malloc'd, the caller's to
 * free. IDLE_NONE: no logo (*sub as it was); IDLE_NOPIC: a logo, *sub set, no
 * picture; IDLE_PIC (IDLE_PIC_2X): the picture. (Was the pixel part of game.c's
 * make_logo_canvas.) */
uint32_t second_idle_back(void) {
	return sec.cfg && sec.cfg->logoBlack ? SCREEN_LIVE : SCREEN_GREY;
}

int second_idle_picture(uint32_t** px, int* w, int* h, int* sub) {
	*px = NULL;
	const MapProfile* gp = emu_is_gb(sec.emu) ? profile_find(sec.emu->gameCode) : NULL;
	/* (GB-3: a Game Boy game with a profile and a logo shows it as a GBA game does; any other, plain grey) */
	if (emu_is_gb(sec.emu) && !(gp && (gp->logo.wait || gp->logo.steps[0].frames))) {
		uint32_t* grey = malloc((size_t) GBA_W * GBA_H * 4);
		*sub = 1;
		if (!grey) return IDLE_NOPIC;
		for (int i = 0; i < GBA_W * GBA_H; ++i) grey[i] = second_idle_back();
		*px = grey, *w = GBA_W, *h = GBA_H;
		return IDLE_PIC;
	}
	LogoPic lg;
	int s = 1;
	if (!sec.hooks.logoLoad(&lg, &s)) return IDLE_NONE;
	*sub = s;
	bool big = lg.w > GBA_W * s || lg.h > GBA_H * s;
	int lw = lg.w, lh = lg.h;
	sec.hooks.logoFree(&lg);
	if (big) return IDLE_NOPIC;
	/* (hud.logoScale: the logo keeps its size as a level starts; at 2x a logo pixel of 1.5 is whole pixels) */
	const MapProfile* lp = profile_find(sec.emu->gameCode);
	const typeof(lp->hud.logoScale)* sc = lp && lp->hud.logoBelow && lp->hud.logoScale.den && !lp->hud.logoScaleHud ? &lp->hud.logoScale : NULL;
	bool twice = sc && s == 1;
	if (twice) s = *sub = HUD_CW / GBA_W;
	/* (logo.zoom: whole blocks, where the zoomed logo fits the picture) */
	int zoom = lp && lp->logo.zoom > 1 && s == 1 && lw * lp->logo.zoom <= GBA_W && lh * lp->logo.zoom <= GBA_H ? lp->logo.zoom : 0;
	int cw = GBA_W * s, ch = GBA_H * s;
	uint32_t* pic = malloc((size_t) cw * ch * 4);
	if (!pic) return IDLE_NOPIC;
	for (int i = 0; i < cw * ch; ++i) pic[i] = second_idle_back();
	logo_draw_scaled(pic, cw, ch, s, 0, LOGO_IDLE, zoom ? zoom : sc ? sc->num : 1, zoom ? 1 : sc ? sc->den : 1);
	*px = pic, *w = cw, *h = ch;
	return twice ? IDLE_PIC_2X : IDLE_PIC;
}

/* ---- A game's start, as the app's game_run_inner does it (and a core's
 * retro_load_game): second_game_start before second_open (the frame count
 * and the map's animation start again), second_loop_start once the game's
 * first state is loaded, before the first frame (the map refresh starts
 * again: a capture as soon as it can be). sec.frame is the host's count,
 * one a pass of its loop. (Were inline in game_run_inner.) */
void second_game_start(void) {
	fade_reset();
	whole.boot = WHOLE_BOOT;
	trace("game_start");
	sec.mc = NULL;
	sec.frame = 0;
	sec.mapAnimStart = 0; /* (the last game's count was further on) */
}

void second_loop_start(void) {
	trace("loop_start");
	sec.refresh = (typeof(sec.refresh)) { .sinceMapRequest = 1 << 20, .forceMap = true, .refreshAt = -1 }; /* (the map refresh starts again for this game) */
}

/* ---- The trace (tests, discussion #75): with second_trace_begin(dir), every
 * call the host makes into the module is written to dir/trace.txt in order,
 * with the files a replay needs beside it (the settings at each open, the
 * game's state and GBA DS's block at each load), and second_trace_shot(name)
 * writes what the second screen shows then (name.second: kind, dim, w, h and
 * the picture's RGBA bytes) and the game's picture (name.game: w, h, pixels),
 * both as of the last second_step. tools/second_driver.c replays a trace with
 * only the module and writes the same files: regress.py's "driver" cases
 * compare the two. The hooks are wrapped to keep the last picture each was
 * handed; what the host's hooks do is unchanged. */
#include <stdarg.h>
#ifndef __wasi__
#include <pthread.h>
static pthread_mutex_t traceLock = PTHREAD_MUTEX_INITIALIZER; /* (the frame may run on the app's frame-buffer thread) */
#define TRACE_LOCK() pthread_mutex_lock(&traceLock)
#define TRACE_UNLOCK() pthread_mutex_unlock(&traceLock)
#else
#define TRACE_LOCK()
#define TRACE_UNLOCK()
#endif
static FILE* traceF;
static char traceDir[700];
static int traceFiles;
static SecondHooks traceReal;
static HudHooks traceRealHud;
static uint32_t* traceMap;
static int traceMapW, traceMapH;
static uint32_t traceHud[HUD_CW * HUD_CH];
static uint32_t* traceCombat;
static int traceCombatW, traceCombatH;
static uint32_t traceGame[GBA_W * GBA_H];

static void trace(const char* fmt, ...) {
	if (!traceF) return;
	TRACE_LOCK();
	va_list ap;
	va_start(ap, fmt);
	vfprintf(traceF, fmt, ap);
	va_end(ap);
	fputc('\n', traceF);
	fflush(traceF);
	TRACE_UNLOCK();
}

static bool trace_write(const char* name, const void* a, size_t an, const void* b, size_t bn) {
	char path[800];
	snprintf(path, sizeof(path), "%s/%s", traceDir, name);
	FILE* f = fopen(path, "wb");
	if (!f) return false;
	bool ok = fwrite(a, 1, an, f) == an && (!bn || fwrite(b, 1, bn, f) == bn);
	return fclose(f) == 0 && ok;
}

static void trace_keep(uint32_t** dst, int* dw, int* dh, const uint32_t* px, int w, int h) {
	if (*dw != w || *dh != h) {
		free(*dst);
		*dst = malloc((size_t) w * h * 4);
		*dw = *dst ? w : 0, *dh = *dst ? h : 0;
	}
	if (*dst) memcpy(*dst, px, (size_t) w * h * 4);
}
static void trace_present(const uint32_t* px) {
	trace_keep(&traceMap, &traceMapW, &traceMapH, px, sec.mapW, sec.mapH);
	if (traceReal.present) traceReal.present(px);
}
static void trace_present_gba(const uint32_t* px) {
	trace_keep(&traceMap, &traceMapW, &traceMapH, px, GBA_W, GBA_H);
	if (traceReal.presentGba) traceReal.presentGba(px);
}
static void trace_present_hud(const uint32_t* canvas) {
	memcpy(traceHud, canvas, sizeof(traceHud));
	if (traceRealHud.presentHud) traceRealHud.presentHud(canvas);
}
static void trace_present_combat(const uint32_t* px) {
	trace_keep(&traceCombat, &traceCombatW, &traceCombatH, px, sec.mapW, sec.mapH);
	if (traceRealHud.presentCombat) traceRealHud.presentCombat(px);
}
static void trace_free_pictures(void) {
	free(traceMap), free(traceCombat);
	traceMap = traceCombat = NULL;
	traceMapW = traceMapH = traceCombatW = traceCombatH = 0;
}

/* a module call made outside second.c (toggle.c's toggle_press), for the trace */
void second_trace_call(const char* what) {
	trace("%s", what);
}

/* Start tracing into dir (made by the caller), once the hooks are set. */
bool second_trace_begin(const char* dir) {
	char path[800];
	snprintf(traceDir, sizeof(traceDir), "%s", dir);
	snprintf(path, sizeof(path), "%s/trace.txt", dir);
	traceF = fopen(path, "w");
	if (!traceF) return false;
	traceReal = sec.hooks, traceRealHud = hud.hooks;
	sec.hooks.present = trace_present, sec.hooks.presentGba = trace_present_gba;
	hud.hooks.presentHud = trace_present_hud, hud.hooks.presentCombat = trace_present_combat;
	fprintf(stderr, "module trace: %s\n", path);
	return true;
}

static void trace_open(int screens) {
	if (!traceF) return;
	char name[40];
	snprintf(name, sizeof(name), "config-%d.bin", ++traceFiles);
	trace_write(name, sec.cfg, sizeof(*sec.cfg), NULL, 0);
	trace("open %.4s %d %s %zu", sec.subCode[0] ? sec.subCode : "-", screens, name, sizeof(*sec.cfg)); /* (a Game Boy game has no code: "-") */
}

/* The game's state as the host loaded it: a copy of the file (a replay
 * loads that, with emu_state_load_file: a state from another mGBA version
 * doesn't come back byte for byte from emu_state_save's), else a snapshot.
 * _mem: a load from bytes with no file (a core's retro_unserialize), kept as
 * that copy; b NULL: a snapshot. */
static char traceStateFile[60];
void second_trace_state_mem(const void* b, size_t n) {
	if (!traceF) return;
	snprintf(traceStateFile, sizeof(traceStateFile), "state-%d.ss", ++traceFiles);
	if (!b || !trace_write(traceStateFile, b, n, NULL, 0)) traceStateFile[0] = 0;
}
void second_trace_state_file(const char* path) {
	if (!traceF) return;
	FILE* f = fopen(path, "rb");
	if (!f) return;
	fseek(f, 0, SEEK_END);
	long len = ftell(f);
	fseek(f, 0, SEEK_SET);
	void* b = len > 0 ? malloc((size_t) len) : NULL;
	bool ok = b && fread(b, 1, (size_t) len, f) == (size_t) len;
	fclose(f);
	second_trace_state_mem(ok ? b : NULL, (size_t) len);
	free(b);
}

static void trace_loaded(const uint8_t* block, size_t n) {
	if (!traceF) return;
	char sname[60], bname[40];
	if (traceStateFile[0]) {
		snprintf(sname, sizeof(sname), "%s", traceStateFile);
		traceStateFile[0] = 0;
	} else {
		size_t sz = emu_state_size(sec.emu);
		void* st = malloc(sz);
		if (!st || !emu_state_save(sec.emu, st)) {
			free(st);
			trace("loaded ? (the game's state not saved)");
			return;
		}
		snprintf(sname, sizeof(sname), "state-%d.bin", ++traceFiles);
		trace_write(sname, st, sz, NULL, 0);
		free(st);
	}
	snprintf(bname, sizeof(bname), "block-%d.bin", ++traceFiles);
	if (block) trace_write(bname, block, n, NULL, 0);
	trace("loaded %s %s %zu", sname, block ? bname : "-", block ? n : 0);
}

static void trace_step_end(void) {
	if (!traceF) return;
	if (hud.gameShown) memcpy(traceGame, hud.gameShown, sizeof(traceGame)); /* (as it's shown: hud.slide, hud.gameHold) */
	else if (sec.emu && emu_fb_ready(sec.emu)) emu_fb_copy(sec.emu, traceGame);
}

/* What the screens show now (as of the last second_step), into dir/name.second
 * and dir/name.game (name: a screenshot's file name, its folder and extension
 * dropped). */
void second_trace_shot(const char* name) {
	if (!traceF) return;
	char base[200];
	const char* slash = strrchr(name, '/');
	snprintf(base, sizeof(base), "%s", slash ? slash + 1 : name);
	char* dot = strrchr(base, '.');
	if (dot) *dot = 0;
	bool dim = false;
	int kind = second_shown(&dim);
	const uint32_t* px = NULL;
	uint32_t* idle = NULL;
	int w = 0, h = 0;
	if (kind == SHOWN_COMBAT) px = traceCombat, w = traceCombatW, h = traceCombatH;
	else if (kind == SHOWN_HUD) px = traceHud, w = HUD_CW, h = HUD_CH;
	else if (kind == SHOWN_MAP) px = traceMap, w = traceMapW, h = traceMapH;
	else if (kind == SHOWN_LOGO) {
		int sub = 1;
		if (second_idle_picture(&idle, &w, &h, &sub) >= IDLE_PIC) px = idle;
		else w = h = 0;
	}
	if (!px) w = h = 0;
	int32_t head[4] = { kind, dim, w, h };
	char fname[240];
	snprintf(fname, sizeof(fname), "%s.second", base);
	trace_write(fname, head, sizeof(head), px, (size_t) w * h * 4);
	free(idle);
	int32_t ghead[2] = { GBA_W, GBA_H };
	snprintf(fname, sizeof(fname), "%s.game", base);
	trace_write(fname, ghead, sizeof(ghead), traceGame, sizeof(traceGame));
	trace("shot %s", base);
}
