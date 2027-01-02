# Regression tests

GBA DS's per-game behaviour is written down as numbered rules in
[`docs/games/`](games/README.md), one file per game. The regression tests
run the real app on saved game states and check both screens against those
rules and against approved screenshots ("goldens"). They are the baseline
for changing a game's profile: a profile change should leave every case
passing, or come with the rule changes and newly approved goldens that say
what changed on purpose.

## What's where

| | |
|---|---|
| `docs/games/*.md` | the rules (e.g. **FE-2. Map windows.**), the releases, the known issues, and the rules not covered yet |
| `tests/regress/*.json` | the cases, one file per game: which ROM and state, the input, when to take screenshots, which rules it covers and the checks |
| `tools/regress.py` | the runner |
| [kyannon/gba-ds-tests](https://github.com/kyannon/gba-ds-tests) (private) | the fixtures: `roms/CODE.zip`, `states/<game>/*.ss`, `saves/*.sav`, `golden/<game>/<case>/<shot>.png` |

ROMs and save states never go in this repository.

## Running

```sh
make && make tools                          # build/host/gba-ds and harness
git clone https://github.com/kyannon/gba-ds-tests ../gba-ds-tests
tools/regress.py                            # every case (once per release; see "When to run what")
tools/regress.py fire-emblem                # one game
tools/regress.py 'fe-us-*' som-us-forest    # case ids or globs
tools/regress.py --list [GAME]              # the cases and the rules they cover
tools/regress.py --changed [BASE]           # only the games a change touches (below)
tools/regress.py --uncovered                # rules no case covers yet, the ones checked by hand,
                                            # and the releases tested only on their logo
tools/regress.py --prune                    # delete goldens no case uses (after removing or renaming shots)
```

The fixtures are looked for in `../gba-ds-tests`, or `$GBADS_TESTS`, or
`--fixtures DIR`. Each run writes `build/regress/index.html`: every case,
failures first, with each check's result, and for a golden that differs the
picture, the golden and a diff side by side.

The exit status is 0 only when every case passes. Run the suite before
sending a build that touches `profiles.c`, `game.c`, `mapcap.c`, `emu.c`,
or `logo.c`.

### When to run what

Run only the cases the work can affect, and the full suite once per
release (CLAUDE.md, "Regression tests" has the rule):

- game work: the game's own cases (and any new ones for its new rules),
  plus the cases of shared code the work changed;
- issues and PRs: only the cases of shared code the fix changed;
- test builds, the final one before a release included: the same, for
  what changed since the last build;
- a release: every case, once, when the owner asks to cut it, on the
  last commit before the release commit.

### Only what changed

`--changed [BASE]` (tools/regress_changed.py) runs only the games a change
touches, the change being BASE (by default where the branch left
`origin/dev`) against the working tree, uncommitted files included. It
prints each changed file and what it picked:

- a game's own files (`docs/games/<game>.md`, `tests/regress/<game>.json`):
  that game;
- `src/profiles.c`: each changed line goes to the definition it's in (a
  comment, to the one below it), then to every game whose profile entry
  uses that definition, directly or through others (`aw_run` reaches a
  dozen games, `fe_compose` the two Fire Emblems). Regional variants count
  for their base profile's games. A line in shared machinery (variants,
  `profile_find`...) runs every game;
- the libretro core's own files (`src/libretro.c`, `tools/libretro_host.c`,
  `scripts/build-libretro.sh`, `tests/libretro/`...): the games whose driver
  cases check the core (below);
- docs, the wiki, the README, the changelog, VERSION, Android-only code,
  State Saver: nothing;
- the app's other sources (`src/*.c`, `*.h`): the games that run the
  functions changed, from the dependency map (below), or every game when
  the map isn't there;
- anything else (the Makefile, build scripts, regress.py): every game.

### Which games run a shared file

