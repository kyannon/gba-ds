# Jurassic Park III: Island Attack (Dino Attack in Europe, Advanced Action in Japan)

| | |
|---|---|
| Releases | `AJQE` USA (Island Attack) · `AJQP` Europe (Dino Attack) · `AJQJ` Japan (Advanced Action) |
| Dumps | `AJQE` cartridge `1e7048d2` (tested) · `AJQP` cartridge `ddceb011` (tested) · `AJQJ` cartridge `d18f75e5` (tested) |
| Profile | `src/profiles.c`: the `AJQE` entry |
| Tests | `tests/regress/jurassic-park-iii-island-attack.json` (`tools/regress.py jurassic-park-iii-island-attack`) |
| Toggle | `none`: one picture · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list jurassic-park-iii-island-attack`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

The pause only adds STAGE, CREDIT, HIT and TIME to the dimmed scene. What matters in play is the health bar, the item in hand and what is carried, so those go to the second screen, larger, over the place itself.

## Rules

**JPIA-1. Logo.** The title's skeleton sign with JURASSIC PARK III and the release's own subtitle, without the ™ or the lines under it.

**JPIA-2. In a stage: health and item on the second screen.** The health bar at the top, the item box with its count under it, and beside it what is carried (a key), at twice their size, over the place itself without its characters, held still at 45% of its brightness (GEN-29). The same on foot, on the motorbike and under the parachute, which have no item box.

**JPIA-3. What stays on the game screen.** The warnings and conversations.

**JPIA-4. The pause.** Its lines are on the game screen; the health and item stay on the second, the place behind them darker with the game's.

**JPIA-5. Logo elsewhere.** The makers' screens, the title, the map before a stage, scenes between two black bars (the game takes its HUD away), a stage's results.

## Addresses and how it was checked

The HUD is sprites of priority 0 told by their places: the health bar 8x8 and 16x16 from 8,8, the item box 32x32 at 104,4, its count at 120,26, what is carried 16x16 at 220,140. Its palettes change from stage to stage, and its tiles move on when something is carried or the pause's words come first. A whole recorded run on the USA release (Chamale, 28 minutes, matched read for read: 97,511 of 97,511) was played in the app to the end and looked through every 8 seconds.

## Not covered yet

- STAGE, CREDIT, HIT and TIME on the second screen: TIME runs, so a copy of it would always be behind.
- The continue screen.

## For the merge

Changelog line:

- **Jurassic Park III: Island Attack** (USA; Dino Attack in Europe, Advanced Action in Japan): your health, weapon and what you carry on the second screen, over the place you're in.

Wiki, Supported games:

**Jurassic Park III: Island Attack (Dino Attack in Europe, Advanced Action in Japan)**. The pause only adds STAGE, CREDIT, HIT and TIME to the dimmed scene. What matters in play is the health bar, the item in hand and what is carried, so those go to the second screen, larger, over the place itself.
