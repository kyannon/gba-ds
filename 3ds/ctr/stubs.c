/* What the 3DS build leaves out of GBA DS: EmulationStation and BananaOS
 * (other systems' menus). */
#include "esinteg.h"

#include <stdio.h>

bool es_present(const Config* cfg) {
	(void) cfg;
	return false;
}
bool es_integration_on(const Config* cfg) {
	(void) cfg;
	return false;
}
bool es_integration_set(const Config* cfg, bool on, char* msg, size_t msgSize) {
	(void) cfg;
	(void) on;
	if (msgSize) snprintf(msg, msgSize, "not on a 3DS");
	return false;
}
void es_integration_refresh(const Config* cfg) {
	(void) cfg;
}
bool banana_present(void) {
	return false;
}
bool banana_integration_on(void) {
	return false;
}
bool banana_integration_set(bool on, char* msg, size_t msgSize) {
	(void) on;
	if (msgSize) snprintf(msg, msgSize, "not on a 3DS");
	return false;
}
void banana_integration_refresh(void) {
}

/* The C library here is without these. */
#include <libgen.h>
#include <string.h>

char* dirname(char* path) {
	static char dot[] = ".";
	if (!path || !*path) return dot;
	size_t n = strlen(path);
	while (n > 1 && path[n - 1] == '/') path[--n] = 0;
	char* slash = strrchr(path, '/');
	if (!slash) return dot;
	if (slash == path) {
		path[1] = 0;
		return path;
	}
	*slash = 0;
	return path;
}

char* basename(char* path) {
	static char dot[] = ".";
	if (!path || !*path) return dot;
	size_t n = strlen(path);
	while (n > 1 && path[n - 1] == '/') path[--n] = 0;
	char* slash = strrchr(path, '/');
	return slash && slash[1] ? slash + 1 : path;
}

FILE* popen(const char* command, const char* mode) {
	(void) command;
	(void) mode;
	return NULL;
}

int pclose(FILE* f) {
	(void) f;
	return -1;
}

/* GBA DS 1.7's parts the 3DS build is without: cheat and widescreen-patch
 * downloads (no network use here but a diagnosis build's log), and the
 * upscaling filters (OpenGL ES programs: the 3DS's GPU has no shaders of
 * that kind, so each filter draws as Sharp). */
#include "chtdl.h"
#include "upscale.h"
#include "widedl.h"
#include "patchdl.h"
#include <unistd.h>

bool chtdl_built(void) {
	return false;
}
void chtdl_refresh(const char* stateDir) {
	(void) stateDir;
}
int chtdl_have(const char* cheatsDir, const char* gameCode) {
	(void) cheatsDir, (void) gameCode;
	return 0;
}
int chtdl_fetch(const char* cheatsDir, const char* romPath, const char* gameCode, char* err, size_t errSize) {
	(void) cheatsDir, (void) romPath, (void) gameCode;
	if (errSize) snprintf(err, errSize, "not on a 3DS");
	return -1;
}

void widedl_refresh(const char* stateDir) {
	(void) stateDir;
}
int widedl_generation(void) {
	return 0;
}
int widedl_for(const char* code, uint32_t fileCrc, WideEntry* out, int max) {
	(void) code, (void) fileCrc, (void) out, (void) max;
	return 0;
}
const WideEntry* widedl_nearest(const WideEntry* e, int n, int w, int h) {
	(void) e, (void) n, (void) w, (void) h;
	return NULL;
}
bool widedl_fetch(const WideEntry* e, const char* dir, char* err, size_t errSize) {
	(void) e, (void) dir;
	if (errSize) snprintf(err, errSize, "not on a 3DS");
	return false;
}

void patchdl_refresh(const char* stateDir, bool now) {
	(void) stateDir, (void) now;
}
void patchdl_cached(const char* stateDir) {
	(void) stateDir;
}
int patchdl_generation(void) {
	return 0;
}
bool patchdl_known(const char* code) {
	(void) code;
	return false;
}
int patchdl_offers(const char* code, uint32_t fileCrc, const char* dir, const char* rom, PatchEntry* out, int max) {
	(void) code, (void) fileCrc, (void) dir, (void) rom, (void) out, (void) max;
	return 0;
}
bool patchdl_fetch(const PatchEntry* e, const char* dir, char* err, size_t errSize) {
	(void) e, (void) dir;
	if (errSize) snprintf(err, errSize, "not on a 3DS");
	return false;
}

int upscale_factor(int filter) {
	(void) filter;
	return 0;
}
int upscale_fit(SDL_Renderer* ren, int filter) {
	(void) ren, (void) filter;
	return UPSCALE_FITS;
}
bool upscale_filter_ready(SDL_Renderer* ren, int filter) {
	(void) ren, (void) filter;
	return false;
}
SDL_Texture* upscale_run(SDL_Renderer* ren, SDL_Texture* src, int w, int h, int filter, int slot) {
	(void) ren, (void) src, (void) w, (void) h, (void) filter, (void) slot;
	return NULL;
}
void upscale_forget(SDL_Renderer* ren) {
	(void) ren;
}

/* (the C library here is without it; WarioWare: Twisted!'s sensor files, which a 3DS hasn't) */
ssize_t pread(int fd, void* buf, size_t n, off_t at) {
	if (lseek(fd, at, SEEK_SET) < 0) return -1;
	return read(fd, buf, n);
}
