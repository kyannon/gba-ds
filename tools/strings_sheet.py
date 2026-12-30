#!/usr/bin/env python3
"""Every interface string of GBA DS with its context (issue #112): writes build/strings/rows.json and
build/strings/gba-ds-interface-text.xlsx. IDs are S + the first 6 hex of sha1(msgctxt \\x04 msgid), so a
sheet sent back with edits is matched by ID and checked against its "Text now" column."""
import sys, os, re, csv, hashlib, json
REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "tools"))
os.chdir(REPO)
import i18n
OUT = os.path.join(REPO, "build", "strings")
os.makedirs(OUT, exist_ok=True)

msgs = i18n.extract_all()
src = {}
def lines(f):
    if f not in src:
        src[f] = open(os.path.join(REPO, f), encoding="utf-8", errors="replace").read().split("\n")
    return src[f]

# --- config.c: settings rows and choice arrays
cfg = lines("src/config.c")
settings = {}      # line -> dict(key,label,arr,note)
arrays = {}        # array name -> (first line, last line)
arr_users = {}     # array name -> [keys]
key_label = {}
cur = None
for n, l in enumerate(cfg, 1):
    m = re.match(r"static const SettingChoice (\w+)\[\]", l)
    if m: cur = m.group(1); arrays[cur] = [n, n]
    if cur:
        arrays[cur][1] = n
        if "};" in l: cur = None
    m = re.match(r'\s*\{ "(\w+)", "((?:[^"\\]|\\.)*)", SF_\w+, \w+\(\w+\), (ARR\((\w+)\)|NULL)', l)
    if m:
        key, label, arr = m.group(1), m.group(2), m.group(4)
        settings[n] = dict(key=key, label=label, arr=arr)
        key_label[key] = label
        if arr: arr_users.setdefault(arr, []).append(key)

# --- library.c: where each setting key sits in Settings
lib = lines("src/library.c")
text = "\n".join(lib)
tabs = ["Display", "Layout", "Controls", "Play", "System", "Button layout", "Saves and folders", "Bezel colors", "This game's changes", "Game options", "Patches", "Cheats"]
gidx = {g: i for i, g in enumerate(["GR_DISPLAY", "GR_LAYOUT", "GR_CONTROLS", "GR_PLAY", "GR_SYSTEM", "GR_BUTTONS", "GR_SAVES", "GR_BEZEL", "GR_CHANGES", "GR_OPTIONS", "GR_PATCHES", "GR_CHEATS"])}
m = re.search(r"grRows\[GR_ALL\]\[GR_MAX\] = \{(.*?)\n\};", text, re.S)
where = {}  # row id -> "Settings > Tab (advanced)"
for gm in re.finditer(r"\[(GR_\w+)\] = \{(.*?)\}", m.group(1), re.S):
    tab = tabs[gidx[gm.group(1)]]
    adv = False
    head = None
    for it in re.findall(r'"([^"]*)"', gm.group(2)):
        if it == "|": adv = True; continue
        if it.startswith("#"): head = it[1:]; continue
        base = "Game options" if tab in ("Game options",) else "Settings > " + tab
        if tab == "Button layout": base = "Settings > Controls > Button layout"
        if tab == "Saves and folders": base = "Settings > System > Saves and folders"
        if tab == "Bezel colors": base = "Settings > Layout > Bezel colors"
        where.setdefault(it, base + (" (advanced)" if adv else "") + (" · under \"%s\"" % head if head else ""))

def func_at(f, n):
    L = lines(f)
    for i in range(n - 1, -1, -1):
        l = L[i]
        m = re.match(r"^(?:static\s+)?(?:inline\s+)?(?:const\s+)?[A-Za-z_][\w\s\*]*?\b(\w+)\s*\([^;]*\)\s*\{?\s*(/\*.*)?$", l)
        if m and not l.startswith((" ", "\t", "}", "#")) and m.group(1) not in ("if", "for", "while", "switch", "return"):
            return m.group(1)
    return ""

