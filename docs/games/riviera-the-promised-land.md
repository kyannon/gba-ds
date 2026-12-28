# Riviera: The Promised Land

| | |
|---|---|
| Releases | `BREE` USA · `BREJ` Japan (Yakusoku no Chi Riviera; two revisions) |
| Dumps | `BREE` cartridge `4fb6958d` (tested) · `BREJ` cartridge `f73b840f` (tested), Rev 1 `146097f2` (tested) |
| Profile | `src/profiles.c`: the `BREE` entry; Japan's logo in `riv_jpn` |
| Tests | `tests/regress/riviera-the-promised-land.json` (`tools/regress.py riviera-the-promised-land`) |
| Toggle | `views`, `HELD`: in a battle, each fighter's Battle Status (RIV-4) · GEN-14 |
| Status | in development (first test build Dec 27, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list riviera-the-promised-land`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

Riviera is played a screen at a time: the player picks where to go or what to look at, and fights in turns. START opens a screen worth having all the time in both: exploring, the map of the area with the place's description; in a battle, the Battle Status of each fighter, with the resistances that decide which item to use. A two-screen GBA would have kept them up (Philosophy 1 and 2). They are shown as the game draws them (3 and 4).

## Rules

**RIV-1. Logo.** The logo is the title screen's lettering, with the light painted round it and the small line under it, without the feather and the rest of the painting.

**RIV-2. Exploring: the map.** While the player moves between places or looks at things in one, the second screen shows the map screen START opens: the area's name, the place's name and what's told of it, and the little map with the place lit. It changes as soon as the player moves on. The mark of where the player is pulses in the game; the picture has it at its brightest.

**RIV-3. A battle: the Battle Status of whoever's turn it is.** While the player chooses an item for a fighter, the second screen shows that fighter's Battle Status: health, strengths, resistances and mastery. It changes with the turn, within a second or so, and has the health of that moment.

**RIV-4. The other fighters are behind the toggle.** With the contextual toggle on, each press turns to the next fighter's Battle Status, the player's and the enemies', and then back to the first. The next turn starts at whoever's turn it is.

**RIV-5. The last picture stays through attacks and talk.** While an attack plays, while the damage is counted, and while people talk or the player answers, the second screen keeps the picture from just before. The Battle Status then has the health from before the attack.

**RIV-6. The logo elsewhere.** On the title, the chapters' names, the choice of items before a battle, TRIUMPH and the results after it, the evaluations and saving, the second screen shows the logo. So it does while the player has the map or the Battle Status open on the game screen, so the same screen is never on both.

**RIV-7. Game screen untouched.** The game screen is the game as it draws itself, the Over Drive gauge included.

## Addresses

The same in both releases and Japan's Rev 1.

- **`0x02007A00`** the fighters in a battle: 9 of `0x38` bytes, the player's from 0, the enemies from 5; +0x14 the health as it's drawn (it runs down), +0x16 the most it can be, +0x26 and +0x27 the wait.
- **A battle:** the Over Drive gauge's tiles on BG1's second row (`0x06000840` & `0xFFF0` = `0x8200`), or BG0CNT = `0x0040` with an enemy left. BG0CNT is `0x0041` everywhere else, and for some frames between two turns.
- **Exploring:** BG0CNT = `0x0041`, WIN0H = `0x0038`, WIN0V = `0x0018`: the window over the little map in the corner, kept while people talk there.
- **Choosing an item:** DISPCNT & `0x4000` in a battle, and the white lines of the box with the name and health.
- **The titled screens:** a white line along row 28. The map has the white plate of the place's name on rows 41 to 50, from x 128. The titles are other words in Japan (STATUS ... FOR BATTLE), so the lines tell, not the letters.
- START in a battle opens a menu with Status chosen; A opens it for whoever's turn it is, RIGHT turns to the next. A is taken about 20 frames after the menu's plates are in.

## Not covered yet

- **Chapters, evaluations and most of the story** weren't played. The recorded run we have only fits as far as the first stage.
- **A late battle was reached with raised health** (the state `us-late-turn.ss`): the player's three were given 1200 health so that they lived to their turn. The rest of it is the game's own.

## For the merge

Changelog, under New games: **Riviera: The Promised Land**: exploring, the second screen shows the area's map; in a battle, the Battle Status of the fighter whose turn it is, and with the contextual toggle, everyone else's.

Wiki, `Supported-games.md`:

### Riviera: The Promised Land

USA and Japan. While you explore, the second screen shows the map screen: the area, the place you're in and what's told of it. In a battle, it shows the Battle Status of the fighter whose turn it is; with the contextual toggle you can turn to everyone else's, the enemies' too. The last picture stays while people talk and attacks play. Before and after a battle, and while you have one of these screens open yourself, it shows the logo.
