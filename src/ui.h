/* Windows, physical screens, input and drawing shared by the library and the game. */
#ifndef GBADS_UI_H
#define GBADS_UI_H

#include "config.h"
#include "textfont.h"

#include <SDL.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {
	SDL_Window* win;
	SDL_Renderer* ren;
	/* Android's second screen (win is NULL): drawn at ui_present from
	 * recorded calls (ui.c), with the game screen's renderer into the
	 * second display's window (GPU), or failing that with a software
	 * renderer into surf, which is then copied over. */
	bool offwin;
	SDL_Surface* surf;
	bool retained; /* drawn from recorded calls at ui_present, only when they change (Android) */
} View;

/* A physical screen: a rectangle inside one view's output. */
typedef struct {
	int view;
	SDL_Rect rect;
	/* where the game's pictures go (ui_image_pixels, ui_image_rect): the
	 * whole screen, or with screen_match the part matching the other
	 * screen (local coordinates) */
	SDL_Rect pic;
	/* where in pic a picture that doesn't fill it goes, top to bottom:
	 * 0 centred, 1 against pic's bottom, -1 against its top
	 * (screen_placement = gap: each screen's against the other) */
	int align;
} Screen;

extern View views[2];
extern int nViews;
extern Screen screens[2];
extern int nScreens;

/* Logical buttons (after face-button mapping). */
enum {
	B_A, B_B, B_X, B_Y, B_START, B_SELECT, B_HOME, B_L, B_R, B_L2, B_R2, B_L3,
	B_UP, B_DOWN, B_LEFT, B_RIGHT,
	B_R3, /* (the web player's bits for the others stay where they were) */
	/* the sticks pushed one way (issue #112: hotkeys of their own); the left
	 * one is also the D-pad while left_stick_dpad has it */
	B_LS_UP, B_LS_DOWN, B_LS_LEFT, B_LS_RIGHT, B_RS_UP, B_RS_DOWN, B_RS_LEFT, B_RS_RIGHT,
	B_COUNT
};
extern bool btnNow[B_COUNT], btnPrev[B_COUNT];
/* What a screen of its own (Hotkeys, Map buttons) draws on the other screen
 * after ui_clear, so it isn't left black: set by whoever opens it (the game
 * list's Settings), NULL for nothing. */
void ui_set_backdrop(void (*draw)(void* arg), void* arg);
void ui_draw_backdrop(void);
static inline bool btn_pressed(int b) {
	return btnNow[b] && !btnPrev[b];
}
static inline bool btn_released(int b) {
	return !btnNow[b] && btnPrev[b];
}

/* Pointer (touch or mouse) event in screen-local pixels. */
typedef struct {
	int kind; /* 0 none, 1 down, 2 up, 3 motion */
	int screen;
	int x, y;
} Pointer;

bool ui_init(Config* cfg, bool wantDual);
void ui_shutdown(void);
/* a renderer reset since the last call (SDL_RENDER_*_RESET) */
bool ui_render_reset(void);
/* ui.c's own textures let go, to be made again (after a wake) */
void ui_textures_reset(void);
void ui_layout(void);
/* Call once per loop iteration: sway fixups, script ticks. */
void ui_tick(void);
uint64_t ui_ticks(void);

/* The two screens' shapes differ (by more than 2%): screen_match can do
 * something. */
bool ui_screens_differ(void);
enum UiFace { UI_FACE_GAME, UI_FACE_LIST, UI_FACE_MENU };
void ui_face(enum UiFace f); /* what is up, for how one display is cut (GEN-19): the game as One display says, a menu over the whole display, the game list as One display says when its part fits (else the list alone); nothing on two displays */
void ui_set_game_alone(bool alone); /* HW-14: the game has only its logo for the second screen (a small display gives it all of it) */
enum UiFace ui_face_now(void);
#define UI_STRIP_UNITS 76 /* the game list strip's height in its layout units (GEN-19) */
bool ui_list_strip_extra(int px); /* the strip needs px more than its own height (a larger ROM path): cuts the display again if that changed; true then */
bool ui_list_strip(void); /* the game list is a strip (screen 0, the selected game's details) over the list (screen 1) on one display (GEN-19) */
bool ui_one_display(void); /* the screens are cut from one display's window (not two displays, or a window over two panels): both screens on it are an option (issue #84) */
/* Works out the screens' picture areas again (screen_match or
 * screen_placement changed). */
