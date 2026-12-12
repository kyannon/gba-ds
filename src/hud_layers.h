/* The HUD's second screen drawn from layers, for the app (hud_layers.c): hud.c's HudLayerHooks, with SDL textures. */
#ifndef HUD_LAYERS_H
#define HUD_LAYERS_H
#include "hud.h"
/* For a game with a HUD (prof; NULL: none): the layers' buffers, and the hooks to give hud.c (NULL: no room, no HUD,
 * or a live background behind it: the picture as one canvas, as without this). Again for each game, and when the
 * views are made again. */
const HudLayerHooks* hud_layers_open(const MapProfile* prof);
void hud_layers_close(void);
/* every view's textures need all of the picture again (after the renderer was reset) */
void hud_layers_stale(void);
/* the HUD's picture on screen s (ui_image_pixels' scale and lcd) */
void hud_layers_draw(int s, const char* scale, int lcd);
#endif
