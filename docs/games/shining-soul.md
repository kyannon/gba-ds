# Shining Soul

| | |
|---|---|
| Releases | `AHUE` USA · `AHUP` Europe (English, French, German, Spanish, Italian) · `AHUJ` Japan |
| Dumps | `AHUE` cartridge `e95bba0c` (tested) · `AHUP` cartridge `74b5d069` (tested) · `AHUJ` cartridge `521450d1` (tested), Virtual Console `3bd8cf12` |
| Profile | `src/profiles.c`: the `AHUE` entry, for all three; `AHUP` is a variant for its logo alone. What it needs is in `src/shining_soul.inc` |
| Tests | `tests/regress/shining-soul.json` (`tools/regress.py shining-soul`) |
| Toggle | `none`: the Status page, or the Item page by what's open in the game (GEN-14) |
| Status | new; build 1 tried on the device on Jan 1, 2027, and changed from the owner's notes |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list shining-soul`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Your strength, skills, and experience are two steps away in START's menu. That page is what the second screen shows. Its HP is in the same place as the HP in play, so the live one covers it. The owner asked for this on Jan 1, 2027.

## Rules

**SHS-1. Logo.** The logo is the title's SHINING SOUL with the thin light line round it, without the TM or PRESS START. Japan's line of Japanese under it is left out: it's dark, and couldn't be read on grey.

**SHS-2. In the game: the Status page.** While you play, in town, in a dungeon, or against a boss, the second screen shows the Status page from START's menu. It is taken again about once a second. The game goes on behind its menus, and a hit closes them, so in the thick of a fight a picture may come a second or two later. These are left out:
- the B and A prompts along the top
- the bar behind the stat you have chosen
- the line of help at the bottom, and its box: the page's background is there instead, and the rest of the page is moved down to the middle of the screen
- the face with "No" over STATUS and SKILL POINT, which only says that there are no points to spend. With points, the face with the arrow is there

**SHS-3. Live HP.** The HP figures and bar leave the game screen and take their own place on the Status page, at the same size. They follow a hit at once, and never show on the game screen, not even for a frame as the game brings them up. The Wizard's SP bar, under the HP's, goes with it; its figures are only on the page, and follow about once a second. LEVEL UP!, item names, and the weapon and item boxes L and R bring up stay on the game screen.

**SHS-4. The page stays.** In a conversation, with START's menu open, on the Item page, and in shops, the second screen keeps the last Status page, with live HP.

**SHS-5. Your own Status page: the Item page.** While you have the Status page open on the game screen, the second screen shows the Item page from START's menu, moved to the middle in the same way. The hand, the prompts, and the box of words are left out. So is HP, which is live on the game screen then. Until the Item page has been taken once, the logo is there. (Until Jan 1, 2027's second test build it was always the logo.)

**SHS-6. Fades.** When the game screen fades to black or white, and back, the second screen does too, step for step, whatever it shows. When the game closes its picture to a small box and then to nothing (a door, a menu), the second screen closes to the same box; the logo darkens by as much as is closed. It stays black while a floor's name shows. Where the game's picture is plain black without a fade (before the title, between the ending's pictures), the second screen stays black too, until the game shows something.

**SHS-7. Elsewhere: the logo.** The title, the files, the story, the picture of the land between places, the ending, and the credits show the logo. At the start of a game, until the Status page can be opened for the first time, the logo is under the live HP.

## How each thing is told

Almost everything is read from the display, so it's the same in every release. The one thing read from memory is the HUD's copy a frame before it's drawn (0x03001D40, the sprite list, in all three).

- **The HUD:** a 64x32 sprite at -3,2 (the bar and its frame) and a digit each 8x8 in row 2, all priority 0. Other sprites can come before it in the list.
- **A menu's page:** BG1CNT isn't 0x1D01 (it is 0x5A01). **The Status page:** BG2's map (0x0600F000) has two panels side by side: row 3 has a corner at columns 7, 14, 15 (16 in Japan), and 29.
- **Opening it:** START, LEFT, A; the Item page: START, UP, A. START's menu is a cross, and starts on Item, or on Status with points to spend. On the Item page the hand is moved till no figure is marked as what the thing under it would make it.
- **Fades:** BLDY with every layer (BLDCNT 0x00FF black, 0x00BF white). **The closing box:** window 0, with nothing but sprites outside it. A floor's name is sprites with that window shut.
- **The title:** BG0 off, BG1CNT 0x1D00, DISPCNT 0x12xx.

## How it was checked (Jan 1, 2027)

- **A recorded run of the whole game** (DarkKobold's, 50 minutes, USA), from power-on through the credits to the title, with a picture of both screens every 5 seconds, all looked at, and both screens' brightness compared every 3 frames. Every moment the HUD comes on (34 times) was looked at frame by frame: it's never on the game screen.
- **Every release and language:** Europe's five languages from a file with a Wizard; Japan from a new game.
- **Two full files from GameFAQs:** a Dragonute with three-figure HP and every skill mastered, and a Wizard.
- **What a run doesn't do:** taking hits while standing still, dying, the Item page, and a shop.

## Not covered yet

- **In the thick of a fight** the page can be some seconds old: a hit closes the game's menus, on the hidden copy too. HP is live all the same.
- **Between two lines of the credits** the game screen can be empty for a moment. The logo stays lit there.
- **Multiplayer mode** (a link cable) isn't something GBA DS can play.
- **The Warrior** was only seen at level 1, in Japan's release.

## For the merge

Changelog line:

- **Shining Soul** (USA, Europe, and Japan): the Status page on the second screen while you play, with your HP live on it instead of over the game.

Wiki, Role-playing games:

**Shining Soul**. The Status page, with your level, experience, strength, skills, and resistances. Your HP (and the Wizard's SP bar) leaves the game screen and is live on the page. With your own Status page open, the second screen shows the Item page. It fades with the game.
