/* Per-game knowledge: how to open the map and how to recognise it. */
#ifndef GBADS_PROFILES_H
#define GBADS_PROFILES_H

#include "emu.h"
#include "logo_masks.h"

/* Behind the logo on the second screen, and around what a game shows
 * there that doesn't fill it (GEN-1): dark grey, so the GBA screen's
 * 240x160 shows against the black around it (ABGR8888) */
#define SCREEN_GREY 0xFF303030u
/* behind something live on the second screen (a HUD, a card's pieces, the
 * podium): black, the idle logo's dark grey being for idle (GEN-1) */
#define COMPOSE_KEEP_MAX 32768 /* MapProfile.composeKeep */
#define SCREEN_LIVE 0xFF000000u

typedef struct {
	uint32_t keys;
	int frames;
} MacroStep;

/* A screen pixel that must have a given colour while the map is up. */
typedef struct {
	int x, y;
	uint32_t rgb; /* 0xRRGGBB */
} Probe;

/* A memory location that must hold a given value while the map is up. */
typedef struct {
	uint32_t addr; /* 0 terminates the list */
	uint32_t mask;
	uint32_t value;
	int size; /* 1, 2 or 4 bytes */
	bool hasAlt; /* also accept `alt` (A Link to the Past: overworld OR dungeon) */
	uint32_t alt;
	bool range; /* with hasAlt: anything from value to alt */
} MemProbe;

/* An area's own block for hud.bgLive's still picture, while its probe holds */
typedef struct {
	MemProbe when;
	StillPick pick;
} StillArea;

/* How many pieces a split-off HUD can move (hud.moves, alt.moves,
 * scene.moves). hud.overMap's pieces are the first 4 only. (6 since F-Zero:
 * Maximum Velocity: BOOST under POW as well as GP Legend's four.) */
#define HUD_MOVES 10

/* A piece of a split-off HUD moved on the way to the screen: what's inside
 * the box (inclusive, HUD pixels), measured each frame, is placed by its
 * left edge / centre / right edge at x ('L' 'C' 'R'; 0 stays) and its top /
 * middle / bottom at y ('T' 'M' 'B'; 0 stays; 'F': moved down by y rows
 * whatever is lit, the same every frame), on the second screen or, with
 * toGame, back onto the game picture. */
typedef struct {
	int x0, y0, x1, y1;
	char how; int x;
	char vhow; int y;
	bool toGame;
	/* hud.overMap: a box of this colour (0xRRGGBB; 0: none) behind the
	 * piece, `pad` pixels round it */
	uint32_t box;
	int pad;
	/* hud.overMap: the piece is taken again only when the byte at this
	 * address changes (once it has held still for 8 frames); 0: whenever
	 * it changes. Pieces stay while the HUD is hidden either way. */
	uint32_t latch;
	/* hud.overMap: the piece goes with move number `follow` (1-4): moved as
	 * far as that one, so it keeps its place beside it; drawn over
	 * everything, the capture's panels too; gone whenever that one is
	 * taken without it (Advance Wars' DAMAGE box over the info). */
	int follow;
	/* hud.overMap: taken only once its pixels have held still this many
	 * frames (Fire Emblem's windows lose their figures, then their
	 * pictures, over the frames before they go) */
	int settle;
	/* hud.overMap: dropped once it's been missing this many frames while
	 * the HUD is on (Fire Emblem's unit window: the cursor on an empty
	 * place); 0: kept */
	int dropAfter;
	/* hud.overMap: placed where it is on the game screen (the game screen
	 * centred in the map picture) instead of by how / vhow */
	bool asIs;
	/* hud.overMap: while it's there, the other pieces aren't drawn, and it
	 * goes over everything (Fire Emblem's conversations) */
	bool alone;
	/* hud.overMap: drawn over the map picture's own pixels too, not only
	 * where it has mapClear (Fire Emblem's windows over a unit's status) */
	bool top;
	/* with asIs: a piece that reaches the game screen's bottom edge goes
	 * against the map picture's bottom (Fire Emblem's portraits) */
	bool asIsBottom;
	/* hud.overMap: when it's taken, the other pieces are dropped (taken
	 * again as they show up): Fire Emblem's phase banner */
	bool clears;
	/* hud.overMap: drawn as wide as the map picture (scaled up by its
	 * width over the game screen's), at y (Advance Wars 2's conversations) */
	bool wide;
	/* racing moves: only while a sprite with this tile is shown (F-Zero:
	 * GP Legend's RANK, which Time Trial doesn't have); 0: always */
	int ifTile;
	/* racing moves: the piece goes under whatever stays in its corner:
	 * the HUD pixels above its box, within its columns, outside the
	 * other moving pieces' boxes; its left edge at their leftmost, its
	 * top `under` rows below their lowest (F-Zero: GP Legend's LAST under
	 * SPARE MACHINE or BEST TIME); with none there, by how / vhow */
	int under;
	/* hud.moves: also while the `layout` probes don't match and on the
	 * other layer (alt.rows too): a piece that always goes (Pokemon Mystery
	 * Dungeon's black left edge back onto the game screen, its status
	 * line centred) */
	bool always;
	/* with always: but not while the `layout` probes match (Pokemon Mystery Dungeon's map under its message box) */
	bool plain;
	/* The piece drawn this many second-screen pixels to each of its own (0 or 1: its own size; 2: twice
	 * as big), placed by how / vhow as it is then (its right edge at x for 'R', or with how 'X' its box's own left
	 * edge there, so a part that comes and goes at its left doesn't shift it); on the second screen
	 * only, not with toGame (Max Payne's HUD, MP-3: an exception) */
	int scale;
	/* With toGame: a copy, not a move. Its box's pixels are laid on the game picture at the new place (how / vhow) and
	 * stay where they are too. It owns nothing, so list it after the moves that own its box (Digimon Racing: a bit of
	 * the frame's own plain edge over a notch the game cuts in it, by its LAP pipe) */
	bool copy;
	/* The piece laid out on the HUD's canvas, twice the GBA's resolution (GEN-29): canvas pixels to each of its own
	 * (3: 1 1/2 times its size, 4: twice, 2: its own); 0: placed on GBA pixels, as above. x and y are the second
	 * screen's GBA pixels all the same: its lit left / right / middle by how, top / bottom / middle by vhow, or with
	 * how 'X' and vhow 'Y' its box's own left and top edge, so a figure that changes width never shifts it */
	int q;
	/* racing moves: only while a sprite like this is shown (Mario Pinball Land's falling item); NULL: always */
	const SpriteRule* ifObj;
	/* racing moves: only while this matches (The Simpsons: Road Rage's GAME OVER, drawn across the passenger's place) */
	const MemProbe* ifMem;
	/* with q: drawn only while a sprite like this is shown, and nowhere else either (Dragon Ball: Advanced Adventure's
	 * fights: a piece still sliding in from the edge of the screen would be cut off in the middle of it); NULL: always */
	const SpriteRule* with;
	int most; /* with q: smaller (3, then 2) if it would be wider than this many GBA pixels; 0: never */
	int ox, oy; /* with q: and this many canvas pixels (half a GBA pixel each) further */
	/* With q: in this room of the second screen instead, as large as fits there of 4, 3 and 2 canvas pixels, centred
	 * on the screen's middle and kept inside; its size is the most it has been since the place (hud.still) changed
	 * (Pokemon Mystery Dungeon's floor map, PMD-2) */
	struct { int x0, y0, x1, y1; } fit;
	/* racing moves: only while no sprite with this tile is shown (Mario vs. Donkey Kong's row of Mini-Marios where there's
	 * no Donkey Kong to face it: MVDK-2); 0: always */
	int noTile;
	/* Placed by the widest it has been, till it has been narrower for this many frames: a part of it that blinks doesn't
	 * shift it (Ninja Five-O's RESCUE, NFO-2). One piece at most; 0: as it is each frame */
	int steady;
	/* not drawn as a place begins: from a wipe closed all the way (GEN-30), or the HUD's other layer, till it's been gone for
	 * half a second (Super Mario Advance 4's card boxes, up for the first two seconds of a level: SM4-3) */
	bool notFirst;
	/* With q and vhow 'Y': the game slides its HUD off the top, and this piece is further down here, where that would cut it
	 * off in the middle of the screen: as it last was at rest, it goes all the way up instead, off the top once the sprite
	 * with this tile (palette 0, priority 0; at row y at rest) has gone `over` rows up, and back likewise (Shantae Advance's
	 * gems, SAR-5). One piece at most. over 0: none */
	struct { int tile, y, over; } rise;
	/* With q: the piece's border turned round, left for right, its words as they are: the border's colour (0xRRGGBB; 0:
	 * off), the inside black. For a box that opens at one edge of the screen, taken to the other (Need for Speed:
	 * Underground 2's times, NSU2-4) */
	uint32_t turn;
} HudMove;

/* A backdrop of the game's own behind the HUD (GEN-29), held still: taken once the place has faded in, again when the
 * place changes, kept through pauses and in saved states; black before the first */
typedef struct {
	/* the BG layers it's made of, as the game stacks them, no sprites */
	unsigned layers;
	/* these as well, where they're behind those: they don't tell the place (Super Mario Advance 4's plain sky) */
	unsigned back;
	/* less these while `offIf` matches (Sonic Advance 3: a hub's BG0 is its message boxes, an act's is scenery) */
	unsigned off;
	MemProbe offIf;
	/* or the game screen itself, sprites and all, but for the HUD's and `hide` (`layers` then only tell the place) */
	bool frame;
	SpriteRule hide[4];
	/* with frame: while a sprite like this shows, the sprites and the backdrop colour alone, no BG layer, and this part
	 * of it (V-Rally 3: a race under a gate, which is painted with the track) */
	SpriteRule bare;
	struct { int x0, y0, x1, y1; } bareFrom;
	/* rows 0 to overRows - 1 have these layers over it (the F-Zero games: the sky over the ground plane) */
	unsigned over;
	int overRows;
	/* the part of it used, scaled smoothly to cover the screen, centred (none: all of it, pixel for pixel);
	 * `tile`: repeated over the screen at its own size instead */
	struct { int x0, y0, x1, y1; } from;
	bool tile;
	/* ... or the brightest block w x h of it, repeated over the screen (Car Battler Joe: the arena's sand, not its cliffs
	 * nor its floor); with x and y, a cell of a grid instead, the one at x, y the ground you stand on: of the cells in
	 * its shades, the plainest (Pokemon Mystery Dungeon: the floor, not its edges nor the walls) */
	struct { int w, h, x, y; } block;
	/* its brightness, per cent, and whether it's in grey */
	int dim;
	bool grey;
	/* where its layers draw nothing (a sprite of the scene stands there): filled from either side of the row, not black */
	bool fill;
	/* ... or the game's own backdrop colour there, as it's written line by line (palette 0: Super Mario Advance 2's sky) */
	bool sky;
	/* rows its layers leave empty at the top or bottom are cut off, and the rest scaled to cover the screen (Densetsu no
	 * Stafy 3: the deep sea of a room with a sky above it) */
	bool crop;
	/* not taken unless it reaches all the way across: a bit of moving ground isn't scenery (Super Mario Advance 2's caves) */
	bool wide;
	/* ... then these layers instead, below the HUD's own rows (hud.rows), when they have anything (Super Mario Advance 2's
	 * Donut Plains 2: its rocks are on the status bar's layer); where its own are switched off, only while there's no
	 * backdrop yet, till a place that has them (Ninja Five-O's rooms with no far scenery) */
	unsigned orLayers;
	/* its brightness where less than half of it is anything but black (a cave's rocks), per cent; 0: dim */
	int dimDark;
	/* taken only while these match (none: once the HUD is up) */
	MemProbe when[2];
	/* while this matches, the place's layers aren't scenery (Super Mario Advance 2's levels with ground there): `orLayers`
	 * at once where they're behind everything (priority 3), else the sky's colour alone (`sky`), and black where that is;
	 * never the last place's */
	MemProbe noneIf[1];
	/* the place: other values here are another place (none: told by the tiles of its lowest layer, looked at when the
	 * HUD comes back or the game screen has been blank) */
	MemProbe place[2];
	/* the logo's own title screen instead (LogoSpec.back: Max Payne) */
	bool title;
	/* taken anew each time the HUD comes back over the logo (a race: its course's, never the last one's), and only
	 * while the HUD has something drawn (hud.emptyIsOff: a course's fly-in uses the race's registers) */
	bool anew;
	/* the first take with no fade on is the one, wherever the view goes after; and with hud.fadeWhole it's up before the
	 * game's fade in is over (Dragon Ball: Advanced Adventure's fights, DBA-13) */
	bool once;
	/* the game has places in almost one shade (Super Mario Advance's sky, near white all over): the game screen counts as
	 * blank only when it's one colour */
	bool pale;
	/* the game darkens its layers in a band behind its words (BLDCNT inside a window): the takes leave its blending out, and
	 * the backdrop isn't darkened with it (Super Street Fighter II's ROUND and FIGHT, SSF-3) */
	bool plain;
} HudStill;

/* While it's on, the BG layers in bgMask (the lowest with nothing drawn inside `empty`, and those above it), taken
 * while `take` matches, wherever the game screen draws nothing, black till taken (emu_hud_game_backdrop) (WarioWare,
 * Inc.: the microgames' frame behind the call-outs, which the game draws only towards an in-between's end) */
typedef struct {
	MemProbe take[3];
	unsigned bgMask;
	struct { int x0, y0, x1, y1; } empty, liftTo;
	/* game screen sprites like `which`, centred in liftTo, as big as fits (`scale` at most) */
	struct { SpriteRule which; int scale; } lift[5];
	/* and, while a box's `when` probes match and a sprite like one of its `with` shows (if any), that box of the
	 * second screen's picture (pixels with under `minColour` channel spread left out), `scale` times as big, centred
	 * in liftTo; the first that matches, not while a lift sprite is up (WarioWare, Inc.: the reacting faces) */
	struct { int x0, y0, x1, y1, scale, minColour; MemProbe when[4]; SpriteRule with[2]; } hudBox[4];
	/* while `when` matches: instead, the lowest layer's own tiles (on or not), bank 0 in the colours at
	 * `pal`, blending over `frames` as they change, and kept so through the game's fades to `fade`
	 * (WarioWare, Inc.: Dr. Crygor's frame, which the game fades all into its in-between's cyan) */
	struct { MemProbe when[2]; uint32_t pal; int frames; uint16_t fade; } tint;
} HudGameBack;

