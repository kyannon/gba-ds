# Dragon Ball Z: The Legacy of Goku

| | |
|---|---|
| Releases | `ALGE` USA · `ALGP` Europe (English, French, German, Spanish, Italian) |
| Dumps | `ALGE` cartridge `d47ccff4` (tested) · `ALGP` cartridge `ca6e149c` (tested) |
| Profile | `src/profiles.c`: the `ALGE` entry (`dbz_compose`, the `hud` with `overMap`, a logo mask with the Z drawn again); Europe the `ALGP` variant (its language menu, its counter flag) |
| Tests | `tests/regress/dragon-ball-z-legacy-of-goku.json` (`tools/regress.py dragon-ball-z-legacy-of-goku`) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list dragon-ball-z-legacy-of-goku`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**DBZ-1. Logo.** On the title, the menus and in the intro, the second screen shows the logo, and through the credits after the last fight: DRAGON BALL Z and THE LEGACY OF GOKU from the title screen, without Goku, the FUNimation badge, the copyright lines or the letters' navy shadow on the title's blue; and without the ® beside the Z on the USA's title (the owner's decision, Dec 25, 2026). The title paints Goku's hair over the Z's lower left corner (the game never draws the Z without it), so that corner is drawn again in the game's own red and black, and the Z has a black outline of one thickness all round: see Exceptions.

**DBZ-2. The pause menu, always.** Walking about, the second screen is the pause menu (START) as the game draws it: Level, Experience and To Next Level at the top, HP, Ki and Time at the bottom right. It's opened in the background on a silent copy of the game about once a second; your game is never paused. Its list of options (Quests to Exit, with the cursor) is left out: the panel is there, empty, for the HUD (DBZ-3).

**DBZ-3. The top-left HUD, as the game has it.** Walking about, whatever the game shows at the game screen's top left leaves it for the middle of that empty panel, live: the HP and Ki bars, whole in a conversation too (where the game's box covers them), or, in their place, the counter (DBZ-4). Only one of them is there at a time, as on the game screen. They're whole in every area, whatever colours the game gives them there. That includes the moment Goku's flight runs out over water, when he turns red and is put back on the shore (until v2.0 the middle of the bars stayed on the game screen then, and only their two ends moved). When the game screen goes black between two places, they stay as they were until the picture goes on.

**DBZ-4. The counter, when the game shows it.** While SELECT is held, or while Goku flies (R, which uses up what the counter counts), the game shows a counter at its top left instead of the bars: an icon and a count, such as 00/06. The second screen shows it in their place, live, and the bars again once the game does; it never shows on the game screen, not even on the frame it comes up; only the counter (its icon sprite and its box), not whatever else is in that corner (a ki blast, a squirrel, even one between the icon and the box). (Until v1.4.5's later test builds, the counter was always on the second screen, below the bars.)

**DBZ-5. Elsewhere.** In the game's own pause menu and its screens, and in the story's pictures and scenes, the second screen keeps the last picture (without the bars where the game shows none). Conversations and anything else over the field stay on the game screen, their boxes and text whole, in every release, also when someone speaks while Goku flies or SELECT is held (until Dec 26, 2026 the text box went to the second screen then); the counter stays on the second screen as it was meanwhile. (Until the Legacy of Goku II branch's first test build, the European release read the counter's flag at the USA's address, where it holds 0xFF: walking about, BG0 always went with the HUD, so a conversation's box and text left the game screen and the bars went with them.)

**DBZ-6. One screen.** With one screen, the game plays as it is.

## Exceptions

DBZ-1's Z is an exception to the philosophy's "only the game's own graphics": about 500 of the logo's pixels aren't the game's. Most are the corner under Goku's hair: the Z's left edge carried on in the line it has above the hair, down to its bottom edge. The rest are the parts of its outline that are thin on the title, or lost in its shadow. The colours are the game's own (the Z's red and its outline's black). The owner asked for the whole Z on Oct 31, 2026, and for the cleaner outline on Dec 25, 2026. `tools/make_logo_masks.py` (`dbz`) works the shape out from the title and stores the drawn pixels with the mask (`patchAt` / `patchRgb`). Until Dec 25, 2026 the Z's shape came from the owner's SVG of the logo, which didn't quite fit the game's Z.

## Not covered yet

Tried in the USA release from the owner's reports (the title, the pause menu, walking about, charging ki and a conversation on the first island), and in the European release from a new game (the opening on the first island: walking about, SELECT's counter, Gohan's first conversation). Every area, the fights and the ending were played through with a recorded run of the USA release (Dec 26, 2026). In Europe the same run's buttons go as far as Frieza's last forms (`gba-ds-tests/movies/`), and the end of the fight was played with Goku's health kept full, to the credits.

## Facts found so far (for sessions)

| What | Where / value (USA) |
|---|---|
| Walking about | DISPCNT `0x1F40`, BG0CNT `0x1C00` |
| BG0's boxes | its map (`0x0600E000`): the counter's box is columns 3 to 9, rows 1 to 3, its corner (tile `0x64`) at `0x0600E046`; conversations' and messages' boxes start at row 2 or lower. Copied in as late as line 12 of the picture |
| Goku's health | `0x02013270`, its most `0x02013274` (Europe `0x0200FA30`, `0x0200FA34`), a word each; `0x030007CC` is a copy for the bars |
| Pause menu | DISPCNT `0x1F00`, BG0CNT `0x1C0F`: BG1 the text, BG2 the panels (translucent over BG3), BG3 the title art, the cursor a sprite |
| Options panel | the bottom-left panel: border at x 9 / 150, y 81 / 150; inside x 11-147, y 84-147 |
| Credits | DISPCNT `0x0D20`, BG0CNT `0x1C0C` |
| Story pictures | DISPCNT `0x0800` (BG3 alone) |
| Black between two places | the field's display setup, the whole palette black (the backdrop, `0x05000000`, is white otherwise) |
| Title | mode 4 (DISPCNT `0x0404`) with the subtitle, then mode 0 (`0x0900`, BG3 the picture, BG0 Press Start); A skips the intro |
| HP / Ki bars | four sprites, priority 1, always at 8,8 24,8 40,8 72,8; their palettes are the first ones free (14, 15; with other characters about, any from 8); tiles 1-16, or 17-32 in a conversation (the portrait takes the first) |
| SELECT's counter | with SELECT held or flying (R): an icon sprite at 6,12 (palette 15, or 11 in Hell's fields: the first one free) and a box on BG0 (BG0 has nothing else walking about but conversations' boxes); `0x0200384C` bit `0x08` is set while it's shown, the bars back when it clears; Europe `0x0200000C` (the same block, 0x3840 lower; the USA's address holds 0xFF there) |
| The count | `0x030007AD` (what flying uses up; set it to fly in tests: `us-flying.ss` was made by poking it to 6); Europe `0x030007A9` |
| Talking | A, facing someone: on the first island, Gohan (his first conversation, "Daddy, ..."), up and right of where Goku starts |
