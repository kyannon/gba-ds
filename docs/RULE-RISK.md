# Rule risk: how likely a game's rules are to break where no case looks

`tools/rule_risk.py` scores every supported game's rules by how likely they are to fail in
situations the regression cases don't cover. It is meant for auditing: find the rulesets most
likely to surprise the owner or a player, see what they lean on, and see what would make them
sturdier. It is an estimate, not a test. A low score doesn't mean a game is safe to change
without running its cases.

```
tools/rule_risk.py                    # the table; build/rule-risk/report.md (+ .json) with every game in detail
tools/rule_risk.py fire-emblem        # one game in detail, with what would make it sturdier
tools/rule_risk.py --methods          # the detection methods ranked by how often they broke
tools/rule_risk.py --rules            # every rule, most exposed first
tools/rule_risk.py --validate         # leave-one-game-out check against each game's own fix rate
tools/rulerisk/backtest.py 2026-11-15 # score the games as they stood that day, compare with the escapes since
```

Measured responsiveness comes from a regression run's logs: after `tools/regress.py` (whole or
for some games), `build/regress/<case>/gba-ds.log` holds GBADS_DEBUG's `capture: N ms, F frames`
lines, and `rule_risk.py` reads them (`--regress-report DIR` for another folder). Without
them the table shows an estimate from the profile (macro, settle and stable frames).

## Where the numbers come from

**The history** (`tools/rulerisk/fix_history.py`): every non-merge commit that touched
`src/profiles.c` with a fix-like message (299 of them, Oct 10 to Nov 29, 2026) was read. New
games, owner's changes of mind, refactors and visual polish were left out. The 146 rule fixes
that are left are classified by hand: the game, the **detection method** the rule leaned on,
and the **failure mode**. Whether a fix was reported from outside the cases (the owner on the
device, a player, a GitHub issue) is read from the commit message: 94 of the 146 were (73 by
the owner, 21 by players). The other 52 were found while working.

