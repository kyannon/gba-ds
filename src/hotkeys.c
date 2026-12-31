#include "hotkeys.h"
#include "i18n.h"

#include "ui.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

const char* const hotkeyBtnNames[B_COUNT] = { "a", "b", "x", "y", "start", "select", "home", "l", "r", "l2", "r2", "l3",
	                                          "up", "down", "left", "right", "r3", "ls_up", "ls_down", "ls_left", "ls_right",
	                                          "rs_up", "rs_down", "rs_left", "rs_right" };
/* as players know them (the device's names, as in the wiki's Buttons table;
 * Android keeps HOME for itself, and BACK stands in for it) */
#ifdef __ANDROID__
#define HOME_TITLE "Back"
#else
#define HOME_TITLE "Home"
#endif
static const char* const btnTitles[B_COUNT] = { "A", "B", "X", "Y", "Start", "Select", HOME_TITLE, "L1", "R1", "L2", "R2", "L3",
	                                            N_("D-pad up"), N_("D-pad down"), N_("D-pad left"), N_("D-pad right"), "R3",
	                                            N_("Left stick up"), N_("Left stick down"), N_("Left stick left"), N_("Left stick right"),
	                                            N_("Right stick up"), N_("Right stick down"), N_("Right stick left"), N_("Right stick right") };
static const char* const actionTitles[HK_COUNT] = { N_("Close GBA DS"), N_("Close game"), N_("Save quick state"), N_("Load quick state"), N_("Open the quick menu"), N_("Swap screens"),
                                                    N_("Switch the shader on or off"), N_("Turn the second screen's pages"), N_("Rewind on/off"), N_("Fast forward on/off")};
static const char* const holdTitles[HOLD_COUNT] = { N_("Rewind (hold)"), N_("Fast forward (hold)")};

static int btn_by_name(const char* s) {
	for (int b = 0; b < B_COUNT; ++b) {
		if (!strcasecmp(s, hotkeyBtnNames[b])) return b;
	}
	return -1;
}

static int mod_of(const char* h) {
	return !strcasecmp(h, "back") || !strcasecmp(h, "select") ? B_SELECT :
	       !strcasecmp(h, "start")                             ? B_START :
	       !strcasecmp(h, "l3")                                ? B_L3 :
	       !strcasecmp(h, "r3")                                ? B_R3 : B_HOME;
}

void hotkeys_resolve(const Config* cfg, int* mod, int btn[HK_COUNT], bool log) {
	const char* h = cfg->hotkey;
	*mod = mod_of(h);
	if (log && *mod == B_HOME && strcasecmp(h, "home") && strcasecmp(h, "guide")) fprintf(stderr, "hotkey: '%s' isn't a hotkey button, HOME is\n", h);
	for (int i = 0; i < HK_COUNT; ++i) {
		bool none = !strcasecmp(cfg->hotkeyBtn[i], "none");
		int b = none ? -1 : btn_by_name(cfg->hotkeyBtn[i]);
		if (log && b < 0 && !none) fprintf(stderr, "hotkey: hotkey_%s = %s isn't a button\n", hotkeyNames[i], cfg->hotkeyBtn[i]);
		/* (Quit on the hotkey itself: START as the hotkey, Quit's default
		 * START: then it's SELECT, as on most handhelds) */
		if (b == *mod && i == HK_QUIT && *mod == B_START) b = B_SELECT;
		if (b == *mod || b == B_HOME) b = -1; /* (HOME is the menu's) */
		for (int j = 0; j < i && b >= 0; ++j) {
			if (btn[j] == b) {
				if (log) fprintf(stderr, "hotkey: %s is already %s's button\n", hotkeyBtnNames[b], hotkeyNames[j]);
				b = -1;
			}
		}
		btn[i] = b;
	}
}

void hotkeys_resolve_holds(const Config* cfg, int mod, int hold[HOLD_COUNT], bool log) {
	for (int i = 0; i < HOLD_COUNT; ++i) {
		bool none = !strcasecmp(cfg->holdBtn[i], "none");
		int b = none ? -1 : btn_by_name(cfg->holdBtn[i]);
		if (log && b < 0 && !none) fprintf(stderr, "hotkey: %s = %s isn't a button\n", holdNames[i], cfg->holdBtn[i]);
		if (b == mod || b == B_HOME) {
			if (log) fprintf(stderr, "hotkey: %s = %s is the hotkey button or HOME: none\n", holdNames[i], cfg->holdBtn[i]);
			b = -1;
		}
		for (int j = 0; j < i && b >= 0; ++j) {
			if (hold[j] == b) {
				if (log) fprintf(stderr, "hotkey: %s is already %s\n", hotkeyBtnNames[b], holdNames[j]);
				b = -1;
			}
		}
		hold[i] = b;
	}
}

