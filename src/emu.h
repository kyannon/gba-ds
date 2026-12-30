/* Thin wrapper around a libmgba core. */
#ifndef GBADS_EMU_H
#define GBADS_EMU_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifdef GBADS_ARMGBA
#include "emu_fb_armgba.h" /* (EMU_FB_ARMGBA_FIELDS) */
#endif

#define GBA_W 240
#define GBA_H 160

/* GBA key bits as used by mCore::setKeys */
enum {
	K_A = 1 << 0,
	K_B = 1 << 1,
	K_SELECT = 1 << 2,
	K_START = 1 << 3,
	K_RIGHT = 1 << 4,
	K_LEFT = 1 << 5,
	K_UP = 1 << 6,
	K_DOWN = 1 << 7,
	K_R = 1 << 8,
	K_L = 1 << 9,
};

struct mCore;

/* the sunlight a cartridge's sun sensor reads (0-10; Boktai) */
extern int emu_solar_level;

/* The player's own GBA BIOS (issue #78; off unless Settings > System turns it on): the file's
 * path, or "" to run games with mGBA's built-in one, as always. emu_open gives it to every core. */
extern char emu_bios_path[512];
/* The Game Boy Player (issue #85; Settings > Controls, game_boy_player, off by default): the game
 * being played (only it: the copy emu_open gives sound) runs as on a Game Boy Player, so a game that
 * looks for one at its boot finds it and rumbles through it (Mario & Luigi: Superstar Saga, Pokemon
 * Pinball: Ruby & Sapphire, Super Mario Advance 4; the first and last also take their Game Boy
 * Player colours). Read by emu_open and emu_reset: it counts from the game's next start. A state
 * keeps how the game was when it was saved. */
extern bool emu_gbp;
typedef enum { BIOS_FILE_OK, BIOS_FILE_MISSING, BIOS_FILE_SIZE, BIOS_FILE_NOT_BIOS, BIOS_FILE_BROKEN } BiosFile;
BiosFile emu_bios_check(const char* path);

/* A sprite to leave out when drawing (e.g. a HUD mini-map): matches when its
 * top-left corner is inside x0..x1 / y0..y1 (y may be negative), its tile
 * number is within tileMin..tileMax and its priority equals prio. */
typedef struct SpriteRule {
	int x0, y0, x1, y1;
	int tileMin, tileMax;
	int prio; /* -1: any */
	unsigned palMask; /* the palettes it applies to (bit n: palette n); 0: any */
	unsigned tagged; /* only sprites (not rotated ones) with one of these
	                  * attr1 bits (9-11, unused there) set: tags a ROM patch
	                  * adds (profiles.h romPatch) */
	unsigned shapes : 16; /* the shapes and sizes it applies to (bit shape * 4 +
	                  * size, as in the sprite's attributes: bit 2 is 32x32,
	                  * bit 8 8x16); 0: any (Lady Sia: its HUD pieces, not
	                  * the level's things that pass the same places) */
	unsigned modes : 3; /* the modes it applies to (bit 0 normal, 1 semi-transparent,
	                     * 2 the sprite window); 0: any (WarioWare, Inc.: its windows stay) */
	unsigned plain : 1; /* only sprites that aren't rotated or scaled (Banjo-Pilot: the racers' heads, not the
	                     * rotated effects drawn over the same corner); in shapes' word, so a rule stays 40 bytes */
} SpriteRule;

typedef struct Emu {
	struct mCore* core;
	uint32_t* fbRaw; /* the core's own: GBA_W * GBA_H, mGBA native 32-bit color (XBGR8888, i.e. bytes R,G,B,X). Everything else goes through emu_fb() and the rest below */
#ifdef GBADS_ARMGBA
	EMU_FB_ARMGBA_FIELDS
#endif
	/* The core's platform (mPlatform: mPLATFORM_GBA, mPLATFORM_GB). A Game Boy / Game Boy Color game
	 * (issue #77) draws its 160x144 picture centred in the same GBA_W x GBA_H frame, at (picX, picY),
	 * so the rest of the app sees a GBA-sized picture; for a GBA game it is the whole frame. */
	bool gbBorder;    /* running as a Super Game Boy with its border (GB-12): the core draws the 256x224 picture into sgbFb */
	uint8_t* gbBorderDefault; /* mGBA's own frame's memory as the core starts it: the border is black while the game has not sent its own */
	bool gbBorderOwn;         /* the game has sent its own border */
	uint32_t* sgbFb;  /* SGB_W x SGB_H, the border with the game's window in it (fb has the window alone, as ever) */
	bool gbSgbHeader; /* the cartridge supports the Super Game Boy (0x146 = 3, not Game Boy Color alone) */
	bool gbTilt; /* the cartridge has a tilt sensor (MBC7, 0x147 = 0x22: GB-17) */
	bool gbSgb; /* a Game Boy game running as a Super Game Boy (GB-11): it supports one and its colours are the SGB's */
	int gbKind; /* a Game Boy game: 0 made for the plain Game Boy, 1 for either (dual-mode), 2 for the Game Boy Color alone */
	int platform;
	int picX, picY, picW, picH;
	char gameCode[5];
	uint32_t romCrc; /* the ROM's CRC32, as loaded, patched if it was (profile_dump) */
	int patch; /* PatchResult (patch.h): a patch file beside the ROM, and whether it was applied (GEN-9) */
	char patchName[256]; /* the applied patches' file names, " + " between (or the one that wasn't) */
	char patchSkipped[256]; /* (PATCH_PARTIAL) the ones left out, " + " between */
	uint32_t fileCrc; /* the ROM file's own CRC32, before the patch */
	bool audio;
	void* rumble; /* the live game's rumble (emu_rumble_level), NULL for the hidden copies */
	void* gyro; /* the cartridge's gyro source (emu_set_gyro): every GBA core has one, resting until it is given a value */
	unsigned long frames; /* frames run (emu_frame), for timing the captures */
	unsigned long blindFrames; /* of them, run without drawing (emu_frame_blind) */
	/* a hidden copy's capture called off (mapcap_cancel): while it's set,
	 * frames don't run, so whatever the capture waits for gives up at
	 * once; emu_cancelled says so, so it keeps nothing of that run */
	volatile bool* cancel;
	const struct EmuGbHook* gbHook; /* (GB-18) a Game Boy game's routine run with no time passing (emu_frame), NULL: none */
} Emu;

