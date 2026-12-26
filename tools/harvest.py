#!/usr/bin/env python3
"""Regression cases out of a matched movie or a recorded session (docs/TESTING.md; gba-ds-tests' movies/README.md).

harvest.py ROM.zip KEYS MOMENTS OUTDIR [--game SLUG] [--rom-code CODE] [--save FILE.sav]

KEYS     the keys fitted to this emulator (movie-sync's output; .gz as it's kept in the fixtures)
MOMENTS  a line each: NAME FRAME LENGTH [what it is]
         FRAME: a few seconds before the moment, where the state is taken (movie-sync's KEYS.places says which
         frame the run is where); LENGTH: the frames the case plays
OUTDIR   NAME.ss for each, and cases.json: each case with the movie's own buttons from there on, one picture at its
         end. A start: its rules, shots and checks are to be written, and its pictures looked at
"""
import argparse, gzip, json, os, shutil, subprocess, sys, tempfile

from movie import names

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("rom")
    ap.add_argument("keys")
    ap.add_argument("moments")
    ap.add_argument("outdir")
    ap.add_argument("--game", default="GAME")
    ap.add_argument("--rom-code", help="the ROM fixture's name (the ROM file's, unless given)")
    ap.add_argument("--save", help="the battery save the run starts with (none: a new cartridge)")
    ap.add_argument("--bios", help="the GBA BIOS the run was fitted with (movie-sync with HARNESS_BIOS; the cases then need \"bios\" too)")
    ap.add_argument("--harness", default=os.path.join(HERE, "build", "host", "harness"))
    a = ap.parse_args()
    op = gzip.open if a.keys.endswith(".gz") else open
    keys = [int(l, 16) for l in op(a.keys, "rt") if l.strip() and l[0] != "#"]
    sys.path.insert(0, os.path.join(HERE, "tools"))
    from movie import read_loads
    loads = read_loads(a.keys)
    moments = []
    for l in open(a.moments):
        w = l.split("#")[0].split(None, 3)
        if w:
            moments.append((w[0], int(w[1]), int(w[2]), w[3].strip() if len(w) > 3 else ""))
    moments.sort(key=lambda m: m[1])
    if not moments:
        sys.exit("no moments")
    os.makedirs(a.outdir, exist_ok=True)
    code = a.rom_code or os.path.splitext(os.path.basename(a.rom))[0]
    with tempfile.TemporaryDirectory(prefix="harvest-") as tmp:
        saves = {}
        for name, f, _, _ in moments:
            saves.setdefault(f, []).append(name)
        script, i, last = [], 0, max(saves)
        if last >= len(keys):
            sys.exit("the run is %d frames long" % len(keys))
        while i <= last:
            script += ["load " + loads[i]] if i in loads else []
            script += ["save " + n for n in saves.get(i, [])]
            j = i + 1
            while j <= last and keys[j] == keys[i] and j not in saves and j not in loads:
                j += 1
            script.append("hold %s %d" % (names(keys[i]), j - i))
            i = j
        sav = os.path.join(tmp, "run.sav")
        if a.save:
            shutil.copy(a.save, sav)
        env = dict({k: v for k, v in os.environ.items() if k != "HARNESS_BIOS"}, GBADS_RTC_FIXED="1262304000", HARNESS_SAVE=sav)
        if a.bios:
            env["HARNESS_BIOS"] = os.path.abspath(a.bios)
        subprocess.run([a.harness, a.rom, tmp], input="\n".join(script) + "\n", text=True, capture_output=True, env=env)
        cases = []
        for name, at, length, what in moments:
            st = os.path.join(tmp, name + ".ss")
            if not os.path.exists(st):
                sys.exit("%s: no state came (the harness failed?)" % name)
            shutil.copy(st, os.path.join(a.outdir, name + ".ss"))
            for f in loads:
                if at < f < at + length:
                    print("%s: the movie's own state is loaded %d frames in (it had drifted there): end it before, or start after" % (name, f - at))
            inp, was = [], None
            for n in range(length):
                k = keys[at + n] if at + n < len(keys) else 0
                if k != was:
                    inp.append([n + 1, names(k)])  # (the app takes a line's keys a frame later than the harness does)
                    was = k
            cases.append({"id": name, "rom": code, "state": "%s/%s.ss" % (a.game, name), "desc": what, "rules": [], "input": inp, "shots": {"end": length}, "checks": []})
            print("%s: frame %d, %d frames, %d changes of the buttons" % (name, at, length, len(inp)))
    with open(os.path.join(a.outdir, "cases.json"), "w") as out:
        json.dump(cases, out, indent=1, ensure_ascii=False)


if __name__ == "__main__":
    main()