/* ---------------------------------------------------------------- the screen */

static const SDL_Color C_BG = { 14, 14, 26, 255 };
static const SDL_Color C_ROW = { 22, 22, 38, 255 };    /* the scroll bar's track */
static const SDL_Color C_EDGE = { 150, 120, 210, 255 }; /* and its thumb */
static const SDL_Color C_TEXT = { 236, 236, 244, 255 };
static const SDL_Color C_DIM = { 140, 140, 172, 255 };
static const SDL_Color C_GOLD = { 232, 200, 120, 255 };

/* The list's entries, in the order shown: the hotkey button (E_MOD), each
 * action (E_ACT + HK_*) and each held button (E_HOLD + HOLD_*), rewind and
 * fast forward's held button before their on/off hotkey. It scrolls; Reset
 * and Done sit side by side under it. sel / listen are positions in it (or
 * P_RESET, P_DONE). */
enum { E_MOD = 0, E_ACT = 1, E_HOLD = 1 + HK_COUNT, N_LIST = 1 + HK_COUNT + HOLD_COUNT };
static const int listAll[N_LIST] = { E_MOD, E_ACT + HK_QUIT, E_ACT + HK_GAME, E_ACT + HK_SAVE, E_ACT + HK_LOAD, E_ACT + HK_BAR,
	                                   E_ACT + HK_SWAP, E_ACT + HK_SHADER, E_ACT + HK_TOGGLE, E_HOLD + HOLD_REWIND,
	                                   E_ACT + HK_REWIND_TOGGLE, E_HOLD + HOLD_FF, E_ACT + HK_FF_TOGGLE };
enum { P_RESET = N_LIST, P_DONE, N_POS };
/* the list as shown: listAll, less what this build can't do (HW-18: the New 3DS has no shaders and no rewind) */
static int listOrder[N_LIST], nList;
static void list_build(void) {
	nList = 0;
	for (int i = 0; i < N_LIST; ++i) {
		int e = listAll[i];
		if (i18nCtr && (e == E_ACT + HK_SHADER || e == E_HOLD + HOLD_REWIND || e == E_ACT + HK_REWIND_TOGGLE)) continue;
		listOrder[nList++] = e;
	}
}
#define LIST_VIS 8 /* rows shown at once */

typedef struct {
	int mod, btn[HK_COUNT], hold[HOLD_COUNT];
	bool alone[HK_COUNT]; /* the action's button alone does it (no hotkey button) */
	int ask, askBtn, askSel; /* the "Hotkey + button, or the button alone?" question: the position asked about, or -1 */
	int sel, top;        /* the selected position; the first row shown */
	int listen;          /* the position waiting for a button, or -1 */
	int secondsLeft;     /* no touchscreen: the wait's countdown, or -1 */
	bool touch;
	char note[160];
} View_;

static const char* entry_title(int e) {
	return e == E_MOD ? N_("Hotkey button") : e >= E_HOLD ? holdTitles[e - E_HOLD] : actionTitles[e - E_ACT];
}

/* a list row's rect by its place on screen (0 .. LIST_VIS-1), or Reset / Done */
static SDL_Rect row_rect(int scr, int vis) {
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	int m = px * 10, w = r.w - m * 2;
	if (vis >= P_RESET) {
		int bw = (w - px * 8) / 2;
		return (SDL_Rect) { m + (vis == P_DONE ? bw + px * 8 : 0), (int) (px * 160), bw, (int) (px * 16) };
	}
	return (SDL_Rect) { m, (int) (px * (33 + vis * 14)), w - (int) (px * 5), (int) (px * 12) };
}

static void keep_visible(View_* v) {
	if (v->sel < nList) {
		if (v->sel < v->top) v->top = v->sel;
		if (v->sel >= v->top + LIST_VIS) v->top = v->sel - LIST_VIS + 1;
	}
	v->top = SDL_clamp(v->top, 0, nList - LIST_VIS);
}

