/* A headless libretro frontend (discussion #75). It loads a core as RetroArch
 * does (dlopen RTLD_LAZY | RTLD_LOCAL, the environment, the callbacks, the
 * game by its path; a .zip unpacked as RetroArch unpacks one: in memory for a
 * core that takes its game in memory and doesn't name zip among its
 * extensions, into OUT_DIR/extract for one that takes a path and doesn't
 * block extraction) and plays the game from an app trace or an input script,
 * so the GBA DS core's own trace can be compared with the app's, as
 * second-driver's is:
 *
 *   libretro-host CORE.so ROM TRACE_DIR|- OUT_DIR [SAVE] [options]
 *
 * TRACE_DIR: an app trace (GBADS_MODULE_TRACE). Its run lines are the frames
 * and their keys, its loaded lines the state loads (retro_unserialize of the
 * traced file; before the first run line, before the first frame), its
 * restarted lines the resets, its shot lines the shots; the module's other
 * lines are the core's own to make, and toggle_press stops the run (the core
 * has no toggle). The core takes the settings the trace's first open line
 * names (retro_gbads_test_config).
 * -: the frames from --script FILE, an input script in the app's format
 * ("TICK ACTION" lines, '#' a comment): the buttons held from frame TICK on
 * (A+B+..., - for none), SHOT:name after frame TICK, LOAD:file (a player's
 * load) or RESET before it, QUIT after it; the app's touch and joystick
 * actions do nothing here. With no QUIT and no --frames it stops after the
 * frame of its last line.
 *
 * Either way the core traces into OUT_DIR (retro_gbads_test_trace): trace.txt
 * and at each shot NAME.second / NAME.game (retro_gbads_test_shot); the host
 * adds NAME.frame.png, the last frame the core sent, and frames.txt, a line
 * for each frame shown: "index keys kind dim crcGame crcOther views" (the
 * frame's number from 1, the keys held, the second screen's kind and dim as
 * the core drew it (retro_gbads_test_shown), the crc32 of each 480 x 320 half,
 * the game's first, and the views in the map). SAVE goes into the core's
 * save RAM after the load, as RetroArch puts an .srm there, and the save RAM
 * comes out as OUT_DIR/game.srm before the game is unloaded, as RetroArch
 * writes one. The frontend's folders are OUT_DIR/save and OUT_DIR/system. A
 * state file is read as RetroArch reads one: RZIP (version 1 zlib, 2 zstd)
 * unwrapped, then a RASTATE's MEM block.
 *
 * Options:
 *   --frames N             stop after N frames
 *   --mode plain           each frame run once, shown and heard (the default)
 *   --mode serialize       each frame run once, then a retro_serialize and a
 *                          retro_unserialize of its state in
 *                          RUNAHEAD_SAME_INSTANCE
 *   --mode runahead=N      RetroArch's run-ahead in one instance (runahead.c),
 *                          N (1 to 12) frames ahead: each frame run RETAINED
 *                          and hidden, its state saved, N SPECULATIVE frames on
 *                          its keys (the last shown and heard), its state loaded
 *   --mode preemptive=N    RetroArch's preemptive frames (runahead.c), N (1 to
 *                          12) states kept in RUNAHEAD_SAME_INSTANCE: on a
 *                          frame whose keys differ from the last frame's, once
 *                          N are kept, the oldest loaded and the N frames since
 *                          run again on the new keys (REPLAY, hidden), each but
 *                          the first after a save; then every frame's state
 *                          saved and the frame run, shown; a load or a reset
 *                          starts the count kept again
 *   --mode netplay=N       netplay's rollback (netplay_frontend.c), N (1 to 60)
 *                          frames: each frame's state saved (ROLLBACK_NETPLAY)
 *                          and the frame run, shown; after every 30th frame the
 *                          state of N frames back loaded and those frames run
 *                          again on the keys they had (REPLAY, hidden), each
 *                          after a save; never back past a load, a reset, a
 *                          cheat, an option or the run's start
 *   --mode rewind=K        RetroArch's rewind (state_manager.c), K (1 to 300)
 *                          states: each frame's state saved before it
 *                          (NORMAL) into a ring of K and the frame run; for
 *                          K frames after each --rewind-at, no save: the
 *                          newest state in the ring taken off it and loaded,
 *                          and the frame run, kept, shown and heard; with the
 *                          ring run out, the oldest reached loaded again
 *   --mode second=N        RetroArch's run-ahead with a second instance
 *                          (runahead.c), N (1 to 12) frames ahead: a copy of
 *                          CORE.so (OUT_DIR/copy/gba_ds_libretro_copy.so)
 *                          loaded as a core of its own, with its own
 *                          environment, the same settings, and its trace in
 *                          OUT_DIR/copy. For its first 3 frames, as while
 *                          RetroArch makes the copy, runahead=N. Then each
 *                          frame run RETAINED, heard but not shown; on keys
 *                          unlike the last frame's, or with the copy new or
 *                          after a load or a reset, its state saved
 *                          (RUNAHEAD_SAME_BINARY) and loaded into the copy,
 *                          which runs N - 1 frames hidden; then a frame of
 *                          the copy shown, never heard (SPECULATIVE). Loads,
 *                          resets and cheats go to the first core; shots are
 *                          taken of both
 *   --compare DIR          trace.txt, every NAME.second / NAME.game and
 *                          game.srm the same as DIR's (another run's OUT_DIR),
 *                          and frames.txt in the plain, serialize, netplay
 *                          and rewind modes (not with preemptive=N, whose
 *                          keys take effect frames early, nor second=N, whose
 *                          frames shown are the copy's: by design); with
 *                          runahead=N
 *                          T2c instead: the second screen's half shown at
 *                          frame t (kind, dim, picture, views) is DIR's at t,
 *                          and the game's half shown at frame t is DIR's
 *                          at t + N, for every frame t whose keys and second
 *                          screen's kind in DIR stay the same to t + N with
 *                          nothing loaded, reset or changed by an --*-at
 *                          action between, and at least half the frames are such
 *   --option KEY=VALUE     a core option's value from the start
 *   --views on|off         whether the frontend presents views (default on)
 *   --gb                   the game is a Game Boy or Game Boy Color one: T4
 *                          expects the idle grey the app draws where the
 *                          second screen shows nothing (GB-3; black with
 *                          logoBlack)
 *   --no-phase, --no-context, --no-swfb, --no-save-dir, --no-system-dir
 *                          a frontend without GET_EXECUTION_PHASE,
 *                          GET_SAVESTATE_CONTEXT, GET_CURRENT_SOFTWARE_FRAMEBUFFER,
 *                          a save folder or a system folder
 *   --rzip                 --dump-state's files as RetroArch writes a state
 *                          file: a RASTATE's MEM block, in RZIP version 1 (zlib)
 *   --drop-copy-every N    second=N: after every N frames the copy unloaded,
 *                          deinitialised and closed, and made again from the
 *                          next frame on (its 3 frames' wait first), as
 *                          RetroArch does when a setting changes
 *   --map-by FRAME         the second screen shows a map (SHOWN_MAP) by FRAME,
 *                          after the last load or reset before it ("map-by: ...")
 *   --foreign              a core without the test hooks (mGBA's): no trace, no
 *                          T4 or its views, kind -1 in frames.txt; its frames
 *                          may be RGB565
 *   --sensors X,Y,Z        a frontend with motion sensors, held at these readings:
 *                          the accelerometer's X and Y in g, the gyro's Z in
 *                          radians a second (0 from one that isn't on). Each
 *                          one turned on must be off again after the unload
 *                          ("sensors: ...")
 *   --motor                a frontend with a rumble motor: its commands
 *                          counted, and it must be still after the unload
 *                          ("motor: ...")
 *   --rtc FILE             FILE (a 48-byte .rtc) into the core's
 *                          RETRO_MEMORY_RTC after the load, as RetroArch loads
 *                          a .rtc, the cartridge clock held at FILE's time
 *                          (GBADS_RTC_FIXED); the clock comes out as
 *                          OUT_DIR/game.rtc. It must come back as FILE latched
 *                          it, its current registers the latched ones (the
 *                          game wrote it back with its save), and the save RAM
 *                          must begin with those registers as the game read
 *                          them (tools/make_gb_test_rom.py's clock ROM copies
 *                          them there) ("rtc: ...")
 * Once FRAME frames have run (0: before the first), any number of times:
 *   --option-at FRAME:KEY=VALUE   a core option changed (before the next frame)
 *   --shot-at FRAME:NAME          a shot, as a trace's or a script's
 *   --cheat-at FRAME:INDEX:CODE   retro_cheat_set(INDEX, true, CODE)
 *   --reset-at FRAME              retro_reset
 *   --load-at FRAME:FILE          retro_unserialize of the state file FILE (at
 *                                 0 the startup load, else a player's)
 *   --expect-wram FRAME:OFFSET:HEX  the EWRAM byte at OFFSET is HEX in the
 *                                 bytes of a retro_serialize ("wram: ...")
 *   --dump-state FRAME:FILE[:same-instance]  the bytes of a retro_serialize
 *                                 (NORMAL, or RUNAHEAD_SAME_INSTANCE) into
 *                                 FILE, before anything else at that frame
 *   --rewind-at FRAME             rewind=K: the rewind key held for the next
 *                                 K frames
 * An action whose frame the run doesn't reach fails ("at: ...").
 *
 * Checks: T4 at each shot, the frame against the one NAME.second and
 * NAME.game make (host_t4; with runahead=N the second screen's half alone:
 * the game's is N frames on, which T2c checks; with second=N the copy's
 * files, the frame being its own); T4's views at each frame
 * (with --views on the two screens' views before it, off one map with no
 * views before the first frame and none after); the sound, about each shown
 * frame's share of the sample rate in force for it (SET_SYSTEM_AV_INFO
 * changes it); in the modes that save states, a retro_serialize_size
 * that stays the one first given ("size: ...") and states saved and loaded
 * ("runahead: ...", "netplay: ...", "rewind: ..."); with --map-by, the map
 * ("map-by: ...");
 * with second=N, after each load or reset once the copy is made, the copy's
 * trace: after the first frame_start since it next loaded a state, jump,
 * loaded STATE BLOCK n and new_subject (a load) or jump and restarted (a
 * reset), BLOCK the bytes of the block the first core's trace named at that
 * load, each copy's startup load naming a block when the first core's
 * latest load did, and no SET_SYSTEM_AV_INFO from the copy ("copy: ...").
 *
 * Exit 0: every check passed; 1: one failed (a line on stderr names it, as
 * "load: ..." or "T4 NAME: ..."); 2: setup or usage. */
/* GBASerializedState (--expect-wram): mGBA's gba.h first, then emu.h takes
 * its guard's name, GBA_H, over (as emu.c does) */
#include <mgba/flags.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/serialize.h>
#undef GBA_H
#include "../src/emu.h"
#include "../src/second.h"
#include <encodings/rzstd.h>
#include <libretro.h>
#include <zlib.h>
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#define HOST_W 480 /* the frame GET_CURRENT_SOFTWARE_FRAMEBUFFER offers */
#define HOST_H 640
#define HOST_FILE_MAX (256u << 20) /* the largest state or save file read */
#define HOST_OPTIONS 64
#define HOST_AT_MAX 64
#define HOST_AHEAD_MAX 12        /* RetroArch's MAX_RUNAHEAD_FRAMES */
#define HOST_ROLLBACK_MAX 60     /* netplay's NETPLAY_MAX_STALL_FRAMES */
#define HOST_ROLLBACK_EVERY 30   /* (netplay=N: frames between rollbacks) */
#define HOST_REWIND_MAX 300      /* (rewind=K: 5 s of states, about 3.5 MB each) */
#define HOST_RZIP_CHUNK 131072u  /* rzip_stream.h's RZIP_DEFAULT_CHUNK_SIZE */

/* a core's entry points (core: the one loaded; copy: run-ahead's second
 * instance, --mode second=N) */
typedef struct {
	void (*setEnvironment)(retro_environment_t);
	void (*setVideoRefresh)(retro_video_refresh_t);
	void (*setAudioSample)(retro_audio_sample_t);
	void (*setAudioSampleBatch)(retro_audio_sample_batch_t);
	void (*setInputPoll)(retro_input_poll_t);
	void (*setInputState)(retro_input_state_t);
	void (*init)(void);
	void (*deinit)(void);
	unsigned (*apiVersion)(void);
	void (*getSystemInfo)(struct retro_system_info*);
	void (*getSystemAvInfo)(struct retro_system_av_info*);
	void (*setControllerPortDevice)(unsigned, unsigned);
	void (*reset)(void);
	void (*run)(void);
	size_t (*serializeSize)(void);
	bool (*serialize)(void*, size_t);
	bool (*unserialize)(const void*, size_t);
	void (*cheatReset)(void);
	void (*cheatSet)(unsigned, bool, const char*);
	bool (*loadGame)(const struct retro_game_info*);
	bool (*loadGameSpecial)(unsigned, const struct retro_game_info*, size_t);
	void (*unloadGame)(void);
	unsigned (*getRegion)(void);
	void* (*getMemoryData)(unsigned);
	size_t (*getMemorySize)(unsigned);
	bool (*testConfig)(const void*, size_t);
	void (*testTrace)(const char*);
	void (*testShot)(const char*);
	int (*testShown)(bool*);
} HostCore;
static HostCore core, copy;

/* the frontend's options */
enum { MODE_PLAIN, MODE_SERIALIZE, MODE_RUNAHEAD, MODE_PREEMPTIVE, MODE_NETPLAY, MODE_SECOND, MODE_REWIND };
static struct {
	long frames; /* (-1: no limit) */
	const char* script;
	int mode, ahead;     /* (ahead: runahead's, preemptive's, netplay's or second's N, rewind's K) */
	const char* compare; /* --compare DIR */
	const char* rtc;     /* --rtc FILE */
	bool views, noPhase, noContext, noSwfb, noSaveDir, noSystemDir, rzip, foreign, gb, sensors, motor;
	float sensor[3]; /* --sensors X,Y,Z */
	long mapBy;     /* --map-by FRAME (0: none) */
	long dropEvery; /* --drop-copy-every N (0: never) */
	const char* options[HOST_OPTIONS]; /* --option KEY=VALUE */
	int optionN;
} opt = { .frames = -1, .views = true };

/* the --*-at actions, in the order given */
typedef struct {
	long frame;
	char what;       /* 'o' --option-at, 's' --shot-at, 'c' --cheat-at, 'r' --reset-at, 'l' --load-at, 'w' --expect-wram, 'd' --dump-state,
	                  * 'b' --rewind-at, 'p' --expect-pixel */
	const char* arg; /* KEY=VALUE, NAME, CODE, FILE, OFFSET:HEX or X,Y:HEX */
	unsigned index;  /* (a cheat's) */
	size_t offset;   /* (--expect-wram's, and the byte) */
	unsigned x, y, rgb; /* (--expect-pixel's) */
	uint8_t byte;
	bool done;
	bool same; /* (--dump-state's :same-instance) */
} HostAt;
static HostAt at[HOST_AT_MAX];
static int atN;

