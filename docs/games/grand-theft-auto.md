# Grand Theft Auto Advance

| | |
|---|---|
| Releases | `BGTE` USA · `BGTP` Europe (English, French, German, Spanish, Italian) |
| Dumps | `BGTE` cartridge `1fa131e8` (tested) · `BGTP` cartridge `4189e07f` (tested) |
| Profile | `src/profiles.c`: the `BGTE` entry (`gta_virt`, `gta_compose`); `BGTP` is a variant of it (`gta_eur`: its logo after the language screen), the same code |
| Tests | `tests/regress/grand-theft-auto.json` (`tools/regress.py grand-theft-auto`) |
| Toggle | `none`: one picture, the HUD (GEN-14) |
| Status | supported (new; the first mission, on foot, in a car, its messages, the pause menu and Wasted checked) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list grand-theft-auto`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

No-Intro names the game "Grand Theft Auto" (USA, Europe). It had no Japanese release: **Advance GTA (`AG7J`) is another game**, MTO's racing game of the GT Advance series, and isn't handled here.

## Why these screens

Asked what the game would have put on a second GBA screen: Grand Theft Auto Advance is played in the city from above, with its HUD drawn over the streets: the round **minimap** at the top left (the streets around you, the arrow that is you, the dots of the mission's targets) and, at the top right, the **cluster**: the mission's timer or, in a car, the speed, the money, the armor and health, the wanted stars and the weapon box. Those are what the player glances at while driving; on a second screen they stop covering the street ahead. The game has no map or status screen of its own to open (its pause menu is a list: Options, Brief, Stats, Camera), so the HUD itself is what moves.

- **The HUD moves over, the minimap twice as big (Philosophy 1 and 2; the 2x an exception, 6).** The owner asked for the minimap at twice its size at the top left, and the rest of the top right at the bottom right (Dec 2, 2026). The minimap is a map, read at a glance, with room to grow on a screen of its own, as Car Battler Joe's radar, Final Fantasy VI Advance's minimap and Mario Kart's course map are. Its arrow is "a map's own marker of where you are", and stays.
- **The cluster moved to the bottom right (Philosophy 4: a block of the game's own HUD moved into a free spot)**, at its own size, so it sits clear of the bigger map.
- **What you react to stays on the game screen (Philosophy 2).** The game's messages (a mission's instructions, a character's lines with their portrait) are on the same layer as the HUD, but they stay where the action is: nothing is split across the screens or shown on both.
- **The area's name goes to the second screen's top right** (the owner's request, Dec 3, 2026). The name of the district you've just entered ("PORTLAND BEACH") is a status line, like the money, not something to react to; on the second screen it sits in the free corner beside the bigger minimap, at its own size (Philosophy 4: a piece of the game's own HUD moved into a free spot).
- **Behind the HUD, the pause menu's city, dimmed (Philosophy 4: the game's own picture).** On plain black the HUD's black parts (the empty wanted stars, the minimap's streets and outline) disappeared. The owner asked (Dec 3, 2026) for the blue-and-black city the game draws behind its pause menu, at half brightness: a picture of the game's own, still, and dark enough to read the HUD over. It's taken on the hidden copy (START, Stats: the art drawn alone before the figures scroll in), once. No logo under it.
- **Anywhere the HUD isn't drawn, the logo (Philosophy 2: "when there's nothing useful, say so plainly").** The owner asked for logo-only there.

## Rules

**GTA-1. Logo.** The logo is the title's lettering, GRAND THEFT AUTO with "Advance" in green script (the title screen's BG1, rows up to 120), without the street behind it, the Rockstar and Digital Eclipse badges in the corners and PRESS START. USA: taken 800 frames after power-on. Europe: after its language screen (A at frame 300, English), 800 frames later.

**GTA-2. Everywhere but the city: the logo.** From power-on through the Rockstar logo, the copyright screen, the title, the main menu, the save slots and naming, a mission's title card ("Jump Start"), its conversations (the two portraits over the drawing), the pause menu and its pages, and the Wasted and Busted cards, the second screen shows the logo, on dark grey. Within a third of a second of the HUD going (the HUD split's 20 frames), the logo is back; coming back to the city, the logo stays until the HUD is drawn again (at most a second).

**GTA-3. The city: the minimap twice as big, at the top left.** While the game draws its HUD (on foot or in a car, a mission's message up or not), the minimap leaves the game screen and is on the second screen at twice its size, its top left where the game has it (8 pixels in), with the arrow that is you and the dots of the mission's targets on it as the game draws them. Over the city of GTA-9, with no logo. *An exception (Philosophy, 6): the minimap drawn twice as big.*

**GTA-4. The city: the cluster at the bottom right.** With it, the rest of the top-right HUD (the mission's timer or, in a car, the speed; the money; the armor, when you have some, and the health; the six wanted stars; the weapon box) leaves the game screen and is on the second screen at its own size, its right edge and bottom 8 pixels from the screen's (its right edge where the game has it). It grows to the left as the game's does (the armor before the health).

**GTA-5. Messages stay on the game screen.** The game's messages (a mission's instructions; a character's line with their portrait at the bottom left) stay on the game screen as drawn, never on the second screen: everything on the HUD's layer from row 60 to row 143 stays.

**GTA-6. The game screen.** In the city only the minimap with its markers, the cluster, the weapon box and the area's name leave the game screen; the street, the cars, the people, the blue arrow over a mission's car and messages are as the game draws them. Elsewhere the game screen is untouched.

**GTA-7. The area's name at the top right of the second screen.** The name of the area you enter ("CHINATOWN", "PORTLAND BEACH"), which the game writes at the bottom right (rows 144-151, its right edge at 230), leaves the game screen and is on the second screen at its own size for as long as the game shows it, its right edge with the cluster's (231) and its top 8 pixels down (the minimap's top). *Changed Dec 3, 2026 (the owner's request): it stayed on the game screen before.*

**GTA-8. Faster CPU, a setting (off by default).** The game draws a new picture at most every fourth frame (15 a second) and counts its time in its own frames, but on a GBA its CPU can't keep up: about 12 pictures a second, the game itself (the mission timer, the traffic) running at about four-fifths speed. With Settings > Speed and sound > **Faster CPU** on (for this game: a per-game setting, off unless the player turns it on), GBA DS runs its CPU at one and a half times a GBA's, which brings it to its 15 a second and its clock back to real time; the screen, the sound and the timers keep a GBA's own speed. It takes effect at once. Off: a GBA's own speed, as before. The row is greyed out ("Not available") in games whose profile has no faster CPU. *An exception (Philosophy, 6): a GBA's CPU made faster, the player's choice. Measured: 1.5x reaches 14.9 a second on foot in Chinatown, 2x 15; 2.5x and above freeze the game. The owner's device check, Dec 3, 2026: smooth, the sound keeps up.*

**GTA-9. Behind the HUD: the pause menu's city, at half brightness.** Behind the minimap, the cluster and the area's name, the second screen shows the picture the game draws behind its pause menu (blue buildings on black, without the menu's words), every colour at half its brightness, filling the screen. It's taken from the hidden copy of the game the first time the city's HUD is up (START, down to Stats, A: its art is drawn on its own layer, BG1, before the figures scroll in on BG0), checked as it's taken (mostly blue and black), and kept for the rest of the game: later captures reuse it, the hidden copy doesn't run again. Until it's taken (the first second or so in the city, or while START can't open the menu: a message up), black. *Changed Dec 3, 2026 (the owner's request): black before.*

## Addresses

Both releases (the same layout; checked on each):

- `DISPCNT` is 0x1741 in the city (mode 1, BG0-2 and sprites): checked as mode 1 with BG1 on (mask 0x0207 = 0x0201). The pause menu and the Wasted / Busted cards are mode 1 with BG0 alone (0x0101); the title (0x0B00) and conversations (0x0F00) are mode 0.
- `BG1CNT` is 0x1308 in the city: priority 0, tiles at 0x06008000, map at 0x06009800 (screen 0x13); checked as its screen and tile bases (mask 0x1F0C).
- The minimap is BG1's 6 x 6 tile block at rows 1-6, columns 1-6 (pixels 8-55), always the same tiles, drawn into: 0x0B0-0x0B5 down column 1, 0x0B6-0x0BB column 2, 0x168-0x17F columns 3-6. `gta_virt` checks its four corners (0x0B0, 0x0B5, 0x17A, 0x17F); blank BG1 is tile 0x0E8. HUD on = all three.
- HUD sprites are priority 0: the minimap's markers 8x8 (tiles 8, 48, 380, 608...) on the map; the weapon box 32x32 (tile 12) at 200, 8. A character's portrait is a 64x64 priority-0 sprite at 1, 101 (stays). World sprites are priority 3, the blue arrow over a mission's car priority 1.
- The pause menu: mode 1, BG0 alone (0x0101), fading in from black (BLDCNT 0x00FF) for about 60 frames, no presses taken till then; its cursor showed as 0x03007D14 (0 Resume game ... 3 Stats) from walking about, but that's a value on the stack: paused from a car with a message up it's elsewhere, so the capture doesn't read it and waits fixed frames between its presses instead (10 after the fade, 12 after each DOWN; rule risk's two "frame waits"). Brief and Stats are mode 0 with BG0-2 (0x2700): the art alone on BG1 over a near-black backdrop colour, the words on BG0, Stats' arrows on BG2.
- The HUD's own figures (the cheat file's "on-screen" values): 0x02025818 the timer, 0x0202581A the wanted level shown, 0x0202581C money, 0x02025828 armor shown, 0x0202582A health shown; the real ones: health 0x02000F22, armor 0x020079A0, wanted 0x02030340. Not read by the profile.

## Not covered yet

- **Driving at speed**: the speed's figures at the timer's place are the same piece (GTA-4); the cases have a car standing still ("0 MPH") with a message up. A moving car hasn't been reached (the first mission's pursuer keeps pulling Mike out).
- **Later missions, side missions (vigilante and the rest), Busted, a mission passed, saving at a safehouse and the credits**: not reached. A side mission's extra counter in the top right would move with the cluster; one elsewhere on BG1 below row 60 would stay on the game screen.
- **The city behind the HUD while START can't open the pause menu** (a message up, a scene): until it's been taken once, black behind the HUD.
- **A message long enough to reach above row 60, or down to row 144** would have its top lines on the second screen with the cluster, or its last line at the top right where the area's names go; none seen (messages seen: rows 112-143, at most four lines).

## For the merge

Changelog line (New games):

- **Grand Theft Auto Advance** (USA and Europe): in the city, the round minimap moves to the second screen at twice its size, at the top left, and the timer or speed, money, armor, health, wanted stars and weapon move to its bottom right; the name of the area you're in shows at the top right, all over the city picture from the pause menu, dimmed; the game's messages stay on the game screen. Everywhere else (the title, conversations, the pause menu, Wasted) the logo. Not yet tried: later missions, side missions, Busted and saving.

Wiki (`wiki/Supported-games.md`), table row:

| Grand Theft Auto Advance | `BGTE` `BGTP` (no Japanese release) | in the city: the minimap twice as big, the money, health, armor, wanted stars, weapon, the timer or speed and the area's name | |

Section:

## Grand Theft Auto Advance

The USA and European releases.

- **In the city**, on foot or in a car, the HUD moves to the second screen: the round minimap at twice its size at the top left, with the arrow that is you and the mission's targets (one of the exceptions on the [Philosophy](https://github.com/kyannon/gba-ds/wiki/Philosophy) page), and the rest of the HUD at the bottom right at its own size: the mission's timer or the car's speed, the money, armor and health, the wanted stars and the weapon. The street on the game screen is clear of them.
- The name of the area you've just entered shows at the second screen's top right.
- Behind the HUD on the second screen, the city the game draws behind its pause menu, at half brightness.
- The game's messages and the characters' portraits stay on the game screen.
- Everywhere else (the title, its menus, a mission's conversations, the pause menu, Wasted) the second screen shows the logo: the title's lettering.
- Known: later missions, side missions, Busted, saving and the credits haven't been tried yet.

(The Philosophy page's list of exceptions has the minimap already: added on the branch.)