/* the question's two answers: Hotkey + button (0), the button alone (1) */
static SDL_Rect ask_rect(int scr, int k) {
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	int w = r.w - (int) (px * 44);
	return (SDL_Rect) { (int) (px * 22), (int) (px * (72 + k * 24)), w, (int) (px * 18) };
}

static void draw(int scr, const View_* v) {
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	ui_backdrop(scr, (SDL_Rect) { 0, 0, r.w, r.h });
	ui_label(scr, r.w / 2, px * 12, px * 6, "Hotkeys", C_TEXT);
	const char* sub = N_("In a game, hold the hotkey button and press another");
	ui_font_text(scr, TF_BODY, r.w / 2, px * 24, ui_fit_cap(TF_BODY, px * 4, r.w - (int) (px * 8), sub), sub, C_DIM, 0);
	for (int k = 0; k < LIST_VIS + 2; ++k) {
		int pos = k < LIST_VIS ? v->top + k : P_RESET + k - LIST_VIS;
		SDL_Rect b = row_rect(scr, k < LIST_VIS ? k : pos);
		bool on = pos == v->sel;
		ui_key(scr, b, px * 3, on ? KEY_SEL : KEY_PLAIN);
		if (pos >= P_RESET) {
			ui_label(scr, b.x + b.w / 2, b.y + b.h / 2, px * 5, pos == P_DONE ? "Done" : "Reset", C_TEXT);
			continue;
		}
		int e = listOrder[pos];
		ui_font_text(scr, TF_BOLD, b.x + px * 6, b.y + b.h / 2, px * 5, entry_title(e), C_TEXT, -1);
		const char* val;
		SDL_Color vc = C_TEXT;
		char buf[48];
		int bt = e == E_MOD ? v->mod : e >= E_HOLD ? v->hold[e - E_HOLD] : v->btn[e - E_ACT];
		if (v->listen == pos) {
			val = N_("Press a button"), vc = C_GOLD;
		} else if (bt < 0) {
			val = N_("None"), vc = C_DIM;
		} else if (e == E_MOD || e >= E_HOLD || v->alone[e - E_ACT]) {
			val = btnTitles[bt]; /* (a held button, or an action's alone: on its own) */
		} else {
			snprintf(buf, sizeof(buf), "%s + %s", tr(btnTitles[v->mod]), tr(btnTitles[bt]));
			val = buf;
		}
		int room = b.w - (int) (px * 18) - ui_font_width(TF_BOLD, (int) (px * 5), entry_title(e)); /* (right of its name) */
		ui_font_text(scr, TF_BOLD, b.x + b.w - px * 6, b.y + b.h / 2, ui_fit_cap(TF_BOLD, px * 5, room, val), val, vc, 1);
	}
	/* the scroll bar: where the rows shown are in the list */
	SDL_Rect first = row_rect(scr, 0), last = row_rect(scr, LIST_VIS - 1);
	int trackY = first.y, trackH = last.y + last.h - first.y;
	SDL_Rect track = { first.x + first.w + (int) (px * 2), trackY, (int) SDL_max(2.0f, px * 1.5f), trackH };
	ui_fill(scr, track, C_ROW);
	SDL_Rect thumb = { track.x, trackY + trackH * v->top / nList, track.w, trackH * LIST_VIS / nList };
	ui_fill(scr, thumb, C_EDGE);

	char line[200];
	const char* foot = NULL;
	SDL_Color fc = C_DIM;
	int selE = v->sel < nList ? listOrder[v->sel] : -1;
	if (v->note[0]) {
		foot = v->note, fc = C_GOLD;
	} else if (v->listen >= 0) {
		if (v->secondsLeft >= 0) snprintf(line, sizeof(line), tr("Kept as it was in %d s if nothing is pressed"), v->secondsLeft), foot = line;
		else if (listOrder[v->listen] == E_MOD) snprintf(line, sizeof(line), tr("%s, Select, Start, L3 or R3. Tap to keep it as it is"), tr(HOME_TITLE)), foot = line;
		else foot = N_("Tap to set none");
	} else if (selE == E_MOD) {
		foot = N_("Select and Start still reach the game when tapped alone, and L3 still opens the quick menu");
	} else if (selE >= E_HOLD) {
		foot = N_("Works alone or with the hotkey button. The game doesn't get this button");
	} else if (selE == E_ACT + HK_REWIND_TOGGLE || selE == E_ACT + HK_FF_TOGGLE) {
		foot = N_("Press once to start and again to stop");
	} else if (v->sel == P_RESET) {
		snprintf(line, sizeof(line), tr("%s is the hotkey button, with Start, B, R1, L1, X, Up, Down and A. L2 and R2 are held"), tr(HOME_TITLE)), foot = line;
	} else if (v->sel == P_DONE) {
		foot = N_("Kept for every game");
	}
	if (foot) ui_font_text(scr, TF_BODY, r.w / 2, px * 151, ui_fit_cap(TF_BODY, px * 4, r.w - (int) (px * 8), foot), foot, fc, 0);
	if (v->ask >= 0) {
		/* the question, over the list */
		ui_fill(scr, (SDL_Rect) { 0, 0, r.w, r.h }, (SDL_Color) { 0, 0, 0, 170 });
		SDL_Rect box = { (int) (px * 14), (int) (px * 46), r.w - (int) (px * 28), (int) (px * 92) };
		ui_key(scr, box, px * 4, KEY_PLAIN);
		ui_fill(scr, (SDL_Rect) { box.x + (int) px, box.y + (int) px, box.w - (int) (px * 2), box.h - (int) (px * 2) }, C_BG);
		char q[160];
		snprintf(q, sizeof(q), tr("%s doesn't reach the game. Use it for %s"), tr(btnTitles[v->askBtn]), tr(entry_title(listOrder[v->ask])));
		ui_font_text(scr, TF_BOLD, r.w / 2, box.y + px * 14, ui_fit_cap(TF_BOLD, px * 4, box.w - (int) (px * 6), q), q, C_TEXT, 0);
		for (int k = 0; k < 2; ++k) {
			SDL_Rect b = ask_rect(scr, k);
			char t[96];
			if (k == 0) snprintf(t, sizeof(t), "%s + %s", tr(btnTitles[v->mod]), tr(btnTitles[v->askBtn]));
			else snprintf(t, sizeof(t), tr("%s alone"), tr(btnTitles[v->askBtn]));
			ui_key(scr, b, px * 3, k == v->askSel ? KEY_SEL : KEY_PLAIN);
			ui_font_text(scr, TF_BOLD, b.x + b.w / 2, b.y + b.h / 2, px * 5, t, C_TEXT, 0);
		}
		const char* how = v->askSel ? N_("Pressed on its own, without the hotkey button") : N_("Held with the hotkey button, as the others are");
		ui_font_text(scr, TF_BODY, r.w / 2, box.y + box.h - px * 10, ui_fit_cap(TF_BODY, px * 4, box.w - (int) (px * 6), how), how, C_DIM, 0);
	}
}

