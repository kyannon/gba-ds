/* A play session recorded (record.h). The game's thread only adds to memory; a thread of its own compresses and
 * writes, so a slow SD card never holds a frame up. */
#include "record.h"

#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "paths.h"

/* (zlib's, linked with libmgba; its header isn't on every build's include path) */
int compress2(unsigned char* dest, unsigned long* destLen, const unsigned char* source, unsigned long sourceLen, int level);
unsigned long compressBound(unsigned long sourceLen);

#define REC_FOLDER_MAX (256u << 20) /* the folder's size: the oldest recordings go as a new one starts */
#define REC_SAVE_MAX (256u << 10)
#define REC_FLUSH 600               /* frames of keys kept in memory at most */
#define REC_QUEUE_MAX (16u << 20)   /* waiting to be written: past this the card can't keep up, and the recording ends */

typedef struct Job {
	struct Job* next;
	char tag[4];
	bool state; /* data: the STAT header, then the state to compress */
	size_t n;
	uint8_t data[];
} Job;

typedef struct {
	uint64_t frame, clock;
	uint32_t why, size;
} StatHead;

static struct {
	bool on, threadOn;
	Emu* emu;
	char name[400];
	uint64_t frame;
	/* the keys since keysFrom, as runs */
	uint64_t keysFrom;
	uint16_t run[REC_FLUSH * 2 + 2];
	int runs;
	RecWhy why;
	bool wantState;
	uint64_t lastState, clock;
	int32_t motion[4];
	/* the writer's */
	pthread_t thread;
	pthread_mutex_t lock;
	pthread_cond_t cond;
	Job *first, **last;
	size_t queued;
	bool quit, failed, busy; /* busy: a job taken off the queue, still being written */
	FILE* f;
	pthread_cond_t idle; /* nothing left to write (record_sync) */
} rec = { .lock = PTHREAD_MUTEX_INITIALIZER, .cond = PTHREAD_COND_INITIALIZER, .idle = PTHREAD_COND_INITIALIZER };

static void write_chunk(const char* tag, const void* a, size_t an, const void* b, size_t bn) {
	uint32_t n = (uint32_t) (an + bn);
	if (rec.failed) return;
	if (fwrite(tag, 1, 4, rec.f) != 4 || fwrite(&n, 4, 1, rec.f) != 1 || fwrite(a, 1, an, rec.f) != an ||
	    (bn && fwrite(b, 1, bn, rec.f) != bn)) {
		rec.failed = true;
		fprintf(stderr, "recording: can't write (the card full?): stopped\n");
	}
}

static void* writer(void* arg) {
	(void) arg;
	pthread_mutex_lock(&rec.lock);
	for (;;) {
		while (!rec.first && !rec.quit) pthread_cond_wait(&rec.cond, &rec.lock);
		Job* j = rec.first;
		if (!j) break;
		rec.first = j->next;
		if (!rec.first) rec.last = &rec.first;
		rec.queued -= j->n;
		rec.busy = true;
		pthread_mutex_unlock(&rec.lock);
		if (j->state) {
			size_t n = j->n - sizeof(StatHead);
			unsigned long zn = compressBound((unsigned long) n);
			uint8_t* z = malloc(zn);
			if (z && compress2(z, &zn, j->data + sizeof(StatHead), (unsigned long) n, 1) == 0) write_chunk(j->tag, j->data, sizeof(StatHead), z, zn);
			free(z);
		} else {
			write_chunk(j->tag, j->data, j->n, NULL, 0);
		}
		if (!rec.failed) fflush(rec.f);
		free(j);
		pthread_mutex_lock(&rec.lock);
		rec.busy = false;
		if (!rec.first) pthread_cond_signal(&rec.idle);
	}
	pthread_mutex_unlock(&rec.lock);
	return NULL;
}

