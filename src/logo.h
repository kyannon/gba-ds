/* Title-screen logos pulled out of the game itself (no image files needed).
 *
 * The ROM is booted in a silent emulator core, run to its title screen, and
 * the background layer holding the logo is rendered on its own; pixels that
 * match a backdrop-only render are transparent. The result is cropped and
 * cached as a PNG, so this only happens once per game. */
#ifndef GBADS_LOGO_H
#define GBADS_LOGO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Synchronous extraction. Returns false if the game has no logo profile or
 * the logo couldn't be found. */
bool logo_extract(const char* romPath, const char* gameCode, const char* outPng);
/* outPng couldn't be made by this version of GBA DS (the logo not found on
 * the title screen): <outPng>.none says so, so it isn't tried again at every
 * start; a new version tries once more. */
bool logo_failed(const char* outPng);

/* GEN-24: how a logo (rgba: R, G, B, A bytes, w x h) compares with its release's print
 * (src/logo_prints.h, from the logo cases' goldens): 1 alike, 0 not (from a ROM GBA DS
 * doesn't know, it isn't kept), -1 no print for the release. *dist: how far off, in
 * thousandths; alike is within LOGO_PRINT_NEAR and a tenth of the size each way. */
#define LOGO_PRINT_NEAR 100
int logo_print_check(const char* gameCode, const uint8_t* rgba, int w, int h, int* dist);

/* romCrc (the ROM's CRC32 as played, 0 if not known yet) if it's a known
 * mod's, which has a logo of its own (GEN-20), else 0: logo_request's crc. */
uint32_t logo_mod_crc(const char* code, uint32_t romCrc);
/* The extracted logo's file (whether it exists yet or not), in
 * <stateDir>/logos: per code (a known mod's own, GEN-20), or (profile
 * logoPerRom) per ROM file, by fileCrc (0: not known, the code's), so
 * romhacks that share a code each get their own; a patched game is its base
 * ROM file, so it has the base's. */
/* LogoSpec.back: the title screen kept beside the logo in outPng, into px (GBA_W x GBA_H, the core's pixel format); false:
 * not made (yet) */
bool logo_back_load(const char* outPng, uint32_t* px);
void logo_cache_path(const char* stateDir, const char* code, uint32_t romCrc, uint32_t fileCrc, char* out, size_t n);

/* Background queue: extracts outPng if it doesn't exist yet, from the known
 * mod with that CRC32, or (0) from any ROM but a known mod (GEN-20). */
void logo_request(const char* romPath, const char* gameCode, uint32_t crc, const char* outPng);
/* The logo just made for outPng, if it is the last one made and hasn't been dropped: a copy of its RGBA pixels (w x h, the caller
 * frees them), the same as reading the file back. */
bool logo_fresh_copy(const char* outPng, unsigned char** rgba, int* w, int* h);
/* The file name of the kept logo if it was made from this ROM file (romPath as extracted from): so a per-ROM logo's name is known
 * without asking the card for the ROM's checksum. */
bool logo_fresh_name(const char* romPath, char* out, size_t n);
/* The kept logo let go (the game thread's pickup of it is done). */
void logo_fresh_drop(void);
/* The kept logo let go if it is outPng's (the file was deleted: GEN-24's vet). */
void logo_fresh_forget(const char* outPng);
/* The web build: the next queued job (one a frame; it has no thread to do them). */
void logo_step(void);
/* Changes every time a queued logo finishes; compare to know when to reload. */
uint32_t logo_generation(void);
/* Background work done / total (queued + running + done) since the queue was
 * last idle; done == total when there's nothing left to do. */
void logo_progress(int* done, int* total);
/* A game's jobs (its logo) to the front of the queue, in
 * the order of the calls' reverse (the last call's first); urgent: they run
 * even while the queue's paused (the game about to start). */
void logo_front(const char* gameCode, bool urgent);
/* A job for this game queued or running; NULL: any job running. */
bool logo_busy(const char* gameCode);
/* While a game's played: only urgent jobs run (the game's own, asked for
 * while paused), the rest wait for the game list. */
void logo_pause(bool on);
#ifdef __3DS__
/* The game list is in use: for the next `ms`, a logo being made for no game in particular (not the one waited for
 * to start, not one a game asks for) stops where it is, and picks up again after. */
#define LOGO_HOLD_MS 2500
void logo_hold(unsigned ms);
#endif
/* A game is starting: another game's logo being made is called off and
 * made later (the queue's paused meanwhile), so the start doesn't wait. */
void logo_yield(const char* gameCode);
void logo_shutdown(void);

#endif
