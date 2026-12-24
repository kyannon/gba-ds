/* Fits a recorded run (a TAS) to GBA DS's emulator: plays its keys from power-on and, where the game
 * stops getting anywhere, tries a few frames more or fewer at the loads just before, keeping what gets
 * furthest (several ways on are kept, and the next best gone on with when one ends). A run made on another emulator, or another version of mGBA, slips where a load takes a frame
 * more or less; the keys between are right. docs/TESTING.md, "Playing a recorded run".
 *
 * usage: movie-sync ROM KEYS OUT --watch=ADDR:LEN[,ADDR:LEN...] [--over=ADDR:VALUE] [options]
 *   KEYS   one line per frame, the keys as hex (tools/movie.py makes it)
 *   OUT    the fitted keys, the same way; OUT.edits says what was changed, OUT.log the places reached
 *   --watch  what says the game gets on: bytes that change with the room, the items (not the energy,
 *            not a clock). Going from one value to another for the first time is progress.
 *   --over   the byte's value on the game over screen: a run that gets there has slipped
 *   --start=N  leave the first N keys alone (a long intro, where nothing watched changes)
 *   --look=N   frames looked ahead (default 5400)   --reach=N  loads gone back over (default 6)
 *   --most=N   frames added or dropped at most at one (default 3)   --jobs=N  processes (default 2)
 *   --tries=N  ways on tried since the furthest place before it gives up (default 40)
 *   --edits=FILE  start from an earlier OUT.edits
 * HARNESS_BIOS=FILE: with that GBA BIOS, as the harness. */
#include "../src/emu.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_WATCH 32
#define MAX_POINTS 4096
#define MAX_PATHS 48 /* ways on kept */
#define MAX_KIDS 8 /* of one stall */

typedef struct {
	uint8_t v[MAX_WATCH];
} Place;

/* where a change was seen: the machine as it was, the next key, what had been reached */
typedef struct {
	void* state;
	void* save;
	long key;     /* the next key to play */
	long frame;   /* frames since power-on */
	Place place;  /* here now */
	int nSeen;    /* seen[] up to here */
	bool isNew;   /* reached for the first time */
	int news;     /* first-time places up to here */
} Point;

typedef struct {
	int news;     /* first-time changes in the look ahead */
	long last;    /* frames to the last of them */
	bool over;
} Result;

static Emu emu;
static uint8_t* save;
static size_t saveN;
static uint16_t* keys;
static long nKeys;
static uint32_t watch[MAX_WATCH];
static int nWatch;
static uint32_t overAt, overIs;
static long look = 5400, startKey;
static int reach = 6, most = 3, jobs = 2, patience = 40;

static Point points[MAX_POINTS];
static int nPoints;
static struct {
	Place a, b;
} seen[MAX_POINTS * 2];
static int nSeen;

static struct {
	long key;
	int by;
	long frame;
} edits[MAX_POINTS];
static int nEdits;

static size_t stateN;

static Place here(void) {
	Place p;
	memset(&p, 0, sizeof(p));
	for (int i = 0; i < nWatch; ++i) p.v[i] = emu_read8(&emu, watch[i]);
	return p;
}

static bool same(const Place* a, const Place* b) {
	return !memcmp(a, b, sizeof(*a));
}

static bool is_over(void) {
	return overAt && emu_read8(&emu, overAt) == overIs;
}

/* true the first time the game goes from a to b */
static bool see(const Place* a, const Place* b) {
	for (int i = 0; i < nSeen; ++i) {
		if (same(&seen[i].a, a) && same(&seen[i].b, b)) return false;
	}
	if (nSeen < (int) (sizeof(seen) / sizeof(*seen))) seen[nSeen].a = *a, seen[nSeen].b = *b, ++nSeen;
	return true;
}

/* A watched value read as a room goes by isn't a place yet: it counts once it has held for 20 frames. */
typedef struct {
	Place at, next;
	int held;
} Follow;

static bool follow(Follow* f, Place* from) {
	Place p = here();
	if (same(&p, &f->at)) {
		f->held = 0;
		return false;
	}
	if (!f->held || !same(&p, &f->next)) f->next = p, f->held = 0;
	if (++f->held < 20) return false;
	*from = f->at;
	f->at = p;
	f->held = 0;
	return true;
}

static void point_add(long key, long frame, const Place* place, bool isNew) {
	if (nPoints == MAX_POINTS) {
		fprintf(stderr, "too many places\n");
		exit(1);
	}
	Point* p = &points[nPoints++];
	if (!p->state) p->state = malloc(stateN), p->save = malloc(saveN);
	if (!p->state || !p->save || !emu_state_save(&emu, p->state)) {
		fprintf(stderr, "no memory for a state\n");
		exit(1);
	}
	memcpy(p->save, save, saveN);
	p->key = key;
	p->frame = frame;
	p->place = *place;
	p->nSeen = nSeen;
	p->isNew = isNew;
	p->news = (p > points ? p[-1].news : 0) + isNew;
}

