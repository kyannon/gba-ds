#include <limits.h>
#include "ui.h"
#include "trace.h"

#include "android.h"
#include "brand.h"
#include "drmlease.h"
#include "font.h"
#include "textfont.h"
#include "fonts_data.h"
#include "logo.h"
#include "rgba.h"
#include "paths.h"
#include "upscale.h"
#include "profiles.h"
#include "emu.h"
#include "i18n.h"

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <strings.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#ifdef __ANDROID__
#include <sys/system_properties.h> /* (deviceKeys: the model) */
#endif

/* the left stick presses the D-pad (issue #57): game.c turns it off for a game
 * with left_stick_dpad = 0, and on again for its menus and the game list */
static bool stickDpad = true;
void ui_stick_dpad(bool on) {
	stickDpad = on;
}

/* the left stick as it was last read (the pad pushed furthest), -1 to 1, right and down positive
 * (GB-17: a Game Boy cartridge's tilt) */
static float stickX, stickY;
void ui_left_stick(float* x, float* y) {
	*x = stickX, *y = stickY;
}

/* the right stick, the same (GEN-38) */
static float stickRX, stickRY;
void ui_right_stick(float* x, float* y) {
	*x = stickRX, *y = stickRY;
}

/* Retained views (below): Android's, and a leased panel's on Linux */
#if defined(__ANDROID__) || defined(GBADS_DRM_LEASE)
#define UI_RETAINED 1
#else
#define UI_RETAINED 0
#endif

View views[2];
int nViews;
Screen screens[2];
int nScreens;
bool btnNow[B_COUNT], btnPrev[B_COUNT];
static void (*backdropDraw)(void*);
static void* backdropArg;
void ui_set_backdrop(void (*draw)(void* arg), void* arg) {
	backdropDraw = draw, backdropArg = arg;
}
void ui_draw_backdrop(void) {
	if (backdropDraw) backdropDraw(backdropArg);
}
volatile int uiQuit;

static Config* cfg;
static uint64_t ticks;
static SDL_GameController* pads[8];
#ifndef __3DS__
static bool device_one_stick(int p);
/* the stick is really there: an axis the mapping names, and one the controller has */
static bool pad_axis(SDL_GameController* c, SDL_GameControllerAxis a) {
	SDL_GameControllerButtonBind b = SDL_GameControllerGetBindForAxis(c, a);
	return b.bindType == SDL_CONTROLLER_BINDTYPE_AXIS && b.value.axis < SDL_JoystickNumAxes(SDL_GameControllerGetJoystick(c));
}
#endif
/* a controller with two sticks is there (GEN-38): not the RG DS Plus's own (HW-1) */
bool ui_two_sticks(void) {
#ifndef __3DS__ /* (the New 3DS: one, HW-18) */
	for (int p = 0; p < 8; ++p) {
		if (pads[p] && pad_axis(pads[p], SDL_CONTROLLER_AXIS_LEFTX) && pad_axis(pads[p], SDL_CONTROLLER_AXIS_LEFTY) &&
		    pad_axis(pads[p], SDL_CONTROLLER_AXIS_RIGHTX) && pad_axis(pads[p], SDL_CONTROLLER_AXIS_RIGHTY) && !device_one_stick(p)) return true;
	}
#endif
	return false;
}

#ifdef __ANDROID__
/* The GPU second screen shares the game activity's renderer, so its size
 * can't come from SDL: the second display's own (it can differ from the
 * game activity's: Retroid Pocket Duo Lite, 1920x1080 and 1280x960). */
static int secondW, secondH, gameW, gameH;
#endif

/* A view's drawing size. */
static void view_size(int v, int* w, int* h) {
#ifdef __ANDROID__
	if (views[v].offwin && !views[v].surf && secondW > 0) {
		*w = secondW, *h = secondH;
		return;
	}
#endif
	SDL_GetRendererOutputSize(views[v].ren, w, h);
}
static bool padUserMapped[8]; /* its mapping came from the button mapper (controllers.txt) */
static char userGuids[16][40]; /* the controllers.txt GUIDs */
static int nUserGuids;
static SDL_Joystick* rawJoys[8];
/* Controller buttons pressed since the last read (ui_read_buttons): a press let
 * go of before the next frame still counts for one frame (issue #36: taps lost
 * while the screen was held up) */
static bool padTap[8][SDL_CONTROLLER_BUTTON_MAX];
#ifdef __ANDROID__
/* the sticks' presses seen as raw buttons 7 / 8 (L3 / R3): pressed since the
 * last read, and when (ui_read_buttons, the SDL_JOYBUTTON events) */
static bool rawStickTap[2];
static Uint32 rawStickDownAt[2];
/* per pad: read raw button 7 / 8 as L3 / R3 (its mapping has no L3 / R3 and
 * nothing else on that button: update_user_mapped) */
static bool padStickRaw[8][2];
#endif
static bool debug;
#ifdef __ANDROID__
static int lastTouchScreen = -1; /* the screen touches came from (Android: either display may have the panel) */
#endif

/* Per-view caches for the pixel pipeline. Several entries, because the game
 * and the map can differ in size (e.g. the cropped Metroid maps); a single
 * slot made them evict each other twice per frame. */
#define PIPE_CACHE 4
typedef struct {
	SDL_Texture* tex;
	int w, h, k, strength;
	uint64_t used;
} PipeEntry;
static PipeEntry pipeTargets[2][PIPE_CACHE], pipeGrids[2][PIPE_CACHE];
static uint64_t pipeClock;

#define PQ 64
static Pointer pq[PQ];
static int pqHead, pqTail;

static char osdText[600]; /* (Japanese takes three bytes a character) */
static uint64_t osdUntil;

/* ------------------------------------------------------------- script */

typedef struct {
	long tick;
	uint32_t btns;
	char action[160];
} ScriptLine;
static ScriptLine* script;
static int scriptLen, scriptPos;
static uint32_t scriptBtns;
static void raw_push(int kind, SDL_JoystickID which, int index, int value);
static bool scriptKeys[SDL_NUM_SCANCODES]; /* input scripts' KEY:n */
#ifdef __wasi__
/* The web player's buttons, held now: bit i is button i of ui.h's list
 * (B_A, B_B, B_X...), whatever key or controller the player mapped to it */
static uint32_t webBtns;
__attribute__((export_name("web_buttons"))) void web_buttons(uint32_t held) {
	webBtns = held;
}
#endif
static long scriptTapUp = -1;
static float tapX, tapY;
/* SWIPE:x0,y0,x1,y1 (fractions of the window): down, 4 moves a tick apart, up */
static float swipe[4];
static int swipeStep = -1;
/* DRAG:x,y puts a finger down and leaves it there, MOVE:x,y moves it, LIFT lifts it (WarioWare: Twisted!'s dial) */
static float dragX, dragY;
static bool dragDown;
static char pendingShot[160];
static char pendingLoad[160]; /* LOAD:file in an input script (regression tests) */

static void script_joy(const char* a);
static void script_virtual_pad(void);

static uint32_t parse_btns(const char* s) {
	static const char* names[B_COUNT] = { "A", "B", "X", "Y", "START", "SELECT", "HOME", "L", "R", "L2", "R2", "L3",
		                                  "UP", "DOWN", "LEFT", "RIGHT", "R3", "LSUP", "LSDOWN", "LSLEFT", "LSRIGHT", "RSUP", "RSDOWN", "RSLEFT", "RSRIGHT" };
	uint32_t m = 0;
	char buf[128];
	snprintf(buf, sizeof(buf), "%s", s);
	for (char* t = strtok(buf, "+"); t; t = strtok(NULL, "+")) {
		for (int i = 0; i < B_COUNT; ++i) {
			if (!strcmp(t, names[i])) m |= 1u << i;
		}
	}
	return m;
}

#ifdef GBADS_BENCH
/* A new script from tick 0 (the test bench's next job). */
void ui_script_restart(const char* path) {
	free(script);
	script = NULL;
	scriptLen = scriptPos = 0;
	scriptBtns = 0;
	ticks = 0;
	ui_load_script(path);
}
#endif

void ui_load_script(const char* path) {
	FILE* f = fopen(path, "r");
	if (!f) {
		fprintf(stderr, "cannot open input script %s\n", path);
		return;
	}
	char line[256];
	while (fgets(line, sizeof(line), f)) {
		long t;
		char what[160];
		if (line[0] == '#' || sscanf(line, "%ld %159s", &t, what) != 2) continue;
		ScriptLine* grown = realloc(script, sizeof(*script) * (scriptLen + 1));
		if (!grown) break;
		script = grown;
		ScriptLine* s = &script[scriptLen++];
		s->tick = t;
		s->btns = 0;
		s->action[0] = 0;
		if (!strncmp(what, "TAP:", 4) || !strncmp(what, "SWIPE:", 6) || !strncmp(what, "DRAG:", 5) || !strncmp(what, "MOVE:", 5) || !strcmp(what, "LIFT") || !strncmp(what, "SHOT:", 5) || !strncmp(what, "LOAD:", 5) || !strcmp(what, "QUIT") ||
		    !strncmp(what, "JOY", 3) || !strncmp(what, "KEY:", 4)) {
			snprintf(s->action, sizeof(s->action), "%s", what);
		} else {
			s->btns = parse_btns(what);
		}
	}
	fclose(f);
	script_virtual_pad();
}

/* GBADS_DRAW_SHOTS_ONLY (tools/regress.py): nothing needs drawing this
 * frame, as an input script runs with no screenshot due and no touch,
 * swipe, load or joystick line within 30 ticks (the quick bar's layout and
 * hit areas are worked out as it's drawn). The game, map and HUD
 * pictures are still made every frame; only the screens aren't put
 * together. */
bool ui_scripted(void) { return scriptLen > 0; }

bool ui_script_quiet(void) {
	static int on = -1;
	if (on < 0) on = getenv("GBADS_DRAW_SHOTS_ONLY") != NULL;
	if (!on || !scriptLen || pendingShot[0] || swipeStep >= 0 || scriptTapUp >= 0) return false;
	for (int i = 0; i < scriptLen; ++i) {
		if (!script[i].action[0] || !strncmp(script[i].action, "SHOT:", 5) || !strcmp(script[i].action, "QUIT")) continue;
		long d = script[i].tick - (long) ticks;
		if (d > -30 && d < 30) return false;
	}
	return true;
}

const char* ui_script_load(void) {
	static char path[160];
	if (!pendingLoad[0]) return NULL;
	snprintf(path, sizeof(path), "%s", pendingLoad);
	pendingLoad[0] = 0;
	return path;
}

static void push_finger(Uint32 type, float x, float y) {
	SDL_Event ev;
	memset(&ev, 0, sizeof(ev));
	ev.type = type;
	ev.tfinger.touchId = 1;
	ev.tfinger.fingerId = 1;
	ev.tfinger.x = x;
	ev.tfinger.y = y;
	ev.tfinger.windowID = SDL_GetWindowID(views[0].win);
	SDL_PushEvent(&ev);
}

#ifdef __wasi__
/* State Saver's GBA DS tab: a touch on the page (x, y fractions of the window) */
__attribute__((export_name("web_touch"))) void web_touch(int type, float x, float y) {
	push_finger(type == 1 ? SDL_FINGERDOWN : type == 2 ? SDL_FINGERUP : SDL_FINGERMOTION, x, y);
}
#endif

static void run_script(void) {
	while (scriptPos < scriptLen && script[scriptPos].tick <= (long) ticks) {
		ScriptLine* s = &script[scriptPos++];
		if (!strncmp(s->action, "TAP:", 4)) {
			sscanf(s->action + 4, "%f,%f", &tapX, &tapY);
			push_finger(SDL_FINGERDOWN, tapX, tapY);
			scriptTapUp = (long) ticks + 2;
		} else if (!strncmp(s->action, "SWIPE:", 6)) {
			if (sscanf(s->action + 6, "%f,%f,%f,%f", &swipe[0], &swipe[1], &swipe[2], &swipe[3]) == 4) {
				push_finger(SDL_FINGERDOWN, swipe[0], swipe[1]);
				swipeStep = 0;
			}
		} else if (!strncmp(s->action, "DRAG:", 5)) {
			if (sscanf(s->action + 5, "%f,%f", &dragX, &dragY) == 2) push_finger(SDL_FINGERDOWN, dragX, dragY), dragDown = true;
		} else if (!strncmp(s->action, "MOVE:", 5)) {
			if (dragDown && sscanf(s->action + 5, "%f,%f", &dragX, &dragY) == 2) push_finger(SDL_FINGERMOTION, dragX, dragY);
		} else if (!strcmp(s->action, "LIFT")) {
			if (dragDown) push_finger(SDL_FINGERUP, dragX, dragY);
			dragDown = false;
		} else if (!strncmp(s->action, "SHOT:", 5)) {
			snprintf(pendingShot, sizeof(pendingShot), "%s", s->action + 5);
		} else if (!strncmp(s->action, "LOAD:", 5)) {
			snprintf(pendingLoad, sizeof(pendingLoad), "%s", s->action + 5);
		} else if (!strcmp(s->action, "QUIT")) {
			uiQuit = 1;
		} else if (!strncmp(s->action, "JOY", 3)) {
			script_joy(s->action);
		} else if (!strncmp(s->action, "KEY:", 4)) {
			/* a key by scancode, held until KEY:- (the button mapper's keys, issue #87) */
			int sc;
			if (!strcmp(s->action, "KEY:-")) memset(scriptKeys, 0, sizeof(scriptKeys));
			else if (sscanf(s->action + 4, "%d", &sc) == 1 && sc > 0 && sc < SDL_NUM_SCANCODES) {
				if (!scriptKeys[sc]) raw_push('k', -1, sc, 1);
				scriptKeys[sc] = true;
			}
		} else {
			scriptBtns = s->btns;
		}
	}
	if (swipeStep >= 0) {
		float t = ++swipeStep / 4.0f;
		if (t > 1) t = 1;
		float x = swipe[0] + (swipe[2] - swipe[0]) * t, y = swipe[1] + (swipe[3] - swipe[1]) * t;
		push_finger(swipeStep <= 4 ? SDL_FINGERMOTION : SDL_FINGERUP, x, y);
		if (swipeStep > 4) swipeStep = -1;
	}
	if (scriptTapUp >= 0 && (long) ticks >= scriptTapUp) {
		push_finger(SDL_FINGERUP, tapX, tapY);
		scriptTapUp = -1;
	}
}

/* ------------------------------------------------------------- setup */

static bool create_view(View* v, int display, const char* title, bool fullscreen, int ww, int wh) {
	Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
	if (fullscreen) flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	if (getenv("GBADS_WINDOW")) sscanf(getenv("GBADS_WINDOW"), "%dx%d", &ww, &wh);
	v->win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED_DISPLAY(display), SDL_WINDOWPOS_CENTERED_DISPLAY(display),
	                          ww, wh, flags);
	if (!v->win) {
		fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
		return false;
	}
	v->ren = SDL_CreateRenderer(v->win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_TARGETTEXTURE |
	                                            (cfg->vsync ? SDL_RENDERER_PRESENTVSYNC : 0));
	if (!v->ren) v->ren = SDL_CreateRenderer(v->win, -1, 0);
	if (!v->ren) {
		fprintf(stderr, "SDL_CreateRenderer: %s\n", SDL_GetError());
		return false;
	}
	{
		/* which renderer, and for OpenGL which GPU driver (a software one,
		 * such as llvmpipe, would mean no GPU at all) */
		SDL_RendererInfo ri;
		const char* gl = NULL;
		if (SDL_GetRendererInfo(v->ren, &ri) == 0 && !strncmp(ri.name, "opengl", 6)) {
			typedef const unsigned char* (*GetString)(unsigned int);
			GetString gs = (GetString) SDL_GL_GetProcAddress("glGetString");
			if (gs) gl = (const char*) gs(0x1F01); /* GL_RENDERER */
		}
		fprintf(stderr, "renderer: %s%s%s\n", SDL_GetRendererInfo(v->ren, &ri) == 0 ? ri.name : "?", gl ? ", " : "", gl ? gl : "");
	}
	SDL_SetRenderDrawBlendMode(v->ren, SDL_BLENDMODE_BLEND);
	SDL_SetRenderDrawColor(v->ren, 0, 0, 0, 255);
	SDL_RenderClear(v->ren);
	SDL_RenderPresent(v->ren);
	return true;
}

/* A view with no window, drawn by a software renderer into its own
 * surface (Android's software second screen, a leased panel's picture). */
static bool create_software_view(View* v, int w, int h, Uint32 format) {
	v->offwin = v->retained = true;
	v->surf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, format);
	v->ren = v->surf ? SDL_CreateSoftwareRenderer(v->surf) : NULL;
	if (!v->ren) {
		fprintf(stderr, "second screen renderer: %s\n", SDL_GetError());
		return false;
	}
	SDL_SetRenderDrawBlendMode(v->ren, SDL_BLENDMODE_BLEND);
	return true;
}

static void open_pads(void);
static void check_flip_pad(void);

/* ------------------------------------------------------- raw input */

/* The button mapper's view of the controllers: raw buttons, hats and axes
 * (and keys, which it can't map), queued while capturing. */
static bool rawCapture;
static RawInput rawQ[64];
static int rawHead, rawTail;

void ui_raw_capture(bool on) {
	rawCapture = on;
	rawHead = rawTail = 0;
}

static void raw_push(int kind, SDL_JoystickID which, int index, int value) {
	if (!rawCapture || (rawTail + 1) % 64 == rawHead) return;
	rawQ[rawTail] = (RawInput) { kind, which, index, value };
	rawTail = (rawTail + 1) % 64;
}

bool ui_next_raw(RawInput* r) {
	if (rawHead == rawTail) return false;
	*r = rawQ[rawHead];
	rawHead = (rawHead + 1) % 64;
	return true;
}

void ui_mapping_file(char* out, size_t n) {
	snprintf(out, n, "%s/controllers.txt", cfg->stateDir);
}

void ui_mapped_by_user(const char* guid) {
	for (int i = 0; i < nUserGuids; ++i) {
		if (!strcmp(userGuids[i], guid)) return;
	}
	if (nUserGuids < 16) snprintf(userGuids[nUserGuids++], sizeof(userGuids[0]), "%s", guid);
}

/* The GUIDs that controllers.txt has mappings for. */
static void load_user_guids(const char* path) {
	FILE* f = fopen(path, "r");
	if (!f) return;
	char line[1024];
	while (fgets(line, sizeof(line), f)) {
		if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
		line[strcspn(line, ",")] = 0;
		if (line[0]) ui_mapped_by_user(line);
	}
	fclose(f);
}

static void update_user_mapped(void) {
	for (int i = 0; i < 8; ++i) {
		padUserMapped[i] = false;
		if (!pads[i]) continue;
		char guid[40];
		SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(SDL_GameControllerGetJoystick(pads[i])), guid, sizeof(guid));
		for (int k = 0; k < nUserGuids; ++k) {
			if (!strcmp(userGuids[k], guid)) padUserMapped[i] = true;
		}
#ifdef __ANDROID__
		/* SDL numbers Android's THUMBL / THUMBR keys 7 / 8 whoever made the
		 * mapping, so a mapping without L3 / R3 (SDL's own, built from the
		 * keys the device says it has, or one made with Map Buttons before
		 * it asked for R3) gets them from those buttons, unless the
		 * mapping uses that button for something else */
		for (int st = 0; st < 2; ++st) {
			int want = SDL_CONTROLLER_BUTTON_LEFTSTICK + st;
			bool was = padStickRaw[i][st];
			padStickRaw[i][st] = false;
			if (SDL_GameControllerGetBindForButton(pads[i], want).bindType != SDL_CONTROLLER_BINDTYPE_NONE) continue;
			const char* usedBy = NULL;
			for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX && !usedBy; ++b) {
				SDL_GameControllerButtonBind bb = SDL_GameControllerGetBindForButton(pads[i], b);
				if (bb.bindType == SDL_CONTROLLER_BINDTYPE_BUTTON && bb.value.button == want) usedBy = SDL_GameControllerGetStringForButton(b);
			}
			for (int a = 0; a < SDL_CONTROLLER_AXIS_MAX && !usedBy; ++a) {
				SDL_GameControllerButtonBind ab = SDL_GameControllerGetBindForAxis(pads[i], a);
				if (ab.bindType == SDL_CONTROLLER_BINDTYPE_BUTTON && ab.value.button == want) usedBy = SDL_GameControllerGetStringForAxis(a);
			}
			padStickRaw[i][st] = !usedBy;
			static bool toldUsed[8][2];
			if (padStickRaw[i][st] != was || (usedBy && !toldUsed[i][st])) {
				toldUsed[i][st] = usedBy != NULL;
				if (usedBy) fprintf(stderr, "controller %d: no %s in its mapping, and raw button %d is its %s: no %s\n", i, st ? "R3" : "L3", want, usedBy, st ? "R3" : "L3");
				else fprintf(stderr, "controller %d: no %s in its mapping (%s): read from raw button %d\n", i, st ? "R3" : "L3",
				             padUserMapped[i] ? "made with Map Buttons" : "SDL's own", want);
			}
		}
#endif
	}
}

void ui_reopen_pads(void) {
	open_pads();
	update_user_mapped(); /* (an open controller's mapping changes in place) */
}

/* Keyboard keys set with the button mapper (issue #87: a phone's keypad,
 * such as the CAT S22 Flip's, arrives as keys, not as a controller), kept in
 * <state_dir>/keys.txt as "name = scancode" lines, the names a controller
 * mapping's (dpup, b, start, lefttrigger...). Each counts as that controller
 * button, so it goes through the same A / B swap as a controller's. A key
 * set here no longer does what the built-in keys give it (Return: Start). */
#define KEYMAP_MAX 32
static struct {
	int sc;
	int btn; /* an SDL_GameControllerButton, or KEY_L2 / KEY_R2 */
} keyMap[KEYMAP_MAX];
static int nKeyMap;
enum { KEY_L2 = 1000, KEY_R2 };

void ui_key_file(char* out, size_t n) {
	snprintf(out, n, "%s/keys.txt", cfg->stateDir);
}

int ui_key_button(const char* name) {
	if (!strcmp(name, "lefttrigger")) return KEY_L2;
	if (!strcmp(name, "righttrigger")) return KEY_R2;
	SDL_GameControllerButton b = SDL_GameControllerGetButtonFromString(name);
	return b == SDL_CONTROLLER_BUTTON_INVALID ? -1 : (int) b;
}

/* one "name = scancode" binding (keys.txt's lines, deviceKeys' words) */
static void key_bind(const char* name, int sc) {
	int btn = ui_key_button(name);
	if (nKeyMap >= KEYMAP_MAX || btn < 0 || sc <= 0 || sc >= SDL_NUM_SCANCODES) return;
	keyMap[nKeyMap].sc = sc;
	keyMap[nKeyMap].btn = btn;
	++nKeyMap;
}

/* Devices whose keypad has keys built in, used while there's no keys.txt
 * (Map Buttons writes one, which then wins): by Android's ro.product.model
 * (GBADS_KEYS_MODEL stands in for it in tests). The D-pad's arrows are the
 * built-in keys already. */
static const struct {
	const char* model;
	const char* keys;
} deviceKeys[] = {
	/* HW-14: the CAT S22 Flip's keypad, the player's layout (issue #87):
	 * A 3, B 1, X 2, Y 5, L 4, R 6, L2 7, R2 9, Select 8, Start 0 */
	{ "S22 FLIP", "b=32 a=30 x=31 y=34 leftshoulder=33 rightshoulder=35 lefttrigger=36 righttrigger=38 back=37 start=39" },
};

static void device_keys(void) {
	char model[96] = "";
	if (getenv("GBADS_KEYS_MODEL")) snprintf(model, sizeof(model), "%s", getenv("GBADS_KEYS_MODEL"));
#ifdef __ANDROID__
	else __system_property_get("ro.product.model", model);
#endif
	for (size_t d = 0; model[0] && d < SDL_arraysize(deviceKeys); ++d) {
		if (SDL_strcasecmp(model, deviceKeys[d].model)) continue;
		const char* p = deviceKeys[d].keys;
		char name[32];
		int sc, n;
		while (sscanf(p, " %31[a-z0-9]=%d%n", name, &sc, &n) == 2) key_bind(name, sc), p += n;
		fprintf(stderr, "keyboard keys: built in for %s (%d set; Map Buttons replaces them)\n", model, nKeyMap);
		return;
	}
}

void ui_load_keys(void) {
	nKeyMap = 0;
	char path[600];
	ui_key_file(path, sizeof(path));
	FILE* f = fopen(path, "r");
	if (!f) {
		device_keys();
		return;
	}
	char line[256];
	while (fgets(line, sizeof(line), f)) {
		char name[32];
		int sc;
		if (line[0] == '#' || sscanf(line, " %31[a-z0-9] = %d", name, &sc) != 2) continue;
		key_bind(name, sc);
	}
	fclose(f);
	fprintf(stderr, "keyboard keys: %s (%d set)\n", path, nKeyMap);
}

static bool key_down(const Uint8* k, int sc) {
	return k[sc] || scriptKeys[sc];
}

bool ui_keys_held(void) {
	int n;
	const Uint8* k = SDL_GetKeyboardState(&n);
	for (int i = 1; i < n && i < SDL_NUM_SCANCODES; ++i) {
		if (key_down(k, i)) return true;
	}
	return false;
}

/* a built-in key, unless the player set that key to something */
static bool builtin_key(const Uint8* k, int sc) {
	for (int i = 0; i < nKeyMap; ++i) {
		if (keyMap[i].sc == sc) return false;
	}
	return key_down(k, sc);
}

/* Input scripts can press a virtual controller's raw inputs (testing the
 * mapper): JOYBTN:n, JOYHAT:v, JOYAXIS:n,v; JOYBTN:- lets go of them all. */
static SDL_Joystick* scriptPad;
static Sint16 scriptPadRest[6];
static void script_virtual_pad(void) {
	bool wanted = false;
	for (int i = 0; i < scriptLen; ++i) wanted |= !strncmp(script[i].action, "JOY", 3);
	if (!wanted) return;
	int idx = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 20, 1);
	if (idx >= 0) scriptPad = SDL_JoystickOpen(idx);
	SDL_JoystickUpdate();
	for (int i = 0; scriptPad && i < 6; ++i) scriptPadRest[i] = SDL_JoystickGetAxis(scriptPad, i);
	if (!scriptPad) fprintf(stderr, "no virtual controller: %s\n", SDL_GetError());
	open_pads();
}

static void script_joy(const char* a) {
	if (!scriptPad) return;
	int n, v;
	if (!strcmp(a, "JOYBTN:-")) {
		for (int i = 0; i < 20; ++i) SDL_JoystickSetVirtualButton(scriptPad, i, 0);
		SDL_JoystickSetVirtualHat(scriptPad, 0, SDL_HAT_CENTERED);
		for (int i = 0; i < 6; ++i) SDL_JoystickSetVirtualAxis(scriptPad, i, scriptPadRest[i]);
	} else if (sscanf(a, "JOYBTN:%d", &n) == 1) {
		SDL_JoystickSetVirtualButton(scriptPad, n, 1);
	} else if (sscanf(a, "JOYHAT:%d", &v) == 1) {
		SDL_JoystickSetVirtualHat(scriptPad, 0, (Uint8) v);
	} else if (sscanf(a, "JOYAXIS:%d,%d", &n, &v) == 2) {
		SDL_JoystickSetVirtualAxis(scriptPad, n, (Sint16) v);
	}
}

/* Rumble (issue #83). The motor is the controller's own when it has one (an external pad), else the
 * device's (the RG DS Plus's vibration motor shows up as a force-feedback input device of its own,
 * which SDL lists as a haptic device). ui_rumble(level) is called every frame with how hard the
 * game wants it (0..1), times the player's strength; it only talks to the motor when the level
 * moves a step or the last request is about to run out, so it isn't an ioctl a frame. */
static SDL_Haptic* rumbleHaptic;
static bool rumbleHapticTried;
static float rumbleSent;     /* the level the motor was last asked for */
static Uint32 rumbleSentAt;  /* when (SDL_GetTicks) */
static bool rumbleOnPad;     /* the last request went to a controller */

static void rumble_haptic_open(void) {
	if (rumbleHapticTried) return;
	rumbleHapticTried = true;
#ifndef __wasi__
	if (SDL_InitSubSystem(SDL_INIT_HAPTIC) != 0) {
		fprintf(stderr, "rumble: no haptic support (%s)\n", SDL_GetError());
		return;
	}
	int n = SDL_NumHaptics();
	for (int i = 0; i < n; ++i) {
		SDL_Haptic* h = SDL_HapticOpen(i);
		if (!h) {
			fprintf(stderr, "rumble: haptic %d (%s): can't open (%s)\n", i, SDL_HapticName(i), SDL_GetError());
			continue;
		}
		bool ok = SDL_HapticRumbleSupported(h) && SDL_HapticRumbleInit(h) == 0;
		fprintf(stderr, "rumble: haptic %d (%s): %s\n", i, SDL_HapticName(i), ok ? "usable" : "no rumble");
		if (ok && !rumbleHaptic) rumbleHaptic = h;
		else SDL_HapticClose(h);
	}
	if (!rumbleHaptic) fprintf(stderr, "rumble: no haptic motor found (%d device%s)\n", n, n == 1 ? "" : "s");
#endif
}

/* One request to whichever motor there is, for ms. */
static bool rumble_send(float level, Uint32 ms) {
	bool onPad = false;
#ifndef __wasi__
	if (level > 0) {
		Uint16 v = (Uint16) (level * 65535.0f);
		for (int i = 0; i < 8; ++i)
			if (pads[i] && SDL_GameControllerRumble(pads[i], v, v, ms) == 0) onPad = true;
	} else {
		for (int i = 0; i < 8; ++i) if (pads[i] && rumbleOnPad) SDL_GameControllerRumble(pads[i], 0, 0, 0);
	}
	if (!onPad) {
		rumble_haptic_open();
		if (rumbleHaptic) {
			if (level > 0) SDL_HapticRumblePlay(rumbleHaptic, level, ms);
			else SDL_HapticRumbleStop(rumbleHaptic);
		}
	} else if (rumbleHaptic) {
		SDL_HapticRumbleStop(rumbleHaptic);
	}
#else
	(void) level, (void) ms;
#endif
	rumbleOnPad = onPad;
	return onPad;
}

void ui_rumble(float level) {
	if (level < 0) level = 0;
	if (level > 1) level = 1;
	level = floorf(level * 20.0f + 0.5f) / 20.0f; /* steps of 5 % */
	Uint32 now = SDL_GetTicks();
	if ((int) (now - rumbleSentAt) < 0) return; /* a pulse is still running */
	if (level == rumbleSent && (level == 0 || now - rumbleSentAt < 60)) return;
	rumbleSent = level;
	rumbleSentAt = now;
	if (level > 0 || rumbleOnPad || rumbleHaptic) rumble_send(level, 120); /* (each request runs out by itself if we stop asking) */
}

void ui_rumble_pulse(float level, int ms) {
	rumble_send(level, (Uint32) ms);
	rumbleSent = level;
	rumbleSentAt = SDL_GetTicks() + (Uint32) ms; /* (the next ui_rumble doesn't cut it short) */
}

void ui_rumble_once(float level, int ms) {
	if (level <= 0) return;
	rumble_send(level > 1 ? 1 : level, (Uint32) ms);
	rumbleSent = 0; /* (it stops by itself: to ui_rumble the motor is off, so a 0 after it sends nothing) */
	rumbleSentAt = SDL_GetTicks() + (Uint32) ms;
}

/* A controller that folds over the bottom of a phone held upright (8BitDo's
 * FlipPad, issue #107): with pad_cover = auto, the screens are kept above it
 * while one is plugged in. Known by its name; GBADS_TEST_PAD names a pretend
 * one (tests). */
static bool flipPadIn;

static bool flip_pad_name(const char* name) {
	if (!name) return false;
	char low[128];
	size_t n = 0;
	for (; name[n] && n < sizeof(low) - 1; ++n) low[n] = (char) tolower((unsigned char) name[n]);
	low[n] = 0;
	return strstr(low, "flippad") || strstr(low, "flip pad");
}

static void check_flip_pad(void) {
	bool in = flip_pad_name(getenv("GBADS_TEST_PAD"));
	for (int i = 0; i < SDL_NumJoysticks() && !in; ++i) in = flip_pad_name(SDL_JoystickNameForIndex(i));
	if (in == flipPadIn) return;
	flipPadIn = in;
	fprintf(stderr, "controller over the screen (FlipPad): %s (pad_cover = %s)\n", in ? "plugged in" : "gone", cfg->padCover);
	if (views[0].ren && !strcmp(cfg->padCover, "auto")) ui_layout();
}

static void open_pads(void) {
	for (int i = 0; i < SDL_NumJoysticks() && i < 8; ++i) {
		if (!pads[i] && SDL_IsGameController(i)) {
			pads[i] = SDL_GameControllerOpen(i);
			if (pads[i]) {
				fprintf(stderr, "controller: %s (%04x:%04x)\n", SDL_GameControllerName(pads[i]), SDL_JoystickGetDeviceVendor(i), SDL_JoystickGetDeviceProduct(i));
				char* map = SDL_GameControllerMapping(pads[i]);
				if (map) fprintf(stderr, "  mapping: %s\n", map), SDL_free(map);
			}
		} else if (!pads[i] && rawJoys[i] && SDL_IsGameController(i)) {
			/* mapped since (the button mapper): a controller now */
			SDL_JoystickClose(rawJoys[i]);
			rawJoys[i] = NULL;
			pads[i] = SDL_GameControllerOpen(i);
			if (pads[i]) fprintf(stderr, "controller: %s (mapped)\n", SDL_GameControllerName(pads[i]));
		} else if (!pads[i] && !rawJoys[i]) {
			rawJoys[i] = SDL_JoystickOpen(i);
			if (rawJoys[i]) fprintf(stderr, "joystick without mapping: %s (%04x:%04x)\n", SDL_JoystickName(rawJoys[i]), SDL_JoystickGetDeviceVendor(i), SDL_JoystickGetDeviceProduct(i));
		}
	}
	update_user_mapped();
	check_flip_pad();
}

/* The New 3DS's menus (HW-18): always in its build; on the desktop with GBADS_CTR_MENUS=1 (with screens of
 * 400 x 240 and 320 x 240), to see and test them without a console */
bool ui_ctr_menus(void) {
	return i18nCtr;
}

