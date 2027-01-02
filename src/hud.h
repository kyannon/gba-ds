/* The HUD split's state (profile .hud: Mario Kart's race HUD, Super Mario
 * Advance's status bar, Advance Wars' conversations...) and the fights'
 * picture (profile .combat), in one struct for the libretro core (discussion
 * #75): gathered out of game.c's file statics unchanged, the fields keeping
 * their names. The SDL textures they end up in stay the app's. */
#ifndef HUD_H
#define HUD_H
#include "emu.h"
#include "profiles.h"
#include <stdbool.h>
#include <stdint.h>

#define HUD_CW (GBA_W * 2)
#define HUD_CH (GBA_H * 2)
/* (the 3DS: one texture for both screens, its textures being the GPU's and
 * not a renderer's: a 480x320 picture uploaded once a frame, not twice; and a
 * new HUD picture made and put up a third at a time) */
#ifdef __3DS__
#define HUD_TEX_SHARED 1
#else
#define HUD_TEX_SHARED 0
#endif

/* (a box, as SDL_Rect has it: the module is built without SDL) */
typedef struct {
	int x, y, w, h;
} HudRect;
/* the HUD's pieces as last seen (hud.overMap): the pixels inside each
 * move's box, cut to what's there (0: nothing); latched pieces wait for
 * a new value at their latch address, then for the piece to hold still */
typedef struct {
	bool valid;
	int w, h;
	uint32_t px[GBA_W * GBA_H];
	uint32_t key;
	int cw, ch, cx, cy, still; /* a latched piece's size and place (a settling one's size), and for how long */
	uint32_t cand[GBA_W * GBA_H]; /* a settling piece's pixels */
	int gone; /* frames missing while the HUD's on (HudMove.dropAfter) */
	bool stale; /* a state was loaded: taken again (latched or not) as soon as it holds still */
	int sx, sy; /* where it was on the game screen (its top left) */
	bool atBottom; /* it reached the game screen's bottom edge */
} Piece;

/* An app that draws the HUD's picture from layers gives these (hud_layers.c): hud.hudCanvas is then the backdrop
 * alone, made again only when it changes, and the HUD's pieces and the big map go to the app's own pictures, which
 * it lays over the backdrop as it draws. presentHud isn't called for a composed picture then. */
typedef struct {
	void (*baseChanged)(void); /* hud.hudCanvas has changed */
	/* this frame's pieces: a clear sheet, GBA_W x GBA_H, a pixel to a HUD pixel (alpha 0: nothing there), then each
	 * stretch of a row written (x0 to x1), then the end */
	uint32_t* (*overBegin)(void);
	void (*overSpan)(int y, int x0, int x1);
	void (*overEnd)(void);
	/* the big map: room for w x h pixels (rows *stride apart; NULL: none that large), then where the picture
	 * written there goes on the canvas (its pixels as many times as dst is larger); or no big map this frame */
	uint32_t* (*mapBox)(int w, int h, int* stride);
	void (*mapEnd)(int w, int h, HudRect dst);
	void (*mapOff)(void);
} HudLayerHooks;
/* What the app does for the HUD split (set once per game): put the HUD's
 * canvas (HUD_CW x HUD_CH) or the fights' picture (sec.mapW x sec.mapH) on the
 * second screen, whether it has somewhere to put the fights' picture, and the
 * debug dump of the backdrop taken (GBADS_DEBUG) */
typedef struct {
	void (*presentHud)(const uint32_t* canvas);
	void (*presentCombat)(const uint32_t* px);
	bool (*hasCombat)(void);
	void (*saveBmp)(const uint32_t* px, int w, int hgt, const char* path);
	/* (HUD_TEX_SHARED, the 3DS: only these rows of the canvas; after the four above, so that those who set them leave it NULL) */
	void (*presentHudRows)(const uint32_t* canvas, int y0, int rows);
	/* (NULL: the HUD as one canvas, through presentHud) */
	const HudLayerHooks* layers;
} HudHooks;

