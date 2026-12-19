#pragma once
/* A Game Boy game's other screen from a copy of the game run beside it (GB-18, docs/GAME-BOY.md;
 * profile gbTwin). Part of the core the second-screen module runs on: no SDL. */
#include "emu.h"
#include "profiles.h"

bool gbtwin_open(const char* rom, const MapProfile* p, Emu* game);
void gbtwin_close(void);
/* before each of the game's frames, with its keys: the game's state taken */
void gbtwin_begin(Emu* game, uint32_t keys);
/* after it: the copy run that frame; true when it has a picture */
bool gbtwin_step(Emu* game);
const uint32_t* gbtwin_picture(void); /* (GBA_W x GBA_H, the Game Boy's picture at its place) */
void gbtwin_reset(void); /* a load, a rewind, a restart: the copy is taken fresh at the next step */
