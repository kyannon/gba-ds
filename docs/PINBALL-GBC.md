# Pokémon Pinball (Game Boy Color): research for its second screen

Notes for the session that adds Pokémon Pinball (GBC) as a game (`game/pokemon-pinball-gbc`), written
with the shared piece it needs, GB-18 (`docs/GAME-BOY.md`, `src/gbtwin.c`). Nothing here is a rule yet:
the game's rules go in `docs/games/<slug>.md` first, as for any game.

Sources: the pret disassembly (github.com/pret/pokepinball: its `wram.asm`, `hram.asm` and
`engine/pinball_game/vertical_screen_transition.asm`; it builds the USA release), and the harness
on the fixtures' ROMs (Dec 19, 2026).

## Releases and codes

| Release | Code | Id (`.gbId`) |
|---|---|---|
| USA, Australia (Rumble Version) | `cjng` | `0x37059bbc` |
| Japan | `c9wf` | `0xb3aa1d9f` |
| Europe | `cjl9` | `0x0f26e52d` |

(`tools/gb_code.py roms/CODE.zip`.) The addresses below are the USA release's, checked in the harness;
the others are still to check (`tools/romxref.py` works on ARM code only: compare by hand or with a RAM
diff).

## How the table is drawn: two screens, not one scrolling table

GBA Pokémon Pinball scrolls one tall table; the Game Boy Color game does not. Each field is **two
stages, each a screen of its own**, and the game draws one at a time:

- `wCurrentStage` (`0xD4AC`): 0 Red field top, 1 Red field bottom, 4 Blue field top, 5 Blue field bottom
  (bit 0: the bottom half); 7 and up the bonus stages (Gengar, Mewtwo, Meowth, Diglett, Seel), one screen
  each.
- Every frame `CheckStageTransition` looks at the ball's height (`wBallYPos` `0xD4B5`, its high byte
  `0xD4B6`): above the top (`Y + 0x10 < 0x18`) or below the bottom (`>= 0xB8`) of the screen it calls
  `FieldVerticalTransition`, which blanks the palettes, turns the screen off, loads the other stage's
  graphics, tile map and collision map (`wStageCollisionMap`, `0xC700`, 0x300 bytes) and sets
  `wCurrentStage`, then the palettes again (`hBGP` `0xFFA3` = `0xE4` last). The ball's height is moved by
  0x88 so it carries on in the other half. Falling past the bottom of a bottom half: the ball is lost.
- The screen scrolls only sideways, by up to 0x22 pixels as a ball starts (`wSCX`, `hSCX` `0xFFA1`); `hSCY`
  (`0xFFA0`) is only the tilt's shake (`wUpperTiltPixelsOffset`).
- The window (`hWY` `0xFFA6`: 0x86, or 0x90 without bottom text) is the black bar at the bottom: messages
  (`BALL SAVED`...) and the score.
- The ball is drawn while `wPinballIsVisible` (`0xD548`) is set; its speed is `wBallXVelocity` /
  `wBallYVelocity` (`0xD4BB`, `0xD4BD`).

So a field over both screens is the top stage on the top screen and the bottom stage on the bottom one,
the game on whichever the ball is in, and the other from a copy that has gone there: GB-18's `gbTwin`.

## A first try (not committed)

This profile, added to `profiles.c` for a local run and taken out again, put the Red field's top half on
the top screen from the copy while the game was in the bottom half (a state in the Red field bottom,
made in the harness from power-on: A and START by turns every 30 frames, then A on the pause menu's
Cancel):

```c
static void pp_gbc_enter(Emu* c) { /* the ball past the screen's edge: the game goes to the other half itself */
	emu_write8(c, 0xD4B6, (emu_read8(c, 0xD4AC) & 1) ? 0xF0 : 0xB0);
}
static bool pp_gbc_step(Emu* g, Emu* c) { /* the ball hidden and held still in the copy */
	(void) g;
	emu_write8(c, 0xD548, 0);
	emu_write8(c, 0xD4B6, 0x50);
	emu_write8(c, 0xD4BB, 0), emu_write8(c, 0xD4BC, 0), emu_write8(c, 0xD4BD, 0), emu_write8(c, 0xD4BE, 0);
	return true;
}
...
	{
		.codes = { "cjng" }, .gbId = { 0x37059bbc },
		.title = "Pokemon Pinball (GBC)",
		.logoOnly = true,
		.gbTwin = {
			.on = { { 0xD4AC, 0xFA, 0x00, 1 } },      /* (stages 0, 1, 4, 5: the fields) */
			.gameTop = { { 0xD4AC, 0x01, 0x00, 1 } }, /* (a top half: the game on the top screen) */
			.flip = { { 0xD4AC, 0x01 } },
			.enterFrames = 90,
			.ready = { { 0xFFA3, 0xFF, 0xE4, 1 } },   /* (the palettes back on: the transition done) */
			.enter = pp_gbc_enter,
			.step = pp_gbc_step,
		},
	},
```

The copy reached the top half after 45 frames, and both halves showed, the game's in the bottom. With
`ready` only the stage byte (no `hBGP`), the copy was taken at 28 frames with its palettes still blank.

## Still to work out on the game's branch

- **Sprites in the copy's half:** some of the top half's sprites were drawn (Ditto), others not (the
  Voltorbs, Staryu's spot): `DrawSpritesForStage` and the sprites' tiles per stage need reading; the
  copy's sprite tiles are its own VRAM's (kept), the objects' states the game's.
- **The bottom bar** (the window: messages, the score) shows on both halves: on the game's screen only
  (hide the copy's window in `step`, `hWY` or LCDC bit 5), or as the game shows it.
- **Stage RAM the copy should keep:** at least the collision map (`0xC700`, 0x300 bytes) is the stage's
  own; whatever else `_LoadStageData` sets per stage (the stage's animations, its lights' tile changes)
  needs finding, and listing in `keep` (six ranges at most).
- **Going over:** when the ball crosses, the game itself loads the other half (its screen black about a
  frame or two, the copy then taken again: up to 90 frames of the copy run inside one of the game's
  frames, a hitch to measure on the device). The copy's last picture is the half the game is going to;
  keeping it while the copy is taken again, or handing the game's old VRAM to the copy, are ways round.
- **The tilt's shake** (`hSCY`): the game's, the copy's is the game's too (taken from its state).
- **Bonus stages** (7 and up): one screen each; `on` leaves them out (the game alone, GB-3's idle screen);
  the GBA game's rule for its bonus stages is one screen too (PP-11's notes, CLAUDE.md "Won't fix").
- **The pause menu and the Pokédex screens:** the game alone (`on` with more probes), or kept as for the
  GBA game (PP-11: paused, the game's whole screen on the bottom one).
- **Rumble:** only the game being played has a motor; the copy's never runs.
- ~~The Japanese and European releases' addresses~~: done Dec 24, 2026 (docs/games/pokemon-pinball-gbc.md).
