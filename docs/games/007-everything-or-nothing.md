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

**EON-2. On foot: the HUD over the objectives.** While a mission is played on foot, the HUD leaves the game screen and is drawn at the top of the second screen where the game draws it, frame by frame: the health dial (top left), the timer, the alert meter, the bar and the gun with its ammunition (top right). Below it is the mission's Objectives page as the game draws it from START's menu, from its frame's top edge to its bottom edge (rows 31-152: Primary and its points, each objective with its box, ticked once done), on black: its heading band (Mission, Style Points, the Objectives tab) and the strip below the frame are left off, and the HUD is over the band's place (the health dial reaches over the frame's top-left corner, where there's only the grid). Bond, the enemies, shots and explosions stay on the game screen, even in its top rows (they're priority 1 and below; the HUD's sprites are the only ones at priority 0). Until the hidden copy has opened the page (a moment as a mission starts), the HUD is there on black.

**EON-3. Driving: the same.** In a driving section, the driving HUD goes to the top of the second screen in the same way, over the objectives (EON-2). *Not covered yet: no state of a driving section (see below).*

**EON-4. Radio conversations.** When a portrait and its box come up over the game (M, Q and Bond talking in a mission), the game takes its HUD off its screen; the second screen keeps the objectives, with black where the HUD was, and the HUD comes back with play. A mission's opening conversation comes a few frames into play, before the hidden copy can open the page: the logo then (GEN-1), until the page is taken once play goes on.

**EON-5. Paused.** With START's menu open (and its pages: Inventory, Objectives, Controls, Options, the Quit question), the second screen keeps the HUD and the objectives as they were when the game paused. With the game's own Objectives page open, the list is on both screens (an exception, see the Philosophy page's list: the second screen keeps what it showed rather than going idle for a moment).

**EON-6. The objectives kept up to date.** The Objectives page is opened on the hidden copy (START, then Objectives, the cursor read from the game's memory before A) whenever play starts or comes back (after a conversation, the pause menu or a scene), and about every two seconds while playing, so a ticked box or a new objective shows without the player opening the menu. It's taken only once the page is open and still (GEN-3: the page's own screen value, and its frame's black edges and grid); otherwise the last picture stays.

**EON-7. Idle elsewhere.** Outside a mission the second screen shows the logo at half strength (GEN-1), and the objectives are forgotten: the language list, the legal, MGM and EA screens, the gun-barrel opening, the title, the main menu and its pages (Options, Load Game, Multiplayer, GCN Link), a file's slots, the mission's card ("Sahara Desert") and its opening film, and the films between missions. Inside a mission, Mission Failed (with its own Retry, Objectives and Quit) and any film show the logo too, but the objectives are kept for when play resumes (Retry starts the same mission).

**EON-8. Every release.** The same in Japan: the same screens and the same HUD, the page in Japanese (任務, the objectives in kana). Europe's French and German are the same release (`BJBE`) as the USA's.

## Addresses

- **The game's screen** (USA/Europe `0x03005360`, Japan `0x03005330`, byte; bit 7 set while it fades in): `0x05` playing, `0x06` START's menu, `0x07` a radio conversation, `0x11` Objectives, `0x1A` Inventory, `0x1D` Controls, `0x0E` Options, `0x17` Mission Failed, `0x19` the mission's card, `0x1C` a film, `0x0B` / `0x0C` the main menu and a file's slots (the main menu's Options and Controls are `0x0E` / `0x1D` too). Found by RAM diffs over 100 moments of the first mission and the menus; the Japanese address by `tools/romxref.py`.
- **A mission loaded** (`0x0200DC70`, word, both releases): `9D 80 1A 98` playing, `... 9A` paused or in a conversation, `9E ...` Mission Failed; zero in every menu, card and film. Bit 7 of `0x0200DC73` is what the profile reads (with the screen value, to tell the pause menu's Options and Controls from the main menu's).
- **START's menu cursor** (USA/Europe `0x03003918`, Japan `0x030038E8`): 0 Continue, 1 Inventory, 2 Objectives, 3 Controls, 4 Options, 5 Quit.
- From the attached `.cht` (USA/Europe): health `0x0200E924` (halfword, 0x96 full).

## Not covered yet

- **Driving sections** (EON-3): they come later than the first mission, which these tests haven't finished (New Game starts at mission 1, and progress is in the battery save). The profile handles them as on foot if the game's screen value is `0x05` there and the driving HUD is priority-0 sprites at the top; to be checked with a state (asked of the owner).
- **Several objectives, and a ticked box** (EON-2, EON-6): the first mission has one objective. A long list may not fit the frame or may scroll; not seen yet.
- **The mission's results, the credits, Multiplayer and GCN Link** (EON-7): no case.

## For the merge

Changelog line (New games):

- **James Bond 007: Everything or Nothing** (USA and Europe, Japan): in a mission, the HUD moves to the top of the second screen, over the mission's objectives from START's menu, kept up to date as you play; the logo outside missions. Driving sections are expected to work the same but haven't been tested yet.

Wiki section (`wiki/Supported-games.md`):

> ### James Bond 007: Everything or Nothing
>
> In a mission, the HUD (health, timer, meters, gun and ammunition) leaves the game screen for the top of the second screen, and the mission's objectives, as START's menu shows them, are always below it, ticked as you complete them. During a radio conversation the objectives stay; paused, both stay as they were. Outside missions (menus, mission cards, films, Mission Failed), the game's logo.
>
> Known limitations: driving sections are untested; a long list of objectives hasn't been seen yet.