/* The picture is read and painted through these, never through fbRaw: a core may keep it some other way than as
 * GBA_W x GBA_H words in a row (the 3DS port's armGBA: 3ds/emu/emu_fb_armgba.h has its own). */
#ifdef GBADS_ARMGBA
#define EMU_FB_ARMGBA_ACCESSORS
#include "emu_fb_armgba.h"
#else
/* whether there is a picture (a core is open) */
static inline bool emu_fb_ready(const Emu* e) {
	return e->fbRaw != NULL;
}
/* the picture, GBA_W x GBA_H in rows of GBA_W: to read */
static inline uint32_t* emu_fb(Emu* e) {
	return e->fbRaw;
}
/* the picture as the core has it, and how many words apart its rows are: for handing on whole, where the rows' own
 * spacing can be kept (the game's texture) */
static inline const uint32_t* emu_fb_rows(Emu* e, int* pitch) {
	*pitch = GBA_W;
	return e->fbRaw;
}
/* all of it copied to dst (GBA_W * GBA_H words), and whether it is the same as px */
static inline void emu_fb_copy(Emu* e, uint32_t* dst) {
	memcpy(dst, e->fbRaw, GBA_W * GBA_H * sizeof(uint32_t));
}
static inline bool emu_fb_same(Emu* e, const uint32_t* px) {
	return !memcmp(px, e->fbRaw, GBA_W * GBA_H * sizeof(uint32_t));
}
/* one pixel: at x, y, or by its number (row after row, GBA_W to a row) */
static inline uint32_t emu_pixel(Emu* e, int x, int y) {
	return e->fbRaw[y * GBA_W + x];
}
static inline uint32_t emu_pixel_n(Emu* e, int i) {
	return e->fbRaw[i];
}
/* painting over it: one pixel, n pixels of a row from px, or the whole picture (GBA_W * GBA_H words) */
static inline void emu_fb_put(Emu* e, int x, int y, uint32_t c) {
	e->fbRaw[y * GBA_W + x] = c;
}
static inline void emu_fb_put_run(Emu* e, int x, int y, const uint32_t* px, int n) {
	memcpy(&e->fbRaw[y * GBA_W + x], px, (size_t) n * sizeof(uint32_t));
}
static inline void emu_fb_set(Emu* e, const uint32_t* px) {
	memcpy(e->fbRaw, px, GBA_W * GBA_H * sizeof(uint32_t));
}
/* the bright samples of the frame just made (second.c's frame_is_dark), if the core counted them as it drew: else -1 */
static inline int emu_bright_samples(Emu* e) {
	(void) e;
	return -1;
}
#endif
/* game.c's frame_is_dark samples every EMU_DARK_STEP-th pixel from the first and counts the bright ones. */
#define EMU_DARK_STEP 7
static inline bool emu_bright(uint32_t c) {
	return (((c & 0xFF) + ((c >> 8) & 0xFF) * 2 + ((c >> 16) & 0xFF)) >> 2) > 40;
}


/* savePath may be NULL (no battery save attached). */
bool emu_open(Emu* e, const char* romPath, const char* savePath, bool audio);
void emu_set_cpu_speed(Emu* e, int percent); /* a profile's cpuSpeed (cpu-speed.patch) */
bool emu_cpu_speed_supported(void);           /* false where the core can't (no cpu-speed.patch; the 3DS's armGBA) */
/* armGBA (the 3DS): how many threads draw the game opened with sound next, 1 or 2
 * (render_workers); libmgba draws on the emulator's thread and leaves it be. */
extern int emuRenderWorkers;
/* (3DS: the game will have a hidden copy (map captures): its recompiler leaves
 * the heap more room, set before emu_open) */
extern bool emuHiddenCopy;
/* (3DS: heap the game's profile wants for a live picture of its own (MapProfile.liveRoom), set with it) */
extern size_t emuLiveRoom;
/* there are this many bytes of the heap to spare (always, but on the 3DS) */
bool emu_heap_spare(size_t bytes);
/* (the 3DS's emulator) the core's compiled code let go, for its memory: compiled again as it runs */
void emu_code_drop(Emu* e);
/* While on, this thread's emu_open loads the ROM file as it is: no patch
 * beside it, none planned (the logo of a game whose logos are per ROM file
 * is its unpatched file's). */
void emu_open_unpatched(bool on);
/* ROMs may also be in a .zip or .7z (the first GBA ROM inside is used). */
bool emu_is_rom_name(const char* name);   /* .gba, .gb, .gbc (.sgb .dmg .cgb), .zip, .7z */
bool emu_is_archive_name(const char* name); /* .zip, .7z */
/* Reads the first n bytes of the ROM header (n <= EMU_HEADER_MAX: 0x150 reaches the end of a Game
 * Boy header), from inside an archive if need be. */
#define EMU_HEADER_MAX 0x150
bool emu_rom_header(const char* path, uint8_t* out, size_t n);
/* The game's 4-letter code from a header read with emu_rom_header (n >= EMU_HEADER_MAX): a GBA game's
 * own; a Game Boy / Game Boy Color game's made from its header ("g" or "c" + 3 characters, lower case:
 * issue #77). Its title (up to 15 characters, unprintable ones "_"). */