static void put(const char* tag, bool state, const void* a, size_t an, const void* b, size_t bn) {
	Job* j = malloc(sizeof(Job) + an + bn);
	if (!j) return;
	j->next = NULL;
	memcpy(j->tag, tag, 4);
	j->state = state;
	j->n = an + bn;
	memcpy(j->data, a, an);
	if (bn) memcpy(j->data + an, b, bn);
	pthread_mutex_lock(&rec.lock);
	if (rec.failed || rec.queued > REC_QUEUE_MAX) {
		if (!rec.failed) fprintf(stderr, "recording: the card can't keep up: stopped\n");
		rec.failed = true;
		free(j);
	} else {
		*rec.last = j;
		rec.last = &j->next;
		rec.queued += j->n;
		pthread_cond_signal(&rec.cond);
	}
	pthread_mutex_unlock(&rec.lock);
}

static void flush_keys(void) {
	if (rec.runs) put("KEYS", false, &rec.keysFrom, 8, rec.run, (size_t) rec.runs * 4);
	rec.runs = 0;
	rec.keysFrom = rec.frame;
}

bool record_wanted(bool setting) {
	const char* env = getenv("GBADS_RECORD");
	if (env && env[0]) return env[0] == '1';
	return setting && strstr(GBADS_VERSION, "-dev") != NULL;
}

/* the oldest recordings go until the folder is within REC_FOLDER_MAX (names end in the date, so go by the time) */
static void make_room(const char* dir) {
	for (;;) {
		DIR* d = opendir(dir);
		if (!d) return;
		uint64_t total = 0;
		time_t when = 0;
		char oldest[1500] = "", p[1500];
		for (struct dirent* e; (e = readdir(d));) {
			size_t n = strlen(e->d_name);
			struct stat st;
			if (n < 6 || strcmp(e->d_name + n - 6, ".gbrec")) continue;
			snprintf(p, sizeof(p), "%s/%s", dir, e->d_name);
			if (stat(p, &st) != 0) continue;
			total += (uint64_t) st.st_size;
			if (!oldest[0] || st.st_mtime < when) when = st.st_mtime, snprintf(oldest, sizeof(oldest), "%s", p);
		}
		closedir(d);
		if (total <= REC_FOLDER_MAX || !oldest[0] || remove(oldest) != 0) return;
		fprintf(stderr, "recording: %s removed (the folder is kept under %u MB)\n", oldest, REC_FOLDER_MAX >> 20);
	}
}

bool record_start(Emu* e, const char* dir, const char* base, const char* sav, const char* info) {
	record_stop();
	mkdirs(dir);
	make_room(dir);
	time_t now = time(NULL);
	struct tm tm;
	localtime_r(&now, &tm);
	char stamp[32], path[1500];
	strftime(stamp, sizeof(stamp), "%Y-%m-%d_%H-%M-%S", &tm);
	snprintf(rec.name, sizeof(rec.name), "%s-%s.gbrec", base, stamp);
	for (char* c = rec.name; *c; ++c) {
		if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || *c == '-' || *c == '_' || *c == '.')) *c = '_';
	}
	snprintf(path, sizeof(path), "%s/%s", dir, rec.name);
	rec.f = fopen(path, "wb");
	if (!rec.f || fwrite(REC_MAGIC, 1, strlen(REC_MAGIC), rec.f) != strlen(REC_MAGIC)) {
		fprintf(stderr, "recording: can't write %s\n", path);
		if (rec.f) fclose(rec.f);
		rec.f = NULL;
		return false;
	}
	rec.emu = e;
	rec.frame = rec.keysFrom = rec.lastState = rec.clock = 0;
	rec.runs = 0;
	rec.why = REC_START;
	rec.wantState = true;
	memset(rec.motion, 0xFF, sizeof(rec.motion)); /* (none of them: the first frame says where they start) */
	rec.first = NULL;
	rec.last = &rec.first;
	rec.queued = 0;
	rec.quit = rec.failed = false;
	if (pthread_create(&rec.thread, NULL, writer, NULL) != 0) {
		fclose(rec.f);
		rec.f = NULL;
		return false;
	}
	rec.on = true;
	put("INFO", false, info, strlen(info), NULL, 0);
	FILE* f = fopen(sav, "rb");
	uint8_t* b = f ? malloc(REC_SAVE_MAX) : NULL;
	size_t n = b ? fread(b, 1, REC_SAVE_MAX, f) : 0;
	if (n) put("SAVE", false, b, n, NULL, 0);
	free(b);
	if (f) fclose(f);
	fprintf(stderr, "recording: this session's buttons go to %s (record_play = 0 in gba-ds.cfg: none)\n", path);
	return true;
}

