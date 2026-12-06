# Mario Golf: Advance Tour (Mario Golf: GBA Tour in Japan)

| | |
|---|---|
| Releases | `BMGE` USA · `BMGU` Australia · `BMGP` Europe · `BMGF` France · `BMGD` Germany · `BMGI` Italy · `BMGS` Spain · `BMGJ` Japan |
| Dumps | `BMGE` cartridge `d56c2e54` (tested), Virtual Console `204b4eb7` · `BMGU` cartridge `d6ad422f` (tested) · `BMGP` cartridge `b483127c` (tested), Virtual Console `41a4729f` · `BMGF` cartridge `bd5be463` (tested) · `BMGD` cartridge `3e19e279` (tested) · `BMGI` cartridge `05b0454a` (tested) · `BMGS` cartridge `c35dd9f8` (tested) · `BMGJ` cartridge `a8342a16` (tested), Virtual Console `78c8140f` |
| Profile | `src/profiles.c`: the `BMGE` entry (logo-only, with a HUD split), which also handles `BMGP` and `BMGU`; `BMGF`, `BMGD`, `BMGI` and `BMGS` are variants of it with nothing changed, `BMGJ` one with its own title (`mga_jpn`) |
| Tests | `tests/regress/mario-golf-advance.json` (`tools/regress.py mario-golf-advance`) |
| Toggle | `none`: one picture, the HUD (GEN-14) |
| Status | in testing (on the branch `game/mario-golf-advance`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list mario-golf-advance`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## What the second screen is for

The owner's request: on the course, most of the HUD goes to the second screen. What stays on the game screen is what points at the course (the distance and height at the landing spot, the dashed line of the aim and the arrow that marks the spot while you swing) and the messages in the middle of the screen that answer what you've done ("Nice shot!", "Fairway", "Best Drive"). The swing meter along the bottom stays too: you time your presses against it, and principle 2 keeps what you act on, and its button prompts, on the game screen (the owner was told so in the plan, Dec 4, 2026).

## Rules

**MGA-1. Logo.** The second screen's logo is the title's lettering: "Mario Golf Advance Tour" with the golfer's silhouette and the ™ (Japan's "Mario Golf GBA Tour" with its ®), without the characters, the sky or the copyright line. The title paints it into its whole picture, the sky laid over it with a hole where the lettering is, so it's cut out by a mask of that hole (as Mario Power Tennis's).

**MGA-2. The HUD on the second screen.** On the course, whenever the game draws its HUD (aiming from above, swinging from behind the golfer, the ball in flight, on and around the green), these pieces of it are on the second screen and not on the game screen, as the game draws them, live:
- the course's emblem with the hole's number, and PAR and PIN (the distance to the pin), from the top left;
- the wind's arrow and speed, and the golfer's head with the strokes so far, from the top right;
- the club, the ball's lie and the kind of shot (Normal, Approach...), from the bottom left;
- where the ball will be struck, on its tee or lie, and the ± percentage, from the bottom right.

The golfer's head and the strokes beside it stay steady on the second screen: the game blinks the number every few frames, and GBA DS keeps what it last drew there for half a second between blinks (the owner's report from the device, Dec 5, 2026), so a new count shows at once and an old one is gone within half a second.

It comes on with the PAR / PIN panel (once the hole's fly-over is over), and stays through the game's changes of view and the black frames between them (a third of a second).

**MGA-3. Where they go.** On the second screen, the four corners' pieces make one band along the top: PAR / PIN at the top left with the club beside it, the wind at the top right with where the ball is struck beside it, each at its own size and as the game draws it (principle 4: a block of the game's own HUD moved to a free spot). Behind them, the course as the shot started (MGA-7); until there is one (a state loaded in the middle of a shot), the game's logo below them at full strength on black (GEN-1).

**MGA-4. What stays on the game screen.** Nothing that points at the course moves: the landing spot's arrow with its distance and height, the dashed line of the aim, the arrow marking the spot while you swing, the flag. The messages in the middle of the screen ("Fairway", "Rough", "Bunker", "Nice shot!") stay where they are, as do the golfer, the ball and the close-up of the cup as a putt reaches it. The swing strip along the bottom stays whole: the power meter with its marks, its A / B prompts and AUTO, the club's carry with its L / R, and the distance the ball has flown, which the game draws there.

**MGA-5. The logo everywhere else.** Outside the course's HUD the second screen shows the logo (idle): the title and the main menu, Quickgame's choices (Select course included: its course's emblem sits near where PAR / PIN does, and isn't taken for the course's HUD: the owner's report from the device, Dec 5, 2026), Records, Options and the Glossary, the story's clubs (walking, talking, its START menu), the hole's fly-over ("Hole 1", Par and Yardage), the pause menu in a round (a full-screen menu over the course), and wherever the HUD goes for more than a third of a second.

**MGA-6. Releases.** All eight releases behave alike: the HUD has the same pieces, places and sprites in each (its words in their language), so the profile reads nothing from their memory. Every release but Japan's has the USA's title; Japan's has its own lettering, so its own mask.

**MGA-7. The course behind the HUD** (an exception). Behind the band, the second screen shows a still of the course as each shot starts: the moment you get control to aim (from above, or on the green), its picture alone, without the golfer, the ball, the aim's line or any of the HUD, dimmed, filling the screen (the flag too). It's taken from above or on the green, once the camera has finished panning to the aim (the picture has held still for 4 frames); turning to behind the golfer before the swing doesn't take another. A new one is taken at the start of every shot, and it stays through the swing, the flight and the landing. A state loaded in the middle of a shot (or behind the golfer) has none until the next shot starts: the logo is there instead (MGA-3). The owner's request (Dec 5, 2026); principle 2 keeps the same thing off both screens, and this puts the course on both, the live one on the game screen and a dimmed still on the second.

## Exceptions

- MGA-7: the course is on both screens, live on the game screen and as a dimmed still of the shot's start behind the HUD on the second (principle 2; the owner's request, Dec 5, 2026). In the Philosophy page's list.

The HUD's pieces are moved within the second screen as blocks of the game's own HUD (principle 4), and the swing meter, which you act on, stays on the game screen (principle 2).

## Addresses

The profile reads one byte of memory, the shot's phase; otherwise only the display's registers and the sprites.

| What | Where |
|---|---|
| The shot's phase | `0x02030844` (byte, the same in all eight releases, checked through a shot in USA, Japan and Germany): 2 aiming (you have control: from above, behind the golfer before the swing, on the green), 0 the swing and the landing (and the hole's fly-over), 1 the ball in flight, 6 a moment between the landing and the next shot. MGA-7's still is taken as it becomes 2 with the display in mode 2 or 0 (from above, the green), once the picture holds still |
| The course's views | from above: mode 2 (DISPCNT `0x1F42`, the course on BG2 and BG3, turned with the aim); behind the golfer: mode 1 (`0x1741`); the green: mode 0 (`0x1F40`, also the hole's fly-over); the pause menu `0x1740`; a view change goes black for a few frames (`0x0141`, no sprites) |
| The HUD | sprites, all of it, at the same places, sizes and priorities in every view and release; their tiles are handed out afresh (after the pause menu they're others), so the profile goes by place, priority and size: PAR / PIN 32x32 at 4, 36 (priority 1); the emblem four 8x32 at x 0-24, y round -12 (priority 1); the wind 32x32 at 200, -4 (priority 0), its speed 32x8 at 204, 24, the golfer's head 16x16 at 208, 34 and the strokes 16x8 at 224, 42 (priority 1); the club 32x32 at 0, 100 and 2, 116, the lie 32x32 at 4, 128, the shot 32x16 at 4, 144 (priority 0); the ball 32x32 at 200, 116 with where it's struck 8x8 at 212, 124 (priority 0), the ± 32x8 at 198, 148 (priority 1) |
| What stays | the landing spot's distance and height (32x16, priority 1, anywhere: a size none of the corners' priority-1 pieces has; the distance flown is the same sprite at 104, 136); the aim's line and arrow (priority 2); the meter (palette 9 and its marks, rows 141-159); the carry and L / R (round 20-70, 134); the messages (palette 10, 64x32 round y 40, with the lie's picture under them, priority 2) |

## Not covered yet

Holing out and what comes between holes (the scorecard), the end of a round and its results, Match play, Doubles, Speed Golf, Club Slots, Training, the story's tournaments, multiplayer, Power Shots and the credits: no states of them yet. Japan's, Europe's and the other releases' states are the first hole's fly-over and aim only.

## For the merge

**Changelog line** (New games):

- **Mario Golf: Advance Tour** (all eight releases: USA, Australia, Europe, France, Germany, Italy, Spain and Japan's Mario Golf: GBA Tour): on the course, the HUD moves to the second screen: the hole, par and distance to the pin, the wind and your strokes, the club, lie and shot, and where the ball is struck, along the top, over a dimmed picture of the course taken as each shot starts. The landing spot's arrow and distances, the aim's line, the messages such as "Fairway" and the swing meter stay on the game screen. Everywhere else (the menus, the story's clubs, the hole's fly-over, the pause menu) the logo. Not yet tried: what comes between holes, the end of a round, and the other play modes.

**Wiki** (`wiki/Supported-games.md`):

Table row: `| Mario Golf: Advance Tour (Mario Golf: GBA Tour in Japan) | \`BMGE\` \`BMGU\` \`BMGP\` \`BMGF\` \`BMGD\` \`BMGI\` \`BMGS\` \`BMGJ\` | on the course: the HUD (the hole, par and pin, wind, strokes, club, lie and shot) | |`

Section:

> ## Mario Golf: Advance Tour
>
> All eight releases: USA, Australia, Europe, France, Germany, Italy, Spain, and Japan's Mario Golf: GBA Tour.
>
> - **On the course** (aiming, swinging, the ball in flight, the green), most of the HUD moves to the second screen, in a band along the top: the hole's emblem with PAR and PIN, the club, the ball's lie and the kind of shot, where the ball will be struck, and the wind with your strokes so far. Behind it is a dimmed picture of the course, taken as each shot starts, without the golfer or the flag.
> - Everything that points at the course stays on the game screen: the arrow at the landing spot with its distance and height, the aim's dashed line, and the arrow that marks the spot as you swing. So do the messages in the middle of the screen ("Fairway", "Nice shot!") and the swing meter along the bottom, which you time your presses against, with the club's carry and the distance flown that the game draws on it.
> - Everywhere else (the title, the menus, the story's clubs, the hole's fly-over, the pause menu) the second screen shows the logo.
> - Known: what comes between holes, the end of a round, Match play, Doubles, Speed Golf, Club Slots, Training and the story's tournaments haven't been tried yet.