/* Is the game a Game Boy / Game Boy Color one (issue #77)? */
bool emu_is_gb(const Emu* e);
int emu_gb_kind(const Emu* e); /* Emu.gbKind */
bool emu_gb_sgb(const Emu* e);  /* Emu.gbSgb */
bool emu_gb_sgb_header(const Emu* e); /* Emu.gbSgbHeader */
/* the Super Game Boy's picture (GB-12): 256x224, the game's 160x144 window at (48, 40) */
#define SGB_W 256
#define SGB_H 224
#define SGB_WIN_X 48
#define SGB_WIN_Y 40
void emu_gb_border_wanted(bool on); /* before emu_open: Display > Game Boy border = Super Game Boy */
bool emu_gb_border(const Emu* e);   /* the game runs with its border (Emu.gbBorder) */
const uint32_t* emu_gb_border_px(const Emu* e); /* SGB_W x SGB_H, or NULL */
bool emu_rom_code(const uint8_t* h, size_t n, char code[5]);
/* emu_rom_code for the ROM file at path; a GBA header with no code (4 zero bytes) gets the code
 * its dump is filed under, if the whole file's CRC32 is a known one (profile_codeless) */
bool emu_rom_file_code(const char* path, char code[5]);
void emu_rom_title(const uint8_t* h, size_t n, char title[17]);
void emu_close(Emu* e);
void emu_frame(Emu* e, uint32_t keys);

/* Rumble (issue #83): how hard the game is asking its motor to run right now, 0 to 1
 * (the share of the last frame it was on). Cartridge rumble (Drill Dozer, WarioWare
 * Twisted, and romhacks that use the same pin) lands here; Game Boy Player rumble
 * (Mario & Luigi, Pokemon Pinball R&S, SMA4) doesn't reach it yet, see
 * docs/TESTING.md. Only the live game (emu_open with audio) has it, 0 otherwise.
 * May be read from another thread than the one running frames. */
float emu_rumble_level(const Emu* e);
bool emu_gbp_found(const Emu* e); /* the game found a Game Boy Player (at its boot, or in the state it was loaded from) */
/* The same without drawing it (the picture stays the last one drawn): for waits on
 * a hidden copy. */
void emu_frame_blind(Emu* e, uint32_t keys);
/* A frame the second-screen module won't step (a libretro frontend's
 * speculative frame or replay, whose state is thrown away or run again):
 * emu_frame, with what the HUD split carries from one frame to the next as
 * it was before it (a one-frame grab asked for, done into a buffer of its
 * own and still asked for; whether one was done; the band's last rows and
 * the layers' settings outside it; emu_hud_bg's still choice and what it
 * holds), and Emu.frames too, so the next frame run with emu_frame sees what
 * it would have without this one. */
void emu_frame_aside(Emu* e, uint32_t keys);
/* the cartridge has a sun sensor (Boktai) */
/* background work on the caller's thread (map captures, logo extraction, the
 * profiles' workers, the climb copy's pictures waited for): exact runs.
 * Off unless set (or GBADS_SYNC=1 at the start). See emu.c. */
void emu_set_sync_work(bool on);
bool emu_sync_work(void);
bool emu_has_solar(Emu* e);
/* The cartridge's gyro reading for the frames to come, in mGBA's units (WarioWare: Twisted!):
 * 0 is at rest, 2^21 a count of the cartridge's 12-bit sample. Only that game reads it. */
void emu_set_gyro(Emu* e, int32_t value);
/* (GB-17) the tilt a Game Boy cartridge's sensor reads (MBC7), in counts of its sample: x the right
 * edge down, y the top edge down (away from the player), 0 level, about 0x70 the earth's pull */
void emu_set_tilt(Emu* e, int x, int y);
bool emu_gb_tilt(const Emu* e); /* the game's cartridge has one */
/* what the two above were last given, as the cartridge reads it (gyro, tilt x, tilt y), and given back:
 * a recorded session's (record.h, tools/replay.c) */
void emu_motion(const Emu* e, int32_t v[3]);
void emu_motion_set(Emu* e, const int32_t v[3]);
bool emu_has_clock(Emu* e); /* the cartridge has a clock (the time of day) */
uint32_t emu_ram_crc(Emu* e); /* a checksum of the game's work RAM */
/* true while this core's capture has been called off (Emu.cancel) */
bool emu_cancelled(const Emu* e);
void emu_reset(Emu* e);

size_t emu_state_size(Emu* e);
/* a word of EWRAM or IWRAM in a saved state set to `word`, only if it holds `orig` */
bool emu_state_patch32(Emu* e, void* state, uint32_t addr, uint32_t orig, uint32_t word);
/* (GB-18) a part of a Game Boy game's RAM: addr as emu_read8 takes it (GB_BANK for a work RAM bank) */
typedef struct { uint32_t addr; uint16_t len; } EmuGbRange;
bool emu_gb_state_keep(Emu* e, void* into, const void* from, bool vram, const EmuGbRange* ram, int n);
/* (GB-18) A place in a Game Boy game's program: an address, and its ROM bank from 0x4000 up. */
typedef struct { uint16_t pc; uint8_t bank; } EmuGbAt;
/* A routine of the game's that emu_frame runs with no time passing on the Game Boy, its screen reading as off, the
 * routines in `skip` returned from at once: Pokemon Pinball's load of a field's other half. The program and its memory
 * are the game's own. armed: whether this frame may come to it (it is looked for one instruction at a time then);
 * before, after: called as it is reached and once it has returned. */