static const char* outDir;
static char saveDir[PATH_MAX + 8], systemDir[PATH_MAX + 8];
static FILE* framesF; /* OUT_DIR/frames.txt */
static int failures;
static char firstFailure[300];
static long frameNo; /* frames run */
static int shots;

/* what GET_SAVESTATE_CONTEXT and GET_EXECUTION_PHASE say now (a context
 * other than NORMAL is also GET_AUDIO_VIDEO_ENABLE's FAST_SAVESTATES: RetroArch
 * sets both from one flag, runloop.c); hidden: the frame's sound and picture
 * dropped (RetroArch's suspended audio, inactive video); videoOff, audioOff:
 * one of them (second=N: the first core's frames aren't shown, the copy's
 * never heard) */
static enum retro_savestate_context context = RETRO_SAVESTATE_CONTEXT_NORMAL;
static enum retro_execution_phase phase = RETRO_EXECUTION_PHASE_RETAINED;
static bool hidden, videoOff, audioOff;
/* second=N: the copy (copyDl: made), the frames run since it was asked for
 * (made after HOST_COPY_PENDING, or never: copyFailed), whether the next
 * frame loads the first core's state into it, whether the core called now
 * is the copy, whether the last frame shown was the copy's, and the copy's
 * options' update (its own, as RetroArch's copy has) */
#define HOST_COPY_PENDING 3
static void* copyDl;
static char copyDir[PATH_MAX + 8];
static int copyWait, copyMade;
static long copyLoads, copyChecksMade, copyChecksPassed;
static bool copyFailed, copyResync, inCopy, shownCopy, copyOptionsUpdated;
/* the copy check: each load ('l') or reset ('r') after frame while the copy
 * ran, and where the first core's trace and the copy's stood then and when
 * the copy next loaded a state (copyAt -1: not yet) */
typedef struct {
	char what;
	long frame, traceAt, copyAt;
} HostCopyCheck;
static HostCopyCheck* copyChecks;
static size_t copyCheckN;
/* and the copy made last (at frame copyMadeAt, the first core's trace then
 * copyMadeTraceAt bytes long): its startup load names a block if the first
 * core's latest load did (copyStartsWanted such copies, copyStartsChecked
 * passed) */
static long copyMadeAt, copyMadeTraceAt;
static bool copyStartPending;
static int copyStartsWanted, copyStartsChecked;
static const char* corePath;
static struct retro_game_info game;
static uint8_t* testCfg; /* the settings the core took (retro_gbads_test_config), for the copy */
static size_t testCfgN;
/* the states the serialize, runahead, preemptive and netplay modes keep:
 * aheadSlots of retro_serialize_size bytes as first given (RetroArch
 * measures it once) */
static uint8_t* aheadState;
static size_t aheadSize;
static int aheadSlots = 1;
static long kept;                           /* preemptive: frames run since a load or a reset */
static uint32_t keyRing[HOST_ROLLBACK_MAX]; /* netplay: each frame's keys, in its state's slot */
static long replays, replayed;              /* preemptive, netplay: replays, and the frames they ran */
/* rewind: the slot the next state goes in, the states kept, the frames
 * each was saved after, the slot last loaded (-1: none since a save), the
 * frames the rewind key is still held, the frames run back and the
 * earliest state they loaded */
static int rewindNext, rewindKept, rewindLast = -1;
static long rewindFrom[HOST_REWIND_MAX], rewindLeft, rewound, rewindEarliest = -1;
static long mapFrom, mapAt; /* --map-by: the last load or reset before it, and the first map shown after */
static bool rgb565;         /* a --foreign core's frames are RGB565 */
/* the frames after which a load, a reset, a cheat or an option changed the
 * game (T2c leaves out the frames whose run-ahead spans one) */
static long* jumps;
static size_t jumpN;

/* the core's options as it set them (SET_CORE_OPTIONS_V2), copied */
typedef struct {
	char* key;
	char* def;
	char* values[RETRO_NUM_CORE_OPTION_VALUES_MAX];
	int n;
	const char* value; /* now: def or one of values */
} HostOption;
static HostOption options[HOST_OPTIONS];
static int optionN;
static bool optionsUpdated; /* GET_VARIABLE_UPDATE: a value changed since the core last read one */
static unsigned inputDescriptors;

/* SET_VIDEO_VIEWS: the map now, how many calls came, and whether the last was refused;
 * whether each core (the first, the copy) has sent a frame since it was made */
static struct retro_video_view viewMap[RETRO_VIDEO_VIEWS_MAX];
static unsigned viewN, viewCalls;
static bool viewRefused, viewSeen[2];

static uint32_t swfb[HOST_W * HOST_H];
static uint32_t* frame; /* the last frame the core sent (frameW x frameH), up to av_info's largest */
static unsigned frameW, frameH, frameMaxW, frameMaxH;
static long framesShown, framesLent; /* (lent: sent in swfb) */
static unsigned long long audioFrames;
static struct retro_system_av_info avInfo; /* the core's, as SET_SYSTEM_AV_INFO last changed it */
static double audioWant;                   /* the audio frames expected: each shown frame's share of the rate then */
static bool gameBelow; /* the game in the frame's bottom half (the core's swap: the trace's settings', or gbads_screens) */

static uint32_t keys; /* the GBA's keys held this frame (K_*) */
static const uint32_t padKeys[16] = {
	[RETRO_DEVICE_ID_JOYPAD_B] = K_B, [RETRO_DEVICE_ID_JOYPAD_SELECT] = K_SELECT, [RETRO_DEVICE_ID_JOYPAD_START] = K_START,
	[RETRO_DEVICE_ID_JOYPAD_UP] = K_UP, [RETRO_DEVICE_ID_JOYPAD_DOWN] = K_DOWN, [RETRO_DEVICE_ID_JOYPAD_LEFT] = K_LEFT,
	[RETRO_DEVICE_ID_JOYPAD_RIGHT] = K_RIGHT, [RETRO_DEVICE_ID_JOYPAD_A] = K_A, [RETRO_DEVICE_ID_JOYPAD_L] = K_L,
	[RETRO_DEVICE_ID_JOYPAD_R] = K_R,
};

static void host_fail(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
static void host_fail(const char* fmt, ...) {
	char msg[sizeof(firstFailure)];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(msg, sizeof(msg), fmt, ap);
	va_end(ap);
	fprintf(stderr, "%s\n", msg);
	if (!failures++) snprintf(firstFailure, sizeof(firstFailure), "%s", msg);
}

static uint32_t le32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t) p[3] << 24; }
static unsigned le16(const uint8_t* p) { return p[0] | p[1] << 8; }
static void le32_put(uint8_t* p, uint32_t v) { p[0] = v & 0xFF, p[1] = v >> 8 & 0xFF, p[2] = v >> 16 & 0xFF, p[3] = v >> 24; }

static uint8_t* host_read_file(const char* path, size_t* n) {
	FILE* f = fopen(path, "rb");
	if (!f) return NULL;
	fseek(f, 0, SEEK_END);
	long len = ftell(f);
	fseek(f, 0, SEEK_SET);
	uint8_t* b = len > 0 && (unsigned long) len <= HOST_FILE_MAX ? malloc((size_t) len) : NULL;
	if (b && fread(b, 1, (size_t) len, f) != (size_t) len) free(b), b = NULL;
	fclose(f);
	*n = b ? (size_t) len : 0;
	return b;
}

/* ---- State files, as RetroArch reads them */

/* RZIP (libretro-common's rzip_stream.c): a 20-byte header ("#RZIPv", the
 * version, '#', u32 chunk size, u64 total size, little-endian), then chunks of
 * a u32 size and a zlib stream (version 1) or a zstd frame (2), each at most
 * a chunk's size unpacked. NULL and why on failure. */
static uint8_t* host_unrzip(const uint8_t* b, size_t n, size_t* outN, const char** why) {
	uint8_t version = b[6];
	uint32_t chunk = le32(b + 8);
	uint64_t total = le32(b + 12) | (uint64_t) le32(b + 16) << 32;
	if (version != 1 && version != 2) return *why = "an RZIP version other than 1 and 2", NULL;
	if (!chunk || !total || total > HOST_FILE_MAX) return *why = "a damaged RZIP header", NULL;
	uint8_t* out = malloc((size_t) total);
	size_t got = 0, at = 20;
	while (out && got < total) {
		size_t want = total - got < chunk ? (size_t) (total - got) : chunk, made = 0;
		uint32_t zn = at + 4 <= n ? le32(b + at) : 0;
		bool ok = zn && zn <= n - at - 4;
		if (ok && version == 1) {
			uLongf len = want;
			ok = uncompress(out + got, &len, b + at + 4, zn) == Z_OK;
			made = len;
		} else if (ok) ok = rzstd_decode(out + got, want, b + at + 4, zn, &made) == RZSTD_PROCESS_END;
		if (!ok || !made) {
			free(out);
			return *why = "a damaged RZIP chunk", NULL;
		}
		got += made, at += 4 + zn;
	}
	if (!out) *why = "no memory";
	*outN = got;
	return out;
}

/* A state file's bytes for retro_unserialize (NULL and why on failure): RZIP
 * unwrapped; of a RASTATE (task_save.c: "RASTATE", version 1, then blocks of a
 * 4-byte name, a u32 size and the bytes padded to 8, up to "END "), the MEM
 * block; anything else as it is (a state with no frontend wrapping). */
static uint8_t* host_state_file(const char* path, size_t* n, const char** why) {
	size_t len;
	uint8_t* b = host_read_file(path, &len);
	if (!b) return *why = "can't read it", NULL;
	if (len >= 20 && !memcmp(b, "#RZIPv", 6) && b[7] == '#') {
		uint8_t* u = host_unrzip(b, len, &len, why);
		free(b);
		if (!(b = u)) return NULL;
	}
	if (len >= 8 && !memcmp(b, "RASTATE", 7)) {
		size_t at = 8, mem = 0, memN = 0;
		bool found = false;
		if (b[7] != 1) *why = "a RASTATE version other than 1";
		while (!*why && at + 8 <= len && memcmp(b + at, "END ", 4)) {
			size_t size = le32(b + at + 4), padded = (size + 7) & ~(size_t) 7;
			at += 8;
			if (size > len - at) *why = "a RASTATE block longer than the file";
			else if (!memcmp(b + at - 8, "MEM ", 4)) found = true, mem = at, memN = size;
			at += padded < len - at ? padded : len - at;
		}
		if (!*why && !found) *why = "a RASTATE with no MEM block";
		if (*why) {
			free(b);
			return NULL;
		}
		memmove(b, b + mem, memN);
		len = memN;
	}
	*n = len;
	return b;
}

/* ---- The environment */

static void host_vlog(const char* who, enum retro_log_level level, const char* fmt, va_list ap) {
	static const char* names[] = { "debug", "info", "warn", "error" };
	fprintf(stderr, "[%s %s] ", who, (unsigned) level < 4 ? names[level] : "log");
	vfprintf(stderr, fmt, ap);
}
static void host_log(enum retro_log_level level, const char* fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	host_vlog("core", level, fmt, ap);
	va_end(ap);
}
static void host_copy_log(enum retro_log_level level, const char* fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	host_vlog("copy", level, fmt, ap);
	va_end(ap);
}

static void host_options_free(void) {
	for (int i = 0; i < optionN; ++i) {
		free(options[i].key), free(options[i].def);
		for (int j = 0; j < options[i].n; ++j) free(options[i].values[j]);
	}
	optionN = 0;
}

/* SET_CORE_OPTIONS_V2: the options (categories aside), each at its default */
static bool host_set_options(const struct retro_core_options_v2* o) {
	if (!o || !o->definitions) return false;
	host_options_free();
	for (const struct retro_core_option_v2_definition* d = o->definitions; d->key && optionN < HOST_OPTIONS; ++d) {
		HostOption* h = &options[optionN++];
		*h = (HostOption) { strdup(d->key) };
		for (int j = 0; j < RETRO_NUM_CORE_OPTION_VALUES_MAX && d->values[j].value; ++j) h->values[h->n++] = strdup(d->values[j].value);
		h->def = strdup(d->default_value ? d->default_value : h->n ? h->values[0] : "");
		h->value = h->def;
		for (int j = 0; j < h->n; ++j)
			if (!strcmp(h->values[j], h->def)) h->value = h->values[j];
	}
	return true;
}

static HostOption* host_option(const char* key) {
	for (int i = 0; i < optionN; ++i)
		if (!strcmp(options[i].key, key)) return &options[i];
	return NULL;
}

/* KEY=VALUE as the option's value (set false: only whether it can be); false
 * if the core has no such option or value */
static bool host_set_option(const char* kv, bool set) {
	char key[128];
	const char* eq = strchr(kv, '=');
	snprintf(key, sizeof(key), "%.*s", (int) (eq - kv), kv);
	HostOption* h = host_option(key);
	for (int j = 0; h && j < h->n; ++j)
		if (!strcmp(h->values[j], eq + 1)) {
			bool changed = h->value != h->values[j];
			if (set) optionsUpdated |= changed, copyOptionsUpdated |= changed, h->value = h->values[j];
			return true;
		}
	return false;
}

/* SET_VIDEO_VIEWS: an invalid map (too many views, none given, an empty
 * rectangle) is refused and leaves the one before */
static bool host_set_views(const struct retro_video_views* v) {
	++viewCalls;
	viewRefused = true;
	if (!v || v->num_views > RETRO_VIDEO_VIEWS_MAX || (v->num_views && !v->views)) return false;
	for (unsigned i = 0; i < v->num_views; ++i)
		if (!v->views[i].width || !v->views[i].height || v->views[i].eye > RETRO_VIDEO_VIEW_EYE_RIGHT) return false;
	if (v->num_views) memcpy(viewMap, v->views, v->num_views * sizeof(*viewMap));
	viewN = v->num_views;
	viewRefused = false;
	return true;
}

/* SET_SYSTEM_AV_INFO: the new timing taken (the sound's rate from this
 * frame's audio on); the core's geometry stays as it is */
static bool host_set_av_info(const struct retro_system_av_info* av) {
	static const char* phases[] = { "", " (a replay)", " (a speculative frame)" };
	if (!av) return false;
	printf("libretro-host: frame %ld%s%s%s: SET_SYSTEM_AV_INFO %.4f fps, %.0f Hz\n", frameNo + 1, inCopy ? " (the copy)" : "",
	       (unsigned) phase < 3 ? phases[phase] : "", hidden || videoOff ? " (hidden)" : "", av->timing.fps, av->timing.sample_rate);
	if (memcmp(&av->geometry, &avInfo.geometry, sizeof(av->geometry)))
		host_fail("video: SET_SYSTEM_AV_INFO at frame %ld changed the geometry", frameNo + 1);
	if (inCopy) /* (RetroArch takes it, though only the first core's sound is heard) */
		host_fail("copy: frame %ld: a SET_SYSTEM_AV_INFO from the second instance", frameNo + 1);
	avInfo.timing = av->timing;
	return true;
}

