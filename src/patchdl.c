/* The patches in GBA DS's patch collection, offered for download: patchdl.h. */
#include "patchdl.h"

#include <stdio.h>

#ifdef __wasi__
void patchdl_refresh(const char* stateDir, bool now) {
	(void) stateDir, (void) now;
}
void patchdl_cached(const char* stateDir) {
	(void) stateDir;
}
bool patchdl_known(const char* code) {
	(void) code;
	return false;
}
int patchdl_generation(void) {
	return 0;
}
bool patchdl_have(const PatchEntry* e, const char* dir, const char* rom) {
	(void) e, (void) dir, (void) rom;
	return false;
}
int patchdl_wide(const char* code, uint32_t fileCrc, PatchEntry* out, int max) {
	(void) code, (void) fileCrc, (void) out, (void) max;
	return 0;
}
int patchdl_offers(const char* code, uint32_t fileCrc, const char* dir, const char* rom, PatchEntry* out, int max) {
	(void) code, (void) fileCrc, (void) dir, (void) rom, (void) out, (void) max;
	return 0;
}
bool patchdl_fetch(const PatchEntry* e, const char* dir, char* err, size_t errSize) {
	(void) e, (void) dir;
	snprintf(err, errSize, "No downloads in the web player");
	return false;
}
#else
#include <dirent.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "http.h"
#include "i18n.h"
#include "patch.h"
#include "sha256.h"

#define PATCH_REPO "https://raw.githubusercontent.com/kyannon/gba-patches/main/"
#define LIST_MAX 1024
#define LIST_BYTES (512 * 1024)

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static PatchEntry* list; /* (lock) */
static int nList, generation;
static enum { LIST_NONE, LIST_FETCHING, LIST_FETCHED } fetched; /* (lock) */
static time_t failedAt; /* (lock) */
static char cachePath[1100];

static const char* base_url(void) {
	const char* u = getenv("GBADS_PATCHES_URL");
	return u && u[0] ? u : PATCH_REPO;
}

static const char* user_agent(void) {
#ifdef GBADS_VERSION
	return "GBADS/" GBADS_VERSION;
#else
	return "GBADS";
#endif
}

/* a path under base as a URL: spaces and the like escaped */
static void make_url(const char* base, const char* path, char* out, size_t size) {
	size_t n = (size_t) snprintf(out, size, "%s", base);
	for (const char* p = path; *p && n + 4 < size; ++p) {
		unsigned char c = (unsigned char) *p;
		if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || strchr("-_.~/()", c)) out[n++] = (char) c;
		else n += (size_t) snprintf(out + n, size - n, "%%%02X", c);
	}
	out[n < size ? n : size - 1] = 0;
}

static bool is_patch_name(const char* file) {
	static const char* const exts[] = { ".ips", ".ups", ".bps", ".xdelta", ".vcdiff" };
	const char* ext = strrchr(file, '.');
	for (size_t i = 0; ext && ext != file && i < sizeof(exts) / sizeof(exts[0]); ++i)
		if (!strcasecmp(ext, exts[i])) return true;
	return false;
}

/* a line of index.txt, tab-separated: code, name, path, size, SHA-256, CRC32s
 * (comma-separated), and for a widescreen patch (WS-6) its screen shape, "16:9";
 * columns after those are for later versions */
