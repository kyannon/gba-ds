#!/usr/bin/env python3
"""Commits that may be rule fixes and aren't in fix_history.py yet.

    tools/rulerisk/mine.py [--since 2026-11-30] [--all]

Lists every non-merge commit that touched src/profiles.c with a fix-like message (the filter
fix_history.py's entries were read from), newest first, without the ones already classified
(--all: with them, marked). Read each and add the real rule fixes to fix_history.py.
"""
import argparse
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
from fix_history import FIXES, REVIEWED_NOT_FIXES  # noqa: E402

FIXY = re.compile(r"\b(fix|fixe[sd]|wrong|flicker|flash|stuck|missing|missed|glitch|broke|broken|regress|no longer|stray|bug|"
                  r"issue #\d+|instead of|lost|too late|too early|false|never|failed|fails|leftover|half-drawn|blink|cut off|"
                  r"didn't|doesn't|wasn't|isn't|not the|again)\b", re.I)
NOT_FIXES = re.compile(r"^(Code cleanup|Move |Gather |Split |Wire |The module|second\.c:|emu\.c:|Release|Final dev build)", re.I)


def main():
	ap = argparse.ArgumentParser()
	ap.add_argument("--since")
	ap.add_argument("--all", action="store_true")
	a = ap.parse_args()
	args = ["git", "-C", ROOT, "log", "--no-merges", "--date=short", "--format=%x1e%h%x1f%ad%x1f%s%x1f%b"]
	if a.since:
		args.append("--since=" + a.since)
	log = subprocess.run(args + ["--", "src/profiles.c"], capture_output=True, text=True, errors="replace").stdout
	known = {h.split("/")[0] for h in FIXES} | REVIEWED_NOT_FIXES
	for rec in log.split("\x1e")[1:]:
		h, d, s, b = rec.split("\x1f", 3)
		if NOT_FIXES.search(s) or not FIXY.search(s + " " + b[:600]):
			continue
		done = any(h.startswith(k) or k.startswith(h) for k in known)
		if done and not a.all:
			continue
		body = re.sub(r"\s+", " ", b).strip()[:240]
		print("%s %s %s%s\n    %s" % (h[:8], d, "[read] " if done else "", s, body))


if __name__ == "__main__":
	main()
