#!/usr/bin/env python3
"""Make cheats-index/gba.txt: the list of libretro-database's Game Boy Advance
cheat files that GBA DS offers to download (Cheats > "Download cheats from
libretro", src/chtdl.c).

  tools/make_cheat_index.py --db DIR [--out cheats-index/gba.txt] [--check]

DIR is a checkout of github.com/libretro/libretro-database with at least the
GBA cheats folder and No-Intro's GBA list (the shell can't reach
raw.githubusercontent, so fetch it with git):

  git clone -q --depth 1 --filter=blob:none --sparse \\
      https://github.com/libretro/libretro-database lrdb
  git -C lrdb sparse-checkout set --no-cone \\
      "/cht/Nintendo - Game Boy Advance/" \\
      "/metadat/no-intro/Nintendo - Game Boy Advance.dat"

Each line of the index is a cheat file (its path under the GBA cheats folder)
and the game codes it is for. The codes come from No-Intro's list: for every
game in it, the files GBA DS would pick for a ROM named the No-Intro way, by
the same title and region matching as src/cheats.c (title_of / cheat_fits).
The app picks by the ROM's game code first and by title only when no line has
the code, so a ROM renamed by its player still finds its cheats. A code whose
games would pick different files (homebrew's shared codes) is left out.

--check exits 1 when the index (ignoring its # lines) is not what DIR gives:
.github/workflows/cheat-index.yml runs it every week and opens an issue then.
"""
import argparse
import os
import re
import subprocess
import sys

SYSTEM = "Nintendo - Game Boy Advance"
HEADER = "# GBA DS: libretro-database's Game Boy Advance cheats (tools/make_cheat_index.py)"


def title_of(path):
    """src/cheats.c title_of: lower case title (letters and digits, single
    spaces, '_' a space) and the (...) / [...] tags, lower case."""
    base = os.path.basename(path)
    if "." in base:
        base = base[: base.rfind(".")]
    out, tags, tag = [], [], []
    depth, space = 0, True
    for ch in base:
        if ch in "([":
            depth += 1
            tag = []
            continue
        if ch in ")]":
            depth = max(0, depth - 1)
            if tag:
                tags.append("".join(tag)[:47])
            continue
        if depth:
            tag.append(ch.lower())
            continue
        if ch.isascii() and ch.isalnum():
            out.append(ch.lower())
            space = False
        elif not space:
            out.append(" ")
            space = True
    return "".join(out).rstrip(), tags


USA, JAPAN, EUROPE = 1, 2, 3
NAMES = {USA: ("usa", "us"), JAPAN: ("japan", "jp"), EUROPE: ("europe", "eu")}


def region_of(letter):
    if letter == "E":
        return USA
    if letter == "J":
        return JAPAN
    if letter in "PDFSIHXYZU":
        return EUROPE
    return 0


def tag_region_match(tag, r):
    is_region = False
    for w in re.split(r"[, ]+", tag):
        if not w:
            continue
        if w == "world":
            return 1
        for k, names in NAMES.items():
            if w in names:
                is_region = True
                if r == 0 or r == k:
                    return 1
    return -1 if is_region else 0


def cheat_fits(rom_title, region, cht):
    """src/cheats.c cheat_fits (not strict): the cheat file's title length if
    it fits the ROM's title and region, else -1."""
    title, tags = title_of(cht)
    tl = len(title)
    if not tl or not rom_title.startswith(title) or (len(rom_title) > tl and rom_title[tl] != " "):
        return -1
    marks = [tag_region_match(t, region) for t in tags]
    if any(marks) and not any(m > 0 for m in marks):
        return -1
    return tl


def pick(rom_title, region, files):
    """the files src/cheats.c would load: the longest fitting title, all its ties"""
    best, out = 0, []
    for f in files:
        tl = cheat_fits(rom_title, region, f)
        if tl < 0 or tl < best:
            continue
        if tl > best:
            best, out = tl, []
        out.append(f)
    return tuple(sorted(out))


