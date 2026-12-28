# Crash Bandicoot 2: N-Tranced (Crash Bandicoot Advance 2: Guruguru Saimin Dai-panic! in Japan)

| | |
|---|---|
| Releases | `AC8E` USA · `AC8P` Europe (English, French, German, Spanish, Italian, Dutch; a language list at power-on) · `AC8J` Japan (Crash Bandicoot Advance 2: Guruguru Saimin Dai-panic!). Not covered: B8AE Crash Superpack (USA, with Crash Nitro Kart) and B5AP Crash & Spyro Super Pack Volume 1 (Europe, with Spyro: Season of Ice), two-in-one carts not in the fixtures |
| Dumps | `AC8E` cartridge `2e16184a` (tested) · `AC8P` cartridge `0f1d06a0` (tested) · `AC8J` cartridge `04fba7cf` (tested) |
| Profile | `src/profiles.c`: the `AC8E` entry (`c2_pages`); `AC8P` and `AC8J` are variants of it (`c2_eur`, `c2_jpn`: their logos' timing), the same RAM for what's read, each with its own pause object's code pointer (`c2Pause`) |
| Tests | `tests/regress/crash-bandicoot-2-n-tranced.json` (`tools/regress.py crash-bandicoot-2-n-tranced`) |
| Toggle | `pages`: the pause screen's pages (CB2-4) · GEN-14 |
| Status | supported since v1.9.5 (merged Dec 19, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list crash-bandicoot-2-n-tranced`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

The game is played in levels reached from the Warp Zone, a column of platforms in space. START in a level opens its pause screen, built like Crash Bandicoot: The Huge Adventure's: the level's name and number at the top, a panel of choices at the left (RESUME, MUSIC, SOUND, WARP ZONE once the Warp Zone is open, and RESTART TRIAL once a time trial is on), Crash's face (and Coco's, later) and the game's percentage in the middle, and at the right a panel that turns by itself every three seconds through CRYSTALS, POWERS, GEMS, GEM SHARDS, RELICS and TIME TRIAL. Boss fights have the same screen, without the level number.

- **The pause screen's progress, live (Philosophy 1 and 2).** The owner asked for the pause screen on the second screen, without its choices, its right-hand panel turning through its pages (Dec 16, 2026), as for The Huge Adventure.
- **Only what's to look at (Philosophy 2).** The choices are to act on; they're left out, their panel left empty as the game draws it.
- **The game's own pages, at the game's own pace (Philosophy 4).** The pages are the game's, turned on its own three-second timer.
- **Paused, the logo (Philosophy 2).** The game screen shows the pause screen then; the same screen on the second one was an exception at first, and the owner asked for the logo instead (Dec 19, 2026).
- **Each page at its best (Philosophy 2).** The page's crystal, power cards, gem shards and relics turn round and round, and the faces blink; a picture taken at any moment could show the cards edge-on or a face with its eyes shut. The owner asked for each page as it looks facing the player, everyone's eyes open (Dec 20, 2026), as for The Huge Adventure. It's still a moment the game itself shows, waited for, not put together.
- **Outside the levels, the logo (Philosophy 2).** The owner asked for the logo outside the levels.

## Rules

**CB2-1. Logo.** The logo is the title's lettering and gears (BG2), without its red cloud, the stars in it, the black round it or PRESS START; black closed in by the logo is the logo's (the N-TRANCED sign, the gears, the letters' shadows) and stays, solid. USA: taken at frame 800. Europe: A at frame 700 picks English on the language list, taken 500 frames later (the European title's own lettering, CRASH BANDICOOT 2 over the gear). Japan: taken at frame 1000, after Konami's logo (its Japanese lettering). Its edge is cut and touched up by hand (`tools/logo_art.py`; the owner's notes, Dec 25 and 26, 2026): in Japan, no light teal is left along the bottom, and the two pinholes beside the 2 are filled.

**CB2-2. Outside the levels: the logo.** From power-on through the logos, the language list, the title and its menu, the Load-Save screens, the story, the Warp Zone (before and after a level) and the SAVE GAME question a level can end with, the second screen shows the logo, idle (at SAVE GAME since Dec 24, 2026: before, the level's page stayed up). Leaving a level for the Warp Zone, the logo is back within a frame (until Dec 26, 2026 it could take half a second, as in The Huge Adventure, where a recorded run showed it).

**CB2-3. In a level: the pause screen.** In a level (Island Intro and every level after it, boss fights too, and the special levels: the jet board's, Coco's space levels and the others the game draws without its usual level engine; *since Dec 20, 2026: before, those kept the logo, from the owner's bug reports on Lagoony Tunes, Europe, and Spaced Out, USA*), the second screen shows the game's pause screen, as START would show it on the game screen: the level's name and LEVEL n (a boss: its name only), the faces and the percentage, and the right-hand panel; the left-hand panel is empty, without RESUME, MUSIC, SOUND and WARP ZONE, nor RESTART TRIAL during a time trial (once its timer is picked up). It's taken from the hidden copy, and taken again every second (the Second screen setting's map refresh), so a crystal or gem picked up shows within it. Entering a level, it comes up as soon as the pause screen can be opened there. *Crash invincible (three Aku Aku masks), which sent The Huge Adventure's second screen to the logo (its level flag goes to 0 then: CHA-3, Dec 21, 2026), can't do so here: the logo needs the hub's part loaded (C2_PART), which a level never has. Not reached on the device or here.*

**CB2-4. Its pages.** The right-hand panel turns, every 3 seconds as in the game, through the pages the game has: CRYSTALS (of 21 in the USA's count), POWERS (NONE at first), GEMS, GEM SHARDS (red, green, blue), RELICS (0 at first) and TIME TRIAL (the level's record and its relic; 00:00:00 before one, and in a boss fight), back to CRYSTALS: six pages from the first level on. With the contextual toggle on, a press turns to the next one (Toggle `pages`, GEN-14). *Until Dec 20, 2026 the pages stopped where the pause object's +8 said (four in the first levels, five later), which left out TIME TRIAL, and RELICS before there were any; found while making CB2-7.*

**CB2-5. Where the pause can't be opened.** Where START doesn't open the pause screen in a level (Crash arriving at the level's start, its last moments, Crash dying), the last picture stays, and the pause screen is taken again once START works.

**CB2-6. Paused in the game: the logo.** While the player has the game paused (the game screen showing the pause screen), the second screen shows the logo, idle; the pause screen's pages come back at once when the game is unpaused. *Until Dec 19, 2026 the pause screen's pages stayed up, the same screen on both (an exception); the owner's request: the logo.* Paused is the pause screen's own display set-up: only BG0 and the sprites on (DISPCNT 0x1140) with BG0 at priority 3 on screen block 31 (BG0CNT 0x1F83), the same in the three releases. Leaving a level from the pause, the logo stays through the black to the Warp Zone (until Dec 26, 2026 the page came up on it for half a second).

**CB2-7. Each page facing the player, eyes open.** Each page is taken at the moment its turning things face the player: the crystal at its fullest, the four POWERS cards face on (not edge-on), the GEM SHARDS whole, the RELICS and the TIME TRIAL relic face on, the turning gem the same way. The faces (Crash, and Coco and the others once they're there) are taken with their eyes open, none mid-blink. Every picture of a page is the same, from one refresh to the next. The hidden copy holds the page while it waits (five seconds at most; the pages on the second screen still turn every three); if a moment with the faces' eyes open doesn't come, the page is taken with its things facing the player, whatever the faces do (until Dec 24, 2026 it was taken as it was then: the POWERS cards edge-on now and then, once there were three faces to blink). The way it's found is The Huge Adventure's (CHA-7, its Addresses: the same code). *Since Dec 20, 2026 (the owner's request); before, each page was taken 6 frames after it turned, the POWERS cards edge-on and Crash sometimes mid-blink.*

## Addresses

- `0x020001D4` (a word, the same in the three releases): the level's world object while a level is up (an EWRAM pointer, so its top byte `0x020001D7` is 2), 0 on the title, the menus, the story and in the Warp Zone, before and after a level (checked in every state seen: Island Intro, King Too Uncommon and the N. Tropy fight, paused and not, the Warp Zone entered fresh and after leaving a level and the fight, the title and Load-Save screens; Island Intro and the title in Europe and Japan). `0x020001CD`, which looks like it at first (1 in a level), stays 1 in the Warp Zone once a level has been played.
- The special levels (the jet board's, Coco's space levels) leave `0x020001D4` at 0, like the Warp Zone. What tells every level from everything else is **`0x030030EC`** (a word in IWRAM, the size of what the game has loaded there for the part it's in): **`0x31E` in every level**, ordinary or special, paused or not, **`0x214` outside** (from about frame 50 after power-on, the logos, the title, the Warp Zone, a level's pad and its loading screen, the Warp Zone right after a special level). The same in the three releases (checked: every fixture state, Japan's level and title included, and the two special levels). `0x0200270C` is 1 in a special level but stays 1 in the Warp Zone after one: not used. So a level is `0x020001D4` set (as before: its loading screen too, CB2-5) or `0x030030EC` at `0x31E`; outside the levels is `0x020001D4` at 0 with `0x030030EC` at `0x214`. The special levels' pause screen is the same object, its display the same (DISPCNT 0x1140, BG0CNT 0x1F83: CB2-6).
- The pause screen is an object the game makes in its heap when START is pressed: its first word a code pointer (USA `0x081D0288`, Europe `0x081CDFA4`, Japan `0x081C221C`), +8 a page number (3 in the first levels, 4 later) that isn't the last: the game turns on to TIME TRIAL after it (page 5) and only then back to 0, so the profile turns the pages until the page number is 0 again, +0x10 the page up, +0x14 the frames left before the next page (180 each, counted down). Its place moves from level to level. Closing the pause leaves its words in the heap unchanged, so the profile takes the one whose timer moves.
- The pause fades in with `BLDY` from 16 to 0; its choices are 8x16 sprites (Japan's 16x16 and 8x16) at x 2-92, rows 66-120, RESTART TRIAL at row 130 in a time trial; the faces beside them are 8x8 and 32x32 sprites (left alone); the panels are BG0.
- From the cheat file (USA): the masks `0x020026F0`, Wumpa fruit `0x020026E4`, boxes `0x020026E8`, crystals, relics and gems from `0x020027CA`. Not read by the profile.

## A whole game

Gibran's 101% TAS (59 minutes, `movies/crash-bandicoot-2-n-tranced/` in the fixtures, every level and its time trial, the jet board's, the Atlasphere's and Coco's space levels, every boss) was played in the app on Dec 24, 2026 and looked through, a picture every five seconds: every level's pages come up, SAVE GAME (DISPCNT 0x1444, mode 4, with `0x030030EC` still at `0x31E`) and the edge-on cards were what was wrong.

## Not covered yet

- **Japan's special levels**: no state.
- **Dying, a game over**: not reached; the last picture is expected to stay (CB2-5).
- **Europe's other languages**: only English tried.
- **The two-in-one carts** (B8AE, B5AP): not in the fixtures.
