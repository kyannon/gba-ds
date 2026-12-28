# Riviera: The Promised Land

| | |
|---|---|
| Releases | `BREE` USA · `BREJ` Japan (Yakusoku no Chi Riviera; two revisions) |
| Dumps | `BREE` cartridge `4fb6958d` (tested) · `BREJ` cartridge `f73b840f` (tested), Rev 1 `146097f2` (tested) |
| Profile | `src/profiles.c`: the `BREE` entry (both releases); the logo is cut out by `tools/logo_art.py` |
| Tests | `tests/regress/riviera-the-promised-land.json` (`tools/regress.py riviera-the-promised-land`) |
| Toggle | `views`, `HELD`: in a battle, each fighter's Battle Status (RIV-4) · GEN-14 |
| Status | in development (first test build Dec 27, 2026; changed after the owner's device test, Dec 28, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list riviera-the-promised-land`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

Riviera is played a screen at a time: the player picks where to go or what to look at, and fights in turns. START opens a screen worth having all the time in both: exploring, the map of the area with the place's description; in a battle, the Battle Status of each fighter, with the resistances that decide which item to use. A two-screen GBA would have kept them up (Philosophy 1 and 2). They are shown as the game draws them (3 and 4).

## Rules

**RIV-1. Logo.** The logo is the plain Riviera with its feather that the opening shows in black on white just before the title in colour, drawn in white, the same for both releases. The title's own lettering lies in a painting and couldn't be cut out cleanly (the owner, Dec 28, 2026). It hasn't the small line of the title, The Promised Land.

**RIV-2. Exploring: the map.** While the player moves between places or looks at things in one, the second screen shows the map screen START opens: the area's name, the place's name and what's told of it, and the little map with the place lit. It changes as soon as the player moves on. The mark of where the player is pulses in the game; the picture has it at its brightest. The map stays while SELECT's menu is open, on any of its pages, and as it closes (the owner, Dec 28, 2026).

**RIV-3. A battle: the Battle Status of whoever's turn it is.** While the player chooses an item for a fighter, the second screen shows that fighter's Battle Status: health, strengths, resistances and mastery. It changes with the turn, within a second or so, and has the health of that moment. It's the same when the game is started again without closing GBA DS.

**RIV-4. The other fighters are behind the toggle.** With the contextual toggle on, each press turns to the next fighter's Battle Status, the player's and the enemies', and then back to the first. The next turn starts at whoever's turn it is.

**RIV-5. The last picture stays through attacks and talk.** While an attack plays, while the damage is counted, and while people talk or the player answers, the second screen keeps the picture from just before. The Battle Status then has the health from before the attack.

**RIV-6. The logo elsewhere.** On the title, the chapters' names, the choice of items before a battle, TRIUMPH and the results after it, the evaluations and saving, the second screen shows the logo. So it does while the player has the map or the Battle Status open on the game screen, so the same screen is never on both.

**RIV-7. The rest of the game screen untouched.** But for the little map (RIV-8), the game screen is the game as it draws itself, the Over Drive gauge included.

**RIV-8. The little map leaves the game screen.** While the map is on the second screen, the little map in the top left corner of the game screen isn't drawn, nor its frame: the same map is on the second screen, larger (the owner, Dec 28, 2026). It doesn't show for a moment either as START's or SELECT's screens open and close.

## Addresses

The same in both releases and Japan's Rev 1.

- **`0x02007A00`** the fighters in a battle: 9 of `0x38` bytes, the player's from 0, the enemies from 5; +0x14 the health as it's drawn (it runs down), +0x16 the most it can be, +0x26 and +0x27 the wait.
- **A battle:** the Over Drive gauge's tiles on BG1's second row (`0x06000840` & `0xFFF0` = `0x8200`), or BG0CNT = `0x0040` with an enemy left. BG0CNT is `0x0041` everywhere else, and for some frames between two turns.
- **Exploring:** BG0CNT = `0x0041`, WIN0H = `0x0038`, WIN0V = `0x0018`: the window over the little map in the corner, kept while people talk there.
- **`0x020069EC`** (a byte) the screen, exploring: 2 moving, 3 looking, 4 the map, 5 SELECT's menu and all its pages. As a screen closes it's 2 or 3 again up to five frames before the little map is drawn; as one opens, the little map stays for some frames after it has changed, while DISPCNT has `0x2000`.
- **The place** is told by the little map's tiles (BG0's top left 7 by 3, and what's drawn in them), not by the screen, as the little map isn't drawn there (RIV-8).
- **Choosing an item:** DISPCNT & `0x4000` in a battle, and the white lines of the box with the name and health.
- **The titled screens:** a white line along row 28. The map has the white plate of the place's name on rows 41 to 50, from x 128. The titles are other words in Japan (STATUS ... FOR BATTLE), so the lines tell, not the letters.
- START in a battle opens a menu with Status chosen; A opens it for whoever's turn it is, RIGHT turns to the next. A is taken about 20 frames after the menu's plates are in.

## Not covered yet

- **Chapters, evaluations and most of the story** weren't played. The recorded run we have only fits as far as the first stage.
- **A late battle was reached with raised health** (the state `us-late-turn.ss`): the player's three were given 1200 health so that they lived to their turn. The rest of it is the game's own.

## For the merge

Changelog, under New games: **Riviera: The Promised Land**: exploring, the second screen shows the area's map in place of the little one in the corner; in a battle, the Battle Status of the fighter whose turn it is, and with the contextual toggle, everyone else's.

Wiki, `Supported-games.md`:

### Riviera: The Promised Land

USA and Japan. While you explore, the second screen shows the map screen: the area, the place you're in and what's told of it. The little map in the corner of the game screen is gone, as it's the same one. In a battle, it shows the Battle Status of the fighter whose turn it is; with the contextual toggle you can turn to everyone else's, the enemies' too. The last picture stays while people talk and attacks play. Before and after a battle, and while you have one of these screens open yourself, it shows the logo.
