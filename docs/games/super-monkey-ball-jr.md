# Super Monkey Ball Jr.

| | |
|---|---|
| Releases | `ALUE` USA · `ALUP` Europe |
| Dumps | `ALUE` cartridge `0a8031f0` (tested) · `ALUP` cartridge `d75da09d` (tested) |
| Profile | `src/profiles.c`: the `ALUE` entry (smbj_compose, smbj_virt); variant `ALUP` (smbj_eur: its mode's address, the language screen first) |
| Tests | `tests/regress/super-monkey-ball-jr.json` (`tools/regress.py super-monkey-ball-jr`) |
| Toggle | `none`: one picture, nothing to turn (GEN-14) |
| Status | on its branch (`game/super-monkey-ball-jr`), first side build Dec 18, 2026; the HUD on the second screen over the dimmed preview, the owner's wish of Dec 19 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list super-monkey-ball-jr`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why this screen

Before each floor the game shows it whole, turning, with FLOOR n under it, then the player is on the floor with no map. The owner's wish: that preview on the second screen through the floor, ideally the whole turning view played over and over, otherwise its first picture once the screen wipe that brings it in is over.

- **The first picture (Philosophy, 1 to 4).** The game's own preview, taken from the hidden copy, at the game's size: a map of the floor the player is on, which the game itself shows only before it.
- **The turning view, played over and over, isn't done (Philosophy, 2 and 3).** A picture moving beside the game all through the floor is one to look at twice, and keeping its few hundred frames (or a copy drawing it all the time) is a cost the device would carry through every floor. It would be an exception; it's left for the owner to decide.
- **The HUD over the dimmed preview (an exception, the owner's wish of Dec 19).** In play the top HUD (the score, the lives, the timer, the bananas) moves to the second screen, where the game puts it, over the preview dimmed to half strength, as the racing games' HUDs over their dimmed scenery: the game screen keeps the floor and the ball whole, and the second screen's picture stays quiet enough not to pull the eye. The words over the floor (READY, GO!, GOAL!, FALL OUT, the floor's scores) and FLOOR n at the bottom stay on the game screen.

## Rules

**SMBJ-1. The floor's preview.** When a floor's preview comes in (before the floor, in Main Game and Practice: the floor turning, FLOOR n under it), the second screen shows its first whole picture, as the game draws it but at half strength (the owner, Dec 19: dimmed by 50%): the frame the screen wipe that brings it in is over (no black left at its edges, or what's left not shrinking any more: Floor 6's rocks are black at the edges). It's taken once for each preview and held while the floor turns (the owner's bug report, Dec 19: Floor 6's was taken again about once a second). It's taken on the hidden copy from the moment the wipe starts. If that take misses the wipe (the device's hidden copy is slower), the preview is taken again while it's still up, as it is then; a new floor always brings its own preview, never the last floor's (the owner's bug report, Dec 19: Floor 3 kept Floor 2's).

**SMBJ-2. Kept through the floor.** The preview stays through the floor: the Ready, play, the pause, a fall, the goal, until the next floor's preview or the menus.

**SMBJ-3. Logo on the menus.** On the title and the menus (Select Mode, the difficulty, Character Select), the second screen shows the logo, idle, and the last preview is forgotten. So does a mode's ending screen (Beginner's Congratulations, after its last floor: the owner's bug report, Dec 19). A moment that reads as a menu in the middle of a floor (seen after rewinding) doesn't drop the preview: the menus are taken as such only when two checks half a second apart agree.

**SMBJ-4. Logo.** The logo is the title's SUPER MONKEY BALL JR., its balls (sprites), above Press START (1150 frames from power-on; Europe after its language screen, A taking English).

**SMBJ-5. Europe.** Europe's release follows SMBJ-1 to SMBJ-4 the same way, its mode at another address.

**SMBJ-6. Game screen untouched.** Nothing leaves the game screen but the top HUD and FLOOR n in play (SMBJ-7, SMBJ-8).

**SMBJ-7. The HUD (exception).** While the game draws its top HUD (from the Ready to the goal or a fall: the SCORE label in its place at the top left, on every floor, Bonus floors too), the HUD's pieces along the top (the score, the monkeys' heads for the lives, the timer in its circle, BANANA(S) with its count and the fuse running to it) leave the game screen and are drawn on the second screen where the game puts them, over the dimmed preview (SMBJ-1, SMBJ-2). Everything else stays on the game screen: READY, GO!, GOAL! and FALL OUT, the goal's CLEAR SCORE, TIME BONUS and FLOOR SCORE lines, the ball, and on a Bonus floor BANANA(S) LEFT (FLOOR n at the bottom left: SMBJ-8). With no preview yet (a state loaded during a floor), the HUD alone, on black.

**SMBJ-8. FLOOR n off the game screen.** In play, the game's small FLOOR n marker at the bottom left (its icon and number) is left off the game screen (on a Bonus floor, BONUS FLOOR at the bottom right too: SMBJ-9), and isn't drawn on the second either: the preview there has the floor's number in large letters (the owner, Dec 19).

**SMBJ-9. Bonus floors.** A Bonus floor's preview is taken without its big BONUS at the top (the game's FLOOR n under the floor stays in it), and in play the HUD's BONUS FLOOR leaves the game screen's bottom right and is drawn on the second screen centred just above the preview's FLOOR n (the owner, Dec 19). BANANA(S) LEFT stays on the game screen.

