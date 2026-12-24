#!/usr/bin/env python3
"""How likely each game's rules are to break where the regression cases don't look.

    tools/rule_risk.py                     every game: the table, build/rule-risk/report.md and .json
    tools/rule_risk.py fire-emblem         one game in detail
    tools/rule_risk.py --methods           the detection methods ranked by how often they broke
    tools/rule_risk.py --validate          leave-one-game-out check of the score against history
    tools/rule_risk.py --rules             every rule, most exposed first
    tools/rule_risk.py --regress-report D  measured capture times from a regress.py report folder
                                           (default build/regress: each case's gba-ds.log)

The score is an estimate, not a test. It reads four things:

1. What each game's profile leans on (src/profiles.c: the profile entry, its region
   variant and every function, table and #define reachable from them), counted by
   detection method: RAM bytes read as a mode or flag, display-register signatures,
   screen pixels, sprite rules, fixed geometry, the hidden copy's button macros,
   frame timings, values derived from memory structures, live copies, the logo recipe.
2. How often each method has broken before: tools/rulerisk/fix_history.py, every rule
   fix in the commit history classified by hand (method and failure mode). A method's
   hazard is its fixes over its uses in today's profiles, smoothed toward the mean.
3. Smells the history points at: exact register values, single-value mode bytes,
   sprite boxes cut close to the screen's edges, regions with moved addresses and
   no cases of their own, long macros, hard-wired frame waits.
4. How well the game is covered and patched: cases per rule, releases with cases,
   "Not covered yet" items, edge-case clauses in the rules, the game's own fixes and
   how many of them reached the owner or players first.

See docs/RULE-RISK.md for the model, its weights and what it can't see.
"""

import argparse
import collections
import glob
import json
import math
import os
import re
import statistics
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools", "rulerisk"))
from fix_history import FIXES, FIX_DETAIL  # noqa: E402
from device_rounds import ROUNDS  # noqa: E402

METHODS = ["RAM", "REG", "PIX", "OAM", "GEO", "MAC", "TIM", "VIRT", "COPY", "LOGO"]
METHOD_NAMES = {
	"RAM": "RAM byte read as a mode / flag",
	"REG": "display-register signature",
	"PIX": "screen pixels and colours",
	"OAM": "sprite rules (tile, palette, box)",
	"GEO": "fixed geometry (rows, rects, layer roles)",
	"MAC": "hidden copy's button macro",
	"TIM": "frame timing, settle, grace",
	"VIRT": "values derived from memory structures",
	"COPY": "live copies (twins, climb, workers)",
	"LOGO": "logo extraction recipe",
}
FAILURE_NAMES = {
	"OVERLOAD": "value or shape also occurs elsewhere (false positive)",
	"INCOMPLETE": "target context has an unseen value (false negative)",
	"WRONGVAR": "location isn't what it was taken for",
	"STICKY": "value stays set after first use",
	"REGION": "another release differs",
	"RANGE": "box, row or tile range too tight",
	"RACE": "a frame early or late, transient missed",
	"NAV": "macro's menu / cursor / save assumption",
	"EXACT": "exact match where part varies harmlessly",
	"CONTENT": "depends on party, save, weather, animation, patch",
}


def check_history():
	"""Every entry of fix_history.py uses the codes above: one that doesn't is left out of the tables, or stops them."""
	bad = ["  %s (%s): %s" % (h, slug, ", ".join(["no method %s" % m] * (m not in METHOD_NAMES)
	                                             + ["no failure mode %s" % fm] * (fm not in FAILURE_NAMES)))
	       for h, (slug, m, fm) in FIXES.items() if m not in METHOD_NAMES or fm not in FAILURE_NAMES]
	bad += ["  %s: in FIX_DETAIL, not in FIXES" % h for h in FIX_DETAIL if h not in FIXES]
	if bad:
		sys.exit("rule_risk.py: tools/rulerisk/fix_history.py has entries it doesn't know (the codes are at the top of that file):\n"
		         + "\n".join(bad))


check_history()


# ------------------------------------------------------------------ C source

def strip_comments(src):
	"""Comments blanked (lengths kept, so offsets stay); strings skipped over whole."""
	out, i, n = [], 0, len(src)
	while i < n:
		c = src[i]
		if src.startswith("/*", i):
			j = src.find("*/", i + 2)
			j = n if j < 0 else j + 2
			out.append(re.sub(r"[^\n]", " ", src[i:j]))
			i = j
		elif src.startswith("//", i):
			j = src.find("\n", i)
			j = n if j < 0 else j
			out.append(" " * (j - i))
			i = j
		elif c == '"' or c == "'":
			j = i + 1
			while j < n and src[j] != c:
				j += 2 if src[j] == "\\" else 1
			out.append(src[i:j + 1])  # kept: the codes and titles are strings
			i = j + 1
		else:
			out.append(c)
			i += 1
	return "".join(out)


def match_brace(s, i):
	"""s[i] == '{': the index of its closing brace."""
	depth = 0
	for j in range(i, len(s)):
		if s[j] == "{":
			depth += 1
		elif s[j] == "}":
			depth -= 1
			if depth == 0:
				return j
	return len(s) - 1


def top_level_symbols(code):
	"""name -> text for every function, static table and #define at the file's top level."""
	syms = {}
	# #defines (with continuation lines)
	for m in re.finditer(r"^#define\s+(\w+)(?:\([^)]*\))?((?:.*\\\n)*.*)$", code, re.M):
		syms.setdefault(m.group(1), m.group(0))
	i, n = 0, len(code)
	while i < n:
		m = re.compile(r"^(?!#)[A-Za-z_][^;{}()]*?\b(\w+)\s*(\([^;{]*?\))?\s*(?:\[[^\]]*\]\s*)*(=\s*)?\{", re.M).search(code, i)
		if not m:
			break
		start = m.start()
		b = m.end() - 1
		e = match_brace(code, b)
		name = m.group(1)
		if name not in ("struct", "enum", "union"):
			syms[name] = code[start:e + 1]
		i = e + 1
	return syms


def split_initializers(body):
	"""The top-level {...} items of an array initializer's body."""
	items, i = [], 0
	while True:
		j = body.find("{", i)
		if j < 0:
			break
		e = match_brace(body, j)
		items.append(body[j:e + 1])
		i = e + 1
	return items


IDENT = re.compile(r"\b[A-Za-z_]\w*\b")


