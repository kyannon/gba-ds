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

The game has no status screen: START only pauses. What the player needs while playing is the wooden strip along the bottom of the screen: the hearts, the keys, the three stars, the gems and the lives. The hearts, keys, stars and gems go to the second screen in larger pieces, over the vision's own sky; the strip on the game screen says which vision this is and how many lives are left.

## Rules

**KEOD-1. Logo.** The title's lettering with the words under it (KLONOA and Empire of Dreams; Japan's own lettering with its flag), without the ® or ™, the sky, PRESS START or the copyright line.

**KEOD-2. In a vision: two planks on the second screen.** In every vision (on foot, on the hoverboard, scrolling by itself, against the clock) and boss fight, what was on the strip is shown there on two wooden planks of the same width, each with the strip's carved ends, at twice their size: the hearts with the keys (two, three in later worlds) on the upper one, the stars with the gems on the lower one, each centred on its plank. Behind them is the vision's own sky, held still at 55% of its brightness, taken as GEN-29 says (in the last fight, whose sky is empty, the island behind it). What a vision doesn't have (the stars and gems in a boss fight, the keys) leaves plain wood, as in the game.

**KEOD-3. The strip on the game screen: the vision's name and the lives.** The strip stays at the bottom of the game screen, since the levels are drawn only down to its top edge. On it is the vision's name as the pause's Select Vision writes it (VISION 1-1, BOSS in a boss fight), taken once in each vision from the hidden copy, in the middle of its dark board and without the gems counted beside it (they are on the second screen), and the lives as they are now. *A vision against the clock has no Select Vision in its pause: the wood is plain there, with the lives. The same till a boss's upside-down world ends, when the fight is started in it.*

**KEOD-4. The pause.** START's menu is on the game screen, and the strip stays as it was in play while its lines are chosen; the second screen keeps its last picture.

**KEOD-5. Logo elsewhere.** The title, the menus, the world map, the story, the picture of a vision before it starts (with the vision's name on the strip) and its notices: the logo. *Known: the title's demo of a vision, played by the game, shows the planks as play does.*

**KEOD-6. Fades.** The whole second screen fades with the game to white or black, and back.

**KEOD-7. Reading a sign.** While a sign's instructions are on the game screen, both screens stay as they are in play: the vision's name and the lives on the strip, the two planks on the second screen, neither darkened with the scene round the sign. *A state loaded while a sign is open shows the logo till it's closed.*

**KEOD-8. With the full screen patch: nothing on the game screen but the level.** With the patch from the patch collection on (GEN-42), the levels are drawn down to the last line of the game screen, and no strip is on it. The strip as KEOD-3 has it, the vision's name and the lives, is along the bottom of the second screen instead, at the game's own size, and the two planks of KEOD-2 are above it. Fades, the pause and signs are as KEOD-4, 6 and 7 say. Without the patch nothing changes. *A newer version of the patch needs no change in GBA DS, as long as it keeps to "What the patch promises" below.*

## What the patch promises

GBA DS looks for the marker (docs/FULLSCREEN.md) and nothing else, so it doesn't matter which version of the patch it is. The patch must:

1. Carry the marker with 0 for the BG0CNT, and in its second word the address of the strip's map as the game writes it: two rows of 32 cells, a halfword each. The game's own buffer is at `0x03000D80` in all three releases, and is copied to video memory from there. The patch changes only what reaches video memory. 0 there means the strip is still in video memory, at `0x0600E480`.
2. Keep the strip's tiles in video memory, and palettes 12 to 14.
3. Keep window 0 over rows 144-159 (`WIN0V` 0x90A0) wherever the game has it. What that window shows (`WININ`) is the patch's to change.

## Addresses and how it was checked

The strip is BG0's rows 18-19 (map 0x0600E000), window 0 over rows 144-159 (WIN0V 0x90A0, WININ's low byte 0x21); its wood is palette 14, what is on it palettes 12 and 13. A vision has BG0CNT 0x1C43, the pause 0x1C40. A vision's own picture before it starts has its name where the first heart is, whose second tile is wood. A whole recorded run on Japan's release (dogindagrass, inconsistent and Tompa's 100%, 1:16:42, matched read for read: 273,066 of 273,066) was played in the app to the end and looked through every 25 seconds. Select Vision (the pause's third line, not in a timed vision) writes the vision's name on the same strip; it was checked against the vision played through the whole recorded run. A sign: BG0CNT 0x1C40 as in the pause, WININ's low byte 0x01 (no blending in the strip's window), window 1 the opening paper; as it closes, BLDY lights the scene again.

How KEOD-8 was checked: every probe of the profile read both ways, from video memory and as with the patch, at every frame of the recorded run (275,107 frames, Japan). They agree but for 77 frames, all in a fade's full black or white, where the game's own buffer is a frame ahead of the screen, and the pause, which counts as a sign there (both are held). The cases use a stand-in for the patch (the fixtures' `patches/klonoa-stand-in/`), which takes the strip off the game screen and fills in none of the levels: when the patch is made, it takes the stand-in's place in the cases, and their goldens are approved again.

For whoever makes the patch: the strip reaches video memory in two routines, a vision's (ROM `0x9DE`) and a boss's (`0xCE6`), the same in all three releases, and once more for a single frame as the pause or a sign comes up (USA `0x39F7E`, `0x3A3A4`). The picture of a vision before it starts goes through the first routine too, and keeps its strip.

## For the merge

- Changelog: Klonoa: Empire of Dreams: ready for its full screen patch. With it on, the levels fill the whole game screen, and the vision's name and the lives move to the second screen with the rest. (Hold this line until the patch is in the collection.)

## Not covered yet

- The title's demo (KEOD-5) isn't told from play.
