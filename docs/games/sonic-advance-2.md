# Sonic Advance 2

| | |
|---|---|
| Releases | `A2NE` USA · `A2NP` Europe · `A2NJ` Japan: the same sprites, registers and title steps (the Japanese title has its own katakana logo) |
| Dumps | `A2NE` cartridge `7efee7f7` (tested) · `A2NP` cartridge `89509891` (tested) · `A2NJ` cartridge `513804ff` (tested), Virtual Console `6c6c65a3` |
| Profile | `src/profiles.c`: the `A2NE` entry (logo-only, with `hud` and a whole-screen `hud.card`) |
| Tests | `tests/regress/sonic-advance-2.json` (`tools/regress.py sonic-advance-2`) |
| Status | supported (new in v1.4.6) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list sonic-advance-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Rules

**SA2-1. Logo.** On the title and menus (the language and name screens, the title, the main menu, character select, the course select), the second screen shows the logo: the title's SONIC ADVANCE 2 badge (ソニック アドバンス 2 in the Japanese release), out to its white border, without PRESS START, the copyright lines, or the sky behind it and the blue it's smoothed into the border with.

**SA2-2. The zone card.** As each act or boss starts, with any character, the game fills its screen with the zone's card (the blue strip along the top, the zone's emblem and the row of zone icons, the zone's name on its black band, blue below). Once the card has settled, on the frame its turning emblem shows the zone's symbol face on with its ring of ticks (nearly) full (61 frames after the swirl comes in beside the name), the second screen takes the card as the game draws it, the whole screen, at full brightness, and keeps it through the act and the act's results, and through the same zone's next act, until the next card is taken in turn. Once the game has left the levels (the zone map, a special stage), the card is gone: the next act has its own, or, when the player skips its card, none at all, its own picture alone as below (until Jan 2, 2027, the last card stayed: BOSS ATTACK! through the next zone's two acts, for anyone who skips cards). Japan's demo has its card too (until Jan 2, 2027, its scenery alone). The card still plays on the game screen as usual; the second screen's copy doesn't darken as the game wipes the card off and fades the level in. The card's black, where it has nothing, is the game's own while the card is up; as the act comes in, a dimmed, still picture of it fades in there (GEN-29): its ground and sky without the character, rings or enemies, behind the emblem, the icons and the zone's name, which keep their black outline. With no card seen (a state loaded in a level, a card skipped), that picture alone, behind the HUD along the bottom (until v1.9.6 the card stayed on black, and the logo stood in for it). Nothing in the level is taken for a card: the bosses' sprites look like the card's to a quick check, and until this build each boss fight put a frozen picture of the fight on the second screen and the HUD back on the game screen; with Cream or Tails the card was never taken.

**SA2-3. The rings, score and time.** In a level, the ring counter (flashing red at no rings too), score and time leave the game screen for the bottom of the second screen, over the card's blue, as far from its bottom edge as they were from the game screen's top (three pixels), at the same distance from the left. The countdown's START!! stays on the game screen as it rises through the HUD's corner (a build of Nov 5 moved half of it, its tiles near the ones the HUD has in a boss fight). In every act and boss fight, and in the title's demo, whatever tiles the game has them in (until Jan 2, 2027, they stayed on the game screen in the fights of zones 2, 3, 4 and 6, in part in the others and in the demo, where DEMO PLAY stays on the game screen). As the game screen goes to white and back (a boss blown up, a special stage's ring count made), they stay as they were, in their own colours (until Jan 2, 2027, white shapes for two seconds).