class Profiles:
	def __init__(self, path):
		raw = open(path, encoding="utf-8").read()
		self.code = strip_comments(raw)
		self.syms = top_level_symbols(self.code)
		self.entries = {}   # code -> entry text
		self.variants = {}  # code -> (base, memShift, patch fn)
		self._entries()
		self._variants()

	def _entries(self):
		m = re.search(r"static const MapProfile profiles\[\]\s*=\s*\{", self.code)
		b = m.end() - 1
		body = self.code[b + 1:match_brace(self.code, b)]
		# macro profiles (PK_PROFILE(...) lines): the macro's body plus the line
		macro_bodies = {}
		for mm in re.finditer(r"#define\s+(\w+)\(([^)]*)\)\s*\\\n((?:.*\\\n)*.*)", body):
			macro_bodies[mm.group(1)] = mm.group(3)
		for name, mb in macro_bodies.items():
			for call in re.finditer(r"^\s*" + name + r"\((.*)\)\s*$", body, re.M):
				for code in re.findall(r'"([A-Z0-9]{4}|[gc][0-9a-z]{3})"', call.group(1)):
					self.entries[code] = mb + "\n" + call.group(0)
		body = re.sub(r"#define[^\n]*(?:\\\n[^\n]*)*", "", body)
		for item in split_initializers(body):
			cm = re.search(r"\.codes\s*=\s*\{([^}]*)\}", item)
			if not cm:
				continue
			for code in re.findall(r'"([A-Z0-9]{4}|[gc][0-9a-z]{3})"', cm.group(1)):
				self.entries[code] = item

	def _variants(self):
		t = self.syms.get("variants", "")
		for m in re.finditer(r'\{\s*"(\w{4})"\s*,\s*"(\w{4})"\s*,\s*([^,]+?)\s*,\s*(\w+)\s*\}', t):
			self.variants[m.group(1)] = (m.group(2), m.group(3).strip(), None if m.group(4) == "NULL" else m.group(4))

	def reach(self, roots_text, stop=frozenset()):
		"""Symbols reachable from the text (identifiers that name top-level symbols)."""
		seen, todo = set(), [roots_text]
		while todo:
			t = todo.pop()
			for name in set(IDENT.findall(t)):
				if name in self.syms and name not in seen and name not in stop:
					seen.add(name)
					todo.append(self.syms[name])
		return seen


# ------------------------------------------------------------------ the rules files

def read_rules_files():
	games = {}
	for path in sorted(glob.glob(os.path.join(ROOT, "docs", "games", "*.md"))):
		slug = os.path.basename(path)[:-3]
		if slug == "README":
			continue
		text = open(path, encoding="utf-8").read()
		title = text.splitlines()[0].lstrip("# ").strip()
		rel = re.search(r"^\| Releases \|(.*)$", text, re.M)
		codes = re.findall(r"`([A-Z0-9]{4}|[gc][0-9a-z]{3})`", rel.group(1)) if rel else []
		rules = re.findall(r"^\*\*([A-Z0-9]+-\d+[a-z]?)\.\s*(.*?)\*\*(.*)$", text, re.M)
		live = [(rid, head, rest) for rid, head, rest in rules if "retired" not in (head + rest[:80]).lower()]
		edge_words = r"\b(except|unless|but|instead|apart from|only (?:when|while|if)|as long as|other than|not (?:when|while)|even (?:when|if)|until|(?:also|too)\b)"
		edges = sum(len(re.findall(edge_words, head + rest, re.I)) for _, head, rest in live)
		rule_edges = {rid: len(re.findall(edge_words, head + rest, re.I)) for rid, head, rest in live}
		rule_heads = {rid: head.strip().rstrip(".") for rid, head, rest in live}
		words = sum(len((head + rest).split()) for _, head, rest in live)
		sec = lambda name: re.search(r"^## " + name + r"\s*\n(.*?)(?=^## |\Z)", text, re.M | re.S)
		nc = sec("Not covered yet")
		ki = sec("Known issues")
		bullets = lambda m: len(re.findall(r"^- ", m.group(1), re.M)) if m else 0
		byhand = len(re.findall(r"\*By hand", text))
		games[slug] = dict(slug=slug, title=title, codes=codes, rules=[r[0] for r in live],
		                   rule_edges=rule_edges, rule_heads=rule_heads,
		                   retired=len(rules) - len(live), edges=edges, rule_words=words,
		                   not_covered=bullets(nc), known_issues=bullets(ki), by_hand=byhand)
	return games


def read_cases(games):
	for slug, g in games.items():
		path = os.path.join(ROOT, "tests", "regress", slug + ".json")
		cases = []
		if os.path.exists(path):
			d = json.load(open(path, encoding="utf-8"))
			cases = d.get("cases", d) if isinstance(d, dict) else d
		g["cases"] = len(cases)
		roms = collections.Counter(c.get("rom", "")[:4] for c in cases if c.get("rom"))
		g["case_roms"] = dict(roms)
		cited = set()
		per_rule = collections.defaultdict(lambda: dict(cases=0, checks=0, roms=set()))
		for c in cases:
			cited.update(c.get("rules", []))
			for r in set(c.get("rules", [])):
				per_rule[r]["cases"] += 1
				per_rule[r]["roms"].add(c.get("rom", "")[:4])
			for chk in c.get("checks", []):
				if chk.get("rule"):
					cited.add(chk["rule"])
					per_rule[chk["rule"]]["checks"] += 1
		g["per_rule"] = {r: dict(cases=v["cases"], checks=v["checks"], roms=sorted(v["roms"])) for r, v in per_rule.items()}
		g["rules_cited"] = len([r for r in g["rules"] if r in cited])
		g["checks"] = sum(len(c.get("checks", [])) for c in cases)
		# cases that load a state (a moment of play) rather than a logo or menu
		g["state_cases"] = sum(1 for c in cases if c.get("state"))


# ------------------------------------------------------------------ features

HEX8 = r"0x[0-9A-Fa-f]{8}"
RAMADDR = re.compile(r"\b0x0[23][0-9A-Fa-f]{6}\b")
IOADDR = re.compile(r"\b0x0400[0-9A-Fa-f]{4}\b")