/* Bytes written into the ROM when the game starts, if the ROM holds `orig`
 * there (NULL: the ROM's 0xFF padding), so another revision is left alone. */
typedef struct {
	uint32_t addr; /* 0 terminates the list */
	int len;
	const uint8_t* orig;
	const uint8_t* bytes;
} RomPatch;

/* A logo's recipe: at most this many button steps from power-on (32 since Yoshi Topsy-Turvy, whose
 * Europe release asks for twelve presses before its title: a language, a warning, a tilt calibration) */
#define LOGO_STEPS 32

typedef struct LogoRecolor {
	uint32_t from, to;
	int y0, y1;
	bool edge;
} LogoRecolor;

/* How a title screen's logo is pulled out of the running game (MapProfile.logo). */
#define STRAY_COLOURS 12 /* logo.stray.colour's */
typedef struct {
	int wait, wait2, layer, maxY;
	unsigned layers; /* instead of layer: several BG layers (bit i: BG i) */
	int objMaxY; /* with layers: sprites only above this row (0: all rows); below it, the BG layers alone */
	int lowFrom; unsigned lowLayers; /* with layers: from this row down, only these layers (0: no change) */
	bool pressStart, blackIsClear;
	bool pureBlack; /* with blackIsClear: only 000000 is clear, not the near-blacks: the logo's own darkest shades
	                 * (Castlevania: Circle of the Moon in Japan, 001010) */
	int fillHoles; /* clear holes of up to this many pixels inside the logo, which show the title's background through its
	                * lettering, solid in the mean colour round them (MFM-5). 0: none */
	int innerBlack; /* clear areas of this many pixels or more, closed in by the logo, are solid where the title
	                 * screen shows them black (Crash Bandicoot 2's sign; 1: every one); 0: they stay clear, as
	                 * the holes in most games' letters should */
	bool lightEdgeClear; /* light background around the logo, reached from the edges, is clear */
	bool clearBlack; /* the clear pixels stored black, not the layer's backdrop colour (Max Payne's magenta,
	                  * which showed round the lettering wherever the logo is drawn smoothly scaled: MP-1) */
	/* pixels of these colours (0xRRGGBB) reached from outside the logo
	 * or the picture's edges through others of them are clear, then
	 * any left with at most one neighbour: the background showing at
	 * the lettering's dithered or translucent edge (Mario & Luigi's
	 * sky, its shadow's specks), or a layer's own background
	 * (Battle Network Rockman EXE's blue) */
	uint32_t edgeClear[8];
	bool edgeClearAll;  /* with edgeClear: its colours cleared wherever they are, inside closed shapes too (the banner's
	                     * red in Pac-Man Collection's O and P counters, PMC-1) */
	bool cyanEdgeClear; /* with edgeClear's flood: any teal to cyan pixel too (green and blue well over red:
	                     * the water round Spyro: Attack of the Rhynocs' scroll, many shades: AR-1) */
	/* a drop shadow of this colour (0xRRGGBB; either of a game's two
	 * colour sets) stays only below and right of the lettering:
	 * where there's lettering (or shadow kept) up to shadowReach rows
	 * above it, as far left as that; the rest of it (a rim of that
	 * colour along the lettering's upper and left sides, which the
	 * title's light background hides) is clear (Super Mario Bros. 3) */
	uint32_t shadow[2];
	int shadowReach;
	int minY, minX, maxX; /* with maxY: only this box (maxX 0: the whole width); a frame
	                       * round the logo left out (Super Mario World's) */
	/* boxes (inclusive) left out of the logo: a TM close beside its lettering */
	struct { int x0, y0, x1, y1; } holes[2];
	MacroStep steps[LOGO_STEPS]; /* instead of wait/pressStart: button steps from power-on */
	/* sprites left out of the logo's render (Duel Masters: Kaijudo
	 * Showdown's translucent light rays, black on their own, cross the
	 * subtitle), an emu_hide_sprites list; empty: none */
	SpriteRule hide[2];
	int rev; /* bump when extraction changes, so cached logos are made again */
	/* a line px pixels wide round the finished logo, inside its closed shapes too, for black lettering that
	 * can't be seen on the idle screen's grey or black: in colour[0] (0xRRGGBB), or, with colour[1] as well, in
	 * whichever of the two is nearest on the title screen (M12-1, WWT-1, TGR-1). 0: none */
	struct { int px; uint32_t colour[2]; } rim;
	/* stray light pixels outside the logo's own dark outline, where the art was softened for the title's background:
	 * edge pixels lighter than `dark` (0-255; 0: off) that touch a pixel that isn't, `depth` times over (0: 2), made as
	 * see-through as they're mixed: the outline's colour at the mix's strength, so the edge is soft on any background
	 * (logo.c stray_soften). `colour`: fringe colours of the game's own, whatever they touch, first; the first `drop` of
	 * them are cleared (a line in one flat colour, no mix). `inside`: in the logo's closed shapes too, not only round it */
	struct { int dark, depth, drop; bool inside; uint32_t colour[STRAY_COLOURS]; } stray;
	int zoom; /* 2 or more: the logo drawn that many times its size, every pixel a whole block (CNS-1); 0: its own size */
	/* The logo is painted into the whole title picture: render every
	 * layer and keep the pixels inside this mask (THPS2). */
	const LogoMask* mask;
	/* With mask: the game's own logo, but in other colours than its title's (The Simpsons: Road Rage draws the whole one only
	 * in the pinks of its options menu): each colour of it given the title's (SRR-1). The first that fits counts: 0xRRGGBB, in
	 * rows y0-y1 (0, 0: any); `edge`: only within two pixels of the mask's outside. The mask then cuts it out of `layers`
	 * instead of the whole picture. Ends at from == to */
	const LogoRecolor* recolor;
	/* Bytes written into the ROM of the copy the logo is taken from
	 * (never the game played), if it holds `orig` there: Golden Sun:
	 * The Lost Age shows its title only with a save, so its save check
	 * answers "one" there */
	RomPatch patch[2];
	/* The title screen kept too, as a backdrop for the HUD (hud.still.title), beside the logo's file: its frame, with the
	 * layers in `under` alone where the logo (`layer`) was, in the boxes (its menu) and in the rows above `top` (a black
	 * band of the game's: `below` there, the other layers over it only where they aren't black). In rows up to `shade`
	 * those pixels are darkened to pct per cent, as a sprite over the whole picture does there (Max Payne, MP-3).
	 * under 0: none */
	struct {
		unsigned under, below;
		int menu; /* `under` alone this many frames after START at the title instead: the menu there is the title's own
		           * picture without its lettering (Ecks vs. Sever, EVS-3). 0: the title, as above */
		int top, shade, pct;
		struct { int x0, y0, x1, y1; } box[2];
	} back;
} LogoSpec;

/* A romhack's own logo recipe, by its ROM's CRC32 (the Pokémon games:
 * every hack has its own title screen, reached its own way) */
typedef struct {
	uint32_t crc;
	const char* name;
	LogoSpec logo;
} LogoFor;

/* (GB-18, gbTwin.live) The other screen drawn live by the game's own routines and no more: each frame the copy takes the
 * game's work RAM and runs, with no time passing, the routine that moves the screen's things and the one that lists its
 * sprites, then draws the screen from its own video memory. The game's load of a screen as it goes across is run with no
 * time passing too (EmuGbHook), so nothing stops. */
typedef struct GbLive {
	EmuGbAt cross;         /* the game's routine that goes to the other screen */
	uint8_t crossIs[8];    /* its first bytes: a ROM without them there gets no such view */
	EmuGbAt crossSkip[4];  /* what in it waits on the screen or the clock */
	bool (*armed)(Emu* game); /* the coming frame may go across */
	EmuGbAt move, sprites, load; /* on the copy: the things' routine, the sprites', the screen's whole load */
	EmuGbAt clock;         /* a clock drawn first of the sprites on whichever screen the game is on: it is the top screen's alone */
	uint16_t clockOn;      /* not 0 while there is one */
	int clockN;            /* its sprites */
	EmuGbAt keys;          /* on the copy of the bottom screen: what the buttons move there, which the game leaves alone from the top one */
	struct { uint16_t from, to; } keysAt; /* its state: the copy's own then, given to the game as it comes to that screen */
	uint8_t panel;         /* the bar's row above which it is a panel (a menu, a count) and the game stands still for it: the copy too */
	uint16_t bank;         /* where the game keeps the number of the ROM bank it has in */
	uint16_t list, listN;  /* the sprites' list (0xA0 bytes) and its length */
	uint16_t lcdc, lcdcMask; /* the game's LCDC for its next frame, and what of it the bar's rows turn over bit 4 of */
	struct { uint16_t from, to; } own[20];  /* work RAM that is each screen's own: the copy's stays (to: past the end) */
	struct { uint16_t from, to; } game[10]; /* and the game's alone: what the copy makes of it is dropped each frame. The rest is the copy's until the game changes it */
	uint16_t none[20];     /* pairs of bytes, 0 for the move routine: what the ball touched */
	uint16_t moreNone;     /* one byte more */
	struct { uint16_t from, to; } ball; /* what a change of asks for no new load */
	uint16_t queue[2];     /* the graphics queue's next and last: made the same, empty */
	uint16_t drawOnly;     /* a byte place may change to draw with, put back after */
	void (*place)(Emu* copy, bool draw); /* the copy's work RAM, just taken from the game, put on its screen */
} GbLive;

enum { SNAP_NOTHING, SNAP_TAKE, SNAP_SHOW, SNAP_DROP }; /* snap.step */
/* GEN-38: a first-person shooter played with two sticks. What the game takes each thing for right now, filled by the
 * profile from the game's own settings (its control sets move them about), GBA keys: */
enum { FPS_NOT, FPS_PLAY, FPS_AIM, FPS_MAP }; /* not in play (menus: the player's own buttons); playing; the D-pad aims
                                               * (a scope, swimming, space); its own map open (nothing sidesteps) */
#define FPS_TAP 0x8000u   /* one short press, however long the button is held (a combination that changes weapon) */
#define FPS_ALONE 0x4000u /* the game reads it together with the directions: they're let go meanwhile */
typedef struct {
	uint16_t up, down, left, right; /* forward, back, turn; FPS_AIM: the right stick, all four ways */
	uint16_t strafeL, strafeR;
	uint16_t run;              /* held with the left stick pushed most of the way */
	uint16_t aimUp, aimDown;   /* FPS_AIM: the left stick up and down (zoom, thrust) */
	uint16_t fire, l1;         /* R1 (and R2, where it's no hotkey), L1 (and L2) */
	bool l1Aims;               /* the D-pad aims while l1 is held */
	uint16_t bottom, leftBtn, top, rightBtn; /* the face buttons by place */
	uint16_t select;
} FpsKeys;

/* A word changed while a game runs: only where `orig` is there. The list ends with addr 0 */
typedef struct {
	uint32_t addr, orig, word;
} GamePatch;
typedef GamePatch AbovePatch;