bool ui_init(Config* c, bool wantDual) {
	double tUi = trace_ms();
	cfg = c;
	if (getenv("GBADS_CTR_MENUS") && atoi(getenv("GBADS_CTR_MENUS")) > 0) i18nCtr = true;
	tf_pixel(i18nCtr); /* (HW-18: the 3DS's text on whole pixels) */
	debug = getenv("GBADS_DEBUG") != NULL;
	SDL_SetHint(SDL_HINT_APP_NAME, "GBA DS");
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, cfg->filter == FILTER_SMOOTH ? "linear" : "nearest");
#ifdef __ANDROID__
	SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft");
	SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1"); /* BACK opens the menu instead of closing the app */
	SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0"); /* (SDL lists the device's own as a joystick: setup showed it as an external controller, GEN-18) */
#else
	/* SDL drops controller events while the window isn't focused. Under sway
	 * with both panels (stock ROCKNIX on the RG DS, issue #45) our window may
	 * never get focus, and a tap doesn't give it any: keep the buttons
	 * coming regardless. The environment variable still overrides this. */
	SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
#endif
	setenv("SDL_VIDEO_WAYLAND_WMCLASS", "gba-ds", 0);
	/* (the web build's sound too: web/sdl_audio_web.c, pulled by the page) */
	const Uint32 audioInit = SDL_INIT_AUDIO;
	if (SDL_Init(SDL_INIT_VIDEO | audioInit | SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
		fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
		return false;
	}
	tUi = trace_since("ui_init: SDL_Init (video, audio, controllers)", tUi);
	SDL_ShowCursor(SDL_DISABLE);
	SDL_GameControllerAddMappingsFromFile("gamecontrollerdb.txt");
	if (getenv("SDL_GAMECONTROLLERCONFIG_FILE")) {
		SDL_GameControllerAddMappingsFromFile(getenv("SDL_GAMECONTROLLERCONFIG_FILE"));
	}
	/* mappings made with the button mapper on this device (they win) */
	char mapFile[600];
	ui_mapping_file(mapFile, sizeof(mapFile));
	if (SDL_GameControllerAddMappingsFromFile(mapFile) > 0) fprintf(stderr, "button mappings: %s\n", mapFile);
	load_user_guids(mapFile);
	ui_load_keys();
	open_pads();
	tUi = trace_since("ui_init: controllers opened", tUi);

#ifdef __ANDROID__
	/* SDL only has the display the activity is on. The other one is a
	 * Presentation window in Java (android.c). It's view 1, drawn at
	 * ui_present: with the GPU (the game screen's renderer, made to draw into
	 * the other window), or failing that with a software renderer. */
	/* (GBADS_WINDOW: tools/androidtest, a window of that size, as SDL's
	 * offscreen driver makes a full-screen one 1024x768) */
	if (!create_view(&views[0], 0, "GBA DS", !getenv("GBADS_WINDOW"), 1024, 768)) return false;
	nViews = 1;
	tUi = trace_since("ui_init: game screen's window and renderer made", tUi);
	int sw, sh, w0, h0;
	SDL_RendererInfo ri;
	SDL_GetRendererOutputSize(views[0].ren, &w0, &h0);
	bool gles = SDL_GetRendererInfo(views[0].ren, &ri) == 0 && !strncmp(ri.name, "opengles", 8);
	fprintf(stderr, "game screen renderer: %s, %dx%d\n", gles ? ri.name : "not OpenGL ES", w0, h0);
	if (strcmp(cfg->layout, "single") && android_second_size(&sw, &sh) && gles && !getenv("GBADS_SOFT_SECOND") &&
	    android_second_gpu_init(w0, h0)) {
		views[1].ren = views[0].ren;
		views[1].offwin = views[1].retained = true;
		nViews = 2;
		secondW = sw, secondH = sh, gameW = w0, gameH = h0;
		fprintf(stderr, "second screen: GPU, %dx%d (game screen %dx%d)\n", sw, sh, w0, h0);
	} else if (strcmp(cfg->layout, "single") && android_second_size(&sw, &sh)) {
		fprintf(stderr, "second screen: software\n");
		if (create_software_view(&views[1], sw, sh, SDL_PIXELFORMAT_ABGR8888)) nViews = 2;
	}
	views[0].retained = true; /* drawn only when it changes, like the second screen */
	fprintf(stderr, "android: %s\n", nViews == 2 ? "two screens" : "one screen (no second display)");
	tUi = trace_since("ui_init: second screen set up", tUi);
	ui_layout();
	trace_since("ui_init: layout", tUi);
	return true;
#endif
	int displays = SDL_GetNumVideoDisplays();
	const char* driver = SDL_GetCurrentVideoDriver();
	bool underSway = getenv("SWAYSOCK") != NULL;
	/* (tests: GBADS_TWO_WINDOWS, a window for each screen where SDL has one display) */
	const bool twoWindows = getenv("GBADS_TWO_WINDOWS") != NULL;
	bool dual = !strcmp(cfg->layout, "dual") || twoWindows ||
	            (wantDual && !strcmp(cfg->layout, "auto") && displays >= 2 && !underSway);
	bool fullscreen = strcmp(driver, "offscreen") && strcmp(driver, "dummy") && strcmp(driver, "x11") &&
	                  strcmp(driver, "windows") && strcmp(driver, "cocoa") && !getenv("GBADS_WINDOWED");
	fprintf(stderr, "video driver %s, %d display(s)%s -> %s\n", driver, displays, underSway ? ", sway" : "",
	        dual && displays >= 2 ? "two windows" : "one window");
	for (int i = 0; i < displays && i < 4; ++i) {
		SDL_Rect b = { 0 };
		SDL_GetDisplayBounds(i, &b);
		const char* name = SDL_GetDisplayName(i);
		fprintf(stderr, "  display %d: %s, %dx%d at %d,%d\n", i, name ? name : "?", b.w, b.h, b.x, b.y);
	}
	fprintf(stderr, "touch devices: %d\n", SDL_GetNumTouchDevices());
#ifdef GBADS_DRM_LEASE
	/* one display, the other panel leased from the compositor (Armada's
	 * Game Mode: launch.sh sets GBADS_DRM_LEASE): the game's window on the
	 * display, the second screen drawn in software and put on the panel */
	int lw, lh;
	if (displays < 2 && strcmp(cfg->layout, "single") && drmlease_open(&lw, &lh)) {
		if (!create_view(&views[0], 0, "GBA DS", fullscreen, 720, 480)) return false;
		/* (ARGB8888 is the panel's XRGB8888: copied as it is) */
		if (create_software_view(&views[1], lw, lh, SDL_PIXELFORMAT_ARGB8888)) {
			nViews = 2;
			/* the touchscreen lies as the panel scans out, so it turns back
			 * as the picture does (Right Side Up, 270: touch_rotate 90) */
			if (cfg->touchRotate < 0) cfg->touchRotate = (360 - drmlease_rotation()) % 360;
			fprintf(stderr, "second screen: the leased panel, %dx%d (software), touch turned %d degrees\n", lw, lh, cfg->touchRotate);
		} else {
			drmlease_close();
			nViews = 1;
		}
		ui_layout();
		return true;
	}
#endif
	if (dual && (displays >= 2 || twoWindows)) {
		nViews = 2;
		/* HW-3, HW-2: ROCKNIX's KWin session (Dec 2026) sends every fullscreen
		 * window to the top panel unless its title has a word such as "Bottom"
		 * (its dualscreen.js), and lights the second panel (DEVICE_SECOND_SCREEN,
		 * DSI-1) only while a window covers it: the window on that panel says so */
		const char* secondOut = getenv("DEVICE_SECOND_SCREEN");
		const char* titles[2] = { "GBA DS", "GBA DS map" };
		for (int i = 0; i < 2 && secondOut && secondOut[0]; ++i) {
			const char* name = SDL_GetDisplayName(i);
			if (name && !strcmp(name, secondOut)) {
				titles[i] = "GBA DS Bottom screen";
				fprintf(stderr, "display %d (%s) is the system's second screen: its window is named for it\n", i, name);
			}
		}
		if (!create_view(&views[0], 0, titles[0], true, 720, 480) ||
		    !create_view(&views[1], displays >= 2 ? 1 : 0, titles[1], true, 720, 480)) {
			return false;
		}
	} else {
		nViews = 1;
		bool single = !strcmp(cfg->layout, "single");
		int ww = single ? 720 : 1440, wh = 480;
		if (getenv("SDL_BANANA_PANELS")) {
			/* BananaOS (no compositor): Banana's SDL makes the display both
			 * panels together; the window covers it, and is split like sway's */
			SDL_DisplayMode m;
			if (SDL_GetDesktopDisplayMode(0, &m) == 0 && m.w > 0 && m.h > 0) ww = m.w, wh = m.h;
			fprintf(stderr, "BananaOS: both panels as one window, %dx%d\n", ww, wh);
		}
		if (!create_view(&views[0], 0, "GBA DS", fullscreen, ww, wh)) return false;
	}
	ui_layout();
	return true;
}

static void text_cache_drop(void);
static void disc_drop(void);

/* After a wake (or a renderer reset): the textures ui.c keeps for itself
 * (the scaling pipeline's, the text images, the disc) are let go, to be
 * made again as they're next needed. */
/* the scaling pipeline's cached textures (render targets, shader masks) let go */
static void pipe_drop(void) {
	for (int v = 0; v < 2; ++v) {
		for (int i = 0; i < PIPE_CACHE; ++i) {
			if (pipeTargets[v][i].tex) SDL_DestroyTexture(pipeTargets[v][i].tex);
			if (pipeGrids[v][i].tex) SDL_DestroyTexture(pipeGrids[v][i].tex);
			memset(&pipeTargets[v][i], 0, sizeof(pipeTargets[v][i]));
			memset(&pipeGrids[v][i], 0, sizeof(pipeGrids[v][i]));
		}
	}
}

void ui_textures_reset(void) {
	pipe_drop();
	text_cache_drop();
	disc_drop();
}

void ui_shutdown(void) {
	double tSd = trace_ms();
	ui_rumble(0);
	if (rumbleHaptic) SDL_HapticClose(rumbleHaptic), rumbleHaptic = NULL;
	pipe_drop();
	tSd = trace_since("ui_shutdown: scaling textures destroyed", tSd);
#ifdef GBADS_DRM_LEASE
	drmlease_close();
#endif
	for (int i = 0; i < nViews; ++i) {
		if (i == 0 || views[i].ren != views[0].ren) upscale_forget(views[i].ren), SDL_DestroyRenderer(views[i].ren);
		if (views[i].win) SDL_DestroyWindow(views[i].win);
		if (views[i].surf) SDL_FreeSurface(views[i].surf);
		views[i] = (View) { 0 };
	}
	tSd = trace_since("ui_shutdown: renderers and windows destroyed", tSd);
	SDL_Quit();
	trace_since("ui_shutdown: SDL_Quit", tSd);
}

static void layout_screens(void);

void ui_layout(void) {
	layout_screens();
	ui_layout_pictures();
}

bool ui_screens_differ(void) {
	if (nScreens < 2) return false;
	double a0 = (double) screens[0].rect.w / SDL_max(1, screens[0].rect.h);
	double a1 = (double) screens[1].rect.w / SDL_max(1, screens[1].rect.h);
	return fabs(a0 - a1) > 0.02 * SDL_max(a0, a1);
}

/* Dual-screen handhelds whose screens' sizes we know (docs/devices.csv): the
 * top and bottom screens' resolutions (either way round) and diagonals in
 * inches, for their pixels per inch, which what Android reports doesn't
 * always match. Two with the same resolutions (the Retroid Pocket Duo and
 * Duo Lite): the one nearer what the system reports, else the first. */
static const struct {
	const char* name;
	int tw, th; float tin;
	int bw, bh; float bin;
	const char* chip; /* words in Android's chip names (ro.soc.model, ro.board.platform), where the screens alone don't tell (HW-19) */
} knownDevices[] = {
	{ "AYN Thor", 1920, 1080, 6.0f, 1240, 1080, 3.92f },
	{ "Retroid Pocket Duo", 1920, 1080, 5.5f, 1280, 960, 4.5f, "7790 sun" },
	{ "Retroid Pocket Duo Lite", 1920, 1080, 5.5f, 1280, 960, 4.2f, "6125 trinket" },
	{ "Retroid Pocket Duo Lite Plus", 1920, 1080, 5.5f, 1280, 960, 4.2f, "7790 sun" },
	{ "AYANEO Pocket DS", 1920, 1080, 7.0f, 1024, 768, 5.0f },
	{ "Anbernic RG DDS", 1200, 720, 4.7f, 960, 720, 4.0f },
	{ "Anbernic RG DS Plus", 1024, 768, 4.3f, 1024, 768, 4.3f },
	{ "Anbernic RG DS", 640, 480, 4.0f, 640, 480, 4.0f },
};

static bool same_res(int w, int h, int kw, int kh) {
	return (w == kw && h == kh) || (w == kh && h == kw);
}

/* the system's own figure: Android's DisplayMetrics, or SDL's with a window per display */
static float reported_ppi(int screen) {
	int v = screens[screen].view;
	float ppi = 0;
#ifdef __ANDROID__
	ppi = android_display_ppi(v);
#else
	if (nViews == 2) {
		float d = 0;
		int di = SDL_GetWindowDisplayIndex(views[v].win);
		if (di >= 0 && SDL_GetDisplayDPI(di, &d, NULL, NULL) == 0) ppi = d;
	}
#endif
	return ppi >= 80 && ppi <= 1000 ? ppi : 0; /* (anything else is a made-up value) */
}

float ui_screen_ppi(int screen) {
	if (screen < 0 || screen >= nScreens) return 0;
	float top = 0, bottom = 0;
	if (cfg->screenPpi[0] && sscanf(cfg->screenPpi, "%f,%f", &top, &bottom) == 2 && top > 0 && bottom > 0) return screen ? bottom : top;
	if (nScreens == 2) {
		const SDL_Rect* t = &screens[0].rect;
		const SDL_Rect* b = &screens[1].rect;
		int pick = -1;
		float best = 1e9f, rb = reported_ppi(1);
		for (int i = 0; i < (int) SDL_arraysize(knownDevices); ++i) {
			if (!same_res(t->w, t->h, knownDevices[i].tw, knownDevices[i].th) || !same_res(b->w, b->h, knownDevices[i].bw, knownDevices[i].bh)) continue;
			float bp = hypotf(knownDevices[i].bw, knownDevices[i].bh) / knownDevices[i].bin;
			float d = rb > 0 ? fabsf(bp - rb) : (pick < 0 ? 0 : 1e9f);
			if (d < best) best = d, pick = i;
		}
		if (pick >= 0) {
			static int logged = -1;
			if (logged != pick) logged = pick, fprintf(stderr, "screens: known device, %s\n", knownDevices[pick].name);
			return screen ? hypotf(knownDevices[pick].bw, knownDevices[pick].bh) / knownDevices[pick].bin
			              : hypotf(knownDevices[pick].tw, knownDevices[pick].th) / knownDevices[pick].tin;
		}
	}
	return reported_ppi(screen);
}

/* screen_match (Display: screen shapes; experimental): the wider screen's
 * pictures keep to the other screen's shape (aspect: the largest such area,
 * centred), or also its real size (size: by the screens' pixels per inch,
 * against the edge nearest the other screen: a top screen's bottom), so a
 * picture that goes on over both (Pokémon Pinball's table) carries on
 * across. Nothing when the shapes already match. */
void ui_layout_pictures(void) {
	/* screen_placement = no_gap (issue #46): with two screens, the top one's
	 * pictures against its bottom edge and the bottom one's against its
	 * top, so the two are as close together as they can be */
	bool gap = !strcmp(cfg->screenPlace, "no_gap") && nScreens == 2;
	for (int i = 0; i < nScreens; ++i) {
		screens[i].pic = (SDL_Rect) { 0, 0, screens[i].rect.w, screens[i].rect.h };
		screens[i].align = gap ? (i == 0 ? 1 : -1) : 0;
	}
	bool aspect = !strcmp(cfg->screenMatch, "aspect"), size = !strcmp(cfg->screenMatch, "size");
	static char logged[96];
	char note[64] = "";
	if ((aspect || size) && ui_screens_differ()) {
		double a0 = (double) screens[0].rect.w / screens[0].rect.h, a1 = (double) screens[1].rect.w / screens[1].rect.h;
		int wide = a0 > a1 ? 0 : 1, narrow = 1 - wide;
		const SDL_Rect* W = &screens[wide].rect;
		const SDL_Rect* N = &screens[narrow].rect;
		double a = (double) N->w / N->h;
		int w = W->h * a + 0.5, h = W->h;
		float pw = ui_screen_ppi(wide), pn = ui_screen_ppi(narrow);
		if (size && pw > 0 && pn > 0) w = N->w * pw / pn + 0.5, h = N->h * pw / pn + 0.5;
		else if (size) snprintf(note, sizeof(note), " (sizes not known: shapes only)");
		if (w > W->w) h = h * W->w / w, w = W->w;
		if (h > W->h) w = w * W->h / h, h = W->h;
		int y = size ? (wide == 0 ? W->h - h : 0) : (W->h - h) / 2;
		screens[wide].pic = (SDL_Rect) { (W->w - w) / 2, y, w, h };
		snprintf(note + strlen(note), sizeof(note) - strlen(note), " %dx%d on screen %d", w, h, wide);
	}
	char line[96];
	snprintf(line, sizeof(line), "%s%s, placement %s", cfg->screenMatch, note, gap ? "no_gap" : "center");
	if (strcmp(line, logged)) {
		snprintf(logged, sizeof(logged), "%s", line);
		fprintf(stderr, "screen shapes: %s (ppi %.0f / %.0f)\n", line, ui_screen_ppi(0), ui_screen_ppi(1));
	}
}

static bool oneDisplay; /* (set by layout_screens) */
static bool stripMode; /* the game list's strip over the list (GEN-19; set by layout_screens) */
static bool gameAlone; /* the game's second screen only ever shows its logo (ui_set_game_alone) */
static float stripPx;  /* the strip's layout unit */
static int stripExtra; /* pixels the strip needs beyond UI_STRIP_UNITS (a larger ROM path, GEN-21) */
bool ui_list_strip(void) { return stripMode; }
bool ui_list_strip_extra(int px) {
	if (px == stripExtra) return false;
	stripExtra = px;
	if (!stripMode) return false;
	ui_layout();
	return true;
}
static enum UiFace face = UI_FACE_GAME; /* what is up: decides how one display is cut (GEN-19) */

/* GEN-19, the one place that says how one display is cut, by what is up:
 * - the game: both screens on it as One display says (Game only: one);
 * - a menu (the pause menu and its screens, the game list's Settings and
 *   its screens, the update notice): one screen over the whole display;
 * - the game list: both screens as One display says, as on a two-screen
 *   device (the list on the touch screen, the game's preview on the
 *   other), unless the list's part would be too small or the wrong shape
 *   (list_part_fits): then the list alone.
 * Two displays (or a window over two panels) aren't cut: this changes nothing there. */
void ui_face(enum UiFace f) {
	if (f == face) return;
	face = f;
	if (oneDisplay) ui_layout();
}

/* HW-14: the game playing has nothing but its logo for the second screen
 * (second_logo_only_game): on a small display it has all of it */
void ui_set_game_alone(bool alone) {
	if (alone == gameAlone) return;
	gameAlone = alone;
	if (oneDisplay && face == UI_FACE_GAME) ui_layout();
}

enum UiFace ui_face_now(void) {
	return face;
}

bool ui_one_display(void) {
	return oneDisplay;
}

/* the game list's part of one display is big enough and of a shape its
 * header, sort bar and tiles are laid out for (they're sized by its height):
 * at least the RG DS's 640x480 screen, and from a little narrower than
 * square (a phone held upright, stacked: 1080x1200) to twice as wide as tall */
static bool list_part_fits(SDL_Rect r) {
	return r.w >= 640 && r.h >= 480 && r.w * 10 >= r.h * 8 && r.w <= r.h * 2;
}

/* How many of the window's rows, from the bottom, a controller over the
 * display covers (pad_cover; above): only held upright, with one display;
 * pad_cover_mm by the display's pixels per inch, else 45 % of it, and never
 * more than 60 %. */
static int pad_cover(int w, int h) {
	if (nViews != 1 || h <= w || !strcmp(cfg->padCover, "off") || (!strcmp(cfg->padCover, "auto") && !flipPadIn)) return 0;
	float hd = 0, vd = 0;
	int di = views[0].win ? SDL_GetWindowDisplayIndex(views[0].win) : -1;
	if (di >= 0 && SDL_GetDisplayDPI(di, NULL, &hd, &vd) == 0 && hd > 0) vd = (hd + vd) / 2;
	int px = vd >= 80 && vd <= 1000 ? (int) (SDL_clamp(cfg->padCoverMm, 0, 200) / 25.4f * vd) : h * 45 / 100;
	px = SDL_min(px, h * 60 / 100);
	static int logged = -1;
	if (px != logged) logged = px, fprintf(stderr, "screens: %d rows kept for the controller over the screen (%d mm at %.0f ppi)\n", px, cfg->padCoverMm, vd);
	return px;
}

static void layout_screens(void) {
	oneDisplay = false;
	stripMode = false;
	if (nViews == 2) {
		nScreens = 2;
#ifdef __ANDROID__
		/* screens in physical order as on ROCKNIX (0 top: the game; 1 bottom:
		 * the menus). Android doesn't say where its displays are: with two
		 * of a size, the activity's (view 0, display 0) is the bottom one,
		 * as on the RG DS; else the larger one is on top, as on the AYN Thor
		 * (1920x1080 over 1240x1080) and other clamshells. top_screen = app
		 * / second says which instead. */
		int w0, h0, w1, h1;
		view_size(0, &w0, &h0);
		view_size(1, &w1, &h1);
		bool appOnTop = !strcmp(cfg->topScreen, "app") ? true
		                : !strcmp(cfg->topScreen, "second") ? false
		                : (long) w0 * h0 > (long) w1 * h1 * 11 / 10;
		static int logged = -1;
		if (logged != appOnTop) {
			logged = appOnTop;
			fprintf(stderr, "screens: %s on top (%dx%d over %dx%d; top_screen = %s)\n", appOnTop ? "the app's display" : "the second display",
			        appOnTop ? w0 : w1, appOnTop ? h0 : h1, appOnTop ? w1 : w0, appOnTop ? h1 : h0, cfg->topScreen);
		}
#else
		/* HW-3: a window per display, the top screen the one whose display is
		 * higher in the layout (ROCKNIX's KWin, Dec 2026, numbers the bottom
		 * panel DSI-1 display 0, at 0,768 below DSI-2). Displays side by side
		 * or all at 0,0 (SDL's KMSDRM on BananaOS) keep display 0 on top, as
		 * before. top_screen = app / second says which instead. */
		SDL_Rect b0 = { 0 }, b1 = { 0 };
		int d0 = SDL_GetWindowDisplayIndex(views[0].win), d1 = SDL_GetWindowDisplayIndex(views[1].win);
		bool placed = d0 >= 0 && d1 >= 0 && d0 != d1 && SDL_GetDisplayBounds(d0, &b0) == 0 && SDL_GetDisplayBounds(d1, &b1) == 0;
		bool appOnTop = !strcmp(cfg->topScreen, "app") ? true
		                : !strcmp(cfg->topScreen, "second") ? false
		                : !(placed && b1.y + b1.h <= b0.y);
		static int logged = -1;
		if (logged != appOnTop) {
			logged = appOnTop;
			fprintf(stderr, "screens: display %d on top (display %d at %d,%d, display %d at %d,%d; top_screen = %s)\n", appOnTop ? d0 : d1,
			        d0, b0.x, b0.y, d1, b1.x, b1.y, cfg->topScreen);
		}
#endif
		for (int i = 0; i < 2; ++i) {
			int w, h;
			view_size(i, &w, &h);
			screens[appOnTop ? i : 1 - i] = (Screen) { i, { 0, 0, w, h } };
		}
		return;
	}
	int w, h;
	SDL_GetRendererOutputSize(views[0].ren, &w, &h);
	/* tests: two screens of other sizes stacked in the window (the top one
	 * first), as on devices whose screens differ: GBADS_SCREENS=1920x1080,1240x1080
	 * (with GBADS_WINDOW the larger width x the heights together) */
	int tw0, th0, tw1, th1;
	if (getenv("GBADS_SCREENS") && sscanf(getenv("GBADS_SCREENS"), "%dx%d,%dx%d", &tw0, &th0, &tw1, &th1) == 4) {
		nScreens = 2;
		screens[0] = (Screen) { 0, { (w - tw0) / 2, 0, tw0, th0 } };
		screens[1] = (Screen) { 0, { (w - tw1) / 2, th0, tw1, th1 } };
		return;
	}
	/* a controller over the bottom of the display (above): the screens cut
	 * from the part above it */
	int cover = pad_cover(w, h);
	h -= cover;
	const char* lay = cfg->layout;
	/* a hinge across the middle of one display (Surface Duo spanned over
	 * both screens, issue #48): a screen each side of it, the hinge's
	 * pixels left out */
	int gap = 0;
#ifdef __ANDROID__
	gap = android_hinge_gap(w, h);
#endif
	if (!strcmp(lay, "auto") || !strcmp(lay, "dual")) {
		if (gap > 0) lay = h > w ? "span-v" : "span-h";
		else lay = w >= h * 18 / 10 ? "span-h" : h >= w * 12 / 10 ? "span-v" : "single";
	}
	/* HW-14: a small display cut in two by itself (Android, no hinge; the CAT
	 * S22 Flip's 480x640): each half too small for the game list (GEN-19's
	 * measure), so it's cut as one display is instead, One display's Game only
	 * standing for automatic there (smallSplit, below) */
	bool smallSplit = false;
#ifdef __ANDROID__
	if (gap == 0 && !strcmp(cfg->layout, "auto") && (!strcmp(lay, "span-v") || !strcmp(lay, "span-h"))) {
		SDL_Rect half = !strcmp(lay, "span-v") ? (SDL_Rect) { 0, 0, w, h / 2 } : (SDL_Rect) { 0, 0, w / 2, h };
		if (!list_part_fits(half)) smallSplit = true, lay = "small";
	}
#endif
	static char logged[64];
	char line[64];
	snprintf(line, sizeof(line), "%dx%d %s gap %d cover %d", w, h + cover, lay, gap, cover);
	if (strcmp(line, logged)) snprintf(logged, sizeof(logged), "%s", line), fprintf(stderr, "screens: one window, %s\n", line);
	if (!strcmp(lay, "span-h")) {
		nScreens = 2;
		int s = (w - gap) / 2;
		screens[0] = (Screen) { 0, { 0, 0, s, h } };
		screens[1] = (Screen) { 0, { s + gap, 0, w - s - gap, h } };
	} else if (!strcmp(lay, "span-v")) {
		nScreens = 2;
		int s = (h - gap) / 2;
		screens[0] = (Screen) { 0, { 0, 0, w, s } };
		screens[1] = (Screen) { 0, { 0, s + gap, w, h - s - gap } };
	} else {
		/* one display, both screens on it (issue #84): the game and the
		 * second screen side by side (the long way of the display with
		 * "auto") or stacked, the second one's share of it 50 / 40 / 30 %.
		 * Where the game is (swap) is the player's, as with two screens. */
		oneDisplay = true;
		const char* sl = cfg->singleLayout;
		/* HW-14: a small display's Game only (the default) is automatic: both screens,
		 * but the whole display for a game with nothing but its logo for the second */
		if (smallSplit && !strcmp(sl, "off") && !(face == UI_FACE_GAME && gameAlone)) sl = "auto";
		bool together = strcmp(sl, "off") != 0 && strcmp(sl, "single") != 0 && face != UI_FACE_MENU;
		if (together) {
			bool side = !strcmp(sl, "side") || (!strcmp(sl, "auto") && w >= h);
			int pct = !strcmp(cfg->singleSize, "small") ? 30 : !strcmp(cfg->singleSize, "medium") ? 40 : 50;
			int total = side ? w : h;
			int sec = total * pct / 100, gm = total - sec;
			int a = cfg->swap ? sec : gm; /* screen 0's length, screen 1's the rest */
			nScreens = 2;
			if (side) {
				screens[0] = (Screen) { 0, { 0, 0, a, h } };
				screens[1] = (Screen) { 0, { a, 0, w - a, h } };
			} else {
				screens[0] = (Screen) { 0, { 0, 0, w, a } };
				screens[1] = (Screen) { 0, { 0, a, w, h - a } };
			}
			static char loggedS[96];
			char ls[96];
			bool fits = true;
			if (face == UI_FACE_LIST) fits = list_part_fits(screens[ui_touch_screen()].rect);
			snprintf(ls, sizeof(ls), "%dx%d %s %d%% swap %d%s", w, h, side ? "side" : "stacked", pct, cfg->swap,
			         face == UI_FACE_LIST ? (fits ? " (game list)" : " (game list: its part too small, the strip over the list)") : "");
			if (strcmp(ls, loggedS)) snprintf(loggedS, sizeof(loggedS), "%s", ls), fprintf(stderr, "screens: both on one display, %s\n", ls);
			if (fits) return;
		}
		nScreens = 1;
		screens[0] = (Screen) { 0, { 0, 0, w, h } };
		if (face == UI_FACE_LIST) {
			/* GEN-19: never the list alone on one display: the selected game's details
			 * in a strip across the top (a unit of a 256th of the width, as the RG DS
			 * Plus's other screen is across, the strip at most a quarter of the height),
			 * the list under it */
			stripPx = SDL_max(2.0f, SDL_min(w / 256.0f, h / 4.0f / UI_STRIP_UNITS));
			int s = SDL_min((int) (stripPx * UI_STRIP_UNITS) + stripExtra, h / 2);
			nScreens = 2;
			stripMode = true;
			screens[0] = (Screen) { 0, { 0, 0, w, s } };
			screens[1] = (Screen) { 0, { 0, s, w, h - s } };
			static char loggedS[64];
			char ls[64];
			snprintf(ls, sizeof(ls), "%dx%d, strip %d", w, h, s);
			if (strcmp(ls, loggedS)) snprintf(loggedS, sizeof(loggedS), "%s", ls), fprintf(stderr, "screens: game list strip, %s\n", ls);
		}
	}
}

static void sway_span(void) {
	if (!cfg->sway || !getenv("SWAYSOCK") || nViews != 1 || !strcmp(cfg->layout, "single")) return;
	char cmd[256];
	snprintf(cmd, sizeof(cmd), "swaymsg '[pid=%d] fullscreen enable global' >/dev/null 2>&1", (int) getpid());
	if (system(cmd) != 0) fprintf(stderr, "note: swaymsg global fullscreen failed\n");
}

void ui_tick(void) {
	++ticks;
	if (ticks == 2 || ticks == 30 || ticks == 120) sway_span();
	run_script();
	if (cfg->quitAfter && (long) ticks >= cfg->quitAfter) uiQuit = 1;
}

uint64_t ui_ticks(void) {
	return ticks;
}

int ui_touch_screen(void) {
	if (nScreens < 2) return 0;
	if (stripMode) return 1; /* (the list, under the strip) */
#ifdef __ANDROID__
	if (lastTouchScreen >= 0 && lastTouchScreen < nScreens) return lastTouchScreen;
#endif
	return !strcmp(cfg->touchScreen, "first") ? 0 : 1;
}

int ui_other_screen(void) {
	if (nScreens < 2) return 0;
	return 1 - ui_touch_screen();
}

/* ------------------------------------------------------------- input */

static int view_of_window(Uint32 id) {
#ifdef __ANDROID__
	if (id == GBADS_SECOND_WINDOW_ID) return nViews == 2 ? 1 : -1;
#endif
	for (int i = 0; i < nViews; ++i) {
		if (views[i].win && SDL_GetWindowID(views[i].win) == id) return i;
	}
	return -1;
}

#ifdef __ANDROID__
static void menu_input(void); /* (below, by the retained views) */
#endif
static bool fenceUntilDown; /* ui_pointer_fence: lifts and moves dropped until a new touch */
static void queue_pointer(int kind, int view, float px, float py, bool normalized) {
	if (fenceUntilDown) {
		if (kind != 1) return;
		fenceUntilDown = false;
	}
#ifdef __ANDROID__
	if (kind == 1) android_perf_input();
	menu_input(); /* (a finger still moving counts: a long drag) */
#endif
	Pointer p = { kind, 0, 0, 0 };
	int ts = ui_touch_screen();
	if (normalized && !strcmp(cfg->touchMap, "screen")) {
		/* touch panel coordinates cover just the touch screen (a finger on
		 * its right or bottom edge comes as 1.0, or a little past 0-1 as it
		 * slides off: kept on the screen, so a lift there isn't lost) */
		p.screen = ts;
		p.x = SDL_clamp((int) (px * screens[ts].rect.w), 0, screens[ts].rect.w - 1);
		p.y = SDL_clamp((int) (py * screens[ts].rect.h), 0, screens[ts].rect.h - 1);
	} else {
		if (view < 0) view = screens[ts].view;
		int w, h;
		view_size(view, &w, &h);
		int x, y;
		if (normalized) {
			/* (kept in the view: 1.0 at the right or bottom edge, a little
			 * past 0-1 sliding off; dropped, a lift there would be lost) */
			x = SDL_clamp((int) (px * w), 0, w - 1);
			y = SDL_clamp((int) (py * h), 0, h - 1);
		} else {
			int ww, wh;
			SDL_GetWindowSize(views[view].win, &ww, &wh);
			x = (int) (px * w / (ww ? ww : 1));
			y = (int) (py * h / (wh ? wh : 1));
		}
		p.screen = -1;
		for (int i = 0; i < nScreens; ++i) {
			SDL_Rect* r = &screens[i].rect;
			if (screens[i].view == view && x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h) {
				p.screen = i;
				p.x = x - r->x;
				p.y = y - r->y;
			}
		}
		if (p.screen < 0) return;
	}
	if (debug) fprintf(stderr, "pointer kind %d screen %d at %d,%d\n", p.kind, p.screen, p.x, p.y);
#ifdef __ANDROID__
	if (p.kind != 3) {
		fprintf(stderr, "touch %s on screen %d (%s display) at %d,%d\n", p.kind == 1 ? "down" : "up", p.screen,
		        screens[p.screen].view == 0 ? "game activity's" : "second", p.x, p.y);
	}
	if (p.kind == 1) lastTouchScreen = p.screen;
#endif
	int next = (pqTail + 1) % PQ;
	if (next != pqHead) {
		pq[pqTail] = p;
		pqTail = next;
	}
}

static void evdev_touch_poll(void);
/* Taps made before now go (issue #112: a double tap that started a game opened its pause menu once it
 * was up): what the touchscreen has sent so far is read and dropped, SDL's queued touches too, and a
 * finger still down counts only once it's lifted and touches again. */
