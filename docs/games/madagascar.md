# Madagascar

| | |
|---|---|
| Releases | `BGZE` USA · `BGZP` Europe (English) · `BGZX` Europe (French, German, Portuguese) · `BGZI` Italy · `BGZH` Netherlands · `BGZS` Spain · `BGZJ` Japan (マダガスカル) |
| Dumps | `BGZE` cartridge `7503f71b` (tested) · `BGZP` cartridge `394f2126` (tested) · `BGZX` cartridge `274c9135` (tested) · `BGZI` cartridge `9467225b` (tested) · `BGZH` cartridge `ebfab740` (tested) · `BGZS` cartridge `0c6070b5` (tested) · `BGZJ` cartridge `2d6d478c` (tested) |
| Profile | `src/profiles.c`: the `BGZE` entry, which also handles `BGZP`; `BGZX` (`mdg_lang`: its language list), `BGZI`, `BGZH`, `BGZS` (`mdg_eu`) and `BGZJ` (`mdg_jpn`: its own title) are variants of it, the same HUD |
| Tests | `tests/regress/madagascar.json` (`tools/regress.py madagascar`) |
| Toggle | `none`: one picture, nothing to turn (MDG-2) · GEN-14 |
| Status | in progress (branch `game/madagascar`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list madagascar`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Asked what the game would have put on a second GBA screen: Madagascar is a platformer played level by level (Alex, Marty, Melman, Gloria and the penguins, switched with L and R), picked from a list of levels. Its one piece of live information is its HUD, drawn over the level: the coins found out of the level's total (top right), the alert meter in the levels where you sneak past people (top centre), a counter of what the level asks for (the penguins to talk to in a training level, the lemurs in Lemur Rave, the toy penguins and the time in a bonus level), and each character's portrait with their health bar (bottom centre). The game has no map or status screen to open on the hidden copy: its pause leaf has only Resume, Quit Level, Sleep and Sound.

- **In a level: the whole HUD moves over (Philosophy, 1 and 2; the owner's request, Dec 7, 2026).** The HUD is information, read at a glance; on the second screen it no longer covers the level's top and bottom, where the characters run and jump. Each piece goes where the game draws it, as the game lays it out, so nothing of the HUD is split between the screens. The logo sits between them at full strength (GEN-1: a live second screen). The model is Mario Golf: Advance Tour's corners (MGA-3) and Godzilla: Domination!'s bars (GZD-3).
- **What's said to the player stays (Philosophy, 2).** The penguins' and the characters' conversations, the training levels' signs, the pause leaf: the game screen, where the player is looking.
- **Everywhere else: the logo (Philosophy, 2).** The menus, the level list, the story's pictures and the tips between levels have nothing live to show.

## Rules

**MDG-1. Logo.** The logo is the title's lettering, sprites taken alone: MADAGASCAR with its ™ (USA and every European release, whatever its language; Fr-De-Pt after its language list), マダガスカル with its ™ (Japan), without Start Game / View Credits under it, the beach behind it or DreamWorks' line.

**MDG-2. In a level: the HUD on the second screen.** While a level is being played (every level of the Adventure, its training levels, Lemur Rave, Foosa Lair and Foosa Arena, and the bonus levels), every piece of the HUD the game draws leaves the game screen for the second screen, at the same place and size: the coins and their count (top right), the alert meter (top centre, in the sneaking levels), the level's own counter (top left in a training level and a bonus level, with the bonus level's time top right; Lemur Rave's count with Alex's face top right and the dancer's health top left; Foosa Arena's count and its box top right), and the characters' portraits and health bars (bottom centre; the one character's in the sneaking levels). The logo is between them in the middle of the screen, at its own size, at full strength on black (GEN-1). The pieces come and go as the game shows them, and fade with the game between areas; nothing is held or drawn that the game doesn't draw. The level's own things stay on the game screen, also where they pass the HUD's places: the coins to pick up, enemies, people, penguins, the characters, the training levels' signs, Lemur Rave's arrows.

**MDG-3. Paused or talking: the HUD kept.** While the pause leaf is open (Resume, Quit Level, Sleep, Sound), its "Quit level?" question, and while someone talks during a level (the penguins' lessons, the characters' remarks), the game takes its HUD off the screen: the second screen keeps the last HUD picture meanwhile. A state loaded on the pause leaf or in a conversation, with no HUD picture from this level, shows the logo until the level goes on (GEN-7).

**MDG-4. A level's end.** As a level ends (the character standing at its last place, before "Please wait"), the HUD is still the game's and stays on the second screen, live.

**MDG-5. The logo elsewhere.** From power-on through the company screens (DreamWorks, Activision, Vicarious Visions; Bandai in Japan), the Fr-De-Pt release's language list, the title, the slots, the initials, the Adventure / Bonus leaf, the level list, the dialogue before a level's first moment of play, the story's pictures, "Please wait", the tips after a level and the credits, the second screen shows the logo, idle (GEN-1). Quitting a level goes back to the level list and the logo.

**MDG-6. Every release.** All seven releases have the same HUD and the same screens in their own language, and the same rules hold in each: USA and Europe's English release keep the game's state (MDG-2 to MDG-5) at the same place, the four European releases in other languages 0xE0 further on, Japan 0xC8 (see Addresses).

## Addresses

| What | USA (`BGZE`), Europe (`BGZP`) | `BGZX`, `BGZI`, `BGZH`, `BGZS` | Japan (`BGZJ`) |
|---|---|---|---|
| The game's state (byte) | `0x02007FEC` | `0x020080CC` | `0x020080B4` |
| The level table (24-byte records: +0 halfword, 0x0101 open) | `0x02008074` | `0x02008154` | `0x0200813C` |

The state byte's values, the same in every release: 0x0D playing, 0x0F a level's end, 0x0E someone talking (before the level's first moment of play, and during it), 0x08 the pause leaf, 0x02 its "Quit level?", 0x11 the company screens, "Please wait", the story's pictures and the tips, 0x0C the level list, 0x0B the Adventure / Bonus leaf, 0x09 the initials, 0x05 the slots, 0x01 the title, 0x0A the Fr-De-Pt release's language list. Found by each screen's value in every release (`tools/romxref.py` finds none of them: the game reaches them through a structure); the level table by the USA's records, moved with it.

The HUD is all sprites of priority 0, in palettes 9 to 15, in the top 48 rows (the alert meter from row -6, Foosa Arena's box to row 33, Lemur Rave's bar to 36) or from row 120 down (the portraits at 131, the bars at 148); the level's own sprites are priority 1 or 2 in every level tried. The title's lettering is sprites above row 86.

The USA's cheat file (`.cht`, Code Breaker) gave the level table and the bonus table (`0x020082AC`, 8 records, the same 24 bytes apart; +0xE0 and +0xC8 elsewhere as above) and "Skip Level" (`0x02008004` = 0x18, held a few frames: the level's next area, then its end).

## How it was checked

A new game in each release (the initials AAA, the first training level, Alex's Double Jump: its dialogue, play, the pause leaf and its question, quitting). In the USA also: every level of the Adventure, opened by writing 0x0101 into the level table on the level list (the game then lists them all, as after finishing them): Daily Grind, Operation: Zoo Askew, Subway Surfers, Operation: Ship Sneak, On the Beach, Jungle Dub, Lemur Rave, Lemur Liberation, Wild World, Alex's Escape, Island Getaway, Marty to the Rescue, Foosa Lair and Foosa Arena, each played for a few seconds; the first bonus level (Marty's Crawl, opened the same way in the bonus table); a penguin's lesson in the training level, reached by walking into him; Daily Grind's end, reached with the cheat's Skip Level. The sprite lists of each were read for HUD pieces and the level's own things.

## Not covered yet

- The levels were opened by the cheat's table, not by finishing the ones before; a level reached in play is taken to be the same.
- Daily Grind's end was reached with Skip Level, not by playing to it.
- The credits (View Credits) and losing a level (health at zero, or a full alert meter) weren't reached: in the second, the game's own screens are expected to give the logo (MDG-5).
- Of the bonus levels, only the first (Marty's Crawl) was tried.
- The other releases were tried in their first training level only.

## For the merge

Changelog line (New games):

- **Madagascar** (USA, Europe in English, in French, German and Portuguese, Italy, the Netherlands, Spain and Japan): in a level, the whole HUD (the coins, the alert meter, the level's counter and time, and the characters' portraits and health bars) moves to the second screen, where the game draws it, with the logo between its pieces, so the level is clear of it; paused or while someone talks, the second screen keeps it. Everywhere else (the menus, the level list, the story's pictures) the logo. Not yet tried: the credits, losing a level, and the bonus levels after the first.

Wiki (`wiki/Supported-games.md`), table row:

| Madagascar | `BGZE` `BGZP` `BGZX` `BGZI` `BGZH` `BGZS` `BGZJ` | in a level: the coins, the alert meter, the level's counter and the characters' health | |

Section:

## Madagascar

All seven releases: the USA, Europe's English release, Europe's French, German and Portuguese release, Italy, the Netherlands, Spain and Japan.

- **In a level** (the Adventure's levels, the training levels and the bonus levels), the HUD moves to the second screen, each piece where the game draws it: the coins top right, the alert meter top centre, the level's own counter (and a bonus level's time), and the characters' portraits and health bars at the bottom. The logo sits in the middle. The level on the game screen is clear of them.
- The pause leaf and the conversations stay on the game screen; the second screen keeps the HUD meanwhile.
- Everywhere else (the title, the menus, the level list, the story's pictures, "Please wait") the second screen shows the logo: the title's lettering.
- Known: the credits, losing a level and the bonus levels after the first haven't been tried yet.