/* ---- --sensors and --motor: the frontend's motion sensors and rumble motor */
static bool accelOn, gyroOn, accelUsed, gyroUsed;
static uint16_t motorNow[2], motorMost;
static long motorCalls;
static bool host_sensor_state(unsigned port, enum retro_sensor_action action, unsigned rate) {
	switch (action) {
	case RETRO_SENSOR_ACCELEROMETER_ENABLE: accelOn = accelUsed = true; return true;
	case RETRO_SENSOR_ACCELEROMETER_DISABLE: accelOn = false; return true;
	case RETRO_SENSOR_GYROSCOPE_ENABLE: gyroOn = gyroUsed = true; return true;
	case RETRO_SENSOR_GYROSCOPE_DISABLE: gyroOn = false; return true;
	default: return false;
	}
}
static float host_sensor_input(unsigned port, unsigned id) {
	if (accelOn && id == RETRO_SENSOR_ACCELEROMETER_X) return opt.sensor[0];
	if (accelOn && id == RETRO_SENSOR_ACCELEROMETER_Y) return opt.sensor[1];
	if (gyroOn && id == RETRO_SENSOR_GYROSCOPE_Z) return opt.sensor[2];
	return 0;
}
static bool host_motor(unsigned port, enum retro_rumble_effect effect, uint16_t strength) {
	++motorCalls, motorNow[effect == RETRO_RUMBLE_WEAK] = strength;
	if (strength > motorMost) motorMost = strength;
	return true;
}
static void host_motion_end(void) {
	if (opt.sensors) {
		printf("libretro-host: sensors: accelerometer %s, gyro %s\n", accelUsed ? "used" : "not used", gyroUsed ? "used" : "not used");
		if (accelOn || gyroOn) host_fail("sensors: the %s left on after the unload", accelOn ? "accelerometer" : "gyro");
	}
	if (opt.motor) {
		printf("libretro-host: motor: %ld commands, the strongest %u of 65535\n", motorCalls, motorMost);
		if (motorNow[0] || motorNow[1]) host_fail("motor: left running after the unload");
	}
}

static bool host_environment(unsigned cmd, void* data) {
	switch (cmd) {
	case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
		if (opt.noSystemDir) return false;
		*(const char**) data = systemDir;
		return true;
	case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
		if (opt.noSaveDir) return false;
		*(const char**) data = saveDir;
		return true;
	case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
		enum retro_pixel_format f = *(const enum retro_pixel_format*) data;
		if (f != RETRO_PIXEL_FORMAT_XRGB8888 && !(opt.foreign && f == RETRO_PIXEL_FORMAT_RGB565)) return false;
		rgb565 = f == RETRO_PIXEL_FORMAT_RGB565;
		return true;
	}
	case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((struct retro_log_callback*) data)->log = host_log; return true;
	case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION: *(unsigned*) data = 2; return true;
	case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2: return host_set_options(data);
	case RETRO_ENVIRONMENT_GET_VARIABLE: {
		struct retro_variable* v = data;
		HostOption* h = v && v->key ? host_option(v->key) : NULL;
		if (v) v->value = h ? h->value : NULL;
		optionsUpdated = false; /* (as RetroArch: any read takes the update) */
		return true;
	}
	case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool*) data = optionsUpdated; return true;
	case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
		inputDescriptors = 0;
		for (const struct retro_input_descriptor* d = data; d && d->description; ++d) ++inputDescriptors;
		return true;
	case RETRO_ENVIRONMENT_GET_SAVESTATE_CONTEXT:
		if (opt.noContext) return false;
		if (data) *(enum retro_savestate_context*) data = context;
		return true;
	case RETRO_ENVIRONMENT_GET_EXECUTION_PHASE:
		if (opt.noPhase) return false;
		if (data) *(enum retro_execution_phase*) data = phase;
		return true;
	case RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE:
		if (data)
			*(int*) data = (hidden || videoOff ? 0 : RETRO_AV_ENABLE_VIDEO) | (hidden || audioOff ? 0 : RETRO_AV_ENABLE_AUDIO) |
			               (context != RETRO_SAVESTATE_CONTEXT_NORMAL ? RETRO_AV_ENABLE_FAST_SAVESTATES : 0);
		return true;
	case RETRO_ENVIRONMENT_GET_SENSOR_INTERFACE:
		if (!opt.sensors) return false;
		*(struct retro_sensor_interface*) data = (struct retro_sensor_interface) { host_sensor_state, host_sensor_input };
		return true;
	case RETRO_ENVIRONMENT_GET_RUMBLE_INTERFACE:
		if (!opt.motor) return false;
		((struct retro_rumble_interface*) data)->set_rumble_state = host_motor;
		return true;
	case RETRO_ENVIRONMENT_GET_VIDEO_VIEWS_STATUS:
		if (!data) return false;
		*(unsigned*) data = opt.views ? RETRO_VIDEO_VIEWS_STATUS_PRESENTS : 0;
		return true;
	case RETRO_ENVIRONMENT_SET_VIDEO_VIEWS: return host_set_views(data);
	case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO: return host_set_av_info(data);
	case RETRO_ENVIRONMENT_GET_CURRENT_SOFTWARE_FRAMEBUFFER: {
		struct retro_framebuffer* fb = data;
		if (opt.noSwfb || !fb || fb->width != HOST_W || fb->height != HOST_H) return false;
		fb->data = swfb, fb->pitch = HOST_W * sizeof(*swfb), fb->format = RETRO_PIXEL_FORMAT_XRGB8888;
		fb->memory_flags = RETRO_MEMORY_TYPE_CACHED;
		return true;
	}
	default: return false;
	}
}

/* The copy's environment (runahead.c runloop_environment_secondary_core_hook):
 * the first core's, but what only that one declares (its options, its input
 * descriptors) taken and not kept, and its own log and options' update */
static bool host_copy_environment(unsigned cmd, void* data) {
	switch (cmd) {
	case RETRO_ENVIRONMENT_SET_CORE_OPTIONS_V2:
	case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS: return true;
	case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((struct retro_log_callback*) data)->log = host_copy_log; return true;
	case RETRO_ENVIRONMENT_GET_VARIABLE: {
		bool was = optionsUpdated;
		bool ok = host_environment(cmd, data);
		optionsUpdated = was, copyOptionsUpdated = false;
		return ok;
	}
	case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool*) data = copyOptionsUpdated; return true;
	default: return host_environment(cmd, data);
	}
}

/* ---- Video, audio, input */

/* T4's views, at each frame: with --views on (and the core's gbads_views not
 * disabled), the two screens' views (docs/LIBRETRO.md, Frame layout) sent
 * before it; off, one map with no views before each core's first frame (or
 * the first after gbads_views changed) and none after */
static void host_check_views(void) {
	static const struct retro_video_view two[2] = {
		{ 0, 0, HOST_W, HOST_H / 2, 0, RETRO_VIDEO_VIEW_EYE_NONE, 0.0f },
		{ 0, HOST_H / 2, HOST_W, HOST_H / 2, 1, RETRO_VIDEO_VIEW_EYE_NONE, 0.0f },
	};
	static unsigned callsBefore;
	static bool told, wantedBefore = true;
	const char* why = NULL;
	HostOption* o = host_option("gbads_views");
	bool want = opt.views && !(o && !strcmp(o->value, "disabled"));
	if (want != wantedBefore) viewSeen[0] = viewSeen[1] = false, wantedBefore = want;
	if (viewCalls != callsBefore && viewRefused) why = "the last SET_VIDEO_VIEWS refused";
	else if (want && viewCalls == callsBefore) why = "no SET_VIDEO_VIEWS before it";
	else if (want && (viewN != 2 || memcmp(viewMap, two, sizeof(two)))) why = "not the two screens' views";
	else if (!want && !viewSeen[inCopy] && (viewCalls - callsBefore != 1 || viewN)) why = "not one SET_VIDEO_VIEWS with no views before it";
	else if (!want && viewSeen[inCopy] && viewCalls != callsBefore) why = "a SET_VIDEO_VIEWS after the first frame";
	callsBefore = viewCalls, viewSeen[inCopy] = true;
	if (why && !told) told = true, host_fail("T4 views: frame %ld: %s", frameNo + 1, why);
}

static void host_video(const void* data, unsigned w, unsigned h, size_t pitch) {
	static bool told;
	if (!opt.foreign) host_check_views();
	if (!data || hidden || videoOff) return; /* (the frame before, again; or one RetroArch drops) */
	if (w > frameMaxW || h > frameMaxH || pitch < w * (rgb565 ? 2 : sizeof(*frame))) {
		if (!told) told = true, host_fail("video: a %ux%u frame (pitch %zu), outside the core's %ux%u", w, h, pitch, frameMaxW, frameMaxH);
		return;
	}
	for (unsigned y = 0; y < h; ++y) {
		const uint8_t* row = (const uint8_t*) data + y * pitch;
		if (!rgb565) memcpy(frame + (size_t) y * w, row, w * sizeof(*frame));
		for (unsigned x = 0; rgb565 && x < w; ++x) { /* (to 0x00RRGGBB) */
			unsigned p = le16(row + 2 * x);
			frame[(size_t) y * w + x] = (p >> 8 & 0xF8) << 16 | (p >> 3 & 0xFC) << 8 | (p << 3 & 0xF8);
		}
	}
	frameW = w, frameH = h, shownCopy = inCopy;
	++framesShown;
	framesLent += data == swfb;
}
static void host_audio_sample(int16_t left, int16_t right) { audioFrames += !hidden && !audioOff; }
static size_t host_audio_batch(const int16_t* data, size_t n) {
	if (!hidden && !audioOff) audioFrames += n;
	return n;
}
static void host_input_poll(void) {}
static int16_t host_input_state(unsigned port, unsigned device, unsigned index, unsigned id) {
	return port == 0 && (device & RETRO_DEVICE_MASK) == RETRO_DEVICE_JOYPAD && index == 0 && id < 16 && (keys & padKeys[id]);
}

/* ---- What a trace or a script asks for */

static void host_due(bool shots);
static void host_dumps(void);
static void host_game_changed(char what);
static bool host_copy_create(void);
static void host_copy_destroy(void);
static void host_copy_check(void);

/* a load, a reset, a cheat or an option after frameNo frames */
static void host_jumped(void) {
	long* grown = realloc(jumps, (jumpN + 1) * sizeof(*jumps));
	if (grown) jumps = grown, jumps[jumpN++] = frameNo;
}

/* what a mode that saves states calls itself in its failures */
static const char* host_ahead_name(void) {
	return opt.mode == MODE_NETPLAY ? "netplay" : opt.mode == MODE_REWIND ? "rewind" : "runahead";
}

/* a state saved as RetroArch's run-ahead, preemptive frames, netplay and
 * rewind save one: in context c, into slot's retro_serialize_size bytes as
 * first given */
static bool host_ahead_save(int slot, enum retro_savestate_context c) {
	static bool toldSize, told;
	size_t n = core.serializeSize();
	if (!aheadSize && n && (aheadState = calloc((size_t) aheadSlots, n))) aheadSize = n;
	if (aheadSize && n != aheadSize && !toldSize)
		toldSize = true, host_fail("size: frame %ld: retro_serialize_size %zu, first %zu", frameNo + 1, n, aheadSize);
	context = c;
	bool ok = aheadSize && core.serialize(aheadState + (size_t) slot * aheadSize, aheadSize);
	context = RETRO_SAVESTATE_CONTEXT_NORMAL;
	if (!ok && !told)
		told = true, host_fail("%s: frame %ld: retro_serialize of %zu bytes failed", host_ahead_name(), frameNo + 1, aheadSize);
	return ok;
}
static bool host_ahead_load(int slot, enum retro_savestate_context c) {
	static bool told;
	context = c;
	bool ok = aheadSize && core.unserialize(aheadState + (size_t) slot * aheadSize, aheadSize);
	context = RETRO_SAVESTATE_CONTEXT_NORMAL;
	if (!ok && !told)
		told = true, host_fail("%s: frame %ld: retro_unserialize of %zu bytes failed", host_ahead_name(), frameNo + 1, aheadSize);
	return ok;
}

/* RetroArch's run-ahead in one instance (runahead.c): the frame kept
 * (RETAINED) and hidden, its state saved; N frames on its keys
 * (SPECULATIVE: RetroArch polls no new input for them), all but the last
 * hidden; the state loaded, RETAINED again */
static void host_run_ahead(void) {
	hidden = true;
	core.run();
	hidden = false;
	if (!host_ahead_save(0, RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_INSTANCE)) return;
	phase = RETRO_EXECUTION_PHASE_SPECULATIVE;
	for (int i = 1; i <= opt.ahead; ++i) {
		hidden = i < opt.ahead;
		core.run();
	}
	hidden = false;
	phase = RETRO_EXECUTION_PHASE_RETAINED;
	host_ahead_load(0, RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_INSTANCE);
}

/* RetroArch's preemptive frames (runahead.c preempt_run): N states kept, the
 * oldest at start. On a frame whose keys differ from the last frame's, once
 * N are kept, the oldest loaded and the N frames since run again on this
 * frame's keys (REPLAY, hidden), each but the first after a save into its
 * slot; then this frame's state saved into start's slot and the frame run,
 * kept and shown. (Its context: RUNAHEAD_SAME_INSTANCE, runahead.c
 * preempt_init.) */
static void host_preemptive(void) {
	static uint32_t last; /* (RetroArch's joypad_state, zeroed) */
	static int start;
	const enum retro_savestate_context c = RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_INSTANCE;
	bool dirty = keys != last;
	last = keys;
	if (dirty && kept >= opt.ahead) {
		hidden = true;
		if (host_ahead_load(start, c)) {
			phase = RETRO_EXECUTION_PHASE_REPLAY;
			core.run();
			for (int i = (start + 1) % opt.ahead; i != start; i = (i + 1) % opt.ahead) {
				host_ahead_save(i, c);
				core.run();
			}
			phase = RETRO_EXECUTION_PHASE_RETAINED;
			++replays, replayed += opt.ahead;
		}
		hidden = false;
	}
	host_ahead_save(start, c);
	start = (start + 1) % opt.ahead;
	core.run();
	++kept;
}

/* Netplay's rollback (netplay_frontend.c), N frames: each frame's state saved
 * before it (ROLLBACK_NETPLAY, in slot frameNo % N) and the frame run, kept
 * and shown. After every 30th, as when a peer's input comes late, the state
 * of N frames back loaded and those frames run again on the keys they had
 * (REPLAY, hidden), each after a save, as netplay keeps the states it
 * replays. Never back past a load, a reset, a cheat or an option (netplay
 * replays from the states they make), nor past the run's start. */
