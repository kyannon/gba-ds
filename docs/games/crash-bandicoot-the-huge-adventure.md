# Crash Bandicoot: The Huge Adventure (Crash Bandicoot XS in Europe, Crash Bandicoot Advance in Japan)

| | |
|---|---|
| Releases | `ACQE` USA · `ACQP` Europe (Crash Bandicoot XS: English, French, German, Spanish, Italian, Dutch; a language list at power-on) · `ACUJ` Japan (Crash Bandicoot Advance). Not covered: B54E Crash & Spyro Superpack (USA, with Spyro: Season of Ice), a two-in-one cart not in the fixtures |
| Dumps | `ACQE` cartridge `034d2d4b` (tested) · `ACQP` cartridge `ccfd654f` (tested) · `ACUJ` cartridge `64767b34` (tested) |
| Profile | `src/profiles.c`: the `ACQE` entry (`cha_pages`); `ACQP` and `ACUJ` are variants of it (`cha_eur`, `cha_jpn`: their logos' timing), the same EWRAM, each with its own `CHA_IN_LEVEL` and `CHA_PART` and its own pause object's code pointer (`chaPause`) |
| Tests | `tests/regress/crash-bandicoot-the-huge-adventure.json` (`tools/regress.py crash-bandicoot-the-huge-adventure`) |
| Toggle | `pages`: the pause screen's pages (CHA-4) · GEN-14 |
| Status | supported since v1.9.5 (merged Dec 19, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list crash-bandicoot-the-huge-adventure`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

The game is played in levels chosen from a Warp Room. START in a level opens its pause screen: the level's name and number at the top, a panel of choices at the left (RESUME, MUSIC, SOUND, WARP ROOM, and RESTART TRIAL once a time trial is on), Crash's face and the game's percentage in the middle, and at the right a panel that turns by itself every three seconds through CRYSTALS, POWERS, GEMS, RELICS and TIME TRIAL, the player's progress. Boss fights have the same screen, without the level number.

- **The pause screen's progress, live (Philosophy 1 and 2).** The owner asked for the pause screen on the second screen, without its choices, its right-hand panel turning through its pages (Dec 16, 2026). It's the game's own record of what's been collected, which the player otherwise has to pause to see.
- **Only what's to look at (Philosophy 2).** RESUME, MUSIC, SOUND, WARP ROOM and RESTART TRIAL are choices to act on; they're left out, their panel left empty as the game draws it.
- **The game's own pages, at the game's own pace (Philosophy 4).** The pages are the game's, turned on the game's own three-second timer.
- **Each page at its best (Philosophy 2).** The page's crystal, power cards and relics turn round and round, and Crash blinks; a picture taken at any moment could show the cards edge-on or Crash with his eyes shut. The owner asked for each page as it looks facing the player, eyes open (Dec 20, 2026). It's still a moment the game itself shows, waited for, not put together.
- **Paused, the logo (Philosophy 2).** The game screen shows the pause screen then; the same screen on the second one was an exception at first, and the owner asked for the logo instead (Dec 19, 2026).
- **Outside the levels, the logo (Philosophy 2).** The owner asked for the logo outside the levels: the Warp Room shows the level's name and records of its own on the game screen.

## Rules

**CHA-1. Logo.** The logo is the title's lettering, banner and spears (BG2 and the sprites above the menu), without NEW GAME / LOAD GAME / CREDITS (rows 123 on) or the stars behind. USA: START at frame 1100 skips the story to the title, taken 400 frames later. Europe: A at frame 1100 picks English on the language list, START 200 frames later, taken 400 after that (CRASH BANDICOOT XS). Japan: START at frame 1300 (after Konami's logo), taken 400 later (its Japanese lettering).

**CHA-2. Outside the levels: the logo.** From power-on through the logos, the story, the title, the language list, the Warp Room, its Load-Save screen (START there) and the screens between, the second screen shows the logo, idle. Leaving a level for the Warp Room, the logo is back as the Warp Room fades in, within a frame of the game changing over (until Dec 26, 2026 the level's page stayed over the Warp Room for up to half a second: found with a recorded run). So it is after a boss's new power, as the story's screen or the credits come up.

**CHA-3. In a level: the pause screen.** In a level (every kind: on foot, flying, underwater, a boss fight; Crash invincible with three Aku Aku masks too), the second screen shows the game's pause screen, as START would show it on the game screen: the level's name and LEVEL n (a boss: its name only), Crash's face and the percentage, and the right-hand panel; the left-hand panel is empty, without RESUME, MUSIC, SOUND and WARP ROOM, nor RESTART TRIAL during a time trial (once its timer is picked up). It's taken from the hidden copy, and taken again every second (the Second screen setting's map refresh), so a crystal, gem or relic picked up shows within it. Entering a level, it comes up as soon as the pause screen can be opened there. *Until Dec 21, 2026 Crash's third mask (invincible) sent the second screen back to the logo until it wore off: the owner's bug report.*

**CHA-4. Its pages.** The right-hand panel turns, every 3 seconds as in the game, through the pages the game has: CRYSTALS (the crystals found, of 20), POWERS, GEMS (the gems and the coloured ones, of 28), RELICS (of 20) and TIME TRIAL (the level's record and its relic; 00:00:00 in a boss fight, as the game shows it), back to CRYSTALS. With the contextual toggle on, a press turns to the next one (Toggle `pages`, GEN-14).

**CHA-5. Where the pause can't be opened.** Where START doesn't open the pause screen in a level (the moments it ignores START: Crash arriving at the level's start, its last moments, Crash dying), the last picture stays, and the pause screen is taken again once START works.

**CHA-6. Paused in the game: the logo.** While the player has the game paused (the game screen showing the pause screen), the second screen shows the logo, idle; the pause screen's pages come back at once when the game is unpaused. Leaving the level from there (WARP ROOM), the logo stays through the black to the Warp Room (until Dec 26, 2026 the page came up on it for half a second). *Until Dec 19, 2026 the pause screen's pages stayed up, the same screen on both (an exception); the owner's request: the logo.* Paused is the pause screen's own display set-up: only BG0 and the sprites on (DISPCNT 0x1140) with BG0 at priority 3 on screen block 31 (BG0CNT 0x1F83), the same in the three releases (and in N-Tranced's).

**CHA-7. Each page facing the player, eyes open.** Each page is taken at the moment its turning things face the player: the crystal at its fullest, the four POWERS cards face on (not edge-on), the RELICS and the TIME TRIAL relic face on, the turning gem the same way. Crash's face is taken with his eyes open, not mid-blink. Every picture of a page is the same, from one refresh to the next. The hidden copy holds the page while it waits (five seconds at most; the pages on the second screen still turn every three); if the moment doesn't come, the page is taken as it is then. The first picture in a level takes a moment longer than before (about a quarter of a second more on a computer); refreshes, which wait for the same moment again, little more than before. *Since Dec 20, 2026 (the owner's request); before, each page was taken 6 frames after it turned, the POWERS cards edge-on.*

## Addresses

- `0x03001712` (Europe `0x03001732`, Japan `0x0300174A`: their IWRAM is laid out differently): 1 in a level (paused or not, boss fights too), but 0 while Crash is invincible (three Aku Aku masks; the owner's bug report, Dec 21, 2026); 0 on the title, the menus, the story, the Warp Room (before and after a level) and its Load-Save screen (checked in every state seen: four levels of each kind and a boss in the USA, before and after their pause, the Warp Room entered fresh and after leaving two levels; a level, the title and the Warp Room in Europe and Japan). `0x020000CC`, which looks like it at first, stays 1 in the Warp Room once a level has been played. `0x030015FA` (USA, Japan +0x38) is 4 in a level and 3 elsewhere in the USA and Japan, but 3 in Europe's levels too; not used.
- `0x03001704` (Europe `0x03001724`, Japan `0x0300173C`), a word: the game's part loaded in IWRAM, as N-Tranced's `0x030030EC`. 0x31E on the title, the menus, the Warp Room (fresh and after a level) and its Load-Save screen, 0x273 in the story, 0 at power-on; in a level 0x428 (USA, Japan) or 0x39C (Europe's Jungle Jam), invincible or not, the level's loading screen too. A level is `0x03001712` at 1 or this word none of 0, 0x31E and 0x273; outside is `0x03001712` at 0 with this word 0x31E or 0x273 (`menu`, both). A new level is this word or `0x020000E8` changing (`room`).

The rest of the RAM below is the same in the three releases:
- `0x020000E8`: the level chosen in the Warp Room, its number less one (Air Supply, level 17: 16; No-Fly Zone 17; Drip, Drip, Drip 18; Final Countdown 19; Neo Cortex 23); kept through the level.
- The pause screen is an object the game makes in its heap when START is pressed: its first word a code pointer (USA `0x0816ADD8`, Europe `0x0816B298`, Japan `0x0816D01C`), +8 the last page's number (4: five pages), +0x10 the page up, +0x14 the frames left before the next page (180 each, counted down); the profile turns the pages until the page number comes back to 0, not by +8. Its place moves from level to level. Closing the pause leaves its words in the heap unchanged, so the profile takes the one whose timer moves.
- The turning things are sprites whose shape changes as they turn (a POWERS card is a 32x32 face on, two 8x32 strips edge-on; the turning gem by its affine matrix, so its pixels are counted as drawn), turning every 32 frames (the crystal, the relics), 56 (the cards) or 24 (the gems); face on is the turn's frame with the most sprite pixels in the panel (x 162 on, rows 48 on), of equal ones the same one each time (by a hash of the pixels' places and colours: the game's sprite slots, tiles and palettes move from page to page). The sprites read after a frame are the ones that frame drew. Crash's blink is sprites over his BG0 face, 7 frames every 2 to 4 seconds; his eyes are open in the sprites' state (x 96-151, rows 48-131) that holds 20 frames or more.
- The pause fades in with `BLDY` from 16 to 0 over about 22 frames; its choices (RESUME, MUSIC, SOUND, WARP ROOM) are 8x16 sprites (Japan's 16x16 and 8x16) at x 2-92, rows 66-120, and RESTART TRIAL at row 130 in a time trial; the level's name is sprites at row 14, LEVEL n at 38, the percentage at 135; the panels and Crash's face are BG0.
- The pause object and the paused flag `0x02002FB4` (0x01CA paused, USA and Europe; Japan's differs) aren't needed beyond that.
- From the cheat file (USA), the same block of globals: Wumpa fruit `0x02000090`, boxes `0x02000094`, lives `0x02000098`, the mask `0x0200009C`, each level's record from `0x02000174` (4 bytes a level). Not read by the profile.

## Not covered yet

- **Dying, a game over**: not reached (the recorded run never dies); the last picture is expected to stay (CHA-5).
- **The bonus rounds inside a level**: not reached. Their part word isn't known: if it's none of the outside values, they count as a level and the last picture stays where the pause can't be opened (CHA-5).
- **Europe's other languages**: only English tried; the pause screen is the same in each, in its own words.
- **The two-in-one cart** (B54E): not in the fixtures.