typedef struct EmuGbHook {
	EmuGbAt at;
	const EmuGbAt* skip;
	int nskip;
	bool (*armed)(Emu* e);
	void (*before)(Emu* e);
	void (*after)(Emu* e);
} EmuGbHook;
/* a Game Boy core's own memory, to read and write in place (NULLs for a GBA core) */
typedef struct {
	uint8_t *wram, *hram, *vram, *oam, *io; /* 0x8000 (8 banks), 0x7F, 0x4000 (2 banks), 0xA0, 0x80 */
	uint16_t* pal;                          /* 32 colours of the background, 32 of the sprites */
} EmuGbMem;
EmuGbMem emu_gb_mem(Emu* e);
/* A copy's routine called with no time passing and no interrupts, its screen reading as off: at most `ticks` machine
 * cycles of it now; true once it has returned. *busy: false to start it, true while there is more of it to run. */
bool emu_gb_call(Emu* e, EmuGbAt at, const EmuGbAt* skip, int nskip, long ticks, bool* busy);
/* While map is set, the addresses of work RAM (0xC000 to 0xDFFF, a byte each) that calls read before writing them are
 * marked in it; fresh: what was written before now is forgotten. */
void emu_gb_watch_reads(uint8_t* map, bool fresh);
/* Rows y0 to y1 - 1 of the Game Boy's screen drawn from the memory given, with e's renderer (a copy's, that runs no
 * frames of its own), into a GBA frame at the Game Boy picture's place. */
typedef struct { const uint8_t *vram, *oam; const uint16_t* pal; uint8_t lcdc, scx, scy, wx, wy; } EmuGbScene;
void emu_gb_draw(Emu* e, const EmuGbScene* s, int y0, int y1, uint32_t* frame);
bool emu_state_save(Emu* e, void* buf);
bool emu_state_load(Emu* e, const void* buf);
/* Rewind (mGBA's, one buffer of `entries` states for one core): append a
 * state now and then while playing; each step goes back one of them
 * (false when there are none left). */
void emu_rewind_init(Emu* e, size_t entries);
void emu_rewind_deinit(void);
void emu_rewind_append(Emu* e);
bool emu_rewind_step(Emu* e);
size_t emu_rewind_count(void);

/* Full savestates (including battery data) on disk. Loading (and the
 * functions below) take GBA DS's / mGBA's own files and RetroArch's (and
 * BananaFront's: RASTATE, compressed or not) with its mGBA core's state. */
typedef enum {
	STATE_FORMAT_MGBA,           /* mGBA's own (GBA DS's states) */
	STATE_FORMAT_RETROARCH,      /* RetroArch's, uncompressed */
	STATE_FORMAT_RETROARCH_RZIP, /* RetroArch's, compressed (its savestate_file_compression) */
} StateFormat;
typedef enum {
	STATE_FILE_NONE,       /* no such file */
	STATE_FILE_MGBA,       /* mGBA's own */
	STATE_FILE_RETROARCH,  /* RetroArch's, with its mGBA core's state */
	STATE_FILE_OTHER_CORE, /* another emulator's (RetroArch's gpSP, VBA-M...): not loadable */
	STATE_FILE_UNREADABLE, /* compressed in a way GBA DS can't read, or damaged */
} StateFileKind;
bool emu_state_save_file(Emu* e, const char* path); /* (mGBA's format, nothing of GBA DS's own) */
/* extra: GBA DS's own data kept inside it (mGBA's extra data, a tag of
 * its own: other emulators skip it), or NULL */
bool emu_state_save_file_as(Emu* e, const char* path, const void* extra, size_t extraN, StateFormat fmt);
bool emu_state_load_file(Emu* e, const char* path);
/* what's in a state file; *fromGbads (may be NULL): it has GBA DS's own data (saved by GBA DS) */
StateFileKind emu_state_file_kind(Emu* e, const char* path, bool* fromGbads);
/* Why mGBA refuses a state of the GBA BIOS's kind (issue #78): a state saved while the
 * CPU was inside the real GBA BIOS (the waits for the next frame, the interrupt
 * handler) can't go on in a core without that BIOS, nor a state saved without it in
 * a core that has it. Called after emu_state_load_file failed; BIOS_REFUSAL_NONE
 * when that isn't why (nothing else of mGBA's refusals is told apart). */
typedef enum {
	BIOS_REFUSAL_NONE,
	BIOS_REFUSAL_STATE_HAS_BIOS, /* saved with the official BIOS, this core runs without it */
	BIOS_REFUSAL_CORE_HAS_BIOS,  /* saved without it, this core runs the official one */
} BiosRefusal;
BiosRefusal emu_state_file_bios_refusal(Emu* e, const char* path);
/* The CRC32 of the ROM a state file was saved with (mGBA keeps it in the
 * state's header); false if it isn't a GBA state */
bool emu_state_file_rom_crc(const char* path, uint32_t* crc);
/* How many frames the game in a state file had run since it was switched on. */
bool emu_state_file_frames(const char* path, uint32_t* frames);
/* GBA DS's own data kept inside a state file, as a malloc'd copy (NULL: none) */
void* emu_state_file_get_extra(Emu* e, const char* path, size_t* n);
/* The same in memory (a libretro core's retro_serialize / retro_unserialize):
 * the bytes of a state file in mGBA's format (STATE_FORMAT_MGBA, extra kept
 * inside as there), malloc'd, *n bytes, NULL on failure; loading them, as
 * emu_state_load_file loads a file (its battery save left as it is); and the
 * extra data inside such bytes, malloc'd (NULL: none). */
uint8_t* emu_state_save_mem(Emu* e, const void* extra, size_t extraN, size_t* n);
bool emu_state_load_mem(Emu* e, const void* b, size_t n);
void* emu_state_mem_get_extra(Emu* e, const void* b, size_t bn, size_t* n);
/* The same bytes without mGBA's metadata (when the state was made, and what
 * made it), as mGBA's own libretro core makes its states: the same moment
 * gives the same bytes (run-ahead; netplay compares states' CRCs between
 * players). emu_state_max_size: the most bytes either makes for this game
 * from now until it closes, with extraN up to extraMax: a frontend sizes its
 * state buffer once (emu_state_load_mem and emu_state_mem_get_extra ignore
 * the zeros after a state's bytes). */