static void host_netplay(void) {
	const enum retro_savestate_context c = RETRO_SAVESTATE_CONTEXT_ROLLBACK_NETPLAY;
	long t = frameNo + 1, back = opt.ahead; /* (this frame's number; the frames replayed) */
	uint32_t now = keys;
	host_ahead_save((int) (frameNo % opt.ahead), c);
	keyRing[frameNo % opt.ahead] = keys;
	core.run();
	if (t % HOST_ROLLBACK_EVERY) return;
	long from = jumpN ? jumps[jumpN - 1] : 0; /* (the frames run before the oldest state it may load) */
	if (t - from < back) back = t - from;
	hidden = true;
	if (host_ahead_load((int) ((t - back) % opt.ahead), c)) {
		phase = RETRO_EXECUTION_PHASE_REPLAY;
		for (long f = t - back; f < t; ++f) { /* (f: the frames run before it) */
			host_ahead_save((int) (f % opt.ahead), c);
			keys = keyRing[f % opt.ahead];
			core.run();
		}
		phase = RETRO_EXECUTION_PHASE_RETAINED;
		++replays, replayed += back;
	}
	hidden = false;
	keys = now;
}

/* RetroArch's rewind (state_manager.c), K states: each frame's state saved
 * before it (NORMAL: content_serialize_state_rewind) into the ring and the
 * frame run. While the rewind key is held (--rewind-at), no save: the
 * newest state kept taken off the ring and loaded, then the frame run on
 * this frame's keys, kept, shown and heard; with none left, the last one
 * loaded again ("rewind reached the end"). Each load is a load as
 * --map-by sees it. */
static void host_rewind(void) {
	const enum retro_savestate_context c = RETRO_SAVESTATE_CONTEXT_NORMAL;
	if (!rewindLeft) {
		if (host_ahead_save(rewindNext, c)) {
			rewindFrom[rewindNext] = frameNo, rewindLast = -1;
			rewindNext = (rewindNext + 1) % opt.ahead;
			if (rewindKept < opt.ahead) ++rewindKept;
		}
		core.run();
		return;
	}
	--rewindLeft, ++rewound;
	if (rewindKept) rewindNext = (rewindNext + opt.ahead - 1) % opt.ahead, --rewindKept, rewindLast = rewindNext;
	if (rewindLast >= 0 && host_ahead_load(rewindLast, c)) {
		if (rewindEarliest < 0 || rewindFrom[rewindLast] < rewindEarliest) rewindEarliest = rewindFrom[rewindLast];
		host_jumped();
		host_game_changed('l');
	}
	core.run();
}

static long host_file_size(const char* path) {
	struct stat st;
	return stat(path, &st) ? 0 : (long) st.st_size;
}

/* the first core's state, just saved, into the copy (RUNAHEAD_SAME_BINARY,
 * SPECULATIVE: runahead.c); a check waiting for it marks where the copy's
 * trace stands */
static bool host_copy_load(void) {
	static bool told;
	char path[PATH_MAX + 32];
	context = RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_BINARY, phase = RETRO_EXECUTION_PHASE_SPECULATIVE, inCopy = true;
	bool ok = aheadSize && copy.unserialize(aheadState, aheadSize);
	context = RETRO_SAVESTATE_CONTEXT_NORMAL, phase = RETRO_EXECUTION_PHASE_RETAINED, inCopy = false;
	if (!ok && !told) told = true, host_fail("runahead: frame %ld: the copy's retro_unserialize of %zu bytes failed", frameNo + 1, aheadSize);
	if (!ok) return false;
	++copyLoads;
	snprintf(path, sizeof(path), "%s/trace.txt", copyDir);
	if (copyCheckN && copyChecks[copyCheckN - 1].copyAt < 0) copyChecks[copyCheckN - 1].copyAt = host_file_size(path);
	return true;
}

/* a frame of the copy on this frame's keys (RetroArch gives it the last
 * input), SPECULATIVE, never heard; shown or not */
static void host_copy_run(bool shown) {
	inCopy = audioOff = true, videoOff = !shown, phase = RETRO_EXECUTION_PHASE_SPECULATIVE;
	copy.run();
	inCopy = audioOff = videoOff = false, phase = RETRO_EXECUTION_PHASE_RETAINED;
}

/* RetroArch's run-ahead with a second instance (runahead.c), N frames
 * ahead. While the copy is being made (its first HOST_COPY_PENDING frames),
 * run-ahead in one instance. Then the frame kept (RETAINED), heard but not
 * shown; on keys unlike the last frame's, or with the copy new or after a
 * load or a reset, its state saved (RUNAHEAD_SAME_BINARY) and loaded into
 * the copy, which runs N - 1 frames hidden; then a frame of the copy, shown.
 * A copy that can't be made: each frame once, as RetroArch then runs it. */
static void host_second(void) {
	static uint32_t last; /* (RetroArch's last input, zeroed) */
	copyResync |= keys != last;
	last = keys;
	if (copyDl && opt.dropEvery && !(frameNo % opt.dropEvery)) {
		host_copy_check(); /* (its trace is the next copy's to write) */
		host_copy_destroy();
		printf("libretro-host: after frame %ld: the second instance dropped\n", frameNo);
	}
	if (!copyDl && !copyFailed && copyWait < HOST_COPY_PENDING) {
		++copyWait;
		host_run_ahead();
		return;
	}
	if (!copyDl && (copyFailed || !host_copy_create())) {
		core.run();
		return;
	}
	videoOff = true;
	core.run();
	videoOff = false;
	if (copyResync) {
		copyResync = false;
		if (!host_ahead_save(0, RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_BINARY) || !host_copy_load()) return;
		for (int i = 1; i < opt.ahead; ++i) host_copy_run(false);
	}
	host_copy_run(true);
}

static void host_frame(uint32_t k) {
	long shown = framesShown;
	keys = k;
	host_due(false);
	if (opt.mode == MODE_RUNAHEAD) host_run_ahead();
	else if (opt.mode == MODE_PREEMPTIVE) host_preemptive();
	else if (opt.mode == MODE_NETPLAY) host_netplay();
	else if (opt.mode == MODE_SECOND) host_second();
	else if (opt.mode == MODE_REWIND) host_rewind();
	else {
		core.run();
		if (opt.mode == MODE_SERIALIZE && host_ahead_save(0, RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_INSTANCE))
			host_ahead_load(0, RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_INSTANCE);
	}
	++frameNo;
	if (framesShown != shown) {
		bool dim = false;
		audioWant += avInfo.timing.sample_rate / (16777216.0 / 280896.0);
		int kind = opt.foreign ? -1 : shownCopy && copyDl ? copy.testShown(&dim) : core.testShown(&dim);
		if (kind == SHOWN_MAP && frameNo <= opt.mapBy && !mapAt) mapAt = frameNo;
		size_t n = (size_t) frameW * (frameH / 2) * sizeof(*frame);
		const uint8_t* half[2] = { (const uint8_t*) frame, (const uint8_t*) frame + n };
		fprintf(framesF, "%ld %x %d %d %08lx %08lx %u\n", frameNo, (unsigned) keys, kind, dim, crc32(0, half[gameBelow], (uInt) n),
		        crc32(0, half[!gameBelow], (uInt) n), viewN);
	}
	host_dumps();
	host_due(true);
}

/* second=N, a load or a reset (what 'l' or 'r'): the copy loads the first
 * core's state at the next frame, as RetroArch's unserialize and reset hooks
 * make it; once it is made, a check of what it was told, where the first
 * core's trace stands now (one before it that the copy hasn't loaded a state
 * since gives way: the copy hears of the last) */
static void host_copy_expect(char what) {
	char path[PATH_MAX + 16];
	copyResync = true;
	if (!copyDl) return;
	if (!copyCheckN || copyChecks[copyCheckN - 1].copyAt >= 0) {
		HostCopyCheck* grown = realloc(copyChecks, (copyCheckN + 1) * sizeof(*copyChecks));
		if (!grown) return;
		copyChecks = grown, ++copyCheckN;
	}
	snprintf(path, sizeof(path), "%s/trace.txt", outDir);
	copyChecks[copyCheckN - 1] = (HostCopyCheck) { what, frameNo, host_file_size(path), -1 };
}

/* a load or a reset (what 'l' or 'r'): preemptive frames keep states again
 * from none (CMD_EVENT_PREEMPT_RESET_BUFFER), --map-by looks for a map after
 * it, and second=N's copy is told */
static void host_game_changed(char what) {
	kept = 0;
	if (frameNo < opt.mapBy) mapFrom = frameNo, mapAt = 0;
	if (opt.mode == MODE_SECOND) host_copy_expect(what);
}

static void host_load(const char* path) {
	const char* why = NULL;
	size_t n = 0;
	host_jumped();
	uint8_t* b = host_state_file(path, &n, &why);
	if (b && !core.unserialize(b, n)) why = "retro_unserialize refused it";
	if (why) host_fail("load: %s: %s", path, why);
	else host_game_changed('l');
	free(b);
}

/* --expect-wram: the EWRAM byte at offset in a retro_serialize's bytes now
 * (a GBA DS state starts as mGBA's GBASerializedState) */
static void host_expect_wram(size_t offset, uint8_t want) {
	size_t n = core.serializeSize(), pos = offsetof(struct GBASerializedState, wram) + offset;
	uint8_t* b = n ? malloc(n) : NULL;
	if (!b || !core.serialize(b, n)) host_fail("wram: frame %ld: retro_serialize gave no state (%zu bytes)", frameNo, n);
	else if (pos >= n) host_fail("wram: frame %ld: a %zu-byte state has no EWRAM 0x%zX", frameNo, n, offset);
	else if (b[pos] != want) host_fail("wram: frame %ld: EWRAM 0x%zX is %02X, not %02X", frameNo, offset, b[pos], want);
	free(b);
}

/* the game's own pixel (240 x 160) in the last frame sent: the middle of its square in the game's half */
static void host_expect_pixel(unsigned x, unsigned y, unsigned want) {
	if (frameW != HOST_W || frameH != HOST_H) {
		host_fail("pixel: frame %ld: a %ux%u frame, not the two screens", frameNo, frameW, frameH);
		return;
	}
	uint32_t got = frame[(size_t) ((gameBelow ? HOST_H / 2 : 0) + y * 2 + 1) * HOST_W + x * 2 + 1] & 0xFFFFFF;
	if (got != want) host_fail("pixel: frame %ld: the game's %u,%u is %06X, not %06X", frameNo, x, y, got, want);
}

/* A state file as RetroArch writes one (task_save.c, rzip_stream.c): a
 * RASTATE, version 1, of the MEM block (name, u32 size, the bytes padded to
 * 8) and END, in RZIP version 1: 131072-byte chunks, each a u32 size and a
 * zlib stream at level 6. NULL on failure. */
static uint8_t* host_rzip(const uint8_t* b, size_t n, size_t* outN) {
	size_t ra = 8 + 8 + ((n + 7) & ~(size_t) 7) + 8, chunks = (ra + HOST_RZIP_CHUNK - 1) / HOST_RZIP_CHUNK, at = 20;
	uint8_t* s = calloc(1, ra);
	uint8_t* z = s ? malloc(20 + chunks * (4 + compressBound(HOST_RZIP_CHUNK))) : NULL;
	if (!z) {
		free(s);
		return NULL;
	}
	memcpy(s, "RASTATE", 7), s[7] = 1, memcpy(s + 8, "MEM ", 4), le32_put(s + 12, (uint32_t) n), memcpy(s + 16, b, n);
	memcpy(s + ra - 8, "END ", 4);
	memcpy(z, "#RZIPv", 6), z[6] = 1, z[7] = '#';
	le32_put(z + 8, HOST_RZIP_CHUNK), le32_put(z + 12, (uint32_t) ra), le32_put(z + 16, (uint32_t) ((uint64_t) ra >> 32));
	for (size_t i = 0; i < chunks; ++i) {
		size_t in = ra - i * HOST_RZIP_CHUNK < HOST_RZIP_CHUNK ? ra - i * HOST_RZIP_CHUNK : HOST_RZIP_CHUNK;
		uLongf len = compressBound(HOST_RZIP_CHUNK);
		if (compress2(z + at + 4, &len, s + i * HOST_RZIP_CHUNK, in, 6) != Z_OK) {
			free(s), free(z);
			return NULL;
		}
		le32_put(z + at, (uint32_t) len);
		at += 4 + len;
	}
	free(s);
	*outN = at;
	return z;
}

/* --dump-state: a retro_serialize's bytes now (NORMAL, or with same
 * RUNAHEAD_SAME_INSTANCE: a run-ahead state) into path; with --rzip as
 * RetroArch writes a state file */
static void host_dump(const char* path, bool same) {
	size_t n = core.serializeSize(), outN = n;
	uint8_t* b = n ? malloc(n) : NULL;
	context = same ? RETRO_SAVESTATE_CONTEXT_RUNAHEAD_SAME_INSTANCE : RETRO_SAVESTATE_CONTEXT_NORMAL;
	bool ok = b && core.serialize(b, n);
	context = RETRO_SAVESTATE_CONTEXT_NORMAL;
	uint8_t* out = ok && opt.rzip ? host_rzip(b, n, &outN) : b;
	FILE* f = ok && out ? fopen(path, "wb") : NULL;
	bool written = f && fwrite(out, 1, outN, f) == outN;
	if (f) written &= !fclose(f);
	if (!ok) host_fail("dump: frame %ld: retro_serialize gave no state (%zu bytes)", frameNo, n);
	else if (!written) host_fail("dump: frame %ld: can't write %s", frameNo, path);
	else printf("libretro-host: after frame %ld: dump-state %s (%zu bytes%s)\n", frameNo, path, n, opt.rzip ? ", in a RetroArch state file" : "");
	if (out != b) free(out);
	free(b);
}

/* the --dump-state dumps due now (frameNo frames run): at that frame, before
 * anything else (a load among them) */
static void host_dumps(void) {
	for (int i = 0; i < atN; ++i)
		if (at[i].what == 'd' && !at[i].done && at[i].frame == frameNo) at[i].done = true, host_dump(at[i].arg, at[i].same);
}

static uint32_t host_xrgb(uint32_t p) { return (p & 0xFF) << 16 | (p & 0xFF00) | (p >> 16 & 0xFF); }
static uint32_t host_dimmed(uint32_t p) {
	return ((p >> 16 & 0xFF) * 135 / 255) << 16 | ((p >> 8 & 0xFF) * 135 / 255) << 8 | (p & 0xFF) * 135 / 255;
}

