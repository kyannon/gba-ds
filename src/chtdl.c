/* Cheats from libretro-database, downloaded on request: chtdl.h. */
#include "chtdl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include "cheats.h"
#include "http.h"
#include "i18n.h"

#ifdef __wasi__
/* the web build: one thread, and the player's own fetch (web/player/worker.js
 * web_http_get, through http.c); State Saver's page has none (its imports
 * answer 0), so the row isn't offered there */
extern int web_http_ok(void) __attribute__((import_module("env"), import_name("web_http_ok")));
#define LOCK() ((void) 0)
#define UNLOCK() ((void) 0)
#else
#include <pthread.h>
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
#define LOCK() pthread_mutex_lock(&lock)
#define UNLOCK() pthread_mutex_unlock(&lock)
#endif

#ifndef GBADS_WIDE_REF
#define GBADS_WIDE_REF "main"
#endif
/* GBA DS's list, from the same branch as the widescreen list (main for a
 * release, dev for -dev builds, a side build's own branch) */
#define INDEX_URL "https://raw.githubusercontent.com/kyannon/gba-ds/" GBADS_WIDE_REF "/cheats-index/gba.txt"
/* the files themselves, from libretro-database's own newest commit */
#define FILES_URL "https://raw.githubusercontent.com/libretro/libretro-database/master/cht/Nintendo%20-%20Game%20Boy%20Advance/"
#define INDEX_HEADER "# GBA DS: libretro-database's Game Boy Advance cheats"
#define PICK_MAX 4 /* files fetched for one game at most */

typedef struct {
	char path[256];  /* under the GBA cheats folder */
	char codes[200]; /* "ABCE,ABCP" or "" */
} Entry;

static Entry* list;
static int nList;
static bool started, fetched; /* (fetched: the list came this run) */
static char cachePath[1100];

static const char* user_agent(void) {
#ifdef GBADS_VERSION
	return "GBADS/" GBADS_VERSION;
#else
	return "GBADS";
#endif
}

static const char* env_or(const char* name, const char* def) {
	const char* v = getenv(name);
	return v && v[0] ? v : def;
}

bool chtdl_built(void) {
#ifdef __wasi__
	return web_http_ok() != 0;
#else
	return true;
#endif
}

/* the list's text -> entries (NULL when it isn't GBA DS's list) */
static Entry* parse(const char* text, int* count) {
	*count = 0;
	if (strncmp(text, INDEX_HEADER, strlen(INDEX_HEADER))) return NULL;
	int cap = 64, n = 0;
	Entry* out = malloc(sizeof(Entry) * (size_t) cap);
	for (const char* p = text; out && *p;) {
		const char* eol = strchr(p, '\n');
		size_t len = eol ? (size_t) (eol - p) : strlen(p);
		char line[512];
		snprintf(line, sizeof(line), "%.*s", (int) (len < sizeof(line) - 1 ? len : sizeof(line) - 1), p);
		p = eol ? eol + 1 : p + len;
		line[strcspn(line, "\r")] = 0;
		char* tab = strchr(line, '\t');
		if (line[0] == '#' || !tab) continue;
		*tab = 0;
		/* a path under the folder: no "..", no leading '/', nothing that isn't a .cht */
		size_t pl = strlen(line);
		if (!pl || line[0] == '/' || strstr(line, "..") || pl < 5 || strcasecmp(line + pl - 4, ".cht")) continue;
		if (n == cap) {
			Entry* grown = realloc(out, sizeof(Entry) * (size_t) (cap *= 2));
			if (!grown) break;
			out = grown;
		}
		snprintf(out[n].path, sizeof(out[n].path), "%s", line);
		snprintf(out[n].codes, sizeof(out[n].codes), "%s", strcmp(tab + 1, "-") ? tab + 1 : "");
		++n;
	}
	*count = n;
	return out;
}

static bool load(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	char* text = calloc(1, 512 * 1024);
	size_t got = text ? fread(text, 1, 512 * 1024 - 1, f) : 0;
	fclose(f);
	if (!text) return false;
	text[got] = 0;
	int n = 0;
	Entry* e = parse(text, &n);
	free(text);
	if (!e || !n) {
		free(e);
		return false;
	}
	LOCK();
	free(list);
	list = e;
	nList = n;
	UNLOCK();
	return true;
}