static bool parse_line(char* line, PatchEntry* e) {
	char* f[7];
	int k = 0;
	for (char* s = line; k < 7 && s; ++k) {
		f[k] = s;
		s = strchr(s, '\t');
		if (s) *s++ = 0;
	}
	if (k < 6) return false;
	memset(e, 0, sizeof(*e));
	const char* slash = strrchr(f[2], '/');
	const char* file = slash ? slash + 1 : f[2];
	if (strlen(f[0]) != 4 || !f[1][0] || strlen(f[1]) >= sizeof(e->name) || strlen(f[2]) >= sizeof(e->path) || strlen(file) >= sizeof(e->file))
		return false;
	if (strstr(f[2], "..") || strchr(f[2], '\\') || f[2][0] == '/' || !is_patch_name(file) || strlen(f[4]) != 64) return false;
	memcpy(e->code, f[0], 4);
	snprintf(e->name, sizeof(e->name), "%s", f[1]);
	snprintf(e->path, sizeof(e->path), "%s", f[2]);
	snprintf(e->file, sizeof(e->file), "%s", file);
	e->size = strtol(f[3], NULL, 10);
	snprintf(e->sha256, sizeof(e->sha256), "%s", f[4]);
	for (char* c = f[5]; *c && e->nCrcs < 8;) {
		char* end = NULL;
		unsigned long v = strtoul(c, &end, 16);
		if (end == c) break;
		e->crcs[e->nCrcs++] = (uint32_t) v;
		if (*end != ',') break;
		c = end + 1;
	}
	if (k > 6 && f[6][0] && (sscanf(f[6], "%d:%d", &e->num, &e->den) != 2 || e->num <= 0 || e->den <= 0)) return false;
	return e->nCrcs > 0; /* (an IPS can't say which ROM it's for: the list has to) */
}

static bool load(const char* path) {
	FILE* f = fopen(path, "rb");
	if (!f) return false;
	char* text = malloc(LIST_BYTES);
	size_t got = text ? fread(text, 1, LIST_BYTES - 1, f) : 0;
	fclose(f);
	PatchEntry* es = text ? malloc(sizeof(PatchEntry) * LIST_MAX) : NULL;
	if (text) text[got] = 0;
	if (!es || strncmp(text, "# GBA DS patches", 16)) {
		free(es);
		free(text);
		return false;
	}
	int n = 0;
	char* save = NULL;
	for (char* line = strtok_r(text, "\r\n", &save); line && n < LIST_MAX; line = strtok_r(NULL, "\r\n", &save))
		if (line[0] != '#' && parse_line(line, &es[n])) ++n;
	free(text);
	pthread_mutex_lock(&lock);
	free(list);
	list = es;
	nList = n;
	++generation;
	pthread_mutex_unlock(&lock);
	return true;
}

static void* fetch_list(void* arg) {
	(void) arg;
	char url[1400], tmp[1200], err[200] = "";
	make_url(base_url(), "index.txt", url, sizeof(url));
	snprintf(tmp, sizeof(tmp), "%s.dl", cachePath);
	int code = http_get(url, user_agent(), 15, tmp, NULL, NULL, err, sizeof(err), NULL);
	bool ok = code == 200 && load(tmp);
	if (ok) {
		rename(tmp, cachePath);
		fprintf(stderr, "patches: list fetched (%s)\n", url);
	} else {
		unlink(tmp);
		fprintf(stderr, "patches: list not fetched from %s: %d %s\n", url, code, err);
	}
	pthread_mutex_lock(&lock);
	fetched = ok ? LIST_FETCHED : LIST_NONE;
	failedAt = ok ? 0 : time(NULL);
	pthread_mutex_unlock(&lock);
	return NULL;
}

void patchdl_cached(const char* stateDir) {
	pthread_mutex_lock(&lock);
	bool first = !cachePath[0];
	if (first) snprintf(cachePath, sizeof(cachePath), "%s/patches-index.txt", stateDir);
	pthread_mutex_unlock(&lock);
	if (first) load(cachePath);
}

void patchdl_refresh(const char* stateDir, bool now) {
	patchdl_cached(stateDir);
	pthread_mutex_lock(&lock);
	time_t t0 = time(NULL);
	bool go = fetched == LIST_NONE && (now || !failedAt || t0 < failedAt || t0 - failedAt >= 60);
	if (go) fetched = LIST_FETCHING;
	pthread_mutex_unlock(&lock);
	if (!go) return;
	pthread_t t;
	if (pthread_create(&t, NULL, fetch_list, NULL)) {
		pthread_mutex_lock(&lock);
		fetched = LIST_NONE;
		pthread_mutex_unlock(&lock);
		return;
	}
	const char* sync = getenv("GBADS_SYNC"); /* (the regression tests: there at once, the same on every run) */
	if (sync && atoi(sync)) pthread_join(t, NULL);
	else pthread_detach(t);
}

int patchdl_generation(void) {
	pthread_mutex_lock(&lock);
	int g = generation;
	pthread_mutex_unlock(&lock);
	return g;
}

