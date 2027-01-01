#!/usr/bin/env python3
"""Write each supported release's known dumps: the "Dumps" row of every rules
file (docs/games/*.md) and src/dumps_data.h, the table GBA DS checks a ROM's
CRC32 against to tell a clean copy of a game from a modified one.

  tools/make_dumps.py [--dat DAT] [--gb-dat DAT ...] [--fixtures DIR] [--check]

DAT is No-Intro's Game Boy Advance list as libretro keeps it (it has each
dump's game code), fetched with git (the shell can't reach raw.githubusercontent):

  git init -q lrdb && cd lrdb
  git remote add origin https://github.com/libretro/libretro-database
  git config core.sparseCheckout true
  echo "metadat/no-intro/Nintendo - Game Boy Advance.dat" > .git/info/sparse-checkout
  git fetch -q --depth 1 --filter=blob:none origin master && git checkout -q FETCH_HEAD

The releases are the codes in each rules file's "Releases" row. Every official
dump with that code is listed (the cartridge, later revisions, Virtual Console
and collection dumps; not prototypes, betas, demos or unlicensed copies). The
one the regression tests run on (the fixtures' roms/CODE.zip, --fixtures,
default ../gba-ds-tests) is marked tested; without the fixtures, the marks
already in the rules files are kept. A rules file's "Mods" row (written by
hand: docs/games/README.md) goes into the table too, as mods, its tested
marks as they are. --check writes nothing and exits 1 if either file would
change.

Game Boy and Game Boy Color games (--gb-dat, No-Intro's "Nintendo - Game Boy" and
"Nintendo - Game Boy Color" lists, fetched the same way) have no 4-letter code and no
rules file, so they get one table, src/dumps_gb_data.h: the CRC32 of every dump in the
lists (prototypes, betas and unlicensed games too: the note's claim is "not a known
dump", and a prototype's dump is one), sorted, for a binary search. A ROM not in it
is shown as modified (GB-14). --dat and --gb-dat can be given alone or together. A Game Boy
game with a profile (GB-15) has a rules file like a GBA game's, its Releases row GBA DS's own
codes (`c...` / `g...`); each is one header, so its Dumps row is the fixture's ROM as those lists
name it (with --dat and --gb-dat together; with --dat alone, what src/dumps_data.h has already).

docs/patches.md, the known patches (for supported games and others, by
hand: its own page says how), goes in as knownPatches[], each patch known by
its file's checksum (tools/patch_id.py), and each patched result it lists
as a mod in knownDumps[] (unless a Mods row has it).

With --dat it also writes dat/gba-ds-supported.dat (issue #129): No-Intro's own
entries (clrmamepro format, as in the list given) for every official dump in
knownDumps[], so players can check their ROMs with a ROM manager. Mods and
patches aren't in it.
"""
import argparse, glob, os, re, sys, zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SKIP = re.compile(r"\((?:Proto|Beta|Demo|Sample|Kiosk|Debug|Unl|Pirate)[^)]*\)")
LANGS = re.compile(r"^[A-Z][a-z](?:,[A-Z][a-z])*$")
CODE = re.compile(r"`([A-Z0-9]{4}|[gc][0-9a-z]{3})`")  # (a Game Boy game's: GBA DS's own, GB-15)
# No-Intro rows with no serial (a header with no game code), by CRC32, and the
# code GBA DS files each under (src/dumps_data.h's codelessDumps)
CODELESS = {
    "31265c5d": "CSAE",  # Shantae Advance: Risky Revolution, the 2024 cartridge: fans' code for it
}
# No-Intro rows with no serial whose header does have its game code, by CRC32
NO_SERIAL = {
    "84b5666c": "BYUE", "2931d6a8": "BYUP", "bf53a3d2": "BYUJ",  # Yggdra Union
}
# Official releases No-Intro doesn't list (a cartridge or digital release of a game made since),
# by code: (CRC32, the name GBA DS gives it, the fixture's file name). Never in dat/gba-ds-supported.dat.
NOT_IN_NO_INTRO = {
    "GBDM": [("1f9f7248", "Doom (USA, Europe) (GBADoom-PC 1.7)")],  # Doom's PC conversion, a romhack that is another program
    "2GBP": [("159ff629", "Goodboy Galaxy")],  # the cartridge / digital release (32 MB), version not identified
    # Yggdra Union's cartridges dumped with the save chip's answer in 2 to 4 of the last 256 bytes, which the game never
    # reads as ROM: No-Intro's dumps have 0 there. The same game (docs/games/yggdra-union.md, "The ROMs")
    "BYUE": [("3bfa68f7", "Yggdra Union - We'll Never Fight Alone (USA)")],
    "BYUP": [("3e0df130", "Yggdra Union - We'll Never Fight Alone (Europe)")],
    "BYUJ": [("a86f844a", "Yggdra Union (Japan)")],
}


