#ifndef GBADS_LIBRARY_H
#define GBADS_LIBRARY_H

#include "config.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Shows the game list (rescanned from cfg->romDir every time it opens).
 * Returns true with the chosen ROM in outPath, or false to quit the app. */
void library_rom_path_band(const Config* cfg, int scr, const char* path); /* the pause menu's ROM path at the bottom of scr, as on the game list (GEN-21); nothing when off */
void library_bios_apply(const Config* cfg); /* emu_bios_path from gba_bios (issue #78) */
bool library_run(Config* cfg, char* outPath, size_t outSize);
/* The game is being started now: its "Last played", and its place in Recently played (GEN-29). */
void library_note_played(const Config* cfg, const char* rom);
/* The first-run language question (issue #92): whether this build asks it, and the screen itself,
 * shown until the player keeps a language (cfg->languageAsked false: a first install). */
/* The pause menu's All settings (issue #112): the game list's tabbed Settings for
 * the game being played. Each row's value comes from a layer (0 GBA DS's
 * default, 1 all games, 2 this game); left / right step it for this game, Y keeps
 * it for all games, X steps back a layer, A (or a tap) opens "Keep it for" with
 * all three. game.c knows the layers and puts each change to use. */
typedef struct {
	const char* game;                                /* the game's name, for the scope line */
	int (*layer)(const Setting* st);                 /* where the value in force comes from */
	void (*value_at)(const Setting* st, int layer, char* out, size_t n); /* that layer's value ("" for none) */
	void (*change)(const char* key, int dir);        /* stepped for this game */
	void (*keep)(const char* key, int layer);        /* the value in force kept for that layer (0: back to the default) */
	const char* (*disabled)(const char* key);        /* why a row can't be changed here, or NULL */
	bool (*shown)(const char* key);                  /* false: a row this game can't use, left out */
	void (*applied)(const char* key);                /* a change made another way (a colour, a folder): put it to use */
	void (*backdrop)(void* arg);                     /* the other screens: the game, dimmed */
	void (*drop)(const char* key);                   /* this game's own value goes (all games' again) */
	bool (*extra)(const char* id, char* out, size_t n); /* "@patches", "@cheats": what this game has on, or false for none */
	void (*action)(const char* id);
	/* (optional) everything behind Settings, on every screen: drawn while it slides in and out (issue #112) */
	void (*under)(void);                  /* "@patches", "@cheats": open their screen (Settings closes first) */
} SettingsHost;
void settings_in_game(Config* cfg, const SettingsHost* host, int tab); /* tab: 0 Display, 1 Layout, 2 Controls, 3 Play; -1 this game's changes */
/* the pause menu's Cheats or Patches: Game options' page for the running game; true when the patches on changed */
bool library_game_page(Config* cfg, const SettingsHost* host, const char* romPath, const char* code, uint32_t fileCrc, int gameScreen,
                       bool patches); /* fileCrc: the ROM file's CRC32; gameScreen: the screen the game is on */
bool library_language_ask_built(void);
void library_folders_first(Config* cfg); /* (and forgets the ones from before that rule, once) */
bool library_folders_picked_only(void); /* GEN-41: Android reads only the folders the player picked, and looks for none */
void library_setup(Config* cfg); /* first-time setup (GEN-18) */
/* The question a game with an alternate button layout asks the first time it's played (GEN-32): the GBA's
 * buttons or the Super Nintendo's / PlayStation's. *alt comes back true for the second. False: the app is
 * closing, nothing was chosen. */
typedef struct {
	const char *rom, *code; /* the ROM file and its game code: whose logo the other screen shows */
	uint32_t crc;           /* the ROM's checksum as played */
	const char* title;      /* the game's name, if there's no logo */
	bool playstation;       /* the second layout is the PlayStation's, else the Super Nintendo's */
	bool autoLayout;        /* it gives way to the GBA's in the game's menus (Auto) */
	bool fps;               /* ... or the two-stick one of a first-person shooter (GEN-38) */
} ControlsAsk; /* (in this order: game.c fills it) */
bool library_controls_ask_built(void);
bool library_controls_ask(const Config* cfg, const ControlsAsk* q, bool* alt);

#endif