void ui_layout_pictures(void);
/* the left stick as the D-pad (issue #57); on in the menus whatever the setting */
void ui_stick_dpad(bool on);
void ui_right_stick(float* x, float* y); /* (GEN-38) */
bool ui_two_sticks(void); /* a controller with two sticks is there (GEN-38) */
void ui_left_stick(float* x, float* y); /* (-1 to 1, right and down positive: GB-17) */
/* The pixels per inch of each screen, if known (0 if not). */
float ui_screen_ppi(int screen);
int ui_touch_screen(void); /* index into screens[] */
int ui_other_screen(void); /* the non-touch screen, or the touch screen if there's only one */

/* Pump SDL events. Returns false when the app should quit. Pointer events are
 * queued for ui_next_pointer(); window changes re-run the layout. */
bool ui_events(void);
/* Called from ui_events when the app is about to be put in the background
 * (Android: Home, the task switcher, the screen turning off...), where it
 * may be killed without notice. NULL: nothing. */
void ui_on_background(void (*fn)(void));
/* Called from ui_events when the app is back in the foreground. NULL: nothing. */
void ui_on_foreground(void (*fn)(void));
bool ui_next_pointer(Pointer* p);
void ui_read_buttons(void);
void ui_peek_buttons(bool* now); /* (another thread: the buttons now, nothing consumed) */

/* Input script for automated testing (see config_usage). */
void ui_load_script(const char* path);

/* before ui_clear: this frame, that view's screen is drawn and shown only if its picture changed (HW-1; one frame at a time) */
void ui_still_view(int view);
bool ui_still_counts(long* left, long* drawn); /* its frames left out and drawn since the last call; false: none */
void ui_clear(void);
void ui_present(void);
void ui_on_shot(void (*fn)(const char* name)); /* tests: told each scripted screenshot's name */
/* Which views the last ui_present drew (bit 0: view 0, bit 1: view 1; on
 * Android a view whose picture didn't change isn't redrawn). */
int ui_last_redraws(void);
/* Time the last ui_present spent drawing / presenting a view (ms). */
double ui_last_present_ms(int view);

/* Android: the view whose presents should follow its display's refresh
 * (the one the game is on: each frame is shown, none dropped when one comes
 * a little late); -1 for none. Elsewhere: nothing. */
void ui_sync_view(int view);
#ifdef GBADS_BENCH /* (the 3DS port's test bench, 3ds/bench/: a new script from tick 0, and the game's logo made before its timing) */
void ui_script_restart(const char* path);
void ui_logo_prepare(const Config* c, const char* rom);
#endif
bool ui_script_quiet(void);
/* an input script is running (tests: frame-exact, so nothing may run frames on its own) */
bool ui_scripted(void);
/* The refresh rate (Hz) of the display a view is on; 0 if unknown. */
double ui_display_hz(int view);

/* Android: the next ui_present draws `first` (the game's view) first, and
 * puts off redrawing the other view to the next frame (at most a few in a
 * row) if the frame, started at frameStart (performance counter), has
 * already used budgetMs: an animation step a frame late isn't seen, a late
 * game frame is. first < 0: no ordering. Elsewhere: nothing. */
void ui_present_budget(int first, Uint64 frameStart, double budgetMs);

/* Draws a texture (one per view, indexed by view) letterboxed into a screen area. */
void ui_image(int screen, SDL_Texture* const* texPerView, int w, int h, const char* mode, const SDL_Rect* areaLocal);
/* Pixel-art drawing for the game and map: whole-number prescale (sharp at any
 * size), optional LCD grid, then filtered to the final size on the GPU.
 * lcd: 0 no grid, 1 a cell per pixel, n a cell per n x n pixels (a picture
 * made at n times the GBA's resolution, like Mario Kart's HUD screen).
 * | UI_PIX_UPSCALE: a GBA picture the scaling filter's upscalers (upscale.c)
 * enlarge: the game's, and every picture on the second screen (map, HUD, logo),
 * so both screens look like one GBA's. */