/* whether button b gives the game something, with the settings for all
 * games (Button layout, A and B buttons, Left stick as D-pad): only a
 * button that doesn't can be an action's alone */
static bool btn_reaches_game(const Config* cfg, int b) {
	int fb = -1; /* the Button layout row (button_right ... button_dpad_right) */
	switch (b) {
	case B_A: fb = cfg->abSwap ? 1 : 0; break; /* (ui.c puts the bottom button on B_A with ab_swap) */
	case B_B: fb = cfg->abSwap ? 0 : 1; break;
	case B_X: fb = 2; break;
	case B_Y: fb = 3; break;
	case B_L: fb = 4; break;
	case B_R: fb = 5; break;
	case B_UP: case B_DOWN: case B_LEFT: case B_RIGHT: fb = 6 + b - B_UP; break;
	case B_START: fb = 10; break;
	case B_SELECT: fb = 11; break;
	case B_LS_UP: case B_LS_DOWN: case B_LS_LEFT: case B_LS_RIGHT: return cfg->leftStickDpad;
	default: return false; /* (L2, R2, L3, R3, the right stick) */
	}
	if (!cfg->faceBtn[fb][0]) return fb != 2 && fb != 3; /* (the GBA's own: X and Y give nothing) */
	return strcmp(cfg->faceBtn[fb], "none") != 0;
}

/* gives button b to the entry at position pos (the hotkey button, an action
 * or a held button); false (and a note) if it can't have it */
