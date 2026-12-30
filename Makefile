# GBA DS build
#
#   scripts/setup-host.sh     first time: fetches and builds mGBA and SDL2 into deps/, then builds
#   make / make tools         host build (build/host/gba-ds, build/host/harness)
#   make core                 the libretro core (build/host/gba_ds_libretro.so), with a PIC mGBA build (MGBA_PIC)
#   make host                 the core's test host (build/host/libretro-host; in make tools when MGBA_PIC is built)
#   make CROSS=aarch64-linux-gnu- MGBA_BUILD=../mgba/build-aarch64 SDL_PREFIX=../sdl-aarch64
#
# MGBA_SRC   mGBA source tree (headers)
# MGBA_BUILD a cmake build dir of mGBA (see scripts/build-rocknix.sh for the options), targets mgba and zlibstatic built
# SDL_PREFIX an SDL2 install prefix (include/SDL2, lib/libSDL2.so)

CROSS      ?=
CC         := $(CROSS)gcc
MGBA_SRC   ?= deps/mgba
MGBA_BUILD ?= $(MGBA_SRC)/build-host
SDL_PREFIX ?= deps/sdl-host
OUT        ?= build/$(if $(CROSS),$(patsubst %-,%,$(CROSS)),host)

MGBA_DEFS  := $(shell sed -n 's/^C_DEFINES = //p' $(MGBA_BUILD)/CMakeFiles/mgba.dir/flags.make)
VERSION    := $(shell cat VERSION 2>/dev/null || echo dev)
# SIDE=name: a side build, installed beside the main one to try a branch's
# work (scripts/build-rocknix.sh GBADS_SIDE): its version is VERSION+name,
# with no updates and no EmulationStation / BananaOS integration
# SIDE_CODES: the game codes its game list shows (space-separated; the
# others aren't listed: only the game being worked on and its releases)
SIDE       ?=
SIDE_CODES ?=
ifneq ($(SIDE),)
VERSION    := $(VERSION)+$(SIDE)
SIDE_DEF   := -DGBADS_SIDE='"$(SIDE)"'
ifneq ($(SIDE_CODES),)
SIDE_DEF   += -DGBADS_SIDE_CODES='"$(SIDE_CODES)"'
endif
endif
# LANG_ASK=1: this build asks the language on a first install (issue #92; library.c
# library_language_ask_built). Without it, only a release version (no -dev) asks; 0 never.
LANG_ASK   ?=
ifneq ($(LANG_ASK),)
SIDE_DEF   += -DGBADS_LANG_ASK=$(LANG_ASK)
endif
# WIDE_REF: the branch whose widescreen/ folder the app offers patches from
# (src/widedl.c; docs/WIDESCREEN.md, WS-6): main unless set (build-rocknix.sh:
# dev for -dev versions, the branch for a side build)
WIDE_REF   ?=
ifneq ($(WIDE_REF),)
SIDE_DEF   += -DGBADS_WIDE_REF='"$(WIDE_REF)"'
endif
OPTFLAGS   ?= -O2 -g
# RZIP version 2 save states (zstd): libretro-common's rzstd decoder (MIT), vendored in third_party/rzstd
RZSTD_DIR  := third_party/rzstd
RZSTD_OBJ  := $(patsubst $(RZSTD_DIR)/src/%.c,$(OUT)/rzstd/%.o,$(wildcard $(RZSTD_DIR)/src/*.c))

WARNFLAGS  := -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers

override CFLAGS := $(OPTFLAGS) -std=gnu11 $(WARNFLAGS) \
              -DGBADS_VERSION='"$(VERSION)"' $(SIDE_DEF) $(MGBA_DEFS) -I$(MGBA_SRC)/include -I$(MGBA_BUILD)/include -I$(SDL_PREFIX)/include/SDL2 -I$(RZSTD_DIR)/include -D_REENTRANT
LDFLAGS    += -L$(SDL_PREFIX)/lib -Wl,-rpath-link,$(SDL_PREFIX)/lib
# mGBA's bundled zlib (for .zip ROMs), when it was built with it
ZLIB_A     := $(wildcard $(MGBA_BUILD)/zlib/libz.a)
LIBS       := $(MGBA_BUILD)/libmgba.a $(ZLIB_A) -lSDL2 -lpthread -lm

# The second screen on a leased panel (src/drmlease.c): Wayland's client
# headers and the drm-lease protocol, vendored in third_party/wayland
WL_DIR     := third_party/wayland
WL_SRC     := $(WL_DIR)/drm-lease-v1-protocol.c
CORE_SRC   := src/emu.c src/patch.c src/mapcap.c src/profiles.c src/logo_masks.c src/climb.c src/above.c src/gbtwin.c src/trace.c src/rgba.c
# RetroAchievements: rcheevos (MIT), vendored in third_party/rcheevos
RC_DIR     := third_party/rcheevos
RC_SRC     := $(wildcard $(RC_DIR)/src/*.c $(RC_DIR)/src/rapi/*.c $(RC_DIR)/src/rcheevos/*.c) $(RC_DIR)/src/rhash/md5.c
RC_OBJ     := $(patsubst $(RC_DIR)/src/%.c,$(OUT)/rcheevos/%.o,$(RC_SRC))
# WebP logos: libwebp's decoder (BSD), vendored in third_party/libwebp
WEBP_DIR   := third_party/libwebp
WEBP_SRC   := $(wildcard $(WEBP_DIR)/src/dec/*.c $(WEBP_DIR)/src/dsp/*.c $(WEBP_DIR)/src/utils/*.c)
WEBP_OBJ   := $(patsubst $(WEBP_DIR)/src/%.c,$(OUT)/libwebp/%.o,$(WEBP_SRC))

# The second-screen module (discussion #75): what a libretro core compiles beside CORE_SRC and
# src/logo.c, without SDL (make module-check)
MODULE_SRC := src/workers.c src/twins.c src/toggle.c src/second.c src/hud.c

APP_SRC    := src/main.c src/config.c src/i18n.c src/i18n_data.c src/font.c src/ui.c src/library.c src/mapper.c src/hotkeys.c src/colorpick.c src/folderpick.c src/patchlist.c src/game.c src/hud_layers.c src/paths.c src/image.c src/brand_data.c src/bezel.c src/bezel_logo.c src/logo.c src/cheats.c src/esinteg.c src/textfont.c src/ctrfont.c src/pixfont.c src/fonts_data.c src/ra.c src/http.c src/sha256.c src/widedl.c src/patchdl.c src/chtdl.c src/update.c src/clocks.c src/record.c $(MODULE_SRC) src/drmlease.c src/upscale.c src/upscale_shaders.c $(WL_SRC) $(CORE_SRC)

all: $(OUT)/gba-ds

$(OUT)/gba-ds: $(APP_SRC) src/*.h $(WL_DIR)/*.h VERSION $(MGBA_BUILD)/libmgba.a $(RC_OBJ) $(WEBP_OBJ) $(RZSTD_OBJ)
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -DGBADS_RA -DGBADS_RECORDER -I$(WL_DIR) -I$(RC_DIR)/include -I$(RC_DIR)/src -I$(WEBP_DIR) -o $@ $(APP_SRC) $(RC_OBJ) $(WEBP_OBJ) $(RZSTD_OBJ) $(LDFLAGS) $(LIBS)

$(OUT)/rcheevos/%.o: $(RC_DIR)/src/%.c $(wildcard $(RC_DIR)/include/*.h)
	@mkdir -p $(dir $@)
	$(CC) $(OPTFLAGS) -std=gnu11 -I$(RC_DIR)/include -c $< -o $@

$(OUT)/libwebp/%.o: $(WEBP_DIR)/src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(OPTFLAGS) -std=gnu11 -I$(WEBP_DIR) -c $< -o $@

$(OUT)/rzstd/%.o: $(RZSTD_DIR)/src/%.c $(shell find $(RZSTD_DIR)/include -name '*.h')
	@mkdir -p $(dir $@)
	$(CC) $(OPTFLAGS) -std=gnu11 -I$(RZSTD_DIR)/include -c $< -o $@

# development tools (host only; need libpng)
tools: $(OUT)/harness $(OUT)/second-driver $(OUT)/movie-sync $(OUT)/replay

$(OUT)/harness: tools/harness.c tools/png.c $(CORE_SRC) src/logo.c src/*.h $(RZSTD_OBJ)
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -o $@ tools/harness.c tools/png.c $(CORE_SRC) src/logo.c $(RZSTD_OBJ) $(MGBA_BUILD)/libmgba.a $(ZLIB_A) -lpng -lpthread -lm

# fits a recorded run to this emulator (docs/TESTING.md, "Playing a recorded run"; movie-ref: scripts/build-movie-ref.sh)
$(OUT)/movie-sync: tools/movie_sync.c $(CORE_SRC) src/logo.c src/*.h $(RZSTD_OBJ)
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -o $@ tools/movie_sync.c $(CORE_SRC) src/logo.c $(RZSTD_OBJ) $(MGBA_BUILD)/libmgba.a $(ZLIB_A) -lpthread -lm

# plays a session a dev build recorded (docs/TESTING.md, "Recording a session"; src/record.h)
$(OUT)/replay: tools/replay.c $(CORE_SRC) src/logo.c src/*.h $(RZSTD_OBJ)
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -o $@ tools/replay.c $(CORE_SRC) src/logo.c $(RZSTD_OBJ) $(MGBA_BUILD)/libmgba.a $(ZLIB_A) -lpthread -lm

clean:
	rm -rf build

.PHONY: all tools clean module-check core host core-check

# The second-screen module and the core it runs on, built with no SDL include path and linked
# with no SDL library, then run (tools/module_check.c): it stays what a libretro core can compile
# (discussion #75). CI runs it (.github/workflows/module.yml).
NOSDL_SRC    := $(MODULE_SRC) $(CORE_SRC) src/logo.c
NOSDL_CFLAGS  = $(filter-out -I$(SDL_PREFIX)/include/SDL2,$(CFLAGS)) -Werror=implicit-function-declaration
module-check: $(OUT)/module-check $(OUT)/second-driver
	$(OUT)/module-check
	python3 tools/module_settings.py

# the module's reference driver (tools/second_driver.c): replays a trace of the app's calls into the
# module (GBADS_MODULE_TRACE) with only the module; regress.py's "driver" cases compare it with the app
$(OUT)/second-driver: tools/second_driver.c $(NOSDL_SRC) src/*.h $(MGBA_BUILD)/libmgba.a $(RZSTD_OBJ)
	@mkdir -p $(OUT)
	$(CC) $(NOSDL_CFLAGS) -o $@ tools/second_driver.c $(NOSDL_SRC) $(RZSTD_OBJ) $(MGBA_BUILD)/libmgba.a $(ZLIB_A) -lpthread -lm

$(OUT)/module-check: tools/module_check.c $(NOSDL_SRC) src/*.h $(MGBA_BUILD)/libmgba.a $(RZSTD_OBJ)
	@mkdir -p $(OUT)
	$(CC) $(NOSDL_CFLAGS) -o $@ tools/module_check.c $(NOSDL_SRC) $(RZSTD_OBJ) $(MGBA_BUILD)/libmgba.a $(ZLIB_A) -lpthread -lm

# tests for the interface's language and its fonts (tools/test_i18n.c); DejaVu Sans is
# only the stand-in fallback face for the font part
test-i18n: tools/test_i18n.c src/i18n.c src/textfont.c src/ctrfont.c src/pixfont.c src/fonts_data.c
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -o $(OUT)/test-i18n $^ -lm -lpthread
	$(OUT)/test-i18n $(firstword $(wildcard /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf))

# The libretro core (src/libretro.c, discussion #75): the module and the core files it runs on
# (NOSDL_SRC) in one shared library that exports only retro_* (src/libretro.T), linked with an mGBA
# built position-independent (MGBA_PIC; CMAKE_POSITION_INDEPENDENT_CODE=ON), so the app's mGBA
# stays as it is. CORE_CPU: target CPU flags; SAN=address,undefined: a sanitizer build (core and host)
MGBA_PIC   ?= $(MGBA_SRC)/build-host-pic
CORE_NAME  ?= gba_ds_libretro.so
CORE_LIBS  ?= -lpthread -lm
CORE_CPU   ?=
SAN        ?=
SAN_FLAGS  := $(if $(SAN),-fsanitize=$(SAN) -fno-omit-frame-pointer)
ZLIB_PIC_A := $(wildcard $(MGBA_PIC)/zlib/libz.a)
RZSTD_PIC_OBJ := $(patsubst $(RZSTD_DIR)/src/%.c,$(OUT)/rzstd-pic/%.o,$(wildcard $(RZSTD_DIR)/src/*.c))
# (=: read only when the core is built, so the other targets need no PIC build)
MGBA_PIC_DEFS = $(shell sed -n 's/^C_DEFINES = //p' $(MGBA_PIC)/CMakeFiles/mgba.dir/flags.make)
CORE_CFLAGS = $(OPTFLAGS) $(CORE_CPU) -std=gnu11 $(WARNFLAGS) -DGBADS_VERSION='"$(VERSION)"' -DGBADS_LIBRETRO $(MGBA_PIC_DEFS) \
              -I$(MGBA_SRC)/include -I$(MGBA_PIC)/include -I$(RZSTD_DIR)/include -Ithird_party/libretro \
              -fPIC -fvisibility=hidden -Werror=implicit-function-declaration $(SAN_FLAGS)
CORE_LDFLAGS := -shared -Wl,--version-script=src/libretro.T -Wl,--no-undefined -Wl,--exclude-libs,ALL

core: $(OUT)/$(CORE_NAME)

$(OUT)/$(CORE_NAME): src/libretro.c src/libretro_core_options.h src/libretro.T third_party/libretro/libretro.h $(NOSDL_SRC) src/*.h VERSION $(MGBA_PIC)/libmgba.a $(RZSTD_PIC_OBJ)
	@mkdir -p $(OUT)
	$(CC) $(CORE_CFLAGS) $(CORE_LDFLAGS) -o $@ src/libretro.c $(NOSDL_SRC) $(RZSTD_PIC_OBJ) $(MGBA_PIC)/libmgba.a $(ZLIB_PIC_A) $(CORE_LIBS)

$(OUT)/rzstd-pic/%.o: $(RZSTD_DIR)/src/%.c $(shell find $(RZSTD_DIR)/include -name '*.h')
	@mkdir -p $(dir $@)
	$(CC) $(OPTFLAGS) $(CORE_CPU) -std=gnu11 -fPIC -fvisibility=hidden $(SAN_FLAGS) -I$(RZSTD_DIR)/include -c $< -o $@

# the core's test host (tools/libretro_host.c): a headless libretro frontend that replays an app trace
# or an input script through the core; one of the tools when there is a PIC mGBA build to make a core with
host: $(OUT)/libretro-host

tools: $(if $(wildcard $(MGBA_PIC)/libmgba.a),$(OUT)/libretro-host)

$(OUT)/libretro-host: tools/libretro_host.c tools/png.c src/*.h third_party/libretro/libretro.h $(RZSTD_OBJ)
	@mkdir -p $(OUT)
	$(CC) $(CFLAGS) -Ithird_party/libretro $(SAN_FLAGS) -o $@ tools/libretro_host.c tools/png.c $(RZSTD_OBJ) $(ZLIB_A) -lpng -ldl -lpthread -lm

# The core's checks (CI: .github/workflows/module.yml): it exports only retro_*, and the host plays
# tests/libretro/gb-test-rom.txt on tools/make_gb_test_rom.py's ROMs as each kind of frontend does,
# the serialize, run-ahead and netplay runs compared with the plain one, and a clock given to the
# clock ROM's cartridge must reach the game and come back. The tilt ROM's square must be
# where a ball would roll with the frontend's accelerometer tipped each way (GB-17). The runs' folders are in
# $(OUT)/core-check, their working directory (the core makes no file outside them)
CHECK_DIR = $(abspath $(OUT))/core-check
core-check: $(OUT)/$(CORE_NAME) $(OUT)/libretro-host
	nm -D --defined-only $(OUT)/$(CORE_NAME) > $(OUT)/core-exports.txt || { echo "core-check: nm can't read $(OUT)/$(CORE_NAME)"; exit 1; }
	! awk '{print $$3}' $(OUT)/core-exports.txt | grep -v '^retro_' || { echo "core-check: exports other than retro_* (above)"; exit 1; }
	awk '{print $$3}' $(OUT)/core-exports.txt | grep -qx retro_run || { echo "core-check: retro_run isn't exported"; exit 1; }
	python3 tools/make_gb_test_rom.py $(OUT)/gbtest
	@mkdir -p $(CHECK_DIR) && cd $(CHECK_DIR) && n=0 && \
	run() { \
		name=$$1 rom=$$2; shift 2; \
		$(abspath $(OUT))/libretro-host $(abspath $(OUT))/$(CORE_NAME) $(abspath $(OUT))/gbtest/$$rom - $$name \
			--script $(abspath tests/libretro/gb-test-rom.txt) --gb "$$@" > $$name.log 2>&1 || \
			{ cat $$name.log; echo "core-check: $$name failed ($(CHECK_DIR)/$$name.log)"; exit 1; }; \
		n=$$((n + 1)); \
	} && \
	run plain gbads-test.gb && \
	run serialize gbads-test.gb --mode serialize --compare plain && \
	run runahead gbads-test.gb --mode runahead=2 --compare plain && \
	run netplay gbads-test.gb --mode netplay=4 --compare plain && \
	run preemptive gbads-test.gb --mode preemptive=2 && \
	run second gbads-test.gb --mode second=2 && \
	run second-drop gbads-test.gb --mode second=2 --drop-copy-every 89 && \
	run rewind gbads-test.gb --mode rewind=60 --rewind-at 450 && \
	run views-off gbads-test.gb --views off --no-swfb && \
	run plain-gbc gbads-test.gbc && \
	run clock gbads-test-clock.gb --rtc $(abspath $(OUT))/gbtest/gbads-test-clock.rtc && \
	run tilt-level gbads-test-tilt.gb --sensors 0,0,0 --expect-pixel 300:120,76:000000 && \
	run tilt-right gbads-test-tilt.gb --sensors -0.25,0,0 --expect-pixel 300:156,76:000000 && \
	run tilt-left gbads-test-tilt.gb --sensors 0.25,0,0 --expect-pixel 300:85,76:000000 && \
	run tilt-top gbads-test-tilt.gb --sensors 0,-0.25,0 --expect-pixel 300:120,41:000000 && \
	run tilt-bottom gbads-test-tilt.gb --sensors 0,0.25,0 --expect-pixel 300:120,112:000000 && \
	run tilt-runahead gbads-test-tilt.gb --mode runahead=2 --sensors -0.25,0,0 --expect-pixel 300:156,76:000000 && \
	run tilt-second gbads-test-tilt.gb --mode second=2 --sensors -0.25,0,0 --expect-pixel 300:156,76:000000 && \
	echo "core-check: $$n host runs passed"
