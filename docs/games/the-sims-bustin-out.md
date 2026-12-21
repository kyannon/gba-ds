# The Sims Bustin' Out

| | |
|---|---|
| Releases | `ASIE` USA and Europe (English, Dutch, French, German, Italian, Spanish; a language list at power-on), and its USA Rev 1 · `B4PJ` Japan (The Sims, the same game: its header's title is THE SIMS ADV, as ASIE's) |
| Dumps | `ASIE` cartridge `abaf519c` (tested), Rev 1 `d1183501` (tested) · `B4PJ` cartridge `89956199` (tested) |
| Profile | `src/profiles.c`: the `ASIE` entry (`tsb_virt`: the game's screen byte, wherever the release keeps it); `B4PJ` is a variant of it (`tsb_jpn`: its title) |
| Tests | `tests/regress/the-sims-bustin-out.json` (`tools/regress.py the-sims-bustin-out`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | on its branch, `game/the-sims-bustin-out` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list the-sims-bustin-out`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

The Sim walks the lots of SimValley (the farm, the town, the houses inside and out) from above, with its needs, money and clock in the HUD. SELECT pauses, and the pause menu's first choice, **Show Map**, opens a map of the town: the lots drawn as the game draws them from above, the view on the lot the Sim is on, with a little Sim bobbing on it. On that map the D-pad picks another lot to go to.

- **The town map (Philosophy 2, 3).** The owner's ask: the map always up on the second screen while it's there to be had. It's the game's own screen, opened on the hidden copy, so nothing is drawn for it.
- **The title and menus, the logo (Philosophy 2).**

## Rules

**TSB-1. Logo.** The logo is the title's lettering: in the USA and Europe The Sims Bustin' Out with its house and ™, in Japan The Sims with ザ・シムズ under it; without PRESS START, and without the dark red, purple and blue glow the title paints the lettering into (cut out by its shape: `tools/make_logo_masks.py`, sims). USA and Europe: English chosen on the language list (A at frame 300), taken past EA's and Maxis's screens at frame 1600. Japan: no language list, taken at frame 1500.

**TSB-2. In the world: the town map.** While the Sim is in the world (outdoors or in a house), the second screen shows the town map that SELECT's Show Map opens, as the game draws it: the town from above, the view where the game puts it for the lot the Sim is on, and the little Sim that marks it (the game's own marker, kept; taken at one of its bobs). It's taken on the hidden copy (SELECT, then A), at once when the game starts and then at every refresh, so a move to another lot shows within a refresh.

**TSB-3. The logo elsewhere.** Before the first map, at the title, on the language list, in Create-a-Sim and the other menus before a game, the second screen shows the logo, idle; from the title and Create-a-Sim on, the last map is dropped. Anywhere else the game can't open its map (any screen of its own other than those in TSB-4), the logo too, the map kept for when the Sim is back in the world.

**TSB-4. Within play: the map stays.** In moments inside play where the game won't open its map (an object's menu of actions, a conversation), and while the game's own pause menu or its own map is up on the game screen, the second screen keeps the last map: the Sim is still where it showed. Loaded straight into one of those, with no map yet, it's the logo until the Sim is back in the world.

**TSB-5. Every release.** The USA and Europe release, its USA Rev 1 and Japan's The Sims show the same: the game's screen byte is at 0x03004350 in the first, 0x03004340 in the other two (the header's version byte, 1 in Rev 1, and the code: `tsb_virt`).

## Exceptions

None: the map is the game's own screen, as the game draws it.

## Addresses

- **The game's screen** (`tsb_virt`): a byte at 0x03004350 (USA and Europe), 0x03004340 (USA Rev 1, Japan; found with `tools/romxref.py`): 1 playing (outdoors and in), 2 an object's menu of actions (Turn On...), 11 the pause menu, 12 the title, 15 a conversation, 19 Create-a-Sim, 22 the map. Checked over 300 random moves on the farm and in Uncle Hayseed's house (1, 2 and 15 only), and in the pause menu and the map in each release.
- **The map**: video mode 0, BG0 to BG2 the town (its pieces over three layers), the marker a sprite (11x17, bobbing); the view moves with the lot the Sim is on, and with the D-pad as another lot is picked, so it's known by the screen byte alone, not by fixed pixels.
- **The pause menu**: SELECT, Show Map chosen at first (A opens the map, B closes it).
- **The title**: DISPCNT 0x1540, BG2 the lettering in its glow, BG0 PRESS START.

## Not covered yet

- **The other lots and neighbourhoods**: every state is on the farm, the first lot (a new game). The map's view on another lot is expected to be the game's own as on the farm (TSB-2).
- **Mini-games, jobs, driving between lots, the ending**: not reached; where the screen byte is something else there, the logo (TSB-3).
- **Europe's other languages**: only English tried (the map has no words).
- **The GameCube link (GCN Link)**: not tried.

## For the merge

Changelog line: "**The Sims Bustin' Out** (and The Sims in Japan): the town map from the pause menu's Show Map is always up on the second screen while you play."

Wiki section (`wiki/Supported-games.md`):

### The Sims Bustin' Out

While your Sim is out and about, indoors or out, the second screen shows the town map that Show Map opens from the pause menu, with your Sim marked on it, kept up to date as you go. It stays through conversations, an object's menu and the game's own pause. At the title, Create-a-Sim and the menus, the game's logo. Works in the USA and European release (and the USA's Rev 1) and in Japan's The Sims.
