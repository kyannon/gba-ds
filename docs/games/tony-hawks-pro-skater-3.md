# Tony Hawk's Pro Skater 3

| | |
|---|---|
| Releases | `AT3E` USA and Europe · `AT3F` France · `AT3D` Germany (each with its own View Goals heading) |
| Dumps | `AT3E` cartridge `f669a368` (tested) · `AT3F` cartridge `8d132067` (tested) · `AT3D` cartridge `74174675` (tested) |
| Profile | `src/profiles.c`: the `AT3E` entry; variants `AT3F`, `AT3D` |
| Tests | `tests/regress/tony-hawks-pro-skater-3.json` (`tools/regress.py tony-hawks-pro-skater-3`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list tony-hawks-pro-skater-3`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**TH3-1. Goal list during a run.** During a run the second screen shows the level's goal list (the pause menu's View Goals) in the middle of the screen, over the level itself (without the skater or the score, in greyscale at three tenths of its brightness, held still from the run's start: GEN-29), brought up on the hidden copy and kept up to date.

**TH3-2. Logo at the menus.** Back at the menus the second screen shows the logo. The logo is the title's oval badge with the lettering over it, its edge a smooth oval without the navy it fades to on the title's blue.

**TH3-3. Controls picker.** The quick bar's Controls (as TH2-4) offers GBA, Four buttons or Auto (four buttons while skating). The first time the game is played it asks which (GEN-32), its PlayStation being Auto.

## Not covered yet

- France and Germany have a run only: their menus (the logo, TH3-2) haven't been run.
- Only the first level's goals were used; the other levels and the end of a career haven't been tried.
