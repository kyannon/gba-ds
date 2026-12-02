#!/usr/bin/env python3
"""Out-of-time check of tools/rule_risk.py: score the games as they stood on a past day, with only
the fixes made before it, then compare with the fixes reported from outside the cases after it.

    tools/rulerisk/backtest.py 2026-11-15      (makes a worktree of dev's last commit that day)

Prints the rank correlation between the score then and the escapes since, for the games that
existed then, and how many of the later escapes fell in the top third of the ranking.
"""
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import rule_risk  # noqa: E402


def git(*a, cwd=ROOT):
	return subprocess.run(["git", "-C", cwd, *a], capture_output=True, text=True).stdout.strip()


def main():
	day = sys.argv[1] if len(sys.argv) > 1 else "2026-11-15"
	commit = git("log", "-1", "--format=%h", "--before=%sT23:59:59" % day, "dev")
	work = tempfile.mkdtemp(prefix="rulerisk-")
	subprocess.run(["git", "-C", ROOT, "worktree", "add", "--detach", "-f", work, commit], capture_output=True)
	try:
		dates = {h: git("show", "-s", "--format=%ad", "--date=short", h.split("/")[0]) for h in rule_risk.FIXES}
		later = {h: v for h, v in rule_risk.FIXES.items() if dates[h] > day}
		for h in list(rule_risk.FIXES):
			if dates[h] > day:
				del rule_risk.FIXES[h]
		rule_risk.ROOT = work
		games, hz, disc = rule_risk.build(None)
		# the later escapes, by game (discovery read from the commits themselves, in the real repo)
		rule_risk.ROOT = ROOT
		disc_now = rule_risk.discovery(rule_risk.git_commits())
		after = {slug: 0 for slug in games}
		for h, (slug, m, fm) in later.items():
			if slug in after and disc_now.get(h.split("/")[0][:8], "dev") != "dev":
				after[slug] += 1
		slugs = sorted(games)
		pred = [games[s]["remaining"] for s in slugs]
		obs = [after[s] for s in slugs]
		rho = rule_risk.spearman(pred, obs)
		ranked = sorted(slugs, key=lambda s: -games[s]["remaining"])
		top = set(ranked[:len(ranked) // 3])
		hit = sum(after[s] for s in top)
		print("as of %s (%s): %d games, %d fixes known then; %d escapes reported since in those games" % (
			day, commit, len(slugs), len(rule_risk.FIXES), sum(obs)))
		print("rank correlation, remaining faults then vs escapes since: %.2f" % rho)
		print("escapes since in the top third of the ranking then: %d of %d (a third would be chance)" % (hit, sum(obs)))
		for s in ranked[:12]:
			print("  %-45s score %3d  remaining %.2f  escapes since %d" % (s, games[s]["score"], games[s]["remaining"], after[s]))
		missed = [s for s in slugs if after[s] and s not in top]
		print("escapes outside the top third:", ", ".join("%s %d" % (s, after[s]) for s in missed) or "none")
	finally:
		subprocess.run(["git", "-C", ROOT, "worktree", "remove", "--force", work], capture_output=True)


if __name__ == "__main__":
	main()
