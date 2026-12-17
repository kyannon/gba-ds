# Goodboy Galaxy

| | |
|---|---|
| Releases | `2GBP` the cartridge / digital release (32 MB, not in No-Intro: its version isn't identified). Not covered: Goodboy Galaxy (World) (Evercade), No-Intro's only entry, which isn't in the fixtures |
| Dumps | `2GBP` cartridge `159ff629` (tested) |
| Profile | `src/profiles.c`: the `2GBP` entry (`gg_pages`) |
| Tests | `tests/regress/goodboy-galaxy.json` (`tools/regress.py goodboy-galaxy`) |
| Toggle | `pages`: START's MAP and TASKS pages (GG-2) · GEN-14 |
| Status | on its branch (`game/goodboy-galaxy`), first side build Dec 16, 2026 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list goodboy-galaxy`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

START opens Maxwell's pawsOS: three pages turned with L and R, the **MAP** of the planet (the parts explored, Maxwell's place, the area's name and how much is mapped), the **ITEMS** acquired, and the **TASK MANAGER** with the tasks under way and how much is complete. The map and the tasks are what a player stops to look at, so the second screen turns between them (the owner's request, Dec 16, 2026).

## Rules

**GG-1. Logo.** The logo is the title's GOODBOY GALAXY lettering (sprites), without the stars below it, the file box or the menu.

**GG-2. In play: the MAP and TASKS pages.** While the player is in play, the second screen shows START's pause screen, opened on the hidden copy: its MAP page, then its TASK MANAGER page, turning every 5 seconds (Auto-rotate, GEN-14; by hand with the toggle). Left out, as they're for the hidden copy and not the player (Philosophy, "nothing there should make you look twice"): the L and R buttons at the bottom bar's ends, the START icon (its door and START) at the bottom right, the other pages' small icons on the bar (the ITEMS page's briefcase: the owner's request, Dec 16, 2026; the TASKS page's list on MAP and the half-cut-off MAP pin on TASKS: Dec 17, 2026), and the four arrows on the map pane's frame, which the D-pad scrolls by (painted in their tab's own blue). The shown page's own icon (MAP's pin, TASKS' list) and its name under it are moved across to sit centred on the bar's dim strip (the owner's request, Dec 17, 2026), the same on both pages. The pages are taken as soon as the player is in play, and again every few seconds.

**GG-3. Paused in the game: the logo.** While the player has START's pause screen open in the game (any page), the second screen shows the logo, not the same screen twice; the pages come back as it closes.

**GG-4. The title and the opening: the logo.** On the language screen, the title and its file and options menus, and through the opening's scenes, nothing can be taken yet and the second screen shows the logo.

**GG-5. A conversation, a scene in play: the last pages.** Where START doesn't open the pause screen (a conversation's text box, a scene played in the level), the pages taken last stay (GEN-3); before any were taken, the logo.

## Addresses

The game keeps its screens' objects on a heap, so nothing found at a fixed address tells them apart: they're known by their sprites (OAM).

| What | How |
|---|---|
| The pause screen | its START icon at the bottom right: palette 11, 32x32, at x 200-215, y 120-132. Never by tile: the game hands its sprites' tiles out as it goes, other ones once the player has left the first area (the owner's bug report, Dec 17, 2026: the pages stopped being taken) |
| Its page | the bottom bar's one 32x32 sprite in palette 12, the page's icon: at x 20-32 MAP, x 38-48 TASKS, elsewhere ITEMS |
| Left out | L and R (16x16, palette 11) at the bar's ends; START (32x32, palette 11, bottom right); the other pages' small icons (16x16, palette 12, on the bar). For the centring: the dim strip is 32x16 pieces in palette 10 in rows 130-145, the page's name 16x8 pieces in palette 10 below it |
| The map's arrows | 8x4 / 4x8 boxes on the frame's tabs at (116, 13), (116, 119), (32, 63) and (204, 63), painted `105AD6` |

## Not covered yet

- The Evercade release (No-Intro's), which isn't in the fixtures: its sprites may differ.
- Later areas and a longer task list: the cases are from the game's first area (The Outpost, 14% mapped, no tasks yet). The TASKS page with tasks on it isn't checked.
- Other languages (the language screen at the first start): the page icons are pictures, but the pages' text changes.

## For the merge

Changelog line (New games):

- Goodboy Galaxy: in play, the pause screen's MAP and TASKS pages turning every 5 seconds, without their button prompts.

Wiki section (Supported games):

### Goodboy Galaxy

In play, the second screen shows Maxwell's pawsOS from the pause screen: the planet's MAP and the TASK MANAGER, turning every 5 seconds (or by hand with the contextual toggle), without the L, R and START prompts or the ITEMS icon. While you have the pause screen open yourself, and on the title and through the opening, it shows the logo. The release tested is the cartridge / digital one (game code 2GBP); the Evercade release isn't tested yet.

## How the states were made

All from power-on in the harness (English, NEW GAME, the opening skipped with A): `title` (the title and file box), `scene` (the ship's landing in the opening), `dialogue` (the Professor's first line by the Observatory), `play` (Maxwell outside the Observatory, free to move), `paused-map` and `paused-tasks` (START in `play`, then R twice for TASKS).
