#!/usr/bin/env python3
"""Recorded runs (TAS movies) as keys GBA DS can play. docs/TESTING.md, "Playing a recorded run".

movie.py info MOVIE                       what the file says of itself (game, emulator, BIOS, frames)
movie.py keys MOVIE OUT [--drop N] [--after N]
                                          one line per frame, the keys as hex, for movie-ref (N frames
                                          left out at the start; N more with nothing held at the end)
movie.py harness KEYS OUT [--shots N]     a script for build/host/harness (a picture every N frames)
movie.py app KEYS OUT [--shots N] [--buffered]
                                          a script for the app's --input-script (a picture every N frames);
                                          --buffered: for a game with the frame buffer always on (the pinball
                                          games, DK: King of Swing), which takes the keys a frame later still

MOVIE: .bk2 / .gbmv (BizHawk, GBAHawk), .vbm (VisualBoyAdvance-rr), from power-on (a .vbm also from a battery save).
"""
import argparse, gzip, io, os, re, struct, sys, zipfile

# GBA DS's bits (emu.h), and the names its scripts use
BITS = {"A": 0, "B": 1, "Select": 2, "Start": 3, "Right": 4, "Left": 5, "Up": 6, "Down": 7, "R": 8, "L": 9}


def read_bk2(data):
    z = zipfile.ZipFile(io.BytesIO(data))
    # (one from TASVideos can have its files in a folder)
    names = {n.lower().split("/")[-1]: n for n in z.namelist()}
    if "input log.txt" not in names:  # (a movie in a zip of its own)
        inner = [n for n in z.namelist() if n.lower().endswith((".bk2", ".gbmv", ".vbm"))]
        if len(inner) != 1:
            sys.exit("no movie in this zip" if not inner else "more than one movie in this zip")
        return read_movie(z.read(inner[0]))
    text = lambda n: z.read(names[n]).decode("utf-8-sig") if n in names else ""
    info = dict(l.split(" ", 1) for l in text("header.txt").splitlines() if " " in l)
    if info.get("Core") == "Gambatte":  # (what its reference needs to know: --gba, --dmg)
        for k, v in re.findall(r'"(ConsoleMode|GBACGB|EqualLengthFrames)":(\w+)', text("syncsettings.json")):
            info[k] = v
    if info.get("Platform", "GBA") not in ("GBA", "GB", "GBC"):
        sys.exit("not a GBA or Game Boy movie (%s)" % info["Platform"])
    if info.get("StartsFromSavestate", "").lower() in ("1", "true") or info.get("StartsFromSaveRam", "").lower() in ("1", "true"):
        sys.exit("this movie starts from a save: only ones from power-on can be played")
    cols, frames = None, []
    for l in text("input log.txt").splitlines():
        if l.startswith("LogKey:"):
            cols = [c for c in l[7:].replace("#", "").split("|") if c]
        elif l.startswith("|"):
            # numbers end with a comma each, then one character for each button
            btn = l.strip("|").replace("|", "").split(",")[-1]
            names_ = [c for c in cols if c.replace("P1 ", "") in BITS or c in ("Power", "P1 Power")]
            if len(btn) != len(names_):
                sys.exit("frame %d: %d buttons, %d expected" % (len(frames), len(btn), len(names_)))
            k = 0
            for c, b in zip(names_, btn):
                if b == ".":
                    continue
                if c.endswith("Power"):
                    info.setdefault("Power", []).append(len(frames))
                    continue
                k |= 1 << BITS[c.replace("P1 ", "")]
            frames.append(k)
    return info, frames