AREAS = [  # (file, function regex, area)
    ("library.c", r"^(su_|library_setup|la_)", "First-time setup"),
    ("library.c", r"^opt_|^game_options|^ls_|^optl_|^lh_", "Game options"),
    ("library.c", r"^(draw_preview|prev_|played_text|tile_|draw_list|list_|hdr_|draw_help_bar|sort|draw_empty|library_run|scan|loading)", "Game list"),
    ("library.c", r"^(set_|gr_|settings_|draw_set|system_|diff_|turning|setting_|row_|bl_|btn_layout|draw_button_layout)", "Settings"),
    ("library.c", r"^(upd|update)", "Settings > System > Updates"),
    ("game.c", r"^qp_", "Pause menu: quick panel"),
    ("game.c", r"^st_|^slot_", "Pause menu: save states"),
    ("game.c", r"^note_|^draw_note", "Bug report keyboard"),
    ("game.c", r"^(bar_|draw_bar|quick_bar|cv_)", "Quick bar"),
    ("game.c", r"^(sh_|settings_open_in_game|layer)", "Settings in a game"),
    ("game.c", r"^(close_|confirm|restart)", "Pause menu: close / restart"),
    ("game.c", r"^(bug_|report)", "Bug reports"),
    ("game.c", r"^(gb_ask|gbp)", "Game Boy question"),
    ("game.c", r"^(draw_cheats|cheat)", "Cheats (pause menu)"),
    ("game.c", r"^(patch|draw_patches|open_patches)", "Patches"),
    ("game.c", r"^(toggle|draw_toggle)", "Second screen pages button"),
    ("game.c", r"^(draw_menu|activate|row_disabled|draw_rows_page|rows_note|row_reset|pause_page|scale_label|dots_on|key_repeat|menu_geom|draw_hint|draw_paused_label)", "Pause menu (older pages)"),
    ("game.c", r"^(game_run_inner|slow_frame_report|load_failed_osd|state_rom_check|state_load|take_screenshot|shader_switch|draw_rewind|health_frame|setting_applied)", "In a game: on-screen messages"),
    ("game.c", r"^(draw_gb_ask)", "Game Boy question"),
    ("game.c", r"^(sun_tile|ctl_geom)", "Quick bar"),
    ("library.c", r"^(draw_updates)", "Settings > System > Updates"),
    ("library.c", r"^(sys_|bios_|proxy_|rompath_|states_|folders_|data_folder|draw_folders|storage_check|retry_logos)", "Settings > System"),
    ("library.c", r"^(game_note|item_note|item_diff)", "Settings"),
    ("library.c", r"^(draw_wait|draw_sort_bar)", "Game list"),
    ("library.c", r"^gammaos", "Android (GammaOS)"),
]
FILES = {"ra.c": "RetroAchievements", "mapper.c": "Settings > Controls > Map buttons", "hotkeys.c": "Settings > Controls > Hotkeys",
         "colorpick.c": "Color picker", "folderpick.c": "Folder picker", "update.c": "Updates", "patchlist.c": "Patches",
         "patch.c": "Patches", "cheats.c": "Cheats", "chtdl.c": "Cheats: download from libretro", "esinteg.c": "Settings > System (EmulationStation / BananaOS)", "esde.c": "Settings > System (ES-DE)",
         "android.c": "Android", "ui.c": "Menus (shared)", "main.c": "Start-up", "paths.c": "Folders", "widedl.c": "Patches: widescreen download", "patchdl.c": "Patches: download",
         "emu.c": "Game", "second.c": "Second screen", "profiles.c": "Games", "http.c": "Downloads", "config.c": "Settings", "library.c": "Game list / Settings", "game.c": "In a game"}

def kind_guess(s):
    if s.endswith((".", "?", "!", ")")) and len(s) > 30: return "Help / message"
    if "%" in s and len(s) > 20: return "Message"
    return "Label"

AREAS.insert(0, ("config.c", r"^config_usage", "Command line (--help)"))
rows = []
for (ctx, one), mm in msgs.items():
    places, keys, kinds, funcs = [], [], [], []
    for ref in mm.refs:
        f, n = ref.rsplit(":", 1); n = int(n); base = os.path.basename(f)
        L = lines(f); l = L[n - 1] if n <= len(L) else ""
        if base == "config.c" and n in settings:
            st = settings[n]
            k = "Setting name" if st["label"] == one else "Setting help"
            keys.append(st["key"]); kinds.append(k)
            places.append(where.get(st["key"], "Settings (file only / elsewhere)")); funcs.append("settings table")
            continue
        arr = next((a for a, (x, y) in arrays.items() if x <= n <= y), None) if base == "config.c" else None
        if arr:
            us = arr_users.get(arr, [])
            keys += us; kinds.append("Setting value")
            places.append("; ".join(sorted({where.get(k, "Settings") for k in us})) or "Settings"); funcs.append(arr)
            continue
        fn = func_at(f, n); funcs.append(fn)
        area = None
        idm = re.search(r'"([@!]\w+)"', l)
        if base == "library.c" and idm:
            keys.append(idm.group(1)); area = where.get(idm.group(1), "Settings")
            kinds.append("Row name" if len(one) < 40 and not one.endswith(".") else "Row help")
        for af, rx, a in AREAS:
            if area: break
            if base == af and re.search(rx, fn): area = a
        places.append(area or FILES.get(base, base))
    rid = "S" + hashlib.sha1((ctx + "\x04" + one).encode()).hexdigest()[:6].upper()
    kind = next(iter(kinds), None) or kind_guess(one)
    ph = " ".join(sorted(set(re.findall(r"%[-+ 0#]*\d*(?:\.\d+)?[a-z]", one))))
    uniq = []
    for p in places:
        if p not in uniq: uniq.append(p)
    rows.append(dict(id=rid, area=uniq[0] if uniq else "", also="; ".join(uniq[1:]), kind=kind,
                     key=", ".join(dict.fromkeys(keys)), label=", ".join(dict.fromkeys(key_label.get(k, "") for k in keys if k in key_label)),
                     text=one, plural=mm.plural or "", ctx=ctx, ph=ph,
                     src="; ".join(dict.fromkeys(r.replace("src/", "") for r in mm.refs)), fn=", ".join(dict.fromkeys(x for x in funcs if x))))