/* back to a point, with by more (empty) or fewer frames there; the next key */
static long point_back(const Point* p, int by, long* frame) {
	memcpy(save, p->save, saveN);
	emu_state_load(&emu, p->state);
	nSeen = p->nSeen;
	*frame = p->frame;
	for (int i = 0; i < by; ++i) emu_frame_blind(&emu, 0), ++*frame;
	return by < 0 ? p->key - by : p->key;
}

/* what comes of it: run in a process of its own */
static Result try_from(const Point* p, int by, long frames) {
	Result r = { 0, 0, false };
	long frame, k = point_back(p, by, &frame);
	Follow f = { .at = p->place };
	for (long i = 0; i < frames && k < nKeys; ++i) {
		emu_frame_blind(&emu, keys[k++]);
		Place from;
		if (is_over()) {
			r.over = true;
			break;
		}
		if (follow(&f, &from) && see(&from, &f.at)) ++r.news, r.last = i;
	}
	return r;
}

typedef struct {
	int point, by;
	long frames;
	Result r;
} Try;

static void run_tries(Try* t, int n) {
	int running = 0;
	fflush(NULL);
	for (int i = 0; i < n || running;) {
		if (i < n && running < jobs) {
			pid_t pid = fork();
			if (!pid) {
				t[i].r = try_from(&points[t[i].point], t[i].by, t[i].frames);
				_exit(0);
			}
			if (pid < 0) {
				perror("fork");
				exit(1);
			}
			++i, ++running;
			continue;
		}
		wait(NULL);
		--running;
	}
}

/* A way on not taken yet: a point of a path, the edits up to it, and the one to make there */
typedef struct {
	Point at;
	void* seenCopy;
	void* editsCopy;
	int nEdits, by, score;
} Path;
static Path paths[MAX_PATHS];
static int nPaths;

static void* copy(const void* p, size_t n) {
	void* q = malloc(n ? n : 1);
	if (!q) {
		fprintf(stderr, "no memory\n");
		exit(1);
	}
	memcpy(q, p, n);
	return q;
}

static void path_free(int i) {
	free(paths[i].at.state);
	free(paths[i].at.save);
	free(paths[i].seenCopy);
	free(paths[i].editsCopy);
	paths[i] = paths[--nPaths];
}

static void path_add(int point, int by, int score) {
	const Point* p = &points[point];
	int e = 0;
	while (e < nEdits && edits[e].key < p->key) ++e;
	/* (the same way on found before) */
	for (int i = 0; i < nPaths; ++i) {
		if (paths[i].at.key == p->key && paths[i].at.frame == p->frame && paths[i].by == by && paths[i].nEdits == e &&
		    !memcmp(paths[i].editsCopy, edits, e * sizeof(*edits))) return;
	}
	if (nPaths == MAX_PATHS) {
		int low = 0;
		for (int i = 1; i < nPaths; ++i) {
			if (paths[i].score < paths[low].score) low = i;
		}
		if (paths[low].score >= score) return;
		path_free(low);
	}
	Path* w = &paths[nPaths++];
	w->at = *p;
	w->at.state = copy(p->state, stateN);
	w->at.save = copy(p->save, saveN);
	w->seenCopy = copy(seen, p->nSeen * sizeof(*seen));
	w->editsCopy = copy(edits, e * sizeof(*edits));
	w->nEdits = e;
	w->by = by;
	w->score = score;
}

/* goes on along it: the points before it are of another path, so it starts the list again */
static long path_take(int i, Follow* fo, long* frame) {
	Path w = paths[i];
	void *st = points[0].state, *sv = points[0].save;
	memcpy(st, w.at.state, stateN);
	memcpy(sv, w.at.save, saveN);
	points[0] = w.at;
	points[0].state = st;
	points[0].save = sv;
	nPoints = 1;
	memcpy(seen, w.seenCopy, w.at.nSeen * sizeof(*seen));
	memcpy(edits, w.editsCopy, w.nEdits * sizeof(*edits));
	nEdits = w.nEdits;
	edits[nEdits].key = w.at.key, edits[nEdits].by = w.by, edits[nEdits].frame = w.at.frame, ++nEdits;
	*fo = (Follow) { .at = w.at.place };
	long k = point_back(&points[0], w.by, frame);
	path_free(i);
	return k;
}