#define UI_PIX_UPSCALE 0x100
/* Whether the scaling filter is an upscaler that runs here (an OpenGL ES 2
 * renderer): then every shader counts as Off (issue #89). */
bool ui_upscaling(void);
/* Settings > Scaling filter on this device (upscale_fit): the row's note for
 * a filter that is greyed (*grey: drawn as Sharp here) or only warned about,
 * or NULL for one that just runs. */
int ui_filter_fit(int filter);
const char* ui_filter_note(int filter, bool* grey);
void ui_image_pixels(int screen, SDL_Texture* const* texPerView, int w, int h, const char* mode, int lcd);
/* A part (src, in its pixels) of a per-view texture laid over a picture at dst (the picture's pixels), nearest and
 * alpha blended: ui_image_pixels_over's pictures made of a backdrop and pieces the GPU puts on it. */
typedef struct {
	SDL_Texture* const* tex;
	SDL_Rect src, dst;
} UiLayer;
bool ui_pixels_over_ok(int screen, int w, int h, const char* mode, int lcd);
void ui_image_pixels_over(int screen, SDL_Texture* const* texPerView, int w, int h, const char* mode, int lcd, const UiLayer* layers,
                          int nLayers);
/* Where ui_image_pixels puts a w x h image on a screen (screen-local coords). */
SDL_Rect ui_image_rect(int screen, int w, int h, const char* mode);
void ui_fill(int screen, SDL_Rect local, SDL_Color c);
/* Clip drawing to a rectangle (renderer coordinates), or NULL for none. */
void ui_clip(int screen, const SDL_Rect* clip);
/* SDL_UpdateTexture (whole texture) that ui.c notices: use it for anything
 * drawn on the screens, so the second screen on Android redraws. */
void ui_update_texture(SDL_Texture* t, const void* px, int pitch);
/* Only rows y0 .. y0 + rows - 1 of it (px is still the whole picture). */
void ui_update_texture_rows(SDL_Texture* t, const void* px, int pitch, int y0, int rows);
/* ui_update_texture for the interface's own pictures: not colour-corrected */
void ui_update_texture_plain(SDL_Texture* t, const void* px, int pitch);
/* Colour correction for everything given to ui_update_texture (the game's
 * pictures, ABGR8888): the GBA's own screen, as mGBA's GBA Color shader
 * (sRGB profile, Darken Screen 0.5) draws it. */
void ui_color_correction(int mode); /* 0 off, 1 the GBA's screen, 2 a Game Boy Color's */
/* Display > Shader (config.h SH_*): the subpixel presets brighten every
 * picture given to ui_update_texture (their stripes darken it again); the
 * pattern itself is drawn by ui_image_pixels from cfg->shader. */
void ui_shader(int sh);
void ui_shader_setting(void); /* a game session is over: Display > Shader is the pattern again */
unsigned ui_color_serial(void); /* changes with what ui_update_texture makes of a color: a picture sent before is out of date */
/* Filled box with rounded corners (radius in pixels). */
void ui_fill_round(int screen, SDL_Rect local, SDL_Color c, int radius);
/* the menus' buttons: a raised key (see ui.c), in the dark or light theme */
enum { KEY_PLAIN, KEY_SEL, KEY_LIT, KEY_CHOSEN }; /* (KEY_CHOSEN: KEY_LIT dimmed, for a choice made that sits beside the highlighted key) */
void ui_key(int screen, SDL_Rect local, int radius, int state);
void ui_theme(int light);
/* The menus' accent colour (Settings > Display > Color): what's selected, the
 * edges and glows, the panels' tint and the highlight for chosen values,
 * pills and bars. Each has a dark and a light version (the theme's), made to
 * read on the keys and panels they sit on. */
enum { AC_BG, AC_HEADER, AC_ROW, AC_BTN, AC_BTN_SEL, AC_EDGE, AC_HI, AC_HI_INK, AC_SEL_MID, AC_LIT_MID,
       AC_SEL_HI, AC_SEL_LO, AC_SEL_EDGE, AC_SEL_BORDER, AC_SEL_RING, AC_LIT_BORDER, AC_LIT_HI, AC_LIT_LO, AC_LIT_EDGE, AC_COUNT };