def count_features(text, entry, variant):
	"""Counts per detection method in a game's footprint (comment-free C)."""
	f = collections.Counter()
	ram = set(a.lower() for a in RAMADDR.findall(text))
	f["RAM"] = len(ram)
	# a MemProbe in an entry: { 0x0xxxxxxx, mask, value, size ...}
	probes = re.findall(r"\{\s*(" + HEX8 + r"|\w+)\s*,\s*(0x[0-9A-Fa-f]+|\w+)\s*,\s*([^,{}]+?)\s*,\s*([124])\s*(,[^{}]*)?\}", entry)
	memprobes = [p for p in probes if not re.match(r"0x0400", p[0], re.I)]
	regprobes = [p for p in probes if re.match(r"0x0400", p[0], re.I)]
	f["REG"] = len(set(IOADDR.findall(text))) + len(re.findall(r"\bemu_io16\s*\(", text)) // 2 + len(regprobes)
	# Probe { x, y, 0xRRGGBB } and colour literals compared in code
	pix = len(re.findall(r"\{\s*-?\d+\s*,\s*-?\d+\s*,\s*0x[0-9A-Fa-f]{6}\s*\}", text))
	colours = len(set(re.findall(r"\b0x[0-9A-Fa-f]{6}\b", text)))
	f["PIX"] = pix + colours // 4
	# SpriteRule { x0, y0, x1, y1, tmin, tmax, prio [, ...] }
	n = r"\s*-?(?:\d+|0x[0-9A-Fa-f]+|[A-Z_]\w*)\s*"
	srules = re.findall(r"\{" + n + "," + n + "," + n + "," + n + "," + n + "," + n + "," + n + r"(?:,[^{}]*)?\}", text)
	f["OAM"] = len(srules) + len(re.findall(r"\b(?:emu_oam_read|emu_hide_sprites)\s*\(", text))
	# rects of 4 numbers, crop / tight / rows / maxY fields
	rects = len(re.findall(r"\{\s*-?\d+\s*,\s*-?\d+\s*,\s*-?\d+\s*,\s*-?\d+\s*\}", text))
	fields = len(re.findall(r"\.(?:crop_[xywh]|tight_[xywh]|rows|maxY|minY|bgMask|bgPrioBelow|underLayers|captureLayers|hudRow|backdropRows)\s*=", text))
	f["GEO"] = rects + fields // 2 + len(re.findall(r"\bemu_layers\s*\(", text)) // 2
	keys = len(re.findall(r"\bK_[A-Z]+\b", text))
	f["MAC"] = keys
	waits = len(re.findall(r"\bemu_frame(?:_blind)?\s*\(", text))
	f["TIM"] = waits // 2 + len(re.findall(r"\.(?:settleMax|stableFrames|openWithin|onLost|settle|dropAfter|interval|wait2?|at)\s*=", text))
	f["VIRT"] = len(re.findall(r"\bvirt\s*=", text)) * 3 + len(re.findall(r"0xF0000[0-9A-Fa-f]{3}\b|_V_[A-Z]+", text)) // 2
	f["COPY"] = (len(re.findall(r"\.(?:tall|climb)\s*=|\.live\s*=\s*\{\s*\.|liveView\s*=|\bpthread_create\b|\bemu_open\s*\(", text)) * 4
	             + len(re.findall(r"\.(?:nop|jump|carry|patch|shift)\s*=", text)))
	f["LOGO"] = 1 + len(re.findall(r"\.(?:steps|edgeClear|shadow|mask|lowFrom|objMaxY|hide|patch)\s*=", entry)) // 2

	s = {}
	# smells
	s["exact_reg"] = sum(1 for p in regprobes if p[1].lower() in ("0xffff", "0xffffffff") and not p[4]) + \
		len(re.findall(r"emu_io16\s*\([^)]*\)\s*==\s*0x[0-9A-Fa-f]{3,4}\b", text))
	s["single_value"] = sum(1 for p in memprobes if not p[4] or "true" not in p[4]) + \
		len(re.findall(r"emu_read(?:8|16)\s*\([^)]*\)\s*==\s*(?:0x[0-9A-Fa-f]+|\d+)", text))
	s["ranged"] = sum(1 for p in memprobes if p[4] and "true" in p[4])
	s["tight_boxes"] = sum(1 for r in srules if re.match(r"\{\s*(-?\d+)", r) and int(re.match(r"\{\s*(-?\d+)", r).group(1)) > -32
	                       and int(re.match(r"\{\s*(-?\d+)", r).group(1)) < 0)
	s["frame_waits"] = waits
	s["mem_shift"] = 1 if variant and variant[1] not in ("0",) else 0
	s["region_patch"] = 1 if variant and variant[2] else 0
	s["loc"] = len([l for l in text.splitlines() if l.strip()])
	s["ifs"] = len(re.findall(r"\bif\s*\(", text))
	# values a location is compared against one by one: each beyond the first is a case caught by hand
	cmp = collections.defaultdict(set)
	for lhs, rhs in re.findall(r"((?:emu_read(?:8|16|32)|emu_io16)\s*\([^()]*\)|\b[a-z_]\w*(?:->\w+|\.\w+|\[\w+\])?)\s*[!=]=\s*(0x[0-9A-Fa-f]+|\d+|[A-Z][A-Z0-9_]+)\b", text):
		if lhs in ("i", "n", "j", "k", "x", "y", "w", "h", "rc", "err", "ok", "frame", "frames"):
			continue
		cmp[re.sub(r"\s+", "", lhs)].add(rhs.lower())
	for addr, mask, val, size, rest in probes:
		cmp["probe:" + addr.lower() + "/" + mask.lower()].add(val.strip().lower())
	s["enumerated"] = sum(len(v) - 1 for v in cmp.values() if len(v) > 1)
	s["override_fields"] = len(re.findall(r"\.(?:logoIf|logoIfOr|logoIfLast|stay|keep|offAfter|freeze|drop|combatOr|mirrorOr|hideWhen|swallow|openAltIf|emptyIsOff|plain|noObj|pre)\s*=", text))
	return f, s


def is_fix_message(subject):
	return re.search(r"\b(fix|no longer|again|stray|instead of|stays|wrong|flicker|missing|never|didn't|isn't|not the)\b", subject, re.I)


# ------------------------------------------------------------------ history

def history_by_game():
	fixes = collections.defaultdict(list)
	for h, (slug, m, fm) in FIXES.items():
		# the whole key ("6f84e216/2"): a commit with several fixes is weighed fix by fix, each by
		# its own FIX_DETAIL; readers that want the commit take h[:8]
		fixes[slug].append((h, m, fm))
	return fixes


def discovery(commits):
	"""hash -> 'player' / 'owner' / 'dev', from the commit's own words."""
	out = {}
	for c in commits:
		t = (c["s"] + " " + c["b"]).lower()
		if re.search(r"player'?s?\b|issue #\d+", t):
			out[c["h"]] = "player"
		elif re.search(r"owner|device|bug report", t):
			out[c["h"]] = "owner"
		else:
			out[c["h"]] = "dev"
	return out


