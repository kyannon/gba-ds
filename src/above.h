/* The rows above the game's picture, for a 3D game whose status bar is on the second screen (profile `above`;
 * docs/games/doom.md, DOOM-8): a hidden copy of the game draws each view over again with its horizon lower. */
#ifndef GBADS_ABOVE_H
#define GBADS_ABOVE_H

#include "profiles.h"

/* Opens the copy; false: not here, or not the ROM the profile's changes are for (the view is centred then) */
bool above_open(const char* rom, const MapProfile* p, Emu* game);
void above_close(void);
/* Around the game's frame */
void above_begin(Emu* game, uint32_t keys);
void above_end(Emu* game);
/* The game screen's picture (GBA_W x GBA_H) now: the view lowered to the screen's bottom, the copy's rows above it.
 * NULL: the game's own as it is (no level on) */
const uint32_t* above_picture(Emu* game, const MapProfile* p);
/* The game jumped (a state loaded, a rewind): what the copy drew is of another moment */
void above_reset(void);

#endif
