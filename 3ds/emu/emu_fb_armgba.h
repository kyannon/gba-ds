/* The 3DS port's armGBA core (emu_armgba.c): how it keeps the game's picture, for src/emu.h, which includes this
 * twice: for the fields it adds to Emu, then (EMU_FB_ARMGBA_ACCESSORS) for emu.h's picture accessors.
 * The render workers hand a picture over with rows that may be further apart than GBA_W (raw_picture: 256 words, a
 * GPU texture's width, so the picture goes to the GPU as it is), and may keep a twin of it in the GPU's byte order. */
#ifndef EMU_FB_ARMGBA_FIELDS
#define EMU_FB_ARMGBA_FIELDS \
	const uint32_t* fbGpu; \
	uint32_t fbGpuDirty; \
	uint32_t fbGpuStride; \
	uint32_t fbPitch; \
	uint32_t* fbCompact; \
	bool fbCompactOk; \
	bool fbPainted; \
	unsigned fbCompactCopies;
/* fbGpu: the picture in the GPU's byte order, rows EMU_TWIN_STRIDE words apart, or (raw_picture) fbRaw itself, written
 *   back (else NULL); fbGpuDirty: the bands of 8 rows of it the game thread has written since (to be flushed before the
 *   GPU reads it); fbGpuStride: the words a row of it has.
 * fbPitch: the words a row of fbRaw has (0: GBA_W). fbCompact: fbRaw in GBA_W rows, made by emu_fb() when it has other
 *   rows (valid while fbCompactOk); fbCompactCopies: how many of those were made (each a read of the whole picture).
 * fbPainted: the picture was written by emu_fb_put, emu_fb_put_run or emu_fb_set since its frame was made
 *   (emu_bright_samples: the workers' count is then of the old picture). */
#endif

#if defined(EMU_FB_ARMGBA_ACCESSORS) && !defined(EMU_FB_ARMGBA_ACCESSORS_DONE)
#define EMU_FB_ARMGBA_ACCESSORS_DONE
static inline bool emu_fb_ready(const Emu* e) {
	return e->fbRaw != NULL;
}
static inline int emu_pitch(const Emu* e) {
	return e->fbPitch ? (int) e->fbPitch : GBA_W;
}
/* The picture in rows of GBA_W: fbRaw itself, or a copy of it (made once a picture) where its rows are further apart. */
static inline uint32_t* emu_fb(Emu* e) {
	const int pitch = emu_pitch(e);
	if (pitch == GBA_W) return e->fbRaw;
	if (!e->fbCompactOk) {
		if (!e->fbCompact && !(e->fbCompact = (uint32_t*) malloc(GBA_W * GBA_H * sizeof(uint32_t)))) return e->fbRaw;
		for (int y = 0; y < GBA_H; ++y) memcpy(&e->fbCompact[y * GBA_W], &e->fbRaw[y * pitch], GBA_W * sizeof(uint32_t));
		e->fbCompactOk = true;
		++e->fbCompactCopies;
	}
	return e->fbCompact;
}
/* The same without the copy emu_fb() makes where the rows are further apart (the picture's one reader per picture that only copies or compares it). */
static inline void emu_fb_copy(Emu* e, uint32_t* dst) {
	const int pitch = emu_pitch(e);
	if (pitch == GBA_W || e->fbCompactOk) memcpy(dst, emu_fb(e), GBA_W * GBA_H * sizeof(uint32_t));
	else for (int y = 0; y < GBA_H; ++y) memcpy(&dst[y * GBA_W], &e->fbRaw[y * pitch], GBA_W * sizeof(uint32_t));
}
static inline bool emu_fb_same(Emu* e, const uint32_t* px) {
	const int pitch = emu_pitch(e);
	if (pitch == GBA_W || e->fbCompactOk) return !memcmp(px, emu_fb(e), GBA_W * GBA_H * sizeof(uint32_t));
	for (int y = 0; y < GBA_H; ++y) {
		if (memcmp(&px[y * GBA_W], &e->fbRaw[y * pitch], GBA_W * sizeof(uint32_t))) return false;
	}
	return true;
}
static inline uint32_t emu_pixel(Emu* e, int x, int y) {
	return e->fbRaw[y * emu_pitch(e) + x];
}
static inline uint32_t emu_pixel_n(Emu* e, int i) {
	const int pitch = emu_pitch(e);
	return pitch == GBA_W ? e->fbRaw[i] : e->fbRaw[i / GBA_W * pitch + i % GBA_W];
}
/* (the 3DS's fbGpu, the picture's twin in the GPU's byte order, is kept the same as fb: pixels put go there too, in the bands of
 * 8 rows noted in fbGpuDirty; a whole picture set takes the twin away. With raw_picture fbGpu is fb itself: the bands are only noted) */
#define EMU_TWIN_STRIDE 256
static inline void emu_fb_put(Emu* e, int x, int y, uint32_t c) {
	e->fbRaw[y * emu_pitch(e) + x] = c;
	e->fbPainted = true;
	if (e->fbCompactOk) e->fbCompact[y * GBA_W + x] = c;
	if (e->fbGpu) {
		if (e->fbGpu != e->fbRaw) ((uint32_t*) e->fbGpu)[y * EMU_TWIN_STRIDE + x] = __builtin_bswap32(c);
		e->fbGpuDirty |= 1u << (y >> 3);
	}
}
/* n pixels of one row from px. */
static inline void emu_fb_put_run(Emu* e, int x, int y, const uint32_t* px, int n) {
	memcpy(&e->fbRaw[y * emu_pitch(e) + x], px, (size_t) n * sizeof(uint32_t));
	e->fbPainted = true;
	if (e->fbCompactOk) memcpy(&e->fbCompact[y * GBA_W + x], px, (size_t) n * sizeof(uint32_t));
	if (e->fbGpu) {
		if (e->fbGpu != e->fbRaw) {
			uint32_t* tw = (uint32_t*) e->fbGpu + y * EMU_TWIN_STRIDE + x;
			for (int i = 0; i < n; ++i) tw[i] = __builtin_bswap32(px[i]);
		}
		e->fbGpuDirty |= 1u << (y >> 3);
	}
}
static inline void emu_fb_set(Emu* e, const uint32_t* px) {
	const int pitch = emu_pitch(e);
	if (pitch == GBA_W) memcpy(e->fbRaw, px, GBA_W * GBA_H * sizeof(uint32_t));
	else for (int y = 0; y < GBA_H; ++y) memcpy(&e->fbRaw[y * pitch], &px[y * GBA_W], GBA_W * sizeof(uint32_t));
	e->fbCompactOk = false;
	e->fbGpu = NULL;
	e->fbPainted = true;
}
/* the picture as the workers handed it over, and how far apart its rows are: no copy made */
static inline const uint32_t* emu_fb_rows(Emu* e, int* pitch) {
	*pitch = emu_pitch(e);
	return e->fbRaw;
}
/* The bright samples of the frame just made, as the render workers counted them, or -1; given once a frame. */
int emu_bright_samples(Emu* e);
#ifdef __3DS__
/* Once a frame, before the game's texture is made: what the game thread painted on the twin written back, and the
 * picture's twin or the picture itself offered to the GPU's copy (plain: neither, as when frames come faster than a
 * copy is sure to be read: fast forward, rewind). */
void emu_fb_to_gpu(Emu* e, bool plain);
#endif
#endif
