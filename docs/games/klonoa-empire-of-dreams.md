# Klonoa: Empire of Dreams (Kaze no Klonoa: Yumemiru Teikoku in Japan)

| | |
|---|---|
| Releases | `AKLE` USA · `AKLP` Europe · `AKLJ` Japan (Kaze no Klonoa: Yumemiru Teikoku) |
| Dumps | `AKLE` cartridge `f74e1036` (tested) · `AKLP` cartridge `69492530` (tested) · `AKLJ` cartridge `b51d97de` (tested) |
| Profile | `src/profiles.c`: the `AKLE` entry |
| Tests | `tests/regress/klonoa-empire-of-dreams.json` (`tools/regress.py klonoa-empire-of-dreams`) |
| Toggle | `none`: one picture · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list klonoa-empire-of-dreams`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

The game has no status screen: START only pauses. What the player needs while playing is the wooden strip along the bottom of the screen: the hearts, the keys, the three stars, the gems and the lives. It goes to the second screen in larger pieces, over the vision's own sky.

## Rules

**KEOD-1. Logo.** The title's lettering with the words under it (KLONOA and Empire of Dreams; Japan's own lettering with its flag), without the ® or ™, the sky, PRESS START or the copyright line.

**KEOD-2. In a vision: the strip's pieces on the second screen.** In every vision (on foot, on the hoverboard, scrolling by itself, against the clock) and boss fight, the strip is shown there as three wooden planks at twice their size: the hearts with the keys (two, three in later worlds), the stars with the gems, the lives. Behind them is the vision's own sky, held still at 55% of its brightness, taken as GEN-29 says (in the last fight, whose sky is empty, the island behind it). What a vision doesn't have (the stars and gems in a boss fight, the keys) leaves plain wood, as in the game.

**KEOD-3. The game screen keeps a plain strip.** The strip stays at the bottom of the game screen with nothing on it: the levels are drawn only down to its top edge, so without it 16 rows would be empty. Its wood and ends are the game's own.

**KEOD-4. The pause.** START's menu stays on the game screen; the second screen keeps its last picture.

**KEOD-5. Logo elsewhere.** The title, the menus, the world map, the story, the picture of a vision before it starts (with the vision's name on the strip) and its notices: the logo. *Known: the title's demo of a vision, played by the game, shows the planks as play does.*

**KEOD-6. Fades.** The whole second screen fades with the game to white or black, and back.

## Addresses and how it was checked

The strip is BG0's rows 18-19 (map 0x0600E000), window 0 over rows 144-159 (WIN0V 0x90A0, WININ's low byte 0x21); its wood is palette 14, what is on it palettes 12 and 13. A vision has BG0CNT 0x1C43, the pause 0x1C40. A vision's own picture before it starts has its name where the first heart is, whose second tile is wood. A whole recorded run on Japan's release (dogindagrass, inconsistent and Tompa's 100%, 1:16:42, matched read for read: 273,066 of 273,066) was played in the app to the end and looked through every 25 seconds.

## Not covered yet

- The title's demo (KEOD-5) isn't told from play.

## For the merge

Changelog line:

- **Klonoa: Empire of Dreams** (USA, Europe, Japan): your hearts, keys, stars, gems and lives on the second screen, on the game's own wooden planks over the vision's sky.

Wiki, Supported games:

**Klonoa: Empire of Dreams (Kaze no Klonoa: Yumemiru Teikoku in Japan)**. The game has no status screen: START only pauses. What the player needs while playing is the wooden strip along the bottom of the screen: the hearts, the keys, the three stars, the gems and the lives. It goes to the second screen in larger pieces, over the vision's own sky.
