# Shining Soul II

| | |
|---|---|
| Releases | `AU2E` USA · `AU2P` Europe (English, French, German, Spanish, Italian) · `AU2J` Japan |
| Dumps | `AU2E` cartridge `4038e282` (tested) · `AU2P` cartridge `55e503c1` (tested) · `AU2J` cartridge `7b39a7b2` (tested), Virtual Console `1659af19` |
| Profile | `src/profiles.c`: the `AU2E` entry; `AU2P` and `AU2J` are variants for their logos alone. What it needs is in `src/shining_soul_ii.inc` and, shared with the first game, `src/shining_soul.inc` |
| Tests | `tests/regress/shining-soul-ii.json` (`tools/regress.py shining-soul-ii`) |
| Toggle | `none`: the Status page, or the Item page by what's open in the game (GEN-14) |
| Status | new; build 1 tried on the device on Jan 1, 2027, and changed from the owner's notes |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list shining-soul-ii`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

Your strength, skills, and experience are two steps away in START's menu. That page is what the second screen shows. Its HP, SP, and SOUL are in the same places as the ones in play, so the live ones cover them. The owner asked for this on Jan 1, 2027. [Shining Soul](shining-soul.md) works the same way.

## Rules

**SHS2-1. Logo.** The logo is the title's SHINING SOUL over its gold II, without the TM or PRESS START. Japan's has its line of Japanese under it.

**SHS2-2. In the game: the Status page.** While you play, in the castle, in town, or in a dungeon, the second screen shows the Status page from START's menu. It is taken again about once a second. The game goes on behind its menus, and a hit closes them, so in the thick of a fight a picture may come a second or two later. These are left out:
- the D-pad between STATUS and SKILL POINT
- the line of help at the bottom, and its box: the page's background is there instead, and the rest of the page is moved down to the middle of the screen

**SHS2-3. Live HP, SP, and SOUL.** They leave the game screen and take their own places on the Status page, at the same size. They follow a hit, a spell, or a charge at once, and never show on the game screen, not even for a frame as the game brings them up. Your money on the Item page and in shops, LEVEL UP!, item names, and the weapon and item boxes L and R bring up stay on the game screen.

**SHS2-4. The page stays.** In a conversation, with START's menu open, on the Item page, and in shops, the second screen keeps the last Status page, with the live HP, SP, and SOUL. So it does in a boss fight, where the game doesn't let you choose Status: strength, skills, and experience are as they were before the fight.

**SHS2-5. Your own Status page: the Item page.** While you have the Status page open on the game screen, the second screen shows the Item page from START's menu, moved to the middle in the same way. The hand and the box of words are left out. So are HP, SP, and SOUL, which are live on the game screen then. Until the Item page has been taken once, the logo is there, as in the forest at the start, where the game doesn't let you choose Item. (Until Jan 1, 2027's second test build it was always the logo.)

**SHS2-6. Fades.** When the game screen fades to black or white, and back, the second screen does too, step for step, whatever it shows. At a door the game cuts to black for about half a second, and so does the second screen. Where the game's picture is plain black without a fade (before and after the credits), the second screen goes black too. The short gaps between the credits' lines leave it as it is.

**SHS2-7. Elsewhere: the logo.** The title, the files, the story, the pictures of the land between places, scenes without the HUD, the ending, and the credits show the logo. At the start of a game, until the Status page can be opened for the first time, the logo is under the live HP, SP, and SOUL.

## How each thing is told

Almost everything is read from the display, so it's the same in every release. The one thing read from memory is the HUD's copy a frame before it's drawn (0x03005890 in the USA, 0x03005740 in Europe, 0x03005800 in Japan).

- **The HUD:** BG0's map (0x0600E000), its first two rows, columns 0 to 22. It starts with tiles 0xF001 and 0xF002.
- **A full page:** BG2CNT isn't 0x1Exx. It is 0x9A02 on the Status page (and the skills' dots, seven alike, are on BG1's map, 0x0600E800, row 5, columns 22 to 28), 0x9A01 on the Item page, 0x5E01 in the monster book.
- **Opening it:** START, LEFT, A; the Item page: START, UP, A. START's menu is a cross, and starts on Item, or on Status with points to spend. On the Item page the hand is moved till no figure is marked as what the thing under it would make it. In a boss fight LEFT and DOWN do nothing there.
- **Fades:** BLDY with every layer (BLDCNT 0x00FF black, 0x00BF white). **A door:** every layer off, or window 0 over the whole screen with nothing in it.
- **The title:** BG0 off, BG1CNT 0x1D00, DISPCNT 0x12xx.

## How it was checked (Jan 1, 2027)

- **A recorded run of the whole game** (DarkKobold's, 90 minutes, USA), from power-on through the credits to the title, with a picture of both screens every 5 seconds, all looked at, and both screens' brightness compared every 3 frames. Every moment the HUD comes on (23 times) was looked at frame by frame: it's never on the game screen.
- **All eight heroes**, from a GameFAQs file with every skill mastered and 999 HP and SP.
- **Every release and language:** Europe's five languages and Japan, from new games.

## Not covered yet

- **In the thick of a fight** the page can be some seconds old: a hit closes the game's menus, on the hidden copy too. HP, SP, and SOUL are live all the same.
- **The Colosseum and the monster book** were not played with both screens. The book is a full page, as the Item page is.
- **Multiplayer mode** (a link cable) isn't something GBA DS can play.

## For the merge

Changelog line:

- **Shining Soul II** (USA, Europe, and Japan): the Status page on the second screen while you play, with your HP, SP, and SOUL live on it instead of over the game.

Wiki, Role-playing games:

**Shining Soul II**. The Status page, with your level, experience, strength, skills, and resistances. Your HP, SP, and SOUL leave the game screen and are live on the page. With your own Status page open, the second screen shows the Item page. It fades with the game. In a boss fight the game locks its Status page, so the page waits until after it.