void ui_pointer_fence(void) {
	evdev_touch_poll();
	SDL_PumpEvents();
	SDL_FlushEvents(SDL_FINGERDOWN, SDL_FINGERMOTION);
	SDL_FlushEvents(SDL_MOUSEMOTION, SDL_MOUSEWHEEL);
	pqHead = pqTail;
	fenceUntilDown = true;
}

static bool slide_running(void);
bool ui_next_pointer(Pointer* p) {
	if (slide_running()) {
		/* (a screen still coming in: no touch reaches it before it's there; issue #112) */
		pqHead = pqTail;
		return false;
	}
	if (pqHead == pqTail) return false;
	*p = pq[pqHead];
	pqHead = (pqHead + 1) % PQ;
	return true;
}

static bool mouseDown;
static void (*backgroundFn)(void);
#ifdef __ANDROID__
static void retained_invalidate(void);
#endif

void ui_on_background(void (*fn)(void)) {
	backgroundFn = fn;
}

static void (*foregroundFn)(void);

void ui_on_foreground(void (*fn)(void)) {
	foregroundFn = fn;
}

#if defined(__linux__) && !defined(__ANDROID__) && !defined(__wasi__)
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
/* touch_device: the touchscreen read straight from its input device. One
 * finger: its position and whether it's down, sent on as SDL's would be. */
static int evTouchFd = -2; /* -2: not opened yet; -1: none */
static int evVolFd = -2;   /* the volume keys' device, the same way */
static struct { int min, max; } evAx[2];
static int evX, evY, evDown, evWasDown, evLogged;
static bool evMoved;

static void evdev_touch_poll(void) {
	if (evTouchFd == -2) {
		evTouchFd = -1;
		if (!cfg->touchDevice[0]) return;
		/* the system call itself, not libc's open: on the AYN Thor, started
		 * from Steam (Armada's Game Mode), open answered ENODEV for the
		 * touchscreens in MHGU Recomp's DRM lease build while the system call
		 * worked (Steam's preloaded overlay library is the likely cause) */
		evTouchFd = (int) syscall(SYS_openat, AT_FDCWD, cfg->touchDevice, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		if (evTouchFd < 0) {
			fprintf(stderr, "touch device %s: can't open it\n", cfg->touchDevice);
			return;
		}
		for (int a = 0; a < 2; ++a) {
			struct input_absinfo ai = { 0 };
			if (ioctl(evTouchFd, EVIOCGABS(a ? ABS_MT_POSITION_Y : ABS_MT_POSITION_X), &ai) < 0 || ai.maximum <= ai.minimum) {
				ioctl(evTouchFd, EVIOCGABS(a ? ABS_Y : ABS_X), &ai);
			}
			evAx[a].min = ai.minimum, evAx[a].max = ai.maximum;
		}
		if (cfg->touchRotate < 0) cfg->touchRotate = evAx[0].max - evAx[0].min >= evAx[1].max - evAx[1].min ? 0 : 90;
		/* ours alone while GBA DS runs (fails if another program holds it) */
		int grab = ioctl(evTouchFd, EVIOCGRAB, 1);
		char name[64] = "?";
		ioctl(evTouchFd, EVIOCGNAME(sizeof(name)), name);
		fprintf(stderr, "touch device %s (%s): x %d..%d, y %d..%d, turned %d degrees%s\n", cfg->touchDevice, name, evAx[0].min,
		        evAx[0].max, evAx[1].min, evAx[1].max, cfg->touchRotate, grab < 0 ? ", held by another program" : "");
	}
	if (evTouchFd < 0) return;
	struct input_event ie[64];
	ssize_t n;
	while ((n = read(evTouchFd, ie, sizeof(ie))) > 0) {
		for (int i = 0; i < (int) (n / sizeof(ie[0])); ++i) {
			const struct input_event* e = &ie[i];
			static int rawEv;
			if (debug && rawEv < 24 && e->type != EV_SYN) {
				++rawEv;
				fprintf(stderr, "touch device event: type %d code %d value %d\n", e->type, e->code, e->value);
			}
			if (e->type == EV_ABS && (e->code == ABS_MT_POSITION_X || e->code == ABS_X)) evX = e->value, evMoved = true;
			else if (e->type == EV_ABS && (e->code == ABS_MT_POSITION_Y || e->code == ABS_Y)) evY = e->value, evMoved = true;
			else if (e->type == EV_KEY && e->code == BTN_TOUCH) evDown = e->value != 0;
			else if (e->type == EV_ABS && e->code == ABS_MT_TRACKING_ID) evDown = e->value >= 0;
			else if (e->type == EV_SYN && e->code == SYN_REPORT) {
				float fx = (float) (evX - evAx[0].min) / SDL_max(1, evAx[0].max - evAx[0].min);
				float fy = (float) (evY - evAx[1].min) / SDL_max(1, evAx[1].max - evAx[1].min);
				float nx = fx, ny = fy;
				switch (cfg->touchRotate) {
				case 90: nx = fy, ny = 1 - fx; break;
				case 180: nx = 1 - fx, ny = 1 - fy; break;
				case 270: nx = 1 - fy, ny = fx; break;
				}
				nx = SDL_clamp(nx, 0.0f, 1.0f), ny = SDL_clamp(ny, 0.0f, 1.0f);
				int kind = evDown && !evWasDown ? 1 : !evDown && evWasDown ? 2 : evDown && evMoved ? 3 : 0;
				if (kind && kind != 3 && (debug || evLogged < 6)) {
					++evLogged;
					fprintf(stderr, "touch %s: raw %d,%d -> %.3f,%.3f\n", kind == 1 ? "down" : "up", evX, evY, nx, ny);
				}
				if (kind) queue_pointer(kind, -1, nx, ny, true);
				evWasDown = evDown;
				evMoved = false;
			}
		}
	}
}

/* GBA DS's own volume, where the system leaves the volume keys to the
 * program running (launch.sh sets GBADS_VOLUME to the file that keeps it:
 * the RG DS Plus's Stock Linux OS, whose ports play straight to the sound card).
 * The keys come as key events, from their input device, or as raw joystick
 * buttons (GBADS_VOLUME_BUTTONS=up,down). */
static int softVolume = -1; /* 0-100; -1: not read yet */

static const char* volume_file(void) {
	return getenv("GBADS_VOLUME");
}

int ui_volume(void) {
	if (softVolume < 0) {
		softVolume = 100;
		FILE* f = volume_file() ? fopen(volume_file(), "r") : NULL;
		if (f) {
			int v;
			if (fscanf(f, "%d", &v) == 1) softVolume = SDL_clamp(v, 0, 100);
			fclose(f);
		}
	}
	return softVolume;
}

static void volume_key(bool up) {
	if (!volume_file()) return;
	softVolume = SDL_clamp(ui_volume() + (up ? 5 : -5), 0, 100);
	FILE* f = fopen(volume_file(), "w");
	if (f) {
		fprintf(f, "%d\n", softVolume);
		fclose(f);
	}
	static int volLogged;
	if (debug || volLogged++ < 8) fprintf(stderr, "volume %s: %d%%\n", up ? "up" : "down", softVolume);
	ui_osd("Volume %d%%", softVolume);
}

static void volume_button(int button) {
	static int vb[2] = { -2, -2 };
	if (vb[0] == -2) {
		vb[0] = vb[1] = -1;
		const char* e = getenv("GBADS_VOLUME_BUTTONS");
		if (e) sscanf(e, "%d,%d", &vb[0], &vb[1]);
	}
	if (button >= 0 && button == vb[0]) volume_key(true);
	else if (button >= 0 && button == vb[1]) volume_key(false);
}

#define EVBIT(b, n) ((b)[(n) / 8] & (1 << ((n) % 8)))
static void evdev_volume_poll(void) {
	if (evVolFd == -2) {
		evVolFd = -1;
		if (!volume_file()) return;
		for (int i = 0; i < 32 && evVolFd < 0; ++i) {
			char path[32];
			snprintf(path, sizeof(path), "/dev/input/event%d", i);
			int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
			if (fd < 0) continue;
			unsigned char keys[KEY_MAX / 8 + 1] = { 0 };
			unsigned char abs[ABS_MAX / 8 + 1] = { 0 };
			ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keys)), keys);
			ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(abs)), abs);
			bool other = false, anyAbs = false;
			for (int k = 0; k < KEY_MAX; ++k) {
				if (EVBIT(keys, k) && k != KEY_VOLUMEUP && k != KEY_VOLUMEDOWN && k != KEY_MUTE) other = true;
			}
			for (int a = 0; a < ABS_MAX; ++a) anyAbs |= EVBIT(abs, a) != 0;
			if (!EVBIT(keys, KEY_VOLUMEUP) || anyAbs) {
				close(fd);
				continue;
			}
			char name[64] = "?";
			ioctl(fd, EVIOCGNAME(sizeof(name)), name);
			int grab = other ? -1 : ioctl(fd, EVIOCGRAB, 1);
			fprintf(stderr, "volume keys: %s (%s)%s\n", path, name, grab == 0 ? ", ours alone" : other ? ", shared (it has other keys)" : ", shared (held by another program)");
			evVolFd = fd;
		}
		if (evVolFd < 0) fprintf(stderr, "volume keys: no input device has them\n");
	}
	if (evVolFd < 0) return;
	struct input_event ie[16];
	ssize_t n;
	while ((n = read(evVolFd, ie, sizeof(ie))) > 0) {
		for (int i = 0; i < (int) (n / sizeof(ie[0])); ++i) {
			/* presses and auto-repeats */
			if (ie[i].type == EV_KEY && ie[i].value && (ie[i].code == KEY_VOLUMEUP || ie[i].code == KEY_VOLUMEDOWN)) {
				volume_key(ie[i].code == KEY_VOLUMEUP);
			}
		}
	}
}
#else
static void evdev_touch_poll(void) {}
static void evdev_volume_poll(void) {}
static void volume_key(bool up) { (void) up; }
int ui_volume(void) { return 100; }
static void volume_button(int button) { (void) button; }
static const int evVolFd = -1;
#endif

static bool renderReset; /* the renderer lost its textures (SDL told us) */

bool ui_render_reset(void) {
	bool r = renderReset;
	renderReset = false;
	return r;
}

bool ui_events(void) {
	evdev_touch_poll();
	evdev_volume_poll();
	SDL_Event ev;
	while (SDL_PollEvent(&ev)) {
		switch (ev.type) {
		case SDL_QUIT:
			trace("sdl: quit requested");
			uiQuit = 1;
			break;
		case SDL_APP_TERMINATING:
		case SDL_APP_LOWMEMORY:
		case SDL_APP_DIDENTERBACKGROUND:
		case SDL_APP_WILLENTERFOREGROUND:
			trace("sdl: %s", ev.type == SDL_APP_TERMINATING ? "app terminating" : ev.type == SDL_APP_LOWMEMORY ? "LOW MEMORY"
			                 : ev.type == SDL_APP_DIDENTERBACKGROUND ? "did enter background" : "will enter foreground");
			break;
		case SDL_APP_WILLENTERBACKGROUND:
			/* now: SDL stops this thread at its next event pump (Android) */
			trace("sdl: will enter background");
			fprintf(stderr, RUN_AWAY "\n");
			if (backgroundFn) backgroundFn();
#ifdef __ANDROID__
			android_second_restore(); /* SDL puts its own surfaces away for the pause */
#endif
			break;
		case SDL_RENDER_DEVICE_RESET:
		case SDL_RENDER_TARGETS_RESET:
			fprintf(stderr, "the renderer was reset (%s)\n", ev.type == SDL_RENDER_DEVICE_RESET ? "device" : "targets");
			renderReset = true;
			if (ev.type == SDL_RENDER_DEVICE_RESET) ui_backdrop_drop(); /* (the dots' textures went with it) */
			break;
		case SDL_APP_DIDENTERFOREGROUND:
			trace("sdl: did enter foreground");
			fprintf(stderr, RUN_BACK "\n");
#ifdef __ANDROID__
			retained_invalidate(); /* SDL's window surface is a new one: redraw both screens */
#endif
			if (foregroundFn) foregroundFn();
			break;
		case SDL_CONTROLLERDEVICEADDED:
		case SDL_JOYDEVICEADDED:
			open_pads();
			break;
		case SDL_JOYDEVICEREMOVED:
			check_flip_pad();
			break;
		case SDL_WINDOWEVENT: {
			static const char* const wnames[] = { "none", "shown", "hidden", "exposed", "moved", "resized", "size changed", "minimized", "maximized",
				                                  "restored", "mouse enter", "mouse leave", "focus gained", "focus lost", "close", "take focus", "hit test" };
			if (ev.window.event >= SDL_WINDOWEVENT_SHOWN && ev.window.event != SDL_WINDOWEVENT_MOVED && ev.window.event != SDL_WINDOWEVENT_ENTER &&
			    ev.window.event != SDL_WINDOWEVENT_LEAVE)
				trace("sdl: window %u %s %d,%d", (unsigned) ev.window.windowID, ev.window.event < 17 ? wnames[ev.window.event] : "?", ev.window.data1, ev.window.data2);
		}
			if (ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED || ev.window.event == SDL_WINDOWEVENT_RESIZED) {
				ui_layout();
			}
			break;
		case SDL_JOYHATMOTION:
			if (ev.jhat.value != SDL_HAT_CENTERED) raw_push('h', ev.jhat.which, ev.jhat.hat, ev.jhat.value);
			break;
		case SDL_JOYAXISMOTION:
			raw_push('a', ev.jaxis.which, ev.jaxis.axis, ev.jaxis.value);
			break;
		case SDL_JOYBUTTONDOWN:
			raw_push('b', ev.jbutton.which, ev.jbutton.button, 1);
#ifdef __ANDROID__
			/* buttons outside the standard set (15 L2, 16 R2, 17 C, 18 Z...) */
			if (!debug && ev.jbutton.button >= 15) fprintf(stderr, "raw joystick button %d\n", ev.jbutton.button);
			/* L3 / R3: kept until read, so a press let go of before the next
			 * frame still counts (ui_read_buttons) */
			if (ev.jbutton.button == SDL_CONTROLLER_BUTTON_LEFTSTICK || ev.jbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK) {
				int s = ev.jbutton.button - SDL_CONTROLLER_BUTTON_LEFTSTICK;
				rawStickTap[s] = true;
				rawStickDownAt[s] = SDL_GetTicks();
			}
#endif
			{
				static int rawLogged;
				if (debug || rawLogged++ < 8) fprintf(stderr, "raw joystick %d button %d (use home_button = %d to make it HOME)\n",
				                                      (int) ev.jbutton.which, ev.jbutton.button, ev.jbutton.button);
			}
			volume_button(ev.jbutton.button);
			break;
#ifdef __ANDROID__
		case SDL_JOYBUTTONUP:
			if (ev.jbutton.button == SDL_CONTROLLER_BUTTON_LEFTSTICK || ev.jbutton.button == SDL_CONTROLLER_BUTTON_RIGHTSTICK) {
				static int upLogged;
				int s = ev.jbutton.button - SDL_CONTROLLER_BUTTON_LEFTSTICK;
				if (debug || upLogged++ < 8) fprintf(stderr, "%s (raw joystick %d button %d) let go after %u ms\n", s ? "R3" : "L3",
				                                     (int) ev.jbutton.which, ev.jbutton.button, (unsigned) (SDL_GetTicks() - rawStickDownAt[s]));
			}
			break;
#endif
		case SDL_CONTROLLERBUTTONDOWN:
			{
				static int padLogged;
				if (debug || padLogged++ < 8) fprintf(stderr, "controller button %s\n", SDL_GameControllerGetStringForButton(ev.cbutton.button));
			}
			for (int p = 0; p < 8; ++p) {
				if (pads[p] && ev.cbutton.button < SDL_CONTROLLER_BUTTON_MAX &&
				    SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pads[p])) == ev.cbutton.which) padTap[p][ev.cbutton.button] = true;
			}
			break;
		case SDL_KEYDOWN: {
			if (!ev.key.repeat) raw_push('k', -1, ev.key.keysym.scancode, 1);
			static int keysLogged;
			if (debug || keysLogged++ < 6) fprintf(stderr, "key %s\n", SDL_GetKeyName(ev.key.keysym.sym));
#if defined(__linux__) && !defined(__ANDROID__) && !defined(__wasi__)
			/* the volume keys, where the system leaves them to us */
			SDL_Scancode sc = ev.key.keysym.scancode;
			if ((sc == SDL_SCANCODE_VOLUMEUP || sc == SDL_SCANCODE_VOLUMEDOWN) && evVolFd < 0) volume_key(sc == SDL_SCANCODE_VOLUMEUP);
#endif
			break;
		}
		case SDL_FINGERDOWN:
		case SDL_FINGERUP:
		case SDL_FINGERMOTION:
#if defined(__linux__) && !defined(__ANDROID__) && !defined(__wasi__)
			if (evTouchFd >= 0) break; /* (touch_device: read there) */
#endif
			static int touchesLogged;
			if ((debug || touchesLogged < 6) && ev.type != SDL_FINGERMOTION) {
				++touchesLogged;
				fprintf(stderr, "finger %s %.3f,%.3f window %u\n", ev.type == SDL_FINGERDOWN ? "down" : "up",
				        ev.tfinger.x, ev.tfinger.y, ev.tfinger.windowID);
			}
			queue_pointer(ev.type == SDL_FINGERDOWN ? 1 : ev.type == SDL_FINGERUP ? 2 : 3,
			              view_of_window(ev.tfinger.windowID), ev.tfinger.x, ev.tfinger.y, true);
			break;
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP: {
			static int clicksLogged;
			if (clicksLogged < 6 && ev.type == SDL_MOUSEBUTTONDOWN) {
				++clicksLogged;
				fprintf(stderr, "mouse down %d,%d window %u%s\n", ev.button.x, ev.button.y, ev.button.windowID,
				        ev.button.which == SDL_TOUCH_MOUSEID ? " (from touch)" : "");
			}
		}
			if (ev.button.which == SDL_TOUCH_MOUSEID) break;
			mouseDown = ev.type == SDL_MOUSEBUTTONDOWN;
			queue_pointer(mouseDown ? 1 : 2, view_of_window(ev.button.windowID), ev.button.x, ev.button.y, false);
			break;
		case SDL_MOUSEMOTION:
			if (ev.motion.which == SDL_TOUCH_MOUSEID || !mouseDown) break;
			queue_pointer(3, view_of_window(ev.motion.windowID), ev.motion.x, ev.motion.y, false);
			break;
		}
	}
	return !uiQuit;
}

/* The buttons as they are now, into now[] (B_COUNT). consume: a real read (the
 * loop's), which takes the taps latched since the last one; a peek (another
 * thread, while the loop is held up in a present) leaves them and the loop's
 * own state alone. */
static void read_buttons_into(bool* btnNow, bool consume) {
	memset(btnNow, 0, sizeof(bool) * B_COUNT);
	bool phys[SDL_CONTROLLER_BUTTON_MAX] = { 0 };
	bool l2 = false, r2 = false;
	bool stick[8] = { 0 }; /* B_LS_UP.. B_RS_RIGHT */
	float sx = 0, sy = 0, rx = 0, ry = 0;
	for (int p = 0; p < 8; ++p) {
		SDL_GameController* gc = pads[p];
		if (!gc) continue;
		bool pb[SDL_CONTROLLER_BUTTON_MAX];
		for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; ++b) {
			pb[b] = SDL_GameControllerGetButton(gc, b) || (consume && padTap[p][b]);
			if (consume) padTap[p][b] = false;
		}
#ifdef __ANDROID__
		if (!padUserMapped[p]) {
			/* GammaOS reports the face buttons by their printed (Nintendo)
			 * labels, so SDL's A is the right button and B the bottom one.
			 * Everything below works by position (as on ROCKNIX: B right, A
			 * bottom), so swap back. X (top) and Y (left) already match. A
			 * mapping made with the button mapper is by position already. */
			bool a = pb[SDL_CONTROLLER_BUTTON_A];
			pb[SDL_CONTROLLER_BUTTON_A] = pb[SDL_CONTROLLER_BUTTON_B];
			pb[SDL_CONTROLLER_BUTTON_B] = a;
		}
#endif
		for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; ++b) {
			if (pb[b]) phys[b] = true;
		}
		if (SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000) l2 = true;
		if (SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000) r2 = true;
#ifdef __ANDROID__
		/* digital L2 / R2 keys arrive as raw joystick buttons 15 / 16, which
		 * SDL's Android controller mapping leaves out (it only maps analog
		 * trigger axes) */
		SDL_Joystick* js = padUserMapped[p] ? NULL : SDL_GameControllerGetJoystick(gc); /* (mapped: as the mapping says) */
		if (js && SDL_JoystickGetButton(js, 15)) l2 = true;
		if (js && SDL_JoystickGetButton(js, 16)) r2 = true;
		/* the same for the sticks' presses, raw 7 / 8, when the pad's
		 * mapping has no L3 / R3 (padStickRaw, update_user_mapped: the RG DS
		 * on stock Android, whose own mapping and one made with Map Buttons
		 * before it asked for R3 both lack it); a press is kept until read
		 * (rawStickTap) */
		SDL_Joystick* jraw = SDL_GameControllerGetJoystick(gc);
		for (int s = 0; jraw && s < 2; ++s) {
			int b = SDL_CONTROLLER_BUTTON_LEFTSTICK + s;
			if (!padStickRaw[p][s] || phys[b]) continue;
			if (SDL_JoystickGetButton(jraw, b) || rawStickTap[s]) {
				phys[b] = true;
				static int readLogged;
				if (debug || readLogged++ < 8) fprintf(stderr, "%s read from raw button %d%s\n", s ? "R3" : "L3", b,
				                                       SDL_JoystickGetButton(jraw, b) ? "" : " (already let go)");
			}
		}
#endif
		int lx = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX);
		int ly = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY);
		for (int sI = 0; sI < 2; ++sI) {
			int ax = SDL_GameControllerGetAxis(gc, sI ? SDL_CONTROLLER_AXIS_RIGHTX : SDL_CONTROLLER_AXIS_LEFTX);
			int ay = SDL_GameControllerGetAxis(gc, sI ? SDL_CONTROLLER_AXIS_RIGHTY : SDL_CONTROLLER_AXIS_LEFTY);
			if (ay < -16000) stick[sI * 4 + 0] = true;
			if (ay > 16000) stick[sI * 4 + 1] = true;
			if (ax < -16000) stick[sI * 4 + 2] = true;
			if (ax > 16000) stick[sI * 4 + 3] = true;
		}
		if (fabsf(lx / 32767.0f) + fabsf(ly / 32767.0f) > fabsf(sx) + fabsf(sy)) sx = SDL_clamp(lx / 32767.0f, -1.0f, 1.0f), sy = SDL_clamp(ly / 32767.0f, -1.0f, 1.0f);
		const float gx = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0f, gy = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0f;
		if (fabsf(gx) + fabsf(gy) > fabsf(rx) + fabsf(ry)) rx = SDL_clamp(gx, -1.0f, 1.0f), ry = SDL_clamp(gy, -1.0f, 1.0f);
		if (stickDpad) { /* (left_stick_dpad: off in a game, the stick does nothing there) */
			if (lx < -16000) phys[SDL_CONTROLLER_BUTTON_DPAD_LEFT] = true;
			if (lx > 16000) phys[SDL_CONTROLLER_BUTTON_DPAD_RIGHT] = true;
			if (ly < -16000) phys[SDL_CONTROLLER_BUTTON_DPAD_UP] = true;
			if (ly > 16000) phys[SDL_CONTROLLER_BUTTON_DPAD_DOWN] = true;
		}
	}
	if (consume) stickX = sx, stickY = sy, stickRX = rx, stickRY = ry;
	/* keys set with the button mapper count as those controller buttons */
	const Uint8* k = SDL_GetKeyboardState(NULL);
	for (int i = 0; i < nKeyMap; ++i) {
		if (!key_down(k, keyMap[i].sc)) continue;
		if (keyMap[i].btn == KEY_L2) l2 = true;
		else if (keyMap[i].btn == KEY_R2) r2 = true;
		else phys[keyMap[i].btn] = true;
	}
#ifdef __ANDROID__
	if (consume) rawStickTap[0] = rawStickTap[1] = false;
#endif
	bool rawHome = false;
	if (cfg->homeButton >= 0) {
		for (int p = 0; p < 8; ++p) {
			SDL_Joystick* j = pads[p] ? SDL_GameControllerGetJoystick(pads[p]) : rawJoys[p];
			if (j && cfg->homeButton < SDL_JoystickNumButtons(j) && SDL_JoystickGetButton(j, cfg->homeButton)) rawHome = true;
		}
	}
	/* GBA-style: A is the right face button, B the bottom one */
	btnNow[B_A] = cfg->abSwap ? phys[SDL_CONTROLLER_BUTTON_A] : phys[SDL_CONTROLLER_BUTTON_B];
	btnNow[B_B] = cfg->abSwap ? phys[SDL_CONTROLLER_BUTTON_B] : phys[SDL_CONTROLLER_BUTTON_A];
	btnNow[B_X] = phys[SDL_CONTROLLER_BUTTON_X];
	btnNow[B_Y] = phys[SDL_CONTROLLER_BUTTON_Y];
	btnNow[B_START] = phys[SDL_CONTROLLER_BUTTON_START];
	btnNow[B_SELECT] = phys[SDL_CONTROLLER_BUTTON_BACK];
	btnNow[B_HOME] = phys[SDL_CONTROLLER_BUTTON_GUIDE] || rawHome;
	btnNow[B_L] = phys[SDL_CONTROLLER_BUTTON_LEFTSHOULDER];
	btnNow[B_R] = phys[SDL_CONTROLLER_BUTTON_RIGHTSHOULDER];
	btnNow[B_L2] = l2;
	btnNow[B_R2] = r2;
	btnNow[B_L3] = phys[SDL_CONTROLLER_BUTTON_LEFTSTICK];
	btnNow[B_UP] = phys[SDL_CONTROLLER_BUTTON_DPAD_UP];
	btnNow[B_DOWN] = phys[SDL_CONTROLLER_BUTTON_DPAD_DOWN];
	btnNow[B_LEFT] = phys[SDL_CONTROLLER_BUTTON_DPAD_LEFT];
	btnNow[B_RIGHT] = phys[SDL_CONTROLLER_BUTTON_DPAD_RIGHT];
	btnNow[B_R3] = phys[SDL_CONTROLLER_BUTTON_RIGHTSTICK];
	for (int i = 0; i < 8; ++i) btnNow[B_LS_UP + i] = stick[i];

	/* the built-in keys (desktop testing, and devices whose HOME key arrives as a key) */
	if (builtin_key(k, SDL_SCANCODE_X)) btnNow[B_A] = true;
	if (builtin_key(k, SDL_SCANCODE_Z)) btnNow[B_B] = true;
	if (builtin_key(k, SDL_SCANCODE_A)) btnNow[B_L] = true;
	if (builtin_key(k, SDL_SCANCODE_S)) btnNow[B_R] = true;
	if (builtin_key(k, SDL_SCANCODE_RETURN)) btnNow[B_START] = true;
	if (builtin_key(k, SDL_SCANCODE_BACKSPACE) || builtin_key(k, SDL_SCANCODE_RSHIFT)) btnNow[B_SELECT] = true;
	if (builtin_key(k, SDL_SCANCODE_UP)) btnNow[B_UP] = true;
	if (builtin_key(k, SDL_SCANCODE_DOWN)) btnNow[B_DOWN] = true;
	if (builtin_key(k, SDL_SCANCODE_LEFT)) btnNow[B_LEFT] = true;
	if (builtin_key(k, SDL_SCANCODE_RIGHT)) btnNow[B_RIGHT] = true;
	if (builtin_key(k, SDL_SCANCODE_TAB)) btnNow[B_L2] = true;
	if (builtin_key(k, SDL_SCANCODE_SPACE)) btnNow[B_R2] = true;
	if (builtin_key(k, SDL_SCANCODE_Q)) btnNow[B_L3] = true;
	if (builtin_key(k, SDL_SCANCODE_W)) btnNow[B_R3] = true;
	if (builtin_key(k, SDL_SCANCODE_ESCAPE) || builtin_key(k, SDL_SCANCODE_F1) || builtin_key(k, SDL_SCANCODE_HOME) || builtin_key(k, SDL_SCANCODE_AC_HOME) ||
	    builtin_key(k, SDL_SCANCODE_MENU) || builtin_key(k, SDL_SCANCODE_APPLICATION)) {
		btnNow[B_HOME] = true;
	}
#ifdef __ANDROID__
	if (builtin_key(k, SDL_SCANCODE_AC_BACK)) btnNow[B_HOME] = true; /* Android keeps HOME; BACK stands in */
#endif

	for (int i = 0; i < B_COUNT; ++i) {
		if (scriptBtns & (1u << i)) btnNow[i] = true;
#ifdef __wasi__
		if (webBtns & (1u << i)) btnNow[i] = true;
#endif
	}
}

void ui_read_buttons(void) {
	memcpy(btnPrev, btnNow, sizeof(btnNow));
	read_buttons_into(btnNow, true);
#ifdef __ANDROID__
	for (int b = 0; b < B_COUNT; ++b) {
		if (btnNow[b] && !btnPrev[b]) android_perf_input();
		if (btnNow[b]) menu_input(); /* (held counts too) */
	}
	android_perf_tick();
#endif
}

/* For a thread other than the loop's, while the loop is held up in a present
 * (game.c's keeper): the controllers' buttons as they are this moment.
 * SDL updates them as the system hands them over (Android: from its input
 * thread), so they're current though the loop pumps no events meanwhile. */
void ui_peek_buttons(bool* now) {
	SDL_LockJoysticks();
	read_buttons_into(now, false);
	SDL_UnlockJoysticks();
}

/* ------------------------------------------------------------- drawing */

/* Texture contents changed: SDL_UpdateTexture, noted so the software view
 * (below) knows its picture changed. */
#define TEXVER_N 64
static struct {
	SDL_Texture* t;
	uint32_t v;
} texVer[TEXVER_N];

static uint32_t tex_version(SDL_Texture* t) {
	for (int i = 0; i < TEXVER_N; ++i) {
		if (texVer[i].t == t) return texVer[i].v;
	}
	return 0;
}

/* Colour correction: mGBA's GBA Color shader (res/shaders/gba-color.shader,
 * by Pokefan531 and hunterk), as mGBA runs it by default (color_mode 1,
 * sRGB; darken_screen 0.5): each channel to the power 2.5 (target gamma 2.0
 * + 0.5), times the luminance 0.93, clamped, through the colour matrix
 * (GLSL's mat4 is filled column by column: these are its rows), to the
 * power 1 / 2.0 (display gamma). The GBA has 32768 colours: a table, by the
 * 5-bit colour each 8-bit one came from (mGBA: c << 3 | c >> 2). */
static uint32_t* ccLut;
static bool ccOn;              /* pictures go through ccLut */
static int ccWant;             /* Display > Color Correction: 0 off, 1 GBA, 2 Game Boy Color */
static int ccGain = 100;       /* brightening, in percent (the subpixel shaders) */
static int lutCc = 0;           /* what ccLut holds */
static int lutGain = -1;
static unsigned lutSerial;     /* a count of the tables made */
static void cc_build(int mode, int gain) {
	bool cc = mode != 0;
	static const double gbaM[3][3] = {
		{ 0.80, 0.275, -0.075 },
		{ 0.135, 0.64, 0.225 },
		{ 0.195, 0.155, 0.65 },
	};
	/* A Game Boy Color's screen (GB-8): our own first guess, not copied from anywhere: its colours
	 * wash out and bleed into each other more than the GBA's (each row adds to 1.0, so white stays
	 * white), through gamma 2.2 both ways, no darkening */
	static const double gbcM[3][3] = {
		{ 0.78, 0.18, 0.04 },
		{ 0.10, 0.74, 0.16 },
		{ 0.16, 0.16, 0.68 },
	};
	const double (*m)[3] = mode == 2 ? gbcM : gbaM;
	double gam = mode == 2 ? 2.2 : 2.0, lum = mode == 2 ? 1.0 : 0.93, dark = mode == 2 ? 0.0 : 0.5;
	if (!ccLut) ccLut = malloc(32768 * sizeof(uint32_t));
	if (!ccLut) return;
	for (int c = 0; c < 32768; ++c) {
		double in[3];
		for (int k = 0; k < 3; ++k) {
			int v5 = c >> (k * 5) & 31;
			double v = ((v5 << 3) | (v5 >> 2)) / 255.0;
			if (cc) v = pow(v, gam + dark) * lum;
			in[k] = v < 0 ? 0 : v > 1 ? 1 : v;
		}
		double o[3], top = 0;
		for (int k = 0; k < 3; ++k) {
			double v = cc ? m[k][0] * in[0] + m[k][1] * in[1] + m[k][2] * in[2] : in[k];
			v = v < 0 ? 0 : v > 1 ? 1 : v;
			o[k] = cc ? pow(v, 1.0 / gam) : v;
			if (o[k] > top) top = o[k];
		}
		/* brightened (the shader's stripes darken it again), all three
		 * channels alike so the colour keeps its hue: as far as the gain,
		 * or as far as the brightest channel can go */
		double f = gain / 100.0;
		if (top > 0 && f * top > 1) f = SDL_max(1.0, 1 / top);
		uint32_t out = 0;
		for (int k = 0; k < 3; ++k) {
			int b = (int) (o[k] * f * 255.0 + 0.5);
			out |= (uint32_t) (b > 255 ? 255 : b) << (k * 8);
		}
		ccLut[c] = out;
	}
	lutCc = mode, lutGain = gain;
	++lutSerial;
}
static void cc_refresh(void) {
	bool want = ccWant != 0 || ccGain != 100;
	if (want && (lutCc != ccWant || lutGain != ccGain || !ccLut)) cc_build(ccWant, ccGain);
	ccOn = want && ccLut;
}
void ui_color_correction(int mode) {
	ccWant = mode;
	cc_refresh();
}

/* Display > Shader (config.h SH_*): the pattern draw_pixels lays over the
 * pictures, and how much the colour table brightens them first. A pattern
 * can only darken (it's multiplied in), so the subpixel stripes, which take
 * away the most, get the colours brightened back (each keeping its hue,
 * so the brightest can't be brightened much, and look a little darker
 * under the stripes than without them). */
