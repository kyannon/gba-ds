# James Bond 007: Everything or Nothing

| | |
|---|---|
| Releases | `BJBE` USA and Europe (one release in three languages: English, French, German) · `BJBJ` Japan |
| Dumps | `BJBE` cartridge `9d4f1e18` (tested) · `BJBJ` cartridge `caf2e99f` (tested) |
| Profile | `src/profiles.c`: the `BJBE` entry (`eon_compose`, `eon_virt`); `BJBJ` is a variant of it (`eon_jpn`), the same code with its IWRAM 0x30 lower |
| Tests | `tests/regress/007-everything-or-nothing.json` (`tools/regress.py 007-everything-or-nothing`) |
| Toggle | `none`: one picture, the HUD over the mission's objectives · GEN-14 |
| Status | in testing on its branch (`game/007-everything-or-nothing`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list 007-everything-or-nothing`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

The game is an isometric shooter with driving sections. While a mission is played, its HUD sits across the top of the screen (the health dial, the mission timer, the meters, the gun and its ammunition), over the top rows of the scene, where enemies come from. What the player pauses to look up is the mission's list of objectives (START, Objectives: each one with its box, ticked once it's done, and the points it's worth). So, as the game would have done on a two-screen GBA, the HUD goes to the second screen (principle 1: a HUD moved to its own screen) and the objectives are always in view below it (principle 2: information otherwise found in a pause menu), both as the game draws them: the HUD live, the objectives opened on the hidden copy (principles 3 and 4). The Objectives page's heading band (Mission, Style Points and its tab) is left off: the HUD takes its place, and the list is where the game draws it (two of the game's own screens placed together, an allowed small change). Outside a mission (menus, the mission's card and its film, Mission Failed), the second screen is idle.

## Rules

**EON-1. Logo.** The logo (GEN-1) is the title screen's lettering: the red star, 007 with its gun, EVERYTHING OR NOTHING and the ™ marks, in silver; in Japan with the katakana line エブリシング オア ナッシング too. Never the START bar under it, Pierce Brosnan, the woman, the Earth, the satellite or the grey 007 behind them.

**EON-2. On foot: the HUD over the objectives.** While a mission is played on foot, the HUD leaves the game screen and is drawn at the top of the second screen where the game draws it, frame by frame: the health dial (top left), the timer, the alert meter, the bar and the gun with its ammunition (top right). Below it is the mission's Objectives page as the game draws it from START's menu, inside its frame (rows 33-150: Primary and its points, each objective with its box, ticked once done); its heading band (Mission, Style Points, the Objectives tab), the frame's black edges and the strip below are left off, and the page's own grid carries on over the whole screen instead, behind the HUD at the top and down to the bottom: the frame's first row of grid squares (rows 33-40) repeated upwards and its last (rows 143-150) downwards, so its lines stay in step and its shading goes on from each edge; taken from a frame of the hidden copy drawn with the grid's layer alone (BG2; the heading, the list and its boxes are sprites), so no text is ever repeated (the owner's request, Dec 3, 2026: no black above and below the objectives). Bond, the enemies, shots and explosions stay on the game screen, even in its top rows (they're priority 1 and below). So does the rope Bond rappels on, though it is priority 0 like the HUD: it is a chain of 16x16 pieces in palette 3, and the HUD's own palette-3 pieces are all 8x8 (the owner's report from the device, Dec 3, 2026: the rope's top was on both screens; its tile number changes, so it is told apart by palette and size). Until the hidden copy has opened the page (a moment as a mission starts), the HUD is there on black.

**EON-3. Driving: the same.** In a driving section (Moscow: the tank chase), the driving HUD (the bars across the top: Bond's car, the gun, the target) goes to the top of the second screen in the same way, over the mission's objectives (Defeat Diavolo, Find Hidden Data Disc [0 of 2]), taken from START's menu as on foot (EON-2, EON-6). The driving engine keeps its own state: no level pointer, the player's state 1 while driving (2 while paused), so the mission is told by its vehicle data's pointer and the screen value (Addresses). *Not covered yet: the end of a driving mission (Mission Complete! after Moscow).*

**EON-4. Radio conversations and prompts.** When a portrait and its box come up over the game (M, Q and Bond talking, the tutorial prompts of the Cairo Casino and later missions), the game takes its HUD off its screen; the second screen holds the HUD as it was just before, over the objectives, until play comes back. Objective Complete (the game's own words over play once the last objective is done) is the same moment for the game: the HUD held on the second screen, off the game screen though the game leaves it up there, the box now ticked below it (the owner's report from the device, Dec 3, 2026: the HUD is drawn before each prompt, so it can be kept). A mission's opening conversation comes a few frames into play, before the hidden copy can open the page: the HUD of those frames is held on black, and the objectives come once play goes on.

**EON-5. Paused.** With START's menu open (and its pages: Inventory, Objectives, Controls, Options, the Quit question), the second screen keeps the HUD and the objectives as they were when the game paused. With the game's own Objectives page open, the list is on both screens (an exception, see the Philosophy page's list: the second screen keeps what it showed rather than going idle for a moment). The mission's end and the next mission's briefing use the same page with another heading (Mission Complete!, Briefing): they aren't pauses (EON-7).

**EON-6. The objectives kept up to date.** The Objectives page is opened on the hidden copy (START, pressed again if the game lets it pass, as it does for a moment after a prompt; then Objectives, the cursor read from the game's memory before A; nothing if a prompt comes up instead) whenever play starts or comes back (after a conversation, the pause menu or a scene), and about every two seconds while playing, so a ticked box or a new objective shows without the player opening the menu. It's taken only once the page is open and still (GEN-3: the page's own screen value, and its frame's black edges and grid); otherwise the last picture stays.

**EON-7. Idle elsewhere.** Outside a mission the second screen shows the logo at half strength (GEN-1), and the objectives are forgotten: the language list, the legal, MGM and EA screens, the gun-barrel opening, the title, the main menu and its pages (Options, Load Game, Multiplayer, GCN Link), a file's slots, the mission's card ("Sahara Desert") and its opening film, and the films between missions; and after a mission, Mission Complete! with its ticked objectives, the save, Q-Lab, the world map where the next mission is chosen, and its Briefing (M and the mission's orders) (the owner's reports from the device, Dec 3, 2026). Inside a mission, Mission Failed (with its own Retry, Objectives and Quit), any film, and the moments the game plays by itself after the last objective (Objective Complete, the fade to Mission Complete!) show the logo too, the objectives kept for when play resumes (Retry starts the same mission).

**EON-8. Every release.** The same in Japan: the same screens and the same HUD, the page in Japanese (任務, the objectives in kana). Europe's French and German are the same release (`BJBE`) as the USA's.

## Addresses

- **The game's screen** (USA/Europe `0x03005360`, Japan `0x03005330`, byte; bit 7 set while it fades in): `0x05` playing, `0x06` START's menu, `0x07` a radio conversation, `0x11` Objectives, `0x1A` Inventory, `0x1D` Controls, `0x0E` Options, `0x17` Mission Failed, `0x19` the mission's card, `0x1C` a film, `0x0B` / `0x0C` the main menu and a file's slots (the main menu's Options and Controls are `0x0E` / `0x1D` too). Found by RAM diffs over 100 moments of the first mission and the menus; the Japanese address by `tools/romxref.py`.
- **The level** (USA/Europe `0x03003498`, Japan `0x03003468`, word): a pointer into EWRAM while a mission's level is loaded (`0x0201E0D0` Sahara Desert, `0x0201EFF0` Cairo Casino), zero everywhere else, including Mission Complete!, the save, Q-Lab, the world map and the briefing. Checked every 10 frames through the owner's five reports of Dec 3, 2026 and the first mission's samples.
- **Who plays** (USA/Europe `0x0300334A`, Japan `0x0300331A`, byte): `2` the player (play, START's menu and its pages, fades included), `0` the game (conversations, prompts, Objective Complete and the fade to Mission Complete!), `1` outside a mission. *Retired:* build 1 read bit 7 of `0x0200DC73` as "a mission loaded"; it is a level object in EWRAM that held other values in the Cairo Casino (`00 10 20 40`), so the HUD stayed on the game screen there.
- **A driving mission's data** (USA/Europe `0x030037F8`, Japan `0x030037C8` by the IWRAM offset, not checked: no Japanese driving state; word): a pointer (`0x02019DD0` in Moscow) from when its save is loaded or the mission chosen until it ends: on the slot list, the world map, the Briefing and the card too, so the screen value tells them apart (EON-7's screens are outside a mission whatever it says). Zero on foot and in the first missions' menus.
- **Between missions** (the screen value, outside a mission whatever the pointers say): `0x0B` / `0x0C` the main menu, `0x0D` Load Game's slots, `0x10` the world map, `0x12` Q-Lab, `0x19` the mission's card; `0x11`, `0x0E` and `0x1D` unless the player plays (Mission Complete!, Briefing, the main menu's Options and Controls).
- **Screens after a mission** (the screen value): `0x91` / `0x11` Mission Complete! (the same page as Objectives, its heading Mission Complete!), `0x12` Q-Lab, `0x90` / `0x10` the world map (Sahara Desert, Cairo Casino...), then `0x91` / `0x11` Briefing.
- **START's menu cursor** (USA/Europe `0x03003918`, Japan `0x030038E8`): 0 Continue, 1 Inventory, 2 Objectives, 3 Controls, 4 Options, 5 Quit.
- From the attached `.cht` (USA/Europe): health `0x0200E924` (halfword, 0x96 full).

## Reaching later missions

The battery save (a 512-byte EEPROM) holds a missions-done counter: `tools/eon_save.py` edits it (and fixes the file's checksum); with `HARNESS_SAVE` and Load Game's first file the world map offers every mission up to it. Fixtures: `saves/BJBE-after-mission-1.sav` (the game's own save after the Sahara Desert, written in the harness from the owner's report), `saves/BJBE-moscow.sav` (`--done 7`). The missions, in order: Sahara Desert, Cairo Casino, Cairo Trainyard, Peruvian Jungle, New Orleans, Peru Facility, Peru Ruins, Moscow (driving). Found Dec 3, 2026 by tracing what reads the loaded file (`tools/scout/wwatch.c -r`): 0x0802D9D0 copies it into the game; the first guesses (0x030053B0 / 0x030053D0) are an allocator's slots, and 0x03004054 is reloaded from the save as the map opens.

## Not covered yet

- **The end of a driving mission** (EON-3, EON-7): Moscow's Mission Complete! not reached.
- **Japan past the first mission**: no Japanese save; Japan's driving pointer (`0x030037C8`) is the IWRAM offset applied, not checked.
- **A list longer than six lines** (EON-2): the longest seen (Cairo Trainyard, New Orleans: five or six lines with their counters) fits the frame; a longer one may not.
- **The mission's results, the credits, Multiplayer and GCN Link** (EON-7): no case.

## For the merge

Changelog line (New games):

- **James Bond 007: Everything or Nothing** (USA and Europe, Japan): in a mission, the HUD moves to the top of the second screen, over the mission's objectives from START's menu, kept up to date as you play; the same with the driving HUD in Moscow's tank chase; held through M's prompts; the logo outside missions.

Wiki section (`wiki/Supported-games.md`):

> ### James Bond 007: Everything or Nothing
>
> In a mission, the HUD (health, timer, meters, gun and ammunition) leaves the game screen for the top of the second screen, and the mission's objectives, as START's menu shows them, are always below it, ticked as you complete them. Moscow's tank chase works the same with its own HUD. During M's prompts and conversations the HUD and objectives stay as they were, and paused too. Outside missions (menus, Q-Lab, the world map, briefings, mission cards, films, Mission Complete! and Mission Failed), the game's logo.
>
> Known limitations: the objectives appear a few seconds into a mission, once the game lets it pause; a mission's opening conversation shows the logo or the HUD alone; the Japanese release is tested in its first mission only.