def git_commits():
	import subprocess
	fmt = "%x1e%h%x1f%ad%x1f%s%x1f%b"
	log = subprocess.run(["git", "-C", ROOT, "log", "--no-merges", "--date=short", "--format=" + fmt, "--",
	                      "src/profiles.c", "docs/games"], capture_output=True, text=True, errors="replace").stdout
	out = []
	for rec in log.split("\x1e")[1:]:
		h, d, s, b = rec.split("\x1f", 3)
		out.append(dict(h=h[:8], d=d, s=s, b=b))
	return out


def first_seen(games):
	"""slug -> the day one of its codes first appeared in src/profiles.c (or its rules file did)."""
	import subprocess
	out = {}
	for slug, g in games.items():
		days = []
		for code in list(dict.fromkeys(g["codes"]))[:3]:
			r = subprocess.run(["git", "-C", ROOT, "log", "--format=%ad", "--date=short", '-S"%s"' % code, "--", "src/profiles.c"],
			                   capture_output=True, text=True).stdout.split()
			days += r[-1:]
		r = subprocess.run(["git", "-C", ROOT, "log", "--format=%ad", "--date=short", "--diff-filter=A", "--",
		                    "docs/games/%s.md" % slug], capture_output=True, text=True).stdout.split()
		days += r[-1:]
		out[slug] = min(days) if days else None
	return out


# ------------------------------------------------------------------ measured responsiveness

def measured(report_dir, games):
	"""slug -> capture frames (median, p90) and the failed share, from a regress.py run's report folder
	(each case's gba-ds.log, written with GBADS_DEBUG: "capture: N ms, F frames[: why not]")."""
	if not report_dir or not os.path.isdir(report_dir):
		return {}
	per = collections.defaultdict(lambda: dict(frames=[], ok=0, failed=0, cancelled=0, cases=0, reasons=collections.Counter()))
	for slug in games:
		path = os.path.join(ROOT, "tests", "regress", slug + ".json")
		if not os.path.exists(path):
			continue
		d = json.load(open(path, encoding="utf-8"))
		for c in (d.get("cases", []) if isinstance(d, dict) else d):
			log = os.path.join(report_dir, c["id"], "gba-ds.log")
			# (read in one step, not checked first: a regress.py run going at the same time removes each
			# case's folder and copies it again as the case ends, so a log seen a moment ago can be gone)
			try:
				with open(log, errors="replace") as f:
					text = f.read()
			except OSError:
				continue
			p = per[slug]
			p["cases"] += 1
			for m in re.finditer(r"^capture: (\d+) ms, (\d+) frames(.*)$", text, re.M):
				tail = m.group(3)
				if "called off" in tail:
					p["cancelled"] += 1
				elif tail.startswith(":"):
					p["failed"] += 1
					p["reasons"][tail[1:].strip()[:60]] += 1
				else:
					p["ok"] += 1
					p["frames"].append(int(m.group(2)))
	out = {}
	for slug, p in per.items():
		fr = sorted(p["frames"])
		tries = p["ok"] + p["failed"]
		out[slug] = dict(cases=p["cases"], captures=p["ok"],
		                 median_frames=statistics.median(fr) if fr else None,
		                 p90_frames=fr[int(0.9 * (len(fr) - 1))] if fr else None,
		                 failed_share=round(p["failed"] / tries, 3) if tries else None,
		                 cancelled=p["cancelled"], reasons=p["reasons"].most_common(3))
	return out


# ------------------------------------------------------------------ the model

def kind_of(entry, feats):
	"""How the second screen is made: per frame (HUD split, copies) or by capture on the hidden copy."""
	has = lambda f: re.search(r"\." + f + r"\s*=", entry)
	if has("tall") or has("climb"):
		return "live copy"
	capture = has("open") or has("compose") or has("composePages") or has("liveView") or has("pick")
	if has("hud"):
		return "per frame + capture" if capture else "per frame"
	if capture:
		return "capture"
	if has("snap"):
		return "snapshot"
	return "logo"


def static_latency(entry, text):
	"""Frames from a change in play to a new picture, estimated from the profile: the room key's 3
	frames, the macro's waits, the settle and stable frames; per-frame kinds are 1."""
	steps = sum(int(x) for x in re.findall(r"\{\s*K_[A-Z_|\s]+,\s*(\d+)\s*\}", entry))
	settle = re.search(r"\.settleMax\s*=\s*(\d+)", entry)
	stable = re.search(r"\.stableFrames\s*=\s*(\d+)", entry)
	waits = sum(int(x) for x in re.findall(r"\bemu_frame(?:_blind)?\s*\([^,()]*,\s*(\d+)\s*\)", text)[:40])
	interval = re.search(r"\.interval\s*=\s*(\d+)", entry)
	return dict(macro=steps, settle=int(settle.group(1)) if settle else 0, stable=int(stable.group(1)) if stable else 0,
	            code_waits=waits, interval=int(interval.group(1)) if interval else 60)


def hazards(games):
	"""Per method: fixes in history over uses in today's profiles, smoothed (empirical Bayes)."""
	uses, using = collections.Counter(), collections.Counter()
	for g in games.values():
		uses.update(g["features"])
		using.update(m for m, v in g["features"].items() if v)
	fixes = collections.Counter(m for _, m, _ in FIXES.values())
	total_f, total_u = sum(fixes.values()), sum(uses.values())
	mean = total_f / total_u
	k = 20.0  # prior weight, in uses
	return {m: dict(fixes=fixes[m], uses=uses[m], games=using[m], raw=(fixes[m] / uses[m]) if uses[m] else None,
	                rate=(fixes[m] + k * mean) / (uses[m] + k)) for m in METHODS}, mean


def static_parts(g, hz):
	"""The static model: exposure (uses x hazards), smells and patchwork. Its product is what
	--validate checks against each game's own fix rate."""
	f, s = g["features"], g["smells"]
	exposure = sum(f[m] * hz[m]["rate"] for m in METHODS)
	smell = (1.0 + 0.06 * s["single_value"] + 0.15 * s["tight_boxes"] + 0.05 * s["exact_reg"]
	         + 0.10 * s["region_patch"] + 0.01 * min(f["MAC"], 40) + 0.005 * min(s["frame_waits"], 60))
	smell /= 1.0 + 0.05 * s["ranged"]
	nrules = max(1, len(g["rules"]))
	patchwork = (g["edges"] / nrules) + 0.5 * s["override_fields"] / nrules + 0.3 * g["not_covered"] + 0.2 * s["enumerated"] / nrules
	return exposure, smell, patchwork


def static_rate(g, hz):
	exposure, smell, patchwork = static_parts(g, hz)
	return exposure * smell * (1 + 0.08 * patchwork)