static bool assign(View_* v, int pos, int b) {
	int e = listOrder[pos];
	if (e == E_MOD) {
		if (b != B_HOME && b != B_SELECT && b != B_START && b != B_L3 && b != B_R3) {
			snprintf(v->note, sizeof(v->note), tr("The hotkey button can be %s, Select, Start, L3 or R3"), tr(HOME_TITLE));
			return false;
		}
		v->mod = b;
		for (int i = 0; i < HK_COUNT; ++i) {
			if (v->btn[i] != b) continue;
			/* (an action on the new hotkey button: Quit on Start goes to
			 * Select, if that's free; the others have none) */
			int to = -1;
			if (i == HK_QUIT && b == B_START) {
				to = B_SELECT;
				for (int j = 0; j < HK_COUNT; ++j) {
					if (v->btn[j] == B_SELECT) to = -1;
				}
			}
			v->btn[i] = to;
			if (to >= 0) snprintf(v->note, sizeof(v->note), tr("%s is now Start + Select"), tr(actionTitles[i]));
			else snprintf(v->note, sizeof(v->note), tr("%s has no button now"), tr(actionTitles[i]));
		}
		for (int i = 0; i < HOLD_COUNT; ++i) {
			if (v->hold[i] != b) continue;
			v->hold[i] = -1;
			snprintf(v->note, sizeof(v->note), tr("%s has no button now"), tr(holdTitles[i]));
		}
		return true;
	}
	if (b == B_HOME) {
		snprintf(v->note, sizeof(v->note), tr("%s opens the menu. Press another button"), tr(HOME_TITLE));
		return false;
	}
	if (b == v->mod) {
		snprintf(v->note, sizeof(v->note), tr("That's the hotkey button. Press another"));
		return false;
	}
	/* (actions and held buttons are kept apart: a button can be one action's
	 * and one held button's, the hotkey button choosing between them) */
	if (e >= E_HOLD) {
		int h = e - E_HOLD;
		for (int i = 0; i < HOLD_COUNT; ++i) {
			if (i != h && v->hold[i] == b) {
				v->hold[i] = -1;
				snprintf(v->note, sizeof(v->note), tr("%s was used by %s, which now has no button"), tr(btnTitles[b]), tr(holdTitles[i]));
			}
		}
		v->hold[h] = b;
		return true;
	}
	int a = e - E_ACT;
	for (int i = 0; i < HK_COUNT; ++i) {
		if (i != a && v->btn[i] == b) {
			v->btn[i] = -1, v->alone[i] = false;
			snprintf(v->note, sizeof(v->note), tr("%s was used by %s, which now has no button"), tr(btnTitles[b]), tr(actionTitles[i]));
		}
	}
	v->btn[a] = b;
	v->alone[a] = false;
	return true;
}

/* the answer to the question: the action's button alone (frees a held button on it) */
static void set_alone(View_* v, int pos, bool alone) {
	int a = listOrder[pos] - E_ACT;
	v->alone[a] = alone;
	if (!alone) return;
	for (int i = 0; i < HOLD_COUNT; ++i) {
		if (v->hold[i] != v->btn[a]) continue;
		v->hold[i] = -1;
		snprintf(v->note, sizeof(v->note), tr("%s was used by %s, which now has no button"), tr(btnTitles[v->btn[a]]), tr(holdTitles[i]));
	}
}

static void save(Config* cfg, const View_* v) {
	snprintf(cfg->hotkey, sizeof(cfg->hotkey), "%s", hotkeyBtnNames[v->mod]);
	for (int i = 0; i < HK_COUNT; ++i)
		snprintf(cfg->hotkeyBtn[i], sizeof(cfg->hotkeyBtn[i]), "%s", v->btn[i] >= 0 ? hotkeyBtnNames[v->btn[i]] : "none");
	for (int i = 0; i < HOLD_COUNT; ++i)
		snprintf(cfg->holdBtn[i], sizeof(cfg->holdBtn[i]), "%s", v->hold[i] >= 0 ? hotkeyBtnNames[v->hold[i]] : "none");
	for (int i = 0; i < HK_COUNT; ++i) cfg->hotkeyAlone[i] = v->btn[i] >= 0 && v->alone[i];
	char path[1100];
	snprintf(path, sizeof(path), "%s/hotkeys.cfg", cfg->stateDir);
	FILE* f = fopen(path, "w");
	if (!f) {
		fprintf(stderr, "hotkeys: can't write %s\n", path);
		return;
	}
	fprintf(f, "# written by Settings > Hotkeys; overrides gba-ds.cfg (delete this file to use gba-ds.cfg's again)\n");
	fprintf(f, "hotkey = %s\n", cfg->hotkey);
	for (int i = 0; i < HK_COUNT; ++i) {
		fprintf(f, "hotkey_%s = %s\n", hotkeyNames[i], cfg->hotkeyBtn[i]);
		if (cfg->hotkeyAlone[i]) fprintf(f, "hotkey_%s_alone = 1\n", hotkeyNames[i]);
	}
	for (int i = 0; i < HOLD_COUNT; ++i) fprintf(f, "%s = %s\n", holdNames[i], cfg->holdBtn[i]);
	fclose(f);
	fprintf(stderr, "hotkeys: %s +", cfg->hotkey);
	for (int i = 0; i < HK_COUNT; ++i) fprintf(stderr, " %s %s%s,", hotkeyNames[i], cfg->hotkeyBtn[i], cfg->hotkeyAlone[i] ? " (alone)" : "");
	for (int i = 0; i < HOLD_COUNT; ++i) fprintf(stderr, " %s %s%s", holdNames[i], cfg->holdBtn[i], i + 1 < HOLD_COUNT ? "," : "\n");
}

