# Klonoa 2: Dream Champ Tournament (Kaze no Klonoa G2: Dream Champ Tournament in Japan)

| | |
|---|---|
| Releases | `AN6E` USA · `AN6J` Japan (Kaze no Klonoa G2: Dream Champ Tournament) |
| Dumps | `AN6E` cartridge `8bd23a7f` (tested), Virtual Console `766c7f9a` (tested) · `AN6J` cartridge `8d98dc2c` (tested), Virtual Console `b5c65079` |
| Profile | `src/profiles.c`: the `AN6E` entry |
| Tests | `tests/regress/klonoa-2.json` (`tools/regress.py klonoa-2`) |
| Toggle | `none`: one picture · GEN-14 |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list klonoa-2`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## What the second screen is for

The same as for [Klonoa: Empire of Dreams](klonoa-empire-of-dreams.md), whose layout this follows. The game has no status screen: START only pauses. What the player needs while playing is the wooden strip along the bottom of the screen: the hearts, the sun stone, the three stars, the gems, and the lives. The hearts, sun stone, stars, and gems go to the second screen in larger pieces, over the vision's own sky. The strip on the game screen says which vision this is and how many lives are left.

## Rules

**KDCT-1. Logo.** The title's lettering with the words under it (KLONOA 2 and Dream Champ Tournament; Japan's own lettering), without the ®, the star behind the 2, the sky, PRESS START, or the copyright line.

**KDCT-2. In a vision: two planks on the second screen.** In every vision (on foot, swimming, flying, against a rival, against the clock) and boss fight, what was on the strip is shown there on two wooden planks of the same width, each with the strip's ends, at twice their size. The hearts and the sun stone with its wings are on the upper one, the stars and the gems on the lower one. Each is centred on its plank. Behind them is the vision's own sky, held still at 55% of its brightness, taken as GEN-29 says. What a vision doesn't have (the stars, in a flying vision) leaves plain wood, as in the game.

**KDCT-3. The strip on the game screen: the vision's name and the lives.** The strip stays at the bottom of the game screen, since the sky is drawn only down to its top edge ("What is behind the strip" below). On it are the vision's name as the world's map writes it (VISION 1-1, VISION EX-5, VS GANTZ), in the middle of its board and without the gems, sun stone, and rank beside it, and the lives as they are now. The name is taken once in each vision from the hidden copy, through the pause's Select Vision. Till then the wood is plain. *In the last fight, against Garlen, the wood stays plain: the map never writes his name on its board.*

**KDCT-4. The pause.** START's menu is on the game screen, and the strip stays as it was in play while its lines are chosen. The second screen keeps its last picture.

**KDCT-5. Logo elsewhere.** The title, the menus, the world map and each world's map (with its own strip, and its hints), the results, the Dream Gallery, the story, and the credits: the logo. The results have it from their first frame.

**KDCT-6. Fades.** The whole second screen fades with the game to white or black, and back. So does the strip on the game screen, the name too. The game fades in two ways, by the display's brightness and by its colours, and both are followed.

**KDCT-7. Nagapoko's hints.** While a hint is on the game screen (Up beside Nagapoko), both screens stay as they are in play: the vision's name and the lives on the strip, the two planks on the second screen, neither darkened with the scene round the hint.

**KDCT-8. A life lost.** As the scene darkens, and through VISION OVER and its choice when it was the last one, the planks stay, with the hearts all lost, and the strip stays with its name.

## What is behind the strip

Looked at on Jan 1, 2027, to see whether the strip could just be taken off. It can't. The lowest views that the recorded run has of 134 rooms (249 pictures, Japan) were drawn with the strip's window gone:

- **The sky** (BG0) has no picture there in any vision: its rows 18 and 19 are the strip itself, and it never scrolls. About 39% of those 16 lines would be empty. Only the flying visions have a sky on another layer.
- **The ground** (BG1 to BG3) mostly goes on to the last line. By a rough measure, it stops at the strip's top edge over more than 3% of the width in 32 of the 134 rooms.
- **Door markers** (yellow number tiles) are in those rows in some rooms, 1-3, 1-5, 1-9, 2-2, 2-5, 3-3, 5-2, and 5-5 among them.

A full screen patch like Klonoa: Empire of Dreams' (KEOD-8) would be needed.

## Addresses and how it was checked

The strip is rows 18 and 19 of BG0's map, which is at 0x0600E000, or 0x0600F800 in a flying vision: BG0CNT says which. Window 0 is over rows 144-159 (WIN0V 0x90A0). In play its cells are all in palettes 13 and 14, its two end cells are each other's mirror, and so are the sun stone's wings (columns 7 and 12). On a map, the name's board is in palette 12, and for a few frames as the map loads it has neither board nor wings.

A hint lets BG1 and BG3 into the strip's window too. The pause and a hint darken the scene and not the strip, by that window or by leaving BG0 out; a fade takes both. The fade by colours raises all 512 to white together, and often stops a step or two short of the scene's own colours for a whole room, which isn't a fade.

| | USA | Japan |
|---|---|---|
| Vision, world, room (a byte each) | `0x03004CAC` | `0x03004CBC` |
| The camera, x and y (a halfword each) | | `0x03004060` |

The world is 6 in the fight against Garlen, which is all the profile reads of these. The flying visions are 3-4 and 4-4. A vision's number 9 is a world's last, 10 its EX vision.

A whole recorded run on Japan's release (55 minutes, matched read for read: 208,975 of 208,975) was played in the app to the credits and looked through every 5 seconds, and every 6 frames for fades that one screen has and the other doesn't. The USA release was played from power-on into Vision 1-1, and from a finished save into EX-5 and both of the last fights.

## Not covered yet

- Japan's Virtual Console dump: not had. The USA's was played in EX-5.
- The USA's flying visions, and its other worlds: the same code as Japan's, not played.

## For the merge

Changelog line:

- **Klonoa 2: Dream Champ Tournament** (USA, Japan): your hearts, sun stone, stars, and gems move to the second screen, larger, on the game's own wooden planks, as in Klonoa: Empire of Dreams. The strip left on the game screen shows the vision's name and your lives.

Wiki (`wiki/Moved-HUD-games.md`, after Klonoa: Empire of Dreams):

- **Klonoa 2: Dream Champ Tournament** | USA `AN6E`, Japan `AN6J` (*Kaze no Klonoa G2: Dream Champ Tournament*) | Your hearts, sun stone, stars, and gems move to the second screen, larger, on the game's own wooden planks. The strip left on the game screen shows the level's name and your lives.