static int uiShader = SH_OFF;
static bool uiShaderGame; /* a game session chose the pattern (a Game Boy game's own, GB-10): else Display > Shader's */
static const struct {
	float other, gap, row; /* a stripe's other two colours, the gap column, the bottom row */
	int gain;
} subPresets[3] = {
	{ 0.80f, 0.80f, 0.92f, 112 }, /* light: for dim screens (about 0.9 of the picture's brightness) */
	{ 0.62f, 0.65f, 0.85f, 125 }, /* (about 0.8) */
	{ 0.45f, 0.50f, 0.75f, 140 }, /* strong: for bright screens (about 0.7) */
};
void ui_shader(int sh) {
	uiShaderGame = sh >= 0 && sh < SH_COUNT;
	uiShader = uiShaderGame ? sh : SH_OFF;
	ccGain = uiShader >= SH_SUB_LIGHT ? subPresets[uiShader - SH_SUB_LIGHT].gain : 100;
	cc_refresh();
}
int ui_filter_fit(int filter) {
	return upscale_fit(nViews > 0 ? views[0].ren : NULL, filter);
}
const char* ui_filter_note(int filter, bool* grey) {
	int fit = ui_filter_fit(filter);
	*grey = fit == UPSCALE_TOO_HEAVY || fit == UPSCALE_NO_GL;
	if (fit == UPSCALE_TOO_HEAVY) return N_("Too heavy for this device's graphics chip, so it's drawn as Sharp here. It's kept for a device that can run it.");
	if (fit == UPSCALE_NO_GL) return N_("Needs OpenGL ES, which GBA DS isn't using here, so it's drawn as Sharp.");
	if (fit == UPSCALE_UNTRIED) return N_("Heavy. Not yet tried on this device's graphics chip, so it may not run at full speed.");
	return NULL;
}
bool ui_upscaling(void) {
	return upscale_factor(cfg->filter) && nViews > 0 && views[0].ren && upscale_filter_ready(views[0].ren, cfg->filter);
}
/* the pattern the pictures are drawn with: the session's (ui_shader), else Display > Shader's */
static int shader_choice(void) {
	return uiShaderGame ? uiShader : cfg->shader;
}
/* a session is over: the game list follows Display > Shader again */
void ui_shader_setting(void) {
	uiShaderGame = false;
}
/* a pixel's entry in ccLut: the 5-bit colour each 8-bit channel came from */
static inline unsigned cc_key(uint32_t p) {
	return (p >> 3 & 31) | (p >> 11 & 31) << 5 | (p >> 19 & 31) << 10;
}
unsigned ui_color_serial(void) {
	return ccOn ? lutSerial * 2 + 1 : 0;
}
/* A picture through the colour correction's table, alpha kept: its rows y0 to y1 - 1, `stride` pixels apart, w wide.
 * The last few pictures are kept with what they came to, as every pixel is a look-up (Klonoa with Color correction on
 * did some 270,000 a frame; the owner saw 10 to 15 frames a second lost on the RG DS Plus): a row the same as last time is
 * left as it is (a second view's, a still picture's), one the same as the row above is copied (the HUD's canvas, two
 * rows to one of the GBA's), and a pixel the same as the one before it isn't looked up again. NULL: no memory. */
#define CC_KEPT 6
static const uint32_t* cc_picture(const uint32_t* src, int stride, int w, int h, int y0, int y1) {
	static struct {
		const uint32_t* from; /* where the picture was: which of these to try, no more (its rows are compared) */
		uint32_t *was, *out;
		uint8_t* row; /* rows of `out` made, with the table as it is */
		int stride, w, h;
		unsigned lut, used;
	} kept[CC_KEPT];
	static unsigned clock;
	int k = -1, old = 0;
	for (int i = 0; i < CC_KEPT; ++i) {
		if (kept[i].out && kept[i].from == src && kept[i].stride == stride && kept[i].w == w && kept[i].h == h) k = i;
		if (kept[i].used < kept[old].used) old = i;
	}
	if (k < 0) {
		k = old;
		const size_t n = (size_t) stride * h * sizeof(uint32_t);
		if (!kept[k].out || kept[k].stride != stride || kept[k].h != h) {
			free(kept[k].was), free(kept[k].out), free(kept[k].row);
			kept[k].was = malloc(n), kept[k].out = calloc(1, n), kept[k].row = malloc(h);
			if (!kept[k].was || !kept[k].out || !kept[k].row) {
				free(kept[k].was), free(kept[k].out), free(kept[k].row);
				memset(&kept[k], 0, sizeof(kept[k]));
				return NULL;
			}
		}
		kept[k].from = src, kept[k].stride = stride, kept[k].w = w, kept[k].h = h;
		memset(kept[k].row, 0, h);
	}
	if (kept[k].lut != lutSerial) memset(kept[k].row, 0, h), kept[k].lut = lutSerial;
	kept[k].used = ++clock;
	const size_t bytes = (size_t) w * sizeof(uint32_t);
	for (int y = y0; y < y1; ++y) {
		const uint32_t* s = src + (size_t) y * stride;
		uint32_t *was = kept[k].was + (size_t) y * stride, *out = kept[k].out + (size_t) y * stride;
		if (kept[k].row[y] && !memcmp(s, was, bytes)) continue;
		memcpy(was, s, bytes);
		kept[k].row[y] = 1;
		if (y > y0 && !memcmp(s, s - stride, bytes)) {
			memcpy(out, out - stride, bytes);
			continue;
		}
		uint32_t p = s[0], c = ccLut[cc_key(p)] | (p & 0xFF000000u);
		for (int x = 0; x < w; ++x) {
			if (s[x] != p) p = s[x], c = ccLut[cc_key(p)] | (p & 0xFF000000u);
			out[x] = c;
		}
	}
	return kept[k].out;
}

/* The texture's rows y0 to y1 - 1, or all of it (y1 <= y0), from px, which starts at its first row. */
static void update_texture_rows(SDL_Texture* t, const void* px, int pitch, int y0, int y1, bool cc) {
	if (!t) return;
	int w, h;
	bool whole = y1 <= y0;
	if (SDL_QueryTexture(t, NULL, NULL, &w, &h) != 0) return;
	if (whole) y0 = 0, y1 = h;
	if (cc && ccOn && pitch >= w * 4) {
		const uint32_t* done = cc_picture(px, pitch / 4, w, h, y0, y1);
		if (done) px = done;
	}
	if (whole) {
		SDL_UpdateTexture(t, NULL, px, pitch);
	} else {
		SDL_Rect r = { 0, y0, w, y1 - y0 };
		SDL_UpdateTexture(t, &r, (const char*) px + (size_t) y0 * pitch, pitch);
	}
	int slot = -1;
	for (int i = 0; i < TEXVER_N && slot < 0; ++i) {
		if (texVer[i].t == t) slot = i;
	}
	for (int i = 0; i < TEXVER_N && slot < 0; ++i) {
		if (!texVer[i].t) slot = i;
	}
	if (slot < 0) slot = (int) ((uintptr_t) t / 16 % TEXVER_N); /* table full: reuse a slot */
	if (texVer[slot].t != t) texVer[slot].t = t, texVer[slot].v = 0;
	++texVer[slot].v;
}

void ui_update_texture(SDL_Texture* t, const void* px, int pitch) {
	update_texture_rows(t, px, pitch, 0, 0, true);
}

void ui_update_texture_rows(SDL_Texture* t, const void* px, int pitch, int y0, int rows) {
	if (rows <= 0) return;
	if (y0 < 0) rows += y0, y0 = 0;
	int th;
	if (t && SDL_QueryTexture(t, NULL, NULL, NULL, &th) == 0 && y0 + rows > th) rows = th - y0;
	if (rows > 0) update_texture_rows(t, px, pitch, y0, y0 + rows, true);
}

/* the same for the interface's own pictures: no colour correction (it's the game's) */
void ui_update_texture_plain(SDL_Texture* t, const void* px, int pitch) {
	update_texture_rows(t, px, pitch, 0, 0, false);
}

static void font_text_raw(int screen, int font, int x, int cy, int capPx, const char* text, SDL_Color c, int align);

/* Retained views (Android: both screens). A view's draw calls are recorded
 * instead of drawn, and at ui_present they're replayed only if they differ
 * from that view's last frame (same calls, same texture contents), with a
 * full redraw at least once a second in case something slipped through.
 * Nothing changed: nothing is drawn or handed to the display, which keeps
 * showing the last picture (but see menu_in_use: AYN devices). The second screen is drawn by the GPU into the
 * second display's window (android_second_begin/_end) or, failing that, by
 * a software renderer into views[1].surf. */
enum { OP_IMAGE, OP_PIXELS, OP_FILL, OP_ROUND, OP_TEXT, OP_LABEL, OP_CLIP, OP_NOCLIP, OP_ROUND_TOP };
static void fill_round_top(int screen, SDL_Rect r, SDL_Color c, int radius);
typedef struct {
	int kind, screen;
	SDL_Texture* const* tex; /* per-view array, as passed in */
	SDL_Texture* texv;        /* this view's texture in it */
	uint32_t texVer;
	uint32_t texAlpha; /* (a button faded by its texture: game.c's toggle) */
	int a, b, c, d;
	SDL_Rect r;
	bool hasRect;
	SDL_Color col;
	char mode[16];
	char text[256];
} DrawOp;
#if UI_RETAINED
typedef struct {
	DrawOp* ops;
	int nOps, capOps;
	int state;       /* this frame: 0 not decided, 1 drawn, 2 unchanged (not drawn) */
	uint64_t lastSig;
	int sinceDraw;
	Uint64 drawTicks; /* for the log */
	int draws;
	UiLayer over[8]; /* the layers of this frame's ui_image_pixels_over call (one a frame), and their contents */
	uint32_t overVer[8];
	int nOver;
} Retained;
static Retained ret[2];
static bool replaying;
#endif
#ifdef __ANDROID__
static void retained_invalidate(void) {
	for (int i = 0; i < 2; ++i) ret[i].lastSig = 0;
}
#endif

static DrawOp* rec(int screen, int kind) {
#if !UI_RETAINED
	return NULL; /* only Android and a leased panel have retained views */
#else
	if (replaying || screen < 0 || screen >= nScreens || !views[screens[screen].view].retained) return NULL;
	Retained* rv = &ret[screens[screen].view];
	if (rv->nOps == rv->capOps) {
		int cap = rv->capOps ? rv->capOps * 2 : 64;
		DrawOp* ops = realloc(rv->ops, sizeof(*rv->ops) * cap);
		if (!ops) {
			static DrawOp dropped; /* (no room: the call is left out of this frame, not drawn past the recording) */
			return &dropped;
		}
		rv->ops = ops, rv->capOps = cap;
	}
	DrawOp* o = &rv->ops[rv->nOps++];
	memset(o, 0, sizeof(*o)); /* zeroed padding: ops are hashed bytewise */
	o->kind = kind;
	o->screen = screen;
	return o;
#endif
}

static void rec_tex(DrawOp* o, SDL_Texture* const* tex) {
	o->tex = tex;
	o->texv = tex[screens[o->screen].view];
	o->texVer = tex_version(o->texv);
	Uint8 alpha = 255;
#if UI_RETAINED /* (elsewhere rec() gives no op, and the 3DS's SDL has no such call: HW-18) */
	if (o->texv) SDL_GetTextureAlphaMod(o->texv, &alpha);
#endif
	o->texAlpha = alpha;
}

#if UI_RETAINED
static uint64_t ops_sig(const Retained* rv) {
	uint64_t h = 1469598103934665603ull;
	const unsigned char* p = (const unsigned char*) rv->ops;
	for (size_t i = 0; i < sizeof(*rv->ops) * rv->nOps; ++i) h = (h ^ p[i]) * 1099511628211ull;
	h = (h ^ (uint64_t) rv->nOps) * 1099511628211ull;
	p = (const unsigned char*) rv->over;
	for (size_t i = 0; i < sizeof(rv->over[0]) * rv->nOver; ++i) h = (h ^ p[i]) * 1099511628211ull;
	for (int i = 0; i < rv->nOver; ++i) h = (h ^ rv->overVer[i]) * 1099511628211ull;
	h = (h ^ (uint64_t) cfg->lcdStrength) * 1099511628211ull;
	h = (h ^ (uint64_t) shader_choice()) * 1099511628211ull;
	return h ^ ((uint64_t) cfg->filter * 0x9e3779b97f4a7c15ull);
}

static void image_pixels(int screen, SDL_Texture* const* texPerView, int w, int h, const char* mode, int lcd, const UiLayer* layers,
                         int nLayers);

/* a screenshot wants a view's pixels (only readable while it's being drawn) */
static unsigned char* swReadDst;
static SDL_Rect swReadRect;
static int swReadPitch;
static bool swReadOk;

/* HW-7: an AYN Thor's screen protection starts once little has been drawn for
 * its time limit, and a menu draws only when a press changes it, so it came up
 * over menus in use. There, for a while after each press or touch, both screens
 * are drawn every frame, as in a game. Left alone, they go back to one a second,
 * and the protection can start as it should. */
#define MENU_IN_USE_MS 10000
#ifdef __ANDROID__
static Uint32 menuInputAt;
static bool menuInput;
static void menu_input(void) {
	menuInputAt = SDL_GetTicks(), menuInput = true;
}
#endif
static bool menu_in_use(void) {
#ifdef __ANDROID__
	return menuInput && android_menus_up() && SDL_GetTicks() - menuInputAt < MENU_IN_USE_MS && android_still_watch();
#else
	return false;
#endif
}

#ifndef __ANDROID__
static void still_check(int v, bool left);
static int stillView, stillMode;
#endif

/* Replays view v's recorded calls if they changed (or a screenshot needs
 * them). True if it now shows a new picture. Once per frame per view
 * (ui_present, or earlier for a screenshot). */
static bool sw_render(int v) {
	Retained* rv = &ret[v];
	if (rv->state) return rv->state == 1;
	uint64_t sig = ops_sig(rv);
	bool same = !swReadDst && sig == rv->lastSig && ++rv->sinceDraw < 60 && !menu_in_use();
#ifndef __ANDROID__
	const bool compare = same && v == stillView && stillMode == 2;
#else
	const bool compare = false;
#endif
	if (same && !compare) {
		rv->state = 2;
		return false;
	}
	Uint64 t0 = SDL_GetPerformanceCounter();
	SDL_Renderer* ren = views[v].ren;
	int vpY = 0; /* the second screen's viewport's top, in the game window's coordinates */
#ifdef __ANDROID__
	bool second = views[v].offwin && !views[v].surf; /* the GPU second screen */
	if (second) {
		if (!android_second_begin()) {
			rv->state = 2; /* no window yet: try again next frame (lastSig unchanged) */
			return false;
		}
		/* the second display's size, at the bottom left of the surface: SDL
		 * flips viewport (and clip) y against the game window's height, so
		 * this is GL's (0, 0, secondW, secondH) there */
		int ww = gameW, wh = gameH;
		SDL_GetRendererOutputSize(ren, &ww, &wh); /* (the game window's, now) */
		vpY = wh - secondH;
		SDL_Rect vp = { 0, vpY, secondW, secondH };
		SDL_RenderSetViewport(ren, &vp);
	} else if (!views[v].surf) {
		android_second_restore(); /* SDL's own window surface current again */
	}
#endif
	SDL_RenderSetClipRect(ren, NULL);
	SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
	SDL_RenderClear(ren);
	replaying = true;
	for (int i = 0; i < rv->nOps; ++i) {
		DrawOp* o = &rv->ops[i];
		switch (o->kind) {
		case OP_IMAGE: ui_image(o->screen, o->tex, o->a, o->b, o->mode, o->hasRect ? &o->r : NULL); break;
		case OP_PIXELS: image_pixels(o->screen, o->tex, o->a, o->b, o->mode, o->d, o->c ? rv->over : NULL, o->c ? rv->nOver : 0); break;
		case OP_FILL: ui_fill(o->screen, o->r, o->col); break;
		case OP_ROUND: ui_fill_round(o->screen, o->r, o->col, o->a); break;
		case OP_ROUND_TOP: fill_round_top(o->screen, o->r, o->col, o->a); break;
		case OP_TEXT: ui_text(o->screen, o->a, o->b, o->c, o->text, o->col); break;
		case OP_LABEL: font_text_raw(o->screen, o->d & 15, o->a, o->b, o->c, o->text, o->col, (o->d >> 4) - 1); break;
		case OP_CLIP: ui_clip(o->screen, &o->r); break;
		case OP_NOCLIP: ui_clip(o->screen, NULL); break;
		}
	}
	replaying = false;
	SDL_RenderSetClipRect(ren, NULL);
	if (swReadDst) {
		/* (SDL takes this rect in the window's coordinates, not the viewport's) */
		SDL_Rect rr = swReadRect;
		rr.y += vpY;
		swReadOk = SDL_RenderReadPixels(ren, &rr, SDL_PIXELFORMAT_ABGR8888, swReadDst, swReadPitch) == 0;
	}
#ifndef __ANDROID__
	if (v == stillView && stillMode == 2) still_check(v, compare);
	if (compare) {
		rv->state = 2;
		return false;
	}
#endif
#ifdef __ANDROID__
	if (second) {
		SDL_RenderFlush(ren);
		android_second_end(); /* stays the current surface until the other view draws */
		SDL_RenderSetViewport(ren, NULL); /* (queued: applies on the next draw, the game screen's) */
	} else
#endif
		SDL_RenderPresent(ren);
	rv->lastSig = sig;
	rv->sinceDraw = 0;
	rv->state = 1;
	rv->drawTicks += SDL_GetPerformanceCounter() - t0;
	++rv->draws;
	return true;
}
#endif

/* At the top of a drawing function: on a retained view, record the call
 * (the block fills in the op) and return instead of drawing. */
#define RECORD(screen, kind) DrawOp* o = rec(screen, kind); if (o)

void ui_clip(int screen, const SDL_Rect* clip) {
	RECORD(screen, clip ? OP_CLIP : OP_NOCLIP) {
		if (clip) o->r = *clip;
		return;
	}
	SDL_RenderSetClipRect(views[screens[screen].view].ren, clip);
}

static int keyCount[2];
static bool inKey;
static bool dimmed[2]; /* this frame's brightness layer is on (a present without a redraw must not add it again) */
static void key_layer(int screen, SDL_Rect r, SDL_Color c);
#if UI_RETAINED && !defined(__ANDROID__)
/* HW-1: a panel with a window of its own (BananaOS, SDL's KMSDRM) keeps its last picture, so in play the second
 * screen, whose map, logo or HUD seldom changes, is drawn and handed to its panel only when it does: some 3 ms of
 * the RG DS Plus's frame. With the quick bar up too: it's sent only when it changes. For one frame at a time (ui_still_view before ui_clear, over at ui_present): the menus
 * and their slides draw as ever. GBADS_STILL=0: never; =1: under any driver; =2: and each frame left out is drawn
 * all the same and compared with the one on the screen (tests). */
static int stillView = -1, stillMode = -1; /* (declared above) */
static long stillLeft, stillDrawn, stillWrong;
static unsigned char* stillPx[2]; /* =2: the picture on the panel, and the one left out */
static void still_check(int v, bool left) {
	int w = 0, h = 0;
	SDL_GetRendererOutputSize(views[v].ren, &w, &h);
	for (int i = 0; i < 2; ++i)
		if (!stillPx[i] && !(stillPx[i] = malloc((size_t) w * h * 4))) return;
	if (SDL_RenderReadPixels(views[v].ren, NULL, SDL_PIXELFORMAT_ABGR8888, stillPx[left], w * 4)) return;
	if (left && memcmp(stillPx[0], stillPx[1], (size_t) w * h * 4)) fprintf(stderr, "second screen: a frame left out was another picture (%ld)\n", ++stillWrong);
}
#endif
void ui_still_view(int view) {
#if UI_RETAINED && !defined(__ANDROID__)
	if (stillMode < 0) {
		const char* e = getenv("GBADS_STILL"), *d = SDL_GetCurrentVideoDriver();
		stillMode = e ? atoi(e) : d && !SDL_strcasecmp(d, "KMSDRM");
	}
	if (!stillMode || view < 0 || view >= nViews || nViews != 2 || views[view].retained || views[0].ren == views[1].ren) return;
	stillView = view;
	views[view].retained = true;
#else
	(void) view;
#endif
}
bool ui_still_counts(long* left, long* drawn) {
#if UI_RETAINED && !defined(__ANDROID__)
	*left = stillLeft, *drawn = stillDrawn;
	stillLeft = stillDrawn = 0;
	return *left + *drawn > 0;
#else
	*left = *drawn = 0;
	return false;
#endif
}

void ui_clear(void) {
	keyCount[0] = keyCount[1] = 0;
	dimmed[0] = dimmed[1] = false;
	for (int i = 0; i < nViews; ++i) {
		if (views[i].retained) continue; /* keeps its last picture; see sw_render */
		SDL_SetRenderDrawColor(views[i].ren, 0, 0, 0, 255);
		SDL_RenderClear(views[i].ren);
	}
#if UI_RETAINED
	for (int i = 0; i < 2; ++i) ret[i].nOps = 0, ret[i].nOver = 0, ret[i].state = 0;
#endif
}

static int lastRedraws;
static double lastPresentMs[2];

int ui_last_redraws(void) {
	return lastRedraws;
}

double ui_last_present_ms(int view) {
	return view >= 0 && view < 2 ? lastPresentMs[view] : 0;
}

#ifdef __ANDROID__
static int syncWant = -1, syncApplied = -2;
static int budgetFirst = -1, deferred;
static Uint64 budgetStart;
static double budgetMs;
static int deferCount; /* for the log */
#endif
void ui_present_budget(int first, Uint64 frameStart, double ms) {
#ifdef __ANDROID__
	budgetFirst = first;
	budgetStart = frameStart;
	budgetMs = ms;
#else
	(void) first, (void) frameStart, (void) ms;
#endif
}

void ui_sync_view(int view) {
#ifdef __ANDROID__
	syncWant = view;
#else
	/* Present that view in step with its display (vsync), the others not.
	 * Applied when it changes: a call costs a renderer round trip. */
	static int applied = -2;
	if (view == applied) return;
	for (int i = 0; i < nViews; ++i) {
		if (views[i].ren) SDL_RenderSetVSync(views[i].ren, view == i ? 1 : 0);
	}
	if (applied != -2 || view >= 0) {
		fprintf(stderr, "presenting %s in step with its display\n",
		        view < 0 ? "no screen" : view == screens[0].view ? "the top screen" : "the bottom screen");
	}
	applied = view;
#endif
}

/* The refresh rate (Hz) of the display a view is on; 0 if unknown. Under
 * sway, its exact rate (outputs' current modes, in mHz; when the window
 * spans several, the slowest); otherwise SDL's, a whole number. */
double ui_display_hz(int view) {
	static double cached = -1;
	if (view < 0 || view >= nViews || !views[view].win) return 0;
	if (getenv("GBADS_DISPLAY_HZ")) return atof(getenv("GBADS_DISPLAY_HZ")); /* testing */
	double hz = 0;
#ifndef __ANDROID__
	if (cached >= 0) return cached;
#ifndef __wasi__
	if (getenv("SWAYSOCK")) {
		FILE* f = popen("swaymsg -r -t get_outputs 2>/dev/null", "r");
		if (f) {
			static char buf[65536];
			size_t n = fread(buf, 1, sizeof(buf) - 1, f);
			buf[n] = 0;
			pclose(f);
			/* each output's "current_mode": { ..., "refresh": 60000, ... } */
			for (char* p = strstr(buf, "\"current_mode\""); p; p = strstr(p + 1, "\"current_mode\"")) {
				char* r = strstr(p, "\"refresh\"");
				char* end = strchr(p, '}');
				if (!r || (end && r > end)) continue;
				r = strchr(r, ':');
				int mhz = r ? atoi(r + 1) : 0;
				fprintf(stderr, "display output: %.3f Hz\n", mhz / 1000.0);
				if (mhz > 0 && (hz == 0 || mhz / 1000.0 < hz)) hz = mhz / 1000.0;
			}
		}
	}
#endif /* __wasi__ */
#endif
#ifdef __3DS__
	hz = 268111856.0 / 4481136.0; /* (the LCDs' refresh: 4481136 GPU clocks a frame, about 59.831 Hz) */
#endif
	if (hz <= 0) {
		SDL_DisplayMode m;
		int d = SDL_GetWindowDisplayIndex(views[view].win);
		if (d >= 0 && SDL_GetCurrentDisplayMode(d, &m) == 0 && m.refresh_rate > 0) hz = m.refresh_rate;
	}
#ifndef __ANDROID__
	cached = hz;
#else
	(void) cached;
#endif
	return hz;
}

/* This app's brightness for each screen (issue #56), 20..100: a black layer over
 * everything at the end of the frame (not in screenshots), never the system's
 * own brightness. */
static int brightPct[2] = { 100, 100 };
void ui_brightness(int top, int bottom) {
	brightPct[0] = SDL_clamp(top, 20, 100);
	brightPct[1] = SDL_clamp(bottom, 20, 100);
}

/* tests: told each scripted screenshot's name as it's taken (GBADS_MODULE_TRACE) */
static void (*shotHook)(const char* name);
void ui_on_shot(void (*fn)(const char* name)) { shotHook = fn; }

void ui_present(void) {
	{
		/* testing (issue #50): GBADS_TEST_PRESENT_STALL=MS,EVERY holds every
		 * EVERY-th present up for MS ms, as one player's system did */
		static int stallMs = -1, stallEvery, presents;
		if (stallMs < 0) {
			const char* e = getenv("GBADS_TEST_PRESENT_STALL");
			stallMs = 0;
			if (e && sscanf(e, "%d,%d", &stallMs, &stallEvery) != 2) stallMs = 0;
		}
		if (stallMs > 0 && stallEvery > 0 && ++presents % stallEvery == 0) SDL_Delay((Uint32) stallMs);
	}
	if (pendingShot[0]) {
		if (shotHook) shotHook(pendingShot);
		ui_screenshot(pendingShot);
		pendingShot[0] = 0;
	}
	for (int s = 0; s < nScreens && s < 2; ++s) {
		if (brightPct[s] < 100 && !dimmed[s]) dimmed[s] = true, ui_dim(s, (Uint8) (255 * (100 - brightPct[s]) / 100));
	}
#ifdef __ANDROID__
	static Uint64 handover;
	static int frames;
	lastRedraws = 0;
	if (syncWant != syncApplied) {
		/* Swap interval 1: every frame queued is shown on its own refresh, so a
		 * frame that took a bit over 16.7 ms is shown one refresh late instead
		 * of being dropped (interval 0 keeps only the latest at each refresh:
		 * a late frame meant one shown twice and the next one never). The
		 * game loop still keeps time, so this only absorbs uneven frames. */
		android_second_restore(); /* the interval applies to the current surface */
		/* Never on the second display's surface: its buffers come back too
		 * slowly on the RG DS Plus, and with interval 1 the queue filled up
		 * ("max acquired buffer count reached") and the game froze. */
		if (syncWant >= 0 && views[syncWant].offwin) syncWant = -1;
		for (int i = 0; i < nViews; ++i) {
			if (views[i].offwin) android_second_set_interval(0);
			else if (views[i].ren) SDL_RenderSetVSync(views[i].ren, syncWant == i ? 1 : 0);
		}
		fprintf(stderr, "presenting %s in step with its display\n",
		        syncWant < 0 ? "no screen" : syncWant == screens[0].view ? "the top screen" : "the bottom screen");
		syncApplied = syncWant;
	}
	int order[2] = { 0, 1 };
	if (budgetFirst == 1 && nViews == 2) order[0] = 1, order[1] = 0;
	for (int k = 0; k < nViews; ++k) {
		int i = order[k];
		Uint64 vt0 = SDL_GetPerformanceCounter();
		lastPresentMs[i] = 0;
		if (k > 0 && budgetFirst >= 0 && views[i].retained && !pendingShot[0] && deferred < 3 &&
		    (double) (vt0 - budgetStart) * 1000.0 / (double) SDL_GetPerformanceFrequency() > budgetMs &&
		    ops_sig(&ret[i]) != ret[i].lastSig) {
			/* over budget: this view's change waits a frame (lastSig unchanged, so it's redrawn next time) */
			++deferred;
			++deferCount;
			continue;
		}
		if (k > 0) deferred = 0;
		if (!views[i].retained) {
			SDL_RenderPresent(views[i].ren);
			lastRedraws |= 1 << i;
		} else if (sw_render(i) && (lastRedraws |= 1 << i, views[i].surf)) {
			Uint64 t0 = SDL_GetPerformanceCounter();
			android_second_present(views[i].surf);
			handover += SDL_GetPerformanceCounter() - t0;
		}
		lastPresentMs[i] = (double) (SDL_GetPerformanceCounter() - vt0) * 1000.0 / (double) SDL_GetPerformanceFrequency();
	}
	for (int i = 0; i < 2; ++i) ret[i].nOps = 0, ret[i].nOver = 0, ret[i].state = 0;
	if (++frames == 300) {
		double ms = 1000.0 / SDL_GetPerformanceFrequency();
		for (int i = 0; i < nViews; ++i) {
			Retained* rv = &ret[i];
			fprintf(stderr, "%s screen: redrawn %d of %d frames, %.2f ms per redraw%s\n",
			        screens[0].view == i ? "top" : "bottom", rv->draws, frames, rv->draws ? rv->drawTicks * ms / rv->draws : 0.0,
			        views[i].offwin ? (views[i].surf ? " (software)" : " (GPU, second display)") : " (GPU, game activity)");
			rv->drawTicks = 0;
			rv->draws = 0;
		}
		if (handover) fprintf(stderr, "software second screen: handing over %.2f ms per frame\n", handover * ms / frames);
		if (deferCount) fprintf(stderr, "%d redraw(s) of the other screen put off a frame (frame over budget)\n", deferCount);
		deferCount = 0;
		android_second_log_timing(frames);
		handover = 0;
		frames = 0;
	}
#else
	lastRedraws = 0;
	for (int i = 0; i < nViews; ++i) {
		Uint64 vt0 = SDL_GetPerformanceCounter();
		if (!views[i].retained) {
			SDL_RenderPresent(views[i].ren);
			lastRedraws |= 1 << i;
#if UI_RETAINED
			ret[i].lastSig = 0; /* (another picture than ui_still_view's last) */
#endif
		}
#if UI_RETAINED
		else {
			/* a leased panel's picture: drawn only when it changed, and
			 * put on the panel when the panel can take it */
			bool drawn = sw_render(i);
			if (drawn) lastRedraws |= 1 << i;
			if (i == stillView) ++*(drawn ? &stillDrawn : &stillLeft);
#ifdef GBADS_DRM_LEASE
			else drmlease_present(views[i].surf, drawn);
#endif
		}
#endif
		lastPresentMs[i] = (double) (SDL_GetPerformanceCounter() - vt0) * 1000.0 / (double) SDL_GetPerformanceFrequency();
	}
#if UI_RETAINED
	if (stillView >= 0) views[stillView].retained = false, stillView = -1;
	for (int i = 0; i < 2; ++i) ret[i].nOps = 0, ret[i].nOver = 0, ret[i].state = 0;
#endif
#endif
}

/* align: where a picture shorter than the area goes (Screen.align) */
static void fit_rect_at(const SDL_Rect* area, int w, int h, const char* mode, int align, SDL_Rect* out) {
	if (!strcmp(mode, "stretch") || !strcmp(mode, "edges")) {
		*out = *area;
		return;
	}
	double s = SDL_min((double) area->w / w, (double) area->h / h);
	if (!strcmp(mode, "integer") && s >= 1.0) s = (int) s;
	/* a picture made at 2x (the HUD's): whole GBA pixels, so halves of its own */
	if (!strcmp(mode, "integer-2x") && s >= 0.5) s = (int) (s * 2) / 2.0;
	/* zoom: fill the height; whatever is wider than the area is cut off at
	 * the sides (ui_image_pixels clips to the screen) */
	if (!strcmp(mode, "zoom")) s = (double) area->h / h;
	out->w = (int) (w * s);
	out->h = (int) (h * s);
	out->x = area->x + (area->w - out->w) / 2;
	out->y = area->y + (align > 0 ? area->h - out->h : align < 0 ? 0 : (area->h - out->h) / 2);
}
static void fit_rect(const SDL_Rect* area, int w, int h, const char* mode, SDL_Rect* out) {
	fit_rect_at(area, w, h, mode, 0, out);
}

void ui_image(int screen, SDL_Texture* const* texPerView, int w, int h, const char* mode, const SDL_Rect* areaLocal) {
	RECORD(screen, OP_IMAGE) {
		rec_tex(o, texPerView);
		o->a = w, o->b = h;
		snprintf(o->mode, sizeof(o->mode), "%s", mode);
		if (areaLocal) o->r = *areaLocal, o->hasRect = true;
		return;
	}
	Screen* s = &screens[screen];
	SDL_Rect area = areaLocal ? *areaLocal : (SDL_Rect) { 0, 0, s->rect.w, s->rect.h };
	area.x += s->rect.x;
	area.y += s->rect.y;
	SDL_Rect dst;
	fit_rect(&area, w, h, mode, &dst);
	SDL_RenderCopy(views[s->view].ren, texPerView[s->view], NULL, &dst);
}


static PipeEntry* pipe_lookup(PipeEntry* cache, int w, int h, int k, int strength, bool* hit) {
	PipeEntry* victim = &cache[0];
	for (int i = 0; i < PIPE_CACHE; ++i) {
		PipeEntry* e = &cache[i];
		if (e->tex && e->w == w && e->h == h && e->k == k && e->strength == strength) {
			e->used = ++pipeClock;
			*hit = true;
			return e;
		}
		if (!e->tex || e->used < victim->used) victim = e;
	}
	if (victim->tex) SDL_DestroyTexture(victim->tex);
	memset(victim, 0, sizeof(*victim));
	victim->w = w, victim->h = h, victim->k = k, victim->strength = strength;
	victim->used = ++pipeClock;
	*hit = false;
	return victim;
}

static SDL_Texture* pipe_target(int v, int w, int h) {
	bool hit;
	PipeEntry* e = pipe_lookup(pipeTargets[v], w, h, 0, 0, &hit);
	if (!hit) {
		e->tex = SDL_CreateTexture(views[v].ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h);
		if (e->tex) SDL_SetTextureBlendMode(e->tex, SDL_BLENDMODE_NONE);
	}
	return e->tex;
}

/* a multiply mask's texture from its picture (freed) */
static SDL_Texture* mask_texture(int v, SDL_Surface* s) {
	SDL_Texture* t = SDL_CreateTextureFromSurface(views[v].ren, s);
	SDL_FreeSurface(s);
	if (!t) return NULL;
	SDL_SetTextureBlendMode(t, SDL_BLENDMODE_MOD);
	SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest);
	return t;
}

/* A multiply mask: each source pixel becomes a k x k cell whose right column
 * and bottom row are darkened, like the gaps between LCD pixels. Built once. */