/* T4 (docs/LIBRETRO.md, Frame layout): the last frame against the one shot
 * NAME's NAME.second (int32 kind, dim, w, h, then the picture) and NAME.game
 * (int32 240, 160, the game) make. The game at 2x in its half (gameBelow);
 * in the other, by the second screen's kind: nothing black (with --gb the
 * idle grey 0x303030, or black with logoBlack), the HUD as it is, the idle
 * logo with no picture grey 0x303030 (with one, at 2 / sub: sub its pixels
 * to a GBA pixel, w / 240), any other picture at 2x centred on black;
 * dimmed as the app dims it (black at alpha 120: each channel c * 135 / 255).
 * mGBA's 0xXXBBGGRR to 0x00RRGGBB. The files are dir's; half: the second
 * screen's half alone. */
static void host_t4(const char* dir, const char* name, bool half) {
	enum { HALF = HOST_W * HOST_H / 2 };
	char path[PATH_MAX + 256];
	size_t sn = 0, gn = 0;
	int32_t head[4] = { 0 }, ghead[2] = { 0 };
	snprintf(path, sizeof(path), "%s/%s.second", dir, name);
	uint8_t* s = host_read_file(path, &sn);
	snprintf(path, sizeof(path), "%s/%s.game", dir, name);
	uint8_t* g = host_read_file(path, &gn);
	uint32_t* want = malloc(sizeof(swfb));
	if (s && sn >= sizeof(head)) memcpy(head, s, sizeof(head));
	if (g && gn >= sizeof(ghead)) memcpy(ghead, g, sizeof(ghead));
	int kind = head[0], dim = head[1], w = head[2], h = head[3];
	int k = kind == SHOWN_HUD ? 1 : 2 / (kind == SHOWN_LOGO && w >= GBA_W ? w / GBA_W : 1);
	const char* why = NULL;
	if (!s || !g) why = "no .second or .game";
	else if (!want) why = "no memory";
	else if (w < 0 || h < 0 || sn != sizeof(head) + (size_t) w * h * 4) why = "a damaged .second";
	else if (ghead[0] != GBA_W || ghead[1] != GBA_H || gn != sizeof(ghead) + GBA_W * GBA_H * 4) why = "a damaged .game";
	else if (k < 1 || k * w > HOST_W || k * h > HOST_H / 2) why = "a second-screen picture bigger than its half";
	else if (frameW != HOST_W || frameH != HOST_H) why = "the frame isn't 480x640";
	if (!why) {
		const uint32_t* gpx = (const uint32_t*) (g + sizeof(ghead));
		const uint32_t* spx = (const uint32_t*) (s + sizeof(head));
		uint32_t* game = want + (gameBelow ? HALF : 0);
		uint32_t* other = want + (gameBelow ? 0 : HALF);
		bool black = testCfg && ((const Config*) testCfg)->logoBlack;
		uint32_t back = (kind == SHOWN_LOGO && !w) || (kind == SHOWN_OFF && opt.gb && !black) ? 0x303030 : 0;
		int x0 = (HOST_W - k * w) / 2, y0 = (HOST_H / 2 - k * h) / 2;
		for (int y = 0; y < HOST_H / 2; ++y)
			for (int x = 0; x < HOST_W; ++x) {
				bool in = x >= x0 && x < x0 + k * w && y >= y0 && y < y0 + k * h;
				uint32_t p = in ? host_xrgb(spx[(y - y0) / k * w + (x - x0) / k]) : back;
				game[y * HOST_W + x] = host_xrgb(gpx[y / 2 * GBA_W + x / 2]);
				other[y * HOST_W + x] = dim ? host_dimmed(p) : p;
			}
		size_t bad = 0, first = 0, from = 0, to = (size_t) HOST_W * HOST_H;
		if (half) from = gameBelow ? 0 : HALF, to = from + HALF;
		for (size_t i = from; i < to; ++i)
			if (frame[i] != want[i] && !bad++) first = i;
		if (bad)
			host_fail("T4 %s: %zu pixels differ, the first (%zu, %zu) 0x%08x, not 0x%08x (second screen: kind %d, dim %d, %dx%d; the game %s)",
			          name, bad, first % HOST_W, first / HOST_W, (unsigned) frame[first], (unsigned) want[first], kind, dim, w, h,
			          gameBelow ? "below" : "on top");
	} else host_fail("T4 %s: %s", name, why);
	free(s), free(g), free(want);
}

/* the core's NAME.second / NAME.game (and the copy's, second=N), and
 * NAME.frame.png (NAME: the shot's file name, its folder and extension
 * dropped, as the module names it); T4: with runahead=N, or second=N before
 * the copy is made, of the second screen's half alone */
static void host_shot(const char* shot) {
	char name[200], path[PATH_MAX + 256];
	const char* slash = strrchr(shot, '/');
	bool ofCopy = shownCopy && copyDl; /* (the frame shown is the copy's) */
	if (!opt.foreign) core.testShot(shot);
	if (ofCopy) copy.testShot(shot);
	++shots;
	snprintf(name, sizeof(name), "%s", slash ? slash + 1 : shot);
	if (strrchr(name, '.')) *strrchr(name, '.') = 0;
	if (!frameW) {
		host_fail("T4 %s: no frame sent before it", name);
		return;
	}
	uint32_t* px = malloc((size_t) frameW * frameH * sizeof(*px));
	for (size_t i = 0; px && i < (size_t) frameW * frameH; ++i) /* (0x00RRGGBB to write_png's 0xXXBBGGRR) */
		px[i] = (frame[i] >> 16 & 0xFF) | (frame[i] & 0xFF00) | (frame[i] & 0xFF) << 16;
	snprintf(path, sizeof(path), "%s/%s.frame.png", outDir, name);
	if (!px || !write_png(path, px, (int) frameW, (int) frameH, (int) frameW)) host_fail("shot: can't write %s", path);
	free(px);
	if (!opt.foreign) host_t4(ofCopy ? copyDir : outDir, name, opt.mode == MODE_RUNAHEAD || (opt.mode == MODE_SECOND && !ofCopy));
}

/* --option-at's KEY=VALUE, the frame after this on; the game's half follows
 * gbads_screens when it changes (the core's swap) */
static void host_option_at(const char* kv) {
	HostOption* screens = host_option("gbads_screens");
	const char* was = screens ? screens->value : NULL;
	host_set_option(kv, true);
	if (screens && screens->value != was) gameBelow = !strcmp(screens->value, "game_bottom");
	host_jumped();
}

static void host_reset(void) {
	core.reset();
	host_jumped();
	host_game_changed('r');
}

static const char* host_at_name(char what) {
	return what == 'o' ? "option" : what == 's' ? "shot" : what == 'c' ? "cheat" : what == 'l' ? "load" : what == 'w' ? "expect-wram" :
	       what == 'd' ? "dump-state" : what == 'b' ? "rewind" : what == 'p' ? "expect-pixel" : "reset";
}

/* The --*-at actions due now (frameNo frames run): the shots (of the frame
 * just shown), or the others (before the next frame). */
static void host_due(bool shots) {
	for (int i = 0; i < atN; ++i) {
		HostAt* a = &at[i];
		if (a->done || a->frame != frameNo || a->what == 'd' || (a->what == 's') != shots) continue;
		a->done = true;
		if (a->what == 's') host_shot(a->arg);
		else if (a->what == 'o') host_option_at(a->arg);
		else if (a->what == 'c') core.cheatSet(a->index, true, a->arg), host_jumped();
		else if (a->what == 'l') host_load(a->arg);
		else if (a->what == 'w') host_expect_wram(a->offset, a->byte);
		else if (a->what == 'p') host_expect_pixel(a->x, a->y, a->rgb);
		else if (a->what == 'b') rewindLeft = opt.ahead;
		else host_reset();
		if (a->what == 'c') printf("libretro-host: after frame %ld: cheat %u %s\n", frameNo, a->index, a->arg);
		else if (a->what != 's') printf("libretro-host: after frame %ld: %s %s\n", frameNo, host_at_name(a->what), a->arg ? a->arg : "");
	}
}

/* --NAME-at's FRAME[:REST] (what: HostAt's); false if it isn't one */
static bool host_parse_at(char what, const char* v) {
	char* end;
	long f = v ? strtol(v, &end, 10) : -1;
	bool bare = what == 'r' || what == 'b'; /* (FRAME alone) */
	if (!v || atN == HOST_AT_MAX || f < 0 || end == v || (bare ? *end != 0 : *end != ':' || !end[1])) return false;
	HostAt* a = &at[atN];
	*a = (HostAt) { f, what, bare ? NULL : end + 1 };
	if (what == 'o' && !strchr(a->arg, '=')) return false;
	if (what == 'c') {
		unsigned long index = strtoul(a->arg, &end, 10);
		if (end == a->arg || *end != ':' || !end[1] || index > UINT_MAX) return false;
		a->index = (unsigned) index, a->arg = end + 1;
	}
	if (what == 'w') {
		unsigned long offset = strtoul(a->arg, &end, 0), byte;
		if (end == a->arg || *end != ':' || offset >= GBA_SIZE_EWRAM) return false;
		const char* hex = end + 1;
		byte = strtoul(hex, &end, 16);
		if (end == hex || *end || byte > 0xFF) return false;
		a->offset = offset, a->byte = (uint8_t) byte;
	}
	if (what == 'p') {
		int n = 0;
		if (sscanf(a->arg, "%u,%u:%6x%n", &a->x, &a->y, &a->rgb, &n) != 3 || a->arg[n] || a->x >= 240 || a->y >= 160) return false;
	}
	if (what == 'd') { /* (FILE:same-instance: argv's string, which a program may change, cut before it) */
		size_t len = strlen(a->arg), sl = strlen(":same-instance");
		if ((a->same = len > sl && !strcmp(a->arg + len - sl, ":same-instance"))) ((char*) a->arg)[len - sl] = 0;
	}
	++atN;
	return true;
}

/* --mode's plain, serialize, runahead=N, preemptive=N, netplay=N, second=N or rewind=K */
static bool host_parse_mode(const char* v) {
	static const struct {
		const char* name;
		int mode, max;
	} withN[] = { { "runahead=", MODE_RUNAHEAD, HOST_AHEAD_MAX }, { "preemptive=", MODE_PREEMPTIVE, HOST_AHEAD_MAX }, { "netplay=", MODE_NETPLAY, HOST_ROLLBACK_MAX },
		          { "second=", MODE_SECOND, HOST_AHEAD_MAX }, { "rewind=", MODE_REWIND, HOST_REWIND_MAX } };
	if (!strcmp(v, "plain")) opt.mode = MODE_PLAIN;
	else if (!strcmp(v, "serialize")) opt.mode = MODE_SERIALIZE;
	else {
		for (size_t i = 0; i < sizeof(withN) / sizeof(*withN); ++i) {
			size_t len = strlen(withN[i].name);
			char* end;
			if (strncmp(v, withN[i].name, len)) continue;
			long n = strtol(v + len, &end, 10);
			if (n < 1 || n > withN[i].max || *end) return false;
			opt.mode = withN[i].mode, opt.ahead = (int) n;
			return true;
		}
		return false;
	}
	return true;
}

/* the core's save RAM as OUT_DIR/game.srm, as RetroArch writes an .srm
 * before it unloads the game */
static void host_write_srm(void) {
	char path[PATH_MAX + 16];
	const uint8_t* m = core.getMemoryData(RETRO_MEMORY_SAVE_RAM);
	size_t n = core.getMemorySize(RETRO_MEMORY_SAVE_RAM);
	if (!m || !n) {
		printf("libretro-host: the core has no save RAM: no game.srm\n");
		return;
	}
	snprintf(path, sizeof(path), "%s/game.srm", outDir);
	FILE* f = fopen(path, "wb");
	bool ok = f && fwrite(m, 1, n, f) == n;
	if (f) ok &= !fclose(f);
	if (ok) printf("libretro-host: game.srm: %zu bytes of save RAM\n", n);
	else host_fail("srm: can't write %s", path);
}

/* --rtc: FILE's bytes (mGBA's GBMBCRTCSaveBuffer: the current and the
 * latched registers as u32s, then the time they were latched) */
#define HOST_RTC_N 48
static uint8_t* rtcIn;

/* --rtc: the core's clock as OUT_DIR/game.rtc, as RetroArch writes a .rtc
 * before it unloads the game; held still, FILE's latched registers, now the
 * current ones too, and FILE's time; the save RAM beginning with those
 * registers */
static void host_write_rtc(void) {
	char path[PATH_MAX + 16];
	const uint8_t* m = core.getMemoryData(RETRO_MEMORY_RTC);
	const uint8_t* s = core.getMemoryData(RETRO_MEMORY_SAVE_RAM);
	size_t sn = core.getMemorySize(RETRO_MEMORY_SAVE_RAM);
	uint8_t want[HOST_RTC_N];
	if (!m || core.getMemorySize(RETRO_MEMORY_RTC) != HOST_RTC_N) return; /* (said at the load) */
	snprintf(path, sizeof(path), "%s/game.rtc", outDir);
	FILE* f = fopen(path, "wb");
	bool ok = f && fwrite(m, 1, HOST_RTC_N, f) == HOST_RTC_N;
	if (f) ok &= !fclose(f);
	if (!ok) host_fail("rtc: can't write %s", path);
	memcpy(want, rtcIn + 20, 20), memcpy(want + 20, rtcIn + 20, 28);
	for (int i = 0; i < HOST_RTC_N; ++i)
		if (m[i] != want[i]) {
			host_fail("rtc: game.rtc byte %d is %02X, not %02X", i, m[i], want[i]);
			return;
		}
	for (int i = 0; i < 5; ++i)
		if (!s || (size_t) i >= sn || s[i] != rtcIn[20 + 4 * i]) {
			host_fail("rtc: save RAM byte %d is %02X, not the clock's register %02X", i, s && (size_t) i < sn ? s[i] : 0, rtcIn[20 + 4 * i]);
			return;
		}
	printf("libretro-host: rtc: game.rtc, the clock as it went in, latched, and the game read it\n");
}

/* the core's own lines in an app trace: the core makes them itself */
static bool host_core_line(const char* line) {
	static const char* own[] = { "game_start", "open", "loop_start", "frame_start", "logo_changed", "jump", "new_subject", "step", "drop", "close" };
	char word[32];
	if (sscanf(line, "%31s", word) != 1) return false;
	for (size_t i = 0; i < sizeof(own) / sizeof(*own); ++i)
		if (!strcmp(word, own[i])) return true;
	return false;
}