def read_vbm(d):
    if d[0x14] & 1:
        sys.exit("this movie starts from a state: only ones from power-on or a battery save can be played")
    if not d[0x16] & 1:
        sys.exit("not a GBA movie")
    n, at = struct.unpack_from("<I", d, 0x0C)[0], struct.unpack_from("<I", d, 0x3C)[0]
    frames, resets = [], []
    for i in range(min(n, (len(d) - at) // 2)):
        v = struct.unpack_from("<H", d, at + i * 2)[0]
        # (movies of before 2008 only have the older mark, 0x400 on the frame after)
        if (v & 0x0800 or i + 1 < n and struct.unpack_from("<H", d, at + i * 2 + 2)[0] & 0x0400) and i:
            resets.append(i)
        frames.append(v & 0x3FF)
    info = {"emuVersion": "VisualBoyAdvance-rr", "GameName": d[0x24:0x30].split(b"\0")[0].decode("latin-1"),
            "Author": d[0x40:0x80].split(b"\0")[0].decode("latin-1"),
            "SkipBios": str(bool(d[0x17] & 2)), "UsesBiosFile": str(bool(d[0x17] & 1)),
            "Rerecords": str(struct.unpack_from("<I", d, 0x10)[0])}
    if d[0x14] & 2:
        info["Starts"] = "from the battery save it has inside (movie-ref-vba --save-out=FILE writes it)"
    # (its two later settings, lag reduction and a new save's bytes, are of one of its GBA cores only)
    if d[0x17] & 0x60 and not d[0x17] & 0x90:
        info["Core8"] = "1"
    if resets:
        info["Power"] = resets
    return info, frames


def read_movie(data):
    if data[:4] == b"VBM\x1a":
        return read_vbm(data)
    if data[:2] == b"PK":
        return read_bk2(data)
    sys.exit("not a .bk2, .gbmv or .vbm movie")


def reference(info):
    """What plays the movie as it was made (docs/TESTING.md, "Playing a recorded run")."""
    ver = info.get("emuVersion", "")
    if info.pop("Core8", None):
        return "movie-ref-vba8 (scripts/build-movie-ref-vba.sh 8), given the movie itself"
    if ver.startswith("VisualBoyAdvance"):
        return "movie-ref-vba (scripts/build-movie-ref-vba.sh), given the movie itself"
    if info.get("Core", "mGBA") != "mGBA":
        other = {"VBA-Next": "vbanext", "GBAHawk": "gbahawk", "Gambatte": "gambatte"}.get(info["Core"])
        if other:
            return "movie-ref-%s (scripts/build-movie-ref-other.sh %s)" % (other, other)
        return "nothing here: made on BizHawk's %s core" % info["Core"]
    v = ver.split()[1] if ver.startswith("Version ") else ""
    v = v[:-2] if v.count(".") == 2 and v.endswith(".0") else v  # (2.3.0 is 2.3)
    return "movie-ref-%s (scripts/build-movie-ref.sh %s)" % (v, v) if v else "movie-ref; which BizHawk isn't said"


def read_keys(path):
    """a keys file, or one kept in the fixtures (.keys.gz)"""
    with (gzip.open(path, "rt") if path.endswith(".gz") else open(path)) as f:
        return [int(l, 16) for l in f if l.strip() and l[0] != "#"]


def read_loads(path):
    """the movie's own states that movie-sync loaded where the run had drifted (KEYS.loads beside the keys):
    {frame: file}"""
    path = (path[:-3] if path.endswith(".gz") else path) + ".loads"
    if not os.path.exists(path):
        return {}
    here = os.path.dirname(os.path.abspath(path))
    return {int(f): os.path.join(here, p) for f, p in (l.split(None, 1) for l in open(path).read().splitlines() if l.strip())}


def names(k):
    return "+".join(n.upper() for n, b in BITS.items() if k >> b & 1) or "-"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("what", choices=("info", "keys", "harness", "app"))
    ap.add_argument("file")
    ap.add_argument("out", nargs="?")
    ap.add_argument("--drop", type=int, default=0)
    ap.add_argument("--after", type=int, default=0)
    ap.add_argument("--shots", type=int, default=0)
    ap.add_argument("--buffered", action="store_true")
    ap.add_argument("--part", type=int, help="of a movie that switches the console off and on: the stretch to play, from 1")
    a = ap.parse_args()
    if a.what != "info" and not a.out:
        ap.error("OUT is missing")
    if a.what in ("info", "keys"):
        info, fr = read_movie(open(a.file, "rb").read())
        at = [0] + info.pop("Power", []) + [len(fr)]
        if len(at) > 2 and a.what == "info":
            info["Parts"] = "%d, as the console is switched off and on (--part): from frames %s" % (
                len(at) - 1, ", ".join(map(str, at[:-1])))
        elif len(at) > 2:
            if not a.part or not 0 < a.part < len(at):
                sys.exit("the console is switched off and on: give --part=1 to %d" % (len(at) - 1))
            fr = fr[at[a.part - 1]:at[a.part]]
        if a.what == "info":
            with_ = reference(info)
            print("\n".join("%s: %s" % x for x in info.items()))
            print("Frames: %d (%d:%02d)" % (len(fr), len(fr) / 59.7275 // 60, len(fr) / 59.7275 % 60))
            first = next((i for i, k in enumerate(fr) if k), None)
            print("First key: frame %s" % first)
            print("Play it with: " + with_)
            return
        if any(fr[:a.drop]):
            sys.exit("keys are pressed in the first %d frames" % a.drop)
        open(a.out, "w").write("".join("%03x\n" % k for k in fr[a.drop:] + [0] * a.after))
        return
    fr, out, i = read_keys(a.file), [], 0
    loads = read_loads(a.file)
    # the app takes a script line's keys a frame later than the harness does
    app = a.what == "app"
    last = None
    while i < len(fr):
        j = i + 1
        while j < len(fr) and fr[j] == fr[i] and not (a.shots and j % a.shots == 0) and j not in loads:
            j += 1
        if a.shots and i % a.shots == 0 and i:
            out.append("%d SHOT:s%07d.bmp" % (i, i) if app else "shot s%07d" % i)
        if i in loads:
            out.append(("%d LOAD:%s" % (i + 1, loads[i])) if app else "load " + loads[i])
        if not app:
            out.append("hold %s %d" % (names(fr[i]), j - i))
        elif fr[i] != last:
            out.append("%d %s" % (i + (not a.buffered), names(fr[i])))
            last = fr[i]
        i = j
    if app:
        out.append("%d QUIT" % (len(fr) + 1))
    open(a.out, "w").write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