static SDL_Texture* pipe_grid(int v, int w, int h, int k, int strength) {
	strength = strength < 0 ? 0 : strength > 100 ? 100 : strength;
	bool hit;
	PipeEntry* e = pipe_lookup(pipeGrids[v], w, h, k, strength, &hit);
	if (hit) return e->tex;
	SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w * k, h * k, 32, SDL_PIXELFORMAT_ARGB8888);
	if (!s) return NULL;
	Uint8 line = (Uint8) (255 * (100 - strength) / 100);
	Uint8 soft = (Uint8) (255 * (100 - strength / 3) / 100); /* top/left edge: a lighter line for depth */
	for (int y = 0; y < h * k; ++y) {
		Uint32* row = (Uint32*) ((Uint8*) s->pixels + y * s->pitch);
		int cy = y % k;
		for (int x = 0; x < w * k; ++x) {
			int cx = x % k;
			Uint8 c = 255;
			if (cx == k - 1 || cy == k - 1) c = line;
			else if (k >= 5 && (cx == 0 || cy == 0)) c = soft;
			row[x] = 0xFF000000u | (c << 16) | (c << 8) | c;
		}
	}
	return e->tex = mask_texture(v, s);
}

/* Total gap length in [0, t): cells of size p whose last g * p is gap. */
static double gap_upto(double t, double p, double g) {
	double n = floor(t / p), r = t - n * p, edge = (1 - g) * p;
	return n * g * p + (r > edge ? r - edge : 0);
}

/* The LCD grid for small cells (under 3 screen pixels, e.g. 2x on a 640x480
 * screen), made at the screen's own resolution: gw x gh cells over a
 * dw x dh picture, the gap between cells a quarter of a cell wide (as at 4x),
 * and each screen pixel darkened by how much of it the gap covers. Same
 * overall darkness and texture as the 4x grid, without the blur and uneven
 * lines of drawing a 3x grid and scaling it down. Built once. */
static SDL_Texture* pipe_grid_fine(int v, int dw, int dh, int gw, int gh, int strength) {
	strength = strength < 0 ? 0 : strength > 100 ? 100 : strength;
	bool hit;
	PipeEntry* e = pipe_lookup(pipeGrids[v], dw, dh, -(gw << 12 | gh), strength, &hit);
	if (hit) return e->tex;
	SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, dw, dh, 32, SDL_PIXELFORMAT_ARGB8888);
	if (!s) return NULL;
	const double g = 0.25;
	double px = (double) dw / gw, py = (double) dh / gh;
	float* cx = malloc(sizeof(float) * (size_t) dw);
	if (!cx) {
		SDL_FreeSurface(s);
		return NULL;
	}
	for (int x = 0; x < dw; ++x) cx[x] = (float) (gap_upto(x + 1, px, g) - gap_upto(x, px, g));
	double k = strength / 100.0;
	for (int y = 0; y < dh; ++y) {
		double cy = gap_upto(y + 1, py, g) - gap_upto(y, py, g);
		Uint32* row = (Uint32*) ((Uint8*) s->pixels + y * s->pitch);
		for (int x = 0; x < dw; ++x) {
			double cover = cx[x] + cy - cx[x] * cy; /* share of the pixel in either line */
			Uint8 c = (Uint8) (255 * (1 - k * cover) + 0.5);
			row[x] = 0xFF000000u | (c << 16) | (c << 8) | c;
		}
	}
	free(cx);
	return e->tex = mask_texture(v, s);
}

/* One of the other shaders' patterns at a point in a cell (u, v in 0..1,
 * across and down), as a multiplier for red, green and blue. */
static void pattern_at(int sh, double u, double v, double k, float out[3]) {
	out[0] = out[1] = out[2] = 1;
	if (sh == SH_SCANLINES) {
		/* the bottom quarter of each row of pixels, darker than the grid's
		 * lines (there are half as many), as mGBA's Scanlines at its 0.5 */
		if (v >= 0.75) out[0] = out[1] = out[2] = (float) (1 - SDL_min(1.0, k * 1.4));
	} else if (sh == SH_SOFT) {
		/* darker toward the cell's edges, most at the corners: zfast_lcd's
		 * falloff (RetroArch's handheld/zfast-lcd) */
		double d = 2 * SDL_max(fabs(u - 0.5), fabs(v - 0.5));
		out[0] = out[1] = out[2] = (float) (1 - SDL_min(1.0, k * 1.3) * d * d * d * d);
	} else if (sh >= SH_SUB_LIGHT && sh <= SH_SUB_STRONG) {
		/* red, green and blue stripes and a gap, a quarter of the cell each
		 * (one screen pixel each at 4x), and a darker bottom row: mGBA's
		 * AGB-001 and RetroArch's lcd3x */
		int p = sh - SH_SUB_LIGHT, col = (int) (u * 4);
		if (col >= 3) {
			out[0] = out[1] = out[2] = subPresets[p].gap;
		} else {
			for (int c = 0; c < 3; ++c) out[c] = c == col ? 1.0f : subPresets[p].other;
		}
		if (v >= 0.75) for (int c = 0; c < 3; ++c) out[c] *= subPresets[p].row;
	}
}

/* A multiply mask for the shaders other than the grid: gw x gh cells over a
 * dw x dh picture (any size: whole screen pixels per cell or not), each
 * pixel the average of the pattern over 4 x 4 points in it, so the pattern
 * is as sharp as the screen allows and keeps its overall darkness. Built
 * once per size. */
static SDL_Texture* pipe_pattern(int v, int dw, int dh, int gw, int gh, int sh, int strength) {
	strength = strength < 0 ? 0 : strength > 100 ? 100 : strength;
	bool hit;
	PipeEntry* e = pipe_lookup(pipeGrids[v], dw, dh, -(gw << 12 | gh), strength + 1000 * sh, &hit);
	if (hit) return e->tex;
	SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, dw, dh, 32, SDL_PIXELFORMAT_ARGB8888);
	if (!s) return NULL;
	enum { N = 4 };
	double px = (double) dw / gw, py = (double) dh / gh, k = strength / 100.0;
	/* three stripes don't fit in under 3 screen pixels (2x on a 640x480
	 * screen): there each pixel gets their average, in grey, so the picture
	 * has the subpixels' texture and darkness without a colour cast */
	bool grey = px < 3 || py < 3;
	for (int y = 0; y < dh; ++y) {
		Uint32* row = (Uint32*) ((Uint8*) s->pixels + y * s->pitch);
		for (int x = 0; x < dw; ++x) {
			float sum[3] = { 0, 0, 0 };
			for (int sy = 0; sy < N; ++sy) {
				double fy = (y + (sy + 0.5) / N) / py, cv = fy - floor(fy);
				for (int sx = 0; sx < N; ++sx) {
					double fx = (x + (sx + 0.5) / N) / px;
					float m[3];
					pattern_at(sh, fx - floor(fx), cv, k, m);
					for (int c = 0; c < 3; ++c) sum[c] += m[c];
				}
			}
			if (grey) sum[0] = sum[1] = sum[2] = (sum[0] + sum[1] + sum[2]) / 3;
			Uint32 r = (Uint32) (255 * sum[0] / (N * N) + 0.5f), g = (Uint32) (255 * sum[1] / (N * N) + 0.5f),
			       b = (Uint32) (255 * sum[2] / (N * N) + 0.5f);
			row[x] = 0xFF000000u | r << 16 | g << 8 | b;
		}
	}
	return e->tex = mask_texture(v, s);
}

/* The chosen shader's mask for gw x gh cells over a dw x dh picture; kc: the
 * screen pixels per cell when the picture is drawn at a whole multiple
 * (the grid then draws its lines a whole screen pixel each), else 0. */
static SDL_Texture* shader_mask(int v, int dw, int dh, int gw, int gh, int kc) {
	int sh = shader_choice();
	bool small = dw < gw * 3 || dh < gh * 3;
	if (sh == SH_GRID || sh <= SH_OFF || sh >= SH_COUNT || (sh == SH_SOFT && small)) {
		/* (soft cells have no room for their falloff in under 3 screen
		 * pixels: the fine grid there) */
		return kc > 0 && !(sh == SH_SOFT && small) ? pipe_grid(v, gw, gh, kc, cfg->lcdStrength) : pipe_grid_fine(v, dw, dh, gw, gh, cfg->lcdStrength);
	}
	return pipe_pattern(v, dw, dh, gw, gh, sh, cfg->lcdStrength);
}

static void draw_pixels(SDL_Renderer* ren, int v, SDL_Texture* src, int w, int h, const SDL_Rect* dstp, int lcd, const UiLayer* layers,
                        int nLayers);
static void image_pixels(int screen, SDL_Texture* const* texPerView, int w, int h, const char* mode, int lcd, const UiLayer* layers,
                         int nLayers);

/* Scale "edges", Edge stretch (a non-linear stretch, as TVs had for 4:3 on
 * 16:9): the picture fills its area as with Stretch, but the stretch is
 * uneven along the one direction that would have had black bars (across on a
 * wide screen, down on a 4:3 one): the middle gets about half of the average
 * stretch and the edges the rest, so what the eye is on keeps closer to its
 * shape. The source position for v in [-1, 1] along that direction is
 * g(v) = A v - (A - 1) v^3 (g(1) = 1; the stretch at the middle is the
 * average / A, at the edges the average / (3 - 2A)). Set by ui_image_pixels
 * for draw_pixels, whose copies onto the screen go through put_pic. */
#define CURVE_MID_SHARE 0.54 /* the middle's share of the extra stretch: 16:9 -> 1.10x in the middle, 1.40x at the edges */
#define CURVE_STEPS 64       /* strips the picture is drawn in */
static int curveAxis;        /* 0 none, 1 across, 2 down */
static double curveA;

static void curve_setup(const SDL_Rect* area, int w, int h) {
	SDL_Rect fit;
	double avg = 1;
	curveAxis = 0;
	fit_rect_at(area, w, h, "fit", 0, &fit);
	if (fit.w > 0 && fit.w < area->w) curveAxis = 1, avg = (double) area->w / fit.w;
	else if (fit.h > 0 && fit.h < area->h) curveAxis = 2, avg = (double) area->h / fit.h;
	curveA = SDL_min(avg / (1 + CURVE_MID_SHARE * (avg - 1)), 1.4); /* (A < 1.5 keeps g rising) */
	if (curveA < 1.001) curveAxis = 0; /* bars of a pixel or two: plain stretch */
}

/* tex (all of it) onto dst: as SDL_RenderCopy, or through the curve */
static void put_pic(SDL_Renderer* ren, SDL_Texture* tex, const SDL_Rect* dst) {
	if (!curveAxis) {
		SDL_RenderCopy(ren, tex, NULL, dst);
		return;
	}
	SDL_Vertex vx[(CURVE_STEPS + 1) * 2];
	int idx[CURVE_STEPS * 6];
	const SDL_Color white = { 255, 255, 255, 255 };
	double A = curveA;
	for (int i = 0; i <= CURVE_STEPS; ++i) {
		double t = (double) i / CURVE_STEPS, v = 2 * t - 1;
		float u = (float) ((1 + A * v - (A - 1) * v * v * v) / 2);
		u = u < 0 ? 0 : u > 1 ? 1 : u;
		if (curveAxis == 1) {
			float x = (float) (dst->x + t * dst->w);
			vx[2 * i] = (SDL_Vertex) { { x, (float) dst->y }, white, { u, 0 } };
			vx[2 * i + 1] = (SDL_Vertex) { { x, (float) (dst->y + dst->h) }, white, { u, 1 } };
		} else {
			float y = (float) (dst->y + t * dst->h);
			vx[2 * i] = (SDL_Vertex) { { (float) dst->x, y }, white, { 0, u } };
			vx[2 * i + 1] = (SDL_Vertex) { { (float) (dst->x + dst->w), y }, white, { 1, u } };
		}
	}
	for (int i = 0; i < CURVE_STEPS; ++i) {
		int* q = idx + i * 6;
		q[0] = 2 * i, q[1] = 2 * i + 1, q[2] = 2 * i + 2;
		q[3] = 2 * i + 1, q[4] = 2 * i + 3, q[5] = 2 * i + 2;
	}
	if (SDL_RenderGeometry(ren, tex, vx, (CURVE_STEPS + 1) * 2, idx, CURVE_STEPS * 6) < 0) SDL_RenderCopy(ren, tex, NULL, dst);
}

/* --- the curve on SDL's software renderer (the web build, regress runs):
 * its geometry samples nearest only, which drops and doubles pixels when the
 * stretch isn't even, so the picture is resampled here on the CPU instead.
 * Sharp: each screen pixel is the average of the source area it covers (what
 * a GPU's sharp-bilinear does); Smooth: linear between pixel centres. From
 * the game's own pixels, or the shader's picture at a whole multiple (its grid
 * drawn in), or the upscaler's result (the web build's, read back). */
#define CURVE_TAPS 4
typedef struct {
	int n, in, axis;  /* output and input length, 0/1/2 as curveAxis for this direction */
	double A;
	bool box;
	int (*tap)[CURVE_TAPS]; /* per output pixel: source index of each tap (-1: none) */
	int (*wt)[CURVE_TAPS];  /* and its weight, out of 256 */
} CurveTable;
static CurveTable curveTabs[2]; /* across, down */
static uint32_t *curveIn, *curveMid, *curveOut;
static size_t curveInN, curveMidN, curveOutN;
static SDL_Texture* curveTex[2];
static int curveTexW[2], curveTexH[2];

static bool grow(uint32_t** p, size_t* have, size_t n) {
	if (*have >= n) return true;
	free(*p);
	*p = malloc(n * 4);
	*have = *p ? n : 0;
	return *p != NULL;
}

/* where the output edge at t (0..1) falls in the source (0..in) */
static double curve_edge(const CurveTable* c, double t) {
	if (!c->axis) return c->in * t;
	double v = 2 * t - 1;
	return c->in * (1 + c->A * v - (c->A - 1) * v * v * v) / 2;
}

static const CurveTable* curve_table(int dir, int n, int in, bool curved, bool box) {
	CurveTable* c = &curveTabs[dir];
	int axis = curved ? 1 : 0;
	double A = curved ? curveA : 1;
	if (c->tap && c->n == n && c->in == in && c->axis == axis && c->A == A && c->box == box) return c;
	free(c->tap), free(c->wt);
	c->n = n, c->in = in, c->axis = axis, c->A = A, c->box = box;
	c->tap = malloc(sizeof(*c->tap) * n);
	c->wt = malloc(sizeof(*c->wt) * n);
	if (!c->tap || !c->wt) {
		free(c->tap), free(c->wt);
		c->tap = NULL, c->wt = NULL;
		return NULL;
	}
	for (int i = 0; i < n; ++i) {
		double w[CURVE_TAPS] = { 0 };
		int j[CURVE_TAPS];
		for (int k = 0; k < CURVE_TAPS; ++k) j[k] = -1;
		if (box) {
			double a = curve_edge(c, (double) i / n), b = curve_edge(c, (double) (i + 1) / n);
			if (b - a < 1e-9) b = a + 1e-9;
			int j0 = (int) floor(a);
			for (int k = 0; k < CURVE_TAPS && j0 + k < b; ++k) {
				double lo = SDL_max(a, j0 + k), hi = SDL_min(b, j0 + k + 1.0);
				if (hi > lo) j[k] = SDL_clamp(j0 + k, 0, in - 1), w[k] = (hi - lo) / (b - a);
			}
		} else {
			double m = (curve_edge(c, (double) i / n) + curve_edge(c, (double) (i + 1) / n)) / 2 - 0.5;
			int j0 = (int) floor(m);
			double f = m - j0;
			j[0] = SDL_clamp(j0, 0, in - 1), w[0] = 1 - f;
			j[1] = SDL_clamp(j0 + 1, 0, in - 1), w[1] = f;
		}
		int sum = 0, big = 0;
		for (int k = 0; k < CURVE_TAPS; ++k) {
			c->tap[i][k] = j[k];
			c->wt[i][k] = j[k] < 0 ? 0 : (int) lround(w[k] * 256);
			sum += c->wt[i][k];
			if (c->wt[i][k] > c->wt[i][big]) big = k;
		}
		c->wt[i][big] += 256 - sum; /* (the weights add up to 256 exactly) */
	}
	return c;
}

/* one row (or column, with step) of n outputs from src by table t */
static void curve_run(const CurveTable* t, const uint32_t* src, int sstep, uint32_t* dst, int dstep) {
	for (int i = 0; i < t->n; ++i) {
		unsigned r = 0, g = 0, b = 0, a = 0;
		for (int k = 0; k < CURVE_TAPS; ++k) {
			int wgt = t->wt[i][k];
			if (!wgt) continue;
			uint32_t p = src[t->tap[i][k] * sstep];
			r += (p & 0xFF) * wgt, g += ((p >> 8) & 0xFF) * wgt, b += ((p >> 16) & 0xFF) * wgt, a += (p >> 24) * wgt;
		}
		dst[i * dstep] = ((a >> 8) << 24) | ((b >> 8) << 16) | ((g >> 8) << 8) | (r >> 8);
	}
}

static bool ren_software(SDL_Renderer* ren) {
	SDL_RendererInfo ri;
	return SDL_GetRendererInfo(ren, &ri) == 0 && !strcmp(ri.name, "software");
}

static SDL_Texture* shader_mask(int v, int dw, int dh, int gw, int gh, int kc);

/* draw_pixels for the curve on the software renderer; false: couldn't (draw as usual) */
static int upSlot; /* the upscaler's slot for the picture being drawn: its screen (ui_image_pixels) */
static bool halfSteps; /* the picture being drawn is integer-2x's (ui_image_pixels) */
static bool curve_sw(SDL_Renderer* ren, int v, SDL_Texture* src, int w, int h, const SDL_Rect* dst, int lcd, bool game) {
	const uint32_t* pix = NULL;
	int pw = w, ph = h;
	bool box = cfg->filter != FILTER_SMOOTH;
	int up = game ? upscale_factor(cfg->filter) : 0;
	if (up && upscale_run(ren, src, w, h, cfg->filter, upSlot)) {
		pix = upscale_pixels(&pw, &ph);
		box = true;
	}
	if (!pix) {
		/* the game's pixels (or with the shader's grid, the picture at a
		 * whole multiple with the grid drawn in), read back from a target */
		int k = 1, c = lcd > 1 ? lcd : 1;
		if (lcd) {
			k = SDL_max(1, SDL_min(dst->w / w, dst->h / h));
			if (k * c < 3) k = (3 + c - 1) / c; /* room for the grid's lines */
			box = true;
		}
		pw = w * k, ph = h * k;
		SDL_Texture* target = pipe_target(v, pw, ph);
		if (!target || !grow(&curveIn, &curveInN, (size_t) pw * ph)) return false;
		SDL_Rect clipRect;
		SDL_RenderGetClipRect(ren, &clipRect);
		bool clipped = SDL_RenderIsClipEnabled(ren);
		SDL_RenderSetClipRect(ren, NULL);
		SDL_SetRenderTarget(ren, target);
		SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
		SDL_RenderClear(ren);
		SDL_SetTextureScaleMode(src, SDL_ScaleModeNearest);
		SDL_RenderCopy(ren, src, NULL, NULL);
		if (lcd) {
			SDL_Texture* grid = shader_mask(v, pw, ph, w / c, h / c, k * c);
			if (grid) SDL_RenderCopy(ren, grid, NULL, NULL);
		}
		int rd = SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ABGR8888, curveIn, pw * 4);
		SDL_SetRenderTarget(ren, NULL);
		if (clipped) SDL_RenderSetClipRect(ren, &clipRect);
		if (rd != 0) return false;
		pix = curveIn;
	}
	const CurveTable* tx = curve_table(0, dst->w, pw, curveAxis == 1, box);
	const CurveTable* ty = curve_table(1, dst->h, ph, curveAxis == 2, box);
	if (!tx || !ty || !grow(&curveMid, &curveMidN, (size_t) dst->w * ph) || !grow(&curveOut, &curveOutN, (size_t) dst->w * dst->h)) return false;
	for (int y = 0; y < ph; ++y) curve_run(tx, pix + (size_t) y * pw, 1, curveMid + (size_t) y * dst->w, 1);
	for (int x = 0; x < dst->w; ++x) curve_run(ty, curveMid + x, dst->w, curveOut + x, dst->w);
	if (!curveTex[v] || curveTexW[v] != dst->w || curveTexH[v] != dst->h) {
		if (curveTex[v]) SDL_DestroyTexture(curveTex[v]);
		curveTex[v] = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, dst->w, dst->h);
		curveTexW[v] = dst->w, curveTexH[v] = dst->h;
		if (!curveTex[v]) return false;
		SDL_SetTextureBlendMode(curveTex[v], SDL_BLENDMODE_NONE);
	}
	SDL_UpdateTexture(curveTex[v], NULL, curveOut, dst->w * 4);
	SDL_RenderCopy(ren, curveTex[v], NULL, dst);
	return true;
}

void ui_image_pixels(int screen, SDL_Texture* const* texPerView, int w, int h, const char* mode, int lcd) {
	image_pixels(screen, texPerView, w, h, mode, lcd, NULL, 0);
}

/* Whether the picture can be drawn from layers (ui_image_pixels_over): not
 * where it gets filtered before the layers go on (it'd blur into their
 * edges), so not for Smooth, nor on Android's recorded screens. */
bool ui_pixels_over_ok(int screen, int w, int h, const char* mode, int lcd) {
#ifdef __ANDROID__
	(void) screen, (void) w, (void) h, (void) mode, (void) lcd;
	return false;
#else
	/* (nor under a scaling filter's upscaler or the curved edges, which draw the picture alone) */
	if (cfg->filter != FILTER_SHARP && (cfg->filter == FILTER_SMOOTH || (lcd & UI_PIX_UPSCALE))) return false;
	if (!strcmp(mode, "edges")) return false;
	Screen* s = &screens[screen];
	SDL_Rect pic = { s->rect.x + s->pic.x, s->rect.y + s->pic.y, s->pic.w, s->pic.h }, dst;
	fit_rect(&pic, w, h, mode, &dst);
	int k = SDL_max(1, SDL_min(dst.w / w, dst.h / h));
	return (dst.w == w * k && dst.h == h * k) || SDL_RenderTargetSupported(views[s->view].ren);
#endif
}

void ui_image_pixels_over(int screen, SDL_Texture* const* texPerView, int w, int h, const char* mode, int lcd, const UiLayer* layers,
                          int nLayers) {
#ifdef __ANDROID__
	(void) layers, (void) nLayers;
	ui_image_pixels(screen, texPerView, w, h, mode, lcd);
#else
	image_pixels(screen, texPerView, w, h, mode, lcd, layers, nLayers);
#endif
}

static void image_pixels(int screen, SDL_Texture* const* texPerView, int w, int h, const char* mode, int lcd, const UiLayer* layers,
                         int nLayers) {
	RECORD(screen, OP_PIXELS) {
		rec_tex(o, texPerView);
		o->a = w, o->b = h, o->d = lcd;
		snprintf(o->mode, sizeof(o->mode), "%s", mode);
#if UI_RETAINED
		if (nLayers > 0) {
			Retained* rv = &ret[screens[screen].view];
			o->c = 1;
			rv->nOver = SDL_min(nLayers, (int) SDL_arraysize(rv->over));
			memset(rv->over, 0, sizeof(rv->over));
			for (int i = 0; i < rv->nOver; ++i) {
				rv->over[i].tex = layers[i].tex, rv->over[i].src = layers[i].src, rv->over[i].dst = layers[i].dst;
				rv->overVer[i] = tex_version(layers[i].tex[screens[screen].view]);
			}
		}
#endif
		return;
	}
	Screen* s = &screens[screen];
	int v = s->view;
	SDL_Renderer* ren = views[v].ren;
	SDL_Texture* src = texPerView[v];
	SDL_Rect dst, pic = { s->rect.x + s->pic.x, s->rect.y + s->pic.y, s->pic.w, s->pic.h };
	fit_rect_at(&pic, w, h, mode, s->align, &dst);
	/* zoom can be wider than the screen: keep it off the other screen */
	bool clip = dst.x < s->rect.x || dst.y < s->rect.y || dst.x + dst.w > s->rect.x + s->rect.w ||
	            dst.y + dst.h > s->rect.y + s->rect.h;
	SDL_Rect prev;
	bool hadClip = SDL_RenderIsClipEnabled(ren);
	if (hadClip) SDL_RenderGetClipRect(ren, &prev);
	if (clip) {
		SDL_Rect c = s->rect;
		if (hadClip) SDL_IntersectRect(&prev, &s->rect, &c); /* inside an existing ui_clip */
		SDL_RenderSetClipRect(ren, &c);
	}
	if (!strcmp(mode, "edges")) curve_setup(&pic, w, h);
	upSlot = screen > 0 ? 1 : 0;
	halfSteps = !strcmp(mode, "integer-2x");
	draw_pixels(ren, v, src, w, h, &dst, lcd, layers, nLayers);
	curveAxis = 0;
	halfSteps = false;
	if (clip) SDL_RenderSetClipRect(ren, hadClip ? &prev : NULL);
}

/* The layers over a picture drawn at (x, y), k screen pixels to each of its own. */
static void draw_layers(SDL_Renderer* ren, int v, const UiLayer* layers, int n, int x, int y, int k) {
	for (int i = 0; i < n; ++i) {
		SDL_Texture* t = layers[i].tex[v];
		if (!t) continue;
		SDL_Rect to = { x + layers[i].dst.x * k, y + layers[i].dst.y * k, layers[i].dst.w * k, layers[i].dst.h * k };
		SDL_SetTextureScaleMode(t, SDL_ScaleModeNearest);
		SDL_RenderCopy(ren, t, &layers[i].src, &to);
	}
}

/* ui_image_pixels' drawing, into dst on the current (screen) target. */
static void draw_pixels(SDL_Renderer* ren, int v, SDL_Texture* src, int w, int h, const SDL_Rect* dstp, int lcd, const UiLayer* layers,
                        int nLayers) {
	if (!src) return; /* (no texture could be made: not the cached target's last picture, which is another game's) */
	SDL_Rect dst = *dstp;
	bool game = lcd & UI_PIX_UPSCALE;
	lcd &= ~UI_PIX_UPSCALE;
	if (curveAxis && ren_software(ren) && curve_sw(ren, v, src, w, h, &dst, lcd, game)) return;
	int up = game ? upscale_factor(cfg->filter) : 0;
	if (up) {
		/* the scaling filter's upscaler (issue #89): a GBA picture (the game's,
		 * or the second screen's: one GBA, two screens) made 2x / 4x on the GPU, then scaled to its place (linear unless it is
		 * already the size), without the grid. Where the renderer can't
		 * (not OpenGL ES 2), the picture is drawn as with Sharp. */
		SDL_Texture* big = upscale_run(ren, src, w, h, cfg->filter, upSlot);
		if (big) {
			bool same = dst.w == w * up && dst.h == h * up;
			SDL_SetTextureScaleMode(big, same ? SDL_ScaleModeNearest : SDL_ScaleModeLinear);
			put_pic(ren, big, &dst);
			return;
		}
	}
	bool smooth = cfg->filter == FILTER_SMOOTH;
	int k = SDL_max(1, SDL_min(dst.w / w, dst.h / h));
	bool exact = dst.w == w * k && dst.h == h * k;
	/* integer-2x at an odd scale (1.5x, 2.5x...): made at 3x, 5x... and halved, so every GBA pixel is whole screen
	 * pixels even where the picture has 2x detail; the grid then goes on at the screen's size (with Smooth too: a
	 * whole-scale picture with the grid is drawn sharp, above and below) */
	bool halved = halfSteps && !exact && (lcd || !smooth) && dst.w * 2 % w == 0 && dst.w * h == dst.h * w;
	if (halved) k = dst.w * 2 / w;
	int c = lcd > 1 ? lcd : 1; /* source pixels per grid cell, each way */
	int gw = w / c, gh = h / c;
	if (!lcd && (exact || smooth)) {
		SDL_SetTextureScaleMode(src, smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
		put_pic(ren, src, &dst);
		if (exact) draw_layers(ren, v, layers, nLayers, dst.x, dst.y, k);
		return;
	}
	if (lcd && exact && k * c >= 3) {
		/* Pixel perfect: draw straight to the screen, grid multiplied on top.
		 * No render-target switch, so tiled GPUs don't have to flush and
		 * reload the whole framebuffer. */
		SDL_SetTextureScaleMode(src, SDL_ScaleModeNearest);
		put_pic(ren, src, &dst);
		draw_layers(ren, v, layers, nLayers, dst.x, dst.y, k);
		SDL_Texture* grid = shader_mask(v, dst.w, dst.h, gw, gh, k * c);
		if (grid) put_pic(ren, grid, &dst);
		return;
	}
	if (lcd && (dst.w < gw * 3 || dst.h < gh * 3)) {
		/* small cells (a 640x480 screen): the picture as without the grid,
		 * then a grid made at the screen's resolution on top */
		draw_pixels(ren, v, src, w, h, &dst, 0, layers, nLayers);
		SDL_Texture* grid = shader_mask(v, dst.w, dst.h, gw, gh, 0);
		if (grid) put_pic(ren, grid, &dst);
		return;
	}
	/* The whole multiple the picture is made at before its linear scale to dst: the one nearest dst's size. The one
	 * under it is enlarged, and its blended edges are as wide as that stretch (x1.33 from 2x on a 640x480 screen's
	 * Full Width: a third of every GBA pixel's width each side, blurred); the one over it is shrunk, which blends at
	 * most a screen pixel at each edge. Where the one under is nearer (x1.07 from 4x on a 1024x768 screen), it
	 * stays: a smaller picture to make, and as sharp. */
	int kt = k;
	if (!exact && !halved && (double) dst.w / (w * k) > (double) (w * (k + 1)) / dst.w) kt = k + 1;
	SDL_Texture* target = SDL_RenderTargetSupported(ren) ? pipe_target(v, w * kt, h * kt) : NULL;
	if (!target) {
		/* no render targets: draw directly, grid on top */
		SDL_SetTextureScaleMode(src, SDL_ScaleModeNearest);
		put_pic(ren, src, &dst);
		if (lcd) {
			SDL_Texture* grid = halved ? shader_mask(v, dst.w, dst.h, gw, gh, dst.w % gw ? 0 : dst.w / gw)
			                           : shader_mask(v, w * k, h * k, gw, gh, k * c);
			if (grid) put_pic(ren, grid, &dst);
		}
		return;
	}
	SDL_Rect clipRect;
	SDL_RenderGetClipRect(ren, &clipRect);
	bool clipped = SDL_RenderIsClipEnabled(ren);
	SDL_RenderSetClipRect(ren, NULL); /* the clip belongs to the screen, not the pipe target */
	SDL_SetRenderTarget(ren, target);
	SDL_SetTextureScaleMode(src, SDL_ScaleModeNearest);
	SDL_RenderCopy(ren, src, NULL, NULL);
	draw_layers(ren, v, layers, nLayers, 0, 0, kt);
	if (lcd && !halved) {
		SDL_Texture* grid = shader_mask(v, w * kt, h * kt, gw, gh, kt * c);
		if (grid) SDL_RenderCopy(ren, grid, NULL, NULL);
	}
	SDL_SetRenderTarget(ren, NULL);
	if (clipped) SDL_RenderSetClipRect(ren, &clipRect);
	SDL_SetTextureScaleMode(target, exact ? SDL_ScaleModeNearest : SDL_ScaleModeLinear);
	put_pic(ren, target, &dst);
	if (lcd && halved) {
		SDL_Texture* grid = shader_mask(v, dst.w, dst.h, gw, gh, dst.w % gw ? 0 : dst.w / gw);
		if (grid) put_pic(ren, grid, &dst);
	}
}

SDL_Rect ui_image_rect(int screen, int w, int h, const char* mode) {
	SDL_Rect area = screens[screen].pic, dst;
	fit_rect_at(&area, w, h, mode, screens[screen].align, &dst);
	return dst;
}

void ui_fill(int screen, SDL_Rect r, SDL_Color c) {
	if (!inKey) key_layer(screen, r, c);
	RECORD(screen, OP_FILL) {
		o->r = r, o->col = c;
		return;
	}
	Screen* s = &screens[screen];
	r.x += s->rect.x;
	r.y += s->rect.y;
	SDL_Renderer* ren = views[s->view].ren;
	SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
	SDL_RenderFillRect(ren, &r);
}

static bool textures_from(SDL_Surface* s, SDL_Texture* out[2], int* w, int* h, bool smooth);
static int themeLight;
/* The menus' background (issue #112): the theme's colour with a fine pattern of dots over it */
static SDL_Texture* dotTex[2][2];
static int dotW[2], dotH[2], dotKey[2];
void ui_backdrop(int screen, SDL_Rect r) {
	ui_fill(screen, r, ui_accent_color(AC_BG));
	int sw = screens[screen].rect.w, sh = screens[screen].rect.h, t = themeLight ? 1 : 0;
	int step = SDL_max(3, (int) (ui_px(screen) * 0.9f + 0.5f)), key = step * 2 + t;
	if (!dotTex[t][0] || dotW[t] < sw || dotH[t] < sh || dotKey[t] != key) {
		if (dotTex[t][0]) ui_free_image(dotTex[t]);
		int w = SDL_max(sw, dotW[t]), h = SDL_max(sh, dotH[t]);
		SDL_Surface* srf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
		if (!srf) return;
		SDL_FillRect(srf, NULL, 0);
		Uint32 dot = themeLight ? SDL_MapRGBA(srf->format, 40, 44, 90, 26) : SDL_MapRGBA(srf->format, 255, 255, 255, 14);
		for (int y = step / 2; y < h; y += step)
			for (int x = step / 2; x < w; x += step) ((Uint32*) ((Uint8*) srf->pixels + y * srf->pitch))[x] = dot;
		int tw, th;
		textures_from(srf, dotTex[t], &tw, &th, false);
		dotW[t] = tw, dotH[t] = th, dotKey[t] = key;
	}
	if (dotTex[t][0]) {
		SDL_Rect a = { 0, 0, dotW[t], dotH[t] };
		bool keep = inKey;
		inKey = true; /* (not a layer of its own) */
		ui_image(screen, dotTex[t], dotW[t], dotH[t], "stretch", &a);
		inKey = keep;
		(void) r;
	}
}
void ui_backdrop_drop(void) {
	for (int t = 0; t < 2; ++t) {
		if (dotTex[t][0] || dotTex[t][1]) ui_free_image(dotTex[t]);
		dotW[t] = dotH[t] = 0;
	}
}

void ui_dim(int screen, Uint8 alpha) {
	ui_fill(screen, (SDL_Rect) { 0, 0, screens[screen].rect.w, screens[screen].rect.h }, (SDL_Color) { 0, 0, 0, alpha });
}

float ui_px(int screen) {
#ifdef __3DS__
	/* (240 lines a screen: the unit as it is, 1.25, or nothing fits) */
	return screens[screen].rect.h / 192.0f;
#else
	if (i18nCtr) return screens[screen].rect.h / 192.0f; /* (the 3DS's, tested on the desktop: HW-18) */
	if (stripMode && screen == 0) return stripPx;
	/* the game list on one display: on a part much taller than wide its sizes follow the
	 * width, so the header's buttons fit (GEN-19) */
	if (oneDisplay && face == UI_FACE_LIST && screen == ui_touch_screen())
		return SDL_max(2.0f, SDL_min(screens[screen].rect.h / 192.0f, screens[screen].rect.w / 160.0f));
	return SDL_max(2.0f, screens[screen].rect.h / 192.0f);
#endif
}

int ui_text_width(const char* s, int px) {
	int n = (int) strlen(s);
	return n ? n * 6 * px - px : 0;
}

void ui_text(int screen, int x, int y, int px, const char* str, SDL_Color c) {
	RECORD(screen, OP_TEXT) {
		o->a = x, o->b = y, o->c = px, o->col = c;
		snprintf(o->text, sizeof(o->text), "%s", str);
		return;
	}
	Screen* s = &screens[screen];
	x += s->rect.x;
	y += s->rect.y;
	SDL_Renderer* ren = views[s->view].ren;
	SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
	SDL_Rect rects[256];
	int n = 0;
	for (; *str; ++str, x += 6 * px) {
		const uint8_t* g = font_glyph(*str);
		for (int row = 0; row < 7; ++row) {
			for (int col = 0; col < 5; ++col) {
				if ((g[row] >> (4 - col)) & 1) {
					rects[n++] = (SDL_Rect) { x + col * px, y + row * px, px, px };
					if (n == 256) {
						SDL_RenderFillRects(ren, rects, n);
						n = 0;
					}
				}
			}
		}
	}
	if (n) SDL_RenderFillRects(ren, rects, n);
}

SDL_Surface* image_load(const char* path); /* image.c */
const char* image_why(const char* path); /* image.c */

SDL_Surface* image_load_mem(const unsigned char* data, size_t size); /* image.c */

static void text_cache_drop(void);
static bool textures_from(SDL_Surface* s, SDL_Texture* out[2], int* w, int* h, bool smooth) {
	out[0] = out[1] = NULL;
	if (!s) return false;
	*w = s->w;
	*h = s->h;
	for (int v = 0; v < nViews; ++v) {
		out[v] = SDL_CreateTextureFromSurface(views[v].ren, s);
#ifdef __3DS__
		if (!out[v]) {
			/* (its 12 MiB of linear memory full: the text cache's textures let go, made again as they're drawn, and
			 * once more; setup's example picture went missing, owner Dec 25, 2026: HW-18) */
			text_cache_drop();
			out[v] = SDL_CreateTextureFromSurface(views[v].ren, s);
		}
#endif
		if (out[v]) SDL_SetTextureBlendMode(out[v], SDL_BLENDMODE_BLEND);
		if (out[v] && smooth) SDL_SetTextureScaleMode(out[v], SDL_ScaleModeLinear);
	}
	SDL_FreeSurface(s);
	return true;
}

bool ui_load_image(const char* path, SDL_Texture* out[2], int* w, int* h, bool smooth) {
	return textures_from(image_load(path), out, w, h, smooth);
}

bool ui_load_surface(SDL_Surface* s, SDL_Texture* out[2], int* w, int* h, bool smooth) {
	return textures_from(s, out, w, h, smooth);
}

/* A brand picture shrunk to exactly h rows by averaging (rgba_resample), drawn at x, y pixel for pixel; the
 * width drawn. For the 3DS's small logos (HW-18), where the large picture squeezed by the GPU lost whole rows
 * and columns (owner, Dec 25, 2026). */
static struct { int id, h, w; SDL_Texture* t[2]; } exact[6];
static int exactHeld;
static void brand_exact_drop(void) {
	for (int i = 0; i < 6; ++i) ui_free_image(exact[i].t);
	exactHeld = 0;
}
int ui_brand_exact(int screen, int id, int x, int y, int h) {
	typeof(&exact[0]) cache = exact;
	static int next;
	if (h <= 0) return 0;
	int k = -1;
	for (int i = 0; i < 6; ++i)
		if (cache[i].t[0] && cache[i].id == id && cache[i].h == h) k = i;
	if (k < 0) {
		SDL_Surface* s = image_load_mem(brandImages[id].png, brandImages[id].size);
		SDL_Surface* c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0) : NULL;
		if (s) SDL_FreeSurface(s);
		if (!c) return 0;
		int w = SDL_max(1, (c->w * h + c->h / 2) / c->h);
		SDL_Surface* d = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
		if (!d) {
			SDL_FreeSurface(c);
			return 0;
		}
		rgba_resample(c->pixels, c->w, c->h, c->pitch, d->pixels, w, h, d->pitch);
		SDL_FreeSurface(c);
		k = next;
		next = (next + 1) % 6;
		if (cache[k].t[0] || cache[k].t[1]) ui_free_image(cache[k].t);
		int tw, th;
		textures_from(d, cache[k].t, &tw, &th, false);
		cache[k].id = id, cache[k].h = h, cache[k].w = w;
		exactHeld = 1;
	}
	ui_image(screen, cache[k].t, cache[k].w, h, "stretch", &(SDL_Rect) { x, y, cache[k].w, h });
	return cache[k].w;
}