/* an app trace's frames, loads, resets and shots; 0, or 2 for a trace this can't play */
static int host_play_trace(const char* dir) {
	char path[PATH_MAX + 256], line[1024], a[260];
	unsigned x;
	int lineNo = 0, rc = 0;
	snprintf(path, sizeof(path), "%s/trace.txt", dir);
	FILE* t = fopen(path, "r");
	if (!t) {
		fprintf(stderr, "libretro-host: no trace %s\n", path);
		return 2;
	}
	while (!rc && fgets(line, sizeof(line), t)) {
		++lineNo;
		line[strcspn(line, "\n")] = 0;
		if (sscanf(line, "run %x", &x) == 1) {
			if (opt.frames >= 0 && frameNo >= opt.frames) break;
			host_frame(x);
		} else if (sscanf(line, "shot %259s", a) == 1) host_shot(a);
		else if (sscanf(line, "loaded %259s", a) == 1) {
			snprintf(path, sizeof(path), "%s/%s", dir, a);
			host_load(path);
		} else if (!strcmp(line, "restarted")) host_reset();
		else if (!strcmp(line, "toggle_press")) {
			fprintf(stderr, "libretro-host: %s/trace.txt line %d: toggle_press (a core has no toggle)\n", dir, lineNo);
			rc = 2;
		} else if (!host_core_line(line)) {
			fprintf(stderr, "libretro-host: %s/trace.txt line %d not understood: %s\n", dir, lineNo, line);
			rc = 2;
		}
	}
	fclose(t);
	return rc;
}

/* an input script's line: keys to hold (action ""), or an action */
typedef struct {
	long tick;
	uint32_t keys;
	char action[160];
} HostLine;

static uint32_t host_parse_keys(const char* s) {
	static const struct {
		const char* name;
		uint32_t key;
	} names[] = { { "A", K_A }, { "B", K_B }, { "START", K_START }, { "SELECT", K_SELECT }, { "L", K_L }, { "R", K_R },
		          { "UP", K_UP }, { "DOWN", K_DOWN }, { "LEFT", K_LEFT }, { "RIGHT", K_RIGHT } };
	uint32_t k = 0;
	char buf[160];
	snprintf(buf, sizeof(buf), "%s", s);
	for (char* t = strtok(buf, "+"); t; t = strtok(NULL, "+"))
		for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i)
			if (!strcmp(t, names[i].name)) k |= names[i].key; /* (the app's X, Y, HOME... aren't the GBA's) */
	return k;
}

static int host_play_script(const char* path) {
	static const char* actions[] = { "SHOT:", "LOAD:", "RESET", "QUIT", "TAP:", "SWIPE:", "DRAG:", "MOVE:", "LIFT", "JOY" };
	FILE* f = fopen(path, "r");
	HostLine* lines = NULL;
	size_t n = 0, pos = 0;
	char line[256];
	if (!f) {
		fprintf(stderr, "libretro-host: can't open the script %s\n", path);
		return 2;
	}
	while (fgets(line, sizeof(line), f)) {
		HostLine l = { 0 };
		if (line[0] == '#' || sscanf(line, "%ld %159s", &l.tick, l.action) != 2) continue;
		bool action = false;
		for (size_t i = 0; i < sizeof(actions) / sizeof(*actions); ++i) action |= !strncmp(l.action, actions[i], strlen(actions[i]));
		if (!action) l.keys = host_parse_keys(l.action), l.action[0] = 0;
		HostLine* grown = realloc(lines, (n + 1) * sizeof(*lines));
		if (!grown) break;
		lines = grown, lines[n++] = l;
	}
	fclose(f);
	bool quit = false;
	for (long t = 1; !quit && (opt.frames < 0 ? pos < n : frameNo < opt.frames); ++t) {
		size_t end = pos;
		while (end < n && lines[end].tick <= t) ++end;
		for (size_t i = pos; i < end; ++i) {
			const char* a = lines[i].action;
			if (!a[0]) keys = lines[i].keys;
			else if (!strncmp(a, "LOAD:", 5)) host_load(a + 5);
			else if (!strcmp(a, "RESET")) host_reset();
			else if (!strcmp(a, "QUIT")) quit = true;
		}
		host_frame(keys);
		for (size_t i = pos; i < end; ++i)
			if (!strncmp(lines[i].action, "SHOT:", 5)) host_shot(lines[i].action + 5);
		pos = end;
	}
	free(lines);
	return 0;
}

/* ---- --compare: this run against another's OUT_DIR */

/* OUT_DIR's file name and DIR's, the same bytes */
static void host_compare_file(const char* dir, const char* name) {
	char a[PATH_MAX + 256], b[PATH_MAX + 256];
	size_t an = 0, bn = 0;
	snprintf(a, sizeof(a), "%s/%s", outDir, name);
	snprintf(b, sizeof(b), "%s/%s", dir, name);
	uint8_t* x = host_read_file(a, &an);
	uint8_t* y = host_read_file(b, &bn);
	if (!x || !y) host_fail("compare: %s: not in %s", name, x ? dir : outDir);
	else if (an != bn || memcmp(x, y, an)) host_fail("compare: %s isn't %s's (%zu bytes, %zu there)", name, dir, an, bn);
	free(x), free(y);
}

/* OUT_DIR's text file name and DIR's line for line; the lines compared */
static long host_compare_lines(const char* dir, const char* name) {
	char a[PATH_MAX + 32], b[PATH_MAX + 32], la[1024], lb[1024];
	long line = 0;
	snprintf(a, sizeof(a), "%s/%s", outDir, name);
	snprintf(b, sizeof(b), "%s/%s", dir, name);
	FILE* fa = fopen(a, "r");
	FILE* fb = fopen(b, "r");
	if (!fa || !fb) host_fail("compare: can't read %s", fa ? b : a);
	while (fa && fb) {
		bool ea = !fgets(la, sizeof(la), fa), eb = !fgets(lb, sizeof(lb), fb);
		if (ea && eb) break;
		++line;
		la[ea ? 0 : strcspn(la, "\n")] = 0, lb[eb ? 0 : strcspn(lb, "\n")] = 0;
		if (ea != eb || strcmp(la, lb)) {
			host_fail("compare: %s line %ld: %s, not %s", name, line, ea ? "(the end)" : la, eb ? "(the end)" : lb);
			break;
		}
	}
	if (fa) fclose(fa);
	if (fb) fclose(fb);
	return line;
}

static bool host_shot_file(const char* name) {
	size_t n = strlen(name);
	return (n > 7 && !strcmp(name + n - 7, ".second")) || (n > 5 && !strcmp(name + n - 5, ".game"));
}

/* every NAME.second and NAME.game of DIR's in OUT_DIR, the same bytes, and
 * none more; the files compared */
static int host_compare_shots(const char* dir) {
	char path[PATH_MAX + 256];
	struct stat st;
	struct dirent* e;
	int n = 0;
	DIR* d = opendir(dir);
	if (!d) host_fail("compare: can't read %s", dir);
	while (d && (e = readdir(d)))
		if (host_shot_file(e->d_name)) host_compare_file(dir, e->d_name), ++n;
	if (d) closedir(d);
	if ((d = opendir(outDir))) {
		while ((e = readdir(d))) {
			snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
			if (host_shot_file(e->d_name) && stat(path, &st)) host_fail("compare: %s: not in %s", e->d_name, dir);
		}
		closedir(d);
	}
	return n;
}

/* a frames.txt's lines by frame number (from 1; *n: one past the last) */
typedef struct {
	bool have;
	uint32_t keys;
	int kind, dim;
	unsigned long game, other;
	unsigned views;
} HostShown;

static HostShown* host_read_frames(const char* path, long* n) {
	char line[256];
	long cap = 0;
	HostShown* s = NULL;
	FILE* f = fopen(path, "r");
	*n = 0;
	while (f && fgets(line, sizeof(line), f)) {
		long i;
		unsigned k, views;
		int kind, dim;
		unsigned long game, other;
		if (sscanf(line, "%ld %x %d %d %lx %lx %u", &i, &k, &kind, &dim, &game, &other, &views) != 7 || i < 1) continue;
		if (i >= cap) {
			long want = cap ? cap : 1024;
			while (want <= i) want *= 2;
			HostShown* grown = realloc(s, (size_t) want * sizeof(*s));
			if (!grown) break;
			memset(grown + cap, 0, (size_t) (want - cap) * sizeof(*s));
			s = grown, cap = want;
		}
		s[i] = (HostShown) { true, k, kind, dim, game, other, views };
		if (i >= *n) *n = i + 1;
	}
	if (f) fclose(f);
	return s;
}

/* T2c: the second screen's half shown at frame t (its kind, dim, picture
 * and the views) is DIR's (a plain run's) at t, at every frame; the game's
 * half is DIR's at t + N, for every frame t whose keys and second screen's
 * kind in DIR stay the same to t + N with no load, reset, cheat or option
 * after frame t to t + N - 1, and at least half the frames are such */
static void host_t2c(const char* dir) {
	char path[PATH_MAX + 32];
	long pn, on, frames = 0, qualify = 0, differ = 0, otherDiffer = 0, n = opt.ahead;
	snprintf(path, sizeof(path), "%s/frames.txt", dir);
	HostShown* p = host_read_frames(path, &pn);
	snprintf(path, sizeof(path), "%s/frames.txt", outDir);
	HostShown* o = host_read_frames(path, &on);
	for (long t = 1; p && o && t < on; ++t) {
		if (!o[t].have) continue;
		++frames;
		HostShown pt = t < pn ? p[t] : (HostShown) { 0 };
		if ((!pt.have || o[t].kind != pt.kind || o[t].dim != pt.dim || o[t].other != pt.other || o[t].views != pt.views) && !otherDiffer++)
			host_fail("compare: T2c frame %ld: the second screen's half kind %d, dim %d, %08lx, %u views, not %d, %d, %08lx, %u as in %s", t, o[t].kind, o[t].dim,
			          o[t].other, o[t].views, pt.kind, pt.dim, pt.other, pt.views, dir);
		bool same = pt.have && pt.keys == o[t].keys;
		for (long j = t + 1; same && j <= t + n; ++j) same = j < pn && p[j].have && p[j].keys == p[t].keys && p[j].kind == p[t].kind;
		for (size_t i = 0; same && i < jumpN; ++i) same = jumps[i] < t || jumps[i] >= t + n;
		if (!same) continue;
		++qualify;
		if (o[t].game != p[t + n].game && !differ++)
			host_fail("compare: T2c frame %ld: the game's half %08lx, not %08lx as at frame %ld in %s", t, o[t].game, p[t + n].game, t + n, dir);
	}
	if (!p || !o) host_fail("compare: T2c: no frames.txt in %s or %s", dir, outDir);
	else if (qualify * 2 < frames) host_fail("compare: T2c: %ld of %ld frames qualify, fewer than half", qualify, frames);
	else printf("libretro-host: T2c: %ld of %ld frames qualify, %ld of them differ; the second screen differs at %ld frames\n", qualify, frames, differ, otherDiffer);
	free(p), free(o);
}

/* game.srm the same bytes as DIR's, where either run wrote one; whether one did */
static bool host_compare_srm(const char* dir) {
	char a[PATH_MAX + 16], b[PATH_MAX + 16];
	struct stat st;
	snprintf(a, sizeof(a), "%s/game.srm", outDir);
	snprintf(b, sizeof(b), "%s/game.srm", dir);
	if (stat(a, &st) && stat(b, &st)) return false;
	host_compare_file(dir, "game.srm");
	return true;
}

/* --compare: the trace, the shots and game.srm; frames.txt too where the
 * same frames are shown (plain, serialize, netplay, rewind), else T2c */
static void host_compare(const char* dir) {
	long lines = host_compare_lines(dir, "trace.txt");
	int files = host_compare_shots(dir);
	const char* srm = host_compare_srm(dir) ? ", game.srm" : "";
	if (opt.mode == MODE_RUNAHEAD) {
		printf("libretro-host: compare: trace.txt (%ld lines), %d shot files%s against %s\n", lines, files, srm, dir);
		host_t2c(dir);
	} else {
		long frames = host_compare_lines(dir, "frames.txt");
		printf("libretro-host: compare: trace.txt (%ld lines), %d shot files%s and frames.txt (%ld lines) against %s\n", lines, files, srm, frames, dir);
	}
}

/* ---- Setup */

static int host_usage(const char* me) {
	fprintf(stderr,
	        "usage: %s CORE.so ROM TRACE_DIR|- OUT_DIR [SAVE] [--script FILE] [--frames N]\n"
	        "       [--mode plain|serialize|runahead=N|preemptive=N|netplay=N|second=N|rewind=K] [--compare DIR]\n"
	        "       [--option KEY=VALUE]... [--views on|off] [--no-phase] [--no-context] [--no-swfb] [--no-save-dir]\n"
	        "       [--no-system-dir] [--rzip] [--map-by FRAME] [--drop-copy-every N] [--foreign] [--rtc FILE]\n"
	        "       [--sensors X,Y,Z] [--motor] [--expect-pixel FRAME:X,Y:RRGGBB]...\n"
	        "       [--option-at FRAME:KEY=VALUE]...\n"
	        "       [--shot-at FRAME:NAME]... [--cheat-at FRAME:INDEX:CODE]... [--reset-at FRAME]... [--load-at FRAME:FILE]...\n"
	        "       [--expect-wram FRAME:OFFSET:HEX]... [--dump-state FRAME:FILE[:same-instance]]... [--rewind-at FRAME]...\n",
	        me);
	return 2;
}

static bool host_dir(const char* dir) {
	if (!mkdir(dir, 0755) || errno == EEXIST) return true;
	fprintf(stderr, "libretro-host: can't make %s: %s\n", dir, strerror(errno));
	return false;
}

#define HOST_SYM(field, name) \
	do { \
		if (!(c->field = (__typeof__(c->field)) dlsym(dl, name))) { \
			fprintf(stderr, "libretro-host: %s has no %s\n", path, name); \
			return false; \
		} \
	} while (0)

static bool host_core_symbols(HostCore* c, void* dl, const char* path) {
	HOST_SYM(setEnvironment, "retro_set_environment");
	HOST_SYM(setVideoRefresh, "retro_set_video_refresh");
	HOST_SYM(setAudioSample, "retro_set_audio_sample");
	HOST_SYM(setAudioSampleBatch, "retro_set_audio_sample_batch");
	HOST_SYM(setInputPoll, "retro_set_input_poll");
	HOST_SYM(setInputState, "retro_set_input_state");
	HOST_SYM(init, "retro_init");
	HOST_SYM(deinit, "retro_deinit");
	HOST_SYM(apiVersion, "retro_api_version");
	HOST_SYM(getSystemInfo, "retro_get_system_info");
	HOST_SYM(getSystemAvInfo, "retro_get_system_av_info");
	HOST_SYM(setControllerPortDevice, "retro_set_controller_port_device");
	HOST_SYM(reset, "retro_reset");
	HOST_SYM(run, "retro_run");
	HOST_SYM(serializeSize, "retro_serialize_size");
	HOST_SYM(serialize, "retro_serialize");
	HOST_SYM(unserialize, "retro_unserialize");
	HOST_SYM(cheatReset, "retro_cheat_reset");
	HOST_SYM(cheatSet, "retro_cheat_set");
	HOST_SYM(loadGame, "retro_load_game");
	HOST_SYM(loadGameSpecial, "retro_load_game_special");
	HOST_SYM(unloadGame, "retro_unload_game");
	HOST_SYM(getRegion, "retro_get_region");
	HOST_SYM(getMemoryData, "retro_get_memory_data");
	HOST_SYM(getMemorySize, "retro_get_memory_size");
	if (opt.foreign) return true; /* (no test hooks) */
	HOST_SYM(testConfig, "retro_gbads_test_config");
	HOST_SYM(testTrace, "retro_gbads_test_trace");
	HOST_SYM(testShot, "retro_gbads_test_shot");
	HOST_SYM(testShown, "retro_gbads_test_shown");
	return true;
}

