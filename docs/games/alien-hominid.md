# Alien Hominid

| | |
|---|---|
| Releases | `BAHP` Europe |
| Dumps | `BAHP` cartridge `dff47236` (tested) |
| Profile | `src/profiles.c`: the `BAHP` entry |
| Tests | `tests/regress/alien-hominid.json` (`tools/regress.py alien-hominid`) |
| Toggle | `none`: one picture · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list alien-hominid`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

START opens a hand-held gadget with the score, lives and continues. That is the game's own status screen, so it is on the second screen during play, with the level's two bars moved onto it.

## Rules

**AH-1. Logo.** The title's ALIEN HOMINID in its black outline, without the ™, the green or PRESS START.

**AH-2. In a level: the gadget with the bars on it.** START's gadget screen (SCORE, LIVES, CONTINUES), opened on the hidden copy, without Continue and Quit Game, taken again about once a second. Under its three lines are the two bars from the top left of the game screen with their icons, live, at twice their size. The same on foot, driving and in the saucer, in every level.

**AH-3. What stays on the game screen.** A boss's bar and the arrows. The heart and coin the game shows for a moment as a life goes are shown nowhere: the gadget counts them.

**AH-4. The pause and fades.** Paused, the last picture stays. The second screen fades to black and back with the game.

**AH-5. Logo elsewhere.** The makers' screens, the title, the menus, a level's card, the story, GAME OVER and the high scores.

## Addresses and how it was checked

A level: BG0CNT 0x1C00 and the first sprite 16x16 at 0,1, tile 0, priority 0 (its palette changes with the weapon). The gadget: BG0CNT 0x1C40, BG1CNT 0x1D48. The EEPROM save from GameFAQs loads as `tools/sharkport.py` writes it, with no `--magic`. Levels 1-2 to 3-4 were each opened from it and looked at. The recorded run (FatRatKnight) matches read for read but doesn't get past Level 1-1 here: it ends in GAME OVER three times, so it only shows that level.

## Not covered yet

- The mini-games on the gadget (the logo).
- No boss was seen with its bar beyond the first level's.

## For the merge

Changelog line:

- **Alien Hominid** (Europe): the alien's gadget on the second screen, with your score, lives, continues, grenades and shots.

Wiki, Supported games:

**Alien Hominid**. START opens a hand-held gadget with the score, lives and continues. That is the game's own status screen, so it is on the second screen during play, with the level's two bars moved onto it.