/* Where the built-in images were put (the callers' own statics, which load them again once they're NULL) */
static SDL_Texture** brandHeld[48];
static int nBrandHeld;

/* Every picture only the menus draw let go, for a game to have their memory: made again as a menu next draws them. The
 * 3DS, whose 12 MiB of linear memory all pictures share (HW-18): what the menus and the question about the buttons had left
 * there took a level's backdrop's room, and its second screen stayed black. */
void ui_menu_pictures_drop(void) {
	for (int i = 0; i < nBrandHeld; ++i) ui_free_image(brandHeld[i]);
	nBrandHeld = 0;
	if (exactHeld) brand_exact_drop();
	ui_backdrop_drop();
}

bool ui_load_brand(int id, SDL_Texture* out[2], int* w, int* h) {
	int at = 0;
	while (at < nBrandHeld && brandHeld[at] != out) ++at;
	if (at == nBrandHeld && nBrandHeld < (int) SDL_arraysize(brandHeld)) brandHeld[nBrandHeld++] = out;
	SDL_Surface* s = image_load_mem(brandImages[id].png, brandImages[id].size);
#ifdef __3DS__
	/* (half size there, by averaging: the logo's 673 x 192 was a 1024 x 256 texture, a megabyte of the 12 MiB of
	 * linear memory a copy, and no 3DS screen draws it larger than half: HW-18) */
	if (s && s->w > 400) {
		SDL_Surface* c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0);
		SDL_Surface* d = c ? SDL_CreateRGBSurfaceWithFormat(0, (c->w + 1) / 2, (c->h + 1) / 2, 32, SDL_PIXELFORMAT_ABGR8888) : NULL;
		if (d) {
			rgba_resample(c->pixels, c->w, c->h, c->pitch, d->pixels, d->w, d->h, d->pitch);
			SDL_FreeSurface(s);
			s = d;
		}
		if (c) SDL_FreeSurface(c);
	}
#endif
	return textures_from(s, out, w, h, true);
}

SDL_Surface* ui_brand_surface(int id) {
	return image_load_mem(brandImages[id].png, brandImages[id].size);
}

/* An Android system property, "" when it isn't set. Off Android GBADS_PROPS stands in for them in tests:
 * "ro.product.model=GammaOS Next Lite;ro.soc.model=QCS6125". */
static void device_prop(const char* key, char out[128]) {
	out[0] = 0;
#ifdef __ANDROID__
	__system_property_get(key, out); /* (at most PROP_VALUE_MAX, 92) */
#else
	const char* p = getenv("GBADS_PROPS");
	size_t k = strlen(key);
	while (p && *p) {
		size_t n = strcspn(p, ";");
		if (n > k && !strncmp(p, key, k) && p[k] == '=') {
			snprintf(out, 128, "%.*s", (int) (n - k - 1), p + k + 1);
			return;
		}
		p += n + (p[n] == ';');
	}
#endif
}

static bool device_screens_match(int i) {
	return nScreens == 2 && same_res(screens[0].rect.w, screens[0].rect.h, knownDevices[i].tw, knownDevices[i].th) &&
	       same_res(screens[1].rect.w, screens[1].rect.h, knownDevices[i].bw, knownDevices[i].bh);
}

/* word is in s, in any case (the 3DS's SDL has no SDL_strcasestr) */
static bool has_word(const char* s, const char* word) {
	size_t n = strlen(word);
	for (; *s; ++s)
		if (!strncasecmp(s, word, n)) return true;
	return false;
}

/* one of the words is in the chip's names */
static bool device_chip_match(const char* words, const char* chip) {
	char w[32];
	int n;
	for (const char* p = words; sscanf(p, " %31s%n", w, &n) == 1; p += n)
		if (has_word(chip, w)) return true;
	return false;
}

/* The known device with these screens, and this chip where several share the screens; NULL when that
 * leaves none or more than one (no guessing: the Duo and the Duo Lite Plus differ in neither). */
static const char* device_by_hardware(const char* chip) {
	int found = -1, n = 0;
	for (int i = 0; i < (int) SDL_arraysize(knownDevices); ++i) {
		if (!device_screens_match(i)) continue;
		if (chip[0] && knownDevices[i].chip && !device_chip_match(knownDevices[i].chip, chip)) continue;
		found = i;
		++n;
	}
	return n == 1 ? knownDevices[found].name : NULL;
}

/* A known device's name for a model as its maker writes it, with or without the maker ("RG DS Plus") */
static const char* device_by_model(const char* model) {
	for (int i = 0; model[0] && i < (int) SDL_arraysize(knownDevices); ++i) {
		const char* full = knownDevices[i].name;
		const char* sp = strchr(full, ' ');
		if (!SDL_strcasecmp(model, full) || (sp && !SDL_strcasecmp(model, sp + 1))) return full;
	}
	return NULL;
}

/* Android's name for the device (HW-19). A system made for many devices (GammaOS) puts its own name where
 * the maker's model was: then the vendor partition's model, which it leaves alone, and then the screens and
 * the chip say which known device it is; failing those, the system's name without "Unknown". */
static const char* device_name_android(void) {
	static char name[270], logged[270];
	char maker[128], model[128], vendor[128], odm[128], soc[128], board[128], chip[260];
	device_prop("ro.product.manufacturer", maker);
	device_prop("ro.product.model", model);
	if (!model[0]) return NULL;
	bool noMaker = !maker[0] || !SDL_strcasecmp(maker, "unknown");
	const char* how = "Android's model";
	if (noMaker || has_word(model, "GammaOS") || has_word(model, "GSI")) {
		device_prop("ro.product.vendor.model", vendor);
		device_prop("ro.product.odm.model", odm);
		device_prop("ro.soc.model", soc);
		device_prop("ro.board.platform", board);
		snprintf(chip, sizeof(chip), "%s%s%s", soc, soc[0] && board[0] ? " " : "", board);
		const char* known;
		if ((known = device_by_model(vendor)) || (known = device_by_model(odm))) how = "the vendor's model";
		else if ((known = device_by_hardware(chip))) how = "its screens and chip";
		else how = "the system's name: device not known";
		snprintf(name, sizeof(name), "%s", known ? known : model);
		if (strcmp(name, logged))
			fprintf(stderr, "device: %s (by %s); model \"%s\", maker \"%s\", vendor \"%s\", odm \"%s\", chip \"%s\"\n", name, how, model, maker, vendor,
			        odm, chip);
	} else if (strncasecmp(model, maker, strlen(maker))) {
		snprintf(name, sizeof(name), "%s %s", maker, model);
		name[0] = (char) toupper((unsigned char) name[0]);
	} else {
		snprintf(name, sizeof(name), "%s", model);
	}
	snprintf(logged, sizeof(logged), "%s", name);
	return name;
}

/* The device's name, for first-time setup (GEN-18), bug reports and Map Buttons' comment: Android's (above);
 * the Linux device tree's model; else a dual-screen handheld known by its two screens (not on a desktop).
 * NULL: not known. */
const char* ui_device_name(void) {
	const char* android = device_name_android();
	if (android) return android;
#if defined(__linux__) && !defined(__ANDROID__)
	static char name[128];
	name[0] = 0;
	FILE* f = fopen("/proc/device-tree/model", "r");
	if (f) {
		size_t k = fread(name, 1, sizeof(name) - 1, f);
		name[k] = 0;
		name[strcspn(name, "\r\n")] = 0;
		fclose(f);
		if (name[0] && strchr(name, ' ')) return name;
	}
#endif
#if defined(__ANDROID__) || defined(__aarch64__) || defined(__arm__)
	return device_by_hardware("");
#else
	return NULL;
#endif
}

#ifndef __3DS__
/* HW-1: pads[p] is the RG DS Plus's own controls, which have a left stick only. The RG DS, with two, has the same
 * driver and mapping, with a right stick in it, so what the controller says doesn't tell them apart: the device's
 * name does, or its 1024x768 screens. A controller plugged into it counts as any other. */
static bool device_one_stick(int p) {
	static const char* const own[] = { "retrogame_joypad", "ANBERNIC-rk3568-keys" };
	const char* test = getenv("GBADS_PAD_NAME"); /* (tests: the virtual controller's name) */
	bool named = false, anyNamed = false;
	for (int i = 0; i < 8; ++i) {
		if (!pads[i]) continue;
		const char* nm = test ? test : SDL_JoystickName(SDL_GameControllerGetJoystick(pads[i]));
		for (size_t k = 0; nm && k < SDL_arraysize(own); ++k)
			if (strstr(nm, own[k])) anyNamed = true, named |= i == p;
	}
	static int plus = -1; /* (the device doesn't change) */
	if (plus < 0 && nScreens > 0) {
		const char* dev = ui_device_name();
		plus = dev && strstr(dev, "RG DS Plus");
		if (anyNamed)
			for (int i = 0; i < nScreens; ++i) plus |= same_res(screens[i].rect.w, screens[i].rect.h, 1024, 768);
		if (plus) fprintf(stderr, "controller: this device's own has one stick (RG DS Plus)\n");
	}
	/* (its own under another name, as a system can give it: the first one) */
	return plus > 0 && (anyNamed ? named : p == 0);
}
#endif

void ui_free_image(SDL_Texture* tex[2]) {
	for (int v = 0; v < 2; ++v) {
		if (tex[v]) SDL_DestroyTexture(tex[v]);
		tex[v] = NULL;
	}
}

static bool file_there(const char* p) {
	FILE* f = fopen(p, "rb");
	if (f) fclose(f);
	return f != NULL;
}

/* The ROM file's own CRC32: the game's logo is per file for the games where
 * romhacks share a code. Reading a whole ROM is slow (a list of fifty
 * Pokémon ROMs read them all, again at every return to the list), so it's
 * read only for a game whose logo is being shown (compute), kept for every
 * file (path, size, date) in <state_dir>/romcrc.cache, and a prefetch for
 * the others just waits until it's known. 0 if not known / not readable. */
uint32_t doCrc32(const void* buf, size_t size);
typedef struct { char path[600]; long long size, mtime; uint32_t crc; } FileCrc;
#define FILE_CRC_MAX 512
static FileCrc fileCrc[FILE_CRC_MAX];
static int nFileCrc;
static bool fileCrcLoaded;
static char fileCrcPath[1200];
static pthread_mutex_t fileCrcLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t fileCrcWake = PTHREAD_COND_INITIALIZER;
/* (fileCrcLock held for all of these) */
static void file_crc_load(const Config* c) {
	if (fileCrcLoaded) return;
	fileCrcLoaded = true;
	snprintf(fileCrcPath, sizeof(fileCrcPath), "%s/romcrc.cache", c->stateDir);
	FILE* f = fopen(fileCrcPath, "r");
	if (!f) return;
	char line[1400];
	while (nFileCrc < FILE_CRC_MAX && fgets(line, sizeof(line), f)) {
		FileCrc e;
		unsigned crc;
		int off = 0;
		if (sscanf(line, "%lld %lld %x %n", &e.size, &e.mtime, &crc, &off) < 3 || !off) continue;
		line[strcspn(line, "\r\n")] = 0;
		snprintf(e.path, sizeof(e.path), "%s", line + off);
		e.crc = crc;
		fileCrc[nFileCrc++] = e;
	}
	fclose(f);
}
static const FileCrc* file_crc_find(const char* rom, const struct stat* st) {
	for (int i = 0; i < nFileCrc; ++i)
		if (fileCrc[i].size == st->st_size && fileCrc[i].mtime == st->st_mtime && !strcmp(fileCrc[i].path, rom)) return &fileCrc[i];
	return NULL;
}
static bool fileCrcDirty;
static void file_crc_put(const char* rom, const struct stat* st, uint32_t crc) {
	FileCrc e = { .size = st->st_size, .mtime = st->st_mtime, .crc = crc };
	snprintf(e.path, sizeof(e.path), "%s", rom);
	int at = nFileCrc < FILE_CRC_MAX ? nFileCrc++ : 0; /* (full: the oldest slot) */
	for (int i = 0; i < nFileCrc; ++i)
		if (!strcmp(fileCrc[i].path, rom)) at = i; /* (the file changed: its entry again) */
	fileCrc[at] = e;
	if (crc) fileCrcDirty = true; /* (one that couldn't be read is remembered for this run only) */
}
/* The cache file, written with the lock NOT held: the list asks for checksums
 * on the main thread, and a write to a busy SD card must not hold it up. */
static pthread_mutex_t fileCrcWriteLock = PTHREAD_MUTEX_INITIALIZER;
static void file_crc_flush(void) {
	pthread_mutex_lock(&fileCrcWriteLock);
	pthread_mutex_lock(&fileCrcLock);
	char* text = NULL;
	char path[sizeof(fileCrcPath)];
	if (fileCrcDirty) {
		fileCrcDirty = false;
		snprintf(path, sizeof(path), "%s", fileCrcPath);
		size_t cap = (size_t) nFileCrc * 1400 + 16, len = 0;
		text = malloc(cap);
		for (int i = 0; text && i < nFileCrc; ++i)
			if (fileCrc[i].crc) len += (size_t) snprintf(text + len, cap - len, "%lld %lld %08X %s\n", fileCrc[i].size, fileCrc[i].mtime, fileCrc[i].crc, fileCrc[i].path);
		if (text) text[len] = 0;
	}
	pthread_mutex_unlock(&fileCrcLock);
	if (text) {
		FILE* f = fopen(path, "w");
		if (f) {
			fputs(text, f);
			fclose(f);
		}
		free(text);
	}
	pthread_mutex_unlock(&fileCrcWriteLock);
}

static uint32_t file_crc_read(const char* rom) {
	size_t n = 0;
	uint8_t* buf = emu_rom_read_all(rom, &n);
	uint32_t crc = buf ? doCrc32(buf, n) : 0;
	free(buf);
	return crc;
}

/* In the game list (ui_file_crc_async) a checksum that isn't known yet is
 * worked out on a thread of its own, the newest request first (the game under
 * the cursor), and the list reloads its logos when one is done. Reading a
 * 16 MB Pokemon ROM from the SD card on the main thread, as the first look at
 * each file used to, stopped the list for a good part of a second. */
#define FILE_CRC_QUEUE 64
static char fileCrcQueue[FILE_CRC_QUEUE][1200];
static int nFileCrcQueue;
static char fileCrcBusy[1200];
static bool fileCrcAsync, fileCrcThread;
static volatile unsigned fileCrcGen;

static void* file_crc_worker(void* arg) {
	(void) arg;
	trace_thread("gbads-filecrc");
#ifndef __wasi__
	setpriority(PRIO_PROCESS, (id_t) syscall(SYS_gettid), 10); /* (below the list, above the logo extraction's 19) */
#endif
	pthread_mutex_lock(&fileCrcLock);
	for (;;) {
		while (!nFileCrcQueue || !fileCrcAsync) pthread_cond_wait(&fileCrcWake, &fileCrcLock);
		char rom[1200];
		snprintf(rom, sizeof(rom), "%s", fileCrcQueue[--nFileCrcQueue]); /* (the newest) */
		snprintf(fileCrcBusy, sizeof(fileCrcBusy), "%s", rom);
		struct stat st;
		bool ok = stat(rom, &st) == 0 && !file_crc_find(rom, &st);
		pthread_mutex_unlock(&fileCrcLock);
		uint32_t crc = ok ? file_crc_read(rom) : 0;
		pthread_mutex_lock(&fileCrcLock);
		if (ok) file_crc_put(rom, &st, crc);
		fileCrcBusy[0] = 0;
		++fileCrcGen;
		pthread_mutex_unlock(&fileCrcLock);
		file_crc_flush();
		pthread_mutex_lock(&fileCrcLock);
	}
	return NULL;
}

void ui_file_crc_async(bool on) {
#ifndef __wasi__
	/* (not with GBADS_SYNC: the regression tests want it done there and then) */
	pthread_mutex_lock(&fileCrcLock);
	fileCrcAsync = on && !(getenv("GBADS_SYNC") && atoi(getenv("GBADS_SYNC")));
	if (fileCrcAsync) pthread_cond_signal(&fileCrcWake); /* (what was left waits while a game is played: no reads of the card behind it) */
	pthread_mutex_unlock(&fileCrcLock);
#else
	(void) on;
#endif
}

uint32_t ui_file_crc_generation(void) {
	return __atomic_load_n(&fileCrcGen, __ATOMIC_SEQ_CST);
}

bool ui_file_crc_pending(void) {
	pthread_mutex_lock(&fileCrcLock);
	bool p = nFileCrcQueue > 0 || fileCrcBusy[0];
	pthread_mutex_unlock(&fileCrcLock);
	return p;
}

/* 0 if it isn't known (compute false), or can't be read. *pending: it's being
 * worked out (the list asked for it: ask again when ui_file_crc_generation moves). */
static uint32_t rom_file_crc_ex(const Config* c, const char* rom, bool compute, bool* pending) {
	struct stat st;
	if (pending) *pending = false;
	if (!rom || !*rom || stat(rom, &st)) return 0;
	pthread_mutex_lock(&fileCrcLock);
	file_crc_load(c);
	const FileCrc* hit = file_crc_find(rom, &st);
	if (hit) {
		uint32_t crc = hit->crc;
		pthread_mutex_unlock(&fileCrcLock);
		return crc;
	}
	if (!compute) {
		pthread_mutex_unlock(&fileCrcLock);
		return 0;
	}
	if (fileCrcAsync) {
		bool queued = !strcmp(fileCrcBusy, rom);
		for (int i = 0; i < nFileCrcQueue && !queued; ++i) queued = !strcmp(fileCrcQueue[i], rom);
		if (!queued) {
			if (nFileCrcQueue == FILE_CRC_QUEUE) { /* (full: the oldest goes) */
				memmove(fileCrcQueue[0], fileCrcQueue[1], sizeof(fileCrcQueue[0]) * (FILE_CRC_QUEUE - 1));
				--nFileCrcQueue;
			}
			snprintf(fileCrcQueue[nFileCrcQueue++], sizeof(fileCrcQueue[0]), "%s", rom);
		} else {
			/* asked for again: the one under the cursor is first */
			for (int i = 0; i < nFileCrcQueue; ++i) {
				if (strcmp(fileCrcQueue[i], rom)) continue;
				char tmp[1200];
				snprintf(tmp, sizeof(tmp), "%s", fileCrcQueue[i]);
				memmove(fileCrcQueue[i], fileCrcQueue[i + 1], sizeof(fileCrcQueue[0]) * (nFileCrcQueue - i - 1));
				snprintf(fileCrcQueue[nFileCrcQueue - 1], sizeof(fileCrcQueue[0]), "%s", tmp);
				break;
			}
		}
		if (!fileCrcThread) {
			pthread_t t;
			fileCrcThread = pthread_create(&t, NULL, file_crc_worker, NULL) == 0;
			if (fileCrcThread) pthread_detach(t);
		}
		if (fileCrcThread) {
			pthread_cond_signal(&fileCrcWake);
			pthread_mutex_unlock(&fileCrcLock);
			if (pending) *pending = true;
			return 0;
		}
		/* (no thread: now, below) */
	}
	pthread_mutex_unlock(&fileCrcLock);
	uint32_t crc = file_crc_read(rom);
	pthread_mutex_lock(&fileCrcLock);
	if (crc) file_crc_put(rom, &st, crc);
	pthread_mutex_unlock(&fileCrcLock);
	file_crc_flush();
	return crc;
}
static uint32_t rom_file_crc(const Config* c, const char* rom, bool compute) {
	return rom_file_crc_ex(c, rom, compute, NULL);
}
uint32_t ui_file_crc(const Config* c, const char* rom, bool ask) {
	return rom_file_crc(c, rom, ask);
}

/* The logo this run has just made, as image_load would give it, from memory (NULL if it isn't the one kept: logo_fresh_copy). */
static SDL_Surface* fresh_surface(const char* path) {
	unsigned char* px;
	int w, h;
	if (!logo_fresh_copy(path, &px, &w, &h)) return NULL;
	SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
	if (s)
		for (int y = 0; y < h; ++y) memcpy((Uint8*) s->pixels + y * s->pitch, px + y * w * 4, (size_t) w * 4);
	free(px);
	return s;
}

/* An extracted logo's file loaded, or the one just made from memory: on the 3DS a read of the card can wait for seconds. */
static SDL_Surface* extracted_surface(const char* path) {
	SDL_Surface* s = fresh_surface(path);
	return s ? s : image_load(path);
}

/* A release's extracted logo already in logos/ that isn't like the release's (GEN-24): made
 * by a version from before that rule from a ROM GBA DS doesn't know (a translation's title
 * over the logo's layer: junk). Deleted, so it's made again (from a ROM it's like, or the
 * game's name shows). Each file looked at once a run. */
static void extracted_vet(const char* code, const char* path) {
	static char (*seen)[1200];
	static int nSeen, capSeen;
	for (int i = 0; i < nSeen; ++i) {
		if (!strcmp(seen[i], path)) return;
	}
	SDL_Surface* s = fresh_surface(path); /* (made in this run: looked at from memory) */
	if (!s && !file_there(path)) return;
	if (nSeen == capSeen) {
		int cap = capSeen ? capSeen * 2 : 32;
		char (*t)[1200] = realloc(seen, sizeof(*seen) * cap);
		if (!t) {
			if (s) SDL_FreeSurface(s);
			return;
		}
		seen = t, capSeen = cap;
	}
	snprintf(seen[nSeen++], sizeof(*seen), "%s", path);
	if (!s) s = image_load(path);
	SDL_Surface* c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ABGR8888, 0) : NULL; /* (R, G, B, A bytes) */
	if (s) SDL_FreeSurface(s);
	if (!c) return;
	uint8_t* rgba = malloc((size_t) c->w * c->h * 4);
	int dist = 0, like = -1;
	if (rgba) {
		for (int y = 0; y < c->h; ++y) memcpy(rgba + (size_t) y * c->w * 4, (uint8_t*) c->pixels + (size_t) y * c->pitch, (size_t) c->w * 4);
		like = logo_print_check(code, rgba, c->w, c->h, &dist);
	}
	if (like == 0) {
		fprintf(stderr, "logo: %s (%dx%d) isn't like the release's logo (print %d.%03d off; made from a ROM GBA DS "
		                "doesn't know): deleted, to be made again\n",
		        path, c->w, c->h, dist / 1000, dist % 1000);
		remove(path);
		logo_fresh_forget(path); /* (nor shown from memory: made again, as when it was read from the file) */
		seen[--nSeen][0] = 0; /* (looked at again once it's made again) */
	}
	free(rgba);
	SDL_FreeSurface(c);
}

/* The extracted logo's file (whether it exists yet or not): logo_cache_path's.
 * False when the ROM file's checksum (profile logoPerRom) isn't known yet and
 * isn't being asked for (compute): nothing to look for, or make, yet. */
static bool extracted_path_for(const Config* c, const char* rom, const char* code, uint32_t crc, char* path, size_t n,
                               bool compute) {
	const MapProfile* prof = profile_find(code);
	uint32_t fileCrc = 0;
	if (prof && prof->logoPerRom) {
		/* (the logo just made from this file: its name is known, and its checksum is a stat of the ROM, a wait on the card) */
		if (rom && logo_fresh_name(rom, path, n)) return true;
		bool pending;
		fileCrc = rom_file_crc_ex(c, rom, compute, &pending);
		if (!fileCrc && pending) { /* (the game list: the checksum's being worked out; no path yet) */
			path[0] = 0;
			return false;
		}
		if (!fileCrc && !compute) return false;
	}
	logo_cache_path(c->stateDir, code, crc, fileCrc, path, n);
#ifdef __3DS__
	if (!compute) return true; /* (the scan only asks where it is: each file's picture read, for every game, is the start-up's wait) */
#endif
	if (!fileCrc && !logo_mod_crc(code, crc)) extracted_vet(code, path);
	return true;
}
static void extracted_path(const Config* c, const char* rom, const char* code, uint32_t crc, char* path, size_t n) {
	extracted_path_for(c, rom, code, crc, path, n, true);
}

#ifdef GBADS_BENCH
/* The game's own logo made now, if it isn't yet (the test bench, before its timing). */
void ui_logo_prepare(const Config* c, const char* rom) {
	uint8_t h[0xB0];
	if (!emu_rom_header(rom, h, sizeof(h))) return;
	char code[5] = { (char) h[0xAC], (char) h[0xAD], (char) h[0xAE], (char) h[0xAF], 0 };
	char path[1200];
	snprintf(path, sizeof(path), "%s/logos", c->stateDir);
	mkdirs(path);
	extracted_path(c, rom, code, 0, path, sizeof(path)); /* (by its code: the bench's games have one) */
	struct stat st;
	if (stat(path, &st) == 0) return;
	Uint32 t0 = SDL_GetTicks();
	bool ok = logo_extract(rom, code, path);
	fprintf(stderr, "logo: %s %s in %u ms (before the bench's timing)\n", code, ok ? "made" : "not made", (unsigned) (SDL_GetTicks() - t0));
}
#endif

/* The player's own logo for the game: <asset_dir>/logos/<CODE>.png|.bmp|.jpg|.webp. */
static bool own_logo(const Config* c, const char* code, char* path, size_t n) {
#ifdef __3DS__
	static int folder; /* 1: there's no logos folder, so no file in it to look for (each is a wait on the SD card), 2: there is */
	if (!folder) {
		struct stat st;
		snprintf(path, n, "%s/logos", c->assetDir);
		folder = stat(path, &st) == 0 && S_ISDIR(st.st_mode) ? 2 : 1;
	}
	if (folder == 1) return false;
#endif
	const char* exts[] = { "png", "bmp", "jpg", "jpeg", "webp" };
	for (int i = 0; i < 5; ++i) {
		snprintf(path, n, "%s/logos/%.4s.%s", c->assetDir, code, exts[i]);
		if (file_there(path)) return true;
	}
	return false;
}

/* A name's title: lower case, cut at its first "(" or "[" (the type info:
 * region, revision, dump flags), spaces at its end dropped. */
static void title_key(const char* name, size_t len, char* out, size_t n) {
	size_t o = 0;
	for (size_t i = 0; i < len && name[i] && name[i] != '(' && name[i] != '[' && o + 1 < n; ++i)
		out[o++] = (char) SDL_tolower((unsigned char) name[i]);
	while (o > 0 && (out[o - 1] == ' ' || out[o - 1] == '_')) --o;
	out[o] = 0;
}

/* logo_folder's image files, listed once (and again when it changes). */
static struct {
	char dir[512];
	time_t mtime;
	char** names;
	int n;
} logoDir;

static void logo_dir_list(const char* dir) {
	struct stat st;
	if (stat(dir, &st) != 0) st.st_mtime = 0;
	if (logoDir.names && !strcmp(logoDir.dir, dir) && logoDir.mtime == st.st_mtime) return;
	for (int i = 0; i < logoDir.n; ++i) free(logoDir.names[i]);
	free(logoDir.names);
	logoDir.names = NULL, logoDir.n = 0;
	snprintf(logoDir.dir, sizeof(logoDir.dir), "%s", dir);
	logoDir.mtime = st.st_mtime;
	DIR* d = opendir(dir);
	if (!d) return;
	int cap = 0;
	struct dirent* e;
	while ((e = readdir(d))) {
		const char* dot = strrchr(e->d_name, '.');
		if (!dot || (strcasecmp(dot, ".png") && strcasecmp(dot, ".jpg") && strcasecmp(dot, ".jpeg") && strcasecmp(dot, ".webp"))) continue;
		if (logoDir.n == cap) {
			cap = cap ? cap * 2 : 256;
			char** nn = realloc(logoDir.names, sizeof(char*) * cap);
			if (!nn) break;
			logoDir.names = nn;
		}
		char* name = strdup(e->d_name);
		if (name) logoDir.names[logoDir.n++] = name;
	}
	closedir(d);
}

/* A scraped logo (GEN-11): in logo_folder, the image whose name is the ROM
 * file's, whatever type info either has: "Game Name (USA).png",
 * "Game Name.jpg" and "Game Name-marquee.png" all go with
 * "Game Name (USA) (Rev 1).gba". Best first: the ROM's whole name, then
 * the same title, then the title with -marquee / -wheel / -logo, then with
 * any other -suffix; PNG or WebP before JPG (they can be transparent); then by name. */
static bool scraped_logo(const Config* c, const char* rom, char* path, size_t n) {
	if (!c->logoFolder[0] || !rom || !rom[0]) return false;
	const char* base = strrchr(rom, '/');
	base = base ? base + 1 : rom;
	const char* rdot = strrchr(base, '.');
	size_t rlen = rdot && rdot != base ? (size_t) (rdot - base) : strlen(base);
	char rkey[512];
	title_key(base, rlen, rkey, sizeof(rkey));
	size_t klen = strlen(rkey);
	if (!klen) return false;
	logo_dir_list(c->logoFolder);
	int best = -1, bestScore = 1 << 30;
	for (int i = 0; i < logoDir.n; ++i) {
		const char* f = logoDir.names[i];
		const char* fdot = strrchr(f, '.');
		size_t flen = (size_t) (fdot - f);
		char fkey[512];
		title_key(f, flen, fkey, sizeof(fkey));
		int rank;
		if (flen == rlen && !strncasecmp(f, base, rlen)) rank = 0;
		else if (!strcmp(fkey, rkey)) rank = 1;
		else if (!strncmp(fkey, rkey, klen) && (fkey[klen] == '-' || fkey[klen] == '_' || fkey[klen] == '.')) {
			const char* tail = fkey + klen + 1;
			rank = !strcmp(tail, "marquee") || !strcmp(tail, "wheel") || !strcmp(tail, "logo") ? 2 : 3;
		} else continue;
		int score = rank * 2 + (strcasecmp(fdot, ".png") && strcasecmp(fdot, ".webp") ? 1 : 0); /* PNG and WebP can be transparent */
		if (score < bestScore || (score == bestScore && strcmp(f, logoDir.names[best]) < 0)) best = i, bestScore = score;
	}
	if (best < 0) return false;
	snprintf(path, n, "%s/%s", c->logoFolder, logoDir.names[best]);
	return true;
}