def kind(name):
    """What sets a dump apart from the cartridge: "Rev 1", "Virtual Console"..."""
    groups = re.findall(r"\(([^)]*)\)", name)[1:]  # (the first is the region)
    rest = [g for g in groups if not LANGS.match(g)]
    return ", ".join(rest) or "cartridge"


codeless = [("1f9f7248", 14111436, "GBDM")]  # (crc, size, code): read_dat's rows found for CODELESS, and those No-Intro hasn't


def read_dat(path):
    by = {}
    text = open(path, encoding="utf-8").read()
    for m in re.finditer(r'rom \( name "([^"]*)" size \d+ crc ([0-9A-Fa-f]{8})[^)]*?serial "([^"]*)" \)', text):
        name, crc, serial = m.groups()
        if SKIP.search(name):
            continue
        for code in re.split(r"[ ,]+", serial):
            by.setdefault(code, []).append((crc.lower(), name[:-4] if name.endswith(".gba") else name))
    for m in re.finditer(r'rom \( name "([^"]*)" size (\d+) crc ([0-9A-Fa-f]{8})(?:(?!serial)[^)])*\)', text):
        name, size, crc = m.group(1), int(m.group(2)), m.group(3).lower()
        if crc in CODELESS:
            by.setdefault(CODELESS[crc], []).append((crc, name[:-4] if name.endswith(".gba") else name))
            codeless.append((crc, size, CODELESS[crc]))
        elif crc in NO_SERIAL:
            by.setdefault(NO_SERIAL[crc], []).append((crc, name[:-4] if name.endswith(".gba") else name))
    return by


ROM_EXTS = (".gba", ".gb", ".gbc", ".sgb", ".dmg", ".cgb")
GB_CODE = re.compile(r"[gc][0-9a-z]{3}")


def fixture_crc(fixtures, code):
    z = os.path.join(fixtures, "roms", code + ".zip")
    if not os.path.exists(z):
        return None
    with zipfile.ZipFile(z) as f:
        for i in f.infolist():
            if i.filename.lower().endswith(ROM_EXTS):
                return "%08x" % i.CRC
    return None


def gb_names(paths):
    """Every dump in No-Intro's Game Boy / Game Boy Color lists: {crc: name}."""
    out = {}
    for path in paths:
        text = open(path, encoding="utf-8").read()
        for m in re.finditer(r'rom \( name "([^"]*)" size \d+ crc ([0-9A-Fa-f]{8})', text):
            name = m.group(1)
            out[m.group(2).lower()] = re.sub(r"\.(gbc?|sgb)$", "", name)
    return out


def old_gb_rows(path):
    """The Game Boy releases' entries already in src/dumps_data.h: {code: [(crc, name)]}, kept when no
    --gb-dat is given (GB-15: a Game Boy release's dumps are its fixture's, found in those lists)."""
    out = {}
    if not os.path.exists(path):
        return out
    for m in re.finditer(r'\{ "([gc][0-9a-z]{3})", 0x([0-9a-f]{8}), (?:true|false), false, "((?:[^"\\]|\\.)*)" \}', open(path, encoding="utf-8").read()):
        out.setdefault(m.group(1), []).append((m.group(2), m.group(3).replace('\\"', '"')))
    return out


def old_tested(line):
    """The CRCs a rules file's Dumps row marks tested."""
    return set(re.findall(r"`([0-9a-f]{8})` \(tested\)", line or ""))


def read_mods(line):
    """A Mods row's entries: (code, crc, tested, name)."""
    out = []
    for part in (line or "").split(" · "):
        m = CODE.search(part)
        if not m:
            continue
        for item in part[m.end():].split(","):
            mm = re.match(r"\s*(.*?)\s*`([0-9a-f]{8})`(\s*\(tested\))?\s*\|?\s*$", item)
            if mm:
                out.append((m.group(1), mm.group(2), bool(mm.group(3)), mm.group(1)))
            elif item.strip(" |\n"):
                sys.exit("can't read the Mods row's %r" % item)
    return out


