/* A colour picker (issue #112: Settings > Layout's Bezel colors and Second
 * screen background): a screen of its own until OK or Cancel. A square of
 * saturation and brightness with a hue strip beside it, eight presets and
 * the hex value, which a keypad can set. D-pad: the colour; L1 / R1: the
 * hue; X: the next preset; Y: the keypad; A OK, B Cancel. Touch works on
 * every part. Drawn on the menu's screen, the other one left to the
 * backdrop (ui_set_backdrop). */
#ifndef GBADS_COLORPICK_H
#define GBADS_COLORPICK_H

#include <stdbool.h>
#include <stdint.h>

/* title: the screen's heading; rgb: the colour now (0xRRGGBB), set to the
 * one chosen; presets: eight colours. True when OK chose one. */
bool colorpick_run(const char* title, uint32_t* rgb, const uint32_t presets[8]);

#endif
