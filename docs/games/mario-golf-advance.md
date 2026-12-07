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
- the club, the ball's lie and the kind of shot (Normal, Approach...), from the bottom left, with the number above them that B's change of shot shows (Power's shots left: the owner's report from the device, Dec 7, 2026);
- where the ball will be struck, on its tee or lie, and the ± percentage, from the bottom right; held B (Impact Marker Mode) makes the ball bigger and moves it up and left, and it stays on the second screen, bigger, in its corner (the owner's report from the device, Dec 7, 2026).

The golfer's head and the strokes beside it stay steady on the second screen: the game blinks the number every few frames, and GBA DS keeps what it last drew there for half a second between blinks (the owner's report from the device, Dec 5, 2026), so a new count shows at once and an old one is gone within half a second.

It comes on with the PAR / PIN panel (once the hole's fly-over is over), and stays through the game's changes of view and the black frames between them (a third of a second). While the game fades the picture for a change of view (A from above turning to behind the golfer), the second screen holds the HUD as it was before the fade, at full brightness, until the fade is over (the owner's report from the device, Dec 7, 2026: it faded out with the game).

**MGA-3. Where they go.** On the second screen each piece is in its own corner, where the game draws it, at its own size (the owner's request, Dec 7, 2026; they were a band along the top from Dec 5): PAR / PIN top left, the wind and strokes top right, the club, lie and shot bottom left, where the ball is struck bottom right. Behind them, the hole's layout (MGA-7); until there is one (the first moments of a loaded state, or if the game can't show it), the game's logo in the middle of the screen between the four corners, at three-fifths of its size, at full strength on black (GEN-1).

**MGA-4. What stays on the game screen.** Nothing that points at the course moves: the landing spot's arrow with its distance and height, the dashed line of the aim, the arrow marking the spot while you swing, the flag. The messages in the middle of the screen ("Fairway", "Rough", "Bunker", "Nice shot!") stay where they are, as do the golfer, the ball and the close-up of the cup as a putt reaches it. In Camera View (SELECT once while aiming), its prompts along the top, "SELECT / View Hole Layout" and "B Button / Switch Cameras", stay whole on the game screen, as does the camera's Lakitu (the owner's report from the device, Dec 7, 2026: the B Button prompt was half on each screen). The swing strip along the bottom stays whole: the power meter with its marks, its A / B prompts and AUTO, the club's carry with its L / R, and the distance the ball has flown, which the game draws there.

**MGA-5. The logo everywhere else.** Outside the course's HUD the second screen shows the logo (idle): the title and the main menu, Quickgame's choices (Select course included: its course's emblem sits near where PAR / PIN does, and isn't taken for the course's HUD: the owner's report from the device, Dec 5, 2026), Records, Options and the Glossary, the story's clubs (walking, talking, its START menu), the hole's fly-over ("Hole 1", Par and Yardage), the pause menu in a round (a full-screen menu over the course), and wherever the HUD goes for more than a third of a second.

**MGA-6. Releases.** All eight releases behave alike: the HUD has the same pieces, places and sprites in each (its words in their language), so the profile reads nothing from their memory. Every release but Japan's has the USA's title; Japan's has its own lettering, so its own mask.

**MGA-7. The hole's layout behind the HUD.** Behind the HUD's pieces, the second screen shows the hole's layout: the picture of the whole hole the game shows when you press SELECT twice while aiming (camera mode, then View Hole Layout), the course with the ball's mark where the ball lies (the small white circle with its dark ring the layout view draws), and nothing else of the game's (no flag, aim arrow, aim line or HUD), at full brightness. The mark is where the ball was as the shot started, and stays there until the next shot's layout (the owner's request, Dec 7, 2026). GBA DS opens it on a hidden copy of the game, so nothing changes on the game screen, as each shot starts (you get control to aim, from above or on the green, each putt too), so each hole gets its own. It's a screen the game already draws, a different view from the game screen's (the owner's request, Dec 7, 2026, in place of the dimmed still of the course from Dec 5). While you open the layout yourself, the HUD still goes to the second screen (the player's report from the device, Dec 6, 2026, "Full hole view"). A state loaded during a shot, before the layout of its hole has been opened (inside the layout view, the swing or the flight), shows the logo behind the HUD until the next shot starts.

## Exceptions

None. The HUD's pieces stay as the game draws them (principle 4); the swing meter, which you act on, stays on the game screen (principle 2); the layout behind the HUD is a screen the game draws, opened on the hidden copy, and not the game screen's view (until Dec 7, 2026, MGA-7 was a dimmed still of the course, an exception: taken out of the Philosophy page's list).

## Addresses

The profile reads one byte of memory, the shot's phase; otherwise only the display's registers and the sprites.

| What | Where |
|---|---|
| The shot's phase | `0x02030844` (byte, the same in all eight releases, checked through a shot in USA, Japan and Germany): 2 aiming (you have control: from above, behind the golfer before the swing, on the green), 0 the swing and the landing (and the hole's fly-over), 1 the ball in flight, 6 a moment between the landing and the next shot. MGA-7's layout is opened on the hidden copy as it becomes 2 with the display in mode 2 or 0 (from above, the green: behind the golfer SELECT does nothing) |
| Control | `0x02030845` (byte, every release): 1 while you have control of the shot (aiming from above, behind the golfer, on the green; also in the pause menu), 0 through the swing, the flight, the landing, the fly-over and Select course. MGA-7's layout is opened when it becomes 1, from above or on the green (display mode 2 or 0, BG3 on: not the pause menu). Putts aim with the shot's phase at 0, so the phase alone missed them (the owner's putting state, Dec 7, 2026) |
| The course's views | from above: mode 2 (DISPCNT `0x1F42`, the course on BG2 and BG3, turned with the aim); behind the golfer: mode 1 (`0x1741`); the green: mode 0 (`0x1F40`, also the hole's fly-over); the pause menu `0x1740`; a view change goes black for a few frames (`0x0141`, no sprites) |
| The HUD | sprites, all of it, at the same places, sizes and priorities in every view and release; their tiles are handed out afresh (after the pause menu they're others), so the profile goes by place, priority and size: PAR / PIN 32x32 at 4, 36 (priority 1); the emblem four 8x32 at x 0-24, y round -12 (priority 1); the wind 32x32 at 200, -4 (priority 0), its speed 32x8 at 204, 24, the golfer's head 16x16 at 208, 34 and the strokes 16x8 at 224, 42 (priority 1); the club 32x32 at 0, 100 and 2, 116, the lie 32x32 at 4, 128, the shot 32x16 at 4, 144 (priority 0); the ball 32x32 at 200, 116 with where it's struck 8x8 at 212, 124 (priority 0), the ± 32x8 at 198, 148 (priority 1) |
| The hole's layout | SELECT, then SELECT again 40 frames later, while aiming (mga_compose on the hidden copy): mode 2 with window 0 (DISPCNT `0x3F42`), the hole on BG2 (trees) and BG3 (the course), zooming out for about a second; the game alternates two halves of its course picture every frame (about 8300 pixels apart even when still); the ball's mark is two 8x8 sprites of priority 2 at the same place, tiles t and t + 2 (132 and 134 at first, 112 and 114 after the pause menu: the tiles move), the only such pair: the aim line's dots are single 8x8s of one tile |
| The fades | a change of view darkens everything, the sprites too (BLDCNT 0x00FE, BLDY 1 to 13 and back to 0 over about 25 frames); BLDY is write-only, so the profile reads mGBA's copy (`mga_virt`, virtual address 0xF0000054) |
| What stays | Camera View's prompts (32x8, priority 0, rows 0-15: x 0-95 and 160-255) and Lakitu (32x32, priority 0, at 22, 56); the landing spot's distance and height (32x16, priority 1, anywhere: a size none of the corners' priority-1 pieces has; the distance flown is the same sprite at 104, 136); the aim's line and arrow (priority 2); the meter (palette 9 and its marks, rows 141-159); the carry and L / R (round 20-70, 134); the messages (palette 10, 64x32 round y 40, with the lie's picture under them, priority 2) |

## Not covered yet

Holing out and what comes between holes (the scorecard), the end of a round and its results, Match play, Doubles, Speed Golf, Club Slots, Training, the story's tournaments, multiplayer, Power Shots and the credits: no states of them yet. The hole's layout is checked in USA only (the other releases' SELECT is the same code). Japan's, Europe's and the other releases' states are the first hole's fly-over and aim only.

## For the merge

**Changelog line** (New games):

- **Mario Golf: Advance Tour** (all eight releases: USA, Australia, Europe, France, Germany, Italy, Spain and Japan's Mario Golf: GBA Tour): on the course, the HUD moves to the second screen: the hole, par and distance to the pin, the wind and your strokes, the club, lie and shot, and where the ball is struck, in their corners, over the hole's layout (the game's own view of the whole hole) as each shot starts. The landing spot's arrow and distances, the aim's line, the messages such as "Fairway" and the swing meter stay on the game screen. Everywhere else (the menus, the story's clubs, the hole's fly-over, the pause menu) the logo. Not yet tried: what comes between holes, the end of a round, and the other play modes.

**Changelog line** (Fixes, all games):

- A save state, rewind point or bug report's state taken while the game was feeding its sound could come back with the game hung or its picture broken (an mGBA bug, mGBA's own sound-DMA setup not kept in the state; GBA DS now restores it). Found with Mario Golf: Advance Tour, where about one frame in three did it.

**Wiki** (`wiki/Supported-games.md`):

Table row: `| Mario Golf: Advance Tour (Mario Golf: GBA Tour in Japan) | \`BMGE\` \`BMGU\` \`BMGP\` \`BMGF\` \`BMGD\` \`BMGI\` \`BMGS\` \`BMGJ\` | on the course: the HUD (the hole, par and pin, wind, strokes, club, lie and shot) over the hole's layout | |`

Section:

> ## Mario Golf: Advance Tour
>
> All eight releases: USA, Australia, Europe, France, Germany, Italy, Spain, and Japan's Mario Golf: GBA Tour.
>
> - **On the course** (aiming, swinging, the ball in flight, the green), most of the HUD moves to the second screen, each piece in its own corner as on the game screen: the hole's emblem with PAR and PIN, the wind with your strokes so far, the club, the ball's lie and the kind of shot, and where the ball will be struck. Behind them is the hole's layout, the game's own view of the whole hole (SELECT twice while aiming), opened out of sight as each shot starts.
> - Everything that points at the course stays on the game screen: the arrow at the landing spot with its distance and height, the aim's dashed line, and the arrow that marks the spot as you swing. So do the messages in the middle of the screen ("Fairway", "Nice shot!") and the swing meter along the bottom, which you time your presses against, with the club's carry and the distance flown that the game draws on it.
> - Everywhere else (the title, the menus, the story's clubs, the hole's fly-over, the pause menu) the second screen shows the logo.
> - Known: what comes between holes, the end of a round, Match play, Doubles, Speed Golf, Club Slots, Training and the story's tournaments haven't been tried yet.
