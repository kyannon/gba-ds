/* What both emulators' emu_cheats_add (src/emu.c, 3ds/emu/emu_armgba.c) check
 * in a cheat's code before they take it. */
#ifndef GBADS_CHEATCODE_H
#define GBADS_CHEATCODE_H

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

static inline bool cheat_is_hex(const char* s, size_t n) {
	for (size_t i = 0; i < n; ++i) {
		if (!isxdigit((unsigned char) s[i])) return false;
	}
	return true;
}

/* A cheat with "ADDRESS:VALUE" codes (issue #175) is new code for the game as
 * often as not, and half of it would crash: every word has to be one (8
 * digits, ':', then 2, 4 or 8), or none of the cheat is used. True for a
 * cheat with no such codes. */
static inline bool cheat_raw_fit(const char* code) {
	if (!strchr(code, ':')) return true;
	for (const char* p = code;;) {
		while (*p == '+' || isspace((unsigned char) *p)) ++p;
		if (!*p) return true;
		size_t len = strcspn(p, "+ \t\r\n\v\f");
		if ((len != 11 && len != 13 && len != 17) || p[8] != ':' || !cheat_is_hex(p, 8) || !cheat_is_hex(p + 9, len - 9)) return false;
		p += len;
	}
}

#endif