static void resolve_all(const Config* cfg, View_* v) {
	hotkeys_resolve(cfg, &v->mod, v->btn, false);
	hotkeys_resolve_holds(cfg, v->mod, v->hold, false);
	for (int i = 0; i < HK_COUNT; ++i) v->alone[i] = cfg->hotkeyAlone[i] && v->btn[i] >= 0;
}

void hotkeys_run(Config* cfg) {
	list_build();
	View_ v = { 0 };
	resolve_all(cfg, &v);
	View_ start = v;
	v.listen = -1;
	v.ask = -1;
	v.secondsLeft = -1;
	v.touch = SDL_GetNumTouchDevices() > 0 || cfg->touchDevice[0];
	/* buttons held when something happened (the press that opened it, then
	 * each one taken) count again once let go; every other button counts at
	 * once (issue #112: waiting for all of them to be up for 150 ms dropped
	 * presses that came quickly after) */
	bool blocked[B_COUNT];
	memcpy(blocked, btnNow, sizeof(blocked));
#define BLOCK_HELD() memcpy(blocked, btnNow, sizeof(blocked))
#define PRESSED(b) (btn_pressed(b) && !blocked[b])
	Uint32 listenAt = 0;
	int held[2] = { 0, 0 };
	bool finished = false;
	/* a finger on the list: where it went down, the list's top then, and
	 * whether it has moved far enough to scroll rather than tap */
	int dragY = -1, dragTop = 0;
	bool dragged = false;

	while (!finished) {
		if (!ui_events()) break;
		ui_tick();
		ui_read_buttons();
		Uint32 now = SDL_GetTicks();
		int tapped = -2; /* -2 none; a position, or -1 outside them */
		int askTap = -1;  /* the question's answer tapped */
		bool touchedWhileListening = false;
		Pointer p;
		while (ui_next_pointer(&p)) {
			if (p.screen != ui_touch_screen()) continue;
			v.touch = true;
			float px = ui_px(p.screen);
			int pitch = (int) (px * 14);
			if (v.ask >= 0) {
				if (p.kind == 2) {
					SDL_Point pt = { p.x, p.y };
					for (int k = 0; k < 2; ++k) {
						SDL_Rect b = ask_rect(p.screen, k);
						if (SDL_PointInRect(&pt, &b)) askTap = k;
					}
				}
				dragY = -1;
				continue;
			}
			if (p.kind == 1) {
				if (v.listen >= 0) {
					touchedWhileListening = true;
					continue;
				}
				dragY = p.y, dragTop = v.top, dragged = false;
			} else if (p.kind == 3 && dragY >= 0 && v.listen < 0) {
				int dy = p.y - dragY;
				if (abs(dy) > pitch / 2) dragged = true;
				if (dragged) v.top = SDL_clamp(dragTop - (dy + (dy < 0 ? -pitch / 2 : pitch / 2)) / pitch, 0, nList - LIST_VIS);
			} else if (p.kind == 2 && dragY >= 0) {
				if (!dragged && v.listen < 0) {
					/* a tap: the row under where the finger went down */
					SDL_Point pt = { p.x, dragY };
					tapped = -1;
					for (int k = 0; k < LIST_VIS + 2; ++k) {
						int pos = k < LIST_VIS ? v.top + k : P_RESET + k - LIST_VIS;
						SDL_Rect b = row_rect(p.screen, k < LIST_VIS ? k : pos);
						if (SDL_PointInRect(&pt, &b)) tapped = pos;
					}
				}
				dragY = -1;
			}
		}
		for (int b = 0; b < B_COUNT; ++b) blocked[b] = blocked[b] && btnNow[b];

		if (v.ask >= 0) {
			int pick = -1;
			if (PRESSED(B_UP) || PRESSED(B_DOWN) || PRESSED(B_LEFT) || PRESSED(B_RIGHT)) v.askSel = !v.askSel;
			if (PRESSED(B_A)) pick = v.askSel;
			if (PRESSED(B_B)) pick = 0;
			if (askTap >= 0) pick = askTap;
			if (pick >= 0) {
				set_alone(&v, v.ask, pick == 1);
				v.ask = -1;
				BLOCK_HELD();
			}
		} else if (v.listen >= 0) {
			bool stop = false;
			int e = listOrder[v.listen];
			if (touchedWhileListening) {
				/* a tap: an action or held button has no button; the hotkey button stays */
				if (e >= E_HOLD) v.hold[e - E_HOLD] = -1;
				else if (e != E_MOD) v.btn[e - E_ACT] = -1;
				v.note[0] = 0;
				stop = true;
			} else {
				for (int b = 0; b < B_COUNT; ++b) {
					if (!PRESSED(b)) continue;
					/* (the left stick working as the D-pad: the stick, not the D-pad) */
					if (b >= B_UP && b <= B_RIGHT && btnNow[B_LS_UP + b - B_UP]) continue;
					v.note[0] = 0;
					stop = assign(&v, v.listen, b);
					if (!stop) BLOCK_HELD(), listenAt = now; /* (and ask again) */
					else if (e >= E_ACT && e < E_HOLD && !btn_reaches_game(cfg, b)) v.ask = v.listen, v.askBtn = b, v.askSel = 0;
					break;
				}
				if (!stop && !v.touch) {
					v.secondsLeft = 10 - (int) ((now - listenAt) / 1000);
					if (v.secondsLeft <= 0) stop = true;
				}
			}
			if (stop) {
				v.listen = -1, v.secondsLeft = -1;
				BLOCK_HELD();
			}
		} else {
			int act = -1;
			if (tapped >= 0) v.sel = act = tapped;
			{
				for (int k = 0; k < 2; ++k) {
					int d = k ? B_DOWN : B_UP;
					held[k] = btnNow[d] && !blocked[d] ? held[k] + 1 : 0;
					if (held[k] == 1 || (held[k] > 20 && held[k] % 4 == 0)) {
						if (v.sel >= P_RESET) v.sel = k ? v.sel : nList - 1;
						else v.sel = k ? (v.sel + 1 >= nList ? P_RESET : v.sel + 1) : (v.sel == 0 ? P_DONE : v.sel - 1);
						v.note[0] = 0;
						keep_visible(&v);
					}
				}
				if (v.sel >= P_RESET && (PRESSED(B_LEFT) || PRESSED(B_RIGHT))) v.sel = v.sel == P_DONE ? P_RESET : P_DONE;
				if (PRESSED(B_A)) act = v.sel;
				if (PRESSED(B_B) || PRESSED(B_START)) act = P_DONE;
			}
			if (act == P_DONE) {
				finished = true;
			} else if (act == P_RESET) {
				Config d;
				config_defaults(&d);
				resolve_all(&d, &v);
				snprintf(v.note, sizeof(v.note), tr("Back to %s and the buttons it started with"), tr(HOME_TITLE));
			} else if (act >= 0) {
				v.listen = act;
				v.note[0] = 0;
				BLOCK_HELD();
				listenAt = now;
			}
		}

		ui_clear();
		ui_draw_backdrop();
		draw(ui_touch_screen(), &v); /* (on the menu's screen only, as Settings is) */
		ui_present();
		SDL_Delay(15);
	}
	if (v.mod != start.mod || memcmp(v.btn, start.btn, sizeof(v.btn)) || memcmp(v.hold, start.hold, sizeof(v.hold)) ||
	    memcmp(v.alone, start.alone, sizeof(v.alone))) save(cfg, &v);
	/* the press that closed it shouldn't do anything in the game list */
	ui_read_buttons();
	ui_read_buttons();
#undef BLOCK_HELD
#undef PRESSED
}