typedef struct MapProfile {
	const char* codes[4]; /* 4-char game codes this profile handles */
	/* A Game Boy / Game Boy Color game's (GB-15, docs/GAME-BOY.md): beside each of its codes (the app's
	 * own, "c..." / "g...") the id of the header it is made from (tools/gb_code.py), so a ROM whose
	 * header comes to the same code but isn't this game gets another code (emu_rom_code). */
	uint32_t gbId[4];
	const char* title;
	const char* listName; /* name in the game list instead of the file name */

	MacroStep open[8]; /* button sequence that brings up the map */
	/* Another sequence used instead when every openAltIf probe matches as
	 * the capture starts (Super Mario Advance 4's World-e: on a level's
	 * spot its info box takes no L; B twice, back to the map, first) */
	MemProbe openAltIf[2];
	MacroStep openAlt[8];
	/* A byte written on the hidden copy before `open` (Kirby & The Amazing
	 * Mirror: the pause menu's page, kept by the game from its last use) */
	struct { uint32_t addr; uint8_t value; } openPoke;
	/* Optional second step: once the map is up (mem probes), if open2If
	 * matches, wait open2Delay frames and press open2 (A Link to the Past:
	 * L again on the world map zooms out to the whole world). */
	MemProbe open2If[2];
	int open2Delay;
	MacroStep open2[4];
	/* Two pages of the game's pause screen (Fusion's map and Status): paused on one,
	 * toB / toA reaches the other, which the second screen shows (MF-6) */
	MemProbe pageA[2], pageB[2];
	MacroStep toB[2], toA[2];
	/* sprites the game draws every other frame (Fusion's TARGET plate on the map, MF-8): the capture's
	 * frames are taken on the frames with more sprites up, so they're always there (animStep even) */
	bool flicker;
	/* the second page's own tidy-ups: its layers left out (Zero Mission's item help text, BG0), and
	 * rects taken from the last map instead (the top bar, whose keys and plates differ: MZM-6) */
	unsigned pageBHideLayers;
	int pageBWait; /* frames the second page is left once it's up, before it's taken (Zero Mission's lines drawing in, MZM-6) */
	struct { int x0, y0, x1, y1; } pageBFromMap[3];
	int settleMax;     /* frames to wait after the macro for the map to settle */
	int openWithin;    /* give up if the memory probes don't match within this many frames (0 = settleMax) */
	int openTries;     /* with openWithin: press `open` again this many times in all before giving
	                    * up (0, 1: once): a game that ignores it for a while (Super Mario
	                    * Advance 2 just after Mario reaches a level) */
	/* Dim the last map while the map can't be brought up (A Link to the
	 * Past: L does nothing indoors without a dungeon map). Other games keep
	 * the last map at full brightness: their captures also fail briefly
	 * during room transitions. */
	bool dimWhenUnavailable;
	/* No map yet: the game is listed and the second screen shows its logo,
	 * but nothing is captured. */
	bool logoOnly;
	/* The game on the second screen and the second screen's picture on the first: the player's swap turned round while
	 * the profile is up (Pac-Mania: its maze above Pac-Man on the top screen, the game on the bottom, PMC-8) */
	bool gameBelow;
	/* The emulated CPU's speed in percent (0 or 100: a GBA's own), for a game held back by its
	 * CPU, used while the player's cpu_boost setting (Speed and sound > Faster CPU, per game, off
	 * by default) is on: each instruction counts 100 / cpuSpeed of its cycles, so more of them fit
	 * in a frame (cpu-speed.patch in third_party/mgba-patches; emu.c emu_set_cpu_speed, from
	 * second.c second_cpu_speed_apply). Only for games tested with it; the row is greyed out in the
	 * others. Grand Theft Auto Advance: 150 (GTA-8). */
	int cpuSpeed;
	/* The game is played by turning the console (a cartridge gyro: WarioWare: Twisted!): the
	 * device's gyro goes to the game, and the touchscreen can stand in for it as a dial, the
	 * second screen showing the game's menu wheel turning with it (src/ww_twisted.inc). */
	bool gyroDial;
	/* The game is played by tilting the console (a cartridge tilt sensor: Yoshi Topsy-Turvy): as gyroDial's
	 * modes (src/ww_twisted.inc), but the game is given the console's angle as the pull of gravity; Tilt mode
	 * takes the angle from the left stick (R a flick), Touch mode from the dial; the second screen is the logo
	 * on white, turned to that angle, in both (YTT-2 to YTT-8) */
	bool tiltDial;
	/* Logo-only games: screens worth copying to the second screen (Tony
	 * Hawk's goal sheets). When `show` matches (at least showMin probes, for
	 * `stable` frames) the game screen is copied there and stays through play,
	 * pauses and loading; it goes back to the logo when one of the `revert`
	 * screens (menus) matches. Probe colours within `tol` per channel. */
	struct {
		Probe show[8];
		int showMin;
		Probe revert[2][8];
		int revertMin[2];
		int stable, tol;
		/* sprites left out of the copy (the frame is rendered again
		 * without them): THPS2's CAREER / CASH counters and button prompts */
		SpriteRule hide[4];
		/* instead of show and revert (showMin 1 all the same): what to do with the screen, asked every frame (shown: the
		 * copy is up). SNAP_TAKE keeps the screen as it is now, unseen, unless it's all one colour, and the logo is back;
		 * SNAP_SHOW puts the one kept on the second screen; SNAP_DROP brings the logo back, the copy kept in case it's
		 * wanted again; SNAP_NOTHING leaves things as they are. live NULL: a game starts, forget what was kept
		 * (Rhythm Tengoku's title cards, RTG-2) */
		int (*step)(Emu* live, bool shown);
	} snap;
	/* Logo-only games: a pinball table twice as tall over both screens
	 * (Pokemon Pinball). While every `on` probe matches, the two screens
	 * show 320 rows of the table from row v = min(the game's scroll,
	 * rows - 320): the top screen the game as it is while v is its scroll,
	 * else a copy of the game held at row rows - 320; the bottom screen a
	 * second copy held at v + 160. The copies run in step with the game (the
	 * same keys every frame; game.c twin_*, update_tall). The BG layers in
	 * hudBg (the score bar) go to the bottom screen's bottom (from row
	 * hudRow). */
	struct {
		MemProbe on[3];
		/* frames `on` must fail in a row before the table counts as gone (Hardcore
		 * Pinball: its in-table flag drops for a frame or two now and then in play) */
		int onHold;
		unsigned hudBg;
		int rows;   /* the table's height */
		int hudRow; /* the score bar's first row */
		/* state: the word holding the game's state pointer; cam / camRow:
		 * offsets there of the camera (24.8 fixed point) and its row; nop:
		 * the camera's stores in the copy's code (made no-ops); bound: the
		 * game's lowest camera target, boundFrom on the tables the copy
		 * knows; ball: offset of the ball's pointer (x, y words at
		 * +0x34, +0x38 there), compared to keep them in step; oam: the
		 * game's shadow sprite table (what the next frame's sprites are
		 * copied from); view: the shadow of BG viewBg's VOFS (the table rows
		 * the next frame shows, from its top line), the register being this
		 * frame's: the camera's row plus the screen shake and offsets of
		 * the game's own (pans: they depend on where the camera is, so a
		 * copy's can differ from the game's); shake: the screen shake (a
		 * signed byte, S offset), which a copy adds alike to its camera's
		 * row; idle: the copies only run while these match (no sweep of the
		 * table going on) */
		struct {
			uint32_t state;
			uint16_t cam, camRow;
			uint32_t nop[4];
			/* another dump of the release whose code sits elsewhere (by CRC32):
			 * its camera stores in place of nop's (Pokémon Pinball's Japanese Rev 1) */
			struct { uint32_t crc; uint32_t nop[4]; } rev;
			uint32_t bound;
			uint16_t boundFrom;
			uint16_t ball;
			uint32_t oam;
			uint32_t view;
			int viewBg;
			uint16_t shake;
			/* a message box up: more than min entries of the tile map at
			 * map, rows row0 to row0 + rows - 1 (30 columns), not tile
			 * blank (game.c update_tall, PP-11) */
			struct { uint32_t map; int row0, rows; uint16_t blank; int min; } msg;
			MemProbe idle[2];
			/* Putting the copy's camera anywhere at once (game.c twin_jump):
			 * the game eases its scroll toward the camera (at most 8 rows a
			 * frame) and streams one tile row a frame of the table's tiles
			 * into a ring as the scroll moves. Everything that tracks the
			 * scroll is set to the camera's row, and the ring filled as if it
			 * had scrolled there. ring: the ring's VRAM address, slots of 1 KB
			 * (one tile row; table tile row R in slot (R + slotOff) % slots);
			 * src: the table's tiles, all of them (rows 0..split-1 from src[0],
			 * the rest from src[1], 1 KB a row), tileRows of them; last: S
			 * offset of the tile row the ring was last streamed for (the rows
			 * from it to it + slots - 1 are in the ring); scroll: S offsets,
			 * scrollAt: addresses, of copies of the scroll's row (0: none);
			 * scrollVofs: the BGs whose VOFS registers it is; plus16: an
			 * address whose low half holds the row + 16 (plus16Base added: the
			 * low half of the table pointer there, in Pokémon Pinball's European
			 * ROM, where the table isn't at the USA one's address) */
			struct {
				uint32_t ring;
				int slots, slotOff;
				uint32_t src[2];
				int split, tileRows;
				uint16_t last;
				uint16_t scroll[4];
				uint32_t scrollAt[3];
				unsigned scrollVofs;
				uint32_t plus16;
				uint16_t plus16Base;
			} jump;
			/* Instead of state/cam/jump (Sonic Pinball Party): the camera is a
			 * row at `cam` (absolute; view = its row - camOff + the shake, a
			 * signed half at shakeAt), the table's height a half at rowsAt
			 * (its visible rows: top to height - bottomLess). A copy can't be
			 * put anywhere at once: it walks its camera there (8 rows a
			 * frame) and, every frame it's taken from the game again, keeps
			 * its own BG tiles (VRAM ringLo..ringHi), its own copies of the
			 * vars below (the ring's counters, the scroll's shadows) and its
			 * own entries for the ring in the game's queue of copies made at
			 * the next vblank (count byte at qCount, 12-byte entries of
			 * destination, source, size at qEntries) */
			struct {
				uint32_t cam;
				bool cam32; /* cam is a signed 32-bit word (Pinball Challenge Deluxe's 0x020029C8) */
				uint32_t camPtr; /* if set, cam is an offset added to *(u32*)camPtr (Ottifanten Pinball's 0x0300770C) */
				int camShift; /* left-shift applied when writing cam (Ottifanten Pinball's 8.8 fixed point) */
				bool wholeScreens; /* never slice the game's 160-row view across the middle of both screens */
				/* the bottom copy aimed at the view's next row by its last move, for a camera
				 * that moves at a steady speed (Hardcore Pinball, Ottifanten Pinball); one that
				 * eases in and out (Pac-Man Pinball Advance) overshoots */
				bool aimAhead;
				/* the game's picture shows its camera of this many frames before (a page-flipped bitmap:
				 * Hardcore Pinball, 1; scroll registers written a frame after the camera, then a frame late
				 * on the screen: The Pinball of the Dead, 2): the view, and the bottom copy's row, are that camera's */
				int viewLag;
				/* BG0 is the ring (rows by layout, slot (row + restore.slotOff) mod layout.slots), and on a frame its map
				 * shows a row behind the scroll (The Pinball of the Dead launching the ball, 8 rows a frame) the game's
				 * picture is left out while the copies cover both screens, and the bottom screen follows its table
				 * while it's the top screen (needs the HUD split on: the map as the frame's first line drew it) */
				bool ringBehind;
				/* only sprites with a first tile in this range count as fixed to the screen: Hardcore
				 * Pinball's words and score, whose paused table's flippers and ball stand still too */
				int bannerTiles[2];
				bool bannerAll; /* every sprite in bannerTiles is one of the screen's words, found or not (The Pinball of the Dead's flying letters) */
				/* the bottom copy aimed gameFrom - 1 rows higher, so its rows under its own score bar (stale tiles)
				 * fall above the bottom screen; the top copy covers the bottom screen's last rows while the game
				 * is the top screen; a row no picture has comes from where it was last drawn (Pinball Challenge Deluxe) */
				bool aimBelowBar;
				/* the game's sprites from row hudUpFrom down with a first tile in hudUpTiles
				 * (its HUD at the bottom of its screen) are drawn at the top of the top screen
				 * from row hudUpTo instead, and left out of the table: Ottifanten Pinball's
				 * balls and score */
				int hudUpFrom, hudUpTo;
				int hudUpTiles[2]; /* the HUD's sprites' first tiles, lowest and highest */
				int camOff;
				uint32_t rowsAt;
				int rowsAlt; /* alternate table height when rowsAltOn matches (Pac-Man Pinball Advance's Haunted Board) */
				MemProbe rowsAltOn;
				int top, bottomLess;
				uint32_t shakeAt;
				bool shakeByte; /* shakeAt is a signed byte (The Pinball of the Dead's 0x02002355) instead of a half */
				bool viewNoShake; /* the view (tall.live.view) is the camera without the shake: The Pinball of the Dead's */
				uint32_t ringLo, ringHi;
				/* sprite tiles (VRAM offsets) each copy keeps from its own last frame: a game that animates
				 * sprites by rewriting their tiles poses those near a copy's camera its own way (The Pinball
				 * of the Dead's zombies, one a frame in turn: taken from the game, they flicked to that pose) */
				uint32_t objLo, objHi;
				/* a table of the ring's layout the game keeps in its camera code, which the copies skip: row r of
				 * cols entries, entry c the tile ((slot + r) mod slots) * cols + c, slot the halfword at slotAt. Each
				 * copy's is written from its own slot (The Pinball of the Dead's head, redrawn as it lunges, reads it) */
				struct { uint32_t addr, slotAt; int rows, cols, slots, bg; } layout; /* (bg: the table's layer, its map) */
				/* a still copy whose tile ring takes a burst of writes (a fixture the game redraws in its table
				 * layer and never wipes, its camera's rows streaming in fresh doing that: The Pinball of the
				 * Dead's head lunging, Movement's sliding box) is taken from the game again this many frames
				 * after the last one, and streams its rows fresh on its walk back, its last picture kept meanwhile */
				int refreshAfter;
				/* with pauseKeep: while a plain probe matches and no live frame has been kept yet (a table's
				 * first skill shot), the copies' table rows are rewritten from the ROM (row R's size bytes from
				 * the pointer at baseAt plus R * stride, into ring slot (R + slotOff) % slots, the bytes past size over
				 * its first tile) and one frame is composed live to keep: The Pinball of the Dead's skill shot alley
				 * overwrites ring slots */
				struct { uint32_t baseAt; int stride, size, slots, slotOff, rows; } restore;
				struct { uint32_t addr; int n; } vars[4];
				/* the view's sideways scroll shadows (16-bit): the game's, read
				 * before its frame, are put into each copy before the frame it
				 * shows, with BG0's and BG1's HOFS registers, so a copy never
				 * pans sideways on its own (none in vars: the copy's own last
				 * ones aren't carried) */
				uint32_t hofs[4];
				uint32_t qCount, qEntries;
				/* while this matches (in the game: Sonic Pinball Party's
				 * stage intro and opening sweep), the game moves its sprites
				 * with the view instead of placing them afresh, so its own
				 * picture lacks those coming into view: the copies' pictures
				 * (whose `patch` places their own sprites then) are used
				 * before the game's, until two frames after */
				MemProbe sweep;
				/* halfwords written over the copies' code (with nop) */
				struct { uint32_t addr; uint16_t v; } patch[16];
				/* (Muppet Pinball Mayhem) viewOff: `view` holds the view's
				 * row plus this (its BG VOFS is set from it at the vblank);
				 * gameFrom: the first line of the game's own picture with
				 * table rows (the lines above it show only the score bar's
				 * layers: the copies draw those rows); no rowsAt: the
				 * table's height is `rows`. The queue of copies at the next
				 * vblank as a ring: its start index a word at qIndex (slot
				 * (start + i) % qSlots), qWide: the count a word, entries
				 * qStride bytes (default 12) with the destination at
				 * qDst, the size in bytes at qSize (defaults 0 and 8) */
				int viewOff, gameFrom;
				/* while any of these matches (Muppet Pinball Mayhem paused:
				 * its menu of sprites over the table; its game over: the
				 * scroll to the top, the curtains), the game as it is and the
				 * logo on the second screen; the copies go on running, so
				 * they're at their rows again at once after */
				MemProbe plain[3];
				/* the copies keep all their sprites (none of the game's are
				 * fixed to the screen outside `plain`; its sprites are written
				 * in the vblank from its objects, so the lists twin_hide
				 * compares are a frame old) */
				bool keepObj;
				/* a dimmed screen (the game fading out, Muppet Pinball
				 * Mayhem's at the end of a game) stays on both screens, the
				 * copies dimmed alike, not the game's screen on the bottom
				 * one (PP-11's) */
				bool keepDim;
				/* while a plain probe matches (paused), both screens keep the table as the last live frame
				 * showed it, the HUD split's layers (its pause menu among them) laid over it each frame:
				 * the copies can't be held while the game's camera code is paused (Pac-Man Pinball Advance) */
				bool pauseKeep;
				/* the HUD split's layers are hudAltBg while hudAltOn matches (The Pinball of the Dead's tally
				 * as a ball ends: its numbers on BG1, the table's layer the rest of the time) */
				MemProbe hudAltOn;
				unsigned hudAltBg;
				/* its sprites fixed to the screen off the HUD (Ottifanten's !TILT!, GAME OVER) laid as PP-10's
				 * banners, on the top screen as SPP-4's */
				bool banners;
				/* while it doesn't match (in the copy, as taken from the
				 * game), the copy keeps nothing of its own: it starts again
				 * from the game's tiles (Muppet Pinball Mayhem's table being
				 * set up, its tiles not loaded yet) */
				MemProbe ready;
				/* a byte the game sets once its frame's logic is done (0 while
				 * it's still running: a long frame), so a copy taken from the
				 * game mid-frame keeps its own last complete shadow sprite
				 * table (Sonic Pinball Party's 0x03002050) */
				uint32_t frameDone;
				/* or the main loop's wait for the vblank (program counter range): a frame is done while the CPU is
				 * in it (The Pinball of the Dead, whose sprites and scroll are put out after the wait, not in the vblank) */
				uint32_t waitLo, waitHi;
				uint32_t qIndex;
				int qSlots, qStride, qDst, qSize;
				int qSrc; /* (an entry's source address, where known: 0 not) */
				int qReload; /* (an entry into the ring bigger than this, in bytes, is the table loaded afresh; default 0x400) */
				bool qOverlay; /* (one that big is a picture over part of the ring instead: a copy keeps its own rows) */
				bool qWide;
			} carry;
			/* (Mario Power Tennis) Instead of state/cam/jump and carry: a view
			 * that stands still. twins[0] is held with its view's top row (BG
			 * viewBg's VOFS) at `top`, twins[1] 160 rows below, each taken from
			 * the game every frame with its camera's vertical word `cam` (24.8,
			 * its view = camK - (cam >> 8): a y that grows upward) set for its
			 * row, the camera's store (nop) a no-op. The copies alone draw the
			 * two screens (their sprites fixed to the screen left out:
			 * twin_hide); the game's own fixed sprites are laid over the top
			 * screen where they are on its screen (the HUD split). From row
			 * `band` of the tall view down (on the bottom screen) is the
			 * profile's band (tall.band). They run while `on` and `idle`
			 * match and the game's screen isn't dimmed. */
			struct {
				uint32_t cam; int camK; int top; int band;
				/* sprites of these tiles at a copy's top or bottom edge (the
				 * game's marker of a player off its screen, which on the tall
				 * view is in sight) left out of the copies */
				uint16_t edgeLo, edgeHi;
				/* the top copy's first rows, where the game puts nothing in
				 * play: a sprite drawn starting there, or wrapping round into
				 * them from below, is a thing that far below its view (the
				 * hardware wraps sprite rows at 256), shown by the bottom copy:
				 * left out of the top copy (its window 0 cut: win0v) */
				int wrapRows;
				uint32_t win0v; /* (with wrapRows) the game's copy of WIN0V, which it writes at the vblank: window 0 covering its whole screen with every layer, cut in the top copy to below wrapRows, BG2 (effects) and sprites left out above it */
				/* (Pac-Man Collection) the camera is a halfword holding the view's row plus camAdd
				 * (in place of the 24.8 word camK - row) */
				bool camHalf;
				int camAdd;
				/* the HUD picture's rows from hudDown down (the game's bottom bar: Pac-Man's lives
				 * and fruit) are drawn at the bottom of the bottom screen, not over the top screen */
				int hudDown;
				/* the HUD picture's top hudUp rows (Pac-Man's score bar) drawn on the bottom screen from
				 * its row hudUpAt (just above the bottom bar), not over the top screen */
				int hudUp, hudUpAt;
			} fixed;
		} live;
		/* (with live.fixed) the band under the view, rows `rows` tall: px is
		 * the bottom screen's rows from live.fixed.band down (black to start
		 * with), hud the HUD split's picture of the game's screen (its fixed
		 * sprites only), clear its backdrop (0xRRGGBB). Called with game NULL
		 * (and nothing else) when the game jumped (a state loaded, a rewind, a
		 * restart: twins_jump): what it kept is another moment's, forget it */
		void (*band)(Emu* game, const uint32_t* hud, uint32_t clear, uint32_t* px, int rows);
	} tall;
	/* Logo-only games whose levels are climbs (climb.c, game.c update_climb): in a
	 * level (`on`) the game is on the bottom screen and a copy of it, its camera a
	 * screen higher, draws the level above it on the top one. `shift`: the 16.16
	 * camera rows lowered in the copy before each frame (the camera's y first, its
	 * picture used only while it's a screen above the game's). `patch`: ARM words
	 * for the copy's ROM, each only if `orig` is there, so the code that moves the
	 * camera with the player works on the real row. `layer`: each layer's table of
	 * map blocks (pointer word), x and y words (16.16) and 32x32 map in VRAM, filled
	 * for the lowered rows. */
	struct {
		MemProbe on[3];
		/* the shadow sprite table: the copy's sprites alike the game's in the same slot
		 * and place are fixed to the screen (a speech bubble) and left out */
		uint32_t oam;
		uint32_t shift[8];
		struct { uint32_t addr, orig, word; } patch[24];
		struct { uint32_t table, x, y, map; } layer[3];
	} climb;
	/* The game's own code changed, in its ROM as it's played on two screens (never in a file, a state or a battery save): only
	 * where something the HUD's move leaves behind can't be put right any other way (Duke Nukem Advance draws no view under
	 * its HUD, DNA-8). An exception each time (docs/games) */
	const GamePatch* gamePatch;
	/* A 3D game whose status bar (the bottom 32 rows of the picture it draws, hud.copyAbove) is on the second screen: its view
	 * goes to the game screen's bottom, and a copy of the game (above.c) draws the 32 rows over it, its horizon lowered by
	 * `patch` (its RAM, and its ROM: the floors' distances, the sprites). For a game that draws in mode 4 and turns pages */
	struct {
		MemProbe on[1];   /* in a level */
		MemProbe map[1];  /* the player's own map is up: that in the middle, no copy */
		MemProbe menu[1]; /* a menu is up, the game standing still: no new views, and sprites where the game has them */
		bool sprites;     /* the gun or the menus are sprites (else all of it is in the picture) */
		int seam;         /* rows of messages at the view's top, taken from the copy, which has them at the screen's */
		const AbovePatch* patch;
		uint32_t ready;   /* the byte the game sets when a view is finished, the page being turned at the next vblank: it starts the next view
		                   * right then (0: it starts it as it has turned the page) */
	} above;
	/* (GB-18, docs/GAME-BOY.md; a Game Boy game's only: gbtwin.c) The game's other screen over both
	 * screens from a copy of the game run beside it every frame: a game that flips between screens
	 * (Pokemon Pinball's table, its top and bottom halves) shows the one it isn't on from the copy.
	 * The copy is taken from the game's state after each of its frames and runs one frame, with its own
	 * VRAM and colours and the `keep` RAM from its last frame (what it drew for its screen), and each
	 * `flip` byte the game's with those bits turned over (the screen it is on). The first time, and
	 * whenever a flip byte's value changes, it is taken fresh, flipped (or sent by `enter`) and run until
	 * its flip bytes are the game's turned over and `ready` matches (at most enterFrames, default 60): the
	 * game's own code brings it to the other screen. */
	struct {
		MemProbe on[3];      /* while these match (in the game): the view over both screens */
		MemProbe gameTop[2]; /* while these match the game's own picture is the top screen's and the copy's the bottom's; else the other way round */
		struct { uint32_t addr; uint8_t bits; } flip[2];
		MemProbe ready[2];   /* (in the copy) it is on its screen: besides each flip byte being the game's turned over */
		int enterFrames;
		EmuGbRange keep[6];  /* RAM the copy keeps from its last frame */
		/* (optional) instead of the flips, what sends the copy to the other screen when it's taken fresh, as the
		 * game itself would go there (Pokemon Pinball: the ball put past the screen's edge) */
		void (*enter)(Emu* copy);
		/* (optional) the game's own step on the copy after the flips, every frame (the ball hidden and kept
		 * still...): false skips the frame */
		bool (*step)(Emu* game, Emu* copy);
		/* (optional) true while the game is between its screens (Pokemon Pinball GBC: the palettes blanked and the
		 * screen off round a new ball): both screens keep their last pictures (PPG-3) */
		bool (*hold)(Emu* game);
		const struct GbLive* live; /* (instead of the copy's own frames, or a still) */
	} gbTwin;
	/* A second button layout for games ported from four-face-button
	 * consoles (Tony Hawk's: GBA L / R stand in for two face buttons). The
	 * four-face layout puts GBA A on the top face button, B on the bottom,
	 * L on the left and R on the right. A picker on the second screen
	 * chooses it, the GBA layout, or Auto: four-face only while the player
	 * controls the character: the display is in `mode` and there are
	 * sprites at each of the `hud` positions (the in-game HUD, which menus
	 * and the pause screen don't show). */
	struct {
		bool fourFace;
		int mode;
		struct { int x, y; } hud[4];
		/* Auto, instead of mode and hud: the player is skating while these
		 * match (THPS3: the display with no menu layer) */
		MemProbe playing[2];
		/* Games ported from the SNES (Super Mario Advance 2): an "SNES"
		 * layout instead of the four-face one. Face buttons by position give
		 * these GBA keys, and both shoulders give GBA L. The game pans the
		 * camera with L toward where the player faces; the SNES panned left
		 * with L and right with R. So while a shoulder is held where `when`
		 * matches (in a level, not paused; elsewhere the GBA layout), the
		 * byte at `pan` (the way the camera pans while L is held: 1 right,
		 * 2 left) is set before each frame. */
		struct {
			uint32_t right, bottom, top, left;
			uint32_t pan;
			MemProbe when[3];
			/* (A Link to the Past) START and SELECT too: what they give where the layout applies (0: their own),
			 * and the shoulders the GBA's own L and R. `menus`: screens of the game (its item screen, its maps)
			 * where the layout applies but for the right button, which gives menuRight. With startSelect a
			 * button keeps the layout it was pressed in until it's let go, so a press that opens or ends a
			 * conversation isn't a new press of something else in it. */
			bool startSelect;
			uint32_t start, select;
			uint32_t menuRight;
			MemProbe menus[3];
		} snes;
		/* GEN-38: two sticks. The FPS_ the game is in now, *k its buttons (all 0 to start with) */
		int (*fps)(Emu* e, FpsKeys* k);
	} controls;
	/* frames between captures instead of map_interval when fewer (0: the
	 * setting's; Summon Night: Swordcraft Story, a half second) */
	int interval;
	int stableFrames;  /* consecutive "quiet" frames required */
	int maxDiff;       /* pixels allowed to change between quiet frames (blinking markers) */
	int crop_x, crop_y, crop_w, crop_h;

	/* Optional tighter crop that drops the screen's bezel and title bar
	 * (the capture's tidying, always on), and rectangles (screen coords) to cover
	 * with empty map-grid tiles, e.g. button prompts drawn over the map.
	 * gridX/gridY/gridCell give the phase and size of the background grid. */
	int tight_x, tight_y, tight_w, tight_h;
	struct { int x, y, w, h; } masks[8];
	int gridX, gridY, gridCell;
	/* (Unused: removing the Metroid scroll arrows glitched once the map grew
	 * under them, so they're left in.) Scroll arrows drawn on top of the map: inside these rects, pixels of the
	 * arrow's colours (arrowKey 1 = magenta, 2 = yellow/orange/red) are
	 * replaced with the same pixel one or two grid cells to the side. */
	struct { int x, y, w, h; } arrows[2];
	int arrowKey;
	/* Lettering to erase (the capture's tidying): inside the rect (screen
	 * coords), pixels of exactly these n colours (0xRRGGBB, n = 0 means 1; n < 0
	 * paints the whole rect in rgb[0], for text that animates) are
	 * filled in from the pixels around them (or, with flat, all set to the most
	 * common other colour in the rect), which leaves the button or plate they
	 * sit on untouched. With grid, every pixel in the rect is rebuilt from the
	 * same spot 1-3 grid cells (gridCell) above and to the sides, outside any
	 * grid rect: for prompts that also clear the map grid behind them. */
	struct { int x, y, w, h; int n; uint32_t rgb[8]; bool flat, grid; } glyphs[10];
	/* Recolouring (the capture's tidying, after glyphs): inside the rect, each
	 * colour from[i] becomes to[i] (0xRRGGBB, n pairs). */
	struct { int x, y, w, h; int n; uint32_t from[16], to[16]; } recolor[8];

	Probe probes[8];
	int minProbes;    /* how many probes must match (0 = all) */
	int tolerance;    /* per-channel colour tolerance */
	uint32_t bgColor; /* map background; >= minForeground pixels must differ from it */
	int minForeground;

	MemProbe mem[4]; /* checked on the shadow core once the map should be up */
	MemProbe live[4]; /* checked on the live core before snapshotting (gameplay) */
	/* Back on the title / file menus (all must match): forget the map and
	 * show the logo again until the next capture. */
	MemProbe menu[2];
	int menuSoon; /* ... as soon as they've held this many frames (0: looked at twice a second) */
	/* While every one of these matches, the second screen shows the logo
	 * (as with no map yet), its map picture and HUD kept for when they
	 * stop matching: Super Mario Advance 4's World-e castle hall, which
	 * has no status bar (SM4-11) */
	MemProbe logoIf[2];
	MemProbe logoIfOr[2]; /* or while every one of these matches */
	/* or once `when` has matched for `frames` frames (59.73 a second), till neither it nor `pause` has matched for `gap`
	 * frames in a row; `pause` only holds the count, and so does a shorter gap: Mother 3's scenes that the game doesn't
	 * mark, which look like a conversation (M3-10) */
	struct { MemProbe when, pause; int frames, gap; } logoLong;
	/* when they stop, the last picture at once (a pause screen closing), not the logo till a new one */
	bool logoIfLast;
	/* The place the player is in (addr, mask, size; 0: none told). Once it has been another than the map's for `placeAway`
	 * frames with no new map, the map goes and the logo comes: Buu's Fury's scenes set elsewhere (BF-4). At once where the map
	 * has gone black or white with the game screen (hud.fadeLit), and then the `menu` is looked at every frame too */
	MemProbe place;
	int placeAway;
	/* While these match (a pause), the whole second screen fades to black over a quarter of a second,
	 * whatever it shows, and back as they stop: Jet Grind Radio's and Gunstar Super Heroes' pause screens
	 * (second.c's sec.blackLevel, drawn by game.c and the libretro core) */
	MemProbe blackIf[2];
	/* blackIf to the game screen as it was when they first matched, in greys and held still, not to black (Jet Grind Radio:
	 * hud.c's shot_step; black still where there's no such picture, a state saved in the pause by an earlier version, and
	 * on the 3DS, which draws the HUD in pieces) */
	bool blackShot;
	/* blackIf to this colour (0xAABBGGRR; 0: black), over the picture alone, not the whole screen (Gunstar Super Heroes:
	 * the pause screen's blue) */
	uint32_t blackTo;
	/* The game's cuts to black, with no fade, are the second screen's too, the logo's and a captured picture's: black on the
	 * same frames (4 seconds at most), and back at once unless the game fades in (GEN-30; Tekken Advance, TK-8) */
	bool cutBlack;
	/* While these match, the second screen, whatever it shows, goes to white over whiteFrames frames (hud.still's last backdrop forgotten); white until the HUD
	 * and its backdrop (hud.still) are up, then back in 16 (Mario & Luigi: Superstar Saga: the star that wipes the field
	 * away before a battle, ML-3) */
	MemProbe whiteIf[2];
	int whiteFrames;
	/* The second screen, whatever it shows, as white as this colour of the palette, black but for the moments the game's HUD
	 * flashes, while the HUD is on (Ballistic: Ecks vs. Sever: a hit, BES-7) */
	uint32_t whiteBy;
	/* Keys the game doesn't get while every `when` probe matches, with two screens only: a button whose
	 * only job there is what the second screen already shows (Pokemon Mystery Dungeon's SELECT, the floor map) */
	struct { uint16_t keys; MemProbe when[4]; } swallow;

	/* Values that change when the player enters a new room; a change
	 * triggers an early capture. Only addr/size are used. */
	MemProbe room[4];

	/* Games whose HUD moves to the second screen (Mario Kart; Super Mario
	 * Advance 2 in its levels, with a map capture elsewhere):
	 * while every `on` probe matches (I/O registers or RAM, after each
	 * frame), the BG layers in bgMask and the sprites of priority objPrio are
	 * drawn there, on black, instead of on the game screen (emu_hud_split).
	 * While every `keep` probe matches (the pause menu), the last HUD picture
	 * stays up; anywhere else the logo comes back. Two screens only. */
	struct {
		MemProbe on[4];
		MemProbe keep[4];
		/* rewound to before the last HUD picture was drawn, `keep` holds nothing till a fresh one (WarioWare,
		 * Inc.: a story rewound into, whose scene from after it isn't kept) */
		bool keepNotRewound;
		/* While the HUD picture is held and every `when` probe matches, the last `frames` pictures drawn play on from where
		 * the last one came before; with swing.when matching, the rows above swing.y play the last swing.frames back and
		 * forth over the last picture's rows below, as they shook (columns x0-x1) (WarioWare, Inc.: a scene still moving) */
		struct {
			int frames;
			MemProbe when[2];
			struct { MemProbe when[1]; int y, frames, x0, x1; } swing;
		} replay;
		/* While it's on, it stays on while these match too (it isn't
		 * turned on by them): Super Mario Advance 2 fading out through a
		 * pipe, which the world map does too on the way into a level. */
		MemProbe stay[2];
		/* ... or while these do (Super Mario Advance 2 again: the fade out of a level to the world map) */
		MemProbe stayOr[2];
		/* Layer bg1 - 1's pixels in palette entries lo..hi, inside x0..x1, y0..y1, go the other way from the rest of
		 * the layer (emu_hud_key): to the second screen from a layer the game screen keeps (TOCA World Touring Cars'
		 * rev needle, drawn into its kerbs' layer), or back onto the game screen from one in bgMask, over everything
		 * there (SEGA Rally Championship's snow, on its HUD's layer). bg1 0: none */
		struct { int bg1, lo, hi, x0, y0, x1, y1; } key;
		/* A state saved while `stay` matches (a pause; an empty `stay` always does) keeps the last live HUD picture; loaded, the
		 * split comes on at once with it and holds it till the pause ends, so `freeze` must use the same probe as `stay`
		 * (Nicktoons Racing: the game has no HUD in its memory while paused) */
		bool statePic;
		/* Once every one of these has matched while `on` does, the HUD
		 * stays off (the logo) until on[0] stops matching, or a state is
		 * loaded: Mario & Luigi: Superstar Saga, from a battle's results
		 * through the level-ups after them to the battle's end (ML-5) */
		MemProbe offAfter[2];
		unsigned bgMask;
		/* The HUD on another layer where every alt.on probe matches (`on`
		 * not matching): Super Mario Advance 2's boss rooms, in display
		 * mode 1, have the status bar on BG0. Same sprites and moves. */
		struct {
			MemProbe on[6];
			unsigned bgMask;
			/* hud.overMap: in a piece that goes alone, its pure black
			 * (stretched from the game screen over the whole picture)
			 * darkens the second screen instead of being drawn (Fire
			 * Emblem's phase banner: its sparkles are holes in a black
			 * layer) */
			bool shade;
			/* the game screen dimmed while it's on */
			bool dimGame;
			/* moves used instead of the HUD's own while it's on this
			 * layer (none: the same moves): Super Mario Advance 4's world
			 * map status bar, from the bottom to the top */
			HudMove moves[HUD_MOVES];
			/* the second screen's picture behind it is the last map
			 * picture (a full GBA screen) instead of the logo (Super
			 * Mario Advance 4: its status bar over the inventory) */
			bool mapBelow;
			/* On this layer, and only while its `when` matches (none: always), this backdrop instead of hud.still's or the
			 * logo, where there's no map picture (needs hud.still too: its pictures' room) */
			HudStill still;
			/* the sprites that go with it on this layer instead of hud.objs (none: the same; WarioWare, Inc.: the
			 * boombox arriving on BG1, its sprites then in the call-outs' tiles; Dragon Ball: Advanced Adventure:
			 * its fights' HUD, all sprites, along the top and the bottom) */
			SpriteRule objs[4];
			/* hud.overMap: on this layer the HUD is drawn as for a profile without overMap (whole, as a picture over
			 * the logo, logoBelow and its fields), not cut into pieces in the map picture (Dragon Ball: Advanced
			 * Adventure: its fights' HUD over the logo, its stages' pieces in the collectibles screen) */
			bool plain;
			/* or while every probe of any of these matches (up to 3 each), ahead of the main layer (WarioWare,
			 * Inc.: each stage's arrival, drawn on the in-between's own layer in some stages) */
			MemProbe onOr[9][3];
			int onOrHold; /* frames it stays after those or `on`, till the main layer takes over (the gap between) */
			/* On this layer the HUD is only its top `rows` (0: the whole screen): the game draws the rest, and the
			 * second screen keeps the main layer's last picture below them, from a frame where every `heldWhen`
			 * probe matches (Pokemon Mystery Dungeon: its status line live over the kept map) */
			int rows;
			MemProbe heldWhen[2];
		} alt;
		SpriteRule objs[12]; /* the sprites that move with it */
		/* The game's screen going black before the HUD comes up (GEN-30): the logo doesn't come back in between, the second
		 * screen stays black till the HUD's there with its backdrop, `wait` frames of the lit game screen at most, and
		 * fades in then (V-Rally 3, a stage's start); cut: the game cuts to black and back, so it does too (Racing Gears
		 * Advance, from the starting grid) */
		struct { int wait; bool cut; } comeUp;
		/* GEN-30: a wipe the game paints into its own picture, bars STRIPE_ROWS high from the left and the right by turns:
		 * how many pixels wide they are on the screen now (0: none, GBA_W: closed); laid over whatever the second
		 * screen shows, which then stays black with the game's and fades in with it */
		int (*stripes)(Emu* s);
		/* BG palettes 0 to fadeBanks - 1 are the place's own, which the game fades alone (words stay lit on the black): the
		 * HUD's picture, held or not, fades out with them, and at black it's done: the next place's comes in with the
		 * game's fade in (Pokemon Mystery Dungeon's stairs, PMD-3) */
		int fadeBanks;
		int goneAfter; /* frames with neither the HUD nor `keep` before the logo comes back (0: 20) */
		/* The other layer (alt) coming on while the second screen shows the logo: the game screen's picture (the live HUD
		 * picture if that's dark) slides across the seam over `frames` frames, the live one fading in over the last `lit`;
		 * not while every `unless` probe matches (WarioWare, Inc.: each stage's arrival); frames 0: off */
		struct { int frames, lit; MemProbe unless[1]; } slide;
		/* Boxes of the HUD picture (the game's coordinates) whose pixels are
		 * kept for up to `frames` frames after they were last drawn, so a
		 * piece the game blinks stays steady (Mario Golf: Advance Tour's
		 * strokes); none: x1 <= x0 */
		struct { int x0, y0, x1, y1, frames; } hold[2];
		/* `on` turns it on only while a sprite like onWith shows (its box, tiles, priority, palettes
		 * and shapes); then `on` alone keeps it on, till onLost frames without one (counted again
		 * from a state load) (Mario Pinball Land: a room, by its item slot's frame; Densetsu no
		 * Stafy 3: the HUD's face, which a stage's opening conversation doesn't have and a later
		 * one hides) */
		SpriteRule onWith;
		int onLost;
		/* While every one of these matches and the HUD is off, its objs sprites are hidden from the game screen,
		 * so nothing of it shows there first (Banjo-Pilot's map, sliding in before onWith sees it, BP-8) */
		MemProbe hideBefore[2];
		/* The frame the split comes back on after `keep` stops matching (a pause closing) was drawn before it was on, with
		 * the game's own HUD in it: the last kept frame's picture is shown instead (Digimon Racing's LAP and map) */
		bool resumeHold;
		/* with resumeHold: for up to 8 frames after the split comes back, while no sprite like this is shown, the map's
		 * box (hud.map) is the picture it had when one last was, so the map keeps its dots (Digimon Racing: the game
		 * draws its sprites again two frames after the HUD) */
		SpriteRule resumeWith;
		/* with onWith: `on` alone turns it on too within onAgain frames of the split going off (or of the other
		 * layer), and wherever every onCold probe matches (WarioWare, Inc.: the zoom out of the next in-between, the
		 * scene's sprites gone; a state loaded into a microgame, a long boss); 0 / none: neither */
		int onAgain;
		MemProbe onCold[2];
		/* on the main layer the second screen's picture is drawn again only while a sprite like this shows
		 * (WarioWare, Inc.: the scene's own sprites, gone through its zooms); none: always */
		SpriteRule drawWith;
		/* the second screen's picture held while BG `bg` has more see-through pixels than the fewest since the HUD
		 * showed, plus `over`; with `gone` or more, `on` doesn't match (WarioWare, Inc.: its zooms open holes in
		 * the scene's layer, and some leave it on, all clear, into the microgame); over 0: off */
		struct { int bg, over, gone; } holdClear;
		/* count as `on` a frame before it matches (the onWith, onAgain and onCold rules still apply), so the frame `on`
		 * first matches on isn't the game's own (WarioWare, Inc.: the zoom out of the first stage's TV) */
		MemProbe onSoon[5];
		/* Every frame, on the main thread, with whether the split is on (false also at a state
		 * load): the profile may draw the HUD's sprites elsewhere in its picture
		 * (emu_hud_place). rom: the game's file, for a copy of its own (Mario Pinball Land:
		 * the counters where the game puts them paused, from a paused copy: MPL-3) */
		void (*place)(Emu* live, const char* rom, bool on);
		/* The same, worked out from the sprite table each time the HUD's picture is drawn, so never a frame late: `out`
		 * (a copy of `oam`, four halfwords a sprite) as the HUD's picture is to have it (emu_hud_shift). `objs` match the
		 * sprites where the game has them (Wario Land 4: a boss's countdown, WL4-9) */
		void (*shift)(const uint16_t (*oam)[4], uint16_t (*out)[4]);
		/* While every `layout` probe matches (racing, not the results):
		 * HUD pixels in `sign` stay on the game screen when the HUD has
		 * nothing else on those rows within 40 pixels either side (Mario
		 * Kart's turn signs, not the lap-time table); the HUD in `map` is
		 * measured as each race starts and drawn 2x (1.5x if that doesn't fit
		 * comfortably) in the middle of the second screen. */
		MemProbe layout[4];
		struct { int x0, y0, x1, y1; } sign, map;
		/* The measured map's room on the second screen (GBA pixels): 2x if it
		 * fits, else 1.5x, centred in it (none, x1 <= x0: 49..229 x 34..154,
		 * room beside Mario Kart's faces and under its top row) */
		struct { int x0, y0, x1, y1; } mapFit;
		/* The map's place instead (F-Zero: GP Legend): the `map` box itself
		 * (not measured), drawn `scale` second-screen pixels per HUD pixel
		 * (2: twice as big), its centre at cx, its bottom at bottom (GBA
		 * pixels of the second screen); scale 0: Mario Kart's way */
		struct {
			int scale, cx, bottom;
			/* the map is the sprite with tile holdTile, drawn every other
			 * frame, the racers' dots (tile dotTile) every frame: the map
			 * is held between (its pixels from the frames it's drawn in,
			 * but those under a dot), the dots laid on it as drawn; 0:
			 * shown as drawn */
			int holdTile, dotTile;
			/* the map drawn (and measured) only while a sprite like this
			 * shows: GT Advance's, once it has slid into its place (not cut
			 * off part way in, nor as it slides away); none: always */
			SpriteRule with;
			/* with `with`: the sprites that slide with the map (its own, its dots): left of `with`'s place, the HUD draws them
			 * whole that far right, and with `under` the big map slides in step too (GT Advance) */
			SpriteRule slide;
			/* scale 2: the big map drawn in the HUD's own layer, first, so its
			 * dots go under the HUD's other pieces (GT Advance's TOTALTIME) */
			bool under;
			/* not 0: the map centred between rows top and bottom (the first and last it may use), instead of its
			 * bottom on bottom; by the `with` sprite's own rows (GT Advance, between its readouts), or the
			 * holdTile one's (the F-Zero games) */
			int top;
			/* while a sprite like `with` shows: the map's middle at cx, cy instead, by the map as its BG layer has it, not by
			 * a dot past its edge (Crash Nitro Kart's hubs, CNK-4) */
			struct { SpriteRule with; int cx, cy, most; } mid; /* most: 1 1/2 times its size if it would be taller than this */
		} mapAt;
		/* While `on` matches but the HUD has drawn nothing for a third of a
		 * second, the logo instead (F-Zero: GP Legend's course fly-in, with
		 * the race's registers already set) */
		bool emptyIsOff;
		/* Racing's second screen on black (SCREEN_LIVE) instead of the
		 * plain dark red-grey (GT Advance 3: its fades match the game
		 * screen's) */
		bool black;
		/* While a sprite with this tile is shown, not racing (F-Zero: GP
		 * Legend's RESULTS, over the track as a race ends); 0: none */
		int offTile;
		/* BG layers grabbed as each race starts, rows above backdropRows,
		 * scaled to fill the second screen and dimmed, behind the HUD (0:
		 * plain dark) */
		unsigned backdrop;
		int backdropRows;
		/* The backdrop taken once these match instead (GT Advance: the camera
		 * behind the car, after the course's fly-round), faded in from black;
		 * none till then, not the last race's */
		MemProbe backdropWhen[2];
		/* with backdropWhen: nothing of the HUD on the second screen till the
		 * backdrop is taken (black), then it fades in with it (GT Advance) */
		bool backdropHud;
		/* with backdropHud: the HUD shows over black after this many of its pictures with no backdrop taken
		 * (it stays as the backdrop fades in under it); 0: it waits for the backdrop */
		int backdropHudMax;
		/* with backdropHud: the pieces that go back onto the game screen wait for the backdrop too, so a first
		 * frame's half-drawn pieces never show there (Nicktoons Racing: a row of the item box's tiles) */
		bool backdropHudGame;
		/* with backdropWhen: the backdrop of the race before is dropped each time the HUD comes on, not only
		 * where backdropWhen fails then (Nicktoons Racing: its flag stays set into a Cup's next course) */
		bool backdropFresh;
		/* the backdrop isn't taken again as the split comes back after `keep` (a pause closing): the race's own stays
		 * (Digimon Racing: the scenery behind LAP and the map changed after every pause); the plain grab only
		 * (backdrop without backdropWhen) */
		bool backdropKeep;
		/* the backdrop's sky the game's backdrop colour (palette 0) as it's written
		 * line by line, not black: Banjo-Pilot paints its skies there */
		bool backdropSky;
		/* the renderer's lines drawn again, where mGBA would keep a line nothing it reads changed on: every line of
		 * a backdrop's take (a still scene's came out black but for the lines that moved: GT Advance's grid), and the
		 * game's lines when the split turns a layer on or off (a state loaded paused writes nothing, so the old
		 * layers stayed). The racing games only: other games' pictures were made, and their rules written, with
		 * the kept lines (Crash Nitro Kart's hub, Pokemon Mystery Dungeon's menus, Super Mario Advance 2's
		 * message boxes) */
		bool redraw;
		/* the backdrop's first row: the rows above it are the game's own blanking (GT Advance 2's two black
		 * rows), not its sky */
		int backdropTop;
		/* Another scene with the same `on` registers (Mario Kart's cup
		 * podium): while `when` also matches, these sprites move too and the
		 * backdrop is the scene's own (`layers`), or black, instead of the
		 * race's (no sign or map handling). */
		struct {
			MemProbe when[2];
			SpriteRule objs[4];
			HudMove moves[HUD_MOVES];
			/* these BG layers of it, no sprites, at `dim` per cent behind the pieces instead of black (GEN-29), taken as it
			 * comes on and again till it's as bright as it gets, then held still; dim 0: none */
			unsigned layers;
			int dim;
		} scene;
		/* A title card before each level (Sonic Advance's zone card): while
		 * a sprite with tile `tile` in palette `pal` is shown (and `on`
		 * matches), the `objs` sprites are drawn on their own (they stay on
		 * the game screen too), and the picture from the frame where what's
		 * dark on rows y0..y1 (its scrolling name) is most nearly centred,
		 * clear of both edges, is kept: the second screen's backdrop from
		 * then on, at its own size, black where the card has nothing. Till
		 * there's one (a state loaded in a level), the logo. */
		struct {
			int tile, pal;
			SpriteRule objs[4];
			int y0, y1;
			/* x0, y0, x1, y1: a part taken from its own frame and laid
			 * over the take (Sonic Advance's character name, which scrolls
			 * on its own): the frame where what's dark in it is whole,
			 * clear of its top and bottom, and most nearly centred top to
			 * bottom (none: x1 <= x0) */
			int side[4];
			/* The card is the game's whole picture instead (Sonic Advance
			 * 2: BG layers on the game's blue backdrop, and sprites):
			 * nothing is split off while it's up (objs, y0, y1 unused) and
			 * the game screen as drawn `at` frames after the card's sprite
			 * shows is the take. */
			bool whole;
			int at;
			/* any tile from `tile` to this one (0: `tile` alone): Sonic
			 * Advance 3's zone name starts at one of two tiles */
			int tileMax;
			/* the sprite's priority + 1 (0: any): Sonic Advance 3's zone
			 * name is at 3, the points for an enemy in the same tile and
			 * palette at 0 */
			int prio1;
			/* While these match (with `on`), no card: the take is forgotten
			 * and the logo is behind the HUD (Sonic Advance 3's hubs, which
			 * have no card of their own and lead to other zones) */
			MemProbe drop[2];
			/* with whole: the take is the frame drawn again with these
			 * sprites left out and this halfword written first (Sonic
			 * Advance 3: its brightness shadow, so all but the card's band
			 * goes black, as in the card's first moments); none: as drawn */
			SpriteRule hide[6];
			struct { uint32_t addr; uint16_t value; } poke;
			/* The HUD on neither screen from the card's start (its sprite,
			 * or `pre` matching a little before it) until its take, then
			 * on the second screen over the new take while the game's card
			 * is still up (Sonic Advance 3, SA3-3). `pre`: what shows the
			 * card is coming before its sprite does (its darkening); it
			 * counts for at most 30 frames without the sprite */
			bool hideTillTake;
			MemProbe pre[2];
		} card;
		/* a backdrop behind the HUD (GEN-29) instead of black or the logo; with `card`, behind the card too, where the
		 * card has nothing (a whole-screen one: its large black areas) */
		HudStill still;
		/* this box of the map picture (its pixels with alpha) over the backdrop, its top left at x, y (Mario vs.
		 * Donkey Kong: the level's box, MVDK-9); none: x1 0 */
		struct { int x0, y0, x1, y1, x, y; } mapPiece;
		/* moves while racing (with the `layout` probes; no layout probes:
		 * always). A move with toGame and no how / vhow copies its box back
		 * onto the game picture where it was. */
		HudMove moves[HUD_MOVES];
		/* The second screen is the HUD on dark grey with the game's logo
		 * below it, at its own size (Super Mario Advance 2), instead of a
		 * backdrop. */
		bool logoBelow;
		/* The last map picture (a full GBA screen) behind the HUD instead
		 * of the logo, as alt.mapBelow does on the other layer (Mario vs.
		 * Donkey Kong: its pause box's top lines over the HUD). With `still`, the profile's live picture lies over the
		 * backdrop, which shows where that has nothing (alpha 0; Godzilla: Domination!'s arena) */
		bool mapBelow;
		/* With mapBelow: the map picture's clear pixels (alpha 0, left so by the profile's compose) show the
		 * backdrop (hud.still), black without one (Mario Golf: Advance Tour: beside a hole's layout, MGA-7) */
		bool mapSeeThrough;
		/* With mapBelow: the logo drawn over the map picture too, centred between rows logoTop and
		 * logoAbove (0: the bottom), made smaller if it doesn't fit there (Gunstar Super Heroes: the pause
		 * screen's blue under its HUD, GSH-3) */
		bool logoOverMap;
		/* With mapBelow: the map picture shows only under the HUD; while
		 * the HUD is off, the logo (Mario Golf: Advance Tour's hole
		 * layout, behind its HUD on the course, the logo in its menus) */
		bool mapWithHud;
		/* While every one of these matches, the HUD picture on the second
		 * screen isn't drawn again: the last one stays (Super Mario
		 * Advance 4: World-e's status bar sliding off and back as the
		 * inventory opens and closes, SM4-8) */
		MemProbe freeze[2];
		/* While the second screen's picture is held (freeze, drawWith, holdClear), the pieces that go back onto the game screen
		 * still do, live: the game writes its pause menu on the HUD's own layer (Shrek: Swamp Kart Speedway, The Simpsons:
		 * Road Rage) */
		bool heldGame;
		/* hud.overMap: `freeze` holds its pieces as they were (Dragon Ball Z: The Legacy of Goku's, DBZ-3). Not in
		 * Dragon Ball: Advanced Adventure, whose pieces go on through its freeze */
		bool freezePieces;
		/* A palette entry that says how far the game's fade is, its colour in full in fadeFull: the held picture is darkened
		 * as much (GEN-30; Max Payne's doorways, whose fade is over in 8 frames) */
		uint32_t fadeBy;
		/* The same for everything on the second screen, a map that has all of it and the logo too, while `when` matches: how
		 * far the game's fade is, down and up again, by a palette entry that's this colour (full) in every scene it fades
		 * between. A HUD coming on meanwhile has its backdrop taken as it comes up (Super Mario Advance 2: SMA-1) */
		struct {
			uint32_t addr;
			uint16_t full;
			MemProbe when;
		} fadeAll;
		uint16_t fadeFull;
		/* fadeAll by the game's own count of its fade instead of a colour: 256 (none) to 0 (black); *white: how far it is
		 * to white, 0 to 255, the black over it (Mega Man Zero: MMZ-6). Works without a HUD too (`on` empty) */
		int (*fadeLit)(Emu* live, int* white);
		/* with fadeLit: a HUD's picture too, not only a map or the logo: what's behind its pieces by as much as the game
		 * fades, the pieces having it already; a held one whole. A negative answer leaves it to GEN-30's own reading
		 * (Sigma Star Saga: SSS-8) */
		bool fadeLitHud;
		/* Every fade of the game's is the whole screen's, by BLDCNT and BLDY (to black or to white) or by its whole palette
		 * (to white and back, up from black; second.c whole_palette): the second screen
		 * follows it step for step, down and up, whatever it shows (a captured picture under the HUD's pieces, which
		 * fade by themselves; a HUD's picture held through it, so `freeze` has to match meanwhile; the logo), instead of
		 * GEN-30's own reading of the palette (Dragon Ball: Advanced Adventure: DBA-14) */
		bool fadeWhole;
		/* With fadeWhole: its fades by palette as the profile reads them, exactly, not by the palette's or the screen's look:
		 * 1 to 256 to white, -1 to -256 to black, 0 none (Go! Go! Beckham!: GGB-6) */
		int (*fadeRead)(Emu* live);
		/* With fadeWhole: while it matches, what the blend registers darken is part of the scene, no fade (Klonoa: Empire of
		 * Dreams' signs: KEOD-7) */
		MemProbe fadeNot;
		/* With fadeWhole: also a fade the game screen shows that neither its registers at the frame's end nor its palette
		 * have (registers changed during the frame): read from the screen itself, its brightest channel going down step
		 * by step from full (to black) or its darkest going up from none (to white), and back. A flash all at once isn't
		 * one (Super Robot Taisen: Original Generation 2's battle scenes: SRTOG2-8) */
		bool fadeFrame;
		/* While every one of these matches (0: never), the logo goes to white and back with the game screen, step for step,
		 * when the game fades all of it to white: by BLDCNT and BLDY, or by raising its whole palette (GEN-30 follows only
		 * fades to black by itself) (Densetsu no Stafy: STF-7) */
		MemProbe fadeWhite[2];
		/* With fadeWhite: a HUD over its backdrop (hud.still) goes to white too, and from white to black as the game leaves it,
		 * till the next place's title card or backdrop is there: never the last place's picture again (Sonic Advance 3: into
		 * an act through its ring, SA3-4) */
		bool fadeWhiteHud;
		/* Or while every one of these matches (0: none): a second reason to hold it (Max Payne: its pause
		 * box, MP-3, beside its doorways' fades in `freeze`) */
		MemProbe freezeOr[2];
		/* frames it stays frozen after they stop matching (GT Advance: its
		 * pause flag clears a frame before the HUD's sprites are back) */
		int freezeTail;
		/* The HUD split draws some of its sprites with other tiles each frame (Cruis'n Velocity's time
		 * box, the race's total once it's over): fills oamIndex / tile (up to 8), returns how many. */
		int (*retile)(Emu* e, int* oamIndex, uint16_t* tile);
		/* The top rows of the last map picture (the world map's level
		 * list: its title row with the level's name) kept above the HUD,
		 * which moves down that far (Super Mario Advance 2, SMA-7) */
		int mapTitleRows;
		/* The HUD is only these rows at the top (0: the whole screen):
		 * its layers stay in the game below them, drawn as the game
		 * draws them, and are left off the second screen there (Super
		 * Mario Advance 2: BG3 is the status bar in rows 0-15, and
		 * message boxes, or in some levels the scenery, below) */
		int rows;
		/* The game screen's top rowsBlack rows black while the split is on, over everything the game draws there (what
		 * the HUD covered on the GBA, often garbage the game fills as its camera goes: Gunstar Super Heroes, GSH-2); may
		 * be more than `rows` (a HUD row left off the second screen). Not on the 3DS's armGBA */
		int rowsBlack;
		/* With a full screen patch (emu_full_find, GEN-42), instead of objs: the HUD's own sprites in the game's list of
		 * them (objs[0]'s zeros: objs as they are). The game screen is whole then, rowsBlack off */
		SpriteRule fullObjs[2];
		/* Instead: those rows show what's behind the HUD, drawn again with the registers the game has just below them,
		 * where it lends the HUD a layer of its scenery for those rows alone (Sigma Star Saga, SSS-9). Not on the 3DS's
		 * armGBA */
		int rowsUnder;
		/* The game screen's last row drawn as the one above it while the split is on: a game that draws its road one row short,
		 * the sky's colour under it (Need for Speed: Most Wanted, NSMW-8). Not on the 3DS's armGBA */
		bool lastRow;
		/* The game screen's last picture with the HUD off it, held while `when` matches and one of these sprites is still
		 * there: a game that takes its picture away, or stops in it, for a few frames before its pause page is up, with its
		 * whole HUD on it (the Need for Speed games: NSMW-5). Never longer than a second */
		struct { MemProbe when; SpriteRule sprites[2]; } gameHold;
		/* The HUD is the bottom of the layer the game draws all of its screen on: the split takes the whole layer, and the
		 * game screen keeps it above this row, with nothing below (0: off) (Doom's status bar, DOOM-2) */
		int copyAbove;
		/* With mapBelow: while every one of these matches (0: none), black and the logo between rows logoTop and logoAbove
		 * under the HUD, not the map picture (Doom: the player's own automap open, DOOM-3) */
		MemProbe logoFor[2];
		/* The same (unused). */
		bool logoBehind;
		/* With logoBelow: the logo goes in the room below this row
		 * instead of below `rows` (0: none), for a HUD that moves its
		 * lower pieces up under its top ones (Ninja Five-O) */
		int logoTop;
		/* With logoBelow: the logo at num/den of its own size (GEN-1), area-averaged
		 * (0: its own size; Kururin: 3/4, also on the idle second screen) */
		struct { int num, den; } logoScale;
		/* With logoBelow: the logo centred in the rows above this one instead (0: below the HUD), and below
		 * logoTop's row (0: from the top), for a HUD along the bottom (Max Payne: its logo near the top,
		 * under New York Minute's timer, MP-4) */
		int logoAbove;
		/* With logoAbove: the logo's left edge this many pixels in instead of centred across (0: centred)
		 * (Max Payne: the top left, MP-4) */
		int logoLeft;
		/* With logoScale: that size only under the HUD; the idle logo keeps its own (Mario Golf:
		 * Advance Tour's, between the HUD's four corners) */
		bool logoScaleHud;
		/* With logoBelow and logoScale: the level's own background behind the HUD and the logo
		 * instead of black (Kurukuru Kururin): one block of the scenery's tiles laid still across the
		 * screen (emu_hud_bg), from the BG layers `layers` (bit n: BGn), dimmed to dim per
		 * cent. The idle picture fades into it over fadeIn frames as the HUD comes on, and back
		 * over fadeOut as it goes. picks: the areas' own blocks (emu_hud_bg_still_pick), the
		 * first whose probe holds; the list ends with one with no probe. */
		struct {
			unsigned layers;
			int dim, fadeIn, fadeOut;
			const StillArea* picks;
		} bgLive;
		/* With logoBelow: a picture the game shows on its own screen
		 * elsewhere, kept from the game screen and shown below the HUD
		 * instead of the logo (Super Mario Advance's course board, shown
		 * before each level). Taken from the first frame where every
		 * `when` probe matches and at least `min` of `probes` do (game
		 * screen pixels, within tol per channel; min 0: all), once each
		 * time it's shown; its rows y0..y1 go to the second screen from
		 * row `at`, on black. Until one is taken (a state loaded in a
		 * level, made before this), the logo. Kept with saved states. */
		struct {
			MemProbe when[3];
			Probe probes[8];
			int min, tol;
			int y0, y1, at;
			/* A number taken from another screen of the game laid over
			 * it (Super Mario Advance: the pause box's Ace Coin
			 * percentage, which counts the coins found in this level,
			 * over the board's, from before it): the map capture (its
			 * crop: that number alone) goes in place of the held
			 * picture's rect x0..x1, y0..y1 (game screen coordinates),
			 * which is first filled with `fill` (0xRRGGBB); the capture's
			 * pixels of colour `key` (its background) are left out, and
			 * its right edge goes at x1, its top at y0. Until there's a
			 * capture since the picture was taken, the picture's own. */
			struct { int x0, y0, x1, y1; uint32_t fill, key; } over;
			/* With `still`: these BG layers alone are kept, clear where they draw nothing, and go over the backdrop
			 * at full brightness (Street Fighter Alpha 3: the VS screen's two portraits over the stage, SFA-6);
			 * 0: the whole picture */
			unsigned layers;
			/* while this matches, what's kept is forgotten (Super Street Fighter II's Mode menu: Training shows no VS
			 * screen, and the last fight's two fighters aren't its own, SSF-7); addr 0: never */
			MemProbe drop[1];
		} held;
		/* While every `mirror` probe matches, or every `mirrorOr` one: the
		 * whole game screen goes to the second screen, and the game screen
		 * holds the last picture from before (menus over a paused world,
		 * a battle's results; unused since Mega Man Battle Network left). With `mirror`,
		 * while alt.on matches too, only the split's alt layers go (its
		 * START menu without the world behind it). */
		MemProbe mirror[2];
		MemProbe mirrorOr[2];
		/* Instead of bgMask: the BG layers drawn at a priority below this
		 * (BGxCNT bits 0-1), picked line by line as they're drawn. Final Fantasy Tactics
		 * Advance moves its map and menus between layers, but its menus,
		 * text and boxes are always priority 0-1, the map 2-3. */
		int bgPrioBelow;
		/* While these match (Final Fantasy Tactics Advance: its animation
		 * engine is running), a layer whose tiles mostly use palettes below
		 * effectsPal stays on the game screen: a spell's effects are drawn
		 * on the layers its text boxes use, in other palettes. */
		MemProbe effects[2];
		int effectsPal;
		/* The map layer, by its BGxCNT value (Final Fantasy Tactics
		 * Advance's battle maps, on whichever BG the game has it): the HUD
		 * is on only while a layer has it. The backdrop is then a still of
		 * the game screen without the HUD, taken as the HUD comes on
		 * (unless the map's tile graphics are the ones taken last) and
		 * after the game fades to black and back, once the brightness
		 * settles; in grey with backdropGrey. */
		uint16_t mapCnt;
		/* Another map layer (Final Fantasy Tactics Advance's world map):
		 * while a layer has it, these sprites move instead of objs, and
		 * the backdrop is the layers below the HUD's (bgPrioBelow) alone,
		 * without sprites. */
		struct {
			uint16_t mapCnt;
			SpriteRule objs[4];
		} world;
		bool backdropGrey;
		SpriteRule backdropHide[2]; /* sprites left out of that still (rendered again) */
		/* The HUD goes into the map picture instead of a screen of its own
		 * (Advance Wars): `moves` place its pieces in the map picture's
		 * coordinates, drawn only over pixels of colour mapClear
		 * (framebuffer order, alpha ignored), so the capture's panels stay
		 * on top of them. */
		bool overMap;
		uint32_t mapClear;
		/* The HUD only leaves the game screen: it isn't shown anywhere,
		 * and the second screen keeps its map picture or logo (River City
		 * Ransom EX's top bar, which its Status capture shows anyway) */
		bool drop;
		/* The game's own layers held behind the game screen while the split is on (NULL: off); a game's variants that
		 * move its addresses point at a copy of their own */
		const HudGameBack* gameBack;
		/* register bits the renderers go without while it's on
		 * (emu_hud_game_reg) */
		struct { uint32_t addr; uint16_t bits; } gameReg;
		/* hud.overMap: where each move's piece is in this frame's HUD
		 * picture (box[m] = x0, y0, x1, y1; x1 < 0: not there), for HUDs
		 * whose pieces move round the screen (Fire Emblem's windows),
		 * instead of the moves' own boxes */
		void (*findPieces)(Emu* e, const uint32_t* hud, uint32_t clear, int box[4][4]);
		/* Boxes drawn across part of the screen with their own layer
		 * settings and the sprites off on their lines (Advance Wars'
		 * conversations), found by emu_hud_band. BAND_MOVE: those layers
		 * go into the HUD there too, and leave the game screen once the
		 * second screen has a picture to put them on; BAND_WATCH: they
		 * stay on the game screen, only found (Advance Wars 2: the game
		 * turns the map off behind them, so moving them leaves a black
		 * strip). */
		enum { BAND_NONE, BAND_MOVE, BAND_WATCH } band;
		/* hud.overMap: the logo (GEN-1: as on any second screen) wherever
		 * the map picture has mapClear (as in a fight: profile.combat) */
		bool logoUnder;
		/* with logoUnder: that picture also stands in for the logo
		 * wherever there's no map picture, outside the game's chapters
		 * too (Fire Emblem) */
		bool logoAlways;
		/* While every `when` probe matches as a frame starts drawing (the
		 * game's vblank code done), these BG layers go into the HUD too,
		 * that same frame: what the game draws in the vblank it sets a
		 * flag (Dragon Ball Z: the counter's box on BG0) never shows on
		 * the game screen first (emu_hud_mem_layers) */
		struct {
			MemProbe when[2];
			unsigned bgMask;
			/* while any one `when` probe matches, instead of every one;
			 * probes may be in VRAM too (Mario & Luigi: BG2's text goes
			 * while either box's frame is on BG3, ML-5) */
			bool any;
			/* palette + 1 (0: none): on a line where one of those layers
			 * has a tile in this palette, the layer stays on the game
			 * screen there, out of the HUD (Mario & Luigi: a tutorial's
			 * speech balloon, palette 15, while a box's text, palette 9,
			 * is up: ML-5, issue #31) */
			int gamePal;
			/* the probes are checked again on each line down to this one, above what they're for (0: the first alone;
			 * Dragon Ball Z: its boxes are copied in while the first lines are drawn, DBZ-5) */
			int line;
		} memLayers;
	} hud;

	/* Title-screen logo, pulled out of the running game: boot, wait, optionally
	 * press Start (to skip an intro), wait again, then keep one BG layer
	 * (0-3) above row maxY. blackIsClear: the layer has an opaque black fill. */
	LogoSpec logo;
	/* logoPerRom: every ROM file has an extracted logo of its own
	 * (logos/CODE-crc.png: romhacks that share a game code), made from
	 * logoFor[] where the file's CRC32 is listed, else from `logo`. Without
	 * it, logoFor[] is a known mod's recipe, by the ROM's CRC32 as played
	 * (its logo is its own too, GEN-20: Pokémon Pinball's PLUS) */
	bool logoPerRom;
	const LogoFor* logoFor;
	int nLogoFor;

	/* Text to copy from another screen onto the map (Circle of the Moon's map
	 * has no completion rate; its pause screen does): press `open` from the
	 * live state, wait, then take the pixels of colour `text` inside x/y/w/h
	 * (the digits only), outlined in the map's background colour. It goes in
	 * the first corner of the map (top right, then bottom right) with no rooms. */
	struct {
		MacroStep open[4];
		int wait;
		int x, y, w, h;
		uint32_t text;
	} rate;

	/* HUD sprites to hide on the game screen while the map is shown (the
	 * Metroids' corner mini-map; Lady Sia's HUD, piece by piece). At most
	 * 12, emu_hide_sprites' limit. */
	SpriteRule hideSprites[12];
	/* hideSprites only in groups: the run of matching sprites at the start
	 * of the sprite table, or a run in one palette that matches throughout
	 * (emu_hide_grouped; Lady Sia's HUD, not a level's thing that passes
	 * its places) */
	bool hideGrouped;
	/* hideSprites only while these all match, checked every frame (none:
	 * always): Lady Sia's HUD only in play, so its menus, credits and
	 * own pause screen are drawn whole */
	MemProbe hideWhen[2];
	/* BG layers (bit n: BGn) left off the game screen with hideSprites, while hideWhen matches (it must be set):
	 * Tales of Phantasia's little map, on BG0 inside its sprite frame (TOP-8) */
	unsigned hideLayers;
#define HIDE_WINDOWS 0x20 /* hideLayers: the game's windows off too, so the layers left show where a window kept only
                           * the hidden one (Super Robot Taisen J's bar, SRTJ-10) */
	/* Sprites left out of the map capture: prompts the
	 * game draws over the map as sprites (Fusion's "A OBJECTIVE"), so the map
	 * underneath shows instead. */
	SpriteRule captureHide[6];
	/* The capture draws only the sprites that match one of these: Lady Sia's pause screen, without a level's thing the game
	 * left in the sprite table (a platform). */
	SpriteRule captureKeep[12];
	/* The capture shows only these BG layers (bit i: BG i) and sprites, over
	 * black, with captureHide always applied (0: the whole screen, sprites
	 * hidden only by the capture's tidying): Tony Hawk's Pro Skater 3's goal list,
	 * its panel without the scene behind. */
	unsigned captureLayers;
	/* What the profile's composer keeps from one capture to the next (Banjo-Kazooie's area name): saved in states and
	 * put back from them; `n` bytes, at most COMPOSE_KEEP_MAX */
	struct { void* p; size_t n; } composeKeep;
	/* The captured picture's black (but what touches something drawn: a black outline round each piece) shows a backdrop
	 * of the game's own instead (GEN-29): these BG layers of the game screen, no sprites, as the first capture in a place
	 * finds them, held still from there; kept in saved states. dim 0: none */
	struct {
		unsigned layers;
		int dim; /* its brightness, per cent */
		bool grey;
		int down; /* the captured picture this many rows lower first */
		MemProbe when[2]; /* only while these match (none: every capture) */
		MemProbe place[2]; /* the place: other values here are another place, and its own backdrop */
		MemProbe keepIf; /* while this matches, no backdrop is taken: the last one stays (a boss drawn on those layers) */
		bool alike; /* another place too where the layers have other colours (a level's rooms, told by nothing else) */
	} mapBack;
	/* with captureLayers: the colour behind them (GBA BGR555; 0: black):
	 * River City Ransom EX's Status screen on the game's pause blue */
	uint16_t captureBack;
	/* Parts of the map capture (screen rects, inclusive) taken from a render
	 * of only `underLayers` (bits 0-3 BG0-3, bit 4 sprites), made once per
	 * capture: bezel pieces drawn over the map, like Zero Mission's corner
	 * minimap, give way to the map underneath. */
	struct { int x0, y0, x1, y1; } underRect[3];
	unsigned underLayers;
	SpriteRule underHide[2]; /* also left out of that render (on top of captureHide) */

	/* A raised piece of bezel painted over a prompt that sits in a notch of
	 * the bottom bezel bar (Zero Mission's "SELECT / CHANGE AREAS"), when
	 * the capture tidies it. The bar's top edge is at row `base`; its notch spans
	 * n0..n1 and is filled in. Above it the tab's flat top runs x0..x1 at row
	 * `top`, its ends slope down one pixel per row to the bar. Each pixel is
	 * coloured by its depth below that outline: colors[0] (outline),
	 * colors[1], ... the last colour repeats down to row `bottom`. */
	struct { int x0, x1, top, base, n0, n1, bottom, n; uint32_t colors[12]; } tab;

	int animFrames; /* frames to record for the blinking/pulsing marker loop */
	/* Shown still even with Map Animations on (the still frame, stillPick:
	 * Super Mario Advance 2's HELP! and the selected level) */
	bool mapStill;
	int animStep;   /* emulated frames between recorded frames */
	/* "Map Animations: Off": a marker loop longer than animFrames * animStep
	 * (the Castlevania glows) is recorded over this many frames instead, so
	 * the still frame can always come from the same point of the loop. */
	int animCycle;
	/* How the still frame is chosen for each animated spot: the brightest
	 * state (default), or the state that covers the most pixels (ties: the
	 * most contrast) for markers whose brightest state isn't the marker. */
	/* (STILL_FIRST: the first frame, for frames that are pages: Fire
	 * Emblem's unit status) */
	/* (STILL_RED: a spot with red in it at its reddest, others at their
	 * brightest: A Link to the Past's X, which fades red to white) */
	enum { STILL_BRIGHT, STILL_COVER, STILL_FIRST, STILL_RED } stillPick;
	/* ROM patches applied at the start (all or none), for the HUD split:
	 * FFTA tags its world sprites (SpriteRule.tagged). */
	RomPatch romPatch[3];
	/* Instead of opening a map: the profile builds the second screen's
	 * picture itself (crop_w x crop_h, into out) on the shadow core from
	 * the live game's state; NULL on success, else why not (Advance Wars:
	 * the unit list or the battle intel, with the minimap below). */
	const char* (*compose)(Emu* s, const void* state, uint32_t* out, int w, int h);
	/* Every frame, on the main thread: a picture the profile draws itself
	 * from the live game (crop_w x crop_h), shown instead of the captured
	 * one while it returns one; NULL: the usual picture. rom: the game's
	 * file, for copies of its own (Mega Man Battle Network's area maps on
	 * the net, made by a third copy beside the game, MMBN-6) */
	const uint32_t* (*liveView)(Emu* live, const char* rom);
	int liveRoom; /* (the 3DS) KiB of the heap it wants, left by the game's compiled code */
	int (*holdPage)(Emu* live); /* the page of the second screen to keep up while this says (>= 0) rather than turning (Pokémon: the Party in a battle), -1: turn as usual */
	/* Instead of compose: several pictures (pages shown in turn, `*step`
	 * emulated frames each); out[0..*n) on return, *n the most on the way in */
	const char* (*composePages)(Emu* s, const void* state, uint32_t* const* out, int* n, int* step, int w, int h);
	/* composePages' pictures are pages (a status screen's three pages, the
	 * party's members), which keep turning at their pace through new
	 * captures, and not a marker's blinking frames (those restart with each
	 * capture). Set for every game whose rules file has Toggle `pages`
	 * (GEN-14): what the toggle turns by hand. */
	bool pages;
	/* pages that start again at the first with each new subject (a room key's
	 * change), the toggle on or off: Golden Sun's battle Status, whose first
	 * page is the one choosing (GS-7, GS2-7). Without it they start again only
	 * with the toggle on (GEN-14) and otherwise keep turning at their pace. */
	bool pagesRestart;
	/* composePages' pictures are views (the world map and the party screen):
	 * the first shows, and stays, as it always did; the toggle (GEN-14) turns
	 * to the next until the subject changes. Held: both come from the one
	 * capture. Set for every game whose Toggle row says `views`, `HELD`. */
	bool views;
	/* GEN-14, ONPRESS: the other view isn't kept: a press makes the hidden copy
	 * capture it (compose reads mapcap_alt_view()), the picture fading to black
	 * while the game finds it. A press turns back the same way. altHere (optional):
	 * whether the live game has another view right now (else always). */
	bool onPress;
	bool (*altHere)(Emu* live);
	/* with Auto-rotate off, the view chosen by hand stays through a room's change or a refresh (not a
	 * loaded state or a new game); a rule of the game's own (paused: the other page) shows over it while
	 * it holds, and the choice comes back after (MF-7, MZM-7) */
	bool keepView;
	/* pages (GEN-14): the page chosen by hand stays through a room's change (its timer too, with
	 * Auto-rotate on), not a loaded state or a new game; a page count that changes meanwhile (the
	 * game paused on a page: the other one alone) keeps the choice for after (SLM-10) */
	bool keepPage;
	/* Values computed from the game's memory, read by MemProbes at
	 * addresses from 0xF0000000 (memprobe_virtual, mapcap.h): Fire
	 * Emblem's processes, which move between slots. */
	uint32_t (*virt)(Emu* e, uint32_t addr);
	/* While every probe matches (a fight), the second screen is the map
	 * picture's background colour (hud.mapClear) with the game's logo,
	 * small and dimmed, in the middle. */
	MemProbe combat[2];
	MemProbe combatOr[2]; /* or while every one of these matches (the enemy's turn) */
	/* A compilation of games with their own RAM (Game Boy Wars Advance 1+2):
	 * the code of the profile for the game running now (one of the
	 * variants), NULL while none is (its own menus: this profile). Checked
	 * on the live game; the second screen is set up again when it changes. */
	const char* (*pick)(Emu* e);
	/* with pick: each game in the compilation shows its own logo, the picked variant's (its own
	 * LogoSpec, extracted under its code), the compilation's on its own menus (Pac-Man Collection:
	 * PMC-1, PMC-2); without, the cartridge's logo throughout (Game Boy Wars Advance 1+2, MOTHER 1+2) */
	bool logoPerPick;
	/* with logoPerPick: every code pick can return, whose logos are all taken as the game starts (after the
	 * compilation's own), so none is missing the first time its game is played (Pac-Man Collection: PMC-2) */
	const char* pickCodes[6];
} MapProfile;

const MapProfile* profile_find(const char* gameCode);
/* MapProfile.gamePatch on the running game; the replays do the same (tools/harness.c, tools/replay.c) */
void profile_game_patch(Emu* e);
/* The game's own profile (its release's, or its regional variant's), never the
 * one profile_set_rom rewrites for the game being played (a romhack's own
 * addresses, a colour patch's colours): safe on another thread, and for a game
 * other than the one being played (logo extraction, issue #123) */
const MapProfile* profile_find_stable(const char* gameCode);
/* The logo recipe for this ROM file (its CRC32): a romhack's own, or the profile's */
const LogoSpec* profile_logo_spec(const MapProfile* p, uint32_t crc);
/* the release's logo cut out by hand, pixel by pixel (src/logo_art.h), if fg, the picture the recipe takes the logo from,
 * is the title it was cut from (fg NULL: whether there is one); NULL if not. What it adds to the logo's rev */
const LogoMask* profile_logo_art(const MapProfile* p, const char* gameCode, const LogoSpec* L, const uint32_t* fg);
int profile_logo_art_rev(void);
/* Applies p's romPatch list (all of it, or nothing if any part doesn't
 * match); true if there was one and it went in. */
bool profile_patch_rom(const MapProfile* p, Emu* e);
/* ... and taken out again (one screen now: what the patch took off the game screen has nowhere else to go; Taxi 3's gauges) */
void profile_unpatch_rom(const MapProfile* p, Emu* e);
/* True for a regional release whose RAM layout differs from the USA one
 * (cheat codes made for other regions would write the wrong addresses). */
bool profile_ram_moved(const char* gameCode);
/* What a ROM is, by its CRC32 (emu.romCrc) against every known dump of its
 * release (the rules files' Dumps rows, src/dumps_data.h): */
typedef enum {
	DUMP_UNLISTED, /* a release with no list of dumps (no profile): not checked */
	DUMP_TESTED, /* the dump the regression tests run on */
	DUMP_OFFICIAL, /* another official dump (a revision, Virtual Console...), untested */
	DUMP_MOD_TESTED, /* a mod the tests run on (the rules files' Mods rows) */
	DUMP_MOD, /* another known mod, untested */
	DUMP_MODIFIED, /* none of them: patched, hacked, trimmed or a bad dump */
} DumpKind;
/* name: No-Intro's name of the dump, or the mod's (NULL when not known) */
DumpKind profile_dump(const char* gameCode, uint32_t crc, const char** name);
/* The name the menus show for a release (GEN-33): with its version where the game is sold in more than one
 * ("Medabots: Metabee Version"), else its profile's title; NULL with no profile */
const char* profile_title(const char* gameCode);
/* The title of its own a known romhack has ("Super MarioMon"), by the ROM file's own CRC32, not as patched
 * (NULL: not one); and whether any romhack of this release has one, so whether that CRC32 is worth reading */
const char* profile_mod_title(const char* gameCode, uint32_t fileCrc);
bool profile_has_mod_titles(const char* gameCode);
/* A mod in the game's Mods row: it keeps a logo of its own (GEN-20) */
bool profile_known_mod(const char* gameCode, uint32_t crc);
/* A Game Boy / Game Boy Color game (its code is the app's own, lower case: emu_rom_code), and whether
 * its ROM's CRC32 is in No-Intro's Game Boy / Game Boy Color lists (src/dumps_gb_data.h, GB-14) */
bool profile_code_is_gb(const char* gameCode);
bool profile_gb_dump_known(uint32_t crc);
/* (GB-15) Is the Game Boy code a profile's (its gbId[] beside it)? 1: yes, and id is the one
 * claimed with it (this game's); -1: yes, but another header's; 0: no profile's. */
int profile_gb_claim(const char* code, uint32_t id);
/* (GB-16) The first part of a profile a Game Boy / Game Boy Color game can't use (they work on the
 * GBA's own renderer, memory map or code: sprite rules, layers, the HUD split, the tall and climb
 * views...), named as in the profile, or NULL when it uses none: a profile that names one gets no
 * second screen on a Game Boy game, and says so in the log (second.c second_open_profile). */
const char* profile_gb_unsupported(const MapProfile* p);
/* The release's No-Intro name, without a revision's or reissue's mark
 * ("Mario & Luigi - Superstar Saga (USA)"); false if it has no list of dumps */
bool profile_release_name(const char* gameCode, char* out, size_t size);
/* The release a profile is written for, of which gameCode's is a regional variant (gameCode itself when it's that one). */
const char* profile_base_code(const char* gameCode);
/* A dump with no game code in its header: the code it's filed under, if its
 * CRC32 is a known one (NULL if not); _size: a file that size might be one */
const char* profile_codeless(uint32_t crc);
bool profile_codeless_size(long long size);
/* A game ends: what a profile's live view kept for it (a worker, a copy of the game) given back */
void profile_live_end(void);
/* before the hidden copy is closed: whoever has borrowed it (mapcap_lend) stopped */
void profile_live_stop(void);
/* a state was loaded into the game (second_state_loaded) */
void profile_state_loaded(void);
/* The ROM being played (its code and CRC32; NULL: none): a known colour
 * patch's result gets its profile with the colours it changes swapped */
void profile_set_rom(const char* gameCode, uint32_t crc);
/* The profiles' own workers (Mega Man Battle Network's and Baldur's Gate's
 * maps, Mario Pinball Land's HUD layout) called off and joined, their copies
 * closed and their jobs and maps freed: as the game ends (second_close), and
 * again at any time */
void profiles_shutdown(void);
/* A patch GBA DS knows (docs/patches.md, src/dumps_data.h), by its file's
 * checksum: the CRC32 of the file without its last four bytes, and its size */
typedef struct {
	char code[5];      /* the release it's for ("" if not known) */
	uint32_t id;
	uint32_t size;
	uint32_t base;     /* the ROM it's made for (0: any of the release's, or not known) */
	uint32_t result;   /* the ROM it makes from that (0: not known) */
	const char* kind;  /* "colour", "voice removal", "translation"... */
	const char* name;
	const char* baseName; /* the base's No-Intro name, or "the game with <patch>" */
	bool tested;       /* the game's cases pass on the result */
} KnownPatch;
/* the n-th entry for a patch file (one per ROM it's made for), or NULL */
const KnownPatch* profile_patch(const uint8_t* file, size_t size, int n);
/* For hud.fadeLit: the game's fade of its whole screen, whichever way it's made (BLDY, the whole palette, or nothing
 * on between two scenes). 256: none on */
int screen_fade_lit(Emu* live, int* white);
/* How much of the game screen isn't black, 0 to 256 (a wipe with nothing to draw its shape on: the fade in its place), and
 * its brightest channel, 0 to 255 */
int screen_uncovered(Emu* live, int* most);
bool memprobes_match(const MemProbe* list, int n, Emu* e);
/* the profile's virt (set when a game's map capture starts): MemProbe
 * addresses from 0xF0000000 */
extern uint32_t (*memprobe_virtual)(Emu* e, uint32_t addr);

/* The last map picture taken of the place being played (a GBA screen's), or NULL: for hud.place and virt, which run
 * beside the game (Klonoa: Empire of Dreams: a vision's name on the game screen's strip, KEOD-3). Set by hud.c */
extern const uint32_t* profilesMapPic;
/* the full screen patch's marker in the game being played, if it has one (GEN-42), for a profile that moves its HUD itself.
 * Set by hud.c as the game starts */
extern EmuFull profilesFull;

#endif
