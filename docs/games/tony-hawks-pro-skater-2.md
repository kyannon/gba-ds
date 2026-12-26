# Tony Hawk's Pro Skater 2

| | |
|---|---|
| Releases | `ATHE` USA and Europe · `ATHF` France · `ATHD` Germany · `ATHJ` Japan (SK8: its own badge and a later title) |
| Dumps | `ATHE` cartridge `812dc57a` (tested) · `ATHF` cartridge `f0efc9d8` (tested) · `ATHD` cartridge `6d236181` (tested) · `ATHJ` cartridge `91f93500` (tested) |
| Profile | `src/profiles.c`: the `ATHE` entry (with `ATHF`, `ATHD`); variant `ATHJ` |
| Tests | `tests/regress/tony-hawks-pro-skater-2.json` (`tools/regress.py tony-hawks-pro-skater-2`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list tony-hawks-pro-skater-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**TH2-1. Goal sheet during a run.** During a run the second screen shows that run's goal sheet (Free Skate, Single Session, the career checklist), copied from the game screen when it's shown, without the sprites the game draws over it.

**TH2-2. Sheet stays.** The sheet stays up through the run, pauses and loading.

**TH2-3. Logo at the menus.** Back at the menus the second screen shows the logo: the title's oval badge with its whole white rim and the red 2 on it (in Japan, SK8's badge with every ray of the yellow burst behind it, out to its tip), and nothing of the picture behind them, inside the 2's bend either.

**TH2-4. Controls picker.** The quick bar (swiped up from the bottom of the touchscreen) has Controls above its status row, centred, offering GBA, Four buttons or Auto (four buttons while skating, GBA in the menus); GBA is the default. The first time the game is played it asks which (GEN-32), its PlayStation being Auto. The second screen itself shows no picker. (Until v1.4.1: a Controls row at the bottom of the second screen.)

## Not covered yet

- Each release has one run (the first level) and the menus; the other levels and the end of a career haven't been tried.
- Two-player play needs a link cable: not tried.
