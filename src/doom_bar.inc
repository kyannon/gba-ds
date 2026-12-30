/* Doom and Doom II, and their PC conversions: the status bar along the top of the second screen, the automap lowered under
 * it (docs/games/doom.md, DOOM-2; docs/games/doom-ii.md, DOOM2-2). */
#ifndef DOOM_BAR
#define DOOM_BAR 128 /* the status bar's first row, to the screen's last, in all four games */
#define DOOM_DOWN 32 /* the map is this many rows lower on the second screen: the status bar's place */

/* the automap's rows, all but the status bar's, lower, with the room above them black: the status bar goes there */
static void doom_lower(const uint32_t* fb, uint32_t* out) {
	for (int i = 0; i < GBA_W * GBA_H; ++i) out[i] = i < DOOM_DOWN * GBA_W ? 0xFF000000 : fb[i - DOOM_DOWN * GBA_W] | 0xFF000000;
}
#endif