uint8_t* emu_state_save_mem_no_metadata(Emu* e, const void* extra, size_t extraN, size_t* n);
size_t emu_state_max_size(Emu* e, size_t extraMax);
/* Loading such bytes with their battery save written into the game's at
 * once. emu_state_load_mem, as mGBA loads a player's state, masks the game's
 * save with the state's copy instead (the save chip set up again, the game's
 * save written only once the game's next write to the copy has settled, or
 * at a reset). A frontend's own states (run-ahead, netplay) load every
 * frame: through this, the chip's state (a Flash write under way) and the
 * battery save the frontend writes out follow the state. A player's load
 * keeps emu_state_load_mem. */
bool emu_state_load_mem_through(Emu* e, const void* b, size_t n);

/* The whole ROM file (inside a .zip / .7z too), malloc'd; NULL on failure. */
uint8_t* emu_rom_read_all(const char* path, size_t* size);
/* The ROM as it's played: patched when a patch file beside it fits (GEN-9).
 * *patch: PatchResult; patchName (if not NULL, 256 bytes): the patch file's
 * name; *fileCrc (if not NULL): the ROM file's CRC32 before any patch.
 * malloc'd, NULL if the ROM can't be read. */
uint8_t* emu_rom_read_played(const char* path, size_t* size, int* patch, char* patchName, uint32_t* fileCrc);
/* The patches a game is played with (GEN-9), in order: whatever opens that
 * ROM from now on gets them; a NULL rom or no files: none planned (then the
 * patch file beside a ROM, if any). */
/* A Game Boy game's colours (GB-6, GB-7), set before emu_open: colors is mGBA's gb.colors
 * (0 none, 1 the Game Boy Color's palette for the game, 3 the Super Game Boy's else that);
 * rgb: four 0xRRGGBB shades for the whole picture (NULL: not used); mono: a dual-mode game
 * as on a plain Game Boy. The defaults are GB-1's. */
void emu_gb_colours(int colors, const uint32_t* rgb, bool mono);
void emu_patch_plan(const char* rom, char files[][1024], int n);
/* The ROM with the patches given applied, in order (the game list's
 * checksum of each game as it would be played) */
uint8_t* emu_rom_read_patched(const char* path, char files[][1024], int n, size_t* size, int* patch, char* patchName);
/* The battery save in memory (a libretro core's RETRO_MEMORY_SAVE_RAM, as
 * mGBA's libretro core keeps it): the game opened with no savePath, then
 * before its first frame given buf (size bytes: 128 KB, GBA_SIZE_FLASH1M, set
 * to 0xFF and filled from the frontend's save), which the game reads and
 * writes in place. emu_save_memory_size: how much of it is the save (all of
 * it until the game's save type is known), as that core reports it.
 * emu_save_clock_size: the bytes after it that hold a Game Boy cartridge's
 * clock (MBC3's: mGBA keeps it there, that core's RETRO_MEMORY_RTC), else 0. */
bool emu_save_memory(Emu* e, void* buf, size_t size);
size_t emu_save_memory_size(Emu* e);
size_t emu_save_clock_size(Emu* e);
/* A memory region of the running game (GBA address >> 24: 2 EWRAM, 3 IWRAM,
 * 0xE save RAM), or NULL. */
uint8_t* emu_memory(Emu* e, int region, size_t* size);
/* emu_read* / emu_write*: an address in the game's own memory map: a GBA game's 32-bit one; a Game
 * Boy game's 16-bit one (the bank it has switched in), or GB_BANK(bank, addr) for that address in
 * the given bank whichever is switched in: the Game Boy Color's work RAM 0xD000 (banks 1 to 7), its
 * VRAM 0x8000 (0, 1), the cartridge's RAM 0xA000 and ROM 0x4000 (GB-16, docs/GAME-BOY.md). */
#define GB_BANK(bank, addr) ((uint32_t) ((bank) + 1) << 16 | ((uint32_t) (addr) & 0xFFFF))
uint8_t emu_read8(Emu* e, uint32_t addr);
uint16_t emu_read16(Emu* e, uint32_t addr);
uint32_t emu_pc(Emu* e); /* the CPU's program counter now (a GBA core's; 0 otherwise) */
bool emu_hud_vofs_drawn(Emu* e, int bg, uint16_t* out);
bool emu_hud_map_drawn(Emu* e, int bg, uint16_t* out);
uint32_t emu_read32(Emu* e, uint32_t addr);
void emu_write8(Emu* e, uint32_t addr, uint8_t value);
void emu_write16(Emu* e, uint32_t addr, uint16_t value);
void emu_write32(Emu* e, uint32_t addr, uint32_t value);

/* Pull up to maxFrames stereo frames of audio; returns frames read. */
size_t emu_audio_read(Emu* e, int16_t* out, size_t maxFrames);
unsigned emu_audio_rate(Emu* e);

/* tools/png.c (host tools only) */
bool write_png(const char* path, const uint32_t* px, int w, int h, int stride);

/* Hide sprites matching any of the n rules (n = 0 turns it off). Display only:
 * the game's memory and state are untouched. One emulator at a time. */
void emu_hide_sprites(Emu* e, const SpriteRule* rules, int n);
void emu_keep_sprites(Emu* e, const SpriteRule* rules, int n);
void emu_hide_grouped(Emu* e, bool on);
/* Also hide the sprites whose attributes 0-2 are exactly one of these
 * (Pokemon Pinball's live view: what the other copy draws on its screen). */