/* a button as help text names it: "HOME", "A", "D-pad up", "left stick up" */
const char* hotkeys_button_name(int b, char* out, size_t n) {
	if (b < 0) {
		snprintf(out, n, "%s", tr("a button set in Hotkeys (none yet)"));
		return out;
	}
	const char* nm = hotkeyBtnNames[b];
#ifdef __ANDROID__
	if (b == B_HOME) nm = "back";
#endif
	static const char* const dirs[4][2] = { { "up", N_("D-pad up") }, { "down", N_("D-pad down") }, { "left", N_("D-pad left") }, { "right", N_("D-pad right") } };
	static const char* const sticks[8][2] = { { "ls_up", N_("left stick up") }, { "ls_down", N_("left stick down") }, { "ls_left", N_("left stick left") },
		                                      { "ls_right", N_("left stick right") }, { "rs_up", N_("right stick up") }, { "rs_down", N_("right stick down") },
		                                      { "rs_left", N_("right stick left") }, { "rs_right", N_("right stick right") } };
	const char* word = NULL;
	for (int i = 0; i < 4; ++i)
		if (!strcmp(nm, dirs[i][0])) word = dirs[i][1];
	for (int i = 0; i < 8; ++i)
		if (!strcmp(nm, sticks[i][0])) word = sticks[i][1];
	if (word) {
		snprintf(out, n, "%s", tr(word));
	} else {
		snprintf(out, n, "%s", nm);
		for (char* q = out; *q; ++q) *q = (char) toupper((unsigned char) *q);
	}
	/* HW-18: the New 3DS's names (HOME is ZL, R2 ZR, the left stick the Circle Pad) */
	const char* c = i18n_ctr_words(out);
	if (c != out) snprintf(out, n, "%s", c);
	return out;
}