/* whether name's extension (name: len characters) is one of exts's ("gba|gb|...") */
static bool host_ext_in(const char* name, size_t len, const char* exts) {
	const char* dot = NULL;
	for (size_t i = 0; i < len; ++i)
		if (name[i] == '.') dot = name + i;
	size_t n = dot ? (size_t) (name + len - dot - 1) : 0;
	for (const char* e = exts; dot && e; e = strchr(e, '|') ? strchr(e, '|') + 1 : NULL)
		if (strcspn(e, "|") == n && !strncasecmp(e, dot + 1, n)) return true;
	return false;
}

/* the first file in a zip (z, n bytes; its central directory) with an
 * extension in exts, stored or deflated; NULL if none. name (nameSize bytes,
 * or NULL): its file name without its folders */
static uint8_t* host_unzip(const uint8_t* z, size_t n, const char* exts, size_t* outN, char* name, size_t nameSize) {
	size_t end = n >= 22 ? n - 22 : 0, at;
	while (end && le32(z + end) != 0x06054b50) --end;
	if (n < 22 || le32(z + end) != 0x06054b50) return NULL;
	at = le32(z + end + 16);
	for (unsigned i = le16(z + end + 10); i-- && at + 46 <= n && le32(z + at) == 0x02014b50;) {
		const uint8_t* c = z + at;
		size_t nameN = le16(c + 28), packed = le32(c + 20), size = le32(c + 24), local = le32(c + 42);
		unsigned method = le16(c + 10);
		at += 46 + nameN + le16(c + 30) + le16(c + 32);
		if (at > n || !host_ext_in((const char*) c + 46, nameN, exts)) continue;
		const char *s = (const char*) c + 46, *base = s;
		for (size_t k = 0; k < nameN; ++k)
			if (s[k] == '/') base = s + k + 1;
		if (name) snprintf(name, nameSize, "%.*s", (int) (s + nameN - base), base);
		size_t data = local + 30 <= n ? local + 30 + le16(z + local + 26) + le16(z + local + 28) : n;
		uint8_t* out = data <= n && packed <= n - data && size && size <= HOST_FILE_MAX && (method == 0 || method == 8) ? malloc(size) : NULL;
		bool ok = false;
		if (out && method == 0) ok = packed == size, memcpy(out, z + data, packed < size ? packed : size);
		else if (out) {
			z_stream s = { .next_in = (Bytef*) (z + data), .avail_in = (uInt) packed, .next_out = out, .avail_out = (uInt) size };
			ok = inflateInit2(&s, -MAX_WBITS) == Z_OK && inflate(&s, Z_FINISH) == Z_STREAM_END && s.total_out == size;
			inflateEnd(&s);
		}
		if (!ok) free(out), out = NULL;
		*outN = ok ? size : 0;
		return out;
	}
	return NULL;
}

/* ROM's bytes for a core that takes them in memory; a .zip the core's
 * extensions don't name unpacked as RetroArch unpacks one
 * (file_archive_extract_file): the first file in it with one they name */
static uint8_t* host_rom(const char* path, const char* exts, size_t* n) {
	size_t len = strlen(path), zipN = 0;
	uint8_t* b = host_read_file(path, &zipN);
	*n = zipN;
	if (!b || !exts || host_ext_in(path, len, exts) || !host_ext_in(path, len, "zip")) return b;
	uint8_t* rom = host_unzip(b, zipN, exts, n, NULL, 0);
	free(b);
	if (!rom) fprintf(stderr, "libretro-host: %s holds no file the core takes (%s)\n", path, exts);
	return rom;
}

/* a .zip for a core that takes a path and doesn't block extraction, as
 * RetroArch gives it (content_file_extract_from_archive): the file in it
 * written into a folder of its own (dir/extract), removed after the core's
 * deinit; a .7z goes to the core as it is */
static char extracted[PATH_MAX + 300];
static void host_extract_remove(void) {
	if (!extracted[0]) return;
	remove(extracted);
	*strrchr(extracted, '/') = 0;
	remove(extracted);
	extracted[0] = 0;
}
static bool host_extract(const char* path, const char* exts, const char* dir) {
	size_t zipN = 0, n = 0;
	char name[256] = "", folder[PATH_MAX + 16];
	if (!host_ext_in(path, strlen(path), "zip")) return true;
	uint8_t* z = host_read_file(path, &zipN);
	uint8_t* rom = z ? host_unzip(z, zipN, exts, &n, name, sizeof(name)) : NULL;
	free(z);
	snprintf(folder, sizeof(folder), "%s/extract", dir);
	snprintf(extracted, sizeof(extracted), "%s/%s", folder, name);
	FILE* f = rom && name[0] && host_dir(folder) ? fopen(extracted, "wb") : NULL;
	bool ok = f && fwrite(rom, 1, n, f) == n;
	if (f && fclose(f)) ok = false;
	free(rom);
	if (!ok) {
		fprintf(stderr, "libretro-host: can't extract %s into %s\n", path, folder);
		host_extract_remove();
	}
	return ok;
}

/* the settings of the trace's first open line (config-N.bin) to the core */
static bool host_test_config(const char* dir) {
	char path[PATH_MAX + 256], line[1024], code[8], name[260];
	int s;
	size_t n = 0, len = 0;
	snprintf(path, sizeof(path), "%s/trace.txt", dir);
	FILE* t = fopen(path, "r");
	bool found = false;
	while (t && !found && fgets(line, sizeof(line), t)) found = sscanf(line, "open %4s %d %259s %zu", code, &s, name, &n) == 4;
	if (t) fclose(t);
	if (!found) {
		fprintf(stderr, "libretro-host: %s has no open line\n", path);
		return false;
	}
	snprintf(path, sizeof(path), "%s/%s", dir, name);
	uint8_t* b = host_read_file(path, &len);
	bool ok = b && core.testConfig(b, len);
	if (!ok) fprintf(stderr, "libretro-host: the core doesn't take the settings %s (%zu bytes)\n", path, len);
	else gameBelow = ((const Config*) b)->swap; /* (the core's Config: these bytes) */
	if (ok) testCfg = b, testCfgN = len;
	else free(b);
	return ok;
}

/* SAVE into the core's save RAM, as RetroArch loads an .srm */
static bool host_save_ram(const char* path) {
	size_t n;
	uint8_t* b = host_read_file(path, &n);
	uint8_t* m = core.getMemoryData(RETRO_MEMORY_SAVE_RAM);
	size_t mn = core.getMemorySize(RETRO_MEMORY_SAVE_RAM);
	if (!b) fprintf(stderr, "libretro-host: can't read the save %s\n", path);
	else if (!m || !mn) printf("libretro-host: the core has no save RAM; %s not used\n", path);
	else {
		memcpy(m, b, n < mn ? n : mn);
		printf("libretro-host: %s: %zu bytes into the core's %zu of save RAM\n", path, n, mn);
	}
	free(b);
	return b != NULL;
}

/* --rtc FILE read, its time the cartridge clock's (GBADS_RTC_FIXED: the core
 * reads it at the load) */
static bool host_read_rtc(const char* path) {
	size_t n = 0;
	char t[32];
	rtcIn = host_read_file(path, &n);
	if (!rtcIn || n != HOST_RTC_N) {
		fprintf(stderr, "libretro-host: --rtc %s: not a %d-byte clock\n", path, HOST_RTC_N);
		return false;
	}
	snprintf(t, sizeof(t), "%llu", (unsigned long long) le32(rtcIn + 40) | (unsigned long long) le32(rtcIn + 44) << 32);
	return !setenv("GBADS_RTC_FIXED", t, 1);
}

/* --rtc: FILE into the core's clock, as RetroArch loads a .rtc */
static void host_rtc(const char* path) {
	uint8_t* m = core.getMemoryData(RETRO_MEMORY_RTC);
	size_t mn = core.getMemorySize(RETRO_MEMORY_RTC);
	if (!m || mn != HOST_RTC_N) host_fail("rtc: the core's clock (RETRO_MEMORY_RTC) is %zu bytes, not %d", m ? mn : 0, HOST_RTC_N);
	else memcpy(m, rtcIn, HOST_RTC_N), printf("libretro-host: %s: %d bytes into the core's clock\n", path, HOST_RTC_N);
}

/* ---- second=N: the copy */

/* The copy as RetroArch makes it (runahead.c secondary_core_create): the
 * core's file copied (so dlopen maps a second instance), its own
 * environment, retro_init, the test hooks (the first core's settings, its
 * trace in OUT_DIR/copy), the game, the callbacks; then the next frame
 * loads the first core's state into it. False (said) if it can't be made. */
static bool host_copy_create(void) {
	char so[PATH_MAX + 48], tmp[PATH_MAX + 64];
	size_t n = 0;
	const char* why = NULL;
	bool inited = false;
	snprintf(so, sizeof(so), "%s/gba_ds_libretro_copy.so", copyDir);
	snprintf(tmp, sizeof(tmp), "%s.tmp", so);
	uint8_t* b = host_dir(copyDir) ? host_read_file(corePath, &n) : NULL;
	FILE* f = b ? fopen(tmp, "wb") : NULL;
	bool written = f && fwrite(b, 1, n, f) == n;
	if (f) written &= !fclose(f);
	free(b);
	if (!written || rename(tmp, so)) why = "can't copy the core";
	else if (!(copyDl = dlopen(so, RTLD_LAZY | RTLD_LOCAL))) why = dlerror();
	else if (!host_core_symbols(&copy, copyDl, so) || copy.apiVersion() != RETRO_API_VERSION) why = "not a core this host takes";
	if (!why) {
		inCopy = true;
		copy.setEnvironment(host_copy_environment);
		copyOptionsUpdated = true;
		copy.init();
		inited = true;
		if (testCfg && !copy.testConfig(testCfg, testCfgN)) why = "the settings not taken";
		else if (copy.testTrace(copyDir), !copy.loadGame(&game)) why = "retro_load_game failed";
		inCopy = false;
	}
	if (why) {
		copyFailed = true;
		host_fail("copy: frame %ld: the second instance not made: %s", frameNo + 1, why);
		if (inited) host_copy_destroy();
		else if (copyDl) dlclose(copyDl), copyDl = NULL;
		return false;
	}
	copy.setVideoRefresh(host_video);
	copy.setAudioSample(host_audio_sample);
	copy.setAudioSampleBatch(host_audio_batch);
	copy.setInputPoll(host_input_poll);
	copy.setInputState(host_input_state);
	copy.setControllerPortDevice(0, RETRO_DEVICE_JOYPAD);
	copyWait = 0, copyResync = true, ++copyMade;
	viewSeen[1] = false;
	snprintf(tmp, sizeof(tmp), "%s/trace.txt", outDir);
	copyMadeAt = frameNo + 1, copyMadeTraceAt = host_file_size(tmp), copyStartPending = true;
	printf("libretro-host: frame %ld: the second instance made (%s)\n", frameNo + 1, so);
	return true;
}

/* the copy closed as RetroArch closes it (runahead_secondary_core_destroy):
 * retro_unload_game, retro_deinit, dlclose */
static void host_copy_destroy(void) {
	if (!copyDl) return;
	inCopy = true;
	copy.unloadGame();
	copy.deinit();
	inCopy = false;
	dlclose(copyDl);
	copyDl = NULL;
	memset(&copy, 0, sizeof(copy));
}

/* dir's trace.txt, read from byte at; then each line, its newline dropped */
static FILE* host_trace_at(const char* dir, long at) {
	char path[PATH_MAX + 16];
	snprintf(path, sizeof(path), "%s/trace.txt", dir);
	FILE* f = fopen(path, "r");
	if (f && fseek(f, at, SEEK_SET)) fclose(f), f = NULL;
	return f;
}
static bool host_trace_line(FILE* f, char* line, size_t n) {
	if (!f || !fgets(line, (int) n, f)) return false;
	line[strcspn(line, "\n")] = 0;
	return true;
}

/* The copy check (second=N): after each load or reset once the copy was
 * made, the copy's trace, after its first frame_start since it next loaded
 * a state, has jump, loaded STATE BLOCK n and new_subject (a load), or jump
 * and restarted (a reset) (logo_changed aside); and a load's BLOCK is the
 * bytes of the one the first core's trace named at that load. And the
 * copy's startup load (before its first frame_start) names a block if the
 * first core's latest load before the copy was made did. Run on the copy's
 * checks so far, before it is dropped and at the end. */
