# Pokemon Pinball (GBC)

| | |
|---|---|
| Releases | `cjng` USA and Australia (Rumble Version). Europe (`cjl9`, five languages) and Japan (`c9wf`): their addresses not checked yet, so not handled: they play on one screen as any Game Boy game (GB-3) |
| Dumps | `cjng` Rumble Version, SGB Enhanced, GB Compatible `03ce8d9a` (tested) · `cjl9` Rumble Version, SGB Enhanced, GB Compatible `39c432a4` (tested) · `c9wf` Rumble Version, SGB Enhanced, GB Compatible `13c70de9` (tested) |
| Profile | `src/profiles.c`: the `cjng` entry (`logo`: the title screen through `logoMaskPPG`, made by tools/make_logo_masks.py's `ppg`, PPG-6; `gbTwin`: GB-18's copy for the other half; `ppg_enter`, `ppg_step`, `ppg_hold`) |
| Tests | `tests/regress/pokemon-pinball-gbc.json` (`tools/regress.py pokemon-pinball-gbc`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | on its branch, `game/pokemon-pinball-gbc`, first step |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list pokemon-pinball-gbc`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) and the [Game Boy rules](../GAME-BOY.md).

Unlike the GBA game, which scrolls one tall table, each field here is two screens, a top half and a bottom half, and the game draws only the one the ball is in, going white for a moment as the ball crosses. The owner asked for the ball to pass between the halves as smoothly as possible, so the game plays like the GBA Pokémon Pinball's two-screen table (PP rules). Facts and sources: `docs/PINBALL-GBC.md`.

## Rules

**PPG-1. Off the fields: one screen.** On the title, the menus, the field select, the Pokédex, the options and the bonus stages (one screen each, as the GBA game's are), the game plays on one screen and the second shows the game's logo (PPG-6).

**PPG-2. A field over both screens.** On the Red and Blue fields, the top half is on the top screen and the bottom half on the bottom screen. The half the ball is in is the game itself; the other is a still picture of that half, as the game draws it, with its lights, scores and Pokémon as they were when it was taken, without the ball or the score bar (taken three frames after the copy's ball is hidden: the game's sprites show a frame late, and a still taken sooner kept the ball, the owner's note, Dec 22). The still is taken by a hidden copy of the game (GB-18) when the field comes up, and each time the ball crosses: then it is of the half the ball has just left, from the game's own last moment there, so it takes three of the copy's frames and is there before the ball is back (it was about 25, in the very frame the ball came back in, Dec 22). It stays as it is between: nothing else runs beside the game (the owner's choice, Dec 21: a copy run every frame made the game slow and broke its pictures). Each is the Game Boy's picture in the GBA's frame at the GBA's pixel size (GEN-5).

**PPG-3. Each screen only its own half, and play never hidden.** Neither screen ever shows the other half, nor the game's white. As the ball passes from one half to the other the game stops and blanks its screen for about 14 to 18 frames while it loads the other half; it fades to white and back, stopped, round a new ball. Through those, and only those, both screens keep the pictures they had. GBA DS runs the stopped frames at once, as many in a display frame as fit, up to 24, so the ball is on the other screen in the next picture or two, where it was going, instead of a quarter of a second later (the owner's notes, Dec 21 and 22: the white; a freeze at each crossing; the ball further on than it should be). The first frame of play after a stop has the old half's sprites in the new half's shapes (a Game Boy's screen shows nothing for the frame it comes on in), so it isn't shown either, but it runs at its own speed; from the next one on, everything shows. No other frame of play is ever held or hurried. When the game is stopped is read from the game itself (its screen's step, its blanked palettes, its screen off), not judged from the picture: lights and a ball near the flippers brighten the field too, and that froze play (Dec 22). Of the stopped frames' sound, the last of each display frame is heard, the rest dropped, so the music skips that much.

**PPG-4. The score on the bottom screen.** The black bar of the score and messages is always on the bottom screen, live, and never on the top one (the owner's choice, Dec 21). With the ball in the top half, the game draws its bar there: its rows go on the bottom screen's still, as the game draws them every frame, and the top screen has the top half's last still in those rows, moved sideways to where the half has scrolled; the ball falling past those rows stays on the top screen, over the still, and is kept off the bottom screen's bar (the owner's note, Dec 22: it showed on both). With the ball in the bottom half, the bottom screen is the game as it is: the bar as the game shows it (on the bottom half, only while it has a message up).

**PPG-5. Paused: one screen.** With the game's Save / Cancel menu up, the game is on one screen and the other shows the game's logo (PPG-6); the field comes back over both when it's closed.

**PPG-6. The logo.** Wherever the field isn't over both screens, the second screen shows the game's own logo from the title screen, down to its bottom: Pikachu, the POKéMON PINBALL name, the "Gotta catch 'em all!" tagline, and the Poké Ball with its black motion lines. What's drawn white in it stays white (Pikachu's eye, the ball's white); only the title's white background is see-through. The menu (Game Start, Poké Dex, Option) is left out. The game draws "Game Start" into the same picture as the ball, so there is no ball under "Start": those pixels are filled in from the ball's own colours around them, its white and grey-blue meeting along the curve the rest of the ball shows (the owner's choice, Dec 20: an exception, below) (GB-3).

## Exceptions

PPG-2 to PPG-4: the two-screen field, as the GBA Pokémon Pinball's (already on the Philosophy page's list: the pinball games' tables over both screens) and GB-18's: the game's own graphics, its own table (the other half a still of it), nothing new drawn.

PPG-3, PPG-4: the game's own screen held through its blanks and fades instead of going white, the time the game stands still for them run through at once (the game itself is unchanged and plays every frame), and its score bar moved to the bottom screen while the ball is in the top half (the owner's choice, Dec 21; on the Philosophy page's list).

PPG-6: the ball's lower edge under "Start" on the logo, about 150 pixels the game never shows, filled in from the ball's own colours (the owner's choice, Dec 20, over a logo with a bite out of the ball). On the Philosophy page's list.

## Addresses

USA (`cjng`), from the pret/pokepinball disassembly, checked in the harness:
- `wCurrentStage` 0xD4AC: 0 Red top, 1 Red bottom, 4 Blue top, 5 Blue bottom; 7 and up the bonus stages.
- `wBallYPos` high byte 0xD4B6, `wPinballIsVisible` 0xD548, the ball's speed 0xD4BB-0xD4BE: the copy's ball hidden and held mid-half.
- `wStageCollisionMap` 0xC700 (0x300 bytes): kept by the copy (its half's own).
- `wScreenState` 0xD8F2: 0 loading, 1 a ball starting (loaded with the screen off, then faded in), 2 play, 3 the ball lost, 4 the ball's end (faded out). Stopped for the pictures' sake: 0, 1, 4 (PPG-3).
- hBGP 0xFFA3: 0xE4 in play, 0 for 14 to 18 frames as the ball crosses (the LCD off for most of them, LCDC bit 7), no fade: the hold (PPG-3).
- hWY 0xFFA6: the bottom bar, 0x86 or 0x90 in play, 0x60 with the pause menu up (PPG-5); 0xFF on the copy (PPG-4).

## Known issues

- **The still half is as it was when the ball left it:** lights turned on, scores and Pokémon that change while the ball is in the other half show on the still only at the next crossing (the owner's choice, PPG-2).

## Not covered yet

- **The Blue field:** expected to work as the Red (stages 4, 5), not looked at.
- **Europe and Japan:** not handled (one screen, the idle grey: no logo recipe yet); their addresses to check.
- **The bonus stages, catch and evolution modes on the fields, the end of a ball and the game over:** the first one screen (PPG-1), the others not looked at.
- **Speed on the device:** the log has each crossing's time ("frame N: K of the game's stopped frames run at once in X ms", "the still of the screen the game left in X ms"). On the host 14 to 18 frames in about 3 ms, the still in under 1.

## For the merge

Changelog line: "**Pokémon Pinball (Game Boy Color):** each field's two halves over both screens, the ball passing from one to the other without the white flash."

Wiki section (`wiki/Supported-games.md`):

### Pokémon Pinball (Game Boy Color)

On the Red and Blue fields, the top half of the field is on the top screen and the bottom half on the bottom screen, as the GBA Pokémon Pinball's table is, so you see where the ball is going. As the ball crosses, both screens hold still instead of flashing white. Off the fields, and in the bonus stages, the game is on one screen and its logo on the other. USA release for now. Turn off **Extend screen display** to play it on one screen.