# How a game's faults come to light: the owner plays a new game hard in its first days, so the share
# of what play will find that has been found by age a is Q_MAX * (1 - exp(-a / TAU)). TAU is fitted
# (maximum likelihood, allowing for each game's age) to the days between a game's arrival and each
# fix reported from outside the cases: 5.4 days. Q_MAX, the share play finds at all, can't be
# fitted from fixes alone; 0.75 is a judgment (players reported 21 of the 94 escapes, often weeks on).
TAU = 5.4
Q_MAX = 0.75
PRIOR_SHAPE = 2.0  # how far a game's own record can move it from its static estimate
# Where a game's device rounds are recorded (device_rounds.py), each round finds this share of what
# play will find: a day's share by TAU, since the owner tested a new game about once a day
# while TAU was fitted. The game's share found is the larger of its rounds' and its age's.
ROUND_SHARE = 1 - math.exp(-1 / TAU)
# How much a fixed fault still says about the code as it is now (the Gamma prior's update): the
# fix changed the code it was found in. A sturdy fix (the rule leans on something sturdier now)
# leaves less of it than a patch (the same method widened or extended); a fix whose rule broke
# again later was fragile after all and counts whole. Judgments, checked by the back-test
# (docs/RULE-RISK.md), not fitted.
FIX_WEIGHT = {"sturdy": 0.3, "patch": 0.7, "fragile": 1.0}
STURDY_MODES = {"WRONGVAR", "STICKY", "NAV"}


def fix_kind(h, fm, later_rules):
	"""'sturdy', 'patch' or 'fragile' for the fix h (failure mode fm); later_rules: the rules
	fixed again after it."""
	d = FIX_DETAIL.get(h, {})
	if d.get("rule") and d["rule"] in later_rules:
		return "fragile"
	if d.get("fix") in ("sturdy", "patch"):
		return d["fix"]
	return "sturdy" if fm in STURDY_MODES else "patch"


def score(games, hz, found_total):
	"""Each game's expected rule faults the cases don't catch (latent faults, thinned by play),
	the chance there's at least one, and a 0-100 score (higher: more fragile)."""
	for g in games.values():
		exposure, smell, patchwork = static_parts(g, hz)
		nrules = max(1, len(g["rules"]))
		cases_per_rule = g["cases"] / nrules
		cited = g["rules_cited"] / nrules
		ncodes = max(1, len(g["codes"]))
		coverage = 0.5 * min(1.0, cases_per_rule / 2.0) + 0.3 * cited + 0.2 * (1 - g["regions_thin"] / ncodes)
		# blind spots history can't show: releases with moved addresses or their own patch and few
		# cases (the owner plays the USA releases; 12 of the fixes were regional)
		blind = 1 + 0.35 * g["regions_moved_thin"] + 0.1 * (g["regions_thin"] - g["regions_moved_thin"])
		g["parts"] = dict(exposure=round(exposure, 3), smell=round(smell, 2), coverage=round(coverage, 2),
		                  patchwork=round(patchwork, 2), blind=round(blind, 2))
		# coverage is a judgment call, not fitted: cases are written after fixes, so in history
		# more cases go with more fixes; going forward a tested context is one fewer blind one
		g["static"] = static_rate(g, hz) * blind * (1.0 - 0.4 * coverage)
		g["found_share"] = Q_MAX * (1 - math.exp(-max(0, g["age_days"] or 0) / TAU))
		g["rounds"] = len(ROUNDS.get(g["slug"], []))
		g["clean_rounds"] = sum(1 for r in ROUNDS.get(g["slug"], []) if not r[2])
		if g["rounds"]:
			g["found_share"] = max(g["found_share"], Q_MAX * (1 - (1 - ROUND_SHARE) ** g["rounds"]))
		# how thoroughly it has been tried: half its cases' coverage, half the share of what play
		# would find that it has been played enough to find
		g["tested"] = round(100 * (0.5 * coverage + 0.5 * g["found_share"] / Q_MAX))
	# scale the static estimates so what they say play should have found adds up to what it found
	c = found_total / (sum(g["static"] * g["found_share"] for g in games.values()) or 1)
	for g in games.values():
		m = c * g["static"]  # latent faults expected from the profile alone
		q = g["found_share"]
		a = PRIOR_SHAPE + g["evidence"]
		b = PRIOR_SHAPE / m + q
		g["expected_total"] = a / b
		g["remaining"] = a / b * (1 - q)
		# P(at least one left) = 1 - E[exp(-mu (1 - q))], mu ~ Gamma(a, b)
		g["p_remaining"] = 1 - (b / (b + 1 - q)) ** a
	vals = sorted(g["remaining"] for g in games.values())
	lo, hi = math.log(vals[0]), math.log(vals[-1])
	for g in games.values():
		# score: the game's place among the games and its size on a log scale, half each
		pct = vals.index(g["remaining"]) / max(1, len(vals) - 1)
		mag = (math.log(g["remaining"]) - lo) / (hi - lo or 1)
		g["score"] = round(100 * (0.5 * pct + 0.5 * mag))
		g["grade"] = "A" if g["score"] < 20 else "B" if g["score"] < 40 else "C" if g["score"] < 60 else "D" if g["score"] < 80 else "E"


# ------------------------------------------------------------------ build everything