**The profiles** (`src/profiles.c`): for each game, its profile entry, its regions' variant
patches and every function, table and `#define` reachable from them. Helpers that more than
four games reach are counted as shared code, not the game's. In that footprint the tool
counts the uses of each method (RAM addresses read, register reads and probes, pixel probes and
colours, sprite rules, rects and row fields, button constants, frame waits and timing fields,
derived values, copies, the logo recipe's options). It also counts the patterns the history
says go wrong:

| Smell | Why |
|---|---|
| a mode byte compared with one value (MemProbe without a range, `emu_read8(...) == N`) | 20 fixes were contexts with a value never seen (`incomplete`), 21 were values also taken elsewhere (`overload`) |
| a display register compared whole (`mask 0xFFFF`, `emu_io16(...) == 0x1F40`) | 4 fixes: water turning BG0 off, a priority bit, attacks switching BG2-3 off, a level with fewer layers |
| a sprite box whose left edge is just off screen (x from -31 to -1) | 12 fixes were ranges one step too tight; three were course maps sliding further left |
| a region with moved addresses or its own patch, with few cases | 12 fixes were regional |
| values matched one by one, override switches (`logoIf`, `stay`, `freeze`...) | edge cases caught by hand instead of one state that covers them |

**The rules files** (`docs/games/`): live and retired rules, edge clauses in each rule
("except", "unless", "but", "instead", "only while", "until", "also", "too"...), "Not covered
yet" items, the releases. **The cases** (`tests/regress/`): cases per rule, the rules cited,
the cases per release.

## The detection methods, ranked

From `tools/rule_risk.py --methods` (Nov 30, 2026). "Uses" are counted differently for each
method, so the per-use rate is only roughly comparable across methods. The per-game rate is
the cross-check.

| Rank | Method | Fixes | Games using it | Fixes per game using it | Fixes per 100 uses | Main failure modes |
|---|---|---|---|---|---|---|
| 1 | RAM byte read as a mode / flag | 50 | 77 | 0.65 | 8.7 | incomplete 17, wrongvar 11, region 8 |
| 2 | sprite rules (tile, palette, box) | 24 | 62 | 0.39 | 8.5 | content 8, range 8, overload 4 |
| 3 | live copies (twins, climb, workers) | 7 | 11 | 0.64 | 6.6 | content 2, race 2, sticky 1 |
| 4 | fixed geometry (rows, rects, layer roles) | 14 | 82 | 0.17 | 6.4 | content 6, overload 3, range 3 |
| 5 | logo extraction recipe | 8 | 91 | 0.09 | 6.5 | content 6, region 1, range 1 |
| 6 | frame timing, settle, grace | 15 | 73 | 0.21 | 5.5 | race 11, content 3, sticky 1 |
| 7 | display-register signature | 10 | 54 | 0.19 | 4.3 | exact 4, overload 3, incomplete 2 |
| 8 | hidden copy's button macro | 11 | 81 | 0.14 | 1.9 | nav 8, race 2, content 1 |
| 9 | screen pixels and colours | 7 | 42 | 0.17 | 1.3 | content 4, overload 3 |
| 10 | values derived from memory structures | 0 | 41 | 0.00 | 0.0 | |

What the fixes themselves say about each:

- **RAM bytes read as a mode** break most, in three ways:
  - The byte turns out to be something else: a DMA queue's count (Mario & Luigi, twice), a
    scratch byte, free sprite-VRAM blocks (Tony Hawk's 2), a sprite slot the game hands to
    another mark (Final Fantasy I & II), a fixed process slot (Fire Emblem).
  - It sticks after its first use: Final Fantasy VI's battle halfword after the first battle,
    FFTA's battle-won marker, Zoids' last window opened.
  - It takes a value nobody saw in testing: a driven finish (mode 0x10) when the tests used the
    debug AUTO's (6), RANK OUT, the mine carts' screen byte equal to a battle's.

  The fixes that lasted moved to **the game's own state for the thing shown**: F-Zero: Maximum
  Velocity's HUD state byte, Mario vs. Donkey Kong's playing flag, Mario & Luigi's scene bytes,
  Fire Emblem's processes found through `virt`. Values derived from memory structures (`virt`,
  pointer chasing) have had no fix since.
- **Sprite rules** break on ranges one step too tight (course maps at x -24 and -27, two-digit
  counters, a "Check" prompt bobbing above row 0), on tiles or palettes that change with
  content (Cream and Tails' card swirl, green items' palette, a World Map's bubble in another
  world), and on look-alikes (an enemy's points in the card's tile and palette, a rival's place
  marker). Give boxes room (x from -64 when a piece slides) and tell look-alikes apart by
  priority or shape (`prio1`, `shapes`), not by more tiles.
- **Live copies** are few but fragile: every one of their seven fixes came from play the cases
  hadn't reached (a state loaded mid-setup, a raised pad, a camera target that is really a
  timer).