/* A help text with the player's own hotkeys in it (issue #112): {toggle}, {swap}, {shader}, {bar},
 * {save}, {load}, {quit}, {game} become the hotkey button and the action's ("HOME + A", or
 * "no hotkey set"), {ff} and {rewind} the button held for them. The text is translated first. */
const char* hotkeys_text(const Config* cfg, const char* in, char* out, size_t n) {
	static const struct { const char* tok; int act; } acts[] = {
		{ "{toggle}", HK_TOGGLE }, { "{swap}", HK_SWAP }, { "{shader}", HK_SHADER }, { "{bar}", HK_BAR },
		{ "{save}", HK_SAVE }, { "{load}", HK_LOAD }, { "{quit}", HK_QUIT }, { "{game}", HK_GAME },
	};
	if (!in || !strchr(in, '{')) return in;
	int mod, btn[HK_COUNT], hold[HOLD_COUNT];
	hotkeys_resolve(cfg, &mod, btn, false);
	hotkeys_resolve_holds(cfg, mod, hold, false);
	size_t o = 0;
	out[0] = 0;
	for (const char* p = in; *p && o + 1 < n;) {
		char word[192] = "";
		size_t used = 0;
		if (*p == '{') {
			for (size_t i = 0; i < sizeof(acts) / sizeof(acts[0]) && !used; ++i) {
				size_t l = strlen(acts[i].tok);
				if (strncmp(p, acts[i].tok, l)) continue;
				used = l;
				char a[64], b[64];
				if (mod < 0 || btn[acts[i].act] < 0) snprintf(word, sizeof(word), "%s", tr("a hotkey (none set yet)"));
				else snprintf(word, sizeof(word), "%s + %s", hotkeys_button_name(mod, a, sizeof(a)), hotkeys_button_name(btn[acts[i].act], b, sizeof(b)));
			}
			if (!used && !strncmp(p, "{ff}", 4)) used = 4, hotkeys_button_name(hold[HOLD_FF], word, sizeof(word));
			if (!used && !strncmp(p, "{rewind}", 8)) used = 8, hotkeys_button_name(hold[HOLD_REWIND], word, sizeof(word));
		}
		if (used) {
			o += (size_t) snprintf(out + o, n - o, "%s", word);
			if (o >= n) o = n - 1;
			p += used;
		} else {
			out[o++] = *p++;
			out[o] = 0;
		}
	}
	return out;
}