def build(report_dir=None):
	prof = Profiles(os.path.join(ROOT, "src", "profiles.c"))
	games = read_rules_files()
	read_cases(games)
	commits = git_commits()
	disc = discovery(commits)
	fixes = history_by_game()
	added = first_seen(games)
	today = max(c["d"] for c in commits)
	import datetime
	dt = lambda s: datetime.date.fromisoformat(s)

	# each game's roots: its codes' entries and variants' patch functions
	roots = {}
	for slug, g in games.items():
		texts = []
		for code in g["codes"]:
			base = prof.variants.get(code, (code, "0", None))
			if code in prof.entries:
				texts.append(prof.entries[code])
			elif base[0] in prof.entries:
				texts.append(prof.entries[base[0]])
			if base[2]:
				texts.append(prof.syms.get(base[2], base[2]))
		# a compilation picks a variant's profile while the game runs (Game Boy Wars Advance 1+2, MOTHER 1+2)
		for t in list(texts):
			pm = re.search(r"\.pick\s*=\s*(\w+)", t)
			for code in re.findall(r'"([A-Z0-9]{4}|[gc][0-9a-z]{3})"', prof.syms.get(pm.group(1), "")) if pm else []:
				v = prof.variants.get(code, (code, "0", None))
				texts.append(prof.entries.get(code, prof.entries.get(v[0], "")))
				if v[2]:
					texts.append(prof.syms.get(v[2], ""))
		roots[slug] = "\n".join(dict.fromkeys(texts))
	# how many games reach each symbol: helpers shared by many are the module's, not the game's
	reach = {slug: prof.reach(t) for slug, t in roots.items()}
	users = collections.Counter(s for r in reach.values() for s in r)
	for slug, g in games.items():
		own = sorted(s for s in reach[slug] if users[s] <= 4)
		text = roots[slug] + "\n" + "\n".join(prof.syms[s] for s in own)
		variant = None
		for code in g["codes"]:
			if code in prof.variants:
				v = prof.variants[code]
				if v[1] != "0" or v[2]:
					variant = v
		g["has_profile"] = bool(roots[slug].strip())
		feats, smells = count_features(text, roots[slug], variant)
		g["features"] = dict(feats)
		g["smells"] = smells
		g["symbols"] = len(own)
		g["kind"] = kind_of(roots[slug], feats) if g["has_profile"] else "none"
		g["latency"] = static_latency(roots[slug], text)
		moved = [c for c in g["codes"] if c in prof.variants and (prof.variants[c][1] != "0" or prof.variants[c][2])]
		g["regions_moved"] = moved
		g["codes"] = list(dict.fromkeys(g["codes"]))
		thin = max(2, 0.1 * sum(g["case_roms"].values()))
		g["regions_thin"] = len([c for c in g["codes"][1:] if g["case_roms"].get(c, 0) < thin])
		g["regions_moved_thin"] = len([c for c in moved if g["case_roms"].get(c, 0) < thin])
		fx = fixes.get(slug, [])
		g["fixes"] = fx
		g["escaped"] = sum(1 for h, _, _ in fx if disc.get(h[:8], "dev") != "dev")
		# what the escapes still say about the code as it is: each weighed by how it was fixed
		dates = {c["h"]: c["d"] for c in commits}
		g["fix_kinds"] = {}
		for h, _, fm in fx:
			if disc.get(h[:8], "dev") == "dev":
				continue
			d = FIX_DETAIL.get(h, {})
			later = {FIX_DETAIL.get(h2, {}).get("rule") for h2, _, _ in fx
			         if h2 != h and dates.get(h2[:8], "") > dates.get(h[:8], "")} - {None}
			g["fix_kinds"][h] = fix_kind(h, fm, later)
		g["evidence"] = sum(FIX_WEIGHT[k] for k in g["fix_kinds"].values())
		g["added"] = added.get(slug)
		g["age_days"] = (dt(today) - dt(added[slug])).days if added.get(slug) else None
		g["commits"] = sum(1 for c in commits if re.search(r"\b" + re.escape(g["title"].split(":")[0].split("(")[0].strip()), c["s"]))
	games = {k: v for k, v in games.items() if v["has_profile"]}
	hz, mean = hazards(games)
	found = sum(g["escaped"] for g in games.values())
	if not found:
		# the fixes are read from the commit history: a shallow clone has too little of it
		import subprocess
		shallow = subprocess.run(["git", "-C", ROOT, "rev-parse", "--is-shallow-repository"],
		                         capture_output=True, text=True).stdout.strip() == "true"
		sys.exit("rule_risk.py: no rule fixes found in the commit history"
		         + (" (this clone is shallow)" if shallow else "")
		         + ". It needs the history: git fetch --depth=3000 origin dev")
	score(games, {m: hz[m] for m in METHODS}, found)
	meas = measured(report_dir, games)
	for slug, g in games.items():
		g["measured"] = meas.get(slug)
	return games, hz, disc


# ------------------------------------------------------------------ reports

def method_table(hz):
	fail_by_method = collections.defaultdict(collections.Counter)
	for _, m, fm in FIXES.values():
		fail_by_method[m][fm] += 1
	rows = sorted(METHODS, key=lambda m: -hz[m]["rate"])
	out = ["| Rank | Method | Fixes | Games using it | Fixes per game using it | Uses today | Fixes per 100 uses | Smoothed hazard | Main failure modes |",
	       "|---|---|---|---|---|---|---|---|---|"]
	for i, m in enumerate(rows, 1):
		h = hz[m]
		modes = ", ".join("%s %d" % (k.lower(), v) for k, v in fail_by_method[m].most_common(3))
		raw = "%.1f" % (100 * h["raw"]) if h["raw"] is not None else "-"
		out.append("| %d | %s | %d | %d | %.2f | %d | %s | %.3f | %s |" % (i, METHOD_NAMES[m], h["fixes"], h["games"], h["fixes"] / max(1, h["games"]), h["uses"], raw, h["rate"], modes))
	return "\n".join(out)


def failure_table():
	c = collections.Counter(fm for _, _, fm in FIXES.values())
	out = ["| Failure mode | Fixes | What it is |", "|---|---|---|"]
	for fm, n in c.most_common():
		out.append("| %s | %d | %s |" % (fm.lower(), n, FAILURE_NAMES[fm]))
	return "\n".join(out)


def resp_cell(g):
	m = g.get("measured")
	if g["kind"] in ("per frame", "live copy"):
		return "every frame"
	if m and m.get("median_frames") is not None:
		return "%d f (p90 %d)" % (m["median_frames"], m["p90_frames"])
	if g["kind"] == "logo":
		return "-"
	return "~%d f est." % (3 + g["latency"]["macro"] + g["latency"]["stable"] + min(g["latency"]["settle"], 60))


def resp_tier(g):
	"""How soon a change in play shows: every frame, or a capture's frames on the hidden copy
	(measured median where a run's logs are there; 60 frames are a second of the game's time)."""
	if g["kind"] in ("per frame", "live copy"):
		return 0, "every frame"
	m = g.get("measured")
	f = m["median_frames"] if m and m.get("median_frames") is not None else None
	if f is None:
		return 9, "not measured"
	tier = "quick (under 1 s of game time)" if f < 60 else "a few seconds" if f < 180 else "slow (3 s or more)"
	return f, tier


def resp_table(games):
	rows = [g for g in games.values() if g["kind"] not in ("logo",)]
	rows.sort(key=lambda g: -resp_tier(g)[0])
	out = ["| Game | Kind | Frames per capture (median, p90) | Tries that came back empty | Most common reason | Tier |",
	       "|---|---|---|---|---|---|"]
	for g in rows:
		m = g.get("measured") or {}
		if g["kind"] in ("per frame", "live copy"):
			out.append("| %s | %s | - | - | - | every frame |" % (g["title"].split(" (")[0], g["kind"]))
			continue
		reason = m.get("reasons") or []
		out.append("| %s | %s | %s | %s | %s | %s |" % (
			g["title"].split(" (")[0], g["kind"],
			"%s, %s" % (m["median_frames"], m["p90_frames"]) if m.get("median_frames") is not None else "-",
			"%d%%" % round(100 * m["failed_share"]) if m.get("failed_share") is not None else "-",
			"%s (%d)" % tuple(reason[0]) if reason else "-", resp_tier(g)[1]))
	return "\n".join(out)


