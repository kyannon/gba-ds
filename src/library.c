#include "library.h"
#include "trace.h"
#include "android.h"
#include "paths.h"
#include "profiles.h"
#include "patch.h"
#include "i18n.h"
#include "ui.h"
#include "logo.h"
#include "brand.h"
#include "emu.h"
#include "esde.h"
#include "esinteg.h"
#include "hotkeys.h"
#include "folderpick.h"
#include "colorpick.h"
#include "bezel.h"
#include "mapper.h"
#include "ra.h"
#include "update.h"
#include "clocks.h"
#include "game.h"
#include "pixfont.h"
#include "cheats.h"
#include "chtdl.h"
#include "patchlist.h"


#include <ctype.h>
#include <dirent.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <math.h>
#ifndef __wasi__
#include <sys/resource.h>
#include <sys/syscall.h>
#endif

typedef struct {
	char path[1024];
	char name[256]; /* (room for any file's name: NT_FILE shows it whole) */
	char tags[256];  /* the tags in its file's name, "(USA) [v1.2]" (NT_TAGS: after its title, GEN-33), or "" */
	char shown[400]; /* its title with them (entry_title) */
	char code[5];
	bool supported;
	int flag; /* BRAND_FLAG_* shown on the tile, or -1 (only one region of this game) */
	long long size, mtime; /* the file's, from the scan (its ROM checksum's cache key; with a patch
	                        * file beside it, their sizes added and the later time) */
	char patch[512]; /* the names of the patches it's played with (GEN-9: beside it, then switched on; " + " between), or "" */
	PatchChoice patchOn; /* the ones switched on in its patches folder */
	bool fav;            /* a favorite: listed first, whatever the sort */
	long long played;    /* when it was last started (seconds), 0: never */
	const char* title;    /* the name it's sorted by (titles_for_sort), NULL: name (the entries move) */
	const char* modTitle; /* a romhack's own title (GEN-33: entry_title), NULL: none, or not known yet */
	unsigned modAsked;    /* ui_file_crc_generation() + 1 as it was last looked for, 0: never, MOD_NONE: known */
	signed char custom;  /* 3DS: whether it has a logo of the player's own or a scraped one: 0 not asked yet, 1 no, 2 yes */
} GameEntry;

static GameEntry* games;
static int nGames, capGames;

/* An array grown to hold n + 1 elements (doubling from `first`): the array,
 * or NULL (the old one, still there, left as it was) when there's no memory. */
static void* grow(void* p, int* cap, int n, size_t elem, int first) {
	if (n < *cap) return p;
	int c = *cap ? *cap * 2 : first;
	void* q = realloc(p, elem * (size_t) c);
	if (q) *cap = c;
	return q;
}

/* (the accent's colours: Settings > Display > Color) */
#define C_BG ui_accent_color(AC_BG)
#define C_HEADER ui_accent_color(AC_HEADER)
#define C_ROW ui_accent_color(AC_ROW)
#define C_SEL ui_accent_color(AC_BTN_SEL)
static const SDL_Color C_TEXT = { 236, 236, 244, 255 };
static const SDL_Color C_DIM = { 140, 140, 172, 255 };
#define C_GOLD ui_accent_color(AC_HI)
static const SDL_Color C_TAG = { 52, 120, 96, 255 };

/* Favorites and when each game was last played, kept by ROM path in
 * <state_dir>/favorites.txt (one path a line) and played.txt ("seconds path"
 * a line). They stay when a game isn't listed for a while (Supported / All,
 * a folder that's away). The list's order: favorites first, then A to Z or
 * the most recently played first (the ones never played after them, A to Z),
 * by library_sort. */
typedef struct {
	char path[1024];
	bool fav;
	long long played;
} Mark;
static Mark* marks;
static int nMarks, capMarks;
static bool marksLoaded;
static int sortMode; /* 0: A to Z, 1: recently played */

static Mark* mark_find(const char* path, bool create) {
	for (int i = 0; i < nMarks; ++i)
		if (!strcmp(marks[i].path, path)) return &marks[i];
	if (!create) return NULL;
	Mark* grown = grow(marks, &capMarks, nMarks, sizeof(*marks), 64);
	if (!grown) {
		static Mark spare; /* (no memory: the mark isn't kept) */
		memset(&spare, 0, sizeof(spare));
		return &spare;
	}
	marks = grown;
	Mark* m = &marks[nMarks++];
	memset(m, 0, sizeof(*m));
	snprintf(m->path, sizeof(m->path), "%s", path);
	return m;
}

static void marks_load(const Config* cfg) {
	if (marksLoaded) return;
	marksLoaded = true;
	char file[1100], line[1100];
	snprintf(file, sizeof(file), "%s/favorites.txt", cfg->stateDir);
	FILE* f = fopen(file, "r");
	if (f) {
		while (fgets(line, sizeof(line), f)) {
			line[strcspn(line, "\r\n")] = 0;
			if (line[0]) mark_find(line, true)->fav = true;
		}
		fclose(f);
	}
	snprintf(file, sizeof(file), "%s/played.txt", cfg->stateDir);
	f = fopen(file, "r");
	if (f) {
		while (fgets(line, sizeof(line), f)) {
			line[strcspn(line, "\r\n")] = 0;
			char* sp = strchr(line, ' ');
			if (!sp || !sp[1]) continue;
			*sp = 0;
			mark_find(sp + 1, true)->played = atoll(line);
		}
		fclose(f);
	}
}

static void marks_save(const Config* cfg) {
	char file[1100];
	snprintf(file, sizeof(file), "%s/favorites.txt", cfg->stateDir);
	FILE* f = fopen(file, "w");
	if (f) {
		for (int i = 0; i < nMarks; ++i)
			if (marks[i].fav) fprintf(f, "%s\n", marks[i].path);
		fclose(f);
	}
	snprintf(file, sizeof(file), "%s/played.txt", cfg->stateDir);
	f = fopen(file, "w");
	if (f) {
		for (int i = 0; i < nMarks; ++i)
			if (marks[i].played > 0) fprintf(f, "%lld %s\n", marks[i].played, marks[i].path);
		fclose(f);
	}
}

void library_note_played(const Config* cfg, const char* rom) {
	marks_load(cfg);
	char full[1024];
	snprintf(full, sizeof(full), "%s", rom);
#if !defined(__3DS__) && !defined(__wasi__)
	char* real = rom[0] == '/' ? NULL : realpath(rom, NULL); /* (the list's paths are whole ones) */
	if (real) snprintf(full, sizeof(full), "%s", real);
	free(real);
#endif
	mark_find(full, true)->played = (long long) time(NULL);
	marks_save(cfg);
	fprintf(stderr, "last played: noted for %s\n", full);
}

static int cmp_games(const void* a, const void* b) {
	const GameEntry *x = a, *y = b;
	if (x->fav != y->fav) return x->fav ? -1 : 1;
	if (sortMode == 1 && x->played != y->played) return x->played > y->played ? -1 : 1;
	int c = strcasecmp(x->title ? x->title : x->name, y->title ? y->title : y->name); /* (as shown: GEN-33) */
	if (!c) c = strcasecmp(x->tags, y->tags);
	if (!c) c = strcasecmp(x->name, y->name);
	return c ? c : strcmp(x->path, y->path);
}

static void titles_for_sort(void);
static void sort_games(const Config* cfg) {
	marks_load(cfg);
	for (int i = 0; i < nGames; ++i) {
		const Mark* m = mark_find(games[i].path, false);
		games[i].fav = m && m->fav;
		games[i].played = m ? m->played : 0;
	}
	/* a game started from another launcher can have its path written another way (a link, /sdcard): the same file */
	for (int k = 0; k < nMarks; ++k) {
		const char* slash = strrchr(marks[k].path, '/');
		const char* name = slash ? slash + 1 : marks[k].path;
		bool listed = !marks[k].played;
		for (int i = 0; i < nGames && !listed; ++i) listed = !strcmp(games[i].path, marks[k].path);
		for (int i = 0; i < nGames && !listed; ++i) {
			const char* g = strrchr(games[i].path, '/');
			struct stat a, b;
			if (strcmp(g ? g + 1 : games[i].path, name) || games[i].played >= marks[k].played) continue;
			if (stat(games[i].path, &a) == 0 && stat(marks[k].path, &b) == 0 && a.st_dev == b.st_dev && a.st_ino == b.st_ino) games[i].played = marks[k].played;
		}
	}
	titles_for_sort();
	qsort(games, nGames, sizeof(*games), cmp_games);
}

/* Game codes of the ROMs, remembered by path, size and date: reading one
 * means opening the file (unpacking the whole ROM for a .7z), which adds up
 * in a big library, above all on Android's shared storage (issue #49).
 * Saved as <state_dir>/codes.cache, lines "size mtime code path" (before
 * v1.5.3: archives.cache, archives only, read when codes.cache isn't there). */
typedef struct {
	long long size, mtime;
	char code[5];
	char path[1024];
	bool used;
} CodeCache;
static CodeCache* codeCache;
static int nCodeCache, capCodeCache;
static bool codeCacheDirty;
static int* codeIndex; /* open addressing over codeCache by path: -1 empty */
static int nCodeIndex;  /* (a power of two, at least twice nCodeCache) */

static unsigned path_hash(const char* s) {
	unsigned h = 2166136261u;
	while (*s) h = (h ^ (unsigned char) *s++) * 16777619u;
	return h;
}

static void code_index_put(int i) {
	unsigned m = (unsigned) nCodeIndex - 1, k = path_hash(codeCache[i].path) & m;
	while (codeIndex[k] >= 0) k = (k + 1) & m;
	codeIndex[k] = i;
}

/* (no memory for it: not remembered, read again next time) */
static void code_cache_add(const CodeCache* c) {
	CodeCache* grown = grow(codeCache, &capCodeCache, nCodeCache, sizeof(*codeCache), 256);
	if (!grown) return;
	codeCache = grown;
	if ((nCodeCache + 1) * 2 > nCodeIndex) {
		/* (the index made again, twice as big, before anything is let go) */
		int n = nCodeIndex ? nCodeIndex * 2 : 512;
		while ((nCodeCache + 1) * 2 > n) n *= 2;
		int* index = malloc(sizeof(*index) * (size_t) n);
		if (!index) return;
		free(codeIndex);
		codeIndex = index, nCodeIndex = n;
		codeCache[nCodeCache++] = *c;
		for (int i = 0; i < nCodeIndex; ++i) codeIndex[i] = -1;
		for (int i = 0; i < nCodeCache; ++i) code_index_put(i);
	} else {
		codeCache[nCodeCache++] = *c;
		code_index_put(nCodeCache - 1);
	}
}

static CodeCache* code_cache_find(const char* path) {
	if (!nCodeIndex) return NULL;
	unsigned m = (unsigned) nCodeIndex - 1;
	for (unsigned k = path_hash(path) & m; codeIndex[k] >= 0; k = (k + 1) & m) {
		if (!strcmp(codeCache[codeIndex[k]].path, path)) return &codeCache[codeIndex[k]];
	}
	return NULL;
}

static bool code_cache_read(const char* path) {
	FILE* f = fopen(path, "r");
	if (!f) return false;
	char line[1200];
	while (fgets(line, sizeof(line), f)) {
		CodeCache c = { 0 };
		int off = 0;
		if (sscanf(line, "%lld %lld %4s %n", &c.size, &c.mtime, c.code, &off) < 3 || !off) continue;
		line[strcspn(line, "\n")] = 0;
		snprintf(c.path, sizeof(c.path), "%s", line + off);
		if (!code_cache_find(c.path)) code_cache_add(&c);
	}
	fclose(f);
	return true;
}

static void code_cache_load(const Config* cfg) {
	free(codeCache);
	free(codeIndex);
	codeCache = NULL;
	codeIndex = NULL;
	nCodeCache = capCodeCache = nCodeIndex = 0;
	codeCacheDirty = false;
	char path[1100];
	snprintf(path, sizeof(path), "%s/codes.cache", cfg->stateDir);
	if (!code_cache_read(path)) {
		snprintf(path, sizeof(path), "%s/archives.cache", cfg->stateDir);
		codeCacheDirty = code_cache_read(path); /* (written again as codes.cache) */
	}
}

static bool codeCacheAll;      /* every entry written, not only the ones this scan met (a save part-way) */
static const Config* scanCfg;  /* (set by scan) */
static void code_cache_save(const Config* cfg) {
	bool unused = false;
	for (int i = 0; i < nCodeCache; ++i) unused |= !codeCache[i].used;
	if (!codeCacheDirty && !unused) return;
	char path[1100];
	snprintf(path, sizeof(path), "%s/codes.cache", cfg->stateDir);
	FILE* f = fopen(path, "w");
	if (!f) return;
	for (int i = 0; i < nCodeCache; ++i) {
		if (codeCache[i].used || codeCacheAll) fprintf(f, "%lld %lld %s %s\n", codeCache[i].size, codeCache[i].mtime, codeCache[i].code, codeCache[i].path);
	}
	fclose(f);
}

/* The 4-letter game code from the ROM header (offset 0xAC). */
static bool game_code(const char* path, const struct stat* st, char code[5]) {
	CodeCache* c = code_cache_find(path);
	/* ("____", no code in its header, is looked at again if it's the size of a dump known by its
	 * CRC32 (profile_codeless_size): a newer build may know it. Other sizes are kept. A Game Boy
	 * game's code that a profile claims is looked at again too: a newer build's profile may have
	 * moved another game that came to the same code onto one of its own, GB-15.) */
	if (c && c->size == (long long) st->st_size && c->mtime == (long long) st->st_mtime &&
	    (strcmp(c->code, "____") || !profile_codeless_size(st->st_size)) && profile_gb_claim(c->code, 0) == 0) {
		c->used = true;
		memcpy(code, c->code, 5);
		return true;
	}
	if (emu_is_archive_name(path) && st->st_size >= 64 * 1024 * 1024) /* (before it's opened: the last line if it never ends) */
		fprintf(stderr, "library: looking in %s (%lld MB)\n", path, (long long) st->st_size / (1024 * 1024));
	Uint32 t0 = SDL_GetTicks();
	bool found = emu_rom_file_code(path, code);
	Uint32 took = SDL_GetTicks() - t0;
	if (took >= 1000) fprintf(stderr, "library: %s took %u ms to look at\n", path, (unsigned) took); /* (issue #171) */
	if (!found) {
		if (emu_is_archive_name(path)) fprintf(stderr, "library: no GBA or Game Boy ROM in %s\n", path);
		return false;
	}
	for (int i = 0; i < 4; ++i) {
		if (!code[i] || !isprint((unsigned char) code[i])) code[i] = '_';
	}
	if (c) { /* (the file changed) */
		c->size = st->st_size, c->mtime = st->st_mtime, c->used = true;
		memcpy(c->code, code, 5);
	} else {
		CodeCache n = { st->st_size, st->st_mtime, "", "", true };
		memcpy(n.code, code, 5);
		snprintf(n.path, sizeof(n.path), "%s", path);
		code_cache_add(&n);
	}
	codeCacheDirty = true;
	/* (kept as it goes: a first reading of a large folder that's cut
	 * short isn't started over: the 3DS's SD card, or an app closed part way, issue #171) */
	static int unsaved;
	if (++unsaved >= 100 && scanCfg) {
		unsaved = 0;
		codeCacheAll = true;
		code_cache_save(scanCfg);
		codeCacheAll = false;
		codeCacheDirty = true;
	}
	return true;
}

/* Folders read in this scan, by identity: the same folder can be listed
 * twice under different names (Android's shared storage ignores case, so
 * ROMs/gba is ROMs/GBA; a symlink; a repeated rom_dir entry). With their
 * times, and the rom_dir folders that couldn't be read: back from a game,
 * the list is kept as it is when none of them changed (issue #49). */
#define SCANNED_MAX 256
static struct {
	dev_t dev;
	ino_t ino;
	long long mtime, mtimeNs; /* (-1: wasn't there) */
	char path[1024];
} seenDirs[SCANNED_MAX];
static int nSeenDirs;
static bool seenOverflow; /* (more folders than that: always scanned again) */

static void dir_time(const struct stat* st, long long* s, long long* ns) {
	*s = (long long) st->st_mtime;
#if defined(__linux__) || defined(__ANDROID__) || defined(__wasi__)
	*ns = (long long) st->st_mtim.tv_nsec;
#else
	*ns = 0;
#endif
}

static void dir_note(const char* d, const struct stat* st) {
	if (nSeenDirs >= SCANNED_MAX) {
		seenOverflow = true;
		return;
	}
	seenDirs[nSeenDirs].dev = st ? st->st_dev : 0;
	seenDirs[nSeenDirs].ino = st ? st->st_ino : 0;
	if (st) dir_time(st, &seenDirs[nSeenDirs].mtime, &seenDirs[nSeenDirs].mtimeNs);
	else seenDirs[nSeenDirs].mtime = seenDirs[nSeenDirs].mtimeNs = -1;
	snprintf(seenDirs[nSeenDirs].path, sizeof(seenDirs[0].path), "%s", d);
	++nSeenDirs;
}

static bool dir_seen(const char* d, const struct stat* st) {
	for (int i = 0; i < nSeenDirs; ++i) {
		if (seenDirs[i].mtime < 0) continue;
		/* (a system that gives folders no inode numbers, as the 3DS's SD card: by name) */
		if (!st->st_ino ? !strcmp(seenDirs[i].path, d) : seenDirs[i].dev == st->st_dev && seenDirs[i].ino == st->st_ino) return true;
	}
	return false;
}

/* What the last full scan listed with (anything else: scan again) */
static bool scanned;
static char scannedRomDir[sizeof(((Config*) 0)->romDir)];
static bool scannedShowAll;
static int scannedNameTags;

/* ---- the three systems' folders (GEN-41) ---- */
enum { SYS_GBA, SYS_GB, SYS_GBC, SYS_COUNT };
#define SYS_DIRS_MAX 2200 /* (a default for each of the GBA folders) */

bool library_folders_picked_only(void) {
#ifdef __ANDROID__
	return true;
#else
	const char* v = getenv("GBADS_FOLDERS_PICKED"); /* (tests: as on Android) */
	return v && v[0] == '1';
#endif
}

static bool dir_there(const char* d) {
	struct stat st;
	return stat(d, &st) == 0 && S_ISDIR(st.st_mode);
}

static void dirs_add(char* out, size_t n, const char* d) {
	size_t l = strlen(out);
	if (l + strlen(d) + 2 <= n) snprintf(out + l, n - l, "%s%s", l ? ":" : "", d);
}

/* Where a system's games are by default: beside each GBA folder named gba, a gb or a gbc folder in its
 * letter case (GBA / Gba / gba), as EmulationStation, BananaOS and the Stock Linux OS lay them out. */
static void dirs_beside(const char* gba, int sys, char* out, size_t n) {
	char dirs[1024];
	snprintf(dirs, sizeof(dirs), "%s", gba);
	char* save;
	for (char* d = strtok_r(dirs, ":", &save); d; d = strtok_r(NULL, ":", &save)) {
		size_t l = strlen(d);
		while (l > 1 && d[l - 1] == '/') d[--l] = 0;
		char* slash = strrchr(d, '/');
		char* name = slash ? slash + 1 : d;
		if (strcasecmp(name, "gba")) continue;
		bool upper = isupper((unsigned char) name[1]), first = isupper((unsigned char) name[0]);
		char leaf[8], path[1100];
		snprintf(leaf, sizeof(leaf), "%s", sys == SYS_GB ? "gb" : "gbc");
		for (char* c = leaf; *c; ++c)
			if (upper || (first && c == leaf)) *c = (char) toupper((unsigned char) *c);
		snprintf(path, sizeof(path), "%.*s%s", (int) (name - d), d, leaf);
		dirs_add(out, n, path);
	}
}

static bool dirs_there(const char* list, char* shown, size_t n);
/* A system's folders, ':' between them: the ones chosen, else the defaults ("" where there are none, always
 * so on Android). gba: the GBA folders in use; usual: the ones used if none is chosen. */
static void system_dirs(const char* chosen, const char* gba, const char* usual, int sys, char* out, size_t n) {
	out[0] = 0;
	if (sys == SYS_GBA) snprintf(out, n, "%s", gba);
	else if (chosen[0]) snprintf(out, n, "%s", chosen);
	else if (!library_folders_picked_only()) {
		dirs_beside(gba, sys, out, n);
		if (dirs_there(out, NULL, 0)) return;
		/* (a GBA folder chosen somewhere else: the system's own place) */
		char other[SYS_DIRS_MAX] = "";
		dirs_beside(usual, sys, other, sizeof(other));
		if (!out[0] || dirs_there(other, NULL, 0)) snprintf(out, n, "%s", other);
	}
}
static void cfg_dirs(const Config* cfg, int sys, char* out, size_t n) {
	system_dirs(sys == SYS_GB ? cfg->gbDir : cfg->gbcDir, cfg->romDir, cfg->romDefault, sys, out, n);
}

/* is any of them there? shown (when given): those that are, else the first */
static bool dirs_there(const char* list, char* shown, size_t n) {
	char dirs[SYS_DIRS_MAX];
	snprintf(dirs, sizeof(dirs), "%s", list);
	bool any = false;
	if (shown) shown[0] = 0;
	char *save, *d = strtok_r(dirs, ":", &save), *first = d;
	for (; d; d = strtok_r(NULL, ":", &save)) {
		if (!dir_there(d)) continue;
		any = true;
		if (shown) dirs_add(shown, n, d);
	}
	if (shown && !any && first) snprintf(shown, n, "%s", first);
	return any;
}

/* The system a file is for by its ending; -1: an archive, whose game's own header says (its code) */
static int name_system(const char* name) {
	const char* ext = strrchr(name, '.');
	if (!ext || emu_is_archive_name(name)) return -1;
	if (!strcasecmp(ext, ".gb") || !strcasecmp(ext, ".sgb") || !strcasecmp(ext, ".dmg")) return SYS_GB;
	if (!strcasecmp(ext, ".gbc") || !strcasecmp(ext, ".cgb")) return SYS_GBC;
	return SYS_GBA;
}

/* The folder being read is this system's; while only counting (count_system), what's found in it */
static int scanSys;
static bool scanCounting;
static int countSupported, countAll;

/* Does a game of this system belong in the list, from the folder being read? In a Game Boy or Game Boy Color
 * folder, both kinds do (a black-and-white cartridge with colours is in either); in the GBA one, a Game Boy
 * game only while its own system is on. */
static bool system_listed(const Config* cfg, int sys) {
	if (scanSys != SYS_GBA) return sys != SYS_GBA;
	return sys == SYS_GBA || (!scanCounting && (sys == SYS_GB ? cfg->scanGb : cfg->scanGbc));
}

static char scannedSystems[2100];
static void systems_key(const Config* cfg, char* out, size_t n) {
	snprintf(out, n, "%d%d|%s|%s", cfg->scanGb, cfg->scanGbc, cfg->gbDir, cfg->gbcDir);
}

/* Has anything the list was made from changed since the last scan? */
static bool library_changed(const Config* cfg) {
	char key[sizeof(scannedSystems)];
	systems_key(cfg, key, sizeof(key));
	if (strcmp(key, scannedSystems)) return true;
	if (!scanned || seenOverflow || strcmp(scannedRomDir, cfg->romDir) || scannedShowAll != cfg->showAll ||
	    scannedNameTags != cfg->nameTags)
		return true;
	for (int i = 0; i < nSeenDirs; ++i) {
		struct stat st;
		bool there = stat(seenDirs[i].path, &st) == 0 && S_ISDIR(st.st_mode);
		if (!there || seenDirs[i].mtime < 0) {
			if (there != (seenDirs[i].mtime >= 0)) return true;
			continue;
		}
		long long t, ns;
		dir_time(&st, &t, &ns);
		if (st.st_dev != seenDirs[i].dev || st.st_ino != seenDirs[i].ino || t != seenDirs[i].mtime || ns != seenDirs[i].mtimeNs)
			return true;
	}
	return false;
}

/* A slow scan (a big library, a slow card) shows that it's under way
 * instead of a black screen (issue #49): from 0.3 s in, ten times a second. */
static Uint32 scanStart, scanDrawn;
static int scanFiles;
static void scan_progress(void);

/* Drops the tags from a file name, "(USA)", "(En,Fr,De)", "[!]" and the
 * like (name_tags = 1 keeps them): the flag tells regional copies apart.
 * A name that is nothing but tags is left as it is. */
static void strip_tags(char* name) {
	char out[sizeof(((GameEntry*) 0)->name)];
	size_t n = 0;
	int depth = 0;
	for (const char* p = name; *p && n + 1 < sizeof(out); ++p) {
		if (*p == '(' || *p == '[') ++depth;
		else if ((*p == ')' || *p == ']') && depth) --depth;
		else if (!depth) out[n++] = *p;
	}
	out[n] = 0;
	/* collapse the spaces the tags leave behind */
	char* o = out;
	for (char* q = out; *q; ++q) {
		if (*q == ' ' && (o == out || o[-1] == ' ')) continue;
		*o++ = *q;
	}
	while (o > out && (o[-1] == ' ' || o[-1] == '-')) --o;
	*o = 0;
	if (out[0]) strcpy(name, out);
}

/* The tags strip_tags drops, a space between: "Game (USA) [v1.2]" gives "(USA) [v1.2]" */
static void take_tags(const char* name, char* out, size_t size) {
	size_t n = 0;
	int depth = 0;
	for (const char* p = name; *p && n + 2 < size; ++p) {
		if (*p == '(' || *p == '[') {
			if (!depth++ && n) out[n++] = ' ';
		}
		if (depth) out[n++] = *p;
		if ((*p == ')' || *p == ']') && depth) --depth;
	}
	out[n] = 0;
}

#ifdef __3DS__
#include "host.h"
#endif
#ifdef __3DS__
/* The state folder's list, read once a scan: which games have a patch choice
 * kept there is answered from it, not by asking the SD card for each game. */
static HostEntry* stateList;
static int stateCount;
/* The folder being scanned's list (NULL outside a scan) */
static const HostEntry* dirList;
static int dirCount;

static bool listed(const HostEntry* list, int count, const char* name) {
	for (int i = 0; i < count; ++i) {
		if (!strcasecmp(list[i].name, name)) return true;
	}
	return false;
}

/* Is there a patch file beside this game (its name with a patch's ending)? */
static bool patch_listed(const HostEntry* list, int count, const char* file) {
	static const char* const exts[] = { ".ips", ".ups", ".bps" };
	char name[300];
	const char* dot = strrchr(file, '.');
	int stem = dot ? (int) (dot - file) : (int) strlen(file);
	for (int i = 0; i < 3; ++i) {
		snprintf(name, sizeof(name), "%.*s%s", stem, file, exts[i]);
		if (listed(list, count, name)) return true;
	}
	return false;
}
#endif

/* Its patches (GEN-9): beside it, and the ones switched on in its folder;
 * their sizes and times (and the choice's) in its ROM checksum's key.
 * `file` is the ROM's file name. */
static void entry_patches(const Config* cfg, GameEntry* g, const char* file, long long size, long long mtime) {
	g->size = size;
	g->mtime = mtime;
	g->patch[0] = 0;
	char pp[1100];
	struct stat ps;
#ifdef __3DS__
	/* (in a scan, from the folder's list: asking the SD card for each game takes the 3DS a while) */
	if ((!dirList || patch_listed(dirList, dirCount, file)) && patch_find(g->path, pp, sizeof(pp)) && stat(pp, &ps) == 0) {
#else
	if (patch_find(g->path, pp, sizeof(pp)) && stat(pp, &ps) == 0) {
#endif
		snprintf(g->patch, sizeof(g->patch), "%s", patch_name(pp));
		g->size += (long long) ps.st_size;
		if ((long long) ps.st_mtime > g->mtime) g->mtime = (long long) ps.st_mtime;
	}
	GamePaths gpx;
	char base[256];
	snprintf(base, sizeof(base), "%s", file);
	char* dot = strrchr(base, '.');
	if (dot) *dot = 0;
	snprintf(gpx.patches, sizeof(gpx.patches), "%s/%s.patches", cfg->stateDir, base);
#ifdef __3DS__
	{
		char choice[300];
		snprintf(choice, sizeof(choice), "%s.patches", base);
		if (!dirList || listed(stateList, stateCount, choice)) patch_choice_load(gpx.patches, &g->patchOn);
	}
#else
	patch_choice_load(gpx.patches, &g->patchOn);
#endif
	if (g->patchOn.nOn) {
		char dir[1024], pf[1400];
		patch_folder(cfg, g->path, g->code, dir, sizeof(dir), false);
		bool any = false;
		for (int i = 0; i < g->patchOn.nOn; ++i) {
			snprintf(pf, sizeof(pf), "%s/%s", dir, g->patchOn.on[i]);
			if (stat(pf, &ps) != 0) continue;
			size_t l = strlen(g->patch);
			snprintf(g->patch + l, sizeof(g->patch) - l, "%s%s", l ? " + " : "", g->patchOn.on[i]);
			g->size += (long long) ps.st_size;
			if ((long long) ps.st_mtime > g->mtime) g->mtime = (long long) ps.st_mtime;
			any = true;
		}
		/* (the choice's time too: the same patches in another order) */
		if (any && stat(gpx.patches, &ps) == 0 && (long long) ps.st_mtime > g->mtime) g->mtime = (long long) ps.st_mtime;
	}
}

static void scan_dir(Config* cfg, const char* d, int depth) {
	struct stat ds;
	if (stat(d, &ds) != 0 || !S_ISDIR(ds.st_mode)) {
		if (depth == 0) {
			fprintf(stderr, "library: cannot open %s\n", d);
			dir_note(d, NULL); /* (listed if it turns up) */
		}
		return;
	}
	if (dir_seen(d, &ds)) {
		fprintf(stderr, "library: %s already listed\n", d);
		return;
	}
#ifdef __3DS__
	/* The folder's list in one go, with each file's size (host_read_dir):
	 * asking the SD card about them one at a time takes the 3DS minutes
	 * for a large folder. */
	HostEntry* list = NULL;
	Uint32 listT = SDL_GetTicks();
	int count = host_read_dir(d, &list);
	fprintf(stderr, "library: %s: %d entries listed in %u ms\n", d, count, SDL_GetTicks() - listT);
	if (count < 0) {
		if (depth == 0) fprintf(stderr, "library: cannot open %s\n", d);
		dir_note(d, NULL);
		return;
	}
	dir_note(d, &ds);
	dirList = list, dirCount = count;
	struct dirent entry;
	struct dirent* de = &entry;
	for (int li = 0; li < count; ++li) {
		snprintf(de->d_name, sizeof(de->d_name), "%s", list[li].name);
		if (de->d_name[0] == '.') continue;
		++scanFiles;
		scan_progress();
		char full[1024];
		snprintf(full, sizeof(full), "%s/%s", d, de->d_name);
		struct stat st;
		memset(&st, 0, sizeof(st));
		st.st_mode = list[li].dir ? S_IFDIR : S_IFREG;
		st.st_size = (off_t) list[li].size;
#else
	DIR* dir = opendir(d);
	if (!dir) {
		if (depth == 0) fprintf(stderr, "library: cannot open %s\n", d);
		dir_note(d, NULL);
		return;
	}
	dir_note(d, &ds);
	struct dirent* de;
	while ((de = readdir(dir))) {
		if (de->d_name[0] == '.') continue;
		++scanFiles;
		scan_progress();
		char full[1024];
		snprintf(full, sizeof(full), "%s/%s", d, de->d_name);
#ifdef DT_REG
		/* (a file that isn't a ROM, a save or a picture: no need to look at it) */
		if (de->d_type == DT_REG && !emu_is_rom_name(de->d_name)) continue;
#endif
		struct stat st;
		if (stat(full, &st) != 0) continue;
#endif
		if (S_ISDIR(st.st_mode)) {
			if (depth < 3 && strcasecmp(de->d_name, "images") && strcasecmp(de->d_name, "videos") &&
			    strcasecmp(de->d_name, "manuals")) {
				scan_dir(cfg, full, depth + 1);
#ifdef __3DS__
				dirList = list, dirCount = count; /* (back to this folder's) */
#endif
			}
			continue;
		}
		if (!emu_is_rom_name(de->d_name)) continue;
		int sys = name_system(de->d_name);
		if (sys >= 0 && !system_listed(cfg, sys)) continue;
		const char* ext = strrchr(de->d_name, '.');
		GameEntry g;
		memset(&g, 0, sizeof(g));
		snprintf(g.path, sizeof(g.path), "%s", full);
		if (!game_code(g.path, &st, g.code)) continue;
		if (sys < 0 && !system_listed(cfg, !profile_code_is_gb(g.code) ? SYS_GBA : g.code[0] == 'c' ? SYS_GBC : SYS_GB)) continue;
		g.supported = profile_find(g.code) != NULL;
#ifdef GBADS_SIDE_CODES
		/* a side build lists only its game's releases (the Makefile's SIDE_CODES) */
		if (!strstr(GBADS_SIDE_CODES, g.code)) continue;
#endif
		if (scanCounting) {
			++countAll;
			countSupported += g.supported;
			continue;
		}
		if (!g.supported && !cfg->showAll) continue; /* (before its patches are looked for: issue #49) */
		entry_patches(cfg, &g, de->d_name, (long long) st.st_size, (long long) st.st_mtime);
		int n = (int) (ext - de->d_name);
		if (n >= (int) sizeof(g.name)) n = sizeof(g.name) - 1;
		memcpy(g.name, de->d_name, n);
		if (cfg->nameTags != NT_FILE) { /* (Full filename: exactly as it is, GEN-33) */
			for (char* c = g.name; *c; ++c) {
				if (*c == '_') *c = ' ';
			}
			if (cfg->nameTags == NT_TAGS) take_tags(g.name, g.tags, sizeof(g.tags));
			const MapProfile* prof = profile_find(g.code);
			if (prof && prof->listName) snprintf(g.name, sizeof(g.name), "%s", prof->listName);
			if (cfg->nameTags == NT_PLAIN) strip_tags(g.name);
		}
		GameEntry* grown = grow(games, &capGames, nGames, sizeof(*games), 64);
		if (!grown) continue; /* (no memory: not listed) */
		games = grown;
		games[nGames++] = g;
	}
#ifdef __3DS__
	free(list);
	dirList = NULL, dirCount = 0;
#else
	closedir(dir);
#endif
}

/* The region letter that ends a game code: E USA, J Japan, F France,
 * D Germany, I Italy, H the Netherlands, S Spain; P and the other European
 * letters (X, Y, Z, U: releases for several countries) Europe. */
static int region_flag(char c) {
	if (c == 'E') return BRAND_FLAG_US;
	if (c == 'J') return BRAND_FLAG_JP;
	if (c == 'F') return BRAND_FLAG_FR;
	if (c == 'D') return BRAND_FLAG_DE;
	if (c == 'I') return BRAND_FLAG_IT;
	if (c == 'H') return BRAND_FLAG_NL;
	if (c == 'S') return BRAND_FLAG_ES;
	if (c == 'K') return BRAND_FLAG_KR;
	if (c && strchr("PXYZU", c)) return BRAND_FLAG_EU; /* (D, F, I, H and S: above) */
	return -1;
}

/* A game's flag, before asking whether another region's is there (GEN-27). A Game Boy game's code says nothing of its
 * region (GB-15): the first one its release's name gives does. */
static int game_region_flag(const char* code) {
	if (!profile_code_is_gb(code)) return region_flag(code[3]);
	static const struct { const char* name; char letter; } regions[] = {
		{ "USA", 'E' }, { "Japan", 'J' }, { "Europe", 'P' }, { "France", 'F' }, { "Germany", 'D' },
		{ "Italy", 'I' }, { "Netherlands", 'H' }, { "Spain", 'S' }, { "Korea", 'K' },
	};
	char name[256];
	const char* p = profile_release_name(code, name, sizeof(name)) ? strchr(name, '(') : NULL;
	for (size_t i = 0; p && i < sizeof(regions) / sizeof(*regions); ++i)
		if (!strncmp(p + 1, regions[i].name, strlen(regions[i].name))) return region_flag(regions[i].letter);
	return -1;
}

/* two codes of one game, whatever their regions */
static bool same_game(const char* a, const char* b) {
	if (profile_code_is_gb(a) != profile_code_is_gb(b)) return false;
	if (profile_code_is_gb(a)) return !strncmp(profile_base_code(a), profile_base_code(b), 4);
	return !strncmp(a, b, 3);
}

/* ------------------------------------------- ROM checksums (GEN-8) */
/* Is the selected game's ROM the game as released, a romhack GBA DS knows,
 * or modified? Its CRC32 against the known dumps and mods (profile_dump).
 * Reading a whole ROM takes a moment, so it's done once per file, for the
 * selected game only, on a worker thread (inline with GBADS_SYNC=1 and in
 * the web build, which has no threads), and remembered in
 * <state_dir>/roms.cache, lines "size mtime crc32 patch path" (crc32 0:
 * unreadable; the ROM as played: patched when a patch file beside it fits,
 * patch its PatchResult, GEN-9). */
typedef struct {
	long long size, mtime;
	uint32_t crc;
	int patch;
	char path[1024];
} RomCrc;
static RomCrc* romCrcs;
static int nRomCrcs, capRomCrcs;
static bool romCrcsDirty;
static pthread_mutex_t crcLock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t crcWake = PTHREAD_COND_INITIALIZER;
static RomCrc crcWant; /* the next file to read (path "": none) */
static char crcBusy[1024]; /* the file the worker is reading (crcLock) */
static PatchChoice crcWantChoice; /* and the patches switched on for it (GEN-9): the worker finds their files, not the list's thread */
static char crcWantCode[16];
static const Config* crcCfg;       /* (the settings, for the patches' folder: set by scan) */
static bool crcThread;
static unsigned crcGen; /* bumped as a checksum is worked out (crcLock) */

/* (crcLock held) */
static RomCrc* rom_crc_find(const char* path, long long size, long long mtime) {
	for (int i = 0; i < nRomCrcs; ++i) {
		if (romCrcs[i].size == size && romCrcs[i].mtime == mtime && !strcmp(romCrcs[i].path, path)) return &romCrcs[i];
	}
	return NULL;
}

/* (crcLock held) */
static void rom_crc_put(const RomCrc* c) {
	RomCrc* old = rom_crc_find(c->path, c->size, c->mtime);
	if (old) {
		*old = *c;
	} else {
		RomCrc* grown = grow(romCrcs, &capRomCrcs, nRomCrcs, sizeof(*romCrcs), 64);
		if (!grown) return; /* (no memory: worked out again next time) */
		romCrcs = grown;
		romCrcs[nRomCrcs++] = *c;
	}
	romCrcsDirty = true;
	++crcGen;
}

/* (libmgba's; its header, mgba-util/crc32.h, wants zlib.h, which isn't on
 * every build's include path) */
uint32_t doCrc32(const void* buf, size_t size);

static uint32_t rom_crc_read(const char* path, char files[][1024], int nFiles, int* patch) {
	size_t n = 0;
	uint8_t* buf = emu_rom_read_patched(path, files, nFiles, &n, patch, NULL);
	uint32_t crc = buf ? doCrc32(buf, n) : 0;
	free(buf);
	return crc;
}

static void* rom_crc_worker(void* arg) {
	(void) arg;
	trace_thread("gbads-romcrc");
#ifndef __wasi__
	setpriority(PRIO_PROCESS, (id_t) syscall(SYS_gettid), 19); /* (background work: the game first) */
#endif
	pthread_mutex_lock(&crcLock);
	for (;;) {
		while (!crcWant.path[0]) pthread_cond_wait(&crcWake, &crcLock);
		RomCrc c = crcWant;
		snprintf(crcBusy, sizeof(crcBusy), "%s", c.path);
		PatchChoice choice = crcWantChoice;
		char code[16];
		snprintf(code, sizeof(code), "%s", crcWantCode);
		crcWant.path[0] = 0;
		pthread_mutex_unlock(&crcLock);
		/* (the patch files beside the ROM and in its folder: the list's own thread waited
		 * on these stats behind the other reads of a busy SD card) */
		char files[PATCH_ON_MAX + 1][1024];
		int nf = crcCfg ? patch_plan(crcCfg, c.path, code, &choice, files, PATCH_ON_MAX + 1) : 0;
		c.crc = rom_crc_read(c.path, files, nf, &c.patch);
		pthread_mutex_lock(&crcLock);
		crcBusy[0] = 0;
		rom_crc_put(&c);
	}
	return NULL;
}

static void rom_crc_load(const Config* cfg) {
	pthread_mutex_lock(&crcLock);
	if (!romCrcs) {
		char path[1100];
		snprintf(path, sizeof(path), "%s/roms.cache", cfg->stateDir);
		FILE* f = fopen(path, "r");
		RomCrc c;
		while (f && fscanf(f, "%lld %lld %x %d %1023[^\n]", &c.size, &c.mtime, &c.crc, &c.patch, c.path) == 5) {
			RomCrc* grown = grow(romCrcs, &capRomCrcs, nRomCrcs, sizeof(*romCrcs), 64);
			if (!grown) break;
			romCrcs = grown;
			romCrcs[nRomCrcs++] = c;
		}
		if (f) fclose(f);
	}
	pthread_mutex_unlock(&crcLock);
}

static void rom_crc_save(const Config* cfg) {
	pthread_mutex_lock(&crcLock);
	if (romCrcsDirty) {
		char path[1100];
		snprintf(path, sizeof(path), "%s/roms.cache", cfg->stateDir);
		FILE* f = fopen(path, "w");
		if (f) {
			for (int i = 0; i < nRomCrcs; ++i)
				fprintf(f, "%lld %lld %08x %d %s\n", romCrcs[i].size, romCrcs[i].mtime, romCrcs[i].crc, romCrcs[i].patch,
				        romCrcs[i].path);
			fclose(f);
			romCrcsDirty = false;
		}
	}
	pthread_mutex_unlock(&crcLock);
}

/* The game's ROM checksum if it's known; if not, asks for it (only supported
 * games and Game Boy / Game Boy Color games, GB-14: the others have no list of
 * dumps to check it against). */
static bool game_crc(const GameEntry* g, uint32_t* crc, int* patch) {
	if (!g->supported && !profile_code_is_gb(g->code)) return false;
#ifdef __3DS__
	/* Not on the console: it means reading each game whole off the SD card,
	 * with a second copy of it in memory the game then has no room beside. */
	(void) crc, (void) patch;
	return false;
#endif
	pthread_mutex_lock(&crcLock);
	RomCrc* c = rom_crc_find(g->path, g->size, g->mtime);
	bool have = c != NULL;
	if (have) {
		*crc = c->crc;
		*patch = c->patch;
	}
	else if (strcmp(crcWant.path, g->path) && strcmp(crcBusy, g->path)) { /* (not asked for, and not being read right now) */
		crcWant.size = g->size;
		crcWant.mtime = g->mtime;
		snprintf(crcWant.path, sizeof(crcWant.path), "%s", g->path);
		crcWantChoice = g->patchOn;
		snprintf(crcWantCode, sizeof(crcWantCode), "%s", g->code);
		if (!crcThread && !(getenv("GBADS_SYNC") && atoi(getenv("GBADS_SYNC")))) {
			pthread_t t;
			crcThread = pthread_create(&t, NULL, rom_crc_worker, NULL) == 0;
			if (crcThread) pthread_detach(t);
		}
		if (crcThread) {
			pthread_cond_signal(&crcWake);
		} else { /* (no threads, or GBADS_SYNC: now) */
			RomCrc w = crcWant;
			crcWant.path[0] = 0;
			pthread_mutex_unlock(&crcLock);
			char wf[PATCH_ON_MAX + 1][1024];
			int wn = crcCfg ? patch_plan(crcCfg, w.path, crcWantCode, &crcWantChoice, wf, PATCH_ON_MAX + 1) : 0;
			w.crc = rom_crc_read(w.path, wf, wn, &w.patch);
			pthread_mutex_lock(&crcLock);
			rom_crc_put(&w);
			*crc = w.crc;
			*patch = w.patch;
			have = true;
		}
	}
	pthread_mutex_unlock(&crcLock);
	return have && *crc;
}

/* The game's ROM checksum if it's already known, without asking for it (0: not yet) */
static uint32_t known_crc(const GameEntry* g) {
	pthread_mutex_lock(&crcLock);
	RomCrc* c = rom_crc_find(g->path, g->size, g->mtime);
	uint32_t crc = c ? c->crc : 0;
	pthread_mutex_unlock(&crcLock);
	return crc;
}

/* The game's name as the menus show it (GEN-33): a romhack's own title, with *of the name of the game it's
 * made from; else the release's (its version in it); else the file's. A romhack is known by its file's checksum,
 * worked out in the background the first time it's asked for: the release's name until then. With Game names on
 * Full filename, always the file's (what a romhack is made from is still said); on With tags, the file's tags come
 * after the title (entry_title). */
#define MOD_NONE UINT_MAX
static bool titleFound; /* a romhack's title came after the list was sorted: titles_resort */
static bool names_are_files(void) {
	return crcCfg && crcCfg->nameTags == NT_FILE;
}
static const char* entry_title_ex(GameEntry* g, const char** of, bool ask) {
	if (of) *of = NULL;
	const char* title = profile_title(g->code);
	if (!title) return g->name;
	unsigned gen = ui_file_crc_generation() + 1;
	if (g->modAsked != gen && g->modAsked != MOD_NONE && crcCfg) {
		uint32_t crc = 0;
		if (ask) g->modAsked = gen;
		if (!profile_has_mod_titles(g->code) || (crc = ui_file_crc(crcCfg, g->path, ask))) g->modAsked = MOD_NONE; /* (settled) */
		g->modTitle = profile_mod_title(g->code, crc);
		if (g->modTitle) titleFound = true;
	}
	if (g->modTitle && of) *of = title;
	if (names_are_files()) return g->name;
	return g->modTitle ? g->modTitle : title;
}
static const char* entry_title(GameEntry* g, const char** of) {
#ifdef __3DS__
	const char* t = entry_title_ex(g, of, false); /* (game_crc: no whole ROMs read for the list on the console) */
#else
	const char* t = entry_title_ex(g, of, true);
#endif
	if (t == g->name || !g->tags[0]) return t; /* (a name from the file has its tags already) */
	snprintf(g->shown, sizeof(g->shown), "%s %s", t, g->tags);
	return g->shown;
}
/* Names with what's in the file's: they can be long, and what tells two apart is often at their end */
static bool names_are_long(void) {
	return crcCfg && crcCfg->nameTags != NT_PLAIN;
}

/* The names the list is sorted by, A to Z: as they are shown. Every game that could be a romhack with its own title
 * is asked for, on the screen or not (not where that would be a read there and then, in the web player). */
static void titles_for_sort(void) {
	for (int i = 0; i < nGames; ++i) {
		GameEntry* g = &games[i];
#if defined(__wasi__) || defined(__3DS__)
		const char* t = entry_title_ex(g, NULL, false);
#else
		const char* t = entry_title_ex(g, NULL, true); /* (without its tags, compared after: the entries move, `shown` with them) */
#endif
		g->title = t == g->name ? NULL : t;
	}
	titleFound = false;
}

/* The known mod the game is, or 0: its logo is its own (GEN-20) */
static uint32_t logo_mod_of(const GameEntry* g) {
	uint32_t crc = known_crc(g);
	return profile_known_mod(g->code, crc) ? crc : 0;
}

static unsigned rom_crc_generation(void) {
	pthread_mutex_lock(&crcLock);
	unsigned g = crcGen;
	pthread_mutex_unlock(&crcLock);
	return g;
}

static void scan_progress(void) {
	if (getenv("GBADS_SYNC") && atoi(getenv("GBADS_SYNC"))) return; /* (tests: exact frames) */
	Uint32 now = SDL_GetTicks();
	if (now - scanStart < 300 || now - scanDrawn < 100) return;
	scanDrawn = now;
	ui_events(); /* (keeps the system from thinking the app has hung) */
	ui_clear();
	for (int scr = 0; scr < nScreens; ++scr) {
		SDL_Rect r = screens[scr].rect;
		float px = ui_px(scr);
		ui_backdrop(scr, (SDL_Rect) { 0, 0, r.w, r.h });
		ui_label(scr, r.w / 2, r.h / 2 - px * 6, px * 6, "Loading games...", C_TEXT);
		char line[96], files[80], games[80]; /* (two counts, each with its own plural; the language's own joiner puts them together) */
		snprintf(files, sizeof(files), trn("%d file checked", "%d files checked", scanFiles), scanFiles);
		snprintf(games, sizeof(games), trn("%d game found", "%d games found", scanCounting ? countAll : nGames), scanCounting ? countAll : nGames);
		snprintf(line, sizeof(line), tr("%s, %s"), files, games);
		ui_font_text(scr, TF_BODY, r.w / 2, r.h / 2 + px * 8, px * 4, line, C_DIM, 0);
	}
	ui_present();
}

static void scan(Config* cfg) {
	free(games);
	games = NULL;
	nGames = capGames = 0;
	char dirs[SYS_DIRS_MAX];
	char* save;
	nSeenDirs = 0;
	seenOverflow = false;
	scanStart = SDL_GetTicks();
	scanDrawn = 0;
	scanFiles = 0;
	code_cache_load(cfg);
	rom_crc_load(cfg);
	crcCfg = cfg;
	scanCfg = cfg;
#ifdef __3DS__
	free(stateList);
	stateList = NULL;
	stateCount = host_read_dir(cfg->stateDir, &stateList);
	if (stateCount < 0) stateCount = 0;
#endif
	for (int sys = 0; sys < SYS_COUNT; ++sys) {
		if ((sys == SYS_GB && !cfg->scanGb) || (sys == SYS_GBC && !cfg->scanGbc)) continue;
		scanSys = sys;
		cfg_dirs(cfg, sys, dirs, sizeof(dirs));
		for (char* d = strtok_r(dirs, ":", &save); d; d = strtok_r(NULL, ":", &save)) scan_dir(cfg, d, 0);
	}
	code_cache_save(cfg);
	sort_games(cfg);
	/* Region flags, only where the library holds the same game from more
	 * than one region (GEN-27) */
	for (int i = 0; i < nGames; ++i) {
		games[i].flag = -1;
		int mine = game_region_flag(games[i].code);
		if (mine < 0) continue;
		for (int j = 0; j < nGames; ++j) {
			if (j == i || !same_game(games[i].code, games[j].code)) continue;
			int other = game_region_flag(games[j].code);
			if (other >= 0 && other != mine) {
				games[i].flag = mine;
				break;
			}
		}
	}
	for (int i = 0; i < nGames; ++i) {
#ifdef __3DS__
		logo_hold(LOGO_HOLD_MS); /* (the first logo starts once the list is up and left alone) */
#endif
		ui_logo_queue(cfg, games[i].path, games[i].code, known_crc(&games[i]));
	}
	scanned = true;
	snprintf(scannedRomDir, sizeof(scannedRomDir), "%s", cfg->romDir);
	systems_key(cfg, scannedSystems, sizeof(scannedSystems));
	scannedShowAll = cfg->showAll;
	scannedNameTags = cfg->nameTags;
	fprintf(stderr, "library: %d game(s), %d file(s) in %d folder(s), %llu ms\n", nGames, scanFiles, nSeenDirs,
	        (unsigned long long) (SDL_GetTicks() - scanStart));
}

/* How many games a system's folders hold: with second-screen support, and all of them (GEN-41). The codes read
 * are kept (codes.cache), so the list made after it is quick. */
static void count_system(Config* cfg, const char* list, int sys, int* supported, int* all) {
	char dirs[SYS_DIRS_MAX];
	snprintf(dirs, sizeof(dirs), "%s", list);
	char* save;
	scanned = false; /* (the folders noted are this count's now: the list is made again) */
	nSeenDirs = 0;
	seenOverflow = false;
	scanStart = SDL_GetTicks();
	scanDrawn = 0;
	scanFiles = 0;
	code_cache_load(cfg);
	scanCfg = cfg;
	scanSys = sys;
	scanCounting = true;
	countSupported = countAll = 0;
	for (char* d = strtok_r(dirs, ":", &save); d; d = strtok_r(NULL, ":", &save)) scan_dir(cfg, d, 0);
	scanCounting = false;
	codeCacheAll = true; /* (the other folders' too) */
	code_cache_save(cfg);
	codeCacheAll = false;
	*supported = countSupported, *all = countAll;
	fprintf(stderr, "library: %s: %d supported, %d in all\n", list[0] ? list : "(no folder)", countSupported, countAll);
}

/* On Android, the folders are blank until the player picks them (GEN-41): on a first install, and once on an
 * install from before that rule, whose folder was the usual one or picked in an older version. Such a
 * library.cfg has no gb_dir line; every one written since has. Called at start, after the settings are read. */
void library_folders_first(Config* cfg) {
	if (!library_folders_picked_only()) return;
	char path[1100], line[1200];
	snprintf(path, sizeof(path), "%s/library.cfg", cfg->stateDir);
	FILE* f = fopen(path, "r");
	bool since = false, older = f != NULL;
	while (f && !since && fgets(line, sizeof(line), f)) since = !strncmp(line, "gb_dir", 6);
	if (f) fclose(f);
	if (since) return;
	if (older) fprintf(stderr, "library: folders from an older version forgotten, to be picked again (GBA: %s)\n", cfg->romDir);
	cfg->romDir[0] = cfg->gbDir[0] = cfg->gbcDir[0] = 0;
	const char* kv[3][2] = { { "rom_dir", "" }, { "gb_dir", "" }, { "gbc_dir", "" } };
	config_kv_update(path, "# written by the game list", 3, kv);
}

/* -------------------------------------------------------------- preview */

static SDL_Texture* thumbTex[2]; /* resume screenshot, per view */
static int thumbW = GBA_W, thumbH = GBA_H; /* its size (a Game Boy game's is its own, GB-13) */
static int thumbFor = -2;
static uint32_t thumbMod; /* the known mod its logo was loaded for (GEN-20) */
static bool thumbCustom; /* its logo is the player's own or a scraped one (GEN-11): shown; an extracted one isn't (GEN-25) */
static SDL_Texture* logoTex[2];
static int logoW, logoH;
static bool logoPixel;
static uint32_t logoGen;

/* Settings in the pause menu (settings_in_game): game.c's layers; NULL on the game list */
static const SettingsHost* setHost;
static bool setDrawer;  /* "Keep it for" open on the selected row */
static int drawerRung;  /* its cursor: 0 default, 1 all games, 2 this game */
static bool setCloseReq; /* a row asked Settings to close (Patches, Cheats: their screens are the pause menu's) */
static bool resetArmed;  /* "Use all-games values for everything" chosen once */
static int pressRow = -1, pressX, pressY; /* in a game: the row a finger is on, until it lets go or moves */
/* Game options from the game list (issue #112, board 12): what it asked for, the game it's for */
enum { OPT_NONE, OPT_RESUME, OPT_RESTART, OPT_PATCHES, OPT_CHEATS };
static int optChoice;
static int optSel = -1;       /* the game (games[]); -1: Game options isn't open */
static GameEntry* optG;       /* its entry: games[optSel], or optOne for the pause menu's pages */
static GameEntry optOne;      /* the running game (library_game_page) */
static uint32_t optFileCrc; /* the running game's ROM file CRC32 (library_game_page): WS-6 picks its widescreen patches by it */
static int optGameScreen;   /* and the screen it plays on, whose shape is offered first */
static bool pageAlone;        /* Cheats or Patches opened on their own (the pause menu): B closes them */
static bool optFrom;          /* this game's settings were opened from Game options: B goes back there */
static bool optHasResume;     /* a save state to resume from */
static bool optAnyState;      /* any save state at all, the quick save included (Load from save state) */
static int optResumeSlot;     /* its slot, or -1 for where the game was left (the automatic state) */
static long long optResumeTime;
static char optResumePath[1024];
static int optCol;            /* the Resume row: 0 Resume, 1 Load from save state */
static Cheats optCheats;      /* the game's cheats (Game options' Cheats page) */
static char optCheatNote[300]; /* the download's outcome */
static GamePaths optGp;
static bool optPatchesRead;    /* the Patches page was opened: patchChoice is the game's */
static char optPatchesFile[1100]; /* <state_dir>/<game>.patches */
static int optPatchGen;
static Config* optLib;        /* the list's own settings (all games) */
static int opt_own_count(void);
/* GEN-39: is there a patch to download for the game Game options is for? Its ROM file's checksum
 * is asked for only if the list has the game (worked out on a thread, and kept) */
static uint32_t optPatchCrc, optPatchCrcGen;
static bool optPatchCrcAsked;
static void opt_patch_shapes(void);
static bool opt_patch_available(void) {
	if (!optG || !patchdl_known(optG->code)) return false;
	uint32_t gen = ui_file_crc_generation();
	if (!optPatchCrc && (!optPatchCrcAsked || gen != optPatchCrcGen)) {
		optPatchCrcAsked = true, optPatchCrcGen = gen;
		optPatchCrc = ui_file_crc(optLib, optG->path, true);
	}
	opt_patch_shapes(); /* (WS-6: a widescreen patch only where it fits) */
	return optPatchCrc && patchlist_available(optLib, optG->path, optG->code, optPatchCrc);
}
static void opt_when(long long t, char* out, size_t n);
static bool opt_choose(Config* cfg, const char* id);
static void opt_patch_choose(int row, int d);
static void opt_patches_order(void);
static void opt_patch_shift(int row, int dir);
static void opt_cheats_download(void);
static void opt_patches_rebuild(int row);
static void opt_states_scan(void);
static Uint32 pressT0;
static bool pressLong;  /* held long enough: the layers opened, the let-go does nothing */

/* built-in images: our logo, button glyphs, "no save state yet!" */
static SDL_Texture* brandTex[BRAND_COUNT][2];
static int brandW[BRAND_COUNT], brandH[BRAND_COUNT];

static void load_brand(void) {
	for (int i = 0; i < BRAND_COUNT; ++i) {
		if (!brandTex[i][0] && !brandTex[i][1]) ui_load_brand(i, brandTex[i], &brandW[i], &brandH[i]);
	}
}

static void free_brand(void) {
	for (int i = 0; i < BRAND_COUNT; ++i) ui_free_image(brandTex[i]);
}

/* Draws built-in image `id` at height h with its top-left at x, y; returns the width drawn. */
/* How far GBA DS's logo, drawn h tall, is raised on the game list's other screen so the top of its
 * white lettering (34 rows into the 192 of BRAND_LOGO's picture: tools/make_brand.py) is level with the
 * game's name's capitals at the margin (GEN-25, the owner's request); the GitHub link under it goes up
 * with it. */
static int brand_lift(int h) { return h * 34 / 192; }
static int draw_brand(int scr, int id, int x, int y, int h) {
	if (!brandTex[id][0] && !brandTex[id][1]) return 0;
	if (ui_ctr_menus() && id == BRAND_LOGO && h < 40) return ui_brand_exact(scr, id, x, y, h); /* (small logos shrunk by averaging: HW-18) */
	int w = brandW[id] * h / brandH[id];
	if (ui_ctr_menus() && (id == BRAND_BTN_A || id == BRAND_BTN_B || id == BRAND_BTN_L1 || id == BRAND_BTN_R1)) {
		/* the 3DS (HW-18): the prompt drawn as a pixel shape with its letter in the pixel font, where the
		 * artwork shrunk to 12 to 14 pixels blurred; L and R as the 3DS names its shoulder buttons */
		static const char* const letter[] = { [BRAND_BTN_A] = "A", [BRAND_BTN_B] = "B", [BRAND_BTN_L1] = "L", [BRAND_BTN_R1] = "R" };
		bool light = ui_theme_light();
		SDL_Color sh = light ? ui_prompt_color() : (SDL_Color) { 240, 240, 248, 255 };
		SDL_Color ink = light ? ui_prompt_ink() : (SDL_Color) { 28, 26, 60, 255 };
		if (id == BRAND_BTN_L1 || id == BRAND_BTN_R1) w = h * 3 / 2;
		else w = h;
		ui_fill_round(scr, (SDL_Rect) { x, y, w, h }, sh, h / 2);
		ui_font_text(scr, TF_BOLD, x + w / 2, y + h / 2, SDL_max(6, h * 9 / 16), letter[id], ink, 0);
		return w;
	}
	if (ui_theme_light() && (id == BRAND_BTN_A || id == BRAND_BTN_B || id == BRAND_BTN_L1 || id == BRAND_BTN_R1)) {
		/* the light theme: the prompt as a shape in the selected key's colour, its letter white (the
		 * artwork's white disc vanished on the light backgrounds) */
		static const char* const letter[] = { [BRAND_BTN_A] = "A", [BRAND_BTN_B] = "B", [BRAND_BTN_L1] = "L1", [BRAND_BTN_R1] = "R1" };
		ui_fill_round(scr, (SDL_Rect) { x, y, w, h }, ui_prompt_color(), h / 2);
		ui_label(scr, x + w / 2, y + h / 2, h * 11 / 20, letter[id], ui_prompt_ink());
		return w;
	}
	SDL_Rect a = { x, y, w, h };
	ui_image(scr, brandTex[id], brandW[id], brandH[id], "stretch", &a);
	return w;
}

/* a panel's buttons, one over the other from its foot; the room left above them for its text */
__attribute__((unused)) static SDL_Rect panel_rows(SDL_Rect panel, float px, int rowH, int gap, int n, SDL_Rect* btn) {
	int y = panel.y + panel.h - px * 6, top = panel.y + px * 22;
	for (int i = n - 1; i >= 0; --i) {
		y -= rowH;
		btn[i] = (SDL_Rect) { panel.x + px * 6, y, panel.w - px * 12, rowH };
		y -= gap;
	}
	return (SDL_Rect) { panel.x + px * 8, top, panel.w - px * 16, y - top - px * 2 };
}

static void free_thumbs(void) {
	ui_free_image(logoTex);
	ui_free_image(thumbTex);
}

/* What the preview says about the selected game (GEN-25): the state it would resume from, and how many
 * of its own settings, patches and cheats it has */
static struct {
	bool hasState;
	int slot;              /* -1: where the game was left (the automatic state) */
	long long time;
	char statePath[1024];
	int own, patches, cheats;
	bool resumes;          /* starting the game loads that state (Auto-load, the game's own setting first) */
} prevInfo;
static int count_lines(const char* file, bool tabbed) {
	FILE* f = fopen(file, "r");
	if (!f) return 0;
	char line[1400];
	int n = 0;
	while (fgets(line, sizeof(line), f)) {
		const char* p = line;
		while (*p == ' ' || *p == '\t') ++p;
		if (*p == '#' || *p == '\n' || *p == '\r' || !*p) continue;
		if (tabbed ? strchr(p, '\t') != NULL : strchr(p, '=') != NULL) ++n;
	}
	fclose(f);
	return n;
}
/* A game's newest save state: where it was left (slot -1) or slots 0-9; false: none. What the preview
 * names, Game options' Resume loads and A on the list starts from (GEN-25), so they can't disagree. */
static bool newest_state(const GamePaths* gp, char* path, size_t n, int* slot, long long* when) {
	bool found = false;
	for (int i = -1; i < 10; ++i) {
		const char* p = i < 0 ? gp->autoState : gp->slot[i];
		struct stat st;
		if (stat(p, &st) != 0 || st.st_size <= 0) continue;
		if (found && (long long) st.st_mtime <= *when) continue;
		found = true, *slot = i, *when = (long long) st.st_mtime;
		snprintf(path, n, "%s", p);
	}
	return found;
}
#ifndef __3DS__
/* Auto-load as the game will have it: its own setting over all games' */
static bool game_auto_load(const Config* cfg, const GamePaths* gp) {
	static Config c;
	c = *cfg;
	config_load_game_file(&c, gp->settings);
	return c.autoLoad;
}
/* A on the list: with Auto-load on, a slot saved after the game was last left (or with no automatic
 * state at all) is what the preview says it resumes from, so it's loaded. The automatic state is
 * game.c's own to load, and Game options' Resume and Restart have already said what they want. */
static void start_from_newest(Config* cfg, const GameEntry* g) {
	if (cfg->loadState[0] || cfg->skipAutoLoad) return;
	GamePaths gp;
	game_paths(cfg, g->path, &gp);
	if (!game_auto_load(cfg, &gp)) return;
	game_paths_patched(cfg, &gp, &g->patchOn);
	char path[sizeof(prevInfo.statePath)];
	int slot = -1;
	long long when = 0;
	if (!newest_state(&gp, path, sizeof(path), &slot, &when) || slot < 0) return;
	snprintf(cfg->loadState, sizeof(cfg->loadState), "%s", path);
	fprintf(stderr, "library: resuming from slot %d\n", slot);
}
#endif
static void prev_info(Config* cfg, int idx) {
	memset(&prevInfo, 0, sizeof(prevInfo));
	prevInfo.slot = -1;
	GameEntry* g = &games[idx];
	prevInfo.patches = g->patchOn.nOn;
#ifndef __3DS__ /* (each file asked after is a wait on its SD card) */
	GamePaths gp;
	game_paths(cfg, g->path, &gp);
	prevInfo.own = count_lines(gp.settings, false);
	prevInfo.cheats = count_lines(gp.cheats, true);
	prevInfo.resumes = game_auto_load(cfg, &gp);
	game_paths_patched(cfg, &gp, &g->patchOn);
	prevInfo.hasState = newest_state(&gp, prevInfo.statePath, sizeof(prevInfo.statePath), &prevInfo.slot, &prevInfo.time);
#else
	(void) cfg;
#endif
}

/* the game's logo for the preview (its own or the one GBA DS took from it), filtered: drawn at a fixed height */
static void load_logo_tex(Config* cfg, int idx) {
	if (ui_load_logo(cfg, games[idx].path, games[idx].code, known_crc(&games[idx]), logoTex, &logoW, &logoH, &logoPixel)) {
		for (int v = 0; v < 2; ++v) {
			if (logoTex[v]) SDL_SetTextureScaleMode(logoTex[v], SDL_ScaleModeLinear);
		}
	}
}

static void load_thumbs(Config* cfg, int idx) {
	if (idx == thumbFor) return;
	thumbFor = idx;
	free_thumbs();
	if (idx < 0 || idx >= nGames) return;
	char thumb[1100];
	bool loadLogo = true;
	thumbMod = logo_mod_of(&games[idx]);
#ifdef __3DS__
	/* Each file asked after is a wait on the SD card: just the resume picture's, and the logo only when it's shown
	 * (an extracted one never is, GEN-25), asking once per game whether it has one of the player's own. */
	game_thumb_path(cfg, games[idx].path, thumb, sizeof(thumb));
	if (cfg->customLogos != CL_OFF && !games[idx].custom)
		games[idx].custom = ui_logo_custom(cfg, games[idx].path, games[idx].code) ? 2 : 1;
	thumbCustom = cfg->customLogos != CL_OFF && games[idx].custom == 2;
	const MapProfile* prof = profile_find(games[idx].code);
	loadLogo = thumbCustom || (prof && prof->logoPerRom); /* (those ask for the ROM file's checksum, their logo's name) */
#else
	GamePaths gp;
	game_paths(cfg, games[idx].path, &gp);
	snprintf(thumb, sizeof(thumb), "%s", gp.thumb);
	thumbCustom = cfg->customLogos != CL_OFF && ui_logo_custom(cfg, games[idx].path, games[idx].code);
#endif
	if (loadLogo) load_logo_tex(cfg, idx);
	prev_info(cfg, idx);
	/* the resume picture (GEN-25): the newest state's own picture, else where the game was last left */
	if (prevInfo.hasState) {
		char png[1100];
		snprintf(png, sizeof(png), "%s.png", prevInfo.statePath);
		if (ui_load_image(png, thumbTex, &thumbW, &thumbH, true)) return;
	}
	SDL_Surface* s = SDL_LoadBMP(thumb);
	if (s) {
		thumbW = s->w, thumbH = s->h;
		for (int v = 0; v < nViews; ++v) thumbTex[v] = SDL_CreateTextureFromSurface(views[v].ren, s);
		SDL_FreeSurface(s);
	}
#ifdef __3DS__
	/* (no resume picture: the logo in its place, as elsewhere, once one has been made: owner, Dec 25, 2026) */
	if (!thumbTex[0] && !thumbTex[1] && !logoTex[0] && !logoTex[1]) load_logo_tex(cfg, idx);
#endif
}

/* Settings > System > Show ROM Path (GEN-21): the selected game's full path and file name
 * under the preview's button hints, on its black. At 1x in the quick bar's small pixel
 * font (pixfont.h) at half a layout unit to a font pixel (2 screen pixels on the RG DS Plus), as the GitHub link;
 * at 2x-4x, and for a path with a letter the pixel font lacks, in Jost (the preview's body text, as its
 * "No save state yet"), its capitals as tall as the pixel font's would be at that size. Too long for one line: up to three, broken after a
 * '/' where one is close enough, the last cut with "...". */
#define PATH_LINES 3
/* the pixel font the path is written in: the small one at 1x and 2x, the large one (7 rows to a capital,
 * not 6) at 3x and 4x, where its font pixels are big enough for the finer letters (the owner's choice) */
static const PixFont* pathPf = &pixfont_small;
static int pathSz = 1; /* the size being drawn or measured (1x-4x): the pixel font only at 1x */
static const PixFont* path_font(int size) { return size >= 3 ? &pixfont_large : &pixfont_small; }
static bool path_pixel(const char* s) { /* drawn in the pixel font: 1x, and every character in it */
	if (pathSz > 1) return false;
	for (const unsigned char* p = (const unsigned char*) s; *p; ++p)
		if (*p >= 0x80) return false;
	return pixfont_has(pathPf, s);
}
static int path_width(const char* s, size_t n, bool pix, int scale) {
	char buf[1100];
	if (n >= sizeof(buf)) n = sizeof(buf) - 1;
	memcpy(buf, s, n);
	buf[n] = 0;
	return pix ? pixfont_width(pathPf, buf) * scale : ui_font_width_as_is(TF_BODY, pathPf->cap * scale, buf);
}
/* how many bytes of s go on a line maxW wide (at least one character) */
static size_t path_break(const char* s, int maxW, bool pix, int scale) {
	size_t len = strlen(s), n = 0;
	if (path_width(s, len, pix, scale) <= maxW) return len;
	for (size_t k = 1; k <= len; ++k) {
		if (k < len && ((unsigned char) s[k] & 0xC0) == 0x80) continue; /* (inside a UTF-8 character) */
		if (path_width(s, k, pix, scale) > maxW) break;
		n = k;
	}
	if (!n) { /* not even one character fits: take it anyway */
		n = 1;
		while (n < len && ((unsigned char) s[n] & 0xC0) == 0x80) ++n;
	}
	for (size_t k = n; k > n / 2; --k)
		if (s[k - 1] == '/') return k; /* (a folder ends the line) */
	for (size_t k = n; k > n / 2; --k)
		if (s[k - 1] == ' ') return k; /* (else a space, so the next line doesn't start with one) */
	return n;
}
static void pix_draw(int scr, const PixFont* f, int x, int y, int scale, const char* s, size_t n, SDL_Color c) {
	for (size_t i = 0; i < n; ++i) {
		unsigned char ch = (unsigned char) s[i];
		if (ch == ' ') {
			x += f->space * scale;
			continue;
		}
		const PixGlyph* g = &f->g[ch - 32];
		for (int row = 0; row < f->height; ++row) {
			for (int col = 0; col < g->w; ) { /* (a run of lit pixels: one rectangle) */
				if (!(g->row[row] >> (g->w - 1 - col) & 1)) { ++col; continue; }
				int run = 0;
				while (col + run < g->w && (g->row[row] >> (g->w - 1 - col - run) & 1)) ++run;
				ui_fill(scr, (SDL_Rect) { x + col * scale, y + row * scale, run * scale, scale }, c);
				col += run;
			}
		}
		x += (g->w + 1) * scale;
	}
}
/* a path's lines on a strip maxW wide (1 to PATH_LINES); *cut: it needed more */
static int path_lines(const char* path, int maxW, int scale, const char** line, size_t* len, bool* cut) {
	bool pix = path_pixel(path);
	int n = 0;
	const char* s = path;
	for (; *s && n < PATH_LINES; ++n) {
		line[n] = s, len[n] = path_break(s, maxW, pix, scale);
		s += len[n];
	}
	*cut = *s != 0;
	return n;
}
static int pathStrip; /* Settings > System > Show ROM Path (cfg->romPath): 0 off, else the font size 1x-4x */
/* a font pixel at 1x (the owner's choice: 2 on the RG DS Plus, as the GitHub link); the rule's thickness and its gaps */
static int path_base(int scr) { return SDL_max(1, (int) ui_px(scr) / 2); }
/* a font pixel at a size: 1x-4x the 1x one, in the large font the nearest whole number of screen pixels that
 * gives its capitals the small font's height at that size */
static int path_scale_at(int scr, int size) {
	int s = path_base(scr) * SDL_max(1, size);
	if (path_font(size) == &pixfont_large) s = SDL_max(1, (s * pixfont_small.cap + pixfont_large.cap / 2) / pixfont_large.cap);
	return s;
}
static void path_size(int size) { pathStrip = size, pathSz = SDL_max(1, size), pathPf = path_font(size); }
static int path_scale(int scr) { return path_scale_at(scr, pathStrip); }
static int path_line_h(int scr) { return (pathPf->height + 2) * path_scale(scr); }
/* The path's room under the preview's hints: the longest listed path's lines, so the hints above don't
 * jump as the selection moves (worked out again only when the games or the screen change). 0: off. */
static int path_block_h_at(int scr, int size) {
	if (!size || nGames <= 0) return 0;
	const PixFont* was = pathPf;
	int wasSz = pathSz;
	pathPf = path_font(size), pathSz = size;
	static unsigned key[5];
	static int lines[5] = { 1, 1, 1, 1, 1 };
	int w = screens[scr].rect.w, scale = path_scale_at(scr, size), maxW = w - (int) (ui_px(scr) * 6) * 2;
	unsigned k = (unsigned) nGames * 2654435761u ^ (unsigned) w * 40503u ^ (unsigned) scale * 97u;
	for (int i = 0; i < nGames; ++i) k = k * 31u + (unsigned) strlen(games[i].path) + (unsigned char) games[i].path[0];
	if (k != key[size]) {
		key[size] = k, lines[size] = 1;
		for (int i = 0; i < nGames && lines[size] < PATH_LINES; ++i) {
			const char* line[PATH_LINES];
			size_t len[PATH_LINES];
			bool cut;
			lines[size] = SDL_max(lines[size], path_lines(games[i].path, maxW, scale, line, len, &cut));
		}
	}
	int h = (pathPf->height + 2) * scale * lines[size] - 2 * scale;
	pathPf = was, pathSz = wasSz;
	return h;
}
static int path_block_h(int scr) { return path_block_h_at(scr, pathStrip); }
/* how much taller than its own size (UI_STRIP_UNITS, room for the path at 1x) the strip over the list
 * has to be for the path at the size chosen (GEN-19, GEN-21); 0 when there is no strip */
static int rompath_strip_extra(void) {
	if (!ui_list_strip() || pathStrip <= 1) return 0;
	return SDL_max(0, path_block_h_at(0, pathStrip) - path_block_h_at(0, 1));
}
/* the path's lines, left at the preview's margin, the first one's top at y (on the black: no strip) */
static void draw_path_text(int scr, int y, const char* path, SDL_Color c) {
	if (!path || !path[0]) return;
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	int scale = path_scale(scr), m = px * 6;
	int lineH = path_line_h(scr), maxW = r.w - m * 2;
	bool pix = path_pixel(path), cut;
	const char* line[PATH_LINES];
	size_t len[PATH_LINES];
	int n = path_lines(path, maxW, scale, line, len, &cut);
	for (int i = 0; i < n; ++i) {
		char buf[1100];
		size_t k = SDL_min(len[i], sizeof(buf) - 4);
		memcpy(buf, line[i], k);
		buf[k] = 0;
		if (i == n - 1 && cut) {
			/* the last line ends "...": characters come off its end until that fits */
			while (k > 0 && path_width(buf, k, pix, scale) + path_width("...", 3, pix, scale) > maxW) {
				do --k; while (k > 0 && ((unsigned char) buf[k] & 0xC0) == 0x80);
			}
			memcpy(buf + k, "...", 4);
			k += 3;
		}
		int ly = y + i * lineH;
		if (pix) pix_draw(scr, pathPf, m, ly, scale, buf, k, c);
		else { /* (Jost's tall letters and slashes reach an eighth of its capitals above them: as much lower, clear
		        * of the rule above; its descenders still end inside the line) */
			int cap = pathPf->cap * scale;
			ui_font_text_as_is(scr, TF_BODY, m, ly + cap / 2 + cap / 8, cap, buf, c, -1);
		}
	}
}

/* The pause menu's copy of it (GEN-21): the game's path at the bottom of screen scr as the game list's
 * other screen has it (the same font, size, margin, rule and gaps), on a black band from the rule's gap
 * above to the screen's bottom, so it reads over the dimmed game or second screen. Its lines are this
 * path's own (there is no list whose longest path to keep room for). Nothing when the setting is off. */
void library_rom_path_band(const Config* cfg, int scr, const char* path) {
	if (!cfg || !cfg->romPath || !path || !path[0]) return;
	int was = pathStrip;
	path_size(cfg->romPath);
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	int m = px * 6, scale = path_scale(scr), ps = path_base(scr);
	const char* line[PATH_LINES];
	size_t len[PATH_LINES];
	bool cut;
	int n = path_lines(path, r.w - m * 2, scale, line, len, &cut);
	int pathH = (pathPf->height + 2) * scale * n - 2 * scale;
	int pathY = r.h - px * 4 - pathH, ruleY = pathY - 3 * ps, top = ruleY - 2 * ps;
	ui_fill(scr, (SDL_Rect) { 0, top, r.w, r.h - top }, (SDL_Color) { 0, 0, 0, 255 });
	ui_fill(scr, (SDL_Rect) { m, ruleY, r.w - m * 2, ps }, C_DIM);
	draw_path_text(scr, pathY, path, C_DIM);
	path_size(was);
}

/* a line in the quick bar's pixel font (the large one), its top at y; x is its left, or its right with
 * right set; false (nothing drawn) if the font lacks a character */
static bool pix_line(int scr, int x, int y, int scale, const char* text, SDL_Color c, bool right) {
	for (const unsigned char* p = (const unsigned char*) text; *p; ++p)
		if (*p >= 0x80) return false;
	if (!pixfont_has(&pixfont_large, text)) return false;
	if (right) x -= pixfont_width(&pixfont_large, text) * scale;
	pix_draw(scr, &pixfont_large, x, y, scale, text, strlen(text), c);
	return true;
}

/* The game's name at the top right of the preview, where a logo would be (GEN-25): in the font, size
 * and colour of the preview's resume line ("no save state yet!"), right-aligned, its capitals' top at
 * area's top (level with GBA DS's logo); on two lines if one is too wide (after a subtitle's colon, else the break that leaves the
 * longer line shortest), and only then smaller, to fit. */
/* below: room kept under the name inside area (a note written under it as a subtitle); the name's
 * capitals start at area's top; returns the y the name's last line ends at (its capitals' bottom) */
static int draw_title_right(int scr, SDL_Rect area, const char* title, int font, int cap, SDL_Color c, int below) {
	if (!title || !title[0] || area.w <= 0) return area.y;
	char one[256], two[2][256];
	snprintf(one, sizeof(one), "%s", title);
	int n = 1, w = ui_font_width_as_is(font, cap, one);
	if (w > area.w) {
		int best = -1, bestW = 0;
		const char* colon = strstr(one, ": ");
		for (int i = 1; one[i]; ++i) {
			if (one[i] != ' ') continue;
			if (colon && one + i != colon + 1) continue; /* (a subtitle goes on its own line) */
			snprintf(two[0], sizeof(two[0]), "%.*s", i, one);
			int lw = SDL_max(ui_font_width_as_is(font, cap, two[0]), ui_font_width_as_is(font, cap, one + i + 1));
			if (best < 0 || lw < bestW) best = i, bestW = lw;
		}
		if (best >= 0) {
			snprintf(two[0], sizeof(two[0]), "%.*s", best, one);
			snprintf(two[1], sizeof(two[1]), "%s", one + best + 1);
			n = 2, w = bestW;
		}
	}
	if (w > area.w) cap = SDL_max(1, cap * area.w / w);
	int lineH = cap * 16 / 10; /* (a line and a half of capitals, a little more) */
	if (n * lineH > area.h + lineH - cap) cap = SDL_max(1, cap * area.h / (n * lineH - lineH + cap)), lineH = cap * 16 / 10;
	/* (the first line's capitals' top level with area's top, GBA DS's logo's top: the owner's choice) */
	int top = area.y + cap / 2;
	int x = area.x + area.w;
	if (n == 1) ui_font_text_as_is(scr, font, x, top, cap, one, c, 1);
	else {
		ui_font_text_as_is(scr, font, x, top, cap, two[0], c, 1);
		ui_font_text_as_is(scr, font, x, top + lineH, cap, two[1], c, 1);
	}
	return top + (n - 1) * lineH + cap / 2;
}

/* Full filename and With tags (GEN-33): a name too long for its place is cut in the middle, not at the end, as what tells a
 * game's romhacks apart is often the last part of their names. */
/* s with its middle left out: `keep` of its bytes stay (whole UTF-8 characters), half at each end */
static void cut_middle(char* out, size_t n, const char* s, size_t keep) {
	size_t len = strlen(s);
	if (keep >= len) {
		snprintf(out, n, "%s", s);
		return;
	}
	size_t head = keep / 2, tail = len - (keep - head);
	while (head > 0 && ((unsigned char) s[head] & 0xC0) == 0x80) --head;
	while (tail < len && ((unsigned char) s[tail] & 0xC0) == 0x80) ++tail;
	while (head > 0 && s[head - 1] == ' ') --head;
	while (s[tail] == ' ') ++tail;
	snprintf(out, n, "%.*s...%s", (int) head, s, s + tail);
}
/* ... as much of it as fits maxW; true if it was cut */
static bool fit_middle(char* out, size_t n, int font, int cap, const char* s, int maxW) {
	snprintf(out, n, "%s", s);
	if (ui_font_width(font, cap, out) <= maxW) return false;
	size_t lo = 0, hi = strlen(s);
	while (hi - lo > 1) {
		size_t mid = (lo + hi) / 2;
		cut_middle(out, n, s, mid);
		if (ui_font_width(font, cap, out) <= maxW) lo = mid;
		else hi = mid;
	}
	cut_middle(out, n, s, lo);
	return true;
}
/* ... on two lines: the first broken at a space or after a _ - or . (anywhere in a word that fills it), the second
 * cut in its middle; true if it was cut */
static bool file_two_lines(const char* name, int font, int cap, int maxW, char* l1, char* l2, size_t n) {
	l2[0] = 0;
	snprintf(l1, n, "%s", name);
	if (ui_font_width(font, cap, l1) <= maxW) return false;
	size_t lo = 0, hi = strlen(name); /* the longest start that fits */
	while (hi - lo > 1) {
		size_t mid = (lo + hi) / 2;
		snprintf(l1, n, "%.*s", (int) mid, name);
		if (ui_font_width(font, cap, l1) <= maxW) lo = mid;
		else hi = mid;
	}
	while (lo > 0 && ((unsigned char) name[lo] & 0xC0) == 0x80) --lo;
	size_t at = lo;
	while (at > 0 && name[at] != ' ' && !strchr("_-. ", name[at - 1])) --at;
	if (at < lo / 2) at = lo; /* (no good place in the line's second half) */
	size_t end = at;
	while (end > 0 && name[end - 1] == ' ') --end;
	while (name[at] == ' ') ++at;
	snprintf(l1, n, "%.*s", (int) end, name);
	return fit_middle(l2, n, font, cap, name + at, maxW);
}

static void rom_note(GameEntry* g, char* line, size_t n, bool titled);
/* the note under the game's name: a romhack, or a modified ROM (GEN-8), patched by a patch
 * file beside it or not (GEN-9); "" for none */
static void game_note(GameEntry* g, char* line, size_t n) {
	line[0] = 0;
	const char* of;
	entry_title(g, &of);
	if (of) { /* (GEN-33: what the romhack is made from, then anything else there is to say) */
		snprintf(line, n, tr("Romhack of %s"), of);
		size_t l = strlen(line);
		if (l + 8 < n) {
			const char* dot = "  \xC2\xB7  ";
			rom_note(g, line + l + strlen(dot), n - l - strlen(dot), true);
			if (line[l + strlen(dot)]) memcpy(line + l, dot, strlen(dot));
		}
		return;
	}
	rom_note(g, line, n, false);
}
static void rom_note(GameEntry* g, char* line, size_t n, bool titled) {
	line[0] = 0;
	uint32_t crc;
	int patch = PATCH_NONE;
	if (!game_crc(g, &crc, &patch)) return;
	const char* name;
	const char* from = patch == PATCH_APPLIED ? tr(" (patch)") : "";
	if (patch == PATCH_PARTIAL) {
		snprintf(line, n, tr("Patched, but one patch was left out. Check Patches in the game's menu."));
	} else if (patch == PATCH_WRONG_ROM) {
		snprintf(line, n, tr("Patch not applied because %s is for another ROM"), g->patch);
	} else if (patch == PATCH_UNREADABLE) {
		snprintf(line, n, tr("Patch not applied because %s can't be read"), g->patch);
	} else if (profile_code_is_gb(g->code) && profile_dump(g->code, crc, NULL) == DUMP_UNLISTED) {
		/* (a Game Boy game: no second screen to lose, GB-14; one with a profile has its own dumps, GB-15) */
		if (!profile_gb_dump_known(crc)) snprintf(line, n, "%s", patch == PATCH_APPLIED ? tr("Patched ROM, not a known copy") : tr("Modified ROM, not a known copy"));
	} else {
		switch (profile_dump(g->code, crc, &name)) {
		case DUMP_MOD_TESTED:
			if (!titled || patch == PATCH_APPLIED) snprintf(line, n, tr("Romhack %s%s"), name, from);
			break;
		case DUMP_MOD:
			if (titled && patch != PATCH_APPLIED) snprintf(line, n, "%s", tr("untested"));
			else snprintf(line, n, tr("Romhack %s%s, untested"), name, from);
			break;
		case DUMP_MODIFIED:
			if (patch == PATCH_APPLIED) snprintf(line, n, tr("Patched, so the second screen may not work"));
			else snprintf(line, n, tr("Modified ROM, so the second screen may not work"));
			break;
		default: break;
		}
	}
}

/* a face button's prompt the artwork has no picture of (Y): a white disc with its letter, as A's and B's */
static int draw_letter_btn(int scr, int x, int y, int d, const char* letter) {
	ui_fill_round(scr, (SDL_Rect) { x, y, d, d }, ui_theme_light() ? ui_prompt_color() : (SDL_Color) { 255, 255, 255, 255 }, d / 2);
	ui_label(scr, x + d / 2, y + d / 2, d * 11 / 20, letter, ui_theme_light() ? ui_prompt_ink() : (SDL_Color) { 22, 28, 80, 255 });
	return d;
}
static bool barFocus; /* the D-pad is on the sort bar (Up from the first game) */
/* A Play, Y Game options, B Quit along the preview's bottom (from x, the buttons' top at gy) */
static void draw_list_hints(int scr, int bx, int gy, float px, int n) {
	int d = px * 10, cap = px * 5, cy = gy + d / 2, wordW = px * 18;
	static const char* const words[3] = { N_("Play"), N_("Game options"), N_("Quit") };
	for (int i = 0; i < n; ++i) {
		if (barFocus && i == 1) continue; /* (on the sort buttons A sorts, and Y does nothing) */
		const char* word = barFocus && i == 0 ? N_("Sort") : words[i];
		if (i == 1) bx += draw_letter_btn(scr, bx, gy, d, "Y") + px * 2;
		else bx += draw_brand(scr, i == 0 ? BRAND_BTN_A : BRAND_BTN_B, bx, gy, d) + px * 2;
		/* (a word wider than its slot, as in German, makes the slot wider) */
		int ww = SDL_max(wordW, ui_label_width(scr, cap, word));
		ui_label(scr, bx + ww / 2, cy, cap, word, C_TEXT);
		bx += ww + px * 8;
	}
}

/* The other screen as a strip over the list (GEN-19: one display where the list would
 * otherwise be alone, Game only included): everything draw_preview shows but the resume
 * point's picture, which is one line instead. Its unit is a 256th of the width (ui.c), so it
 * sits across the display as the RG DS Plus's other screen does; UI_STRIP_UNITS tall. */
static void draw_preview_compact(Config* cfg, int scr, int sel) {
	path_size(cfg->romPath);
	ui_list_strip_extra(rompath_strip_extra()); /* (taller for a larger path: the layout is cut again if it changed) */
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	ui_fill(scr, (SDL_Rect) { 0, 0, r.w, r.h }, (SDL_Color) { 0, 0, 0, 255 });
	load_brand();
	int m = px * 6, headH = px * 21, lift = brand_lift(headH);
	int ourW = draw_brand(scr, BRAND_LOGO, m, m - lift, headH);
	int vpx = SDL_max(1, px / 2);
	pix_line(scr, m + px * 2, m - lift + headH + px * 2, vpx, "github.com/kyannon/gba-ds", C_DIM, false);
	/* the path at the bottom under its rule, as on the preview */
	path_size(cfg->romPath);
	int pathH = path_block_h(scr), rowBottom = r.h - px * 4;
	if (pathH) {
		int ps = path_base(scr), pathY = r.h - px * 4 - pathH, ruleY = pathY - 3 * ps;
		ui_fill(scr, (SDL_Rect) { m, ruleY, r.w - m * 2, ps }, C_DIM);
		if (sel >= 0 && sel < nGames) draw_path_text(scr, pathY, games[sel].path, C_DIM);
		rowBottom = ruleY - 3 * ps;
	}
	/* the hints row just above the rule: A Play, B Quit, the version on the right */
	int d = px * 10, gy = rowBottom - d, cy = gy + d / 2;
	draw_list_hints(scr, m, gy, px, 3);
	{
		const char* v = "v" GBADS_VERSION;
		if (!pix_line(scr, r.w - m, cy - vpx * pixfont_large.cap / 2, vpx, v, C_DIM, true))
			ui_text(scr, r.w - m - ui_text_width("V" GBADS_VERSION, vpx), cy - vpx * 7 / 2, vpx, "V" GBADS_VERSION, C_DIM);
	}
	if (nGames == 0 || sel < 0) {
		ui_label(scr, r.w / 2, m + headH / 2, px * 6, "No games found", C_TEXT);
		return;
	}
	GameEntry* g = &games[sel];
	load_thumbs(cfg, sel);
	/* the game's logo top right, a little taller than ours */
	int gameH = px * 26, maxW = r.w - ourW - m * 3;
	if ((logoTex[0] || logoTex[1]) && thumbCustom) {
		int w = logoW * gameH / logoH, h = gameH;
		if (w > maxW) w = maxW, h = logoH * maxW / logoW;
		SDL_Rect a = { r.w - m - w, m + (gameH - h) / 2, w, h };
		ui_image(scr, logoTex, logoW, logoH, "stretch", &a);
	} else if (g->supported) {
		/* the game's name, as the line under it is written (GEN-25) */
		char name[300];
		cut_middle(name, sizeof(name), entry_title(g, NULL), names_are_long() ? 64 : SIZE_MAX);
		draw_title_right(scr, (SDL_Rect) { r.w - m - maxW, m, maxW, gameH }, name, TF_BODY, px * 5, C_TEXT, 0);
	}
	if (!g->supported) ui_font_text(scr, TF_BODY, r.w - m, m + headH / 2, px * 5, "This game uses one screen", C_DIM, 1);
	/* the line between the logos and the hints: the save state on the left (in place of its
	 * picture), a romhack / modified ROM note on the right */
	int ly = (m + gameH + gy) / 2 + px;
	char note[400];
	game_note(g, note, sizeof(note));
	bool has = thumbTex[0] || thumbTex[1];
	ui_font_text(scr, TF_BODY, m, ly, px * 5, has ? "Picks up where you left off" : "No save state yet", has ? C_TEXT : C_DIM, -1);
	if (note[0]) ui_font_text(scr, TF_BODY, r.w - m, ly, px * 4, note, C_DIM, 1);
}

static void draw_badge(int scr, int* x, int cy, int cap, const char* text, bool gold) {
	float px = ui_px(scr);
	int w = ui_font_width(TF_BOLD, cap, text) + (int) (px * 5), h = cap * 2 + (int) (px * 1);
	SDL_Rect b = { *x, cy - h / 2, w, h };
	SDL_Color bg = gold ? (SDL_Color) { 240, 190, 64, 255 } : ui_theme_light() ? ui_prompt_color() : ui_accent_color(AC_SEL_EDGE);
	SDL_Color fg = gold ? (SDL_Color) { 40, 28, 6, 255 } : (SDL_Color) { 255, 255, 255, 255 };
	ui_fill_round(scr, b, bg, h / 3);
	ui_font_text(scr, TF_BOLD, b.x + b.w / 2, cy, cap, text, fg, 0);
	*x += w + (int) (px * 3);
}

/* The selected game's panel (GEN-25, issue #112 boards 10-11): the path (GEN-21), the resume picture or
 * the game's logo, its name, the resume line, badges for its own settings / patches / cheats, A Play and
 * Y Game options. The strip over the list on one display keeps its own (draw_preview_compact). */
static void draw_preview(Config* cfg, int scr, int sel) {
	if (ui_list_strip() && scr == 0) {
		draw_preview_compact(cfg, scr, sel);
		return;
	}
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	ui_backdrop(scr, (SDL_Rect) { 0, 0, r.w, r.h }); /* (the menus' background, issue #112) */
	load_brand();
	int m = px * 6, top = m;
	/* the path at the top left (GEN-21), as tall as the longest in the list needs */
	path_size(cfg->romPath);
	int pathH = path_block_h(scr);
	if (pathH) {
		if (sel >= 0 && sel < nGames) draw_path_text(scr, top, games[sel].path, C_DIM);
		top += pathH + px * 3;
	}
	if (nGames == 0 || sel < 0) {
		ui_label(scr, r.w / 2, r.h / 2, px * 6, "No games found", C_TEXT);
		return;
	}
	GameEntry* g = &games[sel];
#ifdef __3DS__
	{
		/* The logo and the resume picture are read off the SD card: once the
		 * selection has rested, so that going down the list doesn't wait for
		 * each game passed. */
		static int restSel = -2;
		static Uint32 restSince;
		if (sel != restSel) restSel = sel, restSince = SDL_GetTicks();
		if (sel != thumbFor && SDL_GetTicks() - restSince >= 250) {
			Uint32 t0 = SDL_GetTicks();
			load_thumbs(cfg, sel);
			if (SDL_GetTicks() - t0 > 100) fprintf(stderr, "list: %u ms to read %s's pictures\n", (unsigned) (SDL_GetTicks() - t0), g->code);
		} else if (sel != thumbFor) {
			thumbFor = -2;
			free_thumbs();
		}
	}
#else
	load_thumbs(cfg, sel);
#endif
	/* from the bottom up: the prompts, the badges, the resume line, the note, the name */
	int d = px * 10, gy = r.h - m - d, nameCap = px * 8, lineCap = px * 5, noteCap = px * 4, badgeCap = px * 4;
	char note[400];
	game_note(g, note, sizeof(note));
	if (!g->supported) snprintf(note, sizeof(note), "%s", tr("This game uses one screen"));
	char badge[3][64];
	int nb = 0;
	if (prevInfo.own) snprintf(badge[nb++], 64, trn("%d custom setting", "%d custom settings", prevInfo.own), prevInfo.own);
	if (prevInfo.patches) snprintf(badge[nb++], 64, trn("%d patch applied", "%d patches applied", prevInfo.patches), prevInfo.patches);
	if (prevInfo.cheats) snprintf(badge[nb++], 64, trn("%d cheat on", "%d cheats on", prevInfo.cheats), prevInfo.cheats);
	int y = gy - px * 4;
	int badgeY = 0;
	if (nb) badgeY = y - px * 9 / 2, y -= px * 9 + px * 3;
	int lineY = y - lineCap;
	y = lineY - lineCap - px * 2;
	int noteY = 0;
	if (note[0]) noteY = y - noteCap, y = noteY - noteCap - px * 2;
	int nameY = y - nameCap;
	/* the picture: the resume point's screen, or the game's logo large in its place */
	SDL_Rect area = { m, top, r.w - m * 2, nameY - nameCap - px * 5 - top };
	int aw = thumbW, ah = thumbH;
	bool pic = thumbTex[0] || thumbTex[1], logo = !pic && (logoTex[0] || logoTex[1]);
	if (!pic) aw = GBA_W, ah = GBA_H; /* (the logo in a box the picture's shape) */
	const char* title = entry_title(g, NULL);
	const int small = nameCap * 3 / 4;
	int line1 = 0, x, maxW; /* (line1: how far above nameY the first of a long file name's two lines is, GEN-33) */
	SDL_Rect box;
	for (;;) {
		int bw = area.w, bh = (int) ((long long) area.w * ah / aw);
		if (bh > area.h) bh = area.h, bw = (int) ((long long) area.h * aw / ah);
		box = (SDL_Rect) { r.w / 2 - bw / 2, area.y + (area.h - bh) / 2, bw, bh };
		x = SDL_max(m, box.x), maxW = r.w - x - m;
		if (line1 || !names_are_long() || ui_font_width_as_is(TF_BOLD, small, title) <= maxW) break;
		line1 = small * 3 / 2;
		area.h -= line1;
	}
	if (pic) {
		ui_image(scr, thumbTex, thumbW, thumbH, "stretch", &box);
	} else {
		/* no save state: a dim see-through box where its picture would be, the logo over it once there's one
		 * (owner, Dec 25, 2026) */
		ui_fill_round(scr, box, ui_theme_light() ? (SDL_Color) { 40, 44, 90, 28 } : (SDL_Color) { 0, 0, 0, 90 }, SDL_max(2, (int) (px * 3)));
	}
	if (logo) {
		int lw = box.w * 9 / 10, lh = (int) ((long long) lw * logoH / logoW);
		if (lh > box.h * 8 / 10) lh = box.h * 8 / 10, lw = (int) ((long long) lh * logoW / logoH);
		SDL_Rect a = { box.x + (box.w - lw) / 2, box.y + (box.h - lh) / 2, lw, lh };
		ui_image(scr, logoTex, logoW, logoH, "stretch", &a);
	}
	/* its name (GEN-33), the note under it */
	char line[300];
	int tc = nameCap; /* (GEN-33: a name a little too long is drawn a little smaller, so its version isn't cut off) */
	while (tc > small && ui_font_width_as_is(TF_BOLD, tc, title) > maxW) --tc;
	if (line1) {
		char first[300];
		file_two_lines(title, TF_BOLD, tc, maxW, first, line, sizeof(line));
		ui_font_text(scr, TF_BOLD, x, nameY - line1, tc, first, C_TEXT, -1);
	} else {
		ui_fit_text(line, sizeof(line), TF_BOLD, tc, title, maxW);
	}
	ui_font_text(scr, TF_BOLD, x, nameY, tc, line, C_TEXT, -1);
	if (note[0]) {
		ui_fit_text(line, sizeof(line), TF_BODY, noteCap, note, maxW);
		ui_font_text(scr, TF_BODY, x, noteY, noteCap, line, C_DIM, -1);
	}
	/* the resume line */
	char resume[200];
	if (prevInfo.hasState) {
		char when[64];
		opt_when(prevInfo.time, when, sizeof(when));
		if (!prevInfo.resumes) { /* (Auto-load off: A starts the game from the beginning, so no "Resume") */
			if (prevInfo.slot < 0) snprintf(resume, sizeof(resume), tr("Newest save state: auto save, %s"), when);
			else snprintf(resume, sizeof(resume), tr("Newest save state: slot %d, %s"), prevInfo.slot, when);
		} else if (prevInfo.slot < 0) snprintf(resume, sizeof(resume), tr("Resume where you left off, %s"), when);
		else snprintf(resume, sizeof(resume), tr("Resume from slot %d, %s"), prevInfo.slot, when);
	} else {
		snprintf(resume, sizeof(resume), "%s", tr("No save state yet"));
	}
	ui_font_text(scr, TF_BODY, x, lineY, lineCap, resume, C_DIM, -1);
	/* the badges, then A Play / Y Game options */
	int bx = x;
	for (int i = 0; i < nb; ++i) draw_badge(scr, &bx, badgeY, badgeCap, badge[i], i == 0 && prevInfo.own);
	draw_list_hints(scr, x, gy, px, 2);
}

/* -------------------------------------------------------------- list: a grid of logos */

#define C_EDGE ui_accent_color(AC_EDGE)

typedef struct {
	int headerH, listH, m, gap, tileW, tileH, rowH, cols, visibleRows;
	int footH; /* the help bar at the bottom (GEN-29) */
	int wellH; /* a grid tile's logo well (its name under it) */
	int barH; /* the sort bar above the first row: part of the list, it scrolls away (0 with no games) */
} ListGeom;

/* The game list as names (default) or a grid of logos, two or three columns
 * wide: library_view ("list", "grid", "grid3") in <state_dir>/library.cfg,
 * switched by the header button or X (list, two columns, three, list...). */
static int viewCols = 1; /* 1: the list; 2 or 3: that many columns of logos */
#define listMode (viewCols == 1)

static ListGeom list_geom(int scr) {
	ListGeom g;
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	g.headerH = px * 21;
	g.footH = px * 15;
	g.listH = r.h - g.headerH - g.footH;
	g.m = px * 4;
	g.wellH = 0;
	if (listMode) { /* one row per game: its logo small, its name, when it was played */
		g.gap = px * 2;
		g.cols = 1;
		g.tileH = px * 22;
	} else { /* two or three columns of tiles: the logo in a well, the name under it on two lines */
		g.gap = px * 3;
		g.cols = viewCols;
	}
	g.tileW = (r.w - g.m * 2 - g.gap * (g.cols - 1)) / g.cols;
	if (!listMode) {
		int pad = px * 3;
		g.wellH = (g.tileW - pad * 2) * (viewCols == 2 ? 50 : 60) / 100;
		g.tileH = pad + g.wellH + (int) (px * 2) + (int) (px * (viewCols == 3 ? 14 : 15)) + pad;
	}
	g.rowH = g.tileH + g.gap;
	g.barH = nGames ? px * 18 : 0;
	g.visibleRows = SDL_max(1, (g.listH - g.m) / g.rowH);
	return g;
}

static SDL_Rect tile_rect(ListGeom* g, int i, int scroll) {
	int row = i / g->cols, col = i % g->cols;
	return (SDL_Rect) { g->m + col * (g->tileW + g->gap), g->headerH + g->m + g->barH + row * g->rowH - scroll, g->tileW, g->tileH };
}

/* The grids' logos, loaded on first sight and reloaded when a new one is extracted: a slot per game,
 * game i in slot i % TILE_SLOTS, so a big library (show_all) keeps no more than that many loaded. A
 * screen shows a few dozen tiles at most, so the games on it never share a slot. */
#define TILE_SLOTS 256
static SDL_Texture* tileLogo[TILE_SLOTS][2];
static int tileLogoW[TILE_SLOTS], tileLogoH[TILE_SLOTS];
static bool tileTried[TILE_SLOTS];
static int tileGame[TILE_SLOTS];        /* the game whose logo the slot holds (when tileTried) */
static uint32_t tileMod[TILE_SLOTS];    /* the known mod it was loaded for (GEN-20) */

static void free_tiles(void) {
	for (int i = 0; i < TILE_SLOTS; ++i) {
		ui_free_image(tileLogo[i]);
		tileTried[i] = false;
	}
}

/* game i's slot, emptied first if it held another game's logo */
static int tile_slot(int i) {
	int s = i % TILE_SLOTS;
	if (tileTried[s] && tileGame[s] != i) {
		ui_free_image(tileLogo[s]);
		tileTried[s] = false;
	}
	return s;
}

/* (a ROM file's checksum was worked out: only what has no logo yet needs asking again) */
static void retry_tiles_without_logo(void) {
	for (int i = 0; i < TILE_SLOTS; ++i)
		if (!tileLogo[i][0] && !tileLogo[i][1]) tileTried[i] = false;
	if (!logoTex[0] && !logoTex[1]) thumbFor = -2;
}

/* (a ROM's checksum was worked out, GEN-8: a game now known to be a known
 * mod has a logo of its own, GEN-20) */
static void retry_logos_of_mods(void) {
	for (int s = 0; s < TILE_SLOTS; ++s) {
		if (!tileTried[s] || tileGame[s] >= nGames || tileMod[s] == logo_mod_of(&games[tileGame[s]])) continue;
		ui_free_image(tileLogo[s]);
		tileTried[s] = false;
	}
	if (thumbFor >= 0 && thumbFor < nGames && thumbMod != logo_mod_of(&games[thumbFor])) thumbFor = -2;
}

/* The sort bar: the top row of the list itself, not of the header, so it
 * scrolls away with the games. Two buttons (A to Z, Recently played) and a
 * hint for the favorites' star. */
static const char* const sortNames[2] = { N_("A to Z"), N_("Recently played") };
static int barSel;    /* and on this button */

/* Recently played first, then A to Z (GEN-29): which is sortMode's number (0 A to Z, 1 Recently played) */
static SDL_Rect sort_button(int scr, const ListGeom* g, int scroll, int which) {
	float px = ui_px(scr);
	int h = px * 13, x = g->m, gap = px * 3;
	int w1 = SDL_max((int) (px * 50), ui_label_width(scr, px * 4.5f, tr(sortNames[1])) + (int) (px * 10));
	int w0 = SDL_max((int) (px * 26), ui_label_width(scr, px * 4.5f, tr(sortNames[0])) + (int) (px * 10));
	int y = g->headerH + g->m + (int) (px * 2) - scroll; /* (a little below the header, so no key's top edge is lost) */
	return which == 1 ? (SDL_Rect) { x, y, w1, h } : (SDL_Rect) { x + w1 + gap, y, w0, h };
}

/* A filled five-pointed star, by scanlines (no polygon call to lean on). */
static void draw_star(int scr, int cx, int cy, int r, SDL_Color c) {
	float vx[10], vy[10];
	for (int k = 0; k < 10; ++k) {
		float a = -3.14159265f / 2 + k * 3.14159265f / 5, rr = (k & 1) ? r * 0.42f : (float) r;
		vx[k] = cx + cosf(a) * rr;
		vy[k] = cy + sinf(a) * rr + r * 0.06f;
	}
	for (int y = cy - r; y <= cy + r; ++y) {
		float yy = y + 0.5f, xs[10];
		int n = 0;
		for (int k = 0; k < 10; ++k) {
			int j = (k + 1) % 10;
			float y0 = vy[k], y1 = vy[j];
			if ((y0 <= yy && y1 > yy) || (y1 <= yy && y0 > yy)) xs[n++] = vx[k] + (yy - y0) / (y1 - y0) * (vx[j] - vx[k]);
		}
		for (int a = 1; a < n; ++a)
			for (int b = a; b > 0 && xs[b] < xs[b - 1]; --b) {
				float t = xs[b];
				xs[b] = xs[b - 1], xs[b - 1] = t;
			}
		for (int a = 0; a + 1 < n; a += 2) ui_fill(scr, (SDL_Rect) { (int) (xs[a] + 0.5f), y, SDL_max(1, (int) (xs[a + 1] - xs[a] + 0.5f)), 1 }, c);
	}
}

/* where a tile's star is touched: its right end in the list, its corner in the grids */
static SDL_Rect star_rect(int scr, const SDL_Rect* t) {
	float px = ui_px(scr);
	if (viewCols == 1) return (SDL_Rect) { t->x + t->w - (int) (px * 14), t->y, (int) (px * 14), t->h };
	return (SDL_Rect) { t->x, t->y, (int) (px * 14), (int) (px * 14) };
}

#define STAR_GOLD ((SDL_Color) { 255, 200, 64, 255 })
static void draw_star_mark(int scr, const SDL_Rect* t, bool fav) {
	SDL_Rect s = star_rect(scr, t);
	float px = ui_px(scr);
	SDL_Color c = fav ? STAR_GOLD : C_DIM;
	draw_star(scr, s.x + s.w / 2, s.y + s.h / 2, (int) (px * (viewCols == 3 ? 3.0f : 3.6f)), c);
}

static void draw_sort_bar(int scr, const ListGeom* g, int scroll) {
	if (!g->barH) return;
	float px = ui_px(scr);
	for (int w = 0; w < 2; ++w) {
		SDL_Rect b = sort_button(scr, g, scroll, w);
		bool active = sortMode == w, focus = barFocus && barSel == w;
		ui_key(scr, b, px * 3, focus ? KEY_SEL : active ? KEY_LIT : KEY_PLAIN);
		ui_label(scr, b.x + b.w / 2, b.y + b.h / 2, px * 4.5f, tr(sortNames[w]), C_TEXT);
	}
	SDL_Rect last = sort_button(scr, g, scroll, 0);
	int right = screens[scr].rect.w - g->m - px * 2, cy = last.y + last.h / 2;
	char hint[48];
	snprintf(hint, sizeof(hint), trn("%d game", "%d games", nGames), nGames);
	int hw = ui_label_width(scr, px * 4, hint);
	if (right - hw > last.x + last.w + px * 4) ui_label(scr, right - hw / 2, cy, px * 4, hint, C_DIM);
}

/* The header's buttons, right to left (GEN-29): Settings, the theme, View; each an icon and its word */
static const char* hdr_word(int i) {
	return i == 0 ? tr("Settings") : i == 1 ? (ui_theme_light() ? tr("Light") : tr("Dark")) : tr("View");
}
/* the header words' size: the 3DS's 8-pixel font where the others' 5 units would be pixfont's 6 (owner, Dec 24) */
static int hdr_cap(int scr) {
	if (ui_ctr_menus()) return 8;
	/* (smaller where a language's words are too long for the row, on one narrow screen) */
	float px = ui_px(scr);
	int cap = (int) (px * 5), room = screens[scr].rect.w - (int) (px * (4 * 2 + 17 * 3 + 3 * 2));
	while (cap > (int) (px * 3) && ui_label_width(scr, cap, hdr_word(0)) + ui_label_width(scr, cap, hdr_word(1)) + ui_label_width(scr, cap, hdr_word(2)) > room) --cap;
	return cap;
}
static SDL_Rect hdr_button(int scr, int i) {
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	int h = px * 14, x = r.w - (int) (px * 4);
	SDL_Rect b = { 0, (int) (px * 21 - h) / 2, 0, h };
	for (int k = 0; k <= i; ++k) {
		b.w = ui_label_width(scr, hdr_cap(scr), hdr_word(k)) + (int) (px * 17);
		x -= b.w + (k ? (int) (px * 3) : 0);
		b.x = x;
	}
	return b;
}
static SDL_Rect settings_button(int scr) { return hdr_button(scr, 0); }
static SDL_Rect theme_button(int scr) { return hdr_button(scr, 1); }
static SDL_Rect view_button(int scr) { return hdr_button(scr, 2); }
/* the box an icon is drawn in, at a header button's left; its word to the right */
static SDL_Rect hdr_icon_box(int scr, SDL_Rect b) {
	float px = ui_px(scr);
	int s = ui_ctr_menus() ? 9 : px * 7; /* (the 3DS: its 9 x 9 pixel pictures, below) */
	return (SDL_Rect) { b.x + (int) (px * 4), b.y + (b.h - s) / 2, s, s };
}
static void hdr_word_draw(int scr, SDL_Rect b, int i) {
	float px = ui_px(scr);
	SDL_Rect ib = hdr_icon_box(scr, b);
	int x0 = ib.x + ib.w + (int) (px * 2), x1 = b.x + b.w - (int) (px * 3);
	ui_label(scr, (x0 + x1) / 2, b.y + b.h / 2, hdr_cap(scr), hdr_word(i), C_TEXT);
}
/* the 3DS's header pictures (HW-18), 9 x 9, drawn pixel for pixel: the others', shrunk to its 8 or 9 pixels,
 * overlapped their words or lost their shapes (owner, Dec 24, 2026) */
static const char* const ctrGear[] = {
	"...XXX...", ".X.XXX.X.", ".XXXXXXX.", "XXX...XXX", "XXX...XXX", "XXX...XXX", ".XXXXXXX.", ".X.XXX.X.", "...XXX...", NULL };
static const char* const ctrMoon[] = {
	"..XXXX...", ".XXXX....", "XXXX.....", "XXXX.....", "XXXX.....", "XXXXX..XX", ".XXXXXXX.", "..XXXXX..", ".........", NULL };
static const char* const ctrSun[] = {
	"....X....", ".X.....X.", "...XXX...", "..XXXXX..", "X.XXXXX.X", "..XXXXX..", "...XXX...", ".X.....X.", "....X....", NULL };
static const char* const ctrSquares4[] = {
	"XXXX.XXXX", "XXXX.XXXX", "XXXX.XXXX", "XXXX.XXXX", ".........", "XXXX.XXXX", "XXXX.XXXX", "XXXX.XXXX", "XXXX.XXXX", NULL };
static const char* const ctrSquares9[] = {
	"XX.XX.XX.", "XX.XX.XX.", ".........", "XX.XX.XX.", "XX.XX.XX.", ".........", "XX.XX.XX.", "XX.XX.XX.", ".........", NULL };
static const char* const ctrLines[] = {
	".........", "XXXXXXXXX", "XXXXXXXXX", ".........", "XXXXXXXXX", "XXXXXXXXX", ".........", "XXXXXXXXX", "XXXXXXXXX", NULL };
static void draw_art(int scr, const char* const* art, SDL_Rect box, SDL_Color c) {
	int rows = 0;
	while (art[rows]) ++rows;
	int w = (int) strlen(art[0]), p = SDL_max(1, box.h / rows);
	ui_art(scr, art, box.x + (box.w - w * p) / 2, box.y + (box.h - rows * p) / 2, p, c);
}
static void draw_settings_button(int scr) {
	SDL_Rect b = settings_button(scr);
	float px = ui_px(scr);
	ui_key(scr, b, px * 3, KEY_PLAIN);
	draw_art(scr, ui_ctr_menus() ? ctrGear : ui_icon_gear, hdr_icon_box(scr, b), ui_key_ink());
	hdr_word_draw(scr, b, 0);
}


/* a moon (the dark theme is on) or a sun (the light one) */
static void draw_theme_button(int scr) {
	SDL_Rect b0 = theme_button(scr);
	float px = ui_px(scr);
	ui_key(scr, b0, px * 3, KEY_PLAIN);
	hdr_word_draw(scr, b0, 1);
	if (ui_ctr_menus()) {
		draw_art(scr, ui_theme_light() ? ctrSun : ctrMoon, hdr_icon_box(scr, b0), ui_key_ink());
		return;
	}
	SDL_Rect b = hdr_icon_box(scr, b0);
	b.x -= b.w / 3, b.y -= b.h / 3, b.w += b.w * 2 / 3, b.h += b.h * 2 / 3; /* (the art below is drawn for a key that size) */
	SDL_Color ink = ui_key_ink(), mid = ui_key_mid(KEY_PLAIN);
	int cx = b.x + b.w / 2, cy = b.y + b.h / 2, r = b.h * 13 / 56;
	if (!ui_theme_light()) {
		ui_fill_round(scr, (SDL_Rect) { cx - r, cy - r, r * 2, r * 2 }, ink, r);
		ui_fill_round(scr, (SDL_Rect) { cx - r + r * 7 / 10, cy - r - r * 3 / 10, r * 2 * 85 / 100, r * 2 * 85 / 100 }, mid, r * 85 / 100);
	} else {
		int c = r * 62 / 100;
		ui_fill_round(scr, (SDL_Rect) { cx - c, cy - c, c * 2, c * 2 }, ink, c);
		int d = SDL_max(2, r * 4 / 10), far = r * 105 / 100, near = r * 75 / 100;
		for (int i = 0; i < 8; ++i) {
			static const int dx[8] = { 1, 1, 0, -1, -1, -1, 0, 1 }, dy[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
			int k = (dx[i] && dy[i]) ? near * 7 / 10 + d / 2 : far;
			ui_fill_round(scr, (SDL_Rect) { cx + dx[i] * k - d / 2, cy + dy[i] * k - d / 2, d, d }, ink, d / 2);
		}
	}
}


/* What the button does next: four squares (in the list: switch to two
 * columns), nine (in two columns: switch to three) or three lines (in three
 * columns: switch to the list). */
static void draw_view_button(int scr) {
	SDL_Rect b0 = view_button(scr);
	float px = ui_px(scr);
	ui_key(scr, b0, px * 3, KEY_PLAIN);
	hdr_word_draw(scr, b0, 2);
	if (ui_ctr_menus()) {
		draw_art(scr, viewCols == 1 ? ctrSquares4 : viewCols == 2 ? ctrSquares9 : ctrLines, hdr_icon_box(scr, b0), ui_key_ink());
		return;
	}
	SDL_Rect b = hdr_icon_box(scr, b0);
	b.x -= b.w / 3, b.y -= b.h / 3, b.w += b.w * 2 / 3, b.h += b.h * 2 / 3;
	SDL_Color ink = ui_key_ink();
	int cx = b.x + b.w / 2, cy = b.y + b.h / 2;
	if (viewCols == 1) {
		int sq = b.h * 12 / 56, gap = b.h * 6 / 56;
		for (int i = 0; i < 2; ++i) {
			for (int j = 0; j < 2; ++j) {
				SDL_Rect q = { cx - sq - gap / 2 + i * (sq + gap), cy - sq - gap / 2 + j * (sq + gap), sq, sq };
				ui_fill_round(scr, q, ink, SDL_max(1, sq / 4));
			}
		}
	} else if (viewCols == 2) {
		int sq = b.h * 8 / 56, gap = b.h * 4 / 56;
		for (int i = -1; i <= 1; ++i) {
			for (int j = -1; j <= 1; ++j) {
				SDL_Rect q = { cx + i * (sq + gap) - sq / 2, cy + j * (sq + gap) - sq / 2, sq, sq };
				ui_fill_round(scr, q, ink, SDL_max(1, sq / 4));
			}
		}
	} else {
		int lw = b.h * 28 / 56, lh = SDL_max(2, b.h * 5 / 56), gap = b.h * 7 / 56;
		for (int j = -1; j <= 1; ++j) {
			SDL_Rect l = { cx - lw / 2, cy + j * (lh + gap) - lh / 2, lw, lh };
			ui_fill_round(scr, l, ink, lh / 2);
		}
	}
}

static const char* view_name(void) {
	return viewCols == 3 ? "grid3" : viewCols == 2 ? "grid" : "list";
}

/* library.cfg: the game list's own settings (and, on Android, the ROM and
 * save folders and the saves' type, from Settings > Folders). */
static void save_library_cfg(const Config* cfg) {
	char file[1100];
	snprintf(file, sizeof(file), "%s/library.cfg", cfg->stateDir);
	FILE* f = fopen(file, "w");
	if (!f) return;
	fprintf(f, "# written by the game list\nlibrary_view = %s\nlibrary_sort = %s\n", view_name(), sortMode == 1 ? "recent" : "alpha");
	/* (Settings > Save States: shared with RetroArch or not, issue #39) */
	fprintf(f, "state_folder = %s\n", strcmp(cfg->stateFolder, "retroarch") ? "gbads" : "retroarch");
	/* (Settings > RetroArch's Folder: one chosen by hand, or empty: found from RetroArch's settings) */
	fprintf(f, "retroarch_state_dir = %s\n", cfg->raStateDir);
	/* (Settings > GBA BIOS: the player's own, off unless switched on; issue #78) */
	fprintf(f, "gba_bios = %d\n", cfg->gbaBios ? 1 : 0);
	/* (Settings > System > Show ROM Path) */
	fprintf(f, "show_rom_path = %d\n", SDL_clamp(cfg->romPath, 0, 4));
	/* (System > GBA folder. gba_dir empty: gba-ds.cfg's rom_dir, or the one launch.sh found) */
	if (library_folders_picked_only()) fprintf(f, "rom_dir = %s\n", cfg->romDir);
	else fprintf(f, "gba_dir = %s\n", cfg->gbaDir);
	fprintf(f, "gb_dir = %s\ngbc_dir = %s\n", cfg->gbDir, cfg->gbcDir);
#ifdef __ANDROID__
	/* (Settings > Folders; empty: next to the games) */
	fprintf(f, "save_dir = %s\nsave_ext = %s\n", cfg->saveDir, cfg->saveExt[0] ? cfg->saveExt : "sav");
#endif
	fclose(f);
}

static void setting_changed(Config* cfg, const Setting* st);
/* the theme button: dark or light, kept for all games (prefs.cfg) */
static void toggle_theme(Config* cfg) {
	cfg->lightTheme = !cfg->lightTheme;
	setting_changed(cfg, config_setting("theme"));
}

static void toggle_view(Config* cfg) {
	viewCols = viewCols % 3 + 1;
	if (ui_ctr_menus() && viewCols == 3) viewCols = 1; /* (HW-18: three logos across 320 pixels leave 5-pixel names) */
	snprintf(cfg->libraryView, sizeof(cfg->libraryView), "%s", view_name());
	save_library_cfg(cfg);
}

/* The list made again in its new order, the selection staying on its game. */
static int resort(const Config* cfg, int sel) {
	char keep[1024] = "";
	if (sel >= 0 && sel < nGames) snprintf(keep, sizeof(keep), "%s", games[sel].path);
	sort_games(cfg);
	free_tiles();
	thumbFor = -2;
	for (int i = 0; i < nGames; ++i)
		if (!strcmp(games[i].path, keep)) return i;
	return nGames ? 0 : -1;
}

static int set_sort(Config* cfg, int mode, int sel) {
	sortMode = mode;
	snprintf(cfg->librarySort, sizeof(cfg->librarySort), "%s", mode == 1 ? "recent" : "alpha");
	save_library_cfg(cfg);
	return resort(cfg, sel);
}

static int toggle_fav(const Config* cfg, int sel) {
	Mark* m = mark_find(games[sel].path, true);
	m->fav = !m->fav;
	marks_save(cfg);
	return resort(cfg, sel);
}

/* Can GBA DS write where it keeps its files (states, logos, screenshots)?
 * Checked once a run; when it can't, the game list's header says so
 * instead of everything failing quietly. */
static char storageMsg[256];
static void storage_check(const Config* cfg) {
	static bool checked;
	if (checked) return;
	checked = true;
	char path[1100];
	mkdirs(cfg->stateDir);
	snprintf(path, sizeof(path), "%s/.write-test", cfg->stateDir);
	FILE* f = fopen(path, "w");
	bool ok = f && fputs("ok\n", f) >= 0;
	if (f && fclose(f) != 0) ok = false;
	remove(path);
	/* the data folder couldn't be reached or moved to (paths.c) */
	if (ok && data_dir_note()[0]) snprintf(storageMsg, sizeof(storageMsg), "%s", data_dir_note());
	if (ok) return;
	fprintf(stderr, "storage: can't write in %s\n", cfg->stateDir);
	/* (on Android without All files access the app's own folder is used,
	 * which is always writable: this is something else, so no advice) */
	snprintf(storageMsg, sizeof(storageMsg), tr("Can't save files here, so no states, logos or screenshots"));
}

/* game i's logo for the list and grids, loaded on first sight: its slot, or -1 with none (yet) */
static int tile_logo(Config* cfg, int i) {
	int s = tile_slot(i);
	if (!tileTried[s]) {
		tileTried[s] = true;
		tileGame[s] = i;
		tileMod[s] = logo_mod_of(&games[i]);
		bool pixelArt;
		if (ui_load_logo(cfg, games[i].path, games[i].code, known_crc(&games[i]), tileLogo[s], &tileLogoW[s], &tileLogoH[s], &pixelArt)) {
			for (int v = 0; v < 2; ++v)
				if (tileLogo[s][v]) SDL_SetTextureScaleMode(tileLogo[s][v], SDL_ScaleModeLinear);
		}
	}
	return tileLogo[s][0] || tileLogo[s][1] ? s : -1;
}

/* a logo as large as fits in a box, keeping its shape */
static void draw_logo_in(int scr, int s, SDL_Rect box) {
	int w = box.w, h = (int) ((long long) tileLogoH[s] * box.w / tileLogoW[s]);
	if (h > box.h) h = box.h, w = (int) ((long long) tileLogoW[s] * box.h / tileLogoH[s]);
	SDL_Rect a = { box.x + (box.w - w) / 2, box.y + (box.h - h) / 2, w, h };
	ui_image(scr, tileLogo[s], tileLogoW[s], tileLogoH[s], "stretch", &a);
}

/* When a game was last played, for its row (GEN-29): "Last played today", "... 3 days ago", "... Nov 2"
 * (said in full: beside it, the other screen has the date of the save) */
static void played_text(long long t, char* out, size_t n) {
	if (!t) {
		snprintf(out, n, "%s", tr("Not played yet"));
		return;
	}
	time_t tt = (time_t) t, now = time(NULL);
	struct tm a, b;
	localtime_r(&tt, &a);
	localtime_r(&now, &b);
	struct tm da = a, db = b;
	da.tm_hour = db.tm_hour = 12, da.tm_min = db.tm_min = da.tm_sec = db.tm_sec = 0;
	long days = (long) ((mktime(&db) - mktime(&da)) / 86400);
	if (days <= 0) snprintf(out, n, "%s", tr("Last played today"));
	else if (days == 1) snprintf(out, n, "%s", tr("Last played yesterday"));
	else if (days < 7) snprintf(out, n, tr("Last played %ld days ago"), days);
	else {
		char date[40];
		ui_date(&a, a.tm_year != b.tm_year, date, sizeof(date));
		snprintf(out, n, tr("Last played %s"), date);
	}
}

/* a name on up to two lines that fit maxW, the second cut with "..." (the grids' titles, GEN-29); true if it was cut */
static bool two_lines(const char* name, int font, int cap, int maxW, char* l1, char* l2, size_t n) {
	l2[0] = 0;
	snprintf(l1, n, "%s", name);
	if (ui_font_width(font, cap, l1) <= maxW) return false;
	/* the most words that fit on the first line */
	size_t len = strlen(name), best = 0;
	for (size_t i = 1; i < len; ++i) {
		if (name[i] != ' ') continue;
		char t[300];
		snprintf(t, sizeof(t), "%.*s", (int) i, name);
		if (ui_font_width(font, cap, t) <= maxW) best = i;
		else break;
	}
	if (!best) { /* (one long word) */
		ui_fit_text(l1, n, font, cap, name, maxW);
		return true;
	}
	snprintf(l1, n, "%.*s", (int) best, name);
	ui_fit_text(l2, n, font, cap, name + best + 1, maxW);
	return strcmp(l2, name + best + 1) != 0;
}

/* the help bar's prompts (GEN-29), tappable: X Change view, SELECT Settings, B Quit */
static SDL_Rect footHit[3];
static int draw_pill_btn(int scr, int x, int y, int h, const char* word) {
	int cap = h * 2 / 5, w = ui_label_width(scr, cap, word) + h * 3 / 4;
	SDL_Color bg = ui_theme_light() ? ui_prompt_color() : (SDL_Color) { 255, 255, 255, 255 };
	SDL_Color fg = ui_theme_light() ? ui_prompt_ink() : (SDL_Color) { 22, 28, 80, 255 };
	ui_fill_round(scr, (SDL_Rect) { x, y, w, h }, bg, h / 2);
	ui_label(scr, x + w / 2, y + h / 2, cap, word, fg);
	return w;
}
static void draw_help_bar(int scr, const ListGeom* g) {
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	SDL_Rect bar = { 0, r.h - g->footH, r.w, g->footH };
	ui_fill(scr, bar, C_HEADER);
	ui_fill(scr, (SDL_Rect) { 0, bar.y, r.w, SDL_max(1, (int) (px / 2)) }, C_EDGE);
	int cy = bar.y + bar.h / 2, d = px * 9, cap = ui_ctr_menus() ? px * 11 / 2 : px * 9 / 2, m = px * 5; /* (HW-18) */
	/* right to left: B Quit, SELECT Settings, X Change view */
	static const char* const words[3] = { N_("Quit"), N_("Settings"), N_("Change view") };
	int x = r.w - m;
	/* (smaller words where a language's are too long for one narrow screen) */
	if (!ui_ctr_menus()) {
		int fixed = m * 2 + d * 2 + ui_label_width(scr, d * 2 / 5, "SELECT") + d * 3 / 4 + (int) (px * (2 * 3 + 6 * 2)), least = cap * 3 / 5;
		while (cap > least && fixed + ui_font_width(TF_BOLD, cap, words[0]) + ui_font_width(TF_BOLD, cap, words[1]) + ui_font_width(TF_BOLD, cap, words[2]) > r.w) --cap;
	}
	for (int i = 0; i < 3; ++i) {
		int ww = ui_font_width(TF_BOLD, cap, tr(words[i]));
		int right = x;
		x -= ww;
		ui_font_text(scr, TF_BOLD, x, cy, cap, tr(words[i]), C_TEXT, -1);
		x -= px * 2;
		int bw;
		if (i == 0) bw = d, x -= bw, draw_brand(scr, BRAND_BTN_B, x, cy - d / 2, d);
		else if (i == 1) {
			int pw = ui_label_width(scr, d * 2 / 5, "SELECT") + d * 3 / 4;
			x -= pw, bw = draw_pill_btn(scr, x, cy - d / 2, d, "SELECT");
		} else bw = d, x -= bw, draw_letter_btn(scr, x, cy - d / 2, d, "X");
		(void) bw;
		footHit[2 - i] = (SDL_Rect) { x - (int) px, bar.y, right - x + (int) (px * 2), bar.h };
		x -= px * 6;
	}
	/* the left end: a message (the game just left, or storage), else where to find us and the version */
	const char* osd = ui_osd_text();
	int room = x - m;
	if (osd || storageMsg[0]) {
		char line[300];
		ui_fit_text(line, sizeof(line), TF_BOLD, px * 4, osd ? osd : storageMsg, room);
		ui_font_text(scr, TF_BOLD, m, cy, px * 4, line, C_GOLD, -1);
	} else {
		int vpx = SDL_max(1, px / 2);
		char v[160];
		snprintf(v, sizeof(v), "github.com/kyannon/gba-ds   v%s", GBADS_VERSION);
		/* (as much as there's room for: both, the address alone, or nothing) */
		const char* gh = "github.com/kyannon/gba-ds";
		if (pixfont_width(&pixfont_large, v) * vpx <= room) pix_line(scr, m, cy - vpx * pixfont_large.cap / 2, vpx, v, C_DIM, false);
		else if (pixfont_width(&pixfont_large, gh) * vpx <= room) pix_line(scr, m, cy - vpx * pixfont_large.cap / 2, vpx, gh, C_DIM, false);
	}
}

static void draw_list(Config* cfg, int scr, int sel, int scroll) {
	path_size(cfg->romPath);
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	ListGeom g = list_geom(scr);
	ui_backdrop(scr, (SDL_Rect) { 0, 0, r.w, r.h });
	if (nGames == 0) {
		int cy = g.headerH + g.listH / 2;
		if (!cfg->romDir[0] && !cfg->scanGb && !cfg->scanGbc) {
			/* (GEN-41: Android, nothing picked yet) */
			ui_label(scr, r.w / 2, cy - px * 8, px * 6, "No game folder chosen yet", C_TEXT);
			ui_font_text(scr, TF_BODY, r.w / 2, cy + px * 6, px * 4, "Choose your folders in Settings > System > GBA folder.", C_DIM, 0);
		} else {
			ui_label(scr, r.w / 2, cy - px * 14, px * 6, "No supported games in", C_TEXT);
			char dir[300];
			ui_fit_text(dir, sizeof(dir), TF_BODY, px * 5, cfg->romDir, r.w - px * 16);
			ui_font_text(scr, TF_BODY, r.w / 2, cy, px * 5, dir, C_GOLD, 0);
			ui_font_text(scr, TF_BODY, r.w / 2, cy + px * 14, px * 4, "Only games with second-screen support are listed.", C_DIM, 0);
			ui_font_text(scr, TF_BODY, r.w / 2, cy + px * 22, px * 4, "To list every game, go to Settings > System > Games shown.", C_DIM, 0);
		}
	}
	int done, total;
	logo_progress(&done, &total);
	bool extracting = done < total || ui_file_crc_pending(); /* (or a ROM's checksum, for its logo's name) */
	int bottom = r.h - g.footH;
	for (int i = 0; i < nGames; ++i) {
		SDL_Rect t = tile_rect(&g, i, scroll);
		if (t.y + t.h <= g.headerH || t.y >= bottom) continue;
		bool on = i == sel && !barFocus;
		ui_key(scr, t, px * 3, on ? KEY_SEL : KEY_PLAIN);
		draw_star_mark(scr, &t, games[i].fav);
		int s = tile_logo(cfg, i);
		bool single = !games[i].supported && cfg->showAll;
		if (listMode) {
			/* its logo small in a well, its name, when it was played and its patches; star, flag, tag on the right */
			int wh = t.h - px * 5, ww = wh * 16 / 10;
			SDL_Rect well = { t.x + (int) (px * 3), t.y + (t.h - wh) / 2, ww, wh };
			ui_fill_round(scr, well, C_ROW, px * 2);
			if (s >= 0) draw_logo_in(scr, s, (SDL_Rect) { well.x + (int) px, well.y + (int) px, well.w - (int) (px * 2), well.h - (int) (px * 2) });
			int right = t.x + t.w - px * 14;
			if (games[i].flag >= 0) {
				int fh = px * 7;
				int fw = brandH[games[i].flag] ? brandW[games[i].flag] * fh / brandH[games[i].flag] : 0;
				draw_brand(scr, games[i].flag, right - fw, t.y + (t.h - fh) / 2, fh);
				right -= fw + px * 4;
			}
			if (single) {
				int tagW = ui_label_width(scr, px * 4, "One screen only") + px * 6;
				SDL_Rect tg = { right - tagW, t.y + (t.h - px * 11) / 2, tagW, px * 11 };
				ui_fill_round(scr, tg, C_TAG, px * 2);
				ui_label(scr, tg.x + tg.w / 2, tg.y + tg.h / 2, px * 4, "One screen only", C_TEXT);
				right -= tagW + px * 4;
			}
			int tx = well.x + well.w + (int) (px * 4), maxW = right - tx;
			char line[300], sub[400], when[64];
			const char *of, *title = entry_title(&games[i], &of);
			int nc = ui_ctr_menus() ? 9 : px * 6; /* (the 3DS: its 9-pixel font fits the row, owner Dec 24) */
			if (names_are_long()) {
				for (int full = nc; nc > full * 3 / 4 && ui_font_width(TF_BOLD, nc, title) > maxW;) --nc;
				fit_middle(line, sizeof(line), TF_BOLD, nc, title, maxW);
			} else {
				ui_fit_text(line, sizeof(line), TF_BOLD, nc, title, maxW);
			}
			ui_font_text(scr, TF_BOLD, tx, t.y + t.h * 36 / 100, nc, line, C_TEXT, -1);
			played_text(games[i].played, when, sizeof(when));
			if (games[i].patch[0]) {
				char pl[300];
				snprintf(pl, sizeof(pl), tr("%s on"), games[i].patch);
				snprintf(sub, sizeof(sub), "%s  ·  %s", when, pl);
			} else {
				snprintf(sub, sizeof(sub), "%s", when);
			}
			if (of) { /* (GEN-33: a romhack with its own title says what it's made from first) */
				char rest[sizeof(sub)], made[200];
				snprintf(rest, sizeof(rest), "%s", sub);
				snprintf(made, sizeof(made), tr("Romhack of %s"), of);
				snprintf(sub, sizeof(sub), "%s  ·  %.180s", made, rest);
			}
			int sc = ui_ctr_menus() ? 8 : px * 9 / 2; /* (HW-18) */
			ui_fit_text(line, sizeof(line), TF_BODY, sc, sub, maxW);
			ui_font_text(scr, TF_BODY, tx, t.y + t.h * 72 / 100, sc, line, on ? C_TEXT : C_DIM, -1);
			continue;
		}
		/* a grid tile: the logo in a well, the name under it (two lines at most) */
		int pad = px * 3;
		SDL_Rect well = { t.x + pad, t.y + pad, t.w - pad * 2, g.wellH };
		ui_fill_round(scr, well, C_ROW, px * 2);
		if (s >= 0) draw_logo_in(scr, s, (SDL_Rect) { well.x + (int) (px * 3), well.y + (int) (px * 3), well.w - (int) (px * 6), well.h - (int) (px * 6) });
		else if (games[i].supported && extracting) ui_label(scr, well.x + well.w / 2, well.y + well.h / 2, px * 4, "Loading thumbnail...", C_DIM);
		if (games[i].flag >= 0) {
			int fh = px * 6;
			int fw = brandH[games[i].flag] ? brandW[games[i].flag] * fh / brandH[games[i].flag] : 0;
			draw_brand(scr, games[i].flag, well.x + well.w - fw - px * 2, well.y + well.h - fh - px * 2, fh);
		}
		if (single) {
			int tagW = ui_label_width(scr, px * 4, "One screen only") + px * 6;
			SDL_Rect tg = { well.x + well.w - tagW - px * 2, well.y + px * 2, tagW, px * 11 };
			ui_fill_round(scr, tg, C_TAG, px * 2);
			ui_label(scr, tg.x + tg.w / 2, tg.y + tg.h / 2, px * 4, "One screen only", C_TEXT);
		}
		char l1[300], l2[300];
		const char *of, *title = entry_title(&games[i], &of);
		int cap = viewCols == 3 ? px * 9 / 2 : px * 5;
		/* (GEN-33: a little smaller where that keeps the whole name, its version at its end) */
		int full = cap;
		bool (*lines)(const char*, int, int, int, char*, char*, size_t) = names_are_long() ? file_two_lines : two_lines;
		while (lines(title, TF_BOLD, cap, well.w, l1, l2, sizeof(l1)) && cap > full * 3 / 4) --cap;
		/* (two lines a cap and a half apart, so a name that wraps stays inside the tile) */
		int ty = well.y + well.h + (int) (px * 1.5f) + cap * 4 / 5;
		ui_font_text(scr, TF_BOLD, well.x, ty, cap, l1, C_TEXT, -1);
		if (l2[0]) ui_font_text(scr, TF_BOLD, well.x, ty + cap * 3 / 2, cap, l2, C_TEXT, -1);
		else if (of) { /* (GEN-33: a romhack's title that leaves the second line free) */
			char made[200];
			int sc = cap * 4 / 5;
			snprintf(made, sizeof(made), tr("Romhack of %s"), of);
			ui_fit_text(l2, sizeof(l2), TF_BODY, sc, made, well.w);
			ui_font_text(scr, TF_BODY, well.x, ty + cap * 3 / 2, sc, l2, on ? C_TEXT : C_DIM, -1);
		}
	}
	draw_sort_bar(scr, &g, scroll);
	/* header and help bar drawn last so the games scroll under them */
	ui_fill(scr, (SDL_Rect) { 0, 0, r.w, g.headerH }, C_HEADER);
	ui_fill(scr, (SDL_Rect) { 0, g.headerH - SDL_max(1, (int) (px / 2)), r.w, SDL_max(1, (int) (px / 2)) }, C_EDGE);
	load_brand();
	{
		/* (as large as the room left of the buttons allows: a narrow list screen gets a smaller one, or none) */
		int lh = px * 14, room = view_button(scr).x - (int) (px * 3) - g.m;
		if (brandH[BRAND_LOGO] && brandW[BRAND_LOGO] * lh / brandH[BRAND_LOGO] > room) lh = room * brandH[BRAND_LOGO] / brandW[BRAND_LOGO];
		if (lh >= px * 6) draw_brand(scr, BRAND_LOGO, g.m, (g.headerH - lh) / 2, lh);
	}
	draw_theme_button(scr);
	draw_view_button(scr);
	draw_settings_button(scr);
	draw_help_bar(scr, &g);
}

/* ------------------------------------------------------------ settings */

static char settingsMsg[320];

/* HOME held as the list opened (the close-game hotkey, HOME + B): letting go of it isn't a press
 * here, or it would quit GBA DS (or back out of a screen) the moment a game closed. */
static bool homeCarried;
static bool home_released(void) {
	return btn_released(B_HOME) && !homeCarried;
}
static bool updatesOpen;   /* the Updates panel (Linux), over Settings or the game list */
static bool updatesNotice; /* opened by an automatic check */
static int updatesSel;

/* Settings > System: a column of rows, each with its note beside Back (settings_rows says which).
 * Linux: Language, Updates, Save States | RetroArch's State Folder, GBA DS in BananaOS's list or in
 * EmulationStation where there's one (not in a side build), GBA BIOS, Show ROM Path, Reset | Delete.
 * Android: Language, Updates, GBA DS in ES-DE, Folders, Save States | RetroArch's State Folder,
 * RetroAchievements, RAOfflineProxy (while installed or allowed), Rotation (one display), GBA BIOS, Show ROM Path, Reset | Delete. (Map Buttons and
 * Hotkeys are Controls' rows; Performance is Speed and sound's.) */
#define SETTINGS_MAX 14 /* (Android's thirteen at most, with room) */
static int nRows = 1; /* rows shown (Back is row nRows) */
enum { ROW_BANANA, ROW_ES, ROW_UPDATES, ROW_FOLDERS, ROW_RA, ROW_ESDE, ROW_STATES, ROW_STATES_DIR, ROW_RESET, ROW_DELCFG, ROW_ROTATION, ROW_LANGUAGE, ROW_BIOS, ROW_ROMPATH, ROW_RA_PROXY };
static int rowKind[SETTINGS_MAX];

/* System's top row: the interface's language, stepped on each press (the setting is the one in config.c's table) */
static const Setting* lang_setting(void) { return config_setting("language"); }

/* System's GBA BIOS row (issue #78): the player's own BIOS, for save states made with one (RetroArch's
 * mGBA core with a BIOS file set). Off unless switched on, and never found by itself: the file is
 * <data folder>/bios/gba_bios.bin, which the player puts there. Off, games run with mGBA's built-in BIOS
 * exactly as before. emu_bios_path is what emu_open gives every core. */
static void bios_file(const Config* cfg, char* out, size_t n) {
	snprintf(out, n, "%s/bios/gba_bios.bin", cfg->assetDir);
}
void library_bios_apply(const Config* cfg) { /* (start-up, and when the row changes) */
	char file[1100];
	bios_file(cfg, file, sizeof(file));
	snprintf(emu_bios_path, sizeof(emu_bios_path), "%s", cfg->gbaBios ? file : "");
}
static void bios_switch(Config* cfg) {
	char file[1100];
	bios_file(cfg, file, sizeof(file));
	if (cfg->gbaBios) {
		cfg->gbaBios = false;
		snprintf(settingsMsg, sizeof(settingsMsg), "%s", tr("Off. Games start with GBA DS's built-in BIOS again."));
	} else {
		char dir[1100];
		snprintf(dir, sizeof(dir), "%s/bios", cfg->assetDir);
		mkdirs(dir);
		BiosFile st = emu_bios_check(file);
		if (st == BIOS_FILE_OK) {
			cfg->gbaBios = true;
			snprintf(settingsMsg, sizeof(settingsMsg), "%s", tr("On. Games start with your BIOS from now on. A state saved with the other BIOS may not load."));
		} else {
			snprintf(settingsMsg, sizeof(settingsMsg), "%s",
			         st == BIOS_FILE_MISSING ? tr("Still off. Put your GBA BIOS in the bios folder of GBA DS's data folder, named gba_bios.bin.")
			         : st == BIOS_FILE_SIZE  ? tr("Still off, because gba_bios.bin isn't a GBA BIOS (it should be 16 KB).")
			         : st == BIOS_FILE_BROKEN ? tr("Still off, because that's a known bad BIOS dump.")
			                                  : tr("Still off, because gba_bios.bin isn't a GBA BIOS."));
		}
	}
	library_bios_apply(cfg);
	save_library_cfg(cfg);
	fprintf(stderr, "library: GBA BIOS %s\n", cfg->gbaBios ? "on" : "off");
}
static const char* bios_label(const Config* cfg) { return cfg->gbaBios ? N_("GBA BIOS: Your own") : N_("GBA BIOS: Built-in"); }
static const char* bios_note(const Config* cfg, SDL_Color* col) {
	if (cfg->gbaBios) {
		char file[1100];
		bios_file(cfg, file, sizeof(file));
		if (emu_bios_check(file) != BIOS_FILE_OK) {
			*col = C_GOLD;
			return tr("gba_bios.bin can't be used right now, so games run with the built-in BIOS. Put it back in the bios folder.");
		}
		return tr("Games start with your GBA BIOS (gba_bios.bin, in the bios folder of GBA DS's data folder).");
	}
	return tr("Use your own GBA BIOS (gba_bios.bin, in the bios folder of GBA DS's data folder) instead of the built-in one. Only needed for save states made with one.");
}

/* System's Show ROM Path row: the selected game's file under the preview's hints (draw_path_text), and the
 * game's own at the bottom of the pause menu's other screen (library_rom_path_band) */
static const char* rompath_label(const Config* cfg) {
	static const char* const label[5] = { N_("Show ROM path: Off"), N_("Show ROM path: On (font size 1x)"),
	                                      N_("Show ROM path: On (font size 2x)"), N_("Show ROM path: On (font size 3x)"),
	                                      N_("Show ROM path: On (font size 4x)") };
	return label[SDL_clamp(cfg->romPath, 0, 4)];
}
static const char* rompath_note(void) { return N_("Shows the game's folder and file name at the bottom of the other screen, on the game list and in the pause menu."); }
static void rompath_switch(Config* cfg) {
	/* Off, then On at 1x, 2x, 3x, 4x, then Off again */
	cfg->romPath = (SDL_clamp(cfg->romPath, 0, 4) + 1) % 5;
	path_size(cfg->romPath);
	save_library_cfg(cfg);
	if (cfg->romPath) fprintf(stderr, "library: ROM path on the game list and pause menu on (font size %dx)\n", cfg->romPath);
	else fprintf(stderr, "library: ROM path on the game list and pause menu off\n");
	ui_list_strip_extra(rompath_strip_extra()); /* (the strip over the list grows with it, GEN-19) */
}

#ifdef __ANDROID__
/* the row showing kind (0 if none) */
static int row_of(int kind) {
	for (int i = 0; i < nRows; ++i) {
		if (rowKind[i] == kind) return i;
	}
	return 0;
}
#endif

static void settings_rows(const Config* cfg) {
#ifdef __ANDROID__
	(void) cfg;
	static const int android[] = { ROW_FOLDERS, ROW_RA };
	nRows = 0;
	rowKind[nRows++] = ROW_LANGUAGE;
	rowKind[nRows++] = ROW_UPDATES;
	/* ES-DE's folder found: GBA DS in its emulator list (esde.c) */
	if (esde_present()) rowKind[nRows++] = ROW_ESDE;
	for (size_t i = 0; i < sizeof(android) / sizeof(android[0]); ++i) {
		rowKind[nRows++] = android[i];
		if (android[i] == ROW_FOLDERS) {
			rowKind[nRows++] = ROW_STATES; /* (save states shared with RetroArch: issue #111) */
			rowKind[nRows++] = ROW_STATES_DIR;
		}
		/* RAOfflineProxy may set the server only with the player's yes (PR #115): beside RetroAchievements
		 * (row_second), only while it's installed, or while allowed, so it can be turned off after the app is gone */
		if (android[i] == ROW_RA && (android_package_installed("com.raofflineproxy") || ra_proxy_allowed()))
			rowKind[nRows++] = ROW_RA_PROXY;
		/* one display (a phone, a Surface Duo): hold the window portrait or landscape (issue #60) */
		if (android[i] == ROW_RA && android_one_display()) rowKind[nRows++] = ROW_ROTATION;
	}
	rowKind[nRows++] = ROW_BIOS; /* (issue #78) */
	rowKind[nRows++] = ROW_ROMPATH;
	rowKind[nRows++] = ROW_RESET;
	rowKind[nRows++] = ROW_DELCFG;
#else
	nRows = 0;
	rowKind[nRows++] = ROW_LANGUAGE;
#ifdef GBADS_UPDATES
	rowKind[nRows++] = ROW_UPDATES;
#endif
	rowKind[nRows++] = ROW_STATES; /* (save states shared with RetroArch: issue #39) */
	rowKind[nRows++] = ROW_STATES_DIR;
#ifndef GBADS_SIDE
	/* (not in a side build: the system's GBA games would start it) */
	if (banana_present()) rowKind[nRows++] = ROW_BANANA;
	else if (es_present(cfg)) rowKind[nRows++] = ROW_ES;
#endif
	rowKind[nRows++] = ROW_BIOS; /* (issue #78) */
	rowKind[nRows++] = ROW_ROMPATH;
	rowKind[nRows++] = ROW_RESET;
	rowKind[nRows++] = ROW_DELCFG;
#endif
}

typedef struct {
	SDL_Rect panel, row[SETTINGS_MAX], back;
	int textY[SETTINGS_MAX];
	float px;
} SettingsGeom;

/* the Updates row's text: this version, and what the row does */
static const char* update_blurb(void) {
	static char blurb[160];
	snprintf(blurb, sizeof(blurb), tr("You have v%s. Check for a new version, then download and install it."), GBADS_VERSION);
	return blurb;
}

/* System's layout: Language | Updates side by side, a little room, the rows (Save States | RetroArch's
 * State Folder side by side, RetroAchievements | RAOfflineProxy on Android, then the OS's integration), a little room, Reset | Delete side by side. A
 * row that shares the one before's slot is its second half. */

/* The size for text to fit maxW (never below 45% of cap: past that, a longer text is better cut off than unreadable). */
static int fit_cap(int face, int cap, int maxW, const char* text) {
	int w = ui_font_width(face, cap, text), c = cap;
	if (w > maxW && w > 0) c = (int) ((long long) cap * maxW / w);
	return SDL_max(c, cap * 45 / 100);
}

/* Body text in Jost, word-wrapped; returns the y below it. */
static int draw_wrapped(int scr, int x, int y, int width, float px, const char* text, SDL_Color c) {
	return ui_font_wrap(scr, TF_BODY, x, y, width, px * 4, text, c);
}

/* Shader, Pattern strength and Game Boy shader while the scaling filter is an
 * upscaler that runs here: Off, greyed, not changed (as in the pause menu) */
static bool shader_row_off(const Setting* st) {
	return st && (!strcmp(st->key, "shader") || !strcmp(st->key, "lcd_strength") || !strcmp(st->key, "gb_shader")) && ui_upscaling();
}

/* why a Settings row can't be changed now, or NULL (greyed, its note says why) */
static const char* set_row_off(const Config* cfg, const Setting* st) {
	if (!st) return NULL;
	if (setHost) {
		const char* d = setHost->disabled(st->key);
		if (d) return d;
	}
	if (shader_row_off(st)) return N_("Off while a smoothing filter is on");
	if (!strcmp(st->key, "brightness_bottom") && cfg->brightMatch) return N_("Uses the top screen's brightness. Turn off Match screen brightness to set it separately");
	if (!strcmp(st->key, "toggle_button") && !cfg->toggle) return N_("Only when you turn the pages yourself. Set Turning second screen pages to Let me turn them.");
	return NULL;
}

/* System's panel, its buttons (labels[i] on row i; sel == nRows is Back). */



/* ---- Settings: a page of categories, each a page of rows (docs/MENUS.md).
 * The rows come from config.c's settings table; a change is kept in
 * states/prefs.cfg, for all games (a game's own file is for the pause menu).
 * System is the older panel (above). */
static int setSel;
static int setTop;     /* the first row shown */
static int setDragY;   /* where a finger last moved the list from */
static bool setRescan; /* the games shown changed: list them again */


/* the rows of a page: out[i] its setting, or NULL for a row that opens a screen
 * (ids[i] is "@map" or "@hotkeys") */

static int setPreviewSel = -1; /* the game list's selection while Settings is open (the other screen's preview) */
static void set_backdrop(void* arg) {
	if (setHost) {
		setHost->backdrop(arg); /* (in a game: the game) */
		return;
	}
	if (nScreens > 1) draw_preview((Config*) arg, ui_other_screen(), setPreviewSel);
}
static void page_action(Config* cfg, const char* id) {
	ui_set_backdrop(set_backdrop, cfg); /* (the game's preview stays on the other screen) */
	if (!strcmp(id, "@map")) mapper_run(cfg);
	else if (!strcmp(id, "@hotkeys")) hotkeys_run(cfg);
	ui_set_backdrop(NULL, NULL);
}


/* home: 2 x 4 tiles, the categories, System, Back */

/* a page: n rows, then Back, at the right of the strip under the rows (the note
 * flows round it). gaps: a bit per row with a little more room above it (System:
 * before its first row under Language and Updates, and before Reset settings);
 * set_row_gap gives one such row (or -1, none), set_row none */


/* The settings home's tall buttons (issue #108): one size for all eight, from
 * the buttons' width (px follows the display's height, too big for a narrow
 * button), as large as lets every button's picture, name and note fit its
 * height, wrapped, with no word wider than the button */






/* a setting changed in the menu: kept in prefs.cfg (for all games) and put to use */
static void setting_changed(Config* cfg, const Setting* st) {
	char lines[2][2][24];
	const char* kv[2][2];
	int n = config_setting_lines(cfg, st, lines);
	for (int i = 0; i < n; ++i) kv[i][0] = lines[i][0], kv[i][1] = lines[i][1];
	char path[1100];
	mkdirs(cfg->stateDir);
	snprintf(path, sizeof(path), "%s/prefs.cfg", cfg->stateDir);
	config_kv_update(path, "# written by gba-ds's menus; overrides gba-ds.cfg", n, kv);
	if (!strcmp(st->key, "performance")) clocks_set(cfg->perfMax);
	if (!strcmp(st->key, "language")) i18n_set(cfg->language), ui_language_changed();
	if (!strcmp(st->key, "theme")) ui_theme(cfg->lightTheme);
	if (!strcmp(st->key, "accent")) ui_accent(cfg->accent), ui_theme(cfg->lightTheme);
	if (!strncmp(st->key, "brightness_", 11)) ui_brightness(cfg->brightTop, config_bright_bottom(cfg));
	if (!strcmp(st->key, "rumble_strength")) ui_rumble_pulse(cfg->rumbleStrength / 100.0f, 250); /* a buzz to feel it by */
	if (!strcmp(st->key, "show_all") || !strcmp(st->key, "name_tags") || !strncmp(st->key, "scan_gb", 7)) setRescan = true;
	if (!strcmp(st->key, "screen_match") || !strcmp(st->key, "screen_placement")) ui_layout_pictures();
	if (!strcmp(st->key, "single_layout") || !strcmp(st->key, "single_size") || !strcmp(st->key, "pad_cover")) ui_layout();
	fprintf(stderr, "setting: %s = %s (all games)\n", lines[0][0], lines[0][1]);
}


/* System > Reset settings to defaults / Delete per-game settings: each asks to be
 * touched again before it does anything (confirmRow: the row asked) */
static int confirmRow = -1;

static int reset_settings(Config* cfg) {
	Config def;
	config_defaults(&def);
	const char* keys[200];
	char names[200][40];
	int n = 0;
	for (int i = 0; i < config_setting_count() && n < 200; ++i) {
		const Setting* st = config_setting_at(i);
		config_setting_copy(cfg, &def, st);
		snprintf(names[n], sizeof(names[n]), "%s", st->key);
		keys[n] = names[n];
		++n;
	}
	char path[1100];
	snprintf(path, sizeof(path), "%s/prefs.cfg", cfg->stateDir);
	config_kv_remove(path, n, keys);
	ui_accent(cfg->accent);
	ui_theme(cfg->lightTheme);
	ui_brightness(cfg->brightTop, config_bright_bottom(cfg));
	clocks_set(cfg->perfMax);
	ui_layout_pictures();
	setRescan = true;
	return n;
}

static int delete_game_settings(const Config* cfg) {
	static const char* const keep[] = { "prefs.cfg", "library.cfg", "hotkeys.cfg", "update.cfg" };
	DIR* d = opendir(cfg->stateDir);
	if (!d) return 0;
	int n = 0;
	struct dirent* e;
	while ((e = readdir(d))) {
		size_t len = strlen(e->d_name);
		if (len < 5 || strcmp(e->d_name + len - 4, ".cfg")) continue;
		bool kept = false;
		for (size_t i = 0; i < sizeof(keep) / sizeof(*keep); ++i) kept |= !strcmp(e->d_name, keep[i]);
		if (kept) continue;
		char path[1400];
		snprintf(path, sizeof(path), "%s/%s", cfg->stateDir, e->d_name);
		if (remove(path) == 0) ++n;
	}
	closedir(d);
	return n;
}

static void system_action(Config* cfg, int row) {
	if (confirmRow != row) {
		confirmRow = row;
		snprintf(settingsMsg, sizeof(settingsMsg), "%s",
		         rowKind[row] == ROW_RESET ? tr("Are you sure? Tap it again to put every setting back to its default. Anything else cancels.")
		                                   : tr("Are you sure? Tap it again to delete every game's per-game settings. Anything else cancels."));
		return;
	}
	confirmRow = -1;
	if (rowKind[row] == ROW_RESET) {
		int n = reset_settings(cfg);
		snprintf(settingsMsg, sizeof(settingsMsg), tr("Settings are back to their defaults."));
		fprintf(stderr, "settings: reset to defaults (%d settings)\n", n);
	} else {
		int n = delete_game_settings(cfg);
		snprintf(settingsMsg, sizeof(settingsMsg), n == 0 ? tr("No game has per-game settings."): n == 1 ? tr("Deleted the settings of 1 game."): tr("Deleted the settings of %d games."), n);
		fprintf(stderr, "settings: deleted %d per-game settings files\n", n);
	}
}

/* one frame of input for the pages; false when Settings should close */

/* Settings > Save States (issue #39): slots 0-9 and the automatic state in
 * GBA DS's own folder, or shared with RetroArch (its own files, in its
 * folder: a game goes on in either). The folder shown is the selected
 * game's (RetroArch's can depend on the game's). */
/* a long path's last parts (…/savestates/gba; whole up to 40 characters), for a line of text */
static const char* path_tail(const char* path) {
	const char* p = path;
	int parts = 0;
	for (const char* c = path + strlen(path); strlen(path) > 40 && c > path; --c) {
		if (*c == '/' && ++parts == 3) {
			p = c;
			break;
		}
	}
	static char out[1100];
	snprintf(out, sizeof(out), "%s%s", p != path ? "\xe2\x80\xa6" : "", p);
	return out;
}
static const char* states_rom(void) {
	return thumbFor >= 0 && thumbFor < nGames ? games[thumbFor].path : NULL; /* (the game shown in the list) */
}
static void states_text(const Config* cfg, char* out, size_t n) {
	char dir[1024];
	bool compress;
	bool found = retroarch_state_dir(cfg, states_rom(), dir, sizeof(dir), &compress);
	if (!found)
		snprintf(out, n, tr("Slots 0-9 and the auto save are GBA DS's. To share them, choose RetroArch's state folder."));
	else if (strcmp(cfg->stateFolder, "retroarch"))
		snprintf(out, n, tr("Slots 0-9 and the auto save are GBA DS's. When shared, they're RetroArch's (%s)."), path_tail(dir));
	else
		snprintf(out, n, tr("Slots 0-9 and the auto save are RetroArch's, with its GBA core set to mGBA (%s)."), path_tail(dir));
}
/* Settings > RetroArch's Folder: its state folder chosen by hand (kept as
 * retroarch_state_dir in library.cfg), or found from its settings again
 * (Automatic). Choosing one shares the states with RetroArch. */
static void states_dir_pick(Config* cfg) {
	char dir[1024] = "", chosen[1024];
	bool compress;
	bool found = retroarch_state_dir(cfg, states_rom(), dir, sizeof(dir), &compress);
	bool byHand = cfg->raStateDir[0] != 0;
#ifdef __ANDROID__
	/* (GBA DS's own picker, which lists folders as files: the storage needs All files access) */
	DIR* top = opendir("/storage/emulated/0");
	if (!top) {
		snprintf(settingsMsg, sizeof(settingsMsg), "%s",
		         tr("GBA DS can't save files there. Allow it All files access in Android's settings, or choose another folder."));
		return;
	}
	closedir(top);
	const char* start = found ? dir : "/storage/emulated/0/RetroArch/states";
#else
	/* (opens at the folder now, else where ROCKNIX or BananaOS keep RetroArch's states; else home) */
	const char* start = found ? dir : file_exists("/storage/roms") ? "/storage/roms/savestates" : "/data/states";
#endif
	FolderPick r = folder_pick("RetroArch's state folder", start, ".state", true, byHand ? "Automatic" : NULL, chosen,
	                           sizeof(chosen));
	if (r == FOLDER_CANCEL) return;
	if (r == FOLDER_CHOSEN) {
		if (strlen(chosen) >= sizeof(cfg->raStateDir)) { /* (a cut-off path would be another folder) */
			snprintf(settingsMsg, sizeof(settingsMsg), "%s", tr("That folder's path is too long."));
			return;
		}
#ifdef __ANDROID__
		/* (another app's own folder: Android 11 and later keep it from GBA DS, All files access or not) */
		if (strstr(chosen, "/Android/data/") || access(chosen, R_OK | W_OK) != 0) {
			snprintf(settingsMsg, sizeof(settingsMsg), "%s",
			         tr("GBA DS can't use that folder. In RetroArch, set Settings > Directory > Save States to a folder on your "
			            "storage (not in Android/data), then choose it here."));
			return;
		}
#endif
		snprintf(cfg->raStateDir, sizeof(cfg->raStateDir), "%s", chosen);
		snprintf(cfg->stateFolder, sizeof(cfg->stateFolder), "retroarch");
		snprintf(settingsMsg, sizeof(settingsMsg), tr("Slots 0-9 and the auto save are now shared with RetroArch, in %s."), path_tail(chosen));
	} else {
		cfg->raStateDir[0] = 0;
		if (retroarch_state_dir(cfg, states_rom(), dir, sizeof(dir), &compress)) {
			snprintf(settingsMsg, sizeof(settingsMsg), tr("RetroArch's state folder is found from its settings again (%s)."), path_tail(dir));
		} else {
			snprintf(cfg->stateFolder, sizeof(cfg->stateFolder), "gbads");
			snprintf(settingsMsg, sizeof(settingsMsg), tr("RetroArch's settings weren't found, so slots 0-9 and the auto save are GBA DS's again."));
		}
	}
	save_library_cfg(cfg);
	fprintf(stderr, "library: RetroArch's state folder %s%s, states %s\n", cfg->raStateDir[0] ? "chosen: " : "from its settings",
	        cfg->raStateDir, strcmp(cfg->stateFolder, "retroarch") ? "GBA DS's own" : "shared");
}
/* RetroArch's State Folder's note: the folder, and where it came from */
static void states_dir_text(const Config* cfg, char* out, size_t n) {
	char dir[1024];
	bool compress;
	if (!retroarch_state_dir(cfg, states_rom(), dir, sizeof(dir), &compress))
#ifdef __ANDROID__
		snprintf(out, n, "%s",
		         tr("RetroArch's states weren't found. In RetroArch, set Settings > Directory > Save States to a folder on your "
		            "storage (not in Android/data), then choose it here."));
#else
		snprintf(out, n, tr("RetroArch's settings weren't found here. Choose the folder where it keeps its save states."));
#endif
	else
		snprintf(out, n, tr("%s %s. Choose another folder if RetroArch keeps its states somewhere else."),
		         cfg->raStateDir[0] ? tr("Chosen here"): tr("From RetroArch's settings"), path_tail(dir));
}
static void states_switch(Config* cfg) {
	char dir[1024];
	bool compress;
	bool shared = !strcmp(cfg->stateFolder, "retroarch");
	if (!shared && !retroarch_state_dir(cfg, states_rom(), dir, sizeof(dir), &compress)) {
		/* (RetroArch's settings not found: where are its states?) */
		states_dir_pick(cfg);
		return;
	}
	snprintf(cfg->stateFolder, sizeof(cfg->stateFolder), "%s", shared ? "gbads" : "retroarch");
	save_library_cfg(cfg);
	fprintf(stderr, "library: save states %s\n", shared ? "in GBA DS's own folder" : "shared with RetroArch");
	snprintf(settingsMsg, sizeof(settingsMsg), "%s",
	         shared ? tr("Slots 0-9 and the auto save are GBA DS's again. States saved in RetroArch's folder stay there."): tr("Slots 0-9 and the auto save are now RetroArch's. GBA DS's states stay in its folder for when you switch back."));
}

/* settingsMsgRow for what's said about a system's folder row (GEN-41) */
#define DIR_MSG(sys) (-2 - (sys))
#ifdef __ANDROID__
/* Android: the ROM and save folders (Folders, a panel of its own), chosen
 * with Android's folder picker (android.c), kept in <state_dir>/library.cfg;
 * the RetroAchievements account, signed in with a dialog (android.c,
 * GbaDsActivity) and kept as a token by ra.c. */
static bool pickPending, raDialogPending;
static int pickFor; /* PICK_*: what the picker's folder is for */
enum { PICK_ROMS, PICK_GB, PICK_GBC, PICK_SAVES, PICK_DATA }; /* (the first three: SYS_*) */
static int settingsMsgRow; /* the row settingsMsg is about: shown in place of its text */
static bool foldersOpen;
static int foldersSel;

static bool srm_saves(const Config* cfg) {
	return !strcmp(cfg->saveExt, "srm");
}

/* RAOfflineProxy (PR #115): whether the RetroAchievements proxy app RAOfflineProxy may send GBA DS's
 * RetroAchievements requests, sign-in included, to itself. Off: not allowed (asks again before allowing,
 * as whoever sets it gets the sign-in). Allowed: it may set the server (ra.c's override). In Use: it has;
 * choosing it then stops using it and takes the permission back. Shown only while RAOfflineProxy is
 * installed, or while allowed (so it can always be turned off). Android can't say which app sent the
 * request, so the note says another app could ask too. */
static const char* proxy_label(int row) {
	char server[256];
	if (ra_proxy_server(server, sizeof(server))) return N_("RAOfflineProxy: In use");
	if (ra_proxy_allowed()) return N_("RAOfflineProxy: Allowed");
	return confirmRow == row ? N_("Are you sure? Allow RAOfflineProxy") : N_("RAOfflineProxy: Off");
}
static void proxy_note(char* line, size_t n) {
	char server[256];
	if (ra_proxy_server(server, sizeof(server)))
		snprintf(line, n, tr("RAOfflineProxy is handling GBA DS's RetroAchievements requests (%s). Choose this to stop using it."), server);
	else if (ra_proxy_allowed())
		snprintf(line, n, "%s", tr("RAOfflineProxy can now ask GBA DS to use it, but hasn't yet. Choose this to turn it off."));
	else
		snprintf(line, n, "%s", tr("Lets RAOfflineProxy handle RetroAchievements offline. It gets your sign-in, and while it's allowed another app could too, so only allow it if you trust your apps."));
}
static void proxy_switch(int row) {
	if (ra_proxy_allowed()) {
		bool used = ra_proxy_server(NULL, 0);
		if (ra_proxy_allow(false))
			snprintf(settingsMsg, sizeof(settingsMsg), "%s", used ? tr("Stopped. RetroAchievements goes to retroachievements.org from the next game.") : tr("Off. RAOfflineProxy can't set the server."));
		return;
	}
	if (confirmRow != row) {
		confirmRow = row; /* (asked once more: the label says it) */
		return;
	}
	confirmRow = -1;
	if (ra_proxy_allow(true)) snprintf(settingsMsg, sizeof(settingsMsg), "%s", tr("Allowed. RAOfflineProxy can now set the server. You can turn it off here at any time."));
	else snprintf(settingsMsg, sizeof(settingsMsg), "%s", tr("Couldn't keep that choice."));
}

/* "Games are read from ... Saves are kept in ..." (the Folders panel's) */
static void folders_text(const Config* cfg, char* line, size_t n) {
	char dirs[SYS_DIRS_MAX] = "", one[SYS_DIRS_MAX];
	for (int sys = 0; sys < SYS_COUNT; ++sys) {
		if ((sys == SYS_GB && !cfg->scanGb) || (sys == SYS_GBC && !cfg->scanGbc)) continue;
		cfg_dirs(cfg, sys, one, sizeof(one));
		if (one[0]) dirs_add(dirs, sizeof(dirs), one);
	}
	if (!dirs[0]) {
		snprintf(line, n, "%s", tr("No game folder chosen yet"));
		return;
	}
	for (char* p = dirs; *p; ++p) {
		if (*p == ':') *p = ' ';
	}
	const char* type = srm_saves(cfg) ? ".srm" : ".sav";
	if (cfg->saveDir[0]) snprintf(line, n, tr("Games are read from %s and its subfolders. Saves (%s) are kept in %s."), dirs, type, cfg->saveDir);
	else snprintf(line, n, tr("Games are read from %s and its subfolders. Saves (%s) are kept next to the games."), dirs, type);
}


static void settings_activate(Config* cfg, int row) {
	settingsMsg[0] = 0;
	settingsMsgRow = row;
	if (rowKind[row] == ROW_RESET || rowKind[row] == ROW_DELCFG) {
		system_action(cfg, row);
		return;
	}
	if (rowKind[row] == ROW_RA_PROXY) {
		proxy_switch(row);
		return;
	}
	confirmRow = -1;
	switch (rowKind[row]) {
	case ROW_LANGUAGE:
		if (config_setting_step(cfg, lang_setting(), 1)) setting_changed(cfg, lang_setting());
		return;
	case ROW_BIOS:
		bios_switch(cfg);
		return;
	case ROW_ROMPATH:
		rompath_switch(cfg);
		return;
	case ROW_ESDE:
		esde_integration_set(!esde_integration_on(), settingsMsg, sizeof(settingsMsg));
		return;
	case ROW_ROTATION:
		android_rotation_set((android_rotation_get() + 1) % 3);
		return;
	case ROW_FOLDERS:
		foldersOpen = true, foldersSel = 0;
		return;
	case ROW_STATES:
		states_switch(cfg);
		return;
	case ROW_STATES_DIR:
		states_dir_pick(cfg);
		return;
	case ROW_UPDATES:
		updatesOpen = true, updatesNotice = false, updatesSel = 0;
		return;
	default:
		break;
	}
	char user[128], err[256];
	int ra = ra_account(user, sizeof(user), err, sizeof(err));
	if (ra == RA_ACCOUNT_OK) {
		ra_sign_out();
		snprintf(settingsMsg, sizeof(settingsMsg), tr("Signed out of RetroAchievements."));
	} else if (ra == RA_ACCOUNT_NONE || ra == RA_ACCOUNT_FAILED) {
		if (android_ra_dialog(user)) raDialogPending = true;
		else snprintf(settingsMsg, sizeof(settingsMsg), tr("Couldn't open the sign-in box."));
	}
}

static bool dir_keep(Config* cfg, int sys, const char* path);
static void system_turn_on(Config* cfg, int sys);

/* GBA DS can write in dir (made if it isn't there): All files access */
static bool can_write_in(const char* dir) {
	mkdirs(dir);
	char test[1100];
	snprintf(test, sizeof(test), "%s/.gba-ds-write-test", dir);
	FILE* f = fopen(test, "w");
	if (!f) return false;
	fclose(f);
	remove(test);
	return true;
}

/* GBA DS's own folder (issue #34): where it's moved to at the next start
 * (android_data_setup), data_dir in data-folder.cfg in the app's storage */
static bool data_folder_wanted(char* out, size_t n) {
	char record[1100];
	return android_data_record(record, sizeof(record)) && kv_get(record, "data_dir", out, n) && out[0] == '/';
}

/* a folder with anything in it but hidden files */
static bool dir_in_use(const char* dir) {
	DIR* d = opendir(dir);
	if (!d) return false;
	bool used = false;
	struct dirent* e;
	while (!used && (e = readdir(d))) used = e->d_name[0] != '.';
	closedir(d);
	return used;
}

static void data_folder_picked(const char* path) {
	const char* home = android_home();
	char to[1100], states[1200], record[1100];
	struct stat st;
	snprintf(to, sizeof(to), "%s", path);
	snprintf(states, sizeof(states), "%s/states", path);
	/* a folder with other things in it (Emulators, the storage's own top):
	 * GBA DS's in a "GBA DS" folder there, not spread among them */
	if (home && strcmp(path, home) && dir_in_use(path) && stat(states, &st) != 0) snprintf(to, sizeof(to), "%s/GBA DS", path);
	size_t hn = home ? strlen(home) : 0;
	if (!android_data_record(record, sizeof(record))) {
		snprintf(settingsMsg, sizeof(settingsMsg), tr("Couldn't keep that choice."));
	} else if (home && !strcmp(to, home)) {
		/* (chosen back before the move happened: nothing to move) */
		kv_set(record, "data_dir", to, "# GBA DS's data folder");
		snprintf(settingsMsg, sizeof(settingsMsg), tr("GBA DS's files are kept there already."));
	} else if (home && !strncmp(to, home, hn) && to[hn] == '/') {
		snprintf(settingsMsg, sizeof(settingsMsg), tr("That's inside GBA DS's folder. Choose one outside it."));
	} else if (!can_write_in(path)) {
		snprintf(settingsMsg, sizeof(settingsMsg),
		         tr("GBA DS can't save files there. Allow it All files access in Android's settings, or choose another folder."));
	} else if (!kv_set(record, "data_dir", to, "# GBA DS's data folder")) {
		snprintf(settingsMsg, sizeof(settingsMsg), tr("Couldn't keep that choice."));
	} else {
		snprintf(settingsMsg, sizeof(settingsMsg),
		         tr("GBA DS's files move to %s the next time it starts. Close GBA DS and open it again."), to);
		fprintf(stderr, "library: data folder to %s at the next start\n", to);
	}
}

/* Answers from the folder picker and the sign-in box, once they come.
 * True if the ROM folder changed. */
static bool settings_poll(Config* cfg) {
	if (raDialogPending) {
		settingsMsgRow = row_of(ROW_RA);
		char user[128], pass[256];
		int st = android_take_ra_credentials(user, sizeof(user), pass, sizeof(pass));
		if (st) raDialogPending = false;
		if (st > 0 && user[0] && pass[0]) ra_sign_in(user, pass);
		else if (st > 0) snprintf(settingsMsg, sizeof(settingsMsg), tr("Enter both your username and your password."));
		memset(pass, 0, sizeof(pass));
	}
	if (!pickPending) return false;
	char path[1024];
	int st = android_take_picked_folder(path, sizeof(path));
	if (!st) return false;
	pickPending = false;
	bool forGames = pickFor <= PICK_GBC;
	settingsMsgRow = forGames && !foldersOpen ? DIR_MSG(pickFor) : row_of(ROW_FOLDERS);
	if (st < 0) {
		snprintf(settingsMsg, sizeof(settingsMsg), tr("No folder chosen."));
		return false;
	}
	if (pickFor == PICK_DATA) {
		data_folder_picked(path);
		return false;
	}
	if (pickFor == PICK_SAVES) {
		if (!can_write_in(path)) {
			snprintf(settingsMsg, sizeof(settingsMsg),
			         tr("GBA DS can't save files there. Allow it All files access in Android's settings, or choose another folder."));
			return false;
		}
		snprintf(cfg->saveDir, sizeof(cfg->saveDir), "%s", path);
		save_library_cfg(cfg);
		snprintf(settingsMsg, sizeof(settingsMsg), tr("Saves will be kept there."));
		fprintf(stderr, "library: saves in %s\n", path);
		return false;
	}
	if (!dir_keep(cfg, pickFor, path)) return false;
	system_turn_on(cfg, pickFor);
	return true;
}

/* ------------------------------------------------------------ Settings > Folders (Android) */

enum { FB_ROMS, FB_SAVES, FB_BESIDE, FB_TYPE, FB_DATA, FB_BACK };

static int folders_buttons(const Config* cfg, int* ids) {
	int n = 0;
	ids[n++] = FB_ROMS, ids[n++] = FB_SAVES;
	if (cfg->saveDir[0]) ids[n++] = FB_BESIDE;
	ids[n++] = FB_TYPE, ids[n++] = FB_DATA, ids[n++] = FB_BACK;
	return n;
}

typedef struct {
	SDL_Rect panel, text, btn[6];
	float px;
} FoldersGeom;

static FoldersGeom folders_geom(int scr, int nb) {
	FoldersGeom g;
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	g.px = px;
	int m = px * 6, rowH = nb > 5 ? px * 12 : px * 14, gap = px * 3;
	g.panel = (SDL_Rect) { m, m, r.w - m * 2, r.h - m * 2 };
	g.text = panel_rows(g.panel, px, rowH, gap, nb, g.btn);
	return g;
}

static void draw_folders(const Config* cfg, int scr, int sel) {
	int ids[6];
	int nb = folders_buttons(cfg, ids);
	FoldersGeom g = folders_geom(scr, nb);
	float px = g.px;
	ui_dim(scr, 200);
	ui_fill_round(scr, g.panel, C_HEADER, px * 4);
	ui_label(scr, g.panel.x + g.panel.w / 2, g.panel.y + px * 12, px * 6, "Folders", C_TEXT);
	for (int i = 0; i < nb; ++i) {
		SDL_Rect b = g.btn[i];
		const char* label = ids[i] == FB_ROMS   ? N_("Choose a ROM folder"): ids[i] == FB_SAVES  ? N_("Choose a save folder"): ids[i] == FB_BESIDE ? N_("Keep saves next to the games"): ids[i] == FB_TYPE   ? (srm_saves(cfg) ? N_("Save files: .srm (RetroArch's)"): N_("Save files: .sav"))
		                  : ids[i] == FB_DATA   ? N_("Choose GBA DS's folder"): "Back";
		ui_key(scr, b, px * 3, i == sel ? KEY_SEL : KEY_PLAIN);
		ui_label(scr, b.x + b.w / 2, b.y + b.h / 2, px * 5, label, C_TEXT);
	}
	int tx = g.text.x, tw = g.text.w, y = g.text.y;
	SDL_Rect clip = { screens[scr].rect.x + g.text.x, screens[scr].rect.y + g.text.y, g.text.w, g.text.h };
	ui_clip(scr, &clip);
	char line[1600];
	if (pickPending) snprintf(line, sizeof(line), tr("Choose a folder in Android's file picker..."));
	else folders_text(cfg, line, sizeof(line));
	y = draw_wrapped(scr, tx, y, tw, px, line, C_TEXT);
	/* GBA DS's own folder, and where it's going */
	char want[1024];
	const char* home = android_home();
	if (home) {
		if (data_folder_wanted(want, sizeof(want)) && strcmp(want, home))
			snprintf(line, sizeof(line), tr("GBA DS's files (states, settings, cheats, overlays) are in %s and move to %s at the next start."), home, want);
		else
			snprintf(line, sizeof(line), tr("GBA DS's files (states, settings, cheats, overlays) are in %s."), home);
		y = draw_wrapped(scr, tx, y + px * 3, tw, px, line, C_TEXT);
	}
	if (settingsMsg[0]) y = draw_wrapped(scr, tx, y + px * 3, tw, px, settingsMsg, C_GOLD);
	draw_wrapped(scr, tx, y + px * 3, tw, px,
	             "A save already next to a game, or in the other type, is copied over the first time you play "
	             "it. .srm is RetroArch's type. Choose its saves folder too to share saves with it.",
	             C_DIM);
	ui_clip(scr, NULL);
}

/* One step of the Folders panel; false once it's closed. */
static bool folders_input(Config* cfg, int ls) {
	int ids[6];
	int nb = folders_buttons(cfg, ids);
	if (foldersSel >= nb) foldersSel = nb - 1;
	int act = -1;
	if (btn_pressed(B_DOWN)) foldersSel = (foldersSel + 1) % nb;
	if (btn_pressed(B_UP)) foldersSel = (foldersSel + nb - 1) % nb;
	if (btn_pressed(B_A) || btn_pressed(B_START)) act = ids[foldersSel];
	if (btn_pressed(B_B) || home_released()) act = FB_BACK;
	Pointer p;
	while (ui_next_pointer(&p)) {
		if (p.screen != ls || p.kind != 1) continue;
		FoldersGeom g = folders_geom(ls, nb);
		SDL_Point pt = { p.x, p.y };
		for (int i = 0; i < nb; ++i) {
			if (SDL_PointInRect(&pt, &g.btn[i])) foldersSel = i, act = ids[i];
		}
		if (act < 0 && !SDL_PointInRect(&pt, &g.panel)) act = FB_BACK;
	}
	if (act >= 0 && act != FB_BACK) settingsMsg[0] = 0;
	switch (act) {
	case FB_ROMS:
	case FB_SAVES:
	case FB_DATA:
		if (pickPending) break;
		pickFor = act == FB_ROMS ? PICK_ROMS : act == FB_SAVES ? PICK_SAVES : PICK_DATA;
		if (android_pick_folder()) pickPending = true;
		else snprintf(settingsMsg, sizeof(settingsMsg), tr("Couldn't open the file picker."));
		break;
	case FB_BESIDE:
		cfg->saveDir[0] = 0;
		save_library_cfg(cfg);
		snprintf(settingsMsg, sizeof(settingsMsg), tr("Saves will be kept next to the games."));
		fprintf(stderr, "library: saves next to the games\n");
		foldersSel = 1;
		break;
	case FB_TYPE:
		snprintf(cfg->saveExt, sizeof(cfg->saveExt), "%s", srm_saves(cfg) ? "sav" : "srm");
		save_library_cfg(cfg);
		fprintf(stderr, "library: saves as .%s\n", cfg->saveExt);
		break;
	case FB_BACK:
		settingsMsg[0] = 0;
		return false;
	default:
		break;
	}
	return true;
}
#else
static int settingsMsgRow; /* the row settingsMsg is about: shown in place of its text */


static void settings_activate(Config* cfg, int row) {
	settingsMsg[0] = 0;
	settingsMsgRow = row;
	if (rowKind[row] == ROW_RESET || rowKind[row] == ROW_DELCFG) {
		system_action(cfg, row);
		return;
	}
	confirmRow = -1;
	if (rowKind[row] == ROW_LANGUAGE) {
		if (config_setting_step(cfg, lang_setting(), 1)) setting_changed(cfg, lang_setting());
	} else if (rowKind[row] == ROW_UPDATES) updatesOpen = true, updatesNotice = false, updatesSel = 0;
	else if (rowKind[row] == ROW_BANANA) banana_integration_set(!banana_integration_on(), settingsMsg, sizeof(settingsMsg));
	else if (rowKind[row] == ROW_ES) es_integration_set(cfg, !es_integration_on(cfg), settingsMsg, sizeof(settingsMsg));
	else if (rowKind[row] == ROW_BIOS) bios_switch(cfg);
	else if (rowKind[row] == ROW_ROMPATH) rompath_switch(cfg);
	else if (rowKind[row] == ROW_STATES) states_switch(cfg);
	else if (rowKind[row] == ROW_STATES_DIR) states_dir_pick(cfg);
}

static bool settings_poll(Config* cfg) {
	(void) cfg;
	return false;
}
#endif

/* ---- System's ROM folders (GEN-41): a folder per system, and whether Game Boy games are listed */
static const char* const sysName[SYS_COUNT] = { "Game Boy Advance", "Game Boy", "Game Boy Color" };
static const char* const sysFolder[SYS_COUNT] = { N_("GBA folder"), N_("Game Boy folder"), N_("Game Boy Color folder") };
static const char* const sysScanKey[SYS_COUNT] = { NULL, "scan_gb", "scan_gbc" };
static const char* const sysDirRow[SYS_COUNT] = { "@dirgba", "@dirgb", "@dirgbc" };

static int dir_row(const char* id) {
	for (int i = 0; i < SYS_COUNT; ++i)
		if (!strcmp(sysDirRow[i], id)) return i;
	return -1;
}

/* why a folder can't be a system's, or NULL */
static const char* dir_refused(const char* path) {
	if (strlen(path) >= sizeof(((Config*) 0)->gbDir)) return N_("That folder's path is too long."); /* (a cut-off path would be another folder) */
	if (strchr(path, ':')) return N_("That folder's path has a colon (:) in it. Choose another folder.");
	DIR* d = opendir(path);
	if (d) return closedir(d), NULL;
#ifdef __ANDROID__
	return N_("GBA DS can't read that folder. Allow it All files access in Android's settings, or choose another folder.");
#else
	return N_("GBA DS can't read this folder. Choose another");
#endif
}

/* a system's folder kept (library.cfg); "": the default place again */
static void dir_set(Config* cfg, int sys, const char* path) {
	if (sys == SYS_GB) snprintf(cfg->gbDir, sizeof(cfg->gbDir), "%s", path);
	else if (sys == SYS_GBC) snprintf(cfg->gbcDir, sizeof(cfg->gbcDir), "%s", path);
	else if (library_folders_picked_only()) snprintf(cfg->romDir, sizeof(cfg->romDir), "%s", path);
	else {
		snprintf(cfg->gbaDir, sizeof(cfg->gbaDir), "%s", path);
		snprintf(cfg->romDir, sizeof(cfg->romDir), "%s", path[0] ? path : cfg->romDefault);
	}
	save_library_cfg(cfg);
	setRescan = true;
	fprintf(stderr, "library: %s folder: %s\n", sysName[sys], path[0] ? path : "(automatic)");
}
static bool dir_keep(Config* cfg, int sys, const char* path) {
	const char* no = dir_refused(path);
	if (no) snprintf(settingsMsg, sizeof(settingsMsg), "%s", tr(no));
	else dir_set(cfg, sys, path);
	return !no;
}
static bool system_on(const Config* cfg, int sys) {
	return sys == SYS_GBA || (sys == SYS_GB ? cfg->scanGb : cfg->scanGbc);
}
static void system_turn_on(Config* cfg, int sys) {
	if (!system_on(cfg, sys) && config_set(cfg, sysScanKey[sys], "1")) setting_changed(cfg, config_setting(sysScanKey[sys]));
}

#ifndef __ANDROID__
/* the folder picker for a system, opened at its folder (else at the GBA one's parent) */
static FolderPick dir_pick(int sys, const char* now, const char* gba, bool chosen, char* out, size_t n) {
	char at[SYS_DIRS_MAX];
	snprintf(at, sizeof(at), "%s", now[0] ? now : gba);
	at[strcspn(at, ":")] = 0;
	return folder_pick(tr(sysFolder[sys]), at, NULL, false, chosen ? N_("Automatic") : NULL, out, n);
}
#endif

/* A system's folder row, or its switch turned on with no folder to read. Choosing one also turns the system on. */
static void dir_choose(Config* cfg, int sys) {
	settingsMsg[0] = 0;
	settingsMsgRow = DIR_MSG(sys);
#ifdef __ANDROID__
	if (pickPending) return;
	pickFor = sys;
	if (android_pick_folder()) pickPending = true;
	else snprintf(settingsMsg, sizeof(settingsMsg), tr("Couldn't open the file picker."));
#else
	char now[SYS_DIRS_MAX], path[1024];
	cfg_dirs(cfg, sys, now, sizeof(now));
	const char* hand = sys == SYS_GBA ? cfg->gbaDir : sys == SYS_GB ? cfg->gbDir : cfg->gbcDir;
	ui_set_backdrop(set_backdrop, cfg);
	FolderPick r = dir_pick(sys, now, cfg->romDir, hand[0] && !library_folders_picked_only(), path, sizeof(path));
	ui_set_backdrop(NULL, NULL);
	if (r == FOLDER_AUTO) dir_set(cfg, sys, "");
	else if (r == FOLDER_CHOSEN && dir_keep(cfg, sys, path)) system_turn_on(cfg, sys);
#endif
}

/* the folder row's value (its last parts) and its note (all of it) */
static void dir_text(const Config* cfg, int sys, char* val, size_t nv, char* note, size_t nn) {
	char dirs[SYS_DIRS_MAX], shown[SYS_DIRS_MAX];
	cfg_dirs(cfg, sys, dirs, sizeof(dirs));
	bool there = dirs_there(dirs, shown, sizeof(shown));
	if (val) {
		int more = 0;
		for (const char* p = shown; *p; ++p) more += *p == ':';
		char first[SYS_DIRS_MAX];
		snprintf(first, sizeof(first), "%.*s", (int) strcspn(shown, ":"), shown);
		if (!shown[0]) snprintf(val, nv, "%s", tr("None"));
		else if (!there) snprintf(val, nv, "%s", tr("Not found"));
		else if (more) snprintf(val, nv, "%s +%d", path_tail(first), more);
		else snprintf(val, nv, "%s", path_tail(first));
	}
	if (note) {
		if (!shown[0]) snprintf(note, nn, "%s", tr("No folder chosen yet."));
		else if (!there) snprintf(note, nn, tr("%s isn't there. Choose where these games are."), shown);
		else {
			size_t l = 0;
			for (const char* p = shown; *p && l + 3 < nn; ++p) {
				if (*p == ':') note[l++] = ',', note[l++] = ' ';
				else note[l++] = *p;
			}
			note[l] = 0;
		}
	}
}


/* ---- Settings (issue #112): six groups as tabs along the top (L / R, or a
 * touch), each a list of rows: the basic ones, then a "More options" row that
 * opens the group's advanced rows in place (System > Always show all options
 * keeps them open). Rows this device can't use aren't there at all; rows only
 * some games have (Faster CPU, Extend screen display) are in those games' own
 * settings, in the pause menu. Changes are kept for all games (prefs.cfg). */
/* the tabs, then pages opened from a row (each with the tab it belongs to: gr_parent) */
enum { GR_DISPLAY, GR_LAYOUT, GR_CONTROLS, GR_PLAY, GR_SYSTEM, GR_COUNT, GR_BUTTONS = GR_COUNT, GR_SAVES, GR_BEZEL, GR_CHANGES, GR_OPTIONS, GR_PATCHES, GR_CHEATS, GR_ALL };
static const char* const grName[GR_ALL] = { N_("Display"), N_("Layout"), N_("Controls"), N_("Play"), N_("System"), N_("Button layout"),
	                                        N_("Saves and folders"), N_("Bezel colors"), N_("Per-game settings"), N_("Game options"), "Patches", "Cheats" };
static const int grIcon[GR_ALL] = { 1, 2, 3, 4, GAME_ICON_SYSTEM, 3, GAME_ICON_SYSTEM, 2, 1, 1, 1, 1 };
/* Game options and its pages: a heading in the tabs' place, no tabs */
static bool opt_page(int g) {
	return g == GR_OPTIONS || g == GR_PATCHES || g == GR_CHEATS;
}
static int gr_parent(int g) {
	return g == GR_BUTTONS ? GR_CONTROLS : g == GR_SAVES ? GR_SYSTEM : g == GR_BEZEL ? GR_LAYOUT : g == GR_CHANGES || opt_page(g) ? -1 : g;
}
/* a row: a setting's key; "|" ends the basic rows; "#" a heading; "@" a row that opens a screen
 * (or, @turning, sets the toggle's settings together); "!" one of System's own rows */
#define GR_MAX 32
static const char* const grRows[GR_ALL][GR_MAX] = {
	[GR_DISPLAY] = { "scale", "smooth", "shader", "color_correction", "|", "map_scale", "lcd_ghosting", "lcd_strength", "brightness_match",
	                 "brightness_top", "brightness_bottom", "#Game Boy games", "gb_size", "gb_scale", "gb_palette", "gb_dual", "gb_border",
	                 "gb_correction", "gb_ghosting", "gb_shader" },
	/* (Layout and DS together, Dec 7: the one-display rows stand in for Gameplay screen on one display) */
	[GR_LAYOUT] = { "one_screen", "swap", "single_layout", "single_size", "pad_cover", "map", "@turning", "overlays", "pinball_live", "|",
	                "screen_placement", "toggle_button", "screen_match", "@bezelcolors", "bezel_logo", "overlay_screens", "@secondbg",
	                "logo_background", "map_interval", "custom_logos", "@logofolder" },
	[GR_CONTROLS] = { "@buttons", "ab_swap", "left_stick_dpad", "pause_menu", "@hotkeys", "|", "turbo_rate", "@map", "menu_combo" },
	[GR_PLAY] = { "fast_forward", "rewind", "save_on_quit", "auto_load", "@hardcore", "|", "game_boy_player", "rumble_strength", "rewind_seconds", "ff_mute", "ff_rewind_signs",
	              "show_fps", "match_display", "frame_buffer", "audio_latency", "audio_auto", "performance", "#Only in this game", "cpu_boost" },
	[GR_SYSTEM] = { "language", "theme", "accent", "show_all", "name_tags", "!updates",
	                "#ROM folders", "@dirgba", "scan_gb", "@dirgb", "scan_gbc", "@dirgbc", "|", "!bios", "!rompath", "@saves",
	                "show_all_options", "#This device", "!banana", "!es", "!esde", "!ra", "!raproxy", "!rotation", "#Start over",
	                "@setup", "!reset", "!delcfg" },
	[GR_BUTTONS] = { "button_right", "button_bottom", "button_top", "button_left", "button_l", "button_r", "button_dpad_up", "button_dpad_down",
	                 "button_dpad_left", "button_dpad_right", "button_start", "button_select" },
	[GR_SAVES] = { "!states", "!statesdir", "!folders" },
	[GR_BEZEL] = { "@inner", "@outer", "@bezelreset" },
	[GR_OPTIONS] = { "@resume", "@restart", "@gamesettings", "@patches", "@cheats", "@favourite", "@resetgame" },
};
enum { IT_SET, IT_ACT, IT_SYS, IT_HEAD, IT_MORE, IT_TURN, IT_COLOR, IT_RESUME, IT_CHEAT, IT_PROW };
/* (IT_RESUME: Game options' Resume and Load from save state side by side; IT_CHEAT: a cheat,
 * sys its index; IT_PROW: a row of the Patches list, sys its index in patchRows) */
typedef struct {
	int type;
	const Setting* st; /* IT_SET */
	const char* id;    /* IT_ACT, IT_TURN; IT_HEAD: its text */
	int sys;           /* IT_SYS: its row in System's own list (rowKind) */
	int more;          /* IT_MORE: how many rows it opens */
} SetItem;
#define SET_ITEMS_MAX (CHEAT_MAX_FILES * (CHEATS_PER_FILE_MAX + 1) + 8)
static SetItem setItemsBuf[SET_ITEMS_MAX]; /* the page's rows, as set_draw and set_input list them */
static int setGroup;        /* GR_*: a tab, or a page opened from one */
static bool grOpen[GR_ALL]; /* More options opened, until Settings closes */

static const struct {
	const char* id;
	int kind;
} sysIds[] = {
	{ "!updates", ROW_UPDATES }, { "!bios", ROW_BIOS }, { "!rompath", ROW_ROMPATH }, { "!states", ROW_STATES }, { "!statesdir", ROW_STATES_DIR },
	{ "!folders", ROW_FOLDERS }, { "!banana", ROW_BANANA }, { "!es", ROW_ES }, { "!esde", ROW_ESDE }, { "!ra", ROW_RA },
	{ "!raproxy", ROW_RA_PROXY }, { "!rotation", ROW_ROTATION }, { "!reset", ROW_RESET }, { "!delcfg", ROW_DELCFG },
};
static int sys_row(const char* id) {
	for (size_t i = 0; i < sizeof(sysIds) / sizeof(*sysIds); ++i) {
		if (strcmp(sysIds[i].id, id)) continue;
		for (int r = 0; r < nRows; ++r)
			if (rowKind[r] == sysIds[i].kind) return r;
		return -1;
	}
	return -1;
}

/* the two screens differ in shape (Screen shapes only means something then) */
static bool screens_differ(void) {
	if (nScreens < 2) return false;
	SDL_Rect a = screens[0].rect, b = screens[1].rect;
	return a.w * b.h != b.w * a.h;
}

/* rows this device can't use: left out */
static bool set_hidden(const char* id) {
	bool one = nScreens < 2;
	if (!strcmp(id, "cpu_boost") && !setHost) return true; /* (only in a game that has it) */
	if (!strcmp(id, "@hardcore") && !setHost) return true;
	/* One screen (GEN-28, issue #159): for all games, from the next start: not in a game's own; the web
	 * player picks its screens itself */
	if (!strcmp(id, "one_screen") && setHost) return true;
#ifdef __wasi__
	if (!strcmp(id, "one_screen")) return true;
#endif /* (only in a game, and only where the game's host shows it: GEN-16) */
	if (!strncmp(id, "@dir", 4) || !strncmp(id, "scan_gb", 7)) {
		/* (GEN-41) the game list's own; the web player and the 3DS (HW-18) have the one folder */
#ifdef __wasi__
		return true;
#endif
		if (setHost || ui_ctr_menus()) return true;
	}
	if (setHost) {
		/* in a game: the screens of the game list's own, and rows this game can't use */
		if (!strcmp(id, "@hotkeys") || !strcmp(id, "@map") || !strcmp(id, "show_all_options")) return true;
		if (!setHost->shown(id)) return true;
	}
	if (ui_ctr_menus()) {
		/* HW-18: what the New 3DS build can't do (3ds/README.md, "What isn't there"): no rewind, no rumble motor,
		 * GBA games only, always its two screens, no pinball view over both, fixed buttons with ZL for the menu */
		static const char* const ctrNo[] = { "rewind", "rewind_seconds", "rumble_strength", "game_boy_player", "gb_size", "gb_scale",
			                                 "gb_palette", "gb_dual", "gb_border", "gb_correction", "gb_ghosting", "gb_shader", "one_screen",
			                                 "pinball_live", "screen_placement", "screen_match", "@map", "menu_combo",
			                                 "shader", "lcd_strength" /* (no shaders: its screens are too coarse for the patterns to show, owner Dec 25) */ };
		for (size_t i = 0; i < sizeof(ctrNo) / sizeof(*ctrNo); ++i)
			if (!strcmp(id, ctrNo[i])) return true;
	}
	if (!strcmp(id, "single_layout") || !strcmp(id, "single_size") || !strcmp(id, "pad_cover")) return !one;
	if (!strcmp(id, "swap") || !strcmp(id, "screen_placement") || !strcmp(id, "brightness_bottom") || !strcmp(id, "brightness_match")) return one;
	if (!strcmp(id, "screen_match")) return !screens_differ();
	if (!strcmp(id, "performance")) return !clocks_available();
#ifdef __wasi__
	if (!strcmp(id, "rumble_strength") || !strcmp(id, "@map")) return true; /* (a browser: no motor, no buttons of its own to map) */
#endif
	return false;
}

/* a row's name here, where it differs from the settings table's */
static const char* set_label(const char* key, const char* label) {
	if (!strcmp(key, "brightness_top") && nScreens < 2) return N_("Screen brightness");
	return label;
}

/* Turning pages: the toggle's two presets (as first-time setup offers them), or Custom */
/* (Turn on their own: no turning by hand, the pages on their timer;
 * Let me turn them: by hand, no timer) */
static int turning_preset(const Config* cfg) {
	if (!cfg->toggle && cfg->autoRotate) return 0;
	if (cfg->toggle && !cfg->autoRotate) return 1;
	return -1;
}
static const char* turning_text(const Config* cfg) {
	int p = turning_preset(cfg);
	return p == 0 ? N_("Turn on their own") : p == 1 ? N_("Let me turn them") : N_("Custom");
}
static void turning_step(Config* cfg) {
	int p = turning_preset(cfg) == 0 ? 1 : 0;
	if (setHost) {
		/* (in a game: for this game, each of the two stepped to the preset's value) */
		if (cfg->toggle != (p == 1)) setHost->change("toggle", 1);
		if (cfg->autoRotate != (p == 0)) setHost->change("auto_rotate", 1);
		return;
	}
	cfg->toggle = p == 1;
	cfg->autoRotate = p == 0;
	setting_changed(cfg, config_setting("toggle"));
	setting_changed(cfg, config_setting("auto_rotate"));
}

static bool opt_patches_busy(void);
static void opt_patches_done(bool wait);
static Uint32 optPatchAt;
static int set_items(const Config* cfg, int group, SetItem* out, int max) {
	if (group == GR_CHANGES) {
		/* in a game: every setting this game has its own of, then its patches and cheats, then the way back */
		int n = 0;
		for (int i = 0; i < config_setting_count() && n < max - 4; ++i) {
			const Setting* st = config_setting_at(i);
			if (setHost && setHost->layer(st) == 2) out[n++] = (SetItem) { .type = IT_SET, .st = st };
		}
		int own = n;
		char v[96];
		bool head = false;
		static const char* const extras[2] = { "@patches", "@cheats" };
		for (int i = 0; i < 2 && n < max - 2; ++i) {
			if (!setHost || !setHost->extra(extras[i], v, sizeof(v))) continue;
			if (!head) out[n++] = (SetItem) { .type = IT_HEAD, .id = N_("Also per-game") }, head = true;
			out[n++] = (SetItem) { .type = IT_ACT, .id = extras[i] };
		}
		if (own && n < max) out[n++] = (SetItem) { .type = IT_ACT, .id = "@resetall" };
		return n;
	}
	if (group == GR_PATCHES) {
		int n = 0;
		if (opt_patches_busy()) return 0; /* (being read) */
		for (int i = 0; i < nPatchRows && n < max; ++i)
			out[n++] = patchRows[i].kind == PR_HEADER ? (SetItem) { .type = IT_HEAD, .id = patchRows[i].label } : (SetItem) { .type = IT_PROW, .sys = i };
		return n;
	}
	if (group == GR_CHEATS) {
		int n = 0;
		if (chtdl_built()) out[n++] = (SetItem) { .type = IT_ACT, .id = "@cheatdl" };
		for (int f = 0; f < optCheats.nFiles; ++f) {
			if (optCheats.nFiles > 1 && n < max) out[n++] = (SetItem) { .type = IT_HEAD, .id = optCheats.files[f].label };
			for (int i = 0; i < optCheats.n && n < max; ++i)
				if (optCheats.items[i].file == f) out[n++] = (SetItem) { .type = IT_CHEAT, .sys = i };
		}
		return n;
	}
	int n = 0, nAdv = 0;
	bool adv = false, open = cfg->showAllOptions || group >= GR_COUNT || grOpen[group];
	SetItem advItems[GR_MAX];
	const char* head = NULL; /* a heading waits for a row under it */
	for (int i = 0; i < GR_MAX && grRows[group][i]; ++i) {
		const char* id = grRows[group][i];
		SetItem it = { 0 };
		if (!strcmp(id, "|")) {
			adv = true;
			head = NULL;
			continue;
		}
		if (id[0] == '#') {
			head = id + 1;
			continue;
		}
		if (set_hidden(id)) continue;
		if (id[0] == '!') {
			it.type = IT_SYS, it.sys = sys_row(id);
			if (it.sys < 0) continue;
		} else if (id[0] == '@') {
			it.type = !strcmp(id, "@resume")                                                    ? IT_RESUME
			          : !strcmp(id, "@turning")                                                   ? IT_TURN
			          : !strcmp(id, "@inner") || !strcmp(id, "@outer") || !strcmp(id, "@secondbg") ? IT_COLOR
			                                                                                        : IT_ACT;
			it.id = id;
		} else {
			it.type = IT_SET, it.st = config_setting(id);
			if (!it.st) continue;
		}
		SetItem* dst = adv ? advItems : out;
		int* k = adv ? &nAdv : &n;
		if (head && *k < max - 1) dst[(*k)++] = (SetItem) { .type = IT_HEAD, .id = head };
		head = NULL;
		if (*k < max) dst[(*k)++] = it;
	}
	if (!adv || !nAdv) return n;
	if (!open) {
		int rows = 0;
		for (int i = 0; i < nAdv; ++i) rows += advItems[i].type != IT_HEAD;
		if (n < max) out[n++] = (SetItem) { .type = IT_MORE, .more = rows };
		return n;
	}
	if (group < GR_COUNT && n < max) out[n++] = (SetItem) { .type = IT_HEAD, .id = N_("Advanced options") };
	for (int i = 0; i < nAdv && n < max; ++i) out[n++] = advItems[i];
	return n;
}


/* one line of prefs.cfg (for keys the settings table doesn't have: colours, folders) */
static void prefs_kv(Config* cfg, const char* key, const char* val) {
	const char* kv[1][2] = { { key, val } };
	char path[1100];
	mkdirs(cfg->stateDir);
	snprintf(path, sizeof(path), "%s/prefs.cfg", cfg->stateDir);
	config_kv_update(path, "# written by gba-ds's menus; overrides gba-ds.cfg", 1, kv);
	fprintf(stderr, "setting: %s = %s (all games)\n", key, val);
}

/* the colour rows: Inner / Outer bezel color, Second screen background */
static char* color_field(Config* cfg, const char* id) {
	return !strcmp(id, "@inner") ? cfg->bezelInner : !strcmp(id, "@outer") ? cfg->bezelOuter : cfg->borderColor;
}
static const char* color_key(const char* id) {
	return !strcmp(id, "@inner") ? "bezel_inner" : !strcmp(id, "@outer") ? "bezel_outer" : "border_color";
}
static const uint32_t colorPresets[3][8] = {
	{ 0x1A1A1A, 0x000000, 0x2B2B2B, 0x3C3C3C, 0x102060, 0x2A1F55, 0x3A1020, 0xE8E6E3 }, /* inner bezel (game.c's picker) */
	{ 0x102060, 0x4B3A8C, 0x000000, 0x9FB7C9, 0xC9C9C9, 0xB03A7A, 0xD66A1E, 0xE8E6E3 }, /* outer bezel */
	{ 0x000000, 0x0E0E1A, 0x1A1A1A, 0x2B2B2B, 0x102060, 0x2A1F55, 0x3A1020, 0xE8E6E3 }, /* second screen background */
};

static SDL_Color rgb_of(const char* hex) {
	uint32_t c = (uint32_t) strtoul(hex, NULL, 16);
	return (SDL_Color) { (c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF, 255 };
}

/* the action rows' names */
static const char* act_label(const char* id) {
	static const char* const names[][2] = {
		{ "@map", N_("Map buttons") }, { "@hotkeys", N_("Hotkeys") }, { "@buttons", N_("Button layout") }, { "@bezelcolors", N_("Bezel colors") },
		{ "@logofolder", N_("Scraped logos folder") }, { "@saves", N_("Saves and folders") }, { "@setup", N_("Run setup again") },
		{ "@bezelreset", N_("Reset bezel colors") }, { "@inner", N_("Inner bezel color") }, { "@outer", N_("Outer bezel color") },
		{ "@secondbg", N_("Second screen background") }, { "@patches", "Patches" }, { "@cheats", "Cheats" },
		{ "@hardcore", N_("Hardcore achievements") },
		{ "@resetall", N_("Use the all-games settings for everything") }, { "@resume", N_("Resume") }, { "@restart", N_("Restart") },
		{ "@gamesettings", N_("Per-game settings") }, { "@favourite", N_("Favorite") }, { "@resetgame", N_("Reset per-game settings") },
		{ "@loadstate", N_("Load from save state") },
		{ "@dirgba", N_("GBA folder") }, { "@dirgb", N_("Game Boy folder") }, { "@dirgbc", N_("Game Boy Color folder") },
	};
	for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
		if (!strcmp(names[i][0], id)) return names[i][1];
	return id;
}

/* ---- how many games have their own value for each setting (states/<game>.cfg),
 * counted as Settings opens: "3 games differ" by the row */
#define DIFF_MAX 160
static struct {
	char key[32];
	int n;
} diffKeys[DIFF_MAX];
static int nDiffKeys;
static void diff_scan(const Config* cfg) {
	nDiffKeys = 0;
	DIR* d = opendir(cfg->stateDir);
	if (!d) return;
	static const char* const notGames[] = { "prefs.cfg", "library.cfg", "hotkeys.cfg", "gba-ds.cfg", "data-folder.cfg", "rotation.cfg", "update.cfg" };
	struct dirent* e;
	while ((e = readdir(d))) {
		size_t l = strlen(e->d_name);
		if (l < 5 || strcmp(e->d_name + l - 4, ".cfg") || e->d_name[0] == '.') continue;
		bool skip = false;
		for (size_t i = 0; i < sizeof(notGames) / sizeof(*notGames); ++i) skip |= !strcmp(e->d_name, notGames[i]);
		if (skip) continue;
		char path[1400];
		snprintf(path, sizeof(path), "%s/%s", cfg->stateDir, e->d_name);
		FILE* f = fopen(path, "r");
		if (!f) continue;
		char line[600], seen[48][32];
		int nSeen = 0;
		while (fgets(line, sizeof(line), f)) {
			char k[32];
			if (line[0] == '#' || sscanf(line, " %31[^= \t\r\n] =", k) != 1) continue;
			if (!strcmp(k, "ff_speed")) snprintf(k, sizeof(k), "fast_forward"); /* (one row) */
			bool dup = false;
			for (int i = 0; i < nSeen; ++i) dup |= !strcmp(seen[i], k);
			if (dup || nSeen >= 48) continue;
			snprintf(seen[nSeen++], 32, "%s", k);
			int j = 0;
			while (j < nDiffKeys && strcmp(diffKeys[j].key, k)) ++j;
			if (j == nDiffKeys) {
				if (nDiffKeys >= DIFF_MAX) continue;
				snprintf(diffKeys[nDiffKeys].key, sizeof(diffKeys[0].key), "%s", k), diffKeys[nDiffKeys++].n = 0;
			}
			++diffKeys[j].n;
		}
		fclose(f);
	}
	closedir(d);
}
static int diff_count(const char* key) {
	for (int i = 0; i < nDiffKeys; ++i)
		if (!strcmp(diffKeys[i].key, key)) return diffKeys[i].n;
	return 0;
}
/* a row's count: a colour row and Turning pages by the keys they write */
static int item_diff(const SetItem* it) {
	if (it->type == IT_SET) return diff_count(it->st->key);
	if (it->type == IT_COLOR) return diff_count(color_key(it->id));
	if (it->type == IT_TURN) return SDL_max(diff_count("toggle"), diff_count("auto_rotate"));
	return 0;
}

/* ---- Controls > Button layout, drawn as the device: the shoulders, the D-pad
 * and the four face buttons, each with what it gives the game (items 0-9:
 * right, bottom, top, left, L, R, D-pad up, down, left, right) */
#define BTN_PIC 12
static const char* const btnPicName[BTN_PIC] = { "A", "B", "X", "Y", "L1", "R1", N_("Up"), N_("Down"), N_("Left"), N_("Right"), N_("Start"), N_("Select") };
static void btn_pic_rects(int listY, int listH, int w, float u, SDL_Rect out[BTN_PIC], SDL_Rect* body) {
	int top = listY + (int) (12 * u), h = listH - (int) (120 * u);
	int s = SDL_min((int) (78 * u), h / 4), gap = s / 6;
	int cyy = top + (int) (70 * u) + (h - (int) (70 * u)) / 2;
	int lx = w * 27 / 100, rx = w * 73 / 100;
	*body = (SDL_Rect) { (int) (40 * u), top + (int) (30 * u), w - (int) (80 * u), h - (int) (30 * u) };
	/* the face buttons: right, bottom, top, left of a diamond */
	out[0] = (SDL_Rect) { rx + s / 2 + gap, cyy - s / 2, s, s };
	out[1] = (SDL_Rect) { rx - s / 2, cyy + s / 2 + gap, s, s };
	out[2] = (SDL_Rect) { rx - s / 2, cyy - s * 3 / 2 - gap, s, s };
	out[3] = (SDL_Rect) { rx - s * 3 / 2 - gap, cyy - s / 2, s, s };
	/* the shoulders */
	int sw = w * 22 / 100, sh = (int) (44 * u);
	out[4] = (SDL_Rect) { (int) (70 * u), top, sw, sh };
	out[5] = (SDL_Rect) { w - (int) (70 * u) - sw, top, sw, sh };
	/* the D-pad: up, down, left, right round a middle */
	out[6] = (SDL_Rect) { lx - s / 2, cyy - s / 2 - s, s, s };
	out[7] = (SDL_Rect) { lx - s / 2, cyy + s / 2, s, s };
	out[8] = (SDL_Rect) { lx - s / 2 - s, cyy - s / 2, s, s };
	out[9] = (SDL_Rect) { lx + s / 2, cyy - s / 2, s, s };
	/* Select and Start: two pills between the D-pad and the face buttons, low down */
	int pw = (int) (92 * u), phh = (int) (34 * u), py = cyy + s;
	out[11] = (SDL_Rect) { w / 2 - pw - (int) (8 * u), py, pw, phh };
	out[10] = (SDL_Rect) { w / 2 + (int) (8 * u), py, pw, phh };
}

/* System's own rows: their label and value (the older panel's "Label: Value", split) */
static void sys_text(const Config* cfg, int row, char* lab, size_t nl, char* val, size_t nv) {
	const char* s = "";
	int k = rowKind[row];
	bool shared = !strcmp(cfg->stateFolder, "retroarch");
	switch (k) {
	case ROW_BIOS: s = bios_label(cfg); break;
	case ROW_ROMPATH: s = rompath_label(cfg); break;
	case ROW_STATES: s = shared ? N_("Save states: Shared with RetroArch") : N_("Save states: GBA DS only"); break;
	case ROW_STATES_DIR: s = N_("RetroArch's state folder"); break;
	case ROW_RESET: s = confirmRow == row ? N_("Are you sure? Reset settings") : N_("Reset settings to defaults"); break;
	case ROW_DELCFG: s = confirmRow == row ? N_("Are you sure? Delete them") : N_("Delete per-game settings"); break;
#ifdef __ANDROID__
	case ROW_ESDE: s = esde_integration_on() ? N_("GBA DS in ES-DE: On") : N_("GBA DS in ES-DE: Off"); break;
	case ROW_FOLDERS: s = "Folders"; break;
	case ROW_RA_PROXY: s = proxy_label(row); break;
	case ROW_ROTATION:
		s = android_rotation_get() == 1 ? N_("Rotation: Portrait") : android_rotation_get() == 2 ? N_("Rotation: Landscape") : N_("Rotation: Auto");
		break;
	case ROW_RA: {
		char user[128], err[256];
		int ra = ra_account(user, sizeof(user), err, sizeof(err));
		s = ra == RA_ACCOUNT_OK     ? N_("RetroAchievements: Sign out")
		    : ra == RA_ACCOUNT_BUSY ? N_("RetroAchievements: Signing in...")
		    : ra == RA_ACCOUNT_OFF  ? N_("RetroAchievements: Off")
		                            : N_("RetroAchievements: Sign in");
		break;
	}
#else
	case ROW_BANANA: s = banana_integration_on() ? N_("GBA DS in BananaOS's GBA list: On") : N_("GBA DS in BananaOS's GBA list: Off"); break;
	case ROW_ES: s = es_integration_on(cfg) ? N_("GBA DS in EmulationStation: On") : N_("GBA DS in EmulationStation: Off"); break;
#endif
	default: s = N_("Updates"); break;
	}
	s = tr(s);
	const char* c = strstr(s, ": ");
	if (!c) {
		snprintf(lab, nl, "%s", s);
		val[0] = 0;
		return;
	}
	snprintf(lab, nl, "%.*s", (int) (c - s), s);
	snprintf(val, nv, "%s", c + 2);
}

/* System's own rows: the note for the selected one (a message from switching it in its place) */
static const char* sys_note(const Config* cfg, int row, char* line, size_t n, SDL_Color* col) {
	*col = C_DIM;
	if (settingsMsg[0] && settingsMsgRow == row) {
		*col = C_GOLD;
		return settingsMsg;
	}
	switch (rowKind[row]) {
	case ROW_BIOS: return bios_note(cfg, col);
	case ROW_ROMPATH: return rompath_note();
	case ROW_RESET:
	case ROW_DELCFG: return NULL;
	case ROW_STATES: states_text(cfg, line, n); return line;
	case ROW_STATES_DIR: states_dir_text(cfg, line, n); return line;
#ifdef __ANDROID__
	case ROW_ESDE:
		return N_("Makes GBA DS ES-DE's emulator for Game Boy Advance games. For a game it doesn't support, "
		          "pick another in ES-DE (the game's metadata > Alternative emulator).");
	case ROW_RA_PROXY: proxy_note(line, n); return line;
	case ROW_ROTATION:
		return android_rotation_get() == 1 ? N_("Held upright, the two screens sit one above the other. Either way up.")
		       : android_rotation_get() == 2 ? N_("Held sideways, the two screens sit side by side. Either way round.")
		                                     : N_("Follows how you hold the phone, and Android's rotation lock.");
	case ROW_FOLDERS:
		return cfg->saveDir[0] ? N_("Where games are read from, and the folder their saves are kept in.") : N_("Where games are read from. Their saves are kept next to them.");
	case ROW_RA: {
		char user[128], err[256];
		int ra = ra_account(user, sizeof(user), err, sizeof(err));
		if (raDialogPending) snprintf(line, n, "%s", tr("Enter your account in the sign-in box..."));
		else if (ra == RA_ACCOUNT_OK) snprintf(line, n, tr("Signed in as %s. Achievements are earned in casual mode."), user);
		else if (ra == RA_ACCOUNT_BUSY) snprintf(line, n, tr("Signing in as %s..."), user);
		else if (ra == RA_ACCOUNT_FAILED) {
			size_t e = strlen(err);
			while (e && (err[e - 1] == '.' || err[e - 1] == ' ')) err[--e] = 0;
			snprintf(line, n, tr("Couldn't sign in as %s%s%s. Sign in to try again."), user, err[0] ? ": " : "", err);
			*col = C_GOLD;
		} else if (ra == RA_ACCOUNT_OFF) snprintf(line, n, "%s", tr("Turned off in gba-ds.cfg (retroachievements = 0)."));
		else
			snprintf(line, n, "%s", tr("Earn achievements in casual mode with your retroachievements.org account. GBA DS keeps a sign-in token, not your password."));
		return line;
	}
#else
	case ROW_BANANA:
		return N_("Games picked in BananaOS's Game Boy Advance list start in GBA DS when it supports them. "
		          "Restart BananaOS after switching this. Other games play in RetroArch, without BananaOS's "
		          "second screen.");
	case ROW_ES:
		return N_("Adds GBA DS to EmulationStation's emulators for Game Boy Advance games. Pick it for one "
		          "game (Advanced Game Options > Emulator) or for all of them (the system's advanced "
		          "settings). Your other emulators keep working.");
#endif
	default: return update_blurb();
	}
}

/* ---- layout: the unit u is 1 at 768 pixels high (the RG DS Plus), as the mock-ups are drawn */
typedef struct {
	float u;
	SDL_Rect r;                 /* the screen */
	int tabsH, scopeH, helpH;   /* the strips */
	int listY, listH, side;     /* the rows' area */
	int rowH, headH, moreH, gap;
} SetGeom;
static SetGeom set_geom(int scr) {
	SetGeom g;
	g.r = screens[scr].rect;
	g.r.x = g.r.y = 0;
	g.u = SDL_min(g.r.h / 768.0f, g.r.w / 600.0f);
	g.tabsH = (int) (84 * g.u), g.scopeH = (int) (42 * g.u), g.helpH = (int) (58 * g.u);
	g.side = (int) (16 * g.u), g.gap = (int) (5 * g.u);
	g.rowH = (int) (78 * g.u), g.headH = (int) (38 * g.u), g.moreH = (int) (64 * g.u);
	if (ui_ctr_menus()) {
		/* HW-18: on the 3DS's 320 x 240, a larger unit (five rows, text 8 to 9 pixels tall), and the line under the
		 * tabs and the chosen row's note on the top screen instead (set_draw_top) */
		g.u = g.r.h / 571.0f;
		g.tabsH = (int) (84 * g.u), g.helpH = (int) (58 * g.u), g.scopeH = 0;
		g.side = (int) (16 * g.u), g.gap = (int) (5 * g.u);
		g.rowH = (int) (78 * g.u), g.headH = (int) (38 * g.u), g.moreH = (int) (64 * g.u);
	}
	if (opt_page(setGroup)) g.scopeH = 0; /* (its heading is in the tabs' place) */
	if (ui_ctr_menus() && setGroup >= GR_COUNT && !opt_page(setGroup)) g.scopeH = (int) (42 * g.u);
	g.listY = g.tabsH + g.scopeH;
	if (opt_page(setGroup) || (ui_ctr_menus() && !g.scopeH)) g.listY += (int) (10 * g.u); /* (room for the selected row's ring under the heading's or the tabs' line) */
	g.listH = g.r.h - g.helpH - g.listY - (int) (4 * g.u);
	return g;
}
static int item_h(const SetGeom* g, const SetItem* it) {
	if (setGroup == GR_CHANGES && it->type == IT_SET) return g->rowH + (int) (20 * g->u); /* (a line for all games' value) */
	if (it->type == IT_RESUME) return g->rowH * 2; /* (Resume and Load from save state: twice as tall) */
	return it->type == IT_HEAD ? g->headH : it->type == IT_MORE ? g->moreH : g->rowH;
}
/* the selected row's note, under its name inside the row: how much taller it makes it */
static int note_h(const SetGeom* g, const char* note) {
	if (!note || !note[0] || ui_ctr_menus()) return 0; /* (the 3DS: on the top screen, HW-18) */
	int w = g->r.w - g->side * 2 - (int) (60 * g->u);
	return ui_font_wrap_height(TF_BODY, w, (int) (15 * g->u), note) + (int) (6 * g->u);
}

/* a note with the player's own hotkeys put in ({toggle}, {ff}...: hotkeys_text), translated */
static const char* note_hk(const Config* cfg, const char* r) {
	static char buf[800];
	if (!r) return r;
	const char* t = tr(r);
	return strchr(t, '{') ? hotkeys_text(cfg, t, buf, sizeof(buf)) : r;
}

/* Android without All files access (GbaDsActivity sets GBADS_FILES_ACCESS=0; a test sets it on the host) */
static bool files_access_missing(void) {
	const char* v = getenv("GBADS_FILES_ACCESS");
	return v && !strcmp(v, "0");
}
static const char* item_note(const Config* cfg, const SetItem* it, char* line, size_t n, SDL_Color* col) {
	*col = C_DIM;
	if (it->type == IT_SYS) return sys_note(cfg, it->sys, line, n, col);
	if (it->type == IT_TURN) return note_hk(cfg, N_("Some games show pages on the second screen, like a map and your party. GBA DS can turn them for you, or you can turn them with {toggle} or the turn button."));
	if (it->type == IT_COLOR)
		return !strcmp(it->id, "@secondbg") ? N_("The color around the map or logo on the second screen.")
		                                    : N_("GBA DS's own bezel around the picture.");
	if (it->type == IT_RESUME) return NULL; /* (written inside it) */
	if (it->type == IT_PROW) return patchRows[it->sys].note[0] ? patchRows[it->sys].note : NULL;
	if (it->type == IT_CHEAT) {
		/* (its whole description when the row cuts it) */
		const char* d = optCheats.items[it->sys].desc;
		return strlen(d) > 44 ? d : NULL;
	}
	if (it->type == IT_ACT) {
		if (!strcmp(it->id, "@cheatdl")) {
			if (optCheatNote[0]) {
				*col = C_GOLD;
				return optCheatNote;
			}
			if (!optCheats.n && files_access_missing()) {
				/* (issue #168: Android without All files access doesn't see "GBA DS/cheats" on the storage) */
				char dir[1100];
				cheats_own_dir(optLib ? optLib : cfg, dir, sizeof(dir));
				static const char storage[] = "/storage/emulated/0/";
				const char* d = !strncmp(dir, storage, sizeof(storage) - 1) ? dir + sizeof(storage) - 1 : dir;
				snprintf(line, n, tr("GBA DS can't see your \"GBA DS\" folder: allow it All files access in Android's settings, or put cheat files in %s"), d);
				*col = C_GOLD;
				return line;
			}
			return N_("Gets this game's cheats from libretro-database (CC BY-SA 4.0). The ones you have on stay on.");
		}
		if (!strcmp(it->id, "@logofolder")) {
			if (!cfg->logoFolder[0]) return N_("A folder of logos named like your ROM files, as scrapers save them. None chosen yet.");
			snprintf(line, n, "%s", cfg->logoFolder);
			return line;
		}
		if (dir_row(it->id) >= 0) {
			if (settingsMsg[0] && settingsMsgRow == DIR_MSG(dir_row(it->id))) {
				*col = C_GOLD;
				return settingsMsg;
			}
			dir_text(cfg, dir_row(it->id), NULL, 0, line, n);
			return line;
		}
		if (!strcmp(it->id, "@resetall")) return N_("Every setting above goes back to the value for all games. Patches and cheats stay as they are.");
		if (optSel >= 0 && !strcmp(it->id, "@patches")) return N_("Which patches are on, and in what order. Used the next time the game starts.");
		if (optSel >= 0 && !strcmp(it->id, "@cheats")) return N_("Which cheats are on when the game starts.");
		if (!strcmp(it->id, "@patches") || !strcmp(it->id, "@cheats")) return N_("Opens it in the pause menu.");
		if (!strcmp(it->id, "@hardcore")) return N_("No save states, rewind, cheats or fast forward. Switching it starts the game over.");
		if (!strcmp(it->id, "@restart")) return N_("Starts the game from the beginning, without a save state.");
		if (!strcmp(it->id, "@gamesettings")) return N_("Settings for just this game, used the next time it starts.");
		if (!strcmp(it->id, "@favourite")) return N_("Favorites are listed first.");
		if (!strcmp(it->id, "@resetgame")) return opt_own_count() ? N_("This game goes back to the settings for all games. Patches and cheats stay as they are.") : N_("This game has no per-game settings.");
		return !strcmp(it->id, "@map")           ? N_("Choose what each of this device's buttons does.")
		       : !strcmp(it->id, "@hotkeys")     ? N_("Shortcuts you use in a game by holding the hotkey button and pressing another.")
		       : !strcmp(it->id, "@bezelcolors") ? N_("The inner and outer colors of GBA DS's bezel.")
		       : !strcmp(it->id, "@saves")       ? N_("Where save states are kept (GBA DS only or shared with RetroArch), and GBA DS's folders.")
		       : !strcmp(it->id, "@setup")       ? N_("Go through first-time setup again (language, controls, screens, look, pages and games).")
		       : !strcmp(it->id, "@bezelreset")  ? N_("Back to GBA DS's own bezel colors.")
		                                         : N_("What each button and D-pad direction does in games.");
	}
	if (it->type != IT_SET) return NULL;
	if (setGroup == GR_CHANGES) return set_row_off(cfg, it->st); /* (the row's second line says all games' value instead) */
	bool fGrey = false;
	const char* f = !strcmp(it->st->key, "smooth") ? ui_filter_note(cfg->filter, &fGrey) : NULL;
	const char* off = set_row_off(cfg, it->st);
	return f ? f : off ? off : note_hk(cfg, it->st->note);
}

/* rows from the top one (setTop) that fit, the selected one with its note */
static int set_fit(const Config* cfg, const SetGeom* g, const SetItem* items, int n, int top, int sel) {
	int y = 0, k = 0;
	char line[1400];
	SDL_Color col;
	for (int i = top; i < n; ++i) {
		int h = item_h(g, &items[i]) + (i == sel ? note_h(g, item_note(cfg, &items[i], line, sizeof(line), &col)) : 0);
		if (y + h > g->listH && k > 0) break;
		y += h + g->gap, ++k;
	}
	return k;
}
static void set_keep_visible(const Config* cfg, const SetGeom* g, const SetItem* items, int n) {
	if (setSel < setTop) setTop = setSel;
	/* a heading above the row chosen comes with it */
	if (setTop == setSel && setTop > 0 && items[setTop - 1].type == IT_HEAD) --setTop;
	while (setTop < setSel && setSel >= setTop + set_fit(cfg, g, items, n, setTop, setSel)) ++setTop;
	setTop = SDL_clamp(setTop, 0, SDL_max(0, n - 1));
}

/* a switch for an on / off row: a sunken track, the knob at the end it's set to */
static void draw_switch(int scr, int x, int cy, float u, bool on, bool dim) {
	int w = (int) (66 * u), h = (int) (36 * u), k = h - (int) (8 * u);
	SDL_Color sel;
	SDL_Color b, rim, hi, lo, edge, ring;
	ui_key_palette(KEY_SEL, &b, &rim, &hi, &lo, &edge, &ring);
	sel = hi;
	SDL_Color track = on ? sel : (SDL_Color) { 40, 44, 72, 255 };
	if (dim) track.a = 120;
	SDL_Rect t = { x - w, cy - h / 2, w, h };
	ui_fill_round(scr, (SDL_Rect) { t.x - 1, t.y - 1, t.w + 2, t.h + 2 }, (SDL_Color) { 0, 0, 0, 90 }, h / 2 + 1);
	ui_fill_round(scr, t, track, h / 2);
	ui_fill_round(scr, (SDL_Rect) { t.x + 2, t.y + 2, t.w - 4, h / 3 }, (SDL_Color) { 0, 0, 0, 50 }, h / 3);
	int kx = on ? t.x + t.w - k - (int) (4 * u) : t.x + (int) (4 * u);
	SDL_Rect kr = { kx, cy - k / 2, k, k };
	ui_fill_round(scr, (SDL_Rect) { kr.x, kr.y + (int) (2 * u), k, k }, (SDL_Color) { 0, 0, 0, 90 }, k / 2);
	ui_fill_round(scr, kr, (SDL_Color) { 206, 210, 230, 255 }, k / 2);
	ui_fill_round(scr, (SDL_Rect) { kr.x + k / 6, kr.y + k / 8, k * 2 / 3, k / 2 }, (SDL_Color) { 255, 255, 255, 255 }, k / 3);
}

/* a key, with the mock-ups' gloss over its top half */
static void set_key(int scr, SDL_Rect r, int radius, int state) {
	ui_key(scr, r, radius, state);
	ui_fill_round(scr, (SDL_Rect) { r.x + 3, r.y + 3, r.w - 6, r.h / 2 - 3 }, (SDL_Color) { 255, 255, 255, state == KEY_SEL ? 34 : 18 }, SDL_max(1, radius - 3));
}

/* the tabs: System is the game list's alone */
static int tab_count(void) {
	return setHost ? GR_SYSTEM : GR_COUNT;
}
static SDL_Rect set_tab(const SetGeom* g, int i) {
	int lw = (int) (72 * g->u), w = (g->r.w - lw * 2) / tab_count(); /* (clear of L1 / R1: they end at 65u) */
	return (SDL_Rect) { lw + i * w, 0, w, g->tabsH };
}
static SDL_Rect set_back_hit; /* the help bar's "B Back", for a touch */

/* Button layout: the device, each button with what it gives the game; the
 * selected one's name, value and note in a panel under it */
static void set_draw_buttons(const Config* cfg, int scr, const SetGeom* g, const SetItem* items, int n) {
	float u = g->u;
	SDL_Rect rc[BTN_PIC], body;
	btn_pic_rects(g->listY, g->listH, g->r.w, u, rc, &body);
	ui_fill_round(scr, body, C_HEADER, (int) (40 * u));
	ui_fill_round(scr, (SDL_Rect) { body.x + 3, body.y + 3, body.w - 6, body.h - 6 }, C_ROW, (int) (38 * u));
	char val[64];
	int vc = (int) (14 * u);
	for (int i = 0; i < BTN_PIC && i < n; ++i) {
		const SetItem* it = &items[i];
		bool sel = i == setSel;
		set_key(scr, rc[i], i >= 10 ? rc[i].h / 2 : i >= 6 ? (int) (8 * u) : i >= 4 ? (int) (12 * u) : rc[i].w / 2, sel ? KEY_SEL : KEY_PLAIN);
		ui_font_text(scr, TF_BOLD, rc[i].x + rc[i].w / 2, rc[i].y + rc[i].h / 2, i >= 6 ? (int) (13 * u) : (int) (20 * u), btnPicName[i], C_TEXT, 0);
		config_setting_text(cfg, it->st, val, sizeof(val));
		/* the value outside the button: above the top ones, below the bottom ones, beside the sides */
		int x = rc[i].x + rc[i].w / 2, y = rc[i].y + rc[i].h + vc, al = 0;
		if (i == 2 || i == 6) y = rc[i].y - vc;
		if (i == 0 || i == 9) x = rc[i].x + rc[i].w + (int) (8 * u), y = rc[i].y + rc[i].h / 2, al = -1;
		if (i == 3 || i == 8) x = rc[i].x - (int) (8 * u), y = rc[i].y + rc[i].h / 2, al = 1;
		if (i == 4 || i == 5) y = rc[i].y + rc[i].h + vc;
		ui_font_text(scr, TF_BOLD, x, y, vc, val, sel ? C_GOLD : C_DIM, al);
	}
	/* the panel: the selected button, its value with arrows, and its note */
	if (setSel < 0 || setSel >= n) return;
	const SetItem* it = &items[setSel];
	SDL_Rect p = { g->side, g->listY + g->listH - (int) (96 * u), g->r.w - g->side * 2, (int) (92 * u) };
	set_key(scr, p, (int) (14 * u), KEY_SEL);
	int ly = p.y + (int) (28 * u), ax = p.x + p.w - (int) (22 * u);
	ui_font_text(scr, TF_BOLD, p.x + (int) (22 * u), ly, (int) (21 * u), it->st->label, C_TEXT, -1);
	config_setting_text(cfg, it->st, val, sizeof(val));
	int w = ui_font_width(TF_BOLD, (int) (19 * u), val);
	ui_font_text(scr, TF_BOLD, ax, ly, (int) (20 * u), "›", C_TEXT, 1);
	ui_font_text(scr, TF_BOLD, ax - (int) (20 * u), ly, (int) (19 * u), val, C_TEXT, 1);
	ui_font_text(scr, TF_BOLD, ax - (int) (28 * u) - w, ly, (int) (20 * u), "‹", C_TEXT, 1);
	if (it->st->note) ui_font_wrap(scr, TF_BODY, p.x + (int) (22 * u), p.y + (int) (52 * u), p.w - (int) (44 * u), (int) (15 * u), it->st->note, C_DIM);
}

/* "Keep it for": the selected row's three layers side by side, the one in use lit */
static SDL_Rect drawer_panel(const SetGeom* g) {
	int h = (int) (176 * g->u);
	return (SDL_Rect) { g->side, g->r.h - g->helpH - h - (int) (8 * g->u), g->r.w - g->side * 2, h };
}
static SDL_Rect drawer_rung(const SetGeom* g, int i) {
	SDL_Rect p = drawer_panel(g);
	int m = (int) (16 * g->u), gap = (int) (10 * g->u), w = (p.w - m * 2 - gap * 2) / 3;
	return (SDL_Rect) { p.x + m + i * (w + gap), p.y + (int) (56 * g->u), w, p.h - (int) (72 * g->u) };
}
static void set_draw_drawer(const Config* cfg, int scr, const SetGeom* g, const SetItem* it) {
	float u = g->u;
	SDL_Rect p = drawer_panel(g);
	ui_fill(scr, (SDL_Rect) { 0, g->listY, g->r.w, p.y - g->listY }, (SDL_Color) { 0, 0, 0, 120 });
	ui_fill_round(scr, p, C_EDGE, (int) (16 * u));
	ui_fill_round(scr, (SDL_Rect) { p.x + 2, p.y + 2, p.w - 4, p.h - 4 }, C_HEADER, (int) (15 * u));
	char t[160];
	snprintf(t, sizeof(t), tr("Change %s for which games?"), tr(it->st->label));
	ui_font_text(scr, TF_BOLD, p.x + (int) (20 * u), p.y + (int) (28 * u), fit_cap(TF_BOLD, (int) (19 * u), p.w - (int) (40 * u), t), t, C_TEXT, -1);
	static const char* const names[3] = { N_("Default"), N_("All games"), N_("This game") };
	int inUse = setHost->layer(it->st);
	for (int i = 0; i < 3; ++i) {
		SDL_Rect r = drawer_rung(g, i);
		set_key(scr, r, (int) (12 * u), i == drawerRung ? KEY_SEL : KEY_PLAIN);
		if (i == inUse) {
			SDL_Color lc = i == 2 ? (SDL_Color) { 196, 150, 40, 255 } : i == 1 ? (SDL_Color) { 64, 120, 220, 255 } : C_DIM;
			ui_fill_round(scr, (SDL_Rect) { r.x + (int) (10 * u), r.y + (int) (10 * u), (int) (12 * u), (int) (12 * u) }, lc, (int) (6 * u));
		}
		ui_font_text(scr, TF_BOLD, r.x + r.w / 2, r.y + (int) (26 * u), (int) (16 * u), names[i], C_TEXT, 0);
		char v[96];
		setHost->value_at(it->st, i, v, sizeof(v));
		const char* vs = v[0] ? v : tr("None yet");
		ui_font_text(scr, TF_BOLD, r.x + r.w / 2, r.y + r.h - (int) (26 * u), fit_cap(TF_BOLD, (int) (15 * u), r.w - (int) (12 * u), vs), vs, v[0] ? C_GOLD : C_DIM, 0);
	}
}

/* Game options' first row (issue #112): Resume, four fifths wide, saying which state it starts
 * from, and Load from save state beside it */
#define OPT_RESUME_W(w, gap) (((w) - (gap)) * 4 / 5)
static void opt_draw_resume(int scr, const SetGeom* g, SDL_Rect r, bool sel) {
	float u = g->u;
	int gap = (int) (8 * u), lw = OPT_RESUME_W(r.w, gap);
	SDL_Rect a = { r.x, r.y, lw, r.h }, b = { r.x + lw + gap, r.y, r.w - lw - gap, r.h };
	set_key(scr, a, (int) (14 * u), sel && optCol == 0 ? KEY_SEL : KEY_PLAIN);
	set_key(scr, b, (int) (14 * u), sel && optCol == 1 && optAnyState ? KEY_SEL : KEY_PLAIN);
	int px = a.x + (int) (22 * u), tc = (int) (26 * u);
	if (!optHasResume) {
		/* no state to resume from: it starts the game */
		ui_font_text(scr, TF_BOLD, px, a.y + a.h / 2, fit_cap(TF_BOLD, tc, a.w - (int) (44 * u), tr("Start game")), "Start game", C_TEXT, -1);
	} else {
		char line[240], when[64];
		opt_when(optResumeTime, when, sizeof(when));
		if (optResumeSlot < 0) snprintf(line, sizeof(line), tr("Starts the game from the auto save, saved %s."), when);
		else snprintf(line, sizeof(line), tr("Starts the game from slot %d, saved %s."), optResumeSlot, when);
		/* the name with its state, and the line under it: one block, centred top to bottom */
		int hc = (int) (16 * u), lgap = (int) (12 * u);
		int lwid = a.w - (int) (44 * u), hh = ui_font_wrap_height(TF_BODY, lwid, hc, line);
		int top = a.y + (a.h - (tc + lgap + hh)) / 2, ty = top + tc / 2;
		ui_font_text(scr, TF_BOLD, px, ty, fit_cap(TF_BOLD, tc, lwid, tr("Resume")), "Resume", C_TEXT, -1);
		ui_font_wrap(scr, TF_BODY, px, top + tc + lgap, lwid, hc, line, C_TEXT); /* (the name's colour: which state it is, said here) */
	}
	/* Load from save state (or No states available): its lines close together, the block centred
	 * top to bottom */
	const char* lt = optAnyState ? tr("Load from save state") : tr("No states available");
	int lc = (int) (19 * u), lwid = b.w - (int) (36 * u), step = lc * 3 / 2;
	char lines[4][96];
	int nl = 0;
	const char* w = lt;
	while (*w && nl < 4) {
		/* as many words as fit on the line (one at least) */
		int len = 0, fit = 0;
		while (w[len]) {
			int e = len;
			while (w[e] == ' ') ++e;
			while (w[e] && w[e] != ' ') ++e;
			char t[96];
			snprintf(t, sizeof(t), "%.*s", e, w);
			if (fit && ui_font_width(TF_BOLD, lc, t) > lwid) break;
			fit = len = e;
		}
		snprintf(lines[nl++], sizeof(lines[0]), "%.*s", len, w);
		w += len;
		while (*w == ' ') ++w;
	}
	int y0 = b.y + b.h / 2 - (nl - 1) * step / 2;
	for (int i = 0; i < nl; ++i)
		ui_font_text_as_is(scr, TF_BOLD, b.x + (int) (18 * u), y0 + i * step, fit_cap(TF_BOLD, lc, lwid, lines[i]), lines[i], optAnyState ? C_TEXT : C_DIM, -1);
}

static int slideGroup = -1, slideSel, slideTop, slideDir;
static bool slideBack;   /* the next set_group goes back (slides down) */
static bool slideNone;   /* the next set_group doesn't slide (Settings opening: the layer slides) */
static bool pageSlide;   /* the slide running on the screen is a page's, not the layer's */
static void set_draw_page(const Config* cfg, int scr);

/* a row's name as set_draw_page writes it (for the 3DS's top screen) */
static const char* item_label(const Config* cfg, const SetItem* it, char* lab, size_t n) {
	char val[200];
	switch (it->type) {
	case IT_SET: return set_label(it->st->key, it->st->label);
	case IT_TURN: return N_("Turning second screen pages");
	case IT_ACT:
	case IT_COLOR: return act_label(it->id);
	case IT_CHEAT: return optCheats.items[it->sys].desc;
	case IT_PROW: return patchRows[it->sys].label;
	case IT_SYS: sys_text(cfg, it->sys, lab, n, val, sizeof(val)); return lab;
	case IT_MORE: return N_("More options");
	case IT_RESUME: return N_("Start game");
	default: return NULL;
	}
}
/* HW-18: the New 3DS's top screen while Settings are open: what the rows apply to, the chosen row's name
 * and its note, large (on its 320 x 240 they'd be 5 pixels tall under the row). Nothing elsewhere. */
static void set_draw_top(const Config* cfg, int scr) {
	if (!ui_ctr_menus() || nScreens < 2 || scr == ui_touch_screen()) return;
	SDL_Rect r = screens[scr].rect;
	r.x = r.y = 0;
	float px = ui_px(scr);
	int m = (int) (px * 10);
	/* in a game, a band over the lower part, so the game's picture shows what a setting does */
	bool band = setHost && setGroup != GR_OPTIONS;
	if (band) {
		px = px * 3 / 4;
		m = (int) (px * 10);
		int bh = r.h * 46 / 100;
		r.y = r.h - bh, r.h = bh;
		ui_fill(scr, r, (SDL_Color) { 10, 10, 18, 232 });
		ui_fill(scr, (SDL_Rect) { 0, r.y, r.w, SDL_max(1, (int) px) }, C_EDGE);
	} else {
		ui_backdrop(scr, r);
	}
	SetItem* items = setItemsBuf;
	int n = set_items(cfg, setGroup, items, SET_ITEMS_MAX);
	/* the line: the tab, and for whom */
	char kick[200];
	const char* tab = opt_page(setGroup) ? (setGroup == GR_OPTIONS && setHost ? setHost->game : tr(grName[setGroup])) : tr(grName[setGroup]);
	if (setGroup == GR_OPTIONS) snprintf(kick, sizeof(kick), "%s", setHost ? setHost->game : optSel >= 0 ? games[optSel].name : "");
	else if (setHost) snprintf(kick, sizeof(kick), "%s · %s", tab, setHost->game);
	else snprintf(kick, sizeof(kick), "%s · %s", tab, tr("All games"));
	int y = r.y + m + (int) (px * 4);
	ui_font_text_as_is(scr, TF_BOLD, m, y, fit_cap(TF_BOLD, (int) (px * 8), r.w - m * 2, kick), kick, ui_theme_light() ? ui_prompt_color() : C_GOLD, -1);
	y += (int) (px * 10);
	if (setSel < 0 || setSel >= n) return;
	const SetItem* it = &items[setSel];
	char lab[160], line[1400];
	const char* name = item_label(cfg, it, lab, sizeof(lab));
	if (name && name[0]) {
		int c = fit_cap(TF_BOLD, (int) (px * 14), r.w - m * 2, name); /* (larger where there's room, owner Dec 24) */
		y += c / 2;
		ui_font_text(scr, TF_BOLD, m, y, c, name, C_TEXT, -1);
		y += c / 2 + (int) (px * 9);
	}
	SDL_Color nc;
	const char* note = item_note(cfg, it, line, sizeof(line), &nc);
	if (note && note[0]) {
		int cap = ui_ctr_menus() ? 7 : (int) (px * 13), foot = !setHost && setGroup < GR_COUNT ? (int) (px * 10) : 0;
		/* (a long note at a size that fits the screen, above the line at the foot) */
		while (cap > (int) (px * 5) && y + ui_font_wrap_height(TF_BODY, r.w - m * 2, cap, note) > r.y + r.h - m - foot) --cap;
		ui_font_wrap(scr, TF_BODY, m, y, r.w - m * 2, cap, note, C_TEXT);
	}
	if (!setHost && setGroup < GR_COUNT)
		ui_font_text(scr, TF_BODY, m, r.h - m, (int) (px * 7), "Per-game settings are in each game's pause menu.", C_DIM, -1);
}

/* Settings, with a page sliding in (issue #112): up over the one it opened from, down off the one it
 * goes back to, tabs sideways under the tabs (the heading and help bar stay) */
static void set_draw(const Config* cfg, int scr) {
	int k = pageSlide ? ui_slide_kind(scr) : 0;
	if (!k || slideGroup < 0) {
		set_draw_page(cfg, scr);
		return;
	}
	float t = ui_slide_t(scr);
	int g0 = setGroup, s0 = setSel, t0 = setTop;
	SDL_Rect r = screens[scr].rect;
	#define AS_SLIDE_FROM() (setGroup = slideGroup, setSel = slideSel, setTop = slideTop)
	#define AS_NOW() (setGroup = g0, setSel = s0, setTop = t0)
	if (k == UI_SLIDE_UP) {
		AS_SLIDE_FROM(), set_draw_page(cfg, scr), AS_NOW();
		ui_slide(scr, 0, (int) ((1.0f - t) * r.h), NULL);
		set_draw_page(cfg, scr);
	} else if (k == UI_SLIDE_DOWN) {
		set_draw_page(cfg, scr);
		ui_slide(scr, 0, (int) (t * r.h), NULL);
		AS_SLIDE_FROM(), set_draw_page(cfg, scr), AS_NOW();
	} else {
		set_draw_page(cfg, scr);
		SetGeom g = set_geom(scr);
		SDL_Rect list = { 0, g.listY, r.w, g.listH };
		int dir = k == UI_SLIDE_LEFT ? 1 : -1;
		ui_slide(scr, 0, 0, &list);
		ui_backdrop(scr, (SDL_Rect) { 0, 0, r.w, r.h });
		ui_slide(scr, (int) (-dir * t * r.w), 0, &list);
		AS_SLIDE_FROM(), set_draw_page(cfg, scr), AS_NOW();
		ui_slide(scr, (int) (dir * (1.0f - t) * r.w), 0, &list);
		set_draw_page(cfg, scr);
	}
	#undef AS_SLIDE_FROM
	#undef AS_NOW
	ui_slide(scr, 0, 0, NULL);
}
static void set_draw_page(const Config* cfg, int scr) {
	SetGeom g = set_geom(scr);
	float u = g.u;
	SetItem* items = setItemsBuf; /* (a page of cheats can have thousands of rows) */
	int n = set_items(cfg, setGroup, items, SET_ITEMS_MAX);
	if (setSel >= n) setSel = SDL_max(0, n - 1);
	set_keep_visible(cfg, &g, items, n);
	ui_backdrop(scr, g.r);
	/* the tabs, L1 and R1 either side */
	ui_fill(scr, (SDL_Rect) { 0, 0, g.r.w, g.tabsH }, C_HEADER);
	int pd = (int) (34 * u);
	int cur = gr_parent(setGroup);
	SDL_Color b, rim, hi, lo, edge, ring;
	ui_key_palette(KEY_SEL, &b, &rim, &hi, &lo, &edge, &ring);
	if (opt_page(setGroup)) {
		/* Game options: the game's name with the way back, "Game options" on the right (board 12);
		 * its Patches and Cheats: their name, the game's on the right */
		const char* chip = setGroup == GR_OPTIONS ? tr("Game options") : setHost ? setHost->game : "";
		int cc = (int) (14 * u), cw = ui_font_width(TF_BOLD, cc, chip) + (int) (20 * u);
		SDL_Rect c = { g.r.w - g.side - cw, g.tabsH / 2 - (int) (15 * u), cw, (int) (30 * u) };
		ui_fill_round(scr, c, (SDL_Color) { 196, 150, 40, 255 }, (int) (8 * u));
		ui_font_text(scr, TF_BOLD, c.x + c.w / 2, g.tabsH / 2, cc, chip, (SDL_Color) { 30, 22, 6, 255 }, 0);
		ui_font_text(scr, TF_BOLD, g.side + (int) (8 * u), g.tabsH / 2, (int) (26 * u), "‹", C_TEXT, -1);
		int tx = g.side + (int) (34 * u), room = c.x - tx - (int) (16 * u);
		const char* nm = setGroup == GR_OPTIONS ? (setHost ? setHost->game : "") : tr(grName[setGroup]);
		ui_font_text_as_is(scr, TF_BOLD, tx, g.tabsH / 2, fit_cap(TF_BOLD, (int) (26 * u), room, nm), nm, C_TEXT, -1);
	} else {
	draw_brand(scr, BRAND_BTN_L1, (int) (14 * u), g.tabsH / 2 - pd / 2, pd);
	draw_brand(scr, BRAND_BTN_R1, g.r.w - (int) (14 * u) - pd * 3 / 2, g.tabsH / 2 - pd / 2, pd);
	}
	for (int i = 0; i < tab_count() && !opt_page(setGroup); ++i) {
		SDL_Rect t = set_tab(&g, i);
		bool on = i == cur;
		if (on) {
			ui_fill_round(scr, (SDL_Rect) { t.x + (int) (3 * u), t.y + (int) (6 * u), t.w - (int) (6 * u), t.h - (int) (6 * u) }, C_ROW, (int) (12 * u));
			ui_fill(scr, (SDL_Rect) { t.x + (int) (3 * u), t.y + t.h - (int) (5 * u), t.w - (int) (6 * u), (int) (5 * u) }, hi);
		}
		int is = ui_ctr_menus() ? 12 : (int) (32 * u); /* (the 3DS's pixel pictures: 12 x 12) */
		SDL_Color ic = on ? C_TEXT : C_DIM;
		if (ui_theme_light()) {
			/* light theme: the icons in the menu colour (the others half way to the bar's) */
			SDL_Color a = ui_prompt_color(), h = C_HEADER;
			ic = on ? a : (SDL_Color) { (Uint8) ((a.r + h.r) / 2), (Uint8) ((a.g + h.g) / 2), (Uint8) ((a.b + h.b) / 2), 255 };
		}
		game_page_icon(scr, grIcon[i], (SDL_Rect) { t.x + t.w / 2 - is / 2, t.y + (ui_ctr_menus() ? 4 : (int) (12 * u)), is, is }, ic, on ? C_ROW : C_HEADER);
		const char* nm = grName[i];
		ui_font_text(scr, TF_BOLD, t.x + t.w / 2, t.y + (int) (62 * u), fit_cap(TF_BOLD, (int) ((ui_ctr_menus() ? 17 : 15) * u), t.w - (int) (6 * u), nm), nm, on ? C_TEXT : C_DIM, 0);
	}
	ui_fill(scr, (SDL_Rect) { 0, g.tabsH - SDL_max(1, (int) (2 * u)), g.r.w, SDL_max(1, (int) (2 * u)) }, C_EDGE);
	/* the line under the tabs: what the rows apply to, or the screen opened */
	int sy = g.tabsH + g.scopeH / 2;
	if (opt_page(setGroup) || (ui_ctr_menus() && setGroup < GR_COUNT)) {
		/* (no line: the heading says it; the 3DS's is on the top screen) */
	} else if (setGroup >= GR_COUNT) {
		char t[96];
		snprintf(t, sizeof(t), "‹  %s", tr(grName[setGroup]));
		ui_font_text(scr, TF_BOLD, g.side, sy, (int) (17 * u), t, C_TEXT, -1);
	} else if (setHost) {
		const char* chip = "This game";
		int cw = ui_font_width(TF_BOLD, (int) (12 * u), chip) + (int) (16 * u);
		SDL_Rect c = { g.side, sy - (int) (13 * u), cw, (int) (26 * u) };
		ui_fill_round(scr, c, (SDL_Color) { 196, 150, 40, 255 }, (int) (7 * u));
		ui_font_text(scr, TF_BOLD, c.x + c.w / 2, sy, (int) (12 * u), chip, (SDL_Color) { 30, 22, 6, 255 }, 0);
		char t[200];
		snprintf(t, sizeof(t), tr("Changes here are for %s. Press A, or hold a row, to change for this game or all games."), setHost->game);
		ui_font_text(scr, TF_BODY, c.x + c.w + (int) (12 * u), sy, fit_cap(TF_BODY, (int) (13 * u), g.r.w - c.x - c.w - g.side * 2, t), t, C_DIM, -1);
	} else {
		const char* chip = "All games";
		int cw = ui_font_width(TF_BOLD, (int) (12 * u), chip) + (int) (16 * u);
		SDL_Rect c = { g.side, sy - (int) (13 * u), cw, (int) (26 * u) };
		ui_fill_round(scr, c, (SDL_Color) { 64, 120, 220, 255 }, (int) (7 * u));
		ui_font_text(scr, TF_BOLD, c.x + c.w / 2, sy, (int) (12 * u), chip, C_TEXT, 0);
		const char* t = tr("Changes here are for every game. Per-game settings are in each game's pause menu.");
		ui_font_text(scr, TF_BODY, c.x + c.w + (int) (12 * u), sy, fit_cap(TF_BODY, (int) (13 * u), g.r.w - c.x - c.w - g.side * 2, t), t, C_DIM, -1);
	}
	/* the rows (Button layout: the device's picture instead) */
	int y = g.listY, k = setGroup == GR_BUTTONS ? 0 : set_fit(cfg, &g, items, n, setTop, setSel);
	if (setGroup == GR_BUTTONS) set_draw_buttons(cfg, scr, &g, items, n);
	char line[1400], lab[160], val[200];
	/* (two passes: the selected row last, so the row under it doesn't cover its ring and edge) */
	for (int pass = 0; pass < 2; ++pass) {
	y = g.listY;
	for (int i = setTop; i < setTop + k; ++i) {
		const SetItem* it = &items[i];
		bool sel = i == setSel;
		SDL_Rect r = { g.side, y, g.r.w - g.side * 2 - (n > k ? (int) (10 * u) : 0), item_h(&g, it) };
		SDL_Color nc;
		const char* note = sel ? item_note(cfg, it, line, sizeof(line), &nc) : NULL;
		int nh = sel ? note_h(&g, note) : 0;
		r.h += nh;
		if ((pass == 1) != sel) {
			y += r.h + g.gap;
			continue;
		}
		if (it->type == IT_HEAD) {
			char up[96];
			ui_upper(tr(it->id), up, sizeof(up));
			ui_font_text(scr, TF_BOLD, r.x + (int) (8 * u), r.y + r.h - (int) (12 * u), (int) (14 * u), up, C_DIM, -1);
			y += r.h + g.gap;
			continue;
		}
		if (it->type == IT_MORE) {
			if (sel) ui_fill_round(scr, (SDL_Rect) { r.x - (int) (4 * u), r.y - (int) (4 * u), r.w + (int) (8 * u), r.h + (int) (8 * u) }, ring, (int) (18 * u));
			ui_fill_round(scr, r, C_EDGE, (int) (14 * u));
			ui_fill_round(scr, (SDL_Rect) { r.x + 2, r.y + 2, r.w - 4, r.h - 4 }, C_BG, (int) (13 * u));
			char t[64];
			snprintf(t, sizeof(t), tr("More options (%d)"), it->more);
			ui_font_text(scr, TF_BOLD, r.x + (int) (22 * u), r.y + r.h / 2, ui_ctr_menus() ? 10 : (int) (18 * u), t, sel ? C_TEXT : C_DIM, -1);
			ui_font_text(scr, TF_BOLD, r.x + r.w - (int) (22 * u), r.y + r.h / 2, (int) (22 * u), "+", sel ? C_TEXT : C_DIM, 1);
			y += r.h + g.gap;
			continue;
		}
		if (it->type == IT_RESUME) {
			opt_draw_resume(scr, &g, r, sel);
			y += r.h + g.gap;
			continue;
		}
		set_key(scr, r, (int) (14 * u), sel ? KEY_SEL : KEY_PLAIN);
		int ly = r.y + item_h(&g, it) / 2, ax = r.x + r.w - (int) (22 * u);
		const char* label = "";
		val[0] = 0;
		bool sw = false, swOn = false, dim = false, chev = false;
		if (it->type == IT_SET) {
			label = set_label(it->st->key, it->st->label);
			config_setting_text(cfg, it->st, val, sizeof(val));
			dim = set_row_off(cfg, it->st) != NULL;
			if (dim && shader_row_off(it->st) && strcmp(it->st->key, "lcd_strength")) snprintf(val, sizeof(val), "%s", tr("Off"));
			if (dim && !strcmp(it->st->key, "brightness_bottom")) snprintf(val, sizeof(val), "%d%%", cfg->brightTop); /* (matched: the top's) */
			if (it->st->field == SF_BOOL && it->st->nChoices == 2 && it->st->choices == config_setting("show_fps")->choices) {
				sw = true;
				swOn = config_setting_index(cfg, it->st) == 1;
			}
			if (!strcmp(it->st->key, "smooth")) ui_filter_note(cfg->filter, &dim);
		} else if (it->type == IT_TURN) {
			label = N_("Turning second screen pages");
			snprintf(val, sizeof(val), "%s", tr(turning_text(cfg)));
		} else if (it->type == IT_ACT) {
			label = act_label(it->id);
			if (!strcmp(it->id, "@cheatdl")) {
				char dir[1100];
				cheats_own_dir(optLib, dir, sizeof(dir));
				label = chtdl_have(dir, optG->code) > 0 ? N_("Refresh cheats from libretro") : N_("Download cheats from libretro");
				chev = true;
			} else if (setGroup == GR_OPTIONS && !strcmp(it->id, "@gamesettings")) {
				int k = opt_own_count();
				if (k) snprintf(val, sizeof(val), k == 1 ? tr("1 changed") : tr("%d changed"), k);
				chev = !k;
			} else if (setGroup == GR_OPTIONS && !strcmp(it->id, "@favourite")) {
				sw = true;
				swOn = optSel >= 0 && games[optSel].fav;
			} else if (setGroup == GR_OPTIONS && !strcmp(it->id, "@resetgame")) {
				if (resetArmed) label = N_("Are you sure? Choose it again");
				dim = !opt_own_count();
				chev = !dim;
			} else if (!strcmp(it->id, "@logofolder")) {
				snprintf(val, sizeof(val), "%s", cfg->logoFolder[0] ? path_tail(cfg->logoFolder) : tr("None"));
			} else if (dir_row(it->id) >= 0) {
				dir_text(cfg, dir_row(it->id), val, sizeof(val), NULL, 0);
			} else if (setHost && (!strcmp(it->id, "@patches") || !strcmp(it->id, "@cheats") || !strcmp(it->id, "@hardcore"))) {
				if (!setHost->extra(it->id, val, sizeof(val))) chev = true;
			} else if (!strcmp(it->id, "@resetall") && resetArmed) {
				label = N_("Are you sure? Choose it again");
			} else {
				chev = true;
			}
		} else if (it->type == IT_COLOR) {
			label = act_label(it->id);
			snprintf(val, sizeof(val), "#%s", color_field((Config*) cfg, it->id));
		} else if (it->type == IT_CHEAT) {
			label = optCheats.items[it->sys].desc;
			sw = true;
			swOn = optCheats.items[it->sys].on;
		} else if (it->type == IT_PROW) {
			const PatchRow* pr = &patchRows[it->sys];
			label = pr->label;
			sw = pr->kind == PR_SAVE || pr->kind == PR_STATES || pr->kind == PR_BESIDE || pr->kind == PR_PATCH;
			swOn = pr->kind == PR_SAVE ? patchChoice.sepSave : pr->kind == PR_STATES ? patchChoice.sepStates : pr->kind == PR_BESIDE || pr->order >= 0;
			dim = pr->kind == PR_SUMMARY || pr->kind == PR_EMPTY || pr->kind == PR_BESIDE || (pr->kind == PR_PATCH && !pr->usable && pr->order < 0) || pr->chain == 2;
			chev = pr->kind == PR_DOWNLOAD || pr->kind == PR_GET;
		} else {
			sys_text(cfg, it->sys, lab, sizeof(lab), val, sizeof(val));
			label = lab;
			chev = !val[0];
		}
		int vcap = (int) (19 * u), lcap = (int) (21 * u);
		if (ui_ctr_menus()) { lcap = 10; vcap = 9; } /* (the 3DS: the rows have room for its 10-pixel font, owner Dec 24) */
		int vw = 0;
		if (sw) {
			draw_switch(scr, ax, ly, u, swOn, dim);
			vw = (int) (66 * u);
		} else if (chev) {
			ui_font_text(scr, TF_BOLD, ax, ly, (int) (22 * u), "›", sel ? C_TEXT : C_DIM, 1);
			vw = (int) (14 * u);
		} else if (val[0]) {
			vcap = fit_cap(TF_BOLD, vcap, r.w * 50 / 100, val);
			int w = ui_font_width(TF_BOLD, vcap, val);
			bool stepper = it->type == IT_SET || it->type == IT_TURN;
			/* (a long name and a long value on a narrow screen: the value gives way too, so they don't meet) */
			int lw = ui_font_width(TF_BOLD, lcap * 3 / 5, label), vleast = vcap * 3 / 5;
			while (vcap > vleast && lw + w + (int) ((44 + 16 + (stepper ? 28 : 0)) * u) > r.w) w = ui_font_width(TF_BOLD, --vcap, val);
			int vx = stepper ? ax - (int) (20 * u) : ax;
			if (stepper) {
				ui_font_text(scr, TF_BOLD, ax, ly, (int) (20 * u), "›", sel ? C_TEXT : C_DIM, 1);
				ui_font_text(scr, TF_BOLD, vx - w - (int) (8 * u), ly, (int) (20 * u), "‹", sel ? C_TEXT : C_DIM, 1);
			}
			ui_font_text(scr, TF_BOLD, vx, ly, vcap, val, dim ? C_DIM : C_TEXT, 1);
			vw = (ax - vx) + w + (stepper ? (int) (28 * u) : 0);
		}
		if (it->type == IT_COLOR) {
			/* the colour's swatch, left of its hex value */
			int sw = (int) (34 * u);
			SDL_Rect q = { ax - vw - (int) (10 * u) - sw, ly - sw / 2, sw, sw };
			ui_fill_round(scr, q, C_TEXT, (int) (7 * u));
			ui_fill_round(scr, (SDL_Rect) { q.x + 2, q.y + 2, q.w - 4, q.h - 4 }, rgb_of(color_field((Config*) cfg, it->id)), (int) (6 * u));
			vw += sw + (int) (10 * u);
		}
		int lroom = r.w - (int) (44 * u) - vw - (int) (16 * u);
		int lc = fit_cap(TF_BOLD, lcap, lroom, label);
		ui_font_text(scr, TF_BOLD, r.x + (int) (22 * u), ly, lc, label, dim ? C_DIM : C_TEXT, -1);
		if (setGroup == GR_CHANGES && it->type == IT_SET && setHost) {
			/* what every game has instead */
			char v[96], line2[140];
			setHost->value_at(it->st, 1, v, sizeof(v));
			if (v[0]) snprintf(line2, sizeof(line2), tr("All games use %s"), v);
			else setHost->value_at(it->st, 0, v, sizeof(v)), snprintf(line2, sizeof(line2), tr("All games use %s (the default)"), v);
			ui_font_text(scr, TF_BODY, r.x + (int) (22 * u), r.y + item_h(&g, it) - (int) (16 * u), (int) (13 * u), line2, sel ? (dim ? C_DIM : C_TEXT) : C_DIM, -1);
		}
		if (setGroup == GR_OPTIONS && it->type == IT_ACT && !strcmp(it->id, "@patches") && opt_patch_available()) {
			/* GEN-39: one to download, in gold beside the name */
			const char* at = N_("Patch available!");
			int lw = ui_font_width(TF_BOLD, lc, tr(label)), dc = ui_ctr_menus() ? 8 : (int) (14 * u);
			int dw = ui_font_width(TF_BOLD, dc, tr(at)) + (int) (20 * u);
			if (lw + dw + (int) (14 * u) < lroom) {
				SDL_Rect c = { r.x + (int) (22 * u) + lw + (int) (14 * u), ly - (int) (14 * u), dw, (int) (28 * u) };
				ui_fill_round(scr, c, (SDL_Color) { 196, 150, 40, 255 }, (int) (8 * u));
				ui_font_text(scr, TF_BOLD, c.x + c.w / 2, ly, dc, at, (SDL_Color) { 30, 22, 6, 255 }, 0);
			}
		}
		int layer = setHost && it->type == IT_SET ? setHost->layer(it->st) : 0;
		if (layer > 0) {
			/* where the value comes from, when it isn't GBA DS's default: gold this game's, blue all games' */
			const char* lt = layer == 2 ? N_("This game") : N_("All games");
			int lw = ui_font_width(TF_BOLD, lc, tr(label)), dc = (int) (12 * u);
			int dw = ui_font_width(TF_BOLD, dc, tr(lt)) + (int) (14 * u);
			if (lw + dw + (int) (14 * u) < lroom) {
				SDL_Rect c = { r.x + (int) (22 * u) + lw + (int) (12 * u), ly - (int) (12 * u), dw, (int) (24 * u) };
				ui_fill_round(scr, c, layer == 2 ? (SDL_Color) { 196, 150, 40, 255 } : (SDL_Color) { 64, 120, 220, 255 }, (int) (7 * u));
				ui_font_text(scr, TF_BOLD, c.x + c.w / 2, ly, dc, lt, layer == 2 ? (SDL_Color) { 30, 22, 6, 255 } : C_TEXT, 0);
			}
		}
		int nd = setHost ? 0 : item_diff(it);
		if (nd > 0) {
			/* "3 games differ": some games have their own value (in their pause menus) */
			char dt[48];
			snprintf(dt, sizeof(dt), nd == 1 ? tr("1 game differs") : tr("%d games differ"), nd);
			int lw = ui_font_width(TF_BOLD, lc, tr(label)), dc = (int) (12 * u);
			int dw = ui_font_width(TF_BOLD, dc, dt) + (int) (14 * u);
			if (lw + dw + (int) (14 * u) < lroom) {
				SDL_Rect c = { r.x + (int) (22 * u) + lw + (int) (12 * u), ly - (int) (12 * u), dw, (int) (24 * u) };
				ui_fill_round(scr, c, (SDL_Color) { 120, 96, 40, 255 }, (int) (7 * u));
				ui_font_text(scr, TF_BOLD, c.x + c.w / 2, ly, dc, dt, (SDL_Color) { 255, 236, 190, 255 }, 0);
			}
		}
		(void) nc; /* (the note is on the selected row: in its label's colour) */
		if (nh) ui_font_wrap(scr, TF_BODY, r.x + (int) (22 * u), r.y + item_h(&g, it) - (int) (10 * u), r.w - (int) (60 * u), (int) (15 * u), note, dim ? C_DIM : C_TEXT);
		y += r.h + g.gap;
	}
	}
	if (setGroup == GR_CHANGES && n == 0)
		ui_font_text(scr, TF_BODY, g.r.w / 2, g.listY + (int) (60 * u), (int) (16 * u), "No changes. This game uses the settings for all games.", C_DIM, 0);
	if (n > k && setGroup != GR_BUTTONS) {
		/* more rows than fit: a bar down the right edge */
		int bx = g.r.w - g.side - (int) (5 * u), bw = SDL_max(2, (int) (5 * u));
		ui_fill_round(scr, (SDL_Rect) { bx, g.listY, bw, g.listH }, (SDL_Color) { 60, 56, 84, 255 }, bw / 2);
		int bh = SDL_max(bw * 3, g.listH * k / n), by = g.listY + (g.listH - bh) * setTop / SDL_max(1, n - k);
		ui_fill_round(scr, (SDL_Rect) { bx, by, bw, bh }, C_GOLD, bw / 2);
	}
	/* the help bar: the logo, then what the buttons do */
	SDL_Rect hb = { 0, g.r.h - g.helpH, g.r.w, g.helpH };
	ui_fill(scr, hb, C_HEADER);
	ui_fill(scr, (SDL_Rect) { 0, hb.y, g.r.w, SDL_max(1, (int) (2 * u)) }, C_EDGE);
	int lh = ui_ctr_menus() ? SDL_min(14, hb.h - 4) : (int) (26 * u); /* (the 3DS: tall enough to read, HW-18) */
	draw_brand(scr, BRAND_LOGO, (int) (20 * u), hb.y + hb.h / 2 - lh / 2, lh);
	int d = (int) (30 * u), cap = (int) ((ui_ctr_menus() ? 17 : 15) * u), x = g.r.w - (int) (20 * u);
	const char* words[] = { N_("Back"), opt_page(setGroup) ? N_("Choose") : setHost && !ui_ctr_menus() ? N_("Change for this game or all games") : setHost ? N_("This game or all games") : N_("Change") };
	int ids[] = { BRAND_BTN_B, BRAND_BTN_A };
	for (int i = 0; i < 2; ++i) {
		int ww = ui_font_width(TF_BOLD, cap, words[i]);
		ui_font_text(scr, TF_BOLD, x, hb.y + hb.h / 2, cap, words[i], C_TEXT, 1);
		int bx0 = x - ww - (int) (8 * u) - d;
		draw_brand(scr, ids[i], bx0, hb.y + hb.h / 2 - d / 2, d);
		if (i == 0) set_back_hit = (SDL_Rect) { bx0 - (int) (6 * u), hb.y, x - bx0 + (int) (12 * u), hb.h };
		x = bx0 - (int) (22 * u);
	}
	if (setDrawer && setHost && setSel < n && items[setSel].type == IT_SET) set_draw_drawer(cfg, scr, &g, &items[setSel]);
	if (setGroup == GR_PATCHES && opt_patches_busy() && !ui_slide_kind(scr) && SDL_GetTicks() - optPatchAt > 250)
		ui_font_text(scr, TF_BOLD, g.r.w / 2, g.listY + g.listH / 2, (int) (22 * u), tr("Reading the patches..."), C_TEXT, 0);
}

static void set_open(Config* cfg) {
	setGroup = GR_DISPLAY, setSel = 0, setTop = 0; /* (the first tab: the owner, Dec 29, 2026) */
	memset(grOpen, 0, sizeof(grOpen));
	settings_rows(cfg);
	diff_scan(cfg);
	confirmRow = -1;
	settingsMsg[0] = 0;
}

/* the page a slide comes from (issue #112): set_draw draws it under (up), over (down) or beside
 * (tabs) the new one while ui_slide_kind runs */
static void set_group(Config* cfg, int g) {
	if (!slideNone && setGroup != g) {
		slideGroup = setGroup, slideSel = setSel, slideTop = setTop;
		int kind = UI_SLIDE_UP;
		if (slideBack) kind = UI_SLIDE_DOWN;
		else if (setGroup < GR_COUNT && g < GR_COUNT) {
			/* tabs: the new one comes from the side it is on (or the way L1 / R1 went) */
			int dir = slideDir ? slideDir : g > setGroup ? 1 : -1;
			kind = dir > 0 ? UI_SLIDE_LEFT : UI_SLIDE_RIGHT;
		}
		ui_transition(ui_touch_screen(), kind);
		pageSlide = true;
	}
	slideBack = slideNone = false, slideDir = 0;
	setGroup = g, setSel = 0, setTop = 0, confirmRow = -1, settingsMsg[0] = 0;
	if (g == GR_SYSTEM || g == GR_SAVES) settings_rows(cfg);
}

/* B (or a touch on Back / the page's name) on a page opened from a row: back to
 * its tab, that row selected again; false on a tab (Settings closes) */
static bool set_back_(Config* cfg);
static bool set_back(Config* cfg) {
	slideBack = true;
	bool r = set_back_(cfg);
	slideBack = false;
	return r;
}
static bool set_back_(Config* cfg) {
	if (pageAlone && (setGroup == GR_PATCHES || setGroup == GR_CHEATS)) return false; /* (the pause menu's: closes) */
	if (setGroup == GR_PATCHES || setGroup == GR_CHEATS) {
		/* back to Game options, on the row that opened the page (Resume again: the patches
		 * on can change which save states the game uses) */
		if (setGroup == GR_PATCHES) opt_states_scan();
		const char* id = setGroup == GR_PATCHES ? "@patches" : "@cheats";
		set_group(cfg, GR_OPTIONS);
		SetItem items[GR_MAX + 4];
		int n = set_items(cfg, GR_OPTIONS, items, GR_MAX + 4);
		for (int i = 0; i < n; ++i)
			if (items[i].type == IT_ACT && !strcmp(items[i].id, id)) setSel = i;
		return true;
	}
	if (optFrom && (setGroup < GR_COUNT || setGroup == GR_CHANGES)) {
		/* this game's settings, opened from Game options: back to it, on the row that opened them */
		optFrom = false;
		set_group(cfg, GR_OPTIONS);
		setSel = 2; /* (This game's settings) */
		return true;
	}
	if (setGroup < GR_COUNT || setGroup == GR_CHANGES || setGroup == GR_OPTIONS) return false;
	static const char* const opener[GR_ALL] = { [GR_BUTTONS] = "@buttons", [GR_SAVES] = "@saves", [GR_BEZEL] = "@bezelcolors" };
	const char* id = opener[setGroup];
	set_group(cfg, gr_parent(setGroup));
	SetItem items[GR_MAX + 4];
	int n = set_items(cfg, setGroup, items, GR_MAX + 4);
	for (int i = 0; i < n; ++i)
		if (items[i].type == IT_ACT && !strcmp(items[i].id, id)) setSel = i;
	return true;
}

/* Scraped logos folder: GBA DS's folder picker, or None */
static void logo_folder_choose(Config* cfg) {
	char chosen[1024];
	const char* start = cfg->logoFolder[0] ? cfg->logoFolder : cfg->romDir;
	ui_set_backdrop(set_backdrop, cfg);
	FolderPick r = folder_pick(tr("Scraped logos folder"), start, ".png", true, cfg->logoFolder[0] ? tr("None") : NULL, chosen, sizeof(chosen));
	ui_set_backdrop(NULL, NULL);
	if (r == FOLDER_CANCEL) return;
	if (r == FOLDER_CHOSEN && strlen(chosen) >= sizeof(cfg->logoFolder)) {
		snprintf(settingsMsg, sizeof(settingsMsg), "%s", tr("That folder's path is too long."));
		return;
	}
	snprintf(cfg->logoFolder, sizeof(cfg->logoFolder), "%s", r == FOLDER_CHOSEN ? chosen : "");
	prefs_kv(cfg, "logo_folder", cfg->logoFolder);
	setRescan = true; /* (the list's logos again) */
}

/* a colour row: the colour picker */
static void color_choose(Config* cfg, const char* id) {
	char* f = color_field(cfg, id);
	uint32_t c = (uint32_t) strtoul(f, NULL, 16) & 0xFFFFFF;
	int which = !strcmp(id, "@inner") ? 0 : !strcmp(id, "@outer") ? 1 : 2;
	ui_set_backdrop(set_backdrop, cfg);
	bool ok = colorpick_run(tr(act_label(id)), &c, colorPresets[which]);
	ui_set_backdrop(NULL, NULL);
	if (!ok) return;
	snprintf(f, 8, "%06X", (unsigned) c);
	prefs_kv(cfg, color_key(id), f);
}

/* a row chosen (A, or a touch): d -1 or 1 steps a value back or on */
static void set_choose(Config* cfg, SetItem* it, int d) {
	switch (it->type) {
	case IT_SET:
		if (set_row_off(cfg, it->st)) break;
		if (!setHost && !strncmp(it->st->key, "scan_gb", 7)) {
			/* (GEN-41: turned on with no folder to read: where is it?) */
			int sys = !strcmp(it->st->key, sysScanKey[SYS_GB]) ? SYS_GB : SYS_GBC;
			char dirs[SYS_DIRS_MAX];
			cfg_dirs(cfg, sys, dirs, sizeof(dirs));
			if (!system_on(cfg, sys) && !dirs_there(dirs, NULL, 0)) {
				dir_choose(cfg, sys);
				break;
			}
		}
		if (setHost) setHost->change(it->st->key, d); /* (this game's layer: game.c) */
		else if (config_setting_step(cfg, it->st, d)) setting_changed(cfg, it->st);
		break;
	case IT_TURN: turning_step(cfg); break;
	case IT_MORE:
		grOpen[setGroup] = true;
		++setSel; /* (the heading takes the More row's place: the first advanced row is after it) */
		break;
	case IT_COLOR:
		color_choose(cfg, it->id);
		if (setHost) setHost->applied(color_key(it->id));
		break;
	case IT_RESUME: opt_choose(cfg, optCol ? "@loadstate" : "@resume"); break;
	case IT_CHEAT: {
		Cheat* c = &optCheats.items[it->sys];
		c->on = !c->on;
		cheats_save(&optCheats);
		optCheatNote[0] = 0;
		fprintf(stderr, "cheats: %s %s (from the game list)\n", c->desc, c->on ? "on" : "off");
		break;
	}
	case IT_PROW: opt_patch_choose(it->sys, d); break;
	case IT_ACT:
		if (setGroup == GR_OPTIONS && opt_choose(cfg, it->id)) break;
		if (setGroup == GR_CHEATS && !strcmp(it->id, "@cheatdl")) {
			opt_cheats_download();
			break;
		}
		if (!strcmp(it->id, "@buttons")) set_group(cfg, GR_BUTTONS);
		else if (!strcmp(it->id, "@saves")) set_group(cfg, GR_SAVES);
		else if (!strcmp(it->id, "@bezelcolors")) set_group(cfg, GR_BEZEL);
		else if (setHost && (!strcmp(it->id, "@patches") || !strcmp(it->id, "@cheats") || !strcmp(it->id, "@hardcore"))) {
			setHost->action(it->id);
			setCloseReq = true;
		} else if (!strcmp(it->id, "@resetall")) {
			if (!resetArmed) {
				resetArmed = true;
				break;
			}
			resetArmed = false;
			SetItem all[GR_MAX + 4];
			int na = set_items(cfg, GR_CHANGES, all, GR_MAX + 4);
			for (int i = 0; i < na; ++i)
				if (all[i].type == IT_SET) setHost->drop(all[i].st->key);
			setSel = 0, setTop = 0;
		}
		else if (dir_row(it->id) >= 0) dir_choose(cfg, dir_row(it->id));
		else if (!strcmp(it->id, "@logofolder")) {
			logo_folder_choose(cfg);
			if (setHost) setHost->applied("logo_folder");
		}
		else if (!strcmp(it->id, "@setup")) {
			library_setup(cfg);
			setRescan = true;
		} else if (!strcmp(it->id, "@bezelreset")) {
			snprintf(cfg->bezelInner, sizeof(cfg->bezelInner), "%06X", BEZEL_INNER_DEFAULT);
			snprintf(cfg->bezelOuter, sizeof(cfg->bezelOuter), "%06X", BEZEL_OUTER_DEFAULT);
			prefs_kv(cfg, "bezel_inner", cfg->bezelInner);
			prefs_kv(cfg, "bezel_outer", cfg->bezelOuter);
			if (setHost) setHost->applied("bezel_inner");
		} else {
			page_action(cfg, it->id);
		}
		break;
	case IT_SYS:
		ui_set_backdrop(set_backdrop, cfg); /* (a row may open a screen of its own: the folder picker) */
		settings_activate(cfg, it->sys);
		ui_set_backdrop(NULL, NULL);
		break;
	}
}

/* one frame of input; false when Settings should close */
static bool set_input(Config* cfg, int ls) {
	if (setGroup == GR_PATCHES && opt_patches_busy()) {
		opt_patches_done(false);
		if (opt_patches_busy()) {
			/* still reading: only B (or HOME), which waits for it */
			Pointer p;
			while (ui_next_pointer(&p)) {}
			if (!btn_pressed(B_B) && !home_released()) return true;
			opt_patches_done(true);
		}
	}
	SetGeom g = set_geom(ls);
	SetItem* items = setItemsBuf; /* (a page of cheats can have thousands of rows) */
	int n = set_items(cfg, setGroup, items, SET_ITEMS_MAX);
	int was = setSel;
	if (setDrawer) {
		/* "Keep it for": left / right a layer, A keeps the value for it, B (or up / down) closes */
		SetItem* it = setSel < n && items[setSel].type == IT_SET ? &items[setSel] : NULL;
		if (!it) setDrawer = false;
		if (btn_pressed(B_LEFT)) drawerRung = (drawerRung + 2) % 3;
		if (btn_pressed(B_RIGHT)) drawerRung = (drawerRung + 1) % 3;
		int pick = btn_pressed(B_A) ? drawerRung : -1;
		bool close = btn_pressed(B_B) || btn_pressed(B_UP) || btn_pressed(B_DOWN) || home_released();
		Pointer pt;
		while (ui_next_pointer(&pt)) {
			if (pt.screen != ls || pt.kind != 1) continue;
			SDL_Point q = { pt.x, pt.y };
			SDL_Rect pr = drawer_panel(&g);
			if (!SDL_PointInRect(&q, &pr)) close = true;
			for (int i = 0; i < 3; ++i) {
				SDL_Rect r = drawer_rung(&g, i);
				if (SDL_PointInRect(&q, &r)) pick = drawerRung = i;
			}
		}
		if (it && pick >= 0) {
			setHost->keep(it->st->key, pick);
			close = true;
		}
		if (close) setDrawer = false;
		return true;
	}
	if (setGroup == GR_PATCHES && patchdl_generation() != optPatchGen) {
		/* (WS-6, GEN-39: a list of patches arrived: the ones to download) */
		optPatchGen = patchdl_generation();
		opt_patches_rebuild(setSel);
	}
	if (btn_pressed(B_B) || btn_pressed(B_SELECT) || home_released()) return set_back(cfg);
	if ((btn_pressed(B_R) || btn_pressed(B_L)) && !opt_page(setGroup)) {
		int cur = SDL_max(0, gr_parent(setGroup));
		slideDir = btn_pressed(B_R) ? 1 : -1;
		set_group(cfg, setGroup == GR_CHANGES ? (btn_pressed(B_R) ? 0 : tab_count() - 1) : (cur + (btn_pressed(B_R) ? 1 : tab_count() - 1)) % tab_count());
		return true;
	}
	int dy = btn_pressed(B_DOWN) ? 1 : btn_pressed(B_UP) ? -1 : 0;
	/* held: a row every 6 frames after 18, stopping at the ends (a long list: the Cheats page) */
	static int setRepeat;
	bool rep = false;
	if (dy) setRepeat = 0;
	else if (btnNow[B_DOWN] || btnNow[B_UP]) {
		if (++setRepeat > 18 && setRepeat % 6 == 0) dy = btnNow[B_DOWN] ? 1 : -1, rep = true;
	} else setRepeat = 0;
	if (dy && n) {
		int s = setSel;
		do s = (s + dy + n) % n;
		while (items[s].type == IT_HEAD && s != setSel);
		if (!rep || (dy > 0 ? s > setSel : s < setSel)) setSel = s;
	}
	if (setSel < n && items[setSel].type == IT_HEAD) setSel = SDL_min(n - 1, setSel + 1);
	if (setSel < n) {
		SetItem* it = &items[setSel];
		bool lr = btn_pressed(B_LEFT) || btn_pressed(B_RIGHT);
		if (lr && (it->type == IT_SET || it->type == IT_TURN)) set_choose(cfg, it, btn_pressed(B_LEFT) ? -1 : 1);
		else if (lr && it->type == IT_RESUME) optCol = btn_pressed(B_LEFT) || !optAnyState ? 0 : 1; /* (no states: Load can't be chosen) */
		else if (lr && it->type == IT_PROW) opt_patch_shift(it->sys, btn_pressed(B_LEFT) ? -1 : 1);
		else if ((btn_pressed(B_A) || btn_pressed(B_START)) && setHost && it->type == IT_SET && !set_row_off(cfg, it->st)) setDrawer = true, drawerRung = setHost->layer(it->st);
		else if (btn_pressed(B_A) || btn_pressed(B_START)) set_choose(cfg, it, 1);
	}
	Pointer pt;
	while (ui_next_pointer(&pt)) {
		if (pt.screen != ls) continue;
		if (pt.kind == 2 && pressRow >= 0) {
			/* a tap let go on a value: the left half steps it back, the right half on */
			if (!pressLong && pressRow < n) set_choose(cfg, &items[pressRow], pressX < g.r.w / 2 ? -1 : 1);
			pressRow = -1;
			continue;
		}
		if (pt.kind == 3 && setGroup >= 0) {
			if (pressRow >= 0 && abs(pt.y - pressY) > g.rowH / 3) pressRow = -1; /* (a drag, not a tap) */
			/* a finger dragged up or down moves the list a row at a time */
			if (abs(pt.y - setDragY) >= g.rowH) {
				int k = set_fit(cfg, &g, items, n, setTop, setSel);
				setTop = SDL_clamp(setTop + (pt.y < setDragY ? 1 : -1), 0, SDL_max(0, n - k));
				setDragY = pt.y;
				if (setSel < setTop || setSel >= setTop + k) setSel = setTop + (items[setTop].type == IT_HEAD);
			}
			continue;
		}
		if (pt.kind != 1) continue;
		setDragY = pt.y;
		SDL_Point q = { pt.x, pt.y };
		if (SDL_PointInRect(&q, &set_back_hit)) return set_back(cfg);
		if (pt.y < g.tabsH) {
			if (opt_page(setGroup)) return set_back(cfg); /* (the heading: back) */
			for (int i = 0; i < tab_count(); ++i) {
				SDL_Rect t = set_tab(&g, i);
				if (SDL_PointInRect(&q, &t)) set_group(cfg, i);
			}
			continue;
		}
		if (pt.y < g.listY) {
			set_back(cfg);
			continue;
		}
		if (setGroup == GR_BUTTONS) {
			/* the picture: a button selected, or (selected already) its value stepped */
			SDL_Rect rc[BTN_PIC], body;
			btn_pic_rects(g.listY, g.listH, g.r.w, g.u, rc, &body);
			for (int i = 0; i < BTN_PIC && i < n; ++i) {
				if (!SDL_PointInRect(&q, &rc[i])) continue;
				if (setSel == i) set_choose(cfg, &items[i], 1);
				setSel = i;
			}
			continue;
		}
		int y = g.listY, k = set_fit(cfg, &g, items, n, setTop, setSel);
		char line[1400];
		SDL_Color col;
		for (int i = setTop; i < setTop + k; ++i) {
			int h = item_h(&g, &items[i]) + (i == setSel ? note_h(&g, item_note(cfg, &items[i], line, sizeof(line), &col)) : 0);
			if (pt.y >= y && pt.y < y + h && items[i].type != IT_HEAD) {
				setSel = i;
				if (items[i].type == IT_SET || items[i].type == IT_TURN) {
					/* what it does waits for the finger: a tap steps it (left half back, right half on);
					 * in a game, held it opens the layers */
					pressRow = i, pressX = q.x, pressY = q.y, pressT0 = SDL_GetTicks(), pressLong = false;
					break;
				}
				if (items[i].type == IT_RESUME) {
					optCol = q.x > g.side + OPT_RESUME_W(g.r.w - g.side * 2, (int) (8 * g.u)) ? 1 : 0;
					if (optCol && !optAnyState) {
						optCol = 0; /* (greyed: nothing to load) */
						break;
					}
				}
				/* the left part of a value steps back, the rest on */
				int d = items[i].type == IT_SET && q.x > g.r.w * 55 / 100 && q.x < g.r.w * 72 / 100 ? -1 : 1;
				set_choose(cfg, &items[i], d);
				break;
			}
			y += h + g.gap;
		}
	}
	if (pressRow >= 0 && !pressLong && SDL_GetTicks() - pressT0 >= 500) {
		/* held: "Change ... for which games?" for it */
		pressLong = true;
		if (setHost && pressRow < n && items[pressRow].type == IT_SET && !set_row_off(cfg, items[pressRow].st))
			setDrawer = true, drawerRung = setHost->layer(items[pressRow].st);
	}
	if (setSel != was) {
		if (confirmRow >= 0) confirmRow = -1;
		settingsMsg[0] = 0;
		resetArmed = false;
	}
	if (setCloseReq) {
		setCloseReq = false;
		return false;
	}
	return true;
}

/* Settings as a layer (issue #112): slides up over the screen it opens from, down as it closes */
static void layer_slide(int s, int kind) {
	pageSlide = false;
	ui_transition(s, kind);
}
static void set_draw_layer(const Config* cfg, int ls) {
	int k = pageSlide ? 0 : ui_slide_kind(ls);
	if (k != UI_SLIDE_UP && k != UI_SLIDE_DOWN) {
		set_draw(cfg, ls);
		return;
	}
	float t = ui_slide_t(ls);
	int h = screens[ls].rect.h;
	ui_slide(ls, 0, k == UI_SLIDE_UP ? (int) ((1.0f - t) * h) : (int) (t * h), NULL);
	set_draw(cfg, ls);
	ui_slide(ls, 0, 0, NULL);
}

static void opt_patches_open(Config* cfg);
void settings_in_game(Config* cfg, const SettingsHost* host, int tab) {
	setHost = host;
	setDrawer = false;
	pressRow = -1;
	set_open(cfg);
	setCloseReq = resetArmed = false;
	slideNone = true;
	if (tab == -4) opt_patches_open(cfg); /* (the pause menu's Patches: read as Game options' are) */
	else set_group(cfg, tab == -2 ? GR_OPTIONS : tab == -3 ? GR_CHEATS : tab < 0 ? GR_CHANGES : SDL_clamp(tab, 0, GR_SYSTEM - 1));
	if (host->under) layer_slide(ui_touch_screen(), UI_SLIDE_UP);
	bool hadBrand = brandTex[BRAND_LOGO][0] || brandTex[BRAND_LOGO][1];
	load_brand();
	/* the press that opened it doesn't count here */
	ui_read_buttons();
	ui_read_buttons();
	while (ui_events()) {
		ui_tick();
		ui_read_buttons();
		int ls = ui_touch_screen();
		if (!set_input(cfg, ls)) break;
		ui_clear();
		if (!pageSlide && ui_slide_kind(ls) && host->under) host->under();
		else host->backdrop(cfg);
		set_draw_layer(cfg, ls);
		if (!ui_slide_kind(ls)) set_draw_top(cfg, ui_other_screen()); /* (the 3DS: HW-18) */
		ui_present();
		SDL_Delay(15);
	}
	if (host->under && !(optSel >= 0 && optChoice != OPT_NONE)) {
		/* closing: Settings slides down off what it was over (not when a game starts from Game options) */
		int ls = ui_touch_screen();
		layer_slide(ls, UI_SLIDE_DOWN);
		while (ui_slide_kind(ls) && ui_events()) {
			ui_tick();
			ui_clear();
			host->under();
			set_draw_layer(cfg, ls);
			ui_present();
			SDL_Delay(15);
		}
	}
	if (!hadBrand) free_brand();
	setHost = NULL;
	setDrawer = false;
	/* the press that closed it shouldn't reach the pause menu */
	ui_read_buttons();
	ui_read_buttons();
}


/* ---- Game options (issue #112, board 12): Y on the game list. Its settings page is
 * this game's, as in the pause menu, without the game running: layers 0 GBA DS's
 * default (configBase), 1 all games (prefs.cfg, the list's own), 2 this game
 * (states/<game>.cfg), here read and written by the list (the "list host"). */
static Config optCfg;              /* the game's settings: all games' with its own over them */
static char optFile[1100];         /* its own: <state_dir>/<game>.cfg */
static char optName[160];
static char optKeys[64][40], optPrefKeys[200][40];
static int nOptKeys, nOptPrefKeys;
static const char* const optGameHeader = "# this game's own settings: they win over the ones for all games";
static const char* const optPrefsHeader = "# written by gba-ds's menus; overrides gba-ds.cfg";

static void opt_reload(void) {
	char prefs[1100];
	snprintf(prefs, sizeof(prefs), "%s/prefs.cfg", optLib->stateDir);
	nOptKeys = config_kv_keys(optFile, 64, optKeys);
	nOptPrefKeys = config_kv_keys(prefs, 200, optPrefKeys);
}
static bool opt_in(char keys[][40], int n, const Setting* st) {
	char lines[2][2][24];
	int k = config_setting_lines(&optCfg, st, lines);
	if (st->field == SF_FF) {
		for (int j = 0; j < n; ++j)
			if (!strcmp(keys[j], "fast_forward") || !strcmp(keys[j], "ff_speed")) return true;
		return false;
	}
	for (int i = 0; i < k; ++i)
		for (int j = 0; j < n; ++j)
			if (!strcmp(keys[j], lines[i][0])) return true;
	return false;
}
static bool opt_game_has(const Setting* st) { return opt_in(optKeys, nOptKeys, st); }
static bool opt_all_has(const Setting* st) { return opt_in(optPrefKeys, nOptPrefKeys, st); }
static int opt_own_count(void) {
	int k = 0;
	for (int i = 0; i < config_setting_count(); ++i) k += opt_game_has(config_setting_at(i));
	return k;
}
static void opt_write(const char* path, const char* header, const Config* c, const Setting* st) {
	char lines[2][2][24];
	const char* kv[2][2];
	int n = config_setting_lines(c, st, lines);
	for (int i = 0; i < n; ++i) kv[i][0] = lines[i][0], kv[i][1] = lines[i][1];
	mkdirs(optLib->stateDir);
	config_kv_update(path, header, n, kv);
}
static void opt_remove(const char* path, const Setting* st) {
	char lines[2][2][24];
	const char* keys[2];
	int n = config_setting_lines(&optCfg, st, lines);
	for (int i = 0; i < n; ++i) keys[i] = lines[i][0];
	config_kv_remove(path, n, keys);
}
/* the game's settings again from the files: all games', then its own over them */
static void opt_load(void) {
	optCfg = *optLib;
	config_load_game_file(&optCfg, optFile);
	opt_reload();
}

static int lh_layer(const Setting* st) {
	return opt_game_has(st) ? 2 : opt_all_has(st) ? 1 : 0;
}
static void lh_value_at(const Setting* st, int layer, char* out, size_t n) {
	out[0] = 0;
	if (layer == 0) config_setting_text(&configBase, st, out, n);
	else if (layer == 1 && opt_all_has(st)) config_setting_text(optLib, st, out, n);
	else if (layer == 2 && opt_game_has(st)) config_setting_text(&optCfg, st, out, n);
}
static void lh_drop(const char* key) {
	const Setting* st = config_setting(key);
	if (!st || !opt_game_has(st)) return;
	opt_remove(optFile, st);
	config_setting_copy(&optCfg, optLib, st);
	opt_reload();
}
static int lh_pos(const Config* c, const Setting* st) {
	if (st->nChoices) return config_setting_index(c, st);
	return *(const int*) ((const char*) c + st->off);
}
/* a value stepped: this game's own (round either end of the list: the value for all
 * games again), or all games' for a setting no game has its own of */
static void lh_change(const char* key, int dir) {
	const Setting* st = config_setting(key);
	if (!st) return;
	if (!config_key_per_game(key)) {
		if (!config_setting_step(optLib, st, dir)) return;
		setting_changed(optLib, st); /* (prefs.cfg, and put to use: the theme...) */
		if (!opt_game_has(st)) config_setting_copy(&optCfg, optLib, st);
		opt_reload();
		return;
	}
	int before = lh_pos(&optCfg, st);
	bool had = opt_game_has(st);
	if (!config_setting_step(&optCfg, st, dir)) return;
	int after = lh_pos(&optCfg, st);
	if (had && (dir > 0 ? after < before : after > before)) {
		lh_drop(key);
		return;
	}
	char mine[2][2][24], all[2][2][24];
	int n = config_setting_lines(&optCfg, st, mine);
	bool same = config_setting_lines(optLib, st, all) == n;
	for (int i = 0; i < n && same; ++i) same = !strcmp(mine[i][0], all[i][0]) && !strcmp(mine[i][1], all[i][1]);
	if (same) opt_remove(optFile, st); /* (back to all games' value: not a change any more, as in game.c write_game_setting) */
	else opt_write(optFile, optGameHeader, &optCfg, st);
	opt_reload();
	fprintf(stderr, "setting: %s (%s, from the game list)\n", key, optName);
}
static void lh_keep(const char* key, int layer) {
	const Setting* st = config_setting(key);
	if (!st) return;
	if (layer == 2 && !config_key_per_game(key)) layer = 1;
	char prefs[1100];
	snprintf(prefs, sizeof(prefs), "%s/prefs.cfg", optLib->stateDir);
	if (layer == 2) {
		if (!opt_game_has(st)) opt_write(optFile, optGameHeader, &optCfg, st);
	} else if (layer == 1) {
		config_setting_copy(optLib, &optCfg, st);
		opt_write(prefs, optPrefsHeader, optLib, st);
		if (opt_game_has(st)) opt_remove(optFile, st);
	} else {
		if (opt_game_has(st)) opt_remove(optFile, st);
		if (opt_all_has(st)) opt_remove(prefs, st);
		config_setting_copy(optLib, &configBase, st);
		config_setting_copy(&optCfg, &configBase, st);
	}
	opt_reload();
}
static const char* lh_disabled(const char* key) {
	(void) key;
	return NULL;
}
/* rows this game can't use are left out, as in the pause menu (from its profile) */
static bool lh_shown(const char* key) {
	if (!strcmp(key, "@hardcore")) return false; /* (in a game only) */
	const GameEntry* g = &games[optSel];
	const MapProfile* cp = profile_find(g->code);
	bool gb = profile_code_is_gb(g->code);
	if (!strcmp(key, "cpu_boost")) return cp && cp->cpuSpeed > 0 && cp->cpuSpeed != 100 && emu_cpu_speed_supported();
	if (!strcmp(key, "pinball_live")) return cp && cp->logoOnly && (cp->tall.on[0].addr || cp->climb.on[0].addr);
	if (!strcmp(key, "@turning") || !strcmp(key, "toggle_button")) return cp && (cp->pages || cp->views || cp->onPress);
	if (!strncmp(key, "gb_", 3)) return gb;
	if (!strcmp(key, "custom_logos") || !strcmp(key, "@logofolder")) return !gb;
	return true;
}
/* a change library.c made itself (a colour, the logos' folder): it's all games' */
static void lh_applied(const char* key) {
	(void) key;
	snprintf(optLib->borderColor, sizeof(optLib->borderColor), "%s", optCfg.borderColor);
	snprintf(optLib->bezelInner, sizeof(optLib->bezelInner), "%s", optCfg.bezelInner);
	snprintf(optLib->bezelOuter, sizeof(optLib->bezelOuter), "%s", optCfg.bezelOuter);
	snprintf(optLib->logoFolder, sizeof(optLib->logoFolder), "%s", optCfg.logoFolder);
}
static int optListScroll; /* the game list's scroll, to draw it under Game options as they slide */
static void draw_list(Config* cfg, int scr, int sel, int scroll);
static void lh_under(void) {
	draw_list(optLib, ui_touch_screen(), optSel, optListScroll);
	if (nScreens > 1) draw_preview(optLib, ui_other_screen(), optSel);
}
static void lh_backdrop(void* arg) {
	(void) arg;
	if (nScreens > 1) draw_preview(optLib, ui_other_screen(), optSel);
}
static bool lh_extra(const char* id, char* out, size_t n) {
	int k = !strcmp(id, "@patches") ? (optPatchesRead ? patchChoice.nOn : optG->patchOn.nOn) : cheats_on(&optCheats);
	if (!k) return false;
	snprintf(out, n, tr("%d on"), k);
	return true;
}
static void lh_action(const char* id) {
	optChoice = !strcmp(id, "@patches") ? OPT_PATCHES : OPT_CHEATS;
}

/* "today 9:41 PM", "yesterday 9:41 PM", "Nov 21" */
static void opt_when(long long t, char* out, size_t n) {
	time_t tt = (time_t) t, now = time(NULL);
	struct tm a, b;
	localtime_r(&tt, &a);
	localtime_r(&now, &b);
	char hm[32];
	ui_clock(&a, hm, sizeof(hm));
	time_t y = now - 86400;
	struct tm c;
	localtime_r(&y, &c);
	if (a.tm_year == b.tm_year && a.tm_yday == b.tm_yday) snprintf(out, n, tr("today %s"), hm);
	else if (a.tm_year == c.tm_year && a.tm_yday == c.tm_yday) snprintf(out, n, tr("yesterday %s"), hm);
	else ui_date(&a, false, out, n);
}

/* ---- Game options' Patches page (GEN-9): patchlist.c's rows for the game, switched here
 * without the game running (there's nothing to restart: the change is for its next start) */
static void opt_patch_shapes(void) {
	int sh[2][2], n = 0;
	int first = optG == &optOne ? SDL_clamp(optGameScreen, 0, SDL_max(0, nScreens - 1)) : 0; /* (in a game: its screen's shape first) */
	for (int k = 0; k < nScreens && k < 2; ++k) {
		int s = k == 0 ? first : (first == 0 ? 1 : 0);
		sh[n][0] = screens[s].rect.w, sh[n][1] = screens[s].rect.h, ++n;
	}
	patchlist_shapes(sh, n);
}
static void opt_patches_rebuild(int row) {
	patchSel = row;
	patchStarted = patchChoice; /* (no "restart" row: the game isn't running) */
	opt_patch_shapes();
	patchlist_rebuild();
	setSel = SDL_max(0, patchSel);
}
/* The patches are read on a thread while the page slides in (issue #112); the page has no rows until
 * they're in, and says "Reading the patches..." only if that outlasts the slide. */
static SDL_atomic_t optPatchState; /* 0 read, 1 reading, 2 read and waiting for opt_patches_done */
static SDL_Thread* optPatchThread;
static int opt_patches_scan(void* arg) {
	(void) arg;
	patchlist_scan(optLib);
	SDL_AtomicSet(&optPatchState, 2);
	return 0;
}
static bool opt_patches_busy(void) {
	return SDL_AtomicGet(&optPatchState) != 0;
}
static void opt_patches_first(void);
/* the reading finished: the rows made (main thread); waits for it when wait is true */
static void opt_patches_done(bool wait) {
	if (!opt_patches_busy() || (!wait && SDL_AtomicGet(&optPatchState) != 2)) return;
	if (optPatchThread) SDL_WaitThread(optPatchThread, NULL), optPatchThread = NULL;
	SDL_AtomicSet(&optPatchState, 0);
	optPatchGen = patchdl_generation();
	if (setGroup == GR_PATCHES) opt_patches_rebuild(-1), opt_patches_first();
	fprintf(stderr, "game options: patches read (%u ms)\n", SDL_GetTicks() - optPatchAt);
}
static void opt_patches_open(Config* cfg) {
	GameEntry* g = optG;
	opt_patches_done(true);
	patch_folder(optLib, g->path, g->code, patchDir, sizeof(patchDir), true);
	patch_choice_load(optPatchesFile, &patchChoice);
	opt_patches_order(); /* (GEN-9: a choice saved in an order that can't work, put right) */
	optPatchesRead = true;
	patchlist_set(g->path, g->code, g == &optOne ? optFileCrc : 0);
	nPatchRows = 0;
	optPatchAt = SDL_GetTicks();
	SDL_AtomicSet(&optPatchState, 1);
#ifndef __wasi__
	const char* sync = getenv("GBADS_SYNC"); /* (the regression tests: read now, or a key can come before the rows) */
	if (!(sync && atoi(sync))) optPatchThread = SDL_CreateThread(opt_patches_scan, "patches", NULL);
#endif
	if (!optPatchThread) opt_patches_scan(NULL); /* (no threads: read now) */
	set_group(cfg, GR_PATCHES);
	opt_patches_done(false);
}
static void opt_patches_first(void) {
	/* (the first row that does something) */
	for (int i = 0; i < nPatchRows; ++i)
		if (patchRows[i].kind != PR_HEADER) {
			setSel = i;
			break;
		}
}
static void opt_patches_save(void) {
	patch_choice_save(optPatchesFile, &patchChoice);
	optG->patchOn = patchChoice;
}
/* GEN-9: patches that only work in one order, swapped into it at once (saved); the acted-on patch's note says why */
static char optOrderWhy[600];
static void opt_patches_order(void) {
	optOrderWhy[0] = 0;
	if (patch_choice_order(patchDir, optG ? optG->code : "", &patchChoice, optOrderWhy, sizeof(optOrderWhy))) opt_patches_save();
}
static void opt_patches_order_note(const char* file) {
	if (!optOrderWhy[0]) return;
	for (int i = 0; i < nPatchRows; ++i)
		if (patchRows[i].kind == PR_PATCH && !strcmp(patchRows[i].file, file))
			snprintf(patchRows[i].note, sizeof(patchRows[0].note), "%s", optOrderWhy);
}
static void opt_patch_choose(int row, int d) {
	(void) d;
	if (row < 0 || row >= nPatchRows) return;
	PatchRow* r = &patchRows[row];
	char note[300] = "";
	if (r->kind == PR_SAVE || r->kind == PR_STATES) {
		bool* v = r->kind == PR_SAVE ? &patchChoice.sepSave : &patchChoice.sepStates;
		*v = !*v;
		opt_patches_save();
	} else if (r->kind == PR_PATCH) {
		char file[256];
		snprintf(file, sizeof(file), "%s", r->file);
		bool on = r->order >= 0;
		if (!on && !r->usable) return; /* (its note says why) */
		if (!on && patchChoice.nOn >= PATCH_ON_MAX) {
			snprintf(r->note, sizeof(r->note), tr("Up to %d patches can be on at once"), PATCH_ON_MAX);
			return;
		}
		if (on) {
			for (int k = r->order; k + 1 < patchChoice.nOn; ++k) memcpy(patchChoice.on[k], patchChoice.on[k + 1], sizeof(patchChoice.on[0]));
			--patchChoice.nOn;
		} else {
			const PatchInfo* pi = patch_info(file);
			if (pi && pi->wide.found) patch_wide_alone(file); /* (WS-1: one widescreen patch at a time) */
			snprintf(patchChoice.on[patchChoice.nOn++], sizeof(patchChoice.on[0]), "%s", file);
		}
		opt_patches_save();
		fprintf(stderr, "patches: %s %s%s\n", file, on ? "switched off" : "switched on", pageAlone ? "" : " (from the game list)");
		opt_patches_order();
		opt_patches_rebuild(row);
		opt_patches_order_note(file);
		return;
	} else if (r->kind == PR_DOWNLOAD || r->kind == PR_GET) {
		bool wide = r->kind == PR_DOWNLOAD;
		ui_notice(wide ? tr("Downloading the widescreen patch...") : tr("Downloading the patch..."), r->file);
		char err[300] = "", file[256];
		if (!patchlist_download(r, file, sizeof(file), err, sizeof(err))) {
			snprintf(r->note, sizeof(r->note), "%s", tr(err));
			return;
		}
		patchlist_scan(optLib); /* (the new file read like the others) */
		PatchInfo* pi = patch_info(file);
		if (!pi || !pi->usable || (wide && !pi->wide.found)) {
			snprintf(note, sizeof(note), "%s", tr("Downloaded, but it doesn't fit this ROM, so it's left off"));
		} else {
			if (pi->wide.found) patch_wide_alone(file);
			if (patchChoice.nOn < PATCH_ON_MAX) {
				snprintf(patchChoice.on[patchChoice.nOn++], sizeof(patchChoice.on[0]), "%s", file);
				opt_patches_save();
				fprintf(stderr, "patches: %s downloaded and switched on\n", file);
			} else {
				snprintf(note, sizeof(note), tr("Downloaded. Up to %d patches can be on at once, so switch one off first"), PATCH_ON_MAX);
			}
		}
		opt_patches_order(); /* (GEN-9: as when one is switched on by hand) */
		opt_patches_rebuild(row);
		for (int i = 0; i < nPatchRows; ++i)
			if (patchRows[i].kind == PR_PATCH && !strcmp(patchRows[i].file, file)) setSel = i;
		opt_patches_order_note(file);
		if (note[0] && setSel < nPatchRows) snprintf(patchRows[setSel].note, sizeof(patchRows[0].note), "%s", note);
		return;
	} else {
		return;
	}
	opt_patches_rebuild(row);
}
/* Left / Right on a patch that's on: earlier or later in the order */
static void opt_patch_shift(int row, int dir) {
	if (row < 0 || row >= nPatchRows) return;
	const PatchRow* r = &patchRows[row];
	int i = r->order, j = i + dir;
	if (r->kind != PR_PATCH || i < 0 || j < 0 || j >= patchChoice.nOn) return;
	char t[256];
	memcpy(t, patchChoice.on[i], sizeof(t));
	memcpy(patchChoice.on[i], patchChoice.on[j], sizeof(t));
	memcpy(patchChoice.on[j], t, sizeof(t));
	opt_patches_save();
	fprintf(stderr, "patches: %s moved to %d\n", patchChoice.on[j], j + 1);
	char file[256];
	snprintf(file, sizeof(file), "%s", patchChoice.on[j]);
	opt_patches_order(); /* (GEN-9: a move into an order that can't work is undone, and the note says why) */
	opt_patches_rebuild(row);
	opt_patches_order_note(file);
}

/* ---- Game options' Cheats page: the game's cheats, on or off for its next start */
static void opt_cheats_download(void) {
	GameEntry* g = optG;
	ui_notice(tr("Downloading cheats from libretro..."), tr("A few seconds"));
	char dir[1100], err[300] = "";
	cheats_own_dir(optLib, dir, sizeof(dir));
	int n = chtdl_fetch(dir, g->path, g->code, err, sizeof(err));
	if (n > 0) {
		cheats_free(&optCheats);
		cheats_load(&optCheats, optLib, g->path, g->code, optGp.cheats);
		if (err[0]) snprintf(optCheatNote, sizeof(optCheatNote), "%s", tr(err));
		else snprintf(optCheatNote, sizeof(optCheatNote), tr("Done. %d cheats for this game"), optCheats.n);
	} else if (n == 0) {
		snprintf(optCheatNote, sizeof(optCheatNote), "%s", tr("libretro has no cheats for this game"));
	} else {
		snprintf(optCheatNote, sizeof(optCheatNote), "%s", tr(err));
	}
	fprintf(stderr, "cheats: download: %d file(s), %d cheats, %s\n", n, optCheats.n, err[0] ? err : "ok");
}

/* ---- Game options' Load from save state: the game's states as pictures (the pause menu's
 * grid, board 21: slots 0 to 9), with the auto save and the quick save where its buttons are.
 * A state picked: true, its path in optResumePath. */
enum { LS_AUTO = 10, LS_QUICK = 11, LS_PREV = 12, LS_N = 13 };
static const char* ls_path(int i) {
	return i == LS_AUTO ? optGp.autoState : i == LS_QUICK ? optGp.quick : i == LS_PREV ? optGp.autoPrev : optGp.slot[i];
}
static bool ls_has(int i) {
	struct stat st;
	return stat(ls_path(i), &st) == 0 && st.st_size > 0;
}
typedef struct {
	float u;
	SDL_Rect r, head, tile[LS_N], help;
	bool tall; /* the bottom row's tiles have their words under the picture, not beside it */
} LsGeom;
static LsGeom ls_geom(int scr) {
	LsGeom g;
	g.r = screens[scr].rect;
	g.r.x = g.r.y = 0;
	g.u = SDL_min(g.r.h / 768.0f, g.r.w / 600.0f);
	float u = g.u;
	int side = (int) (16 * u), gap = (int) (8 * u), helpH = (int) (58 * u), bh = (int) (120 * u);
	g.help = (SDL_Rect) { 0, g.r.h - helpH, g.r.w, helpH };
	g.head = (SDL_Rect) { side, (int) (8 * u), g.r.w - side * 2, (int) (48 * u) };
	int by = g.help.y - gap - bh, w = g.r.w - side * 2, hw = (w - gap) / 2;
	g.tile[LS_AUTO] = (SDL_Rect) { side, by, hw, bh };
	g.tile[LS_QUICK] = (SDL_Rect) { side + w - hw, by, hw, bh };
	g.tile[LS_PREV] = (SDL_Rect) { 0, 0, 0, 0 };
	g.tall = false;
	if (ls_has(LS_PREV)) {
		/* the auto save before this one (GEN-40), between the two: only when there is one */
		int tw3 = (w - gap * 2) / 3;
		g.tile[LS_AUTO].w = g.tile[LS_PREV].w = g.tile[LS_QUICK].w = tw3;
		g.tile[LS_PREV] = (SDL_Rect) { side + tw3 + gap, by, tw3, bh };
		g.tile[LS_QUICK].x = side + w - tw3;
		g.tall = tw3 < (int) (400 * u); /* ("Previous auto save" has no room beside a picture) */
	}
	int top = g.head.y + g.head.h + gap, th = (by - gap - top - gap) / 2, tw = (w - gap * 4) / 5;
	for (int i = 0; i < 10; ++i) g.tile[i] = (SDL_Rect) { side + (i % 5) * (tw + gap), top + (i / 5) * (th + gap), tw, th };
	return g;
}
static void ls_date(int i, char* out, size_t n) {
	struct stat st;
	if (stat(ls_path(i), &st) != 0 || st.st_size <= 0) {
		snprintf(out, n, "%s", tr("Empty"));
		return;
	}
	opt_when((long long) st.st_mtime, out, n);
	if (out[0] >= 'a' && out[0] <= 'z') out[0] = (char) (out[0] - 'a' + 'A');
}
static void ls_draw(int scr, int sel, SDL_Texture* tex[LS_N][2], const int* tw, const int* th) {
	LsGeom g = ls_geom(scr);
	float u = g.u;
	int rad = (int) (12 * u);
	ui_backdrop(scr, g.r);
	char head[200];
	snprintf(head, sizeof(head), "‹  %s", tr("Load from save state"));
	ui_font_text(scr, TF_BOLD, g.head.x + (int) (4 * u), g.head.y + g.head.h / 2, (int) (21 * u), head, C_TEXT, -1);
	const char* where = optGp.raDir[0] ? N_("RetroArch's folder") : N_("GBA DS's folder");
	ui_font_text(scr, TF_BODY, g.head.x + g.head.w, g.head.y + g.head.h / 2, (int) (13 * u), where, C_DIM, 1);
	for (int i = 0; i < LS_N; ++i) {
		SDL_Rect t = g.tile[i];
		bool has = ls_has(i), wide = i >= 10;
		if (!t.w) continue;
		set_key(scr, t, rad, sel == i ? KEY_SEL : KEY_PLAIN);
		SDL_Rect pic;
		if (wide && g.tall) {
			int ph = t.h - (int) (60 * u), pw = ph * 3 / 2;
			pic = (SDL_Rect) { t.x + (t.w - pw) / 2, t.y + (int) (8 * u), pw, ph };
		} else if (wide) {
			/* the auto save and the quick save: the picture on the left, the words beside it */
			int ph = t.h - (int) (16 * u), pw = ph * 3 / 2;
			pic = (SDL_Rect) { t.x + (int) (8 * u), t.y + (int) (8 * u), pw, ph };
		} else {
			int pw = t.w - (int) (12 * u), ph = SDL_min(pw * 2 / 3, t.h - (int) (44 * u));
			pic = (SDL_Rect) { t.x + (t.w - pw) / 2, t.y + (int) (8 * u), pw, ph };
		}
		if (tw[i]) ui_image(scr, tex[i], tw[i], th[i], "stretch", &pic);
		else ui_fill_round(scr, pic, ui_accent_color(AC_ROW), (int) (6 * u));
		char d[48];
		ls_date(i, d, sizeof(d));
		if (wide) {
			int x = pic.x + pic.w + (int) (14 * u), room = t.x + t.w - x - (int) (10 * u);
			const char* name = i == LS_AUTO ? tr("Auto save") : i == LS_PREV ? tr("Previous auto save") : tr("Quick save");
			if (g.tall) {
				int cx = t.x + t.w / 2, under = pic.y + pic.h;
				room = t.w - (int) (12 * u);
				ui_font_text(scr, TF_BOLD, cx, under + (int) (16 * u), fit_cap(TF_BOLD, (int) (16 * u), room, name), name, has ? C_TEXT : C_DIM, 0);
				ui_font_text_as_is(scr, TF_BODY, cx, under + (int) (37 * u), fit_cap(TF_BODY, (int) (13 * u), room, d), d, has ? C_TEXT : C_DIM, 0);
				continue;
			}
			ui_font_text(scr, TF_BOLD, x, t.y + t.h / 2 - (int) (13 * u), fit_cap(TF_BOLD, (int) (19 * u), room, name), name, has ? C_TEXT : C_DIM, -1);
			ui_font_text_as_is(scr, TF_BODY, x, t.y + t.h / 2 + (int) (15 * u), fit_cap(TF_BODY, (int) (14 * u), room, d), d, has ? C_TEXT : C_DIM, -1);
		} else {
			char num[4];
			snprintf(num, sizeof(num), "%d", i);
			int nb = (int) (24 * u);
			ui_fill_round(scr, (SDL_Rect) { pic.x + (int) (4 * u), pic.y + (int) (4 * u), nb, nb }, (SDL_Color) { 0, 0, 0, 170 }, (int) (5 * u));
			ui_font_text_as_is(scr, TF_BOLD, pic.x + (int) (4 * u) + nb / 2, pic.y + (int) (4 * u) + nb / 2, (int) (14 * u), num, C_TEXT, 0);
			int ly = pic.y + pic.h + (t.y + t.h - pic.y - pic.h) / 2;
			ui_font_text_as_is(scr, TF_BOLD, t.x + t.w / 2, ly, fit_cap(TF_BOLD, (int) (13 * u), t.w - (int) (8 * u), d), d, has ? C_TEXT : C_DIM, 0);
		}
	}
	/* the bar: the logo, what the buttons do */
	ui_fill(scr, g.help, C_HEADER);
	ui_fill(scr, (SDL_Rect) { 0, g.help.y, g.r.w, SDL_max(1, (int) (2 * u)) }, C_EDGE);
	int lh = ui_ctr_menus() ? SDL_min(14, g.help.h - 4) : (int) (26 * u); /* (the 3DS: tall enough to read, HW-18) */
	draw_brand(scr, BRAND_LOGO, (int) (20 * u), g.help.y + g.help.h / 2 - lh / 2, lh);
	int d = (int) (30 * u), cap = (int) (15 * u), x = g.r.w - (int) (20 * u);
	const char* words[] = { N_("Back"), N_("Load") };
	int ids[] = { BRAND_BTN_B, BRAND_BTN_A };
	for (int i = 0; i < 2; ++i) {
		int ww = ui_font_width(TF_BOLD, cap, words[i]);
		ui_font_text(scr, TF_BOLD, x, g.help.y + g.help.h / 2, cap, words[i], C_TEXT, 1);
		int bx0 = x - ww - (int) (8 * u) - d;
		draw_brand(scr, ids[i], bx0, g.help.y + g.help.h / 2 - d / 2, d);
		x = bx0 - (int) (22 * u);
	}
}
static bool opt_states_run(Config* cfg) {
	(void) cfg;
	SDL_Texture* tex[LS_N][2] = { { 0 } };
	int tw[LS_N] = { 0 }, th[LS_N] = { 0 };
	for (int i = 0; i < LS_N; ++i) {
		if (!ls_has(i)) continue;
		char png[1100];
		snprintf(png, sizeof(png), "%s.png", ls_path(i));
		if (!ui_load_image(png, tex[i], &tw[i], &th[i], true) && i == LS_AUTO) ui_load_image(optGp.thumb, tex[i], &tw[i], &th[i], true);
	}
	/* on the newest state */
	int sel = optResumeSlot < 0 ? LS_AUTO : optResumeSlot, press = -1;
	bool picked = false;
	ui_read_buttons();
	ui_read_buttons();
	layer_slide(ui_touch_screen(), UI_SLIDE_UP); /* (up over Game options, down as it goes back: issue #112) */
	while (ui_events()) {
		ui_tick();
		ui_read_buttons();
		int ls = ui_touch_screen();
		LsGeom g = ls_geom(ls);
		bool go = false, back = btn_pressed(B_B) || home_released();
		const bool prev = g.tile[LS_PREV].w > 0;
		if (sel < 10) {
			int r = sel / 5, c = sel % 5;
			const int below = prev ? (c < 2 ? LS_AUTO : c == 2 ? LS_PREV : LS_QUICK) : c < 3 ? LS_AUTO : LS_QUICK;
			if (btn_pressed(B_LEFT)) sel = r * 5 + (c + 4) % 5;
			if (btn_pressed(B_RIGHT)) sel = r * 5 + (c + 1) % 5;
			if (btn_pressed(B_UP)) sel = r ? sel - 5 : below;
			if (btn_pressed(B_DOWN)) sel = r ? below : sel + 5;
		} else {
			/* along the bottom row: the auto save, the one before it when there is one, the quick save */
			const int row[3] = { LS_AUTO, prev ? LS_PREV : LS_QUICK, LS_QUICK };
			int n = prev ? 3 : 2, at = sel == LS_AUTO ? 0 : sel == LS_PREV ? 1 : n - 1;
			int col = sel == LS_AUTO ? (prev ? 0 : 1) : sel == LS_PREV ? 2 : prev ? 4 : 3;
			if (btn_pressed(B_LEFT)) sel = row[(at + n - 1) % n];
			if (btn_pressed(B_RIGHT)) sel = row[(at + 1) % n];
			if (btn_pressed(B_UP)) sel = 5 + col;
			if (btn_pressed(B_DOWN)) sel = col;
		}
		if (btn_pressed(B_A) || btn_pressed(B_START)) go = true;
		Pointer p;
		while (ui_next_pointer(&p)) {
			if (p.screen != ls) continue;
			SDL_Point q = { p.x, p.y };
			int hit = -1;
			for (int i = 0; i < LS_N; ++i)
				if (SDL_PointInRect(&q, &g.tile[i])) hit = i;
			if (p.kind == 1) {
				press = hit;
				if (hit < 0 && p.y < g.head.y + g.head.h) back = true; /* (the heading: back) */
				if (hit < 0 && p.y >= g.help.y && p.x > g.r.w / 2) back = true;
			} else if (p.kind == 2) {
				if (hit >= 0 && hit == press) {
					if (sel == hit) go = true; /* (a second tap: load it) */
					sel = hit;
				}
				press = -1;
			}
		}
		if (go && ls_has(sel)) {
			snprintf(optResumePath, sizeof(optResumePath), "%s", ls_path(sel));
			picked = true;
			fprintf(stderr, "game options: load %s\n", optResumePath);
			break;
		}
		if (back) {
			layer_slide(ls, UI_SLIDE_DOWN);
			while (ui_slide_kind(ls) && ui_events()) {
				ui_tick();
				ui_clear();
				if (nScreens > 1) draw_preview(optLib, ui_other_screen(), optSel);
				set_draw(cfg, ls);
				ui_slide(ls, 0, (int) (ui_slide_t(ls) * screens[ls].rect.h), NULL);
				ls_draw(ls, sel, tex, tw, th);
				ui_slide(ls, 0, 0, NULL);
				ui_present();
				SDL_Delay(15);
			}
			break;
		}
		ui_clear();
		if (nScreens > 1) draw_preview(optLib, ui_other_screen(), optSel);
		int k = ui_slide_kind(ls);
		if (k == UI_SLIDE_UP) {
			set_draw(cfg, ls);
			ui_slide(ls, 0, (int) ((1.0f - ui_slide_t(ls)) * screens[ls].rect.h), NULL);
		}
		ls_draw(ls, sel, tex, tw, th);
		ui_slide(ls, 0, 0, NULL);
		ui_present();
		SDL_Delay(15);
	}
	for (int i = 0; i < LS_N; ++i) ui_free_image(tex[i]);
	ui_read_buttons();
	ui_read_buttons();
	return picked;
}

/* a Game options row chosen; false for a row it doesn't have (Patches and Cheats: the host's) */
static bool opt_choose(Config* cfg, const char* id) {
	if (!strcmp(id, "@resume")) {
		optChoice = optHasResume ? OPT_RESUME : OPT_RESTART, setCloseReq = true; /* (none: "Start game") */
	} else if (!strcmp(id, "@restart")) {
		optChoice = OPT_RESTART, setCloseReq = true;
	} else if (!strcmp(id, "@loadstate")) {
		if (optAnyState && opt_states_run(cfg)) optChoice = OPT_RESUME, setCloseReq = true;
	} else if (!strcmp(id, "@patches")) {
		opt_patches_open(cfg);
	} else if (!strcmp(id, "@cheats")) {
		if (chtdl_built()) chtdl_refresh(optLib->stateDir); /* (libretro's list, fetched once a run, in the background) */
		optCheatNote[0] = 0;
		set_group(cfg, GR_CHEATS);
		setSel = chtdl_built() && optCheats.n ? 1 : 0;
	} else if (!strcmp(id, "@gamesettings")) {
		optFrom = true;
		set_group(cfg, GR_DISPLAY);
	} else if (!strcmp(id, "@favourite")) {
		optSel = toggle_fav(optLib, optSel);
	} else if (!strcmp(id, "@resetgame")) {
		if (!opt_own_count()) return true;
		if (!resetArmed) {
			resetArmed = true;
			return true;
		}
		resetArmed = false;
		for (int i = 0; i < config_setting_count(); ++i) {
			const Setting* st = config_setting_at(i);
			if (opt_game_has(st)) opt_remove(optFile, st);
		}
		opt_load();
		fprintf(stderr, "game options: %s's own settings removed\n", optName);
	} else {
		return false;
	}
	return true;
}

/* the game's files (its save states those of the patches on, when they keep their own: GEN-9)
 * and its newest save state, where the game was left or a slot */
static void opt_states_scan(void) {
	GameEntry* g = optG;
	game_paths(optLib, g->path, &optGp);
	snprintf(optPatchesFile, sizeof(optPatchesFile), "%s", optGp.patches);
	game_paths_patched(optLib, &optGp, &g->patchOn);
	optResumeSlot = -1, optResumeTime = 0;
	optHasResume = newest_state(&optGp, optResumePath, sizeof(optResumePath), &optResumeSlot, &optResumeTime);
	struct stat qs;
	optAnyState = optHasResume || (stat(optGp.quick, &qs) == 0 && qs.st_size > 0);
	if (!optAnyState) optCol = 0;
}

/* Game options for games[*sel]: what to start it with (OPT_*), or OPT_NONE; *sel follows it
 * (a favorite moves in the list) */
static int game_options_run(Config* cfg, int* sel) {
	if (*sel < 0 || *sel >= nGames) return OPT_NONE;
	optLib = cfg;
	optSel = *sel;
	optG = &games[optSel];
	pageAlone = false;
	optChoice = OPT_NONE;
	optFrom = false;
	GameEntry* g = &games[optSel];
	cut_middle(optName, sizeof(optName), entry_title(g, NULL), names_are_long() ? 44 : SIZE_MAX); /* (a heading: room for about that) */
	optPatchesRead = false;
	optPatchCrc = 0, optPatchCrcAsked = false;
	patchlist_look(cfg);
	optCol = 0;
	opt_states_scan();
	GamePaths gp = optGp;
	snprintf(optFile, sizeof(optFile), "%s", gp.settings);
	memset(&optCheats, 0, sizeof(optCheats));
	cheats_load(&optCheats, cfg, g->path, g->code, gp.cheats);
	opt_load();
	static SettingsHost host;
	host = (SettingsHost) { .game = optName, .layer = lh_layer, .value_at = lh_value_at, .change = lh_change, .keep = lh_keep,
		                    .disabled = lh_disabled, .shown = lh_shown, .applied = lh_applied, .backdrop = lh_backdrop,
		                    .drop = lh_drop, .extra = lh_extra, .action = lh_action,
		                    .under = nScreens > 1 ? lh_under : NULL }; /* (one display: the list's face isn't up) */
	fprintf(stderr, "game options: %s (%s)\n", optName, g->path);
	ui_face(UI_FACE_MENU); /* (GEN-19: on one display, the whole of it, as Settings) */
	settings_in_game(&optCfg, &host, -2);
	opt_patches_done(true); /* (closed while the patches were being read) */
	ui_face(UI_FACE_LIST);
	cheats_free(&optCheats);
	if (optPatchesRead) {
		/* (the patches switched here: the list's entry made again, its name and checksum) */
		struct stat st;
		const char* file = strrchr(g->path, '/');
		if (stat(g->path, &st) == 0) entry_patches(cfg, g, file ? file + 1 : g->path, (long long) st.st_size, (long long) st.st_mtime);
	}
	thumbFor = -2; /* (its settings, Auto-load among them, may have changed: the preview read again) */
	*sel = optSel;
	optSel = -1;
	optFrom = false;
	switch (optChoice) {
	case OPT_RESUME:
		snprintf(cfg->loadState, sizeof(cfg->loadState), "%s", optResumePath);
		break;
	case OPT_RESTART: cfg->skipAutoLoad = true; break;
	case OPT_PATCHES: snprintf(cfg->openPage, sizeof(cfg->openPage), "patches"); break;
	case OPT_CHEATS: snprintf(cfg->openPage, sizeof(cfg->openPage), "cheats"); break;
	default: break;
	}
	if (optChoice != OPT_NONE) fprintf(stderr, "game options: start %s (%s)\n", optName, optChoice == OPT_RESUME ? optResumePath : optChoice == OPT_RESTART ? "restart" : cfg->openPage);
	return optChoice;
}

/* The pause menu's Cheats or Patches (issue #112): Game options' own page for the running game, on its
 * own (B closes it). Cheats are kept in its file as they're switched; the game reads them again after.
 * Patches are for the next start: true when the ones on now differ from before. */
bool library_game_page(Config* cfg, const SettingsHost* host, const char* romPath, const char* code, uint32_t fileCrc, int gameScreen, bool patches) {
	optFileCrc = fileCrc, optGameScreen = gameScreen;
	optLib = cfg;
	optSel = -1;
	memset(&optOne, 0, sizeof(optOne));
	snprintf(optOne.path, sizeof(optOne.path), "%s", romPath);
	snprintf(optOne.code, sizeof(optOne.code), "%s", code);
	const char* title = profile_mod_title(code, fileCrc); /* (GEN-33) */
	if (!title) title = profile_title(code);
	const char* base = strrchr(romPath, '/');
	snprintf(optOne.name, sizeof(optOne.name), "%s", title ? title : base ? base + 1 : romPath);
	snprintf(optName, sizeof(optName), "%s", optOne.name);
	optG = &optOne;
	pageAlone = true;
	optChoice = OPT_NONE;
	optFrom = false;
	optPatchesRead = false;
	opt_states_scan();
	patch_choice_load(optPatchesFile, &optOne.patchOn);
	PatchChoice before = optOne.patchOn;
	memset(&optCheats, 0, sizeof(optCheats));
	if (!patches) cheats_load(&optCheats, cfg, romPath, code, optGp.cheats);
	fprintf(stderr, "pause menu: %s (%s)\n", patches ? "patches" : "cheats", optName);
	settings_in_game(cfg, host, patches ? -4 : -3);
	opt_patches_done(true);
	cheats_free(&optCheats);
	pageAlone = false;
	optG = NULL;
	bool changed = false;
	if (patches) {
		PatchChoice now;
		patch_choice_load(optPatchesFile, &now);
		changed = now.nOn != before.nOn || now.sepSave != before.sepSave || now.sepStates != before.sepStates;
		for (int i = 0; i < now.nOn && i < PATCH_ON_MAX && !changed; ++i) changed = strcmp(now.on[i], before.on[i]) != 0;
	}
	return changed;
}

#ifdef GBADS_UPDATES
/* ------------------------------------------------------------ updates */

enum { UB_CHECK, UB_AUTO, UB_BACK, UB_UPDATE, UB_LATER, UB_SKIP, UB_CANCEL };

/* The buttons for the state, bottom to top order reversed: top first. */
static int update_buttons(const UpdateInfo* u, int* ids) {
	int n = 0;
	switch (u->state) {
	case UPD_AVAILABLE:
		ids[n++] = UB_UPDATE, ids[n++] = UB_LATER, ids[n++] = UB_SKIP;
		break;
	case UPD_DOWNLOADING:
		ids[n++] = UB_CANCEL;
		break;
	case UPD_INSTALLING:
		break;
	case UPD_DONE:
#ifdef __ANDROID__
		ids[n++] = UB_BACK; /* (Android's installer is up; it closes GBA DS once it installs) */
#endif
		break;
	case UPD_CHECKING:
		ids[n++] = UB_BACK;
		break;
	default:
		ids[n++] = UB_CHECK, ids[n++] = UB_AUTO, ids[n++] = UB_BACK;
	}
	return n;
}

typedef struct {
	SDL_Rect panel, text, bar, btn[4];
	float px;
} UpdatesGeom;

static UpdatesGeom updates_geom(int scr, int nb) {
	UpdatesGeom g;
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	g.px = px;
	int m = px * 6, rowH = px * 15, gap = px * 4;
	g.panel = (SDL_Rect) { m, m, r.w - m * 2, r.h - m * 2 };
	g.text = panel_rows(g.panel, px, rowH, gap, nb, g.btn);
	g.bar = (SDL_Rect) { g.panel.x + px * 12, g.panel.y + g.panel.h / 2 - px * 2, g.panel.w - px * 24, px * 4 };
	return g;
}

static void draw_updates(int scr, int sel) {
	UpdateInfo u;
	update_info(&u);
	int ids[4];
	int nb = update_buttons(&u, ids);
	UpdatesGeom g = updates_geom(scr, nb);
	float px = g.px;
	ui_dim(scr, 200);
	ui_fill_round(scr, g.panel, C_HEADER, px * 4);
	ui_label(scr, g.panel.x + g.panel.w / 2, g.panel.y + px * 12, px * 6,
	         u.state == UPD_AVAILABLE ? "A new version of GBA DS" : "Updates", C_TEXT);
	for (int i = 0; i < nb; ++i) {
		SDL_Rect b = g.btn[i];
		const char* label = ids[i] == UB_CHECK  ? N_("Check now"): ids[i] == UB_AUTO   ? (u.autoOn ? N_("Automatic checks: On"): N_("Automatic checks: Off"))
		                  : ids[i] == UB_BACK   ? "Back"
		                  : ids[i] == UB_UPDATE ? N_("Update now"): ids[i] == UB_LATER  ? N_("Later"): ids[i] == UB_SKIP   ? N_("Skip this version"): "Cancel";
		ui_key(scr, b, px * 3, i == sel ? KEY_SEL : KEY_PLAIN);
		ui_label(scr, b.x + b.w / 2, b.y + b.h / 2, px * 5, label, C_TEXT);
	}
	int tx = g.text.x, tw = g.text.w, y = g.text.y;
	char line[1600];
	SDL_Rect clip = { screens[scr].rect.x + g.text.x, screens[scr].rect.y + g.text.y, g.text.w, g.text.h };
	ui_clip(scr, &clip);
	switch (u.state) {
	case UPD_AVAILABLE:
#ifdef __ANDROID__
		snprintf(line, sizeof(line), tr("GBA DS v%s is out (you have v%s). Update now to download it (%.1f MB) and install it. "
		         "Android asks you to confirm. Your games, saves, states and settings are kept."), u.version,
		         GBADS_VERSION, u.size / 1048576.0);
#else
		snprintf(line, sizeof(line), tr("GBA DS v%s is out (you have v%s). Update now to download it (%.1f MB) and restart into it. "
		         "Your games, saves, states and settings are kept."), u.version, GBADS_VERSION, u.size / 1048576.0);
#endif
		y = draw_wrapped(scr, tx, y, tw, px, line, C_TEXT) + px * 2;
		/* the release notes: a heading or a bullet point a line */
		for (const char* p = u.notes; *p;) {
			size_t len = strcspn(p, "\n");
			snprintf(line, sizeof(line), "%.*s", (int) len, p);
			p += len + (p[len] == '\n');
			bool bullet = !strncmp(line, "\xe2\x80\xa2", 3);
			bool heading = len && line[len - 1] == ':' && !bullet;
			y = draw_wrapped(scr, tx + (bullet ? px * 3 : 0), y + (heading ? px * 3 : px), tw - (bullet ? px * 3 : 0), px, line,
			                 heading ? C_TEXT : C_DIM);
		}
		break;
	case UPD_DOWNLOADING:
	case UPD_INSTALLING:
	case UPD_DONE: {
#ifdef __ANDROID__
		if (u.state == UPD_DONE) {
			/* Android's installer is asking; it closes GBA DS while it installs */
			snprintf(line, sizeof(line),
			         tr("Confirm the update to v%s in Android's installer. Android closes GBA DS while it installs, "
			         "so open it again afterwards. If Android asks, allow GBA DS to install apps."), u.version);
			draw_wrapped(scr, tx, y, tw, px, line, C_TEXT);
			break;
		}
		const char* what = u.state == UPD_DOWNLOADING ? N_("Downloading"): N_("Installing");
#else
		const char* what = u.state == UPD_DOWNLOADING ? N_("Downloading"): u.state == UPD_INSTALLING ? N_("Installing"): N_("Installed");
#endif
		snprintf(line, sizeof(line), u.state == UPD_DONE ? tr("%s v%s. Restarting..."): "%s v%s...", tr(what), u.version);
		ui_label(scr, g.panel.x + g.panel.w / 2, g.bar.y - px * 10, px * 5, line, C_TEXT);
		int pc = u.state == UPD_DOWNLOADING ? u.percent : 100;
		ui_fill(scr, g.bar, C_ROW);
		ui_fill(scr, (SDL_Rect) { g.bar.x, g.bar.y, g.bar.w * pc / 100, g.bar.h }, C_SEL);
		if (u.state == UPD_DOWNLOADING) {
			snprintf(line, sizeof(line), "%d%%", pc);
			ui_font_text(scr, TF_BODY, g.panel.x + g.panel.w / 2, g.bar.y + px * 12, px * 4, line, C_DIM, 0);
		}
		break;
	}
	default: {
		snprintf(line, sizeof(line), tr("This is GBA DS v%s."), GBADS_VERSION);
		if (u.state == UPD_CHECKING) snprintf(line + strlen(line), sizeof(line) - strlen(line), tr(" Checking for a new version..."));
		else if (u.state == UPD_LATEST) snprintf(line + strlen(line), sizeof(line) - strlen(line), tr(" It's the newest version."));
		y = draw_wrapped(scr, tx, y, tw, px, line, C_TEXT);
		if (u.state == UPD_ERROR) y = draw_wrapped(scr, tx, y + px * 3, tw, px, u.error, C_GOLD);
		if (u.lastCheck > 0) {
			time_t t = (time_t) u.lastCheck;
			struct tm lt;
			char date[40], clock[24];
			localtime_r(&t, &lt);
			ui_date(&lt, true, date, sizeof(date));
			ui_clock(&lt, clock, sizeof(clock));
			snprintf(line, sizeof(line), tr("Last checked %s, %s."), date, clock);
			y = draw_wrapped(scr, tx, y + px * 3, tw, px, line, C_DIM);
		}
		draw_wrapped(scr, tx, y + px * 3, tw, px,
		             "With automatic checks on, GBA DS looks for a new version once a day when the game list "
		             "opens, and asks before downloading anything. Updates come from github.com/kyannon/gba-ds.",
		             C_DIM);
	}
	}
	ui_clip(scr, NULL);
}

/* One step of the Updates panel; false once it's closed. */
static bool updates_input(int ls) {
	UpdateInfo u;
	update_info(&u);
	int ids[4];
	int nb = update_buttons(&u, ids);
	if (updatesSel >= nb) updatesSel = nb ? nb - 1 : 0;
	int act = -1;
	if (nb) {
		if (btn_pressed(B_DOWN)) updatesSel = (updatesSel + 1) % nb;
		if (btn_pressed(B_UP)) updatesSel = (updatesSel + nb - 1) % nb;
		if (btn_pressed(B_A) || btn_pressed(B_START)) act = ids[updatesSel];
	}
	if (btn_pressed(B_B) || home_released()) {
		act = u.state == UPD_DOWNLOADING ? UB_CANCEL : u.state == UPD_AVAILABLE ? UB_LATER
		    : u.state == UPD_INSTALLING ? -1
#ifndef __ANDROID__
		    : u.state == UPD_DONE ? -1
#endif
		    : UB_BACK;
	}
	Pointer p;
	while (ui_next_pointer(&p)) {
		if (p.screen != ls || p.kind != 1) continue;
		UpdatesGeom g = updates_geom(ls, nb);
		SDL_Point pt = { p.x, p.y };
		for (int i = 0; i < nb; ++i) {
			if (SDL_PointInRect(&pt, &g.btn[i])) updatesSel = i, act = ids[i];
		}
	}
	switch (act) {
	case UB_CHECK: update_check_now(); updatesSel = 0; break;
	case UB_AUTO: update_set_auto(!u.autoOn); break;
	case UB_UPDATE: update_install(); updatesSel = 0; break;
	case UB_SKIP: update_skip(); return false;
	case UB_CANCEL: update_cancel(); updatesSel = 0; break;
	case UB_LATER:
	case UB_BACK: return false;
	default: break;
	}
	return true;
}
#endif

/* "Preparing games" over a dimmed screen, with a progress bar. */
/* Starting a game whose logo isn't ready yet: only its own is made first
 * (another game's under way is called off, logo_yield), the rest wait until
 * the game list is back. */
static void draw_wait(int scr, const char* name) {
	SDL_Rect r = screens[scr].rect;
	float px = ui_px(scr);
	ui_dim(scr, 235);
	int cy = r.h / 2;
	ui_label(scr, r.w / 2, cy - px * 14, px * 6, "Preparing the game...", C_TEXT);
	char line[200];
	ui_fit_text(line, sizeof(line), TF_BODY, px * 4, name, r.w - px * 16);
	ui_font_text(scr, TF_BODY, r.w / 2, cy + px * 2, px * 4, line, C_DIM, 0);
	ui_font_text(scr, TF_BODY, r.w / 2, cy + px * 14, px * 4, "Only shows the first time you play. B goes back.", C_DIM, 0);
}

/* The logos (and map borders) still to make, in the order they'll be seen:
 * the selected game's first, then the others on screen, top to bottom */
static void prioritise(int scr, int sel, int scroll) {
	ListGeom g = list_geom(scr);
	SDL_Rect r = screens[scr].rect;
	for (int i = nGames - 1; i >= 0; --i) {
		SDL_Rect t = tile_rect(&g, i, scroll);
		if (i != sel && t.y + t.h > g.headerH && t.y < r.h) logo_front(games[i].code, false);
	}
	if (sel >= 0 && sel < nGames) logo_front(games[sel].code, false);
}

static int clamp_scroll(int scr, int scroll) {
	ListGeom g = list_geom(scr);
	int rows = (nGames + g.cols - 1) / g.cols;
	int max = g.m * 2 + g.barH + rows * g.rowH - g.gap - g.listH;
	if (max < 0) max = 0;
	return scroll < 0 ? 0 : scroll > max ? max : scroll;
}

static int keep_visible(int scr, int sel, int scroll) {
	ListGeom g = list_geom(scr);
	int tileTop = g.barH + (sel / g.cols) * g.rowH;
	int top = sel < g.cols ? 0 : tileTop; /* (the first row brings the sort bar back into view) */
	if (top < scroll) scroll = top;
	if (tileTop + g.tileH + g.m * 2 > scroll + g.listH) scroll = tileTop + g.tileH + g.m * 2 - g.listH;
	return clamp_scroll(scr, scroll);
}

/* ---- the first-run language question (issue #92) ----
 * A first install runs first-time setup (library_setup, GEN-18) before the game
 * list (or, launched straight into a game, before the first pause menu); its
 * first step is the language: a system can report a language its player
 * doesn't read (the RG DS Plus's stock OS says Chinese).
 * Which builds ask (the owner's rule, Nov 25, 2026): releases (a version
 * without -dev, the APK included) and builds made with GBADS_LANG_ASK=1 (the
 * main session's final dev build); never other test builds, nor the web
 * build (the web player and State Saver keep no settings for a visitor who
 * doesn't allow storage, so they'd ask every time). GBADS_LANG_ASK=1 in the
 * environment turns it on for a test (regress.py's cases). */
bool library_language_ask_built(void) {
#if defined(__wasi__)
	return false;
#else
	const char* env = getenv("GBADS_LANG_ASK");
	if (env && env[0]) return env[0] == '1';
#ifdef GBADS_LANG_ASK
	return GBADS_LANG_ASK != 0;
#else
	return !strstr(GBADS_VERSION, "-dev");
#endif
#endif
}

#define LA_MAX 24

/* First-time setup (GEN-18; issue #112's boards 01-08, and bug reports): seven steps, every
 * choice an ordinary all-games setting, written as Next leaves its step; then, with setup
 * done, three pages of reminders (the quick bar, per-game settings, bug reports). */
#define SU_SETTLE_MS 250
#define SU_SETTLE_FRAMES 6
enum { SU_GAMES = 6, SU_SETUP, SU_R_BAR = SU_SETUP, SU_R_LIST, SU_R_BUG, SU_STEPS };
enum { SU_ITEM_CHOICE, SU_ITEM_BACK, SU_ITEM_NEXT, SU_ITEM_FOLDER, SU_ITEM_SYSTEM }; /* (the last two: step 7's, value a SYS_*) */
enum { SU_PLAY_BUTTONS, SU_PLAY_PAD, SU_PLAY_TOUCH };
#define SU_ITEMS (LA_MAX + 4)

typedef struct {
	SDL_Rect r;
	int kind, group, value;
} SuItem;

typedef struct {
	Config* cfg;
	bool firstRun;
	int step;
	/* the languages (step 1): 0 Automatic, then English and the catalogues */
	int nLang;
	const char* code[LA_MAX];
	int lang[LA_MAX];         /* index into i18nLangs (-1: Automatic, English) */
	int langStart;
	/* each step's choice per group (-1: none of them, the settings left as they are) */
	int choice[SU_STEPS][3];
	bool offered[3];          /* step 2: buttons, controller, on-screen controls */
	char padName[64];         /* step 2: an external controller's name, when one is connected */
	SuItem items[SU_ITEMS];
	int nItems, sel;
	/* step 3's picture, made again when its choices change */
	SDL_Texture* scrTex[2][2];
	int scrW[2], scrH[2], scrKey;
	SDL_Rect topHit[2];       /* the other screen's Dark / Light and colour buttons, for taps */
	/* the pictures drawn by the game's code (the quick bar, the turn button) and step 4's preview */
	SDL_Texture *barTex[2], *turnTex[2], *lookTex[2], *frameTex[2];
	int barW, barH, turnW, turnH, lookW, lookH, frameW, frameH, lookKey;
	SDL_Rect lookPic;
	bool lookBase;
	/* steps 2 and 6: the drawn device and, over its screen's words, the fingers; step 5's example pages */
	SDL_Texture *artTex[2][2], *pageTex[4][2];
	int artW, artH, pageW, pageH;
	Uint32 artKey;
	Uint32 openedAt;          /* when the step opened (step 5's pages turn from then) */
	/* step 7 (GEN-41): each system's folder as chosen here ("": the default), kept with Next; what it holds */
	char dir[SYS_COUNT][1024];
	bool on[SYS_COUNT], dirChanged[SYS_COUNT], dirThere[SYS_COUNT];
	char dirShown[SYS_COUNT][SYS_DIRS_MAX];
	int nSup[SYS_COUNT], nAll[SYS_COUNT];
	bool counted;
	int picking;              /* Android: the system its folder picker is up for, or -1 */
	char dirNote[320];        /* why a folder wasn't taken */
	SDL_Rect onePic;          /* one display: where steps 2, 5 and 6 show that picture (no width: no room) */
} Setup;

/* the language a choice puts in use, as a code ("en" for Automatic on a system none of them matches) */
static const char* la_code_in_use(const Setup* a, int i) {
	if (i != 0) return a->code[i];
	int s = i18n_system_index();
	return s >= 0 ? i18nLangs[s].code : "en";
}

/* "Language" in every language, a line at a time across the screen; the one in use brighter */
static int la_words(int scr, int y, int cap, int maxW, bool draw) {
	const char* words[LA_MAX];
	int nw = 0;
	words[nw++] = "Language";
	for (int i = 0; i < i18nLangCount && nw < LA_MAX; ++i) {
		if (i18nLangs[i].status == I18N_TEST) continue;
		const char* w = i18n_tr_in(i18nLangs[i].code, "Language");
		bool dup = false;
		for (int k = 0; k < nw; ++k) dup |= !strcmp(words[k], w);
		if (!dup) words[nw++] = w;
	}
	SDL_Rect r = screens[scr].rect;
	int px = (int) ui_px(scr), gap = px * 6, lineH = cap * 2;
	const char* here = tr("Language");
	int k = 0;
	while (k < nw) {
		int end = k, lw = 0;
		while (end < nw) {
			int w = ui_font_width_as_is(TF_BOLD, cap, words[end]) + (end > k ? gap : 0);
			if (end > k && lw + w > maxW) break;
			lw += w, ++end;
		}
		if (draw) {
			int x = r.w / 2 - lw / 2;
			for (int j = k; j < end; ++j) {
				bool on = !strcmp(words[j], here);
				ui_font_text_as_is(scr, TF_BOLD, x, y + lineH / 2, cap, words[j], on ? C_TEXT : C_DIM, -1);
				x += ui_font_width_as_is(TF_BOLD, cap, words[j]) + gap;
			}
		}
		y += lineH, k = end;
	}
	return y;
}

/* text broken into lines no wider than maxW, each centred on cx; returns the y under the last */
/* setup's unit: whole pixels a unit elsewhere; on the New 3DS 2 (HW-18: 1 pixel a unit, its 240 / 192, gave it
 * 4-pixel text and small buttons in the middle of empty space; its layouts fit 120 units' height) */
static float su_px(int scr) {
	if (ui_ctr_menus()) {
		/* (the top screen, 400 x 240, carries the logo and the step's words: 1.6) */
		if (scr != ui_touch_screen()) return 1.6f;
		const char* e = getenv("GBADS_SU_PX");
		return e ? (float) atof(e) : 2.0f;
	}
	return (float) (int) ui_px(scr);
}

static int su_wrap_centred(int scr, int font, int cx, int y, int maxW, int cap, const char* text, SDL_Color c, bool draw) {
	char line[400], word[200];
	const char* p = text;
	int lineH = cap * 9 / 5;
	line[0] = 0;
	while (*p) {
		bool space = *p == ' ';
		while (*p == ' ') ++p;
		if (!*p) break;
		/* (a word, or one character where the language has no spaces) */
		int n = SDL_min(ui_text_piece(p), (int) sizeof(word) - 1);
		snprintf(word, sizeof(word), "%.*s", n, p);
		p += n;
		char tryLine[600];
		snprintf(tryLine, sizeof(tryLine), "%s%s%s", line, line[0] && space ? " " : "", word);
		if (line[0] && ui_font_width_as_is(font, cap, tryLine) > maxW) {
			if (draw) ui_font_text_as_is(scr, font, cx, y + lineH / 2, cap, line, c, 0);
			y += lineH;
			snprintf(line, sizeof(line), "%s", word);
		} else {
			snprintf(line, sizeof(line), "%s", tryLine);
		}
	}
	if (line[0]) {
		if (draw) ui_font_text_as_is(scr, font, cx, y + lineH / 2, cap, line, c, 0);
		y += lineH;
	}
	return y;
}

/* "HOME + UP": a hotkey as two pills; returns the width (0: the action has no hotkey) */
static int su_hotkey(int scr, int x, int cy, int h, const Config* cfg, int action, bool draw) {
	int mod, btn[HK_COUNT];
	hotkeys_resolve(cfg, &mod, btn, false);
	if (mod < 0 || btn[action] < 0) return 0;
	const char *an = hotkeyBtnNames[mod], *bn = hotkeyBtnNames[btn[action]];
#ifdef __ANDROID__
	if (mod == B_HOME) an = "back";
#endif
	/* (the D-pad's directions in the interface's language; the other names are what's printed on the buttons) */
	static const char* const dirs[4][2] = { { "up", N_("Up") }, { "down", N_("Down") }, { "left", N_("Left") }, { "right", N_("Right") } };
	for (int i = 0; i < 4; ++i)
		if (!strcmp(bn, dirs[i][0])) bn = tr(dirs[i][1]);
	char a[32], b[32];
	ui_upper(an, a, sizeof(a));
	ui_upper(bn, b, sizeof(b));
	int x0 = x, cap = h * 2 / 5, plus = ui_font_width_as_is(TF_BOLD, cap, "+") + h / 2;
	if (draw) x += draw_pill_btn(scr, x, cy - h / 2, h, a);
	else x += ui_label_width(scr, cap, a) + h * 3 / 4;
	if (draw) ui_font_text_as_is(scr, TF_BOLD, x + plus / 2, cy, cap, "+", C_TEXT, 0);
	x += plus;
	if (draw) x += draw_pill_btn(scr, x, cy - h / 2, h, b);
	else x += ui_label_width(scr, cap, b) + h * 3 / 4;
	return x - x0;
}

/* a line of words then a hotkey, from x */
static void su_hint(int scr, int x, int cy, int cap, const Config* cfg, int action, const char* words) {
	float px = su_px(scr);
	if (!su_hotkey(scr, 0, cy, px * 7, cfg, action, false)) return;
	ui_font_text(scr, TF_BODY, x, cy, cap, words, C_DIM, -1);
	x += ui_font_width(TF_BODY, cap, words) + px * 2;
	su_hotkey(scr, x, cy, px * 7, cfg, action, true);
}

/* marks drawn straight on the backdrop (not text, which follows the theme by itself) */
static SDL_Color su_ink(void) {
	return ui_theme_light() ? (SDL_Color) { 22, 28, 80, 255 } : C_TEXT;
}

/* (the last reminder, under its title) */
static const char* const su_report_words = N_("Make a report as soon as you see the problem. It stays on your device until you send it.");

static const char* su_title(const Setup* s) {
	static const char* const t[SU_STEPS] = { N_("Choose your language"), N_("How do you play?"), N_("Your screens"),
		                                     N_("How should games look?"), N_("Second screen pages"), N_("How do you want to pause?"), N_("What games do you want to play?"),
		                                     N_("The quick bar"), N_("Per-game settings"), N_("Spotted a bug?") };
	return t[s->step];
}

/* the settings as they are, as each step's choices (-1: none of them) */
static void su_read(Setup* s) {
	const Config* c = s->cfg;
	s->choice[1][0] = s->offered[SU_PLAY_BUTTONS] ? SU_PLAY_BUTTONS : s->offered[SU_PLAY_TOUCH] ? SU_PLAY_TOUCH : SU_PLAY_PAD;
	s->choice[2][0] = c->overlayMode == OVM_OFF ? 0 : c->overlayMode == OVM_GENERATED ? 1 : -1;
	if (ui_one_display()) s->choice[2][1] = !strcmp(c->singleLayout, "off") ? 0 : !strcmp(c->singleLayout, "auto") ? 1 : -1;
	else s->choice[2][1] = !strcmp(c->screenPlace, "center") ? 0 : !strcmp(c->screenPlace, "no_gap") ? 1 : -1;
	/* (the game screen's size, owner Dec 25: Pixel perfect or Full width) */
	s->choice[2][2] = !strcmp(c->scale, "integer") ? 0 : !strcmp(c->scale, "fit") ? 1 : -1;
	bool ctr = ui_ctr_menus(), sharp = c->filter == FILTER_SHARP;
	bool noShader = ctr || c->shader == SH_OFF, grid = ctr || (c->shader == SH_GRID && c->lcdStrength == 25); /* (the 3DS: no shaders) */
	if (sharp && noShader && !c->colorCorrection && !c->ghosting) s->choice[3][0] = 0;
	else if (sharp && grid && c->colorCorrection && c->ghosting) s->choice[3][0] = 1;
	else if (c->filter == (ctr ? FILTER_SMOOTH : FILTER_XBR_LV2) && noShader && !c->colorCorrection && !c->ghosting) s->choice[3][0] = 2;
	else s->choice[3][0] = -1;
	s->choice[4][0] = turning_preset(c);
	s->choice[5][0] = c->menuHomeOnly ? 1 : 0;
	s->choice[SU_GAMES][0] = c->showAll ? 1 : 0;
	snprintf(s->dir[SYS_GBA], sizeof(s->dir[0]), "%s", library_folders_picked_only() ? c->romDir : c->gbaDir);
	snprintf(s->dir[SYS_GB], sizeof(s->dir[0]), "%s", c->gbDir);
	snprintf(s->dir[SYS_GBC], sizeof(s->dir[0]), "%s", c->gbcDir);
	for (int i = 0; i < SYS_COUNT; ++i) s->on[i] = system_on(c, i);
	s->picking = -1;
}

/* ---- step 7: the systems' folders (GEN-41) */
static void su_system_dirs(const Setup* s, int sys, char* out, size_t n) {
	const char* usual = s->cfg->romDefault;
	const char* gba = s->dir[SYS_GBA][0] || library_folders_picked_only() ? s->dir[SYS_GBA] : usual;
	system_dirs(s->dir[sys], gba, usual, sys, out, n);
}
/* a system's folder looked in: is it there, how many games it holds */
static void su_count(Setup* s, int sys) {
	char dirs[SYS_DIRS_MAX];
	su_system_dirs(s, sys, dirs, sizeof(dirs));
	s->dirThere[sys] = dirs_there(dirs, s->dirShown[sys], sizeof(s->dirShown[0]));
	s->nSup[sys] = s->nAll[sys] = 0;
	if (s->dirThere[sys]) count_system(s->cfg, dirs, sys, &s->nSup[sys], &s->nAll[sys]);
}
static void su_dir_taken(Setup* s, int sys, const char* path) {
	const char* no = path[0] ? dir_refused(path) : NULL;
	if (no) {
		snprintf(s->dirNote, sizeof(s->dirNote), "%s", tr(no));
		return;
	}
	snprintf(s->dir[sys], sizeof(s->dir[0]), "%s", path);
	s->dirChanged[sys] = true;
	if (path[0]) s->on[sys] = true;
	su_count(s, sys);
	/* (the Game Boy folders' default place is beside the GBA one) */
	for (int i = SYS_GB; sys == SYS_GBA && i < SYS_COUNT; ++i)
		if (!s->dir[i][0]) su_count(s, i);
}
static void su_draw_top(Setup* s, int scr);
static void su_pick_backdrop(void* arg) {
	if (nScreens > 1) su_draw_top(arg, ui_other_screen());
}
static void su_dir_pick(Setup* s, int sys) {
	s->dirNote[0] = 0;
#ifdef __ANDROID__
	if (s->picking >= 0) return;
	if (android_pick_folder()) s->picking = sys;
	else snprintf(s->dirNote, sizeof(s->dirNote), "%s", tr("Couldn't open the file picker."));
#else
	char path[1024];
	ui_set_backdrop(su_pick_backdrop, s);
	FolderPick p = dir_pick(sys, s->dirShown[sys], s->dirShown[SYS_GBA], s->dir[sys][0] && !library_folders_picked_only(), path, sizeof(path));
	ui_set_backdrop(NULL, NULL);
	if (p != FOLDER_CANCEL) su_dir_taken(s, sys, p == FOLDER_CHOSEN ? path : "");
#endif
}
/* Android's picker's answer, once it comes */
static void su_dir_poll(Setup* s) {
#ifdef __ANDROID__
	if (s->picking < 0) return;
	char path[1024];
	int st = android_take_picked_folder(path, sizeof(path));
	if (!st) return;
	int sys = s->picking;
	s->picking = -1;
	if (st > 0) su_dir_taken(s, sys, path);
	else snprintf(s->dirNote, sizeof(s->dirNote), "%s", tr("No folder chosen."));
#else
	(void) s;
#endif
}

static void su_set(Config* cfg, const char* key, const char* val) {
	const Setting* st = config_setting(key);
	char before[2][2][24], after[2][2][24];
	memset(before, 0, sizeof(before)), memset(after, 0, sizeof(after));
	int nb = st ? config_setting_lines(cfg, st, before) : 0;
	if (!st || !config_set(cfg, key, val)) {
		fprintf(stderr, "setup: %s = %s not taken\n", key, val);
		return;
	}
	int na = config_setting_lines(cfg, st, after);
	if (na == nb && !memcmp(before, after, sizeof(before))) return; /* (as it was: nothing written, so a default stays a default) */
	setting_changed(cfg, st);
	fprintf(stderr, "setup: %s = %s\n", key, val);
}

/* the step's choices, written (Next) */
static void su_write(Setup* s) {
	Config* c = s->cfg;
	int v = s->choice[s->step][0], w = s->choice[s->step][1], z = s->choice[s->step][2];
	switch (s->step) {
	case 1:
		if (v == SU_PLAY_BUTTONS) su_set(c, "left_stick_dpad", "1");
		s->choice[5][0] = v == SU_PLAY_PAD ? 1 : 0; /* (what step 6 starts on) */
		break;
	case 2:
		if (v >= 0) su_set(c, "overlays", v ? "generated" : "off");
		if (w >= 0 && ui_one_display()) su_set(c, "single_layout", w ? "auto" : "off");
		else if (w >= 0) su_set(c, "screen_placement", w ? "no_gap" : "center");
		if (z >= 0) su_set(c, "scale", z ? "fit" : "integer");
		break;
	case 3:
		if (v < 0) break;
		/* (the size is Your screens' now: owner Dec 25) */
		su_set(c, "smooth", v == 2 ? (ui_ctr_menus() ? "1" : "xbr-lv2") : "0"); /* (the 3DS has no xBR: HW-18) */
		if (!ui_ctr_menus()) { /* (nor shaders) */
			su_set(c, "shader", v == 1 ? "grid" : "off");
			if (v == 1) su_set(c, "lcd_strength", "25");
		}
		su_set(c, "color_correction", v == 1 ? "1" : "0");
		su_set(c, "lcd_ghosting", v == 1 ? "1" : "0");
		break;
	case 4:
		if (v < 0) break;
		su_set(c, "toggle", v == 1 ? "1" : "0");
		su_set(c, "auto_rotate", v == 0 ? "1" : "0");
		break;
	case 5:
		if (s->offered[SU_PLAY_BUTTONS] || s->offered[SU_PLAY_PAD]) su_set(c, "pause_menu", v == 1 ? "home" : "tap");
		break;
	case SU_GAMES:
		for (int i = 0; i < SYS_COUNT; ++i) {
			if (s->dirChanged[i]) dir_set(c, i, s->dir[i]);
			s->dirChanged[i] = false;
			if (i != SYS_GBA) su_set(c, sysScanKey[i], s->on[i] ? "1" : "0");
		}
		su_set(c, "show_all", v == 1 ? "1" : "0");
		break;
	}
}

/* the bottom of the touch screen: Back (Skip setup) and Next (Done) */
static void su_buttons(Setup* s, int scr) {
	SDL_Rect r = screens[scr].rect;
	float px = su_px(scr), h = px * 14, w = px * 40, m = px * 6;
	int y = r.h - m - h;
	/* (setup is done as the reminders start: nothing to go back to) */
	if (s->step != SU_SETUP) s->items[s->nItems++] = (SuItem) { { r.w - m - w * 2 - px * 3, y, w, h }, SU_ITEM_BACK, -1, 0 };
	s->items[s->nItems++] = (SuItem) { { r.w - m - w, y, w, h }, SU_ITEM_NEXT, -1, 0 };
}

/* the choices' keys, laid out for the step */
/* step 5's two sentences: what the pages are (the other screen, or one display's top), how they turn (under the keys) */
static const char* const su_pages_what = N_("Some games show pages on the second screen, like a map and your party, or each party member in turn.");
static const char* const su_pages_how = N_("You can turn pages yourself, with an on-screen button or a hotkey, or let GBA DS turn them for you.");
static int su_pages_cap(int scr) {
	return ui_ctr_menus() ? 12 : su_px(scr) * 11 / 2;
}
static int su_pages_words(int scr, int y, const char* text, bool draw) {
	SDL_Rect r = screens[scr].rect;
	float px = su_px(scr);
	int maxW = SDL_min(r.w - px * 16, (int) (px * 210));
	return su_wrap_centred(scr, TF_BODY, r.w / 2, y, maxW, su_pages_cap(scr), tr(text), C_DIM, draw);
}

static void su_layout(Setup* s, int scr, bool oneScreen) {
	SDL_Rect r = screens[scr].rect;
	float px = su_px(scr), m = px * 6, gap = px * 3;
	int top = px * 18 + (oneScreen ? px * 14 : 0), bottom = r.h - m - px * 14 - px * 6;
	int w = r.w - m * 2;
	if (s->step == 4) {
		if (oneScreen) top = su_pages_words(scr, px * 30, su_pages_what, false) + px * 4;
		bottom -= su_pages_words(scr, 0, su_pages_how, false) + px;
	} else if (s->step == 5 && oneScreen) {
		bottom -= px * 9; /* (the line under the keys) */
	}
	s->nItems = 0;
	s->onePic = (SDL_Rect) { 0, 0, 0, 0 };
	if (oneScreen && (s->step == 1 || s->step == 4 || s->step == 5)) {
		/* the other screen's picture over shorter keys, where there's room for it */
		int keys = s->step == 4 ? px * 24 * 2 + gap : px * 24, room = bottom - top - keys - px * 6;
		if (s->step != 4) room += px * 13; /* (the question is in the picture: no title over it) */
		if (room >= px * 40) {
			if (s->step != 4) top -= px * 13;
			s->onePic = (SDL_Rect) { m, top, w, SDL_min(room, w * 3 / 4) };
			top += s->onePic.h + px * 6;
		}
	}
	switch (s->step) {
	case 0: {
		int rows = 1 + (s->nLang - 1 + 1) / 2;
		int h = SDL_min(px * 19, (bottom - top) / rows - gap), half = (w - gap) / 2;
		s->items[s->nItems++] = (SuItem) { { m, top, w, h }, SU_ITEM_CHOICE, 0, 0 };
		for (int i = 1; i < s->nLang; ++i) {
			int row = 1 + (i - 1) / 2, col = (i - 1) % 2;
			s->items[s->nItems++] = (SuItem) { { m + col * (half + gap), top + row * (h + gap), half, h }, SU_ITEM_CHOICE, 0, i };
		}
		break;
	}
	case 4: {
		int h = s->onePic.w ? px * 24 : SDL_min(px * 48, (bottom - top - gap) / 2);
		for (int i = 0; i < 2; ++i) s->items[s->nItems++] = (SuItem) { { m, top + i * (h + gap), w, h }, SU_ITEM_CHOICE, 0, i };
		break;
	}
	case 1: case 5: {
		int vals[3], n = 0;
		if (s->step == 1) {
			for (int i = 0; i < 3; ++i)
				if (s->offered[i]) vals[n++] = i;
		} else if (s->step == 5 && !(s->offered[SU_PLAY_BUTTONS] || s->offered[SU_PLAY_PAD])) {
			n = 0; /* (a touch screen: a card, no choice) */
		} else {
			vals[0] = 0, vals[1] = 1, n = 2;
		}
		int cw = n ? (w - gap * (n - 1)) / n : 0, ch = s->onePic.w ? px * 24 : SDL_min(bottom - top - px * 10, px * 90);
		for (int i = 0; i < n; ++i)
			s->items[s->nItems++] = (SuItem) { { m + i * (cw + gap), top, cw, ch }, SU_ITEM_CHOICE, 0, vals[i] };
		break;
	}
	case 2: {
		int h = px * 18, half = (w - gap) / 2, y = top + px * 8;
		s->items[s->nItems++] = (SuItem) { { m, y, half, h }, SU_ITEM_CHOICE, 0, 0 };
		s->items[s->nItems++] = (SuItem) { { m + half + gap, y, half, h }, SU_ITEM_CHOICE, 0, 1 };
		y += h + px * 16;
		if (!ui_ctr_menus()) { /* (HW-18: its screens are fixed, no placement) */
			s->items[s->nItems++] = (SuItem) { { m, y, half, h }, SU_ITEM_CHOICE, 1, 0 };
			s->items[s->nItems++] = (SuItem) { { m + half + gap, y, half, h }, SU_ITEM_CHOICE, 1, 1 };
			y += h + px * 16;
		}
		s->items[s->nItems++] = (SuItem) { { m, y, half, h }, SU_ITEM_CHOICE, 2, 0 };
		s->items[s->nItems++] = (SuItem) { { m + half + gap, y, half, h }, SU_ITEM_CHOICE, 2, 1 };
		break;
	}
	case 3: {
		int h = SDL_min(px * 20, (bottom - top - px * 12) / 3 - gap);
		for (int i = 0; i < 3; ++i) s->items[s->nItems++] = (SuItem) { { m, top + i * (h + gap), w, h }, SU_ITEM_CHOICE, 0, i };
		break;
	}
	case SU_GAMES: {
		/* a folder key per system, the Game Boy ones with a switch beside it; then which games are listed */
		bool slim = r.w < px * 170; /* (a phone held upright: three lines in a key, the pair one over the other) */
		int h = SDL_min(px * (slim ? 34 : 25), (bottom - top - px * (slim ? 59 : 40)) / 3 - gap), y = top, sw = px * 30, half = slim ? w : (w - gap) / 2;
		for (int i = 0; i < SYS_COUNT; ++i, y += h + gap) {
			s->items[s->nItems++] = (SuItem) { { m, y, i == SYS_GBA ? w : w - sw - gap, h }, SU_ITEM_FOLDER, -1, i };
			if (i != SYS_GBA) s->items[s->nItems++] = (SuItem) { { m + w - sw, y, sw, h }, SU_ITEM_SYSTEM, -1, i };
		}
		y += px * 9;
		for (int i = 0; i < 2; ++i) s->items[s->nItems++] = (SuItem) { { slim ? m : m + i * (half + gap), slim ? y + i * (int) (px * 19) : y, half, (int) (px * 16) }, SU_ITEM_CHOICE, 0, i };
		break;
	}
	}
	su_buttons(s, scr);
	if (s->sel >= s->nItems) s->sel = s->nItems - 1;
}

/* the item nearest in a direction (dx, dy), by the keys' centres */
static void su_move(Setup* s, int dx, int dy) {
	SDL_Rect a = s->items[s->sel].r;
	int ax = a.x + a.w / 2, ay = a.y + a.h / 2, best = -1;
	long bestD = 0;
	for (int i = 0; i < s->nItems; ++i) {
		if (i == s->sel) continue;
		SDL_Rect b = s->items[i].r;
		int bx = b.x + b.w / 2, by = b.y + b.h / 2;
		int along = dx ? (bx - ax) * dx : (by - ay) * dy;
		int across = dx ? abs(by - ay) : abs(bx - ax);
		/* (in that direction: past this key's edge that way, or overlapping it across) */
		bool ahead = dx ? (dx > 0 ? b.x >= a.x + a.w - 1 : b.x + b.w <= a.x + 1) : (dy > 0 ? b.y >= a.y + a.h - 1 : b.y + b.h <= a.y + 1);
		if (!ahead || along <= 0) continue;
		long d = (long) along + (long) across * 3;
		if (dy && s->step == SU_GAMES) d = (long) along * 1000 + across; /* (its rows' keys differ in width: the next row, never past it) */
		if (best < 0 || d < bestD || (d == bestD && b.x < s->items[best].r.x)) best = i, bestD = d; /* (a tie: the left one) */
	}
	if (best >= 0) s->sel = best;
}

/* the item that shows the step's choice (or Next), for the focus as a step opens */
static int su_first(const Setup* s) {
	if (s->step == SU_GAMES && !s->dirThere[SYS_GBA]) return 0; /* (the GBA folder, to be chosen) */
	bool byChoice = s->step != SU_GAMES; /* (step 7: Next, everything already as found) */
	for (int i = 0; byChoice && i < s->nItems; ++i) {
		const SuItem* it = &s->items[i];
		if (it->kind == SU_ITEM_CHOICE && it->group == 0 && it->value == s->choice[s->step][0]) return i;
	}
	for (int i = 0; i < s->nItems; ++i)
		if (s->items[i].kind == SU_ITEM_NEXT) return i;
	return 0;
}

static const char* su_choice_name(const Setup* s, int group, int value, const char** note) {
	*note = NULL;
	switch (s->step) {
	case 1:
		if (value == SU_PLAY_BUTTONS) return *note = ui_device_name() ? ui_device_name() : N_("Found on this device"), N_("Buttons on this device");
		if (value == SU_PLAY_PAD) return *note = s->padName[0] ? s->padName : N_("via USB or Bluetooth"), N_("External controller");
		return N_("On-screen controls");
	case 2:
		if (group == 0) return value ? N_("GBA DS bezel") : N_("No frame");
		if (group == 2) return value ? N_("Fit to screen") : N_("Pixel perfect");
		if (ui_one_display()) return value ? N_("Both screens") : N_("Game only");
		return value ? N_("Close to the hinge") : N_("Centered");
	case 3:
		if (value == 1) *note = ui_ctr_menus() ? N_("GBA colors and a little blur") : N_("LCD grid, GBA colors and a little blur");
		return value == 0 ? N_("Crisp pixels") : value == 1 ? N_("Like a GBA screen") : N_("Smooth");
	case 4: return value ? N_("Let me turn them") : N_("Turn on their own");
	case 5: return value ? N_("HOME only") : N_("Tap or HOME");
	case SU_GAMES: return value ? N_("All games") : N_("Supported games only");
	}
	return "";
}

/* ---- First-time setup's pictures (issue #112, the owner's notes of Dec 16) */

/* pixel-art icons, one cell per character ('X' ink, '.' none), drawn centred on cx, cy at cell pixels a cell */
static const char* const suIconHandheld[] = {
	"..XXXXXXXXXXXX..",
	"..X..........X..",
	"..X.XXXXXXXX.X..",
	"..X.XXXXXXXX.X..",
	"..X.XXXXXXXX.X..",
	"..X..........X..",
	"..XXXXXXXXXXXX..",
	"..X..........X..",
	"..X.XXXXXXXX.X..",
	"..X.XXXXXXXX.X..",
	"XXX.XXXXXXXX.XXX",
	"X.X..........X.X",
	"XXXXXXXXXXXXXXXX",
	NULL,
};
static const char* const suIconPad[] = {
	"...XXX....XXX...",
	"..XXXXXXXXXXXX..",
	".XXXXXXXXXXXXXX.",
	"XXX.XXXXXXX.XXXX",
	"XX...XXXXX.X.XXX",
	"XXX.XXXXXXX.XXXX",
	"XXXXXXXXXXXXXXXX",
	"XXXXX......XXXXX",
	"XXXX........XXXX",
	".XX..........XX.",
	NULL,
};
static const char* const suIconFinger[] = {
	"....XX......",
	"...X..X.....",
	"...X..X.....",
	"...X..XXX...",
	"...X..X..XX.",
	"XX.X..X..X.X",
	"X.XX.......X",
	"X..X.......X",
	".X.........X",
	"..X........X",
	"...X......X.",
	"....X.....X.",
	"....XXXXXXX.",
	NULL,
};
static void su_pix_icon(int scr, const char* const* art, int cx, int cy, int cell, SDL_Color c) {
	int rows = 0, cols = 0;
	while (art[rows]) cols = SDL_max(cols, (int) strlen(art[rows])), ++rows;
	ui_art(scr, art, cx - cols * cell / 2, cy - rows * cell / 2, cell, c);
}

/* the pixel map of the mock-ups: a field of tiles in greens, water and sand (not any game's graphics), cols x rows */
static void su_mosaic(int scr, SDL_Rect a, int cols, int rows) {
	static const SDL_Color pal[] = { { 92, 168, 76, 255 }, { 72, 140, 64, 255 }, { 118, 184, 92, 255 }, { 70, 128, 200, 255 },
		                             { 200, 176, 96, 255 }, { 140, 150, 80, 255 } };
	uint32_t seed = 0x9E3779B9u;
	for (int y = 0; y < rows; ++y)
		for (int x = 0; x < cols; ++x) {
			seed = seed * 1664525u + 1013904223u;
			int pick = (seed >> 24) % 9;
			/* a lake in the middle, otherwise mostly grass */
			int dx = x - cols / 2, dy = y - rows / 2;
			int c = dx * dx * 2 + dy * dy * 4 < cols * 2 ? 3 : pick < 4 ? pick % 3 : pick < 6 ? 5 : pick == 6 ? 4 : pick % 3;
			SDL_Rect t = { a.x + a.w * x / cols, a.y + a.h * y / rows, a.w * (x + 1) / cols - a.w * x / cols, a.h * (y + 1) / rows - a.h * y / rows };
			ui_fill(scr, t, pal[c]);
		}
}

/* a canvas of the game's code (240 wide, ABGR) as textures */
static void su_canvas_tex(uint32_t* px, int w, int h, SDL_Texture* out[2], int* tw, int* th) {
	SDL_Surface* sf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
	if (!sf) return;
	for (int y = 0; y < h; ++y) memcpy((uint8_t*) sf->pixels + y * sf->pitch, px + y * 240, (size_t) w * 4);
	ui_load_surface(sf, out, tw, th, false);
}

/* step 4's picture: GBA DS's logo and the step's title on step 3's sky and ground, 240 x 160, in the look
 * chosen (0 crisp, 1 like a GBA screen, 2 smooth), at k pixels a pixel for the GBA's grid */
static uint32_t suLookPx[240 * 160];
static void su_look_base(Config* cfg) {
	(void) cfg;
	for (int y = 0; y < 160; ++y)
		for (int x = 0; x < 240; ++x) suLookPx[y * 240 + x] = y < 112 ? 0xFFF0B068u : 0xFF48A860u; /* (ABGR: sky, grass) */
	SDL_Surface* logo = ui_brand_surface(BRAND_LOGO);
	if (logo) {
		SDL_Surface* l = SDL_ConvertSurfaceFormat(logo, SDL_PIXELFORMAT_ABGR8888, 0);
		SDL_FreeSurface(logo);
		if (l) {
			int lw = 176, lh = l->h * lw / SDL_max(1, l->w), x0 = (240 - lw) / 2, y0 = 22;
			for (int y = 0; y < lh; ++y)
				for (int x = 0; x < lw; ++x) {
					/* (nearest, then over the sky by its alpha) */
					uint32_t p = ((uint32_t*) ((uint8_t*) l->pixels + (y * l->h / lh) * l->pitch))[x * l->w / lw];
					uint32_t a = p >> 24, *d = &suLookPx[(y0 + y) * 240 + x0 + x];
					if (!a) continue;
					uint32_t r = ((p & 0xFF) * a + (*d & 0xFF) * (255 - a)) / 255, g = (((p >> 8) & 0xFF) * a + ((*d >> 8) & 0xFF) * (255 - a)) / 255,
					         b = (((p >> 16) & 0xFF) * a + ((*d >> 16) & 0xFF) * (255 - a)) / 255;
					*d = 0xFF000000u | b << 16 | g << 8 | r;
				}
			SDL_FreeSurface(l);
		}
	}
	game_preview_text(suLookPx, 121, 91, true, N_("How should games look?"), (SDL_Color) { 20, 40, 90, 255 });
	game_preview_text(suLookPx, 120, 90, true, N_("How should games look?"), (SDL_Color) { 255, 255, 255, 255 });
}
/* the GBA screen's look: the grid's lines at 25% (lcd_strength 25), its colours a little darker and duller */
static SDL_Surface* su_look_gba(int k) {
	SDL_Surface* sf = SDL_CreateRGBSurfaceWithFormat(0, 240 * k, 160 * k, 32, SDL_PIXELFORMAT_ABGR8888);
	if (!sf) return NULL;
	for (int y = 0; y < 160 * k; ++y) {
		uint32_t* row = (uint32_t*) ((uint8_t*) sf->pixels + y * sf->pitch);
		for (int x = 0; x < 240 * k; ++x) {
			uint32_t p = suLookPx[(y / k) * 240 + x / k];
			int r = p & 0xFF, g = (p >> 8) & 0xFF, b = (p >> 16) & 0xFF;
			/* (colour correction, roughly: a GBA's screen mixed its colours and was darker) */
			int l = (r * 3 + g * 6 + b) / 10;
			r = (r * 7 + l * 3) / 10 * 88 / 100, g = (g * 7 + l * 3) / 10 * 88 / 100, b = (b * 7 + l * 3) / 10 * 88 / 100;
			if (k > 1 && !ui_ctr_menus() && (x % k == k - 1 || y % k == k - 1)) r = r * 3 / 4, g = g * 3 / 4, b = b * 3 / 4; /* (the 3DS: no grid, HW-18) */
			row[x] = 0xFF000000u | (uint32_t) b << 16 | (uint32_t) g << 8 | (uint32_t) r;
		}
	}
	return sf;
}
static void su_look_picture(Setup* s, int scr, SDL_Rect box) {
	int look = s->choice[3][0] < 0 ? 0 : s->choice[3][0], frame = s->choice[2][0] == 1;
	/* the game's screen, its shape, as large as the box takes */
	int gs = ui_one_display() ? scr : (s->cfg->swap ? 1 : 0);
	float k = SDL_min((float) box.w / screens[gs].rect.w, (float) box.h / screens[gs].rect.h);
	int w = (int) (screens[gs].rect.w * k), h = (int) (screens[gs].rect.h * k);
	int full = s->choice[2][2] == 1;
	int key = 1 + look + frame * 4 + full * 8 + w * 16;
	if (key != s->lookKey) {
		ui_free_image(s->lookTex), ui_free_image(s->frameTex);
		if (!s->lookBase) su_look_base(s->cfg), s->lookBase = true;
		int pk = SDL_max(1, (w * 9 / 10) / 240);
		int pw = look == 2 || pk < 2 ? w * 9 / 10 : 240 * pk, ph = pw * 2 / 3;
		if (ph > h * 9 / 10) ph = h * 9 / 10, pw = ph * 3 / 2;
		if (full) { /* (Full width, chosen on Your screens: the screen's width, or its height where that's less) */
			pw = w, ph = w * 2 / 3;
			if (ph > h) ph = h, pw = h * 3 / 2;
		}
		s->lookPic = (SDL_Rect) { (w - pw) / 2, (h - ph) / 2, pw, ph };
		SDL_Surface* fr = NULL;
		uint32_t inner = (uint32_t) strtoul(s->cfg->bezelInner, NULL, 16), outer = (uint32_t) strtoul(s->cfg->bezelOuter, NULL, 16);
		if (frame) fr = bezel_surface(w, h, s->lookPic, false, inner, outer, s->cfg->bezelLogo);
		if (fr) ui_load_surface(fr, s->frameTex, &s->frameW, &s->frameH, true);
		if (look == 1) {
			SDL_Surface* g = su_look_gba(SDL_max(2, SDL_min(pk, 6)));
			if (g) ui_load_surface(g, s->lookTex, &s->lookW, &s->lookH, true);
		} else {
			SDL_Surface* sf = SDL_CreateRGBSurfaceWithFormat(0, 240, 160, 32, SDL_PIXELFORMAT_ABGR8888);
			if (sf) {
				for (int y = 0; y < 160; ++y) memcpy((uint8_t*) sf->pixels + y * sf->pitch, suLookPx + y * 240, 240 * 4);
				ui_load_surface(sf, s->lookTex, &s->lookW, &s->lookH, look == 2);
			}
		}
		s->lookKey = key;
	}
	SDL_Rect a = { box.x + (box.w - w) / 2, box.y + (box.h - h) / 2, w, h };
	ui_fill_round(scr, (SDL_Rect) { a.x - 3, a.y - 3, a.w + 6, a.h + 6 }, (SDL_Color) { 40, 40, 48, 255 }, 6);
	if (s->frameTex[0] || s->frameTex[1]) ui_image(scr, s->frameTex, s->frameW, s->frameH, "stretch", &a);
	else ui_fill(scr, a, (SDL_Color) { 0, 0, 0, 255 });
	SDL_Rect p = { a.x + s->lookPic.x, a.y + s->lookPic.y, s->lookPic.w, s->lookPic.h };
	if (s->lookTex[0] || s->lookTex[1]) ui_image(scr, s->lookTex, s->lookW, s->lookH, "stretch", &p);
}

/* ---- steps 2 and 6: the device the player holds, drawn by hand (no artwork file): plain shapes with
 * smoothed edges, painted once into a surface for each choice, size, theme and menu colour. Places
 * are in the drawing's own units (SU_ART_W x SU_ART_H, u pixels each, from ox, oy). */
enum { SU_ART_W = 256, SU_ART_H = 170 };
enum { SU_ART_HANDHELD, SU_ART_MONITOR, SU_ART_TOUCH, SU_ART_PAUSE_TAP, SU_ART_PAUSE_HOME };
typedef struct {
	SDL_Surface* sf;
	float u, ox, oy;
} SuArt;

static SDL_Color su_mix(SDL_Color a, SDL_Color b, float t) {
	return (SDL_Color) { (Uint8) (a.r + (b.r - a.r) * t), (Uint8) (a.g + (b.g - a.g) * t), (Uint8) (a.b + (b.b - a.b) * t), a.a };
}

/* one pixel of a shape, over what is there, by how much of the pixel the shape covers */
static void su_art_dot(SuArt* a, int x, int y, SDL_Color c, float cover) {
	if (cover <= 0) return;
	Uint8* p = (Uint8*) a->sf->pixels + y * a->sf->pitch + x * 4; /* (RGBA32: bytes in that order) */
	float sa = c.a / 255.0f * SDL_min(cover, 1.0f), da = p[3] / 255.0f * (1 - sa), oa = sa + da;
	if (oa <= 0) return;
	p[0] = (Uint8) ((c.r * sa + p[0] * da) / oa + 0.5f);
	p[1] = (Uint8) ((c.g * sa + p[1] * da) / oa + 0.5f);
	p[2] = (Uint8) ((c.b * sa + p[2] * da) / oa + 0.5f);
	p[3] = (Uint8) (oa * 255 + 0.5f);
}

/* the pixels a shape's box (in pixels) can touch */
static SDL_Rect su_art_box(const SuArt* a, float x0, float y0, float x1, float y1) {
	int l = SDL_max(0, (int) floorf(x0) - 1), t = SDL_max(0, (int) floorf(y0) - 1);
	int r = SDL_min(a->sf->w, (int) ceilf(x1) + 1), b = SDL_min(a->sf->h, (int) ceilf(y1) + 1);
	return (SDL_Rect) { l, t, SDL_max(0, r - l), SDL_max(0, b - t) };
}

/* a rounded box, its top and bottom corners rounded by rt and rb, shaded from top to bottom */
static void su_art_round(SuArt* a, float x, float y, float w, float h, float rt, float rb, SDL_Color top, SDL_Color bottom) {
	float u = a->u, px = a->ox + x * u, py = a->oy + y * u, pw = w * u, ph = h * u, cx = px + pw / 2, cy = py + ph / 2;
	SDL_Rect b = su_art_box(a, px, py, px + pw, py + ph);
	for (int j = b.y; j < b.y + b.h; ++j) {
		float dy = j + 0.5f - cy, r = SDL_min((dy < 0 ? rt : rb) * u, SDL_min(pw, ph) / 2), qy = fabsf(dy) - ph / 2 + r;
		SDL_Color c = su_mix(top, bottom, SDL_clamp((j + 0.5f - py) / ph, 0.0f, 1.0f));
		for (int i = b.x; i < b.x + b.w; ++i) {
			float qx = fabsf(i + 0.5f - cx) - pw / 2 + r;
			float d = (qx > 0 && qy > 0 ? sqrtf(qx * qx + qy * qy) : SDL_max(qx, qy)) - r;
			su_art_dot(a, i, j, c, 0.5f - d);
		}
	}
}
static void su_art_disc(SuArt* a, float cx, float cy, float r, SDL_Color top, SDL_Color bottom) {
	su_art_round(a, cx - r, cy - r, r * 2, r * 2, r, r, top, bottom);
}
static void su_art_ring(SuArt* a, float cx, float cy, float r, float thick, SDL_Color c) {
	float u = a->u, x = a->ox + cx * u, y = a->oy + cy * u, e = (r + thick) * u;
	SDL_Rect b = su_art_box(a, x - e, y - e, x + e, y + e);
	for (int j = b.y; j < b.y + b.h; ++j)
		for (int i = b.x; i < b.x + b.w; ++i) {
			float dx = i + 0.5f - x, dy = j + 0.5f - y;
			su_art_dot(a, i, j, c, 0.5f - (fabsf(sqrtf(dx * dx + dy * dy) - r * u) - thick * u / 2));
		}
}

/* a line through n points, r thick to each side, with round ends */
static void su_art_line(SuArt* a, const float (*pt)[2], int n, float r, SDL_Color c) {
	float u = a->u, x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, p[32][2];
	n = SDL_min(n, 32);
	for (int k = 0; k < n; ++k) {
		p[k][0] = a->ox + pt[k][0] * u, p[k][1] = a->oy + pt[k][1] * u;
		x0 = SDL_min(x0, p[k][0]), x1 = SDL_max(x1, p[k][0]), y0 = SDL_min(y0, p[k][1]), y1 = SDL_max(y1, p[k][1]);
	}
	SDL_Rect b = su_art_box(a, x0 - r * u, y0 - r * u, x1 + r * u, y1 + r * u);
	for (int j = b.y; j < b.y + b.h; ++j)
		for (int i = b.x; i < b.x + b.w; ++i) {
			float best = 1e18f;
			for (int k = 0; k + 1 < n; ++k) {
				float vx = p[k + 1][0] - p[k][0], vy = p[k + 1][1] - p[k][1], wx = i + 0.5f - p[k][0], wy = j + 0.5f - p[k][1];
				float t = SDL_clamp((wx * vx + wy * vy) / SDL_max(vx * vx + vy * vy, 1e-6f), 0.0f, 1.0f);
				float ex = wx - vx * t, ey = wy - vy * t;
				best = SDL_min(best, ex * ex + ey * ey);
			}
			if (best < (r * u + 1) * (r * u + 1)) su_art_dot(a, i, j, c, 0.5f - (sqrtf(best) - r * u));
		}
}
static void su_art_stick(SuArt* a, float x0, float y0, float x1, float y1, float r, SDL_Color c) {
	const float p[2][2] = { { x0, y0 }, { x1, y1 } };
	su_art_line(a, p, 2, r, c);
}
static void su_art_curve(SuArt* a, const float q[4][2], float r, SDL_Color c) {
	float p[25][2];
	for (int k = 0; k < 25; ++k) {
		float t = k / 24.0f, s = 1 - t;
		for (int d = 0; d < 2; ++d) p[k][d] = s * s * s * q[0][d] + 3 * s * s * t * q[1][d] + 3 * s * t * t * q[2][d] + t * t * t * q[3][d];
	}
	su_art_line(a, p, 25, r, c);
}

/* the parts: the shell in the menu colour, a screen, the controls */
static const SDL_Color suWhite = { 255, 255, 255, 255 }, suDark = { 24, 20, 44, 255 }, suGlass = { 26, 24, 48, 255 };
static SDL_Color su_shell(void) { return ui_accent_color(AC_LIT_MID); }
static void su_art_shell(SuArt* a, float x, float y, float w, float h, float rt, float rb) {
	SDL_Color c = su_shell();
	su_art_round(a, x - 1.5f, y - 1.5f, w + 3, h + 3, rt + 1.5f, rb + 1.5f, su_mix(c, suDark, 0.75f), su_mix(c, suDark, 0.85f));
	su_art_round(a, x, y, w, h, rt, rb, su_mix(c, suWhite, 0.55f), su_mix(c, suDark, 0.35f));
	su_art_round(a, x + 1, y + 1.2f, w - 2, h - 2.4f, rt - 1, rb - 1, su_mix(c, suWhite, 0.22f), su_mix(c, suDark, 0.16f));
}
static void su_art_glass(SuArt* a, float x, float y, float w, float h, float rim) {
	su_art_round(a, x - rim, y - rim, w + rim * 2, h + rim * 2, rim, rim, (SDL_Color) { 16, 14, 26, 255 }, (SDL_Color) { 44, 42, 58, 255 });
	su_art_round(a, x, y, w, h, 1, 1, suGlass, suGlass);
}
static const SDL_Color suKeyHi = { 250, 249, 255, 255 }, suKeyLo = { 196, 192, 214, 255 };
static void su_art_dpad(SuArt* a, float cx, float cy, float s) {
	float t = s / 3;
	SDL_Color e = su_mix(su_shell(), suDark, 0.8f);
	su_art_round(a, cx - s / 2 - 1.2f, cy - t / 2 - 1.2f, s + 2.4f, t + 2.4f, 3, 3, e, e);
	su_art_round(a, cx - t / 2 - 1.2f, cy - s / 2 - 1.2f, t + 2.4f, s + 2.4f, 3, 3, e, e);
	su_art_round(a, cx - t / 2, cy - s / 2, t, s, 2, 2, suKeyHi, suKeyLo);
	SDL_Color m = su_mix(suKeyHi, suKeyLo, 0.5f);
	su_art_round(a, cx - s / 2, cy - t / 2, s, t, 2, 2, su_mix(suKeyHi, suKeyLo, 0.33f), su_mix(suKeyHi, suKeyLo, 0.67f));
	su_art_disc(a, cx, cy, t * 0.32f, su_mix(m, suDark, 0.22f), su_mix(m, suDark, 0.08f));
}
static void su_art_button(SuArt* a, float cx, float cy, float r) {
	SDL_Color e = su_mix(su_shell(), suDark, 0.8f);
	su_art_disc(a, cx, cy, r + 1.2f, e, e);
	su_art_disc(a, cx, cy, r, suKeyHi, suKeyLo);
}
static void su_art_face(SuArt* a, float cx, float cy, float apart, float r) {
	su_art_button(a, cx, cy - apart, r), su_art_button(a, cx, cy + apart, r);
	su_art_button(a, cx - apart, cy, r), su_art_button(a, cx + apart, cy, r);
}
static void su_art_speaker(SuArt* a, float cx, float cy) {
	SDL_Color e = su_mix(su_shell(), suDark, 0.7f);
	for (int j = -1; j <= 1; ++j)
		for (int i = -1; i <= 1; ++i) su_art_disc(a, cx + i * 5, cy + j * 5, 1.3f, e, e);
}
/* a fingertip on x, y, the finger coming from the direction dx, dy (a length of 1) and out of the picture */
static void su_art_finger(SuArt* a, float x, float y, float dx, float dy, float r) {
	SDL_Color ring = su_mix(su_shell(), suWhite, 0.6f), edge = suDark, skin = { 250, 247, 252, 255 }, shade = { 214, 208, 228, 255 };
	ring.a = 230, su_art_ring(a, x, y, r * 1.45f, 1.6f, ring);
	ring.a = 120, su_art_ring(a, x, y, r * 2.0f, 1.4f, ring);
	float cx = x + dx * r * 0.7f, cy = y + dy * r * 0.7f, ex = cx + dx * 400, ey = cy + dy * 400, sx = -dy, sy = dx;
	if (sy < 0) sx = -sx, sy = -sy; /* (the shade on the finger's lower side) */
	su_art_stick(a, cx, cy, ex, ey, r + 1.8f, edge);
	su_art_stick(a, cx, cy, ex, ey, r, shade);
	su_art_stick(a, cx - sx * r * 0.14f, cy - sy * r * 0.14f, ex - sx * r * 0.14f, ey - sy * r * 0.14f, r * 0.86f, skin);
	su_art_stick(a, cx - dx * r * 0.1f, cy - dy * r * 0.1f, cx + dx * r * 0.5f, cy + dy * r * 0.5f, r * 0.56f, shade);
	su_art_stick(a, cx - dx * r * 0.1f, cy - dy * r * 0.1f, cx + dx * r * 0.5f, cy + dy * r * 0.5f, r * 0.44f, suWhite);
}

/* where the words go, in the drawing's units: x, y, w, h */
static const float suArtScreen[][4] = {
	[SU_ART_HANDHELD] = { 80, 6, 96, 70 }, [SU_ART_MONITOR] = { 55, 8, 146, 92 }, [SU_ART_TOUCH] = { 40, 16, 176, 134 },
	[SU_ART_PAUSE_TAP] = { 60, 28, 136, 102 }, [SU_ART_PAUSE_HOME] = { 60, 28, 136, 102 },
};
static const float suArtLower[4] = { 80, 94, 96, 70 }; /* (the handheld's bottom screen) */
static const float suArtHome[3] = { 33, 136, 11 };

static void su_art_paint(SuArt* a, int kind) {
	const float* g = suArtScreen[kind];
	SDL_Color c = su_shell(), deep = su_mix(c, suDark, 0.75f);
	switch (kind) {
	case SU_ART_HANDHELD:
		su_art_round(a, 66, 78, 124, 14, 3, 3, su_mix(c, suDark, 0.45f), su_mix(c, suDark, 0.7f)); /* the hinge */
		su_art_shell(a, 38, 1.5f, 180, 79, 12, 5);
		su_art_shell(a, 38, 89, 180, 79, 5, 12);
		su_art_glass(a, g[0], g[1], g[2], g[3], 3);
		su_art_glass(a, suArtLower[0], suArtLower[1], suArtLower[2], suArtLower[3], 3);
		su_art_speaker(a, 57, 41), su_art_speaker(a, 199, 41);
		su_art_dpad(a, 57.5f, 118, 27);
		su_art_face(a, 198.5f, 118, 9, 4.6f);
		su_art_disc(a, 57.5f, 149, 4, deep, deep), su_art_disc(a, 57.5f, 149, 3, suKeyHi, suKeyLo);
		su_art_round(a, 189, 146.5f, 8, 4.5f, 2.2f, 2.2f, suKeyHi, suKeyLo), su_art_round(a, 200, 146.5f, 8, 4.5f, 2.2f, 2.2f, suKeyHi, suKeyLo);
		break;
	case SU_ART_MONITOR: {
		/* the stand, the monitor, then the cable from its side to the controller in front */
		su_art_round(a, 116, 104, 24, 18, 0, 0, su_mix(c, suDark, 0.6f), su_mix(c, suDark, 0.45f));
		su_art_round(a, 88, 117, 80, 7, 5, 2, su_mix(c, suWhite, 0.1f), su_mix(c, suDark, 0.4f));
		su_art_shell(a, 46, 1.5f, 164, 108, 9, 9);
		su_art_glass(a, g[0], g[1], g[2], g[3], 3);
		su_art_disc(a, 200, 105.5f, 1.6f, (SDL_Color) { 190, 255, 190, 255 }, (SDL_Color) { 110, 230, 120, 255 });
		const float q[4][2] = { { 128, 134 }, { 128, 112 }, { 252, 150 }, { 217, 92 } };
		SDL_Color wire = ui_theme_light() ? suDark : (SDL_Color) { 206, 202, 222, 255 };
		su_art_curve(a, q, 1.7f, wire);
		su_art_round(a, 210, 87, 9, 9, 2, 2, wire, su_mix(wire, suDark, 0.3f));
		/* the controller: two grips and the body over them */
		SDL_Color hi = su_mix(c, suWhite, 0.22f), lo = su_mix(c, suDark, 0.16f);
		su_art_stick(a, 98, 146, 90, 160, 11.5f, deep), su_art_stick(a, 158, 146, 166, 160, 11.5f, deep);
		su_art_round(a, 87, 132.5f, 82, 27, 13, 11, deep, deep);
		su_art_stick(a, 98, 146, 90, 160, 10, lo), su_art_stick(a, 158, 146, 166, 160, 10, lo);
		su_art_round(a, 88.5f, 134, 79, 24, 12, 10, hi, lo);
		su_art_dpad(a, 104, 146, 15);
		su_art_face(a, 152, 146, 5.4f, 2.7f);
		su_art_round(a, 120, 144, 6, 3, 1.5f, 1.5f, suKeyHi, suKeyLo), su_art_round(a, 130, 144, 6, 3, 1.5f, 1.5f, suKeyHi, suKeyLo);
		break;
	}
	case SU_ART_TOUCH: {
		su_art_shell(a, 24, 6, 208, 154, 18, 18);
		su_art_glass(a, g[0], g[1], g[2], g[3], 4);
		break;
	}
	default:
		/* the bottom half, up close: the hinge and the lid's last rows run off the top */
		su_art_shell(a, 6, -300, 244, 306, 0, 7);
		su_art_round(a, 40, 3, 176, 15, 4, 4, su_mix(c, suDark, 0.4f), su_mix(c, suDark, 0.7f));
		su_art_shell(a, 6, 15, 244, 152, 7, 22);
		su_art_glass(a, g[0], g[1], g[2], g[3], 4);
		su_art_dpad(a, 32, 62, 36);
		su_art_face(a, 223, 62, 12.5f, 6.4f);
		su_art_round(a, 209, 98, 11, 6, 3, 3, suKeyHi, suKeyLo), su_art_round(a, 225, 98, 11, 6, 3, 3, suKeyHi, suKeyLo);
		su_art_button(a, suArtHome[0], suArtHome[1], suArtHome[2]);
		if (!ui_ctr_menus()) { /* its mark: a house (the 3DS: words, su_device_picture) */
			float x = suArtHome[0], y = suArtHome[1];
			for (int k = 0; k < 12; ++k) su_art_stick(a, x - k * 0.5f, y - 6 + k * 0.5f, x + k * 0.5f, y - 6 + k * 0.5f, 0.6f, deep);
			su_art_round(a, x - 4, y - 1, 8, 6.4f, 0, 0.8f, deep, deep);
			su_art_round(a, x - 1.2f, y + 1.6f, 2.4f, 3.8f, 0.6f, 0, suKeyHi, suKeyHi);
		}
		break;
	}
}
/* what goes over the screen: the fingers, or the touch controls */
static void su_art_paint_over(SuArt* a, int kind) {
	const float d = 0.7071f;
	if (kind == SU_ART_TOUCH) {
		SDL_Color w = { 255, 255, 255, 110 };
		su_art_round(a, 50, 120, 30, 10, 2, 2, w, w), su_art_round(a, 60, 110, 10, 10, 2, 0, w, w), su_art_round(a, 60, 130, 10, 10, 0, 2, w, w);
		su_art_disc(a, 178, 132, 8, w, w), su_art_disc(a, 200, 120, 8, w, w);
	}
	if (kind == SU_ART_PAUSE_TAP) su_art_finger(a, 175, 117, 0.966f, 0.259f, 12);
	if (kind == SU_ART_PAUSE_TAP || kind == SU_ART_PAUSE_HOME) su_art_finger(a, suArtHome[0] - 5, suArtHome[1] + 6, -d, d, 11);
}

/* the logo and the step's question (either can be left out) in the middle of a screen */
static void su_screen_words(int scr, SDL_Rect g, bool logo, const char* words) {
	float px = su_px(scr);
	int lh = 0, lw = 0, cap = SDL_min((int) (px * 9), g.h / 8), least = ui_ctr_menus() ? 9 : 8, maxW = g.w * 92 / 100;
	if (logo && brandW[BRAND_LOGO] && brandH[BRAND_LOGO]) {
		lw = g.w * 84 / 100, lh = brandH[BRAND_LOGO] * lw / brandW[BRAND_LOGO];
		int most = g.h * (words ? 46 : 80) / 100;
		if (lh > most) lh = most, lw = brandW[BRAND_LOGO] * lh / brandH[BRAND_LOGO];
	}
	int th = 0;
	if (words) {
		for (; cap > least; --cap) {
			/* (every word whole, and all the lines in the room there is) */
			bool fits = true;
			char w[200];
			for (const char* p = words; *p && fits;) {
				int n = 0;
				while (*p == ' ') ++p;
				while (*p && *p != ' ' && n < (int) sizeof(w) - 1) w[n++] = *p++;
				w[n] = 0;
				fits = !n || ui_font_width_as_is(TF_BOLD, cap, w) <= maxW;
			}
			if (fits && su_wrap_centred(scr, TF_BOLD, 0, 0, maxW, cap, words, C_TEXT, false) + lh <= g.h * 94 / 100) break;
		}
		th = su_wrap_centred(scr, TF_BOLD, 0, 0, maxW, cap, words, C_TEXT, false);
	}
	int y = g.y + (g.h - lh - th) / 2;
	if (lh) draw_brand(scr, BRAND_LOGO, g.x + (g.w - lw) / 2, y, lh);
	if (words) su_wrap_centred(scr, TF_BOLD, g.x + g.w / 2, y + lh, maxW, cap, words, C_TEXT, true);
}

static SDL_Rect su_art_rect(const SuArt* a, SDL_Rect box, const float* g) {
	int x0 = (int) lroundf(a->ox + g[0] * a->u), y0 = (int) lroundf(a->oy + g[1] * a->u);
	return (SDL_Rect) { box.x + x0, box.y + y0, (int) lroundf(a->ox + (g[0] + g[2]) * a->u) - x0, (int) lroundf(a->oy + (g[1] + g[3]) * a->u) - y0 };
}

/* (foot: rows at the box's bottom kept clear of the device; a finger may reach over them) */
static void su_device_picture(Setup* s, int scr, SDL_Rect box, int foot) {
	int v = s->choice[s->step][0];
	int kind = s->step == 5 ? (v == 1 ? SU_ART_PAUSE_HOME : SU_ART_PAUSE_TAP) : v == SU_PLAY_PAD ? SU_ART_MONITOR : v == SU_PLAY_TOUCH ? SU_ART_TOUCH : SU_ART_HANDHELD;
	SuArt a = { NULL, SDL_min((float) box.w / SU_ART_W, (float) (box.h - foot) / SU_ART_H), 0, 0 };
	a.ox = (box.w - SU_ART_W * a.u) / 2, a.oy = (box.h - foot - SU_ART_H * a.u) / 2;
	SDL_Color c = su_shell();
	Uint32 key = 1u + (Uint32) kind + (ui_theme_light() ? 8u : 0u);
	key = (((key * 31 + c.r) * 31 + c.g) * 31 + c.b) * 4099u + (Uint32) box.w * 8191u + (Uint32) box.h;
	if (key != s->artKey) {
		for (int k = 0; k < 2; ++k) {
			ui_free_image(s->artTex[k]);
			a.sf = SDL_CreateRGBSurfaceWithFormat(0, box.w, box.h, 32, SDL_PIXELFORMAT_RGBA32);
			if (!a.sf) continue;
			SDL_FillRect(a.sf, NULL, 0);
			if (k) su_art_paint_over(&a, kind);
			else su_art_paint(&a, kind);
			ui_load_surface(a.sf, s->artTex[k], &s->artW, &s->artH, true);
		}
		s->artKey = key;
	}
	if (s->artTex[0][0] || s->artTex[0][1]) ui_image(scr, s->artTex[0], s->artW, s->artH, "stretch", &box);
	/* (the screens filled again through the interface, so words on them are light in both themes) */
	SDL_Rect g = su_art_rect(&a, box, suArtScreen[kind]);
	ui_fill(scr, g, suGlass);
	if (kind == SU_ART_HANDHELD) {
		SDL_Rect low = su_art_rect(&a, box, suArtLower);
		ui_fill(scr, low, suGlass);
		su_screen_words(scr, g, true, NULL);
		su_screen_words(scr, low, false, tr(su_title(s)));
	} else {
		if (kind == SU_ART_TOUCH) g.h = g.h * 68 / 100;
		else if (kind == SU_ART_PAUSE_TAP || kind == SU_ART_PAUSE_HOME) g.h = g.h * 78 / 100; /* (clear of the finger, and still when it goes) */
		su_screen_words(scr, g, true, tr(su_title(s)));
	}
	if (s->step == 5) {
		/* (the 3DS: the name of the button that is HOME there, in place of the house) */
		int hx = box.x + (int) (a.ox + suArtHome[0] * a.u), hy = box.y + (int) (a.oy + suArtHome[1] * a.u);
		if (ui_ctr_menus()) ui_font_text_as_is(scr, TF_BOLD, hx, hy, 8, tr("HOME"), (SDL_Color) { 28, 26, 60, 255 }, 0);
	}
	if (s->artTex[1][0] || s->artTex[1][1]) ui_image(scr, s->artTex[1], s->artW, s->artH, "stretch", &box);
}

/* ---- step 5: a second screen as a game might show it, 240 x 160: a map, then three of a party (made up, not
 * any game's), turning by themselves every two seconds, or staying with the turn button on them */
enum { SU_PAGES = 4, SU_PAGE_MS = 2000 };
static uint32_t suPagePx[240 * 160];
static void su_px_fill(int x, int y, int w, int h, uint32_t rgb) {
	uint32_t c = 0xFF000000u | (rgb & 0xFF) << 16 | (rgb & 0xFF00) | rgb >> 16; /* (ABGR) */
	for (int j = SDL_max(0, y); j < SDL_min(160, y + h); ++j)
		for (int i = SDL_max(0, x); i < SDL_min(240, x + w); ++i) suPagePx[j * 240 + i] = c;
}
static void su_px_panel(int x, int y, int w, int h, uint32_t edge, uint32_t fill) {
	su_px_fill(x + 1, y, w - 2, h, edge), su_px_fill(x, y + 1, w, h - 2, edge);
	su_px_fill(x + 2, y + 2, w - 4, h - 4, fill);
}
/* a word at twice its size, centred on cx, cy */
static void su_px_word(int cx, int cy, const char* text, SDL_Color c) {
	static uint32_t t[240 * 160];
	memset(t, 0, sizeof(t));
	game_preview_text(t, 120, 80, true, text, c);
	for (int y = 0; y < 32; ++y)
		for (int x = 0; x < 200; ++x) {
			uint32_t p = t[(72 + y / 2) * 240 + 70 + x / 2];
			int px = cx - 100 + x, py = cy - 16 + y;
			if (p >> 24 && px >= 0 && px < 240 && py >= 0 && py < 160) suPagePx[py * 240 + px] = p;
		}
}
static void su_page_draw(int page) {
	const SDL_Color white = { 255, 255, 255, 255 }, ink = { 24, 28, 60, 255 };
	if (page == 0) {
		/* the map: grass, a lake, a road between three towns, and where you are */
		static const uint32_t grass[4] = { 0x5CA84C, 0x4C9444, 0x74B85C, 0x5CA84C };
		uint32_t seed = 0x9E3779B9u;
		for (int y = 0; y < 16; ++y)
			for (int x = 0; x < 24; ++x) {
				seed = seed * 1664525u + 1013904223u;
				int dx = x - 15, dy = y - 6, lake = dx * dx + dy * dy * 3;
				su_px_fill(x * 10, y * 10, 10, 10, lake < 22 ? 0x4680C8 : lake < 36 ? 0xC8B060 : grass[(seed >> 24) & 3]);
			}
		su_px_fill(40, 118, 150, 6, 0xD8C080), su_px_fill(40, 44, 6, 80, 0xD8C080), su_px_fill(184, 100, 6, 24, 0xD8C080);
		static const int town[3][2] = { { 43, 40 }, { 104, 121 }, { 187, 98 } };
		for (int i = 0; i < 3; ++i) {
			int x = town[i][0], y = town[i][1];
			su_px_panel(x - 9, y - 7, 18, 14, 0x4A2C20, 0xF0E4C8);
			for (int k = 0; k < 7; ++k) su_px_fill(x - 10 + k, y - 7 - k, 20 - k * 2, 1, 0xC84838);
			su_px_fill(x - 2, y + 1, 4, 6, 0x4A2C20);
		}
		for (int k = 0; k < 9; ++k) su_px_fill(150 - k, 95 + k, k * 2 + 1, 1, 0xFFFFFF), su_px_fill(150 - k, 112 - k, k * 2 + 1, 1, 0xFFFFFF);
		for (int k = 0; k < 6; ++k) su_px_fill(150 - k, 98 + k, k * 2 + 1, 1, 0xE83050), su_px_fill(150 - k, 109 - k, k * 2 + 1, 1, 0xE83050);
		return;
	}
	static const char* const face[] = {
		"....hhhhhh....", "..hhhhhhhhhh..", ".hhhhhhhhhhhh.", ".hhhsshhsshhh.", ".hhsssssssshh.", ".hsswessewssh.", "..sswessewss..",
		"..ssssssssss..", "...ssspppss...", "....ssssss....", "..cccsssscccc.", ".cccccsscccccc", "cccccccccccccc", "cccctccccctccc", NULL,
	};
	static const struct {
		const char *name, *level, *hp, *mp;
		int hpNow, mpNow; /* of 100 */
		uint32_t back, hair, skin, coat;
	} who[3] = {
		{ "Mira", "Lv 12", "84 / 96", "31 / 40", 88, 78, 0x3858A8, 0xC85030, 0xF8D0A8, 0x3890A0 },
		{ "Bram", "Lv 14", "57 / 130", "8 / 16", 44, 50, 0x387058, 0x382820, 0xB07848, 0xA04838 },
		{ "Otis", "Lv 11", "22 / 71", "60 / 62", 31, 97, 0x704888, 0xE8E0D0, 0xE0A880, 0x505098 },
	};
	int i = page - 1;
	for (int y = 0; y < 160; y += 8)
		for (int x = 0; x < 240; x += 8) su_px_fill(x, y, 8, 8, (x + y) / 8 % 2 ? who[i].back : who[i].back + 0x080808);
	su_px_panel(12, 14, 76, 76, 0xF8F8F8, 0xA8C8E8);
	for (int y = 0; face[y]; ++y)
		for (int x = 0; face[y][x]; ++x) {
			char k = face[y][x];
			if (k == '.') continue;
			su_px_fill(15 + x * 5, 18 + y * 5, 5, 5, k == 'h' ? who[i].hair : k == 's' ? who[i].skin : k == 'w' ? 0xFFFFFF : k == 'e' ? 0x202040 : k == 'p' ? 0xC06060 : k == 't' ? 0xF0D060 : who[i].coat);
		}
	su_px_panel(98, 14, 130, 76, 0xF8F8F8, 0xE8ECF8);
	su_px_word(163, 36, who[i].name, ink);
	game_preview_text(suPagePx, 163, 66, true, who[i].level, ink);
	su_px_panel(12, 98, 216, 50, 0xF8F8F8, 0x202848);
	for (int k = 0; k < 2; ++k) {
		int y = 112 + k * 20;
		game_preview_text(suPagePx, 32, y, false, k ? "MP" : "HP", white);
		su_px_panel(50, y - 5, 104, 11, 0x9098B8, 0x101428);
		su_px_fill(52, y - 3, k ? who[i].mpNow : who[i].hpNow, 7, k ? 0x58A0F0 : who[i].hpNow < 40 ? 0xF0B038 : 0x58D068);
		game_preview_text(suPagePx, 190, y, false, k ? who[i].mp : who[i].hp, white);
	}
}

static void su_pages_picture(Setup* s, int scr, SDL_Rect a) {
	bool own = s->choice[4][0] != 1;
	int page = own ? (int) ((SDL_GetTicks() - s->openedAt) / SU_PAGE_MS) % SU_PAGES : 0;
	SDL_Texture** t = s->pageTex[page];
	if (!t[0] && !t[1]) {
		su_page_draw(page);
		SDL_Surface* sf = SDL_CreateRGBSurfaceWithFormat(0, 240, 160, 32, SDL_PIXELFORMAT_ABGR8888);
		if (sf) {
			for (int y = 0; y < 160; ++y) memcpy((uint8_t*) sf->pixels + y * sf->pitch, suPagePx + y * 240, 240 * 4);
			ui_load_surface(sf, t, &s->pageW, &s->pageH, a.w % 240 != 0);
		}
	}
	int e = SDL_max(3, (int) (su_px(scr) * 2));
	ui_fill_round(scr, (SDL_Rect) { a.x - e, a.y - e, a.w + e * 2, a.h + e * 2 }, (SDL_Color) { 40, 40, 48, 255 }, e * 3 / 2);
	if (t[0] || t[1]) ui_image(scr, t, s->pageW, s->pageH, "stretch", &a);
	if (own) return;
	if (!s->turnTex[0] && !s->turnTex[1]) {
		static uint32_t px[240 * 16];
		int w, h;
		game_preview_turn(s->cfg, px, &w, &h);
		su_canvas_tex(px, w, h, s->turnTex, &s->turnW, &s->turnH);
	}
	/* where a game puts it: the bottom right, 6 pixels in (toggle_button = right); at twice a game's size, so it can be
	 * made out here (the owner, Dec 25, 2026) */
	float u = (float) a.w / 240, k = u * 2;
	SDL_Rect b = { a.x + a.w - (int) (6 * u + s->turnW * k), a.y + a.h - (int) (7 * u + s->turnH * k), (int) (s->turnW * k), (int) (s->turnH * k) };
	ui_image(scr, s->turnTex, s->turnW, s->turnH, "stretch", &b);
}
/* the largest 240 x 160 a box takes, at whole pixels where it can */
static SDL_Rect su_page_rect(SDL_Rect box) {
	float k = SDL_min(box.w / 240.0f, box.h / 160.0f);
	if (k >= 2) k = floorf(k); /* (under twice its size, a whole multiple would leave half the box empty) */
	int w = (int) (240 * k), h = (int) (160 * k);
	return (SDL_Rect) { box.x + (box.w - w) / 2, box.y + (box.h - h) / 2, w, h };
}

/* the picture that follows the choice in steps 2, 5 and 6, in a box (one display) */
static void su_step_picture(Setup* s, int scr, SDL_Rect box) {
	if (s->step == 4) su_pages_picture(s, scr, su_page_rect(box));
	else load_brand(), su_device_picture(s, scr, box, 0);
}

/* the first reminder: the quick bar as a game draws it, over the pixel map */
static void su_bar_picture(Setup* s, int scr, SDL_Rect a) {
	if (!s->barTex[0] && !s->barTex[1]) {
		static uint32_t px[240 * 160];
		game_preview_bar(s->cfg, px);
		su_canvas_tex(px, 240, 160, s->barTex, &s->barW, &s->barH);
	}
	su_mosaic(scr, a, 24, 16);
	ui_image(scr, s->barTex, s->barW, s->barH, "stretch", &a);
}

/* the second: the game list, two games and a third under them, Y on the first */
static void su_list_picture(Setup* s, int scr, SDL_Rect a) {
	(void) s;
	float px = su_px(scr), rh = SDL_min(px * 22, a.h / 3 - px * 2), gap = px * 3;
	static const char* const names[3] = { N_("Game 1"), N_("Game 2"), N_("Game 3") };
	static const char* const subs[3] = { N_("Last played today"), N_("Last played yesterday"), N_("Not played yet") };
	for (int i = 0; i < 3; ++i) {
		SDL_Rect r = { a.x, a.y + i * (rh + gap), a.w, rh };
		ui_key(scr, r, px * 3, i == 0 ? KEY_SEL : KEY_PLAIN);
		/* a generic picture: a sunken well with a cartridge in it */
		int th = rh - px * 6, tw = th * 3 / 2;
		SDL_Rect t = { r.x + px * 3, r.y + px * 3, tw, th };
		ui_fill_round(scr, t, (SDL_Color) { 0, 0, 0, 70 }, px * 2);
		su_pix_icon(scr, (const char* const[]) { "XXXXXXXXXX", "X.XXXXXX.X", "X.X....X.X", "X.X....X.X", "X.XXXXXX.X", "XXXXXXXXXX", "X.X.X.X.XX", NULL },
		            t.x + t.w / 2, t.y + t.h / 2, SDL_max(1, th / 11), (SDL_Color) { 200, 200, 210, 255 });
		ui_font_text(scr, TF_BOLD, t.x + t.w + px * 5, r.y + rh * 38 / 100, px * 5, tr(names[i]), C_TEXT, -1);
		ui_font_text(scr, TF_BODY, t.x + t.w + px * 5, r.y + rh * 72 / 100, px * 4, tr(subs[i]), C_DIM, -1);
		if (i == 0) {
			int d = px * 9;
			int ow = ui_font_width(TF_BOLD, px * 4, tr("Game options"));
			int x = r.x + r.w - px * 5 - ow;
			ui_font_text(scr, TF_BOLD, x, r.y + rh / 2, px * 4, tr("Game options"), C_TEXT, -1);
			draw_letter_btn(scr, x - px * 2 - d, r.y + rh / 2 - d / 2, d, "Y");
		}
	}
}

/* text no wider than maxW: smaller to fit, then (a path) its start left out; returns the width */
static int su_fit_text(int scr, int font, int x, int cy, int cap, int maxW, const char* text, SDL_Color c, bool draw) {
	int least = SDL_max(ui_ctr_menus() ? 8 : 10, cap * 3 / 5);
	while (cap > least && ui_font_width_as_is(font, cap, text) > maxW) --cap;
	char buf[1200];
	snprintf(buf, sizeof(buf), "%s", text);
	const char* p = text;
	while (*p && ui_font_width_as_is(font, cap, buf) > maxW) {
		++p;
		while (((unsigned char) *p & 0xC0) == 0x80) ++p; /* (whole characters) */
		snprintf(buf, sizeof(buf), "\xE2\x80\xA6%s", p);
	}
	if (draw) ui_font_text_as_is(scr, font, x, cy, cap, buf, c, -1);
	return ui_font_width_as_is(font, cap, buf);
}

/* the last reminder: a bug report in three numbered rows: the two buttons as they look, the folder, the address (GEN-34) */
static void su_report_picture(Setup* s, int scr, SDL_Rect a) {
	float px = su_px(scr);
	int gap = px * 3, rh = SDL_min((a.h - gap * 2) / 3, (int) (px * 44));
	static const char* const words[3] = { N_("Press the bug button"), N_("Find the ZIP file on your device"), N_("Attach it to a new issue on GitHub") };
	for (int i = 0; i < 3; ++i) {
		SDL_Rect r = { a.x, a.y + i * (rh + gap), a.w, rh };
		/* (a sunken panel, not a key: there's nothing to press here) */
		ui_fill_round(scr, r, ui_theme_light() ? (SDL_Color) { 255, 255, 255, 90 } : (SDL_Color) { 0, 0, 0, 70 }, px * 3);
		int d = px * 10, x = r.x + px * 5, cap = px * 4;
		/* the step and its words under it, close together, in the middle of the panel as one block (the first step's
		 * keys are taller than words); on a narrow screen the first has two rows of keys */
		int apart = SDL_min((int) (px * (i == 0 ? 12 : 9)), rh * 48 / 100), y1 = r.y + rh / 2 - apart / 2 - (i == 0 ? px * 2 : 0), y2 = y1 + apart;
		if (i == 0 && rh >= px * 30 && a.w < px * 130) y1 = r.y + rh * 20 / 100;
		char num[4];
		snprintf(num, sizeof(num), "%d", i + 1);
		ui_fill_round(scr, (SDL_Rect) { x, r.y + (rh - d) / 2, d, d }, ui_accent_color(AC_LIT_MID), d / 2);
		ui_font_text_as_is(scr, TF_BOLD, x + d / 2, r.y + rh / 2, px * 5, num, (SDL_Color) { 20, 20, 36, 255 }, 0);
		x += d + px * 5;
		int room = r.x + r.w - px * 4 - x;
		su_fit_text(scr, TF_BOLD, x, y1, px * 5, room, tr(words[i]), C_TEXT, true);
		if (i == 0) {
			/* Quick bar [bug]  or  Pause menu [Bug report]; on a narrow screen the pause menu's under the quick bar's */
			const char *bar = tr("Quick bar"), *orW = tr("or"), *menu = tr("Pause menu"), *key = tr("Bug report");
			int kh = SDL_min((int) (px * 13), rh * 48 / 100), sp = px * 3, x0 = x, w1, w2, wo, bw;
			bool two = false;
			for (;;) {
				int kw = kh * 3 / 2;
				bw = ui_font_width_as_is(TF_BOLD, cap, key) + (int) (px * 6);
				w1 = ui_font_width_as_is(TF_BODY, cap, bar) + sp + kw;
				wo = ui_font_width_as_is(TF_BODY, cap, orW) + sp * 3;
				w2 = ui_font_width_as_is(TF_BODY, cap, menu) + sp + bw;
				if ((two ? SDL_max(w1 + wo, w2) : w1 + wo + w2) <= room) break;
				if (cap <= 8) {
					/* (no size left to give: without the quick bar's name, as its picture says it) */
					if (!bar[0]) break;
					bar = "";
					continue;
				}
				if (!two && rh >= px * 30) two = true, kh = SDL_min(kh, rh * 26 / 100);
				else --cap;
			}
			int kw = kh * 3 / 2, ya = two ? r.y + rh * 52 / 100 : y2, yb = two ? r.y + rh * 82 / 100 : y2;
			ui_font_text_as_is(scr, TF_BODY, x, ya, cap, bar, C_DIM, -1), x += ui_font_width_as_is(TF_BODY, cap, bar) + sp;
			ui_key(scr, (SDL_Rect) { x, ya - kh / 2, kw, kh }, px * 2, KEY_PLAIN);
			su_pix_icon(scr, game_bug_icon(), x + kw / 2, ya, SDL_max(1, kh * 3 / 4 / 14), su_ink());
			x += kw + sp * 3 / 2;
			ui_font_text_as_is(scr, TF_BODY, x, ya, cap, orW, C_DIM, -1);
			x = two ? x0 : x0 + w1 + wo;
			ui_font_text_as_is(scr, TF_BODY, x, yb, cap, menu, C_DIM, -1), x += ui_font_width_as_is(TF_BODY, cap, menu) + sp;
			ui_key(scr, (SDL_Rect) { x, yb - kh / 2, bw, kh }, px * 2, KEY_PLAIN);
			ui_font_text_as_is(scr, TF_BOLD, x + bw / 2, yb, cap, key, C_TEXT, 0);
		} else if (i == 1) {
#ifdef __wasi__
			su_fit_text(scr, TF_BODY, x, y2, cap, room, tr("Your browser downloads it"), C_DIM, true);
#else
			char dir[1100];
			snprintf(dir, sizeof(dir), "%s/bug-reports", s->cfg->assetDir);
			su_fit_text(scr, TF_BODY, x, y2, cap, room, dir, C_DIM, true);
#endif
		} else {
			su_fit_text(scr, TF_BODY, x, y2, cap, room, "github.com/kyannon/gba-ds/issues", C_DIM, true);
		}
	}
}

/* a card's picture (steps 2 and 6) in the box a */
static void su_card_icon(Setup* s, int scr, SDL_Rect a, int value, bool sel) {
	float px = su_px(scr), cx = a.x + a.w / 2, cy = a.y + a.h / 2;
	SDL_Color ink = sel ? ui_sel_ink() : su_ink(); /* (dark on the dark theme's light highlighted key, white on the light theme's) */
	int cell = SDL_max(2, SDL_min(a.w / 22, a.h / 16));
	if (s->step == 1) {
		su_pix_icon(scr, value == SU_PLAY_BUTTONS ? suIconHandheld : value == SU_PLAY_PAD ? suIconPad : suIconFinger, cx, cy, cell, ink);
	} else if (s->step == 5) {
		int ph = px * 9, hw = ui_label_width(scr, ph * 2 / 5, "HOME") + ph * 3 / 4;
		if (value == 0) {
			int iw = 12 * cell, gw = iw + px * 6 + ui_font_width(TF_BOLD, px * 5, tr("or")) + px * 6 + hw;
			int x = cx - gw / 2;
			su_pix_icon(scr, suIconFinger, x + iw / 2, cy, cell, ink);
			x += iw + px * 6;
			ui_font_text(scr, TF_BOLD, x, cy, px * 5, tr("or"), ink, -1);
			x += ui_font_width(TF_BOLD, px * 5, tr("or")) + px * 6;
			draw_pill_btn(scr, x, cy - ph / 2, ph, "HOME");
		} else {
			draw_pill_btn(scr, cx - hw / 2, cy - ph / 2, ph, "HOME");
		}
	}
}

/* "Selected" on the key of a choice made (the owner, Dec 29, 2026: the highlighted key and the chosen one were
 * hard to tell apart). Its size; drawn with its left edge at x, centred on cy. */
static int su_tag_w(int scr) {
	float px = su_px(scr);
	return ui_font_width(TF_BOLD, SDL_max(7, (int) (px * 3.5f)), tr("Selected")) + px * 6;
}
static void su_tag(int scr, int x, int cy, bool sel) {
	float px = su_px(scr);
	int h = px * 8;
	/* (opaque, and light on a light key: its words take the ink of what they're on) */
	bool light = ui_theme_light();
	SDL_Color c = sel ? (light ? ui_accent_color(AC_SEL_EDGE) : (SDL_Color) { 172, 174, 182, 255 }) : light ? (SDL_Color) { 242, 240, 250, 255 } : ui_accent_color(AC_HEADER);
	ui_fill_round(scr, (SDL_Rect) { x, cy - h / 2, su_tag_w(scr), h }, c, h / 2);
	ui_font_text(scr, TF_BOLD, x + su_tag_w(scr) / 2, cy, SDL_max(7, (int) (px * 3.5f)), tr("Selected"), C_TEXT, 0);
}

/* "12 supported, 85 all" */
static void su_count_text(const Setup* s, int sys, char* out, size_t n) {
	if (s->picking == sys) snprintf(out, n, "%s", tr("Choosing..."));
	else if (!s->dirShown[sys][0]) out[0] = 0;
	else if (!s->dirThere[sys]) snprintf(out, n, "%s", tr("Not found"));
	else snprintf(out, n, tr("%d supported, %d all"), s->nSup[sys], s->nAll[sys]);
}
/* step 7's keys: a system's name and what its folder holds, the folder under them; and its switch */
static void su_draw_system(Setup* s, int scr, const SuItem* it, bool sel) {
	float px = su_px(scr);
	SDL_Rect b = it->r;
	int sys = it->value, x = b.x + px * 5, room = b.w - px * 10, cap = px * 4;
	bool on = s->on[sys];
	if (it->kind == SU_ITEM_SYSTEM) {
		ui_key(scr, b, px * 3, sel ? KEY_SEL : on ? KEY_LIT : KEY_PLAIN);
		ui_label(scr, b.x + b.w / 2, b.y + b.h / 2, px * 5, on ? N_("On") : N_("Off"), C_TEXT);
		return;
	}
	ui_key(scr, b, px * 3, sel ? KEY_SEL : KEY_PLAIN);
	char count[120];
	su_count_text(s, sys, count, sizeof(count));
	SDL_Color dim = sel ? C_TEXT : C_DIM;
	bool slim = screens[scr].rect.w < px * 170;
	int y1 = b.y + b.h * (slim ? 24 : 33) / 100, y2 = b.y + b.h * (slim ? 51 : 70) / 100;
	int nw = su_fit_text(scr, TF_BOLD, x, y1, px * 5, room, sysName[sys], C_TEXT, true);
	int cw = ui_font_width_as_is(TF_BODY, cap, count), cc = cap;
	while (!slim && cc > 8 && nw + px * 4 + cw > room) cw = ui_font_width_as_is(TF_BODY, --cc, count);
	if (slim) su_fit_text(scr, TF_BODY, x, b.y + b.h * 79 / 100, cap, room, count, dim, true);
	else ui_font_text_as_is(scr, TF_BODY, b.x + b.w - px * 5, y1, cc, count, dim, 1);
	char where[SYS_DIRS_MAX];
	snprintf(where, sizeof(where), "%s", s->dirShown[sys][0] ? s->dirShown[sys] : tr("Choose a folder"));
	for (char* p = where; *p; ++p)
		if (*p == ':') *p = ' ';
	su_fit_text(scr, TF_BODY, x, y2, cap, room, where, dim, true);
}

/* step 7's picture: a cartridge for each system, lit while its games are listed, with how many will be */
static void su_games_picture(Setup* s, int scr, SDL_Rect box) {
	static const char* const gba[] = { "XXXXXXXXXXXXXX", "X............X", "X.XXXXXXXXXX.X", "X.XXXXXXXXXX.X", "X.XXXXXXXXXX.X", "X............X", "XX.X.X.X.X.XXX", NULL };
	static const char* const gb[] = { "XXXXXXXXXX.", "X.........X", "X.XXXXXXX.X", "X.XXXXXXX.X", "X.XXXXXXX.X", "X.XXXXXXX.X", "X.XXXXXXX.X", "X.........X", "X...XXX...X", "X....X....X", "XXXXXXXXXXX", NULL };
	float px = su_px(scr);
	int w = box.w / SYS_COUNT, cell = SDL_max(1, SDL_min(w / 20, (box.h - (int) (px * 24)) / 12)), cap = px * 5;
	for (int i = 0; i < SYS_COUNT; ++i) {
		bool on = s->on[i] && s->dirThere[i];
		int cx = box.x + w * i + w / 2, cy = box.y + cell * 6;
		SDL_Color c = on ? ui_accent_color(AC_LIT_MID) : C_DIM;
		if (!on) c.a = 110;
		su_pix_icon(scr, i == SYS_GBA ? gba : gb, cx, cy, cell, c);
		int nw = ui_font_width_as_is(TF_BOLD, cap, sysName[i]), nc = cap;
		while (nc > 8 && nw > w - px * 4) nw = ui_font_width_as_is(TF_BOLD, --nc, sysName[i]);
		ui_font_text_as_is(scr, TF_BOLD, cx, cy + cell * 6 + px * 7, nc, sysName[i], on ? C_TEXT : C_DIM, 0);
		char line[80];
		int n = s->choice[SU_GAMES][0] == 1 ? s->nAll[i] : s->nSup[i];
		if (on) snprintf(line, sizeof(line), trn("%d game", "%d games", n), n);
		else snprintf(line, sizeof(line), "%s", s->on[i] ? tr("No folder") : tr("Off"));
		ui_font_text_as_is(scr, TF_BODY, cx, cy + cell * 6 + px * 16, px * 4, line, on ? C_TEXT : C_DIM, 0);
	}
}

/* is this the last step of setup here (some are skipped on some devices)? */
static int su_next(int step, int dir);
static bool su_last(int step) {
	return step < SU_SETUP && su_next(step, 1) >= SU_SETUP;
}

static void su_draw_keys(Setup* s, int scr, bool oneScreen) {
	SDL_Rect r = screens[scr].rect;
	float px = su_px(scr), m = px * 6;
	Config* cfg = s->cfg;
	/* the step's choices */
	for (int i = 0; i < s->nItems; ++i) {
		SuItem* it = &s->items[i];
		SDL_Rect b = it->r;
		bool sel = i == s->sel;
		if (it->kind == SU_ITEM_FOLDER || it->kind == SU_ITEM_SYSTEM) {
			su_draw_system(s, scr, it, sel);
			continue;
		}
		if (it->kind != SU_ITEM_CHOICE) {
			bool next = it->kind == SU_ITEM_NEXT;
			ui_key(scr, b, px * 3, sel ? KEY_SEL : next ? KEY_LIT : KEY_PLAIN);
			const char* word = next ? (s->step == SU_STEPS - 1 ? N_("Done") : N_("Next")) : (s->step == 0 ? N_("Skip setup") : N_("Back"));
			ui_label(scr, b.x + b.w / 2, b.y + b.h / 2, px * 5, word, C_TEXT);
			continue;
		}
		bool lit = it->value == s->choice[s->step][it->group];
		ui_key(scr, b, px * 3, sel ? KEY_SEL : lit ? KEY_CHOSEN : KEY_PLAIN);
		int cy = b.y + b.h / 2, tagW = su_tag_w(scr);
		if (s->step == 0) {
			int i2 = it->value;
			if (i2 == 0) {
				int sy = i18n_system_index();
				char sys[120];
				snprintf(sys, sizeof(sys), tr("System language %s"), sy >= 0 ? i18nLangs[sy].autonym : "English");
				ui_font_text(scr, TF_BOLD, b.x + px * 6, cy, px * 5, "Automatic", C_TEXT, -1);
				if (lit) su_tag(scr, b.x + px * 6 + ui_font_width(TF_BOLD, px * 5, "Automatic") + px * 5, cy, sel);
				ui_font_text_as_is(scr, TF_BODY, b.x + b.w - px * 6, cy, px * 4, sys, sel || lit ? C_TEXT : C_DIM, 1);
			} else {
				const I18nLang* L = s->lang[i2] >= 0 ? &i18nLangs[s->lang[i2]] : NULL;
				const char* name = L ? L->autonym : "English";
				if (L && L->status == I18N_MACHINE && ui_ctr_menus()) {
					/* (the 3DS: one line, the note on the right, as tall rows don't fit seven to its screen) */
					const char* note = i18n_tr_in(L->code, "machine translated");
					int nx = b.x + px * 6 + ui_font_width_as_is(TF_BOLD, px * 5, name) + px * 4;
					int room = b.x + b.w - px * 5 - nx, nc = px * 4;
					while (nc > 6 && ui_font_width_as_is(TF_BODY, nc, note) > room) --nc;
					ui_font_text_as_is(scr, TF_BOLD, b.x + px * 6, cy, px * 5, name, C_TEXT, -1);
					if (lit) su_tag(scr, b.x + b.w - px * 5 - tagW, cy, sel);
					else if (ui_font_width_as_is(TF_BODY, nc, note) <= room)
						ui_font_text_as_is(scr, TF_BODY, b.x + b.w - px * 5, cy, nc, note, sel || lit ? C_TEXT : C_DIM, 1);
				} else if (L && L->status == I18N_MACHINE) {
					const char* note = i18n_tr_in(L->code, "machine translated");
					int room = b.w - px * 12, nc = px * 7 / 2, nw = ui_font_width_as_is(TF_BOLD, nc, note);
					if (nw > room) nc = nc * room / nw;
					ui_font_text_as_is(scr, TF_BOLD, b.x + px * 6, b.y + b.h * 35 / 100, px * 5, name, C_TEXT, -1);
					ui_font_text_as_is(scr, TF_BOLD, b.x + px * 6, b.y + b.h * 72 / 100, nc, note, sel || lit ? C_TEXT : C_DIM, -1);
					if (lit) su_tag(scr, b.x + b.w - px * 5 - tagW, b.y + b.h * 35 / 100, sel);
				} else {
					ui_font_text_as_is(scr, TF_BOLD, b.x + px * 6, cy, px * 5, name, C_TEXT, -1);
					if (lit) su_tag(scr, b.x + b.w - px * 5 - tagW, cy, sel);
				}
			}
			continue;
		}
		const char* note;
		const char* name = su_choice_name(s, it->group, it->value, &note);
		bool card = (s->step == 1 || s->step == 5) && !s->onePic.w;
		if (card) {
			/* a tall card: "Selected" top right when chosen, the picture, the name and its note at the bottom */
			if (lit) su_tag(scr, b.x + b.w - px * 4 - tagW, b.y + px * 8, sel);
			su_card_icon(s, scr, (SDL_Rect) { b.x + px * 6, b.y + px * 12, b.w - px * 12, b.h - px * (note ? 36 : 30) }, it->value, sel);
			int ny = b.y + b.h - px * (note ? 18 : 12);
			ui_font_wrap(scr, TF_BOLD, b.x + px * 6, ny - px * 3, b.w - px * 12, px * 5, tr(name), C_TEXT);
			if (note) {
				bool own = s->step == 1 && ((it->value == SU_PLAY_PAD && s->padName[0]) || (it->value == SU_PLAY_BUTTONS && ui_device_name()));
				SDL_Color nc = sel || lit ? C_TEXT : C_DIM;
				if (own) ui_font_text_as_is(scr, TF_BODY, b.x + px * 6, b.y + b.h - px * 7, px * 4, note, nc, -1);
				else ui_font_text(scr, TF_BODY, b.x + px * 6, b.y + b.h - px * 7, px * 4, note, nc, -1);
			}
		} else if (s->step == 4) {
			/* the name, and under it how the pages turn: by themselves, or with the player's hotkey */
			int hk = it->value == 1 ? su_hotkey(scr, 0, 0, px * 7, cfg, HK_TOGGLE, false) : 0;
			bool under = it->value == 0 || hk;
			ui_label(scr, b.x + b.w / 2, under ? b.y + b.h * 32 / 100 : cy, px * 6, name, C_TEXT);
			if (lit) su_tag(scr, b.x + b.w - px * 4 - tagW, b.y + px * 8, sel);
			int uy = b.y + b.h * 72 / 100;
			if (hk) su_hotkey(scr, b.x + b.w / 2 - hk / 2, uy, px * 7, cfg, HK_TOGGLE, true);
			else if (under) {
				const char* help = tr("Pages usually turn themselves every five seconds.");
				int hc = px * 4;
				while (hc > 8 && ui_font_width_as_is(TF_BODY, hc, help) > b.w - px * 8) --hc;
				ui_font_text_as_is(scr, TF_BODY, b.x + b.w / 2, uy, hc, help, sel || lit ? C_TEXT : C_DIM, 0);
			}
		} else if (note) {
			ui_label(scr, b.x + b.w / 2, b.y + b.h * 2 / 5, px * 5, name, C_TEXT);
			ui_font_text(scr, TF_BODY, b.x + b.w / 2, b.y + b.h * 3 / 4, px * 4, note, sel || lit ? C_TEXT : C_DIM, 0);
			if (lit) su_tag(scr, b.x + b.w - px * 4 - tagW, cy, sel);
		} else if (lit && ui_label_width(scr, px * 5, name) / 2 + tagW + px * 7 > b.w / 2 && ui_label_width(scr, px * 5, name) + tagW + px * 13 <= b.w) {
			/* (too long a name to have it beside it in the middle: the name on the left) */
			ui_font_text(scr, TF_BOLD, b.x + px * 5, cy, px * 5, name, C_TEXT, -1);
			su_tag(scr, b.x + b.w - px * 4 - tagW, cy, sel);
		} else if (lit && ui_label_width(scr, px * 5, name) / 2 + tagW + px * 7 > b.w / 2) {
			/* (no room beside it at all: under it) */
			ui_label(scr, b.x + b.w / 2, b.y + b.h * 32 / 100, px * 5, name, C_TEXT);
			su_tag(scr, b.x + (b.w - tagW) / 2, b.y + b.h * 73 / 100, sel);
		} else {
			ui_label(scr, b.x + b.w / 2, cy, px * 5, name, C_TEXT);
			if (lit) su_tag(scr, b.x + b.w - px * 4 - tagW, cy, sel);
		}
	}
	/* what goes round them */
	int cap = px * 4;
	const char* later = NULL; /* where to change the step's settings later, and its line's middle */
	int laterY = 0;
	if (s->step == 2) {
		SDL_Rect a = s->items[0].r, z = s->items[s->nItems - 3].r; /* (the size's pair is the last before Back and Next) */
		ui_font_text(scr, TF_BOLD, m, a.y - px * 5, cap, tr("Frame"), C_TEXT, -1);
		if (!ui_ctr_menus()) {
			SDL_Rect c = s->items[2].r;
			ui_font_text(scr, TF_BOLD, m, c.y - px * 5, cap, ui_one_display() ? tr("Screens") : tr("Where the pictures sit"), C_TEXT, -1);
		}
		ui_font_text(scr, TF_BOLD, m, z.y - px * 5, cap, tr("Game screen size"), C_TEXT, -1);
		if (ui_ctr_menus() || !ui_one_display()) su_hint(scr, m, z.y + z.h + px * 8, cap, cfg, HK_SWAP, tr("Swap the screens in a game with"));
		later = ui_ctr_menus() ? N_("Change this later in the Layout menu.") : N_("You can change your screen layout later in the Layout menu."); /* (the 3DS: one short line fits) */
		laterY = z.y + z.h + px * (ui_ctr_menus() ? 15 : ui_one_display() ? 8 : 17);
	} else if (s->step == 3) {
		SDL_Rect a = s->items[2].r;
		if (!ui_ctr_menus()) su_hint(scr, m, a.y + a.h + px * 8, cap, cfg, HK_SHADER, tr("Change the look in a game with")); /* (the 3DS: no shaders) */
		later = ui_ctr_menus() ? N_("You can change scaler settings later in the Display menu.") : N_("You can change shader and scaler settings later in the Display menu.");
		laterY = a.y + a.h + px * (ui_ctr_menus() ? 8 : 17);
		/* one display: the look's picture under the choices (with two, it's on the other screen) */
		if (oneScreen) {
			int y0 = a.y + a.h + px * 26, y1 = r.h - px * 22;
			if (y1 - y0 > px * 30) su_look_picture(s, scr, (SDL_Rect) { m, y0, r.w - m * 2, y1 - y0 });
		}
	} else if (s->step == 4) {
		su_pages_words(scr, s->items[1].r.y + s->items[1].r.h + px * 4, su_pages_how, true);
	} else if (s->step == 5 && s->nItems > 2) {
		later = ui_ctr_menus() ? N_("Change this and hotkeys later in the Controls menu.") : N_("You can change hotkeys and other settings like this later in the Controls menu.");
		laterY = s->items[0].r.y + s->items[0].r.h + px * 8;
	} else if (s->step == 5) {
		su_pix_icon(scr, suIconFinger, r.w / 2, px * 60, px * 3, su_ink());
		su_wrap_centred(scr, TF_BOLD, r.w / 2, px * 84, r.w - m * 4, px * 5, tr("Tap the screen during a game to pause it."), C_TEXT, true);
	} else if (s->step == SU_GAMES) {
		SDL_Rect a = s->items[s->nItems - 4].r; /* (the pair before Back and Next) */
		ui_font_text(scr, TF_BOLD, m, a.y - px * 5, cap, tr("Games shown"), C_TEXT, -1);
		int y = s->items[s->nItems - 3].r.y + a.h + px * 7;
		if (s->dirNote[0]) ui_font_wrap(scr, TF_BODY, m, y - cap, r.w - m * 2, cap, s->dirNote, C_GOLD);
		else later = N_("You can change your folders and these choices later in the System menu."), laterY = y;
	} else if (s->step == SU_R_BAR) {
		/* the quick bar as a game draws it, over a picture, at whole pixels; the swipe's arrow beside it */
		/* (the 3DS: the picture at its own size, just under the step line; "Or press" beside Back and Next) */
		bool ctr = ui_ctr_menus() && !oneScreen;
		int top = oneScreen ? px * 34 : ctr ? px * 6 : px * 14, room = ctr ? r.h - top - px * 20 : r.h - top - px * 50;
		int k = SDL_max(1, SDL_min((r.w - m * 2) / 240, room / 160));
		int bw = 240 * k, bh = 160 * k;
		if (bw > r.w - m * 2 || bh > room) bw = SDL_min(r.w - m * 2, room * 3 / 2), bh = bw * 2 / 3;
		SDL_Rect a = { r.w / 2 - bw / 2, top, bw, bh };
		su_bar_picture(s, scr, a);
		int ax = a.x + a.w + px * 8, ay = a.y + a.h - px * 4;
		if (ax + px * 8 < r.w) {
			for (int k2 = 0; k2 < px * 5; ++k2) ui_fill(scr, (SDL_Rect) { ax - k2, ay - px * 14 + k2, k2 * 2 + 1, 1 }, su_ink());
			ui_fill(scr, (SDL_Rect) { ax - px, ay - px * 9, px * 2, px * 9 }, su_ink());
		}
		int hw = su_hotkey(scr, 0, 0, px * 7, cfg, HK_BAR, false);
		if (hw) {
			int ow = ui_font_width(TF_BODY, cap, tr("Or press")) + px * 2;
			int x = r.w / 2 - (ow + hw) / 2, y = a.y + a.h + px * 10;
			if (ctr) x = m, y = s->items[0].r.y + s->items[0].r.h / 2;
			ui_font_text(scr, TF_BODY, x, y, cap, tr("Or press"), C_DIM, -1);
			su_hotkey(scr, x + ow, y, px * 7, cfg, HK_BAR, true);
		}
	} else if (s->step == SU_R_LIST) {
		/* the game list: two games and a third, Y on the first */
		int top = oneScreen ? px * 34 : SDL_max(px * 16, (r.h - px * 20 - px * 72) / 2), w = SDL_min(r.w - m * 2, px * 150);
		su_list_picture(s, scr, (SDL_Rect) { r.w / 2 - w / 2, top, w, r.h - top - px * 34 });
	} else if (s->step == SU_R_BUG) {
		int w = SDL_min(r.w - m * 2, (int) (px * 260));
		int top = oneScreen ? su_wrap_centred(scr, TF_BODY, r.w / 2, px * 20, r.w - m * 4, cap, tr(su_report_words), C_DIM, true) + px * 4 : (int) m;
		su_report_picture(s, scr, (SDL_Rect) { r.w / 2 - w / 2, top, w, s->items[0].r.y - px * 5 - top });
	}
	if (later) {
		/* (a little smaller to stay on one line, else on as many as it needs) */
		const char* t = tr(later);
		int lc = cap, room = r.w - m * 2;
		while (lc > SDL_max(8, cap * 3 / 4) && ui_font_width_as_is(TF_BODY, lc, t) > room) --lc;
		if (ui_font_width_as_is(TF_BODY, lc, t) <= room) ui_font_text_as_is(scr, TF_BODY, m, laterY, lc, t, C_DIM, -1);
		else ui_font_wrap(scr, TF_BODY, m, laterY - lc, room, lc, t, C_DIM);
	}
	if (s->onePic.w) su_step_picture(s, scr, s->onePic);
	if (oneScreen) {
		/* (no other screen: the title over the choices) */
		if (s->step == SU_GAMES) su_fit_text(scr, TF_BOLD, m, px * 23, px * 7, r.w - m * 2, tr(su_title(s)), C_TEXT, true);
		else if (!s->onePic.w || s->step == 4) ui_font_text(scr, TF_BOLD, m, s->step >= SU_SETUP ? px * 11 : px * 23, px * 7, tr(su_title(s)), C_TEXT, -1);
		if (s->step == 4) su_pages_words(scr, px * 30, su_pages_what, true);
		if (s->step == SU_R_BAR || s->step == SU_R_LIST)
			su_wrap_centred(scr, TF_BODY, r.w / 2, px * 22, r.w - m * 4, cap, s->step == SU_R_BAR ? tr("Swipe up from the bottom edge for the quick bar.") : tr("Press Y on a game, or hold it, for its per-game settings."), C_DIM, true);
	}
}

/* HW-18: the New 3DS skips How do you play (its own buttons, always: their settings keep their defaults), and
 * Your screens asks only for the frame (its two screens are fixed: no placement) */
static bool su_skipped(int step) {
#ifdef __wasi__
	if (step == SU_GAMES) return true; /* (the web player's games are the ones it's given: no folders) */
#endif
	return ui_ctr_menus() && (step == 1 || step == SU_GAMES); /* (GBA games only, in the one folder) */
}
static int su_next(int step, int dir) {
	do step += dir;
	while (step > 0 && step < SU_STEPS - 1 && su_skipped(step));
	return step;
}
static void su_theme_buttons(Setup* s, int scr, int by);
static void su_draw_bottom(Setup* s, int scr, bool oneScreen) {
	SDL_Rect r = screens[scr].rect;
	float px = su_px(scr), m = px * 6;
	ui_backdrop(scr, (SDL_Rect) { 0, 0, r.w, r.h });
	s->topHit[0] = s->topHit[1] = (SDL_Rect) { 0, 0, 0, 0 };
	if (s->step < SU_SETUP) {
		/* a dot per step, then "First-time setup, step N of 7" (the reminders after it have neither) */
		int cy = px * 9, d = px * 2, x = m;
		int shown = 0, at = 0;
		for (int i = 0; i < SU_SETUP; ++i) {
			if (su_skipped(i)) continue;
			++shown;
			if (i <= s->step) at = shown;
			int dd = i == s->step ? d * 2 : d;
			ui_fill_round(scr, (SDL_Rect) { x, cy - dd / 2, dd, dd }, i <= s->step ? su_ink() : C_DIM, dd / 2);
			x += dd + px * 2;
		}
		char head[120];
		snprintf(head, sizeof(head), tr("First-time setup, step %d of %d"), at, shown);
		ui_font_text(scr, TF_BOLD, x + px * 3, cy, px * 4, head, C_TEXT, -1);
		if (oneScreen) su_theme_buttons(s, scr, cy); /* (no other screen for them) */
	}
	su_draw_keys(s, scr, oneScreen);
}

/* step 3's picture: this device's two screens, the bezel round each as the choices put it */
static void su_screens_picture(Setup* s, int scr, SDL_Rect box) {
	int frame = s->choice[2][0] == 1, place = s->choice[2][1] == 1 && !ui_ctr_menus(), full = s->choice[2][2] == 1;
	int key = 1 + frame * 2 + place * 4 + (ui_theme_light() ? 8 : 0) + full * 16;
	int tw = screens[0].rect.w + screens[1].rect.w, th = SDL_max(screens[0].rect.h, screens[1].rect.h);
	(void) tw;
	/* stacked as on the device: the top screen over the bottom one */
	int sh0 = screens[0].rect.h, sh1 = screens[1].rect.h;
	float k = SDL_min((float) box.h / (sh0 + sh1 + box.h / 16), (float) box.w / SDL_max(screens[0].rect.w, screens[1].rect.w));
	(void) th;
	if (key != s->scrKey) {
		for (int i = 0; i < 2; ++i) ui_free_image(s->scrTex[i]);
		for (int i = 0; i < 2; ++i) {
			int w = (int) (screens[i].rect.w * k), h = (int) (screens[i].rect.h * k);
			if (w < 8 || h < 8) continue;
			/* the picture as the size chosen puts it on this screen (owner, Dec 25): Pixel perfect, the largest whole
			 * multiple of 240 x 160 the screen takes, at least 1; Full width, the screen's width (its height where that's less) */
			int sw = screens[i].rect.w, shh = screens[i].rect.h, n = SDL_max(1, SDL_min(sw / 240, shh / 160));
			int rw = full ? sw : 240 * n, rh = full ? sw * 2 / 3 : 160 * n;
			if (full && rh > shh) rh = shh, rw = shh * 3 / 2;
			int pw = SDL_max(1, (int) (rw * k + 0.5f)), ph = SDL_max(1, (int) (rh * k + 0.5f));
			if (pw > w) pw = w;
			if (ph > h) ph = h;
			int py = (h - ph) / 2;
			if (place) py = i == 0 ? h - ph : 0; /* (against the hinge, as Close to the hinge puts it) */
			SDL_Rect pic = { (w - pw) / 2, py, pw, ph };
			SDL_Surface* sf = NULL;
			uint32_t inner = (uint32_t) strtoul(s->cfg->bezelInner, NULL, 16), outer = (uint32_t) strtoul(s->cfg->bezelOuter, NULL, 16);
			if (frame) sf = bezel_surface(w, h, pic, i == 1, inner, outer, s->cfg->bezelLogo);
			if (!sf) {
				sf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
				if (!sf) continue;
				SDL_FillRect(sf, NULL, SDL_MapRGBA(sf->format, 0, 0, 0, 255));
			}
			/* the picture: sky and ground on the game's screen, a plain field on the other (not any game's graphics) */
			SDL_Rect sky = pic, ground = pic;
			bool gameHere = (i == 0) != (s->cfg->swap != 0);
			if (gameHere) {
				sky.h = pic.h * 2 / 3, ground.y = pic.y + sky.h, ground.h = pic.h - sky.h;
				SDL_FillRect(sf, &sky, SDL_MapRGBA(sf->format, 104, 176, 240, 255));
				SDL_FillRect(sf, &ground, SDL_MapRGBA(sf->format, 96, 168, 72, 255));
			} else {
				SDL_FillRect(sf, &pic, SDL_MapRGBA(sf->format, 72, 140, 88, 255));
			}
			ui_load_surface(sf, s->scrTex[i], &s->scrW[i], &s->scrH[i], true);
		}
		s->scrKey = key;
	}
	int gap = box.h / 16, total = (int) (sh0 * k) + gap + (int) (sh1 * k);
	int y = box.y + (box.h - total) / 2;
	for (int i = 0; i < 2; ++i) {
		int w = (int) (screens[i].rect.w * k), h = (int) (screens[i].rect.h * k);
		SDL_Rect a = { box.x + (box.w - w) / 2, y, w, h };
		ui_fill_round(scr, (SDL_Rect) { a.x - 3, a.y - 3, a.w + 6, a.h + 6 }, (SDL_Color) { 40, 40, 48, 255 }, 6);
		if (s->scrTex[i][0] || s->scrTex[i][1]) ui_image(scr, s->scrTex[i], s->scrW[i], s->scrH[i], "stretch", &a);
		y += h + gap;
	}
}

/* Dark / Light (Y) and the menu colour (X), from the right edge, centred on by */
static void su_theme_buttons(Setup* s, int scr, int by) {
	SDL_Rect r = screens[scr].rect;
	float px = su_px(scr), m = px * 6, h = px * 9;
	int d = h, x = r.w - m - d;
	SDL_Color acc = ui_accent_color(AC_LIT_MID);
	ui_fill_round(scr, (SDL_Rect) { x - px / 2, by - d / 2 - px / 2, d + px, d + px }, C_TEXT, (d + px) / 2);
	ui_fill_round(scr, (SDL_Rect) { x, by - d / 2, d, d }, acc, d / 2);
	s->topHit[1] = (SDL_Rect) { x - px * 2, by - d / 2 - px * 2, d + px * 4, d + px * 4 };
	x -= px * 2 + d * 3 / 4;
	draw_letter_btn(scr, x, by - d * 3 / 8, d * 3 / 4, "X");
	const char* th = ui_theme_light() ? tr("Light") : tr("Dark");
	int lc = ui_ctr_menus() ? 8 : px * 4;
	int tw = ui_label_width(scr, lc, th) + px * 8;
	x -= px * 5 + tw;
	ui_key(scr, (SDL_Rect) { x, by - h / 2, tw, h }, h / 2, KEY_PLAIN);
	ui_label(scr, x + tw / 2, by, lc, th, C_TEXT);
	s->topHit[0] = (SDL_Rect) { x, by - h / 2, tw, h };
	x -= px * 2 + d * 3 / 4;
	draw_letter_btn(scr, x, by - d * 3 / 8, d * 3 / 4, "Y");
}

static void su_draw_top_text(Setup* s, int scr) {
	SDL_Rect r = screens[scr].rect;
	float px = su_px(scr), m = px * 6;
	bool pic = s->step == 2;
	int logoH = px * (pic ? 26 : 40);
	int lw = brandW[BRAND_LOGO] && brandH[BRAND_LOGO] ? brandW[BRAND_LOGO] * logoH / brandH[BRAND_LOGO] : logoH * 3;
	int cx = pic ? m + lw / 2 + px * 4 : r.w / 2;
	int ly = s->step == 0 ? px * 16 : s->step == SU_R_BUG ? px * 24 : s->step == SU_GAMES ? px * 20 : px * 40;
	if (pic) ly = px * 48;
	draw_brand(scr, BRAND_LOGO, cx - lw / 2, ly, logoH);
	int ty = ly + logoH + px * 4;
	if (pic) {
		ui_font_text(scr, TF_BOLD, cx - lw / 2 + px * 2, ty + px * 4, px * 7, tr(su_title(s)), C_TEXT, -1);
		SDL_Rect box = { cx + lw / 2 + px * 8, px * 8, r.w - (cx + lw / 2 + px * 8) - m, r.h - px * 30 };
		su_screens_picture(s, scr, box);
	} else {
		int maxW = r.w - m * 4;
		const char* t = s->step == SU_R_BAR ? tr("Swipe up from the bottom edge for the quick bar")
		              : s->step == SU_R_LIST ? tr("Press Y on a game for its per-game settings") : tr(su_title(s));
		int y = su_wrap_centred(scr, TF_BOLD, r.w / 2, ty, maxW, px * 8, t, C_TEXT, true);
		if (s->step == SU_GAMES) {
			su_games_picture(s, scr, (SDL_Rect) { m * 3, y + (int) (px * 8), r.w - m * 6, r.h - y - (int) (px * 30) });
		} else if (s->step == SU_R_BUG) {
			su_wrap_centred(scr, TF_BODY, r.w / 2, y + px * 4, maxW, ui_ctr_menus() ? 9 : px * 4, tr(su_report_words), C_DIM, true);
		} else if (s->step == 0) {
			la_words(scr, y + px * 6, px * 6, r.w - px * 24, true);
		}
	}
}

/* step 5: the logo and the title beside the example pages, what they are under both */
static void su_draw_top_pages(Setup* s, int scr) {
	SDL_Rect r = screens[scr].rect;
	float px = su_px(scr), m = px * 8;
	int room = r.h - px * 18, th = su_pages_words(scr, 0, su_pages_what, false);
	SDL_Rect a = su_page_rect((SDL_Rect) { 0, 0, SDL_max(240, r.w * 58 / 100), SDL_min(room - th - px * 18, r.h * 60 / 100) });
	a.x = r.w - m - a.w, a.y = (room - a.h - px * 8 - th) / 2 + px;
	su_pages_picture(s, scr, a);
	su_screen_words(scr, (SDL_Rect) { m, a.y, a.x - m - px * 6, a.h }, true, tr(su_title(s)));
	su_pages_words(scr, a.y + a.h + px * 8, su_pages_what, true);
}

static void su_draw_top(Setup* s, int scr) {
	SDL_Rect r = screens[scr].rect;
	float px = su_px(scr), m = px * 6;
	ui_backdrop(scr, (SDL_Rect) { 0, 0, r.w, r.h });
	load_brand();
	if (s->step == 3) {
		/* the picture alone: it has the logo and the step's question in it */
		su_look_picture(s, scr, (SDL_Rect) { m, px * 8, r.w - m * 2, r.h - px * 30 });
	} else if (s->step == 4) {
		su_draw_top_pages(s, scr);
	} else if (s->step == 1 || s->step == 5) {
		su_device_picture(s, scr, (SDL_Rect) { 0, 0, r.w, r.h }, px * 17);
	} else {
		su_draw_top_text(s, scr);
	}
	/* the bottom: the GitHub address, then, in setup, Dark / Light (Y) and the menu colour (X) */
	int by = r.h - px * 10;
	{
		int vpx = SDL_max(1, px / 2);
		const char* gh = "github.com/kyannon/gba-ds";
		pix_line(scr, r.w / 2 - pixfont_width(&pixfont_large, gh) * vpx / 2, by - vpx * pixfont_large.cap / 2, vpx, gh, C_DIM, false);
	}
	if (s->step < SU_SETUP) su_theme_buttons(s, scr, by);
}

static void su_open_step(Setup* s, int step, int scr, bool oneScreen) {
	s->step = step;
	if (step == SU_GAMES && !s->counted) {
		for (int i = 0; i < SYS_COUNT; ++i) su_count(s, i); /* (every system's: what there is to turn on) */
		s->counted = true;
	}
	su_layout(s, scr, oneScreen);
	s->sel = su_first(s);
	s->openedAt = SDL_GetTicks();
	if (step < SU_SETUP) fprintf(stderr, "setup: step %d\n", step + 1);
	else fprintf(stderr, "setup: reminder %d\n", step - SU_SETUP + 1);
}

static void su_finish(Setup* s, bool skipped) {
	Config* cfg = s->cfg;
	snprintf(cfg->language, sizeof(cfg->language), "%s", s->code[s->choice[0][0]]);
	cfg->languageAsked = cfg->setupDone = true;
	char path[1100];
	mkdirs(cfg->stateDir);
	snprintf(path, sizeof(path), "%s/prefs.cfg", cfg->stateDir);
	const char* kv[3][2] = { { "language", cfg->language }, { "language_asked", "1" }, { "setup_done", "1" } };
	config_kv_update(path, "# written by gba-ds's menus; overrides gba-ds.cfg", 3, kv);
	fprintf(stderr, "language: kept %s (%s)\n", cfg->language, la_code_in_use(s, s->choice[0][0]));
	fprintf(stderr, "setup: %s\n", skipped ? "skipped" : "done");
}

/* First-time setup (GEN-18): a first install or one that never had it, before the game list or the first pause,
 * and System > Run setup again. Until it ends, language_asked = 0 stays in prefs.cfg. */
void library_setup(Config* cfg) {
	static Setup st;
	Setup* s = &st;
	for (int i = 0; i < 2; ++i) ui_free_image(s->scrTex[i]), ui_free_image(i ? s->barTex : s->turnTex);
	ui_free_image(s->lookTex), ui_free_image(s->frameTex);
	for (int i = 0; i < 2; ++i) ui_free_image(s->artTex[i]);
	for (int i = 0; i < SU_PAGES; ++i) ui_free_image(s->pageTex[i]);
	memset(s, 0, sizeof(*s));
	s->cfg = cfg;
	s->firstRun = !cfg->languageAsked;
	s->code[s->nLang] = "auto", s->lang[s->nLang++] = -1;
	s->code[s->nLang] = "en", s->lang[s->nLang++] = -1;
	for (int i = 0; i < i18nLangCount && s->nLang < LA_MAX - 1; ++i) {
		if (i18nLangs[i].status == I18N_TEST) continue;
		s->code[s->nLang] = i18nLangs[i].code, s->lang[s->nLang++] = i;
	}
	for (int i = 0; i < s->nLang; ++i)
		if (!strcmp(s->code[i], cfg->language)) s->langStart = i;
	s->choice[0][0] = s->langStart;
	/* step 2: what this device offers (GEN-18) */
#if defined(__wasi__)
	s->offered[SU_PLAY_PAD] = s->offered[SU_PLAY_TOUCH] = true;
	int own = 0;
#else
	s->offered[SU_PLAY_BUTTONS] = s->offered[SU_PLAY_PAD] = true;
	int own = 1;
#endif
	for (int i = SDL_NumJoysticks() - 1; i >= own; --i) {
		const char* nm = SDL_IsGameController(i) ? SDL_GameControllerNameForIndex(i) : SDL_JoystickNameForIndex(i);
		if (nm && nm[0]) {
			snprintf(s->padName, sizeof(s->padName), "%s", nm);
			break;
		}
	}
	su_read(s);
	fprintf(stderr, "setup: started (%s), language %s (%s)\n", s->firstRun ? "first run" : "run again", cfg->language, i18n_code());
	fprintf(stderr, "language: asking (first run), now %s (%s)\n", cfg->language, i18n_code());

	bool done = false, skipped = false, waitRelease = true;
	Uint32 releasedAt = 0;
	int shownStep = -1; /* the step on screen, and since when */
	int shownFrames = 0;
	Uint32 shownAt = 0;
	enum UiFace faceWas = ui_face_now();
	ui_face(UI_FACE_MENU); /* (GEN-19: a menu, over the whole of one display) */
	int scr = ui_touch_screen(), top = ui_other_screen();
	su_open_step(s, 0, scr, top == scr);
	while (!done) {
		if (!ui_events()) break;
		ui_tick();
		ui_read_buttons();
		Uint32 now = SDL_GetTicks();
		scr = ui_touch_screen(), top = ui_other_screen();
		bool oneScreen = top == scr;
		su_layout(s, scr, oneScreen);
		su_dir_poll(s);
		int act = -1, go = 0; /* act: an item pressed; go: +1 Next, -1 Back */
		/* A step takes no choice, Next or Back until it has been up for a moment: a second press, or a tap
		 * waiting from while its pictures were made, went through a step nobody saw (a Thor, Dec 29, 2026) */
		const bool settled = s->step == shownStep && shownFrames >= SU_SETTLE_FRAMES && now - shownAt >= SU_SETTLE_MS;
		bool themeTap = false, colorTap = false;
		Pointer pt;
		while (ui_next_pointer(&pt)) {
			if (pt.kind != 1) continue;
			SDL_Point q = { pt.x, pt.y };
			if (pt.screen == top && SDL_PointInRect(&q, &s->topHit[0])) themeTap = true;
			else if (pt.screen == top && SDL_PointInRect(&q, &s->topHit[1])) colorTap = true;
			else if (pt.screen == scr) {
				for (int i = 0; i < s->nItems; ++i)
					if (settled && SDL_PointInRect(&q, &s->items[i].r)) s->sel = i, act = i;
			}
		}
		if (waitRelease) {
			if (ui_released(&releasedAt, now)) waitRelease = false;
		} else {
			if (btn_pressed(B_UP)) su_move(s, 0, -1);
			if (btn_pressed(B_DOWN)) su_move(s, 0, 1);
			if (btn_pressed(B_LEFT)) su_move(s, -1, 0);
			if (btn_pressed(B_RIGHT)) su_move(s, 1, 0);
			if (settled && btn_pressed(B_A)) act = s->sel;
			if (settled && btn_pressed(B_START)) go = 1;
			if (settled && btn_pressed(B_B) && s->step > 0 && s->step != SU_SETUP) go = -1;
			if (btn_pressed(B_Y) && s->step < SU_SETUP) themeTap = true;
			if (btn_pressed(B_X) && s->step < SU_SETUP) colorTap = true;
		}
		if (themeTap) {
			cfg->lightTheme = !cfg->lightTheme;
			setting_changed(cfg, config_setting("theme"));
		}
		if (colorTap) {
			const Setting* sa = config_setting("accent");
			config_setting_step(cfg, sa, 1);
			setting_changed(cfg, sa);
		}
		if (act >= 0 && act < s->nItems) {
			SuItem* it = &s->items[act];
			if (it->kind == SU_ITEM_NEXT) go = 1;
			else if (it->kind == SU_ITEM_BACK) go = s->step == 0 ? 2 : -1;
			else if (it->kind == SU_ITEM_FOLDER) su_dir_pick(s, it->value), waitRelease = true;
			else if (it->kind == SU_ITEM_SYSTEM) {
				s->dirNote[0] = 0;
				if (s->on[it->value]) s->on[it->value] = false;
				else if (s->dirThere[it->value]) s->on[it->value] = true;
				else su_dir_pick(s, it->value), waitRelease = true;
			} else if (s->step == 0) {
				if (it->value == s->choice[0][0]) go = 1; /* (A on the language picked keeps it) */
				else {
					s->choice[0][0] = it->value;
					i18n_set(s->code[it->value]);
					ui_language_changed();
				}
			} else {
				s->choice[s->step][it->group] = it->value;
			}
		}
		if (go == 2) {
			done = skipped = true;
		} else if (go == 1) {
			su_write(s);
			/* (setup ends with step 7: closing the app on a reminder doesn't bring it back) */
			if (su_last(s->step)) su_finish(s, false);
			if (s->step == SU_STEPS - 1) done = true;
			else su_open_step(s, su_next(s->step, 1), scr, oneScreen);
		} else if (go == -1 && s->step > 0) {
			su_open_step(s, su_next(s->step, -1), scr, oneScreen);
		}
		if (done) break;
		ui_clear();
		if (!oneScreen) su_draw_top(s, top);
		su_draw_bottom(s, scr, oneScreen);
		ui_present();
		if (shownStep != s->step) shownStep = s->step, shownFrames = 0, shownAt = SDL_GetTicks();
		++shownFrames;
		SDL_Delay(15);
	}
	ui_face(faceWas);
	for (int i = 0; i < 2; ++i) ui_free_image(s->scrTex[i]), ui_free_image(i ? s->barTex : s->turnTex);
	ui_free_image(s->lookTex), ui_free_image(s->frameTex);
	for (int i = 0; i < 2; ++i) ui_free_image(s->artTex[i]);
	for (int i = 0; i < SU_PAGES; ++i) ui_free_image(s->pageTex[i]);
	if (!done && s->step < SU_SETUP) { /* (the app closed: asked again next time) */
		i18n_set(cfg->language);
		ui_language_changed();
		return;
	}
	if (skipped) su_finish(s, true);
	/* the press that ended it shouldn't do anything after */
	ui_read_buttons();
	ui_read_buttons();
}

/* ---- the button layout, asked the first time a game that has two is played (GEN-32) ----
 * The other screen has the game's logo, the touch screen the two layouts as keys and Play game. Left / Right
 * (or a tap) pick a layout, A goes on to Play game, A there or START starts. Not in the web build (as the
 * language question: a visitor whose browser keeps nothing would be asked every time). GBADS_CONTROLS_ASK=0
 * in the environment turns it off for tests (regress.py, but for the cases about it). */
bool library_controls_ask_built(void) {
#if defined(__wasi__)
	return false;
#else
	const char* env = getenv("GBADS_CONTROLS_ASK");
	return !env || env[0] != '0';
#endif
}

enum { CA_GBA, CA_ALT, CA_PLAY, CA_COUNT };
enum { CA_ART_GBA, CA_ART_SNES, CA_ART_PS, CA_ART_STICKS };
#define CA_ART_W 300 /* the pictures' own units: a quarter of the layout's */
#define CA_ART_H 224

/* the layout's unit: 1/192 of a 4:3 screen that fits in this one (4 px on the RG DS Plus) */
/* a centred line shrunk to fit maxW (the language question's, which first-time setup replaced: kept for GEN-32's) */
static void la_line(int scr, int font, int cx, int cy, int cap, int maxW, const char* text, SDL_Color c, bool asIs) {
	int w = asIs ? ui_font_width_as_is(font, cap, text) : ui_font_width(font, cap, text);
	if (w > maxW && w > 0) cap = cap * maxW / w;
	if (asIs) ui_font_text_as_is(scr, font, cx, cy, cap, text, c, 0);
	else ui_font_text(scr, font, cx, cy, cap, text, c, 0);
}

static float ca_unit(int scr) {
	SDL_Rect r = screens[scr].rect;
	return SDL_min(r.h / 192.0f, r.w / 256.0f);
}

/* a box of the 256 x 192 layout, centred on the screen */
static SDL_Rect ca_box(int scr, float x, float y, float w, float h) {
	SDL_Rect r = screens[scr].rect;
	float u = ca_unit(scr), ox = (r.w - 256 * u) / 2, oy = (r.h - 192 * u) / 2;
	return (SDL_Rect) { (int) (ox + x * u), (int) (oy + y * u), (int) (w * u), (int) (h * u) };
}

static SDL_Rect ca_rect(int scr, int i) {
	if (i == CA_PLAY) return ca_box(scr, 71, 159, 114, 19);
	return ca_box(scr, i == CA_GBA ? 14 : 131, 47, 111, 86);
}

static bool ca_near_line(float x, float y, float x0, float y0, float x1, float y1, float half) {
	float dx = x1 - x0, dy = y1 - y0;
	float t = SDL_clamp(((x - x0) * dx + (y - y0) * dy) / (dx * dx + dy * dy), 0.0f, 1.0f);
	float ex = x - x0 - t * dx, ey = y - y0 - t * dy;
	return ex * ex + ey * ey <= half * half;
}

/* what's at a point of a picture: 0 nothing, 1 a button, 2 the mark on it (the letters are text, drawn over it) */
static int ca_art_at(int art, float x, float y) {
	if (art == CA_ART_GBA) {
		float m = x < CA_ART_W / 2 ? x : CA_ART_W - x; /* (R is L mirrored) */
		if (m >= 12 && m <= 116 && y >= 14 && y <= 62) {
			float dx = 42 - m, dy = 44 - y;
			if (dx <= 0 || dy <= 0 || dx * dx + dy * dy <= 900) return 1; /* (the outer corner rounded) */
		}
		float bx = x - 104, by = y - 164, ax = x - 202, ay = y - 132;
		return bx * bx + by * by <= 1600 || ax * ax + ay * ay <= 1600;
	}
	if (art == CA_ART_STICKS) {
		/* two sticks from above: a ring, the cap in it with an arrow's marks: four ways on the left, two on the right */
		const float m = x < CA_ART_W / 2 ? 74 : CA_ART_W - 74, dx = x - m, dy = y - 112, d2 = dx * dx + dy * dy;
		if (d2 > 66 * 66) return 0;
		if (d2 > 58 * 58) return 1;
		if (d2 > 46 * 46) return 0;
		const float ax = fabsf(dx), ay = fabsf(dy);
		const bool side = ax >= 18 && ax <= 34 && ay <= (34 - ax) * 0.9f, up = ay >= 18 && ay <= 34 && ax <= (34 - ay) * 0.9f;
		return side || (up && x < CA_ART_W / 2) ? 2 : 1;
	}
	static const float at[4][2] = { { 150, 38 }, { 76, 112 }, { 224, 112 }, { 150, 186 } }; /* top, left, right, bottom */
	for (int i = 0; i < 4; ++i) {
		float dx = x - at[i][0], dy = y - at[i][1], d2 = dx * dx + dy * dy;
		if (d2 > 36 * 36) continue;
		if (art != CA_ART_PS) return 1;
		bool mark = false;
		switch (i) {
		case 0: /* triangle */
			mark = ca_near_line(dx, dy, 0, -19, 18, 12, 3) || ca_near_line(dx, dy, 18, 12, -18, 12, 3) || ca_near_line(dx, dy, -18, 12, 0, -19, 3);
			break;
		case 1: { /* square */
			float a = SDL_max(fabsf(dx), fabsf(dy));
			mark = a >= 12 && a <= 18;
			break;
		}
		case 2: /* circle */
			mark = d2 >= 14 * 14 && d2 <= 20 * 20;
			break;
		default: /* cross */
			mark = ca_near_line(dx, dy, -14, -14, 14, 14, 3) || ca_near_line(dx, dy, 14, -14, -14, 14, 3);
		}
		return mark ? 2 : 1;
	}
	return 0;
}

/* the same with a line in the marks' colour round each button (white buttons on a pale key: the light theme's, the dark theme's selected one) */
static int ca_art_lined_at(int art, float x, float y) {
	static const float d[8][2] = { { 5, 0 }, { -5, 0 }, { 0, 5 }, { 0, -5 }, { 3.5f, 3.5f }, { -3.5f, 3.5f }, { 3.5f, -3.5f }, { -3.5f, -3.5f } };
	int at = ca_art_at(art, x, y);
	for (int i = 0; i < 8 && at == 1; ++i)
		if (!ca_art_at(art, x + d[i][0], y + d[i][1])) at = 2;
	return at;
}

static const SDL_Color CA_BUTTON = { 255, 255, 255, 255 }, CA_MARK = { 19, 32, 95, 255 };

/* a picture w x h, its edges smoothed (4 x 4 points to a pixel) */
static bool ca_art_make(int art, int w, int h, bool lined, SDL_Texture* tex[2]) {
	const SDL_Color button = CA_BUTTON, mark = CA_MARK;
	SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
	if (!s) return false;
	for (int y = 0; y < h; ++y) {
		uint8_t* p = (uint8_t*) s->pixels + y * s->pitch;
		for (int x = 0; x < w; ++x, p += 4) {
			int n[3] = { 0, 0, 0 };
			for (int k = 0; k < 16; ++k) {
				float ax = (x + (k % 4 + 0.5f) / 4) * CA_ART_W / w, ay = (y + (k / 4 + 0.5f) / 4) * CA_ART_H / h;
				++n[lined ? ca_art_lined_at(art, ax, ay) : ca_art_at(art, ax, ay)];
			}
			int in = n[1] + n[2];
			if (!in) {
				p[0] = p[1] = p[2] = p[3] = 0;
				continue;
			}
			p[0] = (uint8_t) ((button.r * n[1] + mark.r * n[2]) / in);
			p[1] = (uint8_t) ((button.g * n[1] + mark.g * n[2]) / in);
			p[2] = (uint8_t) ((button.b * n[1] + mark.b * n[2]) / in);
			p[3] = (uint8_t) (in * 255 / 16);
		}
	}
	int tw, th;
	return ui_load_surface(s, tex, &tw, &th, true);
}

typedef struct {
	const ControlsAsk* q;
	SDL_Texture* logo[2];
	int logoW, logoH;
	bool logoPixel;
	uint32_t logoGen;
	Uint32 since; /* when the question came up */
	int pick, sel; /* the layout picked; the key the buttons are on (pick, or CA_PLAY) */
	int artW, artH;
	SDL_Texture* art[2][2][2]; /* [layout][lined][view] */
} CtlAsk;

static void ca_free(CtlAsk* a) {
	for (int i = 0; i < 2; ++i)
		for (int k = 0; k < 2; ++k) ui_free_image(a->art[i][k]);
	a->artW = a->artH = 0;
}

/* the game's logo (the player's own or a scraped one if there is one, GEN-11), once it's there: a game started
 * straight from the system for the first time has it taken now, in the background */
static void ca_logo_load(const Config* cfg, CtlAsk* a) {
	a->logoGen = logo_generation();
	ui_free_image(a->logo);
	ui_load_logo(cfg, a->q->rom, a->q->code, a->q->crc, a->logo, &a->logoW, &a->logoH, &a->logoPixel);
}

/* where it goes: in the middle of the screen, clear of what's above and below (room: half the height there is);
 * at the size the game draws it, whole pixels, where that fits */
static SDL_Rect ca_logo_rect(int scr, const CtlAsk* a, int maxW, int room) {
	SDL_Rect r = screens[scr].rect;
	float k = SDL_min((float) maxW / a->logoW, room * 2.0f / a->logoH);
	if (a->logoPixel) {
		int whole = SDL_max(1, SDL_min(r.w / GBA_W, r.h / GBA_H));
		if (k >= 1) k = SDL_min(whole, (int) k);
	} else {
		k = SDL_min(k, SDL_min(r.w * 0.76f / a->logoW, r.h * 0.4f / a->logoH));
	}
	int w = (int) (a->logoW * k), h = (int) (a->logoH * k);
	return (SDL_Rect) { (r.w - w) / 2, (r.h - h) / 2, w, h };
}

/* a line, or two about as long as each other where one doesn't fit maxW; centred on cy */
static void ca_lines(int scr, int cx, int cy, int cap, int lineH, int maxW, const char* text, SDL_Color c) {
	const char* t = tr(text);
	if (ui_font_width_as_is(TF_BODY, cap, t) <= maxW) {
		ui_font_text_as_is(scr, TF_BODY, cx, cy, cap, t, c, 0);
		return;
	}
	const bool spaces = strchr(t, ' ') != NULL; /* (Chinese and Japanese have none: between any two characters) */
	char one[400], two[400] = "";
	int best = 1 << 30;
	size_t at = 0;
	for (size_t i = 1; t[i]; ++i) {
		if (spaces ? t[i] != ' ' : ((unsigned char) t[i] & 0xC0) == 0x80) continue;
		snprintf(one, sizeof(one), "%.*s", (int) i, t);
		int w = SDL_max(ui_font_width_as_is(TF_BODY, cap, one), ui_font_width_as_is(TF_BODY, cap, t + i + spaces));
		if (w < best) best = w, at = i;
	}
	snprintf(one, sizeof(one), "%.*s", (int) at, t);
	if (at) snprintf(two, sizeof(two), "%s", t + at + spaces);
	la_line(scr, TF_BODY, cx, cy - lineH / 2, cap, maxW, one, c, true);
	la_line(scr, TF_BODY, cx, cy + lineH / 2, cap, maxW, two, c, true);
}

static void ca_draw_top(int scr, const CtlAsk* a) {
	SDL_Rect r = screens[scr].rect;
	float u = ca_unit(scr);
	int m = (int) (u * 6), cap = (int) (u * 5), d = (int) (u * 10);
	ui_fill(scr, (SDL_Rect) { 0, 0, r.w, r.h }, (SDL_Color) { 0, 0, 0, 255 });
	load_brand();
	draw_brand(scr, BRAND_LOGO, m, m, (int) (u * 21));
	int maxW = r.w - m * 4, cy = r.h / 2;
	if (a->logo[0] || a->logo[1]) {
		SDL_Rect l = ca_logo_rect(scr, a, maxW, SDL_min(cy - m - (int) (u * 23), cy - m - d - (int) (u * 4)));
		ui_image(scr, a->logo, a->logoW, a->logoH, "stretch", &l);
	} else if (SDL_GetTicks() - a->since > 10000) {
		/* no logo came: the game's name, what follows a colon on a line of its own */
		char name[160];
		snprintf(name, sizeof(name), "%s", a->q->title);
		char* second = strstr(name, ": ");
		if (second) *second = 0, second += 2;
		la_line(scr, TF_BOLD, r.w / 2, second ? cy - (int) (u * 6) : cy, (int) (u * 9), maxW, name, C_TEXT, true);
		if (second) la_line(scr, TF_BOLD, r.w / 2, cy + (int) (u * 9), (int) (u * 6), maxW, second, C_DIM, true);
	}
	/* the two-stick layout in a line, while it's picked (GEN-38) */
	if (a->q->fps && a->pick == CA_ALT) la_line(scr, TF_BODY, r.w / 2, r.h - m - d * 2, cap, maxW, N_("Left stick: move. Right stick: turn. R1: fire."), C_TEXT, false);
	/* the buttons */
	int by = r.h - m - d / 2, x = m;
	x += draw_brand(scr, BRAND_BTN_A, x, by - d / 2, d) + (int) (u * 2);
	ui_font_text(scr, TF_BOLD, x, by, cap, "Choose", C_TEXT, -1);
	x += ui_font_width(TF_BOLD, cap, "Choose") + (int) (u * 8);
	int sc = (int) (u * 3), pw = ui_font_width_as_is(TF_BOLD, sc, "START") + (int) (u * 5);
	ui_fill_round(scr, (SDL_Rect) { x, by - (int) (u * 4), pw, (int) (u * 8) }, C_TEXT, (int) (u * 4));
	ui_font_text_as_is(scr, TF_BOLD, x + pw / 2, by, sc, "START", (SDL_Color) { 16, 16, 26, 255 }, 0);
	ui_font_text(scr, TF_BOLD, x + pw + (int) (u * 2), by, cap, "Play game", C_TEXT, -1);
}

static void ca_draw(int scr, CtlAsk* a) {
	SDL_Rect r = screens[scr].rect;
	float u = ca_unit(scr);
	int m = (int) (u * 6), cx = r.w / 2, body = SDL_max(7, (int) (u * 5)), maxW = r.w - m * 4;
	ui_fill(scr, (SDL_Rect) { 0, 0, r.w, r.h }, (SDL_Color) { 7, 6, 12, 255 });
	ui_fill_round(scr, (SDL_Rect) { m, m, r.w - m * 2, r.h - m * 2 }, C_HEADER, (int) (u * 4));
	la_line(scr, TF_BOLD, cx, ca_box(scr, 0, 21, 0, 0).y, (int) (u * 9), maxW, N_("Choose your control scheme"), C_TEXT, false);
	la_line(scr, TF_BODY, cx, ca_box(scr, 0, 36, 0, 0).y, body, maxW, N_("You can change this at any time in the quick bar."), (SDL_Color) { 196, 194, 218, 255 }, false);

	int artW = (int) (u * CA_ART_W / 4), artH = (int) (u * CA_ART_H / 4);
	if (artW != a->artW || artH != a->artH) {
		ca_free(a);
		for (int i = 0; i < 2; ++i)
			for (int k = 0; k < 2; ++k)
				ca_art_make(i == CA_GBA ? CA_ART_GBA : a->q->fps ? CA_ART_STICKS : a->q->playstation ? CA_ART_PS : CA_ART_SNES, artW, artH, k == 1, a->art[i][k]);
		a->artW = artW, a->artH = artH;
	}
	static const struct { const char* s; int x, y, cap; } letters[2][4] = {
		{ { "L", 64, 40, 26 }, { "R", 236, 40, 26 }, { "B", 104, 164, 34 }, { "A", 202, 132, 34 } },
		{ { "X", 150, 38, 31 }, { "Y", 76, 112, 31 }, { "A", 224, 112, 31 }, { "B", 150, 186, 31 } },
	};
	for (int i = 0; i < 2; ++i) {
		SDL_Rect b = ca_rect(scr, i);
		bool picked = a->pick == i;
		ui_key(scr, b, (int) (u * 3), a->sel == i ? KEY_SEL : picked ? KEY_LIT : KEY_PLAIN);
		SDL_Rect art = { b.x + (b.w - artW) / 2, b.y + (int) (u * 7), artW, artH };
		SDL_Texture** pic = a->art[i][ui_theme_light() ? !picked : a->sel == i];
		if (pic[0] || pic[1]) ui_image(scr, pic, artW, artH, "stretch", &art);
		if (i == CA_GBA || (!a->q->playstation && !a->q->fps)) {
			for (int k = 0; k < 4; ++k)
				ui_font_text_as_is(scr, TF_BOLD, art.x + letters[i][k].x * artW / CA_ART_W, art.y + letters[i][k].y * artH / CA_ART_H,
				                   letters[i][k].cap * artH / CA_ART_H, letters[i][k].s, CA_MARK, 0);
		}
		la_line(scr, TF_BOLD, b.x + b.w / 2, b.y + b.h - (int) (u * 13), (int) (u * 7), b.w - (int) (u * 8),
		        i == CA_GBA ? N_("Default (GBA)") : a->q->fps ? N_("FPS (two sticks)") : a->q->playstation ? N_("PlayStation") : N_("Super Nintendo"), picked && a->sel != i ? (SDL_Color) { 20, 16, 36, 255 } : C_TEXT, false);
	}
	/* (its room is always there, so nothing moves when it comes up) */
	if (a->pick == CA_ALT)
		ca_lines(scr, cx, ca_box(scr, 0, 147, 0, 0).y, body, (int) (u * 9), maxW,
		         a->q->autoLayout ? N_("This selection overrides your own button mapping, but switches back to your default buttons in menus with button prompts.")
		                          : N_("This selection overrides your own button mapping."), C_TEXT);
	SDL_Rect b = ca_rect(scr, CA_PLAY);
	ui_key(scr, b, (int) (u * 3), a->sel == CA_PLAY ? KEY_SEL : KEY_PLAIN);
	la_line(scr, TF_BOLD, b.x + b.w / 2, b.y + b.h / 2, (int) (u * 6), b.w - (int) (u * 8), N_("Play game"), C_TEXT, false);
}

bool library_controls_ask(const Config* cfg, const ControlsAsk* q, bool* alt) {
	CtlAsk a = { .q = q, .pick = CA_GBA, .sel = CA_GBA, .since = SDL_GetTicks() };
	ca_logo_load(cfg, &a);
	const char* other = q->fps ? "FPS" : q->playstation ? "PlayStation" : "Super Nintendo";
	fprintf(stderr, "controls: asking (first time played), GBA or %s\n", other);
	bool play = false, done = false, waitRelease = true;
	int pressed = -1; /* the key a finger went down on */
	Uint32 releasedAt = 0;
	enum UiFace faceWas = ui_face_now();
	ui_face(UI_FACE_MENU); /* (GEN-19) */
	const bool hadBrand = brandTex[BRAND_LOGO][0] || brandTex[BRAND_LOGO][1];
	while (!done) {
		if (!ui_events()) break;
		ui_tick();
		ui_read_buttons();
		Uint32 now = SDL_GetTicks();
		int scr = ui_touch_screen(), top = ui_other_screen();
		Pointer pt;
		while (ui_next_pointer(&pt)) {
			if (pt.screen != scr || play) continue;
			SDL_Point q = { pt.x, pt.y };
			int on = -1;
			for (int i = 0; i < CA_COUNT; ++i) {
				SDL_Rect b = ca_rect(scr, i);
				if (SDL_PointInRect(&q, &b)) on = i;
			}
			if (pt.kind == 1) {
				pressed = on;
				if (on >= 0) a.sel = on;
				if (on == CA_GBA || on == CA_ALT) a.pick = on;
			} else if (pt.kind == 2) {
				/* (Play game as the finger lifts, so the lift isn't a tap on the game) */
				if (on == CA_PLAY && pressed == CA_PLAY) play = true;
				pressed = -1;
			}
		}
		bool any = false;
		for (int b = 0; b < B_COUNT; ++b) any |= btnNow[b];
		if (waitRelease) {
			/* (the press that started the game) */
			if (ui_released(&releasedAt, now)) waitRelease = false;
		} else if (!play) {
			if (btn_pressed(B_LEFT)) a.pick = a.sel = CA_GBA;
			if (btn_pressed(B_RIGHT)) a.pick = a.sel = CA_ALT;
			if (btn_pressed(B_UP) || btn_pressed(B_DOWN)) a.sel = a.sel == CA_PLAY ? a.pick : CA_PLAY;
			if (btn_pressed(B_B)) a.sel = a.pick;
			if (btn_pressed(B_START)) a.sel = CA_PLAY, play = true;
			else if (btn_pressed(B_A)) {
				if (a.sel == CA_PLAY) play = true;
				else a.sel = CA_PLAY;
			}
		}
		if (!a.logo[0] && !a.logo[1] && logo_generation() != a.logoGen) ca_logo_load(cfg, &a);
		if (play && !any) done = true; /* (once it's let go: the game doesn't get the press) */
		ui_clear();
		if (top != scr) ca_draw_top(top, &a);
		ca_draw(scr, &a);
		ui_present();
		SDL_Delay(15);
	}
	ui_face(faceWas);
	ca_free(&a);
	ui_free_image(a.logo);
	if (!hadBrand) free_brand(); /* (1.6 MB on the 3DS, held all through the game: HW-18) */
	if (!done) return false; /* (the app closed: asked again next time) */
	*alt = a.pick == CA_ALT;
	fprintf(stderr, "controls: %s picked\n", *alt ? other : "GBA");
	ui_read_buttons();
	ui_read_buttons();
	return true;
}

#ifdef __ANDROID__
/* GammaOS without Dual-Stack Display for GBA DS: its Control Center takes the
 * second screen. Said once (issue #36), with how to turn it on; a file in the
 * states folder says it was. */
static void gammaos_note(Config* cfg) { /* HW-5 */
	char mark[1100];
	snprintf(mark, sizeof(mark), "%s/gammaos-dualstack-noted", cfg->stateDir);
	int ds = android_gammaos_dualstack();
	if (ds != 0) return;
	FILE* f = fopen(mark, "r");
	if (f) {
		fclose(f);
		return;
	}
	bool waitRelease = true;
	Uint32 releasedAt = 0, shownAt = SDL_GetTicks();
	for (;;) {
		if (!ui_events()) return;
		ui_tick();
		ui_read_buttons();
		Uint32 now = SDL_GetTicks();
		bool go = false;
		Pointer pt;
		while (ui_next_pointer(&pt))
			if (pt.kind == 1 && now - shownAt > 500) go = true;
		if (waitRelease) {
			if (ui_released(&releasedAt, now)) waitRelease = false;
		} else if (btn_pressed(B_A) || btn_pressed(B_B) || btn_pressed(B_START)) go = true;
		if (go) break;
		ui_clear();
		for (int scr = 0; scr < nScreens; ++scr) {
			SDL_Rect r = screens[scr].rect;
			float px = ui_px(scr);
			int w = r.w * 8 / 10;
			ui_backdrop(scr, (SDL_Rect) { 0, 0, r.w, r.h });
			ui_label(scr, r.w / 2, r.h / 2 - px * 34, px * 6, tr("Turn on Dual-Stack Display"), C_TEXT);
			ui_font_wrap(scr, TF_BODY, (r.w - w) / 2, r.h / 2 - px * 20, w, (int) (px * 4),
			             tr("GammaOS shows its Control Center on the second screen unless Dual-Stack Display is on for GBA DS. "
			                "Turn it on for GBA DS in GammaOS, then start GBA DS again to use both screens."), C_DIM);
			ui_label(scr, r.w / 2, r.h / 2 + px * 30, px * 4, tr("Press A for OK"), C_TEXT);
		}
		ui_present();
		SDL_Delay(15);
	}
	mkdirs(cfg->stateDir);
	f = fopen(mark, "w");
	if (f) fclose(f);
	fprintf(stderr, "GammaOS: the Dual-Stack Display note shown (once: %s)\n", mark);
	ui_read_buttons();
	ui_read_buttons();
}
#endif

/* what's behind "Quit GBA DS?" from the list: the list and its preview */
typedef struct {
	Config* cfg;
	int ls, sel, scroll;
} ListUnder;
static void list_under(void* arg) {
	ListUnder* l = arg;
	draw_list(l->cfg, l->ls, l->sel, l->scroll);
	if (nScreens > 1) draw_preview(l->cfg, ui_other_screen(), l->sel);
}

bool library_run(Config* cfg, char* outPath, size_t outSize) {
#ifdef __ANDROID__
	android_perf_ui(true); /* (a press here asks for full speed: issue #36) */
#endif
	double tLib = trace_ms();
	trace("library: opening the game list");
	path_size(cfg->romPath); /* (the preview's room for the ROM path, GEN-21) */
	if (!cfg->languageAsked) library_setup(cfg); /* (a first install, issue #92) */
#ifdef __ANDROID__
	gammaos_note(cfg);
#endif
	storage_check(cfg);
#ifdef __3DS__
	host_log_checkpoint(); /* (a diagnosis build: the log so far to the network) */
#endif
	sortMode = !strcmp(cfg->librarySort, "recent") ? 1 : 0;
	barFocus = false;
	barSel = sortMode;

	/* the last game played (reselected) */
	char lastFile[1100], last[1024] = "";
	snprintf(lastFile, sizeof(lastFile), "%s/last_game.txt", cfg->stateDir);
	FILE* f = fopen(lastFile, "r");
	if (f) {
		if (fgets(last, sizeof(last), f)) last[strcspn(last, "\n")] = 0;
		fclose(f);
	}

	/* The whole library is read at start, and again when a ROM folder has
	 * changed; back from a game with the folders as they were, the list is
	 * kept and only the game just played is looked at again (its patches
	 * can be switched in the game: GEN-9). Issue #49: a big library took a
	 * while each time. */
	ui_file_crc_async(true); /* (no whole-ROM reads on the list's own thread, its sorting included) */
	if (library_changed(cfg)) {
		trace("library: scanning the ROM folders");
		scan(cfg);
		trace_since("library: scan done", tLib);
	} else {
		for (int i = 0; i < nGames; ++i) {
			struct stat st;
			if (strcmp(games[i].path, last) || stat(games[i].path, &st) != 0) continue;
			const char* file = strrchr(games[i].path, '/');
			entry_patches(cfg, &games[i], file ? file + 1 : games[i].path, (long long) st.st_size, (long long) st.st_mtime);
		}
		fprintf(stderr, "library: %d game(s), folders unchanged\n", nGames);
		sort_games(cfg); /* (a game just played comes first in Recently played) */
		free_tiles();
		trace_since("library: list kept (folders unchanged)", tLib);
	}
	thumbFor = -2;

	int sel = nGames ? 0 : -1;
	for (int i = 0; i < nGames; ++i) {
		if (!strcmp(games[i].path, last)) sel = i;
	}
	viewCols = !strcmp(cfg->libraryView, "grid3") ? 3 : !strcmp(cfg->libraryView, "grid") ? 2 : 1;
	if (ui_ctr_menus() && viewCols == 3) viewCols = 2; /* (HW-18) */
	ui_face(UI_FACE_LIST); /* (GEN-19: back from a game, as when the app started) */
	int ls = ui_touch_screen();
	int scroll = sel > 0 ? keep_visible(ls, sel, 0) : 0;
	bool dragging = false, pressed = false;
	int pressY = 0, pressScroll = 0;
	int pressGame = -1; /* the game a finger went down on: held there, Game options */
	Uint32 pressAt = 0;
	int chosen = -1;
	int waiting = -1; /* chosen, but its logo or map border isn't made yet */
	int prioSel = -2, prioScroll = -1; /* the queue last ordered for these */
	logo_pause(false); /* (back from a game: the rest of the logos) */
	bool quit = false;
	int repeat = 0;
	bool settingsOpen = false, setClosing = false;
	settingsMsg[0] = 0;
	updatesOpen = false;
	update_auto_check(); /* once a day, in the background */
#ifdef GBADS_UPDATES
	int restartIn = -1; /* frames until the restart into an installed update */
#endif

#ifdef __wasi__
	int listFrames = 0;
#endif
	bool firstListFrame = true;
	double tWaitLogo = 0;
	homeCarried = btnNow[B_HOME];
	while (!quit && chosen < 0) {
#ifdef __wasi__
		if (listFrames++) logo_step(); /* (the web build: a logo a frame, from the list's second) */
#endif
		{
			static unsigned crcSeen;
			unsigned cg = rom_crc_generation();
			if (cg != crcSeen) { /* a ROM's checksum worked out (GEN-8) */
				crcSeen = cg;
				rom_crc_save(cfg);
				retry_logos_of_mods();
			}
		}
		static unsigned fileCrcSeen;
		if (logo_generation() != logoGen) { /* a logo finished extracting */
			logoGen = logo_generation();
			fileCrcSeen = ui_file_crc_generation();
#ifdef __3DS__
			if (thumbCustom) thumbFor = -2; /* (the preview shows no extracted logo, and reading it again is a wait on the SD card) */
#else
			thumbFor = -2;
#endif
			free_tiles();
		} else if (ui_file_crc_generation() != fileCrcSeen) { /* a ROM file's checksum was worked out (its logo's name) */
			fileCrcSeen = ui_file_crc_generation();
			retry_tiles_without_logo();
			for (int i = 0; i < nGames; ++i) entry_title(&games[i], NULL); /* (asked for again: the queue holds only so many) */
		}
		/* GEN-33: the romhacks' titles are known: each to its place, once, the selected game staying where it is on
		 * the screen (not under a finger, or with a menu open) */
		if (titleFound && !ui_file_crc_pending() && !pressed && !settingsOpen && !updatesOpen && waiting < 0 && sel >= 0) {
			ListGeom lg = list_geom(ls);
			int row = sel / lg.cols;
			sel = resort(cfg, sel);
			scroll = keep_visible(ls, sel, clamp_scroll(ls, scroll + (sel / lg.cols - row) * lg.rowH));
			prioSel = -2;
		}
		if (!ui_events()) {
			quit = true;
			break;
		}
		ui_tick();
		ui_read_buttons();
		if (btn_pressed(B_HOME)) homeCarried = false;
		ra_idle(); /* sign-in answers (at start-up, or from Settings) */
		{
			/* GEN-19: on one display, Settings and its screens (and the update
			 * notice) take the whole of it; the list and the preview come back
			 * when they close */
			bool menu = settingsOpen || updatesOpen;
#ifdef __ANDROID__
			menu |= foldersOpen;
#endif
			int was = nScreens;
			SDL_Rect wasR = screens[ui_touch_screen()].rect;
			ui_face(menu ? UI_FACE_MENU : UI_FACE_LIST);
			SDL_Rect nowR = screens[ui_touch_screen()].rect;
			if (nScreens != was || !SDL_RectEquals(&wasR, &nowR)) {
				thumbFor = -2; /* (the preview's size) */
				scroll = sel >= 0 ? keep_visible(ui_touch_screen(), sel, 0) : 0;
			}
		}
		ls = ui_touch_screen();
		ListGeom g = list_geom(ls);

		/* The first time games are listed, their logos and map borders are
		 * pulled out of the ROMs in the background, the ones on screen
		 * first. A game started before its own are ready waits for them
		 * (and for the one under way, so the game doesn't compete with it
		 * for the CPU: that made the audio crackle); the rest wait for the
		 * game list (logo_pause). */
#ifdef __3DS__
		{
			/* the list in use: the logos being made wait (in the middle of a game's run too), as
			 * they and the list share the SD card, the heap and the memory's bandwidth */
			bool inUse = sel != prioSel || scroll != prioScroll || settingsOpen || updatesOpen;
			for (int b = 0; b < B_COUNT && !inUse; ++b) inUse = btnNow[b];
			if (inUse) logo_hold(LOGO_HOLD_MS);
		}
#endif
		if (sel != prioSel || scroll != prioScroll) {
			prioritise(ls, sel, scroll);
			prioSel = sel, prioScroll = scroll;
		}
		if (waiting >= 0) {
			if (!tWaitLogo) tWaitLogo = trace_ms(), trace("library: the chosen game waits for logo extraction in the background");
			if (!logo_busy(games[waiting].code)) {
				trace_since("library: waited for logo extraction before starting the game", tWaitLogo);
				chosen = waiting;
				break;
			}
			Pointer p;
			while (ui_next_pointer(&p)) {
			}
			if (btn_pressed(B_B) || home_released()) waiting = -1, logo_pause(false);
			ui_clear();
			draw_list(cfg, ls, sel, scroll);
			if (nScreens > 1) draw_preview(cfg, ui_other_screen(), sel);
			for (int s = 0; s < nScreens && waiting >= 0; ++s) draw_wait(s, games[waiting].name);
			ui_present();
			SDL_Delay(15);
			continue;
		}

#ifdef GBADS_UPDATES
		/* an automatic check found a new version: ask (on the game list) */
		if (!updatesOpen && !settingsOpen && update_notice_pending()) {
			update_notice_seen();
			updatesOpen = true, updatesNotice = true, updatesSel = 0;
		}
		if (updatesOpen) {
			if (!updates_input(ls)) updatesOpen = false;
			UpdateInfo u;
			update_info(&u);
#ifndef __ANDROID__ /* (Android: its installer replaces the app) */
			if (u.state == UPD_DONE && restartIn < 0) restartIn = 90;
#endif
			if (restartIn > 0 && --restartIn == 0) {
				quit = true; /* main() starts the new version */
				break;
			}
			pressed = false;
			ui_clear();
			draw_list(cfg, ls, sel, scroll);
			if (settingsOpen && updatesOpen) set_draw(cfg, ls);
			if (updatesOpen) draw_updates(ls, updatesSel);
			if (nScreens > 1) draw_preview(cfg, ui_other_screen(), sel);
			ui_present();
			SDL_Delay(15);
			continue;
		}
#endif
#ifdef __ANDROID__
		if (foldersOpen) {
			if (settings_poll(cfg)) {
				/* a new ROM folder: list it */
				free_thumbs();
				free_tiles();
				scan(cfg);
				thumbFor = -2;
				sel = nGames ? 0 : -1;
				scroll = 0;
				snprintf(settingsMsg, sizeof(settingsMsg), trn("%d game found.", "%d games found.", nGames), nGames);
			}
			if (!pickPending && !folders_input(cfg, ls)) foldersOpen = false;
			pressed = false;
			ui_clear();
			draw_list(cfg, ls, sel, scroll);
			set_draw(cfg, ls);
			if (foldersOpen) draw_folders(cfg, ls, foldersSel);
			if (nScreens > 1) draw_preview(cfg, ui_other_screen(), sel);
			ui_present();
			SDL_Delay(15);
			continue;
		}
#endif
		if (settingsOpen) {
			setPreviewSel = sel;
			if (settings_poll(cfg)) {
				/* a new ROM folder: list it */
				free_thumbs();
				free_tiles();
				scan(cfg);
				thumbFor = -2;
				sel = nGames ? 0 : -1;
				scroll = 0;
				snprintf(settingsMsg, sizeof(settingsMsg), trn("%d game found.", "%d games found.", nGames), nGames);
			}
			if (!set_input(cfg, ls)) {
				settingsOpen = false;
				thumbFor = -2; /* (Auto-load may have changed: the preview's line) */
				setClosing = true;
				layer_slide(ls, UI_SLIDE_DOWN);
				if (setRescan) {
					setRescan = false;
					free_thumbs();
					free_tiles();
					scan(cfg);
					thumbFor = -2;
					sel = nGames ? 0 : -1;
					scroll = 0;
				}
			}
			pressed = false;
			ui_clear();
			draw_list(cfg, ls, sel, scroll);
			if (settingsOpen) set_draw_layer(cfg, ls);
			if (nScreens > 1) draw_preview(cfg, ui_other_screen(), sel);
			if (settingsOpen && !ui_slide_kind(ls)) set_draw_top(cfg, ui_other_screen()); /* (the 3DS: HW-18) */
			ui_present();
			SDL_Delay(15);
			continue;
		}
		if (setClosing) {
			/* Settings sliding down off the list (its input waits) */
			if (!ui_slide_kind(ls)) setClosing = false;
			else {
				ui_clear();
				draw_list(cfg, ls, sel, scroll);
				set_draw_layer(cfg, ls);
				if (nScreens > 1) draw_preview(cfg, ui_other_screen(), sel);
				ui_present();
				SDL_Delay(15);
				continue;
			}
		}
		if (btn_pressed(B_X)) {
			toggle_view(cfg);
			scroll = sel >= 0 ? keep_visible(ls, sel, 0) : 0;
			continue;
		}
		if (btn_pressed(B_SELECT)) {
			settingsOpen = true;
			set_open(cfg);
			layer_slide(ls, UI_SLIDE_UP);
			continue;
		}

		if (barFocus) {
			/* on the sort bar: Left / Right pick a button, A applies it, Down goes back to the games */
			/* (Recently played (1) is on the left, A to Z (0) on the right: GEN-29) */
			if (btn_pressed(B_LEFT)) barSel = 1;
			if (btn_pressed(B_RIGHT)) barSel = 0;
			if (btn_pressed(B_DOWN)) barFocus = false;
			if (btn_pressed(B_A) || btn_pressed(B_START)) sel = set_sort(cfg, barSel, sel);
		} else if (nGames) {
			if (btn_pressed(B_Y) && sel >= 0) {
				/* Y: Game options (issue #112): resume or restart, its own settings, patches, cheats, favorite */
				optListScroll = scroll;
			if (game_options_run(cfg, &sel) != OPT_NONE) chosen = sel;
				ls = ui_touch_screen();
				scroll = keep_visible(ls, sel, scroll);
			}
			/* up/down: a row, left/right: a column, L/R: a screenful */
			int dir = 0;
			if (btn_pressed(B_DOWN)) dir = g.cols, repeat = 0;
			if (btn_pressed(B_UP)) dir = -g.cols, repeat = 0;
			if (btn_pressed(B_RIGHT)) dir = 1, repeat = 0;
			if (btn_pressed(B_LEFT)) dir = -1, repeat = 0;
			bool held = btnNow[B_DOWN] || btnNow[B_UP] || btnNow[B_LEFT] || btnNow[B_RIGHT];
			if (held && ++repeat > 18 && repeat % 6 == 0) {
				dir = btnNow[B_DOWN] ? g.cols : btnNow[B_UP] ? -g.cols : btnNow[B_RIGHT] ? 1 : -1;
			}
			if (btn_pressed(B_R)) dir = g.cols * g.visibleRows;
			if (btn_pressed(B_L)) dir = -g.cols * g.visibleRows;
			if (btn_pressed(B_UP) && sel < g.cols) {
				/* Up from the first row: the sort bar above it */
				barFocus = true, barSel = sortMode, dir = 0;
				scroll = 0;
			}
			if (dir) {
				sel += dir;
				if (sel < 0) sel = 0;
				if (sel >= nGames) sel = nGames - 1;
				scroll = keep_visible(ls, sel, scroll);
			}
			if (!barFocus && (btn_pressed(B_A) || btn_pressed(B_START))) chosen = sel;
		}
		if (btn_pressed(B_B) || home_released()) {
			/* "Quit GBA DS?" first (issue #112), over the list */
			ListUnder lu = { cfg, ls, sel, scroll };
			quit = ui_confirm_quit(list_under, &lu);
		}

		Pointer p;
		while (ui_next_pointer(&p)) {
			if (p.screen != ls) continue;
			if (p.kind == 1) {
				SDL_Rect sb = settings_button(ls), vb = view_button(ls), tb = theme_button(ls);
				SDL_Point pt = { p.x, p.y };
				if (SDL_PointInRect(&pt, &tb)) {
					toggle_theme(cfg);
					pressed = false;
					break;
				}
				if (SDL_PointInRect(&pt, &vb)) {
					toggle_view(cfg);
					scroll = sel >= 0 ? keep_visible(ls, sel, 0) : 0;
					pressed = false;
					break;
				}
				if (SDL_PointInRect(&pt, &sb) || SDL_PointInRect(&pt, &footHit[1])) {
					settingsOpen = true;
					set_open(cfg);
					layer_slide(ls, UI_SLIDE_UP);
					pressed = false;
					break;
				}
				if (SDL_PointInRect(&pt, &footHit[0])) {
					toggle_view(cfg);
					scroll = sel >= 0 ? keep_visible(ls, sel, 0) : 0;
					pressed = false;
					break;
				}
				if (SDL_PointInRect(&pt, &footHit[2])) {
					/* B Quit, tapped: "Quit GBA DS?" first */
					ListUnder lu = { cfg, ls, sel, scroll };
					quit = ui_confirm_quit(list_under, &lu);
					pressed = false;
					break;
				}
				if (p.y >= screens[ls].rect.h - g.footH) { /* (the rest of the help bar: nothing) */
					pressed = false;
					continue;
				}
				pressed = true;
				barFocus = false; /* (touching takes the D-pad's place off the bar) */
				dragging = false;
				pressY = p.y;
				pressScroll = scroll;
				pressGame = -1, pressAt = SDL_GetTicks();
				for (int i = 0; i < nGames && p.y >= g.headerH; ++i) {
					SDL_Rect t = tile_rect(&g, i, scroll), st = star_rect(ls, &t);
					if (SDL_PointInRect(&pt, &t) && !SDL_PointInRect(&pt, &st)) pressGame = i;
				}
			} else if (p.kind == 3 && pressed) {
				if (abs(p.y - pressY) > g.tileH / 6) dragging = true;
				if (dragging) scroll = clamp_scroll(ls, pressScroll - (p.y - pressY));
			} else if (p.kind == 2 && pressed) {
				pressed = false;
				if (dragging) continue;
				if (p.y >= g.headerH && p.y < screens[ls].rect.h - g.footH) {
					SDL_Point pt = { p.x, p.y };
					bool used = false;
					for (int w = 0; w < 2 && nGames && !used; ++w) {
						SDL_Rect b = sort_button(ls, &g, scroll, w);
						if (SDL_PointInRect(&pt, &b)) {
							used = true;
							barFocus = false;
							sel = set_sort(cfg, w, sel);
							scroll = keep_visible(ls, sel, scroll);
						}
					}
					for (int i = 0; i < nGames && !used; ++i) {
						SDL_Rect t = tile_rect(&g, i, scroll);
						if (p.x >= t.x && p.x < t.x + t.w && p.y >= t.y && p.y < t.y + t.h) {
							barFocus = false;
							SDL_Rect st = star_rect(ls, &t);
							if (SDL_PointInRect(&pt, &st)) {
								/* the star: a favorite, or not (the list is made again) */
								sel = toggle_fav(cfg, i);
								scroll = keep_visible(ls, sel, scroll);
							} else {
								sel = i;
								chosen = i;
							}
							used = true;
						}
					}
				}
			}
		}

		if (pressed && !dragging && pressGame >= 0 && SDL_GetTicks() - pressAt >= 600) {
			/* a game held: its Game options (issue #112; touch's Y) */
			pressed = false;
			sel = pressGame;
			pressGame = -1;
			optListScroll = scroll;
			if (game_options_run(cfg, &sel) != OPT_NONE) chosen = sel;
			ls = ui_touch_screen();
			scroll = keep_visible(ls, sel, scroll);
		}
		if (chosen >= 0) {
			/* (its own jobs first, and nothing else started meanwhile) */
			logo_pause(true);
			logo_front(games[chosen].code, true);
			logo_yield(games[chosen].code); /* (another game's logo under way: made later) */
#ifdef __3DS__
			/* (and waited for: the game can't share the console's memory with it) */
			if (logo_busy(NULL)) waiting = chosen, chosen = -1;
#endif
			if (chosen >= 0 && logo_busy(games[chosen].code)) waiting = chosen, chosen = -1;
		}

		ui_clear();
		draw_list(cfg, ls, sel, scroll);
		if (nScreens > 1) draw_preview(cfg, ui_other_screen(), sel);
		ui_present();
		if (firstListFrame) {
			firstListFrame = false;
			trace_since("library: first list frame shown", tLib);
		}
		SDL_Delay(15);
	}
	trace("library: leaving the list (%s)", chosen >= 0 ? games[chosen].path : "quit");
	ui_file_crc_async(false);
	free_thumbs();
	free_brand();
	free_tiles();
	if (chosen < 0) return false;
	snprintf(outPath, outSize, "%s", games[chosen].path);
#ifndef __3DS__ /* (its list doesn't look for slots: prev_info) */
	start_from_newest(cfg, &games[chosen]);
#endif
	library_note_played(cfg, outPath); /* (Recently played) */
	f = fopen(lastFile, "w");
	if (f) {
		fprintf(f, "%s\n", outPath);
		fclose(f);
	}
	return true;
}
