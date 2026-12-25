# Pokemon Pinball (GBC)

| | |
|---|---|
| Releases | `cjng` USA and Australia, `c9wf` Japan, `cjl9` Europe (English, German, French, Italian, Spanish), all Rumble Version |
| Dumps | `cjng` Rumble Version, SGB Enhanced, GB Compatible `03ce8d9a` (tested) · `cjl9` Rumble Version, SGB Enhanced, GB Compatible `39c432a4` (tested) · `c9wf` Rumble Version, SGB Enhanced, GB Compatible `13c70de9` (tested) |
| Profile | `src/profiles.c`: the `cjng` entry (`logo`: the title screen through `logoMaskPPG`, made by tools/make_logo_masks.py's `ppg`, PPG-6; `gbTwin`: GB-18's live copy for the other half, `ppgLive`; `ppg_place`, `ppg_armed`, `ppg_hold`); Japan and Europe are its variants (`ppg_jpn`, `ppg_eur`: the addresses that moved) |
| Tests | `tests/regress/pokemon-pinball-gbc.json` (`tools/regress.py pokemon-pinball-gbc`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | on its branch, `game/pokemon-pinball-gbc`, first step |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list pokemon-pinball-gbc`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) and the [Game Boy rules](../GAME-BOY.md).

Unlike the GBA game, which scrolls one tall table, each field here is two screens, a top half and a bottom half, and the game draws only the one the ball is in, going white for a moment as the ball crosses. The owner asked for the ball to pass between the halves as smoothly as possible, so the game plays like the GBA Pokémon Pinball's two-screen table (PP rules). Facts and sources: `docs/PINBALL-GBC.md`.

## Rules

**PPG-1. Off the fields: one screen.** On the title, the menus, the field select, the Pokédex, the options and the bonus stages (one screen each, as the GBA game's are), the game plays on one screen and the second shows the game's logo (PPG-6).

**PPG-2. A field over both screens, live.** On the Red and Blue fields, the top half is on the top screen and the bottom half on the bottom screen, both moving: the half the ball is in is the game itself; the other is drawn by a hidden copy of the game (GB-18), its Pokémon, lights, arrows, billboard and trinkets going on as the game itself would have them there (the owner's ask, Dec 23; a still from Dec 21 until then). The halves scroll sideways together. The ball is drawn where it is on the field, so as it goes over the edge between the halves it shows on both screens, each its own part of it. What the copy works out is only shown: scores, modes and the ball are the game's alone. **The flippers move with the buttons wherever the ball is** (the owner's ask, Dec 23): on a Game Boy they stay as they were while the ball is in the top half, so the copy moves them then, by the game's own routine; as the ball comes down, the game takes them where they are shown, so they never jump. They make no sound while the ball is up there. **A mode's clock is always on the top screen** (the owner's ask, Dec 23), never on the bottom one, where the game draws it with the ball in the bottom half. Each is the Game Boy's picture in the GBA's frame at the GBA's pixel size (GEN-5). With Display > Game Boy size at Game Boy screen both halves are the 160x144 alone, both in Game Boy scale unless the player picks another Second screen scale (GB-2a, GEN-5): Fit fills both screens from top to bottom.

**PPG-3. The ball crosses with nothing stopped.** As the ball passes from one half to the other, a Game Boy blanks its screen and stops for about 14 to 18 frames while it loads the other half. Here that load, the game's own code, is run between two moments of the game, so no time passes for it: the ball is in the other half in the next picture, where it was going, no frame of play is held, hurried or hidden, and the music and sounds go straight on (the owner's notes, Dec 21 to 23: the white; a freeze at each crossing; the ball further on than it should be; the music skipping). The frame it crosses in shows both halves whole. The game's other stop, the fade to white and back round a new ball, is the game's own pause: it runs at the game's speed, its music going on, and both screens keep the pictures they had instead of going white. When that is is read from the game's own step, not judged from the picture.

**PPG-4. The score on the bottom screen.** The black bar of the score and messages is always on the bottom screen, live, and never on the top one (the owner's choice, Dec 21): the top half is drawn whole, without it. With the ball in the bottom half the bar is as the game has it there: it goes down as the ball comes low by the flippers and comes back after. As the ball comes down into the bottom half the game's load drops the bar off the screen and it slides back up; here it stays where it was.

**PPG-5. Paused: the menu on the bottom screen, the top half still up.** With the game's Save / Cancel menu up, both halves stay on their screens, standing still as the game does, and the menu is on the bottom one, over the lower part of the bottom half, whichever half the ball is in (the owner's ask, Dec 23; one screen and the logo until then). The game's other panels of the same kind are shown the same way: the count at the end of a ball, and the choice of a Pokémon to evolve.

**PPG-6. The logo.** Wherever the field isn't over both screens, the second screen shows the game's own logo from the title screen, down to its bottom: Pikachu, the POKéMON PINBALL name, the "Gotta catch 'em all!" tagline, and the Poké Ball with its black motion lines. What's drawn white in it stays white (Pikachu's eye, the ball's white); only the title's white background is see-through. The menu (Game Start, Poké Dex, Option) is left out. The game draws "Game Start" into the same picture as the ball, so there is no ball under "Start": those pixels are filled in from the ball's own colours around them, its white and grey-blue meeting along the curve the rest of the ball shows (the owner's choice, Dec 20: an exception, below) (GB-3). Each release has its own title's logo: Europe's is the USA's (its English title, after a language list, differs only in the menu); Japan's has its own name (ポケモンピンボール) over the same Pikachu and ball, the ball under its menu drawn the same way.

## Exceptions

PPG-2 to PPG-4: the two-screen field, as the GBA Pokémon Pinball's (already on the Philosophy page's list: the pinball games' tables over both screens) and GB-18's: the game's own graphics, its own table, nothing new drawn; the ball on both screens for the moment it's over the edge between them.

PPG-3: **the game isn't quite untouched.** Its program is never changed, and of its memory only the flippers' place (below), but its load of the other half takes no time, where a Game Boy stops for about a quarter of a second: the ball, the timers and the music are that much ahead of a Game Boy's after each crossing (the owner's ask, Dec 23: the music's skip gone). The flippers, too, are where the buttons have put them as the ball comes down into the bottom half, not where they were as it left (PPG-2). With Extend screen display off, it plays exactly as on a Game Boy.

PPG-3, PPG-4: both screens' pictures held through the game's fades round a new ball instead of going white, and its score bar moved to the bottom screen while the ball is in the top half (the owner's choice, Dec 21; on the Philosophy page's list).

PPG-6: the ball's lower edge under "Start" on the logo, about 150 pixels the game never shows, filled in from the ball's own colours (the owner's choice, Dec 20, over a logo with a bite out of the ball). On the Philosophy page's list.

## Addresses

Japan (`c9wf`): everything where the USA's is but DrawTimer, 5:759C. Europe (`cjl9`), found by matching the code that reads each address: FieldVerticalTransition 3:614F, LoadStageData 3:619D, UpdateFlipperStates 3:5BF3, DrawSpritesForStage 2:45DE, DrawTimer 5:753A, ResolveGameObjectCollisions 0:2A91, ToggleAudioEngineUpdateMethod 0:0E9E, EnableLCD 0:0576; work RAM the same up to 0xD7F9, then 20 bytes further (wSpriteBufferSize 0xD816), 17 from 0xD861 (wCurrentScreen 0xD902, wScreenState 0xD903), 18 from 0xD91A, 24 from 0xD956; high RAM 6 further from 0xFF98 to 0xFFC4 (hBGP 0xFFA9, hWY 0xFFAC). Its language list is a screen more, so wCurrentScreen is 5 in play, not 4.

USA (`cjng`), from the pret/pokepinball disassembly, checked in the harness:
- `wCurrentStage` 0xD4AC: 0 Red top, 1 Red bottom, 4 Blue top, 5 Blue bottom; 7 and up the bonus stages.
- `wBallYPos` high byte 0xD4B6, `wPinballIsVisible` 0xD548: the copy's ball, 0x88 rows on or back for its half, hidden when off it. The halves share 8 rows (the top's 136 to 143 are the bottom's 0 to 7).
- Routines (bank:address): `FieldVerticalTransition` 3:6674, run with no time passing, less `ToggleAudioEngineUpdateMethod` 0:0E5D and `EnableLCD` 0:0588, which wait on the clock and the screen. On the copy each frame: `ResolveGameObjectCollisions` 0:281C (nothing touched), `DrawSpritesForStage` 2:44B7, less `DrawTimer` 5:75A4 on the bottom half (its 4 sprites, the first of the list, are taken out of the game's own bottom half too), and `UpdateFlipperStates` 3:6118 there (`wLeftFlipperState` 0xD7AE to 0xD7B7). `LoadStageData` 3:66C2 when something it reads has changed (which is found out by watching it read), at most every 20 frames. The first 8 bytes of the first are checked: another ROM plays on one screen.
- The work RAM: which of it is each half's own, the game's alone or shared is in `ppgLive` (`src/profiles.c`), by the disassembly's names.
- `wRedStageStructureBackup` 0xD7AD: in a mode, the structures the Red top half is to have; the copy draws them already, as the mode's own things use the old ones' tiles.
- `wScreenState` 0xD8F2: 0 loading, 1 a ball starting (loaded with the screen off, then faded in), 2 play, 3 the ball lost, 4 the ball's end (faded out). Stopped for the pictures' sake: 0, 1, 4 (PPG-3).
- hBGP 0xFFA3: 0xE4 in play; 0, or LCDC bit 7 off, while the screen is blanked (PPG-3).
- hWY 0xFFA6: the bottom bar, 0x86 to 0x90 in play, 0x60 with a panel up: the pause menu, the end of a ball, the evolution's choice (PPG-5).

## Known issues

- **The flippers are silent while the ball is in the top half** (PPG-2), as the game is there: intended (the owner, Dec 24).
- **Europe in German, French, Italian or Spanish:** the logo keeps the English tagline ("Gotta catch 'em all!"), where the title has its own language's: the logo is taken from the title in English (PPG-6). Fine as it is (the owner, Dec 24).

## Not covered yet

- **The bonus stages, catch and evolution modes on the fields, the end of a ball and the game over:** the first one screen (PPG-1), the others not looked at.
- **Speed on the device:** the log has each crossing's time ("the game went to the top screen, loaded in X ms") and every 600 frames the copy's ("live: a frame X ms drawing, Y ms moving"). On the host about 2 ms and 0.2 ms, the game's own frame being about 0.3.

## For the merge

Changelog line: "**Pokémon Pinball (Game Boy Color):** each field's two halves over both screens, both live, the ball passing from one to the other without the white flash or the pause."

Changelog line: "**Game Boy size** at Game Boy screen counts for both screens, the logo's included, and Game Boy scale sizes both: at Fit, both fill their screens from top to bottom."

Changelog line: "**Second screen scale** follows the game screen's by default (\"Same as game screen\"), in every game: change Game screen scale and both screens change. Pick a scale for the second screen and it keeps that one."

Changelog line: "Game Boy games with a rumble cartridge (Pokémon Pinball) rumble in short, gentle pulses: the RG DS Plus could freeze when its motor was worked harder."

Changelog line (fix): "Game list: Game Boy games held from more than one region have their flags too."

Changelog line (fix): "In games played over both screens, changing a Display setting or swapping the screens in the pause menu no longer shows the wrong half until you go back to the game."

Wiki section (`wiki/Supported-games.md`):

### Pokémon Pinball (Game Boy Color)

On the Red and Blue fields, the top half of the field is on the top screen and the bottom half on the bottom screen, as the GBA Pokémon Pinball's table is, so you see where the ball is going. Both halves are live, and the ball passes from one to the other without the white flash or the pause. The flippers always move with the buttons, a mode's timer stays on the top screen, and the pause menu opens on the bottom one with the table still up. Off the fields, and in the bonus stages, the game is on one screen and its logo on the other. USA release for now. Turn off **Extend screen display** to play it on one screen.
