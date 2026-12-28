# Driv3r

| | |
|---|---|
| Releases | `B3RE` USA · `B3RP` Europe (five languages) |
| Dumps | `B3RE` cartridge `6c66cfbe` (tested) · `B3RP` cartridge `b617b354` (tested) |
| Profile | `src/profiles.c`: the `B3RE` entry (`B3RP` a variant: `dr3_eur`) |
| Tests | `tests/regress/driv3r.json` (`tools/regress.py driv3r`) |
| Toggle | none |
| Status | in testing (branch `game/driv3r`) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list driv3r`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

The simplest thing works here: START's map of the whole city, opened on the hidden copy. It opens in under 20 frames, anywhere in play, and it has everything the round minimap has and more: your arrow, the mission's M, the enemies, the checkpoints. So the minimap leaves the game screen (the owner's request, Dec 27, 2026). In a car the game screen gains a felony or damage bar at the top centre and missions add a clock and a count there; you act on those, so they stay.

## Rules

**DR3-1. Logo.** The game has no title screen: the logo is the yellow flash with DRIV3R on it from the corner of the first menu after a new game's name, cut to a band along the lettering.

**DR3-2. The city's map.** While you play, on foot, driving, at sea or indoors, the second screen shows START's map of the city as the game draws it, centred on you, with your arrow and every mark on it (the mission's M, the enemies, the checkpoints), without CONTINUE, its yellow corner and the button prompts. It is taken again about every second.

**DR3-3. No minimap.** The round minimap at the top right, its compass mark and its dots leave the game screen while you play, from the first frame of a place loading or a pause ending, also while it slides in from the right as a level starts: the city's map says the same.

**DR3-4. What stays.** The health bar, a chase's felony bar, a target's bar, the clock and the counts, the weapon, the words that scroll across the screen and the yellow arrows stay on the game screen.

**DR3-5. Paused.** With the game's own map open (START), the second screen keeps the last map, so for that moment the same map is on both screens (an exception: the owner's choice, Dec 27, 2026). It's kept through the black between, too.

**DR3-6. Logo elsewhere.** The companies, the games' list, the menus, the story's films, saving and the credits show the idle logo, a third of a second after they come up. The map is back a third of a second after play is.

**DR3-7. One screen.** With `layout = single` there is no second screen, and the minimap stays where the game draws it.

**DR3-8. The crosshair.** The game goes from one picture to the next through a crosshair closing on the middle of the screen and opening again, over black. The second screen fades to black and back with it.

## How it's told apart

The game keeps no word that says which screen is up (looked for over 110 moments of the whole game). What does is its 3D engine: code it copies into IWRAM to play, and out again for its map, the films and the menus. The first word of its drawing loop, `0x03007818`, is `0xE2123004` while it's there, the same in both releases. The city's map is a mode 4 picture whose marks are sprites in palette 2 (tiles 936-951); CONTINUE and its corner are palettes 0 and 1. The films are mode 3 pictures. The minimap is one rotated 64x64 sprite (palette 0) at 174,2, its compass mark a rotated 16x16 one (palette 1), its dots 8x8. While words scroll across (8x16 sprites), the game takes the minimap off by itself.

## Not covered yet

- Europe's release past its first mission's start.
- A game over, and Take a Ride and the driving games after the story.

## Exceptions

- DR3-5: with the game's own map open, the same map is on both screens (the second one keeps what it showed rather than going idle for a moment).

## For the merge

Changelog line (New games): "**Driv3r** (USA, Europe): the map of the city that START opens is on the second screen while you play, with your arrow, the mission's mark, the enemies and the checkpoints. The round minimap leaves the game screen."

`wiki/Supported-games.md`, the table: `| Driv3r | `B3RE` `B3RP` | the map of the city | |`

Its section:

### Driv3r

While you play, the second screen shows the map of the city that START opens. It has your arrow, the mission's mark, the enemies and the checkpoints, and it follows you about every second. The round minimap leaves the game screen, since the map says the same.

While you have the game's own map open, the second screen keeps the last map. The logo shows in the menus and during the story's films.

`docs/games/README.md`, the table: `| [Driv3r](driv3r.md) | DR3 | `B3RE` + 1 |`
