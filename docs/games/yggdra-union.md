# Yggdra Union: We'll Never Fight Alone

| | |
|---|---|
| Releases | `BYUE` USA · `BYUP` Europe · `BYUJ` Japan (Yggdra Union) |
| Dumps | `BYUE` cartridge `84b5666c` · `BYUP` cartridge `2931d6a8` · `BYUJ` cartridge `bf53a3d2` |
| Profile | `src/profiles.c`: the `BYUE` entry (all three) |
| Tests | `tests/regress/yggdra-union.json` (`tools/regress.py yggdra-union`) |
| Toggle | `views`, `HELD`: the unit's status and the turn's card (YU-2, YU-4), both taken together · GEN-14 |
| Status | in development (first test build Dec 27, 2026) |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list yggdra-union`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

A turn is planned with the cursor: over each unit in turn, looking for a fight that can be won. What decides it (morale, the four figures, what the unit is good and bad at, what it carries) is on the unit's Status page, three presses away in the Unit List. A two-screen GBA would show it for the unit under the cursor (Philosophy 1 and 2), as in Fire Emblem. The page is shown as the game draws it (3 and 4). The turn's card matters too, but it is the same for the whole turn, so it's the toggle's other view.

## Rules

**YU-1. Logo.** The logo is the title screen's lettering and silhouette, without the picture behind them, the choices or the copyright line. Japan's has its own letters under the name.

**YU-2. The unit under the cursor: its Status page.** While the player moves the cursor on the battlefield, the second screen shows the Status page of the unit under it, whole, for the player's units and the enemy's. It changes within a second or so of the cursor stopping on another unit, and at once for one looked at just before. It has the unit's morale and item of that moment.

**YU-3. Nothing under the cursor: the last one stays.** With the cursor on empty ground, the second screen keeps the last unit's page.

**YU-4. The turn's card is behind the toggle.** With the contextual toggle on, a press turns to the page of the card played this turn (its power, moves, skill and who can use it), and another back to the unit. Moving the cursor to another unit brings back the units' pages, that unit's first.

**YU-5. The last picture stays through fights, the enemy's turn and talk.** While a unit is moved or a union is formed, while two sides fight, through a fight's result and the enemy's turn, in the main menu, and while people talk in the middle of a battle, the second screen keeps the picture from just before.

**YU-6. The logo elsewhere.** On the title, in the story and the talk before a battle, while the cards for a battle or the turn's card are chosen, in the main menu's full-screen lists, and from the items and cards won after a battle through saving to the next one, the second screen shows the logo.

**YU-7. Game screen untouched.** The game screen is the game as it draws itself: the morale bars, the skill's gauge and the aggression a fight is steered with stay there.

## Addresses

USA and Europe the same; Japan's in brackets.

- **`0x03004908`** (`0x03004874`) the turn's card: +0 its skill's sort (0 for the enemy's), +1 the moves left, +2 its power (a halfword), +4 its number: 0 from the start of a battlefield until the first card is played, and kept until the next one.
- **`0x0300493C`** (`0x030048A8`) the unit under the cursor, as the address of its place in the table below; 0 for none. The enemy's turn moves it too.
- **`0x02017D24`** (`0x02017D04`) the units, `0x28` bytes each: +0x0C morale, +0x10 the most it can be. A unit's place in it is its number.
- **`0x030037B8`**, `0x030037B9` the Unit List's cursor: column and row (0 the player's units, 1 the enemy's). **`0x0300380F`** the number of the unit it's on, set by the game the frame after. All three are the same in Japan.
- **The battlefield:** BG0CNT = `0x1C45` or `0x1CC5`. BG1CNT = `0x1D46` with the cursor, `0x1D47` with the main menu or the choice of a card, `0x1D45` in talk. The cursor is the player's while the hand of cards beside CARD is up: a sprite of tile 550 at 48, 146. Choosing the turn's card: the TURN sign, a sprite of tile 580 at 104, 72.
- **A fight's screens:** DISPCNT = `0x1F40`, BG2CNT = `0x1EC1` or `0x1EC2`. The full-screen lists have BG2CNT `0x..42` there.
- L opens the main menu: Unit List is the second, Card List the third. SELECT opens the page of the one chosen. The turn's card is the first in the Card List.

## The ROMs

The three ROMs the owner sent don't match No-Intro's list. Each differs from it only in 2 to 4 bytes of the last 256, where the cartridge's save chip answers instead of the ROM; with those set to 0 all three match: USA `84B5666C`, Europe `2931D6A8`, Japan `BF53A3D2`. The game never reads those bytes, and states load on either copy. The tests ran on the ROMs as sent. No dump is marked tested, and none of the ROMs is in the fixtures, until the owner has settled which copy to use. Until then GBA DS calls a ROM like these modified (GEN-8).

## Not covered yet

- **Battles after the first,** with more units, other leaders and reinforcements.
- **Suspending,** losing a battle, and the tutorials.
- **Europe and Japan beyond the first turn.**
- The enemy's leader was given 10 morale to win the first battle for the states after it.

## For the merge

Changelog, under New games: **Yggdra Union: We'll Never Fight Alone**: on the battlefield, the second screen shows the status of the unit under the cursor, yours or the enemy's; with the contextual toggle, the card you play this turn.

Wiki, `Supported-games.md`:

### Yggdra Union: We'll Never Fight Alone

USA, Europe and Japan. While you move the cursor on the battlefield, the second screen shows the Status page of the unit under it, yours or the enemy's. With the contextual toggle you can turn to the card you play this turn. The last picture stays through fights, the enemy's turn and talk. While you choose cards, between battles and on the title, it shows the logo.