typedef struct {
	/* profile.combat: in a fight, the second screen is the map's background
	 * with the logo small and dimmed (combatTex, mapW x mapH, made once) */
	const MapProfile* combatProf;
	bool combatOn, combatMade;
	uint32_t* combatPx; /* its pixels */
	bool combatInGame; /* (hud.logoUnder) the HUD's first probe matches: in a chapter */
	/* Mario Kart: the race HUD on the second screen (profile .hud) */
	const MapProfile* hudProf;
	uint32_t hudPx[GBA_W * GBA_H];
	/* hud.statePic: the last live HUD picture, or a loaded state's (made by hud_setup for such a profile only) */
	uint32_t* statePx;
	bool statePxHave, stateLoaded; /* ... it holds one; a state was loaded and its paused moment is still being put up */
	int stateFrames, stateSettled; /* frames of that; the frames since the backdrop finished fading in under it */
	bool hudOn; /* the frame being emulated is split */
	bool composed; /* the last update_hud made the HUD's picture (hud_compose), its pieces on the game picture too */
	unsigned long long onWithAt; /* hud.onWith: when a sprite like it last showed */
	bool hideBeforeOn; /* hud.hideBefore: its sprites hidden from the game screen now */
	/* hud.slide: the game screen's picture this frame (GBA_W x GBA_H) instead of the game's; NULL: the game's */
	const uint32_t* gameShown;
	/* profile.above: the game screen's picture with the view lowered and the copy's rows over it; NULL: the game's */
	const uint32_t* gameTall;
	int hudAge; /* the game's frames since the HUD picture was last drawn, less two for each rewind step (hud.keepNotRewound) */
	uint32_t hudCanvas[HUD_CW * HUD_CH], hudBack[HUD_CW * HUD_CH], hudGrab[GBA_W * GBA_H];
	uint32_t hudHeld[HUD_CW * HUD_CH]; /* hud.alt.rows: the picture from before the other layer came on */
	bool hudHeldOk;
	bool hudBackValid;
	bool backdropTaken; /* hud.backdropWhen: this race's backdrop is taken */
	bool hudNoBack; /* hud.backdropHudMax: the HUD is shown with no backdrop yet */
	int hudWait; /* hud.backdropHudMax: HUD pictures made with no backdrop */
	/* hud.backdropWhen: a state was loaded (RETAKE_LOADED: the scenery is taken again) or the game rewound
	 * (RETAKE_REWOUND: the same race's stays, dropped only where backdropWhen fails) */
	enum { RETAKE_NONE, RETAKE_REWOUND, RETAKE_LOADED } retakeBack;
	int hudFrames; /* split frames since the race (re)started */
	int mapX0, mapY0, mapX1, mapY1; /* the map's box on the HUD, measured over the first frames */
	bool mapFound;
	/* hud.mapAt.with: the map's place, kept from its first frame in place (its box then, and where it went) */
	bool mapPlaced;
	int mapPlX0, mapPlY0, mapPlTx, mapPlTy;
	int mapFoundAt; /* (hudFrames it was first seen, if after the first 8) */
	/* hud.mapAt.top with holdTile: the rows the map's sprite draws itself (n 0: not seen yet this race) */
	int mapOwnY0, mapOwnN;
	SpriteRule hudWorldObjs[4]; /* hud.world.objs, the same way */
	SpriteRule hudObjs[12]; /* hudProf's hud.objs, as used (see romPatch) */
	int hudFadeEff, hudFadeIn; /* the last full fade (2: white, 3: black); frames to fade the next backdrop in */
	long hudPalRef[8]; /* bg_pal_levels() as the backdrop was taken */
	unsigned hudKeep; /* BG layers kept on the game screen (FFTA's spells) */
	bool hudWorld; /* FFTA's world map (hud.world) */
	bool hudScene; /* the profile's other scene (Mario Kart's podium): logo backdrop, its own sprites */
	bool hudCard; /* hud.card: the title card's sprites are what's split off */
	int cardScore; /* hud.card: how far off centre the best take so far is (-1: none) */
	/* hud.card.hideTillTake: this card's take is made (the HUD over it from
	 * then), and how long its start has been seen / not seen */
	bool cardTaken;
	bool cardGoing; /* hud.card: it went this frame, which was drawn with its sprites */
	int cardPreFor, cardAway;
	uint32_t cardBest[GBA_W * GBA_H];
	bool cardHave; /* with hud.still: a taken card is laid over the backdrop (hud.c's cardOver) */
	int sideScore; /* hud.card.side: how far off centre its best take is (-1: none) */
	uint32_t sideBest[GBA_W * GBA_H];
	bool hudAlt; /* the HUD on its other layer (hud.alt: SMA2's boss rooms) */
	bool hudOffLatch; /* hud.offAfter has matched: off till on[0] stops matching */
	uint32_t hudLogoBack[HUD_CW * HUD_CH];
	bool hudLogoDone;
	bool hudShown; /* the second screen shows the HUD picture (hudTex) */
	bool overAlone; /* a piece that goes alone is in the map picture (shown even in a fight) */
	Piece pieces[4];
	bool cardLogoMade; /* card_logo's picture is made */
	uint32_t hudLogoBelow[HUD_CW * HUD_CH]; /* profile hud.logoBelow: dark grey, the logo below the HUD */
	/* profile hud.mapTitleRows: those rows of the last map picture, held over
	 * the HUD (mapTitleN rows; 0: none taken yet) */
	uint32_t mapTitle[GBA_W * 32];
	int mapTitleN;
	bool hudLogoBelowDone;
	/* profile hud.bgLive: how far the idle picture has faded into the level's (0 idle, 256 the level's; the
	 * second screen shows the HUD picture while it's above 0), and its logo pictures made */
	int kbgT;
	bool kbgLogoDone;
	int hudRegrab; /* hudFrames at which to grab the map layer again (0: kept) */
	bool hudSettle; /* after a fade: wait for the brightness to settle */
	uint32_t hudMapSum; /* the grabbed map's tiles (map_tiles_sum) */
	/* hud.held: the picture kept from the game screen (heldN rows: none) */
	uint32_t heldPic[GBA_W * GBA_H];
	int heldN;
	bool heldArmed; /* (taken once each time it's shown) */
	/* hud.held.over: the number from the last capture since then (w 0: none) */
	uint32_t heldNum[GBA_W * GBA_H];
	int heldNumW, heldNumH;
	/* hud.mapAt.holdTile: the map as last drawn (HUD pixels; mapHeldOk false:
	 * none yet this race), and the dots among the sprites read after the last
	 * frame */
	uint32_t mapHeld[GBA_W * GBA_H];
	bool mapHeldOk;
	int mapUndrawn; /* frames since the map was last drawn */
	bool hudPicOld; /* (this frame's HUD picture isn't a new one: emu_hud_fresh) */
	uint16_t mapDots[32][3];
	int nMapDots;
	/* hud.mirror: the game screen's last picture from before */
	uint32_t mirrorHeld[GBA_W * GBA_H];
	bool mirrorHave, mirrorOn;
	/* with hooks.layers (the app draws the HUD from layers): which backdrop hudCanvas, then the backdrop alone,
	 * holds as it is (0: none, or changed since), so that it is made and sent again only when it changes */
	uint64_t hudBaseKey;
	unsigned hudBaseSerial, hudTitleSerial, hudTitleGen; /* a count of remakes of hudCanvas, and as of the level's name on it */
	unsigned hudBackGen, hudLogoBackGen, hudLogoBelowGen, cardLogoGen; /* a count of each backdrop's remakes */
	unsigned mapTitleGen; /* a count of changes to mapTitle */
	uint32_t hudPicSerial; /* (goes up with each new HUD picture, so what was found in hudPx is kept till then) */
	HudHooks hooks;
} HudState;
#define HUD_KEY(kind, gen) ((uint64_t) (kind) << 32 | (uint32_t) (gen))
extern HudState hud;