## Facts about the game

- The game's mode, a byte at `0x03001117` (Europe `0x03001147`): 0 on the title and the menus, 7 from the preview's wipe on and again for the Ready's turn round the floor, 5 to 9 in play (the floor, the goal). The preview is told from the Ready (mode 7 too) by the HUD: the Ready draws it (the SCORE label), the preview doesn't. (`0x02011FCD` looked like a preview flag, 4 in Floors 1 and 2's previews, but it's 2 in Floor 3's and its Ready: the owner's report, Dec 19.) Practice's Stage Select is mode 7 without the HUD too, its floor turning: taken as a preview. The preview's wipe takes 33 frames, its wavy black edges reaching the screen's left and right edges last; START in the preview fades the screen out (the mode still 7), where nothing is taken.
- The screen is a bitmap (DISPCNT mode 4) in the preview and in play alike. DISPCNT's bit 5 (OBJ in H-blank) is on in the menus (Character Select `0x1464`) and the ending's Congratulations (`0x1474`, its mode still 9, as a goal), off in the previews, play and the goals (`0x1444`, `0x1454`).
- No byte was found that holds the floor's number through a fall (`0x0201B92E` and `0x02002C43` change in a fall), so a new preview is known by the preview starting, not by its number.
- The game's own skip-stage code (`0x03001C54` set to 1, from the cheats file) ends a floor at its goal: the fixtures' `us-goal-2.ss` (Floor 2's goal) was made with it.
- The HUD is sprites of priority 0 with tiles 512 to 799, their top-left corners in rows -41 to 27 (the score and SCORE label, the heads, the timer and TIME, BANANA(S) and the fuse); the SCORE label is palette 2, 32x8, at 7, 6, its tile 648 on the floors tried and 617 on Floor 5 (Bonus): the tiles move between floors, so the HUD's pieces are found by palette, place and priority, tiles 512 to 799. A Bonus floor adds BANANA(S) LEFT (palette 1, row 132) and BONUS FLOOR (row 145, from x 161); its preview's BONUS is palette 9 sprites at row 4, FLOOR n palette 9 at row 122. READY is palette 9 at row 60, the goal's lines rows 43 to 70, GOAL! row 96, FLOOR n rows 140 to 145 (its icon tile 632, palette 8, at 2, 140; the number from 23 to 68), the ball's shadow tile 992 or more.
- START in the preview skips it to the Ready; A at the goal skips its replay to the next floor's preview.

## Known issues

- A state loaded during a floor (or in the preview after its wipe) shows the logo until the next floor's preview: the preview is only taken as it comes in.
- The minigames, results, game over and the credits haven't been tried: what they show depends on the game's mode there (the menus between them show the logo).

## Not covered yet

- The minigames (Monkey Bowling, Fight, Golf...), Multiplayer, the results, game over and the credits.
- The whole turning view played over and over (the owner's first wish): an exception for the owner to decide.

## For the merge

Changelog line (New games):

- Super Monkey Ball Jr.: each floor's preview (its first whole picture, dimmed), kept on the second screen through the floor, with the top HUD (score, lives, timer, bananas) over it in play.

Philosophy page, its list of exceptions:

  - Super Monkey Ball Jr.'s top HUD (score, lives, timer, bananas) on the second screen in play, over the floor's own preview, dimmed;

Wiki section (Supported games):

### Super Monkey Ball Jr.

Before each floor the game shows it turning; the second screen keeps that preview's first picture up through the floor, dimmed, so you can see the whole floor while you play it, and in play the score, lives, timer and bananas move there from the top of the game screen (READY, GOAL!, FALL OUT and the floor number stay on the game screen). On the title and the menus it shows the logo. USA and Europe.
