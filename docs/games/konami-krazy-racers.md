# Konami Krazy Racers

| | |
|---|---|
| Releases | `AKWE` USA · `AKWP` Europe · `AKWJ` Japan (Konami Wai Wai Racing Advance) |
| Dumps | `AKWE` cartridge `c80d4f5c` (tested), Virtual Console `95ccc956` · `AKWP` cartridge `cfec0650` (tested), Virtual Console `922d805a` · `AKWJ` cartridge `aa039a8a` (tested), Virtual Console `f424858f` |
| Profile | `src/profiles.c`: the `AKWE` entry (with `AKWP`; `AKWJ` a variant) |
| Tests | `tests/regress/konami-krazy-racers.json` (`tools/regress.py konami-krazy-racers`) |
| Toggle | none |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list konami-krazy-racers`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 to GEN-6).

The second screen follows [Mario Kart: Super Circuit](mario-kart-super-circuit.md): the race's HUD moves there over a dimmed picture of the course's own sky and scenery, the course map twice as big, and what you glance at while you drive (the item box with its POWER gauge, your place, the speedometer, the turn signs and the game's messages) stays on the game screen.

## Rules

**KKR-1. Logo.** The logo is the title screen's lettering on BG0, taken after skipping the intro with START: KONAMI KRAZY RACERS (USA, Europe, with the floating TM to its right removed) and Konami Wai Wai Racing Advance on its silver plaque (Japan), above the copyright line.

**KKR-2. HUD moved, not copied.** From the first frame the game draws its race HUD, as the course fly-over begins, through the fly-over, the countdown, the race, the finish and the results tables, each frame is drawn twice: the game screen without the HUD pieces that leave it, and the second screen with only those, so nothing behind them is lost (through the fly-over the second screen stays black and they fade in with the scenery, KKR-4). The HUD is the game's top layer (BG0), the top-four faces with the frame round yours, and the racers' dots on the map. The karts, the countdown's Moai heads, GO!, the item in the item box and the pause menu stay on the game screen.

**KKR-3. Racing: game screen.** While racing (Krazy GP and Free Run), the game screen keeps the item box with its item and POWER gauge in the top-left corner, where the game draws them, and the speedometer in the bottom-right corner, moved down so it is as far from the bottom edge (4 pixels) as the item box is from the top edge; the turn signs over the top of the track, and the game's messages in the middle of the screen (the lap time as you cross the line, FINAL LAP!), where the game draws them; and your place (`1st`–`8th`) in the bottom-left corner, 8 pixels in from the left edge (level with the item box) and 4 pixels up from the bottom edge, level with the speedometer's bottom edge (it still pops bigger for a moment as it changes, growing up and to the right from the corner).

**KKR-4. Racing: second screen.** The second screen has the coins, LAP and the race time along the top, the top-four faces down the left, and the course map with every racer's dot twice as big (1.5x on the three tallest maps, Sky Bridge 1 and Cyber Field 1 and 2, which wouldn't fit) right of them. Behind them is the course's own sky and scenery, without the track, taken as the fly-over's camera settles behind your kart on the grid, whichever way the fly-over was reached (the cup's first or next race, a RETRY, a new Free Run race on any course; a state of another course loaded over a race takes its own once its camera has settled): smoothed to fill the screen and dimmed, as Mario Kart's is (the owner's choice, Dec 8, 2026). The HUD leaves the game screen at the fly-over's first frame; the second screen stays black through the fly-over, and the HUD fades in together with the scenery as the camera settles, never on a dark screen (the owner's choice, Dec 9, 2026).

**KKR-5. Pause.** The pause menu (CONTINUE / QUIT) stays on the game screen; the second screen keeps the race HUD.

**KKR-6. Menus.** Everywhere outside a race the second screen shows the idle logo: the intro, title, name entry, the Home Page and Race Menu, character, cup and course select, the replay after the POINT table, and after quitting a race.

**KKR-7. One screen.** With `layout = single` the HUD stays where the game draws it.

**KKR-8. Finish and results.** As you cross the line the HUD stays on the second screen while the camera swings round your kart (the lap time stays on the game screen, KKR-3); then the TIME and POINT tables, with the racers' faces, are on the second screen as the game draws them, over the course's picture, and the game screen shows your kart without them.

**KKR-9. Time Attack and Mini Battle.** Time Attack and Mini Battle draw their own HUDs (Time Attack's time, lap times and LAP; Mini Battle's timer, bombs and arena map): those stay on the game screen where the game draws them, with the idle logo on the second screen.

**KKR-10. Rewind.** Rewinding inside a race keeps the scenery behind the HUD as it was taken: it isn't taken again from the rewound moment, so it doesn't change as the camera goes back. Rewinding to before the race (its fly-over, countdown or a menu) lets it go with the HUD, and the next start takes it afresh and fades it in as usual (the owner's report, Dec 9, 2026: rewinding took it again).

## How it's told apart

All three releases race in display mode 1 (`DISPCNT & 7 == 1`) with the HUD on BG0 at `BG0CNT = 0x0F00` (map block 15, `BG0VOFS` 4), BG1 the sky and BG3 the scenery along the horizon above row 40 on every course, and BG2 the affine track from there (the backdrop is BG1 and BG3's rows 0-39); the menus use mode 0. The same registers hold through the course fly-over, the finish, the tables and the replay after them, so RAM and BG0's map tell those apart:

- the fly-over: it has the race's registers and the whole HUD from its first frame, so the HUD leaves the game screen from then; the camera's swing counter `0x0201BF26` (Japan `0x0201BF22`) runs from -27 up to 0 as the camera settles behind the player, and the backdrop is taken, and the HUD fades in with it, when it reaches 0 (it moves again as the finish's camera swings round, which doesn't matter: `stay` keeps the HUD on through that);
- Krazy GP and Free Run: BG0's LAP label at the top right (map cell row 4, column 22: `0xD071`); Time Attack and Mini Battle have none there;
- racing, not the tables: that LAP label and POWER's (row 3, column 6: `0xD074`);
- the replay after the POINT table: neither, and the tables' heading tile (tile `0x95`, `0x060012A0`) back to plain chequers: the logo till the next fly-over (`offAfter`, released as the screen goes to mode 0 between courses).

The course map is a fixed 8x10-tile block of BG0 (map cells 22–29 x 5–14: screen 176–239 x 36–115, tiles `0x90`–`0xDF` in palette 12), a 64x80 picture the game copies in for each course; its lit part is 44–63 pixels wide and 50–77 tall over the 16 courses (the pictures are raw in the ROM from `0x25F210`, 2560 bytes apart, then Mini Battle's 4 arenas). The speedometer is right under it (rows 15–17), LAP and the time over it (rows 0–4).

The moved HUD sprites are priority 0:
- top-four faces: tiles 416–447 at `x = 8, y = 48..132` (the tables' left column: `x = 16, y = 28..124`); the frame round your face, on whichever row you're on in the list or the tables: tiles 448–451, palette 2, at `x = 12..28`;
- the racers' dots on the map: tiles 993 (you, palette 2) and 995 (rivals);
- the tables' right column: tiles 992–1023 at `x = 136`.

Your place (`1st`–`8th`, tiles 996–1023, 32x32 at `x = 40, y = 112`, its lettering the top 19 rows: x 40–70, y 112–130) goes to the corner: when it changes, the game scales it up and back over about 18 frames (affine, double size, its corner at x 26–40, y 80–94 as it grows to twice the size), so its pixels reach x 40–101, y 80–130, and the sprite rule takes any such corner (x 24–44, y 76–116). Its move is anchored by the lettering's left and bottom edges (so a pop grows up and right from the corner, as the game's does) and its box is x 38–104, y 78–131, which meets the game's messages (the lap time at x 72–159, y 44–51; FINAL LAP! at x 80–157, y 69–89) only where the pop has no pixels (above row 96 it never reaches x 72); the messages' box is listed first so it owns that overlap.

The item inside the item box (tile 448, 32x32, palette 13, at `x = 8, y = 4`) goes with the HUD and back with the item box, over the box's black inside (BG0), which would cover it if it stayed a sprite on the game screen. The countdown's Moai heads (tiles 884–932), GO!, the pause menu (tile 932 64x32 and its cursor 964, palette 7) and the karts are left out of `hud.objs`, so they stay on the game screen.

## Not covered yet

- Link play (VS) wasn't tried: it needs a link cable.
- Only Krazy Cup was open on the first test saves: its four courses were raced (Ganbare Dochu and Sky Bridge in all three releases' Krazy GP and Free Run). The other twelve were tried from their start (Free Run, USA; Power Stadium in Europe's Krazy GP too) with a save that opens every cup. The finish and tables were reached by setting your lap counter on the grid, not by racing three laps.
- After a cup's last course (the cup's ranking, any podium or ending) hasn't been reached.
- A state saved while the game's pause menu is up comes back with the pause menu on the game screen and the HUD on the second screen alone, over the course's scenery, which fades in with it as at a race's start; CONTINUE goes on from there. Tried by hand with a state (Dec 10, 2026); no case of its own.
- Known issue: a state loaded during the TIME and POINT tables shows them on the game screen, with the logo below. A state loaded as the finish's camera swings round your kart has the second screen black, the HUD with it, until the tables (the scenery waits for the fly-over's swing counter to reach 0, KKR-4, which the finish's swing doesn't do; the game has no other word that tells the two apart on every course and route); in a race played through, it was taken on the grid.

## Exceptions

- KKR-4's course map drawn twice as big (1.5x on the tallest maps), as Mario Kart: Super Circuit's is: a GBA pixel per 2x2 of the second screen's GBA screen, so still the game's own picture at its own resolution.

## For the merge

Changelog (Added): Konami Krazy Racers (USA, Europe) and Konami Wai Wai Racing Advance (Japan): the race's HUD off the game screen from the course fly-over on and on the second screen, over the course's own sky and scenery, the course map twice as big, the TIME and POINT tables after the finish; the item box, your place (in the bottom left corner), the speedometer and the game's messages stay on the game screen.

docs/games/README.md, the table (after Tony Hawk's Pro Skater 2):
`| [Konami Krazy Racers (Konami Wai Wai Racing Advance in Japan)](konami-krazy-racers.md) | KKR | \`AKWE\` + 2 |`

wiki/Supported-games.md, the table:
`| Konami Krazy Racers (Konami Wai Wai Racing Advance in Japan) | \`AKWE\` \`AKWP\` \`AKWJ\` | the race's HUD, with the course map twice as big | |`

wiki/Supported-games.md, its section:

> ## Konami Krazy Racers
>
> The USA and European releases, and Japan's Konami Wai Wai Racing Advance.
>
> The race's HUD is moved off the game screen rather than copied, so nothing behind it is lost.
>
> - **While racing** (Krazy GP and Free Run), from the course fly-over on: the game screen keeps the item box with its POWER gauge, the speedometer, the turn signs, the game's messages and your place (in the bottom left corner); the second screen shows the coins, lap and time along the top, the top-four faces down the left and the course map twice as big, over a dimmed picture of the course's sky and scenery (black through the fly-over, then the scenery and the HUD fade in together).
> - **After the finish:** the TIME and POINT tables are on the second screen, your kart on the game screen.
> - **Paused:** the pause menu stays on the game screen while the second screen keeps the HUD.
> - **Everywhere else** (the title and menus, Time Attack and Mini Battle) the second screen shows the logo.
> - Link play (VS) hasn't been tried.