/* once a frame for a game with a HUD split (hud.hudProf): this frame's HUD
 * picture, put up through hud.hooks */
void update_hud(void);
void hud_game_hold(void); /* hud.gameHold, after it */
/* MapProfile.blackShot: once a frame after the HUD (paused: blackIf matches); whether the picture is on the second screen */
bool hud_shot_step(bool paused);
bool hud_shot_up(void);
const uint8_t* hud_shot(void);             /* the picture, GBA_W x GBA_H greys, for a state saved while it's up (NULL: it isn't) */
void hud_shot_loaded(const uint8_t* px);   /* a state's (NULL: it has none, or another moment's is dropped) */
void hud_wipe_step(void); /* after it, once a frame (GEN-30) */
bool hud_wiped_shut(void); /* a wipe has closed all the way over the HUD, and the game screen hasn't opened again */
/* a wipe whose shape can't be drawn here (a core that only counts its pixels, or the app's layers): the second screen fades
 * to its colour by as much of the game screen as is wiped: how far, 0 to 255, and whether it's to white */
int hud_wipe_fade(bool* toWhite);
bool hud_faded_out(void);
/* hud.fadeBanks: the place has gone all the way to black: its map, its backdrop and the map's extent are done with */
/* hud.fadeLitHud: the live HUD's picture has the game's fade in it already */
bool hud_fades_itself(void);
void hud_place_gone(void);
/* the HUD is on the second screen, its backdrop with it */
bool hud_still_settled(void); /* the HUD is up over its backdrop, and that's the final take of it */
bool hud_ready(void); /* the game screen has faded to black (second.c) */
/* the game went back a step of the rewind buffer, two frames (second_step after a second_jump with neither a state
 * loaded nor a restart) */
