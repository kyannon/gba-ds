# Densetsu no Stafy

| | |
|---|---|
| Releases | `ASTJ` Japan |
| Dumps | `ASTJ` cartridge `fae94c8b` (tested) |
| Mods | `ASTJ` The Legendary Starfy v1.1 (Starfy Translation Team) `e324050c` (tested), Starfy Origins v1.1 (Starfy Translation Team) `f7cb8ee3` (tested), Densetsu no Starfy v1.1 (Starfy Translation Team; Japanese names kept) `a047b091` (tested) |
| Profile | `src/profiles.c`: the `ASTJ` entry |
| Tests | `tests/regress/densetsu-no-stafy.json` (`tools/regress.py densetsu-no-stafy`) |
| Status | supported (the first stage checked; the map between stages, boss fights and the minigames not yet) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list densetsu-no-stafy`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

The game came out only in Japan. The Starfy Translation Team's English translation comes as three patches, and all three are supported as fully as the Japanese game (STF-6).

The game has no map. In a stage the second screen shows the HUD along its top, over the game's logo (STF-2), so no second copy of the game runs beside it. The game's own pause screen (the vehicles, the items and the hint for where to go) stays on the game screen.

## Rules

**STF-1. Logo.** The logo is the title's lettering: 伝説のスタフィー with its ® (BG0 above row 96, without the reef behind it, the mascots and PRESS START flying in, or the copyright line), taken from power-on with START pressed through the opening.

**STF-2. In a stage: the HUD over the rock wall.** While Starfy is in a stage, the HUD leaves the game screen and is laid out on the second screen as one design (GEN-29): the hearts along the top, centred, at 1½ times their size (their top on row 4); Starfy's face at the bottom left, twice its size, 6 pixels in and from row 124 down; and the pearls with the TOTAL counter at the bottom right, twice their size, their right edge 6 pixels from the screen's (the counter's width goes with its words, so it's placed by that edge). Behind it is the stage's own far background alone (the rock wall behind everything in the first stage), at half its brightness, held still, with nothing of the stage's foreground, Starfy or the sprites; it's taken as GEN-29 says, for each stage and area. No logo. Each piece is the game's own, drawn as it changes (a heart lost, a pearl found), and HUD and backdrop dim with the game as a stage fades out and in. (Until Dec 22, 2026 the pieces were along the top at their own size, over the logo on black.)

**STF-3. What stays on the game screen.** Everything but the HUD stays where the game draws it. The HUD's pieces are told apart by where they are: only sprites at the HUD's priority whose top is in rows 136 to 159 move, so a signpost's label ("To dash!" in the translations), which the game draws at the same priority higher up (rows 112 to 122), stays on the game screen. With the one-screen layout nothing moves: the HUD stays on the game screen.

**STF-4. The game's own pause screen.** While the game's pause screen is open on the game screen, the second screen shows the logo at half strength on dark grey, with no HUD on it (the game draws none on its pause screen), so the same screen is never on both (as Muppet Pinball Mayhem's pause, MPM-4). It fades with the game (GEN-30): the HUD out as the stage fades to black and the logo in with the pause screen, and the logo out and the HUD and its backdrop, the same one, back in on the way back. (Until Dec 23, 2026 the logo changed at once, without fading.)

**STF-5. Logo elsewhere.** The second screen shows the logo at half strength on dark grey wherever Starfy isn't in a stage: the opening, the title, the file select, the story scenes, and the mermaid's window that opens a saved game ("Continuing from Lobber's Cave", then what to do next), whose words and prompt all stay on the game screen. The HUD and its backdrop come up with the stage after it. (Until Dec 24, 2026 that window counted as a stage, with its backdrop on the second screen and no logo: the owner's report.) Going through a door, from one star to the next (GEN-30), the logo never shows between them, not for a frame.

**STF-6. The English translations.** On the Starfy Translation Team's three patches, as patched ROMs or with their `.bps` on the Japanese ROM (GEN-9), STF-2 to STF-5 hold as they are: the same screens, RAM and timing as the Japanese game, the HUD's pieces in the translation's own words (TOTAL). Each one's logo is its own title, taken the same way: Each translation's logo is kept apart from the Japanese game's and the other translations' (GEN-20), so with more than one in the game list each shows its own.
- *The Legendary Starfy*: THE LEGENDARY STARFY.
- *Starfy Origins* (the same text): THE LEGENDARY STARFY above ORIGINS.
- *Densetsu no Starfy* (the characters keep their Japanese names, Rob-jiisan for Old Man Lobber): THE LEGENDARY STARFY, the same lettering as *The Legendary Starfy*.

**STF-7. START's fades to white.** When START cuts the opening short to the title, and when START on the title goes on to the file select, the game fades to white and back, and the logo on the second screen does the same, step for step: white when the game screen is, and back as the title or the file select comes up (the owner's rule, Dec 24, 2026, beside GEN-30's fades to black). Only the picture goes white, not the border round it. The opening's own fades to white, between its pages and into the title when nobody presses START, aren't followed: the logo stays as it is through them. It holds for the three translations too.

## For the merge

Changelog, Fixes: "Densetsu no Stafy: the window that opens a saved game ("Continuing from ...") shows the logo on the second screen, no longer an empty copy of the window, and its prompt is back on the game screen."

Changelog, Changes: "Densetsu no Stafy: the logo on the second screen now fades to white and back with the game when you press START in the opening and on the title screen."

## Not covered yet

- The map between stages (not reached in the emulator yet): the logo or the HUD shows there, whichever 0x03000EC1 gives.
- Talking to a character in the middle of a stage (none in the first stage): not seen yet. The HUD stays on the second screen if the game keeps it up, and the logo shows if the game hides it. A signpost's label is not a conversation (STF-3).
- Boss fights and the minigames.

## Notes

| | |
|---|---|
| Paused | 0x03000EB0, EB1, EBA: 02 10 DF while the pause screen is open, 00 playing (the same on all four ROMs) |
| In a stage | 0x03000EC1: 00 in a stage and its pause screen, FF on the title, the file select and in a new game's story scenes; but 00 as soon as a saved game is loaded, so in the mermaid's window before the stage too. The HUD's own sprites tell those apart: the profile asks for both |
| Fades to white | START in the opening: the whole palette raised by 1 a frame for 31 frames (no colour's lowest part is over 0 otherwise), then BLDCNT 0x00BF with BLDY 16, and down to 0 as the title comes up; START on the title: BLDCNT 0x00BF, BLDY 0 to 16 in 16 frames and back, the layers off for some frames between. 0x030011C8 is 2 through the opening's own fades to white, 0 in these |
| Mermaid's window | DISPCNT 0x1F40 (a stage 0x1740); the prompt is sprites at priority 0, tiles 993 and 995, palette 15, x 228 and 236, row 143 |
| Sprite list | 0x030025E0 (8 bytes a sprite), copied to the OAM for the next frame; the first heart is its first entry |
| Stage | 0x03000EC0: 0 in the first stage |
| Hearts | 0x03000F7A (0-5; kept with the save, so 5 on the title too) |
| Pause timing | START: a fade to black over frames 4-34, black to 45, a fade in to 77; drawn and still from frame 78 (only the sprites move: the whale's spout, the girl) |
| Fades | the pause screen's opening and closing: to black by its colours (no level byte; the brightest colour is 30 unfaded, the stage's and the pause screen's), with BLDCNT 0x00FF and BLDY at its black hold while the pause screen's colours go in; counters 0x03000EBA (stage), 0x030011C9 (pause screen in), 0x030049D9 (pause screen out) |
| HUD | sprites only: OAM 0-15 at priority 0, tiles 256 to 282 in palettes 0 and 1: the face (x 72, row 140), five hearts (x 100 to 164), an arrow (x 180) and the pearl ring and TOTAL counter (x 196 to 235, rows 140 and 148); the same in all four ROMs. A signpost's label (tiles 376 to 394, palette 5, x 89 to 153, row 112) is drawn at priority 0 too, so rows decide |
| Title | BG0 the lettering (Japanese rows 8-87, English 17-81, Origins 8-86) and the copyright line; the reef BG1-BG3; PRESS START and the mascots sprites; up about 70 frames after START in the opening, else from about frame 8200 (Japanese) or 10270 (English) |
| Translation | Starfy Translation Team v1.1 (September 2023): three `.bps` patches for the Japanese ROM, the same code and screens |