def game_table(games):
	rows = sorted(games.values(), key=lambda g: -g["score"])
	out = ["| Game | Score | Grade | Tested | Faults the cases miss (expected) | Chance of at least one | Kind | Rules | Cases | Rules cited | Releases with few cases | Fixes (reported) | Caught by hand / rule | Responsiveness | Leans most on |",
	       "|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|"]
	for g in rows:
		nr = max(1, len(g["rules"]))
		top = sorted(g["features"].items(), key=lambda kv: -kv[1] * HZ_CACHE[kv[0]]["rate"])[:2]
		lean = ", ".join("%s %d" % (k, v) for k, v in top if v)
		out.append("| %s | %d | %s | %d%% | %.2f | %d%% | %s | %d | %d | %d/%d | %d of %d | %d (%d) | %.1f | %s | %s |" % (
			g["title"].split(" (")[0], g["score"], g["grade"], g["tested"], g["remaining"], round(100 * g["p_remaining"]), g["kind"], len(g["rules"]),
			g["cases"], g["rules_cited"], nr, g["regions_thin"], len(g["codes"]), len(g["fixes"]), g["escaped"],
			(g["smells"]["enumerated"] + g["smells"]["override_fields"] + g["edges"]) / nr, resp_cell(g), lean))
	return "\n".join(out)


HZ_CACHE = {}


def detail(g):
	nr = max(1, len(g["rules"]))
	lines = ["## %s (%s)" % (g["title"], g["slug"]), "",
	         "Score %d (%s): %.2f rule faults expected that the cases don't catch, a %d%% chance of at least one (found so far: %d of an expected %.1f). Tested %d%%: %s." % (
	             g["score"], g["grade"], g["remaining"], round(100 * g["p_remaining"]), g["escaped"], g["expected_total"], g["tested"],
	             "%d device rounds recorded, %d of them clean" % (g["rounds"], g["clean_rounds"]) if g["rounds"] else "no device rounds recorded (its age stands in)"),
	         "", "| | |", "|---|---|",
	         "| Kind | %s |" % g["kind"],
	         "| Rules | %d live, %d retired; %d edge clauses (%.1f a rule); %d not covered yet; %d known issues |" % (
	             len(g["rules"]), g["retired"], g["edges"], g["edges"] / nr, g["not_covered"], g["known_issues"]),
	         "| Cases | %d (%d with a state, %d checks), %d of %d rules cited |" % (g["cases"], g["state_cases"], g["checks"], g["rules_cited"], nr),
	         "| Releases | %s; with few cases: %d; moved addresses or own patch: %s |" % (
	             ", ".join("%s (%d)" % (c, g["case_roms"].get(c, 0)) for c in g["codes"]), g["regions_thin"], ", ".join(g["regions_moved"]) or "none"),
	         "| Leans on | %s |" % ", ".join("%s %d" % (m, g["features"][m]) for m in METHODS if g["features"].get(m)),
	         "| Smells | exact register values %d, single-value mode reads %d (ranged %d), sprite boxes close to the left edge %d, frame waits in code %d |" % (
	             g["smells"]["exact_reg"], g["smells"]["single_value"], g["smells"]["ranged"], g["smells"]["tight_boxes"],
	             g["smells"]["frame_waits"]),
	         "| Caught by hand | %d values matched one by one, %d override switches (logoIf, stay, freeze...), %d edge clauses in the rules: %.1f a rule |" % (
	             g["smells"]["enumerated"], g["smells"]["override_fields"], g["edges"],
	             (g["smells"]["enumerated"] + g["smells"]["override_fields"] + g["edges"]) / nr),
	         "| Footprint | %d lines of profile code and data over %d symbols |" % (g["smells"]["loc"], g["symbols"]),
	         "| History | added %s; %d rule fixes, %d reported from outside the cases: %s |" % (
	             g["added"], len(g["fixes"]), g["escaped"], ", ".join("%s %s/%s%s" % (h, m, fm.lower(), " (%s)" % g["fix_kinds"][h] if h in g["fix_kinds"] else "") for h, m, fm in g["fixes"]) or "none"),
	         "| Responsiveness | %s; profile: macro %d f, settle up to %d f, stable %d f, refresh every %d f |" % (
	             resp_cell(g), g["latency"]["macro"], g["latency"]["settle"], g["latency"]["stable"], g["latency"]["interval"]),
	         "| Parts | exposure %.3f x smells %.2f, patchwork %.2f, coverage %.2f, regional blind spots x%.2f; found by play so far %d%% |" % (
	             g["parts"]["exposure"], g["parts"]["smell"], g["parts"]["patchwork"], g["parts"]["coverage"], g["parts"]["blind"], round(100 * g["found_share"])),
	         ""]
	m = g.get("measured")
	if m:
		lines.insert(-1, "| Measured | over its %d cases: %d captures, median %s frames of the hidden copy, p90 %s; %s of tries failed%s |" % (
			m["cases"], m["captures"], m["median_frames"], m["p90_frames"],
			"%d%%" % round(100 * m["failed_share"]) if m["failed_share"] is not None else "none",
			" (most: %s)" % "; ".join("%s x%d" % r for r in m["reasons"]) if m["reasons"] else ""))
	lines += suggestions(g)
	return "\n".join(lines)


def rules_table(games, limit=60):
	"""Every rule, most exposed first: edge clauses against the cases that cite it, in fragile games."""
	rows = []
	for g in games.values():
		for rid in g["rules"]:
			if rid.startswith("GEN"):
				continue
			pr = g["per_rule"].get(rid, dict(cases=0, checks=0, roms=[]))
			edges = g["rule_edges"].get(rid, 0)
			# a rule's exposure: its game's rate, more for each exception it carries, less for each case
			exp = g["remaining"] * (1 + 0.3 * edges) / (1 + 0.5 * min(pr["cases"], 6))
			rows.append((exp, rid, g, edges, pr))
	rows.sort(key=lambda r: -r[0])
	out = ["| Rule | Game | What | Edge clauses | Cases | Checks | Releases in its cases | Relative exposure |",
	       "|---|---|---|---|---|---|---|---|"]
	top = rows[0][0] if rows else 1
	for exp, rid, g, edges, pr in rows[:limit]:
		out.append("| %s | %s | %s | %d | %d | %d | %s | %d |" % (rid, g["title"].split(" (")[0].split(":")[0], g["rule_heads"].get(rid, "")[:60],
		                                                           edges, pr["cases"], pr["checks"], " ".join(pr["roms"]) or "-", round(100 * exp / top)))
	return "\n".join(out)


