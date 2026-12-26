/* The libretro core's options (src/libretro.c; docs/LIBRETRO.md, Settings), as
 * RetroArch's template has them (libretro-common/samples/core_options): core
 * options v2, set through the newest interface the frontend has (v2, else v1,
 * else v0's variables); no translations. */
#ifndef GBADS_LIBRETRO_CORE_OPTIONS_H
#define GBADS_LIBRETRO_CORE_OPTIONS_H
#include <libretro.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct retro_core_option_v2_definition core_option_defs[] = {
	{ "gbads_second_screen", "Second Screen", NULL,
	  "The game's map, HUD or logo on the second screen. Off: nothing there, the game plays like an ordinary GBA game.", NULL, NULL,
	  { { "enabled", NULL }, { "disabled", NULL }, { NULL, NULL } }, "enabled" },
	{ "gbads_map_refresh", "Map Refresh (frames)", NULL,
	  "How often the map is captured again (60 frames: every second). Shorter can make the sound crackle on a slow device.", NULL, NULL,
	  { { "30", NULL }, { "60", NULL }, { "90", NULL }, { "180", NULL }, { NULL, NULL } }, "60" },
	{ "gbads_screens", "Screens", NULL,
	  "Which screen the game is on; the second screen is the other one.", NULL, NULL,
	  { { "game_top", "Game on top" }, { "game_bottom", "Game below" }, { NULL, NULL } }, "game_top" },
	{ "gbads_views", "Separate Screens", NULL,
	  "Each screen in a view of its own where RetroArch can show two. Off: the two screens in one frame, one above the other.", NULL, NULL,
	  { { "enabled", NULL }, { "disabled", NULL }, { NULL, NULL } }, "enabled" },
	{ "gbads_bios", "Use BIOS File", NULL,
	  "The system folder's gba_bios.bin instead of mGBA's built-in BIOS (for states made with one). Takes effect when the next game starts.", NULL, NULL,
	  { { "disabled", NULL }, { "enabled", NULL }, { NULL, NULL } }, "disabled" },
	{ "gbads_solar_level", "Solar Sensor Level", NULL,
	  "The sunlight a cartridge's sun sensor reads (Boktai): 0 dark, 10 full sun.", NULL, NULL,
	  { { "0", NULL }, { "1", NULL }, { "2", NULL }, { "3", NULL }, { "4", NULL }, { "5", NULL }, { "6", NULL },
	    { "7", NULL }, { "8", NULL }, { "9", NULL }, { "10", NULL }, { NULL, NULL } }, "6" },
	{ "gbads_rumble", "Rumble", NULL,
	  "Rumble for the games with a motor in the cartridge (Drill Dozer, WarioWare: Twisted!), as strong and as often as the game asks. Leave it off on the RG DS Plus: a motor worked this hard can freeze it.", NULL, NULL,
	  { { "disabled", NULL }, { "enabled", NULL }, { NULL, NULL } }, "disabled" },
	{ "gbads_background_captures", "Background Captures", NULL,
	  "Map captures and logo extraction on threads of their own. Off: inside the frame, which then takes longer. Takes effect when the next game starts.", NULL, NULL,
	  { { "enabled", NULL }, { "disabled", NULL }, { NULL, NULL } }, "enabled" },
	{ NULL, NULL, NULL, NULL, NULL, NULL, { { NULL, NULL } }, NULL },
};

/* Call from retro_set_environment (no later than retro_load_game). */
static void libretro_set_core_options(retro_environment_t cb) {
	static struct retro_core_options_v2 v2 = { NULL, core_option_defs };
	unsigned version = 0;
	size_t n = 0;
	if (!cb) return;
	if (!cb(RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION, &version)) version = 0;
	if (version >= 2) {
		cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2, &v2);
		return;
	}
	while (core_option_defs[n].key) ++n;
	if (version >= 1) {
		struct retro_core_option_definition* v1 = calloc(n + 1, sizeof(*v1));
		if (!v1) return;
		for (size_t i = 0; i < n; ++i) {
			const struct retro_core_option_v2_definition* d = &core_option_defs[i];
			v1[i].key = d->key, v1[i].desc = d->desc, v1[i].info = d->info, v1[i].default_value = d->default_value;
			memcpy(v1[i].values, d->values, sizeof(v1[i].values));
		}
		cb(RETRO_ENVIRONMENT_SET_CORE_OPTIONS, v1);
		free(v1);
		return;
	}
	/* v0: "Description; default|value|value..." */
	struct retro_variable* vars = calloc(n + 1, sizeof(*vars));
	char** texts = calloc(n, sizeof(*texts));
	bool ok = vars && texts;
	for (size_t i = 0; ok && i < n; ++i) {
		const struct retro_core_option_v2_definition* d = &core_option_defs[i];
		const struct retro_core_option_value* v = d->values;
		size_t len = strlen(d->desc) + 3, first = 0;
		for (size_t j = 0; v[j].value; ++j) {
			len += strlen(v[j].value) + 1;
			if (!strcmp(v[j].value, d->default_value)) first = j;
		}
		if (!(texts[i] = malloc(len))) {
			ok = false;
			break;
		}
		char* p = texts[i] + sprintf(texts[i], "%s; %s", d->desc, v[first].value);
		for (size_t j = 0; v[j].value; ++j)
			if (j != first) p += sprintf(p, "|%s", v[j].value);
		vars[i].key = d->key, vars[i].value = texts[i];
	}
	if (ok) cb(RETRO_ENVIRONMENT_SET_VARIABLES, vars);
	for (size_t i = 0; texts && i < n; ++i) free(texts[i]);
	free(texts), free(vars);
}

#endif