static void edits_write(const char* path) {
	FILE* f = fopen(path, "w");
	if (!f) return;
	fprintf(f, "# key of the recording, frames added (or dropped: negative) before it, the game's frame\n");
	for (int i = 0; i < nEdits; ++i) fprintf(f, "%ld %d %ld\n", edits[i].key, edits[i].by, edits[i].frame);
	fclose(f);
}

int main(int argc, char** argv) {
	const char *rom = NULL, *in = NULL, *out = NULL, *from = NULL;
	for (int i = 1; i < argc; ++i) {
		const char* a = argv[i];
		if (!strncmp(a, "--watch=", 8)) {
			char* s = strdup(a + 8);
			for (char* t = strtok(s, ","); t; t = strtok(NULL, ",")) {
				uint32_t at = strtoul(t, NULL, 0);
				const char* c = strchr(t, ':');
				for (int n = c ? atoi(c + 1) : 1; n > 0 && nWatch < MAX_WATCH; --n) watch[nWatch++] = at++;
			}
			free(s);
		} else if (!strncmp(a, "--over=", 7)) {
			overAt = strtoul(a + 7, NULL, 0);
			overIs = strchr(a, ':') ? strtoul(strchr(a, ':') + 1, NULL, 0) : 0;
		} else if (!strncmp(a, "--look=", 7)) look = atol(a + 7);
		else if (!strncmp(a, "--start=", 8)) startKey = atol(a + 8);
		else if (!strncmp(a, "--reach=", 8)) reach = atoi(a + 8);
		else if (!strncmp(a, "--most=", 7)) most = atoi(a + 7);
		else if (!strncmp(a, "--tries=", 8)) patience = atoi(a + 8);
		else if (!strncmp(a, "--jobs=", 7)) jobs = atoi(a + 7);
		else if (!strncmp(a, "--edits=", 8)) from = a + 8;
		else if (!rom) rom = a;
		else if (!in) in = a;
		else if (!out) out = a;
	}
	if (!out || !nWatch) {
		fprintf(stderr, "usage: %s ROM KEYS OUT --watch=ADDR:LEN[,...] [--over=ADDR:VALUE] [--start=N --look=N --reach=N --most=N --jobs=N --edits=FILE]\n", argv[0]);
		return 1;
	}
	FILE* f = fopen(in, "r");
	if (!f) {
		perror(in);
		return 1;
	}
	char line[64];
	long cap = 0;
	while (fgets(line, sizeof(line), f)) {
		if (line[0] == '#') continue;
		if (nKeys == cap) {
			cap = cap ? cap * 2 : 1 << 16;
			uint16_t* g = realloc(keys, cap * sizeof(*keys));
			if (!g) return 1;
			keys = g;
		}
		keys[nKeys++] = (uint16_t) strtoul(line, NULL, 16);
	}
	fclose(f);

	if (getenv("HARNESS_BIOS")) snprintf(emu_bios_path, sizeof(emu_bios_path), "%s", getenv("HARNESS_BIOS"));
	if (!emu_open(&emu, rom, NULL, false)) return 1;
	saveN = 0x20000; /* (GBA_SIZE_FLASH1M) */
	save = malloc(saveN);
	if (save) memset(save, 0xFF, saveN);
	if (!save || !emu_save_memory(&emu, save, saveN)) {
		fprintf(stderr, "no battery save memory\n");
		return 1;
	}
	stateN = emu_state_size(&emu);

	char path[1024];
	snprintf(path, sizeof(path), "%s.log", out);
	FILE* log = fopen(path, "w");
	setvbuf(log, NULL, _IOLBF, 0);
	snprintf(path, sizeof(path), "%s.edits", out);

	struct {
		long key;
		int by;
	} given[MAX_POINTS];
	int nGiven = 0, atGiven = 0;
	if (from && (f = fopen(from, "r"))) {
		while (fgets(line, sizeof(line), f) && nGiven < MAX_POINTS) {
			if (line[0] != '#' && sscanf(line, "%ld %d", &given[nGiven].key, &given[nGiven].by) == 2) ++nGiven;
		}
		fclose(f);
	}

	long k = 0, frame = 0, lastNew = 0;
	int far = 0, since = 0; /* the furthest any path has got, and the ways on tried since */
	Follow fo = { .at = here() };
	point_add(0, 0, &fo.at, true);
	int maxTries = (reach * 2 + 3) * (most * 4 + 1);
	Try* tries = mmap(NULL, sizeof(Try) * maxTries, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	bool gaveUp = false;
	while (k < nKeys) {
		if (atGiven < nGiven && given[atGiven].key == k) {
			int by = given[atGiven++].by;
			edits[nEdits].key = k, edits[nEdits].by = by, edits[nEdits++].frame = frame;
			for (int i = 0; i < by; ++i) emu_frame_blind(&emu, 0), ++frame;
			if (by < 0) k -= by;
		}
		emu_frame_blind(&emu, keys[k++]);
		++frame;
		Place was;
		if (follow(&fo, &was)) {
			bool isNew = see(&was, &fo.at);
			point_add(k, frame, &fo.at, isNew);
			if (isNew) lastNew = k;
			if (points[nPoints - 1].news > far) {
				far = points[nPoints - 1].news;
				since = 0;
				edits_write(path);
				fprintf(log, "%d: key %ld frame %ld:", far, k, frame);
				for (int i = 0; i < nWatch; ++i) fprintf(log, " %02X", fo.at.v[i]);
				fprintf(log, "\n");
			}
		}
		if (k < startKey) lastNew = k;
		if (atGiven < nGiven || !(is_over() || k - lastNew >= look)) continue;

		/* stalled: the loads up to the last new place, and the few since */
		int lastPoint = nPoints - 1;
		while (lastPoint > 0 && !points[lastPoint].isNew) --lastPoint;
		int here_ = points[nPoints - 1].news, added = 0;
		for (int wide = 1; wide <= 2 && !added; ++wide) {
			int n = 0, first = lastPoint - reach * wide + 1, end = nPoints - 1 < lastPoint + 2 ? nPoints - 1 : lastPoint + 2;
			if (first < 0) first = 0;
			for (int p = first; p <= end; ++p) {
				if (points[p].key < startKey) continue;
				long frames = look + (points[lastPoint].key - points[p].key);
				for (int by = -most * wide; by <= most * wide; ++by) {
					/* (edits already made at a point of its own are part of its state only after it) */
					if (by && n < maxTries) tries[n++] = (Try) { p, by, frames, { 0, 0, false } };
				}
			}
			run_tries(tries, n);
			/* the ways on that get further than this path did, best first */
			for (int kid = 0; kid < MAX_KIDS; ++kid) {
				int b = -1, bs = 0;
				for (int i = 0; i < n; ++i) {
					int total = points[tries[i].point].news + tries[i].r.news;
					if (!tries[i].by || total <= here_) continue;
					/* further; then no game over; then the smaller change; then the later load */
					int sc = total * 1000 - tries[i].r.over * 1500 - abs(tries[i].by) * 20 + tries[i].point - first;
					if (b < 0 || sc > bs) b = i, bs = sc;
				}
				if (b < 0) break;
				path_add(tries[b].point, tries[b].by, bs);
				if (!added++) {
					fprintf(log, "stalled at %d (key %ld%s): %+d frames at key %ld gets to %d%s\n", here_, k, is_over() ? ", game over" : "", tries[b].by,
					        points[tries[b].point].key, points[tries[b].point].news + tries[b].r.news, tries[b].r.over ? ", then a game over" : "");
				}
				tries[b].by = 0;
			}
		}
		if (!added) fprintf(log, "stalled at %d (key %ld%s): no way on from here\n", here_, k, is_over() ? ", game over" : "");
		if (!nPaths || ++since > patience) {
			fprintf(log, "gave up: %d ways on left\n", nPaths);
			gaveUp = true;
			break;
		}
		int b = 0;
		for (int i = 1; i < nPaths; ++i) {
			if (paths[i].score > paths[b].score) b = i;
		}
		k = path_take(b, &fo, &frame);
		lastNew = k;
	}
	if (gaveUp && (f = fopen(path, "r"))) { /* (the furthest path's, written as it got there) */
		nEdits = 0;
		while (fgets(line, sizeof(line), f)) {
			if (line[0] != '#' && sscanf(line, "%ld %d %ld", &edits[nEdits].key, &edits[nEdits].by, &edits[nEdits].frame) == 3) ++nEdits;
		}
		fclose(f);
	} else edits_write(path);
	fprintf(log, "%s: %d places, %d edits, %ld keys\n", gaveUp ? "stopped" : "played to the end", far, nEdits, nKeys);
	/* the fitted keys (up to where it got) */
	f = fopen(out, "w");
	if (!f) return 1;
	int e = 0;
	for (long i = 0; i < nKeys;) {
		if (e < nEdits && edits[e].key == i) {
			int by = edits[e++].by;
			for (int j = 0; j < by; ++j) fputs("000\n", f);
			if (by < 0) {
				i -= by;
				continue;
			}
		}
		fprintf(f, "%03x\n", keys[i++]);
	}
	fclose(f);
	fclose(log);
	return gaveUp ? 2 : 0;
}