#define ACCENT_COUNT 7
void ui_accent(const char* id);              /* by its name in the config ("purple"...); unknown: purple */
SDL_Color ui_accent_color(int role);
void ui_rumble(float level); /* the motor's level now, 0..1 (rumble_strength already in it); called every frame, cheap */
void ui_rumble_pulse(float level, int ms); /* a short buzz, to feel a setting's strength */
/* One command for one pulse that runs out by itself: nothing refreshes or stops it, and ui_rumble(0) after it sends
 * nothing (WarioWare: Twisted!, WWT-11) */
void ui_rumble_once(float level, int ms);
void ui_brightness(int top, int bottom); /* each screen's brightness, 20..100: dims this app's picture only */
bool ui_theme_light(void);
SDL_Color ui_key_ink(void);          /* text and icons on a key */
/* the menus' background: the theme's colour and a fine pattern of dots (the whole screen: r is where) */
void ui_backdrop(int screen, SDL_Rect r);
void ui_menu_pictures_drop(void); /* what only the menus draw, for a game to have the memory (HW-18) */
void ui_backdrop_drop(void); /* (its textures made again: the GPU lost them) */
SDL_Color ui_sel_ink(void);
/* transitions (issue #112): a layer sliding up (opening) or down (closing), tabs sideways */
enum { UI_SLIDE_UP = 1, UI_SLIDE_DOWN, UI_SLIDE_LEFT, UI_SLIDE_RIGHT };
void ui_pointer_fence(void); /* taps made before now dropped (and a finger still down, until it touches again) */
void ui_transition(int screen, int kind);
int ui_slide_kind(int screen);  /* the one running on screen, or 0 */
float ui_slide_t(int screen);   /* 0 to 1 (eased); 1 when none runs */
void ui_slide(int screen, int dx, int dy, const SDL_Rect* clipLocal);
bool ui_confirm_quit(void (*under)(void*), void* arg); /* "Quit GBA DS?": true to quit */
bool ui_confirm(void (*under)(void*), void* arg, const char* title, const char* no, const char* yes, const char* logName);
SDL_Color ui_prompt_color(void); /* a button prompt's disc or pill */
SDL_Color ui_prompt_ink(void);   /* its letter */          /* icons on the selected key (drawn as the other theme's key) */
void ui_key_palette(int state, SDL_Color* border, SDL_Color* rim, SDL_Color* hi, SDL_Color* lo, SDL_Color* edge, SDL_Color* ring); /* a key's colours */
SDL_Color ui_key_mid(int state);    /* about the key's colour (for cut-outs) */
/* Text in Jost (textfont.h: TF_BOLD for labels and headings, TF_BODY for
 * longer text), any UTF-8 string, capitals capPx tall and centred on cy.
 * align: -1 starts at x, 0 is centred on x, 1 ends at x. */
void ui_font_text(int screen, int font, int x, int cy, int capPx, const char* text, SDL_Color c, int align);
int ui_font_width(int font, int capPx, const char* text);
/* ui_font_text / ui_font_width without translating the text (a language's own name, a line kept in English) */
void ui_font_text_as_is(int screen, int font, int x, int cy, int capPx, const char* text, SDL_Color c, int align);
int ui_font_width_as_is(int font, int capPx, const char* text);
/* the language changed (i18n_set): drop the old text's pictures and widths, set the script's fonts */
void ui_language_changed(void);
/* Word-wrapped to width, starting at the top-left x, y; returns the y below. */
int ui_font_wrap(int screen, int font, int x, int y, int width, int capPx, const char* text, SDL_Color c);
/* the same, flowing round a box on the right: the lines from narrowY down are only narrowW wide */
int ui_font_wrap_around(int screen, int font, int x, int y, int width, int capPx, const char* text, SDL_Color c, int narrowY, int narrowW);
/* The height ui_font_wrap would take (lines x twice the cap height), without drawing. */
int ui_font_wrap_height(int font, int width, int capPx, const char* text);
/* A title fitted into area (bold, centred, at most capMax tall, on one line
 * or broken in two at a space): a placeholder for a game's logo. */