void record_jump(void) {
	if (!rec.on) return;
	/* (before the first frame, a state loaded or resumed is where the session starts) */
	if (rec.frame) rec.why = REC_JUMP;
	rec.wantState = true;
}

void record_poke(uint32_t addr, uint8_t value) {
	if (!rec.on) return;
	struct { uint64_t frame; uint32_t addr, value; } p = { rec.frame - 1, addr, value };
	put("POKE", false, &p, sizeof(p), NULL, 0);
}

void record_note(const char* text) {
	if (rec.on) put("NOTE", false, &rec.frame, 8, text, strlen(text));
}

void record_frame(uint32_t keys) {
	if (!rec.on) return;
	if (!rec.wantState && rec.frame - rec.lastState >= REC_STATE_EVERY) rec.wantState = true, rec.why = REC_TIMED;
	if (rec.wantState) {
		flush_keys();
		size_t n = 0;
		uint8_t* st = emu_state_save_mem(rec.emu, NULL, 0, &n);
		StatHead h = { rec.frame, (uint64_t) time(NULL), rec.why, (uint32_t) n };
		if (st) put("STAT", true, &h, sizeof(h), st, n);
		free(st);
		rec.wantState = false;
		rec.lastState = rec.frame;
	}
	uint64_t now = emu_has_clock(rec.emu) ? (uint64_t) time(NULL) : 0;
	if (now != rec.clock) {
		uint64_t c[2] = { rec.frame, rec.clock = now };
		put("CLCK", false, c, sizeof(c), NULL, 0);
	}
	if (rec.frame % REC_CHECK_EVERY == 0) {
		struct { uint64_t frame; uint32_t crc, zero; } c = { rec.frame, emu_ram_crc(rec.emu), 0 };
		put("CHEK", false, &c, sizeof(c), NULL, 0);
	}
	uint16_t k = (uint16_t) (keys & 0x3FF);
	if (rec.runs && rec.run[(rec.runs - 1) * 2] == k) ++rec.run[(rec.runs - 1) * 2 + 1];
	else rec.run[rec.runs * 2] = k, rec.run[rec.runs * 2 + 1] = 1, ++rec.runs;
	++rec.frame;
	if (rec.frame - rec.keysFrom >= REC_FLUSH) flush_keys();
}

void record_motion(void) {
	if (!rec.on) return;
	int32_t m[4];
	emu_motion(rec.emu, m);
	m[3] = emu_solar_level;
	if (!memcmp(m, rec.motion, sizeof(m))) return;
	memcpy(rec.motion, m, sizeof(m));
	uint64_t frame = rec.frame - 1;
	put("MOTN", false, &frame, 8, m, sizeof(m));
}

bool record_place(char* name, size_t n, uint64_t* frame) {
	if (!rec.on) return false;
	snprintf(name, n, "%s", rec.name);
	*frame = rec.frame;
	return true;
}

void record_sync(void) {
	if (!rec.on) return;
	flush_keys();
	pthread_mutex_lock(&rec.lock);
	while (rec.first || rec.busy) pthread_cond_wait(&rec.idle, &rec.lock);
	pthread_mutex_unlock(&rec.lock);
}

void record_stop(void) {
	if (!rec.on) return;
	flush_keys();
	put("ENDS", false, &rec.frame, 8, NULL, 0);
	pthread_mutex_lock(&rec.lock);
	rec.quit = true;
	pthread_cond_signal(&rec.cond);
	pthread_mutex_unlock(&rec.lock);
	pthread_join(rec.thread, NULL);
	fclose(rec.f);
	rec.f = NULL;
	rec.on = false;
	fprintf(stderr, "recording: %llu frames in %s%s\n", (unsigned long long) rec.frame, rec.name, rec.failed ? " (cut short)" : "");
}
