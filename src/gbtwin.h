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
/* (gbTwin.live) after the game's frame: both screens' pictures (GBA frames), the game's own and the copy's; false: none */
bool gbtwin_live(Emu* game, bool gameTop, uint32_t* top, uint32_t* bot);
/* (gbTwin.live) for a program with no second screen (the harness), after each frame (gbtwin_begin before it): the copy
 * kept up, as the game takes a little from it */
void gbtwin_follow(Emu* game);
