# Shining Soul

| | |
|---|---|
| Releases | `AHUE` USA · `AHUP` Europe (English, French, German, Spanish, Italian) · `AHUJ` Japan |
| Dumps | |
| Profile | `src/profiles.c`: the `AHUE` entry, for all three; `AHUP` is a variant for its logo alone. What it needs is in `src/shining_soul.inc` |
| Tests | `tests/regress/shining-soul.json` (`tools/regress.py shining-soul`) |
| Toggle | `none`: one picture, the Status page (GEN-14) |
| Status | new, not yet tried on the device |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list shining-soul`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Your strength, skills, and experience are two steps away in START's menu. That page is what the second screen shows. Its HP is in the same place as the HP in play, so the live one covers it. The owner asked for this on Jan 1, 2027.

## Rules

**SHS-1. Logo.** The logo is the title's SHINING SOUL with the thin light line round it, without the TM or PRESS START. Japan's line of Japanese under it is left out: it's dark, and couldn't be read on grey.

**SHS-2. In the game: the Status page.** While you play, in town, in a dungeon, or against a boss, the second screen shows the Status page from START's menu. It is taken again about once a second. The game goes on behind its menus, and a hit closes them, so in the thick of a fight a picture may come a second or two later. These are left out:
- the B and A prompts along the top
- the bar behind the stat you have chosen
- the line of help at the bottom; its box stays, empty

**SHS-3. Live HP.** The HP figures and bar leave the game screen and take their own place on the Status page, at the same size. They follow a hit at once. LEVEL UP!, item names, and the weapon and item boxes L and R bring up stay on the game screen.

**SHS-4. The page stays.** In a conversation, with START's menu open, on the Item page, and in shops, the second screen keeps the last Status page, with live HP.

**SHS-5. Your own Status page: the logo.** While you have the Status page open on the game screen, the second screen shows the logo.

**SHS-6. Fades.** When the game screen fades to black or white, and back, the second screen does too, step for step, whatever it shows. When the game closes its picture to a small box and then to nothing (a door, a menu), the second screen darkens by as much as is closed. It stays black while a floor's name shows.

**SHS-7. Elsewhere: the logo.** The title, the files, the story, the picture of the land between places, the ending, and the credits show the logo. So does the start of a game until the Status page can be opened.

## How each thing is told

Nothing is read from the game's memory, only from the display, so it's the same in every release.

- **The HUD:** a 64x32 sprite at -3,2 (the bar and its frame) and a digit each 8x8 in row 2, all priority 0. Other sprites can come before it in the list.
- **A menu's page:** BG1CNT isn't 0x1D01 (it is 0x5A01). **The Status page:** BG2's map (0x0600F000) has two panels side by side: row 3 has a corner at columns 7, 14, 15, and 29.
- **Opening it:** START, LEFT, A. START's menu always starts on Item.
- **Fades:** BLDY with every layer (BLDCNT 0x00FF black, 0x00BF white). **The closing box:** window 0, with nothing but sprites outside it. A floor's name is sprites with that window shut.
- **The title:** BG0 off, BG1CNT 0x1D00, DISPCNT 0x12xx.
