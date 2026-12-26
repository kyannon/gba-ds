/* A whole play session recorded, in dev builds: every button the game got, from its start, so the session can be
 * played again exactly (tools/replay.c; docs/TESTING.md, "Recording a session"). One file a session,
 * <asset_dir>/recordings/GAME-DATE.gbrec.
 *
 * What the game can't be told by its buttons is a jump: a state loaded, a rewind, a restart. The first frame after
 * one is recorded with the whole state it runs from, so any of them replays, whatever led there. A state also goes
 * in every five minutes, and a checksum of the game's memory every ten seconds, which a replay is held against. */
#ifndef GBADS_RECORD_H
#define GBADS_RECORD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "emu.h"

#define REC_MAGIC "GBADSREC1\n"
#define REC_CHECK_EVERY 600   /* frames between checksums */
#define REC_STATE_EVERY 18000 /* and between states */

/* The file: REC_MAGIC, then chunks of { char tag[4]; uint32_t n; n bytes }, little-endian. One cut short (the
 * device switched off) ends the file: what's before it is whole.
 *   INFO  text, a "key: value" a line
 *   STAT  { uint64_t frame, clock; uint32_t why, size; } and the state zlib-compressed: the game before that frame
 *   SAVE  the battery save's file as the session found it (none: a new cartridge). A game that hasn't touched its
 *         save yet has none in its state; from then on the states carry it
 *   KEYS  { uint64_t frame; } and { uint16_t keys, frames; } runs from there on, with no gaps
 *   CHEK  { uint64_t frame; uint32_t crc, zero; } the game's RAM before that frame (emu_ram_crc)
 *   POKE  { uint64_t frame; uint32_t addr, value; } a byte GBA DS wrote (the SNES layout's camera pan)
 *   MOTN  { uint64_t frame; int32_t gyro, x, y, sun; } the cartridge's sensors from that frame on
 *   CLCK  { uint64_t frame, clock; } a cartridge's clock: the time (Unix seconds) from that frame on
 *   NOTE  { uint64_t frame; } and text
 *   ENDS  { uint64_t frame; } the session's frames */
typedef enum { REC_START, REC_JUMP, REC_TIMED } RecWhy;

#ifdef GBADS_RECORDER
bool record_wanted(bool setting); /* a dev build with the setting on (GBADS_RECORD=1 / 0 decides instead) */
/* A session starts: dir is the recordings folder, base the game's name, sav its battery save, info the INFO chunk's
 * lines. */
bool record_start(Emu* e, const char* dir, const char* base, const char* sav, const char* info);
void record_frame(uint32_t keys);  /* on the thread that runs the game, before each of its frames */
void record_poke(uint32_t addr, uint8_t value); /* between record_frame and that frame, as is the next */
void record_motion(void);          /* the cartridge's sensors, once they're set for the frame */
void record_jump(void);            /* the next frame doesn't follow from the last one */
void record_note(const char* text);
bool record_place(char* name, size_t n, uint64_t* frame); /* the file being written and the frame it's at */
void record_sync(void);            /* everything so far is in the file (a bug report takes a copy) */
void record_stop(void);
#else
static inline bool record_wanted(bool s) { (void) s; return false; }
static inline bool record_start(Emu* e, const char* d, const char* b, const char* s, const char* i) { (void) e, (void) d, (void) b, (void) s, (void) i; return false; }
static inline void record_frame(uint32_t k) { (void) k; }
static inline void record_poke(uint32_t a, uint8_t v) { (void) a, (void) v; }
static inline void record_motion(void) {}
static inline void record_jump(void) {}
static inline void record_note(const char* t) { (void) t; }
static inline bool record_place(char* s, size_t n, uint64_t* f) { (void) s, (void) n, (void) f; return false; }
static inline void record_sync(void) {}
static inline void record_stop(void) {}
#endif

#endif
