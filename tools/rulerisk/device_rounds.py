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
	"pinball-tycoon": [
		("2026-12-07", "side build pinball-133-to-141", 0),  # "all games seem to be working fairly smoothly and well on device, all checks pass"; the logo redrawn without the hand touch-up (a design change, not a fault)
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
}
