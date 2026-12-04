# Harvest Moon: More Friends of Mineral Town (Bokujou Monogatari: Mineral Town no Nakama-tachi for Girl in Japan)

| | |
|---|---|
| Releases | `BFGE` USA · `BFGJ` Japan (each tried walking about from a USA battery save) |
| Dumps | `BFGE` cartridge `1736b957` (tested) · `BFGJ` cartridge `7c26672f` (tested) |
| Profile | `src/profiles.c`: the `BFGE` entry (Friends of Mineral Town's hm_compose, the same engine); variant `BFGJ` (its own logo, mfm_jpn) |
| Tests | `tests/regress/harvest-moon-more-friends-of-mineral-town.json` (`tools/regress.py harvest-moon-more-friends-of-mineral-town`) |
| Toggle | `views`, `ONPRESS`: the town map (MFM-1) and the Farm Map (MFM-7) · GEN-14 |
| Status | supported (on its branch) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list harvest-moon-more-friends-of-mineral-town`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

This is Friends of Mineral Town played as the girl, on the same engine: the same valley, the same town map, the same menus. So the second screen is Friends of Mineral Town's ([its rules](harvest-moon-friends-of-mineral-town.md), HM-1 to HM-7), rule for rule, and the profile runs its code. The rules are written out again here so this game's cases have their own, and so a difference found later changes this game's rule and not that one's.

## Rules

**MFM-1. Town map.** Walking about (on the farm, in town, in the buildings: wherever L+START opens the town map), the second screen shows the town map, the game's whole screen as it draws it, at the game screen's size: the valley with the player's head where the player is and the dog's head where the dog is, the clock box (season, day, time and today's weather) and the text box under the map. It's opened on the hidden copy twice a second (whatever the map refresh setting, unless that's quicker), so the head, the dog and the clock keep up as the player goes about, without the player opening it. With the town map already open in the game, the same, taken from it. Going from one area to the next (out of the house, a door, the road), the map is the new place's within half a second of the new area coming in.

**MFM-2. Where you are.** The text box under the map describes the part of the valley the player is in (Farm: This is your house; South Side of Mineral Town: Yodel Farm, Poultry Farm, and Blacksmith are here...): on the hidden copy the map's pointing glove is moved onto the player's head before the picture is taken, and the glove itself is left out of the picture (the map underneath showing).

**MFM-3. Last one stays.** Where the town map can't be opened (a conversation, an event, the START toolbar, the status pages, the farm map, the Diary, a shop, the night's black screen after going to bed), the last town map stays; before the first, the logo. These tries fail at once and are retried at the usual interval (twice a second), so the map comes back within half a second of the conversation, menu or night ending.

**MFM-4. Title.** On the title screen, the opening before it and the naming screens of a new game (the game's mode 0x78), the second screen shows the logo, any town map is forgotten, and no captures are tried there.

**MFM-5. Logo.** The logo is the title screen's wooden sign (sprites), whole: HARVEST MOON with its More Friends of Mineral Town ribbon and the sign's posts, without the farmer on his horse at its left (he stands in front of the sign's left edge, so his sprites are left out rather than the sign cut short), the start prompt, the girl above it and the villagers. In Japan, 牧場物語 with its furigana, the ミネラルタウンのなかまたち ribbon and its "for ガール" badge. Frame 1000 from power-on.

**MFM-6. Game screen untouched.** Nothing leaves the game screen.

**MFM-7. Farm Map (the toggle's other view, GEN-14).** With **Contextual toggle** on, a press turns the second screen from the town map to the Farm Map, and the next press back: the whole farm at once, as the game draws it, shrunk to fit the screen, with black above and below or at the sides. It's the game's own Farm Map (START, its icon bar's fourth icon) opened on the hidden copy and scrolled over its whole extent, the pieces put together; the arrows at its edges and the little heads (the player's, the dog's) are left out, as are all sprites: a picture of the farm, nothing to follow. The picture fades out while it's taken (a few seconds) and the town map comes back if it can't be (a conversation, an event, a menu open in the game). *By hand: how the stitched Farm Map looks and how long it takes on the device.*

## Not covered yet

- The mine, the Goddess spring, the beach and the places beyond the farm, the road north of it and the town's north side: the test states don't reach them. If L+START opens the town map there, MFM-1 holds; if not, MFM-3.
- Festivals and the cutscenes of the game's later years: the battery saves are on ordinary days. Expect MFM-1 where L+START works, MFM-3 where it doesn't.
- The credits after the game's ending: not reached. The last town map stays, or the logo if the game goes back to its title mode.
- Winter and rain or snow: the saves are in spring and autumn, both sunny.

## Facts about the game

For sessions working on the profile. Every fact below was checked in both releases (USA and Japan); they are Friends of Mineral Town's too ([its facts](harvest-moon-friends-of-mineral-town.md#facts-about-the-game)), which is why its code works unchanged.

- `0x02000012` (byte) the game's mode: 0x78 (120) from the opening through the title, 0x37 walking about (in the house, on the farm, with the town map open). `tools/romxref.py` finds no load of it to map (the game reads it from a base pointer): it was found by reading Friends of Mineral Town's address in both releases.
- The town map (L held, then START): the display at 0x7F40 and BG3CNT 0x1E40, as Friends of Mineral Town's. Its sprites: the glove tile 200 in palette 5, the player's head 204 in palette 6, the dog's 208 in palette 7 (the same in Japan). The map's valley is the same as Friends of Mineral Town's.
- The title: about 900 frames from power-on. Its sign is sprites in palette 0, from x 41, rows 0-95 (Japan's x 0-238, rows 0-125, the "for ガール" badge its lowest part). The farmer on his horse: tiles 784-799 in palette 7 at x 20-52, rows 60-92, and two tile-848 sprites in palette 3 beside him; the girl over the start prompt tiles 768-783 in palette 8, from row 116. Japan has the farmer too, behind its ribbon.
- Battery saves are 64 KB SRAM. The Diary (START on the title, A on Load, the slot, A, Yes) loads one; a USA save loads in the Japanese release.
- The two `.sps` saves the owner attached (`gba-ds-tests/saves/`): `BFGE-spring.sav`, year 1, Spring 11, 2:00 PM, in the house (a horse and many tools); `BFGE-autumn.sav`, a later year, Autumn 9, 6:00 AM, in the extended house (pets Chocbo, Shadow and Chicky).
- The extended house's door is the gap in the middle of its bottom wall.

## For the merge

Changelog line (New games):

- **Harvest Moon: More Friends of Mineral Town** (USA and Japan): as Friends of Mineral Town, walking about the second screen is the town map, updated twice a second, with your head, your dog's, the clock and the text saying which part of the valley you're in; the contextual toggle turns it to the whole Farm Map; in conversations, events and menus it keeps its last picture; on the title, the logo. The mine and festivals haven't been tried yet.

Wiki table row (`wiki/Supported-games.md`):

> | Harvest Moon: More Friends of Mineral Town (Bokujou Monogatari: Mineral Town no Nakama-tachi for Girl in Japan) | `BFGE` `BFGJ` | the town map, with where you are | |

Wiki section (`wiki/Supported-games.md`):

> ## Harvest Moon: More Friends of Mineral Town
>
> The USA and Japanese releases, tried on the farm, in the house and in town. The same as Friends of Mineral Town:
>
> - **Walking about,** the second screen is the **town map** (the one L+START opens), as the game draws it: your head where you are, your dog's head where your dog is, the clock with the season, day, time and weather, and the text under the map describing the part of the valley you're in. It's opened in the background in a silent copy of the game twice a second, so it follows you without you opening it; your game is never paused. The map's pointing glove is left out.
> - With the **Contextual toggle** on, a press shows the whole Farm Map instead, and another press brings the town map back.
> - In conversations, events and the game's own menus, and overnight, it keeps its last picture; on the title and the naming screens, the logo.
> - Not tried yet: the mine, festivals and the ending.