void emu_hide_exact(Emu* e, const uint16_t (*attrs)[3], int n);
/* Which layers are drawn: bits 0-3 BG0-3, bit 4 sprites (0x1F = all). Takes
 * effect when the display registers are next written (e.g. a state load). */
void emu_layers(Emu* e, unsigned mask);
void emu_windows(Emu* e, bool on);
/* Pictures compared pixel by pixel as a whole (a layer's picture against
 * the backdrop's, emu_layers 0): the fourth byte of each pixel tells the
 * backdrop's from a layer's or sprite's, so a pixel drawn the backdrop's
 * colour still differs. mGBA's pictures always have it (its renderer's
 * flags); armGBA's only between on and off (each frame drawn twice). */
#ifdef GBADS_ARMGBA
void emu_mark_backdrop(Emu* e, bool on);
#else
static inline void emu_mark_backdrop(Emu* e, bool on) {
	(void) e, (void) on;
}
#endif
/* Widescreen patches (docs/WIDESCREEN.md): the marker a GBA DS
 * widescreen patch puts in the ROM, and the wider (or taller) picture it asks
 * for. */
#define WIDE_MARGIN_MAX 64
typedef struct {
	bool found;
	int num, den;    /* the aspect ratio, as the patch names it (16:9) */
	int w, h;        /* the picture: 284 x 160 for 16:9 */
	uint32_t offset; /* where the marker is in the ROM */
} EmuWide;
bool emu_wide_parse(const uint8_t* rom, size_t size, EmuWide* out);
/* the picture for a ratio (as tools/widescreen.py's): one axis the GBA's */
bool emu_wide_ratio(int num, int den, EmuWide* out);
/* the game's ROM as loaded (patched) */
bool emu_wide_find(const Emu* e, EmuWide* out);
/* Draws the margins from now on (the game's own core, once per open). */
bool emu_wide_on(Emu* e, const EmuWide* w);
/* On with another picture, or off (w NULL or not found), while the game runs
 * (the wide web player's choice). */
bool emu_wide_set(Emu* e, const EmuWide* w);
bool emu_wide_active(void);
int emu_wide_w(void);
int emu_wide_h(void);
/* The whole picture: centre (GBA_W x GBA_H, the game's frame as shown) with
 * the margins around it; emu_wide_w() pixels a row. centre itself when off. */
const uint32_t* emu_wide_compose(const uint32_t* centre);
/* HUD split (Mario Kart): while on, the BG layers in bgMask (bit 0 = BG0)
 * and the sprites matching any of objs are left out of the game picture and
 * drawn alone into hud (GBA_W x GBA_H, kept by the caller while the core is
 * open; emu_hud_clear where there's nothing). Can be called again while on
 * to change what moves. Renders nothing extra while off. */
bool emu_hud_split(Emu* e, bool on, unsigned bgMask, const SpriteRule* objs, int nObjs, uint32_t* hud);
/* While split (call after emu_hud_split): one block of the scenery, a BG
 * layer among `layers` (bit n: BGn), laid still across buf (GBA_W x GBA_H,
 * emu_hud_clear where it's see-through) by a third renderer, which leaves the
 * game's picture as it is. The block is the whole 16 x 16 square of a
 * pattern the layer repeats every 16 tiles (front to back); none: the
 * backdrop colour alone. layers 0: off. Text BGs of 32 x 32 tiles. */
void emu_hud_bg(Emu* e, unsigned layers, uint32_t* buf);
/* While split (call after emu_hud_split): BG layer bg's pixels in palette entries lo..hi, inside x0..x1, y0..y1, go
 * the other way from the rest of the layer: toHud, a layer the game keeps, to the HUD (what's behind them on the game
 * instead, drawn without sprites: TOCA World Touring Cars' rev needle, drawn into its kerbs' layer); else, a layer in
 * bgMask, back onto the game over everything there (SEGA Rally Championship's snow on its HUD's layer). bg < 0: off */
void emu_hud_key(Emu* e, int bg, int lo, int hi, int x0, int y0, int x1, int y1, bool toHud);
/* emu_hud_bg has drawn a frame since it was turned on */
bool emu_hud_bg_drawn(void);
/* 1 a block, 0 the backdrop (none repeats), -1 no scenery on screen (a level restarting) */
int emu_hud_bg_still(void);
/* false: the still picture is picked afresh each frame (as a level opens); true: the one picked is kept */
void emu_hud_bg_still_hold(bool hold);
/* An area's own block for the still picture: the layers to take it from (0: emu_hud_bg's) and the block, w x h
 * tiles given by blk (its entries, row by row), taken once the layer draws all of its tiles; with colours, the
 * block's palette bank colourBank always those 16 colours (one set of a bank the game cycles: the same picture
 * whenever it is taken) */
typedef struct {
	unsigned layers;
	uint8_t w, h;
	const uint16_t* blk;
	uint8_t colourBank;
	const uint16_t* colours;
} StillPick;
/* the area's own block, as each frame starts (NULL: none) */
void emu_hud_bg_still_pick(const StillPick* pick);
/* the game's own backdrop colour (palette entry 0), as the pictures have it, low 24 bits; while split */
uint32_t emu_backdrop(void);
/* The HUD picture's 'no pixel here' colour (the parts of the screen the
 * HUD doesn't cover), low 24 bits: compare with (pixel & 0xFFFFFF). */
uint32_t emu_hud_clear(void);
/* While split: the game screen's backdrop is drawn in emu_hud_clear's colour too (not a first target of a brightness
 * blend), so a picture can be put wherever the game draws nothing (profile hud.gameBack); the game's palette and
 * registers are untouched. false: this core can't (armGBA), so hud.gameBack stays off */
bool emu_hud_game_backdrop(Emu* e, bool on);
/* While split: render the next frame's BG layers in bgMask (no sprites)
 * into buf instead of the HUD (the HUD buffer keeps the last frame).
 * emu_hud_grabbed says, once, that it's done. */
