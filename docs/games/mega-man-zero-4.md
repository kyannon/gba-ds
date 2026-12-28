# Mega Man Zero 4 (Rockman Zero 4 in Japan)

| | |
|---|---|
| Releases | `B4ZE` Mega Man Zero 4 (USA) · `B4ZP` Megaman Zero 4 (Europe) · `B4ZJ` Rockman Zero 4 (Japan): the same screens and the same RAM |
| Dumps | `B4ZE` cartridge `7ee24793` (tested), Virtual Console `c4838cfa` · `B4ZP` cartridge `b7f022b9` (tested), Virtual Console `ffda95be` · `B4ZJ` cartridge `ece42d0e` (tested), Virtual Console `41e7180e` |
| Profile | `src/profiles.c`: the `B4ZE` entry (`mmz_pages`, with this game's row in `mmzGames`) |
| Tests | `tests/regress/mega-man-zero-4.json` (`tools/regress.py mega-man-zero-4`) |
| Toggle | `views`, `HELD`: the status page and the Cyber-elves' page (MMZ4-2, MMZ4-3), both taken together · GEN-14 |
| Status | on its branch, not in a release yet |

What GBA DS does with this game. Each rule is a promise the profile keeps; the regression tests check them (the cases citing a rule are listed by `tools/regress.py --list mega-man-zero-4`). Change a rule here first when the behaviour is meant to change, then the profile, then the tests and goldens. Rule numbers are never reused: a dropped rule stays, marked *retired*.

Every game also follows the [general rules](README.md#general-rules) (GEN-1 onward).

## Why these screens

The same as [Mega Man Zero](mega-man-zero.md)'s, whose engine this game has: the pause menu's first page says everything about Zero, so a two-screen GBA would have kept it in sight, and the health bar on the game screen says the same again, so it goes. The owner asked for it on Dec 27, 2026.

## Rules

**MMZ4-1. Logo.** The logo is the title screen's: MEGAMAN ZERO 4 over its big Z (without the Z in Europe, ROCKMAN ZERO 4 in Japan), without the picture behind it, PRESS START or the copyright lines.

**MMZ4-2. The status page during play.** While a stage is played, bosses and the base included, the second screen shows the pause menu's first page: Zero's face, lives, level, health, play time, E-Crystals, code name, his weapons, EX Skills and Sub Tanks. It follows a hit, a weapon change or a longer health bar at once, the rest about once a second. These are left out:
- the buttons named along the bottom (Elf L, R Chips) and the arrows beside them, their plates left empty, the page's grid going on through them
- the green light that goes on and off behind MAIN
- the two lines of words at the bottom, which are about the choice that light is on ("Main weapon"), their box left empty

**MMZ4-3. The player's own pause menu.** While the player has the status page open, the second screen shows the menu's Elf page: the elf carried, its levels and what it does, as it opens, without the buttons named along the bottom, the line of words or the cursor. When the player turns to Elf, Chips or Options, the second screen shows the status page again. The change comes as the page starts to slide, and, on opening and closing the menu, while both screens are black.

**MMZ4-4. The logo.** The second screen shows the logo from power-on through the title and its demos, choosing a file there, a new game's opening story and its first scenes until Zero can be moved, the database and the mini-games, the story's full-screen pictures, and the credits. After a picture, the status page is back at once. Going back to the title, after GAME OVER or the ending, forgets the status page.

**MMZ4-5. Held where the menu can't be opened.** Conversations in a stage, WARNING, GAME OVER and its choices, Result, the save screens, the map missions are chosen on, making chips and MISSION START: the second screen keeps the status page from just before.

**MMZ4-6. Fades to and from black and white.** When the game screen fades to black or white, or back from either, the second screen does too, step for step, whatever it shows. It stays black or white as long as the game screen does, also while the game shows only a few words on black; the credits, all words, keep the logo lit. A red alarm's tint isn't followed.

**MMZ4-7. No health bar on the game screen.** Zero's health bar and the weapons under it, at the left edge, aren't drawn on the game screen, however long the bar is. Everything else there stays: a boss's bar at the right edge, words, portraits. What the bar covered is drawn whole.

**MMZ4-8. One screen.** With one screen the health bar stays where the game draws it.

## Addresses

The first game's, found again here (`tools/romxref.py` and by comparing RAM), then tried in each release. Its page says what each is for.

- **`0x0202F610`** four bytes, where the game is. The first is 0 for the title and play, 1 for the pause menu, 2 for making chips, 3 for the map missions are chosen on, 5 for the save screens. The second is the step in it: with 0: 0 power-on, title and opening story, 3 a stage loading, 4 a stage and its scenes, 5 fading out to the menu, 6 back from it, 8 a life lost, 9 GAME OVER, 11 the end of the credits, 12 the save after them; with 1: 0 and 1 opening, 2 open, 3 closing. The third, with the pause menu open, is 1 while the page takes buttons, 2 while it slides.
- **`0x02030409`** the pause menu's page: 0 status, 1 Chips, 2 Options, 3 Elf. It changes as the slide starts (the byte before it, as it ends).
- **`0x0202F620`** BG0's tile map, a frame ahead of the screen. The health bar is where the first game has it, with the same two first tiles.
- **The title** is told by BG2CNT `0x0486` and its opening titles by BG3CNT `0x4807`, whatever the step says: after the ending, the title has play's step.
- **The pause menu's fade** goes from half lit to lit in one step, and back: there the screen's own colours say how lit it is.
- **`0x03002EC0`** three bytes, how far red, green and blue are faded: 0 black, 32 as they are, 64 white. A frame ahead of the screen. `0x03002AC0` has the 512 colours before the fade.
- **Full-screen pictures** are BG1 in 256 colours (BG1CNT bit 7) with the step at 4. The credits have the same layer setup with none of BG1 to BG3 on, and words on BG0.
- MAIN's light: 48 frames, 16 of them off.

## Not covered yet

- **The credits:** the run's buttons skip them. Taken to be as Zero 3's, whose code is the same.
- **The database and the mini-games:** the logo, looked at only as they open.
- **The New 3DS:** its emulator can't take part of a layer off the screen, so Zero's health bar stays there (MMZ4-7). Not tried on it.

## How the states were made

From the owner's saves of Dec 27, 2026 (`11272` for the USA and Europe, Japan `7616`) and the recorded run beside them (`movies/mega-man-zero-4`), then buttons pressed.

The recorded run was played whole in the app, from power-on to the ending, on Dec 27, 2026, with both screens looked at every 10 seconds.

## For the merge

**Shared with Mega Man Zero:** its code in `src/profiles.c` (`mmz_*`) now takes its addresses from a table with a row for each game. The first game's row has what it had, and its 37 cases pass unchanged: run `mega-man-zero` at the merge too. No code outside `profiles.c` changed. Zero 2, 3 and 4 are on one branch, `game/mega-man-zero-2`, and are merged together.

**Changelog line:** **Mega Man Zero 4** (Rockman Zero 4 in Japan): the pause menu's status page is on the second screen while you play, with your health, lives, E-Crystals, weapons, EX Skills and Sub Tanks, and the health bar is gone from the game screen. Pause, and the second screen shows your Cyber-elf instead.

**Known issues line:** Mega Man Zero 4: on the New Nintendo 3DS, the health bar stays on the game screen, and the game hasn't been tried there.

**Wiki section:**

### Mega Man Zero 4

The USA and European releases, and Rockman Zero 4 in Japan.

- **During play:** the pause menu's status page: Zero's face, lives, level, health, play time, E-Crystals, code name, his weapons, EX Skills and Sub Tanks. The health bar and the weapon icons under it leave the game screen.
- **Paused:** the menu's Elf page: the elf carried, its levels and what it does, as it opens. Turn to another page yourself, and the status page is back on the second screen.
- **Conversations, results and the base's menus:** the status page stays as it was.
- **Title, a new game's opening story and its first scenes until Zero can be moved, the database and the mini-games, full-screen story pictures and credits:** the logo.
- When the game screen fades to black or white, the second screen fades with it.