void ui_title_block(int screen, SDL_Rect area, const char* text, int capMax, SDL_Color c);
/* Labels: bold, centred on cx, cy. */
void ui_label(int screen, int cx, int cy, int capPx, const char* text, SDL_Color c);
int ui_label_width(int screen, int capPx, const char* text); /* width ui_label draws */
void ui_dim(int screen, Uint8 alpha);
/* A pixel-art icon: rows of 'X' (ink) and '.', NULL after the last, px screen pixels a cell, from x0, y0. */
void ui_art(int screen, const char* const* art, int x0, int y0, int px, SDL_Color c);
extern const char* const ui_icon_gear[]; /* Settings */
/* s in a Jost face, cut short with "..." if it's wider than maxW. */
void ui_fit_text(char* out, size_t size, int font, int capPx, const char* s, int maxW);
/* A screen opened by a press takes no buttons until they've all been up for 150 ms (*since: 0 at first) */
bool ui_released(Uint32* since, Uint32 now);
void ui_text(int screen, int x, int y, int px, const char* s, SDL_Color c);
int ui_text_width(const char* s, int px);
/* Pixel size for text so that it is legible on this screen. */
bool ui_ctr_menus(void); /* the New 3DS's menus (HW-18): its own text sizes, rows and words */
float ui_px(int screen); /* the layout unit: screen height / 192 (4 at 768), at least 2 */

/* Loads a BMP into one texture per view. Returns false if missing. */
bool ui_load_image(const char* path, SDL_Texture* out[2], int* w, int* h, bool smooth);
/* Textures of a picture made in memory (taken over: freed here). */
bool ui_load_surface(SDL_Surface* s, SDL_Texture* out[2], int* w, int* h, bool smooth);
/* One of the built-in images (BRAND_* in brand.h), smooth-scaled. */
bool ui_load_brand(int id, SDL_Texture* out[2], int* w, int* h);
int ui_brand_exact(int screen, int id, int x, int y, int h); /* shrunk to h rows by averaging, drawn 1:1; the width */
/* the brand art's picture (the caller frees it) */
SDL_Surface* ui_brand_surface(int id);
/* the device's name when it can be told (first-time setup), or NULL */
const char* ui_device_name(void);
void ui_free_image(SDL_Texture* tex[2]);
/* A game's title logo: <asset_dir>/logos/<CODE>.png|.bmp|.jpg if the user
 * put one there; else a scraped one in logo_folder named after the ROM file;
 * either sized as the extracted logo is (GEN-11); else the one extracted from the ROM
 * (<state_dir>/logos/<CODE>.png, or a known mod's <CODE>-<CRC32>.png: crc is
 * the ROM's CRC32 as played, 0 if not known yet, GEN-20), which is queued
 * for extraction in the background if it doesn't exist yet (watch
 * logo_generation() and call again). pixelArt: one pixel per GBA pixel,
 * drawn with "integer". */
/* A scraped logo not pixelated: LOGO_SUB of its pixels per GBA pixel. */
#define LOGO_SUB 4
/* The game's logo as an RGBA32 surface (caller frees): the user's file, a
 * scraped one, or the one extracted from the title screen; NULL if none
 * exists yet. *sub (may be NULL): the surface's pixels per GBA pixel (1,
 * or LOGO_SUB for a scraped logo at full resolution). */
SDL_Surface* ui_logo_surface(const Config* c, const char* rom, const char* code, uint32_t crc, bool* pixelArt,
                             int* sub);
bool ui_load_logo(const Config* cfg, const char* rom, const char* code, uint32_t crc, SDL_Texture* tex[2], int* w,
                  int* h, bool* pixelArt);
/* The last logo loaded is a scraped one sized before the extracted logo
 * existed (load it again once logo_generation() changes). */