void emu_hud_grab(Emu* e, unsigned bgMask, uint32_t* buf);
/* the same, the BG layer whose BGxCNT is cnt as that frame starts */
void emu_hud_grab_cnt(Emu* e, uint16_t cnt, uint32_t* buf);
/* After emu_hud_grab: that grab keeps the game's backdrop colour (palette 0) line
 * by line instead of the clear colour, a sky the game paints there (Banjo-Pilot) */
void emu_hud_grab_sky(Emu* e);
/* After emu_hud_grab: that grab draws every line, where the renderer would skip those nothing has changed on (black in the
 * grab: a still scene) */
void emu_hud_grab_whole(Emu* e);
/* ... and as the game has its colours before its blending, so a fade isn't in it; false: not here (armGBA), it is. With no
 * grab asked for it only says which */
bool emu_hud_grab_plain(Emu* e);
/* While split: which of the game screen's pixels its windows hide or fade out whole (a wipe's black), as the last frame
 * drew them: how many, 30 bytes a row with the leftmost pixel in bit 0 of the first, the colour there, and whether some
 * row is only partly so (not a letterbox's bars). 0 where the renderer isn't mGBA's own. *bits NULL with some hidden: how
 * many is all that's known (armGBA), and *ragged is false for a box with the picture all round it, a message's window */
int emu_hud_wipe(Emu* e, const uint8_t** bits, uint32_t* colour, bool* ragged);
/* ... and whether they're a shape with sprites left in it */
bool emu_hud_wipe_sprites(void);
/* The HUD's renderer draws without the game's windows, from the next frame (the wipe is laid on the finished picture) */
void emu_hud_no_windows(bool on);
/* hud.redraw (the racing games): the backdrop's take draws every line, and a layer the split turns on or off
 * has the game's lines drawn again. Off: lines nothing changed on are kept, as before */
void emu_hud_redraw(bool on);
/* While split: the HUD is the BG layers at a priority below p as each frame
 * is drawn, instead of bgMask (0: bgMask again; -1: no layer). */
void emu_hud_by_priority(int prioBelow);
/* While split by priority: these BG layers (bit 0 = BG0) stay out of the
 * HUD whatever their priority (from the next frame). */
void emu_hud_keep_bgs(unsigned mask);
/* While every one of these (n, up to 2) holds as a frame starts drawing (the
 * game's vblank code done), these BG layers go into the HUD too, for that
 * frame (Dragon Ball Z: the counter's box); addresses in EWRAM, IWRAM, the I/O registers or VRAM. n 0: off.
 * any: while any one of them holds instead (Mario & Luigi: either box's
 * tile map entry). */
/* (gamePal: palette + 1; on a line where one of those layers has a tile
 * in it, the layer stays on the game there instead; 0: none)
 * (line: checked again on each line down to this one, for what the game copies
 * in while the first lines are drawn; 0: as the frame starts alone) */
void emu_hud_mem_layers(const uint32_t addr[2], const uint32_t mask[2], const uint32_t value[2], const int size[2], int n, bool any, unsigned layers, int gamePal, int line);
/* While split: both renderers see these bits of the video register at
 * addr (offset from 0x04000000) cleared, the game's register untouched
 * (Advance Wars: WININ's window 0 effects, the darkened box behind the
 * terrain info, which moves to the second screen). bits 0: none. */
void emu_hud_game_reg(uint32_t addr, uint16_t bits);
/* While split: on the lines where sprites are off (and on elsewhere: a box
 * across part of the screen, Advance Wars' conversations), the BG layers
 * set up differently from the other lines (BGxCNT) go to the HUD too;
 * with copy, they stay in the game picture as well; with watch, nothing
 * moves, the band's lines are only found (emu_hud_band_rows). Kept across
 * splits. */
void emu_hud_band(bool on, bool copy, bool watch);
/* While split: the HUD's BG layers and sprites also stay in the game
 * picture (copy) or leave it again; the HUD picture is drawn either way. */
void emu_hud_copy(Emu* e, bool copy);
/* While split: the HUD's BG layers also stay in the game picture above
 * this row (0: not at all; from the next line drawn). */
void emu_hud_copy_above(int row);
/* The split's layers leave the game only on lines above this row (0: all
 * lines); below it the game draws them where they are, at their own
 * priority (profile hud.rows: Super Mario Advance 2's status bar, its
 * layer the scenery further down in some levels). */
void emu_hud_rows(int rows);
/* while the HUD split is on: the game screen's top `rows` rows black, over everything the game draws there (0: none) */
void emu_hud_rows_black(int rows);
/* Full screen patches (docs/FULLSCREEN.md): the 32-byte marker a patch that finishes the picture under the game's HUD
 * puts in the ROM. cnt: where the game keeps the HUD's BG0CNT, 0 if the patch leaves the HUD on its rows; oam: its
 * sprite list as it goes to OAM, the first of two `stride` bytes apart; set: a halfword, which of the two is on */
typedef struct {
	bool found;
	uint32_t cnt, oam, set;
	int stride;
} EmuFull;
bool emu_full_parse(const uint8_t* rom, size_t size, EmuFull* out);
/* the game's ROM as loaded (patched) */
bool emu_full_find(const Emu* e, EmuFull* out);
/* while the HUD split is on (with emu_hud_rows): the game screen whole, no row black, and the HUD drawn from what the
 * game keeps in memory, on BG0 at no scroll (f NULL or not found: off) */
void emu_hud_full(const EmuFull* f);
/* while the HUD split is on: the game screen's top `rows` rows as the game's layers are just below them, so what lies
 * behind the HUD shows in its place (0: off) */