/* fetches the list into the cache; true when it came */
static bool fetch_list(int timeout) {
	char tmp[1200], err[200] = "";
	const char* url = env_or("GBADS_CHEATS_INDEX_URL", INDEX_URL);
	snprintf(tmp, sizeof(tmp), "%s.dl", cachePath);
	int code = http_get(url, user_agent(), timeout, tmp, NULL, NULL, err, sizeof(err), NULL);
	if (code == 200 && load(tmp)) {
		rename(tmp, cachePath);
		fetched = true;
		fprintf(stderr, "cheats: libretro list fetched (%s, %d files)\n", url, nList);
		return true;
	}
	unlink(tmp);
	fprintf(stderr, "cheats: libretro list not fetched from %s: %d %s\n", url, code, err);
	return false;
}

#ifndef __wasi__
static void* fetch_thread(void* arg) {
	(void) arg;
	fetch_list(15);
	return NULL;
}
#endif

void chtdl_refresh(const char* stateDir) {
	if (started) return;
	started = true;
	snprintf(cachePath, sizeof(cachePath), "%s/cheats-index.txt", stateDir);
	load(cachePath);
#ifndef __wasi__
	pthread_t t;
	if (!pthread_create(&t, NULL, fetch_thread, NULL)) pthread_detach(t);
#endif
	/* (the web build fetches it when the player first asks for a download) */
}

/* ------------------------------------------------------------ codes.txt */

static void codes_path(const char* cheatsDir, char* out, size_t size) {
	snprintf(out, size, "%s/libretro/codes.txt", cheatsDir);
}

int chtdl_have(const char* cheatsDir, const char* gameCode) {
	if (!gameCode || strlen(gameCode) < 4) return 0;
	char path[1100], line[600];
	codes_path(cheatsDir, path, sizeof(path));
	FILE* f = fopen(path, "r");
	if (!f) return 0;
	int n = 0;
	while (fgets(line, sizeof(line), f)) {
		line[strcspn(line, "\r\n")] = 0;
		if (line[0] == '#' || strncmp(line, gameCode, 4) || line[4] != '\t' || strchr(line + 5, '/')) continue;
		char file[1400];
		snprintf(file, sizeof(file), "%s/libretro/%s", cheatsDir, line + 5);
		if (access(file, R_OK) == 0) ++n;
	}
	fclose(f);
	return n;
}

/* codes.txt with this code's lines replaced by files[] */
static void codes_write(const char* cheatsDir, const char* gameCode, char files[][256], int n) {
	char path[1100], tmp[1200], line[600];
	codes_path(cheatsDir, path, sizeof(path));
	snprintf(tmp, sizeof(tmp), "%s.new", path);
	FILE* out = fopen(tmp, "w");
	if (!out) return;
	fprintf(out, "# GBA DS: cheats downloaded from libretro-database: game code<TAB>file in this folder\n");
	FILE* in = fopen(path, "r");
	while (in && fgets(line, sizeof(line), in)) {
		if (line[0] == '#' || (!strncmp(line, gameCode, 4) && line[4] == '\t')) continue;
		fputs(line, out);
	}
	if (in) fclose(in);
	for (int i = 0; i < n; ++i) fprintf(out, "%.4s\t%s\n", gameCode, files[i]);
	fclose(out);
	rename(tmp, path);
}

/* ------------------------------------------------------------ fetching */

static bool has_code(const char* codes, const char* code) {
	for (const char* p = codes; *p;) {
		if (!strncmp(p, code, 4) && (p[4] == ',' || !p[4])) return true;
		const char* c = strchr(p, ',');
		if (!c) break;
		p = c + 1;
	}
	return false;
}

/* this game's files: the ones listed with its code, else the longest title
 * cheats.c would take (with its ties) */