/* A pixel unlike the background: any alpha, or, in a JPEG (no alpha to cut
 * by), a colour away from its top-left corner's (JPEG noise allowed for). */
static bool drawn_px(const uint8_t* p, const uint8_t* bg) {
	if (!bg) return p[3] != 0;
	return abs(p[0] - bg[0]) > 24 || abs(p[1] - bg[1]) > 24 || abs(p[2] - bg[2]) > 24;
}

/* What's drawn, the rest cut away: a PNG's transparent padding, or a
 * JPEG's plain border (its background inside the logo's box stays). A PNG
 * with no transparency is kept whole: its background is the logo's. */
static SDL_Surface* trim_alpha(SDL_Surface* s, bool jpeg) {
	uint8_t corner[4];
	memcpy(corner, s->pixels, 4);
	const uint8_t* bg = jpeg ? corner : NULL;
	int x0 = s->w, y0 = s->h, x1 = -1, y1 = -1;
	for (int y = 0; y < s->h; ++y) {
		const uint8_t* row = (const uint8_t*) s->pixels + (size_t) y * s->pitch;
		for (int x = 0; x < s->w; ++x) {
			if (!drawn_px(row + x * 4, bg)) continue;
			if (x < x0) x0 = x;
			if (x > x1) x1 = x;
			if (y < y0) y0 = y;
			y1 = y;
		}
	}
	if (x1 < 0 || (x0 == 0 && y0 == 0 && x1 == s->w - 1 && y1 == s->h - 1)) return s;
	SDL_Surface* t = SDL_CreateRGBSurfaceWithFormat(0, x1 - x0 + 1, y1 - y0 + 1, 32, SDL_PIXELFORMAT_RGBA32);
	if (!t) return s;
	for (int y = 0; y < t->h; ++y)
		memcpy((uint8_t*) t->pixels + (size_t) y * t->pitch, (const uint8_t*) s->pixels + (size_t) (y0 + y) * s->pitch + (size_t) x0 * 4, (size_t) t->w * 4);
	SDL_FreeSurface(s);
	return t;
}

/* s resampled to w x h: each output pixel the average of the source pixels
 * it covers (weighted by alpha, so transparent edges don't darken), or the
 * nearest one when it's enlarged. RGBA32 in and out. */
SDL_Surface* ui_resample(const SDL_Surface* s, int w, int h) {
	SDL_Surface* o = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
	if (!o) return NULL;
	rgba_resample(s->pixels, s->w, s->h, s->pitch, o->pixels, w, h, o->pitch); /* (rgba.c) */
	return o;
}

/* What the last logo choice was, for bug reports (which file, or why a custom
 * one wasn't used), and for the log: each game's once, and again when it
 * changes. The game list asks for the games around the selection too, so the
 * notes alternate: the last 64 logged are remembered (by a hash), not only
 * the one before, or every move of the selection logged them all again. */
static char logoNote[1400];
static char logoBad[1200]; /* the last custom logo that couldn't be read */
static uint64_t logoLogged[64];
static unsigned logoLoggedNext;
static void logo_note(const char* fmt, ...) {
	char s[sizeof(logoNote)];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(s, sizeof(s), fmt, ap);
	va_end(ap);
	snprintf(logoNote, sizeof(logoNote), "%s", s);
	uint64_t h = 14695981039346656037ull; /* (FNV-1a) */
	for (const char* p = s; *p; ++p) h = (h ^ (unsigned char) *p) * 1099511628211ull;
	h |= 1; /* (never 0, the empty slot) */
	for (size_t i = 0; i < sizeof(logoLogged) / sizeof(logoLogged[0]); ++i)
		if (logoLogged[i] == h) return;
	logoLogged[logoLoggedNext++ % (sizeof(logoLogged) / sizeof(logoLogged[0]))] = h;
	fprintf(stderr, "logo: %s\n", s);
}

const char* ui_logo_note(void) {
	return logoNote[0] ? logoNote : "none yet";
}

/* The last scraped logo made, kept: making it means reading a big PNG. */
static struct {
	char src[1200];
	int refH, pixelate;
	SDL_Surface* s;
	int sub;
	bool provisional;
} scrapedCache;
static bool scrapedProvisional;

/* The player's own or a scraped logo sized as the game's own (GEN-11): as
 * tall as the extracted logo (refH GBA pixels; until that exists, within LOGO_BOX_W x LOGO_BOX_H),
 * never wider than the GBA screen. Pixelated: one pixel per GBA pixel (*sub
 * 1); otherwise LOGO_SUB pixels per GBA pixel, the same size on the screen. */
#define LOGO_BOX_W 224
#define LOGO_BOX_H 64
static SDL_Surface* sized_surface(const Config* c, const char* rom, const char* src, const char* code, uint32_t crc,
                                  int* sub) {
	char ref[1200];
	extracted_path(c, rom, code, crc, ref, sizeof(ref));
	int refH = 0;
	SDL_Surface* r = extracted_surface(ref);
	if (r) refH = r->h, SDL_FreeSurface(r);
	if (scrapedCache.s && !strcmp(scrapedCache.src, src) && scrapedCache.refH == refH && scrapedCache.pixelate == (c->customLogos == CL_PIXELATED)) {
		*sub = scrapedCache.sub;
		scrapedProvisional = scrapedCache.provisional;
		return SDL_DuplicateSurface(scrapedCache.s);
	}
	SDL_Surface* img = image_load(src);
	if (!img) {
		snprintf(logoBad, sizeof(logoBad), "%s", src);
		logo_note("%s can't be read: %s; the game's own logo instead", src, image_why(src));
		return NULL;
	}
	const char* ext = strrchr(src, '.');
	img = trim_alpha(img, ext && (!strcasecmp(ext, ".jpg") || !strcasecmp(ext, ".jpeg")));
	float gw, gh; /* the size in GBA pixels */
	if (refH > 0) {
		gh = (float) SDL_min(refH, GBA_H);
		gw = (float) img->w * gh / img->h;
		if (gw > GBA_W) gw = GBA_W, gh = (float) img->h * GBA_W / img->w;
	} else {
		float sc = SDL_min((float) LOGO_BOX_W / img->w, (float) LOGO_BOX_H / img->h);
		gw = img->w * sc, gh = img->h * sc;
	}
	int k = c->customLogos == CL_PIXELATED ? 1 : LOGO_SUB;
	int w = SDL_max(1, (int) lroundf(gw * k)), h = SDL_max(1, (int) lroundf(gh * k));
	SDL_Surface* o = ui_resample(img, w, h);
	SDL_FreeSurface(img);
	if (!o) return NULL;
	if (scrapedCache.s) SDL_FreeSurface(scrapedCache.s);
	snprintf(scrapedCache.src, sizeof(scrapedCache.src), "%s", src);
	scrapedCache.refH = refH, scrapedCache.pixelate = c->customLogos == CL_PIXELATED;
	scrapedCache.s = o, scrapedCache.sub = k, scrapedCache.provisional = refH <= 0;
	*sub = k;
	scrapedProvisional = refH <= 0;
	return SDL_DuplicateSurface(o);
}

/* A screen of two lines on every screen (a start-up that would otherwise look
 * like a hang); not in the regression tests (GBADS_SYNC). */
void ui_notice(const char* title, const char* line) {
	if (getenv("GBADS_SYNC") && atoi(getenv("GBADS_SYNC"))) return;
	ui_events(); /* (keeps the system from thinking the app has hung) */
	ui_clear();
	for (int scr = 0; scr < nScreens; ++scr) {
		SDL_Rect r = screens[scr].rect;
		float px = ui_px(scr);
		ui_backdrop(scr, (SDL_Rect) { 0, 0, r.w, r.h });
		ui_label(scr, r.w / 2, r.h / 2 - px * 6, px * 6, title, (SDL_Color) { 236, 236, 244, 255 });
		if (line && *line) ui_font_text(scr, TF_BODY, r.w / 2, r.h / 2 + px * 8, px * 4, line, (SDL_Color) { 140, 140, 172, 255 }, 0);
	}
	ui_present();
	ui_events();
}

/* A game about to start whose logo is its own file's (profile logoPerRom) needs the
 * ROM file's checksum, which is read once and kept (romcrc.cache). Left to the first
 * frames it froze the game for seconds (the whole file read and summed from the SD
 * card), so it's done here, with a screen saying so, before the game starts. */
void ui_game_prepare(const Config* c, const char* rom) {
	double tPrep = trace_ms();
	uint8_t h[EMU_HEADER_MAX];
	char code[5];
	if (!rom || !emu_rom_header(rom, h, sizeof(h)) || !emu_rom_code(h, sizeof(h), code)) return;
	const MapProfile* prof = profile_find(code);
	if (!prof || !prof->logoPerRom) return;
	/* what the first start of a ROM file has to do: sum the file (above), and
	 * extract its logo (a hidden copy of the game run to its title screen: seconds
	 * of CPU on the device, which, done beside the running game, froze it) */
	bool needCrc = !rom_file_crc(c, rom, false);
	char logoFile[1200] = "";
	bool needLogo = false;
	if (!needCrc && ui_logo_source(c, rom, code, 0, logoFile, sizeof(logoFile)) == LOGO_EXTRACTED) needLogo = !file_there(logoFile) && !logo_failed(logoFile);
	if (!needCrc && !needLogo) return;
	trace("game prepare: first start of this ROM file (checksum %s, logo %s)", needCrc ? "needed" : "known", needLogo ? "needed" : "there");
	ui_notice("Starting the game...", tr("Only the first time for each game"));
	if (needCrc) {
		fprintf(stderr, "initializing %s: reading the ROM for its checksum\n", rom);
		rom_file_crc(c, rom, true);
		if (ui_logo_source(c, rom, code, 0, logoFile, sizeof(logoFile)) == LOGO_EXTRACTED) needLogo = !file_there(logoFile) && !logo_failed(logoFile);
	}
	if (needLogo && logoFile[0]) {
		char dir[1200];
		snprintf(dir, sizeof(dir), "%s/logos", c->stateDir);
		mkdirs(dir);
		fprintf(stderr, "initializing %s: extracting its logo\n", rom);
		logo_extract(rom, code, logoFile);
	}
	trace_since("game prepare: first-time work done", tPrep);
}

/* <state_dir>/logos in `path`, made (once a run on the 3DS: each folder asked after is a wait on the SD card). */
static void logos_dir(const Config* c, char* path, size_t n) {
	snprintf(path, n, "%s/logos", c->stateDir);
#ifdef __3DS__
	static bool made;
	if (made) return;
	made = true;
#endif
	mkdirs(path);
}

void ui_logo_queue(const Config* c, const char* rom, const char* code, uint32_t crc) {
	char path[1200];
	logos_dir(c, path, sizeof(path));
	if (!extracted_path_for(c, rom, code, crc, path, sizeof(path), false)) return; /* (its checksum isn't known yet) */
	if (!file_there(path)) logo_request(rom, code, logo_mod_crc(code, crc), path);
}

bool ui_logo_provisional(void) {
	return scrapedProvisional;
}

/* The logo's source: the player's own file or a scraped one (path set), or
 * the extracted one (path its file, which may not exist yet). */
int ui_logo_source(const Config* c, const char* rom, const char* code, uint32_t crc, char* path, size_t n) {
	if (c->customLogos != CL_OFF) {
		/* (one that couldn't be read keeps saying so: sized_surface falls back) */
		if (own_logo(c, code, path, n)) {
			if (strcmp(path, logoBad)) logo_note("own %s", path);
			return LOGO_OWN;
		}
		if (scraped_logo(c, rom, path, n)) {
			if (strcmp(path, logoBad)) logo_note("scraped %s", path);
			return LOGO_SCRAPED;
		}
	}
	if (c->customLogos == CL_OFF) logo_note("the game's own (custom_logos = off)");
	else if (c->logoFolder[0]) {
		struct stat st;
		const char* base = rom ? strrchr(rom, '/') : NULL;
		if (stat(c->logoFolder, &st) != 0 || !S_ISDIR(st.st_mode))
			logo_note("the game's own: logo_folder %s isn't a folder", c->logoFolder);
		else
			logo_note("the game's own: nothing in %s (%d images) named after %s, and no logos/%.4s.png", c->logoFolder,
			          logoDir.n, base ? base + 1 : rom ? rom : "?", code);
	} else logo_note("the game's own (no logos/%.4s.png, logo_folder not set)", code);
	extracted_path(c, rom, code, crc, path, n);
	return LOGO_EXTRACTED;
}

bool ui_logo_custom(const Config* c, const char* rom, const char* code) {
	char path[1200];
	return own_logo(c, code, path, sizeof(path)) || scraped_logo(c, rom, path, sizeof(path));
}

SDL_Surface* ui_logo_surface(const Config* c, const char* rom, const char* code, uint32_t crc, bool* pixelArt,
                             int* sub) {
	char path[1200];
	int one;
	if (!sub) sub = &one;
	*sub = 1;
	scrapedProvisional = false;
	if (ui_logo_source(c, rom, code, crc, path, sizeof(path)) != LOGO_EXTRACTED) {
		/* the player's own or a scraped logo, as tall as the extracted one (GEN-11) */
		SDL_Surface* s = sized_surface(c, rom, path, code, crc, sub);
		if (s) {
			*pixelArt = *sub == 1;
			return s;
		}
		extracted_path(c, rom, code, crc, path, sizeof(path));
	}
	*pixelArt = true;
	SDL_Surface* s = extracted_surface(path);
	if (!s && logo_mod_crc(code, crc)) {
		/* a known mod's own not made yet: the release's meanwhile (GEN-20) */
		extracted_path(c, rom, code, 0, path, sizeof(path));
		s = image_load(path);
	}
	return s;
}

bool ui_load_logo(const Config* c, const char* rom, const char* code, uint32_t crc, SDL_Texture* tex[2], int* w,
                  int* h, bool* pixelArt) {
	char path[1200];
	scrapedProvisional = false;
	logos_dir(c, path, sizeof(path));
	char ext[1200];
	extracted_path(c, rom, code, crc, ext, sizeof(ext));
	uint32_t mod = logo_mod_crc(code, crc);
	if (!ext[0]) { /* (its ROM's checksum is still being worked out: asked again when it's known) */
		*pixelArt = true;
		return false;
	}
	/* the player's own logo, else a scraped one: sized from the extracted
	 * one (made if missing) */
	if (ui_logo_source(c, rom, code, crc, path, sizeof(path)) != LOGO_EXTRACTED) {
		int sub = 1;
		SDL_Surface* s = sized_surface(c, rom, path, code, crc, &sub);
		if (s) {
			if (scrapedProvisional && rom) logo_request(rom, code, mod, ext);
			*pixelArt = sub == 1;
			return textures_from(s, tex, w, h, sub > 1);
		}
	}
	/* otherwise the one extracted from the game's own title screen */
	*pixelArt = true;
	if (textures_from(extracted_surface(ext), tex, w, h, false)) return true;
	if (rom) logo_request(rom, code, mod, ext);
	if (!mod) return false;
	/* a known mod's own not made yet: the release's meanwhile (GEN-20) */
	extracted_path(c, rom, code, 0, ext, sizeof(ext));
	return ui_load_image(ext, tex, w, h, false);
}

void ui_screenshot(const char* path) {
#ifdef __ANDROID__
	android_second_restore();
#endif
	View* v = &views[0];
	int w, h;
	SDL_GetRendererOutputSize(v->ren, &w, &h);
	SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
	if (!s) {
		fprintf(stderr, "screenshot failed: %s\n", SDL_GetError());
		return;
	}
	if (SDL_RenderReadPixels(v->ren, NULL, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch) == 0) {
		SDL_SaveBMP(s, path);
		fprintf(stderr, "screenshot %dx%d -> %s\n", w, h, path);
	} else {
		fprintf(stderr, "screenshot failed: %s\n", SDL_GetError());
	}
	SDL_FreeSurface(s);
}

/* stb_image_write is compiled in logo.c */
int stbi_write_png(char const* filename, int w, int h, int comp, const void* data, int stride_in_bytes);

bool ui_screenshot_stacked(const char* pngPath) {
	int W = 0, H = 0;
	for (int i = 0; i < nScreens; ++i) {
		W = SDL_max(W, screens[i].rect.w);
		H += screens[i].rect.h;
	}
	if (!W || !H) return false;
	unsigned char* img = calloc((size_t) W * H, 4);
	if (!img) return false;
	bool ok = true;
	int y = 0;
	for (int i = 0; i < nScreens && ok; ++i) {
		SDL_Rect r = screens[i].rect;
		/* ABGR8888 is R, G, B, A in memory: what the PNG writer wants */
		unsigned char* dst = img + (size_t) y * W * 4 + (size_t) (W - r.w) / 2 * 4;
#if UI_RETAINED
		if (views[screens[i].view].retained) {
			/* drawn now (otherwise at ui_present), read back while it's drawn */
			swReadDst = dst, swReadRect = r, swReadPitch = W * 4, swReadOk = false;
			sw_render(screens[i].view);
			ok = swReadOk;
			swReadDst = NULL;
			y += r.h;
			continue;
		}
#endif
		ok = SDL_RenderReadPixels(views[screens[i].view].ren, &r, SDL_PIXELFORMAT_ABGR8888, dst, W * 4) == 0;
		y += r.h;
	}
	for (size_t p = 0; ok && p < (size_t) W * H; ++p) img[p * 4 + 3] = 255;
	if (ok) ok = stbi_write_png(pngPath, W, H, 4, img, W * 4) != 0;
	fprintf(stderr, "screenshot %dx%d -> %s: %s\n", W, H, pngPath, ok ? "ok" : SDL_GetError());
	free(img);
	return ok;
}

void ui_osd(const char* fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(osdText, sizeof(osdText), tr(fmt), ap);
	va_end(ap);
	osdUntil = ticks + 120;
}

int ui_fit_cap(int font, float cap, int maxW, const char* text) {
	int c = (int) cap, least = (int) (cap * 3 / 5);
	while (c > least && ui_font_width(font, c, text) > maxW) --c;
	return c;
}

const char* const ui_icon_gear[] = {
	"......XXXX......", "......XXXX......", "..XX.XXXXXX.XX..", "..XXXXXXXXXXXX..", "...XXXXXXXXXX...",
	"..XXXX....XXXX..", "XXXXX......XXXXX", "XXXXX......XXXXX", "XXXXX......XXXXX", "XXXXX......XXXXX",
	"..XXXX....XXXX..", "...XXXXXXXXXX...", "..XXXXXXXXXXXX..", "..XX.XXXXXX.XX..", "......XXXX......",
	"......XXXX......", NULL,
};
void ui_art(int screen, const char* const* art, int x0, int y0, int px, SDL_Color c) {
	for (int y = 0; art[y]; ++y)
		for (int x = 0; art[y][x]; ++x) {
			int from = x;
			while (art[y][x] == 'X') ++x;
			if (x > from) ui_fill(screen, (SDL_Rect) { x0 + from * px, y0 + y * px, (x - from) * px, px }, c);
			if (!art[y][x]) break;
		}
}

void ui_fit_text(char* out, size_t size, int font, int capPx, const char* s, int maxW) {
	snprintf(out, size, "%s", s);
	if (ui_font_width(font, capPx, out) <= maxW) return;
	size_t n = strlen(out);
	while (n > 0) {
		do --n; while (n > 0 && ((unsigned char) out[n] & 0xC0) == 0x80); /* whole UTF-8 characters */
		snprintf(out, size, "%.*s...", (int) n, s);
		if (ui_font_width(font, capPx, out) <= maxW) return;
	}
}

bool ui_released(Uint32* since, Uint32 now) {
	for (int b = 0; b < B_COUNT; ++b)
		if (btnNow[b]) return *since = 0, false;
	if (!*since) *since = now;
	return now - *since > 150;
}

void ui_upper(const char* s, char* out, size_t n) {
	size_t o = 0;
	while (*s && o + 1 < n) {
		unsigned char c = (unsigned char) s[0], d = (unsigned char) s[1];
		if (c == 0xC3 && d >= 0xA0 && d <= 0xBE && d != 0xB7) { /* U+00E0-U+00FE: the capital is 32 below */
			if (o + 2 >= n) break;
			out[o++] = (char) c, out[o++] = (char) (d - 0x20), s += 2;
		} else {
			out[o++] = (char) toupper(c), ++s;
		}
	}
	if (((unsigned char) *s & 0xC0) == 0x80) { /* (cut short inside a character: without it) */
		while (o > 0 && ((unsigned char) out[o - 1] & 0xC0) == 0x80) --o;
		if (o > 0) --o;
	}
	out[o] = 0;
}

void ui_date(const struct tm* t, bool year, char* out, size_t n) {
	static const char* const mon[12] = { N_("Jan"), N_("Feb"), N_("Mar"), N_("Apr"), N_("May"), N_("Jun"),
	                                     N_("Jul"), N_("Aug"), N_("Sep"), N_("Oct"), N_("Nov"), N_("Dec") };
	if (year) snprintf(out, n, trc("date", "%s %d, %d"), tr(mon[t->tm_mon]), t->tm_mday, t->tm_year + 1900);
	else snprintf(out, n, trc("date", "%s %d"), tr(mon[t->tm_mon]), t->tm_mday);
}

void ui_clock(const struct tm* t, char* out, size_t n) {
	if (!strcmp(trc("clock", "12-hour"), "24-hour")) snprintf(out, n, "%d:%02d", t->tm_hour, t->tm_min);
	else snprintf(out, n, trc("clock", "%d:%02d %s"), (t->tm_hour + 11) % 12 + 1, t->tm_min, t->tm_hour < 12 ? tr("AM") : tr("PM"));
}

void ui_osd_long(const char* fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(osdText, sizeof(osdText), tr(fmt), ap);
	va_end(ap);
	osdUntil = ticks + 300;
}

const char* ui_osd_text(void) {
	return ticks < osdUntil ? osdText : NULL;
}

/* ------------------------------------------------------------ rounded boxes, Futura labels */

#define DISC 64
static SDL_Texture* discTex[2]; /* white anti-aliased disc, per view */

static void disc_drop(void) {
	for (int v = 0; v < 2; ++v) {
		if (discTex[v]) SDL_DestroyTexture(discTex[v]);
		discTex[v] = NULL;
	}
}

static SDL_Texture* disc_texture(int view) {
	if (discTex[view]) return discTex[view];
	SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, DISC, DISC, 32, SDL_PIXELFORMAT_RGBA32);
	if (!s) return NULL;
	for (int y = 0; y < DISC; ++y) {
		for (int x = 0; x < DISC; ++x) {
			/* 4x4 supersampled coverage */
			int in = 0;
			for (int sy = 0; sy < 4; ++sy) {
				for (int sx = 0; sx < 4; ++sx) {
					float dx = x + (sx + 0.5f) / 4 - DISC / 2.0f, dy = y + (sy + 0.5f) / 4 - DISC / 2.0f;
					in += dx * dx + dy * dy <= (DISC / 2.0f) * (DISC / 2.0f);
				}
			}
			((Uint32*) s->pixels)[y * (s->pitch / 4) + x] = SDL_MapRGBA(s->format, 255, 255, 255, (Uint8) (in * 255 / 16));
		}
	}
	discTex[view] = SDL_CreateTextureFromSurface(views[view].ren, s);
	SDL_FreeSurface(s);
	if (discTex[view]) {
		SDL_SetTextureBlendMode(discTex[view], SDL_BLENDMODE_BLEND);
		SDL_SetTextureScaleMode(discTex[view], SDL_ScaleModeLinear);
	}
	return discTex[view];
}

/* HW-18: a rounded rectangle on whole pixels (the New 3DS: the disc texture's corners, scaled down to a few
 * pixels, came out blurred): each corner row inset by a whole number of pixels, no blending. rows: how many of
 * r's rows (from the top) to draw, the corners keeping the full radius (fill_round_top's strip). */
static void fill_round_px(int screen, SDL_Rect r, SDL_Color c, int radius, int rows, bool bottom) {
	int zone = SDL_min(radius, r.h / 2);
	for (int i = 0; i < SDL_min(zone, rows); ++i) {
		float dy = radius - i - 0.5f;
		int in = (int) (radius - sqrtf(SDL_max(0.0f, radius * radius - dy * dy)) + 0.5f);
		ui_fill(screen, (SDL_Rect) { r.x + in, r.y + i, r.w - 2 * in, 1 }, c);
		if (bottom) ui_fill(screen, (SDL_Rect) { r.x + in, r.y + r.h - 1 - i, r.w - 2 * in, 1 }, c);
	}
	int mid = (bottom ? r.h - 2 * zone : SDL_min(rows, r.h) - zone);
	if (mid > 0) ui_fill(screen, (SDL_Rect) { r.x, r.y + zone, r.w, mid }, c);
}

void ui_fill_round(int screen, SDL_Rect r, SDL_Color c, int radius) {
	if (!inKey) key_layer(screen, r, c);
	RECORD(screen, OP_ROUND) {
		o->r = r, o->col = c, o->a = radius;
		return;
	}
	radius = SDL_min(radius, SDL_min(r.w, r.h) / 2);
	if (radius <= 0) {
		ui_fill(screen, r, c);
		return;
	}
	if (i18nCtr) {
		fill_round_px(screen, r, c, radius, r.h, true);
		return;
	}
	/* the middle as three non-overlapping rects (so translucent fills stay even) */
	ui_fill(screen, (SDL_Rect) { r.x + radius, r.y, r.w - 2 * radius, r.h }, c);
	ui_fill(screen, (SDL_Rect) { r.x, r.y + radius, radius, r.h - 2 * radius }, c);
	ui_fill(screen, (SDL_Rect) { r.x + r.w - radius, r.y + radius, radius, r.h - 2 * radius }, c);
	Screen* s = &screens[screen];
	SDL_Texture* t = disc_texture(s->view);
	if (!t) return;
	SDL_SetTextureColorMod(t, c.r, c.g, c.b);
	SDL_SetTextureAlphaMod(t, c.a);
	int h = DISC / 2;
	SDL_Rect src[4] = { { 0, 0, h, h }, { h, 0, h, h }, { 0, h, h, h }, { h, h, h, h } };
	int ox = s->rect.x + r.x, oy = s->rect.y + r.y;
	SDL_Rect dst[4] = { { ox, oy, radius, radius }, { ox + r.w - radius, oy, radius, radius },
		                { ox, oy + r.h - radius, radius, radius }, { ox + r.w - radius, oy + r.h - radius, radius, radius } };
	for (int i = 0; i < 4; ++i) SDL_RenderCopy(views[s->view].ren, t, &src[i], &dst[i]);
}

/* The top r.h rows of a rounded rectangle whose corners have the full radius
 * even where r.h is less than twice it (ui_fill_round would shrink the radius
 * to fit: a short strip's corners came out nearly square). The bottom is
 * left square, for a strip that is laid over a body drawn rounded already. */
static void fill_round_top(int screen, SDL_Rect r, SDL_Color c, int radius) {
	RECORD(screen, OP_ROUND_TOP) {
		o->r = r, o->col = c, o->a = radius;
		return;
	}
	radius = SDL_min(radius, r.w / 2);
	if (radius <= 0 || r.h <= 0) {
		ui_fill(screen, r, c);
		return;
	}
	if (i18nCtr) { /* (HW-18) */
		fill_round_px(screen, (SDL_Rect) { r.x, r.y, r.w, SDL_max(r.h, radius * 2) }, c, radius, r.h, false);
		return;
	}
	int zone = SDL_min(r.h, radius); /* the rows that have a corner in them */
	ui_fill(screen, (SDL_Rect) { r.x + radius, r.y, r.w - 2 * radius, r.h }, c);
	if (r.h > radius) {
		ui_fill(screen, (SDL_Rect) { r.x, r.y + radius, radius, r.h - radius }, c);
		ui_fill(screen, (SDL_Rect) { r.x + r.w - radius, r.y + radius, radius, r.h - radius }, c);
	}
	Screen* s = &screens[screen];
	SDL_Texture* t = disc_texture(s->view);
	if (!t) return;
	SDL_SetTextureColorMod(t, c.r, c.g, c.b);
	SDL_SetTextureAlphaMod(t, c.a);
	int h = DISC / 2, sh = SDL_max(1, h * zone / radius);
	SDL_Rect src[2] = { { 0, 0, h, sh }, { h, 0, h, sh } };
	int ox = s->rect.x + r.x, oy = s->rect.y + r.y;
	SDL_Rect dst[2] = { { ox, oy, radius, zone }, { ox + r.w - radius, oy, radius, zone } };
	for (int i = 0; i < 2; ++i) SDL_RenderCopy(views[s->view].ren, t, &src[i], &dst[i]);
}


/* ---------------------------------------------------------- keys and the theme
 * The menus' buttons look like a GBA's: a raised key with an edge under it.
 * Dark (the default): dark grey keys with a light rim and a heavy dark edge.
 * Light: the web player's pale grey keys. Text on a plain key in the light
 * theme is drawn in dark ink: ui_key notes where the keys are, and
 * ui_font_text turns light colours inside one into ink. */
static int accentIdx;
static SDL_Color accentSet[AC_COUNT];
static bool accentValid;

/* Purple is the original look; the other colours are its colours turned to
 * another hue, then darkened where needed so white text and the highlight read
 * on what's selected (and a little deeper still in the light theme, whose keys
 * are pale). The highlight is a pale tint of the hue (a light purple on purple). */
static const SDL_Color accBase[AC_COUNT] = {
	[AC_BG] = { 14, 14, 26, 255 }, [AC_HEADER] = { 30, 26, 52, 255 }, [AC_ROW] = { 22, 22, 38, 255 },
	[AC_BTN] = { 34, 30, 58, 240 }, [AC_BTN_SEL] = { 92, 52, 140, 250 }, [AC_EDGE] = { 150, 120, 210, 255 },
	[AC_HI] = { 232, 200, 120, 255 }, [AC_HI_INK] = { 122, 82, 0, 255 },
	[AC_SEL_MID] = { 102, 55, 153, 255 }, [AC_LIT_MID] = { 168, 145, 227, 255 },
	[AC_SEL_HI] = { 118, 66, 172, 255 }, [AC_SEL_LO] = { 90, 47, 138, 255 }, [AC_SEL_EDGE] = { 44, 22, 80, 255 },
	[AC_SEL_BORDER] = { 20, 0, 40, 255 }, [AC_SEL_RING] = { 169, 139, 224, 255 },
	[AC_LIT_BORDER] = { 60, 40, 110, 255 }, [AC_LIT_HI] = { 188, 166, 240, 255 }, [AC_LIT_LO] = { 154, 130, 216, 255 },
	[AC_LIT_EDGE] = { 75, 58, 130, 255 },
};
static const struct { const char* id; float hue; } accents[ACCENT_COUNT] = {
	{ "purple", 268 }, { "blue", 215 }, { "teal", 175 }, { "green", 135 }, { "red", 352 }, { "orange", 24 }, { "pink", 322 },
};

static void rgb_to_hsl(SDL_Color c, float* h, float* s, float* l) {
	float r = c.r / 255.f, g = c.g / 255.f, b = c.b / 255.f;
	float mx = SDL_max(r, SDL_max(g, b)), mn = SDL_min(r, SDL_min(g, b)), d = mx - mn;
	*l = (mx + mn) / 2;
	*s = d == 0 ? 0 : d / (1 - SDL_fabsf(2 * *l - 1));
	if (d == 0) *h = 0;
	else if (mx == r) *h = 60 * fmodf((g - b) / d + 6, 6);
	else if (mx == g) *h = 60 * ((b - r) / d + 2);
	else *h = 60 * ((r - g) / d + 4);
}
static SDL_Color hsl_to_rgb(float h, float s, float l, int a) {
	float c = (1 - SDL_fabsf(2 * l - 1)) * s, hp = fmodf(h + 720, 360) / 60, x = c * (1 - SDL_fabsf(fmodf(hp, 2) - 1)), r = 0, g = 0, b = 0;
	if (hp < 1) r = c, g = x; else if (hp < 2) r = x, g = c; else if (hp < 3) g = c, b = x;
	else if (hp < 4) g = x, b = c; else if (hp < 5) r = x, b = c; else r = c, b = x;
	float m = l - c / 2;
	return (SDL_Color) { (Uint8) SDL_clamp((int) ((r + m) * 255 + .5f), 0, 255), (Uint8) SDL_clamp((int) ((g + m) * 255 + .5f), 0, 255),
	                     (Uint8) SDL_clamp((int) ((b + m) * 255 + .5f), 0, 255), (Uint8) a };
}
static float rel_lum(SDL_Color c) {
	float v[3] = { c.r / 255.f, c.g / 255.f, c.b / 255.f };
	for (int i = 0; i < 3; ++i) v[i] = v[i] <= 0.03928f ? v[i] / 12.92f : powf((v[i] + 0.055f) / 1.055f, 2.4f);
	return 0.2126f * v[0] + 0.7152f * v[1] + 0.0722f * v[2];
}
static float contrast(SDL_Color a, SDL_Color b) {
	float la = rel_lum(a), lb = rel_lum(b);
	return (SDL_max(la, lb) + 0.05f) / (SDL_min(la, lb) + 0.05f);
}
/* a colour turned to a hue (shift degrees) with its lightness scaled */
static SDL_Color accent_turn(SDL_Color c, float shift, float lScale) {
	float h, s, l;
	rgb_to_hsl(c, &h, &s, &l);
	return hsl_to_rgb(h + shift, s, SDL_min(1.f, l * lScale), c.a);
}

