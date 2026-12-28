# Tekken Advance

| | |
|---|---|
| Releases | `ATKE` USA · `ATKP` Europe · `ATKJ` Japan |
| Dumps | `ATKE` cartridge `c59ea73b` (tested) · `ATKP` cartridge `4628c1b8` (tested) · `ATKJ` cartridge `c2eeae53` (tested) |
| Profile | `src/profiles.c`: the `ATKE` entry, `tk_virt` and `tk_pages`; `ATKP` and `ATKJ` are the same (the same addresses, registers and menus) |
| Tests | `tests/regress/tekken-advance.json` (`tools/regress.py tekken-advance`) |
| Toggle | `views` (`HELD`): the Command List's next page, back to the first after the last (TK-3) · GEN-14 |
| Status | on the branch `game/tekken-advance` |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list tekken-advance`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules).

## Why these screens

This is a one-on-one fighting game, and each of its ten fighters has 34 to 81 lines of moves. The game lists them in its Command List, which on a GBA means pausing the fight to look one up. That list is the best use of a second screen here: the game's own screen, opened on the hidden copy (Philosophy, 1 and 4), about the fighter being played.

- **The game screen stays whole.** The health bars, time and round markers stay where the game draws them.
- **Pages turn by hand only.** A page that turned on a timer would be gone when it's needed in a fight (the owner's choice, Dec 27, 2026). So the pages are `views` (GEN-14).
- **The backdrop is the game's own.** The game draws the list over the stage, darkened and without the fighters.
- **Everywhere else, the logo.** The menus, the fighter select and the VS screen have no fighter to look up.

The other design considered is Street Fighter Alpha 3's, with the HUD moved over the stage (SFA-3). It's kept for later, only if the list doesn't work out.

## Rules

**TK-1. Logo.** The logo is the title's lettering: the two red characters and TEKKEN ADVANCE, without the TM, PRESS START or the copyright lines.

**TK-2. Outside fights: the logo.** The second screen shows the logo, idle (GEN-1), on the company screen, the title and its menu, the options, the fighter select, the VS screen, the character usage and the demo fight. The last fight's list doesn't come back: the next fight brings its own.

**TK-3. Fights: your fighter's Command List.** In a fight, the second screen shows the first page of the Command List of the fighter you're playing: the fighter's name, and up to five moves with their buttons, over the stage, as the game draws it. It comes up as soon as the game lets the fight be paused (after READY), and stays through the rounds. The toggle (GEN-14) turns to the next moves, and back to the first page after the last. No page turns by itself. Every move is whole: one that the bottom of the screen would cut off starts the next page instead, and a heading (LEFT STANCE) goes with its moves. The last page has nothing below the list's last move (the game's own list starts again from the top there). *Known issue:* Hwoarang's list is the longest, and only its first 16 pages are kept: its last five moves (LEFT FLAMINGO STEP-IN, BACK DASH and the two SIDESTEPs, and the 10 HIT COMBO from the left flamingo) don't show. The game screen is untouched.

**TK-4. Every mode.** Arcade, Time Attack, Survival, Tag Battle and Practice all show it. In Time Attack and Survival the game's own START menu has no Command List: it's opened on the hidden copy as in Arcade.

**TK-5. Tag Battle: the fighter in play.** When your team changes fighter, the second screen changes to that fighter's list, from its first page.

**TK-6. Paused.** With the game's START menu open, the list stays as it was. With the game's own Command List open, the second screen shows the logo, so the list is never on both screens. Closing it brings the page back.

**TK-7. Every release.** Europe and Japan follow the same rules. Japan's list has its moves in Japanese.

**TK-8. Cuts to black.** When the game screen cuts to black, the second screen is black on the same frames, whether it shows the logo or the list, and comes back with the game screen at once (the owner's request, Dec 28, 2026). The game does this for 3 to 36 frames before and after its title cards (the fighter select, the VS screen), into a fight and between rounds. Where the game fades out or in instead, the second screen fades (GEN-30).

## Addresses

All three releases (the same addresses):

- **A fight** has the display in mode 1 with BG0, BG1, BG2 and sprites on, BG0CNT `0x1C0D`, BG1CNT `0x1D0B` and BG2CNT `0x3F8A`; checked in every stage reached. The select, VS and title screens use other values.
- **The mode** is `0x030023B2`: 0 Arcade, 2 Time Attack, 3 Survival, 4 Practice, 7 Tag Battle, 9 the demo fight. The hidden copy is given 0 in Time Attack and Survival before START, so its menu has the Command List.
- **The fighter in play** is the structure `0x03002454` points to: `0x030042B0`, `0x03004840` or `0x03004DD0`, the team's three. Its byte 3 is the fighter: 0 Jin, 1 Paul, 2 Hwoarang, 3 Law, 4 Nina, 5 Gunjack, 6 Yoshimitsu, 7 King, 8 Xiaoyu, 9 Heihachi. The opponent's are at `0x03005360` on.
- **Paused:** the stage is darkened by BLDCNT `0x00EE`.
- **The Command List** is text on BG0 (its map at `0x0600E000`): the name on row 1 in palette 15, the first move on row 3 at column 2 in palette 12, its rows further in, its buttons last in palette 13, and a blank row after it. Most moves take three rows, long ones four or five. Headings are in palette 14. DOWN moves the list on by one, and past the last move it starts again.

## Not covered yet

- **VS Battle and VS Tag Battle** (two players, link): can't be played without a second GBA. The logo is shown.
- **Heihachi:** his list was opened by changing the fighter's number in memory, not in a fight with him unlocked.
- **The endings:** not reached. The logo is expected (TK-2).
- **The New Nintendo 3DS** keeps four pages at most, so it shows only about the first 20 moves.

## For the merge

**Changelog:** **Tekken Advance** (USA, Europe and Japan): in a fight, the second screen shows your fighter's Command List, up to five moves to a page, over the stage. Turn the pages with the second screen's button or hotkey (Settings > Second screen: Turning second screen pages). In Tag Battle it follows the fighter in play, and it's there in Time Attack and Survival too, where the game's own menu doesn't have it. Everywhere else, the logo. Known issue: with turning pages by hand off, only the first page shows; Hwoarang's last five moves aren't in the pages.

**Wiki, table:** Tekken Advance · `ATKE` `ATKP` `ATKJ` · in a fight: your fighter's Command List.

**Wiki, section:** The USA, European and Japanese releases. In a fight, the second screen shows the Command List of the fighter you're playing, the one the game keeps in its START menu, so you can look up a move without pausing. It has up to five moves to a page. Turn the pages with the button on the second screen or the hotkey (Settings > Second screen: Turning second screen pages); they never turn by themselves. In Tag Battle, the list changes with the fighter in play. The menus show the logo. Hwoarang's list is so long that its last five moves aren't in the pages.