static void host_copy_check(void) {
	static const char* const wantLoad[] = { "jump", "loaded ", "new_subject" }, * const wantReset[] = { "jump", "restarted" };
	char line[1024], got[3][1024], path[PATH_MAX + 300], cblock[260], pblock[260];
	long checked = 0;
	if (copyStartPending) {
		FILE* f = host_trace_at(outDir, 0);
		pblock[0] = cblock[0] = 0;
		while (f && ftell(f) < copyMadeTraceAt && host_trace_line(f, line, sizeof(line))) sscanf(line, "loaded %*s %259s", pblock);
		if (f) fclose(f);
		f = host_trace_at(copyDir, 0);
		while (!cblock[0] && host_trace_line(f, line, sizeof(line)) && strcmp(line, "frame_start")) sscanf(line, "loaded %*s %259s", cblock);
		if (f) fclose(f);
		copyStartPending = false;
		if (pblock[0] && strcmp(pblock, "-")) {
			++copyStartsWanted;
			if (cblock[0] && strcmp(cblock, "-")) ++copyStartsChecked;
			else
				host_fail("copy: the copy made at frame %ld: its startup load names no block (%s), the first core's latest load %s", copyMadeAt,
				          cblock[0] ? cblock : "none before its first frame_start", pblock);
		}
	}
	for (size_t i = 0; i < copyCheckN; ++i) {
		const HostCopyCheck* c = &copyChecks[i];
		const char* what = c->what == 'l' ? "load" : "reset";
		const char* const* want = c->what == 'l' ? wantLoad : wantReset; /* ("loaded ": the line starts so) */
		int n = c->what == 'l' ? 3 : 2, k = 0, same = 0;
		size_t cn = 0, pn = 0;
		if (c->copyAt < 0) {
			printf("libretro-host: copy: the %s after frame %ld: the copy loaded no state after it, not checked\n", what, c->frame);
			continue;
		}
		FILE* f = host_trace_at(copyDir, c->copyAt);
		bool found = false;
		while (!found && host_trace_line(f, line, sizeof(line))) found = !strcmp(line, "frame_start");
		while (found && k < n && host_trace_line(f, line, sizeof(line)))
			if (strcmp(line, "logo_changed")) snprintf(got[k++], sizeof(got[0]), "%s", line);
		if (f) fclose(f);
		while (same < k && (want[same][strlen(want[same]) - 1] == ' ' ? !strncmp(got[same], want[same], strlen(want[same])) : !strcmp(got[same], want[same])))
			++same;
		if (!found) host_fail("copy: the %s after frame %ld: no frame_start in the copy's trace after it", what, c->frame);
		else if (same < n)
			host_fail("copy: the %s after frame %ld: line %d after the copy's next frame_start is \"%s\", not %s", what, c->frame, same + 1,
			          same < k ? got[same] : "(the end)", want[same][0] == 'l' ? "loaded STATE BLOCK n" : want[same]);
		if (!found || same < n) continue;
		++checked;
		if (c->what != 'l') continue;
		f = host_trace_at(outDir, c->traceAt);
		found = false;
		while (!found && host_trace_line(f, line, sizeof(line))) found = !strncmp(line, "loaded ", 7);
		if (f) fclose(f);
		if (sscanf(got[1], "loaded %*s %259s %zu", cblock, &cn) != 2 || !found || sscanf(line, "loaded %*s %259s %zu", pblock, &pn) != 2) {
			host_fail("copy: the load after frame %ld: %s", c->frame, found ? "a loaded line not understood" : "no loaded line after it in the first core's trace");
			continue;
		}
		if (!strcmp(cblock, "-") || !strcmp(pblock, "-")) {
			if (strcmp(cblock, pblock)) host_fail("copy: the load after frame %ld: the copy's block %s, the first core's %s", c->frame, cblock, pblock);
			continue;
		}
		size_t an = 0, bn = 0;
		snprintf(path, sizeof(path), "%s/%s", copyDir, cblock);
		uint8_t* a = host_read_file(path, &an);
		snprintf(path, sizeof(path), "%s/%s", outDir, pblock);
		uint8_t* b = host_read_file(path, &bn);
		if (!a || !b || an != bn || memcmp(a, b, an))
			host_fail("copy: the load after frame %ld: the copy's %s (%zu bytes) isn't the first core's %s (%zu bytes)", c->frame, cblock, an, pblock, bn);
		free(a), free(b);
	}
	copyChecksMade += (long) copyCheckN, copyChecksPassed += checked, copyCheckN = 0;
}

int main(int argc, char** argv) {
	const char* pos[5];
	int posN = 0;
	setvbuf(stdout, NULL, _IOLBF, 0); /* (in order with the core's stderr lines in one log) */
	for (int i = 1; i < argc; ++i) {
		const char* a = argv[i];
		const char* v = i + 1 < argc ? argv[i + 1] : NULL;
		char* end;
		if (strncmp(a, "--", 2)) {
			if (posN == 5) return host_usage(argv[0]);
			pos[posN++] = a;
		} else if (!strcmp(a, "--script") && v) opt.script = v, ++i;
		else if (!strcmp(a, "--frames") && v && (opt.frames = strtol(v, &end, 10)) >= 0 && !*end) ++i;
		else if (!strcmp(a, "--mode") && v && host_parse_mode(v)) ++i;
		else if (!strcmp(a, "--compare") && v) opt.compare = v, ++i;
		else if (!strcmp(a, "--option") && v && strchr(v, '=') && opt.optionN < HOST_OPTIONS) opt.options[opt.optionN++] = v, ++i;
		else if (!strcmp(a, "--views") && v && (!strcmp(v, "on") || !strcmp(v, "off"))) opt.views = !strcmp(v, "on"), ++i;
		else if (!strcmp(a, "--no-phase")) opt.noPhase = true;
		else if (!strcmp(a, "--no-context")) opt.noContext = true;
		else if (!strcmp(a, "--no-swfb")) opt.noSwfb = true;
		else if (!strcmp(a, "--no-save-dir")) opt.noSaveDir = true;
		else if (!strcmp(a, "--no-system-dir")) opt.noSystemDir = true;
		else if (!strcmp(a, "--option-at") && host_parse_at('o', v)) ++i;
		else if (!strcmp(a, "--shot-at") && host_parse_at('s', v)) ++i;
		else if (!strcmp(a, "--cheat-at") && host_parse_at('c', v)) ++i;
		else if (!strcmp(a, "--reset-at") && host_parse_at('r', v)) ++i;
		else if (!strcmp(a, "--load-at") && host_parse_at('l', v)) ++i;
		else if (!strcmp(a, "--expect-wram") && host_parse_at('w', v)) ++i;
		else if (!strcmp(a, "--expect-pixel") && host_parse_at('p', v)) ++i;
		else if (!strcmp(a, "--sensors") && v && sscanf(v, "%f,%f,%f", &opt.sensor[0], &opt.sensor[1], &opt.sensor[2]) == 3) opt.sensors = true, ++i;
		else if (!strcmp(a, "--motor")) opt.motor = true;
		else if (!strcmp(a, "--dump-state") && host_parse_at('d', v)) ++i;
		else if (!strcmp(a, "--rewind-at") && host_parse_at('b', v)) ++i;
		else if (!strcmp(a, "--rzip")) opt.rzip = true;
		else if (!strcmp(a, "--foreign")) opt.foreign = true;
		else if (!strcmp(a, "--gb")) opt.gb = true;
		else if (!strcmp(a, "--rtc") && v) opt.rtc = v, ++i;
		else if (!strcmp(a, "--map-by") && v && (opt.mapBy = strtol(v, &end, 10)) >= 1 && !*end) ++i;
		else if (!strcmp(a, "--drop-copy-every") && v && (opt.dropEvery = strtol(v, &end, 10)) >= 1 && !*end) ++i;
		else {
			fprintf(stderr, "libretro-host: %s%s%s: not an option, or not a value it takes\n", a, v ? " " : "", v ? v : "");
			return host_usage(argv[0]);
		}
	}
	if (posN < 4 || !strcmp(pos[2], "-") != !!opt.script) return host_usage(argv[0]);
	if (opt.compare && (opt.foreign || opt.mode == MODE_PREEMPTIVE || opt.mode == MODE_SECOND)) {
		fprintf(stderr, "libretro-host: --compare: not with --foreign, --mode preemptive=N or --mode second=N\n");
		return 2;
	}
	if (opt.foreign && opt.mode == MODE_SECOND) {
		fprintf(stderr, "libretro-host: --mode second=N: not with --foreign (no test hooks)\n");
		return 2;
	}
	if (opt.dropEvery && opt.mode != MODE_SECOND) {
		fprintf(stderr, "libretro-host: --drop-copy-every: only with --mode second=N\n");
		return 2;
	}
	for (int i = 0; i < atN; ++i)
		if (at[i].what == 'b' && opt.mode != MODE_REWIND) {
			fprintf(stderr, "libretro-host: --rewind-at: only with --mode rewind=K\n");
			return 2;
		}
	if (opt.mapBy && opt.foreign) {
		fprintf(stderr, "libretro-host: --map-by: not with --foreign (no test hooks)\n");
		return 2;
	}
	if (opt.mode == MODE_PREEMPTIVE || opt.mode == MODE_NETPLAY || opt.mode == MODE_REWIND) aheadSlots = opt.ahead;
	corePath = pos[0];
	const char* romPath = pos[1];
	const char* traceDir = strcmp(pos[2], "-") ? pos[2] : NULL;
	const char* savePath = posN == 5 ? pos[4] : NULL;
	char real[PATH_MAX];
	outDir = pos[3];
	if (!host_dir(outDir) || !realpath(outDir, real)) return 2;
	snprintf(copyDir, sizeof(copyDir), "%s/copy", outDir);
	snprintf(saveDir, sizeof(saveDir), "%s/save", real);
	snprintf(systemDir, sizeof(systemDir), "%s/system", real);
	if (!host_dir(saveDir) || !host_dir(systemDir)) return 2;
	char framesPath[PATH_MAX + 16];
	snprintf(framesPath, sizeof(framesPath), "%s/frames.txt", outDir);
	if (!(framesF = fopen(framesPath, "w"))) {
		fprintf(stderr, "libretro-host: can't write %s\n", framesPath);
		return 2;
	}

	if (opt.rtc && !host_read_rtc(opt.rtc)) return 2;
	void* dl = dlopen(corePath, RTLD_LAZY | RTLD_LOCAL);
	if (!dl) {
		fprintf(stderr, "libretro-host: %s\n", dlerror());
		return 2;
	}
	if (!host_core_symbols(&core, dl, corePath)) return 2;
	if (core.apiVersion() != RETRO_API_VERSION) {
		fprintf(stderr, "libretro-host: %s has libretro API %u, this host %u\n", corePath, core.apiVersion(), RETRO_API_VERSION);
		return 2;
	}
	/* RetroArch's order (runloop.c): the system info, the environment,
	 * retro_init, the game, the callbacks, the A/V info */
	struct retro_system_info si = { 0 };
	core.getSystemInfo(&si);
	core.setEnvironment(host_environment);
	core.init();
	for (int i = 0; i < opt.optionN; ++i)
		if (!host_set_option(opt.options[i], true)) {
			fprintf(stderr, "libretro-host: --option %s: the core has no such option or value\n", opt.options[i]);
			return 2;
		}
	for (int i = 0; i < atN; ++i)
		if (at[i].what == 'o' && !host_set_option(at[i].arg, false)) {
			fprintf(stderr, "libretro-host: --option-at %ld:%s: the core has no such option or value\n", at[i].frame, at[i].arg);
			return 2;
		}
	optionsUpdated = false;
	if (traceDir && !opt.foreign && !host_test_config(traceDir)) return 2;
	if (!traceDir) {
		HostOption* screens = host_option("gbads_screens");
		gameBelow = screens && !strcmp(screens->value, "game_bottom");
	}
	if (!opt.foreign) core.testTrace(outDir);
	game = (struct retro_game_info) { romPath };
	size_t romN = 0;
	if (si.need_fullpath && !si.block_extract) {
		if (!host_extract(romPath, si.valid_extensions, real)) return 2;
		if (extracted[0]) game.path = extracted;
	}
	if (!si.need_fullpath && !(game.data = host_rom(romPath, si.valid_extensions, &romN))) {
		fprintf(stderr, "libretro-host: can't read %s\n", romPath);
		return 2;
	}
	game.size = romN;
	if (!core.loadGame(&game)) {
		fprintf(stderr, "libretro-host: %s didn't load %s\n", corePath, romPath);
		host_extract_remove();
		return 2;
	}
	core.setVideoRefresh(host_video);
	core.setAudioSample(host_audio_sample);
	core.setAudioSampleBatch(host_audio_batch);
	core.setInputPoll(host_input_poll);
	core.setInputState(host_input_state);
	core.setControllerPortDevice(0, RETRO_DEVICE_JOYPAD);
	core.getSystemAvInfo(&avInfo);
	frameMaxW = avInfo.geometry.max_width, frameMaxH = avInfo.geometry.max_height;
	size_t frameN = (size_t) frameMaxW * frameMaxH;
	if (!(frame = calloc(frameN ? frameN : 1, sizeof(*frame)))) return 2;
	printf("libretro-host: %s %s: %ux%u (largest %ux%u), %.4f fps, %.0f Hz; %d options, %u input descriptors\n", si.library_name,
	       si.library_version, avInfo.geometry.base_width, avInfo.geometry.base_height, frameMaxW, frameMaxH, avInfo.timing.fps,
	       avInfo.timing.sample_rate, optionN, inputDescriptors);
	if (savePath && !host_save_ram(savePath)) return 2;
	if (opt.rtc) host_rtc(opt.rtc);

	host_dumps();
	int rc = traceDir ? host_play_trace(traceDir) : host_play_script(opt.script);
	if (!rc) host_due(false); /* (the last frame's, before the game is unloaded) */
	for (int i = 0; !rc && i < atN; ++i)
		if (!at[i].done)
			host_fail("at: --%s%s %ld: the run ended after %ld frames", host_at_name(at[i].what), strchr("wdp", at[i].what) ? "" : "-at", at[i].frame, frameNo);
	if (opt.mapBy && !mapAt) host_fail("map-by: no map (SHOWN_MAP) shown after frame %ld and by frame %ld", mapFrom, opt.mapBy);
	else if (opt.mapBy) printf("libretro-host: map-by: a map shown at frame %ld (the last load or reset before frame %ld: after frame %ld)\n", mapAt, opt.mapBy, mapFrom);
	if (opt.mode == MODE_PREEMPTIVE || opt.mode == MODE_NETPLAY)
		printf("libretro-host: %s: %ld replays, %ld frames run again\n", opt.mode == MODE_NETPLAY ? "netplay" : "preemptive", replays, replayed);
	if (opt.mode == MODE_REWIND && rewindEarliest >= 0)
		printf("libretro-host: rewind: %ld frames run back, the earliest from the state after frame %ld\n", rewound, rewindEarliest);
	else if (opt.mode == MODE_REWIND) printf("libretro-host: rewind: %ld frames run back, no state loaded\n", rewound);
	if (framesShown) { /* (the sound: each frame's share of the rate then, within 2%) */
		double want = audioWant / framesShown, got = (double) audioFrames / framesShown;
		if (!audioFrames || fabs(got - want) > want * 0.02)
			host_fail("audio: %.1f audio frames a frame, not %.1f (%.0f Hz at the end)", got, want, avInfo.timing.sample_rate);
	}
	host_write_srm();
	if (opt.rtc) host_write_rtc();
	host_copy_destroy(); /* (RetroArch's unload hook: the copy first) */
	core.unloadGame();
	host_motion_end();
	core.deinit();
	dlclose(dl);
	host_extract_remove();
	if (opt.mode == MODE_SECOND) {
		host_copy_check();
		printf("libretro-host: copy: made %d times, %ld states loaded into it; %ld of %ld loads and resets checked; %d of %d started with a block\n",
		       copyMade, copyLoads, copyChecksPassed, copyChecksMade, copyStartsChecked, copyStartsWanted);
	}
	free((void*) game.data);
	free(testCfg);
	free(copyChecks);
	free(frame);
	host_options_free();
	fclose(framesF);
	if (opt.compare) host_compare(opt.compare);
	free(aheadState);
	free(jumps);
	printf("libretro-host: %ld frames (%ld shown, %ld in the lent buffer), %d shots, %llu audio frames, %u SET_VIDEO_VIEWS (the last map %u views)%s\n",
	       frameNo, framesShown, framesLent, shots, audioFrames, viewCalls, viewN, rc ? "; stopped" : "");
	if (failures) printf("libretro-host: %d checks failed, the first: %s\n", failures, firstFailure);
	return rc ? rc : failures ? 1 : 0;
}
