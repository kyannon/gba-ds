/* The Patches list's logic (GEN-9), shared by the pause menu's Patches (game.c) and the
 * game list's Game options (library.c): each file in the game's patches folder tried on
 * the ROM, the rows in the order they're applied, and GBA DS's widescreen patches to
 * download (WS-6). No drawing here. */
#pragma once

#include "config.h"
#include "paths.h"
#include "profiles.h"
#include "emu.h"
#include "widedl.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { PR_RESTART, PR_SAVE, PR_STATES, PR_HEADER, PR_SUMMARY, PR_BESIDE, PR_PATCH, PR_EMPTY, PR_DOWNLOAD };
/* what each file does to the ROM on its own (worked out as the list opens) */
typedef struct {
	uint32_t from, to; /* [from, to) */
} ByteRange;
typedef struct {
	char file[256];
	char note[300];
	bool usable;       /* applies to this ROM on its own */
	ByteRange* ranges; /* (usable) the bytes it changes */
	int nRanges;
	/* a patch GBA DS knows (docs/patches.md): the ROMs it's made for, and
	 * what to say when it goes on one of them (an optional patch: on
	 * another patch's result, found when they're tried together) */
	const KnownPatch* known;
	uint32_t bases[8];
	int nBases;
	bool baseOk; /* made for this ROM (or for any of its release's) */
	char okNote[300];
	EmuWide wide; /* (WS-1) a GBA DS widescreen patch: its marker in the result */
} PatchInfo;
#define PATCH_ROWS 70
typedef struct {
	int kind;
	char file[256]; /* (PR_PATCH, PR_BESIDE) its file name */
	char label[300];
	char note[600]; /* the footer's text when it's selected */
	bool usable;    /* (PR_PATCH) can be switched on */
	int order;      /* (PR_PATCH) its place among the ones on, from 0, or -1 */
	int chain;      /* (on) 0 applies, 1 applies but shares bytes with one above, 2 fails where it is */
} PatchRow;

extern PatchChoice patchChoice;  /* as chosen (saved as it changes) */
extern PatchChoice patchStarted; /* as the game started (the game list: the same as patchChoice) */
extern char patchDir[1024];      /* the game's patches folder */
extern PatchInfo patchInfo[PATCH_ROWS];
extern int nPatchInfo;
extern bool patchBesideAt0;      /* patchInfo[0] is the file beside the ROM */
extern PatchRow patchRows[PATCH_ROWS + 8];
extern int nPatchRows, patchSel; /* the rows, and the one selected (kept on the same row by a rebuild) */
extern WideEntry wideOffer[2];
extern int nWideOffer;

/* the game the list is for: its ROM, game code and the ROM file's CRC32 */
void patchlist_set(const char* rom, const char* code, uint32_t fileCrc);
/* the screens' shapes, for the widescreen patches to offer (the game's screen first) */
void patchlist_shapes(int shape[][2], int n);
/* every patch in patchDir (and the one beside the ROM) tried on the ROM */
void patchlist_scan(const Config* cfg);
/* patchRows again from patchInfo and patchChoice (the ones on tried together, in order) */
void patchlist_rebuild(void);
PatchInfo* patch_info(const char* file);
void patch_title_type(const char* file, char* out, size_t size);
void patch_label(const char* file, const PatchInfo* pi, char* out, size_t size);
void patch_wide_alone(const char* file);
