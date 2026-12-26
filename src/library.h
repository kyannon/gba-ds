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
/* The first-run language question (issue #92): whether this build asks it, and the screen itself,
 * shown until the player keeps a language (cfg->languageAsked false: a first install). */
bool library_language_ask_built(void);
void library_language_ask(Config* cfg);
/* The question a game with an alternate button layout asks the first time it's played (GEN-32): the GBA's
 * buttons or the Super Nintendo's / PlayStation's. *alt comes back true for the second. False: the app is
 * closing, nothing was chosen. */
typedef struct {
	const char *rom, *code; /* the ROM file and its game code: whose logo the other screen shows */
	uint32_t crc;           /* the ROM's checksum as played */
	const char* title;      /* the game's name, if there's no logo */
	bool playstation;       /* the second layout is the PlayStation's, else the Super Nintendo's */
	bool autoLayout;        /* it gives way to the GBA's in the game's menus (Auto) */
} ControlsAsk;
bool library_controls_ask_built(void);
bool library_controls_ask(const Config* cfg, const ControlsAsk* q, bool* alt);

#endif
