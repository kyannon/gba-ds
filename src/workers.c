#include "workers.h"
#include "trace.h"
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>

static double thread_cpu(void) { /* (this thread's CPU time, ms) */
	struct timespec ts;
#if defined(__wasi__) || defined(__3DS__) /* (WASI has no thread CPU clock: the web build runs no worker threads anyway;
                                            * nor has the 3DS's C library: wall time there, which a waiting thread adds to) */
	clock_gettime(CLOCK_MONOTONIC, &ts);
#else
	clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
#endif
	return (double) ts.tv_sec * 1000.0 + (double) ts.tv_nsec / 1e6;
}

/* a worker thread for each slot: runs fn(arg) when asked */
static struct {
	pthread_t thread;
	pthread_mutex_t lock;
	pthread_cond_t cond;
	bool started, busy, quit;
	void (*fn)(void*);
	void* arg;
	double queued; /* trace_ms() when the work was asked for */
	int st[3];     /* trace stats: asked -> began (scheduling), ran, CPU time */
	bool stInit;
} work[WORKER_SLOTS] = { { .lock = PTHREAD_MUTEX_INITIALIZER, .cond = PTHREAD_COND_INITIALIZER },
                         { .lock = PTHREAD_MUTEX_INITIALIZER, .cond = PTHREAD_COND_INITIALIZER } };
/* (a slot more needs its own initialiser above: a zeroed mutex is only glibc's initialiser by chance) */
_Static_assert(WORKER_SLOTS == 2, "one initialiser per worker slot");

static void* worker_main(void* arg) {
	typeof(work[0])* w = arg;
	{
		char nm[16];
		snprintf(nm, sizeof(nm), "gbads-twin%d", (int) (w - work));
		trace_thread(nm);
	}
	pthread_mutex_lock(&w->lock);
	for (;;) {
		while (!w->busy && !w->quit) pthread_cond_wait(&w->cond, &w->lock);
		if (w->quit) break;
		void (*fn)(void*) = w->fn;
		void* a = w->arg;
		double queued = w->queued;
		pthread_mutex_unlock(&w->lock);
		double t0 = trace_ms(), c0 = thread_cpu();
		fn(a);
		if (traceOn && w->stInit) { /* (run >> cpu: kept off the CPU; lag: slow to start) */
			trace_add(w->st[0], t0 - queued);
			trace_add(w->st[1], trace_ms() - t0);
			trace_add(w->st[2], thread_cpu() - c0);
		}
		pthread_mutex_lock(&w->lock);
		w->busy = false;
		pthread_cond_broadcast(&w->cond);
	}
	pthread_mutex_unlock(&w->lock);
	return NULL;
}

void worker_start(int i, void (*fn)(void*), void* arg) {
	typeof(work[0])* w = &work[i];
	pthread_mutex_lock(&w->lock);
	if (!w->started) {
		w->quit = false;
		w->started = pthread_create(&w->thread, NULL, worker_main, w) == 0;
	}
	bool ok = w->started;
	if (traceOn && !w->stInit) {
		static const char* const kinds[3] = { "lag", "run", "cpu" };
		for (int k = 0; k < 3; ++k) {
			char nm[40];
			snprintf(nm, sizeof(nm), "pinball.copy%d.%s", i, kinds[k]);
			w->st[k] = trace_stat(nm);
		}
		w->stInit = true;
	}
	w->queued = trace_ms();
	while (ok && w->busy) pthread_cond_wait(&w->cond, &w->lock); /* (one job at a time: the last one finishes first, not overwritten) */
	if (ok) w->fn = fn, w->arg = arg, w->busy = true, pthread_cond_broadcast(&w->cond);
	pthread_mutex_unlock(&w->lock);
	if (!ok) fn(arg);
}

void worker_wait(int i) {
	typeof(work[0])* w = &work[i];
	pthread_mutex_lock(&w->lock);
	while (w->busy) pthread_cond_wait(&w->cond, &w->lock);
	pthread_mutex_unlock(&w->lock);
}

void worker_stop_all(void) {
	for (int i = 0; i < WORKER_SLOTS; ++i) {
		typeof(work[0])* w = &work[i];
		pthread_mutex_lock(&w->lock);
		bool started = w->started;
		w->quit = true;
		pthread_cond_broadcast(&w->cond);
		pthread_mutex_unlock(&w->lock);
		if (started) pthread_join(w->thread, NULL);
		w->started = false;
	}
}
