#ifndef GBADS_GAME_H
#define GBADS_GAME_H

#include "config.h"

#include <SDL.h>
#include <stdbool.h>

enum GameExit {
	GAME_QUIT_APP,
	GAME_TO_LIBRARY,
	GAME_RELOAD, /* start the same ROM again (a patch switched on or off, GEN-9) */
};

/* Plays one game until the player exits. fromLibrary adds a "Game list" menu item. */
enum GameExit game_run(Config* cfg, const char* rom, bool fromLibrary);
/* The pause menu's tab pictures (Settings uses them too): the page number, 0 Game, 1 Display, 2 Screens,
 * 3 Controls, 4 Speed, 5 Map, or GAME_ICON_SYSTEM (a toolbox). fg is the picture, bg what's behind it. */
#define GAME_ICON_SYSTEM 100
void game_page_icon(int scr, int icon, SDL_Rect box, SDL_Color fg, SDL_Color bg);
/* First-time setup's pictures (issue #112, GEN-18), drawn by the code a game uses, outside a game:
 * the quick bar as it comes up (status row 12:00, 60.0 FPS, 100%), into a 240 x 160 ABGR canvas,
 * transparent round it; the turn button (TB_W x TB_H pixels at 1,1) into a 240 x 16 one; and text in
 * the bar's pixel font, centred on cx, cy, into a 240 x 160 one. */
void game_preview_bar(Config* c, uint32_t* px);
void game_preview_turn(Config* c, uint32_t* px, int* w, int* h);
const char* const* game_bug_icon(void); /* the quick bar's bug, rows of 'X' and '.' up to a NULL */
void game_preview_text(uint32_t* px, int cx, int cy, bool big, const char* text, SDL_Color col);
/* states/prefs.cfg: the pause menu's choices and the game list's Performance setting */
void prefs_save(Config* cfg);

#endif