void hud_rewound(void);
/* a state was loaded (second_state_loaded): what the HUD kept of the game's moments is another moment's */
void hud_state_loaded(void);
/* hud.statePic: the HUD picture a state saved now keeps (NULL: none), and, from a loaded state, the one update_hud puts
 * up while the game is still paused */
const uint32_t* hud_state_picture(void);
void hud_state_picture_loaded(const void* px);
/* hud.still: the backdrop as taken, for a state (NULL: none), with *sig what its place is known by; and one from a loaded
 * state put up again */
const uint32_t* hud_still_picture(uint32_t* sig);
void hud_card_loaded(void);
void hud_still_loaded(const void* px, uint32_t sig);
void hud_still_forget(void);
/* what update_hud put onto the game picture, onto this frame's: a frame the
 * module doesn't step (second_game_pieces) */
void hud_game_pieces(void);
/* the map picture with the HUD's pieces in it (upload_map_frame) */
const uint32_t* hud_over_map(const uint32_t* px);
/* a new map picture is in: what the HUD keeps of it (map_show_new) */
void hud_new_map(bool fresh);
/* profile.combat's picture: the logo as on any other second screen */
void make_combat_canvas(void);
/* the fights' picture and hud_over_map's freed as the game ends (second_close) */
void hud_close(void);
/* hud.card: the best take as the backdrop */
void card_backdrop(void);
/* the HUD split's and the fights' picture's set-up for a game (second.h) */
void hud_setup(const MapProfile* lp, int screens);
/* fights on or off, once a frame (hud.combatProf) */
void hud_combat_step(void);
/* the HUD's logo pictures that depend on the logo alone, drawn where the frame has no hurry (a held picture or the
 * level's name decides the one under the HUD: that one waits for its use) */
void hud_logo_pictures(void);

#endif