void emu_hud_rows_under(int rows);
/* ... and the last row there as the one above it (hud.lastRow) */
void emu_hud_last_row(bool on);
/* while the HUD split is on: from row `from` down, the BG layers in layersOff off on the game screen and each line
 * covered by tile (8x8, the picture's own format; NULL: none, the layers only off), lined up as a layer scrolled by
 * sx, sy (the rows the HUD covered on the GBA, which the game never fills: Yoshi Topsy-Turvy's, YTT-9). from 0: off */
void emu_hud_rows_fill(Emu* e, int from, unsigned layersOff, const uint32_t* tile, int sx, int sy);
/* as emu_hud_rows_fill, with a picture of rows from..GBA_H-1 (GBA_W a row) instead of the tile: painted over
 * whatever the game drew there (layersOff still turned off from row from); a pixel whose top byte is 0 is left as the
 * game draws it (Yoshi Topsy-Turvy's bar with its apples and counter covered, YTT-9) */
void emu_hud_rows_pic(Emu* e, int from, unsigned layersOff, const uint32_t* pic);
/* The HUD split also draws the sprites with exactly these attributes 0-2
 * (the game's picture keeps them); n = 0: none. */
void emu_hud_keep_exact(const uint16_t (*attrs)[3], int n);
/* The HUD's sprites drawn elsewhere in its picture (only there: the game's sprite table
 * and screen are left as they are), by their number in the sprite table: how[i] 0 as the
 * game has it, 1 with attributes 0 and 1 (place, shape, size) ab[i] (its picture and
 * palette still the game's), 2 left out. NULL: as the game has them. Mario Pinball Land:
 * the counters where the game puts them when paused (MPL-3). */
void emu_hud_place(const uint8_t how[128], const uint16_t ab[128][2]);
/* The HUD split draws the sprites in OAM slots oamIndex[i] with tile tile[i] instead of their own
 * (the game's picture and its memory are untouched); n = 0: none. */
void emu_hud_retile(const int* oamIndex, const uint16_t* tile, int n);
/* While split: when the sprite like anchor is left of x, the HUD renderer draws the sprites like group that far right
 * (GT Advance's map sliding in, whole); NULL: off. emu_hud_slid: for the last HUD picture, whether the anchor was
 * there, how far it was moved and its width. */
void emu_hud_slide(const SpriteRule* anchor, int x, const SpriteRule* group);
bool emu_hud_slid(int* dx, int* w);
/* While split: the HUD renderer's own copy of the sprite table as fn leaves it (out: a copy of oam), worked out whenever the
 * table changes; what goes to the HUD is still told by where the game has it. NULL: off. */
typedef void (*HudShiftFn)(const uint16_t (*oam)[4], uint16_t (*out)[4]);
void emu_hud_shift(HudShiftFn fn);
/* The lines the band was on in the last frame drawn split; false if none. */
bool emu_hud_band_rows(int* y0, int* y1);
/* An I/O register as last written (also the write-only ones: MOSAIC). */
uint16_t emu_io16(Emu* e, uint32_t offset);
/* fn is called as the game turns DISPCNT's page (a bitmap mode's double buffer), from inside the frame, and (false) as it
 * writes something to the byte `flag` (0: none): a picture finished, the page turned at the next vblank. NULL: no more.
 * One machine at a time (the view copy's, src/above.c). false: this core can't (armGBA) */
bool emu_page_hook(Emu* e, uint32_t flag, void (*fn)(bool turned));
/* writes an I/O register as the game would (the renderer told: a scroll
 * register takes effect from the next line drawn) */
void emu_io_write16(Emu* e, uint32_t offset, uint16_t value);
/* VRAM (96 KB), for reading tile maps. */
const uint16_t* emu_vram(Emu* e);
/* n bytes into VRAM at offset off at once (the renderer told once) */
void emu_vram_write(Emu* e, uint32_t off, const void* src, size_t n);
/* The sprite table as drawn (OAM, 1 KB): read, or written with the renderer told */
void emu_oam_read(Emu* e, uint16_t* out);
void emu_oam_write(Emu* e, const uint16_t* src);
bool emu_hud_grabbed(void);
/* Whether a new HUD picture came in since the last ask (armGBA on the 3DS
 * draws it one frame in five; libmgba every frame). */
bool emu_hud_fresh(void);
/* One frame in how many the HUD picture is drawn (1: every frame). */
int emu_hud_every(void);
/* How many frames behind the game the core's picture is: armGBA on
 * the 3DS draws a frame late (1); libmgba 0. */
int emu_frame_lag(Emu* e);
/* Work the core can do in a frame's spare time, one piece a call (armGBA on
 * the 3DS: compiling the code an earlier run of the game ran, before the game
 * gets to it); false when there's none. */
bool emu_idle_step(Emu* e);
/* A moment where a hitch doesn't matter (Mario Kart: off the race): the core
 * may tidy up (armGBA: its code memory emptied if it's over 40% full, rather
 * than when it fills in a race). */
void emu_tidy(Emu* e);

/* Cheats. emu_cheats_clear removes them all; emu_cheats_add adds one set
 * (applied every frame) from codes in RetroArch's .cht form: hex words
 * joined with '+', paired up into "XXXXXXXX YYYY" (Code Breaker) or
 * "XXXXXXXX YYYYYYYY" (GameShark / Action Replay) lines, or "XXXXXXXX:YYYY"
 * (2, 4 or 8 digits: written there as it is; one that can't be read leaves
 * its whole cheat out). type: 0 = detect,
 * else EMU_CHEAT_*. Returns the number of lines mGBA accepted. */
enum { EMU_CHEAT_DETECT = 0, EMU_CHEAT_CODEBREAKER, EMU_CHEAT_GAMESHARK, EMU_CHEAT_ACTION_REPLAY };
void emu_cheats_clear(Emu* e);
int emu_cheats_add(Emu* e, const char* name, const char* const* codes, int n, int type);

#endif