bool ui_logo_provisional(void);
/* Where the game's logo comes from (GEN-11); path: its file. */
enum { LOGO_EXTRACTED, LOGO_OWN, LOGO_SCRAPED };
/* The last logo choice in words (which file, or why a custom one wasn't used). */
const char* ui_logo_note(void);
int ui_logo_source(const Config* c, const char* rom, const char* code, uint32_t crc, char* path, size_t n);
/* The game has an own or scraped logo, used or not (custom_logos off). */
bool ui_logo_custom(const Config* c, const char* rom, const char* code);
/* The extracted logo queued for extraction if it's needed and missing (a
 * scraped logo needs it too: it takes its size from it). */
void ui_logo_queue(const Config* c, const char* rom, const char* code, uint32_t crc);
/* The game list: a ROM file's checksum (for logos made per file) not known yet is worked out on a
 * thread, not while the list draws; ui_file_crc_generation moves as each is done. */
void ui_file_crc_async(bool on);
/* The ROM file's own CRC32 (not as patched): 0 while it isn't known, asking for it when ask is set */
uint32_t ui_file_crc(const Config* c, const char* rom, bool ask);
uint32_t ui_file_crc_generation(void);
bool ui_file_crc_pending(void);
void ui_notice(const char* title, const char* line); /* a two-line screen on every screen, shown until the next frame is drawn */
void ui_game_prepare(const Config* c, const char* rom); /* before a game starts: what would freeze its first frames (a screen says so) */
/* An RGBA32 picture resampled to w x h (averaged down; nearest pixel up). */
SDL_Surface* ui_resample(const SDL_Surface* s, int w, int h);

void ui_screenshot(const char* path);
/* An input script's LOAD:file, once (NULL if none is due): the play session
 * loads that state as a quick load would, the second screen kept. */
const char* ui_script_load(void);
/* The screens as currently drawn (call before ui_present), stacked top to
 * bottom in screen order, saved as PNG. */
bool ui_screenshot_stacked(const char* pngPath);
void ui_osd(const char* fmt, ...);
/* A date and a time of day as the interface's language writes them (docs/I18N.md): "Oct 31" or
 * "Oct 31, 2026"; "1:45 PM", or "13:45" where the catalogue's "12-hour" entry says "24-hour". */
/* how many bytes from p on stay together at the end of a line: a word, or one character of Chinese or Japanese with its marks */
int ui_text_piece(const char* p);
/* the size to draw a one-line text at: cap, or smaller where a language needs more room than maxW (not under 3/5) */
int ui_fit_cap(int font, float cap, int maxW, const char* text);
/* s in capitals, the accented Latin letters too (toupper does ASCII alone); other scripts stay as they are */
void ui_upper(const char* s, char* out, size_t n);
struct tm;
void ui_date(const struct tm* t, bool year, char* out, size_t n);
void ui_clock(const struct tm* t, char* out, size_t n);
void ui_osd_long(const char* fmt, ...); /* (the same for 5 s: a warning) */
int ui_volume(void); /* GBA DS's own sound volume, 0-100 (100 unless launch.sh asks for one) */
const char* ui_osd_text(void); /* NULL when expired */

/* Raw controller input for the button mapper (mapper.c): queued from
 * ui_events while capturing. kind: 'b' button down, 'h' hat (value: the
 * SDL_HAT_* direction), 'a' axis motion (value), 'k' a key (index: its
 * scancode; which: -1). */
typedef struct {
	int kind;
	SDL_JoystickID which;
	int index, value;
} RawInput;
void ui_raw_capture(bool on);
bool ui_next_raw(RawInput* r);
/* Where the mappings made with the button mapper are kept (loaded at start). */
void ui_mapping_file(char* out, size_t n);
/* Opens controllers that have a mapping now. */
void ui_reopen_pads(void);
/* The controller with this GUID has a mapping made with the button mapper
 * (by position, so Android's label-based A/B swap doesn't apply to it). */
void ui_mapped_by_user(const char* guid);
/* Keyboard keys set with the button mapper (issue #87), kept in keys.txt:
 * where; the button a mapping name stands for (-1: none a key can be);
 * (re)load them; any key held now. */
void ui_key_file(char* out, size_t n);
int ui_key_button(const char* name);
void ui_load_keys(void);
bool ui_keys_held(void);

extern volatile int uiQuit; /* set by signals */

#endif
