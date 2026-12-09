# Slime Morimori Dragon Quest: Shougeki no Shippo Dan

| | |
|---|---|
| Releases | `A9KJ` Japan only, also played in English with a fan translation (a mod of it) |
| Dumps | `A9KJ` cartridge `1194d33b` (tested) |
| Mods | `A9KJ` English translation `529a9ca9` (tested) |
| Profile | `src/profiles.c`: the `A9KJ` entry (`slm_pages`, `slm_virt`) |
| Tests | `tests/regress/slime-morimori-dragon-quest.json` (`tools/regress.py slime-morimori-dragon-quest`) |
| Toggle | `pages`: the pause menu's centre page and its map, in turn (SLM-2); the page chosen stays through rooms (SLM-10) · GEN-14 |
| Status | on the branch `game/slime-morimori-dragon-quest` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list slime-morimori-dragon-quest`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

The game is Rocket the slime's adventure seen from above: Boingburg and the field areas around it, which he walks, stretches and flies through, rescuing the town's slimes. Some way into the story START gets a pause menu of three pages that L and R turn: its centre page (the area's name, the gold, how many of the area's slimes are rescued and how many are back in town, the hearts), the **map** of the room and the floor (the room's chests, slimes and holes, Rocket's place, the way in; SELECT shows the whole area), and the letters.

- **Walking about: the centre page and the map, in turn (Philosophy, 1 and 2).** The owner asked for the pause menu, turning between its centre page and its map (Dec 8, 2026). Both are the game's own screens, opened on the hidden copy, as Mario Party Advance does with its Map and Quest Data.
- **Paused: the other page (Philosophy, 2).** With the pause menu open in the game, the same page on both screens would be one too many, so the second screen shows the page the game isn't showing, as Metroid: Zero Mission's does with its map and Status.
- **No prompts (Philosophy, 2).** The button hints along the bottom of every page and the map's SELECT hint are left out; Rocket's marker and the way in are where-you-are information and stay.
- **Everywhere else: the logo (Philosophy, 3).** The title, the files, the minigames and anything not the field or the pause menu have nothing of the pause menu to show.

## Rules

**SLM-1. Logo.** The logo is the title's lettering: スライムもりもり over the DRAGON QUEST emblem with ドラゴンクエスト and 衝撃のしっぽ団 under it, and the ® (the emblem BG0, the rest sprites, above PUSH START BUTTON), taken from power-on with START pressed through the company screens. The English translation's title is the same.

**SLM-2. Walking about: the centre page and the map, in turn.** While Rocket is in the field or the town and the pause menu can be opened, the second screen shows two of the pause menu's pages, five seconds each, the centre page first. The centre page (START): the area's name, the gold, how many of the area's slimes are rescued and how many are in town, and the hearts. The map (R from there): the room's count of chests, slimes and holes beside the room and floor drawn as the game draws them, with Rocket's marker and the way in. Both are opened on the hidden copy from the moment as it is and taken again about once a second (Settings: Map refresh), so Rocket's marker trails the live one by a second or so. The map always shows the room and floor, even when the player last looked at the whole area with SELECT (the game opens it that way each time).

**SLM-3. No prompts.** The button hints along the bottom of both pages (the L, START and R plates with the pages they turn to) are left out: the bar's own dark green fills its whole width there, under the pages' own bottom edge (the owner's ask, Dec 8, 2026: the green, not black). On the map, the SELECT ぜんたい hint under the room's count is left out, its place the panel's own colour, and so is the white hand that points down at Rocket's place (a cursor, Philosophy 2: the owner's ask, Dec 8, 2026). Rocket's own marker, the 1F label and the way-in arrow stay, as the game draws them (the arrow bobs).

**SLM-4. Talks and scenes: the last pages stay.** Wherever the pause menu can't be opened (a talk, a scene, a letter arriving), the two pages from the last time it could stay on the second screen, taking turns as before. Before the first pages (the pause menu not had yet, or a talk as play starts) the second screen shows the logo at half strength.

**SLM-5. The game's own pause menu: the other page.** As the Metroid games do with their map and Status (the owner's ask, Dec 8, 2026): while the pause menu is open in the game on one of the two pages the second screen shows, the second screen shows the other one. The map while the centre page is up; the centre page while the map is up (the room or the whole area). While the letters page is up, neither is on the game screen, so both take turns as in SLM-2. While a letter is being read, the last pictures stay (the pages can't be turned on the hidden copy then). Opening the menu, turning its page or closing it changes the second screen at once (GEN-6): the other page is the one taken while walking a moment before, so it's up a few frames after the game's page has settled, without waiting for the hidden copy (the owner's report from the device, Dec 8, 2026: the pages were slow to follow). The page is then taken again from the paused game on the next refresh, the hidden copy turning its own copy of the menu (L or R). The pages from walking are used only if they're from the last ten seconds of the same play (the game's own clock); otherwise, after loading a state, the other page is taken from the paused game first (well under a second), the last picture staying until then.

**SLM-6. Doors and area changes: the last pages stay.** Going through a door or into the next area (or back to the last one), the last pages stay while the screen changes; as soon as Rocket can walk again, the new place's pages are taken (GEN-6), so the map shows the room he's in. The same goes for anything else in play that is neither walking nor the pause menu: the last pages stay, and the logo shows only on the title and file screens (SLM-7). *(Changed Dec 8, 2026, from the owner's report from the device: walking back to the previous area brought the logo, and the pages never came back.)* *By hand: a boss fight, a minigame, game over and the credits haven't been reached yet (see Not covered yet); check on the device that each keeps the last pages or shows its own.*

**SLM-7. Logo elsewhere.** The title and its attract scenes, the file select and the name entry show the logo at half strength, and any pages are dropped.

**SLM-8. The game screen as the game draws it.** The HUD (the hearts bottom left), the dialog boxes and the pause menu stay on the game screen, untouched.

**SLM-9. The English translation.** The fan translation (a mod of the Japanese release: the ROM patched, CRC32 `529a9ca9`) has the same RAM, screens and timings, and SLM-1 to SLM-8 hold for it as they are: its pause menu's pages keep their Japanese graphics, so the second screen shows them as the game does.

**SLM-10. The page chosen by hand stays (optional).** With the contextual toggle on (GEN-14), a press turns the second screen between the centre page and the map. The page chosen stays through doors, rooms, areas and every new picture: walking into the next room with the map up, the last room's map stays up until the new room's has been taken (a second or so), then that one shows; the centre page doesn't come back by itself (the owner's ask, Dec 9, 2026, as Metroid's MZM-7). While the game is paused, SLM-5 decides what shows; after the pause, the chosen page comes back. With **Auto-rotate on**, the pages keep turning at their pace through rooms instead of starting again at the centre page. A loaded state or a new game starts again at the centre page. With the toggle off, nothing changes (SLM-2). While the game is paused, the toggle's button is inactive: the second screen already shows the page the game doesn't.

## Addresses

The game's scene, the byte at 0x0201B984: 6 the title and its attract scenes, 2 the name entry, 7 the file select, 1 in play (the opening's text, the town, the field). In play, the byte after it (0x0201B985): 0x04 the field (walking, talking, the opening's scenes, the stretch tutorial), 0x10 the pause menu (from the frame START is taken until it has closed), 0x05, 0x00 then 0x01 going through a door (about 20 frames). (The byte at 0x0200460F, which read 0 in the field and 1 in the pause menu in Nokke Forest's first room, is part of a task slot: it reads 8 and 9 in other rooms, and isn't used.) The game's clock, the word at 0x02000F34: counts frames in play, most of them while paused too. In the menu, L and R turn the pages (centre, map, letters, round); START closes it from the centre page and the map, but not from the letters page while a letter waits. The pause pages by their display: the map every BG with windows (DISPCNT 0x7F40, the whole area too); the centre page BG0 with BG0CNT 0x5140, the other BGs as the page before left them (DISPCNT 0x1140, 0x1940 or 0x1740); the letters page BG1 and BG2 only (0x1640, reading a letter too); the field is 0x1740 with BG0CNT 0x1942 (the opening's text and talks too). START opens the centre page about 23 frames after the press; R slides the map in over about 26 frames; the map's markers (Rocket, and the room's chest icon) never stop moving. The button hints' bar is rows 135-159 on every page (its dark top edge at 133-134), on a plain green (0x319421) under and between its plates; the map's hand pointing at Rocket is up to three sprites in palette 14 with tiles 512-531 (it bobs, its tiles changing), Rocket's marker tile 384 in palette 1, the 1F label tiles 704-706 in palette 14, the way-in arrow tiles 651-658 in palette 12; the map's SELECT hint is at x 8-71, y 114-126, on the panel's plain colour (0xE7BD73 there). The battery save is EEPROM. The English translation's RAM is the same (its ROM is 8.2 MB, the Japanese one's 8 MB extended at the end; the pause menu's code is at the same places).

## Not covered yet

- **Before the pause menu is had**, in the field after the opening: the hidden copy's START opens nothing, so the logo (SLM-4); only the opening's talks and the stretch tutorial were tried.
- **The town (Boingburg) after the pause menu, other areas and floors**: only Nokke Forest's first floor (the owner's state) was tried; another area's map with its own markers and sizes should be the same pages.
- **Boss fights, the minigames (the football one and others), the train, game over, saving, the credits**: their scene bytes aren't known yet. Whatever their bytes, the last pages stay (SLM-4, SLM-6).
- **A talk after the pause menu is had**: the cases use the opening's talk loaded after pages were taken (the same scene bytes).

## How the states were made

From the owner's bug report (Dec 8, 2026, the English translation on the device: Nokke Forest, the pause menu open on its centre page, and 10 seconds before it on the letters page): in the harness, the menu closed (the field), the map opened, SELECT for the whole area, a letter read. The title, the name entry, the file select, the opening's talk in Boingburg and the stretch tutorial are from power-on with START and A pressed once a second, on each ROM. The Japanese release's field and pause states are the owner's moments loaded into it and saved again (the same RAM; no text on those screens); its letters states weren't kept, as the translation's text was still on them.

## For the merge

Changelog line (New games):

- **Slime Morimori Dragon Quest: Shougeki no Shippo Dan** (Japan, also in English with its fan translation): once Rocket has the pause menu, the second screen turns between its centre page (the area, gold, slimes rescued, hearts) and its map, without the button hints or the map's pointing hand; with the pause menu open, it shows the page the game isn't showing, as in the Metroid games. Everywhere else the logo. Not yet tried: boss fights, the minigames and the credits.

Wiki (`wiki/Supported-games.md`), table row:

| Slime Morimori Dragon Quest: Shougeki no Shippo Dan | `A9KJ` (Japan only) | walking about: the pause menu's centre page and map, in turn | English fan translation |

Section:

## Slime Morimori Dragon Quest: Shougeki no Shippo Dan

Japan only; the English fan translation works the same (the pause menu's pages keep their Japanese graphics, as in the game).

- **Walking about**, once Rocket has the pause menu, the second screen shows two of its pages, five seconds each: the centre page (the area, the gold, the slimes rescued and in town, the hearts) and the map of the room and floor, with Rocket's marker (without the hand pointing at him). The button hints along the bottom are left out, the bar's green kept. The map is taken again about once a second, so Rocket's marker on it trails him a little.
- **Paused**, as in the Metroid games, the second screen shows the page the game isn't showing: the map beside the centre page, the centre page beside the map, both in turn beside the letters.
- With the contextual toggle on, the page you choose (the map, say) stays as you walk from room to room; the last room's map shows until the new room's is taken.
- During talks and scenes the last pages stay. Before Rocket has the pause menu, on the title and the file menus, the logo.
- Known: boss fights, the minigames, game over and the credits haven't been tried yet.
