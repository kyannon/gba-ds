# Hamtaro: Ham-Ham Games

| | |
|---|---|
| Releases | `B85A` Japan and USA (one release, Japanese and English) · `B85P` Europe (English, French, German, Spanish, Italian) |
| Dumps | `B85A` cartridge `cc1cf806` (tested) · `B85P` cartridge `d9341d9c` (tested) |
| Profile | `src/profiles.c`: the `B85P` entry, with `B85A` in `variants[]` |
| Tests | `tests/regress/hamtaro-ham-ham-games.json` (`tools/regress.py hamtaro-ham-ham-games`) |
| Toggle | `views`, `HELD`: the Results and the Schedule (HHG-2, HHG-3), both taken together · GEN-14 |
| Status | tested and working on the device on every release (side build 3, Dec 28, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list hamtaro-ham-ham-games`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

For seven days, four teams meet in fifteen events. Between them the player walks about the grounds, and wants to know who is ahead and what is next: the START menu's Results and Schedule. During an event, the time, the record and the tries sit in the corners of a small screen. A two-screen GBA would have kept the medal table up, with the schedule a button away, and moved the figures off the play (Philosophy 1 and 2). All of it is the game's own (Philosophy 3 and 4), and behind an event's figures is its own place, dimmed (GEN-29). What the player has to look at while playing (power meters, the buttons to press, the sailing map) stays on the game screen (Philosophy 2). Nothing is an exception to the Philosophy.

## Rules

**HHG-1. Logo.** The logo is the title screen's lettering, HAMTARO with *Ham-Ham Games* under it (Japan and USA too, though its Japanese title is another one), without the sky, the plants or PRESS START. Europe's is the English one.

**HHG-2. The Results between events.** While the player walks about the grounds, the second screen shows the START menu's Results: the four teams in order, with their gold, silver and bronze medals. It is taken again after each event. The Return prompt is left out.

**HHG-3. The other view: the Schedule.** With the toggle, the second screen turns to the START menu's Schedule: today's events, where in the day Hamtaro is, and what is on now. The cursor, the arrows above and below it and the Return prompt are left out.

**HHG-4. The figures in an event.** In an event, its figures leave the game screen and are on the second screen, twice their size (the dives, a tall list, one and a half times), over a dimmed picture of the event's own place:
- the 100 m, the hurdles, the relay and the marathon: how far each runner is, the record and the time; in the marathon the place too;
- the pole vault, the triple jump and the hammer: the record and each try;
- the diving: each dive and its marks; archery: each arrow, and the time left;
- the sailing: the place and the time; the riding: the time left; the carrots: the record; the volleyball: the score.

The figures stay up between two tries and while the page about the buttons is open. When a point is scored, the score comes up large in the middle of the game screen as the game shows it, then goes to the second screen. Tennis and synchronized swimming have no figures while they are played: the second screen keeps what it had.

**HHG-5. The last picture stays through what interrupts play.** In conversations, in the START menu, at the reception, while an event is announced and at its results, and from one day to the next, the second screen keeps the Results from before. It keeps them through the game's fades too, but goes with them: when the game screen fades to black or to white (out of a room, into an event, into the evening), the Results, or the Schedule, fade with it step for step and come back with it. As a day closes in a circle and the next opens from one, they fade by as much as the circle covers.

**HHG-6. The same screen is never on both.** While the player has the Results open, or the game shows them at the end of a day, the second screen shows the Schedule.

**HHG-7. The logo outside a tournament.** The second screen shows the logo from power-on through the title, its menu and what it leads to (the cards, the dressing room, the options, Free Play's menu), a new game's opening, and, within a few seconds, the closing ceremony and the credits. Free Play's events have their figures as in a tournament (HHG-4). From the moment the game starts, the logo fades to white and to black with the game screen.

**HHG-8. Game screen untouched but for the figures.** The game screen is the game as it draws itself, less the figures of HHG-4 while they are on the second screen. The power meters, the buttons to press, the number of the try as it is announced, the fence's number in the riding and the sailing's map stay on it.

## Addresses

The same in both releases:

- `0x02000500` (halfword): 0 the title, its menu and the opening; 1 a place to walk about in, the way there and the reception; 3 an event, a menu or a scene.
- `0x02008A88` (halfword): 1 while a place is up.
- `0x02000C6C` (32 bits): bit 0 while a tournament's event is on, from its announcement to its results. A bit for the event entered last, kept after it: `0x40` 100 m, `0x04` hurdles, `0x08` pole vault, `0x10` triple jump, `0x20` hammer, `0x80` diving, `0x100` synchronized swimming, `0x200` relay, `0x400` riding, `0x800` carrots, `0x1000` archery, `0x2000` sailing, `0x4000` marathon, `0x8000` tennis, `0x10000` volleyball. `0x20000`: the evening. The marathon is the last event: it over and no place up is the closing ceremony.
- `0x0200AA64` (byte): 0 in an event, Free Play's too, else 255.
- The menu: START opens it, always on its first page. That is the Schedule in the week of the games, with the Results next; in a tournament that is over it is the card file, with one more page to go. Its pages are told by their sprites: twelve medals, or the moon at (208, 32).
- The fades: BLDCNT and BLDY over every layer nearly always (`screen_fade_lit`). The Results at a day's end and the opening darken by palette, sprites left out, and are told by nothing bright being on the game screen. A day's circle is window 0. As the game starts, its sprite list is all zeros: those aren't figures.
- The figures are sprites of 8x8 to 32x8 at priority 0, from tiles 0 to 51 in palettes 0 to 2; the relay's are tiles 63 to 114 in palette 10, the dives' 148 to 217 in palette 1. The score is priority 1, palette 0, tiles 0 to 3; the place priority 1, palettes 5 and 10. The boards (an event's name, the draw, the results) have a 64x64 sprite at (0, 0), at priority 0. BG0 is the page about the buttons.

## Not covered yet

- **By hand, a person's own play.** A whole recorded run was watched on both screens (Japan and USA, seven days, to the credits), but it gives up most events within seconds. Free Play's fifteen events (Europe) were started and watched for a few seconds each.
- **Europe's tournament** wasn't played through; it has the same addresses.
- **Tennis's score** is only on the game screen, when a point is scored: the second screen keeps the medal table (HHG-4).
- **Link play** hasn't been tried.
- **Languages:** English, French and Japanese were looked at. The logo is always the English one.

## For the merge

Changelog: **Hamtaro: Ham-Ham Games** (Japan and USA; Europe): the medal table on the second screen between events, with the day's schedule one press of the toggle away. In an event, its time, record, tries, score and place move to the second screen, over a dimmed picture of the event, and leave the game screen clear. Free Play has them too. The title and the ending show the logo.

Wiki, table: `Hamtaro: Ham-Ham Games` | `B85A` (Japan and USA), `B85P` (Europe) | the medal table, the schedule by the toggle; in events, the time, record, tries and score

Wiki, section:

- **On the grounds,** the second screen shows the Results: each team's medals. **The toggle** turns to the Schedule.
- **In an event,** the time, the record, the tries, the score, the place and the bar that shows how far the runners are move to the second screen, over a dimmed picture of the event. Power meters and the buttons to press stay on the game screen. Free Play has this too.
- **Conversations, menus and an event's results** keep the medal table. While the game shows the Results itself, the second screen has the Schedule.
- **The title, its menu and the ending** show the logo.
- Known issues: tennis and synchronized swimming have nothing to show while they're played, so the medal table stays (in Free Play, the logo).
