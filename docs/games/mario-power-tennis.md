# Mario Power Tennis (Mario Tennis: Power Tour in North America, Mario Tennis Advance in Japan)

| | |
|---|---|
| Releases | `BTME` USA, Australia, `BTMP` Europe, `BTMJ` Japan |
| Dumps | `BTME` cartridge `da192d29` (tested), Virtual Console `f763eecc` (tested) · `BTMP` cartridge `c8db4f60` (tested), Virtual Console `851a44cb` · `BTMJ` cartridge `975e8d98` (tested), Virtual Console `7244b105` |
| Profile | `src/profiles.c`: the `BTME` entry (logo-only, with `tall` and `tall.live.fixed`: the court over both screens, twins.c `update_tall_fixed`); `BTMP` and `BTMJ` are variants of it |
| Tests | `tests/regress/mario-power-tennis.json` (`tools/regress.py mario-power-tennis`) |
| Toggle | `none` (one picture: the court) |
| Status | supported (new in v1.8; tested on the device) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list mario-power-tennis`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## What the second screen is for

The owner's request: a match "handled like a pinball game": instead of scrolling up and down, the court shown in full across both screens, moved up so all the space left over is at the bottom, and the score of the set in that space. The game's own camera follows the ball up and down (and sideways) over a court taller than its screen; with two screens the whole of it fits, so it stands still and you see both players at once. If it doesn't work out in practice, the fallback is the game screen as it is with the last score on the second screen.

## Rules

**MPT-1. Logo.** Outside a match (the language choice, the health screen, the title, the menus, Exhibition's setup, the Power Tour's school and its talk, the mini-games and training, the results and the credits) the second screen shows the logo: the title's "Mario Tennis Power Tour" (Europe's "Mario Power Tennis", Japan's "Mario Tennis Advance"), without the characters, the sky, clouds and houses behind it (or a fringe of them along the letters) or the copyright line. Japan's name in katakana is black on a white cloud: it has a rim one pixel wide in the cloud's white, so it can be read on the dark screen (an exception to "only the game's own graphics", as MOTHER 1+2's: where the title has sky there, the rim is drawn). In the USA, the logo's edge is soft: a pixel outside its outline, mixed with the title's background there, is the outline's colour, see-through by as much as it was background, so it shows neither stray dots on a dark screen nor a jagged edge on a light one (the owner's decision, Dec 26, 2026). Its edge is cut and touched up by hand (`tools/logo_art.py`; the owner's notes, Dec 25 and 26, 2026): in Japan, no stray pixels are left round MARIO TENNIS, and the Advance script has one even dark line round it, drawn by GBA DS.

**MPT-2. The court over both screens.** In a match, once play has started (after the "Vs." card and the camera's sweep over the stands), the two screens show the court as one tall picture: the top screen from the top of the fence behind the far end down to a little past the net, the bottom screen the rest, down past the near baseline. It stands still up and down whatever the ball does, so both players are always in view; sideways it follows the game's own camera, both screens together. Two copies of your game, taken from it every frame and held one screen apart, draw the two screens, players, ball and shadows included; your game itself is never changed and plays exactly as on one screen. The rows of the game's own view are on whichever screen they fall: the game's picture never shows anything the tall picture doesn't (only the top rows of the fence, which the game's camera reaches at its very highest, are left out). The game screen is the top screen (with swapped screens, the bottom one), as for the pinball games. Each thing is shown once, where it is: the ball or a player deep behind the near baseline is on the bottom screen only, never also at the top of the top screen (the hardware wraps a sprite's rows round, so the top copy would draw it there: it's left out of the top copy's top 48 rows, the fence's, where the game puts nothing in play; a ball lobbed that high is out of sight for a moment). On a frame the game's logic runs long and a copy doesn't get to its row, both screens keep their last picture rather than going black for it (found on the device: the screens flickered black for a frame now and then).

**MPT-3. Messages and boards on the top screen.** What the game puts on its screen rather than on the court (the serve and point messages such as "1st Serve", "15 - 30", "Game", "Change Court", "Break Point", "Match Point", the stat boards such as "Return Winners", and the point counter in the corner at a serve) is shown whole on the top screen where it is on the game's screen, over the court there; it's left out of the court the copies draw, so it's never on both screens or split between them.

**MPT-4. The last score.** Under the court, in the 40 rows left at the bottom of the bottom screen, the second screen shows the last score the game showed over the court: the points score ("15 - 0", in orange) after each point, the games score ("0 - 1", in green) after each game, with the players' heads at either edge of the screen (the owner's request on the device: the last score, whichever it was). Nothing else the game shows there goes in the band: Change Court, in green too, was taken for a score and showed cut in half under the court (found on the device). It's taken once it has held still, and shown in the band as soon as it has gone from the top screen (never on both screens at once), until the next score. It goes (the band black) when the points and games are all back to 0 (a new set or match); after loading a state, rewinding or restarting, the band is black until the game next shows a score (the score from before the jump isn't kept: until Dec 2026 it was, found on the device in a code cleanup). It's the game's own picture, as it drew it (principle 4: a block of the game's own screen moved, not drawn by GBA DS).

**MPT-5. Not in play.** Before play starts (the "Vs." card, the sweep over the stands), in the pause menu (START), and whenever the game dims its screen or shows a full-screen menu or result over the match, the game is as it is on its own screen, its menu included, and the second screen shows the logo (found on the device: the pause menu left both screens black). The court over both screens comes back once play has gone on for two thirds of a second (the game is in play's camera mode for a moment between the sweep and the card), so after loading a state in the middle of play the second screen shows the logo for that long (leaving the pause menu, the court comes back at once).

**MPT-6. One screen, and the way back.** With one screen the game plays as it is. `pinball_live = 0` ("Use both screens as one: Off") turns the copies off for this game too: the game on one screen as it is, the logo on the other. *By hand: speed on the device (two copies of the game, two frames each, every frame, as for the pinball games).*

**MPT-7. Releases.** The USA, European and Japanese releases behave alike (their own addresses; the profile tells them apart by the ROM's header). The USA's Wii U Virtual Console dump is the USA release.

## Exceptions

MPT-2 (the court over both screens, from copies of the game) is an exception to the philosophy's GBA screen and cost rules, and to "nothing split across the screens", as the pinball games' tables are: the owner's request, with `pinball_live = 0` as the way back. MPT-4 moves the score the game shows over the court for a moment into the space under it and keeps it there (as Super Mario Advance's course board is kept): a block of the game's own screen.

## Addresses

(USA, `BTME`; the other releases' in the profile.)

| What | Where |
|---|---|
| In a match | `0x03000098` (word) points at the match's data `0x03001DE8` |
| The camera's mode | `0x03003AD8` (signed byte): 3 the opening sweep, 0 and 1 in play (the switch at `0x081D5C3C`) |
| The "Vs." card | `0x02001838` (word): the routine drawing it (`0x081E0D25` USA), 0 once it's gone and through play (every release) |
| Shadow sprites | `0x030034F0` |
| The camera | x `0x03003ADC`, y `0x03003AE0` (24.8; y grows upward), eased toward its target (`0x03003AE4`, `0x03003AE8`) by `0x081D5CE8` (x) and `0x081D5D10` (y), the only stores in play |
| Its scroll | BG0 VOFS = `0x130` - y, BG1's `0x80` less; HOFS `0x88` - x; shadows (the next frame's) `0x03001210`-`0x03001216` |
| Its limits | the target clamped to VOFS 216 to 352 (`0x081D5B04`, `0x081D5AD8`); the game's view in play seen from 244 to 342 |
| The court on screen | BG1CNT `0xC207` all through play and the Vs. card (the pause menu: `0x1C0F`) |
| Court layers | BG0 (net, umpire) and BG1 (court) 512x512, both loaded whole for the match (nothing streams as the camera moves); BG2 and BG3 empty in play |
| Messages and boards | sprites, fixed to the screen |
| Points | `0x020002BC` P1, `0x020002BD` P2 (0, 15, 30, 40, Ad) |
| Games this set | `0x020002BE` P1, `0x020002BF` P2 |

## Not covered yet

Doubles, the other courts (Clay, Grass, Composition, Peach Dome and the Power Tour's), Power Shots' close-ups, the pause menu's other pages, the end of a set and of a match, the Power Tour's matches, the mini-games: no states of them yet. Speed on the device.