def read_patches(path, by):
    """docs/patches.md's table: (code, id, size, base, result, kind, name, base name, tested)."""
    out = []
    if not os.path.exists(path):
        return out
    names = {crc: n for code in by for crc, n in by[code]}
    rows = [l for l in open(path, encoding="utf-8") if l.startswith("| ") and "`" in l]
    cells = [[c.strip() for c in l.strip().strip("|").split("|")] for l in rows]
    results = {}
    for c in cells:
        r = c[8].strip("`")
        if re.fullmatch(r"[0-9a-f]{8}", r):
            results[r] = c[2]
    for c in cells:
        game, code, name, kind, file, size, pid, base, result, tested = c[:10]
        code = code.strip("`")
        if not re.fullmatch(r"[A-Z0-9]{4}|[cg][0-9a-z]{3}|", code):
            sys.exit("patches.md: bad code %r" % code)
        pid, base, result = pid.strip("`"), base.strip("`"), result.strip("`")
        if not re.fullmatch(r"[0-9a-f]{8}", pid):
            sys.exit("patches.md: bad patch checksum %r (%s)" % (pid, file))
        base = base if re.fullmatch(r"[0-9a-f]{8}", base) else ""
        result = result if re.fullmatch(r"[0-9a-f]{8}", result) else ""
        bname = names.get(base, "")
        if not bname and base in results:
            bname = "the game with " + results[base]  # (an optional patch, after the main one)
        if bname.endswith(".gba"):
            bname = bname[:-4]
        out.append((code, pid, int(size), base, result, kind, name, bname, tested.lower().startswith("yes")))
    return out


def row(codes, by, tested):
    parts = []
    for code in codes:
        dumps = sorted(by.get(code, []), key=lambda d: (kind(d[1]) != "cartridge", kind(d[1])))
        if not dumps:
            parts.append("`%s` none known" % code)
            continue
        items = ["%s `%s`%s" % (kind(n), crc, " (tested)" if crc in tested else "") for crc, n in dumps]
        parts.append("`%s` %s" % (code, ", ".join(items)))
    return "| Dumps | " + " · ".join(parts) + " |\n"


def gb_table(paths):
    """The CRC32s of every dump in No-Intro's Game Boy / Game Boy Color lists, sorted, with how many came from each."""
    crcs, per = set(), []
    for path in paths:
        text = open(path, encoding="utf-8").read()
        found = set(int(m.group(1), 16) for m in re.finditer(r'rom \( name "[^"]*" size \d+ crc ([0-9A-Fa-f]{8})', text))
        per.append((os.path.basename(path), len(found)))
        crcs |= found
    out = ["/* Generated by tools/make_dumps.py --gb-dat from No-Intro's Game Boy and Game Boy Color\n",
           " * lists: don't edit, re-run it. The CRC32 of every dump in them (prototypes and unlicensed\n",
           " * games too), sorted: a ROM that isn't here is shown as modified (GB-14).\n",
           " * From: %s. */\n" % ", ".join("%s (%d)" % x for x in per),
           "static const uint32_t knownGbDumps[] = {\n"]
    ordered = sorted(crcs)
    for i in range(0, len(ordered), 8):
        out.append("\t" + " ".join("0x%08x," % c for c in ordered[i:i + 8]) + "\n")
    out.append("};\n")
    return "".join(out)


SUPPORTED_DAT = os.path.join("dat", "gba-ds-supported.dat")