**SA2-4. The lives.** In a level, the lives counter (the character's face and the count) leaves the game screen's bottom left for the second screen's bottom right, over the card's blue: at the same height, as far in from the right edge as it was from the left (six pixels), on the same row as the rings, score and time.

**SA2-5. Pause.** The pause window (PAUSE, CONTINUE, QUIT) stays on the game screen; the second screen keeps the card and the moved HUD.

**SA2-6. One screen.** With one screen, the game plays as it is.

**SA2-7. Water.** With water on the screen, or the character under it, the second screen keeps the card and the moved HUD as in the rest of the level (the game drops one of its layers there; until this build, the second screen went back to the logo and the HUD back to the game screen).

**SA2-8. The act's results.** At the goal, the results (SONIC GOT THROUGH ACT 1, the bonuses) play on the game screen; the second screen keeps the card and the moved HUD (its score counting up with the bonuses) through them, until the next act's card is taken.

**SA2-9. Bosses.** A boss has its card (BOSS ATTACK!), taken as an act's (SA2-2); through the fight the second screen keeps it, with the rings, score, time and lives moved there as in an act (until this build they stayed on the game screen in a boss fight, where the game draws them with other tiles). Every zone's boss alike: Sky Canyon's too, where the game has one of its layers off. Egg Utopia's stretches in open space, where another is off, are as the rest of the act. (Until Jan 2, 2027, both had the logo on the second screen and the whole HUD on the game's.)

## Not covered yet

Tried in Leaf Forest act 1 (Sonic) in all three releases, from the owner's bug reports (the card, play and the title; the water; states saved with the card) and from states played in from power-on (the Europe and Japan titles and cards). Each release is checked alike: the logo, the title, the card with the HUD moved, pause, one screen, the water and a state saved with the card (GEN-7). In the USA release also: every zone's first act (Leaf Forest, Hot Crater, Music Plant, Ice Paradise, Sky Canyon, Techno Base, Egg Utopia) and XX, Leaf Forest's act 2, its results and its boss, with Sonic; Leaf Forest act 1 with Cream, Tails, Knuckles and Amy; the course select (the zone map). A recorded run of the USA's release (qwerty and Mukki's, every Chaos Emerald, 36 minutes) was looked at on both screens from the title to the credits (Jan 2, 2027): every act, every boss, the seven special stages (the logo), XX and the ending. Not tried yet: True Area 53, Time Attack, multiplayer and the Tiny Chao Garden; in a level with the same display setup (display mode 0 with BG1-3; BG0 off under water) they get the same treatment, untried; elsewhere (other display setups) the logo.

## Facts found so far (for sessions)

| What | Where / value (USA; the others the same as far as tried) |
|---|---|
| Display | DISPCNT: menus and the title `0x5641` (mode 1), character select `0x3740`, the zone card `0x3F40` (window 0 on), play and pause `0x1F40`; with water on screen `0x1E40` (BG0 off). The language menu is `0x3740` too, name entry `0x5441` / `0x5541`; so a level is mode 0 with BG1-3 on (mask `0x0E07`) |
| Zone card | the whole screen: BG0-3 black shapes over the blue backdrop, sprites for the emblem, the zone icons and the zone's name. The swirl beside the name (tile 464, palette 8) slides in from the right about frame 48 of the card's sequence, rests at 24,71 from frame 60 to 146; the picture is still (bar the emblem's spin) from frame 73. Blue strip rows 0-15, the emblem x 14-58, y 16-53 |
| Emblem | turns on a cycle of about 36 frames; face on, ring full, about 58-62 frames after the swirl first shows |
| After the card | BLDCNT `0x30EF`, BLDY 16 (the level darkened) while window 0 shows the card's panels; then `0x3FCF` with BLDY 16 to 0 (the level fading in). It wipes off (blue panels) and ACT 1 (palette 12 from tile 464, palette 15 from tile 764) flies in over the level; the HUD appears about 90 frames after the card goes |
| HUD | sprites, palette 6 (the ring count palette 7 while it flashes red at no rings), tiles 484-547: the ring box (tile 512, 64x32 at -3,0), the ring icon (544), the digits (484, 504); drawn x 1-146, y 3-29. The lives: the face (palette 0, tile 508) at 6,142, the count (palette 6, tile 488) at 30,140; drawn x 6-36, y 142-155 |
| The character | palette 0, tile 0 |
| HUD in a boss fight | the same pieces from tile 704 (720 with Cream and Tails; the face 728 / 744), the boss's sprites loaded first. START!! (the countdown's end, two 64x64 sprites in palette 6 rising from y 16 past the top) uses tiles from 740 (756 with Cream and Tails) and 804-864: the boss HUD's rule leaves 64x64 sprites out |
| Card's swirl | the first sprite (OAM 0), palette 8, priority 0, at 24,71: tile 464 with Sonic, Knuckles and Amy, 480 with Cream and Tails (their partners' tiles come first). The bosses (Leaf Forest's Egg Hammer Tank; XX's) use palette 8 from tile 464 at priority 2 |
| RAM (USA) | from the SAT-R/sa2 decompilation's literal pools (its non-matching assembly's labels are the USA ROM's addresses): gCurrentLevel 0x030055B4 (zone * 4 + act; 2 the boss), gGameMode 0x030054CC, gPlayer 0x030059E0 (+8 x, +0xC y, 24.8), gCamera 0x03005960 (x, y), gRingCount 0x030053F0, gNumLives 0x03005448, gBldRegs 0x030018E8; the course time 0x030053E4 (frames; 35950 is a few frames from TIME OVER). gLoadedSaveGame 0x03005B64 points to the save (0x02002658 on the fixtures' game): +7 unlockedLevels[5], +0x13 unlockedCharacters (31: all) |
| Reaching places | with unlockedCharacters 31 and unlockedLevels 28 written on the title, GAME START opens character select with all five and then the course select (RIGHT steps act by act: 1-1, 1-2, 2-1...). The goal: interactable 46 (a column of goal triggers) in the act's list in EWRAM (7-byte entries); putting the player 120 pixels before it, the camera too, and holding RIGHT runs into it. The results then lead into the boss after act 2 |
| Boot | a language menu (A: the highlighted language); with no save, name entry (a letter, then START to END and A); SEGA and Sonic Team, then the title about 900 frames after the name; the logo is BG2 alone |