bool patchdl_known(const char* code) {
	bool known = false;
	pthread_mutex_lock(&lock);
	for (int i = 0; i < nList && !known; ++i) known = !strncmp(list[i].code, code, 4);
	pthread_mutex_unlock(&lock);
	return known;
}

/* the list's patches for this ROM file into out: the widescreen ones, or the others */
static int find(const char* code, uint32_t fileCrc, bool wide, PatchEntry* out, int max) {
	int n = 0;
	pthread_mutex_lock(&lock);
	for (int i = 0; i < nList && n < max; ++i) {
		if ((list[i].num > 0) != wide || strncmp(list[i].code, code, 4)) continue;
		for (int k = 0; k < list[i].nCrcs; ++k) {
			if (list[i].crcs[k] != fileCrc) continue;
			out[n++] = list[i];
			break;
		}
	}
	pthread_mutex_unlock(&lock);
	return n;
}

int patchdl_wide(const char* code, uint32_t fileCrc, PatchEntry* out, int max) {
	return fileCrc ? find(code, fileCrc, true, out, max) : 0;
}

/* is path e's file (whatever it's called)? Its size first, so hardly any is read */
static bool same_file(const char* path, const PatchEntry* e) {
	struct stat st;
	char hex[65] = "";
	return e->size > 0 && !stat(path, &st) && (long) st.st_size == e->size && sha256_file_hex(path, hex) && !strcasecmp(hex, e->sha256);
}

bool patchdl_have(const PatchEntry* e, const char* dir, const char* rom) {
	char path[1400];
	snprintf(path, sizeof(path), "%s/%s", dir, e->file);
	if (!access(path, F_OK)) return true;
	if (patch_find(rom, path, sizeof(path)) && same_file(path, e)) return true;
	DIR* d = opendir(dir);
	bool found = false;
	for (struct dirent* de; d && !found && (de = readdir(d));) {
		if (!is_patch_name(de->d_name)) continue;
		snprintf(path, sizeof(path), "%s/%s", dir, de->d_name);
		found = same_file(path, e);
	}
	if (d) closedir(d);
	return found;
}

int patchdl_offers(const char* code, uint32_t fileCrc, const char* dir, const char* rom, PatchEntry* out, int max) {
	if (!fileCrc) return 0;
	int n = find(code, fileCrc, false, out, max), kept = 0;
	for (int i = 0; i < n; ++i) {
		if (patchdl_have(&out[i], dir, rom)) continue;
		if (kept != i) out[kept] = out[i];
		++kept;
	}
	return kept;
}

bool patchdl_fetch(const PatchEntry* e, const char* dir, char* err, size_t errSize) {
	char url[1400], dest[1400], tmp[1500], why[200] = "";
	make_url(base_url(), e->path, url, sizeof(url));
	snprintf(dest, sizeof(dest), "%s/%s", dir, e->file);
	snprintf(tmp, sizeof(tmp), "%s.dl", dest);
	int code = http_get(url, user_agent(), 30, tmp, NULL, NULL, why, sizeof(why), NULL);
	if (code != 200) {
		unlink(tmp);
		if (code < 0) snprintf(err, errSize, tr("Couldn't download it (%s)"), tr(why));
		else snprintf(err, errSize, tr("Couldn't download it (the server said %d)"), code);
		fprintf(stderr, "patches: %s: %d %s\n", url, code, why);
		return false;
	}
	char hex[65] = "";
	if (!sha256_file_hex(tmp, hex) || strcasecmp(hex, e->sha256)) {
		unlink(tmp);
		snprintf(err, errSize, "%s", N_("The download didn't match GBA DS's list. Try again later"));
		fprintf(stderr, "patches: %s: SHA-256 %s, the list says %s\n", url, hex, e->sha256);
		return false;
	}
	if (rename(tmp, dest)) {
		unlink(tmp);
		snprintf(err, errSize, "%s", N_("Couldn't save it in the patches folder"));
		return false;
	}
	fprintf(stderr, "patches: downloaded %s to %s\n", url, dest);
	return true;
}
#endif
