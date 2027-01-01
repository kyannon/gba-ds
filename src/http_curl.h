/* curl for http.c and ra.c (Linux): whether there's a curl program, else libcurl loaded at run time
 * (SDL_LoadObject: BananaOS ships the library without the program), so nothing new to link against. The
 * option and info numbers are libcurl's stable ABI. */
#ifndef GBADS_HTTP_CURL_H
#define GBADS_HTTP_CURL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

typedef void CURL;
struct curl_slist;
typedef struct {
	bool tried, found, ok; /* looked for; the library is there; it has all of these */
	CURL* (*easy_init)(void);
	int (*easy_setopt)(CURL*, int, ...);
	int (*easy_perform)(CURL*);
	int (*easy_getinfo)(CURL*, int, ...);
	void (*easy_cleanup)(CURL*);
	struct curl_slist* (*slist_append)(struct curl_slist*, const char*);
	void (*slist_free_all)(struct curl_slist*);
	const char* (*easy_strerror)(int);
} LibCurl;
enum {
	LC_WRITEDATA = 10001, LC_URL = 10002, LC_TIMEOUT = 13, LC_POSTFIELDS = 10015, LC_USERAGENT = 10018,
	LC_HTTPHEADER = 10023, LC_FAILONERROR = 45, LC_FOLLOWLOCATION = 52, LC_POSTFIELDSIZE = 60, LC_NOSIGNAL = 99,
	LC_CAINFO = 10065, LC_WRITEFUNCTION = 20011, LC_INFO_RESPONSE_CODE = 0x200002
};
/* what LC_WRITEFUNCTION curl_sink_write gathers: into f, else into buf; *cancel (or NULL) stops it */
typedef struct { char* buf; size_t len, cap; FILE* f; volatile bool* cancel; } CurlSink;

bool have_curl_program(void);
const LibCurl* libcurl_load(void); /* loaded at the first call; from any thread */
size_t curl_sink_write(char* p, size_t sz, size_t n, void* ud);

#endif
