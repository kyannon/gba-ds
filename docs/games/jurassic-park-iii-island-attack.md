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

The pause only adds STAGE, CREDIT, HIT and TIME to the dimmed scene. Those four go to the second screen for the whole stage, with what matters in play beside them: the health bar, the item in hand and what is carried, larger, over the place itself.

## Rules

**JPIA-1. Logo.** The title's skeleton sign with JURASSIC PARK III and the release's own subtitle, without the ™ or the lines under it.

**JPIA-2. In a stage: health, the four lines and the item on the second screen.** The health bar at the top in the middle, at twice its size; the pause's STAGE, CREDIT, HIT and TIME at the bottom left; the item box with its count to their right, at twice its size; what is carried (a key) at its right, at one and a half times. Behind them is the place itself without its characters, held still at 45% of its brightness (GEN-29). The same on foot, on the motorbike and under the parachute, which have no item box. The four lines are taken from the hidden copy four times a second, so TIME moves in quarters of a second; where the game doesn't let START pause (a conversation, whose time stands still) they stay as they were.

**JPIA-3. What stays on the game screen.** The warnings and conversations. Of the HUD nothing: not as a room comes up, and not while another item is chosen either (its box slides in from the side). *The bright bands across the top of the first stages are the game's own picture, sunbeams, not a rest of the HUD.*

**JPIA-4. The pause.** Only PAUSE is on the game screen: STAGE, CREDIT, HIT and TIME are on the second one, as in play. The second screen keeps everything, with the time the game was paused at, the place behind it darker with the game's.

**JPIA-5. Logo elsewhere.** The makers' screens, the title, the map before a stage, scenes between two black bars (the game takes its HUD away), a stage's results.

## Addresses and how it was checked

The HUD is sprites of priority 0 told by their places: the health bar 8x8 and 16x16 from 8,8, the item box 32x32 at 104,4, its count at 120,26, what is carried 16x16 at 220,140. Its palettes change from stage to stage, and its tiles move on when something is carried or the pause's words come first. A whole recorded run on the USA release (Chamale, 28 minutes, matched read for read: 97,511 of 97,511) was played in the app to the end and looked through every 8 seconds. The pause's four lines are 8x8 and 16x16 sprites at x 60-178, y 80-136 at priority 0, where nothing else of that priority is in play. The sprites for the next frame are ready at 0x03005D30 in all three releases: the HUD is known there a frame before it is drawn.

## Not covered yet

- The continue screen.

## For the merge

Changelog line:

- **Jurassic Park III: Island Attack** (USA; Dino Attack in Europe, Advanced Action in Japan): your health, weapon, what you carry, and the stage, credits, hits and time on the second screen, over the place you're in.

Wiki, Supported games:

**Jurassic Park III: Island Attack (Dino Attack in Europe, Advanced Action in Japan)**. The pause only adds STAGE, CREDIT, HIT and TIME to the dimmed scene. Those four go to the second screen for the whole stage, with what matters in play beside them: the health bar, the item in hand and what is carried, larger, over the place itself.