def compact(title):
    return re.sub(r"[^a-z0-9]", "", (" " + title + " ").replace(" and ", " "))


def read_dat(path):
    games = []
    text = open(path, encoding="utf-8", errors="replace").read()
    for block in text.split("\ngame (")[1:]:
        m = re.search(r'^\s*name "([^"]+)"', block, re.M)
        if not m:
            continue
        serials = set(re.findall(r'serial "([0-9A-Z]{4})"', block))
        games.append((m.group(1), serials))
    return games


def build(db):
    folder = os.path.join(db, "cht", SYSTEM)
    files = []
    for dp, _, fs in os.walk(folder):
        for f in fs:
            # (a file for an "(Unknown)" release names no game: its codes would be anyone's)
            if f.lower().endswith(".cht") and "unknown" not in title_of(f)[1]:
                files.append(os.path.relpath(os.path.join(dp, f), folder).replace(os.sep, "/"))
    files.sort()
    if not files:
        sys.exit("no .cht files in %s" % folder)
    games = read_dat(os.path.join(db, "metadat", "no-intro", SYSTEM + ".dat"))
    if not games:
        sys.exit("no games in No-Intro's list")
    by_code = {}
    for name, serials in games:
        for code in serials:
            if code == "0000":
                continue
            by_code.setdefault(code, {})[name] = pick(title_of(name + ".gba")[0], region_of(code[3]), files)
    # files no No-Intro name reaches (libretro's name drifted: "Leaf Green", "20-02", "and" for "&"):
    # the games whose title is the same once spaces and punctuation are gone, if they pick nothing else
    reached = {f for picks in by_code.values() for p in picks.values() for f in p}
    for f in files:
        if f in reached:
            continue
        ft, tags = title_of(f)
        for code, picks in by_code.items():
            for name, p in picks.items():
                if not p and compact(title_of(name + ".gba")[0]) == compact(ft) and \
                        all(tag_region_match(t, region_of(code[3])) >= 0 for t in tags):
                    picks[name] = (f,)
    codes_of = {f: set() for f in files}
    dropped = 0
    for code, picks in by_code.items():
        found = set(picks.values())
        if found == {()}:
            continue
        if len(found) != 1:  # (games with this code would pick different files, or some none)
            dropped += 1
            continue
        for f in next(iter(found)):
            codes_of[f].add(code)
    try:
        commit = subprocess.run(["git", "-C", db, "log", "-1", "--format=%H %cs"], capture_output=True, text=True,
                                check=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        commit = "unknown"
    lines = [HEADER, "# libretro-database " + commit,
             "# file (under cht/%s/)<TAB>game codes (comma-separated, or -)" % SYSTEM]
    for f in files:
        if "\t" in f or "\n" in f:
            continue
        lines.append("%s\t%s" % (f, ",".join(sorted(codes_of[f])) or "-"))
    with_codes = sum(1 for f in files if codes_of[f])
    print("%d files, %d with game codes (%d codes), %d codes left out as ambiguous" %
          (len(files), with_codes, sum(len(c) for c in codes_of.values()), dropped), file=sys.stderr)
    return "\n".join(lines) + "\n"


def body(text):
    return [l for l in text.splitlines() if l and not l.startswith("#")]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--db", required=True)
    ap.add_argument("--out", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "cheats-index", "gba.txt"))
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    text = build(a.db)
    if a.check:
        try:
            old = open(a.out, encoding="utf-8").read()
        except OSError:
            old = ""
        if body(old) != body(text):
            added = sorted(set(body(text)) - set(body(old)))
            gone = sorted(set(body(old)) - set(body(text)))
            for l in added:
                print("+ " + l)
            for l in gone:
                print("- " + l)
            sys.exit(1)
        print("index up to date", file=sys.stderr)
        return
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write(text)
    print("wrote " + a.out, file=sys.stderr)


if __name__ == "__main__":
    main()