def suggestions(g):
	out = []
	s, f = g["smells"], g["features"]
	if g["regions_thin"]:
		out.append("- %d release(s) have few cases of their own%s; regions were the cause of 12 fixes." % (g["regions_thin"], " (%s with moved addresses or a patch of its own)" % g["regions_moved_thin"] if g["regions_moved_thin"] else ""))
	if s["exact_reg"]:
		out.append("- %d display-register checks compare the whole value: mask the priority / unused bits, or match the layer that matters (4 fixes were exact matches)." % s["exact_reg"])
	if s["single_value"] > 4 and s["ranged"] == 0:
		out.append("- Its mode bytes are read as single values: list every value the context takes (a range or a set), or find the game's own state variable (incomplete value lists caused 20 fixes).")
	if s["tight_boxes"]:
		out.append("- %d sprite box(es) start just off the left edge: sprites slide further at a race's end and on narrow courses (12 fixes were ranges one step too tight)." % s["tight_boxes"])
	if f.get("MAC", 0) > 20:
		out.append("- A long button macro on the hidden copy: check each step's screen before the next (menus that wrap, saves that order things otherwise, a menu left open).")
	if s["frame_waits"] > 30:
		out.append("- %d fixed frame waits in its code: wait for a state instead where one can be read (races were 18 fixes)." % s["frame_waits"])
	if g["not_covered"]:
		out.append("- %d \"Not covered yet\" item(s): each is a context the rules don't promise anything for." % g["not_covered"])
	nr = max(1, len(g["rules"]))
	if g["rules_cited"] < nr:
		out.append("- %d rule(s) no case cites." % (nr - g["rules_cited"]))
	hand = (s["enumerated"] + s["override_fields"] + g["edges"]) / nr
	if hand > 4:
		out.append("- %.1f cases caught by hand a rule (values matched one by one, override switches, exceptions): look for the game's own state that covers them (a HUD's own shown flag, a screen variable, a range), as F-Zero: Maximum Velocity's HUD state byte and Mario vs. Donkey Kong's playing flag did." % hand)
	return (["", "What would make it sturdier:", ""] + out) if out else []


def validate(games):
	"""Leave one game out: hazards from the other games' fixes, the game's static rate (no coverage,
	no record of its own) against its own fixes per day since it was added."""
	pred, obs = [], []
	for slug in games:
		saved = {h: v for h, v in FIXES.items() if v[0] == slug}
		for h in saved:
			del FIXES[h]
		hz, _ = hazards({k: v for k, v in games.items() if k != slug})
		pred.append(static_rate(games[slug], hz))
		FIXES.update(saved)
		obs.append(len(games[slug]["fixes"]) / max(7, games[slug]["age_days"] or 7))
	return spearman(pred, obs), pred, obs


def spearman(a, b):
	def ranks(x):
		order = sorted(range(len(x)), key=lambda i: x[i])
		r = [0.0] * len(x)
		i = 0
		while i < len(x):
			j = i
			while j + 1 < len(x) and x[order[j + 1]] == x[order[i]]:
				j += 1
			for k in range(i, j + 1):
				r[order[k]] = (i + j) / 2
			i = j + 1
		return r
	ra, rb = ranks(a), ranks(b)
	ma, mb = statistics.mean(ra), statistics.mean(rb)
	num = sum((x - ma) * (y - mb) for x, y in zip(ra, rb))
	den = math.sqrt(sum((x - ma) ** 2 for x in ra) * sum((y - mb) ** 2 for y in rb))
	return num / den if den else 0.0


def main():
	ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	ap.add_argument("games", nargs="*")
	ap.add_argument("--methods", action="store_true")
	ap.add_argument("--validate", action="store_true")
	ap.add_argument("--rules", action="store_true", help="every rule, most exposed first")
	ap.add_argument("--regress-report", default=os.path.join(ROOT, "build", "regress"),
	                help="a regress.py report folder whose logs give the measured capture times (default build/regress)")
	ap.add_argument("--out", default=os.path.join(ROOT, "build", "rule-risk"))
	a = ap.parse_args()
	games, hz, _ = build(a.regress_report)
	HZ_CACHE.update(hz)
	if a.methods:
		print(method_table(hz))
		print()
		print(failure_table())
		return
	if a.rules:
		print(rules_table(games, 10 ** 6))
		return
	if a.validate:
		rho, _, _ = validate(games)
		print("leave-one-game-out Spearman rank correlation, predicted vs fixes per day: %.2f over %d games" % (rho, len(games)))
		return
	if a.games:
		for slug in a.games:
			print(detail(games[slug]) + "\n")
		return
	os.makedirs(a.out, exist_ok=True)
	rho, _, _ = validate(games)
	report = ["# Rule risk", "",
	          "Made by tools/rule_risk.py from src/profiles.c, docs/games/, tests/regress/ and the commit history (%d rule fixes classified in tools/rulerisk/fix_history.py). Higher scores: more likely to break where no case looks. Leave-one-game-out rank correlation with each game's own fix rate: %.2f." % (len(FIXES), rho),
	          "", "## Detection methods", "", method_table(hz), "", "## Failure modes", "", failure_table(), "",
	          "## Games", "", game_table(games), "",
	          "## Responsiveness", "",
	          "How soon the second screen follows the game: kinds drawn every frame follow at once; a capture runs the hidden copy for its macro and settle. Frames are emulated frames of the hidden copy (60 a second of game time; it runs faster than real time where the device can), measured from the logs of a regression run (each case's `capture:` lines). Tries that came back empty include the ones a rule expects (no map in a room transition, a menu that can't open there): they are work that showed nothing new, not errors.", "",
	          resp_table(games), "",
	          "## The most exposed rules", "", "A rule's game's expected faults, raised by each exception the rule carries and lowered by each case that cites it (the general rules, GEN-n, left out). `--rules` lists them all.", "", rules_table(games), ""]
	for g in sorted(games.values(), key=lambda g: -g["score"]):
		report += [detail(g), ""]
	open(os.path.join(a.out, "report.md"), "w").write("\n".join(report))
	json.dump({slug: {k: v for k, v in g.items()} for slug, g in games.items()}, open(os.path.join(a.out, "report.json"), "w"), indent=1, default=str)
	print(game_table(games))
	print("\nwrote %s" % os.path.join(a.out, "report.md"))


if __name__ == "__main__":
	main()
