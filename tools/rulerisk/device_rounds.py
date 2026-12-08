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
	"mario-golf-advance": [
		("2026-12-05", "side build 1", 1),  # the strokes blinked (9167efed)
		("2026-12-05", "side build 2", 1),  # Select course taken for the HUD (00242f6a)
		("2026-12-06", "side build 3", 1),  # the player's own layout view (51ad2202); the mGBA state hang
		("2026-12-07", "side build 4", 1),  # Camera View's B Button prompt split (c73a70e8)
		("2026-12-07", "side build 5", 0),  # "all slots/cases are now working as expected"
		("2026-12-07", "side build 5, every release", 3),  # B's count, Impact Marker Mode, the fade (062ee98f)
		("2026-12-07", "side build 6, every release", 0),  # "all rules and checks pass on all regions"
		("2026-12-07", "side builds 7 and 8, every release", 0),  # "now working as intended for all test across all regions"
	],
	# From the games' progress docs (recorded Dec 7, 2026, branch rule-risk-records)
	"mmbn6": [
		("2026-12-07", "side build 1, every release", 0),  # every state passes in all six releases
	],
	"godzilla-domination": [
		("2026-12-05", "build 1", 0),  # "works cleanly"
		("2026-12-06", "build 2", 1),  # the tags stayed bright as the arena faded (61630a0c)
		("2026-12-07", "build 3", 0),  # done
	],
	"custom-robo-gx": [
		("2026-12-05", "build 1", 0),  # the owner: every device test worked as described
		("2026-12-07", "build 2", 0),  # the owner: done (the work between was more cases, not fixes)
	],
	"mario-power-tennis": [
		("2026-12-03", "side build 1", 3),  # pause menu black, flicker on a long frame, the ball at the top (7626b01c)
		("2026-12-03", "side build 2", 1),  # Change Court taken for a score (ccc0336b)
		("2026-12-03", "side build 3", 0),  # the game is good
	],
	"harvest-moon-more-friends-of-mineral-town": [
		("2026-12-03", "side build 1", 0),  # "tests all pass on device"
	],
	"nightmare-before-xmas": [
		("2026-12-03", "build 1", 0),  # the owner: every device test worked as described
		("2026-12-03", "build 2", 0),  # every test worked; the tunnel's logo agreed (the work between was more cases, not fixes)
	],
	"grand-theft-auto": [
		("2026-12-03", "side build", 0),  # "all working well on device"
	],
	"007-everything-or-nothing": [
		("2026-12-03", "build 1", 3),  # the level pointer, screen 0x11, the hidden copy's START (6f84e216)
		("2026-12-03", "build 2", 1),  # the rope on both screens
		("2026-12-03", "build 3", 1),  # the rope again, fixed after this check (91f3b37b)
		("2026-12-03", "build 4", 0),  # passed every check
	],
	# The pinball pull requests #133-#141 (branch pinball-133-to-141)
	"pinball-tycoon": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"; the logo redrawn without the hand touch-up (a design change, not a fault)
		("2026-12-07", "side build pinball-133-to-141 2", 0),  # the logo without the hand touch-up: "logo looks good"
	],
	"pac-man-pinball-advance": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"
	],
	"ottifanten-pinball": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"
	],
	"hardcore-pinball": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"
	],
	"pinball-challenge-deluxe": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"
	],
	"the-pinball-of-the-dead": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"
	],
	"madagascar": [
		("2026-12-08", "side build 1, every release", 0),  # "all checks pass on device for all regions"; the flags for Italy, the Netherlands and Spain asked then are an app-wide addition (GEN-27), not a fault of the game's
	],
}