ids = [r["id"] for r in rows]
assert len(ids) == len(set(ids)), "id clash"
ORDER = ["First-time setup", "Game list", "Game options", "Settings", "Settings in a game", "Pause menu", "Quick bar", "Bug report", "RetroAchievements", "Cheats", "Patches"]
def okey(r):
    a = r["area"]
    i = next((k for k, o in enumerate(ORDER) if a.startswith(o)), len(ORDER))
    return (i, a, r["key"] or "~", r["kind"], r["text"].lower())
rows.sort(key=okey)
json.dump(rows, open(os.path.join(OUT, "rows.json"), "w"), ensure_ascii=False, indent=0)
import openpyxl
from openpyxl.styles import Alignment, Font, PatternFill
from openpyxl.worksheet.table import Table
from openpyxl.styles import Alignment, Font, PatternFill
from openpyxl.worksheet.table import Table

wb = openpyxl.Workbook()
ws = wb.active; ws.title = "Strings"
cols = [("ID", "id", 11), ("Where", "area", 30), ("Kind", "kind", 15), ("Text now", "text", 46), ("Your edit", None, 46), ("Notes", None, 30),
        ("Setting key", "key", 20), ("Setting name", "label", 24), ("Placeholders", "ph", 13), ("Plural form", "plural", 26),
        ("Context", "ctx", 14), ("Also shown in", "also", 30), ("Source", "src", 30), ("Function", "fn", 26)]
ws.append([c[0] for c in cols])
for r in rows:
    vals = []
    for _, k, _ in cols:
        v = r.get(k, "") if k else ""
        vals.append(v if v != "" else None)
    ws.append(vals)
n = len(rows) + 1
for i, (h, k, w) in enumerate(cols, 1):
    L = openpyxl.utils.get_column_letter(i)
    ws.column_dimensions[L].width = w
    for c in ws[L][1:]:
        c.alignment = Alignment(wrap_text=h in ("Text now", "Your edit", "Notes", "Plural form"), vertical="top")
        c.number_format = "@"
for c in ws[1]:
    c.fill = PatternFill("solid", fgColor="F3F3F3")
for c in ws["E"][1:]:
    c.fill = PatternFill("solid", fgColor="FFF8E1")
ws.freeze_panes = "B2"
t = Table(displayName="Strings", ref="A1:%s%d" % (openpyxl.utils.get_column_letter(len(cols)), n))
ws.add_table(t)
ws2 = wb.create_sheet("How to use")
lines = [
 ["How to use this sheet"],
 [None],
 ["Every text the GBA DS interface shows, one row per string, from the app's translation catalogue (made by tools/strings_sheet.py)."],
 ["To change a string, type the new text in Your edit. Leave it empty to keep the text as it is. Notes is for anything else (where it reads oddly, a question)."],
 ["Don't change ID or Text now: they are how your edits are matched to the code when the sheet comes back. Rows can be sorted, filtered or reordered freely."],
 [None],
 ["Columns"],
 ["Where: the screen it appears on. Settings rows say their tab, and (advanced) for rows under More options."],
 ["Kind: Setting name, Setting help (the line under a setting), Setting value (one of its choices), Row name / Row help (a Settings row that opens a page or acts), Label, Help / message, Message (with values filled in)."],
 ["Setting key / Setting name: the gba-ds.cfg key the string belongs to, and that setting's name."],
 ["Placeholders: %d, %s and the like are filled in by the app (a number, a name). Keep them, in the same order, in an edit."],
 ["Plural form: the form used when the number isn't 1; edit it in Notes if it should change too."],
 ["Also shown in: other screens that use the same string. One edit changes it everywhere."],
 ["Source / Function: where it is in the code."],
 [None],
 ["Known gaps"],
 ["Pause menu (older pages): strings of the pause menu's pages from before the rework. Some may no longer be shown; the screen-by-screen review will settle which."],
 ["Not listed: button names drawn as prompts (A, B, HOME, START), the GitHub address, game names, and text from the games or from RetroAchievements' server."],
 ["Where is worked out from the code and may be broad for shared messages (Menus (shared), Settings)."],
]
for l in lines: ws2.append(l)
ws2.column_dimensions["A"].width = 120
for c in ws2["A"]: c.alignment = Alignment(wrap_text=True, vertical="top")
for r in (1, 7, 16): ws2.cell(r, 1).font = Font(bold=True, size=13 if r == 1 else 11)
wb.save(os.path.join(OUT, "gba-ds-interface-text.xlsx"))
print(len(rows), "strings ->", OUT)
