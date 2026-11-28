/* Cheats from libretro-database, downloaded on the player's request
 * (Cheats > "Download cheats from libretro"; docs/CHEATS.md).
 *
 * GBA DS's list of libretro's Game Boy Advance cheat files
 * (cheats-index/gba.txt in GBA DS's repository, made by
 * tools/make_cheat_index.py: each file with the game codes it is for) is
 * fetched once a run, like the widescreen list. A game's files are the ones
 * listed with its game code, else the ones cheats.c's title matching picks;
 * they come from libretro-database's own master branch (so a refresh gets
 * its newest codes) into <assetDir>/cheats/libretro/, under libretro's names,
 * and libretro/codes.txt records which game code each was fetched for, so
 * cheats_load finds them for a ROM whatever its file is called. */
#ifndef GBADS_CHTDL_H
#define GBADS_CHTDL_H

#include <stdbool.h>
#include <stddef.h>

/* the download is offered in this build (not the web player; not Android yet,
 * whose cheats live in its own folder) */
bool chtdl_built(void);
/* fetch the list in the background, once a run (cached in stateDir) */
void chtdl_refresh(const char* stateDir);
/* files fetched for this game code before that are still there */
int chtdl_have(const char* cheatsDir, const char* gameCode);
/* finds this game's files in the list (fetching the list first if it hasn't
 * come yet) and downloads them, replacing the ones fetched before. Returns
 * how many, 0 when libretro has none for the game, -1 when it failed (err
 * says why, for the player). Blocking. */
int chtdl_fetch(const char* cheatsDir, const char* romPath, const char* gameCode, char* err, size_t errSize);

#endif
