# Gunstar Super Heroes (Gunstar Future Heroes in Europe)

| | |
|---|---|
| Releases | `BHGE` Gunstar Super Heroes (USA) · `BGXJ` Gunstar Super Heroes (Japan) · `BHGP` Gunstar Future Heroes (Europe): the same screens and registers; Japan has its own code |
| Dumps | `BHGE` cartridge `7cd86b02` (tested) · `BGXJ` cartridge `6d4307f7` (tested) · `BHGP` cartridge `8c541d13` (tested) |
| Profile | `src/profiles.c`: the `GSH_PROFILE` entries, one per release for its title's timing (`gsh_compose`) |
| Tests | `tests/regress/gunstar-super-heroes.json` (`tools/regress.py gunstar-super-heroes`) |
| Toggle | `none`: one picture |
| Status | on its branch (`game/gunstar-super-heroes`), first side build Dec 16, 2026 |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list gunstar-super-heroes`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

The game is a run-and-gun: its HUD is a bar along the top of the screen (the player's health, the three weapon slots with their icons and the bar between them, the score). The HUD is what moves to the second screen, so the stage gets the whole game screen (the owner's request, Dec 16, 2026). Behind the HUD there is nothing the game would show, so it sits on the pause screen's own blue, the screen the game shows the same HUD over when paused, with the logo in the blue under it.

## Rules

**GSH-1. Logo.** The logo is the title's GUNSTAR SUPER HEROES plaque (GUNSTAR FUTURE HEROES in Europe), BG2, taken as it turns to face the player, at the moment it's closest to square (its top as wide as its bottom: 184 frames after the last START past the opening; the owner's request, Dec 16, 2026), without the burning stage round it.

**GSH-2. In a stage: the HUD off the game screen.** While a stage is played, in each of its areas (the first stage's second and third areas too, past the first moving left: the owner's note, Dec 17, 2026, found the HUD back on the top screen there), the HUD's top 15 rows (BG0: health, the weapon slots and their bar, the score; with the weapons' icons, sprites) leave the game screen and go to the second screen, where the game draws them, at the top. The rest of BG0, the stage's far background, stays on the game screen. The rows the HUD leaves on the game screen show, where the game draws its far scenery on the HUD's own layer below the HUD (the first area's sky and the ally's dropship), that scenery continued up to the top (the owner's note, Dec 17, 2026: it was cut off at the HUD's old place); none of the other layers, which the HUD covered on the GBA: what they hold there is the rows the game fills as its camera goes, often garbage (the owner's bug report, Dec 18, 2026: girders in a later area). Where nothing is continued those rows are black. While the game fades into and out of the pause screen the HUD stays on the second screen; on the pause screen itself its HUD rows are the pause screen's own.

**GSH-3. Behind the HUD: the pause screen's blue and the logo.** *An exception (the owner's request, Dec 16, 2026).* The second screen behind the HUD is the pause screen's own background, taken on the hidden copy: its blue, the PAUSE and menu bars painted over in the blue itself, the lines along its bottom kept; and in the blue between the HUD and those lines, the logo, centred, made smaller if it doesn't fit there. The HUD is live over it.

**GSH-4. Off a stage: the logo.** On the title and its menus, the stage cards, the story's scenes, the conversations inside a stage (its GUNSTAR SUPER HEROES banner along the bottom stays on the game screen: the owner's bug report, Dec 18, 2026), the results and the moment between a stage's areas, the second screen shows the logo; the HUD and the blue come back as play goes on.

**GSH-5. Paused: the second screen fades to black.** From the moment the player presses START in a stage, as the game screen fades into the pause screen, the whole second screen (the HUD and the blue with the logo) fades to black and stays black while the pause screen is open (it has the HUD too); it comes back as the pause screen closes (the owner's request, Dec 17, 2026; until then the pause showed the logo). A state saved paused comes up black.

## Addresses

The game's mode byte, `0x020291B0` (USA and Europe; Japan `0x020291A0`): `6` playing a stage, `7` the pause screen coming up (the game fading out), `8` open, `9` closing, `5` play coming back, `4` between a stage's areas, `0` the title, the stage select and the story's scenes. A conversation inside a stage keeps `6`; the game turns its sprite window on for it (DISPCNT `0x8000`), so that counts as not playing. Found by comparing play, pause and the other screens in the first stage's three areas; BG0CNT, used before, changes from area to area (`0x1B03`, `0x1B08`, `0x9802` in the first stage), while BG0 is always the HUD's layer (and the pause screen's). The weapons' icons are sprites from tile 600, priority 0, at x 40-160 in the top 12 rows (the boss's top, also up there, is from tile 384). The pause screen's blue is painted from row 15 to row 141; the lines along its bottom are from row 142.

## Not covered yet

- Stages past the first (the bosses' rooms, the vehicle and shooter stages): the mode byte is taken to mean the same there; the first stage's three areas are tried (`us-area2`, `us-area3`), in the USA only.
- Europe's HUD has its own layout (a heart for PLAYER): only the first stage is tried.

## For the merge

Changelog line (New games):

- Gunstar Super Heroes (Gunstar Future Heroes in Europe): in a stage, the HUD on the second screen over the pause screen's blue, with the logo under it, and the stage on the whole game screen.

Wiki section (Supported games):

### Gunstar Super Heroes

In a stage, the HUD (health, weapons, score) moves to the top of the second screen, over the pause screen's own blue with the game's logo in it, and the stage takes the whole game screen. Pausing fades the second screen to black until you go on playing. On the title, the stage cards and in the story's scenes it shows the logo. Gunstar Super Heroes in the USA and Japan, and Gunstar Future Heroes in Europe.

Exception for Philosophy's list: Gunstar Super Heroes' HUD on the second screen over the pause screen's blue, its bars painted out and the logo in the blue, made smaller if it doesn't fit there.

## How the states were made

All from power-on in the harness, START every 100 frames (Europe: English first) into the first stage, RIGHT held a second: `stage1`, then START: `paused`. In the USA also `title` (the plaque settled), `stage-select` (EARTH's card) and `story` (the scene before the stage), and from `stage1`, LEFT and B held 40 frames at a time: `area2` (after 30 of them, the second area's orb room) and `area3` (after 50, the factory).