def supported_dat(path, crcs):
    """No-Intro's game blocks from the list at path whose ROM is one of crcs, in its order, under a header of ours."""
    text = open(path, encoding="utf-8").read()
    head = re.search(r'^clrmamepro \((.*?)^\)', text, re.S | re.M)
    version = re.search(r'version "([^"]*)"', head.group(1)) if head else None
    games = []
    for m in re.finditer(r'^game \(\n.*?^\)\n', text, re.S | re.M):
        rom = re.search(r'rom \( name "[^"]*" size \d+ crc ([0-9A-Fa-f]{8})', m.group(0))
        if rom and rom.group(1).lower() in crcs:
            games.append(m.group(0))
    out = ["clrmamepro (\n",
           '\tname "Nintendo - Game Boy Advance (GBA DS supported)"\n',
           '\tdescription "Nintendo - Game Boy Advance (GBA DS supported): the official dumps of the games '
           'GBA DS supports, %d entries"\n' % len(games),
           '\tversion "%s"\n' % (version.group(1) if version else "unknown"),
           '\tcomment "Made by tools/make_dumps.py from No-Intro\'s list as libretro-database keeps it: '
           'don\'t edit, re-run it."\n',
           '\thomepage "https://github.com/kyannon/gba-ds"\n',
           ")\n\n"]
    return "".join(out) + "".join(games), len(games)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--dat")
    ap.add_argument("--gb-dat", action="append", default=[], help="No-Intro's Game Boy / Game Boy Color list (repeat)")
    ap.add_argument("--fixtures", default=os.environ.get("GBADS_TESTS", os.path.join(ROOT, "..", "gba-ds-tests")))
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    if not a.dat and not a.gb_dat:
        ap.error("give --dat and / or --gb-dat")
    changed = []
    if a.gb_dat:
        hdr = os.path.join(ROOT, "src", "dumps_gb_data.h")
        new = gb_table(a.gb_dat)
        old = open(hdr, encoding="utf-8").read() if os.path.exists(hdr) else ""
        if old != new:
            changed.append(hdr)
            if not a.check:
                open(hdr, "w", encoding="utf-8").write(new)
    if not a.dat:
        for p in changed:
            print(("would change " if a.check else "wrote ") + os.path.relpath(p, ROOT))
        if a.check and changed:
            sys.exit(1)
        return
    by = read_dat(a.dat)
    for code, dumps in NOT_IN_NO_INTRO.items():
        by.setdefault(code, []).extend(dumps)
    haveFixtures = os.path.isdir(os.path.join(a.fixtures, "roms"))
    # (GB-15) a Game Boy release's code is one header, so its dumps are its fixture's: that ROM's
    # entry in No-Intro's Game Boy lists (--gb-dat), or without them what the table has already
    gbNames = gb_names(a.gb_dat) if a.gb_dat else None
    gbOld = old_gb_rows(os.path.join(ROOT, "src", "dumps_data.h"))
    gbCodes = set()

    table = []
    for path in sorted(glob.glob(os.path.join(ROOT, "docs", "games", "*.md"))):
        lines = open(path, encoding="utf-8").readlines()
        rel = next((i for i, l in enumerate(lines) if l.startswith("| Releases |")), None)
        if rel is None:
            continue
        codes = list(dict.fromkeys(CODE.findall(lines[rel])))
        for code in codes:
            if not GB_CODE.fullmatch(code):
                continue
            gbCodes.add(code)
            crc = fixture_crc(a.fixtures, code) if haveFixtures else None
            if gbNames is not None and crc:
                if crc not in gbNames:
                    print("%s: the fixture roms/%s.zip (%s) isn't in No-Intro's Game Boy lists" % (
                        os.path.basename(path), code, crc), file=sys.stderr)
                else:
                    by[code] = [(crc, gbNames[crc])]
            elif code in gbOld:
                by[code] = gbOld[code]
        dumpsAt = next((i for i, l in enumerate(lines) if l.startswith("| Dumps |")), None)
        tested = set()
        for code in codes:
            if haveFixtures:
                crc = fixture_crc(a.fixtures, code)
                if crc and crc not in {c for c, _ in by.get(code, [])}:
                    print("%s: the fixture roms/%s.zip (%s) isn't a known dump of %s: a patched ROM?" % (
                        os.path.basename(path), code, crc, code), file=sys.stderr)
                elif crc:
                    tested.add(crc)
                # (roms/CODE+name.zip: another official dump the tests run too,
                # such as a Virtual Console one; a patched ROM isn't one)
                for z in sorted(glob.glob(os.path.join(a.fixtures, "roms", glob.escape(code) + "+*.zip"))):
                    c = fixture_crc(a.fixtures, os.path.basename(z)[:-4])
                    if c and c in {k for k, _ in by.get(code, [])}:
                        tested.add(c)
        if not haveFixtures:
            tested = old_tested(lines[dumpsAt] if dumpsAt is not None else "")
        new = row(codes, by, tested)
        if dumpsAt is None:
            lines.insert(rel + 1, new)
        elif lines[dumpsAt] != new:
            lines[dumpsAt] = new
        else:
            new = None
        if new is not None:
            changed.append(path)
            if not a.check:
                open(path, "w", encoding="utf-8").writelines(lines)
        for code in codes:
            for crc, name in by.get(code, []):
                table.append((code, crc, crc in tested, False, name))
        modsAt = next((l for l in lines if l.startswith("| Mods |")), None)
        for code, crc, t, name in read_mods(modsAt):
            if any(crc == c for c, _ in by.get(code, [])):
                sys.exit("%s: the mod %s has the CRC32 of a dump of %s" % (os.path.basename(path), name, code))
            table.append((code, crc, t, True, name))

    patches = read_patches(os.path.join(ROOT, "docs", "patches.md"), by)
    have = {(e[0], e[1]) for e in table}
    for code, pid, size, base, result, kind, name, bname, t in patches:
        if result and code and (code, result) not in have:
            table.append((code, result, t, True, name))
            have.add((code, result))

    out = ["/* Generated by tools/make_dumps.py from No-Intro's list and the rules\n",
           " * files' Releases rows: don't edit, re-run it. Every official dump of\n",
           " * each supported release, then the mods in their Mods rows; tested: the\n",
           " * ones the regression tests run on. */\n",
           "static const KnownDump knownDumps[] = {\n"]
    for code, crc, t, mod, name in sorted(table, key=lambda e: (e[3], e[0], e[1])):
        out.append('\t{ "%s", 0x%s, %s, %s, "%s" },\n' % (code, crc, "true" if t else "false", "true" if mod else "false",
                                                          name.replace('"', '\\"')))
    out.append("};\n")
    out.append("/* docs/patches.md: patches known by their file's checksum (tools/patch_id.py),\n"
               " * what they're made for and what they make. */\n")
    out.append("static const KnownPatch knownPatches[] = {\n")
    q = lambda t: '"%s"' % t.replace("\\", "\\\\").replace('"', '\\"')
    for code, pid, size, base, result, kind, name, bname, t in sorted(patches, key=lambda e: (e[1], e[3])):
        out.append("\t{ %s, 0x%s, %d, 0x%s, 0x%s, %s, %s, %s, %s },\n" % (
            q(code), pid, size, base or "00000000", result or "00000000", q(kind), q(name), q(bname), "true" if t else "false"))
    out.append("};\n")
    out.append("/* Dumps with no game code in their header, and the code they're filed under\n"
               " * (make_dumps.py's CODELESS): known by their CRC32, for a file this size. */\n")
    out.append("static const CodelessDump codelessDumps[] = {\n")
    for crc, size, code in sorted(codeless):
        out.append('\t{ 0x%s, %d, "%s" },\n' % (crc, size, code))
    out.append("};\n")
    hdr = os.path.join(ROOT, "src", "dumps_data.h")
    old = open(hdr, encoding="utf-8").read() if os.path.exists(hdr) else ""
    if old != "".join(out):
        changed.append(hdr)
        if not a.check:
            open(hdr, "w", encoding="utf-8").write("".join(out))
    dat = os.path.join(ROOT, SUPPORTED_DAT)
    notListed = {crc for dumps in NOT_IN_NO_INTRO.values() for crc, _ in dumps}
    listed = {e[1] for e in table if not e[3] and e[1] not in notListed and e[0] not in gbCodes}  # (the GBA list's only)
    newDat, n = supported_dat(a.dat, listed)
    if n != len(listed):
        print("%s: %d entries for %d dumps (a CRC32 in the table that isn't in the list?)" % (
            SUPPORTED_DAT, n, len(listed)), file=sys.stderr)
    oldDat = open(dat, encoding="utf-8").read() if os.path.exists(dat) else ""
    if oldDat != newDat:
        changed.append(dat)
        if not a.check:
            os.makedirs(os.path.dirname(dat), exist_ok=True)
            open(dat, "w", encoding="utf-8").write(newDat)
    for p in changed:
        print(("would change " if a.check else "wrote ") + os.path.relpath(p, ROOT))
    if a.check and changed:
        sys.exit(1)


if __name__ == "__main__":
    main()
