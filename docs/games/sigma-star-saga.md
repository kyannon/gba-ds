# Sigma Star Saga

| | |
|---|---|
| Releases | `B3GE` USA and Europe (one release, in English) |
| Dumps | `B3GE` cartridge `a8b80a7c` (tested) |
| Profile | `src/profiles.c`: the `B3GE` entry |
| Tests | `tests/regress/sigma-star-saga.json` (`tools/regress.py sigma-star-saga`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | in development (first test build Dec 27, 2026; changed after the owner's device test, Dec 28, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list sigma-star-saga`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

Sigma Star Saga is two games in one: on foot it's an adventure on five planets, with a map on SELECT; and at any moment Recker is called up to a ship for a shooting battle. On two screens the map would stay up while walking, and the battle's figures (health, bombs, the gun's emblem, the experience to the next level) would leave the picture free for the shooting (Philosophy 1 and 2). In a battle they are twice their size over that battle's own sky (GEN-29), as in Gunstar Super Heroes.

## Rules

**SSS-1. Logo.** The logo is the title screen's lettering, SIGMA STAR SAGA, without the picture behind it.

**SSS-2. Shooting battles: the figures over the sky.** In a shooting battle, HP and BOMB, the emblem of the gun in use and NEXT are on the second screen, twice their size, over that battle's own sky and far scenery, held still and darkened, without the ground, the ships or any fire. They aren't on the game screen (SSS-9).

**SSS-3. On foot: the figures, and the area map under them.** While Recker is on foot, on a planet or in a starbase, the strip of figures (HP, BOMB, the gun's emblem and NEXT) is at the top of the second screen instead of the game screen (SSS-9): its 16 rows, with one black row above them and one below. Under it, moved down by those 18 rows, is the map screen SELECT opens (the owner, Dec 28, 2026): the rooms, the one he is in lit, the name of the planet, and the items he has. Taken out: the corners round the item chosen, the L and R and the Weapon Select sign with its button. What the move pushes off the bottom is the box for an item's description, always empty here. It is taken again when he changes place, and about once a second.

**SSS-4. The last picture stays through talk and pauses.** While people talk, and while the game is paused, the second screen keeps the map from just before and the strip, also while a box says the game is saving.

**SSS-5. The player's own map: the logo.** While the map is open on the game screen, the second screen shows the logo, and the map again as it closes, coming up with the game screen.

**SSS-6. The logo elsewhere.** From power-on through the title and the saved games, the story, a planet's name and the end of a game, the second screen shows the logo. The map of the game before never stays there.

**SSS-7. What has to be dodged stays.** Enemies, their fire and everything else on the battlefield stay on the game screen. Nothing but the strip of figures moves.

**SSS-8. The second screen fades with the game screen.** When a battle is lost, the figures and the sky go slowly to white with the game screen, and the logo comes out of the white as GAME OVER does. When a battle is won, they go to black as STAGE CLEAR stands on black, and through the flash of white after it, step for step (the owner, Dec 28, 2026). When the player's own map opens or closes, the second screen goes to black and comes back with the game screen, in the same steps.

**SSS-9. What's behind the strip shows in its place.** The top 16 rows of the game screen, where the strip was, show what the game has there: the sky, the ground, the enemies and their fire, in battles and on foot (the owner, Dec 28, 2026). The strip never shows on the game screen for a moment either.

## Addresses

- **`0x03001630`** (a byte) the game's screen: `0x04` to `0x09` and `0x11` to `0x17` on foot, one for each planet or starbase; `0x84` a shooting battle; `0x8F` the map; `0x00`, `0x0A` to `0x0E` and `0x1A` the makers' logos, the title and the saved games; `0x1E` to `0x23` a planet's name; `0x97` the story's running text.
- **The strip of figures:** BG3 with BG3CNT = `0x1B08`, rows 0 to 15. In most places the layer is on for those lines alone, so DISPCNT, as the frame ends, doesn't tell.
- **Fades (SSS-8):** by the palette. Palette entry 241 is white and entry 255 black in every place: 241 going dark is a fade to black (the ship and STAGE CLEAR stay lit), 255 rising is a fade to white. Off the strip's screens, the whole palette rising to white. On the player's own map and between it and walking, by the brightest colour of the palette, white while nothing fades.
- **Behind the strip:** BG0 to BG2 and the sprites are drawn there all along. BG3, where it's the farthest scenery (the first battle's sky, the forest's and the sand's ground, the starbases' stars), is the strip's for rows 0 to 15 and set again for row 16: those rows are drawn again with row 16's registers (`hud.rowsUnder`).
- **While it's saving,** BG3CNT is 0 and the strip is put away.
- **The battle's sky:** BG1 to BG3 from row 16 down; BG0 is the ground the ship can hit.
- **The map screen:** `0x8F` with BG0 and BG3 on. The room he is in blinks: the brightest picture of one blink is taken. BG3 has the running text.
- `0x02` written to the screen's byte opens a menu left in by the developers, with every place in it: how the states in later places were made.
- `0x03007730` = 0 ends a battle won. `0x03002799` = `0xE8`: no harm in a battle.

## Not covered yet

- **Bosses,** and the battles after the first five skies.
- **Later places were reached through the developers' menu,** not by playing there. Their maps show the rooms of a new game.
- **The endings.**
- **Sigma Star Saga DX,** the 2020s release on modern systems, is another ROM and isn't supported.

## For the merge

Changelog, under New games: **Sigma Star Saga**: on foot, the second screen shows the area map with your health, bombs, gun and experience above it; in a shooting battle, those figures, twice as big, over the battle's own sky.

Wiki, `Supported-games.md`:

### Sigma Star Saga

USA and Europe. On foot, the second screen shows HP, BOMB, your gun's emblem and NEXT, and under them the map that SELECT opens. In a shooting battle it shows the same figures twice as big, over that battle's sky. The game's scenery fills the strip's place on the game screen. The second screen fades to white or black with the game. While people talk or the game is paused, the last picture stays. While you have the map open yourself, and on the title and story screens, it shows the logo.