`dependencies.json` in the fixtures repo (`DEPENDENCIES.md` beside it is
the same thing for reading: per game, the files and functions it runs)
lists, for every function of `src/`, the games whose cases execute it
(`"*"`: all of them; `[]`: none does). It's measured: the app is built with
gcov (`make OUT=build/cov OPTFLAGS="-O0 -g --coverage" build/cov/gba-ds`)
and `tools/regress_deps.py measure` runs each game's cases on it
(`GCOV_PREFIX` keeps the games' counters apart), then `build` merges the
results into the two files. `--changed` uses it for changes to `src/`:

- a change inside a function: that function's games;
- a change outside any function (a table, a macro), to a function the map
  doesn't know (new, renamed), or to a file it knows no function of that
  runs: every game that runs the file; a header, a file the map doesn't
  know, or no map at all: every game. It only ever widens, never narrows.
- `src/profiles.c` keeps its own, finer tracing (above).

`tools/regress_deps.py show GAME` lists the files a game relies on, `show
FILE` the games that run it, `check` the functions added since the
measurement. The map goes stale when code starts calling something it
didn't (the caller's change picks the caller's games; the callee's map
entry doesn't know them yet): measure again after a release's full run, or
when `check` lists more than a handful of new functions, and commit the new
files to the fixtures repo. The cases that fail on the coverage build are
the ones failing normally (a golden behind the code): the code they ran is
still recorded.

A change to the fixtures alone isn't seen: name the game, or run them all.

### On GitHub

`.github/workflows/regress.yml` runs the suite on every push to `dev` and
`game/*` (on any other branch, dispatch it): the games `--changed` picks since the push's
previous commit, split over up to six runners (`--shard I/N`), each
fetching only the fixtures its cases use (`--fixture-paths`, a sparse
checkout). Only "Run workflow" with "full"
ticked runs every game: once per release, on the commit before the release
commit (a "Release vX.Y.Z" commit changes only VERSION and the changelog's
date, so it runs nothing). The fixtures come in with the repository secret
`GBA_DS_TESTS_TOKEN` (a fine-grained token, Contents: read-only on
kyannon/gba-ds-tests). The run's summary lists what was picked and why,
each share's failures, and the releases tested only on their logo; a
failing share keeps its report as an artifact for 7 days.

The workflow has time limits, so a hung download ends on its own (Nov 25,
2026, a share sat 47 minutes in its fixtures' fetch): picking the games
10 minutes (the dependency map's fetch 2, after which shared code runs
every game, as when it can't be fetched), a share 45, its fixtures'
download two tries of 5 minutes each (a "Fixtures fetch, attempt N"
warning per try, then "Fixtures not reachable"; 15 for the step), its
cases 30. A share that fails on a time limit with no failing case is a
download, not the code: re-run the failed jobs (`gh api -X POST
repos/kyannon/gba-ds/actions/runs/RUN_ID/rerun-failed-jobs`), and if it
fails again, run that share locally (`python3 tools/regress.py GAMES
--shard N/K`).

### The 3DS build in Azahar

`.github/workflows/3ds-azahar.yml` builds the real `.3dsx` and plays it in the Azahar emulator on GitHub's runners, with
the small heap the Homebrew Launcher gives: what the desktop build of it (`3ds/sim`) doesn't have. Run it for a change to
the 3DS's memory (`3ds/ctr/host.c`, `jitmem.c`), to copies of the game or to Battle Network's maps and chips: push the
branch as `3ds-azahar/NAME` too, or "Run workflow" once the file is on `main`. It plays Mega Man Battle Network 1, 3, 4
and 6 by an input script (`3ds/test/azahar_mmbn.py`: the net's map, called off by a battle and made again, chips, state
loads, the auto-save) and checks GBA DS's log, which is in the run's log with small pictures of the emulator's window
(`PIC` lines, base64). Its states are in the fixtures' `states-3ds/`, in armGBA's format: made again if armGBA's state
size changes (they show the game's start-up screen for a moment as they load). Its speed says nothing of a console's.

## The leased panel's second screen (Armada, issue #86)

`GBADS_DRM_LEASE=DSI-1 GBADS_DRM_LEASE_TEST=1240x1080,270,/tmp/panel.png` runs the app with a panel of that size and orientation in memory instead of a compositor's lease (nothing is leased), and writes what the panel would show to the PNG at exit: the second screen drawn by the software renderer, turned by the rotation, as the panel scans it out. Use it with `GBADS_WINDOW=1920x1080` and `--input-script`; the regression suite doesn't set it, so its cases run the ordinary path.

## How a case runs

The app runs headless (`SDL_VIDEODRIVER=offscreen`) in a 1024x1536 window
(both RG DS Plus screens stacked: the game screen on top), drawn by SDL's
own software renderer (`SDL_RENDER_DRIVER=software`), with
`GBADS_SYNC=1`. The software renderer does the same arithmetic on any
machine: through OpenGL (Mesa's llvmpipe, where a machine has it)
blended pictures (text and its shadow, a dimmed map, a menu's panels)
came out a shade apart from one CPU or Mesa to another, so goldens
approved on a session's container failed on GitHub's runners, which
have no OpenGL (71 cases, Nov 11, 2026). That switch makes map captures and logo extraction run
inline at the frame they're asked for instead of on background threads, so
every run of a case gives exactly the same pictures. Menus' slides (issue #112) run on real
time, so regress.py turns them off (`GBADS_NO_SLIDE=1`). The app also runs
as fast as it can (`GBADS_NOPACE=1`) and draws only the frames that need
it (`GBADS_DRAW_SHOTS_ONLY=1`: a screenshot's, and those within 30 frames
of a tap, swipe, state load or joystick line): the game, map and HUD
pictures are still made every frame, only the screens aren't put
together, so the pictures are the same as when it draws every frame, in
under half the time (most of a frame's time went into drawing both
screens). `--paced` runs it as players do
instead, at 60 frames a second and drawing every frame: for a case that
might depend on something timed in real seconds (the quick bar closes
itself after 5 s). Each case gets a
fresh state folder, so it also tests the first-run path (logo extraction).
It runs the app with `--audio_auto=0` (else a busy machine's "Sound delay raised"
notice gets into pictures) and `--overlays=off`, so goldens are the games' pictures
without GBA DS's bezel (a case can turn it on in its `config`).

A **logo** case (`"kind": "logo"`) extracts one release's logo the way the
app does, and compares it with its golden.

A **library** case (`"kind": "library"`) starts the app on the game list
instead of the game, with the case's ROM the only one in it (`--rom_dir`),
and takes its shots and input as an app case does (GEN-8: what the panel
says about the ROM). `"system_folders": {"gb": ["FIXTURE"], "gbc": []}` makes those
folders beside the case's ROM folder, which is then called `gba` (GEN-41), and
`"no_rom_dir": true` starts the list with no folder given. `"rom_files": {"NAME": "FIXTURE"}` puts other ROMs
from the fixtures' `roms/` in its folder too, each named NAME (the list
sorts by name), for a list with two versions of a game (GEN-20). `"archives": {"NAME.zip":
{"FILE": MB}}` makes zips there of the case's own ROM under other names, with that many MB
of zeros after it (GEN-31). The game list shows the app's version at the top
screen's bottom right, so these cases leave it out of the comparison:
`"golden_mask": [[700, 720, 1024, 768]]` (rects painted over in both
pictures before they're compared; any case can use it). A fifth item, a shot's name
(or a list of names), keeps a rect to those shots: `[40, 1440, 800, 1474, "system-language"]`
leaves out the Updates row's note ("This is v<version>...") in that shot only, so a version
change doesn't touch the case's other pictures (`aw-retroarch-settings`).

A case that draws the ROM's path on screen (Show ROM Path, GEN-21) runs in a folder whose
name is the same every run, `<temp>/gbads-regress-fixed/<case id>`, so the path, and where
its letters fall against a mask's edge, doesn't change between runs: any case with a
`show_rom_path` in its `config`, or `"fixed_dir": true` (one that switches it on in Settings:
`aw-rom-path-list`). The folder is emptied before the case and removed after the run.

A case with `"state_files": {"NAME": "FIXTURE"}` puts the fixture `states/FIXTURE` in the app's state
folder as NAME (`"text:..."` as the value writes that text instead): what an earlier play left
there, as the automatic state `CODE.auto.state` and its note `CODE.auto.state.colours` (GB-6's
resume logic), or a logo an earlier version extracted, `logos/CODE.png` (NAME can be in a folder, made
as needed: GEN-24's `bt-logo-u3ie-stale`). The app saves over a copy on leaving, never the fixture.

Logo cases also check the release's print (GEN-24, `src/logo_prints.h`): the harness's `logo` says
"logo print: like / unlike", and a release's own case (a plain CODE, not a mod's or another dump's)
fails while its print is out of step with the logo. After an intended change to a logo, approve the
golden with `--update`, then run `tools/make_logo_prints.py` and commit `src/logo_prints.h`.

A case with `"patch": "FILE"` puts the fixture `patches/FILE` (an IPS, UPS,
BPS or xdelta) beside its ROM, named as the ROM with the patch's extension, so the app
applies it as the game starts (GEN-9). `"patch_folder": [FILE, ...]` puts
fixtures in the game's own patches folder (`<work>/patches/<release name>`,
the release's No-Intro name as `profile_release_name` gives it), and
`"patch_list": [{"code", "name", "file", "crc32": [...]}, ...]` serves a stand-in for the patch collection (GEN-39) to the case from a local server, as `GBADS_PATCHES_URL`; every other case gets an address nothing answers, so none reaches GitHub. In it, `file` is a fixture under `patches/`, `as` the name it's served by (default: its own), `sha256` a wrong checksum for the list, `ratio` a widescreen patch's screen shape ("16:9", WS-6). `"patch_on": "FILE"` switches one on there (writing `<rom>.patches`; a list switches on several, in the order they're applied; `"patch_separate": false` turns the separate battery save and states switches off). Every
app case runs with its own `--patch_dir`.

A case with `"driver": true` (or every case, with `--driver`) also checks the second-screen
module alone against the app (discussion #75): the app runs with `GBADS_MODULE_TRACE`, which
writes every call it makes into the module (second.c's `second_trace_begin`: open, each frame's
`second_frame_start` / `second_run_frame` / `second_step`, state loads with the file loaded,
`second_new_subject`, `toggle_press`, close) and, at each screenshot, what the second screen
shows (`NAME.second`: `second_shown`'s kind, dim, and the picture) and the game's picture
(`NAME.game`); then `build/host/second-driver` (tools/second_driver.c, `make tools`) replays
that trace with only the module and the emulator core, no SDL and none of the app, and writes
the same. The check ("MODULE") passes when its trace and every picture are the app's, byte for
byte: a difference means the app changes the module's state outside its calls, which a libretro
core couldn't. Left out by design (the host's choices, not the module's): ROM patches (the
driver opens the plain ROM), the player's own or a scraped logo (the driver's is the extracted
one), Game Boy palettes and the restart prompt (it starts the game again in the same run).
Settings in a case's `env` (or the shell's) make the driver work as a libretro core
would: `GBADS_DRIVER_SAVE_MEM=1` gives the game its battery save in memory
(`emu_save_memory`, a core's `RETRO_MEMORY_SAVE_RAM`) instead of a file;
`GBADS_DRIVER_SERIALIZE=1` saves the game's state and loads it back in memory after every
frame (`emu_state_save_mem` / `emu_state_load_mem`, `retro_serialize` /
`retro_unserialize`), and `=2` also loads it again padded with zeros to the largest size
(`emu_state_max_size`, `second_state_max_size`: a frontend that sizes its buffer once) and
at the close checks that two states made a second apart without metadata
(`emu_state_save_mem_no_metadata`) are the same bytes; `GBADS_DRIVER_LOAD_MEM=1` loads the
trace's states in mGBA's format from their bytes (`emu_state_load_mem`, `retro_unserialize`;
RetroArch's from the file still); `GBADS_DRIVER_PENDING_CHECK=1` saves right after each load,
before the next frame puts the block back (as RetroArch's run-ahead and rewind can), and checks
that `second_state_save` gives the loaded block. The app ignores them, so the pictures must
still be the app's. `to-us-resume` (a battery save, no state) runs with `SAVE_MEM=1` and
`SERIALIZE=1`.

With the libretro core and its test host built (`scripts/build-libretro.sh host`:
`build/host/gba_ds_libretro.so` and `build/host/libretro-host`, or `--core-bin` and
`--host-bin`), a `"driver": true` case also checks the core ("CORE"): `libretro-host` plays
the app's trace through it as a frontend would (docs/LIBRETRO.md, "Building the core"), in the
case's folder, with `--option gbads_background_captures=disabled` (as `GBADS_SYNC=1`), and
the core's trace and every picture must be the app's, as second-driver's are. `--driver`
doesn't add it to other cases. A case's `"core"`: `false` leaves it out, for a case the core
can't play as the app does (the two-screen views and the toggle, which the core leaves off;
`LOAD:` lines, which the core makes as the quick bar's loads, with `second_new_subject`);
`"pictures"` compares the pictures but not the trace (the pause menu's restart, which the
core hasn't). Without the two files the check isn't made; the regression workflow builds both.
`make core-check` checks the core on its own, with no fixtures. Its tilt runs give the core a
frontend with motion sensors (`libretro-host --sensors X,Y,Z`: the accelerometer's X and Y in g,
the gyro's Z in radians a second) and look for the tilt ROM's square where a ball would roll
(`--expect-pixel`); any run with `--sensors` fails if the core leaves a sensor on when the game is
unloaded. `--motor` is a frontend with a motor: it counts the commands sent, and fails if the motor
is left running (try it with `tools/rumble_test.py`'s ROM or Drill Dozer, and `--option
gbads_rumble=enabled`).

## Writing a case

```json
{
 "id": "fe-us-hud",
 "rom": "AE7E",
 "state": "fire-emblem/us-hud.ss",
 "save": "AAME-100-percent.sav",
 "desc": "the unit, goal and terrain windows over the map",
 "rules": ["FE-1", "FE-2", "FE-3"],
 "input": [[150, "START"], [154, "-"]],
 "config": {"layout": "single"},
 "env": {"GBADS_TOGGLE_WAIT": "30"},
 "shots": {"start": 60, "page2": 420, "end": 720},
 "checks": [
  {"rule": "FE-2", "what": "the minimap at the bottom right",
   "type": "not_uniform", "shot": "start", "screen": "second",
   "rect": [800, 560, 990, 740], "color": "182438"}
 ]
}
```

- `env` (optional) sets environment variables for the run: `GBADS_TOGGLE_WAIT=N` makes a page turn by hand wait N frames behind the fade (GEN-14), the way a view that has to be captured will.
- `controls` (optional) is the button layout already picked for the ROM (`gba`, `snes`, `four` or `auto`). No case is
  asked for one (GEN-32: `GBADS_CONTROLS_ASK=0`) unless its `env` has `"GBADS_CONTROLS_ASK": "1"`.
- `rom` is the release's game code (`roms/<rom>.zip`); `state` is relative
  to the fixtures' `states/`; `save` (optional) is a battery save from
  `saves/`, put beside the ROM.
- `input` is `[frame, buttons]` pairs as in the app's input scripts (`A`,
  `B+UP`, `-` to release); `config` passes `--key=value` settings.
  `"LOAD:<game>/<state>.ss"` loads another state at that frame, with the
  second screen kept: the way to test a rule about keeping an earlier picture
  (show it from one state, then load the moment where it must stay). Unlike
  the quick bar's load it isn't a new subject (no `second_new_subject`): the
  map isn't asked for again at once, and the toggle's pages don't start again.
- `bios` (GEN-15): a fixture under `bios/` (the official GBA BIOS, `gba_bios.bin`, from the owner) put as `<asset_dir>/bios/gba_bios.bin`; the case's `config` `gba_bios: 1` switches it on. Its states are made with the harness (`HARNESS_BIOS=FILE harness ROM OUT SCRIPT`, which runs with that BIOS; Sonic Advance 2 waits inside the BIOS every frame, Advance Wars never does) and wrapped with `tools/retroarch_state.py wrap`: `sonic-advance-2/us-retroarch-bios-real.state` (real BIOS, inside it), `us-retroarch-hle-in-bios.state` (built-in BIOS, inside it).
- `cheat_files` (GEN-17): `{name there: fixture under cheats/}`, copied into `<asset_dir>/cheats/`. A `.cht` file is matched to its ROM by name, and a case's ROM is named by its code, so name it `BFZE (USA) (Code Breaker).cht` (the code, then the tags).
- `libretro_cheats` (GEN-17): a list of file names under the fixtures' `cheats/libretro/` (so GitHub fetches them); the case gets its own asset folder, and the repo's `cheats-index/gba.txt` and those files are served on 127.0.0.1 (`GBADS_CHEATS_INDEX_URL` / `GBADS_CHEATS_URL`) for the Cheats list's download; every other case gets an address nothing answers, so no case reaches GitHub or libretro.
- `retroarch` (GEN-13) runs the case with save states shared with a
  stand-in RetroArch (`--state_folder=retroarch`): `cfg` is its
  retroarch.cfg's text, where `{states}` is its state folder in the case's
  own folder (default: `savestate_directory = "{states}"`, so the states go
  in its `mGBA/` folder); `states` maps names in that folder
  (`"mGBA/AWRE.state3"`) to fixtures under `states/`, given times a minute
  apart from noon UTC on Jan 1, 2020 in the order listed (the last the
  newest, which the pause menu opens on; slot labels read "Jan 1, 2020"
  anywhere). The RetroArch-format fixtures (`advance-wars/us-retroarch-*.state`)
  were packed with BananaFront's own `statefile.c`, one around mGBA's
  libretro core's state, one around bytes that aren't mGBA's (another
  core's).
- `shots` names the screenshots and their frames. Every shot is compared
  with its golden unless the case lists `golden` (the shots to compare).
  `golden_tol` (per channel) and `golden_frac` (share of pixels) allow
  slack; the default is an exact match.
- `rules` lists the rules the case's goldens stand for; each check names
  the rule it checks. Coordinates are in a screen's own 1024x768 pixels;
  `screen` is `game` or `second` (the default).

A case's `"cfg"` (a list of lines) is written as its own `gba-ds.cfg` and read instead of the app folder's. Its `"previous_log"` (a list of lines) is the run before's log, as launch.sh
puts it aside (GEN-34).

Check types:

| type | passes when |
|---|---|
| `pixels` / `not_pixels` | at least `min` (default all) / none of `probes` (`[x, y, "RRGGBB"]`) match, within `tol` (default 12) |
| `uniform` / `not_uniform` | at least / under `frac` (default 0.99) of `rect` (`[x0, y0, x1, y1]`) is `color` |
| `same` / `differs` | rect `a` of one shot and rect `b` of another differ in at most / more than `frac` (default 1%) of their pixels |
| `log` / `no_log` | the app's log (`GBADS_DEBUG=1`) matches / doesn't match the regex `match` (e.g. `map updated`) |
| `file` / `no_file` | `path` in a `retroarch` case's state folder is there and starts with `starts` (its bytes as Latin-1: `"#RZIPv\u0001#"`, `"RASTATE\u0001"`, `"\u0089PNG"`) / isn't there |
| `report` | the last bug report the case made (GEN-34) has a file matching each regex of `has`, none matching `lacks`, no `secret` (a list of texts) in any of them, and `texts` (`{"name regex": "text regex"}`) match inside |
| `image_size` | the picture at `path` (a BMP or PNG, as `file`'s: `state/CODE.game.bmp` is the resume picture a case leaves behind) is `size` `[w, h]` |

Rule checks say *why* a picture is right and keep passing through
harmless changes elsewhere; goldens catch everything else. A case can
have both, either, or only goldens.

## Approving changes

When a change is meant to alter what a game shows:

1. Change the rule in `docs/games/<game>.md` (retire a rule rather than
   renumbering: write *retired* and why).
2. Change the profile.
3. Run the game's cases, open `build/regress/index.html`, and look at every
   differing picture.
4. Approve the new pictures: `tools/regress.py --update <cases>` (it needs
   case ids, a game or a glob; there is no update-everything). Commit the
   goldens in the fixtures repository and the rules/cases here, saying in
   both commit messages which rule changed.

A golden that changes without a rule changing is a regression until shown
otherwise.

## Playing a recorded run

A TAS (a tool-assisted speedrun, as on tasvideos.org) is a file of the buttons held on every frame
from power-on, so it plays a whole game as a player meets it: no states, every room entered from
the one before, deaths, cutscenes and briefings where they come. It's for looking for faults the cases don't look for;
what it finds becomes an ordinary case, from a state saved on the way. The movies aren't in the
repository (they're their authors'): ask for one, or have it attached.

Played frame by frame here, a movie made on another emulator (or an older mGBA) soon goes wrong: a
load takes a frame more or less. The game only knows the times it reads the buttons, so the movie is
played once on the core it was made on, which writes down each read (`run.ref`), and `movie-sync`
gives each read here the keys the same read got there, and compares the places the run goes through.

`tools/movie.py info RUN` says which core that is:

| The movie | Its core | Built by |
|---|---|---|
| `.bk2` from BizHawk 2.2.2 to 2.11.1, mGBA core | `movie-ref-VERSION` | `scripts/build-movie-ref.sh VERSION` |
| `.bk2` from BizHawk 1.11.6 or 1.11.7, 2.1 or 2.2, mGBA core | `movie-ref-VERSION` | `scripts/build-movie-ref.sh VERSION` |
| `.vbm` from VisualBoyAdvance-rr | `movie-ref-vba`; `movie-ref-vba8` when `info` says so | `scripts/build-movie-ref-vba.sh`, the same with `8` |
| `.bk2` from BizHawk's VBA-Next core (1.8.1 to 1.11) | `movie-ref-vbanext` | `scripts/build-movie-ref-other.sh vbanext` |
| `.bk2` from BizHawk 2's VBA-Next core | `movie-ref-vbanext2` | `scripts/build-movie-ref-other.sh vbanext2` |
| `.bk2` from BizHawk's Gambatte core (Game Boy and Game Boy Color; 2.4.1's, `GAMBATTE=VERSION` for another) | `movie-ref-gambatte` | `scripts/build-movie-ref-other.sh gambatte` |
| `.gbmv` from GBAHawk 2.1 | `movie-ref-gbahawk` | `scripts/build-movie-ref-other.sh gbahawk` |
| `.bk2` or `.bkm` from an older BizHawk | none yet | |

```sh
# a .bk2
tools/movie.py keys RUN.bk2 run.keys --after=20000         # and 20,000 frames with nothing held, for the ending
build/host/movie-ref-2.2.2 BIOS ROM.gba run.keys run.ref 0x03000054 0x03000055 0x03000C70
# a .vbm: the movie itself, whose header says how VBA was set
build/host/movie-ref-vba BIOS ROM.gba RUN.vbm run.ref --after=20000 0x03000054 0x03000055 0x03000C70
# then, for either
GBADS_RTC_FIXED=1262304000 build/host/movie-sync ROM.zip run.ref fitted.keys \
  --drop=269 --watch=0x03000054,0x03000055,0x03000C70
tools/movie.py app fitted.keys script.txt --shots 300      # for the app's --input-script, a picture every 5 s
tools/movie.py harness fitted.keys script.txt
```

- **A Game Boy movie** (Pokémon Trading Card Game's, for one) plays on `movie-ref-gambatte`, whose header says its options:

  ```sh
  tools/movie.py info RUN.bk2                                # GBACGB: true: --gba
  build/host/movie-ref-gambatte - ROM.gbc run.keys run.ref --gba --boot=187 --reader=0x04E4 --wait=0x3C99,0x41AA 0xD32F 0xCC0E
  build/host/movie-sync ROM.gbc run.ref fitted.keys --drop=187 --reader=0x04E4 --wait=0x3C99,0x41AA --watch=0xD32F,0xCC0E
  ```

  - `-` is instead of the Game Boy Color's boot ROM, which the fixtures don't have. `--boot=N` is then the movie's frame the
    game starts in: try 150 to 205, and the one the run gets furthest with is right (187 here, the next best stopped
    in the practice duel). The movie's CycleCount less the ticks it prints is then about N frames of 35,112.
  - `--wait`: waits that last as long as a tune does come out a frame longer or shorter here. Give both tools the
    return addresses of those loops' calls of the game's frame.
  - Some runs press LEFT with RIGHT: play them with `GBADS_OPPOSITES=1` (the app, the harness, `harvest.py`).
  - **Start the app with a blank save** of FF bytes (32,768 for this game) in its `--save_dir`, or the run slips.
  - There are no `--states` for a Game Boy movie.
  - `--trace=FILE` writes movie-sync's own lines as `run.ref` has them: put side by side, the first read whose bytes
    differ says where a run goes wrong.
- First look at `run.ref`: if the run doesn't get to its end there, the core isn't the movie's.
  **The version matters:** Zero Mission's movie, made on 2.2.2, goes wrong after 170,000 frames on 2.3's
  core, whose only difference there is a new cartridge's save (FF, where 2.2.2 had 00).
- The addresses are bytes that say where the run is (here Zero Mission's area, room and mode).
- `--drop`: the BIOS's intro, which BizHawk's movies have (about 270 frames) and GBA DS starts past. A `.vbm`
  has none unless `info` says UsesBiosFile and not SkipBios.
- A movie ends at its last press, often before the ending: `--after` plays on.
- Only the references need the GBA BIOS (the fixtures' `bios/gba_bios.bin`). Here the runs match as well on
  the built-in one (both games below), and a state from such a run loads in any case; one saved on the real
  BIOS mostly doesn't (the game waits inside it).
- **When the places don't come out the same**, look at the readers each tool lists as it ends (whose code reads
  the buttons, by its address, and how often). One that reads them about once a frame is the game's main loop.
  If another reads them too (Advance Wars 2's wait for the next frame, 311 million times), a slow pass split
  over two frames counts as two: give both tools the main loop's address, `--reader=0x08013542`.
- **When they still don't**, the game goes by something finer than its reads: WarioWare's random numbers (one
  microgame in a few hundred comes out different), Advance Wars 2's animations (VisualBoyAdvance is slower than a
  GBA). Then the reference writes the movie's own states as it goes, and movie-sync loads one only where this
  emulator has drifted from it (more than 64 bytes of EWRAM different at the same read):

  ```sh
  build/host/movie-ref-2.9.1 BIOS ROM.gba run.keys run.ref --states=600 0x03003848      # run.ref.states
  build/host/movie-sync ROM.zip run.ref fitted.keys --drop=269 --watch=0x03003848 --states=run.ref.states
  ```

  `fitted.keys.loads` says where (`fitted.keys.d/` has the states), and `movie.py app`, `movie.py harness` and
  `harvest.py` load them by themselves. Between two loads it's natural play as before. The places can then come
  out differently listed (a load changes the bytes at once); what counts is that the run reaches its end: look at
  the last pictures. A harvested case mustn't have a load inside it (harvest.py says so).
- **A game that always ends a frame inside the BIOS** (Super Mario Advance 4) gives `--states` nothing to save: by
  default a state is only taken with the game's own code running. `--bios-states` on the reference takes them
  anyway. They need the real BIOS from then on: `HARNESS_BIOS=.../gba_bios.bin` for movie-sync, `--bios` for
  `harvest.py`, `GBADS_BIOS` for the app. Its harvested cases may still load on the built-in one: try that first,
  and give the case `"bios"` only if it needs it. A `.vbm`'s `--bios-states` don't: VisualBoyAdvance's own BIOS waits
  as the built-in one does, and movie-sync puts the wait in its place (Sonic Advance 3: 405 states instead of 72, the
  whole run in step with 67 of them loaded).
- **BizHawk up to 2.2.2 starts a cartridge with a save of zeros**: give the app and the tools one
  (`head -c 131072 /dev/zero > zero.sav`), or the game starts by formatting it and the run drifts.
- `--shots=600` on any reference (but 2.2.2's and 2.3's) writes a picture every 600 frames, to see what the movie does there. **Look at
  these first**: a movie that goes wrong on its own core was made on another (River City Ransom EX's file says 2.8 and,
  as the original, 2.9: on 2.8 it reaches the ending, on 2.9.1 it's lost after 15 minutes;
  Crash Bandicoot: The Huge Adventure's says 1.11.7 and only plays right on 2.1's and 2.2's).
- A state from a run on the real BIOS is mostly saved inside it, and doesn't load without it. For a case or a device
  slot, `outside_bios` (`tools/scout/outside_bios.c`) runs it on to the game's own code, less than a hundred
  instructions on, and saves it there: that one loads on either BIOS (Dragon Ball Z: The Legacy of Goku).
- **A movie on another release of its game** (The Legacy of Goku's, from the USA, on Europe): give movie-sync the
  other release's ROM and a REF whose start is that release's own (Europe's language menu: a few hundred lines
  `1 000`, six of `1 001` for A, then the movie's lines that read the buttons). With the same language and code it
  went 11 of the 14 minutes, through 100 places in the same order, with no state loaded.
- **BizHawk's VBA-Next** was built once, in Nov 2014, with Microsoft's compiler, and its timing hangs on that: the
  source leaves open in which order a jump's three memory accesses are counted, and that compiler takes the last
  first. Built with another, the game runs slower and no run made on it plays: the build script writes the order out.
  BizHawk 2's was built again in June 2017, with GCC, which takes them in the other order: Banjo-Kazooie: Grunty's
  Revenge's run gets lost in the first world on the one and finishes the game on the other. Both want `--skip-bios` when
  the movie's `SyncSettings.json` has `"SkipBios":true`.
- **VisualBoyAdvance-rr has two GBA cores**, V7 (what most of its programs were built with) and V8. A movie says which by
  what it leaves out: V8 has no lag reduction and no setting for a new save, so neither is in the movie's header.
  Aria of Sorrow's Julius Mode (2014) is the first one made on V8 here.
- **A `.vbm` with a reset** (Mario vs. Donkey Kong) is played in parts as the next but one below: `--part=2` on the
  reference plays the first part unwritten, and `--save-out=FILE` writes the save the second starts with.
- **GBAHawk** counts every cycle: an hour of a run takes about as long here, so leave it going on its own. It stops a
  frame in the middle of an instruction; a state (`--states`, since Jan 1, 2027) is of the next one, a few cycles on. It
  says a read of the buttons is from two bytes further on than here (`0x08010372` for `--reader=0x08010370`).
- **A `.vbm` from an old VisualBoyAdvance-rr** (its bytes 8 to 11 are the date it was begun, in seconds since 1970) can
  start some frames off on the one built here. Golden Sun: The Lost Age's, from Oct 2008, plays from its own frame 49:
  found by leaving out one frame more at a time at its start and looking where each goes.
- **A game that moves things by the time that has passed** (Super Monkey Ball Jr.: about 25 pictures a second, the ball
  moved by the clock; Duke Nukem Advance) drifts whatever the reads say. With states from its own core a run can still be looked at to its
  end; without them it's good for its first minute.
- An input script's keys reach the game a frame later in the app than in the harness (movie.py allows for it), and
  two later where the frame buffer is always on (the pinball games, DK: King of Swing): `movie.py app --buffered`.
  Without it DK's run dies in a waterfall 12 minutes in, though every read was matched.
- **A movie that switches the console off and on** (Golden Sun: twice) is played in parts: `keys --part=1`, `--part=2`...,
  each on the reference with the same `--save=FILE`, which it starts with and leaves for the next. Keep a copy after
  each part: movie-sync, the app and `harvest.py` need the one the part starts with (cut to the size the game's own
  save has, 65,536 bytes there).
- **A `.bk2` that doesn't say which BizHawk** (Golden Sun's: a build of its own): play its first 10,000 frames on each
  reference with a few hundred bytes of IWRAM listed, group the ones that come out the same, then a longer stretch on
  one of each group with `--shots`. One goes on with the story; the others stand still.
- **A `.vbm` that starts from a battery save** (Harmony of Dissonance's Boss Rush) has it inside: `movie-ref-vba` starts
  with it, and `--save-out=FILE` writes it out (32 KB, or `--save-size=N`) for movie-sync, the app and `harvest.py`.
- **A run whose first buttons are lost** (Sonic Advance's Knuckles: a soft reset that only the game's second reader
  sees): leave `--reader` out on both sides, so a frame counts whoever reads. GBAHawk's list names a reader two bytes
  on; `--reader` takes the address as its own list has it.
- **A run that goes wrong on its own core** may want another dump of the game (Circle of the Moon in Japan: the
  Advance Collection's dump has its sound driver taken out).
- **Every read the same doesn't mean the run is right**: the keys always line up with the reads. Circle of the Moon had
  89,624 of 89,624 and the hero stuck in the second room. Look at the pictures; with states every 100 frames it plays.
- **A run with no file, only a video that shows BizHawk's button list** (TAStudio: a frame number and a column for each
  button; The Legacy of Goku II's) can be read off it, each row many times over. Check the reading by the pink rows, the
  frames where the game didn't read the buttons: on the right version's core they are its lag frames, every one. A row the
  reading misses shows up there as the first difference.
- Not played: a `.vbm` that starts from a state, and the gyro and tilt (buttons only).

**What to do with a matched movie** is in the fixtures repository's `movies/README.md`, with where it's
kept: look through it, then harvest a few cases from it with `tools/harvest.py` (a state a few seconds
before each moment, and the movie's own buttons from there). It's a step of a game's work whenever a
movie can be had. A whole run is never a regression case: it costs as much as a fifth of the suite.

Done so far:

| Game | Movie | Reads | Places the same |
|---|---|---|---|
| Metroid Fusion (USA) | Reseren's any%, TASVideos 7027, BizHawk 2.3.0 | 255,212 of 255,212 | 604 of 604 |
| Metroid: Zero Mission (USA) | Dragonfangs' 100%, TASVideos 6446, BizHawk 2.2.2 | 234,523 of 234,523 | 570 of 570 |
| Ninja Five-O (USA) | Memory's, TASVideos 6884, BizHawk 2.4.2 | 75,690 of 75,690 | 44 of 44 |
| Crash Bandicoot 2: N-Tranced (USA) | Gibran's 101%, TASVideos 7186, BizHawk 2.6.2 | 217,673 of 217,673 | 168 of 170 without states (it loses the last boss), all with them (62 loads of 160) |
| WarioWare, Inc. (USA) | Pellets and RetroEdit's, BizHawk 2.9.1 | 124,598 of 124,598 | to the credits with states (8 loads of 208) |
| Advance Wars 2 (USA) | fetofs's, a `.vbm` | 214,720 of 214,720 passes (`--reader=0x08013542`) | the whole campaign with states (143 loads of 886) |
| Super Mario Advance 2 (Japan) | IgorOliveira666's 96 exits, BizHawk 2.6.3 | 314,026 of 314,026 | 13 of 13 |
| Super Mario Advance 4 (Europe, Rev 1) | a run without whistles, BizHawk 2.2.2 | 261,197 of 261,197 | to THE END with states on the real BIOS (63 loads of 465) |
| Crash Bandicoot: The Huge Adventure (USA) | ThunderAxe31's, played on 2.2's core (its header says 1.11.7) | 120,814 of 120,814 | 66 of 66 |
| Sonic Advance 3 (USA) | Dashjump's 100%, a `.vbm`, with a save already begun | 241,695 of 241,695 passes (`--reader=0x080BC58E`) | every zone to the extra last fight, with states (`--bios-states`, 67 loads of 405) |
| Super Monkey Ball Jr. (USA) | Silverbawxer's Master, BizHawk 1.9.1's VBA-Next (give the reference `--skip-bios`: `info` doesn't show it); a Beginner run, a `.gbmv` | `--reader=0x08037A72` (GBAHawk's list has it as `0x08037A74`) | Master to its high scores with states (60 loads), to Floor 5 without; Beginner only Floor 1 |
| Super Mario Advance 3 (Japan) | tegron and walgrey's warp glitch run, BizHawk 2.11.1 | 118,929 of 118,929 | to THE END with states on the real BIOS (121 loads of 443) |
| Mario & Luigi: Superstar Saga (Europe) | Potato's glitchless run, in Spanish, 3 hours, BizHawk 2.9.1 | 649,278 of 649,278 | 1,018 of 1,018, to FIN, with states on the real BIOS (33 loads of 528) |
| Golden Sun (Japan) | fx and ruadath's, 2 h 50 min, in three parts, on BizHawk 2.4.2's core | 627,126 of 627,126 | to the credits with states on the real BIOS (180 loads of 509) |
| Castlevania: Harmony of Dissonance (USA) | hellagels's all furniture, best ending, a `.vbm` | 53,731 of 53,731 | 97 of 97, to THE END (A pressed through the closing scene; 8 loads of 92) |
| Castlevania: Aria of Sorrow (USA) | Kriole's 100% souls, a `.vbm` with its save | 93,095 of 93,095 | to The End with states (`--states=100 --bios-states`, 25 loads of 957; A pressed through the closing scene) |
| Castlevania: Circle of the Moon (Japan, the cartridge's dump) | klmz's all cards, a `.vbm` | 71,624 of 71,624 | to the credits and the password with states (`--states=100 --bios-states`, 184 loads of 718; A pressed through the closing scene) |
| Castlevania: Harmony of Dissonance (Europe) | Boss Rush with Juste, TASVideos 7264, a `.vbm` with its save | 20,570 of 20,570 | to Congratulations (1 load of 34) |
| Sonic Advance (USA) | mukki's Sonic, a `.vbm` (`--reader=0x0800123E`) | 62,629 of 62,629 passes | to the credits with states (`--bios-states`, 14 loads of 104) |
| Sonic Advance (USA) | GoddessMaria, Grincevent and VanillaCoke's Amy, a `.vbm` | 57,129 of 57,129 passes | to the last boss with states (15 loads of 95) |
| Sonic Advance (USA) | GoddessMaria's Tails (`.vbm`) and Knuckles (`.gbmv`, no `--reader`) | every read | each to Casino Paradise act 2 (their states don't load, or there are none); on their own cores to the last boss and the credits |
| Dragon Ball Z: Buu's Fury (USA) | Flint829's, TASVideos 6755, BizHawk 2.3.1, 1 h 57 min, in two parts (the second with the first's save, its first 8,192 bytes) | 381,143 of 381,143 | 874 of 874, to the credits, with no state loaded |
| Dragon Ball Z: The Legacy of Goku II (USA) | asdq's, 1 h 25 min, read off the button list in its video (the `.bk2` is made from that), on BizHawk 2.9.1's core | 286,865 of 286,865 | 528 of 528, to the title after the credits, with no state loaded |
| Mother 3 (Japan) | xxezrabxxx and RadixSmash's, BizHawk 2.8 | 1,002,135 of 1,002,135 | to the credits with states (608 loads) |
| The Minish Cap (Japan) | BizHawk 2.9.1 | 296,492 of 296,492 | 621 of 621 |
| WarioWare, Inc. (USA) | every microgame, BizHawk 2.2.2 | every read | 34 of 34, with states (31 loads of 2,024) |
| Dragon Ball: Advance Adventure (Japan) | WarHippy's any%, TASVideos 6786, BizHawk 2.4.2 | 135,816 of 135,816 (`--reader=0x0810BFB2`) | to the credits with states (42 loads of 65) |
| Mega Man Zero (USA, Europe) | computerbird and hellagels's, a `.vbm` | 68,690 of 68,690 | 19 of 19, to the last words before the credits |

The `.vbm` way was first tried on a made-up movie (219,165 frames of Zero Mission: every read the same, 238 of 239
places); Advance Wars 2's is the first real one, made on an older VisualBoyAdvance than the reference, which plays it
to the end.

## Recording a session

A dev build records every session: each button the game gets, from its start to its end, in
`recordings/GAME-DATE.gbrec` in the data folder (`src/record.h` has the format). Nothing has to be
switched on. An hour is roughly a megabyte, the folder is kept under 256 MB (the oldest go first), and a
session cut short (the battery, a crash) is whole up to its last ten seconds. `record_play = 0` in
gba-ds.cfg turns it off; releases never record, nor do the 3DS and the web player. A bug report's info
says which recording it's in and at which frame, so a report's ten seconds can be widened to the session.

It has what a TAS doesn't: dying, pausing, menus, loading states, wandering about. To play one again:

```sh
build/host/replay info FILE.gbrec                      # the game, the build, its states and notes
build/host/replay check ROM.zip FILE.gbrec             # all of it, against the checksums of the game's memory
build/host/replay state ROM.zip FILE.gbrec FRAME OUT.ss    # the game at any frame, for a case
build/host/replay app ROM.zip FILE.gbrec DIR --from=FRAME --to=FRAME --shots=300
```

`app` writes `script.txt` for `--input-script`, `game.sav` (the ROM's battery save, put beside a copy of
the ROM) and, unless it's from power-on, `start.ss` for `--load-state`. `check` first: if it isn't all the
same, what's looked at isn't what the player saw. `info` saying `bios: 1` means `HARNESS_BIOS=BIOS`, and
patches go beside the ROM as they were.

What isn't replayed: cheats (`info` says how many were on), and in the app (not in `check` and `state`) the
SNES layout's camera pans and the gyro and tilt. The second screen's own buttons (the toggle, the quick bar)
aren't recorded. With RetroArch's or another program's save changed under a running game, all bets are off.

Good moments become cases as a movie's do (the fixtures' `movies/README.md`).

## Rumble (issue #83)

`tools/rumble_test.py` builds a tiny test ROM that switches the cartridge's rumble pin on and
off, runs it headless at `rumble_strength` 100, 50 and 0, with Drill Dozer's game code (in
mGBA's database) and with Pokemon Pinball's (not in it), the pins written with `strh` and with
`strb` (the Pinball rumble patch's way), and checks the log's
"rumble: the game asked for rumble (..., motor X)" line: the motor is asked for the game's level
times the strength. It needs llvm-mc and llvm-objcopy and no fixtures. The motor itself (a
controller's, or the device's through SDL's haptics) can only be tried on a device: the log
says what was found at start ("rumble: haptic 0 (...): usable") and the first time a game
asks for rumble ("rumble: the game asked for rumble (..., motor X)").

Cartridge rumble for games mGBA doesn't know (emu.c `gpio_listen`, Nov 23, 2026): mGBA only
listens to the motor pin for the game codes in its database and drops 8-bit stores to the
cartridge, and the Pokemon Pinball rumble patch (`AGB-BPPE-USA_CartRumble_v1.1.ips`) keeps BPPE
and writes the pins with `strb`. The live game's stores to the three GPIO registers switch the
pin on at the first one (not for a cartridge with a sensor on that port: Boktai's light
sensor, a gyro or tilt) and pass a byte on as the 16-bit write a cartridge bus makes of it. The patch sets the
pins up once at boot and only uses them when the game's Game Boy Player flag
(`gGameBoyPlayerEnabled`, 0x02019C0C) is off; the game only rumbles with its own Rumble option
on (`gMain.saveData.rumbleEnabled`, 0x0200B201, in the battery save). Checked with the real
patched ROM (CRC32 4eff7204) from a cold boot with that option forced on (a Code Breaker cheat,
`3200B201 0001`): the log's rumble line at frame 1205; resuming that run's auto state rumbles
too; a state saved before the patch was on doesn't (no pin setup) until Restart Game.

Superstar Saga's rumble patch (`MARIOLUIGIU/P/J_CartRumble.ips`, Nov 24, 2026: "started rumbling during
the story intro but never stopped"). Its helpers (USA at 0x1E19A0) switch the motor on with control 1,
direction 8, data 8, and off with one write: direction 0, the data register left at 8, as a cartridge
whose motor has nothing driving it when the pin is an input. mGBA keeps the data bit as the output
level, so the motor stayed on. emu.c `gpio_settle` turns the motor off while pin 3 is not an output
(after every store the hook sees; the data bit comes back on with the direction). The game's rumble
state is the byte at 0x03000D28 (1 timed, 2 continuous), and it only starts the cartridge when
0x03000BD7 bit 0 is set (the game's own rumble setting, not found by the A-button run from a new game:
forced by `poke 0x3000bd7 1 1` each poll). Checked with the harness (`GBADS_HARNESS_RUMBLE=1`, `rumble`
prints the motor level) on the patched USA ROM (CRC32 e554f7e3), A pressed through the intro: in the
Cackletta scene the state is 2 and the level 1.00; back to state 0 it is 0.00 with the fix and stayed
1.00 without. `tools/rumble_test.py` has the stop-by-direction cases (its test ROM keeps its code clear
of 0xC0-0xCA: a branch at 0xC0 makes mGBA take it for a multiboot image, and the GPIO registers read
back pins).

Game Boy Player rumble (issue #85, Nov 30, 2026): Settings > Controls > Game Boy Player
(`game_boy_player`, off by default; `emu_gbp`). With it on, the game being played, and only it,
gets mGBA's `gba.forceGbp` at `emu_open` and at every `emu_reset` (the core reads it at reset), so
the game finds the Game Boy Player at its boot ("rumble: the game found a Game Boy Player (frame
N)" in the log: Pinball at frame 5). The hidden copies never get it: forcing it there changed
the extracted logos (74 of 123 ml-/sm4- cases, Nov 22). They load the game's states, which carry
mGBA's device list (`HW_GB_PLAYER`) and the game's own flag, so a copy taken from a game that
found it runs as it does, link transfers answered by mGBA's driver, without a motor. A state
keeps how the game was when it was saved: one saved without it needs Restart Game with the setting
on; one saved with it stays so with the setting off, until Restart Game. Found at boot, Mario &
Luigi and SMA4 change their palettes to their darker Game Boy Player ones (their title screens
differ in every pixel; the owner's decision: an opt-in setting that says so); Pinball's
picture is unchanged; all three show the Game Boy Player logo at their boot a little longer.
The motor commands (after the 12-word handshake: 0x22 start, 0x00 stop, 0x11 hard stop) are read
by emu.c `gbp_sio_start` (in place of mGBA's `_gbpSioStart` on the live core) into a motor of
their own, apart from the cartridge pin's integrator; `emu_rumble_level` gives the stronger, and a
game that sends nothing for 30 frames is taken as stopped. So a rumble patch on a game that also
finds the Game Boy Player can't have one route turn the other's motor off (Pinball's patch leaves
the pins alone then; others may not). Checked with the harness (`HARNESS_GBP=1
GBADS_HARNESS_RUMBLE=1`, `rumble`), cold boots of the USA ROMs: Pinball, the Rumble option forced
(`poke 0x0200B201 1 1`) and A / START pressed into a table: rumble 1.00 then 0.00 in turn, never
with the setting off (its flag `gGameBoyPlayerEnabled`, 0x02019C0C, is 1 only with it); Mario &
Luigi, its rumble setting forced (`poke 0x3000bd7 1 1`, bit 0; 0x03000BD4 = 2 when it found the
Game Boy Player), A pressed through the intro: 1.00 while 0x03000D28 is 2, back to 0.00 with it;
never with the setting off. SMA4 (flags at 0x03000030 / 0x03000034 = 1 when found) was not
steered into a level; on the device (owner, Nov 30) the unpatched Pinball and SMA4 rumble with it on. `RUMBLE_TEST_GBP=1 tools/rumble_test.py` runs
the cartridge cases with the setting on: the same results (the cartridge's route is untouched).

## Rules checked by hand

A rule the tests can't reach (a link cable, behaviour that never shows on
the screens) is marked in its game's file with *By hand:* and what to
check. `tools/regress.py --uncovered` lists them under "Checked by hand";
go through that list on the device before a release.

## Adding fixtures

New states come from the device or State Saver (named for what they show,
per game: `states/<game>/<region>-<what>.ss`). In State Saver, label a state
with the rule it's for (`AW-4: ...`) and say in the notes what it shows; a
session turns it into a case, checks the pictures, and moves the rule off the
game's *Not covered yet* list. A state saved by GBA DS on the device carries what the second screen showed (GEN-7); one saved on the logo, loaded as a case's second state (`LOAD:`), now puts the logo back where the game's screen can't be opened. To have a second state stand in for play going on ("the last picture stays"), use a copy without GBA DS's block: the harness's `load` then `save` writes one (`tmc-us-ezlo-talking`'s `us-ezlo-talking-plain.ss`). A state needs the matching
ROM in `roms/`: a clean dump, one that's in No-Intro's list (check its CRC32
against the game's Dumps row; a ROM that isn't there, such as one with a
colour or QoL patch, makes its cases fail). A new release's ROM goes in, then
`tools/make_dumps.py --dat DAT` marks it tested (docs/games/README.md,
"Releases and dumps"). Use the app's own save states or harness `save` states;
note that a state loads into a fresh run, so a rule about keeping
something from before (a last picture) needs a case that shows it first:
input that plays there, or a `LOAD:` of the state from an earlier one. For a release whose saves the game won't read (most European releases
won't read USA saves), make a state by playing in from a new game.

## Updates (Linux)

The updater (`src/update.c`) is tested against `tools/update_mock.py`, a
stand-in for GitHub's latest-release API serving a zip you give it:

1. Make a fake release zip laid out like the real one (`gba-ds/gba-ds`,
   `gba-ds/launch.sh`, `gba-ds/gba-ds.cfg`, `GBA DS.sh`, `images/`). A
   `gba-ds/gba-ds` that's a shell script writing a file shows the restart
   worked.
2. Copy `build/host/gba-ds` into an install folder like the device's
   (`ports/gba-ds/gba-ds`, with an old `launch.sh`, a `gba-ds.cfg` of your
   own and `ports/GBA DS.sh`).
3. `python3 tools/update_mock.py --zip release.zip [--slow] [--bad-digest]
   [--status 404]`, then run that copy headless with
   `--update-url=http://127.0.0.1:8098/repos/kyannon/gba-ds/releases/latest`
   (unset `https_proxy`). With no `states/update.cfg` the automatic check
   runs at once and the notice appears; `auto = 0` in it tests the Settings
   path (SELECT, DOWN to Updates, A, A to check).
4. Check: the new files are in place, `gba-ds.cfg` is yours, `GBA DS.sh` is
   the new one (an `images/` folder that wasn't there isn't created), the
   restart ran with the same arguments, and `states/update/` is empty.
   `--apk APP.apk` instead of `--zip` serves an Android release (the APK
   asset); docs/ANDROID.md, "Updates", says how the Android side was tested.
   `PATH=/nonexistent` tests the libcurl fallback (BananaOS); running a copy
   from elsewhere with `GBADS_HOME` set tests launch.sh's copied binary
   (both copies are replaced).
