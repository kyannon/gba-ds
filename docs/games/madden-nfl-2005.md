# Madden NFL 2005

| | |
|---|---|
| Releases | `BMFE` USA |
| Dumps | `BMFE` cartridge `0b79a67b` (tested) |
| Mods | `BMFE` Madden NFL 2005 - 2027 Edition v1.0 `07b30f94` (tested) |
| Titles | `07b30f94` Madden NFL 2005: 2027 Edition |
| Profile | `src/profiles.c`: the `BMFE` entry |
| Tests | `tests/regress/madden-nfl-2005.json` (`tools/regress.py madden-nfl-2005`) |
| Toggle | `none`: one picture (GEN-14) |
| Status | supported |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list madden-nfl-2005`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why this screen

The play is on a small card on the play selection, and gone when the teams line up, just when you need it: on a pass, the card says which button throws to which receiver. The owner asked for the play chosen across the whole second screen, with the play selection's scoreboard above it and both clocks running there instead of on the field (Dec 28, 2026).

## Rules

**MAD-1. Logo.** The logo is the disc with EA SPORTS, MADDEN and NFL 2005 from the main menu, with the soft see-through shadow it has there and a smooth edge (the owner, Dec 29, 2026). The title screen's has a player's arm over it.

**MAD-2. The scoreboard at the top.** From a match's first play selection to its end, the top 31 rows of the second screen are the play selection's scoreboard, at its own size: both teams, the score, the time-outs left, the down, the yards to go, the ball's place, the quarter, both clocks and the wind.

**MAD-3. The clocks run there.** On the field, the scoreboard's clock and play clock show the game's own, second by second, in the scoreboard's own lettering. The play clock is a dash where the game has none (kickoffs). The score, the quarter and the time-outs change as they change in the game. The down, the yards to go, the ball's place and the wind are the called play's until the next play selection.

**MAD-4. The play chosen, under it.** As soon as you choose a play, from any row of the formation and with L, A or R, its card fills the rest of the second screen: its name in the bar, without the button it was chosen by, and the play at twice its size, on a field drawn on to both edges as the card's own is. It stays until the next play selection. While you choose, and after an audible to a play whose card wasn't chosen, the bar and the field are empty. In defence it's your defensive play. The computer's play is never shown.

**MAD-5. No clocks or score on the field.** The play clock's box and the whole corner box (the time and the down, or the score and the quarter) aren't on the game screen: the second screen has all of it (the owner, Dec 28, 2026). A kick's hang time, which it doesn't have, stays. The menus are left whole: the pause menu keeps its small score panel.

**MAD-6. Pauses and fades.** The second screen keeps its picture in the pause menu and at half time, and fades with the game screen between the play selection and the field.

**MAD-7. The logo elsewhere.** Before the first play selection, on the title and the menus, and after a match, the second screen shows the logo. The last match's play never stays there. A state with no scoreboard in it (from another emulator) shows the logo, with both boxes on the field and the scoreboard on the play selection, until the next play selection.

**MAD-8. No scoreboard on the play selection.** While the second screen has it, the play selection doesn't show it on the game screen: the game's own blue picture is there between the two teams' plays (the owner, Dec 29, 2026). It fades with the rest.

**MAD-9. The 2027 Edition.** GBA DS knows the 2027 Edition, the owner's patch with the rosters, uniforms and logos of the 2026 season ([kyannon/gba-patches](https://github.com/kyannon/gba-patches)). Everything above is the same in it, with its own teams, plays' names and colors. Its logo is its own main menu's disc, with the whole red band that says 2027 EDITION across its lower edge, the band's light border and both shadows (GEN-20). As a ROM of its own it's called "Madden NFL 2005: 2027 Edition" (GEN-33). A new version of the patch is another ROM: its checksum goes in the Mods row, the profile's `madLogos` and `docs/patches.md`.

## Addresses

- `0x02004218` (byte) 1 in a match, from the coin toss on.
- `0x02005B7C` (byte) 3 while the play selection is up, 1 and 2 as it's made. `0x02005B7E` and `0x02005B80` (halfwords) the offence's and the defence's play; an audible changes them, and so do a kick and a turnover.
- `0x0201BB00` and `0x0201BB04` (halfwords) the defence's panel (top) and the offence's (bottom): 1 you're choosing, 2 the computer is, 3 chosen. Bit 12 of the halfword after each: formations, not cards. `0x0201BB1A` and `0x0201BB32` the play in its formation, three to a row: 0 L, 1 A, 2 R, then 3 to 5 the next row's, and so on.
- `0x02029E68` what the game writes on the field: words for the quarter, the seconds left, the play clock (1000: none), the down, the yards to go, the ball's place; then the same as text.
- `0x02027B70`, `0x02027B76` the clocks themselves.
- `0x0201DE64` + `0x2150` for the other team: the score; 2 on, the time-outs. `0x02006300`, `0x02006302` the teams on the scoreboard's left (the offence) and right.
- **The play selection** is a mode 3 bitmap, shown from its (1, 1). The scoreboard is rows 62 to 93, drawn again and again over the blue picture at `0x0830A9F0` (240x160, a byte a pixel, colours at `0x0830A7F0`), which the main menu has too. The cards are 75x59, 78 apart, from (5, 3) and (5, 96). A card's bar is see-through, half the blue picture, or in the team's colour; its name is pure white or yellow with soft edges. A message ("Defense select a play") can lie across the bottom ones: a card is taken only while its border is whole.
- **Lettering:** `0x082321A0` (small) and `0x0823C468` (the score): the height, 256 pointers to glyphs of a byte a pixel (1 white, more: that many eighths less one of what's behind), then the widths.
- **The corner box:** tiles 988 to 999, the first empty when the time is in it. HANG TIME uses the play clock's sprites; its label tells it apart.

## Not covered yet

- **Audibles and hot routes:** after an audible the field is empty, as the new play's card was never on the screen. A hot route changes one receiver's route; the card keeps the first.
- **Link play** wasn't tried. If both sides count as people choosing, no play is shown, only the scoreboard.
- **Season, tournament and practice games** weren't tried.

## For the merge

- **Changelog:** "**Madden NFL 2005: 2027 Edition**, a patch with the teams, players, uniforms and logos of the 2026 season (from [gba-patches](https://github.com/kyannon/gba-patches)), is known: it has its own logo on the second screen and in the game list."
- **Wiki** (Supported games, Madden NFL 2005): "Works with the 2027 Edition patch too. It shows that edition's logo."