static int pick(const char* romPath, const char* gameCode, char out[][256]) {
	int n = 0, best = 0;
	LOCK();
	if (gameCode && strlen(gameCode) >= 4) {
		for (int i = 0; i < nList && n < PICK_MAX; ++i) {
			if (has_code(list[i].codes, gameCode)) snprintf(out[n++], 256, "%s", list[i].path);
		}
	}
	if (n == 0) {
		for (int i = 0; i < nList; ++i) {
			int tl = cheats_fits(romPath, gameCode, list[i].path);
			if (tl <= 0 || tl < best) continue;
			if (tl > best) best = tl, n = 0;
			if (n < PICK_MAX) snprintf(out[n++], 256, "%s", list[i].path);
		}
	}
	UNLOCK();
	return n;
}

/* a path under the folder as a URL: spaces and the like escaped */
static void url_of(const char* base, const char* path, char* out, size_t size) {
	size_t n = (size_t) snprintf(out, size, "%s", base);
	for (const char* p = path; *p && n + 4 < size; ++p) {
		unsigned char c = (unsigned char) *p;
		if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || strchr("-_.~/", c)) out[n++] = (char) c;
		else n += (size_t) snprintf(out + n, size - n, "%%%02X", c);
	}
	out[n < size ? n : size - 1] = 0;
}

/* looks like a .cht file (not an error page) */
static bool looks_like_cht(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	char buf[8192];
	size_t got = fread(buf, 1, sizeof(buf) - 1, f);
	fclose(f);
	buf[got] = 0;
	return strstr(buf, "cheat0_") != NULL || strstr(buf, "cheats") != NULL;
}

static void make_dir(const char* path) {
	if (mkdir(path, 0755) && errno != EEXIST) fprintf(stderr, "cheats: can't make %s: %s\n", path, strerror(errno));
}

int chtdl_fetch(const char* cheatsDir, const char* romPath, const char* gameCode, char* err, size_t errSize) {
	err[0] = 0;
	LOCK();
	int have = nList;
	UNLOCK();
#ifdef __wasi__
	/* (no background fetch there: the list now, once a run; else the cached one) */
	bool listOk = fetched ? have > 0 : fetch_list(15) || have > 0;
#else
	bool listOk = have > 0 || fetch_list(15);
#endif
	if (!listOk) {
		snprintf(err, errSize, "%s", N_("Couldn't get the list of libretro's cheats: is the Wi-Fi on?"));
		return -1;
	}
	char files[PICK_MAX][256];
	int n = pick(romPath, gameCode, files);
	fprintf(stderr, "cheats: %d file(s) for %.4s in libretro's list\n", n, gameCode ? gameCode : "-");
	if (!n) return 0;
	char dir[1100];
	make_dir(cheatsDir);
	snprintf(dir, sizeof(dir), "%s/libretro", cheatsDir);
	make_dir(dir);
	const char* base = env_or("GBADS_CHEATS_URL", FILES_URL);
	char saved[PICK_MAX][256];
	int nSaved = 0;
	for (int i = 0; i < n; ++i) {
		const char* name = strrchr(files[i], '/');
		name = name ? name + 1 : files[i];
		char url[1400], dest[1500], tmp[1600], why[200] = "";
		url_of(base, files[i], url, sizeof(url));
		snprintf(dest, sizeof(dest), "%s/%s", dir, name);
		snprintf(tmp, sizeof(tmp), "%s.dl", dest);
		int code = http_get(url, user_agent(), 30, tmp, NULL, NULL, why, sizeof(why), NULL);
		if (code != 200 || !looks_like_cht(tmp) || rename(tmp, dest)) {
			unlink(tmp);
			fprintf(stderr, "cheats: %s: %d %s\n", url, code, why);
			if (code < 0) snprintf(err, errSize, tr("Couldn't download them: %s"), why);
			else if (code == 404) snprintf(err, errSize, "%s", N_("libretro's files have changed since GBA DS's list was made: try again in a few days"));
			else if (code != 200) snprintf(err, errSize, tr("Couldn't download them (the server said %d)"), code);
			else snprintf(err, errSize, "%s", N_("Couldn't save them in the cheats folder"));
			continue;
		}
		fprintf(stderr, "cheats: downloaded %s to %s\n", url, dest);
		snprintf(saved[nSaved++], 256, "%s", name);
	}
	if (!nSaved) return -1;
	if (gameCode && strlen(gameCode) >= 4) codes_write(cheatsDir, gameCode, saved, nSaved);
	return nSaved;
}