- **Fixed geometry** breaks where a layer has another job in one level (Ninja Five-O's BG0
  as the Launch Site's red fade, Super Mario Advance 2's BG3 scenery at priority 3) or the
  content is wider (long unit names, Japan's narrower windows).
- **Timing** breaks as races: a grace shorter than a pipe's fade, a one-frame-late layer, a
  transient two-turns-in-a-row missed, a capture started mid-step. Prefer a state to wait for
  over a frame count.
- **Display-register signatures** are fine when masked (layer bits, not priority bits) and
  fragile when compared whole.
- **Macros** (the hidden copy's buttons) break on assumptions about the save: a Bag that wraps,
  Sight as Rosa's fifth spell, a menu left open in the state, a level's box on World-e. Check
  each step's screen before pressing on.
- **Pixels** rarely break, because the code that uses them mostly checks a picture's shape
  after the fact. When they do, it's content: a high Attack's lights over a probe, a
  see-through menu edge taking the room's colours, a colour patch.

The failure modes overall: content 31, overload 21, incomplete 20, race 18, wrongvar 13,
region 12, range 12, nav 8, sticky 7, exact 4.

## The score

For each game:

1. **Exposure**: the uses of each method in the game's footprint, times the method's hazard
   (its fixes over its uses today, smoothed toward the mean with a prior of 20 uses).
2. **Smells**: × (1 + 0.06 per single-value mode read + 0.15 per tight sprite box + 0.05 per
   whole-register compare + 0.10 for a region's own patch + 0.01 per button constant (to 40)
   + 0.005 per frame wait in code (to 60)), divided by (1 + 0.05 per ranged probe).
3. **Patchwork**: × (1 + 0.08 × (edge clauses a rule + half the override switches a rule
   + 0.3 per "Not covered yet" item + 0.2 per value matched one by one a rule)).
4. **Blind spots**: × (1 + 0.35 per release with moved addresses or its own patch and few cases
   + 0.1 per other release with few cases). "Few" is under 2 cases or under a tenth of the game's.
5. **Coverage**: × (1 − 0.4 × coverage), coverage being half cases per rule (2 a rule counts
   as full), three tenths the share of rules a case cites, a fifth the share of releases with
   enough cases.

That product is the game's static estimate. It is turned into **expected faults the cases miss**
with a latent-fault model:

- A game has some number of rule faults that only play outside the cases finds. Play finds a
  share of them by the game's age *a* (days since its code first appeared in the profiles):
  0.75 × (1 − e^(−a / 5.4)). Where its **device rounds** are recorded
  (`tools/rulerisk/device_rounds.py`, from Dec 7, 2026), each round finds 1 − e^(−1/5.4), about
  17%, of what is left of the findable share, so after *n* rounds 0.75 × (1 − 0.83^n), and the
  game's share is the larger of the two. A **clean round** (nothing wrong; "tested and working",
  also when something moves from test builds to a release) raises the share found without adding
  a fault, so it lowers the faults expected to remain.
  - The 5.4 days is fitted by maximum likelihood to the days between each game's arrival and
    each fix reported from outside the cases. 69 of the 94 came in a game's first week, 12 in its
    second, 13 in the two weeks after, none later.
  - The 0.75 is a judgment: what play never finds can't be measured from fixes.
- The static estimates are scaled so that what they say play should have found adds up to the
  94 escapes that were found.
- Each game's own record moves it: its estimate is a Gamma prior (shape 2), updated with
  the escapes found in it, **each weighed by how it was fixed** (from Dec 7, 2026): a found
  fault says the code it was found in was fragile, but the fix changed that code. A sturdy fix
  (the rule leans on something sturdier now: the game's own state, another method, look-alikes
  told apart by priority or shape) counts 0.3 of a fault; a patch (the same method widened,
  narrowed or extended) 0.7; a fix whose rule broke again later 1 (it was fragile after all).
  `FIX_DETAIL` in fix_history.py gives a fix's rule and kind; without it the failure mode decides
  (wrongvar, sticky and nav fixes sturdy, the rest patches). What's left is the expected number of
  faults not yet found, (2 + weighed escapes) / (2 / estimate + share found) × (1 − share found).
  The chance of at least one follows from the same distribution.
- **Tested** (a column of its own): half the game's coverage (above), half the share of what
  play would find that it has been played enough to find (rounds or age, over the 0.75). It says
  how hard a game has been tried; the score says how likely its rules are still to break. A
  game can be well tested and still risky (faults keep coming), or barely tested and quiet.
- The **score** (0-100) is half the game's rank among the games and half its expected faults
  on a log scale, between the lowest and highest. The grades go A (under 20) to E (80 and over).

## How good is it?

- **The Dec 7, 2026 changes** (device rounds, weighed fixes, Tested) were checked with the
  back-test as of Nov 15, Nov 22 and Nov 29, against the scoring before them: the same result
  (rank correlation −0.08 / 0.11 / −0.01 against −0.06 / 0.10 / −0.02; 1 of the 17 later
  escapes in the top third either way). 16 of those 17 escapes were one game's (Sonic Pinball
  Party's live view, 5 on each date), so the back-test can't tell the weights apart: they are
  judgments, to be checked again as rounds are recorded. Leave-one-game-out is unchanged (0.41):
  it tests the static estimate only.
- **Every fix classified** (Dec 7, 2026, later the same day): each fix in fix_history.py now has
  its rule and kind in `FIX_DETAIL`, read from its commit's message (49 of the 106 that count are
  sturdy, 48 patches, 9 fragile), and the device rounds the games' progress docs record are in
  device_rounds.py. A rule keeps no part after a slash where its fixes were to the same thing,
  so a later fix makes the earlier fragile; a region's own address has a part of its own
  (`/jp`). Two Dragon Ball Z fixes filed under Legacy of Goku II were the first game's: with them
  moved, leave-one-game-out is 0.36 (0.38 on that morning's `dev`, 101 games).
- **Fix by fix** (Dec 7, 2026, evening): a commit with several fixes (`6f84e216`, `/2`, `/3`)
  was weighed once, by its first fix's kind. Each is now weighed on its own with its own
  `FIX_DETAIL`: 117 fixes count (54 sturdy, 54 patches, 9 fragile). The largest moves: 007:
  Everything or Nothing +10 (two of its three Dec 3 fixes were patches), Golden Sun +5, Sonic
  Pinball Party +4. Leave-one-game-out unchanged (0.36).

- **Leave one game out** (`--validate`): hazards from the other games' fixes, the game's static
  estimate (without its own record or coverage) against its own fixes per day since it came:
  a Spearman rank correlation of **0.43** over 91 games. The smell weights were chosen with
  the history in view, so that figure is somewhat optimistic. For comparison: the lines of
  profile code alone give 0.37, a flat count of every method's uses 0.39, and a ridge Poisson
  regression fitted over 17 of the features, left out one game at a time, 0.41. The simple
  weights do as well as a fitted model, and the data doesn't support more precision.
- **Out of time** (`tools/rulerisk/backtest.py`): scored as of Nov 8, Nov 15 and Nov 22 with only
  the fixes known then, against the escapes reported since in the games that existed then. Only
  7, 1 and 1 such escapes happened, because nearly all come in a game's first two weeks. That's
  too few to confirm or refute the ranking: 4 of the 9 fell in the top third then, where chance
  gives 3.
- The strongest single fact the history gives is **newness**. A game in its first week has
  most of its faults still to find, whatever its profile looks like. So the top of the table is
  mostly the newest and largest profiles (Mega Man Battle Network 3 and 4, a day old), then the
  big older ones with long records (Final Fantasy Tactics Advance, Super Mario Advance 4,
  Advance Wars, Pokémon).

## What it can't see

- **Counts are pattern matches** over C, not a parse: a colour literal used for recolouring
  counts as a pixel use, a button constant in a comment-free table counts as a macro step.
  Units differ by method.
- **Fixes are attributed to one method**, the one the rule leaned on; some fixes involved two
  (listed twice where clearly so).
- **Discovery is read from commit messages** ("owner", "device", "bug report", "player",
  "issue #n"). A fix found by the owner but described without those words counts as found
  while working.
- **Coverage is a judgment.** In the history, games with more cases had more fixes, because
  each fix brings a case. The discount assumes a covered context is one fewer blind one.
- **Releases are thin rather than missing**: every release in the fixtures has some case,
  so the regional blind spot is about having few.
- The history covers seven weeks in which the owner tested each new game hard. The absolute
  numbers (expected faults, chances) assume testing at that pace. The ranking is the part to
  trust.

## Keeping it current

After each device test of a game's build (the owner's report, a player's), add a round to
`tools/rulerisk/device_rounds.py`: the date, the build, and how many faults it found (0 for
"tested and working", including as something moves from test builds to a release). Each
fault's fix goes in fix_history.py as below, with its rule and kind in `FIX_DETAIL`.

When a commit fixes a rule (the profile changed because a rule didn't hold somewhere), add it
to `tools/rulerisk/fix_history.py`: the commit, the game's rules-file slug, the method that
failed and how it failed (the codes are at the top of that file). Say in the commit message
where it was found (the owner's device, a player's report, an issue), since the tool reads
that. Then `tools/rule_risk.py` picks it up; nothing else to update.
