"""Device test rounds: each time the owner (or a player) tried a game's build on a device and
reported back. tools/rule_risk.py counts them as testing effort: each round finds a share of the
faults play would find (rule_risk.py ROUND_SHARE), so a round with nothing wrong (a clean round)
makes the game's remaining faults fewer, and a round that found one brings that fault's fix in
fix_history.py.

Each entry: (date, what was tried, faults found). "Tested and working" from the owner, including
as something moves from test builds to a release, is a clean round (0). Games with no rounds
here go by their age alone (rule_risk.py TAU), as before Dec 7, 2026.
"""

ROUNDS = {
	"advance-wars-2": [
		("2026-12-25", "side build movie-finds (ea0ce0c0)", 0),  # "all tests pass on device"
		("2026-12-25", "side build logo-cleanup (cc5cd6de)", 0),  # the new logos: "these all look fine"
		("2026-12-25", "side build movie-finds (3a6fc6b5)", 0),  # "resized box looks good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 0),  # the stray pixels removed: not on the owner's list of faults
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"shining-soul": [
		("2027-01-01", "side build shining-soul-games 1 (c4d51195)", 0),  # no fault; asked for the Item page, no "No" faces, no empty box
		("2027-01-01", "side build shining-soul-games 2 (56dc238d)", 0),  # "all tests pass for both games"
	],
	"shining-soul-ii": [
		("2027-01-01", "side build shining-soul-games 1 (c4d51195)", 1),  # slot 3: the HUD on the top screen for a frame
		("2027-01-01", "side build shining-soul-games 2 (56dc238d)", 0),  # "all tests pass for both games"
	],
	"tony-hawks-pro-skater-3": [
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 0),
		("2026-12-26", "side build logo-outlines-redrawn-7 1 (ee4ba512)", 0),  # the redrawn logo: "all of these look good"
	],
	"super-mario-advance-3": [
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 0),
		("2026-12-28", "side build movie-finds-5 1 (ea1bce07)", 0),  # three recorded runs: "all tests pass"
	],
	"f-zero-climax": [
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 0),
	],
	"f-zero-gp-legend": [
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 0),
	],
	"f-zero-maximum-velocity": [
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 0),
	],
	"lady-sia": [
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 0),
		("2026-12-24", "side build intentional-second-screen batch 2 round 3 (891e3ef4)", 0),  # "other games are good"
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 1),  # the redrawn logo: "the pink outline reads very badly"
		("2026-12-26", "side build logo-outlines-redrawn-8 2 (ea7d639f)", 1),  # "the S in sia has a bit of extra dark-red"
		("2026-12-26", "side build logo-outlines-redrawn-8 3 (2fd574ef)", 0),  # "looks good. merge"
	],
	"gt-advance-3-pro-concept-racing": [
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 1),
		("2026-12-24", "side build intentional-second-screen batch 2 round 3 (891e3ef4)", 0),  # "other games are good"
		("2026-12-26", "side build logo-outlines-redrawn-5 1 (c3517bc5)", 1),  # silver left between the logo's e and G
		("2026-12-26", "side build logo-outlines-redrawn-5 2 (ee92441e)", 0),  # the redrawn logo: "merge"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"v-rally-3": [
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 2),
		("2026-12-24", "side build intentional-second-screen batch 2 round 3 (891e3ef4)", 0),  # "other games are good"
	],
	"hamtaro-ham-ham-games": [
		("2026-12-28", "side build hamtaro 1 (c4156a04)", 1),  # the medal table stayed lit as the game faded to black at a door
		("2026-12-28", "side build hamtaro 2 (ae807acd)", 0),  # "all tests pass on device"
		("2026-12-28", "side build hamtaro 3 (a94a6268)", 0),  # "merge these into `dev`"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"slime-morimori-dragon-quest": [
		("2026-12-08", "side build 2", 2),  # the logo after walking back a room, slow paused pages (d7a10be2)
		("2026-12-09", "side build 4 (52d33fb)", 0),  # "works great in testing"
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-11", "side build code-cleanup-10 (21cb8027)", 0),  # "all tests pass on device": code cleanup round 27
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "other logos in this set look good"
	],
	"the-sims-bustin-out": [
		("2026-12-21", "side build 7 (e1600e7d)", 0),  # "Sims and Pac-Man's fixes: fine"
		("2026-12-24", "side build 19 (0db02ce3), every release", 0),  # "clean runs on all regions"
		("2026-12-25", "side build logo-outlines-redrawn 1 (6ee64378)", 0),  # the redrawn logos: "sk8 and the sims look fine"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"mario-golf-advance": [
		("2026-12-05", "side build 1", 1),  # the strokes blinked (9167efed)
		("2026-12-05", "side build 2", 1),  # Select course taken for the HUD (00242f6a)
		("2026-12-06", "side build 3", 1),  # the player's own layout view (51ad2202); the mGBA state hang
		("2026-12-07", "side build 4", 1),  # Camera View's B Button prompt split (c73a70e8)
		("2026-12-07", "side build 5", 0),  # "all slots/cases are now working as expected"
		("2026-12-07", "side build 5, every release", 3),  # B's count, Impact Marker Mode, the fade (062ee98f)
		("2026-12-07", "side build 6, every release", 0),  # "all rules and checks pass on all regions"
		("2026-12-07", "side builds 7 and 8, every release", 0),  # "now working as intended for all test across all regions"
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-16", "side build code-cleanup-11 (2df943cb)", 0),  # "all checklist items pass on device": code cleanup round 28
		("2026-12-25", "side build dark-screens 1", 0),  # a change of look asked for
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
		("2026-12-25", "side build logo-outlines-redrawn-2 3 (e45e1d0d)", 0),  # the redrawn logo: "this set of logos is good now"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	# From the games' progress docs (recorded Dec 7, 2026, branch rule-risk-records)
	"mmbn6": [
		("2026-12-07", "side build 1, every release", 0),  # every state passes in all six releases
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-16", "side build code-cleanup-11 (2df943cb)", 0),  # "all checklist items pass on device": code cleanup round 28
		("2026-12-16", "final dev build v1.9.3 (e771c669)", 0),  # "all tests pass on device"
		("2026-12-21", "side build mmbn-chip-card 1 (d582488d)", 0),  # "descriptions look good"
		("2026-12-21", "side build mmbn-chip-card 2 (d88f5eb2)", 0),  # "all tests pass on device"
		("2026-12-21", "side build mmbn-chip-card 3 (040ac90a)", 0),  # "all tests pass on device"
		("2026-12-22", "side build mmbn-chip-card 4 (e2b7546a)", 0),  # "all tests pass again on device"
		("2026-12-23", "side build code-cleanup-16 (928d4757)", 0),  # "all tests pass on this device": code cleanup round 33
		("2026-12-23", "final dev build v1.9.6 (ddf8edc1)", 0),  # "all working"
		("2026-12-23", "side build mmbn-3ds-states 1 (81707fb6)", 0),  # "works on the DS Plus"
		("2026-12-24", "side build mmbn-3ds-states 6 (f286154f)", 0),  # "no changes/problems noticed on the DS Plus" (and working in Azahar; no console)
		("2026-12-25", "side build logo-hide-sprites (02c7e9f8)", 0),  # the logo whole: "otherwise a clean fix" (stray light pixels on outlines, there before: a pass of its own)
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"pac-man-collection": [
		("2026-12-21", "side build 6 (b107b51c)", 2),  # the logos made late, the banner's red (242f9d60)
		("2026-12-21", "side build 7 (e1600e7d)", 0),  # "Sims and Pac-Man's fixes: fine"
		("2026-12-22", "side build 10 (1a85bbe6)", 1),  # Arrangement's round 2 (3707cf03)
		("2026-12-22", "side build 12 (36368352)", 0),  # "looks good, ready for Pac-Mania"
		("2026-12-23", "side build 14 (f6b56a99)", 1),  # Pac-Mania's ghosts flickered (39c5231d)
		("2026-12-23", "side build 15 (51dd3633)", 0),  # "pac-mania runs well" (the lives moved over: an ask, not a fault)
		("2026-12-23", "side build 16 (d26297b0)", 1),  # the second life's icon cut at the seam (PMC-9's split; the view turned round, 79e3e6cf, the owner's design)
		("2026-12-23", "side build 17 (c6c6cb30)", 0),  # the score's place: the owner's choice, not a fault
		("2026-12-24", "side build 18 (782f9f16)", 1),  # the score on neither screen (fff68f52)
		("2026-12-24", "side build 19 (0db02ce3)", 0),  # "pac-mania seems to work great now" (bug report: the score caught)
		("2026-12-24", "side build 19 (0db02ce3), every release", 1),  # Japan's Pac-Mania without its view (97dea2c0); USA, Europe and both Virtual Console dumps clean
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"hamtaro-rainbow-rescue": [
		("2026-12-28", "side build hamtaro 1 (c4156a04)", 1),  # the logo stayed lit through the fades to white as the game starts
		("2026-12-28", "side build hamtaro 2 (ae807acd)", 0),  # "all tests pass on device"
		("2026-12-28", "side build hamtaro 3 (a94a6268)", 0),  # "merge these into `dev`"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"street-fighter-alpha-3": [
		("2026-12-08", "side build 1", 1),  # pieces of the fighters among the gauges (11a7c243); VERSUS cut (the owner's request, not a fault)
		("2026-12-08", "side builds 2 and 3, every release", 0),  # "all tests pass on device for this build" (c9920321)
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"; the logo's stray yellow is polish, not a fault (the owner)
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
	],
	"godzilla-domination": [
		("2026-12-05", "build 1", 0),  # "works cleanly"
		("2026-12-06", "build 2", 1),  # the tags stayed bright as the arena faded (61630a0c)
		("2026-12-07", "build 3", 0),  # done
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-11", "side build code-cleanup-10 (21cb8027)", 0),  # "all tests pass on device": code cleanup round 27
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-24", "side build session-recorder (0c9d215a), Story Mode to the fourth battle", 2),  # no battle seen in the cave and the desert; tags on a bonus stage's UFOs (b8538b3b)
		("2026-12-25", "side build movie-finds (ea0ce0c0)", 0),  # "all tests pass on device"
		("2026-12-25", "side build dark-screens 1", 0),  # a change of look asked for
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
		("2026-12-26", "side build logo-outlines-redrawn-7 1 (ee4ba512)", 0),  # the redrawn logo: "all of these look good"
	],
	"yoshi-topsy-turvy": [
		("2026-12-21", "side build 6 (b107b51c)", 0),  # tilting: the owner's choice of L and R, not a fault
		("2026-12-21", "side build 7 (e1600e7d)", 0),  # the second screen drawn from the game: the owner's design, not a fault
		("2026-12-22", "side build 8 (86ed13cb)", 1),  # "Give It a Try" through (97da3de7)
		("2026-12-22", "side build 11 (b2239025)", 1),  # an apple left (a4d1caf6); the rows under the bar filled: an ask
		("2026-12-23", "side build 14 (f6b56a99)", 1),  # the fill where the level has rows (072f2bcd)
		("2026-12-23", "side build 15 (51dd3633)", 3),  # the logo flash, the fill's flashing, the page turn (3f56b37e)
		("2026-12-23", "side build 16 (d26297b0)", 3),  # stage 2's apples, the page turn, the bar's flicker (92201d2c)
		("2026-12-23", "side build 17 (c6c6cb30)", 1),  # stray rows after a level (11f4e2da)
		("2026-12-24", "side build 18 (782f9f16)", 3),  # the fade, the black Yoshi, the bar's first frames (d03fd0db)
		("2026-12-24", "side build 19 (0db02ce3)", 0),  # "yoshi and tom and jerry are also now working"
		("2026-12-24", "side build 19 (0db02ce3), 1-3", 1),  # the snowball painted over by the fill (6df537db)
		("2026-12-31", "side build (a9224c20), the full screen patch v1.0", 0),  # "the test build works and the IPS is good enough for now"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
		("2026-12-31", "v2.0, world 2", 1),  # the gold bars' edges on the game screen (42d40187)
		("2027-01-01", "side build yoshi-hud-all-worlds (13d45f7b)", 0),  # "all looks good"
	],
	"custom-robo-gx": [
		("2026-12-05", "build 1", 0),  # the owner: every device test worked as described
		("2026-12-07", "build 2", 0),  # the owner: done (the work between was more cases, not fixes)
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-11", "side build code-cleanup-10 (21cb8027)", 0),  # "all tests pass on device": code cleanup round 27
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"mario-power-tennis": [
		("2026-12-03", "side build 1", 3),  # pause menu black, flicker on a long frame, the ball at the top (7626b01c)
		("2026-12-03", "side build 2", 1),  # Change Court taken for a score (ccc0336b)
		("2026-12-03", "side build 3", 0),  # the game is good
		("2026-12-11", "side build code-cleanup-10 (21cb8027)", 0),  # "all tests pass on device": code cleanup round 27
		("2026-12-11", "side build code-cleanup-10 (d02e5ef1)", 0),  # "tests pass on device": the band after a state load (MPT-4)
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-25", "side build logo-outlines-redrawn-2 3 (e45e1d0d)", 0),  # the redrawn logo, Japan's white edge kept: "this set of logos is good now"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"tom-and-jerry-in-infurnal-escape": [
		("2026-12-21", "side build 6 (b107b51c)", 1),  # the logo (8af78259)
		("2026-12-21", "side build 7 (e1600e7d)", 0),  # "Tom and Jerry's logo: fine"
		("2026-12-23", "side build 14 (f6b56a99)", 0),  # the head larger, all-levels states: asks, not faults
		("2026-12-23", "side build 15 (51dd3633)", 3),  # the Final Confrontation, castle 4's far right, the black head (e15a232f)
		("2026-12-23", "side build 16 (d26297b0)", 2),  # the HUD at a health pickup, the first level's far right (441b777a)
		("2026-12-23", "side build 17 (c6c6cb30)", 1),  # the glasses' burst (7e425a3d)
		("2026-12-24", "side build 18 (782f9f16)", 1),  # props twice on the map (23c1cda4)
		("2026-12-24", "side build 19 (0db02ce3)", 0),  # "yoshi and tom and jerry are also now working"
		("2026-12-24", "side build 19 (0db02ce3), castle 3 and a club", 2),  # the HUD flickering through cat rescues, a club on the wrong screen: TJ-6 retired (f638ca7d), no fix
		("2026-12-26", "side build logo-outlines-redrawn-5 1 (c3517bc5)", 1),  # the logo's outline rough
		("2026-12-26", "side build logo-outlines-redrawn-5 2 (ee92441e)", 0),  # the redrawn logo: "merge"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"hamtaro-ham-ham-heartbreak": [
		("2026-12-28", "side build hamtaro 2 (ae807acd)", 0),  # "all tests pass on device"
		("2026-12-28", "side build hamtaro 3 (a94a6268)", 0),  # "merge these into `dev`"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"harvest-moon-more-friends-of-mineral-town": [
		("2026-12-03", "side build 1", 0),  # "tests all pass on device"
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-25", "side build logo-hide-sprites (02c7e9f8)", 0),  # the logo whole: "otherwise a clean fix" (stray light pixels on outlines, there before: a pass of its own)
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 1),  # black dots in its letters
		("2026-12-26", "side build logo-stray-pixels 3 (4205dfd7)", 0),  # "all logos look good"
	],
	"nightmare-before-xmas": [
		("2026-12-03", "build 1", 0),  # the owner: every device test worked as described
		("2026-12-03", "build 2", 0),  # every test worked; the tunnel's logo agreed (the work between was more cases, not fixes)
		("2026-12-16", "side build code-cleanup-11 (2df943cb)", 0),  # "all checklist items pass on device": code cleanup round 28
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
	],
	"kirby-tilt-n-tumble": [
		("2026-12-21", "side build 6 (b107b51c)", 1),  # the logo's cloud (5692a079); a tap to jump: an ask
		("2026-12-21", "side build 7 (e1600e7d)", 1),  # a jump on lifting a finger (5a05278a)
		("2026-12-22", "side build 8 (86ed13cb)", 1),  # rolled with nothing touched (69155b6c)
		("2026-12-24", "side build 19 (0db02ce3)", 0),  # "kirby's working well"
		("2026-12-24", "side build 19 (0db02ce3), every release", 0),  # "clean runs on both regions"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"grand-theft-auto": [
		("2026-12-03", "side build", 0),  # "all working well on device"
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": the checklist's quick check of an older game
		("2026-12-11", "side build code-cleanup-10 (21cb8027)", 0),  # "all tests pass on device": code cleanup round 27
	],
	"007-everything-or-nothing": [
		("2026-12-03", "build 1", 3),  # the level pointer, screen 0x11, the hidden copy's START (6f84e216)
		("2026-12-03", "build 2", 1),  # the rope on both screens
		("2026-12-03", "build 3", 1),  # the rope again, fixed after this check (91f3b37b)
		("2026-12-03", "build 4", 0),  # passed every check
		("2026-12-16", "side build code-cleanup-11 (2df943cb)", 0),  # "all checklist items pass on device": code cleanup round 28
	],
	# The pinball pull requests #133-#141 (branch pinball-133-to-141)
	"pinball-tycoon": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"; the logo redrawn without the hand touch-up (a design change, not a fault)
		("2026-12-07", "side build pinball-133-to-141 2", 0),  # the logo without the hand touch-up: "logo looks good"
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
	],
	"pac-man-pinball-advance": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
	],
	"ottifanten-pinball": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
	],
	"hardcore-pinball": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
	],
	"pinball-challenge-deluxe": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
	],
	"the-pinball-of-the-dead": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-10", "side build flaky-pinball-cases (9d675421)", 0),  # "all tests pass on device": the live tables after the copies' tile queue fix
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
	],
	"madagascar": [
		("2026-12-08", "side build 1, every release", 0),  # "all checks pass on device for all regions"; the flags for Italy, the Netherlands and Spain asked then are an app-wide addition (GEN-27), not a fault of the game's
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-11", "side build code-cleanup-10 (21cb8027)", 0),  # "all tests pass on device": code cleanup round 27
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 0),  # a change asked for (GEN-30: the fade), not a fault
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 0),  # "looks good"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	# The v1.9 final dev build (69668266), Dec 8, 2026: the owner's "all tests pass on this build"
	"golden-sun": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-16", "side build code-cleanup-11 (2df943cb)", 0),  # "all checklist items pass on device": code cleanup round 28
		("2026-12-16", "final dev build v1.9.3 (e771c669)", 0),  # "all tests pass on device"
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-25", "side build logo-inner-black (95dec8b4)", 0),  # the logo's own black solid: "merge these"
		("2026-12-28", "side build movie-finds-5 1 (ea1bce07)", 0),  # three recorded runs: "all tests pass"
		("2026-12-28", "side build golden-sun-world-map 1 (78109018)", 0),  # the game's own map on the world map: "all tests pass"
	],
	"golden-sun-2": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-16", "side build code-cleanup-11 (2df943cb)", 0),  # "all checklist items pass on device": code cleanup round 28
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "keep the one in the build now, it looks good"
		("2026-12-28", "side build movie-finds-5 1 (ea1bce07)", 0),  # three recorded runs: "all tests pass"
		("2026-12-28", "side build golden-sun-world-map 1 (78109018)", 0),  # the game's own map on the world map: "all tests pass"
	],
	"metroid-fusion": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-24", "side build metroid-menu-logo (8943205a)", 0),  # "tests pass on device": the logo after a game over
		("2026-12-24", "side build fusion-briefing-status (40fbb55a)", 0),  # "checks pass on device": the briefing's Status, the endings
		("2026-12-25", "side build logo-cleanup (cc5cd6de)", 0),  # the new logos: "these all look fine"
	],
	"metroid-zero-mission": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-24", "side build metroid-menu-logo (8943205a)", 0),  # "tests pass on device": the logo after a game over
		("2026-12-24", "side build fusion-briefing-status (40fbb55a)", 0),  # "checks pass on device": the briefing's Status, the endings
		("2026-12-24", "side build zero-mission-harvest (8bc5aba6)", 0),  # "zero mission test passes on device"
	],
	"warioware-inc": [
		("2026-12-11", "side build warioware-inc (6fa38ab9) + 19 test states", 0),  # "all tests pass on device": every slot of the three releases on the RG DS Plus (BananaOS)
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-16", "final dev build v1.9.3 (e771c669)", 0),  # "all tests pass on device"
		("2026-12-25", "side build movie-finds (ea0ce0c0)", 0),  # "all tests pass on device"
		("2026-12-26", "side build movie-finds-2 (3fcf16d6)", 0),
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 0),  # the stray pixels removed: not on the owner's list of faults
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"warioware-twisted": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-25", "side build logo-outlines (c57c5acb)", 0),  # the outlined logo: "merge them"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"breath-of-fire": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
		("2026-12-25", "side build logo-cleanup (cc5cd6de)", 0),  # the new logos: "these all look fine"
		("2026-12-25", "side build logo-outlines-redrawn-4 1 (6e31dae4)", 0),  # the redrawn logo: "yes, merge into dev"
	],
	"breath-of-fire-ii": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": every slot of its baked test states on the RG DS Plus (BananaOS)
	],
	"pokemon-pinball": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": the checklist's quick check of an older game
		("2026-12-10", "side build flaky-pinball-cases (9d675421)", 0),  # "all tests pass on device": the live tables after the copies' tile queue fix
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-16", "final dev build v1.9.3 (e771c669)", 0),  # "all tests pass on device"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 1),  # the logo cut by hand: a notch at the top of the P (Europe)
		("2026-12-27", "side build logo-stray-pixels-2 3 (33663582)", 0),  # "merge into dev"
	],
	"sonic-pinball-party": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": the checklist's quick check of an older game
		("2026-12-10", "side build flaky-pinball-cases (9d675421)", 0),  # "all tests pass on device": the live tables after the copies' tile queue fix
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"advance-wars": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": the checklist's quick check of an older game
	],
	"mega-man-battle-network": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": the checklist's quick check of an older game
		("2026-12-21", "side build mmbn-chip-card 1 (d582488d)", 1),  # the chip's description cut at its right and bottom (MMBN-7)
		("2026-12-21", "side build mmbn-chip-card 2 (d88f5eb2)", 0),  # "descriptions look good"
		("2026-12-21", "side build mmbn-chip-card 3 (040ac90a)", 0),  # "all tests pass on device"
		("2026-12-22", "side build mmbn-chip-card 4 (e2b7546a)", 0),  # "all tests pass again on device"
		("2026-12-22", "side build v1.9.6-changelog-win-build (7734646c)", 0),  # "all looks good on device"
		("2026-12-23", "side build code-cleanup-16 (928d4757)", 0),  # "all tests pass on this device": code cleanup round 33
		("2026-12-23", "final dev build v1.9.6 (ddf8edc1)", 0),  # "all working"
		("2026-12-23", "side build mmbn-3ds-states 1 (81707fb6)", 0),  # "works on the DS Plus"
		("2026-12-24", "side build mmbn-3ds-states 6 (f286154f)", 0),  # "no changes/problems noticed on the DS Plus" (and working in Azahar; no console)
		("2026-12-25", "side build logo-cleanup (cc5cd6de)", 0),  # the new logos: "these all look fine"
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
		("2027-01-01", "side build movie-finds-10 1 (4bf5b424)", 0),  # "all fixes work on device"
	],
	"final-fantasy-iv-advance": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": the checklist's quick check of an older game
		("2026-12-25", "side build dark-screens 1", 0),  # a change of look asked for
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
	],
	"zelda-the-minish-cap": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": the checklist's quick check of an older game
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-26", "side build movie-finds-2 (3fcf16d6)", 0),
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"duel-masters-sempai-legends": [
		("2026-12-09", "side build 1 (8bff27a)", 1),  # duels showed the logo; the coin flip read as the list (51361374)
		("2026-12-09", "side build 2 (82a63a65)", 1),  # the opponent's turn should be the logo (f972d29c)
		("2026-12-10", "side build 3 (12327487)", 0),  # "all tests pass on device for this build"
		("2026-12-10", "side build 4 (46daa927)", 0),  # Map & Objective: "all tests pass on device for this build"
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-16", "side build code-cleanup-11 (2df943cb)", 0),  # "all checklist items pass on device": code cleanup round 28
	],
	"mario-kart-super-circuit": [
		("2026-12-08", "final dev build v1.9 (69668266)", 0),  # "all tests pass on this build": the checklist's quick check of an older game
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"max-payne": [
		("2026-12-08", "side build 1 (e4ac277)", 4),  # the logo's purple rim, the pause's logo, a frame of HUD as it ended, the doorway fade
		("2026-12-09", "side build 2 (bbd5b24)", 1),  # the bug report: the floor's guns and a body on the second screen
		("2026-12-10", "side build 3 (c31342f)", 1),  # the bug report: the health figure's hurt flash left on the game screen (Europe)
		("2026-12-10", "side build 4 (f1f48d8)", 0),  # every slot passed; played to level 3 with no faults (the owner)
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 0),  # a change asked for (GEN-30: the fade), not a fault
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 0),  # a change asked for (the doorways' fade), not a fault
		("2026-12-24", "side build intentional-second-screen 4 (1249c778)", 0),  # "max payne is good"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
		("2027-01-01", "side build movie-finds-9 1 (a508616f)", 0),  # a recorded run's faults (the red edge, the explosion): "all tests pass on device"
	],
	"duel-masters-shadow-of-the-code": [
		("2026-12-08", "side build 1 (56c366fd)", 2),  # the opponent's turn kept a card; B on a prize pack kept it (slot 5 was the test state, not a fault)
		("2026-12-09", "side build 2 (87e17217)", 1),  # the last shield gave the logo; the evolve choice reported, not reproduced
		("2026-12-10", "side build 3 (4b1f0fc7)", 1),  # slot 9 DOWN: Rikabu never came (captures called off); every other slot passed
		("2026-12-10", "side build 4 (b0df081f)", 0),  # every slot, the winning attack and the duel's end: as the rules say
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-16", "side build code-cleanup-11 (2df943cb)", 0),  # "all checklist items pass on device": code cleanup round 28
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 0),  # the stray pixels removed: not on the owner's list of faults
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"muppet-pinball-mayhem": [
		("2026-12-10", "side build flaky-pinball-cases (9d675421)", 0),  # "all tests pass on device": the live tables after the copies' tile queue fix
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-25", "side build logo-outlines-redrawn-2 1 (96412e79)", 1),  # the logo: its half-covered badge "still looks way too broken"
		("2026-12-25", "side build logo-outlines-redrawn-2 2 (4e00227c)", 1),  # the logo: PINBALL's P cut short above MAYHEM, its blue side thinning out
		("2026-12-25", "side build logo-outlines-redrawn-2 3 (e45e1d0d)", 0),  # the redrawn logo: "this set of logos is good now"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"sonic-advance-3": [
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-25", "side build dark-screens 1", 0),  # a change of look asked for
		("2026-12-25", "side build dark-screens 2", 1),  # black for good after a ring into a building
		("2026-12-25", "side build dark-screens 3", 0),  # "tests all pass on device"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
		("2026-12-26", "side build movie-finds-4 (4dbe4f88)", 0),  # a recorded run's fixes: "all pass all tests"
	],
	"pokemon-mystery-dungeon-red-rescue-team": [
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 1),
		("2026-12-24", "side build intentional-second-screen batch 2 round 3 (891e3ef4)", 0),  # "other games are good"
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "other logos in this set look good"
	],
	"kurukuru-kururin": [
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
	],
	"car-battler-joe": [
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 0),
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-25", "side build logo-outlines-redrawn-3 1 (8876d540)", 0),  # the redrawn logo: "these logos look good"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"mario-party-advance": [
		("2026-12-10", "final dev build v1.9.1 (523a750d)", 0),  # "all checklist tests pass on this build"
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
	],
	"gt-advance-championship-racing": [
		("2026-12-11", "side build racing-games (597d9d5f)", 0),  # "all tests pass on device": the seven racing games and the older HUD-split games
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "other logos in this set look good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"gt-advance-2-rally-racing": [
		("2026-12-11", "side build racing-games (597d9d5f)", 0),  # "all tests pass on device": the seven racing games and the older HUD-split games
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"konami-krazy-racers": [
		("2026-12-11", "side build racing-games (597d9d5f)", 0),  # "all tests pass on device": the seven racing games and the older HUD-split games
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-25", "side build logo-cleanup (cc5cd6de)", 0),  # the new logos: "these all look fine"
	],
	"banjo-pilot": [
		("2026-12-11", "side build racing-games (597d9d5f)", 0),  # "all tests pass on device": the seven racing games and the older HUD-split games
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
	],
	"cartoon-network-speedway": [
		("2026-12-11", "side build racing-games (597d9d5f)", 0),  # "all tests pass on device": the seven racing games and the older HUD-split games
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
	],
	"digimon-racing": [
		("2026-12-11", "side build racing-games (597d9d5f)", 0),  # "all tests pass on device": the seven racing games and the older HUD-split games
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
	],
	"nicktoons-racing": [
		("2026-12-11", "side build racing-games (597d9d5f)", 0),  # "all tests pass on device": the seven racing games and the older HUD-split games
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
	],
	"cruisn-velocity": [
		("2026-12-11", "side build code-cleanup-10 (21cb8027)", 0),  # "all tests pass on device": code cleanup round 27
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 0),
		("2026-12-24", "side build intentional-second-screen batch 2 round 3 (891e3ef4)", 1),  # the logo lit through the menus' striped wipe
		("2026-12-24", "side build intentional-second-screen batch 2 round 4 (d05ea78c)", 0),  # "both good"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"mario-pinball-land": [
		("2026-12-11", "side build code-cleanup-10 (21cb8027)", 0),  # "all tests pass on device": code cleanup round 27
		("2026-12-23", "side build intentional-second-screen (3db5af9d)", 1),  # rooms looking broken without their sprites
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 1),  # the cannon's view in grey
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 0),  # "looks good"
		("2026-12-26", "side build logo-outlines-redrawn-6 1 (841025a1)", 0),  # the redrawn logo: "other logos look good"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"super-mario-advance-2": [
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 1),  # a row of the status bar in a blocky fade (and the pieces' blocks: a change asked for)
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 2),  # a line at the top edge as the circle closes; the keyhole's shape missing, and biting the pieces
		("2026-12-24", "side build intentional-second-screen 4 (1249c778)", 0),  # a change asked for (the level list's fade), not a fault
		("2026-12-24", "side build intentional-second-screen 5 (7c4e470a)", 0),  # "now works well"
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build movie-finds-2 (3fcf16d6)", 1),
		("2026-12-26", "side build movie-finds-2 (41f60c4f)", 0),  # "all slots pass"
		("2026-12-31", "3DS build 2cb432c3, in Azahar", 1),  # black second screen in levels as the second game of a session (shared code: the menus' pictures held the 3DS's memory, HW-18)
		("2026-12-31", "3DS build 3ds-picture-memory (08c4b183), in Azahar", 0),  # "yep, works"
	],
	"crash-nitro-kart": [
		("2026-12-12", "final dev build v1.9.2 (028e89b7)", 0),  # "all tests pass on device"
		("2026-12-25", "side build dark-screens 1", 1),  # two rows of the hub's trophies and keys left on the game screen
		("2026-12-25", "side build dark-screens 2", 1),  # a place name's last letter on the second screen
		("2026-12-25", "side build dark-screens 3", 0),  # "tests all pass on device"
		("2026-12-25", "side build logo-outlines-redrawn-3 1 (8876d540)", 0),  # the redrawn logo: "these logos look good"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"dragon-ball-advanced-adventure": [
		("2026-12-15", "side build 1 (776ebca2)", 0),  # "rules work on device"; then a layout change asked for (side build 2)
		("2026-12-16", "side build 3 (d5f3c220)", 1),  # HITS and GO! cut and moved by the boss bar's box (ac9c9c6c)
		("2026-12-16", "side build 4 (d3d6c17d)", 0),  # "all tests pass on device"; then the fights' HUD asked for (DBA-13)
		("2026-12-16", "side build 5 (207be05a)", 1),  # slot 6 loaded from slot 7 kept the fight's HUD (b469ffcf)
		("2026-12-16", "side build 6 (29baa43f)", 0),  # "story mode and one-on-one tested and working on all regions"
		("2026-12-16", "final dev build v1.9.3 (e771c669)", 0),  # "all tests pass on device"
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-24", "side build second-screen-map-fades 1 (8c4a0fe6)", 0),  # the fades on both screens (DBA-14): "all other tests pass on device"; then the arena behind the fights asked for (DBA-13)
		("2026-12-24", "side build second-screen-map-fades, the last (9837fa39)", 0),  # the fights' final layout (DBA-13): "it's good"
		("2026-12-25", "side build dragon-ball-recorded-run (66368cbf)", 0),  # the five faults of the recorded run: "all tests pass on device"
		("2026-12-25", "side build dragon-ball-dialogue (834c0d4b)", 0),  # the talk on the beach whole: "works on device"
	],
	"lord-of-the-rings-the-return-of-the-king": [
		("2026-12-15", "side build lord-of-the-rings-the-return-of-the-king 1 (4e04841f)", 1),  # "current rules are working"; a conversation showed the logo (LOTR-8)
		("2026-12-15", "side build lord-of-the-rings-the-return-of-the-king 2 (b02b1377)", 1),  # a pickup didn't always show (LOTR-10, not reproduced); the forge asked for (LOTR-11)
		("2026-12-16", "side build lord-of-the-rings-the-return-of-the-king 3 (2eff2558)", 2),  # bug report: no captures where the mode reads 12; stats with points never still
		("2026-12-16", "side build lord-of-the-rings-the-return-of-the-king 4 (ecdc0f7c)", 0),  # "all tests are now passing on device"
		("2026-12-16", "final dev build v1.9.3 (e771c669)", 0),  # "all tests pass on device"
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
	],
	"racing-gears-advance": [
		("2026-12-15", "side build 1 (8ea5a211), both releases", 0),  # "all tests pass on device"
		("2026-12-16", "final dev build v1.9.3 (e771c669)", 0),  # "all tests pass on device"
		("2026-12-17", "side build 2 (972ba9e3), USA", 0),  # the weapon's icon (RGA-4): "works"
		("2026-12-18", "final dev build v1.9.4 (45522094)", 0),  # "all tests pass on device"
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 1),
		("2026-12-24", "side build intentional-second-screen batch 2 round 3 (891e3ef4)", 0),  # "other games are good"
		("2026-12-25", "side build logo-outlines-redrawn-2 3 (e45e1d0d)", 0),  # the redrawn logo: "this set of logos is good now"
	],
	"tom-clancys-rainbow-six-rogue-spear": [
		("2026-12-15", "side build 1 (06607175), both releases", 0),  # "all tests pass on device"
		("2026-12-16", "final dev build v1.9.3 (e771c669)", 0),  # "all tests pass on device"
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "other logos in this set look good"
	],
	"lord-of-the-rings-the-two-towers": [
		("2026-12-16", "side build lord-of-the-rings-the-two-towers 1 (a79000fa)", 1),  # bug report: the logo for good in Caradhras' second stretch (TT-5)
		("2026-12-16", "side build lord-of-the-rings-the-two-towers 2 (6e857146)", 1),  # "all current rules work"; bug report: shrines showed the logo (TT-11 asked for)
		("2026-12-16", "side build lord-of-the-rings-the-two-towers 3 (4ecc528d)", 0),  # "all tests work on device"
		("2026-12-16", "final dev build v1.9.3 (e771c669)", 0),  # "all tests pass on device"
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
	],
	"duel-masters-kaijudo-showdown": [
		("2026-12-16", "side build code-cleanup-11 (2df943cb)", 0),  # "all checklist items pass on device": code cleanup round 28
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "other logos in this set look good"
	],
	"mega-man-battle-network-4": [
		("2026-12-16", "side build code-cleanup-11 (2df943cb)", 0),  # "all checklist items pass on device": code cleanup round 28
		("2026-12-21", "side build mmbn-chip-card 1 (d582488d)", 1),  # some descriptions a blue horizontal line (MMBN4-7, two bug reports)
		("2026-12-21", "side build mmbn-chip-card 2 (d88f5eb2)", 0),  # "all tests pass on device"
		("2026-12-21", "side build mmbn-chip-card 3 (040ac90a)", 0),  # "all tests pass on device"
		("2026-12-22", "side build mmbn-chip-card 4 (e2b7546a)", 0),  # "all tests pass again on device"
		("2026-12-23", "side build code-cleanup-16 (928d4757)", 0),  # "all tests pass on this device": code cleanup round 33
		("2026-12-23", "final dev build v1.9.6 (ddf8edc1)", 0),  # "all working"
		("2026-12-23", "side build mmbn-3ds-states 1 (81707fb6)", 0),  # "works on the DS Plus"
		("2026-12-24", "side build mmbn-3ds-states 6 (f286154f)", 0),  # "no changes/problems noticed on the DS Plus" (and working in Azahar; no console)
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build logo-outlines-redrawn-6 1 (841025a1)", 1),  # Japan's logo: dark specks along the emblem, the small title unreadable
		("2026-12-26", "side build logo-outlines-redrawn-6 2 (1d2d1e76)", 0),  # the redrawn logo: "looks good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"toca-world-touring-cars": [
		("2026-12-16", "side build racing-batch-dec16 (7fa3d3dd)", 2),  # the floodlights by the track on the second screen (TOCA-2); the rev dial's needle left on the game screen (a known issue for now)
		("2026-12-16", "side build racing-batch-dec16 2 (3901ec07)", 1),  # the rev needle still on the game screen (asked for, TOCA-2); everything else passed
		("2026-12-18", "final dev build v1.9.4 (45522094)", 0),  # "all tests pass on device"
	],
	"sega-rally-championship": [
		("2026-12-16", "side build racing-batch-dec16 (7fa3d3dd)", 0),  # no fault: the owner asked for the rev dial alone in the bottom-right corner, the gear and speed back bottom-left (SR-4)
		("2026-12-16", "side build racing-batch-dec16 2 (3901ec07)", 1),  # flakes in the HUD's corners on the second screen (SR-3)
		("2026-12-18", "final dev build v1.9.4 (45522094)", 0),  # "all tests pass on device"
		("2026-12-26", "side build logo-outlines-redrawn-5 1 (c3517bc5)", 0),  # the redrawn logo: "otherwise these all look good"
	],
	"moto-racer-advance": [
		("2026-12-16", "side build racing-batch-dec16 1 (7fa3d3dd)", 1),  # garbage in the game screen's first row in a race (MRA-3)
		("2026-12-16", "side build racing-batch-dec16 2 (3901ec07)", 0),  # "pass all checks on device"
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-18", "final dev build v1.9.4 (45522094)", 0),  # "all tests pass on device"
		("2026-12-25", "side build logo-outlines-redrawn-3 1 (8876d540)", 0),  # the redrawn logo: "these logos look good"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"smugglers-run": [
		("2026-12-16", "side build racing-batch-dec16 2 (3901ec07)", 0),  # "pass all checks on device"
		("2026-12-18", "final dev build v1.9.4 (45522094)", 0),  # "all tests pass on device"
	],
	"top-gear-rally": [
		("2026-12-16", "side build racing-batch-dec16 1 (7fa3d3dd)", 3),  # the logo's purple fringe (TGR-1); Arcade's timer label and checkpoint flag on the game screen, its scenery black (TGR-4)
		("2026-12-16", "side build racing-batch-dec16 2 (3901ec07)", 0),  # "pass all checks on device"
		("2026-12-18", "final dev build v1.9.4 (45522094)", 0),  # "all tests pass on device"
		("2026-12-25", "side build logo-outlines (c57c5acb)", 0),  # the outlined logo: "merge them"
		("2026-12-29", "side build issue-173 1 (cb553fab)", 0),  # "looks good otherwise": stray pixels in slot 7 were a rival's car stuck by the test state itself, not the build
		("2026-12-29", "side build issue-173 2 (51e9684d)", 0),  # the 2nd-place states made again: "all looks good now"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"mario-and-luigi-superstar-saga": [
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-25", "side build dark-screens 1", 1),  # odd going into a battle
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
		("2026-12-28", "side build movie-finds-5 1 (ea1bce07)", 0),  # three recorded runs: "all tests pass"
	],
	"banjo-kazooie-gruntys-revenge": [
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-24", "side build intentional-second-screen, batch 2 (20233b53)", 0),
		("2026-12-24", "side build intentional-second-screen batch 2 round 3 (891e3ef4)", 0),  # (a change asked for: the name to the top, BK-6)
		("2026-12-24", "side build intentional-second-screen batch 2 round 4 (d05ea78c)", 0),  # "both good"
		("2026-12-25", "side build logo-outlines-redrawn-4 1 (6e31dae4)", 0),  # the redrawn logo: "yes, merge into dev"
		("2027-01-01", "side build movie-finds-10 1 (4bf5b424)", 0),  # "all fixes work on device"
	],
	"eragon": [
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-25", "side build dark-screens 1", 1),  # an attack's sequence over the health bars for a frame as it ended
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "other logos in this set look good"
	],
	"mother-3": [
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-26", "side build movie-finds-2 (3fcf16d6)", 0),
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "other logos in this set look good"
		("2026-12-26", "side build mother-3-long-scenes (b8669307)", 0),  # "mother 3 tests all pass on device"
	],
	"mother-1-2": [
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-25", "side build logo-outlines (c57c5acb)", 0),  # the outlined logo: "merge them"
	],
	"tactics-ogre": [
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-25", "side build dark-screens 1", 0),  # a change of look asked for
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
	],
	"summon-night-swordcraft-story-2": [
		("2026-12-17", "side build code-cleanup-12 (460fbd3b)", 0),  # "all tests pass on device": code cleanup round 29
	],
	"final-fantasy-tactics-advance": [
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-20", "side build issue-169 (da00c8ec)", 0),  # "checks all pass on device": Japan's roaming clan battle, deployment, Cyril's Pub, Shop and Monster Bank
		("2026-12-20", "side build issue-169 (212d79f9), every release", 0),  # "passes on device": the USA's and Europe's encounter scene, Sprohm's Shop and Prison
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"fire-emblem": [
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-25", "side build logo-hide-sprites (02c7e9f8)", 0),  # the logo whole: "otherwise a clean fix" (stray light pixels on outlines, there before: a pass of its own)
		("2026-12-26", "side build logo-outlines-redrawn-5 1 (c3517bc5)", 0),  # the redrawn logo: "otherwise these all look good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 0),  # the stray pixels removed: not on the owner's list of faults
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"fire-emblem-sacred-stones": [
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
	],
	"fire-emblem-fuuin-no-tsurugi": [
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-26", "side build logo-outlines-redrawn-5 1 (c3517bc5)", 0),  # the redrawn logo: "otherwise these all look good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 0),  # the stray pixels removed: not on the owner's list of faults
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"harvest-moon-friends-of-mineral-town": [
		("2026-12-18", "side build code-cleanup-13 (40dfd1d6)", 0),  # "all tests pass": code cleanup round 30
		("2026-12-25", "side build logo-hide-sprites (02c7e9f8)", 0),  # the logo whole: "otherwise a clean fix" (stray light pixels on outlines, there before: a pass of its own)
	],
	"yu-gi-oh-gx-duel-academy": [
		("2026-12-19", "side build yugioh-tales-monkey 4", 2),  # the PDA's Edit Deck showed nothing (GXDA-2); the island: the Status wanted (GXDA-9)
		("2026-12-20", "side build yugioh-tales-monkey 6", 1),  # back from the PDA to the map: the logo (GXDA-9)
		("2026-12-20", "side build yugioh-tales-monkey 7 (63391c5c)", 0),  # the owner: "GX checks all pass on device"
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
		("2026-12-24", "side build issue-170 (92a90bcf)", 0),  # the owner: "works on device": Deck Edit after cards are moved (issue #170)
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"yu-gi-oh-the-sacred-cards": [
		("2026-12-19", "side build yugioh-tales-monkey 1 (d5bd721c)", 1),  # the logo a box of the title picture (YSC-4); duels not reached yet
		("2026-12-19", "side build yugioh-tales-monkey 4", 2),  # walking about and duels: the logo (YSC-7, YSC-9)
		("2026-12-20", "side build yugioh-tales-monkey 6", 0),  # the owner: ready for dev, Japan's Duel Monsters 7 included
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
		("2026-12-25", "side build logo-outlines-redrawn-4 1 (6e31dae4)", 0),  # the redrawn logo: "yes, merge into dev"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"demikids": [
		("2026-12-18", "final dev build v1.9.4 (45522094)", 0),  # "all tests pass on device"
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
		("2026-12-25", "side build logo-outlines-redrawn-3 1 (8876d540)", 0),  # the redrawn logo: "these logos look good"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"goodboy-galaxy": [
		("2026-12-18", "final dev build v1.9.4 (45522094)", 0),  # "all tests pass on device"
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"jet-grind-radio": [
		("2026-12-18", "final dev build v1.9.4 (45522094)", 0),  # "all tests pass on device"
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
		("2026-12-25", "side build dark-screens 1", 1),  # the pause's change of pictures choppy
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
		("2026-12-26", "side build logo-outlines-redrawn-7 1 (ee4ba512)", 0),  # the redrawn logo: "all of these look good"
	],
	"medabots": [
		("2026-12-18", "final dev build v1.9.4 (45522094)", 0),  # "all tests pass on device"
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
		("2026-12-26", "side build logo-outlines-redrawn-6 1 (841025a1)", 0),  # the redrawn logo: "other logos look good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"spyro-season-of-ice": [
		("2026-12-18", "side build crash-spyro 7 (14ce20ae)", 0),  # the place's map "works well"; the marker (his walking sprite's head) looked odd: the lives counter's head instead, an owner's change of look (not a fault, so no fix_history entry)
		("2026-12-18", "side build crash-spyro 8 (ff90271f)", 1),  # bug report: a Sparx level showed no map (SOI-11)
		("2026-12-18", "side build crash-spyro 9 (58ec09c5)", 1),  # bug report: a key picked up in a Sparx level dropped the map for a second or two (SOI-11); "otherwise all states seem to work well"
		("2026-12-18", "side build crash-spyro 10 (bead8c43)", 0),  # "everything working on device now"
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
		("2027-01-01", "side build movie-finds-10 1 (4bf5b424)", 0),  # "all fixes work on device"
	],
	"tales-of-phantasia": [
		("2026-12-19", "side build yugioh-tales-monkey 1 (d5bd721c)", 1),  # the menu closing faded the second screen (TOP-3); the world map and a battle's slowness were a wish and the game's own pace
		("2026-12-19", "side build yugioh-tales-monkey 2 (fbaba6ec)", 0),  # no fault; the owner's wish: the little map off the game screen too (TOP-8)
		("2026-12-19", "side build yugioh-tales-monkey 8 (264d426d)", 0),  # no fault; the owner's wishes: the map's mark and zoom outline off the game screen too, the party boxes full width (TOP-8, TOP-1)
		("2026-12-19", "side build yugioh-tales-monkey 9 (ff263d69)", 3),  # USA all pass but the menu's Title page (TOP-2); Europe and Japan: no map (TOP-7), Japan's name entry taken (TOP-2)
		("2026-12-19", "side build yugioh-tales-monkey 10 (36c28a4a)", 0),  # "passes on all regions"
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"super-monkey-ball-jr": [
		("2026-12-19", "side build yugioh-tales-monkey 1 (d5bd721c)", 0),  # no fault; the owner's wishes after trying it: the preview dimmed, the top HUD on the second screen (SMBJ-7)
		("2026-12-19", "side build yugioh-tales-monkey 2 (fbaba6ec)", 1),  # bug report: Floor 3 kept Floor 2's preview (SMBJ-1); FLOOR n off the game screen asked for (SMBJ-8)
		("2026-12-19", "side build yugioh-tales-monkey 3 (95fbeef6)", 1),  # Floor 2 to 3 and on kept the last floor's preview (SMBJ-1)
		("2026-12-19", "side build yugioh-tales-monkey 4 (3c3fca59)", 1),  # normal floors work; a Bonus floor broke the HUD split (SMBJ-7)
		("2026-12-19", "side build yugioh-tales-monkey 6 (8b2937e6)", 1),  # Floors 1-5 and the Bonus as wanted; Floor 6's preview taken again every second (SMBJ-1)
		("2026-12-19", "side build yugioh-tales-monkey 7 (a9ce87aa)", 2),  # a whole Beginner playthrough with the extras works; the preview lost mid-floor after a rewind, kept on the ending (SMBJ-3)
		("2026-12-19", "side build yugioh-tales-monkey 8 (264d426d)", 0),  # "ready to merge into dev"
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build movie-finds-4 (4dbe4f88)", 0),  # a recorded run's fixes: "all pass all tests"
		("2026-12-27", "side build movie-finds-4 3 (2cd956e5)", 0),  # the skipped preview: "all tests pass on device"
	],
	"gunstar-super-heroes": [
		("2026-12-17", "side build new-games-batch", 2),  # HUD back on the game screen after the first area; garbage in the HUD's old rows (GSH-2)
		("2026-12-18", "side build gunstar-super-heroes", 2),  # garbage and flicker in the HUD's rows; the banner in conversations taken for the HUD (GSH-2)
		("2026-12-18", "side build gunstar-super-heroes (bar)", 2),  # a hall taken for a conversation; one HUD row under the bar, the logo between areas (GSH-2, GSH-4)
		("2026-12-18", "side build gunstar-super-heroes (1820f701)", 1),  # the bar over a conversation's text (GSH-2)
		("2026-12-19", "side build gunstar-super-heroes (1820f701)", 2),  # the opening taken for a stage (GSH-4); a boss's explosions in the HUD (GSH-2)
		("2026-12-19", "side build gunstar-super-heroes (3ae035ab)", 0),  # "everything passes on device"
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
		("2026-12-25", "side build dark-screens 1", 1),  # two fades after a pause
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "other logos in this set look good"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"spyro-2-season-of-flame": [
		("2026-12-17", "side build crash-spyro 1 (a872b47b)", 1),  # the batch build: the gem counter flickered at the top left as gems were picked up (S2-4)
		("2026-12-19", "side build crash-spyro 11 (842d726a)", 1),  # bug report: no map in an area whose scene byte is 1 (S2-6)
		("2026-12-19", "side build crash-spyro 12 (266b48e3)", 1),  # bug report: after entering a new area, the map was only the screen Spyro arrived on (S2-6)
		("2026-12-19", "side build crash-spyro 14 (7e4c1ae7)", 0),  # "flame passes on device": maps across levels, the logo through a portal (S2-9)
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
	],
	"spyro-attack-of-the-rhynocs": [
		("2026-12-17", "side build crash-spyro 1 (a872b47b)", 1),  # the batch build: the breath off the second screen and on the game screen as SELECT changes it (AR-4, AR-5)
		("2026-12-19", "side build crash-spyro 12 (266b48e3)", 1),  # bug report: after a place change, the map was only the screen Spyro arrived on (AR-6; the shared copy's ROM patch, 65f80fa0)
		("2026-12-19", "side build crash-spyro 14 (7e4c1ae7)", 0),  # "transitions are fine": maps across places; then the marker changed at the owner's request (AR-7)
		("2026-12-19", "side build crash-spyro 15 (c8fdc5c6)", 1),  # USA fully working; Europe: SELECT didn't change the marker (its lightning is 3, not 4: AR-7)
		("2026-12-19", "side build crash-spyro 16 (ac38cfa4)", 0),  # "working fully on USA and EUR": maps, the breath markers, the logo
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"crash-bandicoot-2-n-tranced": [
		("2026-12-17", "side build crash-spyro 1 (a872b47b)", 1),  # the batch build: RESTART TRIAL on the second screen in a time trial (CB2-3)
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 1),  # the special levels (Spaced Out, Lagoony Tunes) kept the logo (CB2-3)
		("2026-12-20", "side build (fbece1a8), USA and Europe", 0),  # "the new checks pass": the special levels' pause screen
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
		("2026-12-21", "side build crash-pause-pages (8bea2e1a)", 0),  # "n-tranced is working": the pages facing the player, six pages (CB2-4, CB2-7)
		("2026-12-21", "side build crash-pause-pages 2 (2f262531)", 0),  # "all tests now pass on device"
		("2026-12-23", "side build code-cleanup-16 (928d4757)", 0),  # "all tests pass on this device": code cleanup round 33
		("2026-12-23", "final dev build v1.9.6 (ddf8edc1)", 0),  # "all working"
		("2026-12-25", "side build movie-finds (ea0ce0c0)", 0),  # "all tests pass on device"
		("2026-12-25", "side build logo-inner-black (95dec8b4)", 0),  # the logo's own black solid: "merge these"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"crash-bandicoot-the-huge-adventure": [
		("2026-12-17", "side build crash-spyro 1 (a872b47b)", 1),  # the batch build: RESTART TRIAL on the second screen in a time trial (CHA-3)
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
		("2026-12-21", "side build crash-pause-pages (8bea2e1a)", 1),  # the pages facing the player work; Crash invincible (three Aku Aku masks) sent the second screen to the logo (CHA-3)
		("2026-12-21", "side build crash-pause-pages 2 (2f262531)", 0),  # "all tests now pass on device": Crash invincible keeps the pages (CHA-3), the pages facing the player (CHA-7)
		("2026-12-23", "side build code-cleanup-16 (928d4757)", 0),  # "all tests pass on this device": code cleanup round 33
		("2026-12-23", "final dev build v1.9.6 (ddf8edc1)", 0),  # "all working"
		("2026-12-26", "side build movie-finds-4 (4dbe4f88)", 0),  # a recorded run's fixes: "all pass all tests"
	],
	"crash-bandicoot-purple": [
		("2026-12-17", "side build crash-spyro 1 (a872b47b)", 2),  # the batch build: the HUD cut off at the top (CBP-3); a conversation's box broken and on the second screen (CBP-4)
		("2026-12-17", "side build crash-spyro 2 (74daf257)", 2),  # the picture cropped by the frame (CBP-3); the crystal's glint on the game screen with SELECT (CBP-4)
		("2026-12-17", "side build crash-spyro 3 (6ae0eef6)", 2),  # a fruit landing at the counter; the gem turning with SELECT (CBP-4)
		("2026-12-18", "side build crash-spyro 4 (e184a4c9)", 1),  # the next area: the logo alone and the HUD on the game screen (CBP-2)
		("2026-12-19", "side build crash-spyro 17 (424d82c0)", 0),  # "tested and working as intended on all regions": the HUD column over the area's dimmed scenery (CBP-7, CBP-8)
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
		("2027-01-01", "side build movie-finds-9 1 (a508616f)", 0),  # a recorded run's faults (minigames' counts, the scenery, new worlds): "all tests pass on device"
	],
	"yu-gi-oh-worldwide-edition": [
		("2026-12-19", "side build yugioh-tales-monkey 4", 0),  # the owner: working on USA, Europe, Japan and Expert 2, ready for dev
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
	],
	"yu-gi-oh-reshef-of-destruction": [
		("2026-12-19", "side build yugioh-tales-monkey 1 (d5bd721c)", 1),  # the logo a box of the title picture (RSD-4); duels not reached yet
		("2026-12-19", "side build yugioh-tales-monkey 2 (fbaba6ec)", 1),  # the logo's subtitle still showed the picture inside its letters; the U's spike cut off (RSD-4)
		("2026-12-19", "side build yugioh-tales-monkey 4", 2),  # walking about and duels: the logo (RSD-7, RSD-9)
		("2026-12-20", "side build yugioh-tales-monkey 6", 0),  # the owner: ready for dev, Japan's Duel Monsters 8 included
		("2026-12-20", "final dev build v1.9.5 (6bc1e51f)", 0),  # "all other tests pass on device"
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
		("2026-12-25", "side build logo-outlines-redrawn-4 1 (6e31dae4)", 0),  # the redrawn logo: "yes, merge into dev"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"baldurs-gate-dark-alliance": [
		("2026-12-20", "side build code-cleanup-14 (2aa8e1bd)", 0),  # "all tests pass on device": code cleanup round 31
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "other logos in this set look good"
	],
	"mega-man-battle-network-2": [
		("2026-12-21", "side build mmbn-chip-card 1 (d582488d)", 0),  # "descriptions look good"
		("2026-12-21", "side build mmbn-chip-card 2 (d88f5eb2)", 0),  # "all tests pass on device"
		("2026-12-21", "side build mmbn-chip-card 3 (040ac90a)", 0),  # "all tests pass on device"
		("2026-12-22", "side build mmbn-chip-card 4 (e2b7546a)", 0),  # "all tests pass again on device"
		("2026-12-23", "side build code-cleanup-16 (928d4757)", 0),  # "all tests pass on this device": code cleanup round 33
		("2026-12-23", "final dev build v1.9.6 (ddf8edc1)", 0),  # "all working"
		("2026-12-23", "side build mmbn-3ds-states 1 (81707fb6)", 0),  # "works on the DS Plus"
		("2026-12-24", "side build mmbn-3ds-states 6 (f286154f)", 0),  # "no changes/problems noticed on the DS Plus" (and working in Azahar; no console)
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-25", "side build logo-outlines-redrawn-3 1 (8876d540)", 0),  # the redrawn logo: "these logos look good"
		("2027-01-01", "side build movie-finds-10 1 (4bf5b424)", 0),  # "all fixes work on device"
	],
	"mega-man-battle-network-3": [
		("2026-12-21", "side build mmbn-chip-card 1 (d582488d)", 0),  # "descriptions look good"
		("2026-12-21", "side build mmbn-chip-card 2 (d88f5eb2)", 0),  # "all tests pass on device"
		("2026-12-21", "side build mmbn-chip-card 3 (040ac90a)", 0),  # "all tests pass on device"
		("2026-12-22", "side build mmbn-chip-card 4 (e2b7546a)", 0),  # "all tests pass again on device"
		("2026-12-23", "side build code-cleanup-16 (928d4757)", 0),  # "all tests pass on this device": code cleanup round 33
		("2026-12-23", "final dev build v1.9.6 (ddf8edc1)", 0),  # "all working"
		("2026-12-23", "side build mmbn-3ds-states 1 (81707fb6)", 0),  # "works on the DS Plus"
		("2026-12-24", "side build mmbn-3ds-states 6 (f286154f)", 0),  # "no changes/problems noticed on the DS Plus" (and working in Azahar; no console)
		("2026-12-25", "side build logo-cleanup (cc5cd6de)", 0),  # the new logos: "these all look fine"
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-25", "side build logo-outlines-redrawn-4 1 (6e31dae4)", 0),  # the redrawn logo: "yes, merge into dev"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"yu-gi-oh-the-eternal-duelist-soul": [
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
	],
	"yu-gi-oh-world-championship-tournament-2004": [
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
	],
	"yu-gi-oh-ultimate-masters-world-championship-tournament-2006": [
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
		("2026-12-26", "side build wct-2006-battle-city 1 (948444d1)", 0),  # Battle City v1.0.3: "everything works fine in the test build"
	],
	"yu-gi-oh-7-trials-to-glory": [
		("2026-12-21", "side build code-cleanup-15 (eee35b52)", 0),  # "all checks pass on device": code cleanup round 32
		("2026-12-25", "side build logo-cleanup (cc5cd6de)", 0),  # the new logos: "these all look fine"
	],
	"samurai-jack": [
		("2026-12-21", "side build 1 (8be06d3a)", 0),  # "everything works as expected" (and a change asked for, SJ-5: not a fault)
		("2026-12-21", "side build 2 (b7296175)", 0),  # "all tests pass on device"
		("2026-12-23", "side build code-cleanup-16 (928d4757)", 0),  # "all tests pass on this device": code cleanup round 33
		("2026-12-23", "final dev build v1.9.6 (ddf8edc1)", 0),  # "all working"
	],
	"densetsu-no-stafy-2": [
		("2026-12-23", "side build intentional-second-screen (3db5af9d)", 1),  # the backdrop on boards, in talks and on menus
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 1),  # the logo while Starfy is high up
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 0),  # "looks good"
	],
	"densetsu-no-stafy-3": [
		("2026-12-23", "side build intentional-second-screen (3db5af9d)", 2),  # boards; a black band behind a room
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 1),  # the HUD on the game screen for a frame
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 0),  # "looks good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"ninja-five-o": [
		("2026-12-23", "side build intentional-second-screen (3db5af9d)", 1),  # a lost hostage's X
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 0),  # "looks good"
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 0),  # "looks good"
		("2026-12-25", "side build movie-finds (ea0ce0c0)", 0),  # "all tests pass on device"
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
	],
	"mario-vs-donkey-kong": [
		("2026-12-23", "side build intentional-second-screen (3db5af9d)", 1),  # the toy box's B button
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 0),  # "looks good"
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 0),  # "looks good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"shantae-advance-risky-revolution": [
		("2026-12-23", "side build intentional-second-screen (3db5af9d)", 0),  # "fine as-is" (and a change asked for, SAR-5)
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 0),  # "looks good"
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 0),  # "looks good"
	],
	"densetsu-no-stafy": [
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 1),  # the logo for a frame between two stars
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 0),  # "looks good"
		("2026-12-24", "side build intentional-second-screen, batch 2", 1),  # a saved game's opening window counted as a stage
		("2026-12-24", "side build issue-stafy-continue (8180e700)", 0),  # "test passes on device"
		("2026-12-24", "side build issue-stafy-continue 2 (3740a5fd)", 0),  # "all passes on device" (START's white fades)
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"super-mario-advance-4": [
		("2026-12-23", "side build intentional-second-screen 2 (655f4142)", 1),  # the card boxes as a level begins (and the map's wipe: a change asked for)
		("2026-12-24", "side build intentional-second-screen 3 (bb788fa5)", 0),  # "looks good"
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build movie-finds-2 (3fcf16d6)", 0),
	],
	"pokemon-pinball-gbc": [
		("2026-12-22", "batch build 12 (36368352)", 2),  # a freeze at each crossing; the ball back late and further on
		("2026-12-23", "side build 1 (8eddf566)", 2),  # "much smoother"; the music's skip, the ball glitchy going down
		("2026-12-23", "side build 2 (6215db80)", 0),  # "music plays, ball is smooth" (and changes asked for: not faults)
		("2026-12-24", "side build 4 (51aafbbb)", 1),  # the Game Boy screen size on the top screen only
		("2026-12-24", "side build 5 (84788bc4)", 0),  # both halves fill their screens, live, after a restart, overlays in line: yes to all four
		("2026-12-24", "side build 6 (6c294342)", 1),  # the logo still in the GBA frame with the Game Boy screen size
		("2026-12-24", "side build 7 (e3874038)", 0),  # "the scaling now looks right" (a freeze with rumble came up on earlier builds, not this one)
		("2026-12-24", "side build 9 (abd82a01)", 1),  # Europe and Japan: "logos and gameplay all look good"; no regional flags in the game list
		("2026-12-24", "side build 10 (b36abd3c)", 0),  # "no problems on device": the flags, and no freeze with rumble since side build 8
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"sword-of-mana": [
		("2026-12-25", "side build logo-cleanup (cc5cd6de)", 0),  # the new logos: "these all look fine"
	],
	"river-city-ransom-ex": [
		("2026-12-25", "side build logo-rcr-japan (b43e8f15)", 0),  # the logo without its panel: "rcr build looks good"
		("2026-12-25", "side build logo-inner-black (95dec8b4)", 0),  # the logo's own black solid: "merge these"
		("2026-12-26", "side build movie-finds-3 (4ab2d283)", 0),  # "looks good other than the fades": the second screen to fade with the game's, a change asked for
		("2026-12-26", "side build movie-finds-3 (afa7c946)", 1),  # the fades look good; restarting the game, the second screen's stutters after the ATLUS logo
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
		("2026-12-27", "side build movie-finds-4 3 (2cd956e5)", 0),  # the fade in at the start: "all tests pass on device"
	],
	"castlevania-circle-of-the-moon": [
		("2026-12-25", "side build logo-inner-black (95dec8b4)", 0),  # the logo's own black solid: "merge these"
		("2026-12-28", "side build movie-finds-6 1 (e827d41a)", 0),  # seven recorded runs' faults: "all tests pass on device"
		("2026-12-29", "side build movie-finds-7 1 (53165eae)", 0),  # the closing scenes: "tests pass on device"
	],
	"tony-hawks-pro-skater-2": [
		("2026-12-25", "side build logo-outlines-redrawn 1 (6ee64378)", 1),  # SK8's logo fine; the title's picture still showing inside the 2 of the others'
		("2026-12-25", "side build logo-outlines-redrawn 2 (f4edbddc)", 0),  # the redrawn logo: "merge the games"
	],
	"dragon-ball-z-legacy-of-goku": [
		("2026-12-25", "side build logo-outlines-redrawn 1 (6ee64378)", 2),  # the logo: the line under BALL's second L cut off, the Z's outline uneven (and the (R) out: a change asked for)
		("2026-12-25", "side build logo-outlines-redrawn 2 (f4edbddc)", 0),  # the redrawn logo: "merge the games"
		("2026-12-26", "side build movie-finds-3 (4ab2d283)", 0),  # "looked good on both regions"
	],
	"sonic-advance": [
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
		("2026-12-28", "side build movie-finds-6 1 (e827d41a)", 0),  # seven recorded runs' faults: "all tests pass on device"
	],
	"sonic-advance-2": [
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build logo-outlines-redrawn-5 1 (c3517bc5)", 0),  # the redrawn logo: "otherwise these all look good"
		("2027-01-01", "side build movie-finds-10 1 (4bf5b424)", 0),  # "all fixes work on device"
	],
	"final-fantasy-v-advance": [
		("2026-12-25", "side build dark-screens 1", 1),  # the party for a moment as the menu opened on the world map
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
	],
	"final-fantasy-vi-advance": [
		("2026-12-25", "side build dark-screens 1", 1),  # the map dark after the menu
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
	],
	"super-mario-advance": [
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 1),  # the stray pixels' removal: "cutting into the actual logo"
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 1),  # stray pixels left on Japan's
		("2026-12-26", "side build logo-stray-pixels 3 (4205dfd7)", 0),  # "all logos look good"
	],
	"wario-land-4": [
		("2026-12-25", "side build dark-screens 1", 2),  # the countdown on both screens as it opens, and on the game screen as the boss is beaten
		("2026-12-25", "side build dark-screens 2", 0),  # not mentioned again: fine
		("2026-12-26", "side build logo-outlines-redrawn-7 1 (ee4ba512)", 0),  # the redrawn logo: "all of these look good"
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
		("2027-01-01", "side build movie-finds-9 1 (a508616f)", 0),  # a recorded run's faults (the Golden Diva's mask): "all tests pass on device"
	],
	"dragon-ball-z-buus-fury": [
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-30", "side build movie-finds-8 1 (4ad94241)", 1),  # its slots right; found: the map lit through the Game Over's fade
		("2026-12-30", "side build movie-finds-8 2 (25cb0877)", 0),  # "buu's fury works" (its fades to white, missed too, found here after)
		("2026-12-30", "side build movie-finds-8 3 (b0d0f2b4)", 0),  # "all tests pass"
		("2027-01-01", "side build movie-finds-11 1 (0fcf5b46)", 0),  # "all tests pass on device": merged
	],
	"dragon-ball-z-legacy-of-goku-2": [
		("2026-12-25", "side build dark-screens 1", 0),  # "if a game wasn't mentioned, it looks good"
		("2026-12-25", "side build logo-outlines-redrawn-4 1 (6e31dae4)", 0),  # the redrawn logo: "yes, merge into dev"
		("2026-12-30", "side build movie-finds-8 2 (25cb0877)", 1),  # found: every fade to black and to white missed while the map or the Status page is up
		("2026-12-30", "side build movie-finds-8 3 (b0d0f2b4)", 0),  # "all tests pass"
		("2027-01-01", "side build movie-finds-11 1 (0fcf5b46)", 0),  # "all tests pass on device": merged
	],
	"final-fantasy-1-2-dawn-of-souls": [
		("2026-12-26", "side build logo-outlines-redrawn-5 1 (c3517bc5)", 0),  # the redrawn logo: "otherwise these all look good"
	],
	"zelda-a-link-to-the-past": [
		("2026-12-26", "side build zelda-snes-layout 1 (e7c6b497)", 0),  # the SNES layout: "tested and working as desired on device"
	],
	"pokemon": [
		("2026-12-26", "side build logo-outlines-redrawn-6 1 (841025a1)", 0),  # the redrawn logo: "other logos look good"
	],
	"dk-king-of-swing": [
		("2026-12-26", "side build logo-outlines-redrawn-8 1 (dd7a1c69)", 0),  # the redrawn logo: "other logos in this set look good"
		("2027-01-01", "side build movie-finds-10 1 (4bf5b424)", 0),  # "all fixes work on device"
	],
	"super-robot-taisen-original-generation-2": [
		("2026-12-26", "side build super-robot-taisen-original-generation-2 1 (2b95ea35)", 0),  # "the rules feel OK so far" (four wishes, no faults)
		("2026-12-27", "side build super-robot-taisen-original-generation-2 2 (d413223d)", 0),  # "rules otherwise are working as intended on device"
		("2026-12-27", "side build super-robot-taisen-original-generation-2 3 (c708aa4d)", 2),  # the hover bar for a frame; not hidden on the battleship
		("2026-12-27", "side build super-robot-taisen-original-generation-2 4 (2bbd2cb8)", 0),  # "works in testing": the merge
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"super-robot-taisen-j": [
		("2026-12-28", "side build super-robot-taisen-j 1 (baf713cc)", 0),  # "all slots seem to work as expected on japanese and romhack aerie version"
		("2026-12-28", "side build super-robot-taisen-j 3 (7daaf368)", 0),  # "works on device. merge J into dev" (1.14 and the patches menu; side build 2 also worked with 1.14)
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"game-boy-wars-advance-1-2": [
		("2026-12-26", "side build logo-stray-pixels 1 (37c886e4)", 0),  # the stray pixels removed: not on the owner's list of faults
		("2026-12-26", "side build logo-stray-pixels 2 (c3de5c43)", 0),  # softened: "other than that ... these are good"
	],
	"mega-man-zero": [
		("2026-12-26", "side build mega-man-zero 1 (4e2ea56c)", 1),  # holes behind the hidden bar; fades to white were an open question, answered yes
		("2026-12-27", "side build mega-man-zero 2 (3bf2a2ab)", 0),  # "all passes on device"
		("2026-12-27", "side build mega-man-zero 3 (fdb89fc7)", 0),  # "the game itself looks good and I'd approve it" (the pause menu's slots at fault: ra.c)
		("2026-12-27", "side build mega-man-zero 4 (0c997f3e)", 0),  # "all seems to work well now": the merge
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"boktai-the-sun-is-in-your-hand": [
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"castlevania-aria-of-sorrow": [
		("2026-12-26", "side build logo-stray-pixels-2 1 (97bc5718)", 1),  # "stray pixels remain and/or the outline looks worse"
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 1),  # the logo cut by hand: the band behind the subtitle cut into
		("2026-12-27", "side build logo-stray-pixels-2 3 (33663582)", 0),  # "merge into dev"
		("2026-12-28", "side build movie-finds-6 1 (e827d41a)", 0),  # seven recorded runs' faults: "all tests pass on device"
		("2026-12-29", "side build movie-finds-7 2 (b02df306)", 0),  # the closing scene: "looks right on device"
	],
	"harry-potter-and-the-prisoner-of-azkaban": [
		("2026-12-27", "side build logo-stray-pixels-2 2 (d5c030f1)", 0),  # the logo cut by hand: "otherwise these are good"
	],
	"tekken-advance": [
		("2026-12-28", "side build fighting-games (d4ac94f7)", 1),  # "second screen should mirror cuts to black on the game screen"
		("2026-12-28", "side build tekken-advance 2 (a9758a76)", 0),  # "good to merge"; the longer list is a request
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"mega-man-zero-2": [
		("2026-12-28", "side build mega-man-zero-2-3-4 1 (c66c685b)", 0),  # "all of these games look good"
		("2026-12-28", "side build mega-man-zero-2-3-4 2 (8d6bed61)", 0),  # "merge all into dev"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"mega-man-zero-3": [
		("2026-12-28", "side build mega-man-zero-2-3-4 1 (c66c685b)", 0),  # "look good"; EX Skills in the Elf List's place: a choice, not a fault
		("2026-12-28", "side build mega-man-zero-2-3-4 2 (8d6bed61)", 0),  # "merge all into dev"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"mega-man-zero-4": [
		("2026-12-28", "side build mega-man-zero-2-3-4 1 (c66c685b)", 0),  # "all of these games look good"
		("2026-12-28", "side build mega-man-zero-2-3-4 2 (8d6bed61)", 0),  # "merge all into dev"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"super-street-fighter-ii-turbo-revival": [
		("2026-12-28", "side build fighting-games (d4ac94f7)", 0),  # "street fighter is good"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"sigma-star-saga": [
		("2026-12-28", "side build rpg-batch-dec27 1 (9915d918)", 1),  # a lost battle didn't go to white; the strip on foot is a request
		("2026-12-28", "side build rpg-batch-dec27 2 (952ed3d5)", 1),  # slot 7's fades; the scenery in the strip's place is a request
		("2026-12-28", "side build rpg-batch-dec27 3 (5532d09b)", 0),  # "all tests pass on device"; a black row above and below the figures is a request
		("2026-12-28", "side build rpg-batch-dec27 4 (cc38cf4a)", 0),  # "all tests ... pass on device. merge all into dev"
		("2026-12-28", "side build rpg-batch-dec27 4 (cc38cf4a)", 0),  # "all tests ... pass on device. merge all into dev"
		("2026-12-28", "side build rpg-batch-dec27 4 (cc38cf4a)", 0),  # "all tests ... pass on device. merge all into dev"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"yggdra-union": [
		("2026-12-28", "side build rpg-batch-dec27 1 (9915d918)", 1),  # the intro's fades; Conditions is a request
		("2026-12-28", "side build rpg-batch-dec27 2 (952ed3d5)", 1),  # only the logo or black on the USA and Europe ROMs: a second start
		("2026-12-28", "side build rpg-batch-dec27 3 (5532d09b)", 0),  # "all tests pass on device"
		("2026-12-28", "side build rpg-batch-dec27 4 (cc38cf4a)", 0),  # "all tests ... pass on device. merge all into dev"
		("2026-12-28", "side build rpg-batch-dec27 4 (cc38cf4a)", 0),  # "all tests ... pass on device. merge all into dev"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"urban-yeti": [
		("2026-12-28", "side build rpg-batch-dec27 1 (9915d918)", 0),  # "urban yeti is good"
		("2026-12-28", "side build rpg-batch-dec27 3 (5532d09b)", 0),  # "all tests pass on device"
		("2026-12-28", "side build rpg-batch-dec27 4 (cc38cf4a)", 0),  # "all tests ... pass on device. merge all into dev"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"riviera-the-promised-land": [
		("2026-12-28", "side build rpg-batch-dec27 1 (9915d918)", 2),  # the logo rough, SELECT's menu lost the map; the little map off the game screen is a request
		("2026-12-28", "side build rpg-batch-dec27 2 (952ed3d5)", 1),  # the little map flickers as START's map closes; its black second start was found from Yggdra Union's
		("2026-12-28", "side build rpg-batch-dec27 3 (5532d09b)", 0),  # "all tests pass on device"
		("2026-12-28", "side build rpg-batch-dec27 4 (cc38cf4a)", 0),  # "all tests ... pass on device. merge all into dev"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"cima-the-enemy": [
		("2026-12-28", "side build rpg-batch-dec27 1 (9915d918)", 1),  # SELECT on an item brought the party screen back; the bar off the game screen is a request
		("2026-12-28", "side build rpg-batch-dec27 2 (952ed3d5)", 1),  # the health bar flickers as the status screen closes
		("2026-12-28", "side build rpg-batch-dec27 3 (5532d09b)", 0),  # "all tests pass on device"
		("2026-12-28", "side build rpg-batch-dec27 4 (cc38cf4a)", 0),  # "all tests ... pass on device. merge all into dev"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"game-and-watch-gallery-4": [
		("2026-12-28", "side build misc-batch-dec27 (ce8513ca)", 0),  # "pass on device and can be merged"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"rhythm-tengoku": [
		("2026-12-28", "side build misc-batch-dec27 (ce8513ca)", 0),  # "pass on device and can be merged"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"road-trip-shifting-gears": [
		("2026-12-28", "side build racing-batch-dec27 1 (cf38a8c2)", 3),  # fades to white, the third lap time, the results
		("2026-12-28", "side build racing-batch-dec27 2 (51d9d15f)", 0),  # "gadget racers, shrek, and taxi 3 are good"
		("2026-12-31", "side build quick-bar-speed (d7f924f0)", 0),  # "works" (shared drawing work: full speed with the quick bar up)
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"shrek-swamp-kart-speedway": [
		("2026-12-28", "side build racing-batch-dec27 1 (cf38a8c2)", 0),  # not on the owner's list of faults
		("2026-12-28", "side build racing-batch-dec27 2 (51d9d15f)", 0),  # "gadget racers, shrek, and taxi 3 are good"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"taxi-3": [
		("2026-12-28", "side build racing-batch-dec27 1 (cf38a8c2)", 0),  # one wish: the gauges moved
		("2026-12-28", "side build racing-batch-dec27 2 (51d9d15f)", 0),  # "gadget racers, shrek, and taxi 3 are good"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"boktai-2-solar-boy-django": [
		("2026-12-28", "side build batch-boktai-2-3 1 (6df1bb65)", 0),  # "testing states so far work well"
		("2026-12-28", "side build batch-boktai-2-3 3 (704b682f)", 0),  # sunrise and sunset added; one wish: a border round them
		("2026-12-28", "side build batch-boktai-2-3 4 (0500a5aa)", 0),  # "both look good"; no hitch in Boktai 3
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"boktai-3-sabatas-counterattack": [
		("2026-12-28", "side build batch-boktai-2-3 1 (6df1bb65)", 0),  # "testing states so far work well"
		("2026-12-28", "side build batch-boktai-2-3 3 (704b682f)", 0),  # sunrise and sunset added; one wish: a border round them
		("2026-12-28", "side build batch-boktai-2-3 4 (0500a5aa)", 0),  # "both look good"; no hitch in Boktai 3
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"driv3r": [
		("2026-12-28", "side build racing-batch-dec27 1 (cf38a8c2)", 2),  # the crosshair, the minimap for a frame
		("2026-12-28", "side build racing-batch-dec27 2 (51d9d15f)", 1),  # the minimap sliding in at UNDERCOVER's start
		("2026-12-28", "side build racing-batch-dec27 3 (908648e6)", 0),  # "all other games look good"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"need-for-speed-underground": [
		("2026-12-28", "side build racing-batch-dec27 1 (cf38a8c2)", 1),  # figures on the game screen as it pauses; the rest a change of layout
		("2026-12-28", "side build racing-batch-dec27 2 (51d9d15f)", 0),  # a new layout asked for, no faults
		("2026-12-28", "side build racing-batch-dec27 3 (908648e6)", 0),  # "all other games look good"
		("2026-12-31", "side build quick-bar-speed (d7f924f0)", 0),  # "works" (shared drawing work: full speed with the quick bar up)
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"need-for-speed-most-wanted": [
		("2026-12-28", "side build racing-batch-dec27 1 (cf38a8c2)", 1),  # figures on the game screen as it pauses; the stray line is the game's own
		("2026-12-28", "side build racing-batch-dec27 2 (51d9d15f)", 0),  # a new layout asked for, no faults
		("2026-12-28", "side build racing-batch-dec27 3 (908648e6)", 0),  # "all other games look good"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"the-simpsons-road-rage": [
		("2026-12-28", "side build racing-batch-dec27 1 (cf38a8c2)", 2),  # the logo, the arrow
		("2026-12-28", "side build racing-batch-dec27 2 (51d9d15f)", 1),  # "AVERAGE" cut; the logo made whole
		("2026-12-28", "side build racing-batch-dec27 3 (908648e6)", 0),  # "all other games look good"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"alien-hominid": [
		("2026-12-28", "side build side-scrollers 1 (8967dc73)", 0),  # "looks good"
		("2026-12-28", "side build side-scrollers 2 (d9e1556c)", 0),  # not on the owner's list of faults
		("2026-12-28", "side build side-scrollers 3 (33b461db)", 0),  # "yes" to the merge
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"castlevania-harmony-of-dissonance": [
		("2026-12-28", "side build movie-finds-6 1 (e827d41a)", 0),  # seven recorded runs' faults: "all tests pass on device"
		("2026-12-29", "side build movie-finds-7 1 (53165eae)", 0),  # the closing scenes: "tests pass on device"
	],
	"sabre-wulf": [
		("2026-12-28", "side build side-scrollers 1 (8967dc73)", 2),  # the armor and coins at the bottom of the game screen; no fade with the pause
		("2026-12-28", "side build side-scrollers 2 (d9e1556c)", 0),  # not on the owner's list of faults
		("2026-12-28", "side build side-scrollers 3 (33b461db)", 0),  # "yes" to the merge
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"astro-boy-omega-factor": [
		("2026-12-28", "side build side-scrollers 1 (8967dc73)", 2),  # the portrait cut off at the top; the pause dimmed on one line only
		("2026-12-28", "side build side-scrollers 2 (d9e1556c)", 0),  # the boss's bar in the middle: a request
		("2026-12-28", "side build side-scrollers 3 (33b461db)", 0),  # not on the owner's list
		("2026-12-28", "side build side-scrollers 4 (8f927304)", 0),  # "all tests pass": merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"drill-dozer": [
		("2026-12-28", "side build side-scrollers 1 (8967dc73)", 2),  # the Chips label cut; the device froze on the rumble
		("2026-12-28", "side build side-scrollers 2 (d9e1556c)", 0),  # "no new crash ... as of yet"
		("2026-12-28", "side build side-scrollers 3 (33b461db)", 0),  # not on the owner's list of faults
		("2026-12-28", "side build side-scrollers 4 (8f927304)", 0),  # "all tests pass": merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"go-go-beckham": [
		("2026-12-28", "side build side-scrollers 1 (8967dc73)", 0),  # the camera and coins moved: an answer, not a fault
		("2026-12-28", "side build side-scrollers 2 (d9e1556c)", 1),  # the fades to white not followed
		("2026-12-28", "side build side-scrollers 3 (33b461db)", 0),  # not on the owner's list of faults
		("2026-12-28", "side build side-scrollers 4 (8f927304)", 0),  # "all tests pass": merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"klonoa-2": [
		("2027-01-02", "side build klonoa-2 1 (0b41dd75)", 0),  # "all tests pass on device": merged
	],
	"klonoa-empire-of-dreams": [
		("2026-12-28", "side build side-scrollers 1 (8967dc73)", 2),  # the HUD back on the game screen in the pause's menu, and for a moment by Select Vision
		("2026-12-28", "side build side-scrollers 2 (d9e1556c)", 0),  # the gems off the name: a request
		("2026-12-28", "side build side-scrollers 3 (33b461db)", 1),  # a sign's instructions: the strip as the game has it, the logo on the second screen
		("2026-12-28", "side build side-scrollers 4 (8f927304)", 0),  # "all tests pass": merged
		("2026-12-31", "side build klonoa-full-screen (be23d1a8), the full screen patch v1.0", 0),  # "patch and new build work on device"
		("2026-12-31", "the full screen patch switched on after playing without it", 1),  # the old planks' last rows under the new ones (KEOD-8)
		("2026-12-31", "side build color-correction-speed (b8d1bbb8)", 0),  # "all games are now playing full speed with frame buffer off" (shared drawing work; Klonoa was the first reported)
		("2026-12-31", "side build quick-bar-speed (d7f924f0)", 0),  # "works" (shared drawing work: full speed with the quick bar up)
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"lilo-and-stitch": [
		("2026-12-28", "side build side-scrollers 1 (8967dc73)", 1),  # the logo and the HUD for a moment as the pause comes and goes
		("2026-12-28", "side build side-scrollers 2 (d9e1556c)", 0),  # not on the owner's list of faults
		("2026-12-28", "side build side-scrollers 3 (33b461db)", 1),  # the HUD for a frame after the scene before a level
		("2026-12-28", "side build side-scrollers 4 (8f927304)", 0),  # "all tests pass": merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"lilo-and-stitch-2": [
		("2026-12-28", "side build side-scrollers 1 (8967dc73)", 1),  # dialogue on the second screen, its portrait on the first
		("2026-12-28", "side build side-scrollers 2 (d9e1556c)", 1),  # the HUD broken once other weapons are found
		("2026-12-28", "side build side-scrollers 3 (33b461db)", 0),  # not on the owner's list of faults
		("2026-12-28", "side build side-scrollers 4 (8f927304)", 0),  # "all tests pass": merged
		("2026-12-31", "the owner's play of 2.0-dev (bug report)", 2),  # an ally's HUD cut up, its face left on the game screen; the last level's map behind the HUD
		("2026-12-31", "test build lilo-2-ally-hud (2533ea77)", 0),  # the owner: "works" (Linux zip and Android run, both sent): merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"tmnt": [
		("2026-12-28", "side build side-scrollers 1 (8967dc73)", 2),  # HITS and GO! on the wrong screen; the HUD flickers as the pause comes and goes
		("2026-12-28", "side build side-scrollers 2 (d9e1556c)", 2),  # a row of the gauge left on the game screen; the combo's points by the score there
		("2026-12-28", "side build side-scrollers 3 (33b461db)", 0),  # not on the owner's list of faults
		("2026-12-28", "side build side-scrollers 4 (8f927304)", 0),  # "all tests pass": merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"need-for-speed-underground-2": [
		("2026-12-28", "side build racing-batch-dec27 1 (cf38a8c2)", 1),  # the same, seen in the recording; the rest a change of layout
		("2026-12-28", "side build racing-batch-dec27 2 (51d9d15f)", 0),  # a new layout asked for, no faults
		("2026-12-28", "side build racing-batch-dec27 3 (908648e6)", 1),  # the times' border the wrong way round where they come from the left
		("2026-12-28", "side build need-for-speed-underground-2 (b521e081)", 1),  # a drift event's total away from the screen's top
		("2026-12-28", "side build need-for-speed-underground-2 (4d19398e)", 0),  # "all looks good now"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"madden-nfl-2005": [
		("2026-12-29", "side build madden-nfl-2005 2 (254903a4)", 0),  # "all tests pass on device"; the logo's shadow and no scoreboard on the play selection are requests
		("2026-12-29", "side build madden-nfl-2005 3 (634897e8)", 1),  # plays from a formation's lower rows left the field empty
		("2026-12-29", "side build madden-nfl-2005 4 (00942e45)", 0),  # "this is good"
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"ace-combat-advance": [
		("2026-12-28", "side build ace-combat-advance 1 (0c96f0d0)", 0),  # radio messages wanted on the game screen: a change of layout
		("2026-12-29", "side build ace-combat-advance 2 (5e16f157)", 1),  # the logo's E; "otherwise all rules are working properly"
		("2026-12-29", "side build ace-combat-advance 3 (a build of aa23ec89)", 0),  # "looks good": merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"doom": [
		("2026-12-28", "side build fps-games 1 (5edb2e41)", 0),  # no fault named; the status bar moved at the owner's request
		("2026-12-28", "side build fps-games 2 (475ca29f)", 0),  # the view moved at his request
		("2026-12-28", "side build fps-games 3 (e515b536)", 2),  # the message on both screens; the logo in the rows over the view
		("2026-12-28", "Android build of fps-games (c434afc4)", 1),  # two sticks, the PC conversion: a sidestep changes weapon
		("2026-12-28", "Android build of fps-games 2 (2cbc80ff)", 0),  # "everything works", merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"doom-ii": [
		("2026-12-28", "side build fps-games 1 (5edb2e41)", 0),  # "DOOM II's romhack is working"; the status bar moved at his request
		("2026-12-28", "side build fps-games 2 (475ca29f)", 0),  # the view moved at his request
		("2026-12-28", "side build fps-games 3 (e515b536)", 0),  # "all other games look good"
		("2026-12-28", "Android build of fps-games (c434afc4)", 0),  # two sticks: "all other games are working well"
		("2026-12-28", "Android build of fps-games 2 (2cbc80ff)", 0),  # "everything works", merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"duke-nukem-advance": [
		("2026-12-28", "side build fps-games 1 (5edb2e41)", 0),  # no fault named; the HUD moved at his request
		("2026-12-28", "side build fps-games 2 (475ca29f)", 1),  # "frozen/glitchy tiles where the HUD used to be"
		("2026-12-28", "side build fps-games 3 (e515b536)", 0),  # "all other games look good"
		("2026-12-28", "Android build of fps-games (c434afc4)", 0),  # two sticks: "all other games are working well"
		("2026-12-28", "Android build of fps-games 2 (2cbc80ff)", 0),  # "everything works", merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
		("2027-01-01", "side build movie-finds-9 1 (a508616f)", 0),  # a recorded run's faults (conversations, the briefing, the key cards): "all tests pass on device"
	],
	"ecks-vs-sever": [
		("2026-12-28", "side build fps-games 1 (5edb2e41)", 1),  # the HUD on the game screen as QUIT GAME fades
		("2026-12-28", "side build fps-games 2 (475ca29f)", 0),  # "good"
		("2026-12-28", "side build fps-games 3 (e515b536)", 0),  # "all other games look good"
		("2026-12-28", "Android build of fps-games (c434afc4)", 0),  # two sticks: "all other games are working well"
		("2026-12-28", "Android build of fps-games 2 (2cbc80ff)", 0),  # "everything works", merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"ballistic-ecks-vs-sever": [
		("2026-12-28", "side build fps-games 1 (5edb2e41)", 1),  # the ! left on the game screen
		("2026-12-28", "side build fps-games 2 (475ca29f)", 0),  # the flash over the whole screen at his request
		("2026-12-28", "side build fps-games 3 (e515b536)", 0),  # "all other games look good"
		("2026-12-28", "Android build of fps-games (c434afc4)", 0),  # two sticks: "all other games are working well"
		("2026-12-28", "Android build of fps-games 2 (2cbc80ff)", 0),  # "everything works", merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"007-nightfire": [
		("2026-12-28", "side build fps-games 1 (5edb2e41)", 1),  # "the second screen doesn't fade properly on a game over"
		("2026-12-28", "side build fps-games 2 (475ca29f)", 0),  # "good"
		("2026-12-28", "side build fps-games 3 (e515b536)", 0),  # "all other games look good"
		("2026-12-28", "Android build of fps-games (c434afc4)", 0),  # two sticks: "all other games are working well"
		("2026-12-28", "Android build of fps-games 2 (2cbc80ff)", 0),  # "everything works", merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"jurassic-park-iii-island-attack": [
		("2026-12-28", "side build side-scrollers 1 (8967dc73)", 1),  # the item box on the game screen as another is chosen
		("2026-12-28", "side build side-scrollers 2 (d9e1556c)", 0),  # only PAUSE on the game screen: a request
		("2026-12-28", "side build side-scrollers 3 (33b461db)", 1),  # the HUD for a frame as a room comes up
		("2026-12-28", "side build side-scrollers 4 (8f927304)", 1),  # the logo cut: the border's corner, part of the K
		("2026-12-28", "side build jurassic-park-iii-island-attack (ec7afb20)", 0),  # "logos look good": merged
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"super-robot-taisen-a": [
		("2026-12-29", "side build batch-super-robot-taisen-adr 1 (518ca729)", 2),  # the Mission screen stopped after battle scenes (the map flag); a spirit list taken as the Mission screen
		("2026-12-29", "side build batch-super-robot-taisen-adr 2 (de386f91)", 1),  # GAME OVER kept the unit's window (and the boxes' redraw asked to be cleaner)
		("2026-12-29", "side build batch-super-robot-taisen-adr 3 (86ef0a65)", 2),  # mission boxes untidy, enemy window broken
		("2026-12-29", "side build batch-super-robot-taisen-adr 4 (4765fd49)", 0),  # no new fault (restart checked: already fine)
		("2026-12-29", "side build batch-super-robot-taisen-adr 5 (77d8cea3)", 0),  # restart fine
		("2026-12-29", "side build batch-super-robot-taisen-adr 6 (3bc2cea0)", 1),  # the intermission's Next Map: the game faded, the logo didn't (translations otherwise clean)
		("2026-12-29", "side build batch-super-robot-taisen-adr 7 (c690978c)", 0),  # "all tests pass on device"
		("2026-12-30", "side build batch-super-robot-taisen-adr 10 (272f5114)", 0),  # "works on device" (Easier, translations, patch order)
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"super-robot-taisen-d": [
		("2026-12-29", "side build batch-super-robot-taisen-adr 1 (518ca729)", 2),  # the logo instead of the attacking unit around its battle (the map flag, the mode 29); rough logo edges
		("2026-12-29", "side build batch-super-robot-taisen-adr 2 (de386f91)", 1),  # the windows' grid caught mid-pulse
		("2026-12-29", "side build batch-super-robot-taisen-adr 3 (86ef0a65)", 3),  # logo edges, fades not followed, enemy window bottom
		("2026-12-29", "side build batch-super-robot-taisen-adr 4 (4765fd49)", 1),  # restart from a battle scene kept the unit window through boot
		("2026-12-29", "side build batch-super-robot-taisen-adr 5 (77d8cea3)", 1),  # grid drawn over an enemy portrait's black (bug report)
		("2026-12-29", "side build batch-super-robot-taisen-adr 6 (3bc2cea0)", 1),  # the intermission's Next Map: the game faded, the logo didn't (translations otherwise clean)
		("2026-12-29", "side build batch-super-robot-taisen-adr 7 (c690978c)", 0),  # "all tests pass on device"
		("2026-12-30", "side build batch-super-robot-taisen-adr 10 (272f5114)", 0),  # "works on device" (Easier, translations, patch order)
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"super-robot-taisen-r": [
		("2026-12-29", "side build batch-super-robot-taisen-adr 1 (518ca729)", 0),  # "no other issues or faults found so far" (asked for the bigger window)
		("2026-12-29", "side build batch-super-robot-taisen-adr 2 (de386f91)", 0),  # "R seems OK based on the current tests"
		("2026-12-29", "side build batch-super-robot-taisen-adr 3 (86ef0a65)", 2),  # fades stutter, 分離 prompt taken for the Mission screen (logo after dialogue: not reproduced)
		("2026-12-29", "side build batch-super-robot-taisen-adr 4 (4765fd49)", 0),  # no fault of its own (the blue grid reported was D's, round 5)
		("2026-12-29", "side build batch-super-robot-taisen-adr 5 (77d8cea3)", 0),  # restart fixed, no new fault
		("2026-12-29", "side build batch-super-robot-taisen-adr 6 (3bc2cea0)", 1),  # the intermission's Next Map: the game faded, the logo didn't (translations otherwise clean)
		("2026-12-29", "side build batch-super-robot-taisen-adr 7 (c690978c)", 0),  # "all tests pass on device"
		("2026-12-30", "side build batch-super-robot-taisen-adr 10 (272f5114)", 0),  # "works on device" (Easier, translations, patch order)
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"super-robot-taisen-original-generation": [
		("2026-12-31", "final dev build v2.0 (6d7d39f0)", 0),  # "cut the 2.0 release"
	],
	"pokemon-trading-card-game": [
		("2027-01-01", "side build pokemon-tcg 1 (42155209)", 0),  # slot 6, the row of types: the owner's change of a written rule (TCG-7), not a fault
		("2027-01-01", "side build pokemon-tcg 2 (4303538f)", 0),  # "tests pass on device"
	],
	"pokemon-card-gb-2": [
		("2027-01-01", "side build pokemon-tcg 1 (42155209)", 0),  # slot 2: the same
		("2027-01-01", "side build pokemon-tcg 2 (4303538f)", 0),  # "tests pass on device"
	],
}
