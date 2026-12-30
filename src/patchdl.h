/* The patches in GBA DS's patch collection (GEN-39; its widescreen ones, WS-6),
 * offered for download.
 *
 * They live in a repository of their own, github.com/kyannon/gba-patches,
 * listed in its index.txt (made there by tools/index.py). The app reads that
 * list in the background, once a run, keeps it in
 * <state_dir>/patches-index.txt for when there's no network, and downloads a
 * patch the player picks into the game's patches folder, checked against the
 * list's SHA-256. Nothing about the player's games is sent: the whole list is
 * fetched, and matched here. The web and 3DS builds have no downloads:
 * everything here is a no-op there. */
#ifndef GBADS_PATCHDL_H
#define GBADS_PATCHDL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
	char code[5];
	char name[100];   /* "English translation v1.0" */
	char path[300];   /* in the repository */
	char file[256];   /* its last part: as it's saved */
	long size;
	char sha256[65];
	uint32_t crcs[8]; /* the ROM files it's made for (one at least) */
	int nCrcs;
	int num, den;     /* a widescreen patch: the screen shape it's for (0: any other patch) */
} PatchEntry;

/* fetch the list, unless it's been fetched this run or is being fetched; one
 * that failed is tried again, after a minute or at once with `now`. The kept
 * one is read at the first call. */
void patchdl_refresh(const char* stateDir, bool now);
/* read the kept list alone, nothing fetched */
void patchdl_cached(const char* stateDir);
/* goes up each time a list has been read */
int patchdl_generation(void);
/* has the list any patch for this game code (is its ROM's checksum worth working out) */
bool patchdl_known(const char* code);
/* the list's patches for this ROM file (its code and CRC32), the widescreen ones
 * left out, that the player hasn't got: not in dir (the game's patches folder) under the same name, nor
 * there or beside the ROM as the same file under another name */
int patchdl_offers(const char* code, uint32_t fileCrc, const char* dir, const char* rom, PatchEntry* out, int max);
/* has the player got e already (as patchdl_offers says) */
bool patchdl_have(const PatchEntry* e, const char* dir, const char* rom);
/* the list's widescreen patches for this ROM file, every shape, had or not */
int patchdl_wide(const char* code, uint32_t fileCrc, PatchEntry* out, int max);
/* download e into dir (blocking), checked; false and err if not */
bool patchdl_fetch(const PatchEntry* e, const char* dir, char* err, size_t errSize);

#endif
