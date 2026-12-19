# Goodboy Galaxy

| | |
|---|---|
| Releases | `2GBP` the cartridge / digital release (32 MB, not in No-Intro: its version isn't identified). Not covered: Goodboy Galaxy (World) (Evercade), No-Intro's only entry, which isn't in the fixtures |
| Dumps | `2GBP` cartridge `159ff629` (tested) |
| Profile | `src/profiles.c`: the `2GBP` entry (`gg_pages`) |
| Tests | `tests/regress/goodboy-galaxy.json` (`tools/regress.py goodboy-galaxy`) |
| Toggle | `views`: every page of START's pause screen, MAP first, TASKS last (GG-2) · GEN-14 |
| Status | on its branch (`game/goodboy-galaxy`), first side build Dec 16, 2026 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list goodboy-galaxy`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

START opens Maxwell's pawsOS: pages turned with L and R, the **MAP** of the planet (the parts explored, Maxwell's place, the area's name and how much is mapped) first and the **TASK MANAGER** (the tasks under way and how much is complete) last, with those the player has unlocked between them (**F.CARDS**, the friendship cards; the **ITEMS** acquired). The map is what a player stops to look at most, so it's what the second screen shows; the toggle turns to the rest (the owner's request, Dec 18, 2026; until then MAP and TASKS turned every 5 seconds).

## Rules

**GG-1. Logo.** The logo is the title's GOODBOY GALAXY lettering (sprites), without the stars below it (the one twinkling just under GALAXY too, between its second A and its X: the owner's note, Dec 18, 2026), the file box or the menu.

**GG-2. In play: the MAP page, the others by the toggle.** While the player is in play, the second screen shows START's pause screen, opened on the hidden copy: its MAP page, and only that with the toggle off (Auto-rotate doesn't turn it). With the toggle on, each press turns to the next page the player has, in the game's order (MAP, F.CARDS, ITEMS, TASKS as they're unlocked), and from TASKS back to MAP (GEN-14; the owner's request, Dec 18, 2026: with more pages unlocked, ITEMS was shown in TASKS' place). Left out, as they're for the hidden copy and not the player (Philosophy, "nothing there should make you look twice"): the L and R buttons at the bottom bar's ends, the START icon (its door and START) at the bottom right, the other pages' small icons on the bar (the ITEMS page's briefcase: the owner's request, Dec 16, 2026; the TASKS page's list on MAP and the half-cut-off MAP pin on TASKS: Dec 17, 2026), and the four arrows on the map pane's frame, which the D-pad scrolls by (painted in their tab's own blue). The shown page's own icon (MAP's pin, TASKS' list) and its name under it are moved across to sit centred on the bar's dim strip (the owner's request, Dec 17, 2026), the same on every page. The pages are taken as soon as the player is in play, again every few seconds, and again as soon as a box the game puts up goes (an item got: so TASKS counts a spare part as soon as it's collected, the owner's bug report, Dec 18, 2026).

**GG-3. Paused in the game: not the same page twice.** While the player has START's pause screen open in the game on its MAP page, the second screen shows the TASK MANAGER page (with the toggle on too); on any other page the second screen stays as it is (MAP with the toggle off). Until Dec 18, 2026 the pause showed the logo (the owner's request).

**GG-4. The title and the opening: the logo.** On the language screen, the title and its file and options menus, and through the opening's scenes, nothing can be taken yet and the second screen shows the logo.

**GG-5. A conversation, a scene in play: the last pages.** Where START doesn't open the pause screen (a conversation's text box, a scene played in the level), the pages taken last stay (GEN-3); before any were taken, the logo.

## Addresses

The game keeps its screens' objects on a heap, so nothing found at a fixed address tells them apart: they're known by their sprites (OAM).

| What | How |
|---|---|
| The pause screen | its START icon at the bottom right: palette 11, 32x32, at x 200-215, y 120-132. Never by tile: the game hands its sprites' tiles out as it goes, other ones once the player has left the first area (the owner's bug report, Dec 17, 2026: the pages stopped being taken) |
| Its page | the bottom bar's one 32x32 sprite in palette 12, the shown page's icon, in a row with the other pages' 16x16 icons (palette 12, rows 128-145): its place in the row is the page (0 MAP, the last TASKS), the row's length how many pages there are. Not by the icon's x: it moves with how many pages are unlocked (the owner's bug report, Dec 18, 2026) |
| Taken again | BG0 coming on or going off (DISPCNT `0x0100`): an item box ("New item acquired"), the pause screen |
| Left out | L and R (16x16, palette 11) at the bar's ends; START (32x32, palette 11, bottom right); the other pages' small icons (16x16, palette 12, on the bar). For the centring: the dim strip is 32x16 pieces in palette 10 in rows 130-145, the page's name 16x8 pieces in palette 10 below it |
| The map's arrows | 8x4 / 4x8 boxes on the frame's tabs at (116, 13), (116, 119), (32, 63) and (204, 63), painted `105AD6` |

## Not covered yet

- The Evercade release (No-Intro's), which isn't in the fixtures: its sprites may differ.
- Later areas and pages unlocked past F.CARDS: the cases are from The Outpost (14-57% mapped), with three and four pages, and a spare part collected (TASKS 1/3).
- Other languages (the language screen at the first start): the page icons are pictures, but the pages' text changes.

## For the merge

Changelog line (New games):

- Goodboy Galaxy: in play, the pause screen's MAP page, without its button prompts; the contextual toggle turns through all its pages (TASKS while the game's own pause screen is on MAP).

Wiki section (Supported games):

### Goodboy Galaxy

In play, the second screen shows the planet's MAP from Maxwell's pawsOS (the pause screen), without its L, R and START prompts or the other pages' icons. With the contextual toggle on, it turns through every page you have (MAP, F.CARDS, ITEMS, TASKS). While you have the pause screen open on MAP yourself, it shows the TASK MANAGER instead. On the title and through the opening, it shows the logo. The release tested is the cartridge / digital one (game code 2GBP); the Evercade release isn't tested yet.

## How the states were made

All from power-on in the harness (English, NEW GAME, the opening skipped with A): `title` (the title and file box), `scene` (the ship's landing in the opening), `dialogue` (the Professor's first line by the Observatory), `play` (Maxwell outside the Observatory, free to move), `paused-map` and `paused-tasks` (START in `play`, then R twice for TASKS). From the owner's bug reports: `upper-floor` (Dec 17), `four-pages` (Dec 18, four pages unlocked) and `spare-part` (Dec 18, a spare part to the left).