static void accent_build(void) {
	float shift = accents[accentIdx].hue - accents[0].hue;
	/* the selected key's family: a lightness scale small enough for white text and the highlight to read on its body */
	float f = themeLight ? 0.92f : 1.f;
	SDL_Color hi, hiInk;
	hi = hsl_to_rgb(accents[accentIdx].hue, 0.85f, 0.80f, 255);
	hiInk = hsl_to_rgb(accents[accentIdx].hue, 0.80f, 0.24f, 255);
	SDL_Color white = { 255, 255, 255, 255 };
	for (;;) {
		SDL_Color body = accent_turn(accBase[AC_SEL_LO], shift, f);
		if ((contrast(white, body) >= 6.f && contrast(hi, body) >= 4.8f) || f < 0.4f) break;
		f *= 0.96f;
	}
	for (int i = 0; i < AC_COUNT; ++i) {
		bool sel = i == AC_BTN_SEL || i == AC_SEL_MID || i == AC_SEL_HI || i == AC_SEL_LO || i == AC_SEL_EDGE || i == AC_SEL_BORDER || i == AC_SEL_RING;
		accentSet[i] = !accentIdx && !themeLight ? accBase[i] : accent_turn(accBase[i], shift, sel ? f : 1.f);
	}
	accentSet[AC_HI] = hi;
	accentSet[AC_HI_INK] = hiInk;
	if (themeLight) {
		/* the light theme's backgrounds (issue #112): a pale tint of the accent, the bars a shade lighter */
		float hue = accents[accentIdx].hue;
		accentSet[AC_BG] = hsl_to_rgb(hue, 0.32f, 0.93f, 255);
		accentSet[AC_HEADER] = hsl_to_rgb(hue, 0.36f, 0.965f, 255);
		accentSet[AC_ROW] = hsl_to_rgb(hue, 0.30f, 0.88f, 255);
		accentSet[AC_EDGE] = hsl_to_rgb(hue, 0.30f, 0.78f, 255);
	}
	accentValid = true;
}
void ui_accent(const char* id) {
	int n = 0;
	for (int i = 0; id && i < ACCENT_COUNT; ++i) if (!strcmp(id, accents[i].id)) n = i;
	accentIdx = n;
	accentValid = false;
}
SDL_Color ui_accent_color(int role) {
	if (!accentValid) accent_build();
	return accentSet[SDL_clamp(role, 0, AC_COUNT - 1)];
}
void ui_theme(int light) {
	themeLight = light != 0;
	accentValid = false;
}
bool ui_theme_light(void) {
	return themeLight;
}
static SDL_Color mix_white(SDL_Color c, int pct) {
	return (SDL_Color) { (Uint8) (c.r + (255 - c.r) * pct / 100), (Uint8) (c.g + (255 - c.g) * pct / 100), (Uint8) (c.b + (255 - c.b) * pct / 100), c.a };
}
SDL_Color ui_key_ink(void) {
	return themeLight ? (SDL_Color) { 69, 71, 90, 255 } : (SDL_Color) { 238, 240, 255, 255 };
}
/* The selected key is drawn as the other theme's plain key (issue #112: a light key on the
 * dark theme, a dark one on the light theme), with the accent's ring round it */
static bool key_light(int state) {
	return state == KEY_SEL ? !themeLight : state == KEY_PLAIN || state == KEY_CHOSEN ? themeLight : false;
}
/* a button prompt's disc or pill: white on the dark theme; the selected key's colour on the light one
 * (its letter white: a white disc vanished on the light backgrounds) */
SDL_Color ui_prompt_color(void) {
	return themeLight ? ui_key_mid(KEY_SEL) : (SDL_Color) { 236, 236, 244, 255 };
}
SDL_Color ui_prompt_ink(void) {
	return themeLight ? (SDL_Color) { 255, 255, 255, 255 } : (SDL_Color) { 20, 16, 36, 255 };
}
SDL_Color ui_sel_ink(void) {
	return themeLight ? (SDL_Color) { 238, 240, 255, 255 } : (SDL_Color) { 69, 71, 90, 255 };
}
SDL_Color ui_key_mid(int state) {
	if (state == KEY_LIT) return ui_accent_color(AC_LIT_MID);
	if (state == KEY_SEL && themeLight) return mix_white(ui_accent_color(AC_SEL_MID), 18);
	return key_light(state) ? (SDL_Color) { 205, 206, 212, 255 } : (SDL_Color) { 53, 54, 62, 255 };
}

/* What was drawn this frame that decides how text on it is coloured, in drawing
 * order: plain keys (ink on them in the light theme) and anything else big
 * enough to be what the text is on (a panel, a selected key): the last one under
 * the text wins, so a panel over the game list isn't "a key" for its text. */
#define KEYS_MAX 512
typedef struct { SDL_Rect r; bool plain; } KeyLayer; /* (plain: a light key, its text in ink) */
static KeyLayer keyRects[2][KEYS_MAX];

static void key_add(int screen, SDL_Rect r, bool plain) {
	if (screen < 0 || screen > 1) return;
	if (keyCount[screen] >= KEYS_MAX) return;
	keyRects[screen][keyCount[screen]++] = (KeyLayer) { r, plain };
}
/* a big opaque fill that isn't a key: a panel, the dimming */
static void key_layer(int screen, SDL_Rect r, SDL_Color c) {
	/* a light fill (the light theme's background and bars) is a light layer: text on it in ink;
	 * a dark one big enough to hold text (a panel, a chip) keeps its text as it is */
	if (c.a < 190) return;
	bool light = c.r + c.g + c.b > 3 * 170;
	/* (a button prompt's disc too: on the 3DS as small as 9 pixels, HW-18; missed, its letter took the bar's ink under it) */
	if (r.w * r.h > 90000 || (r.h >= 16 && r.w >= 16 && r.w * r.h >= 400) || (i18nCtr && r.h >= 7 && r.w >= 7)) key_add(screen, r, light);
}

static SDL_Color key_text_color(int screen, int x, int y, SDL_Color c) {
	if (screen < 0 || screen > 1) return c;
	bool in = false;
	for (int i = keyCount[screen] - 1; i >= 0; --i) {
		SDL_Rect r = keyRects[screen][i].r;
		if (x >= r.x - 2 && x <= r.x + r.w + 2 && y >= r.y && y <= r.y + r.h) {
			in = keyRects[screen][i].plain;
			break;
		}
	}
	if (!in) return c;
	int lum = (c.r + c.g + c.b) / 3;
	SDL_Color hiC = ui_accent_color(AC_HI);
	if (c.r == hiC.r && c.g == hiC.g && c.b == hiC.b) return (SDL_Color) { ui_accent_color(AC_HI_INK).r, ui_accent_color(AC_HI_INK).g, ui_accent_color(AC_HI_INK).b, c.a }; /* the highlight */
	if (c.r > 190 && c.g > 140 && c.b < 150 && c.r - c.b > 70) return (SDL_Color) { 122, 82, 0, c.a }; /* gold */
	if (lum >= 170) return (SDL_Color) { 69, 71, 90, c.a };
	if (lum >= 90) return (SDL_Color) { 108, 110, 128, c.a }; /* (the ink itself, at 77, stays) */
	return c;
}

/* A key's colours: its border, the rim inside it, the top and bottom of the
 * body, the edge under it and (selected keys) the ring round it. */
void ui_key_palette(int state, SDL_Color* border, SDL_Color* rim, SDL_Color* hi, SDL_Color* lo, SDL_Color* edge, SDL_Color* ring) {
	*ring = ui_accent_color(AC_SEL_RING);
	if (state == KEY_CHOSEN) {
		/* the lit key halfway to the background: clearly the menu colour, clearly not the highlighted key */
		SDL_Color bg = ui_accent_color(AC_BG);
		SDL_Color from[4] = { ui_accent_color(AC_LIT_BORDER), ui_accent_color(AC_LIT_HI), ui_accent_color(AC_LIT_LO), ui_accent_color(AC_LIT_EDGE) };
		for (int i = 0; i < 4; ++i) from[i] = (SDL_Color) { (Uint8) ((from[i].r + bg.r) / 2), (Uint8) ((from[i].g + bg.g) / 2), (Uint8) ((from[i].b + bg.b) / 2), 255 };
		*border = from[0], *rim = ui_accent_color(AC_LIT_LO), *hi = from[1], *lo = from[2], *edge = from[3];
	} else if (state == KEY_LIT) {
		*border = *rim = ui_accent_color(AC_LIT_BORDER);
		*hi = ui_accent_color(AC_LIT_HI), *lo = ui_accent_color(AC_LIT_LO), *edge = ui_accent_color(AC_LIT_EDGE);
	} else if (state == KEY_SEL && themeLight) {
		/* the light theme's selected key: the menu colour, a little lighter (the owner, Dec 7) */
		*border = *rim = mix_white(ui_accent_color(AC_SEL_BORDER), 25);
		*hi = mix_white(ui_accent_color(AC_SEL_HI), 18), *lo = mix_white(ui_accent_color(AC_SEL_LO), 18);
		*edge = mix_white(ui_accent_color(AC_SEL_EDGE), 12);
	} else if (key_light(state)) {
		*border = (SDL_Color) { 171, 173, 181, 255 }, *rim = *border;
		*hi = (SDL_Color) { 222, 223, 228, 255 }, *lo = (SDL_Color) { 190, 192, 199, 255 }, *edge = (SDL_Color) { 141, 143, 152, 255 };
	} else {
		*border = (SDL_Color) { 12, 12, 16, 255 }, *rim = (SDL_Color) { 94, 95, 107, 255 };
		*hi = (SDL_Color) { 66, 67, 76, 255 }, *lo = (SDL_Color) { 44, 45, 52, 255 }, *edge = (SDL_Color) { 5, 5, 8, 255 };
	}
}

/* HW-18: the New 3DS's key, drawn for its pixels: the same layers as ui_key (the ring, the edge under it, the
 * border and rim, a darker body with a lighter upper part) as whole-pixel lines and steps, no gradient bands */
static void key_px(int screen, SDL_Rect r, int radius, int state) {
	SDL_Color border, rim, hi, lo, edge, ring;
	ui_key_palette(state, &border, &rim, &hi, &lo, &edge, &ring);
	int lift = r.h >= 18 ? 2 : 1;
	radius = SDL_clamp(radius, 2, 4);
	if (state == KEY_SEL) ui_fill_round(screen, (SDL_Rect) { r.x - 2, r.y - 2, r.w + 4, r.h + 4 + lift }, ring, radius + 2);
	ui_fill_round(screen, (SDL_Rect) { r.x, r.y + lift, r.w, r.h }, edge, radius);
	ui_fill_round(screen, r, border, radius);
	ui_fill_round(screen, (SDL_Rect) { r.x + 1, r.y + 1, r.w - 2, r.h - 2 }, rim, radius - 1);
	int in = state != KEY_LIT && !key_light(state) ? 2 : 1;
	SDL_Rect b = { r.x + in, r.y + in, r.w - in * 2, r.h - in * 2 };
	ui_fill_round(screen, b, lo, SDL_max(1, radius - in));
	/* the upper part a step lighter (the gradient's middle), and a highlight row along its top */
	SDL_Color mid = { (Uint8) ((lo.r * 3 + hi.r) / 4), (Uint8) ((lo.g * 3 + hi.g) / 4), (Uint8) ((lo.b * 3 + hi.b) / 4), 255 };
	SDL_Color top = { (Uint8) ((lo.r + hi.r) / 2), (Uint8) ((lo.g + hi.g) / 2), (Uint8) ((lo.b + hi.b) / 2), 255 };
	fill_round_top(screen, (SDL_Rect) { b.x, b.y, b.w, b.h * 45 / 100 }, mid, SDL_max(1, radius - in));
	int ti = SDL_max(1, radius - in);
	ui_fill(screen, (SDL_Rect) { b.x + ti, b.y, b.w - 2 * ti, 1 }, top);
}

void ui_key(int screen, SDL_Rect r, int radius, int state) {
	if (i18nCtr) {
		inKey = true;
		key_px(screen, r, radius, state);
		inKey = false;
		key_add(screen, r, key_light(state));
		return;
	}
	inKey = true;
	int lift = SDL_max(2, SDL_min(r.h / 14, 5));
	SDL_Color border, rim, hi, lo, edge, ring;
	ui_key_palette(state, &border, &rim, &hi, &lo, &edge, &ring);
	if (state == KEY_SEL) {
		int e = SDL_max(2, lift);
		ui_fill_round(screen, (SDL_Rect) { r.x - e, r.y - e, r.w + e * 2, r.h + e * 2 + lift }, ring, radius + e);
	}
	/* the edge under the key, then the key: border, rim, the body in two tones, a highlight along the top */
	ui_fill_round(screen, (SDL_Rect) { r.x, r.y + lift, r.w, r.h }, edge, radius);
	ui_fill_round(screen, r, border, radius);
	ui_fill_round(screen, (SDL_Rect) { r.x + 1, r.y + 1, r.w - 2, r.h - 2 }, rim, SDL_max(1, radius - 1));
	int in = state != KEY_LIT && !key_light(state) ? 2 : 1;
	ui_fill_round(screen, (SDL_Rect) { r.x + in + 1, r.y + in + 1, r.w - (in + 1) * 2, r.h - (in + 1) * 2 }, lo, SDL_max(1, radius - in - 1));
	/* (a flat face: only 30% of the way from lo to hi at the top) */
	hi = (SDL_Color) { lo.r + (hi.r - lo.r) * 3 / 10, lo.g + (hi.g - lo.g) * 3 / 10, lo.b + (hi.b - lo.b) * 3 / 10, 255 };
	/* the body's gradient from the top: lo, then bands of colour closer to hi, shorter each time */
	int bh = r.h - (in + 1) * 2, bx = r.x + in + 1, by = r.y + in + 1, bw = r.w - (in + 1) * 2;
	for (int i = 1; i <= 6; ++i) {
		SDL_Color m = { (lo.r * (6 - i) + hi.r * i) / 6, (lo.g * (6 - i) + hi.g * i) / 6, (lo.b * (6 - i) + hi.b * i) / 6, 255 };
		SDL_Rect band = { bx, by, bw, bh * (7 - i) * 11 / 100 + 1 };
		/* (a short band keeps the body's corner radius: ui_fill_round would shrink it to fit the band's height, and its corners came out nearly square over the rounded body, plain on a lit key) */
		fill_round_top(screen, band, m, SDL_max(1, radius - in - 1));
	}
	inKey = false;
	key_add(screen, r, key_light(state));
}

/* ---------------------------------------------------------- text in Jost
 * Rasterized by textfont.c, kept as white textures (tinted when drawn), per
 * view; the least recently drawn are dropped when the cache is full. */
typedef struct {
	char* text;
	int view, font, cap;
	SDL_Texture* tex; /* NULL: nothing to draw (empty, or rendering failed) */
	int w, h, baseline, left;
	uint64_t used;
} TextEntry;
#ifdef __3DS__
#define TEXT_CACHE 128 /* (its linear memory is 12 MiB: HW-18) */
struct SDL_Texture* host_alpha_texture(const unsigned char* alpha, int w, int h);
#else
#define TEXT_CACHE 192
#endif
static TextEntry textCache[TEXT_CACHE];

static void text_cache_drop(void) {
	for (int i = 0; i < TEXT_CACHE; ++i) {
		if (textCache[i].tex) SDL_DestroyTexture(textCache[i].tex);
		free(textCache[i].text);
		memset(&textCache[i], 0, sizeof(textCache[i]));
	}
}
static uint64_t textUse;

static TextEntry* text_entry(int view, int font, int cap, const char* text) {
	TextEntry* slot = NULL;
	for (int i = 0; i < TEXT_CACHE; ++i) {
		TextEntry* e = &textCache[i];
		if (e->text && e->view == view && e->font == font && e->cap == cap && !strcmp(e->text, text)) {
			e->used = ++textUse;
			return e;
		}
		if (!slot || !e->text || (slot->text && e->used < slot->used)) slot = e;
	}
	if (slot->text) {
		if (slot->tex) SDL_DestroyTexture(slot->tex);
		free(slot->text);
	}
	memset(slot, 0, sizeof(*slot));
	slot->text = strdup(text);
	slot->view = view, slot->font = font, slot->cap = cap;
	slot->used = ++textUse;
	TfBitmap b;
	if (slot->text && tf_render(font, cap, text, &b)) {
#ifdef __3DS__
		/* (a byte a pixel there, not four: HW-18) */
		slot->tex = host_alpha_texture(b.alpha, b.w, b.h);
		if (slot->tex) {
			slot->w = b.w, slot->h = b.h, slot->baseline = b.baseline, slot->left = b.left;
			tf_free(&b);
			return slot;
		}
#endif
		SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, b.w, b.h, 32, SDL_PIXELFORMAT_ARGB8888);
		if (surf) {
			for (int y = 0; y < b.h; ++y) {
				Uint32* row = (Uint32*) ((Uint8*) surf->pixels + y * surf->pitch);
				for (int x = 0; x < b.w; ++x) row[x] = ((Uint32) b.alpha[y * b.w + x] << 24) | 0xFFFFFFu;
			}
			slot->tex = SDL_CreateTextureFromSurface(views[view].ren, surf);
			SDL_FreeSurface(surf);
			if (slot->tex) SDL_SetTextureBlendMode(slot->tex, SDL_BLENDMODE_BLEND);
			slot->w = b.w, slot->h = b.h, slot->baseline = b.baseline, slot->left = b.left;
		}
		tf_free(&b);
	}
	return slot;
}

/* Text widths, remembered: measuring Jost text (kerning for every pair of
 * letters) costs real time on the handhelds' small cores, and the same
 * strings are measured every frame (centred labels, wrapped text, the
 * achievement popups fitting their lines). Direct-mapped by hash. */
#define WIDTH_CACHE 1024
static struct {
	uint64_t hash;
	char* text;
	int font, cap, w;
} widthCache[WIDTH_CACHE];

static int text_width(int font, int capPx, const char* text) {
	uint64_t h = 1469598103934665603ull ^ (uint64_t) (font * 131 + capPx);
	for (const unsigned char* p = (const unsigned char*) text; *p; ++p) h = (h ^ *p) * 1099511628211ull;
	unsigned slot = (unsigned) (h ^ (h >> 32)) % WIDTH_CACHE;
	if (widthCache[slot].text && widthCache[slot].hash == h && widthCache[slot].font == font &&
	    widthCache[slot].cap == capPx && !strcmp(widthCache[slot].text, text)) {
		return widthCache[slot].w;
	}
	int w = tf_width(font, capPx, text);
	char* copy = strdup(text);
	if (copy) {
		free(widthCache[slot].text);
		widthCache[slot].hash = h, widthCache[slot].text = copy;
		widthCache[slot].font = font, widthCache[slot].cap = capPx, widthCache[slot].w = w;
	}
	return w;
}

int ui_font_width(int font, int capPx, const char* text) {
	return text_width(font, capPx, tr(text));
}

/* Text as it is: ui_font_text (what the interface says: translated) and
 * ui_title_block (a game's title: the player's own) both end here. */
static void font_text_raw(int screen, int font, int x, int cy, int capPx, const char* text, SDL_Color c, int align) {
	if (!text || !text[0] || capPx <= 0) return;
	c = key_text_color(screen, x, cy, c);
	RECORD(screen, OP_LABEL) {
		o->a = x, o->b = cy, o->c = capPx, o->d = font | ((align + 1) << 4), o->col = c;
		snprintf(o->text, sizeof(o->text), "%s", text);
		return;
	}
	Screen* s = &screens[screen];
	TextEntry* e = text_entry(s->view, font, capPx, text);
	if (!e->tex) return;
	int w = align < 0 ? 0 : text_width(font, capPx, text);
	int left = align < 0 ? x : align > 0 ? x - w : x - w / 2;
	/* capitals centred on cy */
	SDL_Rect dst = { s->rect.x + left - e->left, s->rect.y + cy + capPx / 2 - e->baseline, e->w, e->h };
	SDL_SetTextureColorMod(e->tex, c.r, c.g, c.b);
	SDL_SetTextureAlphaMod(e->tex, c.a);
	SDL_RenderCopy(views[s->view].ren, e->tex, NULL, &dst);
}

void ui_font_text(int screen, int font, int x, int cy, int capPx, const char* text, SDL_Color c, int align) {
	font_text_raw(screen, font, x, cy, capPx, tr(text), c, align);
}

/* the same for text not to be translated (a language's own name, a line kept in English) */
void ui_font_text_as_is(int screen, int font, int x, int cy, int capPx, const char* text, SDL_Color c, int align) {
	font_text_raw(screen, font, x, cy, capPx, text, c, align);
}
int ui_font_width_as_is(int font, int capPx, const char* text) {
	return text_width(font, capPx, text);
}

/* The language changed (i18n_set): the pictures and widths of the old text are
 * dropped, and the fonts the new language's script needs are the fallbacks. */
void ui_language_changed(void) {
	text_cache_drop();
	for (int i = 0; i < WIDTH_CACHE; ++i) {
		free(widthCache[i].text);
		memset(&widthCache[i], 0, sizeof(widthCache[i]));
	}
	tf_fallback_for_script(i18n_script());
}

void ui_title_block(int screen, SDL_Rect area, const char* text, int capMax, SDL_Color c) {
	if (!text || !text[0] || area.w <= 0 || area.h <= 0) return;
	/* one line if it fits at a good size, else the break that leaves the
	 * longer line shortest ("Tactics Ogre: / The Knight of Lodis") */
	char one[256], two[2][256];
	snprintf(one, sizeof(one), "%s", text);
	int best = -1, bestW = 0;
	for (int i = 1; one[i]; ++i) {
		if (one[i] != ' ') continue;
		snprintf(two[0], sizeof(two[0]), "%.*s", i, one);
		int w = SDL_max(text_width(TF_BOLD, 100, two[0]), text_width(TF_BOLD, 100, one + i + 1));
		if (best < 0 || w < bestW) best = i, bestW = w;
	}
	/* a subtitle after a colon goes on its own line */
	const char* colon = strstr(one, ": ");
	if (colon) {
		best = (int) (colon - one) + 1;
		snprintf(two[0], sizeof(two[0]), "%.*s", best, one);
		bestW = SDL_max(text_width(TF_BOLD, 100, two[0]), text_width(TF_BOLD, 100, one + best + 1));
	}
	int oneW = text_width(TF_BOLD, 100, one);
	/* capitals at most capMax, a line's width at most the area's; two lines
	 * need 3.2 capitals of height */
	int capOne = SDL_min(capMax, SDL_min(area.w * 100 / SDL_max(1, oneW), area.h * 10 / 18));
	int capTwo = best < 0 ? 0 : SDL_min(capMax, SDL_min(area.w * 100 / SDL_max(1, bestW), area.h * 10 / 32));
	int cx = area.x + area.w / 2, cy = area.y + area.h / 2;
	if (capOne >= capTwo * 9 / 10 || best < 0) {
		font_text_raw(screen, TF_BOLD, cx, cy, capOne, one, c, 0);
		return;
	}
	snprintf(two[0], sizeof(two[0]), "%.*s", best, one);
	snprintf(two[1], sizeof(two[1]), "%s", one + best + 1);
	int gap = capTwo * 8 / 10;
	font_text_raw(screen, TF_BOLD, cx, cy - (capTwo + gap) / 2, capTwo, two[0], c, 0);
	font_text_raw(screen, TF_BOLD, cx, cy + (capTwo + gap) / 2, capTwo, two[1], c, 0);
}

int ui_label_width(int screen, int capPx, const char* text) {
	(void) screen;
	return text_width(TF_BOLD, capPx, tr(text));
}

void ui_label(int screen, int cx, int cy, int capPx, const char* text, SDL_Color c) {
	ui_font_text(screen, TF_BOLD, cx, cy, capPx, text, c, 0);
}

int ui_font_wrap(int screen, int font, int x, int y, int width, int capPx, const char* text, SDL_Color c) {
	return ui_font_wrap_around(screen, font, x, y, width, capPx, text, c, INT_MAX, width);
}

/* Line breaking: a Latin word is one piece, a Chinese character (with the closing punctuation that
 * may not start a line after it, and an opening mark with the character it opens) is one piece. */
static int utf8_cp(const char* p, int* len) {
	unsigned char c = (unsigned char) p[0];
	int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4, cp = n == 1 ? c : c & (0xFF >> (n + 1));
	for (int i = 1; i < n; ++i) {
		if (!p[i]) { n = i; break; }
		cp = cp << 6 | (p[i] & 0x3F);
	}
	*len = n;
	return cp;
}
static bool cp_cjk(int cp) { return (cp >= 0x2E80 && cp <= 0xA4CF) || (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0xFE30 && cp <= 0xFE4F) || (cp >= 0xFF00 && cp <= 0xFFEF); }
static bool cp_no_start(int cp) { /* closing and sentence punctuation, which stays with the character before */
	switch (cp) {
		case 0x3001: case 0x3002: case 0xFF0C: case 0xFF0E: case 0xFF1A: case 0xFF1B: case 0xFF1F: case 0xFF01: case 0xFF09:
		case 0x3009: case 0x300B: case 0x300D: case 0x300F: case 0x3011: case 0x2026: case 0x2014: case 0xFF05: case 0x30FC:
		case 0x201D: case 0x2019: case 0x00B7: case 0x203A:
		/* Japanese: the long-vowel mark, the middle dot and the small kana stay with the kana before them */
		case 0x30FB: case 0x3041: case 0x3043: case 0x3045: case 0x3047: case 0x3049: case 0x3063: case 0x3083: case 0x3085:
		case 0x3087: case 0x308E: case 0x30A1: case 0x30A3: case 0x30A5: case 0x30A7: case 0x30A9: case 0x30C3: case 0x30E3:
		case 0x30E5: case 0x30E7: case 0x30EE: case 0x301C:
			return true;
	}
	return false;
}
static bool cp_no_end(int cp) { /* opening marks, which stay with the character after */
	return cp == 0xFF08 || cp == 0x3008 || cp == 0x300A || cp == 0x300C || cp == 0x300E || cp == 0x3010 || cp == 0x201C || cp == 0x2018;
}
static int piece_end(const char* p, int n) {
	int len, cp = utf8_cp(p + n, &len);
	int e = n;
	if (cp_cjk(cp) || cp_no_end(cp)) {
		e = n + len;
		while (p[e]) { /* closing marks join; an opening mark needs the next character too */
			int l2, c2 = utf8_cp(p + e, &l2);
			if (cp_no_start(c2)) e += l2;
			else if (cp_no_end(cp) && cp_cjk(c2) && e == n + len) { e += l2; cp = 0; }
			else break;
		}
		return e;
	}
	while (p[e] && p[e] != ' ') {
		int l2, c2 = utf8_cp(p + e, &l2);
		if (e > n && cp_cjk(c2) && !cp_no_start(c2)) break; /* a Latin word ends where Chinese starts */
		e += l2;
	}
	return e;
}

int ui_text_piece(const char* p) { return piece_end(p, 0); }

static int wrap_impl(int screen, int font, int x, int y, int width, int capPx, const char* text, SDL_Color c, int narrowY, int narrowW, bool draw) {
	int lineH = capPx * 2, fullW = width;
	char line[512];
	const char* p = tr(text); /* (the lines below are drawn as they are) */
	while (*p) {
		/* a line whose box reaches the one on the right is narrower */
		width = y + lineH > narrowY ? narrowW : fullW;
		/* as many words as fit */
		int n = 0, fit = 0;
		while (p[n]) {
			int e = piece_end(p, n);
			if (e >= (int) sizeof(line)) break;
			memcpy(line, p, e);
			line[e] = 0;
			if (fit && text_width(font, capPx, line) > width) break;
			fit = e;
			n = e;
			while (p[n] == ' ') ++n;
		}
		if (!fit) fit = n ? n : (int) strlen(p);
		snprintf(line, sizeof(line), "%.*s", fit, p);
		if (draw) font_text_raw(screen, font, x, y + capPx / 2, capPx, line, c, -1);
		y += lineH;
		p += fit;
		while (*p == ' ') ++p;
	}
	return y;
}
int ui_font_wrap_around(int screen, int font, int x, int y, int width, int capPx, const char* text, SDL_Color c, int narrowY, int narrowW) {
	return wrap_impl(screen, font, x, y, width, capPx, text, c, narrowY, narrowW, true);
}
int ui_font_wrap_height(int font, int width, int capPx, const char* text) {
	return wrap_impl(0, font, 0, 0, width, capPx, text, (SDL_Color) { 0, 0, 0, 0 }, 0, width, false);
}

/* "Quit GBA DS?" (issue #112): asked before anything closes GBA DS. under draws what's behind it each
 * frame (NULL: the menus' background); true to quit. Taps made before it shows are thrown away. */
bool ui_confirm_quit(void (*under)(void*), void* arg) {
	return ui_confirm(under, arg, tr("Quit GBA DS?"), tr("Cancel"), tr("Quit GBA DS"), "quit GBA DS");
}
/* The same big question for anything else: title, the "no" and the "yes" keys (no chosen first); what
 * goes in the log */
bool ui_confirm(void (*under)(void*), void* arg, const char* title, const char* no, const char* yes, const char* logName) {
	int sel = 0, press = -1; /* 0 no, 1 yes */
	bool answer = false, done = false;
	bool home = false; /* HOME pressed here: letting go of a HOME held from before (a hotkey's) is no answer (GEN-43) */
	Pointer p;
	while (ui_next_pointer(&p)) {}
	ui_read_buttons();
	ui_read_buttons();
	fprintf(stderr, "asked: %s?\n", logName);
	while (!done && ui_events()) {
		ui_tick();
		ui_read_buttons();
		int s = ui_touch_screen();
		SDL_Rect sr = screens[s].rect;
		float u = SDL_min(sr.h / 768.0f, sr.w / 600.0f);
		int bw = SDL_min(sr.w - (int) (60 * u), (int) (720 * u)), bh = (int) (300 * u);
		SDL_Rect box = { (sr.w - bw) / 2, (sr.h - bh) / 2, bw, bh };
		int kg = (int) (16 * u), kh = (int) (96 * u), kw = (bw - kg * 3) / 2;
		SDL_Rect key[2] = { { box.x + kg, box.y + bh - kg - kh, kw, kh }, { box.x + kg * 2 + kw, box.y + bh - kg - kh, kw, kh } };
		if (btn_pressed(B_LEFT) || btn_pressed(B_RIGHT)) sel ^= 1;
		if (btn_pressed(B_A) || btn_pressed(B_START)) answer = sel == 1, done = true;
		if (btn_pressed(B_HOME)) home = true;
		if (btn_pressed(B_B) || (home && btn_released(B_HOME))) answer = false, done = true;
		while (ui_next_pointer(&p)) {
			if (p.screen != s) continue;
			SDL_Point q = { p.x, p.y };
			int hit = SDL_PointInRect(&q, &key[0]) ? 0 : SDL_PointInRect(&q, &key[1]) ? 1 : -1;
			if (p.kind == 1) {
				press = hit;
				if (hit < 0 && !SDL_PointInRect(&q, &box)) answer = false, done = true; /* (outside: no) */
			} else if (p.kind == 2) {
				if (hit >= 0 && hit == press) sel = hit, answer = hit == 1, done = true;
				press = -1;
			}
		}
		ui_clear();
		if (under) under(arg);
		else
			for (int i = 0; i < nScreens; ++i) ui_backdrop(i, (SDL_Rect) { 0, 0, screens[i].rect.w, screens[i].rect.h });
		for (int i = 0; i < nScreens; ++i) ui_dim(i, 160);
		int rad = (int) (18 * u);
		ui_fill_round(s, (SDL_Rect) { box.x - 3, box.y - 3, box.w + 6, box.h + 6 }, ui_accent_color(AC_SEL_RING), rad + 3);
		ui_fill_round(s, box, ui_accent_color(AC_HEADER), rad);
		SDL_Color txt = { 236, 236, 244, 255 };
		char tl[200];
		int tcap = (int) (46 * u);
		while (tcap > (int) (24 * u) && ui_font_width(TF_BOLD, tcap, title) > box.w - (int) (40 * u)) tcap -= (int) (2 * u) + 1;
		snprintf(tl, sizeof(tl), "%s", title);
		ui_font_text(s, TF_BOLD, box.x + box.w / 2, box.y + (bh - kh - kg) / 2, tcap, tl, txt, 0);
		const char* const label[2] = { no, yes };
		for (int i = 0; i < 2; ++i) {
			ui_key(s, key[i], (int) (14 * u), i == sel ? KEY_SEL : KEY_PLAIN);
			ui_font_text(s, TF_BOLD, key[i].x + key[i].w / 2, key[i].y + key[i].h / 2, (int) (26 * u), label[i], txt, 0);
		}
		ui_present();
		SDL_Delay(15);
	}
	ui_read_buttons();
	ui_read_buttons();
	while (ui_next_pointer(&p)) {}
	fprintf(stderr, "%s: %s\n", logName, answer ? "yes" : "no");
	return answer;
}

/* ---------------------------------------------------------- transitions (issue #112)
 * A layer slides up over the screen it opens from, back down as it closes; Settings' tabs slide
 * sideways. The caller draws what's underneath, then the layer through ui_slide's offset. Touches
 * are thrown away while one runs, and the taps waiting when it starts with them. */
#define SLIDE_MS 180
static int slideKind[2];
static Uint32 slideT0[2];
static bool slide_running(void) {
	for (int s = 0; s < 2; ++s)
		if (slideKind[s] && SDL_GetTicks() - slideT0[s] < SLIDE_MS) return true;
	return false;
}
void ui_transition(int screen, int kind) {
	if (screen < 0 || screen > 1 || screen >= nScreens) return;
	if (views[screens[screen].view].retained || getenv("GBADS_NO_SLIDE")) return; /* (drawn from recorded ops: no viewport) */
	slideKind[screen] = kind;
	slideT0[screen] = SDL_GetTicks();
	pqHead = pqTail; /* (taps made before: dropped) */
}
int ui_slide_kind(int screen) {
	return screen >= 0 && screen < 2 && slideKind[screen] && SDL_GetTicks() - slideT0[screen] < SLIDE_MS ? slideKind[screen] : 0;
}
/* how far along: 0 just started, 1 done (eased out) */
float ui_slide_t(int screen) {
	if (!ui_slide_kind(screen)) return 1.0f;
	float t = (float) (SDL_GetTicks() - slideT0[screen]) / SLIDE_MS;
	t = 1.0f - t;
	return 1.0f - t * t * t;
}
/* what's drawn on screen from now on moved by dx, dy and cut to clipLocal (NULL: the screen); 0, 0 and
 * NULL back to normal */
void ui_slide(int screen, int dx, int dy, const SDL_Rect* clipLocal) {
	Screen* s = &screens[screen];
	if (views[s->view].retained) return;
	SDL_Renderer* ren = views[s->view].ren;
	if (!dx && !dy && !clipLocal) {
		SDL_RenderSetViewport(ren, NULL);
		SDL_RenderSetClipRect(ren, NULL);
		return;
	}
	int vw, vh;
	SDL_RenderGetLogicalSize(ren, &vw, &vh);
	if (!vw) SDL_GetRendererOutputSize(ren, &vw, &vh);
	SDL_Rect vp = { dx, dy, vw, vh };
	SDL_RenderSetViewport(ren, &vp);
	SDL_Rect c = clipLocal ? *clipLocal : (SDL_Rect) { 0, 0, s->rect.w, s->rect.h };
	c.x += s->rect.x - dx, c.y += s->rect.y - dy;
	SDL_RenderSetClipRect(ren, &c);
}
